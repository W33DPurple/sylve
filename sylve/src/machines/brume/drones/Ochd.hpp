// øchd: the engine of the DivKid / Instruō eight-LFO module.
//
// The hardware is an analogue circuit and no schematic or measurement of it
// is published (searched: the Instruō manual and quick-start sheet, the
// product pages, the announcements of December 2019). Everything below says
// where it comes from.
//
// DOCUMENTED (ref/ochd_manual.pdf, p.3, 6 and 7):
//   - eight free-running bipolar triangle LFOs, fastest (1) to slowest (8);
//   - "Output range: 10Vpp": -5 V to +5 V;
//   - knob fully clockwise: LFO 1 "can go up to 160Hz" without CV;
//   - knob fully anticlockwise: LFO 8 "can go down to a 25 minute cycle";
//   - knob at its centre: LFO 1 "between 3Hz and 7Hz";
//   - the CV is summed with the knob and scaled or inverted by the
//     attenuverter; positive CV exceeds the range of the knob; negative CV
//     "can force each individual LFO to completely stall", which the manual
//     calls a track and hold: the outputs keep their voltage;
//   - the frequencies "tuned by ear", not multiples of each other.
// ESTIMATED:
//   - the law of the knob: exponential, 10 octaves. It is the exponential
//     that goes through the three documented points: 160 Hz at the top and
//     5 Hz (the middle of "3 to 7 Hz") at the centre give 5 octaves per half
//     turn, so 0.156 Hz at the bottom for LFO 1;
//   - the ratio between two adjacent outputs. With the law above, the
//     25-minute cycle of LFO 8 at the bottom fixes the ratio between LFO 1
//     and LFO 8 at 234.4, an average of 2.18 per step. The seven steps are
//     set unequal on purpose, around that average: 1.93, 2.31, 2.07, 2.43,
//     1.87, 2.59 and 2.158 (the last one closes the product). None of the
//     seven is a measurement;
//   - the CV: it adds to the rate, linearly, 20 % of the top rate per volt at
//     full attenuverter (+5 V doubles the top rate; -5 V stops everything
//     from any position of the knob, which is what the track-and-hold patch
//     of the manual needs). A rate that would be negative is zero: the LFOs
//     stall, they do not run backwards (nothing published says they do);
//   - all eight start at 0 V, rising;
//   - the colours of the LEDs (green above 0 V, amber below).
#pragma once
#include "../../../core/Quantum.hpp"
#include "Common.hpp"

namespace ochd {

constexpr int kLfos = 8;
/** DOCUMENTED: 10 Vpp. */
constexpr float kPeakVolts = 5.f;
/** DOCUMENTED: LFO 1 with the knob fully clockwise. */
constexpr double kTopHz = 160.0;
/** DOCUMENTED: the cycle of LFO 8 with the knob fully anticlockwise. */
constexpr double kSlowestCycle = 25.0 * 60.0;
/** ESTIMATE: octaves covered by the knob (see the header). */
constexpr double kKnobOctaves = 10.0;
/** ESTIMATE: part of the top rate added per volt of CV. */
constexpr double kCvPerVolt = 0.2;

/** The frequency of each LFO with the knob fully clockwise. The first is
documented; the others follow from the estimated ratios. */
inline const double* topHz() {
	static double hz[kLfos] = {};
	static qt::Built done{false};
	if (!done) {
		// ESTIMATE: six of the seven ratios; the seventh makes LFO 8 land on
		// the documented 25 minutes at the bottom of the knob.
		const double ratio[6] = {1.93, 2.31, 2.07, 2.43, 1.87, 2.59};
		double total = kTopHz * kSlowestCycle / std::pow(2.0, kKnobOctaves);
		hz[0] = kTopHz;
		for (int i = 0; i < 6; i++)
			hz[i + 1] = hz[i] / ratio[i];
		hz[7] = kTopHz / total;
		done = true;
	}
	return hz;
}

/** The rate as a part of the top rate: 1 with the knob fully clockwise and no
CV. `knob` 0..1, `att` -1..1, `cv` in volts. Never negative. */
inline double rate(float knob, float att, float cv) {
	double k = std::pow(2.0, kKnobOctaves * (dt::clampd(knob, 0.0, 1.0) - 1.0));
	double r = k + kCvPerVolt * dt::clampd(att, -1.0, 1.0) * dt::sanitize(cv);
	return r > 0.0 ? r : 0.0;
}

struct Engine {
	double phase[kLfos] = {};
	double sampleTime = 1.0 / 48000.0;

	void setSampleRate(double sr) {
		sampleTime = 1.0 / sr;
	}

	void reset() {
		for (int i = 0; i < kLfos; i++)
			phase[i] = 0.0;
	}

	/** A triangle that starts at 0, rises to 1 at a quarter of the cycle. */
	static double triangle(double ph) {
		if (ph < 0.25)
			return 4.0 * ph;
		if (ph < 0.75)
			return 2.0 - 4.0 * ph;
		return 4.0 * ph - 4.0;
	}

	void process(float knob, float att, float cv, float* out) {
		const double* top = topHz();
		double r = rate(knob, att, cv) * sampleTime;
		for (int i = 0; i < kLfos; i++) {
			double inc = top[i] * r;
			if (inc > 0.5)
				inc = 0.5;
			phase[i] += inc;
			if (phase[i] >= 1.0)
				phase[i] -= 1.0;
			out[i] = (float) (kPeakVolts * triangle(phase[i]));
		}
	}
};

}  // namespace ochd
