#pragma once
// RACINE — NEURO (2026-11-17, lot SONS3, synthes): the modern wavetable bass
// of neurofunk and dubstep, a family of the BODY as the others (Bodies.hpp
// runs it as a source: then RACINE's drive, filter and two contours, and the
// SUB of RACINE under it, on its own, as for every family).
//
// RACINE's own (no replica plays it): the WAVETBL family reads the PPG's
// memory, eight-bit waves of 1981 that step from one to the next; NEURO is
// the bass of the 2010s:
//   - eight tables generated here, in code, once (no file): BASIC (sine,
//     triangle, saw, square, narrow pulse), FORMANT (the vowels A E I O U),
//     GROWL (a resonant peak swept up the harmonics of a saw), TALK (a mouth
//     O-A-I, two formants that move together), SYNC (a saw synced 1x to 8x),
//     FOLD (a sine folded), FM (a sine modulated at twice its rate), COMB (a
//     saw through a comb that sweeps: the metallic screech). Each table: 32
//     frames, each band-limited in seven octaves (a mip-map), the frames and
//     the octaves crossfaded while it plays: the position glides, no step, and
//     nothing above Nyquist is ever read;
//   - TONE 1 Position (which frame), TONE 2 Table; the position moves with
//     the LFO of the sound (LFO Dest PWM/TONE, Sync to the tempo: the wobble
//     of the table), the filter contour (native Env>Pos), the cutoff (native
//     Cut>Pos: so WOBBLE, the pressure and the LFO on the cutoff sweep the
//     table with the filter, as a growl patch couples them) and the MOD jacks
//     on Tone 1;
//   - WARP (native): the phase of the cycle bent (the frame read faster on
//     one half, slower on the other), more harmonics, the mip-map follows;
//   - a multiband distortion built in: three bands (LO SPLIT, 2.5 kHz), the
//     low band left clean (a bass stays round in mono under the dirt), the
//     middle (DIST MID) and the top (DIST HI) each through its own curve. The
//     whole source, the reading and the distortion, runs at 4x (core's
//     half-bands), so the dirt does not fold back.
// The SUB stays RACINE's: NEURO is the BODY over the crossover (SUB + CORPS).
//
// Pure C++17, no Rack header. The tables are built once (Bank::get(), on the
// thread that builds the first body: the UI's); nothing is allocated after.
#include "../tr1000/Master.hpp"  // r1000::Svf, the trapezoidal two-pole
#include "../../core/Halfband.hpp"
#include "Params.hpp"
#include "../neurotable/UserTable.hpp"  // (fm_wt) the player's wavetables

#include <cmath>
#include <complex>
#include <cstdint>
#include <memory>
#include <vector>

namespace racine {
namespace neuro {

constexpr int kTables = 8;
constexpr int kFrames = 32;
constexpr int kLevels = 7;    // octaves of the mip-map
constexpr int kHarm0 = 256;   // harmonics of level 0 (then half each level)
constexpr int kLen0 = 1024;   // samples of a frame at level 0 (4x its harmonics)
constexpr const char* kTableSteps = "BASIC|FORMANT|GROWL|TALK|SYNC|FOLD|FM|COMB";
constexpr const char* kTableNames[kTables] = {"BASIC", "FORMANT", "GROWL", "TALK", "SYNC", "FOLD", "FM", "COMB"};

constexpr int levelHarm(int l) { return kHarm0 >> l; }
constexpr int levelLen(int l) { return (kLen0 >> l) < 32 ? 32 : (kLen0 >> l); }
constexpr int levelOffset(int l) { return l <= 0 ? 0 : levelOffset(l - 1) + levelLen(l - 1); }
constexpr int kFrameSize = levelOffset(kLevels);  // the floats of one frame, all its levels
static_assert(kFrameSize == neurotable::kFrameSize && kLevels == neurotable::kLevels && kHarm0 == neurotable::kHarm0 &&
                  kLen0 == neurotable::kLen0 && levelOffset(3) == neurotable::levelOffset(3),
              "a table of the player is laid out as the factory's");

/// A table index from TONE 2 (0..1): eight zones.
inline int tableOf(float x) { return clampi(static_cast<int>(clampf(x, 0.f, 1.f) * (kTables - 0.001f)), 0, kTables - 1); }

/// The bank of the eight tables. Built once.
struct Bank {
	std::vector<float> data;  // [table][frame][level samples...]
	float rms[kTables][kFrames] = {};

