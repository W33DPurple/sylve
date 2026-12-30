#pragma once
// (v2 FRICHE, 2026-11-23) THE INDUSTRIAL ENGINES: eight drones made for FRICHE
// (the dark, rolling, tempo-locked drone machine) and shared with BRUME (one
// engine list for both: a BRUME column may take them too, its atmospheres of
// before do not move). Pure C++17, nothing allocated, no Rack header.
//
// Each engine takes the notes of its column as every BRUME engine does (their
// frequency, their level), TIMBRE and POSITION (0.5 = the engine as its
// natives say), and the tempo: `beat`, the position in beats (0 .. 48, a
// loop of twelve bars every division below falls on), so that the engines that
// pulse do it on the kick.
//
//   SUBHARM   the Subharmonicon's oscillator (racine/subharm, not edited): the
//             note and two subharmonics locked under it, each sub pulsing on a
//             rhythm of its own (every n sixteenths: the polyrhythm), the
//             Moog ladder over the three
//   FEEDBACK  a larsen held on the note: a loop one period long that sings on
//             a harmonic chosen, its gain past one held by a saturation, a
//             little noise to start it, a wander that makes it grind
//   METAL     sheets and chains: six inharmonic resonators a note (plate,
//             chain, pipe, girder), scraped by noise and struck on the tempo
//   SHEPARD   the endless rise (or fall): octaves under a bell, their glide
//             one octave every n bars
//   RUMBLE    the kick's tail that rolls: a thump of sine on each step of a
//             division (1/16 by default, the off-beat if asked), its pitch
//             falling, its rumble of filtered noise, its drive
//   HUM       the mains: 50 / 60 Hz (or the note) and their harmonics, the
//             buzz of a transformer, the neon's crackle and flicker
//   LYRA      the SOMA Lyra-8 (LOT0312: its replica's engine, lyra8/): eight
//             voices in pairs that modulate each other, the HYPER LFO, the
//             two-line delay, the distortion
//   SPECTRAL  a resynthesis after the Panharmonium: the layer's SOURCE (the
//             other layers, another layer, Absorb) through sixteen band-pass
//             filters on the harmonics of the lowest note held, sung back by
//             sixteen sines (BLUR the slew, FREEZE holds the spectrum)
// (STORM, the ninth, is NATURE's engine with a dark storm by default:
// Natives.hpp.)
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "../racine/subharm/Subharmonicon.hpp"
#include "Memo.hpp"
#include "lyra8/Lyra8.hpp"  // (LOT0312) the Lyra-8

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace brume {
namespace indus {

constexpr float kTwoPi = 6.2831853f;
constexpr float kPi = 3.14159265f;
/// The loop of the tempo, in beats: every division below falls on it.
constexpr float kBeatLoop = 48.f;

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
/// sin(2 pi ph), ph in 0..1, within 0.1 %.
inline float sin01(float ph) {
	ph -= std::floor(ph);
	float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f;
	float y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}
/// A soft clip, unity at the origin, +-1 at the top.
inline float soft(float x) {
	if (x > 3.f)
		return 1.f;
	if (x < -3.f)
		return -1.f;
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

struct Rnd {
	uint32_t s = 0x2545F491u;
	explicit Rnd(uint32_t seed = 0x2545F491u) : s(seed | 1u) {}
	float uni() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return (s >> 8) * (1.f / 16777216.f);
	}
	float bip() { return 2.f * uni() - 1.f; }
};

// --- the divisions of the tempo (the gates of FRICHE use the same) ---------------------
enum Div { DV_4, DV_8, DV_8T, DV_316, DV_16, DV_16T, DV_32, DV_COUNT };
constexpr const char* kDivSteps = "1/4|1/8|1/8T|3/16|1/16|1/16T|1/32";
/// A step of division `d`, in beats.
inline float divBeats(int d) {
	static const float b[DV_COUNT] = {1.f, 0.5f, 1.f / 3.f, 0.75f, 0.25f, 1.f / 6.f, 0.125f};
	return b[d < 0 ? 0 : (d >= DV_COUNT ? DV_COUNT - 1 : d)];
}
inline int divOf(float v) {
	int d = static_cast<int>(std::lround(v));
	return d < 0 ? 0 : (d >= DV_COUNT ? DV_COUNT - 1 : d);
}

/// Two-pole resonant band-pass (TPT state variable), one channel.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float g = 0.1f, k = 1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	void set(float hz, float q, float sr) {
		hz = std::fmin(std::fmax(hz, 10.f), 0.45f * sr);
		g = std::tan(kPi * hz / sr);
		k = 1.f / std::fmax(q, 0.3f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	/// Out: the band-pass; `lp` the low-pass.
	float process(float x, float* lp = nullptr) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		if (lp)
			*lp = v2;
		return v1;
	}
	void reset() { ic1 = ic2 = 0.f; }
};

/// Up to N of the column's notes, the first rows that sound (the others wait).
template <int N, class In>
inline int pickNotes(const In& in, int* rows) {
	int n = 0;
	for (int r = 0; r < 8 && n < N; r++)
		if (in.v[r].amp > 0.f)
			rows[n++] = r;
	return n;
}
template <class In>
inline float spreadPan(const In& in, int row) { return in.rowSpread * ((row & 1) ? 0.6f : -0.6f); }

// =====================================================================================
// SUBHARM
// =====================================================================================
enum SubharmN { SH_SUB1, SH_SUB2, SH_RHY1, SH_RHY2, SH_CUTOFF, SH_RESO, SH_WAVE, SH_DECAY, SH_MIX, SH_COUNT };
struct Subharm {
	Memo mPitch, mCut, mFall;  // (corrlis)
	static constexpr int kV = 3;
	subh::Voice osc[kV];
	subh::Ladder ladder[kV];
	float env1[kV] = {}, env2[kV] = {};
	int step1[kV] = {-1, -1, -1}, step2[kV] = {-1, -1, -1};
	int rowOf[kV] = {-1, -1, -1};
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		for (auto& l : ladder)
			l.setSampleRate(rate);
	}
	void reset() {
		for (int i = 0; i < kV; i++) {
			osc[i].reset();
			ladder[i].reset();
			env1[i] = env2[i] = 0.f;
			step1[i] = step2[i] = -1;
			rowOf[i] = -1;
		}
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		int rows[kV];
		int count = pickNotes<kV>(in, rows);
		l = r = 0.f;
		int div[2] = {std::max(1, static_cast<int>(std::lround(n[SH_SUB1]))), std::max(1, static_cast<int>(std::lround(n[SH_SUB2])))};
		int rhy[2] = {static_cast<int>(std::lround(n[SH_RHY1])), static_cast<int>(std::lround(n[SH_RHY2]))};
		int wave = n[SH_WAVE] > 0.5f ? subh::WAVE_SQUARE : subh::WAVE_SAW;
		float cut = clamp01(n[SH_CUTOFF] + (in.timbre - 0.5f) * 0.7f);
		float cutHz = 40.f * mCut.exp2(cut * 8.5f);
		float reso = clamp01(n[SH_RESO]) * 0.92f;
		float mix = clamp01(n[SH_MIX] + (in.position - 0.5f) * 0.6f);  // 0: the note alone .. 1: the subs alone
		float decayBeats = 0.1f + 1.4f * clamp01(n[SH_DECAY]);
		float beatsPerSec = in.bpm / 60.f;
		float k = 1.f - mFall.exp(-beatsPerSec / (decayBeats * sr) * 4.f);
		for (int i = 0; i < kV; i++) {
			if (i >= count) {
				if (rowOf[i] >= 0) {
					osc[i].reset();
					ladder[i].reset();
				}
				rowOf[i] = -1;
				continue;
			}
			const auto& vi = in.v[rows[i]];
			if (rowOf[i] != rows[i]) {
				rowOf[i] = rows[i];
				osc[i].reset();
			}
			float hz = vi.hz * mPitch.exp2(in.pitchCents / 1200.f);
			float out[3];
			osc[i].process(std::fmin(hz / sr, 0.45f), div, wave, false, 0.f, out);
			// The rhythms: every rhy sixteenths a sub swells and dies (0: held).
			float e[2];
			int* st[2] = {&step1[i], &step2[i]};
			float* en[2] = {&env1[i], &env2[i]};
			for (int s = 0; s < 2; s++) {
				if (rhy[s] <= 0) {
					e[s] = 1.f;
					continue;
				}
				int step = static_cast<int>(std::floor(in.beat * 4.f / static_cast<float>(rhy[s])));
				if (step != *st[s]) {
					*st[s] = step;
					*en[s] = 1.f;
				}
				*en[s] -= *en[s] * k;
				e[s] = 0.15f + 0.85f * *en[s];
			}
			float x = (1.f - mix) * out[0] + mix * 0.7f * (out[1] * e[0] + out[2] * e[1]);
			float y = static_cast<float>(ladder[i].process(0.5f * x, cutHz, reso));
			y *= vi.amp * 5.2f;  // (the ladder sits some 9 dB under its input; v6: +6 dB, it sat 6 dB under the other engines)
			float pan = spreadPan(in, rows[i]);
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
	}
};

// =====================================================================================
// FEEDBACK
// =====================================================================================
enum FeedbackN { FB_GAIN, FB_HARM, FB_GRIT, FB_WANDER, FB_TONE, FB_SQUEAL, FB_NOISE, FB_COUNT };
struct Feedback {
	static constexpr int kV = 4;
	static constexpr int kLen = 4096;  // a period of 12 Hz at 48 kHz (lower notes are folded up)
	float buf[kV][kLen];
	int w[kV] = {};
	Svf band[kV];
	float lp[kV] = {}, dc[kV] = {}, dcY[kV] = {}, lvl[kV] = {}, wander[kV] = {}, wanderTo[kV] = {};
	int rowOf[kV] = {-1, -1, -1, -1};
	float release[kV] = {};
	Memo pitch[kV];
	float releaseStep = 0.f;
	Rnd rng{0xFEEDBAC1u};
	float sr = 48000.f;
	int block = 0;
	Feedback() { reset(); }
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (int i = 0; i < kV; i++) {
			std::fill(buf[i], buf[i] + kLen, 0.f);
			w[i] = 0;
			band[i].reset();
			lp[i] = dc[i] = dcY[i] = lvl[i] = wander[i] = wanderTo[i] = release[i] = 0.f;
			rowOf[i] = -1;
		}
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		int rows[kV];
		int count = pickNotes<kV>(in, rows);
		l = r = 0.f;
		float gain = 0.9f + 0.25f * clamp01(n[FB_GAIN] + (in.timbre - 0.5f) * 0.4f);
		int harm = std::max(1, std::min(8, static_cast<int>(std::lround(n[FB_HARM]))));
		float grit = 1.f + 6.f * clamp01(n[FB_GRIT]);
		float wanderAmt = clamp01(n[FB_WANDER]);
		float tone = clamp01(n[FB_TONE] + (in.position - 0.5f) * 0.6f);
		float q = 1.f + 14.f * clamp01(n[FB_SQUEAL]);
		float noise = 0.002f + 0.05f * clamp01(n[FB_NOISE]);
		bool slow = --block <= 0;
		if (slow) {
			block = 32;
			releaseStep = 1.f / (0.12f * sr);
		}
		for (int i = 0; i < kV; i++) {
			if (i >= count) {
				if (rowOf[i] >= 0) {
					std::fill(buf[i], buf[i] + kLen, 0.f);
					band[i].reset();
					lvl[i] = 0.f;
				}
				rowOf[i] = -1;
				continue;
			}
			const auto& vi = in.v[rows[i]];
			rowOf[i] = rows[i];
			const float oct = (in.pitchCents + 30.f * wanderAmt * wander[i]) / 1200.f;
			float hz = vi.hz * pitch[i].of(oct, [](float x) { return fastd::exp2F(x); });
			float period = sr / std::fmax(hz, 1.f);
			while (period > kLen - 4)
				period *= 0.5f;
			if (slow) {
				if (rng.uni() < 0.02f + 0.2f * wanderAmt)
					wanderTo[i] = rng.bip();
				wander[i] += (wanderTo[i] - wander[i]) * 0.02f;
				band[i].set(hz * static_cast<float>(harm), q, sr);
			}
			// Read one period back (linear).
			float rp = static_cast<float>(w[i]) - period;
			while (rp < 0.f)
				rp += kLen;
			int i0 = static_cast<int>(rp);
			float f = rp - static_cast<float>(i0);
			float y = buf[i][i0 % kLen] + (buf[i][(i0 + 1) % kLen] - buf[i][i0 % kLen]) * f;
			// The loop: band-pass on the harmonic + the dry, tone, saturation.
			float bp = band[i].process(y);
			float mixd = 0.35f * y + bp * 1.2f;
			float lpc = 0.05f + 0.9f * tone * tone;
			lp[i] += lpc * (mixd - lp[i]);
			float x = soft(grit * gain * lp[i]) / grit * 1.0f;
			x += noise * rng.bip() * vi.amp;
			// DC out of the loop.
			float o = x - dc[i] + 0.995f * dcY[i];
			dc[i] = x;
			dcY[i] = o;
			// A return of 0.96 still sustains the selected harmonic after
			// key-up. Ease it below unity while the voice envelope falls.
			// Leave a little of the excitation in the band to avoid denormals.
			release[i] = vi.on ? 0.f : std::min(0.98f, release[i] + releaseStep);
			buf[i][w[i]] = o * (1.f - release[i]);
			w[i] = (w[i] + 1) % kLen;
			// The level of the loop, normalised (a larsen is loud whatever its gain).
			lvl[i] += (o * o - lvl[i]) * 0.0005f;
			float norm = 0.5f / std::sqrt(lvl[i] + 0.01f);
			float s = o * std::fmin(norm, 6.f) * vi.amp;
			float pan = spreadPan(in, rows[i]);
			l += s * (1.f - pan);
			r += s * (1.f + pan);
		}
	}
};

