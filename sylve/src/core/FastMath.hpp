#pragma once
// (2026-11-19, réanalyse 4, perf) exp / exp2 / log2 / pow / sin / tanh for the
// hot paths of the nine machines and of Core, NOT for the replicas (whose
// sound stays to the bit). Pure C++17 (tested in tests/test_perf_r4.cpp).
//
// Why: the C library of MinGW (the one Rack's plugins are built with on
// Windows) computes exp, pow, sin in x87 long double: 50 to 150 ns a call,
// 41 % of the processor's time of a loaded rack was spent there
// (tools/perf_r4.cpp heavy, profiled). These run in a few ns.
//
// Error (measured by tests/test_perf_r4.cpp over their range, against the
// library in double): exp2 relative 1e-7 (-140 dB; as a pitch 0.0002 cent);
// exp 1e-6 and pow 3e-6 relative at the ends of their range, where the float
// argument itself carries that much (-110 dB; 0.005 cent); log2 absolute
// 1e-6 at 2^20 (float's own step there); sin 4e-7, tanh 2e-7 absolute
// (-128 dB). No NaN for a finite input; exp2 saturates (0 / +inf) as expf.
#include <cmath>
#include <cstdint>
#include <cstring>

namespace core {
namespace fast {

/// (relecture) The library's exp2() of a setting that rests, kept: the same to the bit, computed when it moves.
struct KeptExp2 {
	float at = 0.f, is = 1.f;  // exp2(0) = 1
	float operator()(float x) {
		if (x != at) {
			at = x;
			is = std::exp2(x);
		}
		return is;
	}
};

/// 2^x, x float.
inline float exp2(float x) {
	if (!(x > -125.5f))
		return x != x ? x : std::exp2(x);  // NaN stays NaN; the subnormal end by the library (rare)
	if (x >= 127.5f)
		return x >= 128.f ? INFINITY : std::exp2(x);
	float fi = std::floor(x + 0.5f);
	float f = x - fi;  // [-0.5, 0.5]
	// 2^f = e^(f ln2): Taylor to degree 7 (next term < 2e-9 on this range)
	float p = 1.5252734e-5f;
	p = p * f + 1.5403530e-4f;
	p = p * f + 1.3333558e-3f;
	p = p * f + 9.6181291e-3f;
	p = p * f + 5.5504109e-2f;
	p = p * f + 2.4022651e-1f;
	p = p * f + 6.9314718e-1f;
	p = p * f + 1.f;
	int32_t e = static_cast<int32_t>(fi) + 127;
	uint32_t bits = static_cast<uint32_t>(e) << 23;
	float scale;
	std::memcpy(&scale, &bits, sizeof(scale));
	return p * scale;
}

/// e^x.
inline float exp(float x) { return exp2(x * 1.44269504f); }

/// log2(x), x > 0 (x <= 0: -inf / NaN as log2f).
inline float log2(float x) {
	if (!(x > 0.f))
		return x == 0.f ? -INFINITY : NAN;
	if (x == INFINITY)
		return x;
	uint32_t bits;
	std::memcpy(&bits, &x, sizeof(bits));
	int e = static_cast<int>((bits >> 23) & 0xFF);
	if (e == 0)  // subnormal: scale up first
		return log2(x * 8388608.f) - 23.f;
	e -= 127;
	bits = (bits & 0x007FFFFFu) | 0x3F800000u;  // mantissa in [1, 2)
	float m;
	std::memcpy(&m, &bits, sizeof(m));
	if (m > 1.41421356f) {  // [sqrt2/2, sqrt2): a smaller argument for the series
		m *= 0.5f;
		e += 1;
	}
	// log2(m) = 2/ln2 * atanh(t), t = (m-1)/(m+1), |t| < 0.1716
	float t = (m - 1.f) / (m + 1.f);
	float t2 = t * t;
	float s = 0.11111111f;
	s = s * t2 + 0.14285714f;
	s = s * t2 + 0.2f;
	s = s * t2 + 0.33333333f;
	s = s * t2 + 1.f;
	return static_cast<float>(e) + 2.88539008f * t * s;
}

/// a^b for a > 0 (a <= 0: as std::pow only for a == 0 and b > 0, which gives 0).
inline float pow(float a, float b) {
	if (a == 0.f)
		return b > 0.f ? 0.f : (b == 0.f ? 1.f : INFINITY);
	if (a < 0.f)
		return std::pow(a, b);  // rare: the library's answer
	return exp2(b * log2(a));
}

/// sin(x), any finite x (reduced to [-pi, pi]).
inline float sin(float x) {
	constexpr float kTwoPi = 6.28318531f, kInvTwoPi = 0.159154943f, kPi = 3.14159265f;
	x -= kTwoPi * std::floor(x * kInvTwoPi + 0.5f);  // [-pi, pi]
	// fold to [-pi/2, pi/2]
	if (x > 0.5f * kPi)
		x = kPi - x;
	else if (x < -0.5f * kPi)
		x = -kPi - x;
	float x2 = x * x;
	float p = -2.5052108e-8f;  // Taylor to x^11 (next term < 6e-8 at pi/2)
	p = p * x2 + 2.7557319e-6f;
	p = p * x2 - 1.9841270e-4f;
	p = p * x2 + 8.3333333e-3f;
	p = p * x2 - 1.6666667e-1f;
	return x + x * x2 * p;
}

inline float cos(float x) { return sin(x + 1.57079633f); }

/// tanh(x).
inline float tanh(float x) {
	if (x > 9.f)
		return 1.f;
	if (x < -9.f)
		return -1.f;
	if (std::fabs(x) < 0.02f) {  // near 0: the series (no cancellation)
		float x2 = x * x;
		return x * (1.f - x2 * (0.33333333f - 0.13333333f * x2));
	}
	float e = exp2(2.88539008f * x);  // e^(2x)
	return (e - 1.f) / (e + 1.f);
}

// --- exact, to the bit, without the library call (MinGW calls a C function for
// roundf / lroundf / floorf where an SSE instruction would do) ---------------

/// std::floor(x), the same float for |x| < 2^31 (outside: the library).
inline float floorExact(float x) {
	if (!(std::fabs(x) < 2147483520.f))
		return std::floor(x);
	float t = static_cast<float>(static_cast<int32_t>(x));  // toward zero
	return t > x ? t - 1.f : t;
}
/// std::round(x) as MinGW's library gives it (the toolchain of the plugin):
/// floor(|x| + 0.5) with the sign of x (so 0.49999997 gives 1, as there),
/// the same float for |x| < 2^31.
inline float roundExact(float x) {
	if (!(std::fabs(x) < 2147483520.f))
		return std::round(x);
	float a = std::fabs(x) + 0.5f;
	float t = static_cast<float>(static_cast<int32_t>(a));  // a >= 0.5: toward zero = floor
	return std::copysign(t, x);
}
/// std::lround(x) for |x| < 2^31.
inline long lroundExact(float x) { return static_cast<long>(roundExact(x)); }

}  // namespace fast
}  // namespace core
