#pragma once
// (lot 0812E inserts, CPU 2) exp, log, pow, asinh in DOUBLE for the circuit
// models that solve their equations in double (drivefx: RAT, Tube Screamer;
// the Polivoks VCF). The C library of MinGW computes them in x87 long double,
// 30 to 70 ns a call; these take 5 to 10 ns and agree with it to a few units
// in the last place of a double (relative error about 1e-15 for exp, log,
// pow; 5e-14 for asinh, the start of a Newton loop;
// tests/test_lot0812e_inserts_cpu.cpp), far under what a float output can
// show: the inserts that use them give the same floats as before
// (tools/lot0812e_inserts_cpu.cpp hash). Unlike core/FastMath.hpp (float,
// 1e-7), they may go into the replicas' circuits.
#include <cmath>
#include <cstdint>
#include <cstring>

namespace fastd {

inline double expd(double x) {
	if (!(x > -700.0) || x > 700.0)
		return std::exp(x);  // NaN, and the ends
	double k = std::floor(x * 1.4426950408889634 + 0.5);
	// Cody and Waite: ln 2 in two parts, the first exact in few bits.
	double r = (x - k * 0.693145751953125) - k * 1.42860682030941723212e-6;
	// e^r, |r| <= 0.347: Taylor to r^13 (the next term is under 5e-18).
	double p = 1.0 / 6227020800.0;
	p = p * r + 1.0 / 479001600.0;
	p = p * r + 1.0 / 39916800.0;
	p = p * r + 1.0 / 3628800.0;
	p = p * r + 1.0 / 362880.0;
	p = p * r + 1.0 / 40320.0;
	p = p * r + 1.0 / 5040.0;
	p = p * r + 1.0 / 720.0;
	p = p * r + 1.0 / 120.0;
	p = p * r + 1.0 / 24.0;
	p = p * r + 1.0 / 6.0;
	p = p * r + 0.5;
	p = p * r + 1.0;
	p = p * r + 1.0;
	uint64_t bits = static_cast<uint64_t>(static_cast<int64_t>(k) + 1023) << 52;
	double scale;
	std::memcpy(&scale, &bits, sizeof(scale));
	return p * scale;
}

/** log(x), x > 0 normal: its exponent, and 2 atanh((m - 1) / (m + 1)) of its
mantissa m in [0.71, 1.41] (|t| < 0.172) to t^25 (the next term is under
1e-20). Not a normal positive x: the library's. */
inline double logd(double x) {
	if (!(x >= 2.2250738585072014e-308) || !(x < 1.7976931348623157e308))
		return std::log(x);
	uint64_t bits;
	std::memcpy(&bits, &x, sizeof(bits));
	int e = static_cast<int>((bits >> 52) & 0x7FF) - 1023;
	bits = (bits & 0x000FFFFFFFFFFFFFull) | 0x3FF0000000000000ull;
	double m;
	std::memcpy(&m, &bits, sizeof(m));
	if (m > 1.4142135623730951) {
		m *= 0.5;
		e += 1;
	}
	double t = (m - 1.0) / (m + 1.0), t2 = t * t;
	double q = 1.0 / 25.0;
	q = q * t2 + 1.0 / 23.0;
	q = q * t2 + 1.0 / 21.0;
	q = q * t2 + 1.0 / 19.0;
	q = q * t2 + 1.0 / 17.0;
	q = q * t2 + 1.0 / 15.0;
	q = q * t2 + 1.0 / 13.0;
	q = q * t2 + 1.0 / 11.0;
	q = q * t2 + 1.0 / 9.0;
	q = q * t2 + 1.0 / 7.0;
	q = q * t2 + 1.0 / 5.0;
	q = q * t2 + 1.0 / 3.0;
	q = q * t2 + 1.0;
	// ln 2 in two parts (Cody and Waite), so that e ln 2 loses nothing.
	return (e * 0.693145751953125 + 2.0 * t * q) + e * 1.42860682030941723212e-6;
}

/** a^b for a > 0 (anything else: the library's). */
inline double powd(double a, double b) {
	if (!(a > 0.0))
		return std::pow(a, b);
	return expd(b * logd(a));
}

/** asinh(x) for x >= 0: log(x + sqrt(x^2 + 1)). */
inline double asinhd(double x) {
	return logd(x + std::sqrt(x * x + 1.0));
}

/** tanh(x): (1 - e) / (1 + e), e = exp(-2 |x|); near 0, where 1 - e loses its
digits, the series to x^7 (the next term is under 3e-18). Within 3e-16 of the
library's. */
inline double tanhd(double x) {
	const double a = std::fabs(x);
	if (a < 0.01) {
		const double q = x * x;
		return x * (1.0 - q * (1.0 / 3.0 - q * (2.0 / 15.0 - q * (17.0 / 315.0))));
	}
	const double e = expd(-2.0 * a), t = (1.0 - e) / (1.0 + e);
	return x < 0.0 ? -t : t;
}

// --- float, through double ---------------------------------------------------------------
// The float functions of the library (expf, logf, log10f, powf, log1pf: 20 to
// 75 ns on MinGW) taken in double by the ones above and rounded once to
// float: the same float as the library's for every one of 10.6 million inputs
// spread over the range tried (tests/test_lot0812e_inserts_cpu.cpp keeps a
// sample of them), in 5 to 10 ns.
inline float expF(float x) { return static_cast<float>(expd(x)); }
inline float logF(float x) { return static_cast<float>(logd(x)); }
inline float log10F(float x) { return static_cast<float>(logd(x) * 0.43429448190325182765); }
inline float tanhF(float x) { return static_cast<float>(tanhd(x)); }
inline float powF(float a, float b) { return static_cast<float>(powd(a, b)); }
inline float exp2F(float x) { return static_cast<float>(expd(x * 0.69314718055994530942)); }
inline float log2F(float x) { return static_cast<float>(logd(x) * 1.4426950408889634074); }
/** log(1 + x): 1 + x is exact in double for a float x over 2^-29; under
1e-4, the series to x^5 (the next term is under 1e-24). */
inline float log1pF(float x) {
	double d = x;
	if (std::fabs(d) < 1e-4)
		return static_cast<float>(d * (1.0 - d * (0.5 - d * (1.0 / 3.0 - d * (0.25 - d * 0.2)))));
	return static_cast<float>(logd(1.0 + d));
}

}  // namespace fastd
