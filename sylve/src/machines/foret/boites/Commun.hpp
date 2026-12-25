#pragma once
// FORÊT — the drum boxes other than Roland's big ones (lot 2412, 2026-12-24):
// what their voices share. Pure C++17, no Rack, nothing allocated or locked.
//
// A voice is a kind (Boites.hpp's list), ten controls 0..1 in FORÊT's order
// (TUNE, DECAY, CTRL 1, CTRL 2, six extras), a pitch in octaves and the pad's
// pressure. Its coefficients move every 16 samples of its own clock (never by the
// block of the host), so the block size changes nothing.
#include <cmath>
#include <cstdint>

namespace foret {
namespace boites {

constexpr float kTau = 6.2831853f;
constexpr int kTick = 16;

inline float sat01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
/// a .. b, exponential, over 0..1.
inline float expo(float a, float b, float t) { return a * std::pow(b / a, sat01(t)); }
/// 2^x, exact at whole x (a pitch that has settled is exactly in tune).
inline float fexp2(float x) {
	x = x < -20.f ? -20.f : (x > 20.f ? 20.f : x);
	int i = static_cast<int>(x + 64.f) - 64;
	float f = x - static_cast<float>(i);
	float m = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0013041f))));
	union {
		uint32_t u;
		float v;
	} e;
	e.u = static_cast<uint32_t>(i + 127) << 23;
	return m * e.v;
}
/// sin(2 pi p), p any phase in turns.
inline float sine(float p) {
	p -= std::floor(p);
	float x = p < 0.25f ? p : (p < 0.75f ? 0.5f - p : p - 1.f);  // -1/4 .. 1/4
	float t = x * kTau, t2 = t * t;
	return t * (1.f + t2 * (-0.16666667f + t2 * (0.0083333f + t2 * (-0.00019841f + t2 * 2.7e-6f))));
}
inline float tri(float p) {
	p -= std::floor(p);
	return p < 0.25f ? 4.f * p : (p < 0.75f ? 2.f - 4.f * p : 4.f * p - 4.f);
}
inline float tanhF(float x) {
	x = x > 4.f ? 4.f : (x < -4.f ? -4.f : x);
	float x2 = x * x;
	float y = x * (10395.f + x2 * (1260.f + x2 * 21.f)) / (10395.f + x2 * (4725.f + x2 * (210.f + x2)));
	return y > 1.f ? 1.f : (y < -1.f ? -1.f : y);
}
/// A square whose edges are softened (polyBLEP); `dt` its step in turns.
inline float square(float p, float dt) {
	auto blep = [dt](float t) {
		if (t < dt) {
			t /= dt;
			return t + t - t * t - 1.f;
		}
		if (t > 1.f - dt) {
			t = (t - 1.f) / dt;
			return t * t + t + t + 1.f;
		}
		return 0.f;
	};
	float q = p + 0.5f;
	q -= q >= 1.f ? 1.f : 0.f;
	return (p < 0.5f ? 1.f : -1.f) + blep(p) - blep(q);
}

/// An overdrive that keeps the level: d 0 (nearly clean) .. 1; `most` its gain at 1.
inline float drive(float x, float d, float most) {
	float g = 1.f + most * d * d;
	return tanhF(g * x) * mix(1.313f, 1.f, sat01((g - 1.f) * 0.33f));
}
/// A clipper with a corner: straight, then flat at 1.
inline float clipF(float x) {
	x = x > 1.f ? 1.f : (x < -1.f ? -1.f : x);
	return 1.5f * x - 0.5f * x * x * x;
}
/// A saw rising from 0, its edge softened (polyBLEP).
inline float saw(float p, float dt) {
	p += 0.5f;
	p -= std::floor(p);
	float y = 2.f * p - 1.f;
	if (p < dt) {
		float t = p / dt;
		y -= t + t - t * t - 1.f;
	}
	else if (p > 1.f - dt) {
		float t = (p - 1.f) / dt;
		y -= t * t + t + t + 1.f;
	}
	return y;
}
/// The noise of sample `n`: the same at every reading (-1 .. 1).
inline float hashNoise(int n) {
	uint32_t h = static_cast<uint32_t>(n) * 0x9E3779B1u;
	h ^= h >> 15;
	h *= 0x85EBCA77u;
	h ^= h >> 13;
	h *= 0xC2B2AE3Du;
	h ^= h >> 16;
	return static_cast<float>(static_cast<int32_t>(h)) * 4.6566129e-10f;
}

struct Rand {
	uint32_t s = 0x1F123BB5u;
	float next() {  // -1 .. 1
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * 4.6566129e-10f;
	}
};

/// A two-pole state variable filter (trapezoidal). k = 1/Q.
struct Filt {
	float a = 0.f, b = 0.f, g = 0.1f, k = 1.f, h = 0.8f;
	float lp = 0.f, bp = 0.f, hp = 0.f;
	void set(float hz, float q, float sr) {
		hz = hz < 10.f ? 10.f : (hz > 0.45f * sr ? 0.45f * sr : hz);
		g = std::tan(0.5f * kTau * hz / sr);
		k = 1.f / q;
		h = 1.f / (1.f + g * (g + k));
	}
	void run(float x) {
		hp = (x - (g + k) * a - b) * h;
		bp = g * hp + a;
		a = g * hp + bp;
		lp = g * bp + b;
		b = g * bp + lp;
	}
	void clear() { a = b = lp = bp = hp = 0.f; }
};

/// A struck tank (a coil and its capacitor, a bridged T, a phase-shift stage that
/// does not quite oscillate): a sine that dies. strike() gives it energy.
struct Tank {
	float re = 0.f, im = 0.f, c = 0.f, s = 0.f;
	void set(float hz, float t60, float sr) {
		if (hz > 0.45f * sr) {
			c = s = 0.f;
			return;
		}
		float a = std::exp(-6.9077553f / ((t60 < 0.002f ? 0.002f : t60) * sr));
		c = a * std::cos(kTau * hz / sr);
		s = a * std::sin(kTau * hz / sr);
	}
	float run(float x) {
		float r = re * c - im * s + x;
		im = re * s + im * c;
		re = r;
		return im;
	}
	/// The same, for a voice of many (the exponential exact, the turn by sine()).
	void tune(float hz, float t60, float sr) {
		float f = hz / sr;
		if (f > 0.45f) {
			c = s = 0.f;
			return;
		}
		float a = std::exp(-6.9077553f / ((t60 < 0.002f ? 0.002f : t60) * sr));
		c = a * sine(f + 0.25f);
		s = a * sine(f);
	}
	float power() const { return re * re + im * im; }
	void clear() { re = im = 0.f; }
};

/// The 18-stage shift register with taps 13 and 18 (the noise of the DR-110, and the
/// kind of register a "digital" noise comes from), clocked at `hz`.
struct Register {
	uint32_t r = 0x2A5F1u;
	float at = 0.f, out = 0.f;
	int bit() {
		uint32_t b = ((r >> 17) ^ (r >> 12)) & 1u;
		r = ((r << 1) | b) & 0x3FFFFu;
		return static_cast<int>(b);
	}
	/// The mean of the bits of one sample (several clocks a sample), or the bit held.
	float run(float hz, float sr) {
		at += hz / sr;
		if (at >= 1.f) {
			int n = 0, sum = 0;
			while (at >= 1.f && n < 16) {
				at -= 1.f;
				sum += bit() ? 1 : -1;
				n++;
			}
			out = static_cast<float>(sum) / static_cast<float>(n);
		}
		return out;
	}
};

}  // namespace boites
}  // namespace foret
