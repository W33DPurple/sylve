// The Lead 2 voice: two oscillators (with sync, ring modulation, FM and noise),
// the multi-mode filter, the amplifier, two ADSR envelopes and the modulation
// envelope. Free of <rack.hpp> so it can be rendered and tested with the host
// compiler.
//
// The Nord Lead 2 is a closed digital instrument: there is no schematic of its
// sound engine and its firmware is not used here. This is a reconstruction
// from the owner's manual and from what has been published about the machine.
// What a source states is quoted with its short name; whatever had to be
// chosen without one is marked "(est.)".
//
//   [Manual] Clavia, Nord Lead 2 Owner's Manual, software version 1.0x, 1997:
//       ref/Nord_Lead_2_User_Manual_v1.0.pdf (what every control does, the
//       patch format p.98, the drawings of the panel and of the envelopes)
//   [NM] Clavia, Nord Modular Owner's Manual v3.0: ref/Nord_Modular_User_Manual_v3.0.pdf.
//       Another instrument, by the same makers a year later, on the same DSP
//       family; its manual prints the ranges that the Lead 2 manual leaves
//       out (envelopes 0.5 ms to 45 s, filters and LFOs one semitone a step,
//       audio at 96 kHz and control signals at 24 kHz). Used as the model for
//       laws that are otherwise unknown: always "(est., after [NM])".
//   [TUS] The Usual Suspects, "NodalRed2x (Nord Lead 2X) Technical
//       Information": ref/theusualsuspects_nodalred2x_technical.txt (two
//       DSP56362 at 98.2 kHz, knobs read as 8-bit positions)
//   [GM] gearmulator, doc/n2x_firmware_sysex_analysis.md and
//       parameterDescriptions_n2x.json, in ref/ (ranges and defaults of the 66
//       parameters of a sound, master tune of +/-99 cents)
//   [SOS95] Sound On Sound, May 1995, review of the Nord Lead:
//       ref/sos_review_nord_lead_1995.txt (the filter rings but cannot
//       self-oscillate; unison is detuned copies spread in stereo; one LFO
//       for all the voices)
//   [SOS97] Sound On Sound, Sept. 1997, review of the Nord Lead 2:
//       ref/sos_review_nord_lead_2_1997.txt (clean oscillators; resonance at
//       maximum "robs" the bass except in the notch mode; the distortion
//       "sounds a little like filter overload")
//   [Solaris] Don Solaris, "Nord Lead 2X vs Nord Lead 3 sonic differences and
//       audio tests": ref/donsolaris_tag_nord_lead_2.txt (rising sawtooth with
//       harmonics up to 22 kHz and beyond, white noise, a resonance that adds
//       harmonics of its own, punchy envelopes)
//   [Zavalishin] Vadim Zavalishin, "The Art of VA Filter Design" (trapezoidal
//       state-variable filter solved without a one-sample delay)
//
// Voltages follow the Rack conventions: pitch is 1 V/oct with 0 V = C4. The
// voice itself works in units: +/-1 is one oscillator at full level.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lead2 {

static constexpr float kPi = 3.14159265358979f;
// "00 is normal 440Hz tuning" [Manual p.59]: A4 = 440 Hz, C4 = 261.63 Hz.
static constexpr float kFreqC4 = 261.6256f;
// "16 voices" [Manual, panel].
static constexpr int kVoices = 16;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// --- The knobs of a sound ----------------------------------------------------
// The 25 continuous parameters of a patch, in the order of the patch dump
// [Manual p.98, GM]. Each is kept as the travel of its knob, 0..1 (the machine
// stores 0..127); these are also the 25 parameters that velocity or the
// modulation wheel can morph [Manual p.25-28].
enum Knob {
	K_SEMI,     // OSC 2 semitones, -60..+60: 0.5 is 0
	K_FINE,     // OSC 2 fine tune: 0.5 is 0
	K_MIX,      // 0 is OSC 1 alone, 1 is OSC 2 alone
	K_CUTOFF,
	K_RES,
	K_ENV_AMT,
	K_PW,
	K_FM,
	K_F_ATTACK,
	K_F_DECAY,
	K_F_SUSTAIN,
	K_F_RELEASE,
	K_A_ATTACK,
	K_A_DECAY,
	K_A_SUSTAIN,
	K_A_RELEASE,
	K_PORTAMENTO,
	K_GAIN,
	K_M_ATTACK,
	K_M_DECAY,
	K_M_AMOUNT, // bipolar: 0.5 is 0
	K_L1_RATE,
	K_L1_AMOUNT,
	K_L2_RATE,
	K_L2_AMOUNT, // LFO 2 amount, or the range of the arpeggio
	K_COUNT
};

