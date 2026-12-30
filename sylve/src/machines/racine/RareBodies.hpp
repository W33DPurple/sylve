#pragma once
// RACINE (lot 0312, rares, 2026-12-04): three source families after KICKBASS,
// three rare synthesizers the house had only a filter of, or nothing.
// Pure C++17, nothing allocated, nothing locked.
//
//   POLIVOKS  the Formanta Polivoks (USSR, 1982-1990): its two generators,
//             each with five waves (triangle, saw, square, two pulses) and a
//             footage (32' to 2'), generator 2 fine-tuned and able to
//             cross-modulate generator 1, the noise, the mixer pushed into
//             the filter (the Polivoks' abrasive sound is its filter
//             overdriven by the mixer). FAM INIT: RACINE's POLIVOKS filter
//             (the Erica / Formanta circuit, racine/polivoks), driven.
//             TONE 1 Wave 1 (the five waves of generator 1, a step each
//             fifth of the travel), TONE 2 Gen 2 (its level).
//   KOBOL     the RSF Kobol (France, 1978): two VCOs whose waveform is not a
//             switch but a knob, "totally variable between the waveforms":
//             triangle, rising saw, square, then a pulse narrowing to the far
//             right; the knob has a CV input, so an envelope sweeps it (here
//             the filter contour, Env>Wave); a hard sync switch. FAM INIT:
//             PROPHET (the CEM3320 four poles; the Kobol's SSM2040 is the
//             chip of the first Prophet-5s, which RACINE does not have).
//             TONE 1 Wave (the morph), TONE 2 VCO 2 (its level).
//   XPANDER   the Oberheim Xpander (1984): one of its six voices, mono here:
//             two VCOs (saw, triangle and pulse, any of them together, the
//             width shared), VCO 2 synced to VCO 1, VCO 1 frequency-modulated
//             by VCO 2, and its multimode filter: four poles whose taps are
//             mixed into fifteen responses (low-pass 1-4 poles, high-pass 1-3,
//             band-pass 2 and 4, notch, three-pole phase shift, and the high
//             pass, notch and phase shift each with a pole of low-pass). The
//             filter is the family's own (a whole voice: the FILTER control
//             does not apply), its response the native Mode. TONE 1 Width
//             (the pulse, 50 % to 5 %), TONE 2 VCO 2 (its level).
//
// Sources (buildef/RARES_SOURCES.md of the copy holds the quotes):
//   [SOS-P]  Sound On Sound, "Formanta Polivoks", review (two VCOs, 32' to 2',
//            five waveforms, VCO 1 cross-modulated by VCO 2, mixer VCO1 VCO2
//            noise external, a 12 dB/oct filter LP/BP overdriven by the mixer,
//            ADSR or repeating AD, glide on VCO 1 only, mono / duophonic).
//   [WP-P]   Wikipedia, "Polivoks": triangle, saw, square, two pulse settings.
//   [MU-K]   Electronics & Music Maker, "RSF Kobol Expander" (muzines.co.uk):
//            waveform "totally variable", triangle, rising sawtooth, square,
//            pulse; CV on the waveform; switched hard sync; 24 dB/oct
//            low-pass; 10 Hz to 10 kHz; noise white or pink.
//   [MS-K]   modularsynthesis.com, "RSF Kobol Dual VCO Module": the far
//            clockwise of the waveform control is a narrow pulse.
//   [WP-K]   Wikipedia, "RSF Kobol": SSM2040 four-pole filter.
//   [WP-X]   Wikipedia, "Oberheim Xpander": six voices, two VCOs per voice
//            (saw, triangle, pulse, noise; pulse width modulated), VCO 1 FM
//            by VCO 2, the filter modes (LP 1-4, HP 1-3, BP 2/4, notch 2,
//            phase 3, HP 2/3 + LP 1, notch + LP 1, phase + LP 1: fifteen),
//            five DADSR, five LFOs, matrix modulation.
// The pole mixing is the textbook one for four equal one-poles (H = 1/(1+s)
// each, the taps H^k mixed: HP2 = (1-H)^2, BP2 = H(1-H), notch = H^2 +
// (1-H)^2, phase = (2H-1)^3 ...), the resonance from the fourth pole as on
// the Xpander. The brief said three VCOs per voice: the Xpander has two.
// Figures marked (est.) are judgement.
#include "../../core/FastMath.hpp"  // KeptExp2
#include "XpanderMatrix.hpp"  // (lot 0412 rares2) the Xpander's matrix in full

