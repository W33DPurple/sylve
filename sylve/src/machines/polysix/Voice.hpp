// One voice of the Korg Polysix (a "unit" of the KLM-366 board): the VCO with
// its sub-oscillator, the SSM2044 four-pole low-pass filter, the SSM2056
// envelope generator and the VCA. Free of <rack.hpp> so it can be rendered and
// tested with the host compiler.
//
// Sources, quoted in the comments below by their short name. The documents
// themselves are in ref/docs.
//   [SM] Korg, "Polysix Service Manual" (ref/docs/Polysix_Service_Manual.pdf;
//       the page numbers are the printed ones: specifications p.1, block
//       diagram p.3, KLM-366 voice board p.6 (new production), KLM-367
//       programmer p.7, KLM-368 effect p.8, adjustment procedure p.19-23,
//       notes p.25).
//   [OM] Korg, "Polysix Owner's Manual" (ref/docs/Polysix_Owners_Manual.pdf).
//   [DS] Solid State Micro Technology, "SSM 2044 4-pole voltage controlled
//       filter", 1981 (ref/docs/SSM2044_datasheet.pdf: specifications and
//       figures 1, 2 p.2, typical connection p.3).
//   [DS2] Sound Semiconductor, "SSI2144", rev. 3.0, 2018, the reissue of the
//       SSM2044 "using the same internal circuit" by its designer
//       (ref/docs/SSI2144_datasheet.pdf: signal levels p.2, filter
//       characteristics p.4).
//   [PT] D. Rossum, R. Dow, US patent 4,404,529, "Lowpass filter with
//       electronic control of cutoff and resonance", 1983: the circuit of the
//       chip (ref/docs/US4404529.txt, the text of the patent).
// Whatever comes from no document is marked "(est.)".
//
// Voltages follow the Rack conventions: audio is +/-5 V nominal, pitch is
// 1 V/oct with 0 V = C4 at 8'.
//
// The control voltages of the instrument. The panel is read by the programmer
// (KLM-367) and comes back out of an eight-bit D/A converter (IC33, MC1408)
// and one sample-and-hold per parameter. Those voltages run from -5 V (knob at
// 0) to +5 V (knob at 10): [SM p.8] prints the figures along the SPEED /
// INTENSITY path of the effect board, -4.29 to +5.36 V after R176 10k against
// R173 270k to +15 V, which is -5 to +5 V before them.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../../core/Halfband.hpp"

