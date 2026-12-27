#pragma once
// A small Fourier transform for the analysis of a piece (powers of two). Pure C++17.
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace confluence {

struct Fourier {
	int n;
	std::vector<float> c, s;  // of each pass, one after the other
	std::vector<int> turn;
	explicit Fourier(int size) : n(size), turn(size_t(size)) {
		int bits = 0;
		while ((1 << bits) < n) bits++;
		for (int i = 0; i < n; i++) {
			int r = 0;
			for (int b = 0; b < bits; b++) r |= ((i >> b) & 1) << (bits - 1 - b);
			turn[size_t(i)] = r;
		}
		for (int half = 1; half < n; half *= 2)
			for (int k = 0; k < half; k++) c.push_back(float(std::cos(3.14159265358979323846 * k / half))), s.push_back(float(-std::sin(3.14159265358979323846 * k / half)));
	}
	/// In place. Two real signals fit in one: one in `re`, the other in `im` (split()).
	void run(float* re, float* im) const {
		for (int i = 0; i < n; i++)
			if (turn[size_t(i)] > i) std::swap(re[i], re[turn[size_t(i)]]), std::swap(im[i], im[turn[size_t(i)]]);
		size_t at = 0;
		for (int half = 1; half < n; half *= 2) {
			const float *wc = &c[at], *ws = &s[at];
			for (int g = 0; g < n; g += 2 * half) {
				float *ar = re + g, *ai = im + g, *br = ar + half, *bi = ai + half;
				for (int k = 0; k < half; k++) {
					const float xr = br[k] * wc[k] - bi[k] * ws[k], xi = br[k] * ws[k] + bi[k] * wc[k];
					br[k] = ar[k] - xr, bi[k] = ai[k] - xi, ar[k] += xr, ai[k] += xi;
				}
			}
			at += size_t(half);
		}
	}
	/// The sizes of the bin `k` (1 to n/2 - 1) of the two signals run() took together.
	void split(const float* re, const float* im, int k, float& a, float& b) const {
		const int j = n - k;
		const float ar = re[k] + re[j], ai = im[k] - im[j], br = im[k] + im[j], bi = re[j] - re[k];
		a = 0.5f * std::sqrt(ar * ar + ai * ai), b = 0.5f * std::sqrt(br * br + bi * bi);
	}
};

}  // namespace confluence