// =====================================================================================
// METAL
// =====================================================================================
enum MetalN { MT_MATERIAL, MT_STRIKE, MT_RATE, MT_SCRAPE, MT_DECAY, MT_BRIGHT, MT_SPREAD, MT_CLANG, MT_COUNT };
constexpr const char* kMetalSteps = "plate|chain|pipe|girder";
struct Metal {
	static constexpr int kV = 3, kModes = 6;
	struct V {
		float c[kModes] = {}, s[kModes] = {};  // the modes: a rotating phasor each (decaying sinusoid)
		float cosw[kModes] = {}, sinw[kModes] = {}, decay[kModes] = {}, gain[kModes] = {};
		float hit = 0.f, scrapeLp = 0.f, excLp = 0.f;
		int lastStep = -1, row = -1;
	} v[kV];
	Rnd rng{0x3E7A1u};
	float sr = 48000.f;
	int block = 0;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (V& x : v)
			x = V();
		block = 0;
	}
	static const float* ratios(int m) {
		static const float t[4][kModes] = {
			{1.f, 1.59f, 2.14f, 2.65f, 3.16f, 4.15f},   // plate (a square plate's modes)
			{1.f, 2.76f, 5.40f, 8.93f, 1.51f, 3.9f},    // chain (links: a free bar's, a second family)
			{1.f, 2.0f, 2.98f, 4.02f, 5.05f, 6.1f},     // pipe (almost harmonic, a little stretched)
			{1.f, 1.18f, 2.31f, 3.67f, 4.92f, 7.33f},   // girder (a beam: crowded low modes)
		};
		return t[m < 0 ? 0 : (m > 3 ? 3 : m)];
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		int rows[kV];
		int count = pickNotes<kV>(in, rows);
		l = r = 0.f;
		int mat = static_cast<int>(std::lround(n[MT_MATERIAL]));
		float strike = clamp01(n[MT_STRIKE]);
		float div = divBeats(divOf(n[MT_RATE]));
		float scrape = clamp01(n[MT_SCRAPE] + (in.timbre - 0.5f) * 0.6f);
		float decS = 0.15f + 3.5f * clamp01(n[MT_DECAY]) * clamp01(n[MT_DECAY]);
		float bright = clamp01(n[MT_BRIGHT] + (in.position - 0.5f) * 0.6f);
		float spread = clamp01(n[MT_SPREAD]);
		float clang = 1.f + 5.f * clamp01(n[MT_CLANG]);
		bool slow = --block <= 0;
		if (slow)
			block = 32;
		const float* rt = ratios(mat);
		for (int i = 0; i < kV; i++) {
			V& x = v[i];
			if (i >= count) {
				if (x.row >= 0)
					x = V();
				continue;
			}
			const auto& vi = in.v[rows[i]];
			if (slow || x.row != rows[i]) {
				float hz = vi.hz * fastd::exp2F(in.pitchCents / 1200.f);
				for (int m = 0; m < kModes; m++) {
					float ratio = 1.f + (rt[m] - 1.f) * (1.f + 0.35f * (spread - 0.5f)) + 0.013f * m * spread;
					float f = std::fmin(hz * ratio, 0.42f * sr);
					float wv = kTwoPi * f / sr;
					x.cosw[m] = std::cos(wv);
					x.sinw[m] = std::sin(wv);
					float t = decS / (1.f + 0.6f * m);  // the high modes die sooner
					x.decay[m] = std::exp(-1.f / (t * sr));
					x.gain[m] = (f < 0.4f * sr ? 1.f : 0.f) / (1.f + 0.5f * m * (1.f - bright));
				}
			}
			x.row = rows[i];
			// The strikes on the tempo, some skipped (STRIKE: how many fall).
			int step = static_cast<int>(std::floor(in.beat / div));
			if (step != x.lastStep) {
				x.lastStep = step;
				if (strike > 0.f && rng.uni() < strike)
					x.hit = 0.6f + 0.4f * rng.uni();
			}
			float exc = x.hit * rng.bip();
			x.hit *= 0.993f;
			// The scrape: noise that comes and goes (a hand on the sheet).
			x.scrapeLp += 0.002f * ((rng.uni() < 0.001f ? rng.uni() : x.scrapeLp) - x.scrapeLp);
			exc += scrape * 0.05f * rng.bip() * (0.4f + x.scrapeLp);
			float ec = 0.05f + 0.9f * bright;
			x.excLp += ec * (exc - x.excLp);
			float sum = 0.f;
			for (int m = 0; m < kModes; m++) {
				// A decaying rotation driven by the excitation (a mode of the sheet).
				float c = x.c[m], s = x.s[m];
				float nc = (c * x.cosw[m] - s * x.sinw[m]) * x.decay[m] + x.excLp;
				float ns = (c * x.sinw[m] + s * x.cosw[m]) * x.decay[m];
				x.c[m] = nc;
				x.s[m] = ns;
				sum += ns * x.gain[m];
			}
			float y = soft(0.25f * clang * sum) / std::sqrt(clang) * vi.amp * 0.8f;
			float pan = spreadPan(in, rows[i]) + 0.2f * (i - 1);
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
	}
};