// --- Oscillators -------------------------------------------------------------
// OSC 1: sine, triangle, sawtooth, pulse. OSC 2: triangle, sawtooth, pulse,
// noise [Manual p.37-38]. "The oscillators are clean and clear, with little
// evidence of the random fluctuations to which analogue oscillators are
// susceptible" [SOS97]: no drift, no jitter.
enum Shape { SINE, TRIANGLE, SAW, PULSE, NOISE };
// The sawtooth rises and drops, as drawn on the panel [Manual p.37, Solaris].
// Its harmonics reach the top of the audio band [Solaris]: the engine runs
// near the 98.2 kHz of the machine [TUS] (see Lead.hpp) and each edge is
// rounded over two samples there, which is not how the machine does it
// (unknown) but leaves the audio band as full.
//
// OSC 2 semitones: "from 5 octaves below Oscillator 1, to 5 octaves above" in
// semitone steps [Manual p.38].
static constexpr float kSemitoneRange = 120.f;
// Fine tune "operates within one semitone" [Manual p.39]: half a semitone
// each side (est.).
static constexpr float kFineSemitones = 0.5f;
// Without keyboard tracking "Oscillator 2 will always play the same pitch"
// [Manual p.39]: the pitch it has on middle C (est.).
static constexpr float kFixedPitchVolts = 0.f;
// Pulse width: "all the way to the left you get a perfect square wave", then
// "progressively thinner" [Manual p.41]. The width at the other end is not
// given: 1 % (est.). LFO 1 and the modulation envelope move it "relative to
// the Pulse Width setting" [Manual p.48].
static constexpr float kPulseSpan = 0.49f;
// FM: "classic deep linear FM as used in pure FM-based synthesizers", OSC 1
// the carrier and OSC 2 the modulator [Manual p.39]. Done here the way those
// synthesizers do it, as a modulation of the carrier's phase; the depth at the
// top of the knob is not documented: two cycles each way, an index of 12.6
// (est.).
static constexpr float kFmCycles = 2.f;
// Ring modulation on: "the FM Amount knob works as a Tune knob with a range
// of roughly one octave" [Manual p.40]. What it tunes is not said; OSC 2,
// upwards (est.).
static constexpr float kRingTuneSemitones = 12.f;
// Noise colour, on the semitones knob: "the further you turn the knob
// clockwise, the brighter the noise will be. All the way to the right, its
// frequency characteristics is very close to that of white noise" [Manual
// p.38]. A one-pole lowpass whose corner moves an octave per octave of the
// knob and ends at 20 kHz (est.).
static constexpr float kNoiseTopHz = 20000.f;
// With sync, the noise restarts at each period of OSC 1 and the knob selects a
// waveform "in steps that correspond to the octave markings" [Manual p.38].
static constexpr uint32_t kNoiseSeed = 0x2F6E2B1u;

/** Residual of a band-limited unit step, two samples wide: `t` is the time
since the step, in samples, between -1 and 1. */
inline float blep(float t) {
	if (t >= 0.f) {
		float u = 1.f - t;
		return -0.5f * u * u;
	}
	float u = 1.f + t;
	return 0.5f * u * u;
}

/** The same for a corner: a slope that changes by one unit per sample. */
inline float blamp(float t) {
	float u = 1.f - std::fabs(t);
	return u * u * u * (1.f / 6.f);
}

/** A waveform at phase p (0..1), as drawn: no rounding of its edges. The
pulse has no DC, whatever its width (est.: a pulse made of two sawtooths). */
inline float naive(int shape, float p, float width) {
	switch (shape) {
		case SINE: return std::sin(2.f * kPi * p);
		case TRIANGLE: return 1.f - 4.f * std::fabs(p - 0.5f);
		case SAW: return 2.f * p - 1.f;
		default: return (p < width ? 2.f : 0.f) - 2.f * width;
	}
}

/** The same, each edge and corner rounded for an oscillator that moves by
`inc` per sample. Outside 0 < inc < 0.5 (deep FM running backwards or very
fast) the waveform is left as it is. */
inline float shaped(int shape, float p, float inc, float width) {
	float y = naive(shape, p, width);
	if (!(inc > 0.f && inc < 0.5f))
		return y;
	switch (shape) {
		case SAW:
			if (p < inc)
				y -= 2.f * blep(p / inc);
			else if (p > 1.f - inc)
				y -= 2.f * blep((p - 1.f) / inc);
			break;
		case PULSE: {
			if (p < inc)
				y += 2.f * blep(p / inc);
			else if (p > 1.f - inc)
				y += 2.f * blep((p - 1.f) / inc);
			float q = p - width;
			if (q > 0.5f)
				q -= 1.f;
			else if (q < -0.5f)
				q += 1.f;
			if (std::fabs(q) < inc)
				y -= 2.f * blep(q / inc);
			break;
		}
		case TRIANGLE: {
			// The slope goes from -4 to +4 at 0 and back at 0.5.
			float q = p > 0.5f ? p - 1.f : p;
			if (std::fabs(q) < inc)
				y += 8.f * inc * blamp(q / inc);
			q = p - 0.5f;
			if (std::fabs(q) < inc)
				y -= 8.f * inc * blamp(q / inc);
			break;
		}
		default:
			break;
	}
	return y;
}