namespace p6 {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
static constexpr int kVoices = 6;

// ---------------------------------------------------------------------------
// VCO
// ---------------------------------------------------------------------------

// Pulse width. The comparator (IC36, 393) compares the sawtooth with the
// PW/PWM voltage, 0 V at 0 and +2.2 V at 10 [SM p.20 (4): "adjust VR3 to
// obtain +2.2V"]. The height of the sawtooth at the comparator is not printed:
// the pulse is taken to go from 50 % to 95 % (est.).
static constexpr float kPwRange = 0.45f;
// In PWM the same voltage is a triangle that goes up to the +2.2 V of the knob
// and comes down to a "DC component of +0.2 to +0.5 V" [SM p.20 (4) 4)]: the
// pulse never quite comes back to a square. 0.35 / 2.2:
static constexpr float kPwmFloor = 0.16f;
// PWM SPEED at 10: 20 Hz [SM p.20 (4) 3), KLM-367 note "VR4 PWM f ADJ max
// 20 Hz"]. The other end and the law are not given: same shape as the MG,
// which is built the same way (est.).
static constexpr float kPwmSpeedMax = 20.f, kPwmSpeedMin = 0.05f;
// Mixer (est.): the waveform switch (IC35, 4066) sends either the sawtooth
// (R145 10k) or the pulse (R150 33k) to the filter, and the sub-oscillator, a
// square from two flip-flops (IC38, 4027), is added through R2 and R3 100k.
// The amplitudes at those resistors are not printed, so the three levels are
// set by ear: the pulse as loud as the sawtooth, the sub a little under.
static constexpr float kPulseLevel = 0.9f, kSubLevel = 0.7f;
// The six VCOs are separate analog oscillators: [SM p.21 (7)] adjusts each
// one to "0 cent" and tolerates a deviation of a few cents between units. The
// spread below is inside that tolerance (est.).
static constexpr float kUnitCents[kVoices] = {-1.2f, 0.9f, -0.4f, 1.5f, -1.7f, 0.4f};

// ---------------------------------------------------------------------------
// VCF
// ---------------------------------------------------------------------------

// CUTOFF. With the knobs at the "normal setting" (CUTOFF at 5) and the filter
// oscillating, each unit is adjusted to 523 Hz [SM p.21 (4) 2)]. Turning the
// knob gives "6.5 to 20 Hz at 0 and 25 to 31 kHz at 10" on the new production
// [SM p.25 note (5) 1)]: 11.4 Hz and 27.8 kHz in the middle of those, 5.63
// octaves either side of 523 Hz.
static constexpr float kCutoffCentre = 523.25f, kCutoffHalfRange = 5.63f;
// EG INTENSITY, a knob marked -5 to +5. With CUTOFF at 0, the envelope on its
// sustain at 10 and EG INT at +5, the filter is adjusted to oscillate at 5 kHz
// [SM p.21 (5)]: log2(5000 / 10.6) = 8.9 octaves for the whole envelope.
static constexpr float kEgIntOctaves = 8.9f;
// KBD TRACK: 0 to 150 % [SM p.1]. The pivot is the lowest C: "play C1 and
// turn the KBD TRACK knob from 0 to 10: the difference between these two
// pitches is within 20 cents" [SM p.25 note (5) 2)]. The lowest key is taken
// to be C2 at 8', -2 V.
static constexpr float kKbdTrackMax = 1.5f, kKbdPivot = -2.f;
// RESONANCE. Its voltage is 0 to +10 V [SM p.8, "RESONANCE 0 ~ +10V"] and
// reaches the Q pin of the SSM2044 through R123 3.3k and the trimmer VR6 15k
// [SM p.6]. That pin is a diode drop in series with 900 ohms [DS p.2: "Q
// control input impedance 900 ohms, VQC >= 0.7 V"; p.3: 425 uA "corresponds
// to +7.5 V" through 15k, (7.5 - 0.7) / 15.9k]: nothing flows under 0.7 V,
// and above it the current, hence the feedback, is proportional to what is
// left of the voltage.
static constexpr float kQPinVolts = 0.7f;
// VR6 is set, unit by unit, so that at 8.000 V the filter oscillates with
// 300 mV peak to peak where a sawtooth makes 1 V [SM p.21 (3), (2)]. The
// model is set the same way: this is the voltage at which the feedback
// reaches 4, chosen so that the oscillation at 8 V is 0.300 of a sawtooth
// through the open filter (tools/render prints it; build/calib.cpp finds
// it). It replaces a threshold of 7.5 V (est.) and a clipper fitted to the
// 300 mV. The figure moves with kInputDrive below: 7.27 V for 0.50, 6.84 V
// for 0.63.
static constexpr float kResonanceOscVolts = 7.15f;
// The signal reaches the SSM2044 through R145 10k and R140 4.7k against R130
// 220 ohm [SM p.6], 1 / 67.8: its input is a differential pair without
// emitter resistors, i = tanh(v / 2 VT), 2 VT = 52 mV ([PT] fig. 3; [DS2]:
// "nominally +/-20 mV, clips at +/-50 mV"). The height of the sawtooth at
// that divider is not printed, but the same node feeds the pulse comparator,
// whose threshold is the PW voltage, 0 to +2.2 V [SM p.20 (4)], and "between
// 8 and 10" the pulse is so narrow that it disappears [OM]: the sawtooth
// peaks between 1.76 and 2.2 V. 1.9 V is 28 mV at the pin, 0.54 times 2 VT;
// the two ends would give 0.50 and 0.63. (It was 0.8, est. This engine's own
// kPwRange keeps a pulse of 5 % at 10, which that sentence of [OM]
// contradicts; it is left as it is.)
static constexpr float kInputDrive = 0.54f;
// The resonance: the output of the filter drives a second differential pair
// (the "current controlled amplifier" of [PT], transistors 102 and 104) whose
// tail is the Q current and whose collectors go back to the two input pins.
// Its current flows in the 200 ohm resistors of the pins, so the voltage it
// puts in front of the input pair is at most 200 ohm x 425 uA = 85 mV when
// the filter is about to oscillate [DS p.2, p.3], 1.64 times 2 VT. For the
// loop gain to be 4 there, the pair must be driven at 4 / 1.64 = 2.43 times
// its 2 VT by an output that is one 2 VT at the input: that is how soon the
// feedback itself flattens. (Derived from the typical figures of the data
// sheet; R130 is 220 ohm on the Polysix, which moves the current at
// oscillation, not this product.)
static constexpr float kQCellDrive = 2.43f;
// The output of the chip is a current, +/-400 uA at most [DS p.2], which it
// reaches when the input is at +/-50 mV, the nominal +/-20 mV giving
// +/-160 uA [DS2 p.2]: straight up to 0.97 times 2 VT, then flat. How round
// the corner is, is not given: it is taken to spread 0.15 either side (est.).
static constexpr float kOutputClip = 0.97f, kOutputKnee = 0.15f;

/** Feedback of the filter for a RESONANCE knob (0..1, 0 to +10 V): 4 is the
gain at which it oscillates. */
inline float filterFeedback(float resonance) {
	float volts = 10.f * resonance - kQPinVolts;
	return volts > 0.f ? 4.f * volts / (kResonanceOscVolts - kQPinVolts) : 0.f;
}

// ---------------------------------------------------------------------------
// EG
// ---------------------------------------------------------------------------

// The SSM2056 takes its three times from control voltages on an exponential
// scale. [SM p.22 (8)] gives two points for the attack: 250 ms when the ATTACK
// voltage is +0.9 V (the trimmer VR12 sets it), and 15 to 25 s with the knob
// at 10 (+5 V). 20 s is 1.9 decades above 250 ms for 4.1 V: 2.15 V per decade
// (the divider R7 3.16k against the 100 ohm thermistor network TH1-TH3 in
// front of the chip, [SM p.6]). At 0 (-5 V) that law gives 0.45 ms, which is
// the "about 1 millisecond" of [OM].
static constexpr float kEgRefTime = 0.25f, kEgRefVolts = 0.9f, kEgVoltsPerDecade = 2.15f;
// The attack is the charge of a capacitor towards a voltage above the peak,
// cut when the peak (+5 V, [SM p.22 fig. 5]) is reached: the figure shows the
// rounded rise. Where the asymptote is, is not printed: 1.3 times the peak
// (est.), so the time above is 1.47 time constants.
static constexpr float kAttackTarget = 1.3f;
// Decay and release run on the same capacitor and the same law (DECAY and
// RELEASE come through the same 3.16k dividers R12 and R20): their time
// constant is taken equal to that of the attack at the same knob position
// (est.), 0.3 ms to 14 s.
// VCA MODE on "gate": the gate itself opens the VCA, through R141 10k into
// C52 0.047 uF, 0.47 ms; it closes through R142 220k, 10 ms [SM p.6]; which
// way round the diode D11 puts the two is read from the drawing (est.).
static constexpr float kGateAttack = 0.00047f, kGateRelease = 0.0103f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** 1 - exp(-dt / tau). */
inline float lagCoef(float tau, float dt) {
	return tau > 1e-6f ? 1.f - std::exp(-dt / tau) : 1.f;
}

/** Time of the envelope for a knob, 0..1: see kEgRefTime. */
inline float egTime(float knob) {
	float volts = -5.f + 10.f * clampf(knob, 0.f, 1.f);
	return kEgRefTime * std::pow(10.f, (volts - kEgRefVolts) / kEgVoltsPerDecade);
}

/** One-pole filter (trapezoidal). */
struct OnePole {
	float g = 0.f, z = 0.f;
	void set(float hz, float sampleRate) {
		float t = std::tan(kPi * clampf(hz / sampleRate, 1e-6f, 0.49f));
		g = t / (1.f + t);
	}
	void reset() {
		z = 0.f;
	}
	float lowpass(float x) {
		float v = (x - z) * g;
		float lp = z + v;
		z = lp + v;
		return lp;
	}
	float highpass(float x) {
		return x - lowpass(x);
	}
};

/** The VCO: a current charges a capacitor (C54) until a comparator resets it,
which makes the sawtooth; a second comparator on the sawtooth makes the pulse,
whose threshold is the PW/PWM voltage; two flip-flops clocked by the reset make
the sub-oscillator, a square one or two octaves below [SM p.6]. The steps are
band-limited with a two-sample polynomial (polyBLEP). The oscillator runs
free: a new note does not restart it. */
struct Vco {
	float phase = 0.f;
	float sub1 = 1.f, sub2 = 1.f;
	float threshold = 0.5f;  // where in the cycle the pulse goes up

