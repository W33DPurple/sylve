#pragma once
// (v10 perf) sin(x) for a float x in [-2 pi, 2 pi], the SAME float as the C library's
// (tests/test_v10_melodie.cpp compares them): MinGW computes it in x87 long double, 50 ns
// and more a call, four times a sample for each 259 and twice for each grain. Here a
// Taylor series in double (error about 1e-15) rounded to float at the end. ROSEE's
// patches play to the sample as before (tests/test_ultime_rosee.cpp holds checksums):
// core/FastMath.hpp's sine (4e-7) would change them.
#include <cmath>

namespace rosee {

inline float sinExact(float xf) {
	// pi in two parts: the remainder near a zero of the sine keeps all its digits.
	constexpr double kPi = 3.14159265358979323846, kPiLo = 1.2246467991473532e-16;
	const double a = std::fabs(static_cast<double>(xf));
	if (!(a <= 2.0 * kPi))
		return std::sin(xf);
	double x = a;
	if (a > 1.5 * kPi)
		x = (a - 2.0 * kPi) - 2.0 * kPiLo;
	else if (a > 0.5 * kPi)
		x = (kPi - a) + kPiLo;
	if (xf < 0.f)
		x = -x;
	const double z = x * x;
	double p = -1.0 / 121645100408832000.0;        // -1/19!
	p = p * z + 1.0 / 355687428096000.0;           // 17!
	p = p * z - 1.0 / 1307674368000.0;             // 15!
	p = p * z + 1.0 / 6227020800.0;                // 13!
	p = p * z - 1.0 / 39916800.0;                  // 11!
	p = p * z + 1.0 / 362880.0;                    // 9!
	p = p * z - 1.0 / 5040.0;                      // 7!
	p = p * z + 1.0 / 120.0;                       // 5!
	p = p * z - 1.0 / 6.0;                         // 3!
	return static_cast<float>(x + x * z * p);
}

}  // namespace rosee