/** White noise (xorshift), -1..1. */
struct Noise {
	uint32_t state = kNoiseSeed;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

// --- Filter ------------------------------------------------------------------
// Five types [Manual p.43-44]:
//   LP 12 dB   "a gentle roll-off curve (12dB=2poles)"
//   LP 24 dB   "the classic synth filter [...] (24db=4 poles)"
//   HP 24 dB   "the filter has a rather steep curve"
//   BP         "each slope in this filter has a 12dB (2-pole) roll-off"
//   Notch+LP   a notch "combined with a 12dB Lowpass filter", drawn with the
//              notch just under the cutoff frequency
// How the machine builds them is not documented. All five come out of two
// two-pole state-variable sections in a row (est.), the first of which carries
// the resonance:
//   LP 12      lowpass of the first
//   LP 24      lowpass, then lowpass
//   HP 24      highpass, then highpass
//   BP         bandpass, then bandpass
//   Notch+LP   lowpass (with the resonance), then a notch a little lower
enum FilterType { LP12, LP24, HP24, BP, NOTCH_LP };

// Frequency. The manual gives no figure. On the filters of [NM p.138-141] the
// knob moves the cutoff by one semitone a step, 127 steps from E-1 to B9,
// 10 Hz to 15.8 kHz, and on the Lead 2 "the cutoff frequency knob sweeps
// evenly" [SOS97]: one semitone a step here too, and one octave higher (est.,
// after [NM]): E0 to B10, 20.6 Hz to 31.6 kHz, 831 Hz at 12 o'clock. The octave
// is added because an open Nord Lead 2X filter lets the whole audio band
// through, harmonics at 20 kHz included [Solaris]; with the top at 15.8 kHz
// the 24 dB type would take 13 dB off them, with this one 1 dB.
static constexpr float kCutoffSteps = 127.f;
static constexpr float kCutoffBottomHz = 20.6017f;
/** Cutoff frequency for a position in semitone steps, 0..127. */
inline float cutoffHz(float steps) {
	return kCutoffBottomHz * std::exp2(steps * (1.f / 12.f));
}
// The envelope, the LFOs, the wheel and the keyboard add to the knob, and the
// sum stops at the top of the knob: "if the Filter Frequency knob is already
// turned fully right, the Envelope Amount setting has no effect at all, since
// the filter is already fully open" [Manual p.46, and p.54 for the wheel].
// Envelope amount at full: the whole travel of the Frequency knob (est.).
static constexpr float kEnvAmountSteps = 127.f;
// Keyboard tracking: off, 1/3, 2/3, full [Manual p.46]; full is a semitone per
// key. The key where the knob reads true is middle C (est.).

// Resonance. "Whilst it will ring convincingly at maximum resonance, you
// cannot persuade it to self-oscillate" [SOS95]: the first section goes from
// flat (Q 0.707, no peak at all) to a Q of 20 (est.), never further.
static constexpr float kQMin = 0.70711f, kQMax = 20.f;
inline float resonanceQ(float res) {
	return kQMin * std::pow(kQMax / kQMin, clampf(res, 0.f, 1.f));
}
// The second section has no resonance of its own: it stays flat (est.). The
// 24 dB types are then 6 dB down at the cutoff frequency, the 12 dB one 3 dB.
static constexpr float kSecondQ = 0.70711f;
// "Turning resonance to maximum robs a little too much bass end for my taste
// but the notch filter is a pleasing exception" [SOS97]. The filters of [NM
// p.138] have this as a switch, "GC": "it will lower the gain of the signal
// inside the filter if the resonance is increased". Here the input of the
// lowpass and highpass types goes down to -8 dB at full resonance (est.); the
// notch type is left alone; the bandpass keeps its peak at the level of the
// input, so that "when you raise the Resonance, the band where frequencies are
// let through will become narrower" [Manual p.45].
static constexpr float kResonanceLoss = 1.5f;
inline float resonanceGain(int type, float res) {
	return type == NOTCH_LP || type == BP ? 1.f : 1.f / (1.f + kResonanceLoss * clampf(res, 0.f, 1.f));
}
// The notch of Notch+LP sits under the cutoff frequency and is narrow, as
// drawn [Manual p.44]: 0.8 times the frequency, Q 3 (est., from the drawing).
static constexpr float kNotchRatio = 0.8f, kNotchQ = 3.f;

// Level and overload. A fixed-point filter has a ceiling. One oscillator is
// put 12 dB under it (est.); what goes over is bent, softly from 3/4 of the
// ceiling. With a high resonance the peak gets there, which is one way to read
// "the NL2X generates extra filter harmonics instead of just outputting a
// simple sine wave" [Solaris].
static constexpr float kFilterLevel = 0.25f;
static constexpr float kSatKnee = 0.75f;
// DISTORTION: "the sound is slightly distorted, which adds some harmonics and
// creates a rawer, more screaming sound" [Manual p.47], "a preset dirtiness
// which sounds a little like filter overload" [SOS97]. Taken at its word: the
// signal enters the filter 12 dB hotter, at the ceiling, and comes out 12 dB
// lower (est.).
static constexpr float kDistortionGain = 4.f;

/** The ceiling of the filter: straight up to kSatKnee, then a knee that ends
at 1. */
inline float saturate(float x) {
	float a = std::fabs(x);
	if (a <= kSatKnee)
		return x;
	float y = kSatKnee + (1.f - kSatKnee) * std::tanh((a - kSatKnee) / (1.f - kSatKnee));
	return x < 0.f ? -y : y;
}

/** A two-pole state-variable section, trapezoidal integrators, solved without
delay [Zavalishin]. `g` is tan(pi f / rate), `twoR` is 1 / Q and `d` is
1 / (1 + twoR g + g g). */
struct Svf {
	float s1 = 0.f, s2 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f;