// =====================================================================================
// SHEPARD
// =====================================================================================
enum ShepardN { SP_BARS, SP_DIR, SP_WIDTH, SP_BRIGHT, SP_DETUNE, SP_COUNT };
constexpr const char* kShepardDirSteps = "up|down";
struct Shepard {
	static constexpr int kV = 4, kTones = 7;
	float ph[kV][kTones][2] = {};
	float w[kV][kTones] = {}, inc[kV][kTones] = {}, gain[kV] = {};
	float pos[kV] = {};  // the glide, 0..1 an octave
	int rowOf[kV] = {-1, -1, -1, -1};
	int block = 0;
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (int i = 0; i < kV; i++) {
			for (int t = 0; t < kTones; t++) {
				ph[i][t][0] = ph[i][t][1] = 0.f;
				w[i][t] = inc[i][t] = 0.f;
			}
			pos[i] = 0.f;
			gain[i] = 0.f;
			rowOf[i] = -1;
		}
		block = 0;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		int rows[kV];
		int count = pickNotes<kV>(in, rows);
		l = r = 0.f;
		static const float kBars[5] = {1.f, 2.f, 4.f, 8.f, 16.f};
		float bars = kBars[std::max(0, std::min(4, static_cast<int>(std::lround(n[SP_BARS]))))];
		float dir = n[SP_DIR] > 0.5f ? -1.f : 1.f;
		float bright = clamp01(n[SP_BRIGHT] + (in.timbre - 0.5f) * 0.6f);
		float det = 1.f + 0.006f * clamp01(n[SP_DETUNE]);
		float octPerSec = (in.bpm / 60.f) / (4.f * bars);
		bool slow = --block <= 0;
		if (slow)
			block = 16;
		for (int i = 0; i < kV; i++) {
			if (i >= count) {
				rowOf[i] = -1;
				continue;
			}
			const auto& vi = in.v[rows[i]];
			bool fresh = rowOf[i] != rows[i];
			if (fresh) {
				rowOf[i] = rows[i];
				pos[i] = 0.f;
			}
			pos[i] += dir * octPerSec / sr;
			// An octave glided: each tone takes the place (and the phase) of
			// the next, the one that comes in at the edge of the bell starts.
			if (pos[i] >= 1.f) {
				pos[i] -= 1.f;
				for (int t = 0; t < kTones - 1; t++)
					for (int c = 0; c < 2; c++)
						ph[i][t][c] = ph[i][t + 1][c];
				ph[i][kTones - 1][0] = ph[i][kTones - 1][1] = 0.f;
			}
			else if (pos[i] < 0.f) {
				pos[i] += 1.f;
				for (int t = kTones - 1; t > 0; t--)
					for (int c = 0; c < 2; c++)
						ph[i][t][c] = ph[i][t - 1][c];
				ph[i][0][0] = ph[i][0][1] = 0.f;
			}
			if (slow || fresh) {
				float width = 0.6f + 2.4f * clamp01(n[SP_WIDTH] + (in.position - 0.5f) * 0.5f);  // octaves of the bell
				float base = vi.hz * fastd::exp2F(in.pitchCents / 1200.f) * 0.25f;
				float wsum = 0.f;
				for (int t = 0; t < kTones; t++) {
					float o = static_cast<float>(t) + pos[i];  // octaves above base
					float d = (o - 0.5f * kTones) / (0.5f * width);
					float f = base * fastd::exp2F(o);
					w[i][t] = f > 0.4f * sr ? 0.f : fastd::expF(-d * d);
					inc[i][t] = f / sr;
					wsum += w[i][t];
				}
				gain[i] = 0.75f / std::sqrt(std::fmax(wsum, 0.3f));
			}
			float sl = 0.f, sr2 = 0.f;
			for (int t = 0; t < kTones; t++) {
				if (w[i][t] < 1e-4f)
					continue;
				for (int c = 0; c < 2; c++) {
					float& p = ph[i][t][c];
					p += inc[i][t] * (c ? det : 1.f);
					p -= std::floor(p);
					float s = sin01(p);
					if (bright > 0.f)
						s += bright * (0.35f * sin01(2.f * p) + 0.15f * sin01(3.f * p));
					(c ? sr2 : sl) += w[i][t] * s;
				}
			}
			float g = vi.amp * gain[i];
			float pan = spreadPan(in, rows[i]);
			l += sl * g * (1.f - pan);
			r += sr2 * g * (1.f + pan);
		}
	}
};

