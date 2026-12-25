// The analogue side of the 224 and the passage between the rate of the host
// and the 20 kHz of the machine: anti-alias and reconstruction filters,
// pre-emphasis, the gain-ranging 12 bit converters, the two resamplers.
#pragma once
#include "Common.hpp"

namespace lex224 {

// ---------------------------------------------------------------------------
// The 7 pole elliptic filter
// ---------------------------------------------------------------------------
// [SM] "The input filters are 7 pole active elliptical networks synthesized
// from FDNR networks... The nominal cut-off frequency is 8 kHz"; the output
// board has the same 7 pole Cauer filter on each of its four channels. The
// three nulls are the trim frequencies of the calibration procedure [SM]:
// 10.240, 11.815 and 19.120 kHz.
// The poles are not in the manual: they are those the reflexion-224 project
// computed from the schematic of the board (ref/reflexion224/analog_filters_224.hpp,
// the same four on the input and on the output board) [FW]. In rad/s:
struct EllipticSection {
	double sigma, omega, zeroHz;
};
static const EllipticSection kElliptic[3] = {
	{-2079.0, 52657.7, 10240.0},   // 8.38 kHz, Q 12.7, with the nearest null
	{-7591.8, 47083.7, 11815.0},   // 7.49 kHz, Q 3.1
	{-16515.6, 30674.0, 19120.0},  // 4.88 kHz, Q 1.05
};
constexpr double kEllipticRealPole = -22721.6;  // 3.6 kHz

/** The filter at the rate of the host, by the matched Z transform: each pole
and each null lands at its own frequency whatever the rate. */
struct Elliptic {
	float b1[3] = {}, a1[3] = {}, a2[3] = {}, k[3] = {};
	float c1 = 0.f, k1 = 1.f, beta = 1.f;
	float s1[3] = {}, s2[3] = {}, s0 = 0.f, s0x = 0.f;

	void setSampleRate(float sr) {
		double t = 1.0 / sr;
		for (int i = 0; i < 3; i++) {
			double r = std::exp(kElliptic[i].sigma * t);
			double wz = 2.0 * 3.14159265358979323846 * kElliptic[i].zeroHz * t;
			double B1 = -2.0 * std::cos(wz);
			double A1 = -2.0 * r * std::cos(kElliptic[i].omega * t), A2 = r * r;
			b1[i] = (float) B1;
			a1[i] = (float) A1;
			a2[i] = (float) A2;
			k[i] = (float) ((1.0 + A1 + A2) / (2.0 + B1));  // unity gain at 0 Hz
		}
		// The real pole. Its zero is placed so that the whole filter has, at
		// 7.5 kHz, the gain of the analogue one: the matched Z transform
		// keeps the frequencies but bends the gains near half the rate.
		double p = std::exp(kEllipticRealPole * t);
		c1 = (float) p;
		double target = analogueGain(7500.0), lo = 0.0, hi = 1.0;
		for (int i = 0; i < 40; i++) {
			double mid = 0.5 * (lo + hi);
			beta = (float) mid;
			k1 = (float) ((1.0 - p) / (1.0 + mid));
			if (digitalGain(7500.0, sr) > target)
				lo = mid;
			else
				hi = mid;
		}
		reset();
	}

	/** Gain of the analogue filter at `hz`, 1 at 0 Hz. */
	static double analogueGain(double hz) {
		double w = 2.0 * 3.14159265358979323846 * hz, g = 1.0;
		for (int i = 0; i < 3; i++) {
			double s = kElliptic[i].sigma, o = kElliptic[i].omega, wz = 2.0 * 3.14159265358979323846 * kElliptic[i].zeroHz;
			double p2 = s * s + o * o;
			// |(s - p)(s - p*)| at s = jw, over its value at 0; the same for the zeros.
			double den = std::sqrt((s * s + (w - o) * (w - o)) * (s * s + (w + o) * (w + o))) / p2;
			double num = std::fabs(wz * wz - w * w) / (wz * wz);
			g *= num / den;
		}
		return g * std::fabs(kEllipticRealPole) / std::sqrt(kEllipticRealPole * kEllipticRealPole + w * w);
	}

	/** Gain of this filter at `hz`. */
	double digitalGain(double hz, double sr) const {
		double w = 2.0 * 3.14159265358979323846 * hz / sr;
		double c = std::cos(w), s = std::sin(w), c2 = std::cos(2.0 * w), s2 = std::sin(2.0 * w);
		double nr = 1.0 + beta * c, ni = -beta * s, dr = 1.0 - c1 * c, di = c1 * s;
		double g = k1 * std::sqrt((nr * nr + ni * ni) / (dr * dr + di * di));
		for (int i = 0; i < 3; i++) {
			nr = 1.0 + b1[i] * c + c2;
			ni = -b1[i] * s - s2;
			dr = 1.0 + a1[i] * c + a2[i] * c2;
			di = -a1[i] * s - a2[i] * s2;
			g *= k[i] * std::sqrt((nr * nr + ni * ni) / (dr * dr + di * di));
		}
		return g;
	}

	void reset() {
		for (int i = 0; i < 3; i++)
			s1[i] = s2[i] = 0.f;
		s0 = s0x = 0.f;
	}

