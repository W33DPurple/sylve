// The Boss DM-2 Delay, from its service notes (ref/DM-2_SERVICE_NOTES.pdf,
// first edition, June 25, 1981, page 2: schematic of the ET5214-510 board with
// the MN3005 and the MN3101, adjustment procedure, specifications), noted [SN].
// Voltages below are those of the pedal; kVolt maps Rack onto them.
//
// Signal path [SN p.2]:
//   - Q1, emitter follower, then half of IC1 as the pre-emphasis: R7 47k in
//     parallel with C3 6.8 nF + R6 10k at the input, R8 47k in the feedback.
//     Gain 1 at the bottom, rising from 1 / (2 pi C3 (R7 + R6)) = 410 Hz to
//     1 / (2 pi C3 R6) = 2340 Hz, where it is (R7 + R6) / R6 = 5.7 (15 dB);
//   - the direct sound goes from there through R32 47k to the output mixer
//     (the other half of IC1), whose feedback is R35 47k in parallel with
//     C29 6.8 nF + R36 10k: the exact opposite, 410 and 2340 Hz again. The
//     direct sound therefore comes out flat and at unity gain, whether the
//     effect is on or not;
//   - half of IC2 (NE570) as a compressor, its rectifier on C10 0.22 uF
//     (2.2 ms). The feedback of the echo enters it at its summing point
//     through R13 22k, against the 20k inside the chip for the input: 0.909;
//   - Q2, a third-order Sallen-Key low-pass (R14 = R15 = R16 = 10k, C11
//     6.8 nF, C13 82 nF, C14 330 pF), the MN3005 (IC3, 4096 buckets), then Q3
//     (R21 = R22 = R23 = 10k, C17 2.2 nF, C19 33 nF, C18 1 nF) and Q4 (R24 =
//     R26 = 10k, C20 39 nF, C21 330 pF): eight poles around 2.5 kHz, which is
//     why the pedal is dark;
//   - the other half of IC2 as an expander (C12 0.22 uF), and Q5, the FET
//     that the foot switch opens and closes (Q6, Q7 are its flip-flop);
//   - from Q5: VR4 INTENSITY (50k linear) back to the compressor, and VR5
//     ECHO (50k linear) to the mixer through R37 47k.
//
// The filters. With emitter followers of gain exactly 1 the values above give
// sections that peak by 12 dB together; a real follower has a gain a little
// under 1, which matters here because the capacitor to the emitter is up to
// 250 times the one to ground. With K = 0.98 (est.: 26 mV over about 0.4 mA is
// 65 ohms against 5 to 10k of load, plus the 30k of the filter seen through
// the gain of the transistor), solving the three node equations gives:
//     Q2: a real pole at 3459 Hz and a pair at 2517 Hz, Q 0.98;
//     Q3: a pair at 1961 Hz, Q 1.50, and a real pole at 14.4 kHz;
//     Q4: a pair at 4436 Hz, Q 2.49;
// about +5 dB at 1.8 kHz, -6 dB at 3 kHz and -40 dB at 6 kHz
// (tools/filters.py prints them).
//
// The clock [SN p.2]: the MN3101 (IC4) oscillates with C39 100 pF and a
// resistance made of R48 18k + VR6 (REPEAT RATE, 1M linear) in parallel with
// R47 100k + VR3 (1M trimmer). The delay is 4096 / (2 f). The notes give both
// ends: "Set VR3 for T = 146 us (6.8 kHz)" with REPEAT RATE fully
// anticlockwise, which is 4096 * 146 us / 2 = 299 ms, and the specification
// "20 ms - 300 ms". The period follows the resistance; for a ratio of 15
// between the two ends, R47 + VR3 has to be 343k, and the constant is fitted
// on the ends (T = 5.7 R C39). Clockwise is faster repeats: a shorter delay.
//
// Levels: the bias of the MN3005 is set with "0 dBm, 200 Hz" at the input
// [SN p.2], so 0 dBm (1.095 V peak) is the nominal level; it is given to 5 V
// in Rack. 0 dBm is also where the NE570 has a gain of one.
#pragma once
#include "Common.hpp"

