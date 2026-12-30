#pragma once
// (v3 POLLEN, 2026-11-23) GRAINS — POLLEN's engine (and CANOPEE's 30th): a
// granular synthesizer played on the pads, after the Tasty Chips GR-1 (a cloud
// of grains a key, its pitch from the key) and the Arbhar of BRUME (the
// grains' laws: each grain takes its position, length, pitch, direction and
// window when it starts and keeps them; the cloud's loudness held as it
// thickens). Pure C++17, no Rack header; the buffers are allocated with the
// engine (the UI thread), never after.
//
// WHAT IT EATS (FROM). SEED = one of nine sounds of the house, made once when
// the plugin starts (VOICE: the talking voice of SOURCE counting, CHOIR,
// BELLS, STRINGS, GLASS, WIND, METAL, PLUCK, BEATS); a MACHINE of the rack
// (FORET ... SPORE) or VOX IN (ORAGE's microphone jack), without a cable: the
// voice bus (vox::Feed) is recorded without end into eight seconds of memory
// and the grains are read behind the head (POSITION 0 = now, 1 = eight
// seconds ago), until FREEZE: the memory stops, the cloud is frozen (the
// "nuage figé"), and it is kept with the patch; FILE = a WAV loaded from the
// module's menu (kept with the patch too).
//
// THE CLOUD. Each key held is a cloud (eight at most), its grains at the key's
// pitch (C4 = the sound as it is) plus PITCH. POSITION where in the sound (the
// touch strip in POLLEN), SPRAY how far around it, SIZE 5 ms .. 1 s, DENSITY
// 1.5 .. 180 grains a second (the pressure of the pad thickens its cloud and
// shortens its grains), JITTER a random pitch, OCTAVE the chance of a grain an
// octave up (the shimmer), REVERSE the chance of a grain backwards, SHAPE the
// window (smooth .. flat .. struck), SCAN the position walking by itself,
// DRIFT a slow wave on it, SYNC the grains on Core's 1/8, 1/16 or 1/32
// instead of free time, SPREAD left and right; a low-pass (CUTOFF, RESO), an
// envelope a key. Sixty-four grains at once at most, shared by the clouds.
//
// THE GESTURES (POLLEN's top row, held; Shift = it stays): FREEZE, SWARM (the
// densest), DUST (tiny grains, many), STRETCH (long grains, the position
// crawling: a time stretch), REVERSE, SHIMMER (octaves up, wide), SCATTER
// (everywhere, out of tune), STUTTER (the position held, a grain each 1/16).
//
// (lot 0312, nappes) MODE = STRETCH (the STRETCH page; Stretch.hpp): no grains,
// what FROM gives stretched FACTOR times (x8 .. x50) into a pad, Paulstretch's
// way; WINDOW its length, SMEAR its phases thrown (the sound's .. random),
// POSITION where the head reads (the strip), each key the pad at its pitch.
// Held: FREEZE stops the head (the pad held still), REVERSE runs it backwards,
// STRETCH makes it x50, SCATTER throws every phase; the others act on grains.
#include "VoxHost.hpp"
#include "Voix.hpp"
#include "Stretch.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace pollen {

using ownpoly::clamp01;
using ownpoly::clampf;

// --- the seeds: nine sounds of the house, made once ---------------------------------------------
constexpr int kSeeds = 9;
constexpr const char* kSeedSteps = "VOICE|CHOIR|BELLS|STRINGS|GLASS|WIND|METAL|PLUCK|BEATS";
constexpr float kSeedRate = 48000.f;
constexpr int kSeedFrames = 4 * 48000;

struct SeedBank {
	std::vector<int16_t> s[kSeeds];
	/// (lot 26) The same at a half, a quarter and an eighth of the rate, for the grains that go up.
	static constexpr int kHalves = 3;
	std::vector<int16_t> half[kSeeds][kHalves];
	static void halve(const std::vector<int16_t>& in, std::vector<int16_t>& out) {
		constexpr int kSide = 15;
		static const struct Fir {  // a windowed sinc at a quarter of the rate
			float h[kSide + 1];
			Fir() {
				float sum = 0.f;
				for (int k = 0; k <= kSide; k++) {
					const float x = 1.5707963f * static_cast<float>(k), w = 0.42f + 0.5f * std::cos(3.1415927f * k / (kSide + 1.f)) + 0.08f * std::cos(6.2831853f * k / (kSide + 1.f));
					h[k] = w * (k ? std::sin(x) / x : 1.f);
					sum += k ? 2.f * h[k] : h[k];
				}
				for (float& c : h)
					c /= sum;
			}
		} fir;
		const int n = static_cast<int>(in.size());
		out.resize(static_cast<size_t>(n / 2));
		for (int i = 0; i < n / 2; i++) {
			float y = fir.h[0] * in[static_cast<size_t>(2 * i)];
			for (int k = 1; k <= kSide; k++)
				y += fir.h[k] * static_cast<float>(in[static_cast<size_t>((2 * i + k) % n)] + in[static_cast<size_t>((2 * i - k + n) % n)]);
			out[static_cast<size_t>(i)] = static_cast<int16_t>(std::lround(y > 32767.f ? 32767.f : (y < -32767.f ? -32767.f : y)));
		}
	}
	static float rnd(uint32_t& x) {
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		return static_cast<float>(x) * (2.f / 4294967295.f) - 1.f;
	}
	/// Each seed at the same loudness (0.22 RMS), its peaks rounded under full scale.
	static void store(std::vector<int16_t>& out, std::vector<float>& f) {
		double e = 0.0;
		for (float v : f)
			e += static_cast<double>(v) * v;
		float rms = static_cast<float>(std::sqrt(e / (f.empty() ? 1.0 : static_cast<double>(f.size())))) + 1e-9f;
		float g = 0.22f / rms;
		out.resize(f.size());
		for (size_t i = 0; i < f.size(); i++)
			out[i] = static_cast<int16_t>(std::lround(std::tanh(f[i] * g) * 32767.f));
	}
	SeedBank() {
		const float sr = kSeedRate, c3 = 130.8128f, c4 = 261.6256f;
		const int n = kSeedFrames;
		const float tp = 6.28318530718f;
		std::vector<float> f(static_cast<size_t>(n));
		uint32_t x = 0x7A3B9C1Du;
		// VOICE: the talking voice counting, on C3.
		{
			voix::Talker t;
			t.setSampleRate(sr);
			t.pitchHz = c3;
			t.buzz = 0.6f;
			const char* words[6] = {"ONE", "TWO", "THREE", "FOUR", "AAH", "OOH"};
			int w = 0;
			for (int i = 0; i < n; i++) {
				if (!t.busy() && w < 6 && i >= w * n / 6)
					t.say(voix::wordIndex(words[w++]));
				f[static_cast<size_t>(i)] = t.next();
			}
			store(s[0], f);
		}
		// CHOIR: C3 and C4 saws through formants walking A > O > U > E.
		{
			voix::Reso r1, r2, r3;
			float ph1 = 0.f, ph2 = 0.f, ph3 = 0.f;
			const float vow[4][3] = {{730, 1090, 2440}, {570, 840, 2410}, {300, 870, 2240}, {530, 1840, 2480}};
			for (int i = 0; i < n; i++) {
				float t = static_cast<float>(i) / n * 4.f;
				int a = static_cast<int>(t) % 4, b = (a + 1) % 4;
				float u = t - std::floor(t);
				if ((i & 15) == 0) {
					r1.set(vow[a][0] + (vow[b][0] - vow[a][0]) * u, 80.f, sr);
					r2.set(vow[a][1] + (vow[b][1] - vow[a][1]) * u, 110.f, sr);
					r3.set(vow[a][2] + (vow[b][2] - vow[a][2]) * u, 170.f, sr);
				}
				float vib = 1.f + 0.004f * std::sin(tp * 5.2f * i / sr);
				ph1 += c3 * vib / sr;
				ph2 += c4 * 1.003f * vib / sr;
				ph3 += c3 * 0.997f / sr;
				ph1 -= std::floor(ph1);
				ph2 -= std::floor(ph2);
				ph3 -= std::floor(ph3);
				float src = (2.f * ph1 - 1.f) + 0.7f * (2.f * ph2 - 1.f) + 0.8f * (2.f * ph3 - 1.f) + 0.05f * rnd(x);
				f[static_cast<size_t>(i)] = r3.step(r2.step(r1.step(src)));
			}
			store(s[1], f);
		}
		// BELLS: struck bars on C4 and C5 (the free bar's partials), every half second.
		{
			const float part[5] = {1.f, 2.756f, 5.404f, 8.933f, 13.34f};
			const float dec[5] = {1.6f, 0.9f, 0.5f, 0.3f, 0.2f};
			for (int i = 0; i < n; i++)
				f[static_cast<size_t>(i)] = 0.f;
			for (int k = 0; k < 8; k++) {
				int at = k * n / 8;
				float base = (k % 3 == 2) ? c4 * 2.f : c4;
				const int end = at + static_cast<int>(1.6f * sr) < n ? at + static_cast<int>(1.6f * sr) : n;  // rung out by then
				for (int i = at; i < end; i++) {
					float t = static_cast<float>(i - at) / sr;
					float y = 0.f;
					for (int p = 0; p < 5; p++)
						y += std::sin(tp * base * part[p] * t) * std::exp(-t / dec[p]) / (1.f + p);
					if (t > 1.2f)
						y *= (1.6f - t) / 0.4f;  // faded out, no click
					f[static_cast<size_t>(i)] += y;
				}
			}
			store(s[2], f);
		}
		// STRINGS: six detuned saws on C3 (and C4), swelling, low-passed.
		{
			float ph[6] = {0.f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f};
			const float det[6] = {0.993f, 0.997f, 1.f, 1.003f, 1.007f, 2.002f};
			float lp = 0.f, lp2 = 0.f;
			for (int i = 0; i < n; i++) {
				float y = 0.f;
				for (int v = 0; v < 6; v++) {
					ph[v] += c3 * det[v] / sr;
					ph[v] -= std::floor(ph[v]);
					y += 2.f * ph[v] - 1.f;
				}
				float sw = 0.5f + 0.5f * std::sin(tp * 0.35f * i / sr);
				float c = 0.02f + 0.08f * sw;
				lp += c * (y - lp);
				lp2 += c * (lp - lp2);
				f[static_cast<size_t>(i)] = lp2;
			}
			store(s[3], f);
		}
		// GLASS: the first harmonics of C4 as sines, each breathing at its own rate.
		{
			for (int i = 0; i < n; i++) {
				float t = static_cast<float>(i) / sr, y = 0.f;
				for (int h = 1; h <= 6; h++)
					y += std::sin(tp * c4 * h * t) * (0.5f + 0.5f * std::sin(tp * (0.13f * h + 0.07f) * t + h)) / h;
				f[static_cast<size_t>(i)] = y;
			}
			store(s[4], f);
		}
		// WIND: noise through a band pass that sweeps, gusts.
		{
			voix::Band bp;
			for (int i = 0; i < n; i++) {
				if ((i & 31) == 0) {
					float t = static_cast<float>(i) / sr;
					bp.set(500.f * std::exp2(2.5f * (0.5f + 0.5f * std::sin(tp * 0.31f * t) * std::sin(tp * 0.13f * t))), 300.f, sr);
				}
				float g = 0.4f + 0.6f * (0.5f + 0.5f * std::sin(tp * 0.7f * i / sr));
				f[static_cast<size_t>(i)] = g * bp.step(rnd(x));
			}
			store(s[5], f);
		}
		// METAL: six inharmonic resonators on C3, scraped by noise, struck twice.
		{
			voix::Reso r[6];
			const float ratio[6] = {1.f, 1.59f, 2.14f, 2.83f, 3.47f, 4.21f};
			for (int k = 0; k < 6; k++)
				r[k].set(c3 * 2.f * ratio[k], 3.f + k, sr);
			for (int i = 0; i < n; i++) {
				float t = static_cast<float>(i) / sr;
				float scrape = 0.02f * rnd(x) * (0.5f + 0.5f * std::sin(tp * 0.5f * t));
				float hit = (i == n / 4 || i == 5 * n / 8) ? 1.f : 0.f;
				float y = 0.f;
				for (int k = 0; k < 6; k++)
					y += r[k].step(scrape + hit) * (k & 1 ? -1.f : 1.f);
				f[static_cast<size_t>(i)] = y;
			}
			store(s[6], f);
		}
		// PLUCK: Karplus-Strong on C3, C4, G3, C3 again.
		{
			std::vector<float> line(2048, 0.f);
			const float notes[8] = {c3, c4, c3 * 1.4983f, c3, c4, c3 * 1.4983f, c4 * 2.f, c3};
			int len = 1, w = 0;
			float last = 0.f;
			for (int i = 0; i < n; i++) {
				if (i % (n / 8) == 0) {
					len = static_cast<int>(sr / notes[(i / (n / 8)) % 8]);
					for (int k = 0; k < len; k++)
						line[static_cast<size_t>(k)] = rnd(x);
					w = 0;
				}
				float y = line[static_cast<size_t>(w)];
				int nx = (w + 1) % len;
				line[static_cast<size_t>(w)] = 0.996f * 0.5f * (y + line[static_cast<size_t>(nx)]);
				w = nx;
				last += 0.5f * (y - last);
				f[static_cast<size_t>(i)] = last;
			}
			store(s[7], f);
		}
		// BEATS: a kick, a clap, hats, 120 bpm, two bars.
		{
			for (int i = 0; i < n; i++)
				f[static_cast<size_t>(i)] = 0.f;
			const int step = static_cast<int>(sr * 60.f / 120.f / 4.f);  // a sixteenth
			for (int st = 0; st * step < n; st++) {
				int at = st * step;
				for (int i = at; i < n && i < at + step * 4; i++) {
					float t = static_cast<float>(i - at) / sr;
					float y = 0.f;
					if (st % 4 == 0)  // the kick
						y += std::sin(tp * (50.f * t + 6.f * (1.f - std::exp(-t * 30.f)))) * std::exp(-t * 7.f);
					if (st % 8 == 4 && t < 0.2f)  // the clap
						y += 0.5f * rnd(x) * std::exp(-t * 25.f);
					if (st % 2 == 1 && t < 0.05f)  // the hat
						y += 0.25f * rnd(x) * std::exp(-t * 90.f) * (rnd(x) > 0.f ? 1.f : -1.f);
					f[static_cast<size_t>(i)] += y;
				}
			}
			store(s[8], f);
		}
		for (int k = 0; k < kSeeds; k++) {
			for (int h = 0; h < kHalves; h++)
				halve(h ? half[k][h - 1] : s[k], half[k][h]);
			for (int b = 0; b < kPlaces; b++) {
				double e = 0.0;
				const int from = b * n / kPlaces, to = (b + 1) * n / kPlaces;
				for (int i = from; i < to; i++)
					e += static_cast<double>(s[k][i]) * s[k][i];
				level[k][b] = static_cast<float>(std::sqrt(e / (to - from)) / 32767.0);
			}
		}
	}
	/// (lot 26) The place nearest to `pos` where the seed sounds: VOICE is silent between its words, and a GEN that fell
	/// there came 18 dB under the others.
	static constexpr int kPlaces = 240;
	float level[kSeeds][kPlaces] = {};
	float sounding(int seed, float pos) const {
		const int at = static_cast<int>(clampf(pos, 0.f, 0.999f) * kPlaces);
		for (int d = 0; d < kPlaces; d++)
			for (int side = -1; side < 2; side += 2) {
				const int b = at + side * d;
				// 0.11: half of the seed's own. The two places after it too: a word that ends there is a silence.
				if (b >= 0 && b + 2 < kPlaces && level[seed][b] > 0.11f && level[seed][b + 1] > 0.11f && level[seed][b + 2] > 0.11f)
					return d ? (static_cast<float>(b) + 0.5f) / kPlaces : pos;
			}
		return pos;
	}
	bool silent(int seed, float pos) const { return level[seed][static_cast<int>(clampf(pos, 0.f, 0.999f) * kPlaces)] < 0.004f; }
	/// (lot 26) It is silent somewhere (VOICE between its words): stretched x8 to x50, a hole lasts for bars.
	bool holes(int seed) const {
		for (int b = 0; b + 1 < kPlaces; b++)
			if (level[seed][b] < 0.004f && level[seed][b + 1] < 0.004f)
				return true;
		return false;
	}
	static const SeedBank& get() {
		static const SeedBank b;
		return b;
	}
};

