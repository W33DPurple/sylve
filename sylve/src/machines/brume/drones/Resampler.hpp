// A windowed-sinc resampler for any ratio: the SMR engine runs at the 96 kHz
// of the hardware, whatever the rate of the host, and this carries the audio
// in and out. Not from the firmware (the hardware has no such thing).
//
// The kernel is a sinc under a Kaiser window (beta 8, 16 zero crossings on
// each side), cut just under the lower of the two Nyquist frequencies. It is
// tabulated for 128 positions between two samples; two neighbouring rows are
// blended for the positions in between.
#pragma once
#include "Common.hpp"

#include <vector>

namespace dt {

struct SincResampler {
	static constexpr int kZeros = 16;      // zero crossings on each side
	static constexpr int kPhases = 128;    // rows of the table
	static constexpr int kRing = 512;

	// Each sample is written twice, kRing apart, so that any window of the
	// history is contiguous.
	float hist[2 * kRing] = {};
	int pos = 0;
	double step = 1.0;   // input samples per output sample
	double d = 0.0;      // distance from the newest input back to the next output
	double scale = 1.0;  // twice the cutoff, in cycles per input sample
	double width = kZeros;
	int half = kZeros;
	int taps = 2 * kZeros + 2;
	bool bypass = true;
	std::vector<float> coef;   // (kPhases + 1) rows of `taps`

	/** The modified Bessel function of the first kind, order 0. */
	static double bessel0(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 40; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	/** sinc(u) under the Kaiser window, which ends at u = kZeros. */
	static double kernel(double u) {
		const double beta = 8.0;
		u = std::fabs(u);
		double x = u / kZeros;
		if (x >= 1.0)
			return 0.0;
		double w = bessel0(beta * std::sqrt(1.0 - x * x)) / bessel0(beta);
		return u < 1e-9 ? w : w * std::sin(kPi * u) / (kPi * u);
	}

	void configure(double inRate, double outRate) {
		bypass = std::fabs(inRate - outRate) < 1e-6;
		step = inRate / outRate;
		scale = 0.95 * std::min(1.0, outRate / inRate);
		width = kZeros / scale;
		half = (int) std::ceil(width);
		if (2 * half + 6 > kRing) {
			// A ratio beyond what the history holds: a shorter kernel.
			half = kRing / 2 - 3;
			width = half;
			scale = kZeros / width;
		}
		taps = 2 * half + 2;
		coef.assign((size_t) (kPhases + 1) * taps, 0.f);
		if (!bypass) {
			for (int p = 0; p <= kPhases; p++) {
				double fr = (double) p / kPhases;
				// Row entry r is the sample (half + 1 - r) further back than
				// the whole part of `d`.
				for (int r = 0; r < taps; r++) {
					int m = half + 1 - r;
					coef[(size_t) p * taps + r] = (float) (scale * kernel((m - fr) * scale));
				}
			}
		}
		clear();
	}

	void clear() {
		for (int i = 0; i < 2 * kRing; i++)
			hist[i] = 0.f;
		pos = 0;
		d = 0.0;
	}

	/** Samples of delay, counted at the input rate. */
	double latency() const {
		return bypass ? 0.0 : half + 1;
	}

	float interpolate() const {
		int di = (int) d;
		double x = (d - di) * kPhases;
		int p = (int) x;
		float w = (float) (x - p);
		const float* a = &coef[(size_t) p * taps];
		const float* h = &hist[pos - 1 + kRing - di - half - 1];
		float acc[4] = {0.f, 0.f, 0.f, 0.f};
		int r = 0;
		if (w < 1e-6f) {
			for (; r + 4 <= taps; r += 4) {
				acc[0] += a[r] * h[r];
				acc[1] += a[r + 1] * h[r + 1];
				acc[2] += a[r + 2] * h[r + 2];
				acc[3] += a[r + 3] * h[r + 3];
			}
			for (; r < taps; r++)
				acc[0] += a[r] * h[r];
		}
		else {
			const float* b = a + taps;
			for (; r + 4 <= taps; r += 4) {
				acc[0] += (a[r] + (b[r] - a[r]) * w) * h[r];
				acc[1] += (a[r + 1] + (b[r + 1] - a[r + 1]) * w) * h[r + 1];
				acc[2] += (a[r + 2] + (b[r + 2] - a[r + 2]) * w) * h[r + 2];
				acc[3] += (a[r + 3] + (b[r + 3] - a[r + 3]) * w) * h[r + 3];
			}
			for (; r < taps; r++)
				acc[0] += (a[r] + (b[r] - a[r]) * w) * h[r];
		}
		return acc[0] + acc[1] + acc[2] + acc[3];
	}

	/** One sample in; writes the outputs that it makes possible to `out` (room
	for 32) and returns how many. */
	int push(float x, float* out) {
		if (bypass) {
			out[0] = x;
			return 1;
		}
		hist[pos] = x;
		hist[pos + kRing] = x;
		pos = (pos + 1) & (kRing - 1);
		d += 1.0;
		int n = 0;
		while (d >= half + 1 && n < 32) {
			out[n++] = interpolate();
			d -= step;
		}
		return n;
	}
};

}  // namespace dt