namespace dm2 {

using namespace cfx;

static constexpr float kVolt = 1.095f / 5.f;        // pedal volts per Rack volt
static constexpr int kStages = 4096;                // MN3005
static constexpr float kMinDelay = 0.020f;          // [SN p.1] specifications
static constexpr float kMaxDelay = 0.300f;          // [SN p.1]; 299 ms for T = 146 us [SN p.2]
static constexpr float kEmphasisLowHz = 410.6f;     // C3 (R7 + R6)
static constexpr float kEmphasisHighHz = 2340.5f;   // C3 R6
static constexpr float kRectifierCap = 0.22e-6f;    // C10, C12
static constexpr float kFeedbackGain = 20.f / 22.f; // 20k of the NE570 / R13
// Three followers of gain 0.98 between the compressor and the expander.
static constexpr float kLineGain = 0.98f * 0.98f * 0.98f;
// The MN3005 has an insertion loss of 0 dB (typical, data sheet); the notes
// say the ones fitted are "selected for specified gain".
static constexpr float kBbdGain = 1.f;
// Where the line flattens the signal. The data sheet gives 2.5 % of
// distortion at 1.8 V RMS under 15 V; the pedal runs it under 8 V and the
// notes set its bias for the least distortion at 0 dBm. 1.6 V (est.).
static constexpr float kBbdLimit = 1.6f;
// The supply inside is 8 V ("Power supply 8V", [SN p.2] adjustment) and the
// uPC4558 and the NE570 stop about 1.5 V short of each side: 2.5 V of swing
// around the 4 V bias. This is what bounds the echo when it feeds itself:
// about 11 V in Rack before the mixer takes the emphasis back off.
static constexpr float kRail = 2.5f;
// Noise of the MN3005: of the order of 0.2 mV RMS (est.), as a uniform noise
// put into each bucket.
static constexpr float kBbdNoise = 0.00035f;

/** REPEAT RATE, 0 (anticlockwise, slowest repeats) to 1: the delay in
seconds. R48 + VR6 in parallel with R47 + VR3 = 343k. */
inline float delayOfKnob(float knob) {
	float series = 18e3f + 1e6f * (1.f - clampf(knob, 0.f, 1.f));
	float r = series * 342.9e3f / (series + 342.9e3f);
	// 17.10k is the resistance at the fast end, where the delay is 20 ms.
	return kMinDelay * r / 17.10e3f;
}

/** The position of REPEAT RATE that gives a delay (the inverse of the
above). */
inline float knobOfDelay(float seconds) {
	float r = clampf(seconds, kMinDelay, kMaxDelay) / kMinDelay * 17.10e3f;
	float series = r * 342.9e3f / (342.9e3f - r);
	return clampf(1.f - (series - 18e3f) / 1e6f, 0.f, 1.f);
}

/** A 50k linear pot whose wiper feeds `load` ohms into a summing point: what
comes through, for a position 0 to 1, relative to a `load` fed directly. */
inline float loadedPot(float position, float load) {
	float p = clampf(position, 0.f, 1.f);
	return p * load / (load + p * (1.f - p) * 50e3f);
}

struct Params {
	float rate = 0.5f;        // REPEAT RATE, 0..1
	float echo = 0.5f;        // ECHO, 0..1
	float intensity = 0.3f;   // INTENSITY, 0..1
	bool effect = true;       // the foot switch
};

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;      // the second channel is used (added for Rack)
	float rateCv = 0.f;       // adds to REPEAT RATE, 10 V for the whole travel
	float clock = 0.f;
	bool clockOn = false;
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
	bool check = false;       // the CHECK lamp
};

/** One pedal's worth of signal path. */
struct Path {
	Shelf pre, de;
	Ne570 compressor, expander;
	OnePole inReal, outReal;
	Biquad inPair, outPair1, outPair2;
	BbdLine<kStages> line;
	float echo = 0.f;         // what Q5 lets through, one sample ago

	void setSampleRate(float sr) {
		pre.set(kEmphasisLowHz, kEmphasisHighHz, sr);
		de.set(kEmphasisHighHz, kEmphasisLowHz, sr);
		compressor.set(kRectifierCap, sr);
		expander.set(kRectifierCap, sr);
		inReal.set(3459.f, sr);
		inPair.setLowpass(2517.f, 0.978f, sr);
		outPair1.setLowpass(1961.f, 1.498f, sr);
		outReal.set(14443.f, sr);
		outPair2.setLowpass(4436.f, 2.491f, sr);
		line.noiseAmount = kBbdNoise;
	}

	void reset(uint32_t seed) {
		pre.reset();
		de.reset();
		compressor.reset();
		expander.reset();
		inReal.reset();
		outReal.reset();
		inPair.reset();
		outPair1.reset();
		outPair2.reset();
		line.reset(seed);
		echo = 0.f;
	}