// --- the window ----------------------------------------------------------------------------------
struct WindowTable {
	static constexpr int kN = 512;
	float hann[kN + 1];
	WindowTable() {
		for (int i = 0; i <= kN; i++)
			hann[i] = 0.5f - 0.5f * std::cos(3.14159265f * static_cast<float>(i) / kN);  // 0 .. 1, a half cosine rise
	}
	static const WindowTable& get() {
		static const WindowTable t;
		return t;
	}
	/// The rise 0..1 at u (0..1).
	float rise(float u) const {
		u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
		float x = u * kN;
		int i = static_cast<int>(x);
		if (i >= kN)
			return 1.f;
		return hann[i] + (hann[i + 1] - hann[i]) * (x - i);
	}
};

/// (lot 26) How a grain reads its source: four points when it goes down or stays; when it goes up, the
/// source is first cut at what the output can hold (a windowed sinc two periods a side). Two points
/// before: a grain two octaves up folded all its top back under its note.
struct Kernel {
	static constexpr int kOver = 128;
	float h[2 * kOver + 2];
	Kernel() {
		for (int i = 0; i < 2 * kOver + 2; i++) {
			const float x = static_cast<float>(i) / kOver, c = x < 2.f ? std::cos(0.7853982f * x) : 0.f;
			h[i] = c * c * (i ? std::sin(3.14159265f * x) / (3.14159265f * x) : 1.f);
		}
	}
	static const Kernel& get() {
		static const Kernel k;
		return k;
	}
	float at(float x) const {
		x = x * kOver;
		const int i = static_cast<int>(x);
		return i >= 2 * kOver ? 0.f : h[i] + (h[i + 1] - h[i]) * (x - static_cast<float>(i));
	}
	static float cubic(float a, float b, float c, float d, float f) {
		return b + 0.5f * f * (c - a + f * (2.f * a - 5.f * b + 4.f * c - d + f * (3.f * (b - c) + d - a)));
	}
};

enum Param {
	P_POS, P_SPRAY, P_SIZE, P_DENSITY, P_PITCH, P_JITTER, P_OCTAVE, P_REVERSE,
	P_FROM, P_SEED, P_FREEZE, P_INGAIN, P_SCAN, P_DRIFTRT, P_DRIFT, P_SYNC,
	P_SHAPE, P_SPREAD, P_CUTOFF, P_RESO, P_TUNE, P_LEVEL,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE,
	P_MODE, P_FACTOR, P_WINDOW, P_SMEAR,  // (lot 0312) STRETCH, after the others: the ids of before stay
	P_COUNT
};
enum Mode { MODE_GRAINS, MODE_STRETCH };
constexpr int kFromSeed = 0, kFromFile = 11;
constexpr int kVoices = 8;
constexpr int kGrains = 80;
constexpr int kShared = 64;  // (lot 26) the keys share these; the others for the chord that comes while one goes
constexpr int kMemSeconds = 8;
constexpr int kMemFrames = kMemSeconds * 192000;  // file limit, not a reservation
inline int framesFor(float rate) {
	return std::max(1, int(kMemSeconds * (rate > 1000.f ? rate : 48000.f)));
}

