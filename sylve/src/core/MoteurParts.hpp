#pragma once
// (2026-12-24, lot 2412 moteurs) Small parts shared by the engines of that lot
// (core/Benjolin.hpp, racine/Syrinx.hpp, racine/Sid.hpp, racine/Oscar.hpp).
// Pure C++17, no Rack header, nothing allocated.
#include <cmath>
#include <cstdint>
#include <cstring>

namespace core {
namespace mot {

inline float clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

/// 2^x within 0.01 % for |x| < 30.
inline float exp2(float x) {
	x = clamp(x, -30.f, 30.f);
	const float fl = std::floor(x), f = x - fl;
	const float p = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0013334f))));
	const uint32_t bits = static_cast<uint32_t>(static_cast<int>(fl) + 127) << 23;
	float e;
	std::memcpy(&e, &bits, sizeof(e));
	return p * e;
}
/// tanh, bounded, smooth (a Pade; within 2.5 %).
inline float sat(float x) {
	x = clamp(x, -3.f, 3.f);
	const float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}
/// tan(pi hz / sr) for the trapezoidal filters, hz kept in 5 Hz .. 0.45 sr.
inline float warp(float hz, float sr) {
	const float x = 3.14159265f * clamp(hz, 5.f, 0.45f * sr) / sr, x2 = x * x;
	return x * (945.f - 105.f * x2 + x2 * x2) / (945.f - 420.f * x2 + 15.f * x2 * x2);
}

/// A signal made of steps, band-limited (polyBLEP): step(h, x) for each jump of
/// `h` that happened `x` samples ago (0..1), then out(value now). One sample late.
struct Edge {
	float prev = 0.f, cPrev = 0.f, cCur = 0.f;
	void reset() { prev = cPrev = cCur = 0.f; }
	void step(float h, float x) {
		x = clamp(x, 0.f, 1.f);
		cPrev += 0.5f * h * x * x;
		cCur -= 0.5f * h * (1.f - x) * (1.f - x);
	}
	float out(float cur) {
		const float o = prev + cPrev;
		prev = cur + cCur;
		cPrev = cCur = 0.f;
		return o;
	}
};

/// A trapezoidal state-variable filter, 12 dB/oct: low, band, high at once. k = 1/Q.
struct Svf {
	float s1 = 0.f, s2 = 0.f, lp = 0.f, bp = 0.f, hp = 0.f;
	void reset() { s1 = s2 = lp = bp = hp = 0.f; }
	void step(float x, float g, float k) {
		hp = (x - (k + g) * s1 - s2) / (1.f + g * (k + g));
		bp = g * hp + s1;
		lp = g * bp + s2;
		s1 = g * hp + bp;
		s2 = g * bp + lp;
	}
	/// The band's store held under +-`v` (softly), for a filter that rings: call after step().
	void bound(float v) { s1 = v * sat(s1 / v); }
};

/// Four equal one-poles in a loop (24 dB/oct), the loop solved, its input saturated.
struct Lp4 {
	float s[4] = {};
	void reset() { s[0] = s[1] = s[2] = s[3] = 0.f; }
	/// x in volts, g = warp(), k 0..4 (4 = it sings), `head` volts the input holds.
	float step(float x, float g, float k, float head) {
		const float a = 1.f / (1.f + g), G = g * a;
		const float S = a * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float u = (x - k * S) / (1.f + k * G * G * G * G);
		u = head * sat(u / head);
		for (int i = 0; i < 4; i++) {
			const float v = (u - s[i]) * G;
			const float y = v + s[i];
			s[i] = y + v;
			u = y;
		}
		return u;
	}
};

/// The DC of a mix taken off (one pole at 8 Hz).
struct Dc {
	float x1 = 0.f, y1 = 0.f, r = 0.999f;
	void setSampleRate(float sr) { r = 1.f - 6.2831853f * 8.f / sr; }
	void reset() { x1 = y1 = 0.f; }
	float process(float x) {
		y1 = x - x1 + r * y1;
		x1 = x;
		return y1;
	}
};

}  // namespace mot
}  // namespace core
