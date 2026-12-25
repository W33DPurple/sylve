// The MXR Phase 90, from ElectroSmash's "MXR Phase 90 Analysis"
// (electrosmash.com/mxr-phase90, kept in ref/es_phase90.txt with its
// schematics ref/es_*.png), noted [ES]; part numbers are those of its
// schematic. Voltages are those of the pedal; kVolt maps Rack onto them.
//
// Signal path [ES schematic]:
//   - input: R3 10k, C5 10 nF, R14 470k to Vref, a follower. C5 and R14 make
//     a high-pass at 1 / (2 pi 10 nF 470k) = 33.9 Hz [ES 4];
//   - four identical stages. Each is an op-amp with R = 10k from the input to
//     its inverting input and 10k in its feedback, and the input again
//     through C = 47 nF to its other input, which goes to Vref through 24k
//     with a 2N5952 across it. With Vx the voltage on that input,
//     Vout = -Vin + 2 Vx [ES 5.1] and Vx is Vin high-passed by C and the
//     resistance Rp of 24k and the FET in parallel:
//         H(s) = (s Rp C - 1) / (s Rp C + 1),
//     an all-pass that turns by 90 degrees at 1 / (2 pi Rp C). Four stages
//     turn by 180 degrees at two frequencies, tan(22.5 deg) and tan(67.5 deg)
//     times that one: with the FETs off (24k) the notches are at 58.5 and
//     340.8 Hz [ES 5.3], and they go up as the FETs conduct;
//   - "block logo" pedals have R28 24k from the output of the fourth stage to
//     the inverting input of the second [ES 5.4, schematic "with R28"]; the
//     first "script logo" ones do not. The second stage then gives
//     Vout = -Vin - k V4 + (2 + k) Vx with k = R10 / R28 = 10 / 24;
//   - the mixer: Q1 (2N4125) with R16 150k from the buffer, R8 150k from the
//     fourth stage and R7 150k from its collector to its base: an inverting
//     amplifier of gain R7 / R8 = 1 for each, so the pedal is louder than
//     its input where the two agree. The transistor has little gain to
//     spare: about 59 uA in R4 56k, gm = 2.3 mA/V into 32k is 73, with a
//     noise gain of 4.7 (three 150k and its own 88k for a beta of 200, est.):
//     1 / (1 + 4.7 / 73) = 0.94;
//   - output: C2 47 nF into R2 150k, a high-pass at 22.6 Hz [ES 7].
//
// The FET as a resistance [ES 5.2]. In its ohmic region a JFET carries
//     Id = (2 Idss / Vp^2) ((Vgs - Vp) Vds - Vds^2 / 2),
// a conductance (Vgs - Vp - Vds / 2) / (Ron |Vp|) with Ron = |Vp| / (2 Idss),
// zero once the gate is at the pinch-off voltage Vp. The 2N5952 is given for
// Vp between -1.3 and -3.5 V and Idss between 2.4 and 8 mA [ES 5.2, data
// sheet]; the middle is taken, Vp = -2.4 V and Idss = 5 mA, Ron = 240 ohms
// (est.: the pedal is built with FETs matched by hand). The term in Vds is
// the signal itself moving the resistance: the Phase 90 has nothing to
// cancel it, which is its slight growl on loud notes.
//
// The LFO [ES 6]: one op-amp (U1b) as a Schmitt trigger, R19 150k from Vref
// and R21 470k from its output on its + input, and C10 15 uF charged from
// its output through the SPEED pot R36 (470k in [ES]'s parts list, wired as
// a variable resistance, reverse-log so that the speed spreads over the
// travel). With the output swinging between 1.5 and 7.5 V (est., a TL061 or
// a 741 on 9 V) the thresholds are
//     5.1 * 470 / 620 + Vout * 150 / 620 = 4.23 and 5.68 V,
// and the capacitor goes from one to the other along exponentials:
//     T = R C (ln((7.5 - 4.23) / (7.5 - 5.68)) + ln((5.68 - 1.5) / (4.23 - 1.5)))
//       = 1.012 R C,
// 0.14 Hz with the whole pot. At the other end the pot is a short and only
// its residual resistance and the output of the op-amp limit the current:
// 6.8k is taken (est.), 9.7 Hz. The shape, slightly bent, is the capacitor's.
// R22 3.9M, which also loads the capacitor, is neglected in the timing.
//
// The gates [ES 3, 5.2]: the trimmer's wiper through R20 1M and the capacitor
// through R22 3.9M, so the gates see 0.796 of the trimmer and 0.204 of the
// LFO: a sweep of 0.204 * 1.45 = 0.30 V. The trimmer is set at the factory by
// ear for the widest sweep; here the sweep starts 30 mV above pinch-off
// (est.), so the FETs go from 19k down to 1.8k, the first notch from about
// 130 to 850 Hz and the second from 765 Hz to 5 kHz.
#pragma once
#include "Common.hpp"

