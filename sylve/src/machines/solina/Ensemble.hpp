// The ensemble: three bucket-brigade delay lines side by side, each clocked by
// its own oscillator, the three clocks swept by two slow oscillators whose
// three outputs are a third of a turn apart [SD p.7: control circuit 012.0025
// and modulator circuits I, II, III 012.0034; SD p.6 for the signal flow].
// With MODULATION on, the output is the sum of the three lines and nothing
// else: there is no dry signal in it (switch S1/S2/S3 at the output amplifier
// takes either the sum of the lines, 10-4, or the dry signal, 9-5).
//
// --- The two oscillators --------------------------------------------------
// Each is a 741 as a relaxation oscillator, hysteresis 15k / (15k + 56k):
//     period = 2 R C ln((1 + b) / (1 - b)) = 0.858 R C,  b = 15 / 71
//   chorus:  R = 1M8 (43) + trimmer 1M (48), C = 680n (46):
//            0.95 Hz to 0.61 Hz, 0.745 Hz with the trimmer in the middle
//   tremolo: R = 2M2 (101) + trimmer 1M (71), C = 68n (100):
//            7.8 Hz to 5.4 Hz, 6.35 Hz with the trimmer in the middle
// (the trimmers are set at the factory for equal amplitudes on the three
// phases [JH]; their middle is taken here: est.)
// The square wave is filtered into a sine (third harmonic 2.5 % of the
// fundamental at C1), then a second stage, an inverting low-pass (chorus:
// 820k, 1M5 || 220n; tremolo: 470k, 820k || 47n), gives the second phase:
// gain 1.83, corner 0.48 Hz, so that at 0.745 Hz it has gain 1 and turns the
// phase by 123 degrees. The third phase is minus the sum of the two (33k, 33k,
// 33k). The tremolo enters the same chain through 15 uF and 22k on the
// non-inverting inputs, so the adder builds its third phase as well.
// Solving that network (tools/derive.py) gives, at the three outputs C1, C2,
// C3, for a 741 swinging +/-13.5 V (est.):
//     chorus   5.52 V at 0,  5.49 V at +123 deg,  5.26 V at -119 deg
//     tremolo  2.16 V at 0,  2.09 V at +133 deg,  1.69 V at -116 deg
// "Not a perfect level balance and equal phase distribution" [JH]: kept.
//
// --- A clock ---------------------------------------------------------------
// Two PNP transistors (BC260B) as an astable: emitters on a rail E (21 V
// through R8 100 ohm: 19.1 V with one 1k collector load always conducting),
// 560 pF (5, 18) from each collector to the base network of the other, 39k
// (6, 19) from there to ground. The modulation does not go to those resistors
// but to a second rail, S, through 220 uF and 680 ohm (25, 16): when a
// transistor closes, the capacitor throws the other base network far above
// the rails, and diodes 13 / 15 (through 1k5) clamp it one diode above S. It
// then falls toward ground through 39k until it is two diodes under E (diode
// 3 / 11 and the base). So
//     half period = 39k * 560p * ln((S + 0.6) / (E - 1.2))
// and, the TCA350 being a line of 185 stages, delay = 185 / (2 f):
//     delay = 185 * 21.84 us * ln((S + 0.6) / 17.91)
// S rests above 21 V because every clamp empties a capacitor into it and it
// only returns to the 21 V rail through R10 (10k): 26.74 V, which is a clock
// of 54 kHz and a delay of 1.71 ms. The oscillators reach it with 0.78 of
// their amplitude (220 ohm, 3k3, 680 ohm into the 4.8k of the rail), the
// chorus 10 degrees early. Diode 9 keeps S above E - 0.6 = 18.5 V: this is
// the diode that "is slightly bending the combined modulation waveform" [JH].
// Result: each delay swings between 0.7 and 2.5 ms.
// These are the values of an analysis with ideal diodes and transistors; no
// measurement of a real instrument was found to check them against (est. for
// the 0.6 V drops and for the 13.5 V of the oscillators).
//
// --- A line ------------------------------------------------------------------
//   - in front of the three lines, one filter (register circuit, TR2: 22k, 22k,
//     1n5, 220p): 12.6 kHz, Q 1.31, the "second order 12 kHz filter" of [JH];
//   - TCA350Y: 185 buckets. One sample is taken per clock period and comes out
//     92.5 periods later; 92 are kept here, 9 microseconds short;
//   - after each line, two stages: TR5 (22k, 22k, 8n2, 47p: 11.65 kHz, Q 6.6
//     on paper) and TR4 (22k, 22k, 2n7, 560p: 5.88 kHz, Q 1.10). The first one
//     is a narrow peak right above the corner of the second: the pair is flat
//     to 5 kHz and falls steeply after 12 kHz. Its Q is taken as 4 (est.: an
//     emitter follower with a gain of 0.99 and the capacitance of its base
//     bring 6.6 down to between 3.5 and 5);
//   - the three lines are added through 15k each (R38).
// The hiss: no data sheet of the TCA350 was found. The noise put into each
// bucket leaves the output about 45 dB under one note, 52 dB under a chord
// of five (est.). It is there as long as
// MODULATION is on, keys or no keys, as on the instrument, where the lines
// come after the amplifier that the keys control.
#pragma once
#include "Common.hpp"

