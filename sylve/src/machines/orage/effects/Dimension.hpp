// The Roland SDD-320 Dimension D, from its service notes
// (ref/SDD-320_SERVICE_NOTES.pdf, first edition, Oct. 30, 1979: block diagram
// and specifications p.1, schematic p.3, checks and adjustments p.4), noted
// [SN], and its owner's manual
// (ref/SDD-320_owners_manual.pdf), noted [OM]. Part numbers are those of the
// right channel (1xx); the left one is identical (2xx). Voltages are those of
// the machine; kVolt maps Rack onto them.
//
// Signal path, each channel [SN p.1 block diagram, p.3]:
//   - input amplifier; INPUT MODE at MONO feeds both channels from the right
//     input [OM];
//   - the direct sound goes to the output amplifier IC112 through C156 1 uF
//     and R163 10k, against R166 10k: the gain is 0 dB at MODE OFF [SN p.1];
//   - IC104, pre-emphasis and compressor (half of IC105, NE570, its rectifier
//     on C112 0.22 uF: 2.2 ms). Its output is marked -4 dBm for the +4 dBm
//     at 1 kHz of the input, and the output of the expander +4 dBm again
//     [SN p.3]. The input is C109 47 nF + R113 220k with
//     C108 3.3 nF + R112 47k across: the gain rises from
//     1 / (2 pi C108 (R113 + R112)) = 181 Hz to 1 / (2 pi C108 R112) =
//     1026 Hz, where it is (R113 + R112) / R112 = 5.7 (15 dB);
//   - Q101 (R118 18k, R119 12k, C118 4.7 nF, C119 390 pF) and Q102 (R121 =
//     R122 = 12k, C120 1.8 nF, C121 1.2 nF), two Sallen-Key low-passes;
//   - IC106, an MN3007: 1024 buckets, delay = 1024 / (2 f), clocked by IC107
//     (MN3101) from an oscillator made of IC108 (MC14069UB);
//   - Q103 (R137 = R138 = 12k, C133 5.6 nF, C134 330 pF) and Q104 (R140 =
//     R141 = R142 = 12k, C135 2.7 nF, C136 4.7 nF, C137 330 pF);
//   - the expander (other half of IC105, C140 0.22 uF) around IC110, whose
//     feedback (R149 680k, R150 330k + C147 47 nF, R151 47k + C148 3.3 nF)
//     removes the emphasis: 179 and 1026 Hz;
//   - IC111, inverting, takes the delayed sound through R152 22k and C150
//     15 nF (a high-pass at 482 Hz) with R156 6.8k in its feedback, in series
//     with R155 15k that the FET Q111 shorts except in mode 4: a gain of
//     6.8 / 22 = 0.31 in modes 1 to 3 and 21.8 / 22 = 0.99 in mode 4. This is
//     the "0 / -10 dB" box of the block diagram. It goes on through C153
//     27 nF and R157 10k (589 Hz);
//   - the delayed sound of the OTHER channel, taken before its IC111, comes
//     through 0.1 uF (C262) and R158 10k (159 Hz): gain 1, and the opposite
//     sign since it has not been inverted by IC111;
//   - a third thing joins them: the direct sound through R159 47k and C154
//     15 nF (a low-pass at 226 Hz), the follower Q105 (marked -10 dBm for
//     +4 dBm at 1 kHz, which is that low-pass: -13 dB), C155 0.47 uF and R164
//     47k. It gives back some of the bass that the high-passes of the two
//     lines leave out;
//   - the three meet on one node, which the FET Q112 (the NOR / EFFECT
//     switch, driven by the mode buttons and the REMOTE jack) joins to the
//     input of the output amplifier IC112. R167 22k goes from the output of
//     IC112 to that same node: once Q112 conducts it is across R166, and the
//     feedback of IC112 falls from 10k to 10k || 22k = 6.875k. With the
//     effect in, everything, direct sound included, is therefore 0.6875 times
//     (3.25 dB under) what the resistors would otherwise say.
// So, for each side, with the effect in:
//     out = 0.6875 * (direct + delayed(other) - g * delayed(own)
//                     + 10/47 * bass(direct)).
// With one sound in both inputs the two lines carry the same thing, swept in
// opposite directions: what they have in common cancels in proportion to g,
// and what is left is their difference, which has no pitch of its own. That
// is the "no apparent movement" of the Dimension D. And 0.6875 is the figure
// that keeps the level: with two lines that have nothing in common the sum is
// 0.6875 * sqrt(1 + 1 + 0.31^2) = 0.995 times the input in modes 1 to 3
// (1.19 times in mode 4).
// (The FETs are taken as plain switches where they sit in series with 10k or
// more: Q111, Q112. Their few hundred ohms would move these gains by 5 %.
// The coupling capacitors of the direct sound, C156 and C155, 16 and 7 Hz,
// are left out: MODE OFF is the input, sample for sample.)
//
// With followers of gain 0.99 (est.: 26 ohms of emitter against 12 to 22k,
// plus the filter seen through the gain of the transistor) the four filters
// are: Q101 8.0 kHz, Q 1.59; Q102 9.0 kHz, Q 0.61; Q103 9.76 kHz, Q 1.90;
// Q104 a pair at 10.1 kHz, Q 0.97, and a real pole at 5.46 kHz
// (tools/filters.py). Flat within 2 dB to 9 kHz, -20 dB at 12 kHz.
//
// The LFO [SN p.3, lower left]: a comparator (half of IC3) whose output,
// +/-13 V as drawn, goes through the mode buttons to a chain R29 56k, R30
// 33k, R31 100k that ends on R32 3.9k to ground and R33 1M into the
// integrator (half of IC4, C7 0.1 uF). The triangle comes back to the
// comparator through R51 15k against R29.
//   - buttons 1 and 2 (S1-a, S2-a) drive the R29 / R30 junction: the
//     triangle turns at 13 * 15 / 56 = 3.48 V (the notes say "6.8 Vp-p"), and
//     the integrator gets 13 V * 3.885k / (133k + 3.885k) / 1M = 0.369 uA
//     (3.885k is R32 with R33 across it);
//   - buttons 3 and 4 (S3-a, S4-a) drive the R30 / R31 junction: R30 is now
//     in the hysteresis, 13 * 15 / 89 = 2.19 V ("4.4 Vp-p"), and the current
//     is 13 V * 3.885k / (100k + 3.885k) / 1M = 0.486 uA.
//   The period is 4 V C7 / I: 3.78 s and 1.80 s, where the notes write
//   "1, 2 - 4 sec; 3, 4 - 2 sec". R32 and C7 are small on the scan; enlarged
//   (ref/sdd320_lfo.png) they read "3.9k" and ".1". An earlier reading of
//   this file had R32 at 39k, and then needed a C7 of 0.82 uF, which is not
//   what is printed, to find the 4 s.
//   - the buttons are interlocked mechanically, but two pressed together
//     stay in. With one of 1, 2 and one of 3, 4 the two junctions are joined:
//     the hysteresis of the first group with the current of the second,
//     4 * 3.48 * 0.1 / 0.486 = 2.9 s. The model follows the circuit, so
//     combinations fall out of it.
//   IC4's other half inverts the triangle (R34 = R35 = 100k) for the second
//   line: the two are swept in exact opposition.
//
// Depth: each triangle reaches its oscillator through R36 (R37) 3.9k with a
// FET across (Q9, Q10), then R129 6.8k, against R130 3.3k, which goes to the
// negative rail of the oscillator (-14 V through R131 22 ohms). The control
// voltage of the oscillator, counted from that rail, is therefore
//     Vc = (14 V + triangle) * 3.3 / (3.3 + 6.8 + Rs).
// The FETs are held on except when button 1 is in (S1-b): Rs is 0.28k (3.9k
// with 0.3k across, est. for a FET that is on) and the divider 0.318, or
// 3.9k and 0.236 in mode 1. Mode 1 thus has 0.74 of the depth of mode 2, and
// also a lower voltage at rest (3.30 V against 4.45 V): its lines are longer.
// "MODE 1 produces the softest effect; MODE 4 produces the strongest" [OM].
//
// The clock: the oscillator is a ramp made by C126 150 pF around two
// inverters of IC108 with two diodes (D101, D102) and R128 330k. Its
// frequency against Vc is not derived (that would take a simulation of the
// CMOS inverters), but the notes give what it does [SN p.4, "Checking output
// waveforms", sweep range]: the delay of a line goes from 8 to 12 ms in mode
// 1, 5 to 10 ms in mode 2, 6 to 9 ms in modes 3 and 4. Those six figures
// fall on one straight line against Vc,
//     delay = 17.51 ms - 2.256 ms/V * Vc
// to within 0.21 ms, less than the rounding of the notes (build/clock_fit.py;
// a clock FREQUENCY linear in Vc misses them by 2 ms). It is what a ramp
// that D102 starts from Vc and that ends on a fixed threshold would give.
// The law of the model is that fit: 8.2 to 11.9 ms, 5.0 to 10.0 ms and 5.9
// to 9.0 ms, clocks of 43 to 103 kHz.
//
// Levels: the nominal level is +4 dBm (1.228 V RMS, 1.737 V peak), which is
// "0 dB" on the meter [OM]; it is given to 5 V in Rack. The meter (IC1
// TA7318P, IC2 TA7612P) shows the sum of the two outputs on ten lamps; the
// panel prints +5, 0, -10 and -20 dB on its schematic [SN p.3], the steps in
// between are estimates.
#pragma once
#include "Common.hpp"