	struct Out {
		float saw, pulse, sub1, sub2;
	};

	void reset(float startPhase) {
		phase = startPhase;
		sub1 = sub2 = 1.f;
		threshold = 0.5f;
	}

	/** What a step of -2 at phase 0 leaves to be taken away around it. */
	static float blep(float t, float dt) {
		if (t < dt) {
			t /= dt;
			return t + t - t * t - 1.f;
		}
		if (t > 1.f - dt) {
			t = (t - 1.f) / dt;
			return t * t + t + t + 1.f;
		}
		return 0.f;
	}

	/** `dt` is the frequency over the sample rate, `width` the pulse width
	from 0 (square) to 1 (kPwRange away from it). */
	void process(float dt, float width, Out& out) {
		dt = clampf(dt, 1e-6f, 0.45f);
		phase += dt;
		if (phase >= 1.f) {
			phase -= 1.f;
			sub1 = -sub1;
			if (sub1 > 0.f)
				sub2 = -sub2;
			// The width only moves at the reset, so that a fast modulation
			// cannot make the comparator chatter.
			threshold = 0.5f + kPwRange * clampf(width, 0.f, 1.f);
		}
		float edge = blep(phase, dt);
		out.saw = 2.f * phase - 1.f - edge;

		// Pulse: low from the reset to the threshold, high after it. Its mean
		// is taken away, as the coupling capacitor in front of the filter
		// does (C48 10 uF).
		float up = phase - threshold;
		if (up < 0.f)
			up += 1.f;
		float duty = 1.f - threshold;
		out.pulse = (phase >= threshold ? 1.f : -1.f) - edge + blep(up, dt) - (2.f * duty - 1.f);

		// Sub: a square that turns over at each reset, or at every other one.
		float soft = 1.f - std::fabs(edge);
		out.sub1 = sub1 * soft;
		bool turns = edge > 0.f ? sub1 < 0.f : sub1 > 0.f;
		out.sub2 = sub2 * (turns ? soft : 1.f);
	}
};

/** The SSM2044, as its patent and its data sheets describe it.

  - The input is a differential pair: it turns the voltage between the two
    input pins into a current, i = tanh(v / 2 VT) of its tail current ([PT]
    fig. 3, "the familiar differential pair currents").
  - Three stages follow, each a pair of current mirrors used as a resistance
    that the control current sets, with a capacitor across (C43, C44, C41,
    0.0068 uF [SM p.6]). They work on currents and add nothing of their own
    ([PT] fig. 4, 5).
  - The fourth stage is the output amplifier ([PT] fig. 6). It is a second
    differential pair inside a feedback loop that makes its collector
    currents follow those of the third stage: the voltage it has to put on
    the bases of that pair for it is the output, and "the output circuit can
    have a transfer characteristic that is substantially the inverse of the
    differential input pair". Its capacitor sees the gain of the loop, 12,
    which is why it is twelve times smaller than the others (C40 560 pF [SM
    p.6]; 820 pF against 0.01 uF in [DS], 560 pF against 6.8 nF in [DS2]).
    As a stage:  dw/dt = wc (y3 - tanh(w)).
  - The resonance is a third differential pair, driven by that output and fed
    by the Q current, whose collectors return to the input pins ([PT] fig. 8):
    the feedback is a voltage in front of the input pair, and is itself a
    tanh.
  - A last stage turns the output into a current, +/-400 uA at most.
So, in units of 2 VT, with a = kInputDrive, b = kQCellDrive and q b the loop
gain `k` (4 at oscillation):
    y0 = tanh(a x - q tanh(b w)),   y1, y2, y3 = three one-poles of y0,
    dw/dt = wc (y3 - tanh(w)),      out = clip(w) / a.
What follows from it, and is the chip:
  - with the filter open the squeeze of the input pair is undone by the
    output stage and the signal comes out as it went in, up to the clipping
    level; it is when the filter takes harmonics away between the two that
    the wave is bent ([PT]: "minimum distortion ... when the filter is passing
    signal without filtering significant components");
  - small signals see four real poles, a bass that falls by 1 / (1 + k) as the
    resonance rises and a gain of 1 / (4 - k) at the cutoff [DS p.2, fig. 1;
    DS2 p.4]; nothing in the chip gives the bass back (the Polysix does, once
    for the six voices, on the effect board: see Polysix.hpp);
  - the signal and the resonance share the input pair: a loud signal leaves
    less of it to the resonance, and a filter that rings less of it to the
    signal;
  - the oscillation is bounded by the input pair and by the Q pair, and stays
    a nearly pure sine [DS p.1].

Each stage is a trapezoidal one-pole and the loop is solved without a
one-sample delay, so the resonance stays on the cutoff frequency up to the top
of the range and the filter tracks the keyboard when it oscillates. The
equation for w has one root, between two known bounds: Newton's method, kept
inside them. */
struct Ssm2044 {
	float z1 = 0.f, z2 = 0.f, z3 = 0.f, z4 = 0.f;