#include <cmath>
#include <cstdint>
#include <cstring>

namespace racine {

namespace rare {
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// An oscillator of naive waves made band-limited by polyBLEP corrections,
/// its output one sample late (the correction of a step reaches the sample
/// before it). Saw, triangle and pulse, any mix of them; hard sync.
struct BlepOsc {
	float t = 0.f;       // phase 0..1
	float prev = 0.f;    // the sample before, its corrections added
	bool wrapped = false;
	float wrapX = 0.f;   // how far into the sample the wrap was (samples after it)
	void reset(float phase = 0.f) {
		t = phase;
		prev = 0.f;
		wrapped = false;
		wrapX = 0.f;
	}
	static float value(float t, float wSaw, float wTri, float wPul, float width) {
		float saw = 2.f * t - 1.f;
		float tri = 4.f * std::fabs(t - 0.5f) - 1.f;
		float pul = (t < width ? 1.f : -1.f) - (2.f * width - 1.f);
		return wSaw * saw + wTri * tri + wPul * pul;
	}
	/// One sample. `inc` the phase step (cycles a sample), `sync`: reset at
	/// `syncX` samples before this one (the master's wrapX).
	float process(float inc, float wSaw, float wTri, float wPul, float width, bool sync = false, float syncX = 0.f) {
		inc = std::fmin(std::fmax(inc, 0.f), 0.45f);
		width = std::fmin(std::fmax(width, 0.02f), 0.98f);
		float cPrev = 0.f, cCur = 0.f;
		auto step = [&](float h, float x) {  // a step of h, x samples ago (0..1)
			x = std::fmin(std::fmax(x, 0.f), 1.f);
			cPrev += 0.5f * h * x * x;
			cCur -= 0.5f * h * (1.f - x) * (1.f - x);
		};
		const float t0 = t;
		wrapped = false;
		if (sync && inc > 0.f) {
			float tr = t0 + inc * (1.f - syncX);
			tr -= std::floor(tr);
			step(value(0.f, wSaw, wTri, wPul, width) - value(tr, wSaw, wTri, wPul, width), syncX);
			t = syncX * inc;
			wrapped = true;  // a slave's reset is its wrap, for what it drives
			wrapX = syncX;
		}
		else {
			t = t0 + inc;
			if (inc > 0.f && t0 < width && t >= width)
				step(-2.f * wPul, (t - width) / inc);
			if (t >= 1.f) {
				t -= 1.f;
				wrapped = true;
				wrapX = inc > 0.f ? t / inc : 0.f;
				step(-2.f * wSaw + 2.f * wPul, wrapX);
				if (t >= width && inc > 0.f)  // the pulse's edge in the same sample (very high notes)
					step(-2.f * wPul, (t - width) / inc);
			}
		}
		float cur = value(t, wSaw, wTri, wPul, width);
		float out = prev + cPrev;
		prev = cur + cCur;
		return out;
	}
};

/// A 32-bit noise (white, -1..1).
struct Noise {
	uint32_t s = 0x1234567u;
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
};

/// A one-pole high-pass for the DC of the mixes.
struct Dc {
	float x1 = 0.f, y1 = 0.f, k = 0.999f;
	void setup(float sr) { k = 1.f - 2.f * 3.14159265f * 8.f / sr; }
	void reset() { x1 = y1 = 0.f; }
	float process(float x) {
		float y = x - x1 + k * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};
}  // namespace rare

// --- POLIVOKS ----------------------------------------------------------------------------
/// The five waves of a Polivoks generator [WP-P]; the two pulse widths (est.).
constexpr const char* kPolivoksWaveSteps = "TRI|SAW|SQUARE|PULSE 1|PULSE 2";
struct PolivoksSource {
	rare::BlepOsc g1, g2;
	rare::Noise noise;
	rare::Dc dc;
	float dt = 1.f / 48000.f;
	float o2Last = 0.f;
	PolivoksSource() {
		setSampleRate(48000.f);
		reset();
	}
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setup(sr);
	}
	void reset() {
		g1.reset(0.f);
		g2.reset(0.37f);  // two free generators are never in step
		dc.reset();
		o2Last = 0.f;
	}
	void start(bool fixed) {
		if (fixed) {
			g1.reset(0.f);
			g2.reset(0.37f);
		}
	}
	static int waveOf(float tone) { return static_cast<int>(std::fmin(4.f, std::floor(rare::clamp01(tone) * 4.999f))); }
	static float wave(rare::BlepOsc& o, float inc, int w) {
		switch (w) {
			case 0: return o.process(inc, 0.f, 1.f, 0.f, 0.5f);
			case 1: return o.process(inc, 1.f, 0.f, 0.f, 0.5f);
			case 2: return o.process(inc, 0.f, 0.f, 1.f, 0.5f);
			case 3: return 0.85f * o.process(inc, 0.f, 0.f, 1.f, 0.25f);  // (est.)
			default: return 0.75f * o.process(inc, 0.f, 0.f, 1.f, 0.1f);  // (est.)
		}
	}
	/// `hz` the note, `tone` Wave 1 (five steps), `level2` generator 2;
	/// `wave2` 0..4, `foot2` 0..4 (32' .. 2': -2 .. +2 octaves from generator 1's),
	/// `tune2` semitones, `xmod` 0..1 (generator 2 into generator 1's
	/// exponential FM, up to two octaves either way (est.)), `noiseLvl` 0..1,
	/// `mix` 0..1 the mixer's levels together (0.5 = unity; up to x2.8 into the filter).
	core::fast::KeptExp2 inter2, gain;  // (relecture) generator 2's interval, the mixer's gain
	float process(float hz, float tone, float level2, int wave2, int foot2, float tune2, float xmod, float noiseLvl, float mix, float fmMul = 1.f) {
		hz = std::fmin(std::fmax(hz, 0.f), 15000.f);
		level2 = std::clamp(level2, 0.f, 2.f);
		float inc2 = hz * fmMul * inter2(static_cast<float>(foot2 - 2) + tune2 / 12.f) * dt;
		float inc1 = hz * fmMul * dt;
		if (xmod > 0.001f)
			inc1 *= std::exp2(2.f * rare::clamp01(xmod) * o2Last);
		float o1 = wave(g1, inc1, waveOf(tone));
		float o2 = wave(g2, inc2, wave2 < 0 ? 0 : (wave2 > 4 ? 4 : wave2));
		o2Last = o2;
		float y = o1 + level2 * o2;
		if (noiseLvl > 0.001f)
			y += 0.8f * rare::clamp01(noiseLvl) * noise.next();
		y /= 1.f + 0.6f * level2;
		float g = gain(3.f * (rare::clamp01(mix) - 0.5f));
		return 4.f * g * dc.process(y);
	}
};

// --- KOBOL -------------------------------------------------------------------------------
struct KobolSource {
	rare::BlepOsc v1, v2;
	rare::Noise noise;
	rare::Dc dc;
	float dt = 1.f / 48000.f;
	KobolSource() {
		setSampleRate(48000.f);
		reset();
	}
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setup(sr);
	}
	void reset() {
		v1.reset(0.f);
		v2.reset(0.37f);
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed) {
			v1.reset(0.f);
			v2.reset(0.37f);
		}
	}
	/// The waveform knob [MU-K], [MS-K]: 0 triangle, 1/3 rising saw, 2/3
	/// square, then the pulse narrowing to 8 % at the far right (est.);
	/// crossfaded in between.
	struct Morph {
		float saw, tri, pul, width;
	};
	static Morph morph(float w) {
		w = rare::clamp01(w);
		if (w < 1.f / 3.f) {
			float a = 3.f * w;
			return {a, 1.f - a, 0.f, 0.5f};
		}
		if (w < 2.f / 3.f) {
			float a = 3.f * w - 1.f;
			return {1.f - a, 0.f, a, 0.5f};
		}
		float a = 3.f * w - 2.f;
		return {0.f, 0.f, 1.f - 0.2f * a, 0.5f - 0.42f * a};
	}
	/// `hz` the note, `wave` the knob (TONE 1, the contour and the LFO added
	/// by the caller), `level2` VCO 2; `wave2` VCO 2's knob against VCO 1's,
	/// `semi2` its semitones, `detune` 0..1 (up to 25 cents), `sync` VCO 2
	/// slaved to VCO 1, `noiseLvl` 0..1.
	core::fast::KeptExp2 inter2;  // (relecture) VCO 2's interval
	float process(float hz, float wave, float level2, float wave2, float semi2, float detune, bool sync, float noiseLvl, float fmMul = 1.f) {
		hz = std::fmin(std::fmax(hz, 0.f), 15000.f) * fmMul;
		level2 = std::clamp(level2, 0.f, 2.f);
		Morph a = morph(wave), b = morph(wave + wave2);
		float inc1 = hz * dt;
		float o1 = v1.process(inc1, a.saw, a.tri, a.pul, a.width);
		float y = o1;
		if (level2 > 0.001f || sync) {
			float inc2 = inc1 * inter2(semi2 / 12.f + 25.f * rare::clamp01(detune) / 1200.f);
			float o2 = v2.process(inc2, b.saw, b.tri, b.pul, b.width, sync && v1.wrapped, v1.wrapX);
			y += level2 * o2;
		}
		if (noiseLvl > 0.001f)
			y += 0.8f * rare::clamp01(noiseLvl) * noise.next();
		y /= 1.f + 0.6f * level2;
		return 4.f * dc.process(y);
	}
};