namespace sdd320 {

using namespace cfx;

static constexpr float kVolt = 1.737f / 5.f;        // machine volts per Rack volt
static constexpr int kStages = 1024;                // MN3007
static constexpr float kEmphasisLowHz = 180.6f;     // C108 (R113 + R112)
static constexpr float kEmphasisHighHz = 1026.f;    // C108 R112
static constexpr float kRectifierCap = 0.22e-6f;    // C112, C140
static constexpr float kOwnGainSoft = 6.8f / 22.f;          // R156 / R152
static constexpr float kOwnGainStrong = 21.8f / 22.f;       // (R155 + R156) / R152
static constexpr float kOwnHp1 = 482.3f;            // R152, C150
static constexpr float kOwnHp2 = 589.5f;            // R157, C153
static constexpr float kCrossHp = 159.2f;           // R158, 0.1 uF
static constexpr float kCrossGain = 1.f;            // R166 / R158
static constexpr float kBassGain = 10.f / 47.f;     // R166 / R164
static constexpr float kBassHz = 225.8f;            // R159 47k, C154 15 nF
// R167 22k across R166 10k once Q112 conducts: 1 / (1 + 10 / 22) = 0.6875.
static constexpr float kEffectFeedback = 10.f / 22.f;       // R166 / R167
// The compressor gives -4 dBm for +4 dBm at 1 kHz [SN p.3]. The compressor of
// Common.hpp, whose gain is one at 0 dBm, gives +8.06 dBm there (the
// pre-emphasis is 12.1 dB at 1 kHz, +4 + 12.1 = 16.1 dBm, halved): the line
// is fed 12 dB lower than that, and what it returns is raised by as much.
static constexpr float kBbdFeed = 0.2495f;
// The follower of the bass path (Q105). (est.)
static constexpr float kFollowerGain = 0.99f;
// Gain between the compressor and the expander. The line loses a little (four
// followers, the device itself) and IC109, after it, gives 1 + 4.7 / 10 =
// 1.47 to make up for it; none of that is worked out here. What the notes do
// give is the result: for +4 dBm at 1 kHz in, the delayed sound is marked
// +4 dBm at the output of the expander [SN p.3]. An expander doubles in dB
// whatever the line does to the level, so this figure is the one that brings
// the model there (the delayed sound of a 5 V sine at 1 kHz is 1.00 times the
// input; tools/render prints it). It was 0.99^4 (est.), which left the
// delayed sound 0.9 dB low on top of the 2.3 dB lost to a line fed too hot.
static constexpr float kLineGain = 1.011f;
// LFO
static constexpr float kComparator = 13.f;          // volts, as drawn
static constexpr float kTurnLow = kComparator * 15.f / 56.f;            // R51 / R29
static constexpr float kTurnHigh = kComparator * 15.f / (56.f + 33.f);  // R51 / (R29 + R30)
// R32 3.9k and R33 1M in parallel are 3.885k.
static constexpr float kCurrentLow = kComparator * 3.885f / (133.f + 3.885f) * 1e-6f;
static constexpr float kCurrentHigh = kComparator * 3.885f / (100.f + 3.885f) * 1e-6f;
static constexpr float kIntegratorCap = 0.1e-6f;    // C7
// The control voltage of the clocks: R130 against R129 + R36 (R37), the FET
// across R36 being 0.3k when it is on (est.).
static constexpr float kControlRail = 14.f;
static constexpr float kDividerFull = 3.3f / (3.3f + 6.8f + 3.9f * 0.3f / 4.2f);
static constexpr float kDividerSoft = 3.3f / (3.3f + 6.8f + 3.9f);     // button 1
static constexpr float kSoftDepth = kDividerSoft / kDividerFull;
// The clock: delay against control voltage, fitted to the sweep ranges of
// the notes (see above).
static constexpr float kDelayAtZero = 17.5089e-3f;  // seconds
static constexpr float kDelayPerVolt = 2.2557e-3f;  // seconds per volt, downwards
// The MN3007 flattens what is too large: 2.5 % of distortion at 1.8 V RMS
// would be a limit of 4.6 V for a tanh (est.).
static constexpr float kBbdLimit = 4.6f;
// Its noise, of the order of 0.15 mV RMS (est.), put into each bucket.
static constexpr float kBbdNoise = 0.00025f;
// The op-amps run from +/-14 V.
static constexpr float kRail = 12.5f;

// Level in Rack. With a mode in, each output is the direct sound plus one line
// at the same level, minus the other, all 0.6875 times: on a steady tone
// whose parts happen to add, that can reach 0.6875 * (1 + 1 + g) + 0.15
// times the input (1.7 times in modes 1 to 3, 2.2 times in mode 4: 11 V for
// 5 V in), which the machine has the headroom for (+/-12.5 V around a nominal
// 1.7 V). Ordinary material comes out at the level it went in. Nothing is
// trimmed after the circuit: R167 is the machine's own answer to this, and
// MODE OFF stays at exactly 0 dB.

static constexpr int kMeterLamps = 10;
/** Level at which each lamp of the meter lights, in dB against +4 dBm. */
inline float meterThreshold(int lamp) {
	static const float db[kMeterLamps] = {-20.f, -15.f, -10.f, -7.f, -5.f, -3.f, -1.f, 0.f, 3.f, 5.f};
	return db[lamp < 0 ? 0 : (lamp >= kMeterLamps ? kMeterLamps - 1 : lamp)];
}

/** What the mode buttons make of the LFO and the mix. `mask` has bit 0 for
button 1 ... bit 3 for button 4. */
struct ModeSetting {
	float turn = kTurnLow;        // volts at which the triangle turns round
	float current = kCurrentLow;  // amperes into C7
	float depth = 1.f;            // of the triangle that reaches the clocks, against mode 2
	float divider = kDividerFull; // of (14 V + triangle) that reaches the clocks
	float ownGain = kOwnGainSoft;