namespace solina {

static constexpr float kChorusHz = 0.745f;
static constexpr float kTremoloHz = 6.348f;
// Volts on rail S of each clock: chorus amplitude and phase, tremolo amplitude
// and phase (radians).
static constexpr float kSwing[3][4] = {
	{4.302f, 0.000f, 1.709f, 0.000f},
	{4.276f, 2.145f, 1.647f, 2.322f},
	{4.099f, -2.075f, 1.337f, -2.023f},
};
static constexpr float kRailRest = 26.74f;
static constexpr float kRailFloor = 18.51f;      // diode 9
static constexpr float kThreshold = 17.91f;      // E - 2 diodes
static constexpr float kDiode = 0.6f;
static constexpr float kClockRC = 39e3f * 560e-12f;
static constexpr int kBbdStages = 185;
static constexpr float kPreHz = 12593.f, kPreQ = 1.31f;
static constexpr float kPostHz[2] = {11653.f, 5883.f};
static constexpr float kPostQ[2] = {4.f, 1.10f};
// Uniform noise added to each bucket, in the unit of the mixing node, where
// one note of VIOLIN is about 0.03 RMS.
static constexpr float kBbdNoise = 0.0001f;

/** One TCA350 with its two filters. The input is taken at each clock edge,
wherever it falls between two samples of the host, and comes out 92 edges
later as a step; each step is laid on the two samples around it with a
two-sample polynomial so that the staircase does not alias more than the real
one does. (The approach of the Juno-106 chorus of the same author.) */
struct BbdLine {
	static constexpr int kHeld = kBbdStages / 2;
	float bucket[kHeld] = {};
	int pos = 0;
	float clock = 0.f;      // phase of the clock, in periods
	float held = 0.f;       // the step on the output
	float last = 0.f;       // the sample being built
	uint32_t noiseState = 1;
	Biquad post[2];

	void setSampleRate(float sr) {
		for (int i = 0; i < 2; i++)
			post[i].setLowpass(kPostHz[i], kPostQ[i], sr);
	}

	void reset(uint32_t seed) {
		for (float& b : bucket)
			b = 0.f;
		pos = 0;
		clock = 0.f;
		held = last = 0.f;
		noiseState = seed;
		post[0].reset();
		post[1].reset();
	}

	float noise() {
		noiseState ^= noiseState << 13;
		noiseState ^= noiseState >> 17;
		noiseState ^= noiseState << 5;
		return (float) (int32_t) noiseState * (1.f / 2147483648.f);
	}

	/** `x` and `previous` are the input now and one sample ago, `rate` the
	clock frequency over the sample rate. */
	float process(float x, float previous, float rate) {
		float before = 0.f, now = 0.f;
		clock += rate;
		while (clock >= 1.f) {
			clock -= 1.f;
			// The edge fell `t` samples ago.
			float t = clampf(clock / rate, 0.f, 1.f);
			float in = x + (previous - x) * t + kBbdNoise * noise();
			float out = bucket[pos];
			bucket[pos] = in;
			if (++pos >= kHeld)
				pos = 0;
			float step = out - held;
			held = out;
			before += step * 0.5f * t * t;
			now -= step * 0.5f * (1.f - t) * (1.f - t);
		}
		float y = last + before;
		last = held + now;
		return post[1].process(post[0].process(y));
	}
};

struct Ensemble {
	static constexpr int kControlEvery = 8;

	float sampleRate = 48000.f;
	Biquad pre;
	BbdLine line[3];
	float previous = 0.f;
	double chorusPhase = 0.0, tremoloPhase = 0.0;
	float rate[3] = {}, rateStep[3] = {};
	float delay[3] = {};      // seconds, for the tests
	int countdown = 0;
	float wet = 1.f, wetCoef = 1.f;
	bool running = true;
	bool settled = false;     // false until the switch has been read once