	void reset() {
		z1 = z2 = z3 = z4 = 0.f;
	}

	/** tanh for |x| < 3, flat beyond. */
	static float sat(float x) {
		x = clampf(x, -3.f, 3.f);
		float x2 = x * x;
		return x * (27.f + x2) / (27.f + 9.f * x2);
	}
	static float satSlope(float x) {
		if (std::fabs(x) >= 3.f)
			return 0.f;
		float x2 = x * x;
		float d = 27.f + 9.f * x2;
		return ((27.f + 3.f * x2) * d - x * (27.f + x2) * 18.f * x) / (d * d);
	}

	/** The current output: straight, then flat at kOutputClip, with a
	parabola over kOutputKnee either side of the corner. */
	static float clip(float w) {
		float m = std::fabs(w);
		if (m <= kOutputClip - kOutputKnee)
			return w;
		float over = std::min(m, kOutputClip + kOutputKnee) - (kOutputClip - kOutputKnee);
		float y = kOutputClip - kOutputKnee + over - over * over * (0.25f / kOutputKnee);
		return w < 0.f ? -y : y;
	}

	/** `g` is tan(pi * fc / sampleRate), `k` the feedback (4 = oscillation). */
	float process(float in, float g, float k) {
		const float drive = kQCellDrive;
		float b = 1.f / (1.f + g);
		float a = g * b;
		// What the first three states alone put on the output of the third
		// stage, and what the input adds to it.
		float s3 = b * (a * a * z1 + a * z2 + z3);
		float ga3 = g * a * a * a;
		float x = in * kInputDrive;
		float q = k * (1.f / drive);

		// w + g sat(w) = g (a^3 sat(x - q sat(drive w)) + s3) + z4. The
		// pairs give between -1 and 1, so w is within g + g a^3 of c; the
		// left side less the right one only rises with w.
		float c = g * s3 + z4;
		float span = g + ga3;
		float lo = c - span, hi = c + span;
		float w = clampf((ga3 * x + c) / (1.f + g + ga3 * k), lo, hi);
		for (int i = 0; i < 3; i++) {
			float v = x - q * sat(drive * w);
			float f = w + g * sat(w) - ga3 * sat(v) - c;
			if (f > 0.f)
				hi = w;
			else
				lo = w;
			float next = w - f / (1.f + g * satSlope(w) + ga3 * k * satSlope(v) * satSlope(drive * w));
			w = (next >= lo && next <= hi) ? next : 0.5f * (lo + hi);
		}
		float u = sat(x - q * sat(drive * w));

		float v = (u - z1) * a;
		float y1 = v + z1;
		z1 = y1 + v;
		v = (y1 - z2) * a;
		float y2 = v + z2;
		z2 = y2 + v;
		v = (y2 - z3) * a;
		float y3 = v + z3;
		z3 = y3 + v;
		// The output stage, with the w that the loop settled on.
		v = g * (y3 - sat(w));
		float w4 = v + z4;
		z4 = w4 + v;
		return clip(w4) * (1.f / kInputDrive);
	}
};

/** The SSM2056: attack, decay, sustain, release. The level is 0..1 (0 to
+5 V). */
struct Envelope {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	Stage stage = IDLE;
	float level = 0.f;

