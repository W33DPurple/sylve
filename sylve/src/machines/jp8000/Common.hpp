// JP 8000: what the whole engine shares. The laws of the controls (what a
// value of 0..127 means in hertz, seconds, cents), the constants, and a few
// small helpers. Free of <rack.hpp> so the engine can be rendered and tested
// with the host compiler.
//
// The Roland JP-8000 is a closed digital instrument: four custom signal
// processors run unpublished code. Two things are documented in numbers: the
// Super Saw, measured from the outside by Szabo, and the ranges of the patch
// parameters, in the MIDI implementation. Everything else here is a clone of
// behaviour written from the owner's manual, and almost every number of it is
// an estimate, marked "(est.)".
//
// Sources, quoted in the comments by their short name:
//   [Manual]  Roland JP-8000 Owner's Manual, 1996, ref/JP-8000_OM.pdf (a scan
//       without text; the text recognised by archive.org is in
//       ref/JP-8000_OM_ocr.txt). Page numbers are those printed in it. Its
//       MIDI implementation (p.117-127) has the parameter address map: the
//       list of the patch parameters with their ranges.
//   [Service] Roland JP-8000 Service Notes, first edition, January 1997,
//       ref/JP-8000_SERVICE_NOTES.pdf: the drawing of the panel (p.2), the
//       block diagram (p.15), the circuit diagrams of the main board
//       (p.19-23): four TC170C140 processors in a chain, a 67.7376 MHz
//       oscillator divided by 768 into their 88.2 kHz SYNC, divided again by
//       two into the 44.1 kHz word clock of the uPD63200 converter.
//   [Szabo]   Adam Szabo, "How to Emulate the Super Saw", bachelor's thesis,
//       KTH Stockholm, 2010, ref/Szabo_How_to_Emulate_the_Super_Saw_2010.pdf:
//       the frequencies of the seven sawtooths, the law of DETUNE, the gains
//       of MIX, the high-pass filter that follows the pitch, the phases.
//   [Shore]   Alex Shore, "An Analysis of Roland's Super Saw Oscillator and
//       its Relation to Pads within Trance Music", 2013,
//       ref/Shore_Analysis_of_Rolands_Super_Saw_2013.pdf: a second look at
//       the same oscillator on a JP-8080; a fourth-order high-pass filter.
//   [JP8080]  Roland JP-8080 Owner's Manual, 1998, ref/JP-8080_OM.pdf: the
//       rack version, with the same oscillators, read for what it adds to the
//       wording of [Manual]. Where the two machines differ, [Manual] wins.
//   [Zavalishin] Vadim Zavalishin, "The Art of VA Filter Design" (the
//       trapezoidal state-variable filter used for every filter here).
// Whatever is not from one of them is marked "(est.)".
//
// Voltages follow the Rack conventions: audio is +/-5 V nominal, pitch is
// 1 V/oct with 0 V = C4, gates are 10 V.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace jp8000 {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;

// "The JP-8000's sound source is able to produce up to 8 notes (voices) at
// once" [Manual p.49]. A Rack cable carries 16 keys: see Jp8000.hpp for what
// the ninth does.
static constexpr int kVoices = 8;
static constexpr int kKeys = 16;

// The converter is clocked at 67.7376 MHz / 768 / 2 = 44100 Hz [Service p.21,
// p.23]. The oscillators are computed on that grid, whatever the rate of Rack
// (see Bridge.hpp): the way the Super Saw aliases depends on it.
static constexpr double kOscRate = 44100.0;

// Envelopes, pitches, filter frequencies and LFOs are recomputed every
// kControl samples of Rack (est.: the control rate of the hardware is not
// documented).
static constexpr int kControl = 8;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** Linear up to 8 V, then a soft knee that ends at 11 V. Nothing of the
machine: its converter clips hard at a level that is not documented; this
keeps a chord of eight Super Saws from leaving the range of Rack. */
inline float outputClip(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 8.f)
		return v;
	float y = 8.f + 3.f * std::tanh((a - 8.f) / 3.f);
	return v < 0.f ? -y : y;
}

/** 1 - exp(-dt / tau), recomputed only when tau changes. */
struct LagCoef {
	float tau = -1.f, dt = -1.f, k = 1.f;
	float get(float newTau, float newDt) {
		if (newTau != tau || newDt != dt) {
			tau = newTau;
			dt = newDt;
			k = tau > 1e-6f ? 1.f - std::exp(-dt / tau) : 1.f;
		}
		return k;
	}
};

/** White noise (xorshift), -1..1. */
struct Noise {
	uint32_t state = 0x8000u;
	void seed(uint32_t s) {
		state = s ? s : 0x8000u;
	}
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
	/** 0..1 */
	float unit() {
		return 0.5f * (next() + 1.f) * 0.9999f;
	}
};

/** 0..127 as 0..1. */
inline float unit(float value) {
	return clampf(value * (1.f / 127.f), 0.f, 1.f);
}

/** -64..+63 as -1..+1 (a little more on the left, as on the machine). */
inline float bipolar(float value) {
	return clampf(value, -64.f, 63.f) * (1.f / 63.f);
}