// =====================================================================================
// RUMBLE
// =====================================================================================
enum RumbleN { RU_RATE, RU_DECAY, RU_PUNCH, RU_DRIVE, RU_NOISE, RU_OFFBEAT, RU_TAIL, RU_COUNT };
struct Rumble {
	Memo mPitch, mEnv, mP;  // (corrlis)
	static constexpr int kV = 2;
	struct V {
		float ph = 0.f, env = 0.f, penv = 0.f, nlp1 = 0.f, nlp2 = 0.f;
		int lastStep = -1, row = -1;
	} v[kV];
	Rnd rng{0x80BB1Eu};
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (V& x : v)
			x = V();
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		int rows[kV];
		int count = pickNotes<kV>(in, rows);
		l = r = 0.f;
		float div = divBeats(divOf(n[RU_RATE]));
		float stepSec = div * 60.f / std::fmax(in.bpm, 20.f);
		float decay = (0.15f + 1.2f * clamp01(n[RU_DECAY] + (in.position - 0.5f) * 0.5f)) * stepSec;
		float kEnv = mEnv.exp(-1.f / (decay * sr));
		float kP = mP.exp(-1.f / (0.025f * sr));
		float punch = 3.f * clamp01(n[RU_PUNCH]);
		float drive = 1.f + 9.f * clamp01(n[RU_DRIVE] + (in.timbre - 0.5f) * 0.6f);
		float noise = clamp01(n[RU_NOISE]);
		float off = n[RU_OFFBEAT] > 0.5f ? 0.5f : 0.f;
		float tail = clamp01(n[RU_TAIL]);
		float norm = 1.f / soft(drive * 0.6f);
		for (int i = 0; i < kV; i++) {
			V& x = v[i];
			if (i >= count) {
				x.row = -1;
				continue;
			}
			const auto& vi = in.v[rows[i]];
			x.row = rows[i];
			float pos = in.beat / div - off;
			int step = static_cast<int>(std::floor(pos));
			if (step != x.lastStep) {
				x.lastStep = step;
				x.env = 1.f;
				x.penv = 1.f;
			}
			x.env *= kEnv;
			x.penv *= kP;
			float hz = vi.hz * mPitch.exp2(in.pitchCents / 1200.f) * (1.f + punch * x.penv);
			x.ph += hz / sr;
			x.ph -= std::floor(x.ph);
			float s = sin01(x.ph);
			// The rumble: noise low-passed at four times the note.
			float c = std::fmin(1.f, kTwoPi * 4.f * vi.hz / sr);
			x.nlp1 += c * (rng.bip() - x.nlp1);
			x.nlp2 += c * (x.nlp1 - x.nlp2);
			float e = tail + (1.f - tail) * x.env;
			float y = soft(drive * 0.6f * (s + noise * 4.f * x.nlp2) * e) * norm;
			y *= vi.amp * 0.9f;
			float pan = spreadPan(in, rows[i]) * 0.5f;
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
	}
};