	void reset() {
		s1 = s2 = lp = bp = hp = 0.f;
	}

	void process(float x, float g, float twoR, float d) {
		hp = (x - (twoR + g) * s1 - s2) * d;
		float v = g * hp;
		bp = v + s1;
		s1 = bp + v;
		v = g * bp;
		lp = v + s2;
		s2 = lp + v;
		if (!std::isfinite(s1) || !std::isfinite(s2))
			reset();
	}
};

/** The filter: the two sections and what joins them for each type. Works on
the scale where 1 is the ceiling. */
struct Filter {
	Svf a, b;
	int type = LP24;
	float g = 0.f, twoR = 2.f, d = 1.f;       // first section
	float g2 = 0.f, twoR2 = 2.f, d2 = 1.f;    // second section

	void reset() {
		a.reset();
		b.reset();
	}

	/** `hz` is the cutoff frequency, `q` the Q of the first section. */
	void set(int newType, float hz, float q, float rate) {
		type = newType;
		g = std::tan(kPi * clampf(hz / rate, 1e-5f, 0.45f));
		twoR = 1.f / q;
		d = 1.f / (1.f + twoR * g + g * g);
		if (type == NOTCH_LP) {
			g2 = std::tan(kPi * clampf(kNotchRatio * hz / rate, 1e-5f, 0.45f));
			twoR2 = 1.f / kNotchQ;
		}
		else {
			g2 = g;
			twoR2 = 1.f / kSecondQ;
		}
		d2 = 1.f / (1.f + twoR2 * g2 + g2 * g2);
	}

	float process(float x) {
		a.process(saturate(x), g, twoR, d);
		switch (type) {
			case LP12:
				return saturate(a.lp);
			case LP24:
				b.process(saturate(a.lp), g2, twoR2, d2);
				return b.lp;
			case HP24:
				b.process(saturate(a.hp), g2, twoR2, d2);
				return b.hp;
			case BP:
				b.process(saturate(a.bp * twoR), g2, twoR2, d2);
				return b.bp * twoR2;
			default:
				b.process(saturate(a.lp), g2, twoR2, d2);
				return b.lp + b.hp;
		}
	}
};

// --- Envelopes ---------------------------------------------------------------
// Times. "If the knob is turned fully counter-clockwise, the Attack is
// instantaneous. If the knob is turned all the way to the right, it lasts many
// seconds" [Manual p.42]; no figure. Every envelope stage of [NM p.130-134]
// goes from 0.5 ms to 45 s: the same here, each step of the knob multiplying
// the time by the same factor (est., after [NM]).
static constexpr float kEnvShortest = 0.0005f, kEnvLongest = 45.f;
/** Time of an envelope stage for a position of its knob. */
inline float envSeconds(float x) {
	return kEnvShortest * std::pow(kEnvLongest / kEnvShortest, clampf(x, 0.f, 1.f));
}
// Shapes, as the manual draws them [p.41, p.51]: the attack bends over like
// the charge of a capacitor and is cut at the top; decay and release fall as
// exponentials. From the drawing, the attack is at 70 % of the top after half
// its time: it aims at 1.25 times the top and takes 1.61 time constants
// (est., from the drawing).
static constexpr float kAttackTarget = 1.25f;
// The time of a decay or of a release is taken as the time to fall by 60 dB,
// 6.9 time constants (est.).
static constexpr float kFallTimeConstants = 6.9078f;
// Under -100 dB a release is over and the voice is free.
static constexpr float kEnvFloor = 1e-5f;

/** What one sample does to a stage that lasts `seconds`: 1 - exp(-dt / tau),
through expm1 so that the longest stages keep their time. */
inline float attackCoef(float seconds, float dt) {
	static const float constants = std::log(kAttackTarget / (kAttackTarget - 1.f));
	return -std::expm1(-dt * constants / seconds);
}
inline float fallCoef(float seconds, float dt) {
	return -std::expm1(-dt * kFallTimeConstants / seconds);
}

/** The ADSR of the amplifier and of the filter. A new attack starts from the
level where the envelope is: only of the modulation envelope does the manual
say that "it will start over from zero each time you press a new key" [p.52]. */
struct Adsr {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	// In double precision: the longest stages move it by less than a float
	// can tell at each sample.
	double level = 0.0;
	int stage = IDLE;
	float attack = 1.f, decay = 1.f, release = 1.f;  // coefficients
	float sustain = 1.f;

