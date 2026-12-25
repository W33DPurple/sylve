// JP 8000: the Super Saw. Free of <rack.hpp>.
//
// The one part of the machine that is documented in numbers, by measurements
// made on its output [Szabo]. What he found, and what is done with it here:
//
//   - seven sawtooths; the fourth is at the pitch of the note, three are below
//     it and three above, at fixed ratios when DETUNE is at its maximum
//     [Szabo table 1]: kSawOffset;
//   - DETUNE scales those offsets by a curve that he fitted with a polynomial
//     of the eleventh degree through seventeen measured points [Szabo p.11-12,
//     table 2]: detunePolynomial(), computed with his twelve coefficients;
//   - MIX lowers the centre sawtooth in a straight line and raises the six
//     others on a parabola [Szabo p.15]: mixCentre(), mixSide();
//   - the sawtooths are plain ramps, not band-limited: "this will result in
//     aliasing ... the noise adds an extra layer of depth to the sound" [Szabo
//     p.17]. They are computed here as ramps on the 44.1 kHz grid of the
//     converter [Service], so the folded harmonics land where they do on the
//     machine. That the processors compute them at that rate, and not at their
//     88.2 kHz SYNC with a filter in between, is not documented (est.): the
//     level of the noise between the harmonics in [Szabo fig. 14, 15], 35 to
//     45 dB under them at 523 Hz, is what ramps at 44.1 kHz give;
//   - behind them, a high-pass filter that follows the pitch removes the
//     folded harmonics under the fundamental [Szabo p.17-19]. He gives neither
//     its order nor its cutoff. [Shore p.30] uses "a fourth order (24/dB per
//     octave) high pass filter" at the frequency of the note. tools/hpf_fit.py
//     plays a sawtooth through Butterworth filters of order 1 to 4 and
//     compares with the wave of [Szabo fig. 17 a] and with the seven
//     fundamentals of [Szabo fig. 16]: the fourth order at 0.9 times the
//     fundamental is the closest to both (est. for the 0.9 and for the
//     Butterworth alignment);
//   - "The phases of the oscillators are strictly random ... Each note trigger
//     produces a random value for the phase input of the oscillator" [Szabo
//     abstract, p.20-22]: start().
//
// [Shore table 4] gives other ratios for the third and the fifth sawtooth
// (-0.0302 and +0.0295, where Szabo has -0.0195 and +0.0199), in a table whose
// other lines repeat Szabo's digits. Szabo's are used.
#pragma once
#include "Common.hpp"