struct Grain {
	bool on = false;
	double pos = 0.0;  // in frames of its source
	float inc = 1.f;
	int len = 1, age = 0;
	float gl = 1.f, gr = 1.f;  // its pan and level
	float attackFrac = 0.5f;   // the window
	float shape = 0.f;
	int8_t seed = -1;          // a seed's, or -1 = the memory
	int8_t voice = 0;
	float vel = 1.f;   // (lot 26) of the strike it was born under
	float left = 0.f;  // (lot 26) over 0: its key is gone and its voice plays another; it fades from there, alone
};
struct Voice {
	int key = -1;
	float vel = 1.f, press = 0.f;
	ownpoly::Adsr amp;
	float countdown = 0.f;
	bool owed = false;  // (lot 26) SYNC: struck, no grain yet
	float ampNow = 0.f;
	float shPh = 0.5f;  // (lot 0312) STRETCH: its pitch shifter's crossfade, 0..1 (0.5: one head, C4)
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kFromSteps = "SEED|FORET|RACINE|CANOPEE|CHANT|ROSEE|BRUME|ORAGE|RECOLTE|SPORE|VOX IN|FILE";
	static constexpr const char* kSyncSteps = "FREE|1/8|1/16|1/32";
	static constexpr const char* kOnOff = "OFF|ON";
	static constexpr const char* kModeSteps = "GRAINS|STRETCH";
	static constexpr const char* kWindowSteps = "43ms|85ms|171ms|341ms";  // 2048 .. 16384 points at 48 kHz
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Position", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Spray", 0.f, 1.f, 0.1f, false, core::DEV_PERCENT, nullptr},
		{"Size", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"Density", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"Pitch", -24.f, 24.f, 0.f, true, core::DEV_NUMBER, nullptr},
		{"Jitter", 0.f, 1.f, 0.05f, false, core::DEV_PERCENT, nullptr},
		{"Octave", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Reverse", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"From", 0.f, 11.f, 0.f, true, core::DEV_SWITCH, kFromSteps},
		{"Seed", 0.f, 8.f, 1.f, true, core::DEV_SWITCH, kSeedSteps},
		{"Freeze", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, kOnOff},
		{"In Gain", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Scan", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"DriftRt", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Drift", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Sync", 0.f, 3.f, 0.f, true, core::DEV_SWITCH, kSyncSteps},
		{"Shape", 0.f, 1.f, 0.25f, false, core::DEV_DIAL, nullptr},
		{"Spread", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"Cutoff", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Reso", 0.f, 1.f, 0.1f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.9f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		// (lot 0312) STRETCH
		{"Mode", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, kModeSteps},
		{"Factor", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Window", 0.f, 3.f, 2.f, true, core::DEV_SWITCH, kWindowSteps},
		{"Smear", 0.f, 1.f, 0.8f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 5;
	static constexpr const char* kPageNames[kPages] = {"CLOUD", "SOURCE", "GRAIN", "AMP", "STRETCH"};
	static constexpr int kPageParams[kPages][8] = {
		{P_POS, P_SPRAY, P_SIZE, P_DENSITY, P_PITCH, P_JITTER, P_OCTAVE, P_REVERSE},
		{P_FROM, P_SEED, P_FREEZE, P_INGAIN, P_SCAN, P_DRIFTRT, P_DRIFT, P_SYNC},
		{P_SHAPE, P_SPREAD, P_CUTOFF, P_RESO, P_TUNE, P_LEVEL, -1, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, -1, -1, -1, -1},
		{P_MODE, P_FACTOR, P_WINDOW, P_SMEAR, -1, -1, -1, -1},
	};
	static constexpr int kFirst[8] = {P_POS, P_SIZE, P_DENSITY, P_SPRAY, P_PITCH, P_SCAN, P_SHAPE, P_SEED};
	/// (lot 0312) The first page in STRETCH (PollenHost::firstParam): MODE where it is to go back.
	static constexpr int kFirstStretch[8] = {P_FACTOR, P_WINDOW, P_SMEAR, P_POS, P_PITCH, P_SPREAD, P_MODE, P_SEED};
	// FROM and FILE stay what the hand chose (a GEN or a factory sound does not
	// cut the machine it eats); the tuning too. (lot 0312) And the MODE: STRETCH
	// chosen stays STRETCH (GEN draws its pad); GRAINS may be drawn to STRETCH.
	static constexpr int kKeep[4] = {P_TUNE, P_FROM, P_MODE, -1};
	static constexpr const char* kHint = "a cloud a key  strip = POSITION  pressure = denser  top row = gestures";
	static constexpr const char* kPressWhat = "each key: its cloud denser, its grains shorter";
	static constexpr bool kPerVoice = true;
	static constexpr int kStripParam = P_POS;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Pollen Choir", {{P_SEED, 1}, {P_POS, 0.4f}, {P_SIZE, 0.62f}, {P_DENSITY, 0.6f}, {P_SPRAY, 0.15f}, {P_ATTACK, 0.45f}, {P_RELEASE, 0.65f}}},
		{"Glass Cloud", {{P_SEED, 4}, {P_SIZE, 0.7f}, {P_DENSITY, 0.55f}, {P_SPRAY, 0.4f}, {P_OCTAVE, 0.3f}, {P_SPREAD, 0.9f}, {P_ATTACK, 0.55f}, {P_RELEASE, 0.75f}, {P_LEVEL, 0.3f}}},
		{"Bell Dust", {{P_SEED, 2}, {P_SIZE, 0.2f}, {P_DENSITY, 0.8f}, {P_SPRAY, 0.6f}, {P_SHAPE, 0.8f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.6f}}},
		{"Stretch Str", {{P_SEED, 3}, {P_SIZE, 0.8f}, {P_DENSITY, 0.5f}, {P_SCAN, 0.08f}, {P_SPRAY, 0.03f}, {P_ATTACK, 0.6f}, {P_RELEASE, 0.75f}, {P_LEVEL, 0.45f}}},
		{"Robot Swarm", {{P_SEED, 0}, {P_SIZE, 0.35f}, {P_DENSITY, 0.75f}, {P_SPRAY, 0.5f}, {P_JITTER, 0.15f}, {P_SYNC, 2}, {P_LEVEL, 0.3f}}},  // (v6) synced clouds driven now: LEVEL down
		{"Wind Haze", {{P_SEED, 5}, {P_SIZE, 0.75f}, {P_DENSITY, 0.7f}, {P_SPRAY, 0.8f}, {P_CUTOFF, 0.6f}, {P_ATTACK, 0.7f}, {P_RELEASE, 0.8f}}},
		{"Metal Tide", {{P_SEED, 6}, {P_SIZE, 0.5f}, {P_DENSITY, 0.6f}, {P_SCAN, -0.1f}, {P_REVERSE, 0.4f}, {P_RESO, 0.4f}, {P_CUTOFF, 0.6f}}},
		{"Beat Chop", {{P_SEED, 8}, {P_SIZE, 0.3f}, {P_DENSITY, 0.4f}, {P_SYNC, 2}, {P_SHAPE, 0.7f}, {P_SPRAY, 0.25f}, {P_ATTACK, 0.f}, {P_RELEASE, 0.3f}, {P_LEVEL, 0.3f}}},  // (v6) idem
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	int genStyle = -1;
	int drawLaw = 1;  // (lot 26) law 17: every style its cloud
	bool drawnStretch = false;  // the STRETCH on is GEN's, not the hand's: the next GEN may leave it
	const SeedBank& bank = SeedBank::get();
	const WindowTable& win = WindowTable::get();
	const Kernel& kernel = Kernel::get();
	// The memory: what From eats, recorded without end (or a file loaded).
	std::vector<int16_t> mem;  // interleaved L R, eight seconds at the stream rate
	int write = 0, filled = 0;
	int ringFrames = kMemSeconds * 48000;
	float captureRate = 48000.f;
	void captureAt(float rate) {
		captureRate = rate;
		ringFrames = std::min(int(mem.size() / 2), std::max(filled, framesFor(rate)));
	}
	bool fileLoaded = false;
	int fileFrames = 0;
	float fileRate = 48000.f;
	uint32_t memVersion = 0;  // changes when the memory's content changes (save with the patch)
	vox::Feed feed;
	vox::Clock clock;
	Voice voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	Grain grain[kGrains];
	ownpoly::Rng rng;
	uint8_t gest = 0;
	float bendSemi = 0.f;
	double scanOff = 0.0;
	// (parnote) the sources per note, a cloud a key: what its next grains read, its pitch and loudness
	ownpoly::VoiceMod vm;
	bool noteParam(int p) const {
		if (p == ownpoly::VP_PITCH || p == ownpoly::VP_GAIN || p == P_TUNE || p == P_PITCH || p == P_LEVEL)
			return true;
		if (iv(P_MODE) == MODE_STRETCH)  // one stream for every key
			return false;
		return p == ownpoly::VP_PAN || p == P_POS || p == P_SPRAY || p == P_SIZE || (p == P_DENSITY && iv(P_SYNC) == 0) || p == P_JITTER ||
		       p == P_OCTAVE || p == P_REVERSE || p == P_SHAPE || p == P_SPREAD;
	}
	/// A param (0..1) as voice `i` reads it.
	float mine(int i, int p) const { return vm.noteMask ? clamp01(v[p] + vm.offset(i, p)) : clamp01(v[p]); }
	float driftPh = 0.f;
	float stutterPos = -1.f;
	int slowCount = 0;
	float aC = 0.f, dC = 0.f, sus = 0.f, rC = 0.f, leftC = 0.999f;
	ownpoly::Svf fl, fr;
	float fg = 0.5f, fk = 1.f;
	float outGain = 1.f;
	float inGain = 1.f;
	bool frozenNow = false;
	// (v6 textures) FROM a machine absent or silent, VOX IN with no microphone,
	// FILE empty: the cloud fell silent (and GEN kept FROM). Now, once the memory
	// holds nothing that sounds (no signal for 2 s, and for as long as the
	// memory reaches back), the grains read the style's seed (SEED's when no
	// style), "NO>SEED" on FROM; the memory starts again empty and the
	// machine's grains come back once it holds half a second of its signal.
	bool fallback = false;
	static constexpr float kSyncFloor = 0.06f;  // (v6) see startGrain
	static constexpr float kSyncDrive = 6.f;    // (v6) see process
	float syncDrive = 1.f;
	// (v10) How thin the synced cloud is (1: the few short grains the drive is
	// for, 0: a cloud as dense as a free one). The drive went on a dense cloud
	// too: SYNC 1/32 on a long-grained cloud was +6.1 LU (+7.8 dB of makeup).
	float syncThin = 1.f;
	int activeVoices = 0;
	// (lot 0312) STRETCH: the stream, the head (0..1 added to POSITION), where its window reads.
	Stretch stream;
	double sPos = 0.0;
	bool stretchOn = false;
	int stSeed = -1, stFrames = 0;
	bool stFile = false;
	static constexpr float kStretchGain = 0.56f;  // the stream against the grains' sum (GEN AMBIENT's pads near -22 dB)
	int quiet = 0;      // samples in a row without signal (FROM a machine)
	float inPeak = 0.f; // the input's peak, falling
	static constexpr float kSignal = 0.003f;  // V: under it, nothing
	int fallbackSeed() const {
		if (genStyle >= 0)
			return recipe(genStyle, drawLaw).seeds[0];
		return iv(P_SEED);
	}

	Engine() : mem(static_cast<size_t>(2 * framesFor(48000.f)), 0) {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		windowPower(0.5f);  // (corrlis) its table made here, not on the audio thread
	}
	// Only during stream setup. A held cloud or a loaded file keeps its original samples.
	void prepareMemory(float rate) {
		const int frames = framesFor(rate);
		if (frames < filled && !fileLoaded && !frozenNow && !iv(P_FREEZE) && !(gest & vox::PG_FREEZE)) {
			filled = write = 0;
			for (auto& g : grain) if (g.seed < 0) g.on = false;
			stretchOn = false;
		}
		const size_t n = 2u * std::max({frames, filled, fileLoaded ? fileFrames : 0});
		if (n != mem.size()) {
			std::vector<int16_t> next(n);
			std::copy_n(mem.begin(), std::min(n, mem.size()), next.begin());
			next.swap(mem);
		}
		if (!filled) captureAt(rate);
		else ringFrames = std::min(ringFrames, int(mem.size() / 2));
	}
	void setSampleRate(float rate) {
		rate = rate > 1000.f ? rate : 48000.f;
		if (rate == sr) return;
		const float scale = rate / sr;
		for (auto& g : grain) if (g.on) {
			g.inc /= scale;
			g.len = std::max(1, int(std::lround(g.len * scale)));
			g.age = std::min(g.len - 1, int(std::lround(g.age * scale)));
		}
		for (auto& vo : voice) vo.countdown *= scale;
		stretchOn = false;
		sr = rate;
	}
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void tick(int64_t t) { clock.onTick(t); }
	void transportReset() { clock.tick = -1; }
	void gestures(uint8_t m) {
		if ((m & vox::PG_STUTTER) && !(gest & vox::PG_STUTTER))
			stutterPos = -1.f;  // taken at the next grain
		gest = m;
	}

	// --- the notes -------------------------------------------------------------------------
	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return voice[k].amp.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		vm.start(i, velocity, vo.amp.stage != ownpoly::Adsr::OFF);  // (parnote)
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		// (lot 26) The grains of the key this voice had (up to a second long) rose again with the new one.
		if (vo.key != key || vo.amp.stage == ownpoly::Adsr::OFF)
			for (Grain& G : grain)
				if (G.on && G.voice == i && G.left <= 0.f)
					G.left = std::fmax(vo.ampNow * G.vel, 1e-6f);
		if (vo.amp.stage == ownpoly::Adsr::OFF) {
			vo.press = 0.f;
			vo.shPh = 0.5f;
		}
		vo.key = key;
		vo.countdown = 0.f;  // a grain at once
		vo.owed = true;
		vo.amp.on();
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].amp.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].amp.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool touch, float x) {  // (lot 0812B) Shift + strip = the bender (it did nothing)
		if (touch && x >= 0.f)
			bendSemi = canopee::stripBendSemis(x);
	}

	// --- the memory ------------------------------------------------------------------------
	/// A file (the module's menu), on the audio thread: copied into the memory
	/// (eight seconds at most), FROM = FILE.
	/// `stride`: 2 for interleaved L R (`r` = `l` + 1), 1 for two arrays.
	void loadFile(const float* l, const float* r, int frames, float rate, int stride = 1) {
		int n = std::min(frames, int(mem.size() / 2));
		for (int i = 0; i < n; i++) {
			mem[2 * i] = static_cast<int16_t>(std::lround(clampf(l[i * stride], -1.f, 1.f) * 32767.f));
			mem[2 * i + 1] = static_cast<int16_t>(std::lround(clampf(r ? r[i * stride] : l[i * stride], -1.f, 1.f) * 32767.f));
		}
		fileLoaded = n > 0;
		fileFrames = n;
		fileRate = rate > 1000.f ? rate : 48000.f;
		filled = n;
		captureAt(fileRate);
		write = 0;
		v[P_FROM] = static_cast<float>(kFromFile);
		memVersion++;
	}
	/// What the memory holds as it plays (FILE, or a machine's frozen cloud): frames, from the oldest.
	int memFrames() const { return iv(P_FROM) == kFromFile ? fileFrames : filled; }
	/// The frame `i` of the memory from the oldest (L R, -1..1).
	void memFrame(int i, float& l, float& r) const {
		int at = iv(P_FROM) == kFromFile || filled < ringFrames ? i : (write + i) % ringFrames;
		l = mem[2 * at] * (1.f / 32767.f);
		r = mem[2 * at + 1] * (1.f / 32767.f);
	}
	/// A frozen cloud or a file read back (the patch): as loadFile, FROM kept.
	void restore(const float* l, const float* r, int frames, float rate, bool file, int stride = 1) {
		int from = iv(P_FROM);
		loadFile(l, r, frames, rate, stride);
		fileLoaded = file;
		if (!file) {
			v[P_FROM] = static_cast<float>(from);
			v[P_FREEZE] = 1.f;
			write = filled % ringFrames;
		}
	}

	/// (corrlis, S3) The same from a memory made ready off the audio thread (its
	/// kMemFrames frames, `frames` of them filled): the two change places, nothing copied.
	void restoreSwap(std::vector<int16_t>& m, int frames, float rate, bool file) {
		if (m.empty() || m.size() < 2u * frames)
			return;
		mem.swap(m);
		const int n = std::min(frames, int(mem.size() / 2));
		fileLoaded = file;
		fileFrames = n;
		fileRate = rate > 1000.f ? rate : 48000.f;
		filled = n;
		captureAt(fileRate);
		write = 0;
		if (file)
			v[P_FROM] = static_cast<float>(kFromFile);
		else {
			v[P_FREEZE] = 1.f;
			write = filled % ringFrames;
		}
		memVersion++;
	}

	// --- the sound -------------------------------------------------------------------------
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	/// (lot 0812, A16) Into the 16 bits of the memory: as it is up to 70 % of
	/// its full scale (5 V at In Gain 50 %), then a soft knee to the top. It
	/// was a hard clip: the hits of FORET and RACINE (peaks up to 8.5 V) were
	/// cut flat when taken.
	static float memSoft(float x) {
		constexpr float knee = 0.7f, room = 1.f - knee;
		float m = std::fabs(x);
		if (m <= knee)
			return x;
		float y = knee + room * std::tanh((m - knee) / room);
		return x < 0.f ? -y : y;
	}
	void slow() {
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		sus = clamp01(v[P_SUSTAIN]);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		leftC = std::exp(-1.f / (0.02f * sr));  // (lot 26)
		float hz = 40.f * std::pow(500.f, clamp01(v[P_CUTOFF]));
		fg = ownpoly::prewarp(hz, sr);
		fk = 2.f - 1.85f * clamp01(v[P_RESO]);
		outGain = 1.3f * clamp01(v[P_LEVEL]);
		inGain = 0.05f + 0.15f * clamp01(v[P_INGAIN]) * 2.f;  // volts to the memory's full scale
	}
	/// The source a new grain reads, its length in frames and its rate.
	void sourceOf(int& seed, int& frames, float& rate) const {
		int from = iv(P_FROM);
		if (from == kFromSeed) {
			seed = iv(P_SEED);
			frames = static_cast<int>(bank.s[seed].size());
			rate = kSeedRate;
			return;
		}
		seed = -1;
		if ((from == kFromFile && !(fileLoaded && fileFrames >= 64)) || (from != kFromFile && fallback)) {  // (v6) nothing to eat: the seed
			seed = fallbackSeed();
			frames = static_cast<int>(bank.s[seed].size());
			rate = kSeedRate;
			return;
		}
		if (from == kFromFile) {
			frames = fileLoaded ? fileFrames : 0;
			rate = fileRate;
			return;
		}
		frames = filled;
		rate = captureRate;
	}
	static int turn(int i, int span) {
		i %= span;
		return i < 0 ? i + span : i;
	}
	/// `step`: how many frames of the source go by a sample (lot 26).
	float readSeed(int seed, double pos, int frames, float step = 1.f) const {
		const int16_t* d = bank.s[seed].data();
		for (int h = 0; h < SeedBank::kHalves && step > 2.f; h++) {
			d = bank.half[seed][h].data();
			frames /= 2;
			pos *= 0.5;
			step *= 0.5f;
		}
		const double at = std::floor(pos);
		const float f = static_cast<float>(pos - at);
		const int i = turn(static_cast<int>(at), frames);
		if (step <= 1.06f) {
			if (i > 0 && i + 2 < frames)
				return Kernel::cubic(d[i - 1], d[i], d[i + 1], d[i + 2], f) * (1.f / 32767.f);
			return Kernel::cubic(d[turn(i - 1, frames)], d[i], d[turn(i + 1, frames)], d[turn(i + 2, frames)], f) * (1.f / 32767.f);
		}
		const float in = 1.f / step;
		const int side = static_cast<int>(2.f * step);
		float y = 0.f;
		for (int k = -side; k <= side + 1; k++)
			y += kernel.at(std::fabs(static_cast<float>(k) - f) * in) * d[turn(i + k, frames)];
		return y * in * (1.f / 32767.f);
	}
	void readMem(double pos, int frames, bool ring, float& l, float& r, float step = 1.f) const {
		int i = static_cast<int>(std::floor(pos));
		float f = static_cast<float>(pos - std::floor(pos));
		int span = ring ? ringFrames : frames;
		if (span <= 1) {
			l = r = 0.f;
			return;
		}
		i = turn(i, span);
		if (step <= 1.06f) {
			const int a = 2 * turn(i - 1, span), b = 2 * i, c = 2 * turn(i + 1, span), d = 2 * turn(i + 2, span);
			l = Kernel::cubic(mem[a], mem[b], mem[c], mem[d], f) * (1.f / 32767.f);
			r = Kernel::cubic(mem[a + 1], mem[b + 1], mem[c + 1], mem[d + 1], f) * (1.f / 32767.f);
			return;
		}
		const float in = 1.f / step;
		const int side = static_cast<int>(2.f * step);
		float yl = 0.f, yr = 0.f;
		for (int k = -side; k <= side + 1; k++) {
			const float w = kernel.at(std::fabs(static_cast<float>(k) - f) * in);
			const int at = 2 * turn(i + k, span);
			yl += w * mem[at];
			yr += w * mem[at + 1];
		}
		l = yl * in * (1.f / 32767.f);
		r = yr * in * (1.f / 32767.f);
	}
	/// The effective cloud: the params with the gestures and the pressure on them.
	struct Cloud {
		float pos, spray, sizeSec, rateHz, jitter, octave, reverse, shape, spread;
		int sync;
	};
	Cloud cloud(const Voice& vo) const {
		Cloud c;
		const int me = static_cast<int>(&vo - voice);
		float size = mine(me, P_SIZE), dens = mine(me, P_DENSITY);
		c.spray = mine(me, P_SPRAY);
		c.jitter = mine(me, P_JITTER);
		c.octave = mine(me, P_OCTAVE);
		c.reverse = mine(me, P_REVERSE);
		c.shape = mine(me, P_SHAPE);
		c.spread = mine(me, P_SPREAD);
		c.sync = iv(P_SYNC);
		if (gest & vox::PG_FREEZE)  // the cloud held where it is: the grains gathered
			c.spray *= 0.2f;
		if (gest & vox::PG_SWARM) {
			dens = dens > 0.92f ? dens : 0.92f;
			c.spray = clamp01(c.spray + 0.3f);
		}
		if (gest & vox::PG_DUST) {
			size = 0.08f;
			dens = dens > 0.85f ? dens : 0.85f;
		}
		if (gest & vox::PG_STRETCH) {
			size = 0.78f;
			dens = 0.6f;
			c.spray = 0.02f;
		}
		if (gest & vox::PG_REVERSE)
			c.reverse = 1.f;
		if (gest & vox::PG_SHIMMER) {
			c.octave = 0.7f;
			c.spread = 1.f;
		}
		if (gest & vox::PG_SCATTER) {
			c.spray = 1.f;
			c.jitter = c.jitter > 0.6f ? c.jitter : 0.6f;
		}
		dens = clamp01(dens + 0.4f * vo.press);
		size = clamp01(size - 0.25f * vo.press);
		c.sizeSec = 0.005f * std::pow(200.f, size);  // 5 ms .. 1 s
		c.rateHz = 1.5f * std::pow(120.f, dens);      // 1.5 .. 180 a second
		c.pos = 0.f;
		if (gest & vox::PG_STUTTER) {
			c.sync = 2;
			c.sizeSec = clock.sixteenthSamples() / sr;
		}
		if (c.sync > 0) {  // on Core's clock: the grains come at the division's rate, not DENSITY's
			static const float kTicks[4] = {6.f, 12.f, 6.f, 3.f};
			c.rateHz = sr / (kTicks[c.sync] * static_cast<float>(clock.samplesPerTick));
		}
		return c;
	}
	/// Where the cloud stands now (POSITION, SCAN, DRIFT), 0..1.
	float position() const {
		float p = clamp01(v[P_POS]) + static_cast<float>(scanOff) + clamp01(v[P_DRIFT]) * 0.25f * ownpoly::sin01(driftPh);
		return p - std::floor(p);
	}
	void startGrain(int vi, const Cloud& c) {
		int seed, frames;
		float rate;
		sourceOf(seed, frames, rate);
		if (frames < 64)
			return;
		int g = -1;
		for (int k = 0; k < kGrains && g < 0; k++)
			if (!grain[k].on)
				g = k;
		if (g < 0)
			return;
		Voice& vo = voice[vi];
		Grain& G = grain[g];
		float semis = static_cast<float>(vo.key - 60) + static_cast<float>(iv(P_PITCH)) + v[P_TUNE] + bendSemi;
		if (vm.noteMask)  // (parnote)
			semis += vm.semis(vi, P_TUNE) + vm.offset(vi, P_PITCH);
		if (c.jitter > 0.f)
			semis += rng.bi() * 12.f * c.jitter * c.jitter;
		if (c.octave > 0.f && rng.uni() < c.octave)
			semis += rng.uni() < 0.8f ? 12.f : 24.f;
		float ratio = ownpoly::fastExp2(semis / 12.f);
		ratio = clampf(ratio, 0.0625f, 8.f);
		bool rev = c.reverse > 0.f && rng.uni() < c.reverse;
		int len = static_cast<int>(c.sizeSec * sr);
		len = len < 32 ? 32 : len;
		G.inc = ratio * rate / sr * (rev ? -1.f : 1.f);
		float travel = std::fabs(G.inc) * static_cast<float>(len);  // frames of the source the grain crosses
		float p = (gest & vox::PG_STUTTER) && stutterPos >= 0.f ? stutterPos : position();
		if (vm.noteMask)  // (parnote)
			p += vm.offset(vi, P_POS);
		if (c.spray > 0.f && !(gest & vox::PG_STUTTER))
			p += rng.bi() * 0.5f * c.spray;
		if ((gest & vox::PG_STUTTER) && stutterPos < 0.f)
			stutterPos = position();
		p -= std::floor(p);
		double start;
		const bool live = seed < 0 && iv(P_FROM) != kFromFile;
		if (live) {
			// Behind the head: POSITION 0 = the newest (the grain must not catch the head up).
			// (lot 26) The memory full, its oldest second is written over while the grain reads: not taken.
			float usable = static_cast<float>(filled) - travel - 256.f - (filled >= ringFrames && !frozenNow ? static_cast<float>(len) : 0.f);
			if (usable < 64.f)
				return;
			float back = 128.f + travel * (G.inc > 0.f ? 1.f : 0.f) + p * usable;
			start = static_cast<double>(write) - back;
		}
		else {
			// (lot 26) A grain in a silence of the seed (VOICE between its words) goes to the word beside it: SCAN or
			// DRIFT, slow, left the cloud there for 20 s with nothing heard.
			if (seed >= 0 && bank.silent(seed, p))
				p = clamp01(bank.sounding(seed, p) + 0.01f * rng.bi());
			// (lot 26) A grain that crossed the end of a seed or of a file (its start, backwards) jumped to the
			// other: a click. Those that would are folded back inside, the others start where they did.
			start = static_cast<double>(p) * frames;
			const double lo = G.inc < 0.f ? travel + 3.0 : 2.0, hi = G.inc < 0.f ? frames - 3.0 : frames - travel - 4.0;
			if (hi > lo) {
				if (start > hi)
					start = 2.0 * hi - start;
				if (start < lo)
					start = 2.0 * lo - start;
				start = start > hi ? hi : start;
			}
		}
		G.on = true;
		G.vel = 0.5f + 0.5f * vo.vel;
		G.left = 0.f;
		G.pos = start;
		G.len = len;
		G.age = 0;
		G.seed = static_cast<int8_t>(seed);
		G.voice = static_cast<int8_t>(vi);
		G.shape = c.shape;
		float pan = vm.pan(vi, rng.bi() * c.spread);
		float lev = 0.25f + 0.75f * (0.6f + 0.4f * rng.uni());
		// The cloud's loudness held as it thickens and as the window changes: 1 /
		// sqrt(the grains that overlap x the window's mean power), as the Arbhar's.
		// (v6) the overlap as it can be: 64 grains shared by the keys that sound
		// (SWARM asked for 60 a key and got fewer: its cloud fell 5 dB)
		float overlap = c.rateHz * c.sizeSec;
		const float most = static_cast<float>(kShared) / static_cast<float>(activeVoices > 0 ? activeVoices : 1);
		overlap = overlap < most ? overlap : most;
		float power = overlap * windowPower(c.shape);
		// (v6 textures) The floor kept a thin cloud from spiking; on Core's clock
		// (SYNC 1/16, 1/32: TEKNO, HARDTEK, HARDCORE, HI-TECH, FOREST) the grains
		// are few and short, and that floor left them 9 to 10 dB under the
		// free clouds (GEN -28 against -18 LUFS). Synced, a lower floor: the
		// struck crests go into the output's soft clip.
		const float floorP = c.sync >= 2 ? kSyncFloor : 0.375f;
		float norm = 1.f / std::sqrt(power > floorP ? power : floorP);
		if (c.sync >= 2) {  // (v10) the drive as thin as the cloud
			// full under the free clouds' floor (the struck grains of TEKNO, HARDTEK...: as
			// before), none from 4 times that (a cloud whose grains overlap)
			float th = (1.5f - power) / (1.5f - 0.375f);
			syncThin = th < 0.f ? 0.f : (th > 1.f ? 1.f : th);
		}
		G.gl = lev * norm * std::sqrt(0.5f * (1.f - pan));
		G.gr = lev * norm * std::sqrt(0.5f * (1.f + pan));
	}
	/// The mean of the window's square for SHAPE `s` (17 points, worked out once).
	float windowPower(float s) const {
		static const struct Table {
			float p[17];
			Table() {
				for (int k = 0; k <= 16; k++) {
					double e = 0.0;
					const int n = 512;
					for (int i = 0; i < n; i++)
						e += static_cast<double>(shapeAt(static_cast<float>(i) / n, k / 16.f)) * shapeAt(static_cast<float>(i) / n, k / 16.f);
					p[k] = static_cast<float>(e / n);
				}
			}
		} t;
		float x = clamp01(s) * 16.f;
		int i = static_cast<int>(x);
		i = i > 15 ? 15 : i;
		return t.p[i] + (t.p[i + 1] - t.p[i]) * (x - i);
	}
	// (v6 textures) A struck grain rose in a fraction of its length: 0.1 ms on
	// the short grains of TEKNO (1311 little jumps in a 4 min set). 1 ms at least.
	float window(const Grain& G) const { return shapeAt(static_cast<float>(G.age) / static_cast<float>(G.len), G.shape, 0.001f * sr / static_cast<float>(G.len)); }
	static float shapeAt(float u, float s, float minRise = 0.f) {
		const WindowTable& win = WindowTable::get();
		if (s < 0.5f) {  // smooth (Hann) .. flat (Tukey)
			float edge = 0.5f * (1.f - 1.8f * s);
			if (u < edge)
				return win.rise(u / edge);
			if (u > 1.f - edge)
				return win.rise((1.f - u) / edge);
			return 1.f;
		}
		// struck: a short rise, an exponential fall
		float a = 0.03f * (1.f - (s - 0.5f) * 1.8f) + 0.004f;
		a = a > minRise ? a : (minRise < 0.5f ? minRise : 0.5f);
		if (u < a)
			return u / a;
		float k = 2.f + 14.f * (s - 0.5f);
		float y = std::exp(-(u - a) * k);
		return u > 0.92f ? y * (1.f - u) / 0.08f : y;
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
			float dt = 16.f / sr;
			vm.tick(dt);  // (parnote)
			vm.amps(P_LEVEL, clamp01(v[P_LEVEL]));
			if (!(gest & (vox::PG_FREEZE | vox::PG_STUTTER))) {
				float scan = clampf(v[P_SCAN], -1.f, 1.f);
				if (gest & vox::PG_STRETCH)
					scan = 0.03f;
				scanOff += static_cast<double>(scan * scan * (scan < 0.f ? -1.f : 1.f) * 0.25f * dt);
				scanOff -= std::floor(scanOff);
			}
			if (!(gest & vox::PG_FREEZE)) {
				driftPh += 0.02f * std::pow(100.f, clamp01(v[P_DRIFTRT])) * dt;
				driftPh -= std::floor(driftPh);
			}
		}
		clock.sample();
		// The memory eats From (a machine, VOX IN) unless frozen.
		int from = iv(P_FROM);
		frozenNow = iv(P_FREEZE) == 1 || (gest & vox::PG_FREEZE);
		if (from > kFromSeed && from < kFromFile) {
			float a, b;
			bool ok = feed.read(from, a, b);
			// (v6) the signal watched (see `fallback`)
			float pk = ok ? std::fmax(std::fabs(a), std::fabs(b)) : 0.f;
			inPeak = pk > inPeak ? pk : inPeak * 0.9995f;
			bool sounds = inPeak > kSignal;
			if (frozenNow)
				quiet = 0;  // a frozen cloud plays what it holds
			else if (sounds)
				quiet = 0;
			else if (quiet < (1 << 30))
				quiet++;
			if (!fallback && !frozenNow && quiet > static_cast<int>(2.f * sr) && quiet >= filled) {
				fallback = true;  // the memory holds nothing that sounds
				filled = 0;
				write = 0;
				memVersion++;
			}
			if (fallback && !sounds)
				ok = false;  // the memory waits for the signal (no silence written)
			if (fallback && filled >= static_cast<int>(0.5f * sr))
				fallback = false;
			if (ok && !frozenNow) {
				// Never mix two time bases. Keep the frozen ring until capture resumes.
				if (sr != captureRate) {
					filled = write = 0;
					captureAt(sr);
					for (auto& g : grain) if (g.seed < 0) g.on = false;
					stretchOn = false;
					memVersion++;
				}
				mem[2 * write] = static_cast<int16_t>(std::lround(memSoft(a * inGain) * 32767.f));  // (lot 0812, A16)
				mem[2 * write + 1] = static_cast<int16_t>(std::lround(memSoft(b * inGain) * 32767.f));
				write = write + 1 >= ringFrames ? 0 : write + 1;
				if (filled < ringFrames)
					filled++;
				if ((write & 4095) == 0)
					memVersion++;
			}
		}
		// (v6) the keys that sound share the 64 grains (SWARM's cloud asked for more)
		activeVoices = 0;
		for (int i = 0; i < kVoices; i++)
			activeVoices += voice[i].amp.stage != ownpoly::Adsr::OFF;
		// The clouds: each key's grains, on its own clock (or Core's).
		const bool fresh = clock.take();
		const bool stretch = iv(P_MODE) == MODE_STRETCH;
		const int64_t tk = clock.tick;
		// FREE, 1/8, 1/16, 1/32 of Core's clock (24 ppqn: 12, 6, 3 ticks).
		const bool syncHit[4] = {false, fresh && tk % 12 == 0, fresh && tk % 6 == 0, fresh && tk % 3 == 0};
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			vo.ampNow = vo.amp.next(aC, dC, sus, rC);
			if (vo.amp.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				continue;
			}
			if (vm.ampOn)
				vo.ampNow *= vm.amp(i);  // (parnote)
			if (stretch)
				continue;  // (lot 0312) no grain: the stream below
			Cloud c = cloud(vo);
			if (c.sync > 0) {
				bool hit = syncHit[c.sync];
				// (lot 26) A key struck between two hits of the clock had no grain before the next one: let go
				// before it, it was silent (a stab played a little late, a whole bar of GEN). It has its first
				// grain at once when the hit just went by, on the next one when that is nearer, and as it is let
				// go at the latest.
				if (!hit && vo.owed) {
					const int div = c.sync == 1 ? 12 : c.sync == 3 ? 3 : 6;
					hit = 2 * static_cast<int>(tk % div) < div || vo.amp.stage == ownpoly::Adsr::RELEASE;
				}
				if (hit && clock.tick >= 0) {
					startGrain(i, c);
					vo.owed = false;
				}
				else if (clock.tick < 0) {  // no clock: free at the division's rate
					vo.countdown -= 1.f;
					if (vo.countdown <= 0.f) {
						vo.countdown = clock.sixteenthSamples() * (c.sync == 1 ? 2.f : c.sync == 3 ? 0.5f : 1.f);
						startGrain(i, c);
					}
				}
			}
			else {
				vo.countdown -= 1.f;
				if (vo.countdown <= 0.f) {
					// (lot 26) no faster than its share of the grains: they fell out at random, and
					// the chord that came found none free
					const float most = static_cast<float>(kShared) / (static_cast<float>(activeVoices) * c.sizeSec);
					vo.countdown = sr / std::fmin(c.rateHz, most) * (0.5f + rng.uni());
					startGrain(i, c);
				}
			}
		}
		// The grains.
		float sl = 0.f, sr2 = 0.f;
		const bool ringMem = iv(P_FROM) != kFromFile;
		for (int k = 0; k < kGrains; k++) {
			Grain& G = grain[k];
			if (!G.on)
				continue;
			float w = window(G);
			if (G.left > 0.f) {  // (lot 26)
				w *= G.left;
				G.left *= leftC;
				if (G.left < 1e-4f)
					G.on = false;
			}
			else
				w *= voice[G.voice].ampNow * G.vel;
			const float step = std::fabs(G.inc);
			float a, b;
			if (G.seed >= 0) {
				int frames = static_cast<int>(bank.s[G.seed].size());
				a = b = readSeed(G.seed, G.pos, frames, step);
			}
			else
				readMem(G.pos, iv(P_FROM) == kFromFile ? fileFrames : filled, ringMem, a, b, step);
			sl += a * w * G.gl;
			sr2 += b * w * G.gr;
			G.pos += G.inc;
			if (++G.age >= G.len)
				G.on = false;
		}
		if (stretch && activeVoices > 0)
			stretchSample(sl, sr2);
		else
			stretchOn = false;
		fl.step(sl, fg, fk);
		fr.step(sr2, fg, fk);
		// (v6 textures) Synced (1/16, 1/32, STUTTER): the struck grains pushed into
		// the soft clip (their crests held the level match back: GEN TEKNO,
		// HARDTEK, HARDCORE, HI-TECH, FOREST sat 9 to 10 dB under the free
		// clouds); a glide when SYNC moves.
		const float driveTo = iv(P_SYNC) >= 2 && !(gest & vox::PG_STUTTER) && !stretch ? 1.f + (kSyncDrive - 1.f) * syncThin : 1.f;
		syncDrive += (driveTo - syncDrive) * 0.0005f;
		float g = outGain * 6.f * syncDrive;
		l = 10.f * ownpoly::fastTanh(fl.lp * g * 0.1f) / std::sqrt(syncDrive);
		r = 10.f * ownpoly::fastTanh(fr.lp * g * 0.1f) / std::sqrt(syncDrive);
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = r = 0.f;
			fl.reset();
			fr.reset();
		}
	}
	// --- (lot 0312) STRETCH ----------------------------------------------------------------
	/// x8 .. x50.
	float factor() const { return 8.f * std::pow(50.f / 8.f, clamp01(v[P_FACTOR])); }
	/// One sample of the stretched stream, each key through its pitch shifter, into (sl, sr2).
	void stretchSample(float& sl, float& sr2) {
		if (!stretchOn) {
			stream.reset();
			stretchOn = true;
		}
		if (stream.due()) {
			int seed, frames;
			float rate;
			sourceOf(seed, frames, rate);
			const bool file = seed < 0 && iv(P_FROM) == kFromFile;
			const bool live = seed < 0 && !file;
			const int sz = iv(P_WINDOW);
			const int n = Stretch::sizeN(sz);
			const float spf = rate / sr;  // source frames a sample
			const float fac = (gest & vox::PG_STRETCH) ? 50.f : factor();
			const bool headHeld = (gest & vox::PG_FREEZE) != 0;
			const bool rev = (gest & vox::PG_REVERSE) != 0;
			const float hop = static_cast<float>(n / 4);
			const float hopIn = headHeld ? 0.f : hop / fac * spf;  // how far the head crawls a window
			double from = 0.0;
			bool silent = false;
			if (live) {
				// POSITION 0 = the newest; the sound goes on coming in (the head falls behind) unless frozen.
				float usable = static_cast<float>(filled) - static_cast<float>(n) * spf - 256.f;
				if (usable < 64.f)
					silent = true;
				else {
					sPos += static_cast<double>(((frozenNow ? 0.f : hop) + (rev ? hopIn : -hopIn)) / usable);
					sPos -= std::floor(sPos);
					double p = static_cast<double>(clamp01(v[P_POS])) + sPos;
					p -= std::floor(p);
					from = static_cast<double>(write) - (128.0 + p * usable) - static_cast<double>(n) * spf;
				}
			}
			else if (frames < 64)
				silent = true;
			else {
				sPos += static_cast<double>((rev ? -hopIn : hopIn) / static_cast<float>(frames));
				sPos -= std::floor(sPos);
				double p = static_cast<double>(clamp01(v[P_POS])) + sPos;
				p -= std::floor(p);
				from = p * frames - 0.5 * n * spf;
			}
			stSeed = seed;
			stFrames = frames;
			stFile = file;
			const float sm = (gest & vox::PG_SCATTER) ? 1.f : clamp01(v[P_SMEAR]);
			stream.begin(sz, from, spf, silent, sm, clamp01(v[P_SPREAD]));
		}
		if (stream.job != Stretch::J_IDLE)
			stream.step([this](double pos, float& l, float& r) {
				if (stSeed >= 0) {
					l = r = readSeed(stSeed, wrapPos(pos, stFrames), stFrames);
					return;
				}
				readMem(pos, stFile ? fileFrames : filled, !stFile, l, r);
			});
		// The keys: each its pitch, read through two heads crossfaded.
		const float semisBase = static_cast<float>(iv(P_PITCH)) + v[P_TUNE] + bendSemi;
		float al = 0.f, ar = 0.f;
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			const float own = vm.noteMask ? vm.semis(i, P_TUNE) + vm.offset(i, P_PITCH) : 0.f;  // (parnote)
			float ratio = clampf(ownpoly::fastExp2((static_cast<float>(vo.key - 60) + semisBase + own) / 12.f), 0.25f, 4.f);
			vo.shPh += (1.f - ratio) / static_cast<float>(Stretch::kShift);
			vo.shPh -= std::floor(vo.shPh);
			float p2 = vo.shPh + 0.5f;
			p2 -= std::floor(p2);
			float g1 = ownpoly::sin01(0.5f * vo.shPh), g2 = ownpoly::sin01(0.5f * p2);
			float l1, r1, l2, r2;
			stream.read(Stretch::kShiftMin + vo.shPh * Stretch::kShift, l1, r1);
			stream.read(Stretch::kShiftMin + p2 * Stretch::kShift, l2, r2);
			float a = vo.ampNow * (0.5f + 0.5f * vo.vel) * (1.f + 0.4f * vo.press);
			al += (g1 * l1 + g2 * l2) * a;
			ar += (g1 * r1 + g2 * r2) * a;
		}
		stream.advance();
		sl += kStretchGain * al;
		sr2 += kStretchGain * ar;
	}
	static double wrapPos(double pos, int frames) {
		double f = static_cast<double>(frames > 0 ? frames : 1);
		pos -= std::floor(pos / f) * f;
		return pos;
	}

	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_FACTOR: std::snprintf(out, size, "x%.0f", static_cast<double>(factor())); return true;  // (lot 0312)
			case P_SIZE: {
				float ms = 5.f * std::pow(200.f, clamp01(v[id]));
				std::snprintf(out, size, ms < 1000.f ? "%.0fms" : "%.2fs", static_cast<double>(ms < 1000.f ? ms : ms / 1000.f));
				return true;
			}
			case P_DENSITY: std::snprintf(out, size, "%.0f/s", static_cast<double>(1.5f * std::pow(120.f, clamp01(v[id])))); return true;
			case P_PITCH: std::snprintf(out, size, "%+dst", iv(id)); return true;
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_CUTOFF: {
				float hz = 40.f * std::pow(500.f, clamp01(v[id]));
				std::snprintf(out, size, hz < 1000.f ? "%.0fHz" : "%.1fk", static_cast<double>(hz < 1000.f ? hz : hz / 1000.f));
				return true;
			}
			case P_FROM: {
				int f = iv(id);
				if (f > kFromSeed && f < kFromFile && fallback) {  // (v6) the seed plays meanwhile
					std::snprintf(out, size, "%s", "NO>SEED");
					return true;
				}
				if (f > kFromSeed && f < kFromFile && !feed.live && feed.cell >= 0) {
					std::snprintf(out, size, "%s", "NO SIGNL");
					return true;
				}
				if (f == kFromFile && !(fileLoaded && fileFrames >= 64)) {
					std::snprintf(out, size, "%s", "FILE>SED");
					return true;
				}
				return false;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE --------------------------------------------------------------------
	/// A style's cloud: the seeds it eats, its grains, its rhythm (the GEN styles
	/// of CANOPEE, Lines.hpp GS_*: PSYCHILL FOREST DUB AMBIENT TRANCE GOA DOWNTEMPO
	/// PROG, TRIBE TEKNO HARDTEK HARDTECHNO HARDCORE FULL-ON DARKPSY HI-TECH).
	struct Recipe {
		int8_t seeds[3];
		float sizeLo, sizeHi, densLo, densHi, sprayHi;
		float shapeLo, shapeHi;
		int8_t sync;        // -1: free or synced at random
		float octave, reverse, scan;
		float attLo, attHi, relLo, relHi;
	};
	static const Recipe& recipe(int st, int law) {
		static const Recipe t[31] = {
			{{1, 4, 3}, 0.55f, 0.75f, 0.45f, 0.65f, 0.35f, 0.1f, 0.35f, 0, 0.25f, 0.1f, 0.05f, 0.4f, 0.65f, 0.6f, 0.8f},   // PSYCHILL
			{{7, 6, 2}, 0.2f, 0.45f, 0.4f, 0.7f, 0.4f, 0.55f, 0.9f, 2, 0.1f, 0.2f, 0.f, 0.f, 0.15f, 0.3f, 0.5f},       // FOREST
			{{3, 0, 5}, 0.45f, 0.65f, 0.35f, 0.55f, 0.25f, 0.2f, 0.5f, 1, 0.f, 0.15f, 0.02f, 0.1f, 0.3f, 0.5f, 0.7f},    // DUB
			{{4, 5, 1}, 0.7f, 0.9f, 0.45f, 0.7f, 0.5f, 0.f, 0.25f, 0, 0.35f, 0.15f, 0.06f, 0.55f, 0.8f, 0.7f, 0.9f},     // AMBIENT
			{{1, 3, 4}, 0.4f, 0.6f, 0.6f, 0.8f, 0.2f, 0.2f, 0.45f, 2, 0.3f, 0.f, 0.f, 0.05f, 0.25f, 0.4f, 0.6f},        // TRANCE
			{{6, 2, 0}, 0.3f, 0.55f, 0.55f, 0.8f, 0.45f, 0.3f, 0.7f, -1, 0.2f, 0.25f, 0.04f, 0.f, 0.2f, 0.4f, 0.6f},    // GOA
			{{7, 3, 0}, 0.4f, 0.65f, 0.35f, 0.6f, 0.3f, 0.3f, 0.6f, 1, 0.1f, 0.2f, 0.f, 0.05f, 0.3f, 0.5f, 0.7f},       // DOWNTEMPO
			{{3, 1, 4}, 0.5f, 0.7f, 0.5f, 0.7f, 0.2f, 0.15f, 0.4f, -1, 0.2f, 0.05f, 0.03f, 0.2f, 0.45f, 0.5f, 0.75f},   // PROG
			{{8, 0, 6}, 0.25f, 0.45f, 0.4f, 0.65f, 0.35f, 0.55f, 0.85f, 2, 0.05f, 0.2f, 0.f, 0.f, 0.1f, 0.25f, 0.45f},  // TRIBE
			{{8, 0, 6}, 0.2f, 0.4f, 0.35f, 0.6f, 0.3f, 0.6f, 0.9f, 2, 0.f, 0.15f, 0.f, 0.f, 0.08f, 0.2f, 0.4f},         // TEKNO
			{{8, 6, 0}, 0.15f, 0.35f, 0.5f, 0.75f, 0.4f, 0.65f, 0.95f, 3, 0.f, 0.25f, 0.f, 0.f, 0.06f, 0.15f, 0.35f},   // HARDTEK
			{{6, 8, 5}, 0.25f, 0.5f, 0.4f, 0.65f, 0.3f, 0.5f, 0.85f, 2, 0.f, 0.3f, -0.04f, 0.f, 0.1f, 0.25f, 0.5f},     // HARDTECHNO
			{{0, 8, 6}, 0.1f, 0.3f, 0.6f, 0.85f, 0.5f, 0.7f, 1.f, 3, 0.1f, 0.3f, 0.f, 0.f, 0.05f, 0.12f, 0.3f},        // HARDCORE
			{{2, 1, 6}, 0.3f, 0.5f, 0.6f, 0.85f, 0.35f, 0.4f, 0.75f, 2, 0.35f, 0.1f, 0.03f, 0.f, 0.15f, 0.3f, 0.55f},   // FULL-ON
			{{6, 5, 0}, 0.25f, 0.55f, 0.45f, 0.75f, 0.6f, 0.4f, 0.85f, -1, 0.1f, 0.4f, -0.05f, 0.f, 0.25f, 0.4f, 0.65f}, // DARKPSY
			{{2, 6, 8}, 0.08f, 0.3f, 0.6f, 0.9f, 0.5f, 0.6f, 1.f, 3, 0.2f, 0.25f, 0.f, 0.f, 0.05f, 0.15f, 0.35f},      // HI-TECH
			// (lot 26) Law 17. These fifteen had HI-TECH's, whatever they are: crumbs of 8 to 25 ms at every 1/32.
			{{8, 6, 0}, 0.2f, 0.42f, 0.45f, 0.7f, 0.35f, 0.55f, 0.9f, 2, 0.f, 0.3f, 0.f, 0.f, 0.08f, 0.2f, 0.4f},       // MENTAL
			{{6, 0, 8}, 0.18f, 0.4f, 0.55f, 0.8f, 0.45f, 0.6f, 0.95f, 3, 0.1f, 0.25f, 0.f, 0.f, 0.06f, 0.15f, 0.35f},   // ACIDCORE
			{{3, 6, 5}, 0.4f, 0.65f, 0.4f, 0.65f, 0.3f, 0.25f, 0.6f, 2, 0.05f, 0.2f, 0.02f, 0.02f, 0.25f, 0.4f, 0.7f},  // TECHNO: the dub chord, chopped
			{{4, 6, 2}, 0.15f, 0.9f, 0.3f, 0.85f, 0.7f, 0.f, 0.95f, -1, 0.4f, 0.5f, 0.08f, 0.f, 0.6f, 0.2f, 0.85f},     // FREE
			{{3, 1, 7}, 0.35f, 0.55f, 0.5f, 0.7f, 0.2f, 0.3f, 0.6f, 2, 0.1f, 0.05f, 0.f, 0.f, 0.12f, 0.3f, 0.5f},       // HOUSE
			{{7, 8, 0}, 0.25f, 0.45f, 0.4f, 0.6f, 0.25f, 0.55f, 0.85f, 2, 0.05f, 0.1f, 0.f, 0.f, 0.06f, 0.2f, 0.4f},    // FUNK
			{{3, 1, 4}, 0.45f, 0.65f, 0.55f, 0.75f, 0.15f, 0.15f, 0.4f, 2, 0.35f, 0.f, 0.02f, 0.05f, 0.25f, 0.35f, 0.6f},  // DISCO
			{{7, 4, 2}, 0.45f, 0.7f, 0.4f, 0.6f, 0.2f, 0.1f, 0.4f, 0, 0.1f, 0.05f, 0.02f, 0.05f, 0.3f, 0.45f, 0.7f},    // JAZZ
			{{7, 1, 3}, 0.35f, 0.6f, 0.45f, 0.65f, 0.2f, 0.2f, 0.5f, 0, 0.05f, 0.f, 0.f, 0.f, 0.2f, 0.35f, 0.55f},      // SWING
			{{7, 4, 5}, 0.5f, 0.75f, 0.35f, 0.55f, 0.35f, 0.15f, 0.45f, 1, 0.1f, 0.3f, 0.03f, 0.05f, 0.3f, 0.5f, 0.7f}, // LOFI
			{{3, 1, 7}, 0.6f, 0.85f, 0.5f, 0.7f, 0.15f, 0.f, 0.25f, 0, 0.2f, 0.f, 0.03f, 0.3f, 0.6f, 0.55f, 0.75f},     // CLASSIC
			{{7, 2, 1}, 0.4f, 0.7f, 0.4f, 0.65f, 0.4f, 0.2f, 0.6f, 0, 0.25f, 0.15f, 0.04f, 0.02f, 0.35f, 0.45f, 0.75f}, // WORLD
			{{2, 7, 0}, 0.3f, 0.5f, 0.45f, 0.65f, 0.3f, 0.5f, 0.8f, 2, 0.15f, 0.1f, 0.f, 0.f, 0.1f, 0.3f, 0.55f},       // AFRO
			{{1, 4, 3}, 0.5f, 0.75f, 0.5f, 0.7f, 0.3f, 0.1f, 0.4f, 0, 0.3f, 0.1f, 0.05f, 0.15f, 0.45f, 0.5f, 0.75f},    // DNB: the pad of liquid
			{{8, 0, 7}, 0.25f, 0.5f, 0.4f, 0.65f, 0.35f, 0.45f, 0.8f, 2, 0.05f, 0.25f, 0.f, 0.f, 0.1f, 0.25f, 0.45f},   // BREAKS
		};
		const int last = law >= 17 ? 30 : 15;
		return t[st < 0 ? 0 : (st > last ? last : st)];
	}
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x9011E5u;
		if (!rng.s)
			rng.s = 1;
		int st = genStyle;
		if (st < 0) {  // no style: from the role
			static const int byRole[10] = {0, 3, 4, 9, 6, 1, 13, 7, 14, 15};
			st = byRole[role >= 0 && role < 10 ? role : 0];
		}
		const Recipe& R = recipe(st, drawLaw);
		driftPh = 0.f;
		scanOff = 0.0;  // (lot 26) a cloud drawn starts where its POSITION says, not where the SCAN of the one before had gone (a silence: -40 dB)
		if (iv(P_FROM) == kFromSeed)
			v[P_SEED] = static_cast<float>(R.seeds[rng.uni() < 0.6f ? 0 : (rng.uni() < 0.6f ? 1 : 2)]);
		v[P_SIZE] = rng.in(R.sizeLo, R.sizeHi);
		v[P_DENSITY] = rng.in(R.densLo, R.densHi);
		v[P_SPRAY] = rng.in(0.f, R.sprayHi);
		v[P_SHAPE] = rng.in(R.shapeLo, R.shapeHi);
		v[P_POS] = rng.in(0.05f, 0.8f);
		if (drawLaw >= 17 && iv(P_FROM) == kFromSeed)  // (lot 26) never in a silence of the seed
			v[P_POS] = bank.sounding(iv(P_SEED), v[P_POS]);
		v[P_SYNC] = static_cast<float>(R.sync >= 0 ? R.sync : (rng.uni() < 0.5f ? 0 : 2));
		v[P_OCTAVE] = rng.uni() < 0.6f ? rng.in(0.f, R.octave) : 0.f;
		v[P_REVERSE] = rng.uni() < 0.6f ? rng.in(0.f, R.reverse) : 0.f;
		v[P_SCAN] = R.scan * rng.in(0.5f, 1.5f);
		v[P_JITTER] = rng.in(0.f, 0.12f);
		v[P_SPREAD] = rng.in(0.4f, 0.95f);
		v[P_DRIFT] = rng.uni() < 0.4f ? rng.in(0.05f, 0.3f) : 0.f;
		v[P_DRIFTRT] = rng.in(0.15f, 0.5f);
		v[P_CUTOFF] = rng.in(0.65f, 0.95f);
		v[P_RESO] = rng.in(0.f, 0.3f);
		v[P_ATTACK] = rng.in(R.attLo, R.attHi);
		v[P_RELEASE] = rng.in(R.relLo, R.relHi);
		v[P_DECAY] = rng.in(0.35f, 0.6f);
		v[P_SUSTAIN] = R.attHi < 0.2f ? rng.in(0.5f, 0.85f) : rng.in(0.8f, 1.f);
		v[P_PITCH] = 0.f;
		// (lot 0312) STRETCH: drawn last (the draws above as before), in the styles
		// of the slow pads; a STRETCH the hand chose stays (kKeep) and gets its pad.
		static const float kStretchWeight[31] = {0.35f, 0.15f, 0.25f, 0.5f, 0.1f, 0.2f, 0.3f, 0.2f,  // PSYCHILL .. PROG
		                                         0.05f, 0.f, 0.f, 0.05f, 0.f, 0.05f, 0.3f, 0.f,  // TRIBE .. HI-TECH
		                                         0.f, 0.f, 0.2f, 0.3f, 0.05f, 0.f, 0.1f, 0.15f,  // (lot 26) MENTAL .. JAZZ (read past the table before)
		                                         0.05f, 0.25f, 0.35f, 0.2f, 0.05f, 0.25f, 0.05f};  // SWING .. BREAKS
		const float pick = rng.uni();
		v[P_FACTOR] = rng.uni();
		const float w = rng.uni();
		v[P_WINDOW] = static_cast<float>(w < 0.2f ? 1 : (w < 0.7f ? 2 : 3));
		v[P_SMEAR] = rng.in(0.55f, 1.f);
		// (lot 26) The STRETCH a GEN had drawn stayed as if the hand had chosen it: every GEN after it was a
		// stretched pad, whatever the style.
		if (drawLaw >= 17 && drawnStretch)
			v[P_MODE] = static_cast<float>(MODE_GRAINS);
		const bool hands = iv(P_MODE) == MODE_STRETCH;
		if (iv(P_MODE) == MODE_GRAINS && pick < kStretchWeight[st > 15 && drawLaw < 17 ? 15 : (st > 30 ? 30 : st)])
			v[P_MODE] = static_cast<float>(MODE_STRETCH);
		drawnStretch = !hands && iv(P_MODE) == MODE_STRETCH;
		if (drawLaw >= 17 && iv(P_MODE) == MODE_STRETCH && iv(P_FROM) == kFromSeed && bank.holes(iv(P_SEED))) {  // (lot 26)
			int with = 1;  // CHOIR
			for (int k = 2; k >= 0; k--)
				if (!bank.holes(R.seeds[k]))
					with = R.seeds[k];
			v[P_SEED] = static_cast<float>(with);
			v[P_POS] = bank.sounding(with, v[P_POS]);
		}
		if (iv(P_MODE) == MODE_STRETCH) {  // a pad: it swells in, it holds, it lingers
			v[P_ATTACK] = v[P_ATTACK] > 0.45f ? v[P_ATTACK] : rng.in(0.45f, 0.65f);
			v[P_SUSTAIN] = v[P_SUSTAIN] > 0.85f ? v[P_SUSTAIN] : 0.9f;
			v[P_RELEASE] = v[P_RELEASE] > 0.65f ? v[P_RELEASE] : rng.in(0.65f, 0.85f);
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace pollen

namespace canopee {
/// (lot 0312) GRAINS's host: in STRETCH its first page is the stretch's.
struct PollenHost : GestHost<pollen::Engine> {
	explicit PollenHost(int id) : GestHost<pollen::Engine>(id) {}
	void genLaw(int law) override { e.drawLaw = law; }  // (lot 26)
	/// (lot 26) POSITION where the seed sounds, once CANOPEE's Natives have moved it: in VOICE it fell between two words.
	void land() {
		if (e.iv(pollen::P_FROM) == pollen::kFromSeed)
			e.v[pollen::P_POS] = e.bank.sounding(e.iv(pollen::P_SEED), e.v[pollen::P_POS]);
	}
	int firstParam(int encoder) const override {
		if (encoder < 0 || encoder >= push::kEncoders)
			return -1;
		return e.iv(pollen::P_MODE) == pollen::MODE_STRETCH ? pollen::Engine::kFirstStretch[encoder] : pollen::Engine::kFirst[encoder];
	}
};
inline std::unique_ptr<Host> makePollenHost(int id) { return std::make_unique<PollenHost>(id); }
}  // namespace canopee
