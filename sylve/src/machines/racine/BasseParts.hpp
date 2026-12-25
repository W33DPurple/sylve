#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs, second list): what the bass
// engines of that list share (Monomachine.hpp, Mother32.hpp, Sub37.hpp,
// MicroBrute.hpp). Pure C++17, nothing allocated, nothing locked.
#include "../../core/Halfband.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace racine {
namespace basse {

inline float clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return clamp(x, 0.f, 1.f); }
/// tanh, bounded, smooth (a Pade; within 2.5 %).
inline float sat(float x) {
	x = clamp(x, -3.f, 3.f);
	const float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}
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
/// tan(pi hz / sr) for the trapezoidal filters, hz kept in 5 Hz .. 0.45 sr.
inline float warp(float hz, float sr) {
	const float x = 3.14159265f * clamp(hz, 5.f, 0.45f * sr) / sr, x2 = x * x;
	return x * (945.f - 105.f * x2 + x2 * x2) / (945.f - 420.f * x2 + 15.f * x2 * x2);
}
/// sin(2 pi t), any t (a parabola corrected, within 0.1 %).
inline float sine(float t) {
	t -= std::floor(t);
	const float x = t < 0.5f ? 4.f * t * (2.f - 4.f * t) : -4.f * (t - 0.5f) * (4.f - 4.f * t);
	return x * (0.775f + 0.225f * std::fabs(x));
}
/// -1 .. 1, from -1 at 0 to 1 at a half.
inline float triangle(float t) {
	t -= std::floor(t);
	return t < 0.5f ? 4.f * t - 1.f : 3.f - 4.f * t;
}

struct Noise {
	uint32_t s = 0x1234567u;
	void reset() { s = 0x1234567u; }
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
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

/// A step corrected over two samples (polyBLEP); the signal comes out one sample late.
struct Edge {
	float prev = 0.f, cPrev = 0.f, cCur = 0.f;
	void reset() { prev = cPrev = cCur = 0.f; }
	/// A jump of `h`, `x` samples ago (0..1).
	void step(float h, float x) {
		x = clamp01(x);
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

/// A ramp that carries saw, triangle and pulse at once, any mix of them; hard sync.
struct Osc {
	float t = 0.f, wrapX = 0.f;
	bool wrapped = false;
	Edge e;
	void reset(float phase = 0.f) {
		t = phase;
		wrapped = false;
		wrapX = 0.f;
		e.reset();
	}
	static float value(float t, float saw, float tri, float pul, float width) {
		float y = 0.f;
		if (saw != 0.f)
			y += saw * (2.f * t - 1.f);
		if (tri != 0.f)
			y += tri * (1.f - 4.f * std::fabs(t - 0.5f));
		if (pul != 0.f)
			y += pul * ((t < width ? 1.f : -1.f) - (2.f * width - 1.f));
		return y;
	}
	float process(float inc, float saw, float tri, float pul, float width, bool sync = false, float syncX = 0.f) {
		inc = clamp(inc, 0.f, 0.45f);
		width = clamp(width, 0.02f, 0.98f);
		const float t0 = t;
		wrapped = false;
		if (sync && inc > 0.f) {
			float tr = t0 + inc * (1.f - syncX);
			tr -= std::floor(tr);
			t = syncX * inc;
			e.step(value(0.f, saw, tri, pul, width) - value(tr, saw, tri, pul, width), syncX);
			wrapped = true;
			wrapX = syncX;
		}
		else {
			t = t0 + inc;
			if (inc > 0.f && t0 < width && t >= width)
				e.step(-2.f * pul, (t - width) / inc);
			if (t >= 1.f) {
				t -= 1.f;
				wrapped = true;
				wrapX = inc > 0.f ? t / inc : 0.f;
				e.step(-2.f * saw + 2.f * pul, wrapX);
				if (t >= width && inc > 0.f)
					e.step(-2.f * pul, (t - width) / inc);
			}
		}
		return e.out(value(t, saw, tri, pul, width));
	}
};

/// Twice the rate around a stage that bends.
struct Twice {
	halfband::Up2<> up;
	halfband::Down2<> down;
	void reset() {
		up.reset();
		down.reset();
	}
	template <class F>
	float run(float x, F&& stage) {
		float a, b;
		up.process(x, a, b);
		a = stage(a);
		b = stage(b);
		return down.process(a, b);
	}
};

/// The transistor ladder: four equal one-poles in a loop, the loop solved, its
/// input bent as a differential pair's (tanh). It sings at k = 4 at its cutoff
/// (Stilson and Smith, "Analyzing the Moog VCF", ICMC 1996).
struct Ladder {
	float s[4] = {}, y[5] = {};
	void reset() {
		for (float& v : s)
			v = 0.f;
		for (float& v : y)
			v = 0.f;
	}
	/// x in volts, g = warp(), `head` the volts the input holds; the taps in y[0..4].
	void step(float x, float g, float k, float head) {
		const float a = 1.f / (1.f + g), G = g * a;
		const float S = a * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float u = (x - k * S) / (1.f + k * G * G * G * G);
		u = head * sat(u / head);
		y[0] = u;
		for (int i = 0; i < 4; i++) {
			const float v = (u - s[i]) * G;
			const float o = v + s[i];
			s[i] = o + v;
			y[i + 1] = u = o;
		}
	}
	bool sane() const { return std::isfinite(s[0] + s[1] + s[2] + s[3]); }
};

}  // namespace basse
}  // namespace racine
