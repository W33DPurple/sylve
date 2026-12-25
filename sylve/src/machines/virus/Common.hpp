// Virus B: what the whole engine shares. The laws of the controls (what a
// value of 0..127 means in hertz, seconds, cents), the constants, and a few
// small helpers. Free of <rack.hpp> so the engine can be rendered and tested
// with the host compiler.
//
// The Virus is a closed digital instrument: there is no schematic of its
// sound engine and no specification sheet with times or frequencies. What is
// documented is the structure and the behaviour of every parameter; almost
// every number below had to be estimated and is marked "(est.)".
//
// Sources, quoted in the comments by their short name:
//   [Manual] Access Virus owner's manual for OS 4 (the Virus b, kb and
//       Indigo), Access Music 2000, ref/Virus_B_OS4_manual.pdf (text in
//       ref/Virus_B_OS4_manual.txt). Page numbers are those printed in it.
//   [Scarr]  Howard Scarr, "Programming Analogue Synths", the Virus tutorial
//       published by Access Music, 2002,
//       ref/Scarr_Programming_Analogue_Synths_2002.pdf. Written on a Virus C,
//       whose synthesis core is the one of the Virus b; the author also wrote
//       factory sounds and part of the manuals. It is the only published
//       source found with observations of what the engine does: the attack is
//       linear and the other envelope segments slightly concave (glossary,
//       "Linear"), the filters do not self-oscillate (p. 36), where the
//       oscillators start with PhaseInit (p. 82-83), what OSC VOL and the ring
//       modulator take (p. 60, 104).
//   [TUS]    The Usual Suspects, "Osirus Technical Information", hardware of
//       the Virus A/B/C: one Motorola DSP56311 in the Virus b, a 12 MHz
//       crystal, sample rate 12 MHz / 256 = 46875 Hz,
//       ref/theusualsuspects_osirus_hardware_excerpt.txt
//   [SOS]    Sound On Sound, "Access Virus Masterclass", August 2004,
//       ref/sos_access_virus_masterclass.txt: how SHAPE and WAVE SEL / PW
//       really work (three sources crossfaded, a static sawtooth in the
//       middle).
//   [Panel]  the legends printed on the front panel, read on the photograph
//       ref/Access_Virus_B_1999_commons.jpg (Wikimedia Commons).
//   [Zavalishin] Vadim Zavalishin, "The Art of VA Filter Design" (the
//       trapezoidal state-variable filter used for the two filters).
// Whatever is not from one of them is marked "(est.)".
//
// Voltages follow the Rack conventions: audio is +/-5 V nominal, pitch is
// 1 V/oct with 0 V = C4, gates are 10 V.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace virusb {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;

// The Virus b plays 24 voices [TUS]; a Rack cable carries 16.
static constexpr int kVoices = 16;

// The DSP runs at 46875 Hz [TUS]. The engine here runs at the rate of Rack;
// this constant is only what the RateReducer starts from.
static constexpr float kHardwareRate = 46875.f;

// Envelopes, pitches, filter frequencies and LFOs are recomputed every
// kControl samples and the filter coefficient is interpolated in between
// (est.: the control rate of the hardware is not documented).
static constexpr int kControl = 8;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** Linear up to 8 V, then a soft knee that ends at 11 V. */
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
	uint32_t state = 0x56B1u;
	void seed(uint32_t s) {
		state = s ? s : 0x56B1u;
	}
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

// --- Oscillator pitch ---------------------------------------------------------
// SEMITONE: +/-48 semitones in semitone steps [Manual p.104, p.106].
static constexpr float kSemitoneRange = 48.f;
// DETUNE of oscillators 2 and 3: "from slight deviations in pitch to major
// fluctuations" [Manual p.104]; turned up, "Oscillator 2 sounds distinctly out
// of tune" [Manual p.38]. Upwards only. The size is not documented: one
// semitone at 127, on a curve that leaves the first third for slow beating
// (est.).
static constexpr float kDetuneCents = 100.f;
inline float detuneCents(float value) {
	float x = clampf(value / 127.f, 0.f, 1.f);
	return kDetuneCents * x * std::sqrt(x);
}
// UNISON DETUNE "slightly detunes the voices involved" [Manual p.128]. The
// voices are spread evenly between -d and +d; d is 50 cents at 127, on the
// same curve (est.).
static constexpr float kUnisonCents = 50.f;
inline float unisonCents(float value) {
	float x = clampf(value / 127.f, 0.f, 1.f);
	return kUnisonCents * x * std::sqrt(x);
}
// The fixed modulation amounts that reach the pitch (LFO 1 on the oscillators,
// the filter envelope on oscillator 2) are bipolar, -64..+63. Their depth is
// not documented: four octaves at the end, on a square law so that the small
// values give a vibrato (est.). ([Scarr p.36] uses LFO1>OSC1 = +5 for a
// "slightly fragile" pitch.)
static constexpr float kPitchModSemitones = 48.f;
inline float pitchModSemitones(float amount) {
	float x = clampf(amount / 63.f, -64.f / 63.f, 1.f);
	return kPitchModSemitones * x * std::fabs(x);
}
// PORTAMENTO: not linear ([Scarr p.25] gives the linear portamento of the
// Minimoog as something the Virus does not do): an exponential approach. Its
// time constant for 0..127: up to 2 s, cubic law (est.).
static constexpr float kPortamentoTau = 2.f;
inline float portamentoTau(float value) {
	float x = clampf(value / 127.f, 0.f, 1.f);
	return kPortamentoTau * x * x * x;
}

