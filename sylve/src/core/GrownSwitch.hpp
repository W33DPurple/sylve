#pragma once
// (corrfiltres, 24/12) A switch whose list grew at its end, kept as 0..1 (a step's
// lock, a lane): the positions of before keep their place i / (old - 1), to the bit;
// the ones added take the middles between two of them, (i - old + 0.5) / (old - 1),
// which the old law never wrote. A lock of a patch of before lands on the same
// position, a new position can be locked. A byte keeps both apart (old <= 60).
// Pure C++17.
#include <cmath>

namespace core {

inline float grownNorm(int i, int old) {
	const float span = static_cast<float>(old > 1 ? old - 1 : 1);
	return i < old ? static_cast<float>(i < 0 ? 0 : i) / span : (static_cast<float>(i - old) + 0.5f) / span;
}
/// The position of `u` (0..1) in a list of `count`, `old` of them of before.
inline int grownIndex(float u, int old, int count) {
	if (!std::isfinite(u))
		return 0;
	const float x = u * static_cast<float>(old > 1 ? old - 1 : 1);
	const int k = static_cast<int>(std::floor(x));
	const float f = x - static_cast<float>(k);
	if (k >= 0 && f > 0.3f && f < 0.7f && old + k < count)
		return old + k;
	const int i = static_cast<int>(std::lround(x));
	return i < 0 ? 0 : (i > old - 1 ? old - 1 : i);
}

}  // namespace core