// --- Oscillator pitch -----------------------------------------------------------
// OSC 2 RANGE: -WIDE, -24..+24 semitones, +WIDE; FINE/WIDE: +/-50 cents, or,
// with RANGE on a WIDE, "-4 - 0 octaves" and "0 - +4 octaves" [Manual p.57].
static constexpr int kRangeWide = 25;  // the value of the Rack parameter for +WIDE
/** Semitones of oscillator 2 above oscillator 1. */
inline float osc2Semitones(int range, float fine) {
	fine = clampf(fine, -50.f, 50.f);
	if (range <= -kRangeWide)
		return -48.f * (50.f - fine) * 0.01f;
	if (range >= kRangeWide)
		return 48.f * (fine + 50.f) * 0.01f;
	return (float) range + fine * 0.01f;
}
// LFO 1 DEPTH and ENV DEPTH of OSC COMMON, and the pitch depth of LFO 2:
// -64..+63, the direction inverted left of the centre [Manual p.58, p.73]. How
// far they go is not documented: two octaves for the LFOs and four for the
// envelope at the ends, on a square law so that the first third of the travel
// is a vibrato (est.).
static constexpr float kLfoPitchSemitones = 24.f;
static constexpr float kEnvPitchSemitones = 48.f;
inline float squareLaw(float amount) {
	float x = bipolar(amount);
	return x * std::fabs(x);
}
// X-MOD DEPTH: "OSC 2 modify the frequency of OSC 1" [Manual p.58]. Taken as
// linear frequency modulation, f1 * (1 + depth * osc2), the frequency allowed
// through zero; depth 6 at 127, square law (est.). When the destination of
// LFO 1 and of the envelope is X-MOD DEPTH they add up to the whole travel of
// the knob to it (est.).
static constexpr float kXmodDepth = 6.f;
inline float xmodDepth(float value) {
	float x = unit(value);
	return kXmodDepth * x * x;
}
// PORTAMENTO TIME 0..127: "the time over which the pitch will change" [Manual
// p.71]. An exponential approach whose time constant goes up to 2 s on a cubic
// law (est.).
static constexpr float kPortamentoTau = 2.f;
inline float portamentoTau(float value) {
	float x = unit(value);
	return kPortamentoTau * x * x * x;
}

// --- Waveforms of oscillators 1 and 2 [Manual p.55-57] ---------------------------
// PW: "As the slider is raised, the pulse width will change, producing a
// thicker sound with more overtones"; the drawing goes from a square at the
// bottom to a pulse about an eighth of the cycle wide at the top. 50 % to 10 %
// (est.). PWM DEPTH: LFO 1 moves the width by up to 40 % of the cycle (est.).
static constexpr float kPulseWidthMin = 0.10f;
static constexpr float kPwmDepth = 0.40f;
inline float pulseWidth(float value, float pwm, float lfo) {
	float w = 0.5f - (0.5f - kPulseWidthMin) * unit(value) + kPwmDepth * unit(pwm) * lfo;
	return clampf(w, 0.03f, 0.97f);
}
// SHAPE of the sawtooth and of the triangle, 0..1, with what LFO 1 adds: half
// the travel of the slider at LFO 1 DEPTH 127 (est.).
inline float shapeOf(float value, float depth, float lfo) {
	return clampf(unit(value) + 0.5f * unit(depth) * lfo, 0.f, 1.f);
}
// TRIANGLE MOD, OFFSET: see Osc.hpp. The three drawings of [Manual p.55] are a
// triangle of 2.1, 1.65 and 1.52 times the full height wrapped round into it,
// for the slider at the bottom, in the middle and at the top (measured on the
// drawings: the width and the height of the small triangles agree on each).
// A straight line between those three points; LFO 1 DEPTH moves OFFSET by up
// to half its travel (est.).
inline float triangleModGain(float value, float depth, float lfo) {
	float v = clampf(value + 63.5f * unit(depth) * lfo, 0.f, 127.f);
	if (v <= 63.5f)
		return 2.1f + (1.65f - 2.1f) * v / 63.5f;
	return 1.65f + (1.52f - 1.65f) * (v - 63.5f) / 63.5f;
}
// NOISE, CUTOFF FREQ: "The noise will also be different depending on the key
// that you press", and RESONANCE all the way up gives "a sine wave" [Manual
// p.55-56]: the low-pass filter follows the key. One semitone per step, the
// pitch of the key at 64 (est.), so that the sine can be played in tune.
inline float noiseCutoffSemitones(float value) {
	return clampf(value, 0.f, 127.f) - 64.f;
}
// FEEDBACK OSC: see Osc.hpp. HARMONICS picks the harmonic the loop howls on,
// from the first to the eighth (est.); FEEDBACK AMOUNT is the gain of the
// loop, up to 0.95 (est.).
inline float feedbackHarmonic(float value) {
	return 1.f + 7.f * unit(value);
}