	static const Bank& get() {
		static const Bank b;
		return b;
	}
	const float* frame(int t, int f, int level) const {
		return data.data() + (static_cast<size_t>(t) * kFrames + static_cast<size_t>(f)) * kFrameSize + levelOffset(level);
	}

	Bank() {
		data.assign(static_cast<size_t>(kTables) * kFrames * kFrameSize, 0.f);
		std::vector<std::complex<double>> spec(static_cast<size_t>(kHarm0 + 1));
		std::vector<std::complex<double>> work;
		for (int t = 0; t < kTables; t++)
			for (int f = 0; f < kFrames; f++) {
				double x = static_cast<double>(f) / (kFrames - 1);
				spectrum(t, x, spec, work);
				build(t, f, spec, work);
			}
	}

	// --- the radix-2 FFT of the construction (never on the audio thread) ---------------
	static void fft(std::vector<std::complex<double>>& a, bool inverse) {
		const size_t n = a.size();
		for (size_t i = 1, j = 0; i < n; i++) {
			size_t bit = n >> 1;
			for (; j & bit; bit >>= 1)
				j ^= bit;
			j ^= bit;
			if (i < j)
				std::swap(a[i], a[j]);
		}
		for (size_t len = 2; len <= n; len <<= 1) {
			double ang = (inverse ? 2.0 : -2.0) * 3.14159265358979323846 / static_cast<double>(len);
			std::complex<double> wl(std::cos(ang), std::sin(ang));
			for (size_t i = 0; i < n; i += len) {
				std::complex<double> w(1.0);
				for (size_t k = 0; k < len / 2; k++) {
					std::complex<double> u = a[i + k], v = a[i + k + len / 2] * w;
					a[i + k] = u + v;
					a[i + k + len / 2] = u - v;
					w *= wl;
				}
			}
		}
	}

	/// A cycle drawn in time (4096 points), its first kHarm0 harmonics taken.
	template <class F>
	static void fromTime(F&& wave, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		const int n = 4096;
		work.assign(static_cast<size_t>(n), 0.0);
		for (int i = 0; i < n; i++)
			work[static_cast<size_t>(i)] = wave(static_cast<double>(i) / n);
		fft(work, false);
		for (int h = 0; h <= kHarm0; h++)
			spec[static_cast<size_t>(h)] = work[static_cast<size_t>(h)] / static_cast<double>(n);
	}
	/// A spectrum from amplitudes (sine phases: a saw's, its harmonics in phase).
	template <class A>
	static void fromAmps(A&& amp, std::vector<std::complex<double>>& spec) {
		spec[0] = 0.0;
		for (int h = 1; h <= kHarm0; h++)
			spec[static_cast<size_t>(h)] = std::complex<double>(0.0, -0.5 * amp(h));  // amp * sin
	}

	/// Formant gain at a frequency (Hz): three resonances.
	static double formants(double hz, const double* fq, const double* bw, const double* gain) {
		double g = 0.0;
		for (int k = 0; k < 3; k++) {
			double d = (hz - fq[k]) / bw[k];
			g += gain[k] / (1.0 + d * d);
		}
		return g;
	}

