// Small parts shared by the engine. Nothing here knows about Rack.
//
// References used in the comments of src/dsp:
//   [SD]  Solina String Ensemble, Service Information 0476 (Eminent B.V.),
//         ref/docs/ARP_Solina_Schematics.pdf. Page 7 of the file is the
//         schematic diagram, sheet 015.0212; page 2 the layout of the
//         instrument and its jacks; page 6 the signal flow diagram 015.0214.
//         The ARP String Ensemble is this instrument under another badge.
//   [JH]  J. Haible, "JH. String Ensemble / Triple Chorus", ref/docs/
//         haible_triple_chorus.html: how the two modulation oscillators make
//         three phases, the 12 kHz filter in front of the lines, the diode
//         that bends the modulation in the clock oscillators.
//   tools/derive.py computes every number below from the component values.
// A value followed by (est.) is not on the documents.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace solina {

static constexpr float kPi = 3.14159265358979f;

inline float clampf(float v, float lo, float hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

/** What a cable may bring: NaN and infinities become 0. */
inline float sanitize(float v) {
	return std::isfinite(v) ? v : 0.f;
}

/** Coefficient of a one-pole lag that covers 63 % of a step in `seconds`. */
inline float lagCoef(float seconds, float dt) {
	return 1.f - std::exp(-dt / std::max(seconds, 1e-6f));
}

/** One resistor, one capacitor. */
struct OnePole {
	float a = 1.f, z = 0.f;

	void set(float hz, float sampleRate) {
		a = 1.f - std::exp(-2.f * kPi * std::min(hz, 0.45f * sampleRate) / sampleRate);
	}
	void reset() {
		z = 0.f;
	}
	float lowpass(float x) {
		z += a * (x - z);
		return z;
	}
	float highpass(float x) {
		return x - lowpass(x);
	}
};

/** Second-order low-pass: a Sallen-Key stage around an emitter follower. */
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;

	void setLowpass(float hz, float q, float sampleRate) {
		float w = 2.f * kPi * clampf(hz / sampleRate, 1e-5f, 0.45f);
		float cs = std::cos(w), alpha = std::sin(w) / (2.f * q);
		float norm = 1.f / (1.f + alpha);
		b0 = b2 = 0.5f * (1.f - cs) * norm;
		b1 = (1.f - cs) * norm;
		a1 = -2.f * cs * norm;
		a2 = (1.f - alpha) * norm;
	}
	void reset() {
		z1 = z2 = 0.f;
	}
	float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};

/** A resistor with a capacitor across it, feeding a load: flat up to `zero`,
then rising 6 dB per octave up to `pole`. */
struct Lead {
	OnePole pole;
	float boost = 0.f;

	void set(float zeroHz, float poleHz, float sampleRate) {
		float p = std::min(poleHz, 0.45f * sampleRate);
		pole.set(p, sampleRate);
		boost = p / zeroHz - 1.f;
	}
	void reset() {
		pole.reset();
	}
	float process(float x) {
		return x + boost * pole.highpass(x);
	}
};

}  // namespace solina
