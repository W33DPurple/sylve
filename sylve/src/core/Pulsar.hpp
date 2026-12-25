#pragma once
// (lot 0312, moteurs) PULSAR / VOSIM: trains of formant pulses, one train a
// period of the note. Shared by RACINE and SPORE (a family each). Pure C++17,
// nothing allocated, no Rack header.
//
//   PULSAR  (Curtis Roads, "Microsound" ch. 4) each period of the note starts
//           a pulsaret: a sine at the formant, under a window (HANN, GAUSS,
//           EXPO: struck, RECT: its edges rounded), lasting DUTY of the period;
//           the rest of the period is silent. The pitch is the note (the
//           period), the formant the sine: a peak in the spectrum that stays
//           where it is while the note moves (FIXED) or follows it (TRACK).
//   VOSIM   (Kaegi and Tempelaars, 1978) each period, a train of sin^2 pulses
//           one formant period wide, each DECAY times the one before, filling
//           DUTY of the period; the rest silent: the nasal, vocal buzz.
//
// FORMANT (TONE 1 in the hosts): TRACK = 1 .. 16 times the note; FIXED =
// 120 Hz .. 4.7 kHz, never under the note. DUTY (TONE 2): 0.08 .. 1 of the
// period (the level held by 1/sqrt(duty), the pulsaret's energy, up to x2.4; the
// crests rounded toward 2). MASK: a
// share of the periods left silent at random (Roads' stochastic masking: the
// pitch breaks into a rhythm of grains). The parameters of a pulse are held
// from its start to its end (a pulse never jumps in its middle). No
// oversampling: every shape is continuous with its first derivative (the RECT
// window has rounded edges), and the formant is held under 0.4 of the rate.
#include <cmath>
#include <cstdint>