	float periodSeconds() const {
		return 4.f * turn * kIntegratorCap / current;
	}
	float hz() const {
		return 1.f / periodSeconds();
	}
	/** Delay of a line when the triangle is at `volts`. */
	float delayAt(float volts) const {
		return delayOfControl(divider, volts);
	}
	/** The law of the clock: delay for a divider and a triangle voltage. No
	shorter than 2 ms, which nothing in the circuit can ask for. */
	static float delayOfControl(float divider, float volts) {
		return std::max(kDelayAtZero - kDelayPerVolt * divider * (kControlRail + volts), 0.002f);
	}
};

inline ModeSetting modeSetting(int mask) {
	ModeSetting m;
	bool low = mask & 0x3, high = mask & 0xC;
	// The first junction driven sets the hysteresis through R29 alone; the
	// second, when driven, sets the current.
	m.turn = (low || !high) ? kTurnLow : kTurnHigh;
	m.current = high ? kCurrentHigh : kCurrentLow;
	m.depth = (mask & 0x1) ? kSoftDepth : 1.f;
	m.divider = (mask & 0x1) ? kDividerSoft : kDividerFull;
	m.ownGain = (mask & 0x8) ? kOwnGainStrong : kOwnGainSoft;
	return m;
}

struct Params {
	int modeMask = 0;         // bit 0 = button 1 ... bit 3 = button 4; 0 = OFF
	bool bypass = false;      // BYPASS: the jacks are joined by a relay
	bool mono = false;        // INPUT MODE
	bool power = true;
};

struct Inputs {
	float left = 0.f, right = 0.f;
	float remote = 0.f;       // REMOTE jack
	bool remoteOn = false;
};

struct Outputs {
	float left = 0.f, right = 0.f;
	float meterDb = -60.f;    // level of the sum of the outputs against +4 dBm
	bool effect = false;      // the EFFECT lamp
};

/** One delay channel: from the input amplifier to the expander. */
struct Channel {
	Shelf pre, de;
	Ne570 compressor, expander;
	Biquad in1, in2, out1, out2;
	OnePole out3;
	BbdLine<kStages> line;
	OnePole ownHp1, ownHp2, crossHp, bassLp;

