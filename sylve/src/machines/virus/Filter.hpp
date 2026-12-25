// Virus B: the two filters and the saturation stage between them. Free of
// <rack.hpp>.
//
// What is documented [Manual p.23-33, p.114-120, p.237-239]:
//   - two filters of "identical technical design", each low pass, high pass,
//     band pass or band stop, with two poles (12 dB per octave);
//   - in the SER 6 routing Filter 1 has four poles (24 dB per octave);
//   - the band stop gets narrower as the resonance rises;
//   - the filters do not self-oscillate [Scarr p.36];
//   - the saturation stage always follows Filter 1, whatever the routing, with
//     the curves listed below.
// What is not: the structure of the digital filters, the law of the
// resonance, the shape of any curve. Each filter is taken as a state-variable
// filter with its integrators solved without a one-sample delay [Zavalishin],
// which gives the four responses from one structure; the four-pole filter is
// two of them in a row (est.).
#pragma once
#include "Common.hpp"
#include "../../core/Halfband.hpp"

namespace virusb {

enum FilterMode { MODE_LP, MODE_HP, MODE_BP, MODE_BS };
enum Routing { ROUTE_SER4, ROUTE_SER6, ROUTE_PAR4, ROUTE_SPLIT };

/** tan(pi f / fs) for a cutoff frequency, kept under the Nyquist frequency
and under the 21 kHz the CUTOFF knob ends at. */
inline float filterG(float hz, float sampleTime) {
	float f = clampf(hz, 8.f, 21100.f) * sampleTime;
	return std::tan(kPi * std::min(f, 0.49f));
}

/** Two poles: a state-variable filter. `k` is 1 / Q. The band pass is taken
at the integrator, so that the resonance "increases the volume of the
frequencies located near the cutoff" in every mode [Manual p.24] (est. for
the level of its skirts). */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;

	void reset() {
		ic1 = ic2 = 0.f;
	}

	float process(float x, float g, float k, int mode) {
		float a1 = 1.f / (1.f + g * (g + k));
		float a2 = g * a1;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + g * a2 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		switch (mode) {
			case MODE_LP: return v2;
			case MODE_HP: return x - k * v1 - v2;
			case MODE_BP: return v1;
			default: return x - k * v1;  // band stop: low pass plus high pass
		}
	}
};

/** One filter of the Virus: two poles, or four in SER 6. With four poles the
two sections share the cutoff and each takes the square root of the Q, so that
the peak at the cutoff is as high as with two poles (est.).
[Manual p.237] says of the two ways to 24 dB that two filters in a row (SER 4)
give "a higher Q factor with a lower resonance peak" than Filter 1 alone in
SER 6. With this model the first half holds (the peak of SER 4 is narrower)
and the second does not (its peak is higher, Q squared against Q): the law
that would give both is not known. */
struct Filter {
	Svf a, b;

	void reset() {
		a.reset();
		b.reset();
	}

	float process(float x, float g, float k, int mode, bool fourPoles) {
		if (!fourPoles)
			return a.process(x, g, k, mode);
		float k4 = std::sqrt(k);
		return b.process(a.process(x, g, k4, mode), g, k4, mode);
	}
};

// ---------------------------------------------------------------------------
// Saturation
// ---------------------------------------------------------------------------

// The curves, in the order of the menu [Manual p.118-120].
enum SatCurve {
	SAT_OFF,
	SAT_LIGHT,
	SAT_SOFT,
	SAT_MIDDLE,
	SAT_HARD,
	SAT_DIGITAL,
	SAT_SHAPER,
	SAT_RECTIFIER,
	SAT_BITREDUCER,
	SAT_RATEREDUCER,
	SAT_RATE_FLW,
	SAT_LOWPASS,
	SAT_LOW_FLW,
	SAT_HIGHPASS,
	SAT_HIGH_FLW,
	SAT_COUNT
};

// "LIGHT, SOFT, MIDDLE, HARD: different analog distortion curves with
// different characteristics and intensities"; "DIGITAL: digital distortion
// with hard clipping" [Manual p.118]. The curves themselves are not
// documented. Here each one is linear for small signals and bends towards a
// ceiling, lower and with a sharper knee from LIGHT to HARD (est.). In units
// of one oscillator at full level:
static constexpr float kLightCeiling = 2.5f, kSoftCeiling = 2.f, kMiddleCeiling = 1.5f, kHardCeiling = 1.f;
// The digital clipping is the end of the number range, well above one
// oscillator: with OSC VOL at its centre it is out of reach, and with the 24
// dB of the right half a quarter of an oscillator reaches it ("how little
// signal you actually need to get clipping from Digital saturation" [Scarr
// p.58]) (est. for the 4).
static constexpr float kDigitalCeiling = 4.f;