	// The patch points of Rack, written by the engine at each sample. As they
	// are here, nothing is patched.
	float chorusSpeed = 1.f, tremoloSpeed = 1.f;   // what multiplies the rate of each oscillator
	bool keep = false;        // a cable is on a tap of the lines: they run with MODULATION off too
	// Taps: read by the module, never by the sound.
	float tapLine[3] = {};    // what comes out of each line
	float tapLfo[2] = {};     // the two oscillators, -1..1: chorus, tremolo

	Ensemble() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		pre.setLowpass(kPreHz, kPreQ, sr);
		for (int i = 0; i < 3; i++)
			line[i].setSampleRate(sr);
		wetCoef = lagCoef(0.005f, 1.f / sr);
		reset();
	}

	void clearLines() {
		static const uint32_t seeds[3] = {0x2545F491u, 0x9E3779B9u, 0x7F4A7C15u};
		for (int i = 0; i < 3; i++)
			line[i].reset(seeds[i]);
	}

	void reset() {
		pre.reset();
		clearLines();
		previous = 0.f;
		chorusPhase = tremoloPhase = 0.0;
		countdown = 0;
		wet = 1.f;
		running = true;
		settled = false;
		tapLine[0] = tapLine[1] = tapLine[2] = 0.f;
		tapLfo[0] = tapLfo[1] = 0.f;
		for (int i = 0; i < 3; i++) {
			delay[i] = delayOf(railOf(i));
			rate[i] = clockHz(delay[i]) / sampleRate;
			rateStep[i] = 0.f;
		}
	}

	/** Volts on rail S of clock `i` right now. */
	float railOf(int i) const {
		float c = 2.f * kPi * (float) chorusPhase, t = 2.f * kPi * (float) tremoloPhase;
		float s = kRailRest + kSwing[i][0] * std::sin(c + kSwing[i][1]) + kSwing[i][2] * std::sin(t + kSwing[i][3]);
		return std::max(s, kRailFloor);
	}
	/** Delay of a line for a rail voltage: 185 half periods of its clock. */
	static float delayOf(float rail) {
		return kBbdStages * kClockRC * std::log((rail + kDiode) / kThreshold);
	}
	static float clockHz(float delaySeconds) {
		return 0.5f * kBbdStages / delaySeconds;
	}

	/** `in` is the signal after the amplifier of the register circuit; `on`
	the MODULATION switch. `sum` is what the instrument puts out; `left` and
	`right` spread the three lines (line I, line III, line II in the middle),
	which the instrument does not do. */
	void process(float in, bool on, float& sum, float& left, float& right) {
		float x = pre.process(in);
		if (!settled) {
			// Nothing to fade from when the instrument is switched on.
			wet = on ? 1.f : 0.f;
			settled = true;
		}
		wet += ((on ? 1.f : 0.f) - wet) * wetCoef;
		if (!on && wet < 1e-4f) {
			wet = 0.f;
			if (!keep) {
				// The switch takes the dry signal: the lines are not heard, and
				// are emptied so that nothing old comes out when it is put back.
				if (running) {
					clearLines();
					running = false;
				}
				previous = x;
				sum = left = right = x;
				tapLine[0] = tapLine[1] = tapLine[2] = 0.f;
				return;
			}
		}
		running = true;

		if (--countdown <= 0) {
			countdown = kControlEvery;
			double dt = (double) kControlEvery / sampleRate;
			chorusPhase += (kChorusHz * chorusSpeed) * dt;
			if (chorusPhase >= 1.0)
				chorusPhase -= 1.0;
			tremoloPhase += (kTremoloHz * tremoloSpeed) * dt;
			if (tremoloPhase >= 1.0)
				tremoloPhase -= 1.0;
			tapLfo[0] = std::sin(2.f * kPi * (float) chorusPhase);
			tapLfo[1] = std::sin(2.f * kPi * (float) tremoloPhase);
			for (int i = 0; i < 3; i++) {
				delay[i] = delayOf(railOf(i));
				rateStep[i] = (clockHz(delay[i]) / sampleRate - rate[i]) * (1.f / kControlEvery);
			}
		}

		float y[3];
		for (int i = 0; i < 3; i++) {
			rate[i] += rateStep[i];
			y[i] = line[i].process(x, previous, rate[i]);
			tapLine[i] = y[i];
		}
		previous = x;

		float dry = 1.f - wet;
		sum = dry * x + wet * (y[0] + y[1] + y[2]) * (1.f / 3.f);
		left = dry * x + wet * (y[0] + 0.5f * y[1]) * (1.f / 1.5f);
		right = dry * x + wet * (y[2] + 0.5f * y[1]) * (1.f / 1.5f);
	}
};

}  // namespace solina
