// The audio analysis of the Arbhar [Manual p.26]: "Takes an audio signal
// input and looks for `attacks' defined by sharp spectral changes of the
// incoming sound." The manual does not say how; this is an estimate built on
// the usual idea of a spectral flux, made cheap:
//   - four bands (below 150 Hz, 150-600 Hz, 600 Hz-2.5 kHz, above 2.5 kHz),
//     split with one-pole low passes;
//   - in each band, a fast (4 ms) and a slow (80 ms) envelope of the power,
//     in dB; the rise of the fast one over the slow one is the change of
//     that band;
//   - the flux is the sum of the positive changes of the four bands, so that
//     a change of colour counts as well as a change of level;
//   - an attack is a flux above the threshold set by Sense (Laws.hpp), on a
//     signal louder than -46 dB re 5 V (est.), checked every 32 samples.
// What happens after an attack (the Hold time during which the analysis is
// unarmed, the recording, the Pulse output) is in Engine.hpp.
#pragma once

#include "Common.hpp"

namespace arbhar {

struct OnsetDetector {
	static constexpr int kBands = 4;
	float fs = 48000.f;
	float lp[3] = {};
	float aLp[3] = {};
	float fast[kBands] = {}, slow[kBands] = {};
	float aFast = 0.f, aSlow = 0.f;
	int hop = 0;
	float lastFlux = 0.f;

	void setSampleRate(float sr) {
		fs = sr;
		static const float hz[3] = {150.f, 600.f, 2500.f};
		for (int i = 0; i < 3; i++)
			aLp[i] = 1.f - std::exp(-2.f * kPi * hz[i] / fs);
		aFast = onePoleCoeff(0.004f, fs);
		aSlow = onePoleCoeff(0.080f, fs);
	}

	void reset() {
		for (int i = 0; i < 3; i++)
			lp[i] = 0.f;
		for (int b = 0; b < kBands; b++)
			fast[b] = slow[b] = 0.f;
		hop = 0;
		lastFlux = 0.f;
	}

	/** One sample in volts. Returns true at an attack. */
	bool process(float x, float thresholdDb) {
		for (int i = 0; i < 3; i++)
			lp[i] += aLp[i] * (x - lp[i]);
		float band[kBands] = {lp[0], lp[1] - lp[0], lp[2] - lp[1], x - lp[2]};
		float total = 0.f;
		for (int b = 0; b < kBands; b++) {
			float p = band[b] * band[b];
			fast[b] += aFast * (p - fast[b]);
			slow[b] += aSlow * (p - slow[b]);
			total += fast[b];
		}
		if (++hop < 32)
			return false;
		hop = 0;
		// Below -46 dB re 5 V (a mean square of 25 * 10^-4.6): no attack.
		if (total < 25.f * 2.5e-5f) {
			lastFlux = 0.f;
			return false;
		}
		float flux = 0.f;
		for (int b = 0; b < kBands; b++) {
			float f = 10.f * std::log10(fast[b] + 1e-9f);
			float s = 10.f * std::log10(slow[b] + 1e-9f);
			flux += std::max(0.f, f - s);
		}
		bool attack = flux >= thresholdDb && lastFlux < thresholdDb;
		lastFlux = flux;
		return attack;
	}
};

}  // namespace arbhar
