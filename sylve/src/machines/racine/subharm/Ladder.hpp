// Moog transistor ladder low-pass, four poles, with the saturation of each
// stage. No <rack.hpp>.
//
// Model: Antti Huovilainen, "Non-linear digital implementation of the Moog
// ladder filter", Proc. DAFx-04, Naples, 2004. Each stage is a one-pole whose
// input and state pass through tanh (the differential pair of the ladder), the
// loop runs twice per sample and the feedback is taken from the average of the
// last two outputs (half a sample of delay, which keeps the resonance in tune).
// The two polynomials that correct the cutoff and the resonance against the
// sample rate are those of Victor Lazzarini's implementation of that paper
// (Csound opcode "moogladder", Opcodes/moogladder.c), also found in
// https://github.com/ddiakopoulos/MoogLadders (HuovilainenModel.h).
#pragma once
#include "../../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include <cmath>

namespace subh {

struct Ladder {
	// Signals are normalised (+/-1 nominal). The paper's "thermal voltage"
	// factor sets where the stages start to saturate, and with it how loud
	// the filter sings when it oscillates on its own. The hardware's value is
	// not published; this one puts the self-oscillation near the level of an
	// oscillator. (est.)
	static constexpr double kThermal = 0.18;

	double stage[4] = {};
	double stageTanh[3] = {};
	double delay[6] = {};
	double sampleRate = 96000.0;

	void setSampleRate(double sr) {
		sampleRate = sr;
	}

	void reset() {
		for (double& v : stage)
			v = 0.0;
		for (double& v : stageTanh)
			v = 0.0;
		for (double& v : delay)
			v = 0.0;
	}

	/** `resonance` 0..1; the loop oscillates on its own from about 1. */
	float process(float in, float cutoffHz, float resonance) {
		double fc = cutoffHz / sampleRate;
		if (fc > 0.4)
			fc = 0.4;
		if (fc < 1e-5)
			fc = 1e-5;
		double f = fc * 0.5;  // the loop below runs at twice the rate
		double fc2 = fc * fc;
		double fc3 = fc2 * fc;
		double fcr = 1.8730 * fc3 + 0.4955 * fc2 - 0.6490 * fc + 0.9988;
		double acr = -3.9364 * fc2 + 1.8409 * fc + 0.9968;
		double tune = (1.0 - fastd::expd(-2.0 * 3.14159265358979323846 * f * fcr)) / kThermal;
		double res4 = 4.0 * resonance * acr;

		for (int j = 0; j < 2; j++) {
			double input = in - res4 * delay[5];
			delay[0] = stage[0] = delay[0] + tune * (fastd::tanhd(input * kThermal) - stageTanh[0]);
			for (int k = 1; k < 4; k++) {
				input = stage[k - 1];
				stageTanh[k - 1] = fastd::tanhd(input * kThermal);
				stage[k] = delay[k] + tune * (stageTanh[k - 1] - (k != 3 ? stageTanh[k] : fastd::tanhd(delay[k] * kThermal)));
				delay[k] = stage[k];
			}
			delay[5] = (stage[3] + delay[4]) * 0.5;
			delay[4] = stage[3];
		}
		// A filter must never hand a NaN to the rest of the patch.
		if (!std::isfinite(delay[5]))
			reset();
		return (float) delay[5];
	}
};

}  // namespace subh