// --- XPANDER -----------------------------------------------------------------------------
/// The fifteen responses of the Xpander's filter [WP-X], in its order.
constexpr int kXpModes = 15;
constexpr const char* kXpanderModeSteps = "LP 1|LP 2|LP 3|LP 4|HP 1|HP 2|HP 3|BP 2|BP 4|NOTCH|PHASE|HP2+LP1|HP3+LP1|NOT+LP1|PHS+LP1";
/// The waves of a VCO: its saw, triangle and pulse buttons, alone or
/// together [WP-X]; the noise (VCO 2 only, in the real one any VCO).
constexpr const char* kXpanderWaveSteps = "SAW|PULSE|TRI|SAW+PLS|SAW+TRI|TRI+PLS|ALL|NOISE";
/// The taps (the input after the resonance, then poles 1-4) of each response.
constexpr float kXpMix[kXpModes][5] = {
	{0.f, 1.f, 0.f, 0.f, 0.f},     // LP 1
	{0.f, 0.f, 1.f, 0.f, 0.f},     // LP 2
	{0.f, 0.f, 0.f, 1.f, 0.f},     // LP 3
	{0.f, 0.f, 0.f, 0.f, 1.f},     // LP 4
	{1.f, -1.f, 0.f, 0.f, 0.f},    // HP 1: 1 - H
	{1.f, -2.f, 1.f, 0.f, 0.f},    // HP 2: (1 - H)^2
	{1.f, -3.f, 3.f, -1.f, 0.f},   // HP 3: (1 - H)^3
	{0.f, 2.f, -2.f, 0.f, 0.f},    // BP 2: 2 H (1 - H), 1 at its peak
	{0.f, 0.f, 4.f, -8.f, 4.f},    // BP 4: 4 H^2 (1 - H)^2
	{1.f, -2.f, 2.f, 0.f, 0.f},    // NOTCH: H^2 + (1 - H)^2
	{-1.f, 6.f, -12.f, 8.f, 0.f},  // PHASE: (2H - 1)^3
	{0.f, 1.f, -2.f, 1.f, 0.f},    // HP 2 + LP 1
	{0.f, 1.f, -3.f, 3.f, -1.f},   // HP 3 + LP 1
	{0.f, 1.f, -2.f, 2.f, 0.f},    // NOTCH + LP 1
	{0.f, -1.f, 6.f, -12.f, 8.f},  // PHASE + LP 1
};
/// (est.) What each response is lifted or lowered by, so that GEN and a turn
/// of Mode keep the level: LP 4's RMS over the response's, a saw at C2 with
/// the cutoff knob at 0.35 (tests/test_lot0312_rares.cpp), held within
/// 0.5 .. 2.5. The real one does not level them.
constexpr float kXpModeGain[kXpModes] = {0.671f, 0.783f, 0.891f, 1.f, 0.868f, 1.167f, 1.392f, 0.649f, 0.741f,
                                         0.922f, 0.530f, 2.138f, 2.5f, 1.174f, 0.672f};