// =====================================================================================
// HUM
// =====================================================================================
enum HumN { HU_SOURCE, HU_BUZZ, HU_CRACKLE, HU_FLICKER, HU_TONE, HU_HISS, HU_BEAT, HU_COUNT };
constexpr const char* kHumSourceSteps = "note|50 Hz|60 Hz";
struct Hum {
	Memo mPitch, mTone;  // (corrlis)
	static constexpr int kV = 4;
	struct V {
		float ph = 0.f, ph2 = 0.f, lp = 0.f, flick = 1.f, flickTo = 1.f, crack = 0.f, crackLp = 0.f, hissLp = 0.f;
		int row = -1;
	} v[kV];
	Rnd rng{0x50C0FFEu};
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (V& x : v)
			x = V();
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		int rows[kV];
		int count = pickNotes<kV>(in, rows);
		l = r = 0.f;
		int src = static_cast<int>(std::lround(n[HU_SOURCE]));
		float buzz = clamp01(n[HU_BUZZ] + (in.timbre - 0.5f) * 0.6f);
		float crackle = clamp01(n[HU_CRACKLE]);
		float flicker = clamp01(n[HU_FLICKER]);
		float tone = clamp01(n[HU_TONE] + (in.position - 0.5f) * 0.6f);
		float hiss = clamp01(n[HU_HISS]);
		float beat = 0.3f + 3.f * clamp01(n[HU_BEAT]);  // Hz between the two hums
		float lpc = std::fmin(1.f, kTwoPi * (200.f * mTone.exp2(tone * 5.5f)) / sr);
		float stepBeats = 0.25f;  // the flicker falls on the sixteenths
		for (int i = 0; i < kV; i++) {
			V& x = v[i];
			if (i >= count) {
				x.row = -1;
				continue;
			}
			const auto& vi = in.v[rows[i]];
			x.row = rows[i];
			float hz = src == 1 ? 50.f * (1 + i) : src == 2 ? 60.f * (1 + i) : vi.hz;
			hz *= mPitch.exp2(in.pitchCents / 1200.f);
			x.ph += hz / sr;
			x.ph -= std::floor(x.ph);
			x.ph2 += (hz * 2.f + beat) / sr;  // the transformer's hum at twice the mains
			x.ph2 -= std::floor(x.ph2);
			float s = sin01(x.ph);
			// The buzz: the sine squared up and rectified (the iron saturating).
			float sq = soft((1.f + 8.f * buzz) * s);
			float rect = std::fabs(sin01(x.ph2)) * 2.f - 1.27f;
			float y = (1.f - 0.5f * buzz) * s + 0.6f * buzz * sq + 0.35f * rect;
			x.lp += lpc * (y - x.lp);
			y = x.lp;
			// The neon: crackles (clicks of random strength) and a flicker on the tempo.
			if (rng.uni() < crackle * 40.f / sr)
				x.crack = (rng.uni() * rng.uni()) * 2.f;
			x.crack *= 0.995f;
			float cr = x.crack * rng.bip();
			x.crackLp += 0.3f * (cr - x.crackLp);
			y += crackle * (cr - x.crackLp);
			float stepPos = in.beat / stepBeats;
			float frac = stepPos - std::floor(stepPos);
			if (frac < 1.f / 64.f && rng.uni() < 0.01f)
				x.flickTo = rng.uni() < flicker ? 0.2f + 0.6f * rng.uni() : 1.f;
			x.flick += (x.flickTo - x.flick) * 0.004f;
			y *= 1.f - flicker * (1.f - x.flick);
			x.hissLp += 0.4f * (rng.bip() - x.hissLp);
			y += hiss * 0.12f * x.hissLp;
			y *= vi.amp * 0.8f;
			float pan = spreadPan(in, rows[i]);
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
	}
};