	static void spectrum(int t, double x, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		const double kTwoPi = 6.283185307179586;
		switch (t) {
			case 0: {  // BASIC: sine -> triangle -> saw -> square -> pulse 12 %
				double seg = x * 4.0;
				int i = seg >= 4.0 ? 3 : static_cast<int>(seg);
				double fr = seg - i;
				auto wave = [](int w, double p) {
					switch (w) {
						case 0: return std::sin(6.283185307179586 * p);
						case 1: return p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0);
						case 2: return p < 0.5 ? 2.0 * p : 2.0 * p - 2.0;
						case 3: return p < 0.5 ? 1.0 : -1.0;
						default: return p < 0.125 ? 1.0 : -0.142857;
					}
				};
				fromTime([&](double p) { return (1.0 - fr) * wave(i, p) + fr * wave(i + 1, p); }, spec, work);
				break;
			}
			case 1: {  // FORMANT: A E I O U over a saw at 110 Hz
				static const double kF[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {300, 2300, 3000}, {450, 800, 2830}, {325, 700, 2530}};
				static const double kB[3] = {90, 110, 160};
				static const double kG[3] = {1.0, 0.6, 0.25};
				double seg = x * 4.0;
				int i = seg >= 4.0 ? 3 : static_cast<int>(seg);
				double fr = seg - i;
				double fq[3];
				for (int k = 0; k < 3; k++)
					fq[k] = kF[i][k] + (kF[i + 1][k] - kF[i][k]) * fr;
				fromAmps([&](int h) { return (0.08 + formants(110.0 * h, fq, kB, kG)) / std::sqrt(static_cast<double>(h)); }, spec);
				break;
			}
			case 2: {  // GROWL: a resonant peak swept from the 2nd to the 48th harmonic of a saw
				double c = 2.0 * std::pow(24.0, x), w = 0.6 + 0.12 * c;
				fromAmps([&](int h) {
					double d = (h - c) / w;
					return (0.25 + 3.5 / (1.0 + d * d)) / h;
				}, spec);
				break;
			}
			case 3: {  // TALK: the mouth from O to A to I, the formants narrow (more vocal)
				static const double kF[3][3] = {{450, 800, 2830}, {800, 1150, 2900}, {300, 2300, 3000}};
				static const double kB[3] = {55, 70, 120};
				static const double kG[3] = {1.0, 0.9, 0.3};
				double seg = x * 2.0;
				int i = seg >= 2.0 ? 1 : static_cast<int>(seg);
				double fr = seg - i;
				double fq[3];
				for (int k = 0; k < 3; k++)
					fq[k] = kF[i][k] + (kF[i + 1][k] - kF[i][k]) * fr;
				fromAmps([&](int h) { return (0.03 + formants(82.0 * h, fq, kB, kG)) / std::sqrt(static_cast<double>(h)); }, spec);
				break;
			}
			case 4: {  // SYNC: a saw reset by the cycle, at 1x to 8x
				double r = 1.0 + 7.0 * x;
				fromTime([&](double p) {
					double q = r * p;
					q -= std::floor(q);
					return (2.0 * q - 1.0) * (1.0 - 0.5 * p);  // the window of a synced oscillator, its edge softened
				}, spec, work);
				break;
			}
			case 5: {  // FOLD: a sine folded on itself
				double g = 1.0 + 7.0 * x * x;
				fromTime([&](double p) { return std::sin(1.5707963 * g * std::sin(kTwoPi * p)); }, spec, work);
				break;
			}
			case 6: {  // FM: index 0 to 7, the modulator at twice the note
				double index = 7.0 * x;
				fromTime([&](double p) { return std::sin(kTwoPi * p + index * std::sin(2.0 * kTwoPi * p)); }, spec, work);
				break;
			}
			default: {  // COMB: a saw through a comb whose teeth sweep (positive and negative)
				double spacing = 3.0 + 13.0 * x;
				fromAmps([&](int h) { return (0.15 + 0.85 * (0.5 + 0.5 * std::cos(kTwoPi * h / spacing))) / std::pow(static_cast<double>(h), 0.8); }, spec);
				break;
			}
		}
		spec[0] = 0.0;  // no DC
	}