/// Four one-poles (trapezoidal, solved without delay around the loop), the
/// sum at the input bent by a tanh (the OTA's), the resonance from pole 4,
/// the taps mixed by the response.
struct XpanderFilter {
	float s[4] = {};
	float sr = 48000.f;
	float hzAt = -1.f, g = 0.f, G = 0.f;
	void setSampleRate(float rate) {
		sr = rate;
		hzAt = -1.f;
		reset();
	}
	void reset() {
		for (float& v : s)
			v = 0.f;
	}
	/// `volts` in, `hz` the cutoff, `reso` 0..1 (oscillates from about 0.9),
	/// `mode` 0..14.
	float process(float volts, float hz, float reso, int mode) {
		hz = std::fmin(std::fmax(hz, 10.f), 0.45f * sr);
		if (hz != hzAt) {
			hzAt = hz;
			g = std::tan(3.14159265f * hz / sr);
			G = g / (1.f + g);
		}
		const float x = 0.2f * volts;  // 5 V = 1 inside
		const float k = 4.4f * rare::clamp01(reso);
		// Pole 4 for an input u: G^4 u + S.
		const float h = 1.f - G;
		const float G2 = G * G, G4 = G2 * G2;
		float S = h * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float u = (x - k * S) / (1.f + k * G4);
		u = std::tanh(u);
		float y[5];
		y[0] = u;
		float in = u;
		for (int i = 0; i < 4; i++) {
			float v = (in - s[i]) * G;
			float o = v + s[i];
			s[i] = o + v;
			if (!std::isfinite(s[i]))
				s[i] = 0.f;
			y[i + 1] = o;
			in = o;
		}
		mode = mode < 0 ? 0 : (mode >= kXpModes ? kXpModes - 1 : mode);
		const float* m = kXpMix[mode];
		float out = kXpModeGain[mode] * (m[0] * y[0] + m[1] * y[1] + m[2] * y[2] + m[3] * y[3] + m[4] * y[4]);
		// The pass band of the low-passes falls as the resonance rises (the
		// loop's 1 / (1 + k)); half of it given back (est.).
		return 5.f * out * (1.f + 0.5f * k);
	}
};

