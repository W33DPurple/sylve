#pragma once
// (lot 2412, moteurs) What the oscillators of this folder share: sines, blep
// residuals, a noise, a filter, a decimator. Pure C++17: no rack.hpp, nothing
// allocated, nothing locked.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "../../core/FastMath.hpp"

namespace moteurs {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
/// x less its floor (any |x| < 2^31).
inline float wrap01(float x) {
	x -= static_cast<float>(static_cast<int32_t>(x));
	return x < 0.f ? x + 1.f : x;
}
/// sin(2 pi x), any |x| < 2^31; the error is under 4e-6 (Taylor to x^9 on a quarter).
inline float sin1(float x) {
	x = wrap01(x) - 0.5f;  // -0.5..0.5, sign turned
	x = x > 0.25f ? 0.5f - x : (x < -0.25f ? -0.5f - x : x);
	const float y = x * 6.28318531f, z = y * y;
	return -y * (1.f + z * (-0.16666667f + z * (8.3333333e-3f + z * (-1.9841270e-4f + z * 2.7557319e-6f))));
}
/// 2^x (the library's own costs a hundred times a multiplication here).
inline float pow2(float x) { return core::fast::exp2(x); }
/// The two residuals of a step passed `t` samples ago (0..1): second-order polyBLEP.
inline float blepThis(float t) { return 0.5f * t * t; }
inline float blepNext(float t) {
	t = 1.f - t;
	return -0.5f * t * t;
}
/// The same of a slope's corner.
inline float blampNext(float t) {
	const float a = 0.5f * t, b = a * a;
	return 0.1875f - a + 1.5f * b - b * b;
}
inline float blampThis(float t) { return blampNext(1.f - t); }
/// Rational tanh, exact at the rails (|x| >= 3 gives 1).
inline float softClip(float x) {
	x = clampf(x, -3.f, 3.f);
	return x * (27.f + x * x) / (27.f + 9.f * x * x);
}

/// xorshift32: -> 0..1 or -1..1.
struct Rng {
	uint32_t s = 0x9E3779B9u;
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	float bi() { return uni() * 2.f - 1.f; }
};

/// Trapezoidal state-variable filter; f a fraction of the rate, q the resonance.
struct Svf {
	float g = 0.f, r = 1.f, h = 1.f, s1 = 0.f, s2 = 0.f;
	float hp = 0.f, bp = 0.f, lp = 0.f;
	void reset() { s1 = s2 = hp = bp = lp = 0.f; }
	void set(float f, float q) {
		g = std::tan(3.14159265f * clampf(f, 1e-6f, 0.49f));
		r = 1.f / q;
		h = 1.f / (1.f + r * g + g * g);
	}
	void step(float in) {
		hp = (in - r * s1 - g * s1 - s2) * h;
		bp = g * hp + s1;
		s1 = g * hp + bp;
		lp = g * bp + s2;
		s2 = g * bp + lp;
	}
};

/// Four samples in, one out: 96 taps (sinc at 0.46 of the output rate, Kaiser 6),
/// so what would fold under 0.4 of the rate is 60 dB down. Twelve samples late.
struct Down4 {
	static constexpr int kTaps = 96;
	struct Taps {
		alignas(32) float h[kTaps];
		Taps() {
			auto i0 = [](double x) {
				double s = 1., t = 1.;
				for (int k = 1; k < 30; k++) {
					t *= x / (2. * k);
					s += t * t;
				}
				return s;
			};
			double sum = 0., d[kTaps];
			for (int i = 0; i < kTaps; i++) {
				const double x = i - (kTaps - 1) * 0.5, u = 2. * x / kTaps, a = 3.14159265358979 * 0.23 * x;
				d[i] = std::sin(a) / a * i0(6. * std::sqrt(std::max(0., 1. - u * u)));
				sum += d[i];
			}
			for (int i = 0; i < kTaps; i++)
				h[i] = static_cast<float>(d[i] / sum);
		}
	};
	static const Taps& taps() {
		static const Taps t;
		return t;
	}
	const float* h = taps().h;
	alignas(32) float b[2 * kTaps] = {};
	int w = 0;
	void reset() { std::fill(b, b + 2 * kTaps, 0.f); }
	void push(float x) {
		b[w] = b[w + kTaps] = x;
		if (++w == kTaps)
			w = 0;
	}
	float out() const {
		const float* p = b + w;
		float s = 0.f;
		for (int i = 0; i < kTaps; i++)
			s += h[i] * p[i];
		return s;
	}
};

/// A slow high-pass: takes the direct part away (5 Hz).
struct DcBlock {
	float x1 = 0.f, y1 = 0.f, k = 0.999f;
	void setSampleRate(float sr) { k = 1.f - 31.4f / sr; }
	void reset() { x1 = y1 = 0.f; }
	float process(float x) {
		const float y = x - x1 + k * y1;
		x1 = x;
		y1 = std::fabs(y) < 1e-15f ? 0.f : y;
		return y;
	}
};

/// A model changed without a click: the sound ducks for two milliseconds, the
/// model turns at the bottom.
struct Duck {
	int now = 0;
	float g = 1.f, step = 0.01f;
	void setSampleRate(float sr) { step = 500.f / sr; }
	void set(int m) {
		now = m;
		g = 1.f;
	}
	/// One sample; true when `now` has just turned.
	bool tick(int want) {
		if (want != now) {
			g -= step;
			if (g > 0.f)
				return false;
			g = 0.f;
			now = want;
			return true;
		}
		g = std::min(1.f, g + step);
		return false;
	}
};

/// A value led to its target over a control tick.
struct Ramp {
	float v = 0.f, d = 0.f;
	void to(float target, float inv) { d = (target - v) * inv; }
	void snap(float x) {
		v = x;
		d = 0.f;
	}
	float next() { return v += d; }
};

}  // namespace moteurs