	/// The octaves of one frame from its spectrum, at peak 1 (level 0).
	void build(int t, int f, const std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		float* out = data.data() + (static_cast<size_t>(t) * kFrames + static_cast<size_t>(f)) * kFrameSize;
		double norm = 1.0;
		for (int l = 0; l < kLevels; l++) {
			const int len = levelLen(l), harm = levelHarm(l);
			work.assign(static_cast<size_t>(len), 0.0);
			for (int h = 1; h <= harm && h < len / 2; h++) {
				work[static_cast<size_t>(h)] = spec[static_cast<size_t>(h)];
				work[static_cast<size_t>(len - h)] = std::conj(spec[static_cast<size_t>(h)]);
			}
			fft(work, true);
			if (l == 0) {
				double peak = 1e-9, sum = 0.0;
				for (int i = 0; i < len; i++) {
					peak = std::max(peak, std::fabs(work[static_cast<size_t>(i)].real()));
					sum += work[static_cast<size_t>(i)].real() * work[static_cast<size_t>(i)].real();
				}
				norm = 1.0 / peak;
				rms[t][f] = static_cast<float>(std::sqrt(sum / len) * norm);
			}
			float* dst = out + levelOffset(l);
			for (int i = 0; i < len; i++)
				dst[i] = static_cast<float>(work[static_cast<size_t>(i)].real() * norm);
		}
	}
};

/// The NEURO source: one voice (RACINE is monophonic), run at 4x.
struct Source {
	const Bank* bank = nullptr;
	double phase = 0.0;
	float sr = 48000.f;
	int table = 0, tableNext = 0;
	halfband::Down2<halfband::Hb8> down1;  // 2x -> 1x
	halfband::Down2<halfband::Hb4> down2a, down2b;  // 4x -> 2x
	r1000::Svf lo[2], hi[2], mid;  // the low split a Linkwitz-Riley of the 4th order (flat summed), the upper one, at 4x
	float dcX = 0.f, dcY = 0.f;  // the middle band's curve leans: its DC taken out
	float posSmooth = -1.f;
	float fmWas = 1.f;  // (fm_wt) the FM of the sample before
	// (fm_wt) The table read: the player's (nullptr = the factory's, by TONE 2),
	// and the one it comes from while the two are crossfaded (5 ms).
	const neurotable::Table* cur = nullptr;
	const neurotable::Table* from = nullptr;
	float fade = 0.f;  // 1 .. 0
	bool tableOn = false;  // a first sample has chosen `cur`
	/// The table is still read (the shelf keeps it).
	bool reads(const neurotable::Table* t) const { return t && (cur == t || (fade > 0.f && from == t)); }

	Source() { bank = &Bank::get(); }  // built here, never on the audio thread
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		reset();
	}
	void reset() {
		phase = 0.0;
		down1.reset();
		down2a.reset();
		down2b.reset();
		for (int i = 0; i < 2; i++) {
			lo[i].clear();
			hi[i].clear();
		}
		mid.clear();
		dcX = dcY = 0.f;
		posSmooth = -1.f;
		cur = from = nullptr;  // (fm_wt)
		fade = 0.f;
		tableOn = false;
		fmWas = 1.f;
	}
	void start(bool fixed) {
		if (fixed)
			phase = 0.0;
	}

