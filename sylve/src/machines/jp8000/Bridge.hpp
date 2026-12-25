// JP 8000: from the rate of the machine to the rate of Rack. Free of
// <rack.hpp>.
//
// The oscillators of a voice are computed at 44.1 kHz, the rate of the
// converter of the machine [Service p.21, p.23], because what they fold back
// under half that rate is part of the sound (the Super Saw, the ring
// modulator, the cross modulation). On the machine a converter with an
// oversampling digital filter (uPD63200) turns those samples into a voltage.
// Here a filter of the same kind turns them into samples at the rate of Rack:
// a sinc of 32 samples under a Kaiser window, flat to 19 kHz, 6 dB down at
// 22.05 kHz and 70 dB down from 25 kHz (est.: the curve of the converter is in
// its datasheet, which was not collected). At 44.1 kHz in Rack the samples
// pass as they are.
//
// One per voice, in front of the filter, and not one at the output: started
// again with the note when PHASE RESET is on, it makes two notes alike give
// the same samples at any rate.
#pragma once
#include "Common.hpp"

namespace jp8000 {

static constexpr int kBridgeTaps = 32;
static constexpr int kBridgePhases = 64;

struct BridgeTable {
	float h[kBridgePhases + 1][kBridgeTaps];

	static double bessel0(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 40; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	BridgeTable() {
		const double pi = 3.14159265358979323846, beta = 7.0, half = kBridgeTaps / 2;
		for (int p = 0; p <= kBridgePhases; p++) {
			double frac = (double) p / kBridgePhases, sum = 0.0, w[kBridgeTaps];
			for (int k = 0; k < kBridgeTaps; k++) {
				// The weight of the sample k steps back, for an output `frac`
				// of a sample after the newest one, 16 samples late.
				double t = k - half + frac;
				double window = std::fabs(t) < half ? bessel0(beta * std::sqrt(1.0 - (t / half) * (t / half))) / bessel0(beta) : 0.0;
				double sinc = std::fabs(t) < 1e-9 ? 1.0 : std::sin(pi * t) / (pi * t);
				w[k] = sinc * window;
				sum += w[k];
			}
			for (int k = 0; k < kBridgeTaps; k++)
				h[p][k] = (float) (w[k] / sum);
		}
	}
};

inline const BridgeTable& bridgeTable() {
	static const BridgeTable table;
	return table;
}

struct Bridge {
	float buffer[2 * kBridgeTaps] = {};  // every sample twice, so that a run of 32 never wraps
	int pos = 0;
	double frac = 0.0;  // samples of the machine since the newest one

	void reset() {
		for (float& b : buffer)
			b = 0.f;
		pos = 0;
		frac = 0.0;
	}

	void push(float x) {
		pos = pos == 0 ? kBridgeTaps - 1 : pos - 1;
		buffer[pos] = buffer[pos + kBridgeTaps] = x;
	}

	/** One sample at the rate of Rack. `step` is kOscRate over that rate;
	`next()` computes one sample at kOscRate. */
	template <class Next>
	float process(double step, Next&& next) {
		if (step == 1.0)
			return next();
		frac += step;
		while (frac >= 1.0) {
			push(next());
			frac -= 1.0;
		}
		double x = frac * kBridgePhases;
		int p = (int) x;
		float t = (float) (x - p);
		const BridgeTable& table = bridgeTable();
		const float* a = table.h[p];
		const float* b = table.h[p + 1];
		const float* s = buffer + pos;  // s[k] is the sample k steps back
		float acc = 0.f;
		for (int k = 0; k < kBridgeTaps; k++)
			acc += s[k] * (a[k] + t * (b[k] - a[k]));
		return acc;
	}
};

}  // namespace jp8000