// --- Frequency modulation of oscillator 2 [Manual p.106-108] -------------------
// "Linear FM": the frequency of oscillator 2 moves by a multiple of itself,
// f2 * (1 + depth * source). The depth at FM AMOUNT = 127 is not documented:
// 8, square law (est.). The frequency is not taken through zero (est.).
static constexpr float kFmDepth = 8.f;
inline float fmDepth(float amount) {
	float x = clampf(amount / 127.f, 0.f, 1.f);
	return kFmDepth * x * x;
}

// --- Filters -------------------------------------------------------------------
// CUTOFF 0..127. Neither end is documented in hertz. Taken as one semitone per
// step (the same unit as CUTOFF 2, which is an offset of -64..+63 on it, and
// as KEY FOLLOW, which adds semitones of the keyboard), from 13.75 Hz to
// 21.1 kHz (est.). A check on that guess: [Scarr p.29] finds that a bass gets
// "too boomy when Cutoff reaches the fundamental" and cures it by raising
// CUTOFF "just a little - to 38": 38 is 123 Hz here.
static constexpr float kCutoffBaseHz = 13.75f;
inline float cutoffHz(float value) {
	return kCutoffBaseHz * std::exp2(value * (1.f / 12.f));
}
// ENV AMOUNT 0..127, unipolar [Manual p.114]: at 127 the envelope moves the
// cutoff over the whole range of the CUTOFF knob (est.).
static constexpr float kEnvAmountRange = 127.f;
// KEY FOLLOW -64..+63. The panel prints -100% and 100% at the ends of the
// knob [Panel], and [Scarr p.83] sets it to +63 to play a resonating filter in
// tune from the keyboard: +63 is one octave per octave. The neutral key is C1,
// MIDI note 36, unless KEYFOLLOW BASE says otherwise [Manual p.114, p.121].
static constexpr float kKeyFollowFull = 63.f;
static constexpr float kKeyBaseDefault = 36.f;
// RESONANCE 0..127. "The Virus filters do not self-oscillate" [Scarr p.36],
// but at 127 a filter rings long enough to be played as a xylophone [Scarr
// p.83]. Q from 0.5 to 40 on an exponential law (est.).
static constexpr float kQMin = 0.5f, kQMax = 40.f;
inline float resonanceQ(float value) {
	float x = clampf(value / 127.f, 0.f, 1.f);
	return kQMin * std::pow(kQMax / kQMin, x);
}

// --- Saturation [Manual p.118-120] ----------------------------------------------
// The right half of OSC VOL raises the level into the saturation stage and
// lowers it by the same amount behind it: 12 dB for the curves, 24 dB for
// "Digital".
static constexpr float kSatBoostDb = 12.f, kSatBoostDigitalDb = 24.f;

// --- Envelopes [Manual p.116-118, p.122] ----------------------------------------
// ATTACK, DECAY, RELEASE 0..127: no time is documented anywhere. A power law
// from nothing to 16 s (est.), set so that the values quoted in [Scarr] land
// where he hears them: DECAY 32 a short pluck (0.15 s), DECAY 64 a long note
// (1.6 s), RELEASE 6 "long enough to hear the release-click" (a few
// milliseconds).
static constexpr float kEnvMaxSeconds = 16.f;
static constexpr float kEnvPower = 3.4f;
inline float envSeconds(float value) {
	return kEnvMaxSeconds * std::pow(clampf(value / 127.f, 0.f, 1.f), kEnvPower);
}
// The shortest attack and the shortest fall (est.).
static constexpr float kAttackFloor = 0.0003f, kFallFloor = 0.001f;
// "Attack in the Virus is linear, all other segments (Decay, SustainTime,
// Release) are slightly concave" [Scarr, glossary]. A segment that falls is an
// exponential that aims a quarter of its height below where it stops: less
// hollow than a plain RC curve (est. for the quarter).
static constexpr float kFallOvershoot = 0.25f;
// PUNCH INTENSITY: "influence the attack of the amplifier envelope to enhance
// the sound with a more percussive, snappy kind of feel ... only effective
// when you have dialed in fairly short ATTACK rates" [Manual p.128]. What it
// does to the level is not documented. Here: a boost that starts with the note
// and dies away on its own clock, whatever the attack does; with a slow attack
// it is gone before the level is up, as the manual says. Twice the level at
// 127, time constant 12 ms (est.).
static constexpr float kPunchGain = 1.f;
static constexpr float kPunchTau = 0.012f;

// --- LFOs [Manual p.95-101] ------------------------------------------------------
// RATE 0..127: not documented. "The Virus LFOs are incapable of audio
// frequencies", which start "at around 30 Hz" [Scarr p.36]: one octave per 12
// steps from 0.016 Hz (a minute per cycle) to 24.5 Hz (est.).
static constexpr float kLfoBaseHz = 0.016f;
inline float lfoHz(float value) {
	return kLfoBaseHz * std::exp2(clampf(value, 0.f, 127.f) * (1.f / 12.f));
}
// "In polyphonic sounds, the manually selected RATE value deviates slightly
// from voice to voice" [Manual p.95]: up to +/-2 % (est.).
static constexpr float kLfoRateSpread = 0.02f;

// --- Levels ----------------------------------------------------------------------
// One oscillator at full level is +/-1 inside the engine and +/-5 V at the
// output with OSC VOL at its centre, PATCH VOLUME at 100 (its "nominal value"
// [Manual p.122]) and MASTER VOLUME all the way up, where the manual says it
// belongs [Manual p.94] (est. for the volts: the Virus is a line-level device).
static constexpr float kOutVolts = 5.f;
static constexpr float kPatchVolumeUnity = 100.f;
// Nothing is added at the outputs: no DC blocker. A rectified signal keeps
// its offset for as long as the note sounds, as it leaves the saturation
// stage; whether the machine removes it is not documented.

}  // namespace virusb
