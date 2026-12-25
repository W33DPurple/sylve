// The three oscillators and the noise generator of the Synthi AKS. Free of
// <rack.hpp>. See Common.hpp for the sources.
//
// [Handbook p.14-15]:
//   Oscillator 1  sine and ramp; FREQUENCY, SHAPE of the sine ("mainly even
//                 harmonics may be added"), a LEVEL for each; 1 Hz - 10 kHz
//                 on the dial; sine 2 V p-p, ramp 2 V p-p; 0.32 V/octave;
//                 matrix row 3 (the two waves mixed by their levels),
//                 column I.
//   Oscillator 2  rectangle and triangle; FREQUENCY, SHAPE, two LEVELs;
//                 1 Hz - 10 kHz; square 2 V p-p, triangle 1.5 V p-p at the
//                 symmetrical position, ramp 3 V p-p at the extreme one;
//                 0.32 V/octave; row 4 (mixed), column J.
//   Oscillator 3  the same waves, "audio and subsonic": 0.025 - 500 Hz on the
//                 dial; square 4 V p-p, triangle 3 V p-p (6 V p-p as a ramp);
//                 0.26 V/octave; rows 5 (square) and 6 (triangle), column K.
//   Noise         white and coloured, LEVEL and COLOUR, 3 V p-p; row 7.
// [Handbook p.27, Fig. II-4..6]: SHAPE at 5 gives the pure sine, the square
// and the symmetrical triangle; at 1 and 9 the even harmonics of the sine,
// the narrow pulses, the two ramps. One SHAPE knob moves the width of the
// rectangle and the symmetry of the triangle together.
//
// What is estimated: the dial laws are exponential from end to end of the
// printed ranges (est.: the dials are "slow motion vernier drives with an
// ordinary carbon pot behind" [Hinton], their law is not printed); the even
// harmonic of the sine is a pure second harmonic up to 60 % (est.); the
// width runs from 5 to 95 % (est.); the levels are linear (est.); no drift.
#pragma once
#include "Common.hpp"