	void reset() {
		level = 0.0;
		stage = IDLE;
	}
	void gateOn() {
		stage = ATTACK;
	}
	void gateOff() {
		if (stage != IDLE)
			stage = RELEASE;
	}

	float process() {
		switch (stage) {
			case ATTACK:
				level += (kAttackTarget - level) * attack;
				if (level >= 1.0) {
					level = 1.0;
					stage = DECAY;
				}
				break;
			case DECAY:
				level += (sustain - level) * decay;
				break;
			case RELEASE:
				level -= level * release;
				if (level < kEnvFloor) {
					level = 0.0;
					stage = IDLE;
				}
				break;
			default:
				break;
		}
		return (float) level;
	}
};

/** The modulation envelope: attack, then decay to zero, whatever the key does
after it has started (est.). "It will start over from zero each time you press
a new key, regardless of which value it had when you released the key"
[Manual p.52]. */
struct AdEnv {
	enum Stage { IDLE, ATTACK, DECAY };
	double level = 0.0;
	int stage = IDLE;
	float attack = 1.f, decay = 1.f;

	void reset() {
		level = 0.0;
		stage = IDLE;
	}
	void trigger() {
		level = 0.0;
		stage = ATTACK;
	}

	float process() {
		if (stage == ATTACK) {
			level += (kAttackTarget - level) * attack;
			if (level >= 1.0) {
				level = 1.0;
				stage = DECAY;
			}
		}
		else if (stage == DECAY) {
			level -= level * decay;
			if (level < kEnvFloor) {
				level = 0.0;
				stage = IDLE;
			}
		}
		return (float) level;
	}
};

// --- Modulation depths ---------------------------------------------------------
// None of these is documented: the manual only says what goes where.
// LFO to pitch: the square of the amount, two octaves each way at full (est.).
static constexpr float kLfoPitchSemitones = 24.f;
inline float lfoPitchSemitones(float amount) {
	return kLfoPitchSemitones * amount * amount;
}
// LFO to the filter: five octaves each way at full (est.). With the cutoff at
// 9 o'clock and a sawtooth at full amount this gives the "repeating sound" of
// the example in [Manual p.64].
static constexpr float kLfoCutoffSteps = 60.f;
// LFO 1 to the pulse width and to the FM amount: their whole travel at full
// (est.).
// LFO 2 to the amplifier: at full, the tremolo closes the sound completely at
// the bottom of the triangle (est.).
// Modulation envelope to OSC 2: the square of the amount, five octaves either
// way at full (est.), the travel of the semitones knob.
static constexpr float kModEnvSemitones = 60.f;
// Modulation wheel "directly routed" to OSC 2, to the filter, to the FM amount
// [Manual p.53-54]: two octaves up, half the travel of the Frequency knob, the
// whole travel of the FM knob (est.).
static constexpr float kWheelOsc2Semitones = 24.f;
static constexpr float kWheelCutoffSteps = 64.f;
// On LFO 1, "the Mod Wheel adjusts the amount of output from LFO 1": it adds
// up to a quarter of the travel of the Amount knob (est.).
static constexpr float kWheelLfoAmount = 0.25f;

// Destinations, in the order of the lights of the panel from the top
// [Manual p.47-54].
enum Lfo1Dest { L1_FM, L1_OSC12, L1_OSC2, L1_FILTER, L1_PW };
enum Lfo2Dest { L2_OSC12, L2_AMP, L2_FILTER, L2_NONE };
enum ModEnvDest { ME_NONE, ME_FM, ME_PW, ME_OSC2 };
enum WheelDest { W_MORPH, W_LFO1, W_OSC2, W_FM, W_FILTER };

// --- Portamento ----------------------------------------------------------------
// "How long it takes for the pitch to slide from one pitch to the next"
// [Manual p.55]; no figure. The portamento of [NM p.169] goes from 5.3 ms to
// 1355 ms: the same here, as the time of an exponential glide that has done
// 95 % of the way (est., after [NM]). At zero there is no glide.
static constexpr float kGlideShortest = 0.0053f, kGlideLongest = 1.355f;
inline float glideSeconds(float x) {
	return kGlideShortest * std::pow(kGlideLongest / kGlideShortest, clampf(x, 0.f, 1.f));
}

// --- Amplifier -------------------------------------------------------------------
// GAIN "is used to adjust the overall Level of the Sound" [Manual p.42]: the
// square of the knob (est.). Velocity does not reach the amplifier unless GAIN
// is morphed: "controlling the VCA gain in this way is the only practical
// method of assigning velocity to overall output level" [SOS97].

// --- Rates -----------------------------------------------------------------------
// Pitches, the cutoff frequency and the modulations are worked out once every
// four samples: 24 kHz when the engine runs at 96 kHz, the rate of the control
// signals of [NM p.25] (est., after [NM]). The envelopes run at every sample.
static constexpr int kControlDivision = 4;

/** What the voices of the sound share: the switches of the panel and what the
engine works out once for all of them. */
struct Shared {
	float rate = 96000.f, dt = 1.f / 96000.f;  // of the engine, see Lead.hpp
	int osc1Wave = SAW, osc2Wave = SAW;
	bool sync = false, ring = false;
	bool osc2Kbd = true;
	int filterType = LP24;
	float kbdTrack = 0.f;       // 0, 1/3, 2/3 or 1
	bool velocity = false;      // VELOCITY: the envelope amount follows the velocity
	bool distortion = false;
	int lfo1Dest = L1_OSC12, lfo2Dest = L2_NONE;
	int modEnvDest = ME_NONE;
	int wheelDest = W_LFO1;
	float lfo1 = 0.f, lfo2 = 0.f;              // -1..1
	float lfo1Amount = 0.f, lfo2Amount = 0.f;  // 0..1, the wheel included
	float wheel = 0.f;                         // 0..1
	float octave = 0.f;         // OCT SHIFT, volts
	float bend = 0.f;           // pitch stick and master tune, volts
	bool phaseReset = false;    // the switch added for Rack
};

struct Voice {
	// --- Set by the engine --------------------------------------------------
	float k[K_COUNT] = {};  // the knobs, after the morph
	float target = 0.f;     // the key, volts
	float velocity = 1.f;
	float detune = 0.f;     // unison, volts
	bool glide = false;     // portamento on this note

