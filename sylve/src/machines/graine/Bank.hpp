#pragma once
// GRAINE: the files of the eight slots. Pure C++17, no Rack header
// (tests/test_lot1212_graine_load.cpp).
//
// A slot's file is read OFF the audio thread (a worker thread of its own, the
// Loader below): decoded into a buffer of exactly its size (16-bit stereo, as
// RECOLTE keeps its loops: a voice of 3 min at 48 kHz is 35 MB), analysed
// there, then handed to the audio thread through an atomic pointer; the
// buffer it replaces comes back by a lock-free queue and is freed by the
// worker. The audio thread never allocates, never waits, never frees.
//
// What the analysis finds (once, at the load):
//   TEMPO   the BPM of the file's name ("..._150BPM.wav"), else RECOLTE's
//           detectTempo (recolte/TempoDetect.hpp) when it is sure enough;
//           its bars, the frames of those bars (the loop on the tempo)
//   HITS    every attack (recolte/BreakCut.hpp pickHits, up to 512): the
//           slices on the attacks, the cue points, the stretch's segments
//   KEY     the key of its name ("F#m", "Amin", "C_maj") else found by its
//           chroma (Goertzel on 48 semitones, C2..B5, the first 90 s) and
//           the Krumhansl profiles; its confidence
//   WAVE    128 peaks of the whole file (the Push's slice screen, the panel)
#include "../../instruments/SampleIO.hpp"  // (graine3) grain::AiffIO, the one AIFF reader
#include "../recolte/BreakCut.hpp"
#include "../recolte/RecolteWav.hpp"
#include "../recolte/TempoDetect.hpp"
#include "../../core/SpscQueue.hpp"
#include "Params.hpp"
#include "PitchMap.hpp"
#include "Read.hpp"  // (lot 20)
#include "Transwave.hpp"  // (moteurs) the note of the file

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace graine {

constexpr float kFullScaleVolts = 10.f;   // 32767 = 10 V, as RECOLTE
constexpr float kMaxSeconds = 360.f;      // the longest file read (six minutes)
constexpr int kMaxHits = 512;
constexpr int kWavePoints = 128;
constexpr int kGuardFrames = 4;           // zeros after the last frame (the interpolation reads past it)
constexpr const char* kKeyNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

constexpr float kKeySure = 0.08f;  // (lot 20) under it a file has no key (a noise: 0.01; chords: 0.4 to 1)
constexpr int kBands = 11;  // (lot 20) octaves: 40, 80 .. 10240 Hz
struct SlotBuf {
	std::vector<int16_t> data;  // interleaved stereo, frames + kGuardFrames
	int frames = 0;
	uint32_t loadGen = 0;       // (lot2012 retour) Loader: its slot's generation when the read was asked
	float rate = 48000.f;
	float peak = 0.f;           // 0..1 of the full scale
	std::string path;
	char name[48] = {};
	float bpm = 0.f;            // 0 = no tempo
	float bpmConf = 0.f;        // 1 = from the name
	bool bpmNamed = false;
	int bars = 0;
	int ticks = 0;              // its bars' clock ticks when a RESAMPLE counted another meter than 4/4 (0 = 96 a bar)
	double loopFrames = 0.0;    // the bars on the tempo, in frames of the file (0 = no tempo)
	std::vector<int> hits;      // first frames of the attacks, in order, hits[0] = 0
	std::vector<int> fronts;    // (lot 20) those of them that are a real rise (what BEATS and TONES hold in time); may be empty
	std::vector<float> hitDb;   // (graine3) how loud each is (dB under the file's peak, its 20 ms): THRESH
	int key = -1;               // 0..11 (C..B), -1 = not found
	bool minor = false;
	float keyConf = 0.f;        // 1 = from the name
	bool keyNamed = false;
	double noteHz = 0.0;        // (moteurs) the note it holds (its median pitch), 0 = none found
	transwave::Bank waves;      // (moteurs) its cycles (VOICE TRANSWAV)
	pitchmap::Map pitch;        // (puces) its pitch along the file (VOICE ELASTIC)
	uint8_t wave[kWavePoints] = {};
#ifdef PUSHRACK_APP
	static constexpr int kFine = 512;
	uint8_t fine[kFine] = {};   // (app) `wave`, four times finer: for its page
#endif
	bool cut = false;           // longer than kMaxSeconds: its start only
	float low = -1.f;           // the part of its power under 150 Hz (GEN: a kick), -1 = not read
	float loud = 0.f;           // (lot 20) its loudest 50 ms, rms, 0..1 of the full scale
	float rise = 0.f;           // the seconds before it is at half of that
	float tail = 1.f;           // what its last quarter keeps of it, 0..1
	float band[kBands] = {};    // (lot 20) how its power is shared by octaves from 40 Hz (sum 1): GEN's levels

	int loopTicks() const { return ticks > 0 ? ticks : bars * 96; }
	double seconds() const { return rate > 0.f ? frames / static_cast<double>(rate) : 0.0; }
	bool ok() const { return frames > 1 && data.size() >= static_cast<size_t>(frames + kGuardFrames) * 2u; }
	/// (lot 20) One frame for a head that moves `step` frames a sample: what is heard (Read.hpp).
	void read(double pos, double step, float& l, float& r) const { sincRead(data.data(), frames, pos, step, l, r); }
	/// One frame, any fractional position: 4-point Hermite (stereo, volts / kFullScaleVolts units of the int16).
	void read(double pos, float& l, float& r) const {
		if (!(pos >= 0.0) || pos >= frames) {
			l = r = 0.f;
			return;
		}
		int i = static_cast<int>(pos);
		float t = static_cast<float>(pos - i);
		const int16_t* d = data.data();
		auto at = [&](int j, int c) -> float {
			return j < 0 || j >= frames ? 0.f : static_cast<float>(d[static_cast<size_t>(j) * 2 + c]);
		};
		for (int c = 0; c < 2; c++) {
			float y0 = at(i - 1, c), y1 = at(i, c), y2 = at(i + 1, c), y3 = at(i + 2, c);
			float c1 = 0.5f * (y2 - y0);
			float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
			float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
			float v = ((c3 * t + c2) * t + c1) * t + y1;
			(c == 0 ? l : r) = v;
		}
	}
	float mono(double pos) const {
		int i = static_cast<int>(pos);
		if (i < 0 || i >= frames)
			return 0.f;
		return 0.5f * (static_cast<float>(data[static_cast<size_t>(i) * 2]) + data[static_cast<size_t>(i) * 2 + 1]);
	}
};

// --- the name -----------------------------------------------------------------------------------
/// The key a file name says ("Underground_Acid_Synth_F#m_150BPM", "Pad Amin",
/// "Bass_C_maj"): a token of its own (between '_', '-', ' ', '.', '(' ')')
/// that is a note A-G (upper case), # or b, then nothing, m, min, minor, maj,
/// major. -1 = none.
inline int keyOfName(const char* name, bool& minor) {
	minor = false;
	if (!name)
		return -1;
	auto sep = [](char c) { return c == 0 || c == '_' || c == '-' || c == ' ' || c == '.' || c == '(' || c == ')' || c == '[' || c == ']'; };
	static const int kNat[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
	int found = -1;
	size_t len = std::strlen(name);
	for (size_t i = 0; i < len; i++) {
		if ((i > 0 && !sep(name[i - 1])) || name[i] < 'A' || name[i] > 'G')
			continue;
		int pc = kNat[name[i] - 'A'];
		size_t j = i + 1;
		if (j < len && (name[j] == '#' || name[j] == 'b')) {
			pc = (pc + (name[j] == '#' ? 1 : 11)) % 12;
			j++;
		}
		bool mi = false;
		size_t k = j;
		while (k < len && !sep(name[k]))
			k++;
		std::string rest(name + j, name + k);
		for (char& c : rest)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		if (rest.empty() || rest == "maj" || rest == "major")
			mi = false;
		else if (rest == "m" || rest == "min" || rest == "minor")
			mi = true;
		else
			continue;
		// A lone capital letter is weak (a word "A"): only with a tempo or a
		// tag beside it; keep looking for a better one, take it if none.
		if (rest.empty() && j == i + 1) {
			if (found < 0) {
				found = pc;
				minor = false;
			}
			continue;
		}
		minor = mi;
		return pc;
	}
	return found;
}

// --- the key by ear -------------------------------------------------------------------------------
/// The chroma of a file (12 pitch classes, the energy of C2..B5 folded),
/// from its first `seconds`, decimated to about 8 kHz.
inline void chromaOf(const SlotBuf& b, float seconds, double chroma[12]) {
	for (int i = 0; i < 12; i++)
		chroma[i] = 0.0;
	if (!b.ok())
		return;
	const int dec = std::max(1, static_cast<int>(std::lround(b.rate / 8000.f)));
	const double sr = b.rate / dec;
	const int n = static_cast<int>(std::min<double>(b.frames, seconds * b.rate)) / dec;
	if (n < 2048)
		return;
	std::vector<float> x(static_cast<size_t>(n));
	for (int i = 0; i < n; i++) {
		double acc = 0.0;
		for (int k = 0; k < dec; k++)
			acc += b.mono(static_cast<double>(i * dec + k));
		x[static_cast<size_t>(i)] = static_cast<float>(acc / dec / 32768.0);
	}
	const int block = 4096;
	std::vector<float> win(static_cast<size_t>(block));
	for (int i = 0; i < block; i++)
		win[static_cast<size_t>(i)] = static_cast<float>(0.5 - 0.5 * std::cos(6.283185307179586 * i / (block - 1)));
	for (int note = 36; note < 84; note++) {
		double f = 440.0 * std::pow(2.0, (note - 69) / 12.0);
		double w = 6.283185307179586 * f / sr;
		double coef = 2.0 * std::cos(w);
		double e = 0.0;
		for (int at = 0; at + block <= n; at += block) {
			double s1 = 0.0, s2 = 0.0;
			const float* p = x.data() + at;
			for (int i = 0; i < block; i++) {
				double s0 = p[i] * win[static_cast<size_t>(i)] + coef * s1 - s2;
				s2 = s1;
				s1 = s0;
			}
			double pw = s1 * s1 + s2 * s2 - coef * s1 * s2;
			e += std::sqrt(std::max(0.0, pw));  // a magnitude: a loud bass does not own the chroma
		}
		chroma[note % 12] += e;
	}
}
/// The key of a chroma (Krumhansl-Kessler profiles): root, minor, and the
/// confidence (the best correlation less the best of another root, 0..1).
inline int keyOfChroma(const double chroma[12], bool& minor, float& conf) {
	static const double kMaj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
	static const double kMin[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
	double sum = 0.0;
	for (int i = 0; i < 12; i++)
		sum += chroma[i];
	minor = false;
	conf = 0.f;
	if (!(sum > 1e-9))
		return -1;
	auto corr = [&](const double* prof, int root) {
		double mx = 0.0, mp = 0.0;
		for (int i = 0; i < 12; i++) {
			mx += chroma[i];
			mp += prof[i];
		}
		mx /= 12.0;
		mp /= 12.0;
		double sxy = 0.0, sxx = 0.0, syy = 0.0;
		for (int i = 0; i < 12; i++) {
			double a = chroma[(i + root) % 12] - mx, b = prof[i] - mp;
			sxy += a * b;
			sxx += a * a;
			syy += b * b;
		}
		return sxx > 0.0 && syy > 0.0 ? sxy / std::sqrt(sxx * syy) : 0.0;
	};
	double best = -2.0, second = -2.0;
	int bestKey = -1;
	bool bestMinor = false;
	for (int m = 0; m < 2; m++)
		for (int r = 0; r < 12; r++) {
			double c = corr(m ? kMin : kMaj, r);
			if (c > best) {
				if (bestKey >= 0 && bestKey != r)
					second = std::max(second, best);
				best = c;
				bestKey = r;
				bestMinor = m != 0;
			}
			else if (r != bestKey)
				second = std::max(second, c);
		}
	minor = bestMinor;
	conf = static_cast<float>(std::max(0.0, std::min(1.0, (best - second) * 4.0 + 0.0)) * std::max(0.0, best));
	return bestKey;
}

// --- the analysis --------------------------------------------------------------------------------
/// (corr rythme, C12) The part of file `b`'s power under 150 Hz (its first
/// 2 s, a 2-pole low pass): what tells GEN a kick. Read with the file.
inline float lowShare(const SlotBuf& b) {
	if (!b.ok())
		return 0.f;
	const int n = std::min(b.frames, static_cast<int>(2.f * b.rate));
	const double a = 1.0 - std::exp(-2.0 * 3.14159265358979 * 150.0 / b.rate);
	double l1 = 0.0, l2 = 0.0, low = 0.0, all = 0.0;
	for (int i = 0; i < n; i++) {
		const double x = 0.5 * (static_cast<double>(b.data[static_cast<size_t>(i) * 2]) + b.data[static_cast<size_t>(i) * 2 + 1]);
		l1 += a * (x - l1);
		l2 += a * (l1 - l2);
		low += l2 * l2;
		all += x * x;
	}
	return all > 0.0 ? static_cast<float>(low / all) : 0.f;
}
/// (lot 20) The loudest 50 ms, and the power by octaves (40 Hz .. 10 kHz, then up to 19 kHz, then
/// all that is over) of the two seconds round them: what tells GEN what a filter or a drive will do to its level.
inline void readBands(SlotBuf& b) {
	b.loud = b.rise = 0.f;
	b.tail = 1.f;
	for (float& v : b.band)
		v = 1.f / kBands;
	const int w = std::max(8, static_cast<int>(0.05f * b.rate));
	double best = -1.0;
	int at = 0;
	for (int f = 0; f < b.frames; f += w / 2) {
		double e = 0.0;
		for (int i = f; i < std::min(b.frames, f + w); i++) {
			const double l = b.data[static_cast<size_t>(i) * 2], r = b.data[static_cast<size_t>(i) * 2 + 1];
			e += l * l + r * r;
		}
		if (e > best) {
			best = e;
			at = f;
		}
	}
	if (!(best > 0.0))
		return;
	b.loud = static_cast<float>(std::sqrt(best / (2.0 * w)) / 32768.0);
	{  // how long it takes to come to half of it; how much of it its last quarter keeps
		auto of = [&](int f) {
			double e = 0.0;
			for (int i = f; i < std::min(b.frames, f + w); i++) {
				const double l = b.data[static_cast<size_t>(i) * 2], r = b.data[static_cast<size_t>(i) * 2 + 1];
				e += l * l + r * r;
			}
			return e;
		};
		int f = 0;
		while (f < at && of(f) < 0.25 * best)
			f += w / 2;
		b.rise = static_cast<float>(f) / b.rate;
		double last = 0.0;
		for (f = b.frames * 3 / 4; f < b.frames; f += w / 2)
			last = std::max(last, of(f));
		b.tail = static_cast<float>(std::sqrt(last / best));
	}
	const int from = std::max(0, at - static_cast<int>(0.1f * b.rate)), to = std::min(b.frames, at + static_cast<int>(1.9f * b.rate));
	// The power under each edge (four poles, the bend of the rate taken out); a band = one less the other.
	struct Low {
		double a1 = 0.0, a2 = 0.0, a3 = 0.0, s1 = 0.0, s2 = 0.0;
		void set(double hz, double rate, double q) {
			const double g = std::tan(3.14159265358979 * hz / rate);
			a1 = 1.0 / (1.0 + g * (g + 1.0 / q));
			a2 = g * a1;
			a3 = g * a2;
		}
		double process(double x) {
			const double v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
			s1 = 2.0 * v1 - s1;
			s2 = 2.0 * v2 - s2;
			return v2;
		}
	};
	double pw[kBands] = {}, sum = 0.0;
	Low lp[kBands - 1][2];
	int edges = 0;
	for (; edges < kBands - 1; edges++) {
		const double hz = edges < 9 ? 40.0 * std::pow(2.0, edges + 0.5) : 19000.0;
		if (hz > 0.47 * b.rate)
			break;
		lp[edges][0].set(hz, b.rate, 0.5412);
		lp[edges][1].set(hz, b.rate, 1.3066);
	}
	for (int i = from; i < to; i++) {
		const double x = 0.5 * (static_cast<double>(b.data[static_cast<size_t>(i) * 2]) + b.data[static_cast<size_t>(i) * 2 + 1]);
		for (int k = 0; k < edges; k++) {
			const double y = lp[k][1].process(lp[k][0].process(x));
			pw[k] += y * y;
		}
		pw[edges] += x * x;
	}
	for (int k = edges; k > 0; k--)
		pw[k] = std::max(0.0, pw[k] - pw[k - 1]);
	for (double v : pw)
		sum += v;
	if (sum > 0.0)
		for (int k = 0; k < kBands; k++)
			b.band[k] = static_cast<float>(pw[k] / sum);
}
/// The attacks of the file, and how loud each is.
inline void findHits(SlotBuf& b) {
	b.hits.clear();
	if (b.frames >= breakcut::kHop * 8) {
		int H = b.frames / breakcut::kHop;
		std::vector<float> lg(static_cast<size_t>(H));
		for (int h = 0; h < H; h++) {
			double acc = 0.0;
			for (int i = 0; i < breakcut::kHop; i++) {
				double x = b.mono(static_cast<double>(h * breakcut::kHop + i)) / 32768.0;
				acc += x * x;
			}
			lg[static_cast<size_t>(h)] = breakcut::logEnergy(acc / breakcut::kHop);
		}
		std::vector<int> out(static_cast<size_t>(kMaxHits));
		const SlotBuf* bp = &b;
		auto mono = [bp](int i) { return bp->mono(static_cast<double>(i)); };
		int n = breakcut::pickHits(lg.data(), H, b.rate, b.frames, mono, out.data(), kMaxHits);
		b.hits.assign(out.begin(), out.begin() + std::max(1, n));
	}
	if (b.hits.empty())
		b.hits.push_back(0);
	{  // (graine3) How loud each attack is: its peak in the 20 ms after, dB under the file's peak (THRESH).
		b.hitDb.assign(b.hits.size(), 0.f);
		const int w = std::max(16, static_cast<int>(0.02f * b.rate));
		const double top = std::max(1.0, static_cast<double>(b.peak) * 32767.0);
		for (size_t i = 0; i < b.hits.size(); i++) {
			const int h = b.hits[i];
			double pk = 1.0;
			for (int j = h; j < std::min(b.frames, h + w); j++)
				pk = std::max(pk, static_cast<double>(std::fabs(b.mono(j))));
			b.hitDb[i] = i == 0 ? 0.f : static_cast<float>(20.0 * std::log10(pk / top));
		}
	}
}
/// (lot 20) The hits that are a front: more sound after than before, over 20 ms and at once, in the
/// whole or in the highs. A held chord whose notes beat gave one false hit after the other: BEATS cut
/// it in pieces, 8 dB of roughness at the file's own tempo. (The slices keep every hit, as before.)
inline void findFronts(SlotBuf& b) {
	b.fronts.clear();
	const int end = b.loopFrames > 64.0 && b.loopFrames < b.frames ? static_cast<int>(b.loopFrames) : b.frames;
	const int lw = std::max(8, static_cast<int>(0.020f * b.rate)), sw = std::max(4, static_cast<int>(0.006f * b.rate)), gap = std::max(1, static_cast<int>(0.002f * b.rate));
	auto energy = [&](int from, int n, double& all, double& high) {
		all = high = 0.0;
		for (int i = from; i < from + n; i++) {
			int j = i < 0 ? i + end : i;  // what plays before the start of a loop is its end
			if (j < 1 || j >= b.frames)
				continue;
			const double x = b.mono(j), d = x - b.mono(j - 1);
			all += x * x;
			high += d * d;
		}
	};
	for (int h : b.hits) {
		double a0, h0, a1, h1, a2, h2, a3, h3;
		energy(h - gap - lw, lw, a0, h0);
		energy(h, lw, a1, h1);
		energy(h - gap - sw, sw, a2, h2);
		energy(h, sw, a3, h3);
		const double low = 1e3 * lw / 1000.0 + 1.0;
		const bool whole = a1 > 1.5 * a0 + low && a3 > 2.0 * a2 + low, highs = h1 > 1.7 * h0 + low && h3 > 2.5 * h2 + low;
		if (whole || highs)
			b.fronts.push_back(h);
	}
	// And those the search by energy does not see, under a bass that is held or a crash that rings: a
	// jump of the highs (the wave differentiated twice: no bass left) over 5 ms and over 20 at the same place. (Two
	// notes that beat pass one or the other, never both.)
	const int hop = std::max(8, static_cast<int>(0.001f * b.rate)), n = end / hop;
	constexpr int kLong = 20, kShort = 5;
	if (n < 2 * kLong)
		return;
	std::vector<float> e(static_cast<size_t>(n));
	for (int k = 0; k < n; k++) {
		double sum = 0.0;
		for (int i = std::max(2, k * hop); i < (k + 1) * hop; i++) {
			const double d = b.mono(i) - 2.0 * b.mono(i - 1) + b.mono(i - 2);
			sum += d * d;
		}
		e[static_cast<size_t>(k)] = static_cast<float>(sum / hop);
	}
	const double least = 4.0 + 2e-6 * std::pow(static_cast<double>(b.peak) * 32767.0, 2.0);
	auto mean = [&](int k, int len) {  // of the hops k .. k + len (before the start of a loop plays its end)
		double sum = 0.0;
		for (int j = k; j < k + len; j++)
			sum += e[static_cast<size_t>(j < 0 ? j + n : j < n ? j : j - n)];
		return sum / len;
	};
	std::vector<int> more;
	auto jump = [&](int k) {  // 0: none; else how sharp
		const double s1 = mean(k, kShort), s0 = mean(k - kShort, kShort) + 0.25 * least;
		if (s1 < least || s1 < 1.9 * s0 || mean(k, kLong) < 1.4 * mean(k - kLong, kLong))
			return 0.0;
		return s1 / s0;
	};
	for (int k = 0; k < n; k++) {
		double top = jump(k);
		if (top <= 0.0)
			continue;
		int at = k;
		for (int j = k + 1; j < std::min(n, k + 12); j++)
			if (const double now = jump(j); now > top) {
				top = now;
				at = j;
			}
		// To the sample: where it first goes over a quarter of what comes.
		const double over = 0.25 * mean(at, kShort);
		int from = std::max(2, (at - 2) * hop);
		for (; from < std::min(end, (at + 2) * hop); from++) {
			const double d = b.mono(from) - 2.0 * b.mono(from - 1) + b.mono(from - 2);
			if (d * d > over)
				break;
		}
		more.push_back(from > 2 ? from - 1 : 0);
		k = at + 25;
	}
	const int near = static_cast<int>(0.015f * b.rate);
	const std::vector<int> known = b.fronts;
	for (int m : more) {
		bool there = false;
		for (int f : known)
			there = there || std::abs(f - m) < near;
		if (!there)
			b.fronts.push_back(m);
	}
	std::sort(b.fronts.begin(), b.fronts.end());
	if (b.fronts.size() > static_cast<size_t>(kMaxHits))
		b.fronts.resize(static_cast<size_t>(kMaxHits));
}
/// (lot 20) How well attacks fall on the sixteenths of `beats` beats in the file: the part of them
/// (weighted: all the same) within 13 ms of one.
inline float gridShare(const SlotBuf& b, double beats) {
	if (b.hits.size() < 2 || beats <= 0.0)
		return 0.f;
	const double six = b.frames / (beats * 4.0), near = 0.013 * b.rate;
	int in = 0;
	for (int h : b.hits)
		in += std::fabs(h - std::floor(h / six + 0.5) * six) <= near ? 1 : 0;
	return static_cast<float>(in) / static_cast<float>(b.hits.size());
}
/// (lot 20) A loop is cut on whole bars: the tempo heard is set right by the file's length (144.23
/// for a file of four bars at 144 lost the tempo a little at each turn; a dotted pattern was
/// heard a third too fast), and a loop too short for the ear (under 4 s) has the tempo of the bars
/// it holds when its attacks fall on their sixteenths.
inline void settleTempo(SlotBuf& b) {
	const double sec = b.seconds();
	if (b.bpmNamed || sec < 1.2 || sec > 80.0)
		return;
	static const int kBars[5] = {1, 2, 4, 8, 16};
	if (b.bpm > 0.f) {
		static const double kRatio[6] = {1.0, 0.75, 4.0 / 3.0, 2.0 / 3.0, 1.5, 0.5};
		for (int r = 0; r < 6; r++)
			for (int n : kBars) {
				const double t = n * 240.0 / sec, want = b.bpm * kRatio[r];
				if (t < 60.0 || t > 200.0 || std::fabs(t - want) > want * (r ? 0.003 : 0.006))
					continue;
				if (r && gridShare(b, n * 4.0) < 0.7f)
					continue;
				b.bpm = static_cast<float>(t);
				return;
			}
		return;
	}
	if (b.hits.size() < 4)
		return;
	double best = 0.0, tempo = 0.0;
	for (int n : kBars) {
		const double t = n * 240.0 / sec;
		if (t < 75.0 || t > 180.0)
			continue;
		const double g = gridShare(b, n * 4.0);
		const double v = g - 0.15 * std::fabs(std::log2(t / 125.0));
		if (g >= 0.8 && v > best) {
			best = v;
			tempo = t;
		}
	}
	if (tempo > 0.0) {
		b.bpm = static_cast<float>(tempo);
		b.bpmConf = 0.5f;
	}
}
inline void analyse(SlotBuf& b) {
	if (!b.ok())
		return;
	b.low = lowShare(b);
	readBands(b);
	// The peak and the wave.
	int pk = 0;
	for (int i = 0; i < kWavePoints; i++) {
		int from = static_cast<int>(static_cast<int64_t>(b.frames) * i / kWavePoints);
		int to = static_cast<int>(static_cast<int64_t>(b.frames) * (i + 1) / kWavePoints);
		int m = 0;
		for (int f = from; f < to; f++) {
			int a = std::abs(static_cast<int>(b.data[static_cast<size_t>(f) * 2]));
			int c = std::abs(static_cast<int>(b.data[static_cast<size_t>(f) * 2 + 1]));
			m = std::max(m, std::max(a, c));
		}
		pk = std::max(pk, m);
		b.wave[i] = static_cast<uint8_t>(std::min(255, m / 128));
	}
	b.peak = pk / 32767.f;
#ifdef PUSHRACK_APP
	for (int i = 0; i < SlotBuf::kFine; i++) {
		const size_t from = static_cast<size_t>(static_cast<int64_t>(b.frames) * i / SlotBuf::kFine) * 2u;
		const size_t to = static_cast<size_t>(static_cast<int64_t>(b.frames) * (i + 1) / SlotBuf::kFine) * 2u;
		int m = 0;
		for (size_t f = from; f < to; f++)
			m = std::max(m, std::abs(static_cast<int>(b.data[f])));
		b.fine[i] = static_cast<uint8_t>(std::min(255, m / 128));
	}
#endif
	// The tempo.
	float named = breakcut::bpmOfName(b.name);
	if (named > 0.f) {
		b.bpm = named;
		b.bpmConf = 1.f;
		b.bpmNamed = true;
	}
	else {
		recolte::TempoGuess g = recolte::detectTempo(b.data.data(), b.frames, b.rate);
		if (g.bpm > 0.f && g.confidence >= recolte::kTempoSure) {
			b.bpm = g.bpm;
			b.bpmConf = g.confidence;
		}
	}
	findHits(b);
	settleTempo(b);
	if (b.bpm > 0.f) {
		double beats = b.seconds() * b.bpm / 60.0;
		b.bars = std::max(1, static_cast<int>(std::lround(beats / 4.0)));
		if (beats < 3.0)  // under a bar: a hit, no loop on the tempo
			b.bars = 0;
		b.loopFrames = b.bars > 0 ? b.bars * 4.0 * 60.0 / b.bpm * b.rate : 0.0;
		// A RESAMPLE of a rack in 3/4, 6/8...: its file's name says its ticks (takeResample()).
		const char* t = std::strncmp(b.name, "graine_res", 10) == 0 ? std::strstr(b.name, "BPM_t") : nullptr;
		const int ticks = t ? std::atoi(t + 5) : 0;
		if (ticks >= 24 && ticks <= 96 * 64) {
			b.ticks = ticks;
			b.bars = std::max(1, static_cast<int>(std::lround(ticks / 96.0)));
			b.loopFrames = ticks / 24.0 * 60.0 / b.bpm * b.rate;
		}
	}
	findFronts(b);  // (lot 20)
	{  // (moteurs) its note, along the file
		pitchmap::Map pm;
		const SlotBuf* pb = &b;
		pitchmap::build([pb](double f) { return static_cast<double>(pb->mono(f)); }, b.frames, b.rate, pm);
		b.noteHz = pm.period > 0.0 ? b.rate / pm.period : 0.0;
		transwave::build([pb](double f) { return static_cast<double>(pb->mono(f)); }, b.frames, b.rate, pm, b.waves);
		b.pitch = std::move(pm);
	}
	// The key.
	bool mi = false;
	int k = keyOfName(b.name, mi);
	if (k >= 0) {
		b.key = k;
		b.minor = mi;
		b.keyConf = 1.f;
		b.keyNamed = true;
	}
	else {
		double ch[12];
		chromaOf(b, 90.f, ch);
		float conf = 0.f;
		k = keyOfChroma(ch, mi, conf);
		b.key = k;
		b.minor = mi;
		b.keyConf = conf;
	}
}

/// The stem of a path: its file name without the folder and the extension.
inline std::string stemOf(const std::string& path) {
	size_t s = path.find_last_of("/\\");
	std::string f = s == std::string::npos ? path : path.substr(s + 1);
	size_t d = f.find_last_of('.');
	return d == std::string::npos ? f : f.substr(0, d);
}

/// A slot's buffer from interleaved stereo int16 frames (tests, the resample).
inline SlotBuf* makeBuf(const int16_t* lr, int frames, float rate, const char* name) {
	SlotBuf* b = new SlotBuf;
	b->frames = frames;
	b->rate = rate;
	b->data.assign(static_cast<size_t>(frames + kGuardFrames) * 2u, 0);
	if (lr && frames > 0)
		std::memcpy(b->data.data(), lr, static_cast<size_t>(frames) * 2u * sizeof(int16_t));
	std::snprintf(b->name, sizeof(b->name), "%s", name ? name : "");
	analyse(*b);
	return b;
}

// --- (lot 1212 graine2) AIFF / AIFC: his bank has 558 of them (Wav::read refuses them) -----
inline uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
inline uint16_t be16(const uint8_t* p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
/// AIFF (big-endian PCM 8-32 bits) and AIFC (NONE, twos, sowt, in24, in32,
/// fl32 / FL32 = float) as stereo int16 frames, as Wav::read gives them
/// (`capFrames` at most, `padSeconds` of zeros after; `cut`: the file had more).
inline bool readAiff(const std::string& path, int capFrames, std::vector<int16_t>& out, int& frames, float& rate, float padSeconds, bool* cut, float seconds = 0.f) {
	if (cut)
		*cut = false;
	std::vector<uint8_t> bytes;
	try {
		namespace fs = std::filesystem;
		fs::path p = fs::u8path(path);
		std::error_code ec;
		uintmax_t size = fs::file_size(p, ec);
		if (ec || size < 12)
			return false;
		std::ifstream f(p, std::ios::binary);
		if (!f)
			return false;
		const uintmax_t most = 512ull << 20;
		bytes.resize(static_cast<size_t>(size < most ? size : most));
		f.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
		bytes.resize(static_cast<size_t>(f.gcount() < 0 ? 0 : f.gcount()));
	}
	catch (...) {
		return false;
	}
	// (graine3, point 14) The house's one AIFF reader parses the chunks
	// (grain::AiffIO::header, instruments/SampleIO.hpp: NONE, twos, sowt, in24,
	// in32, fl32); here only the frames go to int16 (the first two channels).
	grain::AiffIO::Info in;
	if (!grain::AiffIO::header(bytes, in))
		return false;
	const int channels = in.channels, per = in.bytesPer;
	int64_t n = std::min<int64_t>(in.commFrames, in.frames());
	if (seconds > 0.f) capFrames = std::min(capFrames, int(seconds * in.rate));
	frames = static_cast<int>(std::min<int64_t>(n, capFrames));
	if (cut && n > capFrames)
		*cut = true;
	rate = static_cast<float>(in.rate);
	const int64_t room = frames + (padSeconds > 0.f ? static_cast<int64_t>(std::ceil(padSeconds * in.rate)) + 4 : 0);
	out.assign(static_cast<size_t>(room) * 2, 0);
	uint8_t q[4];
	for (int i = 0; i < frames; i++)
		for (int c = 0; c < 2; c++) {
			const int sc = c < channels ? c : channels - 1;
			const uint8_t* p = in.pcm + (static_cast<size_t>(i) * channels + sc) * per;
			for (int k = 0; k < per; k++)  // the most significant byte first (sowt: reversed)
				q[k] = in.little ? p[per - 1 - k] : p[k];
			int16_t v;
			if (in.isFloat) {
				uint32_t u = be32(q);
				float x;
				std::memcpy(&x, &u, 4);
				x = !(x >= -1.f) ? (x != x ? 0.f : -1.f) : (x > 1.f ? 1.f : x);
				v = static_cast<int16_t>(x * 32767.f);
			}
			else if (per == 1)
				v = static_cast<int16_t>(static_cast<int8_t>(q[0]) * 256);  // signed in AIFF
			else
				v = static_cast<int16_t>((q[0] << 8) | q[1]);  // the two top bytes (16, 24, 32)
			out[static_cast<size_t>(i) * 2 + c] = v;
		}
	return frames > 0;
}
/// (lot 20) The reader of all that is neither (ReadAny.hpp: CONFLUENCE's), null until the module gives it.
using Decoder = bool (*)(const std::string& path, float seconds, std::vector<int16_t>& out, int& frames, float& rate, bool& cut, std::string& why);
inline std::atomic<Decoder>& decoder() {
	static std::atomic<Decoder> d{nullptr};
	return d;
}
/// A WAV, else an AIFF / AIFC.
inline bool readAudio(const std::string& path, int capFrames, std::vector<int16_t>& out, int& frames, float& rate, float padSeconds, bool* cut, float seconds = 0.f) {
	if (recolte::Wav::read(path, capFrames, out, frames, rate, 0, padSeconds, cut, recolte::Wav::kReadMax, nullptr, seconds))
		return true;
	return readAiff(path, capFrames, out, frames, rate, padSeconds, cut, seconds);
}
/// (graine2) The first `seconds` of a file, not analysed: the preview of Browse.
inline SlotBuf* loadPreview(const std::string& path, float seconds = 12.f) {
	std::vector<int16_t> out;
	int frames = 0;
	float rate = 48000.f;
	if (!readAudio(path, static_cast<int>(seconds * 192000.f), out, frames, rate, static_cast<float>(kGuardFrames) / 8000.f, nullptr, seconds) || frames <= 1) {
		const Decoder d = decoder().load(std::memory_order_acquire);  // (lot 20)
		std::string why;
		bool more = false;
		if (!d || !d(path, seconds, out, frames, rate, more, why) || frames <= 1)
			return nullptr;
	}
	frames = std::min(frames, static_cast<int>(seconds * rate));
	SlotBuf* b = new SlotBuf;
	out.resize(static_cast<size_t>(frames + kGuardFrames) * 2u, 0);
	std::fill(out.begin() + static_cast<std::ptrdiff_t>(frames) * 2, out.end(), int16_t(0));
	b->data.swap(out);
	b->frames = frames;
	b->rate = rate;
	b->path = path;
	std::snprintf(b->name, sizeof(b->name), "%s", stemOf(path).c_str());
	return b;
}

/// Reads and analyses a WAV (graine2: or AIFF) file (any thread but the audio one). Null: not read
/// (`err` says why).
inline SlotBuf* loadFile(const std::string& path, std::string& err) {
	std::vector<int16_t> out;
	int frames = 0;
	float rate = 48000.f;
	bool cut = false;
	// The frames read at most: six minutes at the file's rate (read once to know it: the
	// header is cheap; Wav::read cuts at capFrames and pads `kGuardFrames`).
	const int cap = static_cast<int>(kMaxSeconds * 192000.f);
	if (!readAudio(path, cap, out, frames, rate, static_cast<float>(kGuardFrames) / 8000.f, &cut, kMaxSeconds) || frames <= 1) {
		const Decoder d = decoder().load(std::memory_order_acquire);  // (lot 20)
		if (!d) {
			err = "not a sound file";
			return nullptr;
		}
		if (!d(path, kMaxSeconds, out, frames, rate, cut, err) || frames <= 1) {
			if (err.empty())
				err = "empty";
			return nullptr;
		}
	}
	if (frames > static_cast<int>(kMaxSeconds * rate)) {
		frames = static_cast<int>(kMaxSeconds * rate);
		cut = true;
	}
	SlotBuf* b = new SlotBuf;
	out.resize(static_cast<size_t>(frames + kGuardFrames) * 2u, 0);
	std::fill(out.begin() + static_cast<std::ptrdiff_t>(frames) * 2, out.end(), int16_t(0));
	b->data.swap(out);
	b->frames = frames;
	b->rate = rate;
	b->cut = cut;
	b->path = path;
	std::snprintf(b->name, sizeof(b->name), "%s", stemOf(path).c_str());
	analyse(*b);
	return b;
}

// --- the worker ---------------------------------------------------------------------------------
/// One thread that reads the files asked (UI side: ask()), puts each buffer
/// ready for the audio thread (take(), lock-free), and frees what the audio
/// thread gives back (giveBack(), lock-free). Stopped and joined by its
/// destructor.
/// (graine3) What the loader fills: the eight slots' files, then their layers
/// (index slot + kSlots x layer, layer 1..kLayers-1).
constexpr int kLoadSlots = kSlots * kLayers;
struct Loader {
	static constexpr int kPreviewJob = -2;  // (graine2) a job for the preview, not a slot
	struct Job {
		int slot = 0;
		std::string path;
		uint32_t gen = 0;  // (lot2012 retour) the slot's generation when asked
	};
	std::atomic<SlotBuf*> ready[kLoadSlots];
	// (lot2012 retour) A slot emptied (Delete + slot, an Undo that empties it, Initialize)
	// while a file was still being read for it: that read came in afterwards and filled the
	// slot again, with no path behind it. cancel() moves the slot's generation on; a buffer
	// asked before it is stale() and is thrown away by who takes it.
	std::atomic<uint32_t> gen[kLoadSlots];
	/// Any thread, lock-free: what was asked for `slot` up to now is not wanted any more.
	void cancel(int slot) {
		if (slot >= 0 && slot < kLoadSlots)
			gen[slot].fetch_add(1, std::memory_order_acq_rel);
	}
	/// The audio thread: `b`, taken for `slot`, was asked before a cancel().
	bool stale(int slot, const SlotBuf* b) const { return b->loadGen != gen[slot].load(std::memory_order_acquire); }
	std::atomic<uint32_t> readyMask{0};  // (graine3) bit i: a buffer may wait in ready[i] (the audio thread looks only then)
	std::atomic<SlotBuf*> preview{nullptr};  // (graine2) Browse's preview, ready for the audio thread
	SpscQueue<SlotBuf*, 64> trash;   // the audio thread -> the worker
	std::atomic<int> busy{0};        // jobs asked and not done (the panel says "loading")
	std::atomic<int> failed{-1};     // the last slot that could not be read
	char failText[64] = {};
	struct Failure {
		int first;            // the slot
		std::string second;   // the path
		std::string why;      // (lot 20) in a few words
	};
	std::vector<Failure> failures;  // what could not be read (mutex_), for the UI thread
	std::atomic<uint32_t> cutMask{0};  // (lot 20) bit i: the file of slot i was longer than kMaxSeconds, for the UI thread to say
	void fail(int slot, const std::string& path, const std::string& why = std::string()) {
		{
			std::lock_guard<std::mutex> g(mutex_);
			failures.push_back(Failure{slot, path, why});
		}
		failed.store(slot, std::memory_order_release);
	}
	/// UI thread: the files that could not be read since the last call.
	std::vector<Failure> takeFailures() {
		std::vector<Failure> out;
		if (failed.exchange(-1, std::memory_order_acq_rel) >= 0) {
			std::lock_guard<std::mutex> g(mutex_);
			out.swap(failures);
		}
		return out;
	}

	Loader() {
		for (auto& r : ready)
			r.store(nullptr);
		for (auto& g : gen)
			g.store(0);
	}
	~Loader() {
		{
			std::lock_guard<std::mutex> g(mutex_);
			stop_ = true;
		}
		cv_.notify_all();
		if (thread_.joinable())
			thread_.join();
		for (auto& r : ready)
			delete r.exchange(nullptr);
		delete preview.exchange(nullptr);
		freeTrash();
	}
	/// (graine2) UI thread: the first seconds of `path` read for the preview (the last asked wins).
	void askPreview(const std::string& path) { ask(kPreviewJob, path); }
	/// The audio thread: the preview waiting, or null.
	SlotBuf* takePreview() {
		if (!preview.load(std::memory_order_relaxed))
			return nullptr;
		return preview.exchange(nullptr, std::memory_order_acq_rel);
	}
	/// UI thread: read `path` into `slot`.
	void ask(int slot, const std::string& path) {
		if ((slot < 0 || slot >= kLoadSlots) && slot != kPreviewJob)
			return;
		{
			std::lock_guard<std::mutex> g(mutex_);
			jobs_.push_back(Job{slot, path, slot >= 0 ? gen[slot].load(std::memory_order_acquire) : 0u});
			busy.fetch_add(1);
			if (!thread_.joinable())
				thread_ = std::thread([this] { run(); });
		}
		cv_.notify_all();
	}
	/// Any thread but the audio one: a buffer made elsewhere (the resample).
	void put(int slot, SlotBuf* b, const uint32_t* asked = nullptr) {
		if (slot >= 0 && slot < kLoadSlots) {
			b->loadGen = asked ? *asked : gen[slot].load(std::memory_order_acquire);  // (lot2012 retour)
			delete ready[slot].exchange(b, std::memory_order_acq_rel);
			readyMask.fetch_or(1u << slot, std::memory_order_acq_rel);
		}
		else
			delete b;
	}
	/// The audio thread: the buffer waiting for `slot`, or null.
	SlotBuf* take(int slot) {
		if (!(readyMask.load(std::memory_order_acquire) & (1u << slot)))
			return nullptr;
		readyMask.fetch_and(~(1u << slot), std::memory_order_acq_rel);  // before: a put after it sets it again
		return ready[slot].exchange(nullptr, std::memory_order_acq_rel);
	}
	/// The audio thread: a buffer it no longer reads (freed by the worker, or
	/// by freeTrash on the UI thread). False: the queue is full (keep it).
	bool giveBack(SlotBuf* b) {
		if (!b)
			return true;
		if (!trash.push(b))
			return false;
		cv_.notify_all();  // no lock taken: a spurious wake at worst
		return true;
	}
	/// Any thread but the audio one.
	void freeTrash() {
		std::lock_guard<std::mutex> g(trashMutex_);
		SlotBuf* b = nullptr;
		while (trash.pop(b))
			delete b;
	}
	/// Synchronous (tests, a patch loaded on the UI thread): reads now.
	bool loadNow(int slot, const std::string& path, const uint32_t* asked = nullptr) {
		if (slot == kPreviewJob) {  // (graine2)
			delete preview.exchange(loadPreview(path), std::memory_order_acq_rel);
			return true;
		}
		std::string err;
		SlotBuf* b = loadFile(path, err);
		if (!b) {
			std::snprintf(failText, sizeof(failText), "%s", err.c_str());
			fail(slot, path, err);
			return false;
		}
		if (b->cut)
			cutMask.fetch_or(1u << slot, std::memory_order_acq_rel);
		put(slot, b, asked);
		return true;
	}

private:
	std::mutex mutex_, trashMutex_;
	std::condition_variable cv_;
	std::deque<Job> jobs_;
	bool stop_ = false;
	std::thread thread_;

	void run() {
		while (true) {
			Job job;
			{
				std::unique_lock<std::mutex> lk(mutex_);
				cv_.wait_for(lk, std::chrono::milliseconds(200), [this] { return stop_ || !jobs_.empty(); });
				if (stop_)
					return;
				if (jobs_.empty()) {
					lk.unlock();
					freeTrash();
					continue;
				}
				job = jobs_.front();
				jobs_.pop_front();
				// (graine2) previews asked one after the other (encoder 1 turning): only the last is read.
				while (job.slot == kPreviewJob && !jobs_.empty() && jobs_.front().slot == kPreviewJob) {
					job = jobs_.front();
					jobs_.pop_front();
					busy.fetch_sub(1);
				}
			}
			try {
				loadNow(job.slot, job.path, job.slot >= 0 ? &job.gen : nullptr);
			}
			catch (const std::exception&) {  // (corr 2212) no memory left: said, Rack goes on
				std::snprintf(failText, sizeof(failText), "not enough memory");
				if (job.slot >= 0)
					fail(job.slot, job.path, "not enough memory");
			}
			busy.fetch_sub(1);
			freeTrash();
		}
	}
};

}  // namespace graine
