#pragma once
// (2026-11-17, lot SONS3, agent effets) A complex FFT of the house, radix 2,
// in place, for the convolution reverb (Convolver.hpp) and the spectral
// insert (Spectral.hpp). No FFT existed in the plugin. Its work can be cut in
// STAGES (the bit reversal, then one stage per butterfly level) so that a long
// transform is spread over several samples of the audio thread instead of
// costing one sample a millisecond. init() allocates (never on the audio
// thread); the transforms do not. Pure C++17.
#include <cmath>
#include <cstdint>
#include <vector>

namespace sons3 {

struct Cpx {
	float re = 0.f, im = 0.f;
};

struct Fft {
	int n = 0, logn = 0;
	std::vector<int> rev;     // the bit-reversed index of each
	std::vector<Cpx> tw;      // exp(-2 pi i k / n), k < n / 2

	/// `size` a power of two (>= 2). Allocates.
	void init(int size) {
		n = size;
		logn = 0;
		while ((1 << logn) < n)
			logn++;
		rev.assign(static_cast<size_t>(n), 0);
		for (int i = 0; i < n; i++) {
			int r = 0;
			for (int b = 0; b < logn; b++)
				if (i & (1 << b))
					r |= 1 << (logn - 1 - b);
			rev[static_cast<size_t>(i)] = r;
		}
		tw.assign(static_cast<size_t>(n / 2 > 0 ? n / 2 : 1), Cpx());
		for (int k = 0; k < n / 2; k++) {
			double a = -2.0 * 3.14159265358979323846 * k / n;
			tw[static_cast<size_t>(k)].re = static_cast<float>(std::cos(a));
			tw[static_cast<size_t>(k)].im = static_cast<float>(std::sin(a));
		}
	}
	/// The stages of one transform: 0 = the bit reversal, 1..logn = the butterflies.
	int stages() const { return logn + 1; }
	/// Stage `s` of the transform of `d` (`inverse`: the conjugate twiddles, no
	/// 1 / n: the caller scales).
	void stage(Cpx* d, int s, bool inverse) const {
		if (s == 0) {
			for (int i = 0; i < n; i++) {
				int r = rev[static_cast<size_t>(i)];
				if (i < r) {
					Cpx t = d[i];
					d[i] = d[r];
					d[r] = t;
				}
			}
			return;
		}
		const int len = 1 << s, half = len >> 1, step = n / len;
		const float sg = inverse ? -1.f : 1.f;
		for (int i = 0; i < n; i += len) {
			Cpx* a = d + i;
			Cpx* b = d + i + half;
			for (int j = 0; j < half; j++) {
				const Cpx& w = tw[static_cast<size_t>(j * step)];
				float wr = w.re, wi = sg * w.im;
				float vr = b[j].re * wr - b[j].im * wi;
				float vi = b[j].re * wi + b[j].im * wr;
				b[j].re = a[j].re - vr;
				b[j].im = a[j].im - vi;
				a[j].re += vr;
				a[j].im += vi;
			}
		}
	}
	void forward(Cpx* d) const {
		for (int s = 0; s < stages(); s++)
			stage(d, s, false);
	}
	/// Unscaled (n times the signal).
	void inverse(Cpx* d) const {
		for (int s = 0; s < stages(); s++)
			stage(d, s, true);
	}
};

}  // namespace sons3
