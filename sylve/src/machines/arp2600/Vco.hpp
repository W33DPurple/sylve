// The three voltage controlled oscillators: the 4027-1 submodule, a sawtooth
// oscillator under an exponential converter, and the waveform converters of
// boards 2 and 2-1 that make the other shapes from its sawtooth.
// See Common.hpp for the sources.
#pragma once
#include "Common.hpp"

namespace model2600 {

// --- Frequency [Board 2] [Service 3.4.2] [Manual 4.11] ------------------------
// INITIAL OSCILLATOR FREQUENCY: a 100k linear slider between ground and +15 V,
// through R43 150k into the summing point where 100k (R56 84.5k and the
// V/OCT trimmer) is one volt per octave: 15 x 100 / 150 = 10 octaves, "about
// ten octaves" [Manual]. Calibration: "coarse frequency slider far right,
// fine tune slider mid range, adjust for 8.33 kHz" [Service 3.4.2]. The panel
// prints 10, 100, 1 kHz and 10 kHz along the slider.
static constexpr float kVcoTopHz = 8333.33f;
static constexpr float kVcoSliderOct = 10.f;
// FINE TUNE: a 100k linear slider between -15 V and +15 V through R44 3.3 M:
// +/-15 x 100k / 3.3M = +/-0.4545 octave. [Manual] says the slider "covers a
// little less than half an octave"; the schematic is followed (it draws the
// two ends of the slider on the two supplies), which gives that much on each
// side of the centre.
static constexpr float kFineOct = 15.f * 100.f / 3300.f;
// LF position of the range switch [Board 2] [4027]: C40 0.015 uF is added to
// the 680 pF timing capacitor of the module, and R53 and R105, 220k each, in
// series from -15 V (as the switch is read on the drawing), pull the summing
// point down by 15 x 100 / 440 = 3.41 octaves: 245 times slower, 0.033 Hz to
// 34 Hz, where the panel prints .03 to 30 Hz. The keyboard voltage is disconnected [Manual 4.11].
static constexpr float kLfRatio = (680.f / 15680.f) * 0.094150f;  // 2^-3.409
// FM inputs: 100k audio sliders into R57 100k (1 V/octave with the slider
// up), R58 220k and R59 470k [Board 2].
static constexpr float kFmOct100k = 1.f;
static constexpr float kFmOct220k = 100.f / 220.f;
static constexpr float kFmOct470k = 100.f / 470.f;
static constexpr float kFmLoad100k = 1.f, kFmLoad220k = 2.2f, kFmLoad470k = 4.7f;

/** Position of the INITIAL FREQUENCY slider that gives `hz` (fine tune at
mid-travel, no control voltage). */
inline float vcoSliderFor(float hz) {
	return 1.f + std::log2(hz / kVcoTopHz) / kVcoSliderOct;
}
/** Octaves from C4 for a position of the slider. With `steps`, the slider
moves by semitones from C4: an addition for Rack (the machine is tuned by
ear), so that it stays in tune with the rest of a rack wherever it is left. */
inline float vcoSliderOct(float x, bool steps) {
	float oct = std::log2(kVcoTopHz / kFreqC4) + kVcoSliderOct * (clampf(x, 0.f, 1.f) - 1.f);
	return steps ? std::round(oct * 12.f) / 12.f : oct;
}
inline float vcoFineOct(float x) {
	return kFineOct * (2.f * clampf(x, 0.f, 1.f) - 1.f);
}

// --- Waveforms [Manual 4.111-4.113] [Service 2.3] ----------------------------
// "The SAWTOOTH and PULSE outputs are positive-going only, while the TRIANGLE
// and SINE waveforms are balanced on either side of 0 V": 10 V peak to peak
// each. "The triangle and sine wave outputs are out of phase."
static constexpr float kSawVolts = 10.f;
static constexpr float kPulseVolts = 10.f;
static constexpr float kBalancedPeak = 5.f;
// PULSE WIDTH: "from 10% to 90% duty cycle"; "the sensitivity is 10% of
// range/volt" [Manual 4.112]. The square of VCO-1 is trimmed to 50 %
// [Service 3.4.1].
static constexpr float kWidthMin = 0.1f, kWidthMax = 0.9f;
static constexpr float kWidthPerVolt = 0.1f;
// The sine is the triangle rounded by the pair of FETs Q3 [Board 2-1] and
// trimmed by ear for "the best sine waveform" [Service 3.4.3]. What such a
// shaper leaves of the third harmonic is not documented: 1 % (est.).
static constexpr float kSineThird = 0.01f;
// The oscillators wander a little, each on its own: about a cent (est.).
static constexpr float kDriftCents = 1.2f;

inline float pulseWidth(float slider, float modVolts) {
	return kWidthMin + (kWidthMax - kWidthMin) * clampf(slider, 0.f, 1.f) + kWidthPerVolt * modVolts;
}

struct Vco {
	float phase = 0.f;
	// Volts, as on the output jacks.
	float saw = 0.f, pulse = 0.f, tri = 0.f, sine = 0.f;
	Random random;
	float wander = 0.f;