namespace p90 {

using namespace cfx;

// A guitar gives a tenth of a volt or so: 5 V in Rack are 0.1 V here (est.).
// More, and the signal on the FETs would move them further than it does
// under a guitar.
static constexpr float kVolt = 0.1f / 5.f;
static constexpr float kStageR = 24e3f;              // R6, R25, R26, R23
static constexpr float kStageC = 47e-9f;             // C1, C3, C6, C9
static constexpr float kFeedback = 10.f / 24.f;      // R10 / R28
static constexpr float kPinchOff = -2.4f;            // Vp (est., see above)
static constexpr float kRon = 240.f;                 // |Vp| / (2 Idss)
static constexpr float kMixGain = 0.94f;
// Level in Rack. The mixer adds the two paths at 0.94 each, so the pedal is
// up to 5.5 dB louder than its bypass (where the paths agree), and a guitar
// amplifier does not mind. A Rack effect has to return about what it was
// given: the output is brought down to 0.45, a little under the "mixed at
// 50 %" of [ES 7], so that two paths in phase give 0.85 of the input and the
// edges of a sawtooth, which four all-pass stages spread, stay under 8 V for
// 5 V (R28 adds its peak to that: up to 9.5 V). This is a trim after the
// circuit, not a part of it: everything inside works at its own level.
static constexpr float kOutputTrim = 0.45f;
static constexpr float kVref = 5.1f;                 // D2
static constexpr float kLfoCap = 15e-6f;             // C10
static constexpr float kPot = 470e3f;                // R36
static constexpr float kPotResidual = 6.8e3f;        // (est.)
static constexpr float kOutHigh = 7.5f, kOutLow = 1.5f;  // (est.)
static constexpr float kThresholdHigh = kVref * 470.f / 620.f + kOutHigh * 150.f / 620.f;
static constexpr float kThresholdLow = kVref * 470.f / 620.f + kOutLow * 150.f / 620.f;
static constexpr float kLfoShare = 1.f / 4.9f;       // R20 / (R20 + R22)
// The trimmer, set so that the bottom of the sweep is 30 mV above pinch-off:
// the gates are then at Vref + Vp + 0.03 + (Vc - low threshold) * share.
static constexpr float kGateMargin = 0.03f;

/** SPEED, 0 to 1: the resistance of the pot. A reverse-log pot has about a
tenth of its resistance left at the middle of its travel. */
inline float potOfSpeed(float speed) {
	float x = 1.f - clampf(speed, 0.f, 1.f);
	return kPotResidual + kPot * (std::pow(81.f, x) - 1.f) / 80.f;
}

/** Frequency of the LFO for a position of SPEED. */
inline float lfoHz(float speed) {
	float t = std::log((kOutHigh - kThresholdLow) / (kOutHigh - kThresholdHigh))
		+ std::log((kThresholdHigh - kOutLow) / (kThresholdLow - kOutLow));
	return 1.f / (t * potOfSpeed(speed) * kLfoCap);
}

/** Resistance of a stage (24k and the FET) for a gate voltage against Vref
and a signal `vds` on the FET. */
inline float stageResistance(float vgs, float vds) {
	float drive = std::max(vgs - kPinchOff - 0.5f * vds, 0.f);
	float g = 1.f / kStageR + drive / (kRon * -kPinchOff);
	return 1.f / g;
}

struct Params {
	float speed = 0.5f;
	bool effect = true;       // the foot switch
	bool block = false;       // block logo: R28 fitted
};

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;      // the second channel is used (added for Rack)
	float speedCv = 0.f;      // adds to SPEED, 10 V for the whole travel
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
	float lfo = 0.f;          // 0..1, for a lamp
};

/** The four stages and what is around them, for one channel. */
struct Path {
	OnePole inHp, outHp;
	float state[4] = {};      // of each high-pass
	float node[4] = {};       // Vx of each stage one sample ago