	float process(float x) {
		float y = k1 * (x + beta * s0x) + c1 * s0;
		s0x = x;
		s0 = y;
		// Three sections, transposed direct form II.
		for (int i = 0; i < 3; i++) {
			float in = k[i] * y;
			float out = in + s1[i];
			s1[i] = b1[i] * in - a1[i] * out + s2[i];
			s2[i] = in - a2[i] * out;
			y = out;
		}
		return y;
	}
};

// ---------------------------------------------------------------------------
// Pre-emphasis and de-emphasis
// ---------------------------------------------------------------------------
// [SM] "a shelving pre-emphasis network which provides 2.6 dB of boost at
// 2 kHz and 8.15 dB at 8 kHz"; the output board has the de-emphasis. A zero
// at 2 kHz and a pole at 6.3 kHz give those two figures (2.6 and 8.2 dB); the
// project above finds the same pole (39606 rad/s) and 12550 rad/s for the
// de-emphasis. It matters only with the converters: the noise of the
// quantiser is cut by the de-emphasis, and the highs clip sooner.
constexpr float kEmphasisZero = 12550.f, kEmphasisPole = 39606.f;  // rad/s

struct Shelf {
	float b0 = 1.f, b1 = 0.f, a1 = 0.f, x1 = 0.f, y1 = 0.f;

	/** `boost`: the pre-emphasis; otherwise its exact inverse. */
	void set(float sr, bool boost) {
		float kz = 2.f * sr / kEmphasisZero, kp = 2.f * sr / kEmphasisPole;
		float n0 = 1.f + kz, n1 = 1.f - kz, d0 = 1.f + kp, d1 = 1.f - kp;
		if (boost) {
			b0 = n0 / d0;
			b1 = n1 / d0;
			a1 = d1 / d0;
		}
		else {
			b0 = d0 / n0;
			b1 = d1 / n0;
			a1 = n1 / n0;
		}
		x1 = y1 = 0.f;
	}

	float process(float x) {
		float y = b0 * x + b1 * x1 - a1 * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

// ---------------------------------------------------------------------------
// The floating point converters
// ---------------------------------------------------------------------------
// [SM, gain ranger] Five comparators at 5.0, 2.24, 1.12, 0.56 and 0.28 V
// choose, "immediately prior to converting each sample", a gain of 0, 6, 12
// or 18 dB in front of a 12 bit successive approximation converter: a
// 12 bit mantissa and a 2 bit exponent, which the floating point converter
// card turns into a 16 bit word. The output board does the reverse: a
// 12 bit DAC followed by an attenuator of 1, 1/2, 1/4 or 1/8.
// Here full scale is 1.

/** A sample through the ADC: clipped at full scale, then quantised with the
step its level gives. Below 0.56 V (0.112) the step is 1/8 of the top one. */
inline float adc(float x, bool* clipped = NULL) {
	if (x > 1.f || x < -1.f) {
		x = x > 0.f ? 1.f : -1.f;
		if (clipped)
			*clipped = true;
	}
	float a = std::fabs(x);
	float gain = a > 0.448f ? 1.f : (a > 0.224f ? 2.f : (a > 0.112f ? 4.f : 8.f));
	float scale = 2047.f * gain;
	return std::round(x * scale) / scale;
}

/** A 16 bit word through the DAC: the exponent is the largest attenuation
that still holds the word, the mantissa is cut to 12 bits. */
inline float dac(float y) {
	y = clampf(y, -1.f, 1.f);
	float a = std::fabs(y);
	float gain = a >= 0.5f ? 1.f : (a >= 0.25f ? 2.f : (a >= 0.125f ? 4.f : 8.f));
	float scale = 2047.f * gain;
	return std::round(y * scale) / scale;
}

// ---------------------------------------------------------------------------
// Resampling
// ---------------------------------------------------------------------------

/** A table of windowed sinc interpolators: `taps` weights for each of
`kPhases` fractions, read with a linear interpolation between two rows. */
struct SincTable {
	static constexpr int kPhases = 128;
	int taps = 0;
	std::vector<float> w;

	void build(int n, double beta) {
		taps = n;
		w.assign((size_t) (kPhases + 1) * taps, 0.f);
		int first = -(taps / 2 - 1);
		double half = taps / 2.0;
		for (int p = 0; p <= kPhases; p++) {
			double f = (double) p / kPhases, sum = 0.0;
			std::vector<double> row(taps);
			for (int i = 0; i < taps; i++) {
				double x = f - (first + i);
				double s = std::fabs(x) < 1e-9 ? 1.0 : std::sin(3.14159265358979323846 * x) / (3.14159265358979323846 * x);
				double r = x / half;
				double win = r * r < 1.0 ? bessel(beta * std::sqrt(1.0 - r * r)) / bessel(beta) : 0.0;
				row[i] = s * win;
				sum += row[i];
			}
			for (int i = 0; i < taps; i++)
				w[(size_t) p * taps + i] = (float) (row[i] / sum);
		}
	}

	static double bessel(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 30; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	/** The value at `base + f` (0 <= f <= 1) of a signal held in a ring of
	size mask + 1. The taps run from base - (taps/2 - 1) to base + taps/2. */
	float read(const float* ring, int mask, int base, float f) const {
		float pos = f * kPhases;
		int p = (int) pos;
		if (p >= kPhases)
			p = kPhases - 1;
		float t = pos - p;
		const float* r0 = &w[(size_t) p * taps];
		const float* r1 = r0 + taps;
		int i0 = base - (taps / 2 - 1);
		float acc = 0.f;
		for (int i = 0; i < taps; i++) {
			float c = r0[i] + t * (r1[i] - r0[i]);
			acc += c * ring[(i0 + i) & mask];
		}
		return acc;
	}
};

}  // namespace lex224