struct XpanderSource {
	bool widthPulse = false;
	rare::BlepOsc v1, v2;
	rare::Noise noise;
	rare::Dc dc;
	XpanderFilter filter;
	/// (lot 0412 rares2) The matrix of the voice (RACINE and SPORE: one voice;
	/// its VOICE source steps through the six values at each note, the
	/// Xpander's six voices in turn). `live` false: no slot sounds, nothing
	/// runs, the sound of before to the bit.
	struct Matrix {
		xpm::Patch patch;
		xpm::Voice voice;
		float seen[xpm::kCodes] = {};
		bool primed = false, live = false;
		int ctl = 0, voiceIdx = 0;
		uint32_t seed = 0x58504D31u;
		float rnd() {
			seed ^= seed << 13;
			seed ^= seed >> 17;
			seed ^= seed << 5;
			return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
		}
		/// One sample: `off` the sound's offsets from xpm::defaults (Son::xpm;
		/// null: none); true while the matrix plays (its mods in voice.mod).
		bool step(const float* off, float hz, float level, float vel, float press, float bpm, bool gate, bool noteOn, float dt) {
			if (!off) {
				live = false;
				return false;
			}
			const bool check = --ctl <= 0;
			if (check) {
				ctl = 8;
				if (!primed || std::memcmp(seen, off, sizeof(seen)) != 0) {
					std::memcpy(seen, off, sizeof(seen));
					primed = true;
					float c[xpm::kCodes];
					xpm::defaults(c);
					for (int k = 0; k < xpm::kCodes; k++)
						c[k] += off[k];
					xpm::decode(c, patch);
					const bool was = live;
					live = patch.count > 0;
					if (live && !was)
						voice.reset(0);
				}
			}
			if (!live)
				return false;
			if (noteOn) {
				voice.noteOn(patch);
				voiceIdx = (voiceIdx + 1) % 6;
			}
			if (check || noteOn) {
				xpm::Inputs in;
				in.hz = hz;
				in.level = level;
				in.vel = vel;
				in.press = press;
				in.bpm = bpm;
				in.voice = voiceIdx;
				in.rateSlot = 0;
				in.on = gate;
				voice.run(patch, in, 8.f * dt, [this] { return rnd(); });
			}
			return true;
		}
		void reset() {
			voice.reset(0);
			primed = live = false;
			ctl = 0;
		}
	};
	Matrix mx;
	float dt = 1.f / 48000.f;
	float o2Last = 0.f;
	XpanderSource() {
		setSampleRate(48000.f);
		reset();
	}
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setup(sr);
		filter.setSampleRate(sr);
	}
	void reset() {
		v1.reset(0.f);
		v2.reset(0.37f);
		dc.reset();
		filter.reset();
		o2Last = 0.f;
		mx.reset();
	}
	void start(bool fixed) {
		if (fixed) {
			v1.reset(0.f);
			v2.reset(0.37f);
		}
	}
	static void weights(int w, float& saw, float& tri, float& pul) {
		static const float kW[7][3] = {{1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, {0.7f, 0.f, 0.7f},
		                               {0.7f, 0.7f, 0.f}, {0.f, 0.7f, 0.7f}, {0.55f, 0.55f, 0.55f}};
		w = w < 0 ? 0 : (w > 6 ? 6 : w);
		saw = kW[w][0];
		tri = kW[w][1];
		pul = kW[w][2];
	}
	/// `hz` the note, `width` TONE 1 (0: 50 %, 1: 5 %), `level2` VCO 2;
	/// `wave1`, `wave2` (kXpanderWaveSteps), `detune` 0..1 (VCO 2 up to 30
	/// cents up), `sync` VCO 2 slaved to VCO 1, `fm` 0..1 (VCO 2 into VCO 1,
	/// linear, an index up to 2 (est.)).
	/// (lot 0412 rares2) `ratio1`, `ratio2` the matrix's PITCH 1 / PITCH 2 (and
	/// PITCH on both), `lvl2` its VCO2 LVL: at 1 the sound of before, to the bit.
	core::fast::KeptExp2 detuned;  // (relecture)
	float process(float hz, float width, float level2, int wave1, int wave2, float detune, bool sync, float fm, float fmMul = 1.f,
	              float ratio1 = 1.f, float ratio2 = 1.f, float lvl2 = 1.f) {
		hz = std::fmin(std::fmax(hz, 0.f), 15000.f) * fmMul;
		level2 = std::clamp(level2, 0.f, 2.f);
		if (lvl2 != 1.f)
			level2 = std::clamp(level2 * lvl2, 0.f, std::max(1.f, level2));
		float pw = 0.5f - 0.45f * rare::clamp01(width);
		float inc1 = hz * dt * ratio1;
		if (fm > 0.001f)
			inc1 *= std::fmax(0.f, 1.f + 2.f * rare::clamp01(fm) * o2Last);
		float sa, tr, pu;
		weights(wave1 >= 7 ? 0 : wave1, sa, tr, pu);
		// Two saws have no pulse width. Bring in the pulse as Width opens.
		if (widthPulse && wave1 == 0 && wave2 == 0) {
			pu = 0.8f * width;
			sa -= 0.6f * width;
		}
		float o1 = v1.process(inc1, sa, tr, pu, pw);
		float y = o1;
		bool need2 = level2 > 0.001f || fm > 0.001f;
		if (need2) {
			float o2;
			if (wave2 >= 7) {
				o2 = noise.next();
			}
			else {
				weights(wave2, sa, tr, pu);
				float inc2 = hz * dt * detuned(30.f * rare::clamp01(detune) / 1200.f) * ratio2;
				o2 = v2.process(inc2, sa, tr, pu, pw, sync && v1.wrapped, v1.wrapX);
			}
			o2Last = o2;
			y += level2 * o2;
		}
		y /= 1.f + 0.6f * level2;
		return 4.f * dc.process(y);
	}
};

}  // namespace racine
