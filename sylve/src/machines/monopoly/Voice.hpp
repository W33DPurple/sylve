// The analog blocks of the Korg Mono/Poly (MP-4): the SSM2033 oscillator, the
// SSM2044 four-pole low-pass filter, the discrete envelope generators, the two
// modulation generators, the noise source and the amplifier. Free of
// <rack.hpp> so it can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name. The documents
// themselves are in ref/docs, what was read off the drawings is written down
// in ref/schematic_notes.md.
//   [SM] Korg, "Mono/Poly service manual" (MonoPoly_Service_Manual_hires.pdf;
//       the page numbers are the printed ones: specifications p.1, block
//       diagrams p.3-4, KLM-353 wheels and MG p.5, KLM-354 VCO p.6, KLM-355
//       VCF/VCA/EG new production p.8, adjustment procedure p.20-22, parts
//       list p.23).
//   [OM] Korg, "Mono/Poly owner's manual" (MonoPoly_Owners_Manual.pdf).
//   [DS33] Solid State Micro Technology, "SSM 2033 voltage controlled
//       oscillator", rev. 5/81 (SSM2033_datasheet.pdf).
//   [DS44] Solid State Micro Technology, "SSM 2044 4-pole voltage controlled
//       filter" (SSM2044_datasheet.pdf).
// "(calc)" marks a figure computed from component values read on [SM], and
// "(est.)" what comes from no document.
//
// Units. Pitch is in Rack volts: 1 V/oct, 0 V = C4 (261.63 Hz) with OCTAVE on
// 8'. On the machine the same note is the key Korg calls C3, 3.000 V at the
// key assigner [SM p.20, 2. 2)]: hardware volts = Rack volts + 3. Audio is
// counted in "VCO units": 1 is the peak of one waveform at the WAVEFORM
// switch, 2.5 V on the machine.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace monopoly {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
static constexpr int kVcos = 4;
/** The key CV of the machine for 0 V at V/OCT: see "Units" above. */
static constexpr float kHardwareVoltsAtC4 = 3.f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** 1 - exp(-1 / (tau * sampleRate)). */
inline float lagCoef(float tau, float sampleRate) {
	return tau * sampleRate > 1e-3f ? 1.f - std::exp(-1.f / (tau * sampleRate)) : 1.f;
}

// ---------------------------------------------------------------------------
// VCO (SSM2033, KLM-354)
// ---------------------------------------------------------------------------

// The chip makes a 10 V sawtooth, a 0 to 5 V triangle folded from it and a
// 6.5 V pulse [DS33 p.2]. At the WAVEFORM switch the sawtooth has been halved
// (R219, R220 7.5k) and the pulse taken to 12/15 (R211 3k, R212 12k): 5 V,
// 5 V and 5.2 V peak to peak [SM p.6] (calc).
static constexpr float kPulseLevel = 1.04f;
// The pulse comparator "has about 180 mV of built-in hysteresis" on a 10 V
// sawtooth [DS33 p.4]: 0.9 % of the cycle either side of the threshold.
static constexpr float kPulseHysteresis = 0.009f;
// PW: R53 3.6k from +15 V over VR4 10k, 0 to 11.03 V on a pin whose "control
// range is between 0 and 10 V" for 0 to 100 % [DS33 p.4] (calc). The square
// is a little under 5 and the pulse is gone above 9, as [OM] says.
static constexpr float kPwVoltsMax = 11.03f;
// PWM: the wiper of INTENSITY (VR3 10k behind R5 3k) goes through IC21 with
// R7 100k and R8 270k to -15 V: 1.37 times the wiper plus 5.56 V [SM p.6]
// (calc). The pulse rests at 55.6 % and modulation only widens it.
static constexpr float kPwmRestVolts = 5.56f, kPwmGain = 1.37f;
// What the three sources put on that wiper with INTENSITY at 10 (calc): the
// filter envelope, 0 to 5 V, and MG2, both through R5 3k into the 10k pot;
// MG1 through R163 22k as well.
static constexpr float kPwmFromEg = 0.769f, kPwmFromMg2 = 0.769f, kPwmFromMg1 = 0.286f;
// The selected waveform goes through C116 10 uF into R223 100k [SM p.6]: a
// high-pass at 0.16 Hz, which lets the slow shift of a modulated pulse through.
static constexpr float kCouplingHz = 0.159f;
// The gate of each VCO, a 2SK30A in series, driven from C117 0.68 uF: charged
// through R226 1k, emptied through R225 3.3k [SM p.6] (calc).
static constexpr float kGateOn = 0.00068f, kGateOff = 0.0022f;
// Each VCO is tuned to "0 cent" on a tuner [SM p.20, 3.]: the four are never
// exactly together. A spread inside one cent (est.).
static constexpr float kUnitCents[kVcos] = {0.f, 0.7f, -0.5f, 0.3f};
// Where the four oscillators are in their cycle at power-on (est.).
static constexpr float kStartPhase[kVcos] = {0.f, 0.11f, 0.29f, 0.46f};