namespace jp8000 {

static constexpr int kSaws = 7;
static constexpr int kSawCentre = 3;

// "1 +- offset" of [Szabo table 1], DETUNE at 127, measured at C5.
static constexpr double kSawOffset[kSaws] = {
	-0.11002313, -0.06288439, -0.01952356, 0.0, 0.01991221, 0.06216538, 0.10745242,
};

/** The detune curve of [Szabo p.12]: x is DETUNE as 0..1, the result scales
the offsets. In double precision: the terms are a hundred thousand times
larger than their sum. */
inline double detunePolynomial(double x) {
	static const double c[12] = {
		10028.7312891634, -50818.8652045924, 111363.4808729368, -138150.6761080548,
		106649.6679158292, -53046.9642751875, 17019.9518580080, -3425.0836591318,
		404.2703938388, -24.1878824391, 0.6717417634, 0.0030115596,
	};
	double y = c[0];
	for (int i = 1; i < 12; i++)
		y = y * x + c[i];
	return y;
}

/** DETUNE 0..127 as the scale of the offsets. The polynomial does not pass
through zero (0.003 at 0) though "When the detune control is set to 0, the six
oscillators will have the same frequency as the center oscillator" [Szabo
p.8] and his table 2 has 0 there: under the first step of the slider the
curve is drawn straight down to zero. */
inline double detuneAmount(float value) {
	double v = value < 0.f ? 0.0 : (value > 127.f ? 127.0 : (double) value);
	if (v < 1.0)
		return v * detunePolynomial(1.0 / 127.0);
	return std::max(0.0, detunePolynomial(v / 127.0));
}

/** MIX 0..127: the gain of the centre sawtooth and of each of the six others
[Szabo p.15]: "y = -0.55366*x + 0.99785" and
"y = -0.73764*x^2 + 1.2841*x + 0.044372". */
inline float mixCentre(float value) {
	return -0.55366f * unit(value) + 0.99785f;
}
inline float mixSide(float value) {
	float x = unit(value);
	return -0.73764f * x * x + 1.2841f * x + 0.044372f;
}

// The high-pass filter: fourth-order Butterworth, as two two-pole sections of
// Q 0.5412 and 1.3066, at this many times the pitch of the note.
static constexpr float kSuperSawHighPass = 0.9f;
static constexpr float kButterworthK[2] = {1.8477591f, 0.7653669f};  // 1 / Q

// The level of the Super Saw against the other waveforms is not documented.
// The filter leaves the sawtooth lying on the zero line with its whole step
// standing out of it (see [Szabo fig. 17]): it peaks nearly twice as high as
// the plain ramp it was. Half, so that the centre sawtooth alone peaks where a
// plain sawtooth does (est.).
static constexpr float kSuperSawLevel = 0.5f;

// Where the seven sawtooths start when PHASE RESET (added for Rack) is on.
// Seven sawtooths starting together are one spike, and spread evenly round the
// cycle they cancel their own fundamental when DETUNE is low: they start a
// fourteenth of a cycle apart, over less than half a cycle, the centre one
// first and the others alternately below and above it.
static constexpr double kSawStart[kSaws] = {
	5.0 / 14.0, 3.0 / 14.0, 1.0 / 14.0, 0.0, 2.0 / 14.0, 4.0 / 14.0, 6.0 / 14.0,
};

/** What the seven sawtooths need for a block: set at the control rate. */
struct SuperSawControl {
	double inc[kSaws] = {};  // cycles per sample at kOscRate
	float centre = 1.f, side = 0.f;
	float g = 0.1f;          // tan(pi fc / fs) of the high-pass filter

	/** `hz` is the pitch of the note with everything that bends it. */
	void set(double hz, float detune, float mix) {
		double amount = detuneAmount(detune);
		for (int i = 0; i < kSaws; i++) {
			double f = hz * (1.0 + kSawOffset[i] * amount) / kOscRate;
			inc[i] = f < 0.0 ? 0.0 : (f > 0.5 ? 0.5 : f);
		}
		centre = mixCentre(mix);
		side = mixSide(mix);
		double fc = kSuperSawHighPass * hz / kOscRate;
		g = (float) std::tan(3.14159265358979323846 * std::min(std::max(fc, 1e-5), 0.45));
	}
};

struct SuperSaw {
	double phase[kSaws] = {};
	float ic1[2] = {}, ic2[2] = {};  // the two sections of the high-pass filter

	void clearFilter() {
		ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.f;
	}

	/** A note begins: a new random phase for each sawtooth [Szabo p.21]. */
	void start(Noise& random) {
		for (int i = 0; i < kSaws; i++)
			phase[i] = random.unit();
	}

	/** A note begins with PHASE RESET on: always the same phases. */
	void startFixed() {
		for (int i = 0; i < kSaws; i++)
			phase[i] = kSawStart[i];
	}

	/** One sample at kOscRate. */
	float process(const SuperSawControl& c) {
		float sum = 0.f;
		for (int i = 0; i < kSaws; i++) {
			double p = phase[i] + c.inc[i];
			if (p >= 1.0)
				p -= 1.0;
			phase[i] = p;
			// The ramp as it is: no correction of its step.
			sum += (i == kSawCentre ? c.centre : c.side) * (float) (2.0 * p - 1.0);
		}
		// Two state-variable sections [Zavalishin], high-pass outputs.
		float x = kSuperSawLevel * sum;
		for (int s = 0; s < 2; s++) {
			float k = kButterworthK[s];
			float a1 = 1.f / (1.f + c.g * (c.g + k));
			float a2 = c.g * a1;
			float v3 = x - ic2[s];
			float v1 = a1 * ic1[s] + a2 * v3;
			float v2 = ic2[s] + a2 * ic1[s] + c.g * a2 * v3;
			ic1[s] = 2.f * v1 - ic1[s];
			ic2[s] = 2.f * v2 - ic2[s];
			x = x - k * v1 - v2;
		}
		return x;
	}
};

}  // namespace jp8000