	/** What the four knobs become, recomputed by the engine when one moves. */
	struct Rates {
		float attack = 1.f, decay = 1.f, release = 1.f, sustain = 1.f;
		void set(float a, float d, float s, float r, float sampleRate) {
			float dt = 1.f / sampleRate;
			float span = std::log(kAttackTarget / (kAttackTarget - 1.f));
			attack = lagCoef(egTime(a) / span, dt);
			decay = lagCoef(egTime(d) / span, dt);
			release = lagCoef(egTime(r) / span, dt);
			sustain = clampf(s, 0.f, 1.f);
		}
	};

	void reset() {
		stage = IDLE;
		level = 0.f;
	}

	/** The attack starts from where the level is: a note struck again during
	its release does not click. */
	void gate(bool on) {
		if (on)
			stage = ATTACK;
		else if (stage != IDLE)
			stage = RELEASE;
	}

	bool idle() const {
		return stage == IDLE;
	}

	float process(const Rates& r) {
		switch (stage) {
			case ATTACK:
				level += (kAttackTarget - level) * r.attack;
				if (level >= 1.f) {
					level = 1.f;
					stage = DECAY;
				}
				break;
			case DECAY:
				// Towards the sustain, from above or from below when the
				// knob is raised under a held note.
				level += (r.sustain - level) * r.decay;
				break;
			case RELEASE:
				level -= level * r.release;
				if (level < 1e-5f) {
					level = 0.f;
					stage = IDLE;
				}
				break;
			default:
				break;
		}
		return level;
	}
};

/** What the six voices share, filled by the engine once per sample. */
struct Common {
	float sampleRate = 48000.f;
	float pitchOffset = 0.f;   // octaves: octave switch, tune, bend wheel, MG
	float width = 0.f;         // pulse width, 0..1
	float sawLevel = 1.f, pulseLevel = 0.f;
	float sub1Level = 0.f, sub2Level = 0.f;
	float cutoff = 0.f;        // octaves from kCutoffCentre: knob, MG, fcM IN
	float envAmount = 0.f;     // octaves for a full envelope, signed
	float keyTrack = 0.f;      // 0..1.5
	float feedback = 0.f;
	float noise = 0.f;         // what lets the filter start oscillating
	bool vcaGate = false;
	float gateAttack = 1.f, gateRelease = 1.f;
	Envelope::Rates rates;
	// A cable is on the VCO tap: the oscillators run on when their voice is
	// silent, as those of the instrument do.
	bool runAll = false;
	// (2026-11-05, PushRack "Analog character") Set by the host, off here
	// (the replica, to the sample): the filters at twice the rate (the shared
	// half-band of core/Halfband.hpp around them).
	bool filter2x = false;
};

struct Voice {
	Vco vco;
	Ssm2044 vcf;
	halfband::Up2<> vcfUp;       // Common::filter2x
	halfband::Down2<> vcfDown;
	Envelope env;
	float pitch = 0.f;         // volts, from the key assigner
	float vmPitch = 0.f, vmGain = 1.f;  // (parnote) octaves and loudness the sources per note give this voice
	float tuning = 0.f;        // octaves: the unit itself, and the unison spread
	float gateCv = 0.f;        // the gate after R141 / R142 and C52
	bool gate = false;