/** Stretch tuning. The factory does not tune the VCOs straight: [SM p.20,
"3. PITCH adjustment (stretch tuning)"] asks for 0 cent on A#4 at 16' (and on
A#1 at 2', the same pitch), "-7 (-5 ~ -10)" on A#1 at 16', "+7 (+5 ~ +10)" on
A#4 at 2', and adds that A#3 and A#4 at 2' "should ideally be +4 cent and +7
cent". In frequency, with the A#4 of the machine at 16' being 466 Hz: straight
at 466 Hz, flat by 7 cents three octaves under, sharp by 4 cents two octaves
above and by 7 cents three octaves above; straight lines between those points.
`pitch` is in octaves from C4; the result is in octaves. */
inline float stretch(float pitch) {
	float x = pitch - 10.f / 12.f;  // octaves from 466 Hz
	float cents;
	if (x < 0.f)
		cents = 7.f / 3.f * x;
	else if (x < 2.f)
		cents = 2.f * x;
	else
		cents = 4.f + 3.f * (x - 2.f);
	return clampf(cents, -20.f, 20.f) * (1.f / 1200.f);
}

/** One-pole filter (trapezoidal). */
struct OnePole {
	float g = 0.f, z = 0.f;
	void set(float hz, float sampleRate) {
		float t = std::tan(kPi * clampf(hz / sampleRate, 1e-7f, 0.49f));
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

/** The SSM2033: a current charges a capacitor until a comparator empties it
(sawtooth), a folder makes the triangle from the sawtooth and a comparator the
pulse; a falling edge on the hard sync pin "forces an immediate discharge"
[DS33 p.4]. The triangle is taken to be at its peak when the sawtooth resets
(est.: the datasheet gives its levels, not its phase).

Steps and corners are band-limited with two-sample polynomials (polyBLEP and
polyBLAMP). A reset forced by another oscillator cannot be foreseen, so the
output is one sample late: each reset corrects the sample before it and the
one after. */
struct Vco {
	float phase = 0.f;   // 0 at the reset, 1 when the comparator fires
	bool high = true;    // the pulse comparator
	float cur[3] = {};   // triangle, sawtooth, pulse: the sample being built
	float prev[3] = {};  // the one before, still open to corrections

	struct Out {
		float tri, saw, pulse;
		bool wrapped;  // the comparator fired during this sample
		float wrapAt;  // when, from 0 (its start) to 1 (its end)
	};

	void reset(float startPhase) {
		phase = startPhase;
		high = true;
		for (int i = 0; i < 3; i++)
			cur[i] = prev[i] = 0.f;
	}

	static float triangle(float p) {
		return 2.f * std::fabs(2.f * p - 1.f) - 1.f;
	}

	/** A step of `h` on waveform `w`, `d` samples before the end of the
	sample. */
	void step(int w, float h, float d) {
		float e = 1.f - d;
		cur[w] -= h * 0.5f * e * e;
		prev[w] += h * 0.5f * d * d;
	}
	/** A change of slope of `m` per sample. */
	void corner(int w, float m, float d) {
		float e = 1.f - d;
		cur[w] += m * e * e * e * (1.f / 6.f);
		prev[w] += m * d * d * d * (1.f / 6.f);
	}

	/** `dt` is the frequency over the sample rate, `duty` the PW voltage over
	10 V, `syncAt` the moment of this sample (0..1) at which the master reset,
	or a negative number. */
	void process(float dt, float duty, float syncAt, Out& out) {
		dt = clampf(dt, 1e-7f, 0.45f);
		for (int i = 0; i < 3; i++) {
			prev[i] = cur[i];
			cur[i] = 0.f;
		}
		out.wrapped = false;
		out.wrapAt = 0.f;
		float fall = duty + kPulseHysteresis;
		bool canRise = duty - kPulseHysteresis > 0.f;

		float now = 0.f;  // time already spent in this sample
		for (int guard = 0; guard < 8 && now < 1.f; guard++) {
			// The next thing that happens: the comparator fires, the master
			// resets, the pulse falls, the triangle turns.
			float left = 1.f - now;
			float tWrap = (1.f - phase) / dt;
			float tSync = syncAt >= now ? syncAt - now : 2.f;
			float tFall = (high && fall >= phase && fall < 1.f) ? (fall - phase) / dt : 2.f;
			float tTurn = phase < 0.5f ? (0.5f - phase) / dt : 2.f;
			float t = std::min(std::min(tWrap, tSync), std::min(tFall, tTurn));
			if (t > left) {
				phase += dt * left;
				break;
			}
			now += t;
			float d = 1.f - now;
			if (t == tSync) {
				// Forced discharge, wherever the sawtooth is.
				float p = clampf(phase + dt * t, 0.f, 1.f);
				step(1, -2.f * p, d);
				step(0, 1.f - triangle(p), d);
				if (p >= 0.5f)
					corner(0, -8.f * dt, d);
				if (!high && canRise) {
					step(2, 2.f * kPulseLevel, d);
					high = true;
				}
				phase = 0.f;
				syncAt = -1.f;
			}
			else if (t == tWrap) {
				step(1, -2.f, d);
				corner(0, -8.f * dt, d);
				if (!high && canRise) {
					step(2, 2.f * kPulseLevel, d);
					high = true;
				}
				phase = 0.f;
				out.wrapped = true;
				out.wrapAt = now;
			}
			else if (t == tFall) {
				step(2, -2.f * kPulseLevel, d);
				high = false;
				phase = fall;
			}
			else {
				corner(0, 8.f * dt, d);
				phase = 0.5f;
			}
		}
		// The threshold moved under the sawtooth (PWM): the comparator follows.
		if (high && phase > fall + dt)
			high = false;
		else if (!high && phase < duty - kPulseHysteresis)
			high = true;

		cur[0] += triangle(phase);
		cur[1] += 2.f * phase - 1.f;
		cur[2] += high ? kPulseLevel : -kPulseLevel;
		out.tri = prev[0];
		out.saw = prev[1];
		out.pulse = prev[2];
	}
};

// ---------------------------------------------------------------------------
// Mixer (KLM-354)
// ---------------------------------------------------------------------------

// A passive mixer: each gated VCO reaches the wiper of its LEVEL pot (10k)
// through 10k (R139, R140, R146, R151); the top of the pot is the MIX bus, its
// foot the ground. The bus has R145 10k to ground and the noise through R148
// 4.7k [SM p.6]. The levels load one another: a VCO alone at 10 arrives at
// 0.123 of its height, four at 10 at 0.090 each (calc).
struct Mixer {
	float gain[kVcos] = {}, noiseGain = 0.f;

	/** Levels from 0 to 1. Seen from the bus, a channel is a source a / (1 + a)
	behind 10k (a / (1 + a) + 1 - a). A VCO whose gate is shut is cut off from
	its pot, which is then 10k to ground and nothing else: the VCOs that play
	are a little louder alone than together. */
	void set(const float* level, float noiseLevel, const bool* open) {
		float g[kVcos], e[kVcos];
		float sum = 1.f;  // R145, in units of 1 / 10k
		for (int i = 0; i < kVcos; i++) {
			float a = clampf(level[i], 0.f, 1.f);
			e[i] = open[i] ? a / (1.f + a) : 0.f;
			g[i] = open[i] ? 1.f / (e[i] + 1.f - a) : 1.f;
			sum += g[i];
		}
		float an = clampf(noiseLevel, 0.f, 1.f);
		float gn = 1.f / (0.47f + an * (1.f - an));
		sum += gn;
		for (int i = 0; i < kVcos; i++)
			gain[i] = e[i] * g[i] / sum;
		noiseGain = an * gn / sum;
	}
};

// White noise (MM5837 on the old boards, a transistor on the new ones).
// "Set NOISE LEVEL at 10 and confirm 3.0 ~ 5.0 Vp-p" at the output, where one
// triangle is 1.5 Vp-p [SM p.21, 5. and 4.]. Taking what a scope shows of
// noise as six times its RMS (est.), 4 Vp-p is 1.54 times the RMS of that
// triangle: this is the height of the source that gives it through the mixer
// and the filter at CUTOFF 10 (tests/test_monopoly.cpp measures it).
static constexpr float kNoiseSource = 1.39f;

struct Noise {
	uint32_t state = 0x2F6E2B1u;
	void reset() {
		state = 0x2F6E2B1u;
	}
	/** White, variance 1. */
	float process() {
		// Three uniform numbers: close enough to a bell.
		float sum = 0.f;
		for (int i = 0; i < 3; i++) {
			state ^= state << 13;
			state ^= state >> 17;
			state ^= state << 5;
			sum += (float) (state >> 8) * (1.f / 16777216.f);
		}
		return (sum - 1.5f) * 2.f;
	}
};

// ---------------------------------------------------------------------------
// VCF (SSM2044, KLM-355)
// ---------------------------------------------------------------------------

// CUTOFF. With RESONANCE and CUTOFF at 10 the filter must oscillate with a
// "cycle T = 140 usec" [SM p.21, 6. 2)]: 7.14 kHz at the top of the knob. The
// knob (VR1 10k between the rails) enters the summer IC9 through R78 330k
// against R80 287k, and IC9 reaches the control pin through R8 133k over R4
// 1k: +/-97 mV. The chip moves 1000:1 for +/-90 mV [DS44 p.3], 18.06 mV per
// octave: 0.413 octave per volt at the output of IC9, 10.78 octaves for the
// whole knob (calc), the "10 - 12 octave range" of [OM].
static constexpr float kCutoffTop = 7143.f, kCutoffRange = 10.78f;
static constexpr float kOctPerSummerVolt = 0.413f;
// EG INTENSITY: the envelope (0 to 5 V) and its inverse on the two ends of a
// centre-tapped pot (VR5), into the summer through R77 56k (calc): 10.6
// octaves either way.
static constexpr float kEgIntOctaves = 10.6f;
// KBD TRACK. IC9 takes 1.5 V from the key voltage (R81 1M to +15 V, R82 100k)
// and VR6 sends it to the summer through R79 56k: 2.12 octaves per octave at
// 10 (calc). The adjustment procedure measures less: with KBD TRACK at 10 the
// filter must go from 250 Hz on C3 to "1.1 cm +/-0.3 cm" at 1 ms a division
// on C4 [SM p.21, 9.], 909 Hz, 1.86 octaves. The measurement is followed. It
// is not the "0 - 150 %" of [SM p.1], nor the "1 for 1 at about 7" of [OM].
static constexpr float kKbdTrackMax = 1.86f;
// The pivot: 1.5 V on the machine, the F# under its lowest C.
static constexpr float kKbdPivot = 1.5f - kHardwareVoltsAtC4;
// VCF fcM IN: R102 10k, a follower, R74 49.9k into the summer (calc).
static constexpr float kFcmOctPerVolt = 287.f / 49.9f * kOctPerSummerVolt;
// RESONANCE: VR2 10k under R34 1k from +15 V, 0 to 13.6 V, into the Q pin
// through the trimmer VR3 and R2 4.7k [SM p.8]. The pin is a diode drop in
// series with 900 ohms and the filter oscillates at 425 uA [DS44 p.2, p.3]:
// nothing under 0.7 V, then a feedback proportional to what is left.
static constexpr float kQPotVolts = 13.64f, kQPinVolts = 0.7f;
// "Confirm that oscillation begins when RESONANCE is turned up to 7 or above"
// [SM p.21, 6. 2)]; [OM] says 8 in its German and French columns. 7.2 (est.,
// inside what the two say).
static constexpr float kResonanceOscKnob = 0.72f;
// The signal: the mixer through R1 33k over R3 200 ohms, 1 / 166, into a pair
// without emitter resistors, i = tanh(v / 2 VT), 2 VT = 52 mV. One VCO unit on
// the bus (2.5 V) is 15.1 mV at the pin, 0.29 times 2 VT; a VCO alone at 10 is
// 0.036 (calc). The Mono/Poly drives the chip fifteen times more gently than
// the Polysix does: its filter stays clean until the resonance is up.
static constexpr float kMixToPin = 2.5f / 166.f / 0.052f;
// Raising RESONANCE does not thin the sound as much as it does on a bare
// four-pole filter: a second pair (Q10, fed from the RESONANCE pot through
// VR4) brings level back, and [SM p.21, 7.] wants 1 - 1.5 Vp-p at RESO 0 and
// 1.5 - 2.0 Vp-p at RESO 5 for the same square, ringing included. The drawing
// was not followed part by part: the input is raised by 1 + 0.5 x feedback,
// which gives that ratio of 1.4 between the two (est.).
static constexpr float kResonanceMakeup = 0.5f;
// How soon the feedback itself flattens, which sets the height of the
// oscillation. The same procedure asks for 7 to 11 Vp-p of oscillation at the
// output where one triangle is 1.5 Vp-p. Set, with build/tools/calib, for five
// times the triangle, the low side of that window (the high side would be
// +/-16 V in Rack).
static constexpr float kQCellDrive = 6.6f;
// The output of the chip is a current of +/-400 uA at most [DS44 p.2],
// reached when the input is at its +/-50 mV: straight up to 0.97 times 2 VT,
// then flat, with a rounded corner (est.; same reading as POLYSIX).
static constexpr float kOutputClip = 0.97f, kOutputKnee = 0.15f;

/** Feedback of the filter for a RESONANCE knob (0..1): 4 is where it
oscillates. */
inline float filterFeedback(float knob) {
	float volts = kQPotVolts * clampf(knob, 0.f, 1.f) - kQPinVolts;
	return volts > 0.f ? 4.f * volts / (kQPotVolts * kResonanceOscKnob - kQPinVolts) : 0.f;
}

/** Cutoff of the knob alone, in Hz. */
inline float cutoffHz(float knob) {
	return kCutoffTop * std::exp2(kCutoffRange * (clampf(knob, 0.f, 1.f) - 1.f));
}

/** The SSM2044: four transconductance stages in a row, the output fed back
to the input pair through a current-controlled cell. Taken from this repo,
POLYSIX/src/dsp/Voice.hpp (struct Ssm2044, same licence), with the levels of
the Mono/Poly: see that file for the derivation from the patent of the chip.
Zero-delay feedback, the loop solved by a guarded Newton iteration. Signals
are in units of 2 VT at the input pins. */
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
	static float clip(float w) {
		float m = std::fabs(w);
		if (m <= kOutputClip - kOutputKnee)
			return w;
		float over = std::min(m, kOutputClip + kOutputKnee) - (kOutputClip - kOutputKnee);
		float y = kOutputClip - kOutputKnee + over - over * over * (0.25f / kOutputKnee);
		return w < 0.f ? -y : y;
	}

	/** `g` is tan(pi * fc / sampleRate), `k` the feedback (4 = oscillation). */
	float process(float x, float g, float k) {
		const float drive = kQCellDrive;
		float b = 1.f / (1.f + g);
		float a = g * b;
		float s3 = b * (a * a * z1 + a * z2 + z3);
		float ga3 = g * a * a * a;
		float q = k * (1.f / drive);

		// w + g sat(w) = g (a^3 sat(x - q sat(drive w)) + s3) + z4.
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
		v = g * (y3 - sat(w));
		float w4 = v + z4;
		z4 = w4 + v;
		return clip(w4);
	}
};

// ---------------------------------------------------------------------------
// EG (CD4007 and TL072, KLM-355)
// ---------------------------------------------------------------------------

// The brief expected SSM2056 chips: the Mono/Poly has none ([SM p.23] lists
// SSM2033 x4, SSM2044 x1, HD14007UBP x2). Each envelope is one 6.8 uF
// capacitor (C23, C25) behind the analog switches of a 4007, read by a TL072:
// charged through the ATTACK pot (VR7, VR13, 2M A) from an emitter follower,
// emptied towards the SUSTAIN voltage through DECAY (1M A) and to ground
// through RELEASE (1M A). A comparator ends the attack when the output passes
// +5 V [SM p.8]. Three exponentials, each with the time constant R x C.
static constexpr float kEgFarads = 6.8e-6f;
static constexpr float kAttackPotOhms = 2e6f, kDecayPotOhms = 1e6f;
// [SM p.22, 10.] gives the times: attack "2.4 msec" at 3 and "13 sec" at 10,
// decay "10 msec" and "25 sec", release "10.2 msec" and "25 sec". 25 s for
// 1M x 6.8 uF is 3.7 time constants: that is what the procedure calls the end
// of a decay, and 10 ms is then 2.7 ms, 400 ohms. So at 3 the pots are still
// at nothing and what is left is the switch and the small series resistors
// (R21, R28 100 ohms, R47, R73 470 ohms); the attack has the switch alone,
// which the 2.4 ms put near 300 ohms:
static constexpr float kEgFixedOhms = 400.f, kEgAttackFixedOhms = 300.f;
// The curve of the pots between those two points is not documented. An
// exponential taper through them (est.): 6.3 decades over the whole travel.
// Everything under 3 is a few milliseconds, half of the range is in the last
// two numbers.
static constexpr float kEgPotDecades = 6.3f;
// The attack aims above the +5 V at which it is cut. The emitter follower
// stands near 8.9 V (R16 4.7k, R17 8.2k, one diode drop) (calc); 1.66 times
// the peak makes the 13 s of the procedure with the 2M pot (est.). The time to
// the peak is then 0.92 time constant.
static constexpr float kAttackTarget = 1.66f;

/** Time constant, in seconds, of one stage for a knob from 0 to 1. */
inline float egTau(float knob, float potOhms) {
	float pot = potOhms * std::pow(10.f, -kEgPotDecades * (1.f - clampf(knob, 0.f, 1.f)));
	return kEgFarads * ((potOhms > kDecayPotOhms ? kEgAttackFixedOhms : kEgFixedOhms) + pot);
}
/** Time from zero to the peak, for the ATTACK knob. */
inline float attackSeconds(float knob) {
	return egTau(knob, kAttackPotOhms) * std::log(kAttackTarget / (kAttackTarget - 1.f));
}
inline float decayTau(float knob) {
	return egTau(knob, kDecayPotOhms);
}

struct Eg {
	float level = 0.f;  // 0..1, 0 to +5 V
	bool attacking = false;

