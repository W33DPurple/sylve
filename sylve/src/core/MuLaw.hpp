#pragma once
// The companding converter of the first digital drum machines (Linn LM-1,
// LinnDrum: ref/moteurs/linndrum/SOURCES.md): 8 bits, a sign, eight segments
// whose step doubles, sixteen steps each: mu = 255, the law of the telephone
// (ITU-T G.711). Pure C++17: the insert CRUSH (MODEL LM-1), GRAINE (VOICE LM-1).
#include <cmath>

namespace mulaw {
/// -1..1 -> the value the 8 bits give back.
inline float code(float x) {
	const float a = std::fabs(x);
	const int mag = static_cast<int>((a < 1.f ? a : 1.f) * 8158.f + 0.5f) + 33;  // 33 .. 8191
	int e = 0;
	while ((mag >> (e + 6)) != 0)
		e++;
	const int step = (mag >> (e + 1)) & 15;
	const float y = static_cast<float>(((2 * step + 33) << e) - 33) * (1.f / 8158.f);
	return x < 0.f ? -y : y;
}
}  // namespace mulaw