	void setSampleRate(float sr) {
		pre.set(kEmphasisLowHz, kEmphasisHighHz, sr);
		de.set(kEmphasisHighHz, kEmphasisLowHz, sr);
		compressor.set(kRectifierCap, sr);
		expander.set(kRectifierCap, sr);
		in1.setLowpass(7999.f, 1.586f, sr);
		in2.setLowpass(9024.f, 0.608f, sr);
		out1.setLowpass(9756.f, 1.899f, sr);
		out2.setLowpass(10106.f, 0.970f, sr);
		out3.set(5455.f, sr);
		ownHp1.set(kOwnHp1, sr);
		ownHp2.set(kOwnHp2, sr);
		crossHp.set(kCrossHp, sr);
		bassLp.set(kBassHz, sr);
		line.noiseAmount = kBbdNoise;
	}

	void reset(uint32_t seed) {
		pre.reset();
		de.reset();
		compressor.reset();
		expander.reset();
		in1.reset();
		in2.reset();
		out1.reset();
		out2.reset();
		out3.reset();
		ownHp1.reset();
		ownHp2.reset();
		crossHp.reset();
		bassLp.reset();
		line.reset(seed);
	}

	/** The delayed sound at the output of IC110. */
	float delayed(float x, float clockRate) {
		float c = clampf(kBbdFeed * compressor.compress(pre.process(x)), -kRail, kRail);
		float in = in2.process(in1.process(bbdSaturate(c, kBbdLimit)));
		float out = line.process(in, clockRate);
		out = (kLineGain / kBbdFeed) * out3.lowpass(out2.process(out1.process(out)));
		return clampf(de.process(expander.expand(out)), -kRail, kRail);
	}
};

struct Engine {
	float sampleRate = 48000.f;
	Channel channel[2];           // 0 = left, 1 = right
	float lfo = 0.f;              // volts
	float direction = 1.f;
	ModeSetting setting;          // of the last mode that was on
	float divider = kDividerFull, ownGain = kOwnGainSoft, wet = 0.f;
	float moveCoef = 1.f, wetCoef = 1.f;
	float meter = 0.f;
	float meterAttack = 1.f, meterRelease = 1.f;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		for (Channel& c : channel)
			c.setSampleRate(sampleRate);
		// The FETs that the buttons drive have 1M and 0.1 uF on their gates
		// (R154, C151; R164, C157; R53, R54, C19): "click-free noiseless
		// switching" [OM]. They cross their useful range in a fraction of
		// that: 20 ms (est.).
		moveCoef = lagCoef(0.02f, 1.f / sampleRate);
		wetCoef = lagCoef(0.02f, 1.f / sampleRate);
		// "Fast acting LED level indicators" [OM]: 1 ms up, 150 ms down (est.).
		meterAttack = lagCoef(0.001f, 1.f / sampleRate);
		meterRelease = lagCoef(0.15f, 1.f / sampleRate);
		reset();
	}