	void reset() {
		level = 0.f;
		attacking = false;
	}
	/** A new attack, from wherever the capacitor is. */
	void trigger() {
		attacking = true;
	}
	/** The three coefficients are lagCoef() of the time constants. */
	float process(bool gate, float attack, float decay, float release, float sustain) {
		if (!gate) {
			attacking = false;
			level -= level * release;
		}
		else if (attacking) {
			level += (kAttackTarget - level) * attack;
			if (level >= 1.f) {
				level = 1.f;
				attacking = false;
			}
		}
		else
			level += (sustain - level) * decay;
		return level;
	}
};

// ---------------------------------------------------------------------------
// MG1, MG2 (KLM-353)
// ---------------------------------------------------------------------------

// MG1: an integrator (IC4, C6 0.1 uF, R45/R46 510k) inside a Schmitt trigger
// (R28 20k, R24 100k). With the op-amp at +/-13.5 V (est.) the triangle is
// +/-2.7 V. The SPEED pot (VR6 10k, R23 2.2k above, R31 47 ohms under) sets
// the voltage that is integrated: a linear law from 0.094 to 20.1 Hz (calc),
// the "below 0.1 Hz to above 20 Hz" of [SM p.1].
static constexpr float kMgVolts = 2.7f;
static constexpr float kMg1Max = 20.1f, kMg1Min = 0.094f;
// MG2: the same with VR7 1M over R40 2.2k, a triangle between 0.67 and 5.53 V
// (calc). "Below 0.1 Hz to above 30 Hz" [SM p.1]; the ratio of the pot is 455.
static constexpr float kMg2Max = 30.f, kMg2Min = 0.066f;
static constexpr float kMg2Low = 0.67f, kMg2High = 5.53f;

inline float mg1Hz(float knob) {
	return kMg1Min + (kMg1Max - kMg1Min) * clampf(knob, 0.f, 1.f);
}
inline float mg2Hz(float knob) {
	return kMg2Min + (kMg2Max - kMg2Min) * clampf(knob, 0.f, 1.f);
}

enum Mg1Wave { MG_TRIANGLE, MG_SAW_DOWN, MG_SAW_UP, MG_SQUARE };

/** MG1. For the two sawtooths a FET (F1, F2) shorts the integrator resistor
in one direction: that slope takes no time, and the sawtooth runs twice as
fast as the triangle at the same SPEED (calc). The square is the Schmitt
trigger itself, divided to the height of the triangle (R25 39k, R21 10k, the
values of the new production). The order of the two sawtooths on the selector
is read from the panel drawing of [OM] (est.). */
struct Mg1 {
	float phase = 0.f;
	/** Output in volts, +/-2.7. */
	float process(float hz, int wave, float sampleTime) {
		bool saw = wave == MG_SAW_DOWN || wave == MG_SAW_UP;
		phase += hz * (saw ? 2.f : 1.f) * sampleTime;
		if (phase >= 1.f)
			phase -= std::floor(phase);
		float v;
		switch (wave) {
			case MG_SAW_DOWN: v = 1.f - 2.f * phase; break;
			case MG_SAW_UP: v = 2.f * phase - 1.f; break;
			case MG_SQUARE: v = phase < 0.5f ? 1.f : -1.f; break;
			default: v = 1.f - 4.f * std::fabs(phase - 0.5f); break;
		}
		return kMgVolts * v;
	}
};

/** MG2: a triangle, and the clock of the arpeggiator. "ARPEGGIO RESET"
empties its capacitor (Q2 across C5): it starts again from the bottom. */
struct Mg2 {
	float phase = 0.f;
	void restart() {
		phase = 0.f;
	}
	/** True when a new cycle starts. `volts` is the triangle. */
	bool process(float hz, float sampleTime, float& volts) {
		phase += hz * sampleTime;
		bool wrapped = phase >= 1.f;
		if (wrapped)
			phase -= std::floor(phase);
		volts = kMg2Low + (kMg2High - kMg2Low) * (1.f - 2.f * std::fabs(phase - 0.5f));
		return wrapped;
	}
};

// ---------------------------------------------------------------------------
// VCA and output (KLM-355, KLM-353)
// ---------------------------------------------------------------------------

// The VCA is a transistor pair (Q11, 2SC1583) fed from R43 470 ohms over R44
// 33 ohms: again tanh(v / 2 VT). [SM p.21, 7.] sets the oscillation of the
// filter to "60 mVp-p across R44", 0.58 times 2 VT, which the pair rounds a
// little; one VCO is six times lower and passes straight. In the units of the
// filter above:
static constexpr float kVcaDrive = 2.43f;
// Rack level. On the machine a VCO alone is 1.5 Vp-p at the output [SM p.21,
// 4.]. Here it is +/-2.2 V, so that the four of them in unison, the blank
// panel, stay around +/-5 V.
static constexpr float kOutVolts = 2.2f / 0.0865f;
// The output capacitor, C29 10 uF, into the VOLUME pot, 10k (calc).
static constexpr float kOutputHighpassHz = 1.6f;
// OUTPUT switch: HIGH, or LOW through R1 10k over R6 1k [SM p.5] (calc).
static constexpr float kOutputLow = 1.f / 11.f;

/** Half-band low-pass for the two-times oversampling of the oscillators and
of the filter: a windowed sinc of 31 taps. */
struct Decimator {
	static constexpr int kTaps = 31;
	float h[kTaps];
	float buf[32] = {};
	int pos = 0;

	Decimator() {
		const int mid = kTaps / 2;
		float sum = 0.f;
		for (int i = 0; i < kTaps; i++) {
			int n = i - mid;
			float sinc = n == 0 ? 0.5f : std::sin(0.5f * kPi * n) / (kPi * n);
			float x = 2.f * kPi * i / (kTaps - 1);
			float window = 0.42f - 0.5f * std::cos(x) + 0.08f * std::cos(2.f * x);
			h[i] = sinc * window;
			sum += h[i];
		}
		for (int i = 0; i < kTaps; i++)
			h[i] /= sum;
	}
	void reset() {
		for (float& b : buf)
			b = 0.f;
	}
	void push(float x) {
		buf[pos] = x;
		pos = (pos + 1) & 31;
	}
	float out() const {
		float y = 0.f;
		for (int i = 0; i < kTaps; i++)
			y += h[i] * buf[(pos - 1 - i) & 31];
		return y;
	}
};

}  // namespace monopoly