namespace core {
namespace pulsar {

enum Mode { PM_PULSAR, PM_VOSIM, PM_COUNT };
constexpr const char* kModeSteps = "PULSAR|VOSIM";
enum Window { PW_HANN, PW_GAUSS, PW_EXPO, PW_RECT, PW_COUNT };
constexpr const char* kWindowSteps = "HANN|GAUSS|EXPO|RECT";
constexpr const char* kTrackSteps = "TRACK|FIXED";

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline int clampi(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }

/// The formant from TONE 1: tracked (a ratio of the note) or fixed (Hz).
inline float formantHz(float hz, float tone1, bool fixed) {
	tone1 = clampf(tone1, 0.f, 1.f);
	return fixed ? 120.f * std::exp2(tone1 * 5.3f) : hz * (1.f + 15.f * tone1 * tone1);
}

struct Osc {
	float sr = 48000.f;
	float phase = 0.f;  // of the note, 0..1
	// held for the pulse of this period
	float cycles = 1.f;     // PULSAR: formant cycles in the pulsaret
	float duty = 0.5f;
	float width = 0.1f;     // VOSIM: one pulse, a share of the period
	int pulses = 1;
	float decay = 0.7f;
	float gain = 1.f;
	int mode = PM_PULSAR, window = PW_HANN;
	bool muted = false;
	float dcX = 0.f, dcY = 0.f;
	uint32_t seed = 0x9E3779B9u;

	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 1000.f; }
	void reset() {
		phase = 0.f;
		dcX = dcY = 0.f;
		muted = false;
	}
	/// A new note (`fixed` PHASE RESET: from the start of a pulse).
	void start(bool fixed) {
		if (fixed)
			phase = 0.999999f;  // the next sample begins a period
	}
	float uni() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
	}
	static float win(int w, float u) {
		switch (w) {
			case PW_GAUSS: {
				float d = u - 0.5f;
				return std::exp(-22.f * d * d);
			}
			case PW_EXPO: {  // struck: up in a few percent, then falling
				float a = u < 0.04f ? 0.5f - 0.5f * std::cos(3.14159265f * u / 0.04f) : 1.f;
				return a * std::exp(-4.5f * u) * (1.f - u) * 1.6f;
			}
			case PW_RECT: {  // flat, its edges a quarter of a cosine
				const float e = 0.06f;
				if (u < e)
					return 0.5f - 0.5f * std::cos(3.14159265f * u / e);
				if (u > 1.f - e)
					return 0.5f - 0.5f * std::cos(3.14159265f * (1.f - u) / e);
				return 1.f;
			}
			default: return 0.5f - 0.5f * std::cos(6.2831853f * u);
		}
	}
	/// One sample at `hz`. `formant` in Hz (formantHz()), `duty01` (TONE 2) 0..1,
	/// `mask` 0..1, `decay01` (VOSIM) 0..1. About -1..1.
	float process(float hz, float formant, float duty01, int modeNow, int windowNow, float mask, float decay01) {
		hz = clampf(hz, 1.f, 0.25f * sr);
		phase += hz / sr;
		if (phase >= 1.f) {  // a new period: the pulse's parameters, held to its end
			phase -= std::floor(phase);
			mode = clampi(modeNow, 0, PM_COUNT - 1);
			window = clampi(windowNow, 0, PW_COUNT - 1);
			float f = clampf(formant, hz, 0.4f * sr);
			const float lo = window == PW_EXPO && mode == PM_PULSAR ? 0.2f : 0.08f;  // EXPO is struck: shorter, it was 9 dB under
			duty = lo + (1.f - lo) * clampf(duty01, 0.f, 1.f);
			muted = uni() < 0.7f * clampf(mask, 0.f, 1.f);
			if (mode == PM_VOSIM) {
				width = hz / f;
				pulses = clampi(static_cast<int>(duty / width), 1, 48);
				decay = 0.97f - 0.6f * clampf(decay01, 0.f, 1.f);
				// the train's power over the period, held: sum of decay^2k, each pulse 3/8 of its width
				float d2 = decay * decay, sum = (1.f - std::pow(d2, static_cast<float>(pulses))) / (1.f - d2);
				gain = 1.f / std::sqrt(0.375f * width * sum + 1e-6f) * 0.32f;
			}
			else {
				cycles = f * duty / hz;
				cycles = cycles < 0.5f ? 0.5f : cycles;
				gain = 0.45f / std::sqrt(duty * winPower(window));
			}
			gain = gain > 2.4f ? 2.4f : gain;  // a short pulse lifted at most x2.4 (its crests rounded below)
		}
		float y = 0.f;
		if (!muted) {
			if (mode == PM_VOSIM) {
				int k = static_cast<int>(phase / width);
				if (k < pulses) {
					float v = phase / width - static_cast<float>(k);
					float s = std::sin(3.14159265f * v);
					y = std::pow(decay, static_cast<float>(k)) * s * s;
				}
			}
			else if (phase < duty) {
				float u = phase / duty;
				y = std::sin(6.2831853f * cycles * u) * win(window, u);
			}
		}
		y *= gain;
		// VOSIM is one-sided and a short pulsaret leaves some DC: none out.
		float o = y - dcX + 0.9985f * dcY;
		dcX = y;
		dcY = o + 1e-20f;
		if (!(o == o) || o > 8.f || o < -8.f) {
			reset();
			o = 0.f;
		}
		// The crests of the short pulses rounded (a soft knee toward 2; -1 dB at 1).
		return o / std::sqrt(1.f + 0.25f * o * o);
	}
	/// The mean of win^2 over the pulsaret (integrated by hand).
	static float winPower(int w) {
		static const float k[PW_COUNT] = {0.375f, 0.267f, 0.228f, 0.925f};
		return k[clampi(w, 0, PW_COUNT - 1)];
	}
};

/// The family of RACINE and SPORE (their Bodies): TONE 1 Formant (moved by the
/// filter contour, Env>Fmt: the bass that talks), TONE 2 Duty; NATIVE Mode,
/// Formant (TRACK / FIXED), Window, Mask, Decay (VOSIM), Env>Fmt. Volts, about
/// 4 V of peak as SAW; the body's drive and filter come after it.
enum Native { PN_MODE, PN_TRACK, PN_WINDOW, PN_MASK, PN_DECAY, PN_ENVFMT, PN_COUNT };
struct Source {
	Osc osc;
	void setSampleRate(float rate) { osc.setSampleRate(rate); }
	void reset() { osc.reset(); }
	void start(bool fixed) { osc.start(fixed); }
	/// `fe` the filter contour now (0..1), `mode`, `track`, `window` the stepped natives.
	float process(float hz, float tone1, float tone2, int mode, int track, int window, float mask, float decay, float envFmt, float fe) {
		float t1 = clampf(tone1 + clampf(envFmt, 0.f, 1.f) * 0.6f * clampf(fe, 0.f, 1.f), 0.f, 1.f);
		return 4.f * osc.process(hz, formantHz(hz, t1, track != 0), tone2, mode, window, mask, decay);
	}
};

}  // namespace pulsar
}  // namespace core