	/// The frame `fpos` (0..kFrames-1) of table `t` at a phase, between two
	/// octaves of the mip-map (`lv` 0..kLevels-1, continuous).
	float read(int t, float fpos, float lv, float ph) const { return readIn(bank->frame(t, 0, 0), kFrames, fpos, lv, ph); }
	/// (fm_wt) The same in any table: `base` its first frame, `frames` how many.
	static float readIn(const float* base, int frames, float fpos, float lv, float ph) {
		int f0 = clampi(static_cast<int>(fpos), 0, frames - 1);
		int f1 = f0 + 1 < frames ? f0 + 1 : f0;
		float ff = clampf(fpos - static_cast<float>(f0), 0.f, 1.f);
		int l0 = clampi(static_cast<int>(lv), 0, kLevels - 1);
		int l1 = l0 + 1 < kLevels ? l0 + 1 : l0;
		float lf = clampf(lv - static_cast<float>(l0), 0.f, 1.f);
		auto at = [&](int f, int l) {
			const float* w = base + static_cast<size_t>(f) * kFrameSize + levelOffset(l);
			const int len = levelLen(l);
			float x = ph * static_cast<float>(len);
			int i = static_cast<int>(x);
			float fr = x - static_cast<float>(i);
			i &= len - 1;
			float a = w[i], b = w[(i + 1) & (len - 1)];
			return a + (b - a) * fr;
		};
		float a = at(f0, l0), b = f1 != f0 ? at(f1, l0) : a;
		float y0 = a + (b - a) * ff;
		if (lf <= 0.f || l1 == l0)
			return y0;
		float c = at(f0, l1), d = f1 != f0 ? at(f1, l1) : c;
		float y1 = c + (d - c) * ff;
		return y0 + (y1 - y0) * lf;
	}

	/// The curves of the two dirty bands (inputs about +-1). Both smooth (no
	/// corner: their harmonics die fast, what the 4x can hold).
	static float soft(float x) { return x / std::sqrt(1.f + x * x); }
	static float midCurve(float x) {
		// A tube-like lean (an even harmonic), bounded.
		constexpr float kBias = 0.3f;
		return 1.3f * (soft(x + kBias) - 0.287348f);  // soft(kBias)
	}
	static float hiCurve(float x) {
		// Bounded, then folded back past its top (the fizz of a neuro top).
		return 1.2f * std::sin(2.2f * soft(x));
	}

