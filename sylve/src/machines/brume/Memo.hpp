#pragma once
// (corrlis) A function of a setting, kept while the setting stays: the same float as computing it at
// every sample (std::exp2 of a pitch, a time constant, a cutoff that nobody turns).
#include <cmath>

namespace brume {

struct Memo {
	float x = 0.f, y = 0.f;
	bool has = false;
	template <class F>
	float of(float a, F f) {
		if (!has || a != x) {
			x = a;
			y = f(a);
			has = true;
		}
		return y;
	}
	float exp2(float a) {
		return of(a, [](float z) { return std::exp2(z); });
	}
	float exp(float a) {
		return of(a, [](float z) { return std::exp(z); });
	}
};

}  // namespace brume