/** What the saturation stage does this block: set from the curve, the right
half of OSC VOL and the pitch. */
struct SatControl {
	int curve = SAT_OFF;
	float pre = 1.f, post = 1.f;  // gain before and after a distortion curve
	float amount = 0.f;           // the right half of OSC VOL, 0..1
	float coef = 1.f;             // of the one-pole filters
	float rate = 1.f;             // of the rate reducer, cycles per sample
	// (2026-11-05, PushRack "Analog character") The SOFT curve at twice the
	// rate (the half-band of core/Halfband.hpp up and down around it: what it
	// makes above the band no longer folds back), with a slight asymmetry
	// (even harmonics) whose DC is taken out of what the curve adds. Off (the
	// replica, and the switch off): the curve as it was, to the sample.
	bool analog = false;
	float asymTanh = 0.f, asymSlope = 1.f, asym = 0.f;
	float dcCoef = 0.f;           // the one-pole that takes the DC out, 5 Hz at twice the rate

	/** `on`: twice the rate; `bias`: the asymmetry (tanh(u + bias)). */
	void setAnalog(bool on, float bias) {
		analog = on;
		if (bias != asym) {
			asym = bias;
			asymTanh = std::tanh(bias);
			asymSlope = 1.f / (1.f - asymTanh * asymTanh);
		}
	}

	/** `intensity` is the right half of OSC VOL, 0 at the centre and 1 at the
	far right; `noteHz` is the pitch being played, for the curves that follow
	the keyboard. */
	void set(int newCurve, float intensity, float noteHz, float sampleTime) {
		curve = newCurve < 0 ? 0 : (newCurve >= SAT_COUNT ? SAT_COUNT - 1 : newCurve);
		amount = clampf(intensity, 0.f, 1.f);
		pre = post = 1.f;
		dcCoef = 1.f - std::exp(-kPi * 5.f * sampleTime);
		float hz = 0.f;
		switch (curve) {
			case SAT_LIGHT:
			case SAT_SOFT:
			case SAT_MIDDLE:
			case SAT_HARD:
			case SAT_SHAPER:
				// "this intensity range is equivalent to a gain boost of 12
				// decibels ... compensated post-SATURATION stage" [Manual
				// p.113, p.118]. The Shaper is not named there: the same 12 dB,
				// and no compensation, since a sine never leaves its range
				// (est.).
				pre = std::pow(10.f, kSatBoostDb * amount / 20.f);
				post = curve == SAT_SHAPER ? 1.f : 1.f / pre;
				break;
			case SAT_DIGITAL:
				// "in the case of the Digital curve as much as 24 decibels".
				pre = std::pow(10.f, kSatBoostDigitalDb * amount / 20.f);
				post = 1.f / pre;
				break;
			case SAT_RATEREDUCER:
				// From the sample rate of the machine [TUS] down to 1/256 of
				// it, 183 Hz (est. for the law and the end).
				hz = kHardwareRate / (1.f + 255.f * amount * amount);
				break;
			case SAT_RATE_FLW:
				// "the sampling rate follows the played pitch": from 128 times
				// the note down to the note itself (est.).
				hz = noteHz * std::exp2(7.f * (1.f - amount));
				break;
			case SAT_LOWPASS:
				// "1-pole low-pass filter for moderate processing of high
				// frequencies", its cutoff on OSC VOL: 20 kHz down to 80 Hz
				// (est.).
				hz = 20000.f * std::exp2(-8.f * amount);
				break;
			case SAT_LOW_FLW:
				// From 64 times the note down to the note (est.).
				hz = noteHz * std::exp2(6.f * (1.f - amount));
				break;
			case SAT_HIGHPASS:
				// 20 Hz up to 5 kHz (est.).
				hz = 20.f * std::exp2(8.f * amount);
				break;
			case SAT_HIGH_FLW:
				// From a quarter of the note up to 16 times the note (est.).
				hz = noteHz * std::exp2(6.f * amount - 2.f);
				break;
			default:
				break;
		}
		if (curve == SAT_RATEREDUCER || curve == SAT_RATE_FLW)
			rate = clampf(hz * sampleTime, 1e-5f, 1.f);
		else if (hz > 0.f) {
			// One pole, its integrator solved without a delay [Zavalishin]: the
			// high pass is then exactly what the low pass leaves.
			float g = std::tan(kPi * std::min(hz * sampleTime, 0.49f));
			coef = g / (1.f + g);
		}
	}
};