	void reset() {
		channel[0].reset(0x2545F491u);
		channel[1].reset(0x9E3779B9u);
		lfo = 0.f;
		direction = 1.f;
		setting = modeSetting(1);
		divider = setting.divider;
		ownGain = setting.ownGain;
		wet = 0.f;
		meter = 0.f;
	}

	/** Delay of each line right now, in seconds. */
	float delayOf(int ch) const {
		return ModeSetting::delayOfControl(divider, ch ? -lfo : lfo);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float l = sanitize(in.left), r = sanitize(in.right);
		if (p.bypass) {
			// A relay joins each input to its output: nothing of the machine
			// is in the way, and the meter is dark [OM].
			out.left = l;
			out.right = r;
			out.meterDb = -60.f;
			out.effect = false;
			meter = 0.f;
			return;
		}
		if (!p.power) {
			out.left = out.right = 0.f;
			out.meterDb = -60.f;
			out.effect = false;
			meter = 0.f;
			wet = 0.f;
			return;
		}
		if (p.mono)
			l = r;

		// The effect is on when a mode button is in, unless the REMOTE jack
		// says otherwise: with a pedal plugged in, its contact decides.
		bool effect = (p.modeMask & 0xF) != 0;
		if (in.remoteOn)
			effect = effect && sanitize(in.remote, 20.f) > 1.f;
		if (p.modeMask & 0xF)
			setting = modeSetting(p.modeMask);
		divider += (setting.divider - divider) * moveCoef;
		ownGain += (setting.ownGain - ownGain) * moveCoef;
		wet += ((effect ? 1.f : 0.f) - wet) * wetCoef;

		// The LFO: C7 charged by a constant current, turned round by the
		// comparator.
		lfo += direction * setting.current / (kIntegratorCap * sampleRate);
		if (lfo > setting.turn) {
			lfo = std::max(2.f * setting.turn - lfo, -setting.turn);
			direction = -1.f;
		}
		else if (lfo < -setting.turn) {
			lfo = std::min(-2.f * setting.turn - lfo, setting.turn);
			direction = 1.f;
		}

		float xl = l * kVolt, xr = r * kVolt;
		// The lines run all the time, as on the machine: switching the effect
		// in does not start them from silence.
		float dl = channel[0].delayed(xl, 0.5f * kStages / (delayOf(0) * sampleRate));
		float dr = channel[1].delayed(xr, 0.5f * kStages / (delayOf(1) * sampleRate));
		float ownL = channel[0].ownHp2.highpass(channel[0].ownHp1.highpass(dl));
		float ownR = channel[1].ownHp2.highpass(channel[1].ownHp1.highpass(dr));
		// Each side receives the other line: the cross filter belongs to the
		// side that receives.
		float crossL = channel[0].crossHp.highpass(dr);
		float crossR = channel[1].crossHp.highpass(dl);
		float bassL = kFollowerGain * channel[0].bassLp.lowpass(xl);
		float bassR = kFollowerGain * channel[1].bassLp.lowpass(xr);
		// Q112 lets the three into the output amplifier, and R167 with them:
		// the feedback of IC112 comes down as the effect comes in.
		float gain = 1.f / (1.f + wet * kEffectFeedback);
		float yl = clampf(gain * (xl + wet * (kCrossGain * crossL - ownGain * ownL + kBassGain * bassL)), -kRail, kRail);
		float yr = clampf(gain * (xr + wet * (kCrossGain * crossR - ownGain * ownR + kBassGain * bassR)), -kRail, kRail);
		out.left = yl * (1.f / kVolt);
		out.right = yr * (1.f / kVolt);
		out.effect = effect;

		// The meter rectifies the sum of the two outputs (R1, R2 22k).
		float level = std::fabs(0.5f * (yl + yr));
		meter += (level - meter) * (level > meter ? meterAttack : meterRelease);
		out.meterDb = 20.f * std::log10(std::max(meter / 1.737f, 1e-3f));
	}
};

}  // namespace sdd320
