// Small pieces shared by the Data Bender engine: a random generator, a state
// variable filter, the reading of the long memory between samples. Free of
// <rack.hpp>.
#pragma once
#include <cmath>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846  // not in strict C++17 on MinGW
#endif

namespace databender {

/** xorshift32: the dice of Macro mode, the dropouts, the dust of the vinyl.
Seeded, so that a test or a render repeats exactly. */
struct Rng {
	uint32_t s = 0x9E3779B9u;
	void seed(uint32_t v) {
		s = v ? v : 0x9E3779B9u;
	}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	/** [0, 1) */
	float uniform() {
		return (next() >> 8) * (1.f / 16777216.f);
	}
	/** [-1, 1) */
	float bipolar() {
		return 2.f * uniform() - 1.f;
	}
	/** an integer in [lo, hi] */
	int range(int lo, int hi) {
		if (hi <= lo)
			return lo;
		return lo + int(next() % uint32_t(hi - lo + 1));
	}
};

/** A two-pole state variable filter (topology-preserving transform, after
A. Zavalishin, "The Art of VA Filter Design"), low and high pass outputs. */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float g = 0.f, k = 1.4142f, a1 = 0.f, a2 = 0.f, a3 = 0.f;

	void set(float fc, float q, float fs) {
		fc = std::fmin(std::fmax(fc, 5.f), 0.45f * fs);
		g = std::tan(float(M_PI) * fc / fs);
		k = 1.f / q;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void reset() {
		ic1 = ic2 = 0.f;
	}
	/** One sample; low and high pass out. */
	void process(float x, float& lp, float& hp) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		lp = v2;
		hp = x - k * v1 - v2;
	}
};

/** One pole low pass, a coefficient from a cutoff. */
inline float onePoleCoef(float fc, float fs) {
	return 1.f - std::exp(-2.f * float(M_PI) * fc / fs);
}

/** 4-point Hermite interpolation between y1 and y2, t in [0, 1). */
inline float hermite(float y0, float y1, float y2, float y3, float t) {
	float c1 = 0.5f * (y2 - y0);
	float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
	float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
	return ((c3 * t + c2) * t + c1) * t + y1;
}

inline float clamp01(float x) {
	return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
}

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

}  // namespace databender
