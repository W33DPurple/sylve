// What the three engines share: small helpers. Nothing here knows about Rack.
//
// Conventions of the plugin, adapted from the 200 series to Rack:
//   - control voltages 0 to 10 V (as on the hardware);
//   - pulses 10 V. The hardware sends a 10 to 15 V spike well under a
//     millisecond wide; the engines send 10 V for 1 ms, which every Rack module
//     sees, and accept anything that rises above 2 V;
//   - audio +/-5 V.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace b200 {

static constexpr float kPi = 3.14159265358979f;

/** Width of the pulses sent, in seconds. */
static constexpr float kPulseWidth = 1e-3f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: anything, including NaN. */
inline float sanitize(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** Small pseudo-random generator (xorshift32), for the noise only: the
"random" voltages of the 266 come from its shift registers, as on the
hardware. */
struct Rng {
	uint32_t state = 0x9E3779B9u;

	void seed(uint32_t s) {
		state = s ? s : 0x9E3779B9u;
	}
	uint32_t next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return state;
	}
	/** -1 to 1 */
	float uniform() {
		return (float) (int32_t) next() * (1.f / 2147483648.f);
	}
	/** Sum of two: triangular, variance 2/3, never beyond +/-2. */
	float triangular() {
		return uniform() + uniform();
	}
};

/** A pulse input: tells when the voltage rises. The hysteresis keeps a slow
or noisy edge from counting twice. */
struct PulseInput {
	bool high = false;

	/** True on the sample where the voltage goes above 2 V. */
	bool process(float v) {
		if (high) {
			if (v < 1.f)
				high = false;
			return false;
		}
		if (v > 2.f) {
			high = true;
			return true;
		}
		return false;
	}
};

/** A pulse output: 10 V for kPulseWidth. */
struct PulseOutput {
	float remaining = 0.f;

	void fire() {
		remaining = kPulseWidth;
	}
	float process(float sampleTime) {
		if (remaining <= 0.f)
			return 0.f;
		remaining -= sampleTime;
		return 10.f;
	}
};

/** First-order analog section (b0 + b1 s) / (a0 + a1 s), bilinear. */
struct Analog1 {
	double n0 = 1.0, n1 = 0.0, d1 = 0.0;
	double x1 = 0.0, y1 = 0.0;

	void set(double b0, double b1, double a0, double a1, double sampleRate) {
		const double k = 2.0 * sampleRate;
		const double norm = 1.0 / (a0 + a1 * k);
		n0 = (b0 + b1 * k) * norm;
		n1 = (b0 - b1 * k) * norm;
		d1 = (a0 - a1 * k) * norm;
	}
	void reset() {
		x1 = y1 = 0.0;
	}
	double process(double x) {
		double y = n0 * x + n1 * x1 - d1 * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

/** Second-order analog section (b0 + b1 s + b2 s^2) / (a0 + a1 s + a2 s^2),
bilinear. a2 must not be zero. */
struct Analog2 {
	double n0 = 1.0, n1 = 0.0, n2 = 0.0, d1 = 0.0, d2 = 0.0;
	double z1 = 0.0, z2 = 0.0;

	void set(double b0, double b1, double b2, double a0, double a1, double a2, double sampleRate) {
		const double k = 2.0 * sampleRate;
		const double norm = 1.0 / (a0 + a1 * k + a2 * k * k);
		n0 = (b0 + b1 * k + b2 * k * k) * norm;
		n1 = (2.0 * b0 - 2.0 * b2 * k * k) * norm;
		n2 = (b0 - b1 * k + b2 * k * k) * norm;
		d1 = (2.0 * a0 - 2.0 * a2 * k * k) * norm;
		d2 = (a0 - a1 * k + a2 * k * k) * norm;
	}
	void reset() {
		z1 = z2 = 0.0;
	}
	double process(double x) {
		double y = n0 * x + z1;
		z1 = n1 * x - d1 * y + z2;
		z2 = n2 * x - d2 * y;
		return y;
	}
};

}  // namespace b200