	void reset(float startPhase) {
		phase = startPhase;
		saw = pulse = tri = sine = wander = 0.f;
	}

	/** Residue of a band-limited step of height 1 at distance d (in samples)
	from the step, before (d < 0) or after it. As in MINIMOOG/src/dsp. */
	static float blep(float d) {
		if (d >= 0.f && d < 1.f)
			return -0.5f * (1.f - d) * (1.f - d);
		if (d < 0.f && d > -1.f)
			return 0.5f * (1.f + d) * (1.f + d);
		return 0.f;
	}
	/** The same for a corner: a slope that changes by 1 per sample. */
	static float blamp(float d) {
		if (d < 0.f)
			d = -d;
		if (d >= 1.f)
			return 0.f;
		float u = 1.f - d;
		return u * u * u / 6.f;
	}
	/** Distance, in samples, from the event at phase `at` (the nearest one). */
	float distance(float at, float dphi) const {
		float d = phase - at;
		if (d > 0.5f)
			d -= 1.f;
		else if (d < -0.5f)
			d += 1.f;
		return d / dphi;
	}

	/** One sample. `width` is the duty cycle of the pulse; `shapes` asks for
	the triangle and the sine as well (VCO-2). `drift`: 1 lets the oscillator
	wander, 0 holds it. */
	void process(float hz, float sampleTime, float width, bool shapes, float drift) {
		// A slow random walk: its standard deviation is 0.015 and it rarely
		// leaves 0.036, which is made kDriftCents (a cent is 0.0005778).
		wander += 0.0002f * (random.uniform() - 0.15f * wander);
		hz *= 1.f + drift * wander * (kDriftCents * 0.0005778f / 0.036f);
		float dphi = clampf(hz * sampleTime, 1e-9f, 0.45f);
		phase += dphi;
		if (phase >= 1.f)
			phase -= 1.f;

		// The ramp rises from 0 to +10 V and falls back at phase 0.
		float d0 = distance(0.f, dphi);
		saw = kSawVolts * (phase - blep(d0));

		// The comparator has the sawtooth on its inverting input [Board 2-1,
		// A15]: the pulse is up from the fall of the ramp until the ramp
		// reaches the width voltage.
		if (width <= 0.f)
			pulse = 0.f;
		else if (width >= 1.f)
			pulse = kPulseVolts;
		else
			pulse = kPulseVolts * ((phase < width ? 1.f : 0.f) + blep(d0) - blep(distance(width, dphi)));

		if (shapes) {
			// Q1 and Q2 fold the ramp about its middle: the triangle is at
			// its top where the sawtooth falls back [Service 2.3.2]. The
			// sine amplifier A17 inverts.
			float t = 2.f * std::fabs(2.f * phase - 1.f) - 1.f;
			t += 8.f * dphi * (blamp(distance(0.5f, dphi)) - blamp(d0));
			tri = kBalancedPeak * t;
			float a = 2.f * kPi * phase;
			sine = -kBalancedPeak * (std::cos(a) + kSineThird * std::cos(3.f * a)) / (1.f + kSineThird);
		}
	}
};

}  // namespace model2600
