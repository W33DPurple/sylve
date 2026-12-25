// Wave 2.2: a sound as the control program sees it, and the laws that turn the
// numbers of the display into times, hertz and steps. Free of <rack.hpp>.
//
// The values are those the ANALOG display shows, 0 to 63, and the digits of
// the DIGITAL and TUNING displays [OM p.28-32]. The machine does not use every
// one of the 64 values: "einige Parameter sind gröber quantisiert. Bei 16
// möglichen Stufen gibt es beispielsweise für die Zahlen 0 bis 3 die gleiche
// Wirkung" [OM p.31]. The number of steps of each control is in the table of
// that page and is followed here.
//
// What no document of ref/ gives, and is therefore estimated here: every time
// and every rate (the manual describes the envelopes and the LFO only as
// "fastest" to "slowest"), the depth of each modulation, and the arithmetic
// of the control program. The firmware has not been read.
#pragma once
#include "Waves.hpp"

namespace wave22 {

static constexpr int kVoices = 8;  // [OM p.1]

// ---------------------------------------------------------------------------
// The oscillator board [SM23 p.25 "Phasenerzeugung", p.29 "Frequenzerzeugung"]
// ---------------------------------------------------------------------------

// A 25 MHz quartz; a 74S163 divides it by 8 (A, B, C: the eight steps of one
// oscillator's turn), a second one counts the sixteen oscillators (D to G).
// Each oscillator is taken to be served once per round of sixteen: 25 MHz /
// 128. A further flip-flop (H) halves that round again and goes to the PALs
// that sequence the board; if the oscillators only advance on one of its two
// halves the rate is half this one. The equations of the PALs are not
// printed, so this figure is an assumption (est.). These sheets are those of
// the Wave 2.3 (PROZ 83, 1984); no drawing of the Wave 2.2 board was found,
// and [Maddox] describes it with the same parts and the same word lengths.
static constexpr double kMasterClock = 25e6;
static constexpr double kOscRate = kMasterClock / 128.0;  // 195312.5 Hz
// The phase of an oscillator: five 74283 adders and five 74189 memories, 20
// bits; the frequency word is 16 bits (four 74189); the seven highest bits of
// the phase are the "untere RAM Adressen", the place in the wave. Nothing
// between two of the 128 words: no interpolation.
static constexpr int kPhaseBits = 20, kAddressShift = 13;
static constexpr uint32_t kPhaseMask = (1u << kPhaseBits) - 1;
static constexpr int kMaxIncrement = 65535;

/** The frequency word of a pitch. One step is 0.186 Hz: 0.7 cent at A 440, 5
cents on the lowest C. */
inline int increment(double hz) {
	double x = std::floor(hz * (double) (1u << kPhaseBits) / kOscRate + 0.5);
	return (int) std::min((double) kMaxIncrement, std::max(0.0, x));
}

// ---------------------------------------------------------------------------
// The control program
// ---------------------------------------------------------------------------

// The envelopes, the LFO and every modulation are computed by the 6809 and
// written to the oscillator board and to three eight-bit D/A converters
// [SM23 p.8, p.18]. How often is in no document: every 1024 oscillator
// samples, 5.2 ms (est.). The lag circuits behind the converters, whose
// longest time constant is 14 ms [SM23 p.34], are of that order.
static constexpr int kControlSamples = 1024;
static constexpr float kControlPeriod = (float) (kControlSamples / kOscRate);

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** A control with fewer steps than its 64 numbers [OM p.31-32]. */
inline int steps16(int v) {
	return clampi(v, 0, 63) >> 2;
}
inline int steps32(int v) {
	return clampi(v, 0, 63) >> 1;
}

// All the times below are estimates. Their shape is a cube, so that the
// bottom of each knob is fine and the top long; their ends were set against
// the two examples of the manual: with A 28 and D 34 a held chord goes up the
// 64 waves one after the other "und einen Augenblick später wieder hinunter"
// [OM p.20], and with R 63 a chord "klingt lange nach".
/** ATTACK, 16 steps: seconds from zero to the peak; 0 is at once. */
inline float attackTime(int v) {
	float q = steps16(v) / 15.f;
	return 12.f * q * q * q;
}
/** DECAY and RELEASE, 32 steps: the time constant of the fall. */
inline float decayTau(int v) {
	float q = steps32(v) / 31.f;
	return 0.002f + 8.f * q * q * q;
}
/** ATTACK 3 and DECAY 3, 16 steps each [OM p.31-32]. */
inline float attack3Time(int v) {
	float q = steps16(v) / 15.f;
	return 4.f * q * q * q;
}
inline float decay3Tau(int v) {
	float q = steps16(v) / 15.f;
	return 0.003f + 4.f * q * q * q;
}
/** LFO RATE, 32 steps: 0.08 to 25 Hz (est.). */
inline float lfoHz(int v) {
	return 0.08f * std::pow(25.f / 0.08f, steps32(v) / 31.f);
}
/** LFO DELAY, 16 steps: seconds for the modulation to come in (est.). */
inline float delayTime(int v) {
	float q = steps16(v) / 15.f;
	return 5.f * q * q;
}
/** 1 - exp(-dt / tau). */
inline float lagCoef(float tau, float dt) {
	return tau > 1e-7f ? 1.f - std::exp(-dt / tau) : 1.f;
}

// KF, the keyboard on the filter: at 3 "Steuerung des Filters im Verhältnis
// 1:1", at 7 "Steuerungsverhältnis 1:2" [OM p.30]. The values between are not
// given (est.).
static const float kKeyFilter[8] = {0.f, 1.f / 3.f, 2.f / 3.f, 1.f, 1.25f, 1.5f, 1.75f, 2.f};
// KW, the keyboard on the waves: at 4 "auf dem tiefsten C erklingt die
// eingestellte Wellenform. Die anderen Wellen sind gleichmäßig über das
// Keyboard verteilt" [OM p.30]: one wave per key, 61 keys for the 64 waves.
// The other values in proportion (est.).
static const float kKeyWaves[8] = {0.f, 0.25f, 0.5f, 0.75f, 1.f, 1.33f, 1.67f, 2.f};
// BI, the interval of the bender: major second, major third, fifth, octave
// [OM p.29].
static const float kBendSemitones[4] = {2.f, 4.f, 7.f, 12.f};
// DETU 5, 6, 7: the sub-oscillator a fifth, an octave, two octaves higher
// [OM p.28]. 1 to 4 ("schwache Verstimmung" to "stärkste Schwebung") are a
// fraction of the frequency word added to it: 1/512, 1/256, 1/128, 1/64, that
// is 3.4, 6.8, 13.5 and 27 cents (est.).
static const float kDetuneSemitones[8] = {0.f, 0.f, 0.f, 0.f, 0.f, 7.f, 12.f, 24.f};
// Depth of the LFO at the top of the modulation wheel (est.).
static constexpr float kVibratoSemitones = 2.f;
static constexpr float kLfoWaves = 64.f, kLfoFilterSteps = 48.f, kTremoloDepth = 0.5f;
// Touch, velocity and bender on the filter, in steps of its converter; touch
// and bender on the waves (est.).
static constexpr float kTouchFilterSteps = 96.f, kVelocityFilterSteps = 96.f, kBendFilterSteps = 64.f;
static constexpr float kTouchWaves = 63.f, kBendWaves = 32.f;
// ENV 3 on the pitch: nothing at 32, down below and up above [OM p.32], 16
// steps: a square law up to an octave, so that the steps next to the middle
// only make a beat, as in the example of [OM p.22] (est.).
inline float env3Semitones(int v) {
	int s = steps16(v) - 8;
	float x = s / 8.f;
	return (s < 0 ? -12.f : 12.f) * x * x;
}

enum SubMode { SUB_PARALLEL, SUB_FIXED, SUB_ENV3, SUB_OFF };  // SW [OM p.29]
enum BendDest { BEND_OFF, BEND_PITCH, BEND_FILTER, BEND_WAVES, BEND_SUB, BEND_PITCH_FILTER, BEND_PITCH_WAVES, BEND_FILTER_WAVES };

struct Patch {
	// MODIFIERS and MODIFIERS CONTROL
	int wavesOsc = 63, wavesSub = 0, env1Waves = 0;
	int cutoff = 63, emphasis = 0, env1Vcf = 0, env2Loud = 63;
	int wavetable = 0;
	// ADSR 1 (filter and waves), ADSR 2 (loudness)
	int a1 = 0, d1 = 30, s1 = 0, r1 = 20;
	int a2 = 0, d2 = 30, s2 = 63, r2 = 12;
	// LFO, AD 3
	int lfoDelay = 0, lfoShape = 0, lfoRate = 40;
	int attack3 = 0, decay3 = 20, env3Att = 32;
	int modWheel = 0;
	// DIGITAL display
	int uw = 0, sw = SUB_OFF, kw = 0, kf = 0, kl = 4;
	int mw = 0, mf = 0, ml = 0, bd = BEND_PITCH, bi = 0;
	int tw = 0, tf = 0, tl = 0, tm = 0, vf = 0, vl = 0;
	// TUNING display
	int detu = 0, mo = 0, ms = 0, eo = 0, es = 0;
	int semit[kVoices] = {};
	// MAIN display
	int keyb = 0;
	int ttune = 440;
	// Not in a program
	bool phaseReset = false;
	float basis = 0.f;    // 0 mono .. 1 stereo
	float master = 44.f;  // 0..63
};

}  // namespace wave22