	// --- State ----------------------------------------------------------------
	bool active = false;    // the amplifier envelope is not at rest
	bool gate = false;
	float pitch = 0.f;      // after the portamento
	Adsr ampEnv, filterEnv;
	AdEnv modEnv;
	Filter filter;
	Noise noise;
	float phase1 = 0.f, phase2 = 0.f;
	float colour = 0.f;     // the lowpass of the noise
	float last2 = 0.f;      // OSC 2 one sample ago, for the FM
	int tick = 0;

	// Worked out at the control rate
	float inc1 = 0.001f, inc2 = 0.001f;
	float width = 0.5f;
	float fm = 0.f;         // cycles
	float mix = 0.f;
	float drive = kFilterLevel, makeup = 1.f / kFilterLevel;
	float level = 1.f;
	float colourK = 1.f;
	// Worked out when a knob moves
	float seen[K_COUNT];
	float seenDt = 0.f;
	float glideK = 1.f;
	float q = kQMin;
	float gain = 1.f;

	Voice() {
		for (float& v : seen)
			v = -1.f;
	}

	/** Back to silence. The oscillators keep their phase: they are not tied
	to the notes (see noteOn). */
	void reset() {
		active = gate = false;
		ampEnv.reset();
		filterEnv.reset();
		modEnv.reset();
		filter.reset();
		colour = last2 = 0.f;
		tick = 0;
	}

	/** A key goes down. `trigger`: the envelopes start (not in a legato
	change of note). `reset`: the PHASE RESET switch added for Rack: both
	oscillators and the noise start from the same point at each note, so that
	every note of a line is the same. Without it the oscillators run on from
	where they were, as those of the machine, which has no such setting. */
	void noteOn(float newVelocity, bool trigger, bool reset) {
		bool wasActive = active;
		velocity = newVelocity;
		gate = true;
		if (!trigger && wasActive)
			return;
		active = true;
		ampEnv.gateOn();
		filterEnv.gateOn();
		modEnv.trigger();
		tick = 0;
		if (reset) {
			phase1 = phase2 = 0.f;
			noise.state = kNoiseSeed;
			colour = last2 = 0.f;
			if (!wasActive)
				filter.reset();
		}
	}

	void noteOff() {
		gate = false;
		ampEnv.gateOff();
		filterEnv.gateOff();
	}

	/** Cut at once: the voice is taken for another note. */
	void steal() {
		reset();
	}

