// The oversampler of the engine: half-band windowed-sinc filters, two stages
// for x4. Copied unchanged from DRIVEFX/src/dsp/Common.hpp of this same
// repository (same author, GPL-3.0-or-later). Free of <rack.hpp>.
#pragma once
#include <algorithm>
#include <cmath>

namespace polivcf {

constexpr double kPi = 3.14159265358979323846;

/** A half-band low-pass (windowed sinc, Kaiser window) used to double or to
halve the sample rate. Every other tap of such a filter is zero except the
middle one, which is 1/2: `P` is the number of non-zero taps on each side. */
template <int P>
struct Halfband {
	static constexpr int M = 2 * P - 1;  // the furthest tap
	double tap[P] = {};  // taps 1, 3, 5 ... M
	// Histories, written twice so that they can be read without wrapping.
	double up[4 * P] = {};
	double down[4 * (M + 1)] = {};
	int upPos = 0, downPos = 0;

	explicit Halfband(double beta = 8.0) {
		// Kaiser window: beta 8 leaves the stop band 80 dB down.
		double sum = 0.5;
		for (int i = 0; i < P; i++) {
			int k = 2 * i + 1;
			double x = (double) k / (M + 1);
			double w = bessel(beta * std::sqrt(1.0 - x * x)) / bessel(beta);
			tap[i] = std::sin(kPi * k / 2.0) / (kPi * k) * w;
			sum += 2.0 * tap[i];
		}
		// Exactly one at 0 Hz, whatever the window did.
		for (int i = 0; i < P; i++)
			tap[i] *= 0.5 / (sum - 0.5);
	}

	static double bessel(double x) {
		// Modified Bessel function of the first kind, order 0, by its series.
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 32; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	void reset() {
		for (double& v : up)
			v = 0.0;
		for (double& v : down)
			v = 0.0;
	}

	/** One sample in, two out, at twice the rate. */
	void upsample(double x, double& first, double& second) {
		const int n = 2 * P;
		upPos = (upPos + n - 1) % n;
		up[upPos] = up[upPos + n] = x;
		const double* h = up + upPos;  // h[0] is the newest
		// On the even instants only the middle tap sees a sample.
		first = h[P];
		double acc = 0.0;
		for (int i = 0; i < P; i++)
			acc += tap[i] * (h[P - 1 - i] + h[P + i]);
		second = 2.0 * acc;
	}

	/** Two samples in (the older first), one out, at half the rate. */
	double downsample(double first, double second) {
		const int n = 2 * (M + 1);
		downPos = (downPos + n - 1) % n;
		down[downPos] = down[downPos + n] = first;
		downPos = (downPos + n - 1) % n;
		down[downPos] = down[downPos + n] = second;
		const double* h = down + downPos;
		double acc = 0.5 * h[M];
		for (int i = 0; i < P; i++) {
			int k = 2 * i + 1;
			acc += tap[i] * (h[M - k] + h[M + k]);
		}
		return acc;
	}
};

/** Runs a non-linear stage at 1, 2 or 4 times the sample rate. The diodes and
the tanh of the ladder make harmonics far above the audio band; at the plain
rate they would fold back as tones that have nothing to do with the note. The
first stage is the steep one (the bands it separates touch at the Nyquist
frequency of the module); the second has an octave of room and is short. */
struct Oversampler {
	Halfband<16> stage1;
	Halfband<4> stage2;
	int factor = 4;

	void setFactor(int f) {
		factor = f;
		reset();
	}

	void reset() {
		stage1.reset();
		stage2.reset();
	}

	/** Fills out[0 .. factor-1]. */
	void up(double x, double* out) {
		if (factor == 1) {
			out[0] = x;
		}
		else if (factor == 2) {
			stage1.upsample(x, out[0], out[1]);
		}
		else {
			double a, b;
			stage1.upsample(x, a, b);
			stage2.upsample(a, out[0], out[1]);
			stage2.upsample(b, out[2], out[3]);
		}
	}

	double down(const double* in) {
		if (factor == 1)
			return in[0];
		if (factor == 2)
			return stage1.downsample(in[0], in[1]);
		double a = stage2.downsample(in[0], in[1]);
		double b = stage2.downsample(in[2], in[3]);
		return stage1.downsample(a, b);
	}

	/** Four times up to 96 kHz, twice above: the stage then always runs at
	176.4 kHz or more. */
	static int factorFor(double sampleRate) {
		return sampleRate < 100000.0 ? 4 : 2;
	}
};

}  // namespace polivcf