// =====================================================================================
// LYRA
// =====================================================================================
// (LOT0312) The engine of the SOMA Lyra-8 (lyra8/Lyra8.hpp, a copy of the
// replica "Desktop\machines vcv\LYRA8\src\dsp\", unchanged: `make
// machines-check`), in place of the sine pairs of before. The eight rows of
// the column are its eight touch sensors: row r is voice r + 1 (rows 1-2 the
// pair 12 ... rows 7-8 the pair 78; rows 1-4 the group 1234, 5-8 the group
// 5678), tuned on the note of its pad (the mood: the TUNE knobs of the
// machine set exactly), its level (BRUME's envelope and the pressure) the
// firmness of the finger. The machine's own envelope, FM between the pairs,
// HYPER LFO, two-line delay and distortion follow.
//
// The natives keep their numbers and their roles (a patch of before opens on
// the same controls; the sound is the machine's now): FM = MOD of the four
// pairs, Sharp = SHARP, Time = TIME 1, Feedbck = FB, Drive = DRIVE (and the
// distortion's MIX with it), Mod = the MOD of the two delay lines, Rate = FREQ
// A, Detune = the voices a few cents apart. The new ones are past them, each
// with 0 meaning what the engine of before did, because an atmosphere saved
// before holds 0 there: the four pairs' sources (0 = the voices: crossed, as
// the pairs were), the structure, TOTAL FB, VIBRATO, FREQ B, AND, LINK,
// SELF, the square, Wet (0 = the mix of before), HOLD, Tail (0 = the sound
// follows BRUME's envelope; up = the machine's own release, 20 s at the top),
// Time 2 (0 = beside TIME 1, as before), and PITCH of each group.
// The loop's feedback still closes once every note has gone and HOLD is down
// (the larsen dies, v6): on the machine it would sing on.
enum LyraN {
	LY_FM, LY_SHARP, LY_TIME, LY_FEEDBACK, LY_DRIVE, LY_MOD, LY_RATE, LY_DETUNE,
	LY_SRC12, LY_SRC34, LY_SRC56, LY_SRC78, LY_STRUCT, LY_TOTALFB, LY_VIBRATO, LY_FREQB,
	LY_AND, LY_LINK, LY_SELF, LY_SQUARE, LY_WET, LY_HOLD, LY_TAIL, LY_TIME2,
	LY_PITCHA, LY_PITCHB,
	LY_COUNT
};
constexpr const char* kLySourceSteps = "VOICE|LFO|OFF";
/// A native's source (0 VOICE, 1 LFO, 2 OFF) as the engine's switch.
inline int lyraSource(float v) {
	int s = static_cast<int>(std::lround(v));
	return s == 1 ? lyra8::SRC_LFO : (s >= 2 ? lyra8::SRC_OFF : lyra8::SRC_VOICES);
}
struct Lyra {
	static constexpr int kV = lyra8::kVoices;
	/// The level of the machine (volts at its output) in BRUME's: its two notes at
	/// the defaults where the engine of before had them (tests/test_lyra8_brume.cpp).
	static constexpr float kLevel = 0.15f;
	lyra8::Engine eng;
	lyra8::Params p;
	lyra8::Inputs li;
	lyra8::Outputs lo;
	/// (v6) How open the loop is: 1 while a note sounds, closed (towards 0) once
	/// every note has gone, so the larsen dies instead of singing on alone.
	float open = 1.f, heldTop = 0.f;  // (lot 27) heldTop: how loud the notes were while held
	float sr = 48000.f;
	// The ratio each row's note is moved by (PITCH mod, Detune, Pitch A / B,
	// the envelope's rise taken off), computed again only when they move.
	float ratio[lyra8::kVoices] = {};
	float ratioKey[4] = {-1e9f, -1e9f, -1e9f, -1e9f};
	Lyra() {
		p.noise = 0.f;  // BRUME's silence stays silent
		reset();
	}
	void setSampleRate(float rate) {
		sr = rate;
		eng.setSampleRate(rate);
	}
	void reset() {
		eng.reset();
		open = 1.f;
		heldTop = 0.f;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		const float* n = in.native;
		float fm = clamp01(n[LY_FM] + (in.timbre - 0.5f) * 0.6f);
		float t1 = clamp01(n[LY_TIME] + (in.position - 0.5f) * 0.4f);
		for (int q = 0; q < lyra8::kPairs; q++) {
			p.mod[q] = fm;
			p.sharp[q] = clamp01(n[LY_SHARP]);
			p.source[q] = lyraSource(n[LY_SRC12 + q]);
			p.fast[q] = false;
		}
		p.loop = n[LY_STRUCT] > 0.5f;
		p.totalFb = n[LY_TOTALFB] > 0.5f;
		p.vibrato = n[LY_VIBRATO] > 0.5f;
		p.freqA = clamp01(n[LY_RATE]);
		p.freqB = clamp01(n[LY_FREQB]);
		p.andMode = n[LY_AND] > 0.5f;
		p.link = n[LY_LINK] > 0.5f;
		p.self = n[LY_SELF] > 0.5f;
		p.square = n[LY_SQUARE] > 0.5f;
		p.time[0] = t1;
		p.time[1] = clamp01(t1 + 0.03f + 0.3f * lyra8::clampf(n[LY_TIME2], -1.f, 1.f));
		p.delayMod[0] = p.delayMod[1] = clamp01(n[LY_MOD]);
		p.delayMix = 0.4f + 0.4f * lyra8::clampf(n[LY_WET], -1.f, 1.f);
		p.drive = clamp01(n[LY_DRIVE]);
		p.distMix = clamp01(2.5f * n[LY_DRIVE]);
		float hold = clamp01(n[LY_HOLD]);
		p.hold[0] = p.hold[1] = hold;
		float tail = clamp01(n[LY_TAIL]);
		p.release = 0.03f + 4.5f * tail * tail;
		p.stereo = in.spread > 0.01f;
		// The touches and the notes of the rows.
		static const float kDet[kV] = {0.f, 1.f, -0.7f, 0.5f, -1.f, 0.8f, -0.4f, 0.6f};
		float det = clamp01(n[LY_DETUNE]) * 12.f;  // cents
		float shift[2] = {lyra8::clampf(n[LY_PITCHA], -12.f, 12.f), lyra8::clampf(n[LY_PITCHB], -12.f, 12.f)};
		if (in.pitchCents != ratioKey[0] || det != ratioKey[1] || shift[0] != ratioKey[2] || shift[1] != ratioKey[3]) {
			ratioKey[0] = in.pitchCents;
			ratioKey[1] = det;
			ratioKey[2] = shift[0];
			ratioKey[3] = shift[1];
			// The machine's envelope raises its voice a little (kEnvPitch at the
			// top): taken off, so that a row held fully is on its note.
			for (int v = 0; v < kV; v++)
				ratio[v] = fastd::exp2F((in.pitchCents + det * kDet[v]) / 1200.f + shift[v >> 2] / 12.f) / (1.f + lyra8::kEnvPitch);
		}
		bool any = false;
		float top = 0.f;
		for (int v = 0; v < kV; v++) {
			const auto& vi = in.v[v];
			float a = vi.amp > 0.f ? clamp01(vi.amp) : 0.f;
			any = any || (a > 0.f && vi.on);
			top = std::fmax(top, a);
			li.touch[v] = a;
			if (vi.hz > 0.f)
				li.hz[v] = vi.hz * ratio[v];
		}
		// The layer's SOURCE, when it has one, into EXT IN (before the delay).
		li.ext = in.srcOn ? (in.srcL + in.srcR) * in.feed * 2.f : 0.f;
		// (lot 27) The loop closes as the notes die (from 8 dB under what they were): it waited for the
		// envelope's very zero, sang on at full level for 8 s after the pad, then was cut dead (Howl).
		heldTop = any ? std::fmax(top, heldTop * (1.f - 1.f / sr)) : heldTop;
		any = any || (top > 0.f && top > 0.4f * heldTop);
		if (any || hold > 0.f)
			open += (1.f - open) * (200.f / sr);
		else
			open -= open * (2.857f / sr);
		p.feedback = 0.85f * clamp01(n[LY_FEEDBACK]) * open;
		eng.process(p, li, lo);
		l = lo.left * kLevel;
		r = lo.right * kLevel;
		// The two delay lines are at their original width at the panel default.
		// Keep the mono path at the bottom, widen only the difference above it.
		const float spread = clamp01(in.spread);
		if (p.stereo && spread != 0.3f) {
			float width = spread < 0.3f ? (spread - 0.01f) / 0.29f : 1.f + (spread - 0.3f) * 0.75f;
			float change = 0.5f * (width - 1.f) * (l - r);
			l += change;
			r -= change;
		}
	}
};