// --- Filter [Manual p.59-61] ------------------------------------------------------
// CUTOFF FREQ 0..127: neither end is documented in hertz. Ten octaves, from
// 20 Hz to 20.5 kHz (est.).
static constexpr float kCutoffBaseHz = 20.f;
static constexpr float kCutoffStepsPerOctave = 12.7f;
inline float cutoffHz(float value) {
	return kCutoffBaseHz * std::exp2(value / kCutoffStepsPerOctave);
}
// KEY FOLLOW -64..+63, around C4: "+32 (+100%)", "+64 (+200%)" and
// "-64 (-100%)" on the drawing of [Manual p.61]: twice as steep on the right
// of the centre as on the left. In octaves of cutoff per octave of keyboard.
inline float keyFollow(float value) {
	value = clampf(value, -64.f, 63.f);
	return value >= 0.f ? value * (1.f / 32.f) : value * (1.f / 64.f);
}
// ENV DEPTH -64..+63: at the end the envelope moves the cutoff over the whole
// travel of the slider, 127 steps (est.). LFO 1 DEPTH and the filter depth of
// LFO 2: half of it, five octaves each way (est.).
static constexpr float kFilterEnvSteps = 127.f;
static constexpr float kFilterLfoSteps = 63.5f;
// RESONANCE 0..127: "If the slider is raised even further, a new sound will
// be heard in addition to the sound of OSC 1 and OSC 2 (this is known as
// oscillation)" [Manual p.60]. Q rises from 0.5 on an exponential law and the
// filter oscillates from 116 on (est.).
static constexpr float kResonanceOscillates = 116.f;
inline float resonanceDamping(float value) {
	// 1 / Q: 2 at 0, 1 / 50 where the oscillation begins, slightly negative
	// above so that the filter starts by itself.
	float v = clampf(value, 0.f, 127.f);
	if (v >= kResonanceOscillates)
		return -0.01f - 0.03f * (v - kResonanceOscillates) / (127.f - kResonanceOscillates);
	return 2.f * std::pow(0.01f, v / kResonanceOscillates);
}

// --- Envelopes [Manual p.59, p.61-62] ----------------------------------------------
// No time is documented. Attack from 0.5 ms to 5 s, decay and release from
// 2 ms to 20 s, each on an exponential law (est.). The drawings show a curve
// that rises fast and bends over, and falls that hollow out: the attack is an
// exponential that aims above its end, the falls are exponentials.
inline float attackSeconds(float value) {
	return 0.0005f * std::pow(10000.f, unit(value));
}
inline float fallSeconds(float value) {
	return 0.002f * std::pow(10000.f, unit(value));
}
// The attack aims a quarter above the top (est.); a fall aims 1 % below its
// end and stops when it gets there (est.).
static constexpr float kAttackOvershoot = 0.25f;
static constexpr float kFallOvershoot = 0.01f;

// --- LFOs [Manual p.63, p.73] ------------------------------------------------------
// RATE 0..127: not documented. From 0.05 Hz to 25 Hz on an exponential law,
// for both LFOs (est.).
inline float lfoHz(float value) {
	return 0.05f * std::pow(500.f, unit(value));
}
// FADE 0..127: "the time from when you press the key ... until the modulation
// reaches the amount specified by the Depth setting" [Manual p.63]. A straight
// ramp, up to 5 s on a square law (est.).
inline float fadeSeconds(float value) {
	float x = unit(value);
	return 5.f * x * x;
}

// --- Amplifier and levels ------------------------------------------------------------
// LEVEL (of the patch) and VOLUME (of the machine, a potentiometer behind the
// converter [Service p.15]): square laws, unity at 100 (est.). At 100 and 100
// one sawtooth is +/-5 V.
static constexpr float kOutVolts = 5.f;
static constexpr float kLevelUnity = 100.f;
inline float levelGain(float value) {
	float x = clampf(value, 0.f, 127.f) / kLevelUnity;
	return x * x;
}
// Velocity [Manual p.68]: with VELOCITY off, "sound will be produced as though
// the Note On velocity ... were 80"; a setting is "the width of the parameter
// change that will occur when velocity changes from the standard value to the
// maximum value (127)", the side below the standard value being "set
// automatically": taken as the same slope (est.).
static constexpr float kStandardVelocity = 80.f;
inline float velocityOffset(float width, float velocity) {
	return width * (velocity - kStandardVelocity) / (127.f - kStandardVelocity);
}

// --- Arpeggiator [Manual p.75-76] ------------------------------------------------------
// TEMPO: 20 to 250, with 90, 120 and 150 printed at a fifth, a half and four
// fifths of the travel of the knob [Service p.2]: straight lines in between.
inline float tempoBpm(float x) {
	x = clampf(x, 0.f, 1.f);
	if (x < 0.2f)
		return 20.f + 350.f * x;
	if (x < 0.8f)
		return 90.f + 100.f * (x - 0.2f);
	return 150.f + 500.f * (x - 0.8f);
}
inline float tempoKnob(float bpm) {
	bpm = clampf(bpm, 20.f, 250.f);
	if (bpm < 90.f)
		return (bpm - 20.f) / 350.f;
	if (bpm < 150.f)
		return 0.2f + (bpm - 90.f) / 100.f;
	return 0.8f + (bpm - 150.f) / 500.f;
}

}  // namespace jp8000
