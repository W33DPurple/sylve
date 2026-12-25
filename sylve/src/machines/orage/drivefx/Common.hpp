// What the three units share: the level convention between Rack and the
// circuits, the oversampler, the diode pair and the laws of the pots.
// No <rack.hpp>.
#pragma once
#include <algorithm>
#include <cmath>
#include "../../../core/FastMathD.hpp"

namespace drivefx {

constexpr double kPi = 3.14159265358979323846;

// ---------------------------------------------------------------------------
// Levels
// ---------------------------------------------------------------------------

// Rack audio is 10 V peak to peak; a pedal expects the signal of a guitar,
// and its diodes (0.3 to 0.6 V) are sized for it. The reference chosen here:
// 5 V in Rack are 200 mV in the circuit, the peaks of a humbucker played hard
// (Yeh measured his pedals with 100 mV). An oscillator of Rack then drives a
// pedal as a guitar does, and the knobs do what they do on the pedal. The
// same factor is used on the way out, so that a gain of one in the circuit
// is a gain of one in Rack. (est.: a choice, not a measurement.)
constexpr double kVoltsPerRackVolt = 0.04;

/** Rack hands over whatever the patch produces: no NaN, no infinity and
nothing beyond +/-`limit` volts goes into a circuit. */
inline double sanitise(double v, double limit = 20.0) {
	if (!std::isfinite(v))
		return 0.0;
	return v < -limit ? -limit : (v > limit ? limit : v);
}

inline double clampd(double v, double lo, double hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

// ---------------------------------------------------------------------------
// Pots
// ---------------------------------------------------------------------------

/** An audio ("A", logarithmic) pot: the fraction of its track between the
start and the wiper, for a rotation of 0..1. Real ones are two straight
segments that give 10 to 15 % of the resistance at half rotation; this curve
gives 10 % there. (est.: the makers of the pots of these pedals publish no
curve.) */
inline double audioTaper(double rotation) {
	rotation = clampd(rotation, 0.0, 1.0);
	return (std::pow(81.0, rotation) - 1.0) / 80.0;
}

// ---------------------------------------------------------------------------
// One-pole filters (bilinear transform, corner pre-warped)
// ---------------------------------------------------------------------------

struct OnePole {
	double g = 0.0, state = 0.0;

	void setCorner(double hz, double sampleRate) {
		double w = std::tan(kPi * std::min(hz, 0.49 * sampleRate) / sampleRate);
		g = w / (1.0 + w);
	}
	void reset() {
		state = 0.0;
	}
	double lowpass(double x) {
		double v = (x - state) * g;
		double y = v + state;
		state = y + v;
		return y;
	}
	double highpass(double x) {
		return x - lowpass(x);
	}
};

// ---------------------------------------------------------------------------
// Diodes
// ---------------------------------------------------------------------------

// 1N914 (TS808: MA150, the same kind of small silicon signal diode), as
// fitted by David Yeh for his pedal models: I = Is (exp(V / Vt) - 1), with
// Is = 2.52 nA and Vt = 45.3 mV (thermal voltage times an ideality factor of
// 1.75). Source: D. Yeh, "Digital implementation of musical distortion
// circuits by analysis and simulation", Stanford thesis, 2009, eq. (3.15) and
// section 5.2; ref/yeh_thesis.pdf.
// (lot 0812E inserts, CPU) e^x and asinh(x) in double for the diodes' Newton
// loop: core/FastMathD.hpp (the library's, x87 on MinGW, were 3/4 of what a
// RAT or a Tube Screamer cost).
using fastd::expd;
using fastd::asinhd;

constexpr double kDiodeIs = 2.52e-9;
constexpr double kDiodeVt = 45.3e-3;

/** Two diodes head to tail, fed from a source `e` through a resistance `r`:
returns the voltage v across the pair, the root of

    v + 2 Is r sinh(v / Vt) = e

Both the clipper of the TS808 (once its capacitor is discretised) and that of
the RAT come down to this equation. The left side is odd, increasing and convex
for v > 0; started from a point at or above the root, Newton's method then
walks down to it without ever overshooting, so no damping is needed and the
loop always ends. The starting point is the smaller of the two obvious upper
bounds: v <= e (the diodes can only take voltage away) and
v <= Vt asinh(e / (2 Is r)) (the resistor can only take current away). */
inline double diodePairFrom(double e, double r, double prev, bool warm) {
	double mag = std::fabs(e);
	if (mag < 1e-12)
		return e;
	double a = 2.0 * kDiodeIs * r;
	// (corrlis, CPU) From the root of the step before, `top` (a logarithm and a
	// square root) only bounds the walk: v < Vt asinh(mag / a) is a sinh(v / Vt) < mag,
	// and that sinh is at hand. While it holds (with room for the rounding and for the
	// last step, under 1e-9 V) the same turns give the same bits; else all of it, below.
	if (warm) {
		double v = e < 0.0 ? -prev : prev;
		if (v > 0.0 && v < mag) {
			for (int i = 0; i < 16; i++) {
				double ex = expd(v / kDiodeVt), inv = 1.0 / ex;
				double sh = 0.5 * (ex - inv), ch = 0.5 * (ex + inv);
				if (!(a * sh < mag * (1.0 - 1e-6)))
					break;
				double step = (v + a * sh - mag) / (1.0 + a / kDiodeVt * ch);
				v -= step;
				if (!(v > 0.0 && v < mag))
					break;
				if (std::fabs(step) < 1e-9)
					return e < 0.0 ? -v : v;
			}
		}
	}
	double top = std::min(mag, kDiodeVt * asinhd(mag / a));
	double v = top;
	// (lot 0812E inserts, CPU) `prev`: the root of the step before (four steps
	// a sample: it has hardly moved). Started there when it has the same sign
	// and is under `top`: two or three turns instead of five. Under the root,
	// the first turn lands just over it (the curve is convex) and the walk
	// down goes on as from above; never over `top`, where the walk would take
	// too long. The same root: the turn that ends the loop leaves it within
	// about 1e-15 V, the output is the same in float.
	if (warm) {
		double g = e < 0.0 ? -prev : prev;
		if (g > 0.0 && g < top)
			v = g;
	}
	for (int i = 0; i < 16; i++) {
		// sinh and cosh from one exponential.
		double ex = expd(v / kDiodeVt), inv = 1.0 / ex;
		double sh = 0.5 * (ex - inv), ch = 0.5 * (ex + inv);
		double step = (v + a * sh - mag) / (1.0 + a / kDiodeVt * ch);
		v -= step;
		if (v > top)
			v = top;
		if (std::fabs(step) < 1e-9)
			break;
	}
	return e < 0.0 ? -v : v;
}
inline double diodePair(double e, double r) {
	return diodePairFrom(e, r, 0.0, false);
}

// ---------------------------------------------------------------------------
// Oversampling
// ---------------------------------------------------------------------------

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

}  // namespace drivefx