	// The patch points of Rack. What comes in is written by the engine at each
	// sample; left as it is here, each one is "nothing patched".
	float cutoffIn = 0.f;      // octaves added to the cutoff of this voice
	float audioIn = 0.f;       // added in front of the filter, 1 = one sawtooth
	float level = 1.f;         // a second gain on the VCA
	float envIn = -1.f;        // 0..1: stands in for the envelope; below 0, the envelope
	// What goes out: read by the module, never by the sound.
	float tapOsc = 0.f;        // what the VCO sends to the filter: 1 = one sawtooth
	float tapOut = 0.f;        // after the VCA

	void reset(int unit) {
		// The six oscillators do not start together.
		vco.reset(0.137f * (float) (unit + 1));
		vcf.reset();
		vcfUp.reset();
		vcfDown.reset();
		env.reset();
		pitch = 0.f;
		tuning = kUnitCents[unit % kVoices] * (1.f / 1200.f);
		gateCv = 0.f;
		gate = false;
		tapOsc = tapOut = 0.f;
	}

	void setGate(bool on) {
		if (on != gate) {
			gate = on;
			env.gate(on);
		}
	}

	/** Restart the envelope of a voice that is given a new note. */
	void retrigger() {
		gate = true;
		env.gate(true);
	}

	bool silent() const {
		return !gate && env.idle() && gateCv < 1e-4f;
	}

