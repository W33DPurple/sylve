// The filter / oscillator of the Synthi AKS: the diode ladder of the VCS3.
// Free of <rack.hpp>. See Common.hpp for the sources.
//
// [Handbook p.15]: "A multi-purpose filter, resonator and oscillator, with
// adjustable bandwidth (Q) and frequency. Manual control of frequency, mode
// [RESPONSE] and output level. Range 5 Hz - 10 kHz on dial. Cut-off rate
// 18 dB/octave max. Q 20 max. Control: frequency 0.2 V/octave. Matrix: 10,
// H, N." [Handbook p.21, Exp. 5]: RESPONSE "about 5" gives the sharpest band
// without ringing, a little higher and it rings on its own ("a pure sound of
// its own: there is no input signal"); "the Filter is most selective when its
// input signal is small". [Hinton, calibration 20-21]: "With filter in
// oscillation and Frequency control on 5, set PR6 for 261 Hz"; "Response
// control gives filtering below 5 and oscillation above".
//
// The circuit: the four state equations of [CF] for the capacitor voltages
// v1..v4 of the ladder ([Griffin] section 2):
//   x1 = tanh((v2 - v1) / 2g)  x2 = tanh((v3 - v2) / 2g)  x3 = tanh((v4 - v3) / 2g)
//   x5 = tanh(v4 / 6g)         u  = tanh((vin - (K + 1/2) v4) / 2Vt)
//   dv1/dt = s (u + x1)        dv2/dt = s (x2 - x1)
//   dv3/dt = s (x3 - x2)       dv4/dt = s (-x5 - x3)
//   y = (K + 1/2) v4,          s = I0 / 2C, g = eta Vt
// with eta = 1 (est.): its linearisation then falls at 17.8 dB/octave a
// decade above its corner, the 18 dB of the handbook, and rings from
// K = 9.32 (tests). Linearised, it rings at 0.9733 s / 2g rad/s: s is set from
// the cutoff so that the ringing pitch is the cutoff (261.6 Hz at FREQUENCY 5
// with no control voltage).
//
// Solved by the explicit midpoint step of [Griffin] section 4 (applied to
// the four states), at 4x (8x at 44.1 kHz and less) so that the step stays
// under half a radian of the highest cutoff; decimated by a fourth-order
// Butterworth. The dial law (1.1 octave a division, 5.8 Hz to 11.8 kHz) is
// the printed range drawn through the calibration point (est.). RESPONSE
// gives K = 9.32 x RESPONSE / 5 (est.: linear, through the point where it
// rings). The input is scaled by 0.03 into the ladder (a 1 V peak wave sits
// at 0.58 of the knee of u) and the output by 1 / (0.6 x 0.03), its gain at
// RESPONSE 0 (est.).
#pragma once
#include "Common.hpp"

namespace synthi {

static constexpr float kFilterVoltsPerOct = 0.2f;          // [Handbook p.15]
static constexpr float kFilterCentreHz = 261.6256f;        // [Hinton 20]
static constexpr float kFilterOctPerDiv = 1.1f;            // (est.)
static constexpr float kFilterEta = 1.f;                   // (est.)
static constexpr float kFilterKRing = 9.3218f;             // where the linearised ladder rings (eta 1)
static constexpr float kFilterRingRatio = 0.973329f;       // ringing rad/s over s / 2g
static constexpr float kFilterIn = 0.03f;                  // (est.)
static constexpr float kFilterOut = 1.f / (0.6f * 0.03f);  // (est.)

/** The cutoff of the dial (0..10) and the volts of column N. */
inline float filterHz(float dial, float cv) {
	return kFilterCentreHz * std::exp2(kFilterOctPerDiv * (clampf(dial, 0.f, 10.f) - 5.f) + clampf(cv, -12.f, 12.f) / kFilterVoltsPerOct);
}
/** The feedback of the RESPONSE dial (0..10). */
inline float filterK(float response) {
	return kFilterKRing * clampf(response, 0.f, 10.f) / 5.f;
}

struct VcsFilter {
	float v[4] = {};
	float sr = 48000.f, h = 1.f / 192000.f;
	int os = 4;
	float last = 0.f;
	Biquad dec[2];

	static int oversamplingFor(float rate) {
		int n = (int) std::ceil(176400.f / std::max(8000.f, rate));
		return std::max(1, std::min(8, n));
	}
	void setSampleRate(float rate) {
		sr = std::max(8000.f, rate);
		os = oversamplingFor(sr);
		h = 1.f / (sr * os);
		// Butterworth, fourth order: Q 0.5412 and 1.3066, at 0.45 of the host rate.
		dec[0].lowpass(0.45f * sr, sr * os, 0.5412f);
		dec[1].lowpass(0.45f * sr, sr * os, 1.3066f);
		reset();
	}
	void reset() {
		for (float& x : v)
			x = 0.f;
		dec[0].clear();
		dec[1].clear();
		last = 0.f;
	}

	/** The derivatives of the states, over s. */
	static void slope(const float* x, float vin, float kHalf, float* d) {
		const float g2 = 2.f * kFilterEta * kVt;
		float x1 = tanhFast((x[1] - x[0]) / g2);
		float x2 = tanhFast((x[2] - x[1]) / g2);
		float x3 = tanhFast((x[3] - x[2]) / g2);
		float x5 = tanhFast(x[3] / (3.f * g2));
		float u = tanhFast((vin - kHalf * x[3]) / (2.f * kVt));
		d[0] = u + x1;
		d[1] = x2 - x1;
		d[2] = x3 - x2;
		d[3] = -x5 - x3;
	}

	/** One host sample: `in` the volts of column H, `hz` the cutoff, `k` the
	feedback. Returns the volts of row 10 before the LEVEL. */
	float process(float in, float hz, float k) {
		in = sanitize(in, 20.f);
		const float g2 = 2.f * kFilterEta * kVt;
		// s from the cutoff, kept under half a radian a step.
		float wMax = 0.5f / h;
		float w = std::min(kTwoPi * std::max(hz, 1.f), wMax * kFilterRingRatio);
		float s = w / kFilterRingRatio * g2;
		float sh = s * h;
		float kHalf = clampf(k, 0.f, 3.f * kFilterKRing) + 0.5f;
		float out = 0.f;
		for (int i = 1; i <= os; i++) {
			float x = (last + (in - last) * (float) (i - 1) / (float) os) * kFilterIn;
			float xm = (last + (in - last) * ((float) i - 0.5f) / (float) os) * kFilterIn;
			float d[4], mid[4];
			slope(v, x, kHalf, d);
			for (int j = 0; j < 4; j++)
				mid[j] = v[j] + 0.5f * sh * d[j];
			slope(mid, xm, kHalf, d);
			for (int j = 0; j < 4; j++)
				v[j] += sh * d[j];
			out = dec[1].process(dec[0].process(kHalf * v[3]));
		}
		last = in;
		if (!std::isfinite(out)) {
			reset();
			return 0.f;
		}
		return kFilterOut * out;
	}
};

}  // namespace synthi
