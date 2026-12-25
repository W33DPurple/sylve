#pragma once
// (lot 2512c, effets) What the inserts of the lot share: knobs that glide, a filter
// that may move, the lengths on the tempo, two places read in one memory with a
// fade between them. Free of <rack.hpp>; nothing allocates in process().
#include "../house/Os4.hpp"
#include "../x2412b/Parts.hpp"

namespace ins28 {
using sons4::clamp01;
using sons4::clampf;
using sons4::expMap;
using sons4::pos;

/// The knobs, 11 ms behind the hand (at once the first time).
template <int N>
struct Knobs {
	float v[N] = {};
	bool first = true;
	void reset() { first = true; }
	void run(const float* q, float sr) {
		const float a = first ? 1.f : 90.f / sr;
		for (int i = 0; i < N; i++)
			v[i] += a * (clamp01(q[i]) - v[i]);
		first = false;
	}
	float operator[](int i) const { return v[i]; }
};
/// A state-variable filter that may move at any rate (trapezoidal).
struct Svf {
	float g = 0.1f, k = 1.f, d = 1.f, a = 0.f, b = 0.f, lp = 0.f, bp = 0.f, hp = 0.f;
	void reset() { a = b = lp = bp = hp = 0.f; }
	void set(float hz, float q, float sr) {
		g = std::tan(3.14159265f * clampf(hz / sr, 0.0002f, 0.45f));
		k = 1.f / q;
		d = 1.f / (1.f + g * (g + k));
	}
	void run(float x) {
		hp = d * (x - (g + k) * a - b);
		bp = g * hp + a;
		a = g * hp + bp;
		lp = g * bp + b;
		b = g * bp + lp;
	}
};
struct OnePole {
	float z = 0.f;
	float lp(float x, float k) { return z += k * (x - z); }
	float hp(float x, float k) {
		z += k * (x - z);
		return x - z;
	}
};
inline float poleOf(float hz, float sr) { return 1.f - std::exp(-6.2831853f * std::min(hz, 0.45f * sr) / sr); }

constexpr int kDivs = 14;
constexpr const char* kLabelsDiv[kDivs] = {"3 MS", "8 MS", "20 MS", "40 MS", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1 BAR"};
/// Seconds: a length of its own, or one of the tempo's.
inline float divSeconds(int i, float bpm) {
	constexpr float v[kDivs] = {0.003f, 0.008f, 0.02f, 0.04f, 0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 4.f};
	return i < 4 ? v[i] : v[i] * 60.f / clampf(bpm, 20.f, 400.f);
}
}  // namespace ins28
