// Small helpers shared by the engine, the tests and the tools. Nothing here
// knows about Rack. clampf, sanitize, sin2pi and Schmitt come from
// DRONES/src/dsp/Common.hpp of this same repository.
#pragma once
#include <cmath>
#include <cstdint>

namespace bia {

constexpr double kPi = 3.14159265358979323846;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: anything, including NaN. */
inline float sanitize(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** x - floor(x), in [0, 1). */
inline double wrap01(double x) {
	double r = x - (double) (long long) x;
	if (r < 0.0)
		r += 1.0;
	return r >= 1.0 ? 0.0 : r;
}

/** sin(2 pi x) for x in [0, 1), to 1e-11 (DRONES/src/dsp/Common.hpp). */
inline double sin2pi(double x) {
	double y = x - 0.5;
	if (y > 0.25)
		y = 0.5 - y;
	else if (y < -0.25)
		y = -0.5 - y;
	double z = 2.0 * kPi * y;
	double z2 = z * z;
	double p = -1.0 / 1307674368000.0;
	p = p * z2 + 1.0 / 6227020800.0;
	p = p * z2 - 1.0 / 39916800.0;
	p = p * z2 + 1.0 / 362880.0;
	p = p * z2 - 1.0 / 5040.0;
	p = p * z2 + 1.0 / 120.0;
	p = p * z2 - 1.0 / 6.0;
	p = p * z2 + 1.0;
	return -z * p;
}

/** A trigger input with two thresholds; `process` is true on the sample of
the rising edge. */
struct Schmitt {
	bool state = false;

	void reset() {
		state = false;
	}
	bool process(float v, float low, float high) {
		if (!state && v >= high) {
			state = true;
			return true;
		}
		if (state && v <= low)
			state = false;
		return false;
	}
};

/** One biquad section, transposed direct form II. */
struct Biquad {
	double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
	double z1 = 0, z2 = 0;

	void reset() {
		z1 = z2 = 0;
	}
	double process(double x) {
		double y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
	/** Low pass by the bilinear transform: cutoff `fc` at rate `fs`. */
	void lowpass(double fc, double fs, double q) {
		double k = std::tan(kPi * fc / fs);
		double norm = 1.0 / (1.0 + k / q + k * k);
		b0 = k * k * norm;
		b1 = 2.0 * b0;
		b2 = b0;
		a1 = 2.0 * (k * k - 1.0) * norm;
		a2 = (1.0 - k / q + k * k) * norm;
	}
};

}  // namespace bia
