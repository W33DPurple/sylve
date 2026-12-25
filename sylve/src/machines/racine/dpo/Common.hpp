// Small pieces shared by the DPO engine. Free of <rack.hpp>.
#pragma once
#include <array>
#include <cmath>

namespace dpo {

static constexpr float kPi = 3.14159265358979323846f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: anything, including NaN. */
inline float sanitize(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** Two-sample polynomial correction of a unit step at phase 0 (polyBLEP). */
inline float polyBlep(float t, float dt) {
	if (dt <= 0.f)
		return 0.f;
	if (t < dt) {
		t /= dt;
		return t + t - t * t - 1.f;
	}
	if (t > 1.f - dt) {
		t = (t - 1.f) / dt;
		return t * t + t + t + 1.f;
	}
	return 0.f;
}

/** A gate input with hysteresis: true once per rising edge. Thresholds (est.)
1.5 V up, 0.8 V down: the STRIKE input "expects 8 to 10 V" [Manual p.9]. */
struct Trigger {
	bool high = false;
	bool process(float v, float on = 1.5f, float off = 0.8f) {
		if (high) {
			if (v < off)
				high = false;
			return false;
		}
		if (v >= on) {
			high = true;
			return true;
		}
		return false;
	}
};

/** FIR low-pass that brings the oversampled signals back to the host rate:
48 taps, Blackman window, cutoff 0.45 of the host rate. Taken from
BUCHLA200/src/dsp/ComplexWave.hpp (b259::Decimator) of this repository, same
author, GPL-3.0-or-later. */
template <int OS>
struct Decimator {
	static constexpr int kTaps = 48;
	std::array<float, kTaps> h{};
	std::array<float, kTaps * 2> buf{};
	int pos = 0;

	Decimator() {
		const float fc = 0.45f / OS;  // cycles per oversampled sample
		float sum = 0.f;
		for (int i = 0; i < kTaps; i++) {
			float n = i - (kTaps - 1) * 0.5f;
			float sinc = n == 0.f ? 2.f * fc : std::sin(2.f * kPi * fc * n) / (kPi * n);
			float w = 0.42f - 0.5f * std::cos(2.f * kPi * i / (kTaps - 1)) + 0.08f * std::cos(4.f * kPi * i / (kTaps - 1));
			h[i] = sinc * w;
			sum += h[i];
		}
		for (float& c : h)
			c /= sum;
	}
	void reset() {
		buf.fill(0.f);
	}
	/** The buffer is written twice so that a read is one straight loop. */
	void push(float x) {
		buf[pos] = x;
		buf[pos + kTaps] = x;
		pos = (pos + 1) % kTaps;
	}
	float read() const {
		const float* b = &buf[pos];
		float y = 0.f;
		for (int i = 0; i < kTaps; i++)
			y += h[i] * b[i];
		return y;
	}
};

}  // namespace dpo