/** The saturation stage of one voice (two of them in the SPLIT routing would
be one too many: only Filter 1 has one). */
struct Saturation {
	float held = 0.f, clock = 1.f;  // rate reducer
	float low = 0.f;                // one-pole filters
	// SOFT at twice the rate (SatControl::analog).
	halfband::Up2<> softUp;
	halfband::Down2<> softDown;
	float softDc = 0.f;

	void reset() {
		held = low = 0.f;
		clock = 1.f;
		softUp.reset();
		softDown.reset();
		softDc = 0.f;
	}

	/** tanh(u + b) - tanh(b) over its slope at 0 (a small signal keeps its
	level), the DC of the asymmetry taken out of what the curve adds. */
	float softCurve(float u, const SatControl& c) {
		// tanh by its Pade approximant (cheap: it runs twice a sample), flat
		// beyond 4.97.
		float v = u + c.asym, t;
		if (v > 4.97f)
			t = 1.f;
		else if (v < -4.97f)
			t = -1.f;
		else {
			float v2 = v * v;
			t = v * (135135.f + v2 * (17325.f + v2 * (378.f + v2))) / (135135.f + v2 * (62370.f + v2 * (3150.f + v2 * 28.f)));
		}
		float r = (t - c.asymTanh) * c.asymSlope - u;
		softDc += c.dcCoef * (r - softDc);
		return u + r - softDc;
	}
	float soft2x(float u, const SatControl& c) {
		float a, b;
		softUp.process(u, a, b);
		return softDown.process(softCurve(a, c), softCurve(b, c));
	}

	float process(float x, const SatControl& c) {
		switch (c.curve) {
			case SAT_OFF:
				return x;
			case SAT_LIGHT: {
				// A cubic that reaches its ceiling at 1.5 times it.
				float u = clampf(c.pre * x / kLightCeiling, -1.5f, 1.5f);
				return c.post * kLightCeiling * (u - u * u * u * (4.f / 27.f));
			}
			case SAT_SOFT:
				if (c.analog)
					return c.post * kSoftCeiling * soft2x(c.pre * x / kSoftCeiling, c);
				return c.post * kSoftCeiling * std::tanh(c.pre * x / kSoftCeiling);
			case SAT_MIDDLE: {
				float u = c.pre * x / kMiddleCeiling;
				return c.post * kMiddleCeiling * u / std::sqrt(1.f + u * u);
			}
			case SAT_HARD: {
				float u = c.pre * x / kHardCeiling;
				float u2 = u * u;
				return c.post * kHardCeiling * u / std::sqrt(std::sqrt(1.f + u2 * u2));
			}
			case SAT_DIGITAL:
				return c.post * clampf(c.pre * x, -kDigitalCeiling, kDigitalCeiling);
			case SAT_SHAPER:
				// "Sine characteristic curve with several wave cycles": a
				// quarter of a cycle for one oscillator with OSC VOL at the
				// centre, a whole one at the far right (est.).
				return std::sin(0.5f * kPi * c.pre * x);
			case SAT_RECTIFIER:
				// "Continuous rectification of the signal; this type of
				// distortion is independent of the given level": OSC VOL goes
				// from the signal as it is to the signal "completely rectified"
				// at +63 [Scarr p.27] (est. for the straight crossfade).
				return x + c.amount * (std::fabs(x) - x);
			case SAT_BITREDUCER: {
				// "Continuous reduction of the digital signal's bit depth":
				// from 16 bits down to one, the steps counted from the level
				// of one oscillator (est.).
				float levels = std::exp2(15.f * (1.f - c.amount));
				return std::round(x * levels) / levels;
			}
			case SAT_RATEREDUCER:
			case SAT_RATE_FLW:
				// "Continuous reduction of the digital sampling rate;
				// generates digital aliasing": a sample and hold.
				clock += c.rate;
				if (clock >= 1.f) {
					clock -= std::floor(clock);
					held = x;
				}
				return held;
			default: {
				// The two low passes and the two high passes.
				float v = c.coef * (x - low);
				float lp = low + v;
				low = lp + v;
				bool high = c.curve == SAT_HIGHPASS || c.curve == SAT_HIGH_FLW;
				return high ? x - lp : lp;
			}
		}
	}
};

}  // namespace virusb