	/** `x` in pedal volts; `gate` is how far Q5 is closed, 0 to 1. */
	float process(float x, float clockRate, float gate, float feedback, float echoLevel) {
		float sum = pre.process(x) + kFeedbackGain * feedback * echo;
		float c = clampf(compressor.compress(sum), -kRail, kRail);
		float in = inPair.process(inReal.lowpass(bbdSaturate(c, kBbdLimit)));
		float out = kBbdGain * line.process(in, clockRate);
		out = kLineGain * outPair2.process(outReal.lowpass(outPair1.process(out)));
		float e = kRail * std::tanh(expander.expand(out) * (1.f / kRail));
		echo = gate * e;
		// The mixer takes the pre-emphasised direct sound and the echo, and
		// removes the emphasis from both: the direct sound is x again.
		return x + de.process(echoLevel * echo);
	}
};

struct Engine {
	float sampleRate = 48000.f;
	Path path[2];
	float delay = kMinDelay;      // seconds, slewed
	float gate = 1.f;             // Q5
	float delayCoef = 1.f, gateCoef = 1.f;
	// Clock input
	bool clockHigh = false;
	float sinceEdge = 0.f;
	float period = 0.f;           // seconds between the last two edges, 0 = none

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		for (Path& p : path)
			p.setSampleRate(sampleRate);
		// A pot is turned by a hand: a few milliseconds. This also keeps the
		// clock from jumping when CLOCK changes its mind.
		delayCoef = lagCoef(0.02f, 1.f / sampleRate);
		// R29 1M and C24 47 nF on the gate of Q5: 47 ms, of which the FET
		// uses the part around its threshold. 10 ms (est.).
		gateCoef = lagCoef(0.01f, 1.f / sampleRate);
		reset();
	}

	void reset() {
		path[0].reset(0x2545F491u);
		path[1].reset(0x9E3779B9u);
		delay = delayOfKnob(0.5f);
		gate = 1.f;
		clockHigh = false;
		sinceEdge = 0.f;
		period = 0.f;
	}

	/** The delay asked for, in seconds: REPEAT RATE and its CV, or the period
	of CLOCK brought into the range of the pedal by octaves. */
	float targetDelay(const Params& p, const Inputs& in) const {
		if (in.clockOn && period > 0.f) {
			float d = period;
			while (d > kMaxDelay)
				d *= 0.5f;
			while (d < kMinDelay)
				d *= 2.f;
			return d;
		}
		return delayOfKnob(p.rate + 0.1f * sanitize(in.rateCv, 20.f));
	}

	float delaySeconds() const {
		return delay;
	}
	float clockHz() const {
		return 0.5f * kStages / delay;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// CLOCK: a rising edge through 1 V, armed again under 0.5 V.
		if (in.clockOn) {
			float v = sanitize(in.clock, 20.f);
			sinceEdge += 1.f / sampleRate;
			if (!clockHigh && v > 1.f) {
				clockHigh = true;
				if (sinceEdge < 10.f && sinceEdge > 0.0005f)
					period = sinceEdge;
				sinceEdge = 0.f;
			}
			else if (clockHigh && v < 0.5f) {
				clockHigh = false;
			}
			if (sinceEdge > 20.f)
				sinceEdge = 20.f;
		}
		else {
			period = 0.f;
			sinceEdge = 20.f;
			clockHigh = false;
		}

		delay += (targetDelay(p, in) - delay) * delayCoef;
		gate += ((p.effect ? 1.f : 0.f) - gate) * gateCoef;
		float clockRate = clockHz() / sampleRate;
		// VR4 is loaded by R13 22k, VR5 by R37 47k: both bend a little.
		float feedback = loadedPot(p.intensity, 22e3f);
		float echoLevel = loadedPot(p.echo, 47e3f);

		float x0 = sanitize(in.audio[0]) * kVolt;
		out.audio[0] = path[0].process(x0, clockRate, gate, feedback, echoLevel) * (1.f / kVolt);
		if (in.second) {
			float x1 = sanitize(in.audio[1]) * kVolt;
			out.audio[1] = path[1].process(x1, clockRate, gate, feedback, echoLevel) * (1.f / kVolt);
		}
		else {
			out.audio[1] = out.audio[0];
		}
		out.check = p.effect;
	}
};

}  // namespace dm2