	void setSampleRate(float sr) {
		inHp.set(33.9f, sr);
		outHp.set(22.6f, sr);
	}
	void reset() {
		inHp.reset();
		outHp.reset();
		for (int i = 0; i < 4; i++)
			state[i] = node[i] = 0.f;
	}

	float process(float x, float vgs, bool block, float sampleRate) {
		float dry = inHp.highpass(x);
		// Each stage: Vx = a (in - s), out = -in + 2 Vx, with a = 1 / (1 + g)
		// and g = tan(pi f / sr) (a one-pole solved without delay).
		float a[4];
		for (int i = 0; i < 4; i++) {
			float r = stageResistance(vgs, node[i]);
			float w = std::min(0.5f / (r * kStageC * sampleRate), 1.4f);
			a[i] = 1.f / (1.f + std::tan(w));
		}
		float in[4], out[4];
		in[0] = dry;
		out[0] = (2.f * a[0] - 1.f) * in[0] - 2.f * a[0] * state[0];
		in[1] = out[0];
		if (block) {
			// The second stage also receives the fourth through R28, and
			// the fourth depends on the second: solved together.
			float k = kFeedback;
			float A = ((2.f + k) * a[1] - 1.f) * in[1] - (2.f + k) * a[1] * state[1];
			float al2 = 2.f * a[2] - 1.f, al3 = 2.f * a[3] - 1.f;
			float be2 = -2.f * a[2] * state[2], be3 = -2.f * a[3] * state[3];
			float v4 = (al3 * (al2 * A + be2) + be3) / (1.f + al3 * al2 * k);
			out[1] = A - k * v4;
		}
		else {
			out[1] = (2.f * a[1] - 1.f) * in[1] - 2.f * a[1] * state[1];
		}
		for (int i = 2; i < 4; i++) {
			in[i] = out[i - 1];
			out[i] = (2.f * a[i] - 1.f) * in[i] - 2.f * a[i] * state[i];
		}
		for (int i = 0; i < 4; i++) {
			float vx = a[i] * (in[i] - state[i]);
			float lp = in[i] - vx;
			state[i] = 2.f * lp - state[i];
			node[i] = vx;
		}
		// The op-amps have about 3.4 V of swing around Vref.
		float wet = clampf(out[3], -3.4f, 3.4f);
		return outHp.highpass(-kMixGain * (dry + wet));
	}
};

struct Engine {
	float sampleRate = 48000.f;
	Path path[2];
	float cap = 0.5f * (kThresholdHigh + kThresholdLow);   // voltage on C10
	bool high = true;                                      // output of U1b

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		for (Path& p : path)
			p.setSampleRate(sampleRate);
		reset();
	}

	void reset() {
		for (Path& p : path)
			p.reset();
		cap = 0.5f * (kThresholdHigh + kThresholdLow);
		high = true;
	}

	/** Gate voltage against Vref right now. */
	float gateVoltage() const {
		return kPinchOff + kGateMargin + (cap - kThresholdLow) * kLfoShare;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// The LFO runs whether the effect is on or not, as in the pedal.
		float r = potOfSpeed(p.speed + 0.1f * sanitize(in.speedCv, 20.f));
		float target = high ? kOutHigh : kOutLow;
		cap += (target - cap) * std::min(1.f / (r * kLfoCap * sampleRate), 1.f);
		if (high && cap >= kThresholdHigh) {
			cap = kThresholdHigh;
			high = false;
		}
		else if (!high && cap <= kThresholdLow) {
			cap = kThresholdLow;
			high = true;
		}
		out.lfo = (cap - kThresholdLow) / (kThresholdHigh - kThresholdLow);

		float x0 = sanitize(in.audio[0]);
		float x1 = in.second ? sanitize(in.audio[1]) : x0;
		if (!p.effect) {
			// The foot switch sends the input jack to the output jack.
			out.audio[0] = x0;
			out.audio[1] = x1;
			// The stages keep running on the input, so that nothing jumps
			// when the effect comes back.
			path[0].process(x0 * kVolt, gateVoltage(), p.block, sampleRate);
			if (in.second)
				path[1].process(x1 * kVolt, gateVoltage(), p.block, sampleRate);
			return;
		}
		float vgs = gateVoltage();
		const float back = kOutputTrim / kVolt;
		out.audio[0] = path[0].process(x0 * kVolt, vgs, p.block, sampleRate) * back;
		out.audio[1] = in.second ? path[1].process(x1 * kVolt, vgs, p.block, sampleRate) * back : out.audio[0];
	}
};

}  // namespace p90