	/** What depends on the knobs alone, done again only when one has moved. */
	void refresh(const Shared& s) {
		bool moved = s.dt != seenDt;
		for (int i = 0; i < K_COUNT && !moved; i++)
			moved = k[i] != seen[i];
		if (!moved)
			return;
		seenDt = s.dt;
		for (int i = 0; i < K_COUNT; i++)
			seen[i] = k[i];
		ampEnv.attack = attackCoef(envSeconds(k[K_A_ATTACK]), s.dt);
		ampEnv.decay = fallCoef(envSeconds(k[K_A_DECAY]), s.dt);
		ampEnv.sustain = clampf(k[K_A_SUSTAIN], 0.f, 1.f);
		ampEnv.release = fallCoef(envSeconds(k[K_A_RELEASE]), s.dt);
		filterEnv.attack = attackCoef(envSeconds(k[K_F_ATTACK]), s.dt);
		filterEnv.decay = fallCoef(envSeconds(k[K_F_DECAY]), s.dt);
		filterEnv.sustain = clampf(k[K_F_SUSTAIN], 0.f, 1.f);
		filterEnv.release = fallCoef(envSeconds(k[K_F_RELEASE]), s.dt);
		modEnv.attack = attackCoef(envSeconds(k[K_M_ATTACK]), s.dt);
		modEnv.decay = fallCoef(envSeconds(k[K_M_DECAY]), s.dt);
		// 95 % of the way is three time constants.
		glideK = k[K_PORTAMENTO] > 0.f
			? -std::expm1(-kControlDivision * s.dt * 3.f / glideSeconds(k[K_PORTAMENTO])) : 1.f;
		q = resonanceQ(k[K_RES]);
		gain = k[K_GAIN] * k[K_GAIN];
	}

	/** Pitches, widths, the cutoff frequency: once every kControlDivision
	samples. */
	void control(const Shared& s) {
		refresh(s);

		// Portamento.
		if (glide && glideK < 1.f)
			pitch += (target - pitch) * glideK;
		else
			pitch = target;

		float mod = (float) modEnv.level * (2.f * k[K_M_AMOUNT] - 1.f);

		// --- Pitch -------------------------------------------------------------
		float vibrato = 0.f;  // semitones, both oscillators
		if (s.lfo1Dest == L1_OSC12)
			vibrato += lfoPitchSemitones(s.lfo1Amount) * s.lfo1;
		if (s.lfo2Dest == L2_OSC12)
			vibrato += lfoPitchSemitones(s.lfo2Amount) * s.lfo2;
		float common = s.octave + s.bend + detune + vibrato * (1.f / 12.f);
		// "The setting is in semitone steps" [Manual p.38].
		float semitones = std::round(k[K_SEMI] * kSemitoneRange) - 0.5f * kSemitoneRange
			+ (2.f * k[K_FINE] - 1.f) * kFineSemitones;
		if (s.lfo1Dest == L1_OSC2)
			semitones += lfoPitchSemitones(s.lfo1Amount) * s.lfo1;
		if (s.modEnvDest == ME_OSC2)
			semitones += kModEnvSemitones * mod * std::fabs(2.f * k[K_M_AMOUNT] - 1.f);
		if (s.wheelDest == W_OSC2)
			semitones += kWheelOsc2Semitones * s.wheel;
		if (s.ring)
			semitones += kRingTuneSemitones * k[K_FM];
		float volts1 = pitch + common;
		float volts2 = (s.osc2Kbd ? pitch : kFixedPitchVolts) + common + semitones * (1.f / 12.f);
		inc1 = clampf(kFreqC4 * std::exp2(clampf(volts1, -10.f, 10.f)) * s.dt, 1e-6f, 0.45f);
		inc2 = clampf(kFreqC4 * std::exp2(clampf(volts2, -10.f, 10.f)) * s.dt, 1e-6f, 0.45f);

		// --- Pulse width ---------------------------------------------------------
		float pw = k[K_PW];
		if (s.lfo1Dest == L1_PW)
			pw += s.lfo1Amount * s.lfo1;
		if (s.modEnvDest == ME_PW)
			pw += mod;
		width = 0.5f - kPulseSpan * clampf(pw, -1.f, 1.f);

		// --- FM ------------------------------------------------------------------
		// With the ring modulation the knob tunes, and the FM amount is what
		// the wheel, the envelope and the LFO give [Manual p.40].
		float amount = s.ring ? 0.f : k[K_FM];
		if (s.lfo1Dest == L1_FM)
			amount += s.lfo1Amount * s.lfo1;
		if (s.modEnvDest == ME_FM)
			amount += mod;
		if (s.wheelDest == W_FM)
			amount += s.wheel;
		fm = kFmCycles * clampf(amount, 0.f, 1.f);

		mix = clampf(k[K_MIX], 0.f, 1.f);

		// --- Noise colour --------------------------------------------------------
		if (s.osc2Wave == NOISE) {
			float steps = k[K_SEMI] * kSemitoneRange;
			if (s.sync)
				steps = 12.f * std::round(steps * (1.f / 12.f));
			float hz = kNoiseTopHz * std::exp2((steps - kSemitoneRange) * (1.f / 12.f));
			colourK = 1.f - std::exp(-2.f * kPi * std::min(hz * s.dt, 0.5f));
		}

		// --- Filter --------------------------------------------------------------
		float steps = k[K_CUTOFF] * kCutoffSteps + s.kbdTrack * 12.f * (pitch + s.octave)
			+ kEnvAmountSteps * k[K_ENV_AMT] * (float) filterEnv.level * (s.velocity ? velocity : 1.f);
		if (s.lfo1Dest == L1_FILTER)
			steps += kLfoCutoffSteps * s.lfo1Amount * s.lfo1;
		if (s.lfo2Dest == L2_FILTER)
			steps += kLfoCutoffSteps * s.lfo2Amount * s.lfo2;
		if (s.wheelDest == W_FILTER)
			steps += kWheelCutoffSteps * s.wheel;
		filter.set(s.filterType, cutoffHz(clampf(steps, 0.f, kCutoffSteps)), q, s.rate);
		float hot = s.distortion ? kDistortionGain : 1.f;
		drive = kFilterLevel * hot * resonanceGain(s.filterType, k[K_RES]);
		makeup = 1.f / (kFilterLevel * hot);

		// --- Amplifier -----------------------------------------------------------
		level = gain;
		if (s.lfo2Dest == L2_AMP)
			level *= 1.f - 0.5f * s.lfo2Amount * (1.f - s.lfo2);
	}