namespace synthi {

// --- frequency laws ---------------------------------------------------------------
static constexpr float kOsc12VoltsPerOct = 0.32f;  // [Handbook p.14]
static constexpr float kOsc3VoltsPerOct = 0.26f;   // [Handbook p.15]
static constexpr float kOsc12LowHz = 1.f, kOsc12HighHz = 10000.f;
static constexpr float kOsc3LowHz = 0.025f, kOsc3HighHz = 500.f;

/** Oscillator 1 or 2: the FREQUENCY dial (0..10) and the volts of column
I or J. */
inline float osc12Hz(float dial, float cv) {
	float oct = std::log2(kOsc12HighHz / kOsc12LowHz) * clampf(dial, 0.f, 10.f) / 10.f + clampf(cv, -12.f, 12.f) / kOsc12VoltsPerOct;
	return kOsc12LowHz * std::exp2(oct);
}
inline float osc3Hz(float dial, float cv) {
	float oct = std::log2(kOsc3HighHz / kOsc3LowHz) * clampf(dial, 0.f, 10.f) / 10.f + clampf(cv, -12.f, 12.f) / kOsc3VoltsPerOct;
	return kOsc3LowHz * std::exp2(oct);
}
/** The dial of oscillator 1 or 2 that gives `hz` with no control voltage. */
inline float osc12DialFor(float hz) {
	return 10.f * std::log2(hz / kOsc12LowHz) / std::log2(kOsc12HighHz / kOsc12LowHz);
}

/** The width of the rectangle (and the rising share of the triangle) for a
SHAPE dial 0..10 (est.: 5 % to 95 %). */
inline float shapeDuty(float shape) {
	return 0.05f + 0.9f * clampf(shape, 0.f, 10.f) / 10.f;
}

/** A phase and its increment, shared by the three oscillators. */
struct Phase {
	float phase = 0.f, dt = 0.f;
	/** Advances by `hz`; returns true when the phase wrapped. */
	bool step(float hz, float sampleTime) {
		dt = clampf(hz * sampleTime, 0.f, 0.45f);
		phase += dt;
		if (phase >= 1.f) {
			phase -= 1.f;
			return true;
		}
		return false;
	}
};

/** Oscillator 1: the sine (SHAPE adds its second harmonic) and the ramp,
each +/- 1 V. */
struct Osc1 {
	Phase p;
	float sine = 0.f, ramp = 0.f;
	void reset(float phase = 0.f) {
		p.phase = wrap01(phase);
		sine = ramp = 0.f;
	}
	void process(float hz, float shape, float sampleTime) {
		p.step(hz, sampleTime);
		float s = std::sin(kTwoPi * p.phase);
		float b = 0.6f * (clampf(shape, 0.f, 10.f) - 5.f) / 5.f;
		// 2 s^2 - 1 = -cos(2 x): the second harmonic, in phase with the peaks.
		sine = (s + b * (2.f * s * s - 1.f)) / (1.f + std::fabs(b));
		ramp = 2.f * p.phase - 1.f - polyBlep(p.phase, p.dt);
	}
};

/** Oscillators 2 and 3: the rectangle (+/- 1) and the triangle (+/- 1 at its
extremes), band-limited by their steps and corners. */
struct OscPulseTri {
	Phase p;
	float square = 0.f, tri = 0.f;
	void reset(float phase = 0.f) {
		p.phase = wrap01(phase);
		square = tri = 0.f;
	}
	void process(float hz, float duty, float sampleTime) {
		p.step(hz, sampleTime);
		float dt = p.dt;
		float d = clampf(duty, std::max(0.02f, 2.f * dt), std::min(0.98f, 1.f - 2.f * dt));
		float ph = p.phase;
		// Rectangle: +1 over the first share of the cycle.
		float sq = ph < d ? 1.f : -1.f;
		sq += polyBlep(ph, dt);              // the step up at 0
		sq -= polyBlep(wrap01(ph - d), dt);  // the step down at d
		square = sq;
		// Triangle: up over the same share, down over the rest.
		float tr = ph < d ? -1.f + 2.f * ph / d : 1.f - 2.f * (ph - d) / (1.f - d);
		float change = 2.f / (d * (1.f - d));  // per unit of phase
		tr += change * dt * polyBlamp(ph, dt);
		tr -= change * dt * polyBlamp(wrap01(ph - d), dt);
		tri = tr;
	}
};

/** The triangle's peak volts at a SHAPE: 0.75 V (1.5 V p-p) symmetrical, up
to 1.5 V (3 V p-p) as a ramp, for oscillator 2 [Handbook p.14]; twice that for
oscillator 3. Linear in between (est.). */
inline float triPeak(float duty) {
	return 0.75f + 0.75f * clampf(std::fabs(2.f * duty - 1.f) / 0.9f, 0.f, 1.f);
}

// --- noise ---------------------------------------------------------------------------
/** White noise and its COLOUR: 5 is white, 0 the lows, 10 the highs
[Handbook p.23, Fig. II-8]. The tilt is two first-order shelves around 1 kHz
(est.: the figure gives the shape, not the corners). 3 V p-p: the uniform
draw of +/- 1.5 V (est.: a peak-to-peak for a random signal is a reading of
the meter). */
struct Noise {
	Random random;
	Pole lp;
	float g = 0.f;
	void setSampleRate(float sr) {
		g = poleGainHz(1000.f, 1.f / sr);
	}
	void reset() {
		lp = Pole();
		random.seed(0x2545F491u);
	}
	float process(float colour) {
		float w = 1.5f * random.uniform();
		float low = lp.low(w, g);
		float high = w - low;
		float c = (clampf(colour, 0.f, 10.f) - 5.f) / 5.f;
		// Equal loudness at the two ends (est.): the shelves are lifted by
		// what the halves lose.
		if (c < 0.f)
			return (1.f + c) * w - c * 1.8f * low;
		return (1.f - c) * w + c * 1.4f * high;
	}
};

}  // namespace synthi