// =====================================================================================
// SPECTRAL
// =====================================================================================
enum SpectralN { SX_BLUR, SX_PARTIALS, SX_FREEZE, SX_TILT, SX_SHIFT, SX_SHARP, SX_INPUT, SX_COUNT };
struct Spectral {
	Memo mPitch, mAtk, mRel, mSlew, mShift;  // (corrlis)
	static constexpr int kBands = 16;
	Svf band[kBands];
	float env[kBands] = {}, amp[kBands] = {}, ph[kBands] = {}, want[kBands] = {};
	float f0 = 0.f, srcLvl = 0.f, heldTotal = 0.f;
	Rnd rng{0x5BEC7u};
	float nlp = 0.f;
	float sr = 48000.f;
	int block = 0;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (int b = 0; b < kBands; b++) {
			band[b].reset();
			env[b] = amp[b] = ph[b] = want[b] = 0.f;
		}
		f0 = 0.f;
		srcLvl = heldTotal = 0.f;
		block = 0;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		float lowest = 0.f, level = 0.f;
		for (int i = 0; i < 8; i++)
			if (in.v[i].amp > 0.f) {
				level = std::fmax(level, in.v[i].amp);
				if (lowest <= 0.f || in.v[i].hz < lowest)
					lowest = in.v[i].hz;
			}
		l = r = 0.f;
		if (level <= 0.f)
			return;
		float blur = clamp01(n[SX_BLUR] + (in.position - 0.5f) * 0.6f);
		int parts = std::max(4, std::min(kBands, static_cast<int>(std::lround(n[SX_PARTIALS]))));
		bool freeze = n[SX_FREEZE] > 0.5f;
		float tilt = clamp01(n[SX_TILT] + (in.timbre - 0.5f) * 0.6f);
		int shift = static_cast<int>(std::lround(n[SX_SHIFT]));
		float sharp = 1.f + 3.f * clamp01(n[SX_SHARP]);
		float inGain = 0.5f + 4.f * clamp01(n[SX_INPUT]);
		float hz = lowest * mPitch.exp2(in.pitchCents / 1200.f);
		bool slow = --block <= 0;
		if (slow) {
			block = 64;
			if (std::fabs(hz - f0) > 0.01f * hz) {
				f0 = hz;
				for (int b = 0; b < kBands; b++)
					band[b].set(f0 * static_cast<float>(b + 1), 18.f, sr);
			}
		}
		// The input: the source, else a breath of noise (the bands sing it).
		// (a breath of noise under a quiet source: the bands sing it alone)
		float x = in.srcOn ? 0.5f * (in.srcL + in.srcR) * inGain : 0.f;
		srcLvl += (std::fabs(x) - srcLvl) * 0.0005f;
		nlp += 0.2f * (rng.bip() - nlp);
		x += 0.3f * nlp * std::fmax(0.f, 1.f - 8.f * srcLvl);
		float atk = 1.f - mAtk.exp(-1.f / (0.005f * sr));
		float rel = 1.f - mRel.exp(-1.f / ((0.03f + 0.5f * blur) * sr));
		float slew = 1.f - mSlew.exp(-1.f / ((0.01f + 2.f * blur * blur) * sr));
		float total = 0.f;
		bool hold = freeze && heldTotal > 1e-4f;  // FREEZE holds a spectrum once it has one
		for (int b = 0; b < parts; b++) {
			float y = band[b].process(x);
			float a = std::fabs(y);
			if (!hold)
				env[b] += (a > env[b] ? atk : rel) * (a - env[b]);
			total += env[b];
		}
		heldTotal = total;
		if (slow) {  // what each partial aims at, every 64 samples
			float norm = total > 1e-6f ? 1.f / total : 0.f;
			for (int b = 0; b < parts; b++) {
				float rel01 = env[b] * norm;
				want[b] = fastd::powF(rel01, sharp) * fastd::exp2F(-tilt * 3.f * fastd::log2F(static_cast<float>(b + 1)) + 1.5f * (1.f - tilt));
			}
			// The partials sung at one level, whatever the source's (as the resynthesis does).
			float w2 = 0.f;
			for (int b = 0; b < parts; b++)
				w2 += want[b] * want[b];
			float k = w2 > 1e-12f ? 0.5f / std::sqrt(w2) : 0.f;
			for (int b = 0; b < parts; b++)
				want[b] *= k;
		}
		float mult = mShift.exp2(static_cast<float>(shift));
		for (int b = 0; b < parts; b++) {
			amp[b] += slew * (want[b] - amp[b]);
			float f = f0 * static_cast<float>(b + 1) * mult;
			if (f > 0.42f * sr)
				continue;
			ph[b] += f / sr;
			ph[b] -= std::floor(ph[b]);
			float s = amp[b] * sin01(ph[b]);
			if (b & 1)
				r += s;
			else
				l += s;
		}
		for (int b = parts; b < kBands; b++)
			amp[b] *= 0.999f;
		float mono = l + r;
		float sp = 0.3f + 0.5f * in.spread;
		float g = level * 3.f;
		float L = (mono + sp * (l - r)) * g, R = (mono - sp * (l - r)) * g;
		l = soft(L);
		r = soft(R);
	}
};

}  // namespace indus
}  // namespace brume