	/** One sample of the voice, +/-1 for one oscillator at full level. */
	float process(const Shared& s) {
		if (!active)
			return 0.f;
		if (--tick <= 0) {
			tick = kControlDivision;
			control(s);
		}
		float amp = ampEnv.process();
		filterEnv.process();
		modEnv.process();

		// --- OSC 1: its phase, and whether it starts a new period ----------------
		phase1 += inc1;
		bool wrapped = false;
		float since = 0.f;  // samples since the period started
		if (phase1 >= 1.f) {
			phase1 -= 1.f;
			wrapped = true;
			since = phase1 / inc1;
		}

		// --- OSC 2 ---------------------------------------------------------------
		float y2;
		if (s.osc2Wave == NOISE) {
			// "If Sync is activated, selecting Noise will produce a very
			// special effect, similar to a digital waveform" [Manual p.38]:
			// the same stretch of noise at every period of OSC 1 (est.).
			if (s.sync && wrapped) {
				noise.state = kNoiseSeed;
				colour = 0.f;
			}
			colour += (noise.next() - colour) * colourK;
			y2 = colour;
		}
		else if (s.sync && wrapped) {
			// "Each time a period in Oscillator 1's waveform starts, Oscillator
			// 2 is forced to start over with a new period" [Manual p.40]. The
			// jump is placed where it happened within the sample.
			float at = phase2 + (1.f - since) * inc2;
			at -= std::floor(at);
			float jump = naive(s.osc2Wave, 0.f, width) - naive(s.osc2Wave, at, width);
			phase2 = since * inc2;
			y2 = naive(s.osc2Wave, phase2, width) + jump * blep(since);
		}
		else {
			phase2 += inc2;
			if (phase2 >= 1.f)
				phase2 -= 1.f;
			y2 = shaped(s.osc2Wave, phase2, inc2, width);
		}
		if (s.sync && s.osc2Wave != NOISE && phase1 + inc1 >= 1.f) {
			// OSC 1 starts over before the next sample: this one is rounded
			// towards the jump.
			float until = (1.f - phase1) / inc1;
			float at = phase2 + until * inc2;
			at -= std::floor(at);
			float jump = naive(s.osc2Wave, 0.f, width) - naive(s.osc2Wave, at, width);
			y2 += jump * blep(-until);
		}

		// --- OSC 1 ---------------------------------------------------------------
		float y1;
		if (fm > 0.f) {
			float p = phase1 + fm * y2;
			p -= std::floor(p);
			float inc = inc1 + fm * (y2 - last2);
			y1 = s.osc1Wave == SINE ? std::sin(2.f * kPi * p) : shaped(s.osc1Wave, p, inc, width);
		}
		else {
			y1 = s.osc1Wave == SINE ? std::sin(2.f * kPi * phase1) : shaped(s.osc1Wave, phase1, inc1, width);
		}
		last2 = y2;

		// --- Mix -----------------------------------------------------------------
		// Ring modulation: "the waveforms of the two oscillators are
		// multiplied", and it is heard on the side of OSC 2 [Manual p.40].
		float second = s.ring ? y1 * y2 : y2;
		float x = y1 + (second - y1) * mix;

		// --- Filter and amplifier -------------------------------------------------
		float y = filter.process(x * drive) * makeup;
		if (ampEnv.stage == Adsr::IDLE) {
			// The release is over: the voice is free, and silent until it is
			// given a note.
			active = false;
			filter.reset();
			filterEnv.reset();
			modEnv.reset();
			colour = last2 = 0.f;
		}
		return y * amp * level;
	}
};

}  // namespace lead2
