// Small helpers shared by the engine of the Arbhar: constants, clamps, a
// deterministic random generator, a cubic read and the soft limiter. Free of
// <rack.hpp>: the tests and the renders build it with the host compiler.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace arbhar {

constexpr float kPi = 3.14159265358979323846f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

inline float finite(float x) {
	return std::isfinite(x) ? x : 0.f;
}

/** A small deterministic generator (xorshift32): the same seed and the same
events give the same cloud. Taken from GRANULAR/src/dsp/Common.hpp of this
repository (same author, same licence). */
struct Rng {
	uint32_t s = 0x9E3779B9u;
	void seed(uint32_t v) {
		v ^= v >> 16;
		v *= 0x7FEB352Du;
		v ^= v >> 15;
		v *= 0x846CA68Bu;
		v ^= v >> 16;
		s = v ? v : 0x9E3779B9u;
		for (int i = 0; i < 16; i++)
			next();
	}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	/** 0 <= u < 1 */
	float uni() {
		return (next() >> 8) * (1.f / 16777216.f);
	}
	/** -1 <= u < 1 */
	float bi() {
		return 2.f * uni() - 1.f;
	}
	bool coin(float pTrue) {
		return uni() < pTrue;
	}
};

/** Four-point cubic (Hermite) interpolation between y1 and y2. */
inline float hermite(float y0, float y1, float y2, float y3, float t) {
	float c1 = 0.5f * (y2 - y0);
	float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
	float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
	return ((c3 * t + c2) * t + c1) * t + y1;
}

/** The analogue limiter of the input stage [Manual p.10: "the input stage
incorporates analogue limiting. This allows arbhar to saturate rather than
digitally clip"]. The curve is an estimate: untouched up to 5 V (a Eurorack
signal at unity passes clean), then a soft knee that never passes 7 V (est.). */
inline float inputLimiter(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 5.f)
		return v;
	float y = 5.f + 2.f * std::tanh((a - 5.f) * 0.5f);
	return v < 0.f ? -y : y;
}

/** A one-pole smoother of a control, per sample. */
struct Slew {
	float y = 0.f;
	bool primed = false;
	float run(float target, float coeff) {
		if (!primed) {
			y = target;
			primed = true;
		}
		y += coeff * (target - y);
		return y;
	}
};

/** Coefficient of a one-pole filter with time constant `tau` seconds. */
inline float onePoleCoeff(float tau, float fs) {
	return 1.f - std::exp(-1.f / std::max(1e-6f, tau * fs));
}

}  // namespace arbhar