	float process(const Common& c) {
		float e = env.process(c.rates);
		gateCv += ((gate ? 1.f : 0.f) - gateCv) * (gate ? c.gateAttack : c.gateRelease);
		if (silent() && envIn <= 0.f && !c.runAll) {
			// Nothing to hear: leave the oscillator and the filter where they are.
			gateCv = 0.f;
			tapOsc = tapOut = 0.f;
			return 0.f;
		}
		// The envelope of a cable goes where the envelope goes: the filter,
		// and the VCA when VCA MODE is on EG.
		if (envIn >= 0.f)
			e = envIn;

		float hz = kFreqC4 * std::exp2(clampf(pitch + tuning + vmPitch + c.pitchOffset, -6.f, 6.5f));
		Vco::Out o;
		vco.process(hz / c.sampleRate, c.width, o);
		float mix = o.saw * c.sawLevel + o.pulse * c.pulseLevel + o.sub1 * c.sub1Level + o.sub2 * c.sub2Level + c.noise;
		tapOsc = mix;
		mix += audioIn;

		float octaves = c.cutoff + c.envAmount * e + c.keyTrack * (pitch - kKbdPivot) + cutoffIn;
		float fc = kCutoffCentre * std::exp2(clampf(octaves, -7.f, 6.5f));
		fc = std::min(fc, 0.45f * c.sampleRate);
		float out;
		if (c.filter2x) {
			float a, b;
			vcfUp.process(mix, a, b);
			float g = std::tan(0.5f * kPi * fc / c.sampleRate);
			float ya = vcf.process(a, g, c.feedback);
			out = vcfDown.process(ya, vcf.process(b, g, c.feedback));
		}
		else
			out = vcf.process(mix, std::tan(kPi * fc / c.sampleRate), c.feedback);

		tapOut = out * (c.vcaGate ? gateCv : e) * level * vmGain;
		return tapOut;
	}
};

}  // namespace p6
