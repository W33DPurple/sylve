// What the circuits of the Synthi AKS share: constants, laws, small filters,
// the random source. Free of <rack.hpp>: the engine is tested with the host
// compiler (tests/test_synthi.cpp).
//
// Sources, quoted in the comments of src/dsp by their short name (the files
// are under ref/, listed in ref/SOURCES.md):
//   [Handbook] P. Grogono, "The Synthi Educational Handbook", Electronic Music
//       Studios of America, April 1972: chapter I lists every device with its
//       range, levels, control sensitivity and matrix rows / columns (pages
//       14-17 of the scan), chapters II-IV the experiments (patches by pin).
//   [Hinton] G. Hinton, "A Guide to EMS: VCS3 and Synthi A/AKS Modifications
//       and Servicing", hinton-instruments.co.uk: the pins (2k7 5 %, red 2 %),
//       the unbuffered matrix driven from the level pots, the calibration list
//       (filter in oscillation at FREQUENCY 5 = 261 Hz, filtering below
//       RESPONSE 5 and oscillation above), the KS sequencer.
//   [CF] F. Fontana, M. Civolani: the nonlinear model of the VCS3 diode ladder
//       (DAFx 2008, IEEE TASL 2010), its four state equations as restated in
//       [Griffin] "An Efficient Three-State Model of the EMS VCS3 VCF" (2026),
//       section 2.
// Whatever is not from one of them is marked "(est.)".
//
// Voltages are those of the machine, one for one: the oscillators give 2 V
// peak to peak, the control inputs take 0.32 V per octave. Only the outputs
// added for Rack are scaled (Synth.hpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace synthi {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kTwoPi = 6.28318530718f;
static constexpr float kFreqC4 = 261.6256f;
/** kT/q at 27 degrees. */
static constexpr float kVt = 0.02585f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What a jack or a pin may bring: anything. Not-a-number becomes 0. */
inline float sanitize(float v, float limit = 15.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** tanh by its continued fraction cut at the seventh order: within 2e-4 up
to 4.5, taken as 1 beyond (as in ARP2600/src/dsp/Common.hpp). */
inline float tanhFast(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2))) / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

/** A stage that runs out of room at `limit` volts: linear to 80 % of it,
then rounded (est.: the knees of the Synthi's amplifiers are not documented). */
inline float softLimit(float v, float limit) {
	float knee = 0.8f * limit, room = limit - knee;
	if (v > knee)
		return knee + room * tanhFast((v - knee) / room);
	if (v < -knee)
		return -knee + room * tanhFast((v + knee) / room);
	return v;
}

/** One resistor and one capacitor. */
struct Pole {
	float y = 0.f;
	float low(float x, float g) {
		y += g * (x - y);
		return y;
	}
	float high(float x, float g) {
		y += g * (x - y);
		return x - y;
	}
};

inline float poleGainHz(float hz, float sampleTime) {
	return 1.f - std::exp(-kTwoPi * hz * sampleTime);
}

/** A second-order section (transposed direct form II), for the decimation
of the oversampled filter. */
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;
	void lowpass(float fc, float sr, float q) {
		float w = kTwoPi * std::min(fc, 0.49f * sr) / sr;
		float c = std::cos(w), al = std::sin(w) / (2.f * q);
		float n = 1.f / (1.f + al);
		b0 = b2 = 0.5f * (1.f - c) * n;
		b1 = (1.f - c) * n;
		a1 = -2.f * c * n;
		a2 = (1.f - al) * n;
	}
	void clear() {
		z1 = z2 = 0.f;
	}
	float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};

/** The random source: xorshift. */
struct Random {
	uint32_t state = 0x2545F491u;
	void seed(uint32_t s) {
		state = s ? s : 1u;
	}
	/** Uniform on [-1, 1). */
	float uniform() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (state >> 8) * (2.f / 16777216.f) - 1.f;
	}
};

/** The band-limited step and ramp corrections of the oscillators: the
two-sample polynomial forms. `t` is the phase from the discontinuity (0..1),
`dt` the phase increment. polyBlep is for a step of 2 (from +1 to -1, as the
wrap of a 2t-1 ramp): add (jump / 2) * polyBlep. polyBlamp is for a change of
slope of 1 per unit of phase: add (change * dt) * polyBlamp. */
inline float polyBlep(float t, float dt) {
	if (t < dt) {
		float x = t / dt;
		return x + x - x * x - 1.f;
	}
	if (t > 1.f - dt) {
		float x = (t - 1.f) / dt;
		return x * x + x + x + 1.f;
	}
	return 0.f;
}
inline float polyBlamp(float t, float dt) {
	if (t < dt) {
		float x = t / dt - 1.f;
		return -x * x * x / 3.f;
	}
	if (t > 1.f - dt) {
		float x = (t - 1.f) / dt + 1.f;
		return x * x * x / 3.f;
	}
	return 0.f;
}

inline float wrap01(float x) {
	return x - std::floor(x);
}

}  // namespace synthi