	/// One sample, volts. `hz` the note, `pos` TONE 1 (0..1, the modulations
	/// added), `tableKnob` TONE 2, `envPos` the filter contour times Env>Pos
	/// (added to the position), `warp`, `distMid`, `distHi` 0..1, `split` Hz.
	/// (fm_wt) `user`: the player's table in place of the factory's (TONE 2 then
	/// waits), nullptr = the factory's.
	/// `fm`: the FM of another machine (core/AudioFm.hpp), run at 4x as
	/// the reading is (a straight line from one sample to the next).
	float process(float hz, float pos, float tableKnob, float warp, float distMid, float distHi, float split, float fm = 1.f,
	              const neurotable::Table* user = nullptr) {
		hz = clampf(hz, 5.f, 6000.f);
		pos = clampf(pos, 0.f, 1.f);
		// The position glides over 2 ms (a stepped modulation reads as a click).
		if (posSmooth < 0.f)
			posSmooth = pos;
		posSmooth += (pos - posSmooth) * (1.f - std::exp(-1.f / (0.002f * sr)));
		tableNext = tableOf(tableKnob);
		warp = clampf(warp, 0.f, 0.95f);
		const float sr4 = 4.f * sr;
		const float inc = hz / sr4;
		// The octave of the mip-map: its harmonics stay under 0.45 of the
		// rate at 1x (what the half-bands keep), the warp speeds the reading.
		float speed = 1.f / (1.f - 0.9f * warp);
		// The harder the dirt, the lower the top fed to it (the curves make
		// their own top again): up to two octaves at the top of the knobs.
		float dirt = 1.f + 3.f * std::max(clampf(distMid, 0.f, 1.f), clampf(distHi, 0.f, 1.f));
		float lv = std::log2(std::max(1e-6f, hz * speed * dirt * static_cast<float>(kHarm0) / (0.45f * sr)));
		lv = clampf(lv, 0.f, static_cast<float>(kLevels - 1));
		const float fpos = posSmooth * (kFrames - 1);
		// (fm_wt) Another table: crossfaded over 5 ms (the first sample: at once).
		if (!tableOn) {
			tableOn = true;
			cur = user;
		}
		else if (fade <= 0.f && user != cur) {
			from = cur;
			cur = user;
			fade = 1.f;
		}
		const bool two = fade > 0.f;
		float was = 0.f;
		if (two) {
			was = fade * fade * (3.f - 2.f * fade);
			fade -= 1.f / (0.005f * sr);
		}
		// The bands at 4x. (The 2nd order sections in a row: their phases
		// add as Linkwitz and Riley's, low + high is flat.)
		const float gLo = std::tan(3.14159265f * clampf(split, 40.f, 600.f) / sr4);
		const float gMid = std::tan(3.14159265f * 2500.f / sr4);
		const float gainMid = std::exp2(5.3f * clampf(distMid, 0.f, 1.f));  // up to 32 dB
		const float gainHi = std::exp2(4.6f * clampf(distHi, 0.f, 1.f));   // up to 28 dB
		// What the curves add in level, taken back (about: by the gain's root).
		const float backMid = 1.f / (0.6f + 0.4f * std::sqrt(gainMid));
		const float backHi = 1.f / (0.6f + 0.4f * std::sqrt(gainHi));
		const float dcA = 1.f - 2.f * 3.14159265f * 10.f / sr4;
		const float wetMid = std::min(1.f, 3.f * clampf(distMid, 0.f, 1.f)), wetHi = std::min(1.f, 3.f * clampf(distHi, 0.f, 1.f));
		float y4[4];
		const bool fmOn = fm != 1.f || fmWas != 1.f;
		const float fmFrom = fmWas;
		fmWas = fm;
		for (int k = 0; k < 4; k++) {
			phase += fmOn ? inc * (fmFrom + (fm - fmFrom) * 0.25f * static_cast<float>(k + 1)) : inc;
			if (phase >= 1.0) {
				phase -= std::floor(phase);
				table = tableNext;  // a table changes at the start of a cycle: no click
			}
			float ph = static_cast<float>(phase);
			if (warp > 0.f) {
				// The bend of the phase: monotonic (|w| < 1), the cycle kept.
				ph -= warp * 0.159154943f * std::sin(6.2831853f * ph);
				ph -= std::floor(ph);
			}
			float x = cur ? readIn(cur->base(), cur->frames, posSmooth * static_cast<float>(cur->frames - 1), lv, ph) : read(table, fpos, lv, ph);
			if (two) {
				const float y = from ? readIn(from->base(), from->frames, posSmooth * static_cast<float>(from->frames - 1), lv, ph) : read(table, fpos, lv, ph);
				x += (y - x) * was;
			}
			// The low band apart by 24 dB an octave each way (what the curves
			// see of the fundamental of a bass is 45 dB down two octaves under
			// the split): it stays clean.
			lo[0].step(x, gLo, 1.41421356f);
			lo[1].step(lo[0].low, gLo, 1.41421356f);
			hi[0].step(x, gLo, 1.41421356f);
			hi[1].step(hi[0].high, gLo, 1.41421356f);
			float low = lo[1].low;
			float rest = hi[1].high;
			mid.step(rest, gMid, 1.41421356f);
			float m = mid.low, h = rest - m;
			// At 0 a band goes through untouched; its curve comes in over the
			// first third of the knob.
			float md = m + (midCurve(m * gainMid) * backMid - m) * wetMid;
			float hd = h + (hiCurve(h * gainHi) * backHi - h) * wetHi;
			// The middle band's lean leaves a DC: taken out at 10 Hz.
			float dirty = md + hd;
			float dc = dirty - dcX + dcA * dcY;
			dcX = dirty;
			dcY = dc;
			y4[k] = low + dc;
		}
		if (two && fade <= 0.f) {
			fade = 0.f;
			from = nullptr;
		}
		float a = down2a.process(y4[0], y4[1]);
		float b = down2b.process(y4[2], y4[3]);
		return 4.f * down1.process(a, b);
	}
};

}  // namespace neuro
}  // namespace racine
