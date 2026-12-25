// What the two engines share: small filters and helpers. Free of <rack.hpp>
// (see tests/ and tools/render.cpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace modfx {

static constexpr float kPi = 3.14159265358979f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a jack: anything, including NaN and infinities. Kept
within +/-24 V, above any real signal of Rack. */
inline float sanitize(float v) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -24.f, 24.f);
}

/** Coefficient of a one-pole lag of time constant `seconds`. */
inline float lagCoef(float seconds, float sampleRate) {
	return 1.f - std::exp(-1.f / (seconds * sampleRate));
}

/** First-order low-pass (trapezoidal): stable while its frequency moves,
which is what the photocells of the Uni-Vibe make it do. */
struct OnePole {
	float G = 0.f, s = 0.f;

	void set(float hz, float sampleRate) {
		float g = std::tan(kPi * clampf(hz, 0.01f, 0.45f * sampleRate) / sampleRate);
		G = g / (1.f + g);
	}
	float lp(float x) {
		float v = (x - s) * G;
		float y = v + s;
		s = y + v;
		return y;
	}
	/** The same with the coefficient G = g / (1 + g) given at each sample. */
	float lpG(float x, float coefficient) {
		float v = (x - s) * coefficient;
		float y = v + s;
		s = y + v;
		return y;
	}
	float hp(float x) {
		return x - lp(x);
	}
	void clear() {
		s = 0.f;
	}
};

/** Second-order low-pass (fixed frequency). */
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

/** An amplifier that reaches its supply: straight up to 60 % of `limit`,
then rounded, never beyond `limit`. Harder than a tanh, as an operational
amplifier with feedback is. */
inline float ampClip(float x, float limit) {
	float t = std::fabs(x) / limit;
	if (t < 0.6f)
		return x;
	float y = limit * (0.6f + 0.4f * std::tanh((t - 0.6f) * 2.5f));
	return x < 0.f ? -y : y;
}

/** Cheap white noise, uniform in -1..1. */
struct Noise {
	uint32_t state = 0x2545F491u;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

/** Measures the period of a clock on a jack. A period is believed between
1 ms and 4 s; after 4 s of silence the next edge starts a new measure. */
struct ClockReader {
	bool high = false, seen = false;
	int count = 0;
	float period = 0.f;  // seconds, 0 while unknown

	void reset() {
		high = seen = false;
		count = 0;
		period = 0.f;
	}
	void process(float volts, bool connected, float sampleRate) {
		if (!connected) {
			reset();
			return;
		}
		float v = sanitize(volts);
		count++;
		if (!high && v >= 1.f) {
			high = true;
			float p = count / sampleRate;
			if (seen && p > 0.001f && p < 4.f)
				period = p;
			seen = true;
			count = 0;
		}
		else if (high && v < 0.5f) {
			high = false;
		}
		if (count > 4.f * sampleRate) {
			seen = false;
			count = 0;
		}
	}
};

}  // namespace modfx
