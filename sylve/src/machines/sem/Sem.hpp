// The Oberheim Synthesizer Expander Module (SEM-1A): two VCOs, the 12 dB/oct
// state-variable filter with its three-channel mixer, two envelope
// generators, the LFO and the VCA. Free of <rack.hpp> so it can be rendered
// and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Sch] Oberheim SEM-1A schematics, ref/SEM_1A_Schematics.pdf (synthfool):
//       p.1 ENV #1 and ENV #2, p.2 LFO, p.3 VCO #1 and VCO #2, p.4 VCF, p.5
//       VCA and the NOTCH pot, p.6 notes (2N5172, 2N3905, 1N4148, 2N4302),
//       p.9 trimmer locations, p.10 wiring of the boxed unit. The same
//       drawing in one sheet, with the SYNC switch: ref/oberheim_sem_1a.gif.
//       Component references such as "R157" are those of these drawings.
//   [Man] Oberheim Synthesizer Expander Module owner's manual (March 1977),
//       ref/SEM_owners_manual.pdf (archive.org): front panel controls (p.7-8),
//       input-output connections (p.10-11), strapping options (p.12-13),
//       adjustments (p.14-15).
//   [Panel] the factory patch sheet of the front panel, ref/sempatch.jpg.
// Whatever is not from one of them is marked "(est.)".
//
// Voltages are those of the hardware (envelopes 0 to +11 V, LFO +/-4 V,
// sawtooth +3.5 to +11 V, pulse 0 to +8.6 V), except:
//   - gates are plain positive gates, the factory "gate only" strapping
//     [Man p.13], and the two factory jumpers are in place: VCO 2 follows the
//     control voltage of VCO 1 and ENV 2 the gate of ENV 1 until a cable says
//     otherwise [Man p.12];
//   - the audio outputs (filter and VCA) are multiplied by kAudioScale so
//     that the panel as it opens gives about +/-5 V.
// Pitch is 1 V/oct as on the hardware ("the industry standard" [Man p.4]).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../../core/Halfband.hpp"

namespace sem {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
// kT/q at 25 C, and the 2 kT/q of a differential pair.
static constexpr float kVt = 0.02585f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** 1 - exp(-dt / tau): the share of the way a one-pole lag goes in a step. */
inline float lagGain(float dt, float tau) {
	return tau > 1e-7f ? 1.f - std::exp(-dt / tau) : 1.f;
}

// --- Potentiometers ------------------------------------------------------------
// [Sch] gives the value of every pot but not its law. The 50k ones are taken
// as linear; the 1M ones (ATTACK, DECAY, LFO), which set times over three
// decades, as the audio law with 15 % of the track at half travel (est.).
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
}

// --- VCOs [Sch p.3, Man p.7, p.14] -----------------------------------------------------
// Summing amplifier A2 (A7): FREQUENCY pot P501 (50k between +15 V and ground)
// through R1 374k, the two CV inputs through R2 and R3 100k (matched), the
// frequency side of the MODULATION pot through R18 1M; feedback R6 100k plus
// the VOLTS/OCT trimmer, then R8 57.6k over R9 1k (tempco) to the base of the
// exponential pair in the CA3086: 17 to 18 mV per volt at a 100k input, the
// 18 mV per octave of the pair. So a 100k input is 1 V/oct and
//   FREQUENCY: 15 V * 100k / (374k + what the wiper adds) = 4.01 octaves
//   ([Man p.7] says "a five octave range"; the resistors say four).
// The wiper of a 50k pot at fraction k is 50k * k * (1 - k) in series.
inline float vcoKnobOctaves(float knob) {
	float k = clampf(knob, 0.f, 1.f);
	return 15.f * k * 100.f / (374.f + 50.f * k * (1.f - k));
}
// "Set FREQUENCY pot full CCW and adjust Init Freq trimmer for 35 HZ output
// with no CV-IN" [Man p.14]: 35 Hz at 0 V with the knob at its lowest, 565 Hz
// at its highest.
static constexpr float kVcoBottomHz = 35.f;
inline float vcoKnobHz(float knob) {
	return kVcoBottomHz * std::exp2(vcoKnobOctaves(knob));
}
/** The position of FREQUENCY that gives a frequency at 0 V. */
inline float vcoKnobForHz(float hz) {
	float lo = 0.f, hi = 1.f;
	for (int i = 0; i < 30; i++) {
		float mid = 0.5f * (lo + hi);
		if (vcoKnobHz(mid) < hz)
			lo = mid;
		else
			hi = mid;
	}
	return 0.5f * (lo + hi);
}
// The core: the pair sinks its current from C3 (C8) 1000 pF, whose other
// plate is at +15 V; the FET follower Q2/Q3 and Q4 give the falling ramp Vr.
// The comparator Q5/Q6 looks at the node of R23 18.2k (from Vr), R28 16.2k
// (to -15 V), R29 28.7k (to the collector of Q6: +15 V through 1.47k while the
// ramp runs, 0.1 V during the reset) and, through D1, R24 59k (to +15 V), all
// 1 %. Q5 lets go when D1 takes the whole 0.244 mA of R24, with the node at
// 0 V:
//   ramp ends   Vr / 18.2k = 15 / 16.2k - 0.244 mA - 15 / 30.17k   Vr =  3.36 V
//   reset ends  Vr / 18.2k = 15 / 16.2k - 0.244 mA - 0.1 / 28.7k   Vr = 12.35 V
// A4 (R30 91k, R31 82k to -15 V, R32 75k) turns it over:
//   SAWTOOTH OUT = 15 * 75 / 82 - Vr * 75 / 91: rising from 3.54 V to 10.95 V.
static constexpr float kSawLow = 15.f * 75.f / 82.f - 12.35f * 75.f / 91.f;
static constexpr float kSawHigh = 15.f * 75.f / 82.f - 3.36f * 75.f / 91.f;
static constexpr float kSawSpan = kSawHigh - kSawLow;  // 7.41 V
// PULSE OUT: the comparator A6 (301A, saturating at about 13.5 V) through
// R44 1k and D2 into R45 2.2k and the 25k of half a mixer pot: 0 V, or
// (13.5 - 0.6) * 2.02 / 3.02 = 8.6 V while the threshold is above the
// sawtooth, that is for the first part of each cycle.
static constexpr float kPulseHigh = (13.5f - 0.6f) * 2.02f / 3.02f;
// PULSE WIDTH: "from 10% to 90% duty cycle" [Man p.7], printed 10% and 90% on
// [Panel]; the trimmer INIT PW makes it 50 % at the centre [Man p.14].
// (A5 adds P503, 50k to -15 V, through R40 180k over R41 100k: a threshold
// that moves by 8.33 V for a sawtooth of 7.41 V, 112 % nominal. The printed
// figures are kept.)
inline float pulseWidth(float knob) {
	return 0.1f + 0.8f * clampf(knob, 0.f, 1.f);
}
// MODULATION pot P502 (P505): 50k with its centre grounded, the source on the
// wiper through R501 (R502) 22k. Its left end goes to the frequency summer
// through R18 (R63) 1M, its right end to the pulse-width summer A5 through
// R34 (R79) 47k. With the wiper at fraction x of a half (25k) towards an end
// whose load is RL, the wiper sees Rg = 25k x // (25k (1 - x) + RL) and the
// end gets Rg / (22k + Rg) / (25k (1 - x) + RL) of the source, as a current.
inline float modPotCurrent(float x, float loadK) {
	x = clampf(x, 0.f, 1.f);
	float up = 25.f * (1.f - x) + loadK, down = 25.f * x;
	float rg = down * up / (down + up);
	return rg / (22.f + rg) / up;  // per kilohm
}
/** Octaves per volt of the source: 0.053 at the end of the travel. */
inline float fmOctPerVolt(float x) {
	return 100.f * modPotCurrent(x, 1000.f);
}
/** Duty cycle lost per volt of the source: R41 100k turns the current into
0.906 V of threshold at the end of the travel, over a sawtooth of 7.41 V:
12 % per volt. A positive voltage narrows the pulse. */
inline float pwmPerVolt(float x) {
	return 100.f * modPotCurrent(x, 47.f) / kSawSpan;
}
// SYNC (SS503, on the one-sheet drawing): SYNC OUT of VCO 1 (Q9, a pulse at
// each reset) into SYNC IN of VCO 2 (Q17, which forces the reset): VCO 2
// starts its cycle again each time VCO 1 does.

// --- Mixer [Sch p.4] ---------------------------------------------------------------
// Three 50k pots with the centre grounded: sawtooth at the left end and pulse
// at the right one (VCO 1: P515, VCO 2: P514), external inputs 1 and 2 (P513).
// Each wiper goes through 0.15 uF and 220k (C15-C17, R155-R137) into the
// summing input of A12, whose feedback is R139 100k: at the end of the travel
// a gain of 100 / 220, less in between because the wiper adds 25k x (1 - x).
// The capacitors remove the 7 V of the sawtooth: 4.8 Hz.
inline float mixGain(float x) {
	x = clampf(x, 0.f, 1.f);
	return x * 100.f / (220.f + 25.f * x * (1.f - x));
}
static constexpr float kMixCouplingHz = 1.f / (2.f * kPi * 220e3f * 0.15e-6f);

// --- Filter [Sch p.4, Man p.15] -------------------------------------------------------
// A state-variable filter: the summer A12 (its output is the high-pass), two
// integrators made of a CA3080 (A13, A15) into 300 pF (C20, C21) and a FET
// follower (Q39: band-pass, Q40: low-pass). Each CA3080 sees the previous
// stage through 100k over 220 ohm (R142/R144, R148/R150):
//   f = gm * (220 / 100220) / (2 pi 300 pF),  gm = Iabc / (2 kT/q)
// and its input, 22 mV for 10 V, bends as tanh(v / (2 kT/q)).
static constexpr float kOtaDrive = 220.f / 100220.f / (2.f * kVt);
// Control: the summer A19 (R169 100k) takes the FREQUENCY pot P517 (50k from
// +15 V) through R168 150k, the two CV inputs through R164 and R165 100k, the
// MODULATION pot through R166 150k; then the VOLTS/OCT trimmer and R171 47k
// over R172 1k to the pair Q41/Q42: 1 V/oct at a 100k input, so
//   FREQUENCY: 15 V * 100k / (150k + wiper) = 10 octaves, 4.62 at the centre.
inline float vcfKnobOctaves(float knob) {
	float k = clampf(knob, 0.f, 1.f);
	return 15.f * k * 100.f / (150.f + 50.f * k * (1.f - k));
}
// "Center VCO 1 FREQUENCY pot and VCF FREQUENCY pot [...] adjust VCF Init freq
// trimmer until fundamental is prominent" [Man p.15]: the centre of the filter
// knob is the centre of the VCO knob, 35 Hz * 2^1.94 = 134 Hz. So the knob
// alone goes from 5.5 Hz to 5.6 kHz; the modulation takes it further.
inline float vcfHzOfOctaves(float octaves) {
	static const float centreHz = vcoKnobHz(0.5f);
	static const float centreOct = vcfKnobOctaves(0.5f);
	return centreHz * std::exp2(clampf(octaves - centreOct, -16.f, 16.f));
}
inline float vcfKnobHz(float knob) {
	return vcfHzOfOctaves(vcfKnobOctaves(knob));
}
// MODULATION pot P518 (50k, centre grounded): the source at one end, the
// source inverted by A18 (R161, R162 100k) at the other, the wiper through
// R166 150k: at the ends 100 / 150 = 0.67 octave per volt, 7.3 octaves for
// the 11 V of ENV 2 and +/-2.7 for the LFO.
inline float vcfModOctPerVolt(float x) {
	x = clampf(x, 0.f, 1.f);
	return x * 100.f / (150.f + 25.f * x * (1.f - x));
}
// RESONANCE. The band-pass (A14) comes back to the summing input of A12
// through C22 0.33 uF by two ways:
//   - the pot P516 (50k from the band-pass to ground), its wiper through R157
//     33k: with the wiper at fraction p from ground,
//         damping 1/Q = 100k * p / (33k + 50k p (1 - p))
//     3.03 with the wiper at the top (Q = 0.33). "When turned to the right,
//     causes peaking" [Man p.8]: the knob takes the wiper to ground, where
//     this way gives nothing at all;
//   - R159 47k over R158 10k (0.175 of the band-pass, behind 8.2k), then the
//     two diodes D11 and D12 head to tail and R156 100k. Nothing passes until
//     the diodes conduct: this way does not set the resonance, it holds it
//     back once the band-pass swings a few volts.
// (C22 makes both ways weaker under 15 Hz; that is left out.)
inline float resonanceDamping(float knob) {
	float p = 1.f - clampf(knob, 0.f, 1.f);
	return 100.f * p / (33.f + 50.f * p * (1.f - p));
}
static constexpr float kLimiterTap = 10.f / 57.f;
static constexpr float kLimiterOhms = 100e3f + 47e3f * 10e3f / 57e3f;
static constexpr float kSummerOhms = 100e3f;  // R139
// 1N4148 [Sch p.6] as an ordinary small silicon diode: Is 2.5 nA, n 1.75 (est.).
static constexpr float kDiodeIs = 2.52e-9f;
static constexpr float kDiodeVt = 1.752f * kVt;
// What is left when the wiper is at ground: the end of the track of the pot
// and the output resistance of the CA3080s. A stock SEM does not oscillate by
// itself; 1/Q = 0.02 at the very end of the knob (est.).
static constexpr float kResidualDamping = 0.02f;
// The highest frequency the CA3080s are asked for (est.): 2 mA is their limit.
static constexpr float kVcfMaxHz = 30000.f;
// Input: the 220k of the mixer over R139 100k, already in mixGain().
// NOTCH pot P519: 50k between the low-pass (left) and the high-pass (right),
// its wiper buffered by A17: a plain crossfade, half of each at the centre,
// which is the notch. The switch on the pot, SS504, at the click below the
// left end, sends the band-pass to the VCA instead [Sch p.5, Man p.8].
static constexpr float kNotchClick = -0.06f;

// --- VCA [Sch p.5] -------------------------------------------------------------------
// C23 0.15 uF, R174 100k over R175 220 ohm, the CA3080 A20, A21 with R181
// 100k. The current of A20 comes from Q43 (base grounded) through R178 47k:
//   Iabc = (control - 0.6 V) / 47k
//   gain = Iabc / (2 kT/q) * (220 / 100220) * 100k = 0.090 per volt above
//          0.6 V: 0.93 at the 10.95 V of the envelope peak.
// The 0.6 V are why the tail of a release ends instead of lingering.
static constexpr float kVcaDrop = 0.6f;
static constexpr float kVcaGainPerVolt = 220.f / 100220.f * 100e3f / (2.f * kVt) / 47e3f;
static constexpr float kVcaCouplingHz = 1.f / (2.f * kPi * 100220.f * 0.15e-6f);
// The switch SS506: ENV 1, or "ON/EXT": the VCA CONTROL INPUT (F2), which
// R179 22k holds at +15 V when nothing drives it: (15 - 0.6) / 69k, the same
// current as 10.4 V on the ENV side.
static constexpr float kVcaOnVolts = kVcaDrop + (15.f - kVcaDrop) * 47.f / 69.f;
// Volts at the audio jacks for one volt of the hardware (est.): the SEM gives
// about 3 V peak to peak for one sawtooth; this brings the panel as it opens
// to about +/-5 V.
static constexpr float kAudioScale = 1.5f;

// --- Envelope generators [Sch p.1] ---------------------------------------------------
// One capacitor, C12 (C14) 4.7 uF, read by the follower Q23/Q24 through R107
// 300 ohm, with R108 9.1k and R109 15k to -15 V:
//   out = (Vcap - 0.6 - 0.187) / 1.0124
//   attack   Q21 charges it from +15 V through R97 470 ohm and ATTACK (1M):
//            towards (14.9 - 0.79) / 1.012 = 13.9 V, time constant 2.2 ms to
//            4.7 s. D6 ends the attack when the node of R108 and R109,
//            0.622 * out - 5.66, lifts the base of Q20 through a diode:
//            1.16 V, out = 10.95 V, after 1.54 time constant.
//   decay    Q25 empties it through DECAY (1M) into the emitter of Q26, which
//            follows the SUSTAIN pot. With DECAY at zero it is Q25 that sets
//            the pace: taken as 1k (est.).
//   sustain  P509 (50k from +15 V) through R111 7.5k over R112 22k: at most
//            11.19 V on the base of Q26, which is the peak of the attack once
//            the two junctions and R107 are counted; the 29.5k load bends the
//            law (4.0 V at the centre).
//   release  when the gate ends D7 pulls the emitter of Q26 down to a diode
//            above ground: the capacitor empties through the same DECAY pot.
//            There is no release control: the decay is the release.
// A gate that ends during the attack ends the attack (strap B to E).
static constexpr float kEnvCap = 4.7e-6f;
static constexpr float kEnvAttackTarget = (14.9f - 0.787f) / 1.0124f;
static constexpr float kEnvPeak = (1.16f + 15.f * 9.1f / 24.1f) / (1.f - 9.1f / 24.1f);
static constexpr float kEnvDecayMinOhms = 1000.f;
inline float envAttackTau(float knob) {
	return (470.f + 1e6f * taperA(knob)) * kEnvCap;
}
/** Time to reach the peak from rest. */
inline float envAttackSeconds(float knob) {
	return envAttackTau(knob) * std::log(kEnvAttackTarget / (kEnvAttackTarget - kEnvPeak));
}
inline float envDecayTau(float knob) {
	return (kEnvDecayMinOhms + 1e6f * taperA(knob)) * kEnvCap;
}
inline float envSustainVolts(float knob) {
	float k = clampf(knob, 0.f, 1.f);
	float base = 15.f * k * 22.f / (29.5f + 50.f * k * (1.f - k));
	return clampf((base - 0.137f) / 1.0124f, 0.f, kEnvPeak);
}
// Gate: Q27 (Q37) through R101 and R102, 94k, conducts above one junction.
// On above 1 V, off below 0.5 V (est.).
static constexpr float kGateOn = 1.f, kGateOff = 0.5f;

// --- LFO [Sch p.2] ----------------------------------------------------------------------
// Integrator A22 (C26 0.15 uF) and Schmitt trigger A25 (R199 10k, R200 33k):
// a triangle of +/-Vsat * 10 / 33 = +/-4.1 V. The integrator is fed through
// R201 390k from the wiper of the LFO pot P520 (1M from the output of A25,
// R504 4.7k to ground):
//   f = (33 / 10) / (4 * 0.15 uF * 390k) = 14.1 Hz at the top
//   times (4.7k + k 1M) / 1.0047M, times 390k / (390k + wiper) elsewhere:
//   0.065 Hz at the bottom.
// The triangle then goes through R193 47k over R194 1k into the CA3080 A23
// (Iabc = 29.3 V / 150k, R197 22k): 85 mV, enough to round it into a sine of
// 4.30 V * tanh(1.65) = 4.0 V, which A24 gives to the three source switches
// and to LFO OUT.
static constexpr float kLfoTopHz = 3.3f / (4.f * 0.15e-6f * 390e3f);
inline float lfoHz(float knob) {
	float k = taperA(knob);
	float up = 1000.f * (1.f - k), down = 4.7f + 1000.f * k;
	float wiper = up * down / (up + down);
	return kLfoTopHz * down / 1004.7f * 390.f / (390.f + wiper);
}
static constexpr float kLfoShape = 13.5f * 10.f / 33.f / 48.f / (2.f * kVt);
static constexpr float kLfoVolts = 29.3f / 150e3f * 22e3f;
// LFO TRIGGER INPUT (G1): a rising edge makes Q46 empty C26 through R191
// 4.7k (0.7 ms): the triangle starts again from zero.

// --- Patch points the SEM does not have ---------------------------------------------
// Added for Rack after the connectors of the board: each one reaches a node
// that is in the circuit, none adds a circuit. Unplugged, they change nothing:
// the engine gives the same samples as before they existed.
//   Control voltages added to a knob: 10 V for its whole travel (5 V each way
//   for VCF MODULATION, whose centre is zero), the sum kept within the travel.
//   PULSE WIDTH: the knob spans 10 % to 90 %, so 8 % per volt; like the
//   MODULATION pot, the voltage can take the width further, to 0 or 100 %.
static constexpr float kPwPerVolt = 0.08f;
//   LFO TRI: the triangle of the integrator A22, before the CA3080 rounds it.
static constexpr float kLfoTriVolts = 13.5f * 10.f / 33.f;
//   LFO SQUARE: the Schmitt trigger A25, which swings between the rails;
//   brought down to +/-5 V.
static constexpr float kLfoSquareVolts = 5.f;
//   VCO 1 SYNC OUT: Q9 gives a pulse at each reset of VCO 1. Here: 10 V for
//   the first half of each cycle, so that the rising edge is the reset.
//   VCO 2 SYNC IN: Q17, which forces the reset of VCO 2, on a rising edge.
//   MIX OUT: what the three mixer pots send to the summer A12, as a voltage
//   (in the circuit they are currents into its input), times kAudioScale.

// --- The panel ----------------------------------------------------------------------------

enum Source { SRC_ENV, SRC_EXT, SRC_LFO };

enum InputId {
	IN_VCO1_CV,   // B1
	IN_VCO1_MOD,  // A1
	IN_VCO2_CV,   // D1
	IN_VCO2_MOD,  // E1
	IN_VCF_CV,    // H1
	IN_VCF_MOD,   // H3
	IN_EXT1,      // L
	IN_EXT2,      // M
	IN_GATE1,     // X2
	IN_GATE2,     // Y2
	IN_LFO_TRIG,  // G1
	IN_VCA_CTRL,  // F2
	// Added for Rack; appended, the ids above are in saved patches.
	IN_PW1_CV,          // added to PULSE WIDTH of VCO 1, 8 % per volt
	IN_PW2_CV,          // added to PULSE WIDTH of VCO 2
	IN_VCO2_SYNC,       // a rising edge resets VCO 2
	IN_RES_CV,          // added to RESONANCE, 10 V for the travel
	IN_VCF_MOD_CV,      // added to VCF MODULATION, 5 V from the centre to an end
	IN_ENV1_ATTACK_CV,  // added to the knob, 10 V for the travel
	IN_ENV1_DECAY_CV,
	IN_ENV2_ATTACK_CV,
	IN_ENV2_DECAY_CV,
	IN_LFO_CV,          // added to the LFO knob, 10 V for the travel
	IN_VCA_CV,          // linear gain after the VCA control, 0..10 V, unity unplugged
	IN_COUNT
};

enum OutputId {
	OUT_VCO1_SAW,    // A2
	OUT_VCO1_PULSE,  // A3
	OUT_VCO2_SAW,    // E2
	OUT_VCO2_PULSE,  // E3
	OUT_LP,          // K3
	OUT_BP,          // J3
	OUT_HP,          // J1
	OUT_NOTCH,       // K1
	OUT_ENV1,        // X1
	OUT_ENV2,        // Y1
	OUT_LFO,         // G3
	OUT_VCA,         // I1
	// Added for Rack; appended.
	OUT_VCO1_SYNC,   // 10 V for the first half of each cycle of VCO 1
	OUT_MIX,         // the mixer, before the filter
	OUT_LFO_TRI,     // +/-4.1 V
	OUT_LFO_SQUARE,  // +/-5 V
	OUT_COUNT
};

/** The knobs: 0..1, or -1..1 for those with a centre. Only floats and ints,
so that two sets can be compared byte for byte. */
struct Params {
	float vco1Freq = 0.5f, vco1Mod = 0.f, vco1Pw = 0.5f;
	int vco1Source = SRC_ENV;
	float vco2Freq = 0.5f, vco2Mod = 0.f, vco2Pw = 0.5f;
	int vco2Source = SRC_ENV;
	int sync = 0;
	float vcfFreq = 1.f, vcfRes = 0.f, vcfMod = 0.f;
	int vcfSource = SRC_ENV;
	/** Below kNotchClick: band-pass. 0: low-pass, 0.5: notch, 1: high-pass. */
	float notch = 0.f;
	/** -1: sawtooth (or EXT 1), +1: pulse (or EXT 2), 0: off. */
	float mixVco1 = -1.f, mixVco2 = 0.f, mixExt = 0.f;
	float env1Attack = 0.f, env1Decay = 0.f, env1Sustain = 1.f;
	float env2Attack = 0.f, env2Decay = 0.f, env2Sustain = 1.f;
	float lfo = 0.5f;
	/** The VCA switch: 0 ENV 1, 1 ON/EXT. */
	int vcaOn = 0;
};

/** The panel as the module opens: two sawtooths a few cents apart at C4 for
0 V, the low-pass at 390 Hz with a little resonance (Q = 1.1), ENV 2 opening
it by two octaves at each note, an attack of a tenth of a second and a release
of about a second. */
inline Params panelDefaults() {
	Params p;
	p.vco1Freq = vcoKnobForHz(kFreqC4);
	p.vco2Freq = vcoKnobForHz(kFreqC4 * 1.004f);
	p.mixVco1 = -1.f;
	p.mixVco2 = -0.8f;
	p.vcfFreq = 0.66f;
	p.vcfRes = 0.6f;
	p.vcfMod = 0.3f;
	p.vcfSource = SRC_ENV;
	p.env1Attack = 0.1f;
	p.env1Decay = 0.62f;
	p.env1Sustain = 0.9f;
	p.env2Attack = 0.12f;
	p.env2Decay = 0.6f;
	p.env2Sustain = 0.45f;
	p.lfo = 0.5f;
	return p;
}

struct Inputs {
	float v[IN_COUNT] = {};
	/** A cable is plugged: it breaks the jumper or the resistor behind it. */
	bool on[IN_COUNT] = {};
};

struct Outputs {
	float v[OUT_COUNT] = {};
	/** The LED of the pot board (D502): the gate of ENV 1. */
	bool led = false;
};

/** A knob (0..1) moved by a control voltage, 10 V for its whole travel. */
inline float knobCv(float knob, float cv) {
	return clampf(knob + 0.1f * cv, 0.f, 1.f);
}

/** Linear up to 9 V, then a soft knee that ends at 12 V: the op-amps. */
inline float outputClip(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 9.f)
		return v;
	float over = (a - 9.f) / 3.f;
	float y = 9.f + 3.f * (over / (1.f + over));
	return v < 0.f ? -y : y;
}

/** Schmitt trigger for a gate input. */
struct Gate {
	bool high = false;
	bool process(float v) {
		if (high) {
			if (v < kGateOff)
				high = false;
		}
		else if (v > kGateOn)
			high = true;
		return high;
	}
};

// --- Oscillator -------------------------------------------------------------------------------

/** A wave made of straight pieces and steps. Each step is replaced by the
polynomial band-limited step, which touches the sample before it and the
sample after it: the wave is given one sample late so that the first of the
two can still be corrected. */
struct StepWave {
	float held = 0.f, before = 0.f, after = 0.f;

	/** A step of `height` that happened `x` samples (0..1) before this one. */
	void step(float height, float x) {
		before += height * 0.5f * x * x;
		after -= height * 0.5f * (1.f - x) * (1.f - x);
	}
	/** Takes the plain value of this sample, gives the previous one. */
	float push(float value) {
		float out = held + before;
		held = value + after;
		before = after = 0.f;
		return out;
	}
	void reset() {
		held = before = after = 0.f;
	}
};

/** The sawtooth core and the pulse cut from it by the comparator. Sawtooth
0..1, pulse 0 or 1. */
struct Vco {
	float phase = 0.f;
	bool high = true;
	StepWave sawWave, pulseWave;
	float saw = 0.f, pulse = 0.f;
	/** Set by step(): the core was reset, `wrapX` samples ago. */
	bool wrapped = false;
	float wrapX = 0.f;

	void reset() {
		phase = 0.f;
		high = true;
		sawWave.reset();
		pulseWave.reset();
		saw = pulse = 0.f;
		wrapped = false;
	}

	void setLevel(bool level, float x) {
		if (level != high) {
			pulseWave.step(level ? 1.f : -1.f, x);
			high = level;
		}
	}

	/** Runs from time t0 to t1 (in samples, within this step). */
	void run(float t0, float t1, float dt, float width) {
		float t = t0;
		for (int guard = 0; guard < 4; guard++) {
			float toFall = (high && phase < width) ? (width - phase) / dt : 1e9f;
			float toWrap = (1.f - phase) / dt;
			float next = std::min(toFall, toWrap);
			if (t + next > t1)
				break;
			t += next;
			if (toFall <= toWrap) {
				phase = width;
				setLevel(false, 1.f - t);
			}
			else {
				phase = 0.f;
				sawWave.step(-1.f, 1.f - t);
				setLevel(width > 0.f, 1.f - t);
				wrapped = true;
				wrapX = 1.f - t;
			}
		}
		phase += (t1 - t) * dt;
	}

	/** One sample. `width` is the part of the cycle the pulse is high; with
	`sync`, the core is reset `syncX` samples before the end of this step. */
	void step(float hz, float sampleTime, float width, bool sync, float syncX) {
		float dt = clampf(hz * sampleTime, 1e-7f, 0.45f);
		width = clampf(width, 0.f, 1.f);
		wrapped = false;
		if (sync) {
			float t = clampf(1.f - syncX, 0.f, 1.f);
			run(0.f, t, dt, width);
			sawWave.step(-phase, syncX);
			phase = 0.f;
			setLevel(width > 0.f, syncX);
			wrapped = true;
			wrapX = syncX;
			run(t, 1.f, dt, width);
		}
		else
			run(0.f, 1.f, dt, width);
		if (phase >= 1.f)
			phase -= 1.f;
		// The width has moved past the ramp (pulse-width modulation).
		setLevel(phase < width, 0.f);
		saw = sawWave.push(phase);
		pulse = pulseWave.push(high ? 1.f : 0.f);
	}
};

// --- Filter --------------------------------------------------------------------------------------

/** The state-variable filter, integrated by the trapezoidal rule. The two
things that are not straight lines, the tanh of each CA3080 and the diodes of
the limiter, are each replaced by the straight line through zero and their
last value: the damping stays positive and the gains at most one, so the
filter cannot run away whatever the modulation. */
struct Svf {
	float s1 = 0.f, s2 = 0.f;
	float hp = 0.f, bp = 0.f, lp = 0.f;
	float diode = 0.f;  // current in the limiter, amperes

	void reset() {
		s1 = s2 = hp = bp = lp = diode = 0.f;
	}

	/** tanh(x) / x. */
	static float bend(float x) {
		float a = std::fabs(x);
		return a < 1e-3f ? 1.f : std::tanh(a) / a;
	}

	/** The current that a voltage v (positive) at the tap of the band-pass
	pushes through R156 and the two diodes: v = i R + n Vt asinh(i / (2 Is)).
	Newton's method from the last answer; the curve bends one way only, so
	from below it climbs to the root without passing it, and from above it
	lands below at the first step. Whatever happens the answer is kept
	between nothing and what R156 alone would let through. */
	float limiter(float v) {
		float i = diode;
		for (int n = 0; n < 3; n++) {
			float u = i / (2.f * kDiodeIs);
			float f = i * kLimiterOhms + kDiodeVt * std::asinh(u) - v;
			float df = kLimiterOhms + kDiodeVt / (2.f * kDiodeIs * std::sqrt(1.f + u * u));
			i = std::max(0.f, i - f / df);
		}
		diode = std::isfinite(i) ? clampf(i, 0.f, v / kLimiterOhms) : 0.f;
		return diode;
	}

	/** g = tan(pi f / rate); `damping` is 1/Q from the knob; `in` is what the
	mixer adds at the summer. */
	void step(float g, float damping, float in) {
		float d = damping;
		// Under 20 mV at the tap the diodes pass less than 3 nA.
		float swing = std::fabs(bp);
		if (swing > 0.02f / kLimiterTap)
			d += kSummerOhms * limiter(kLimiterTap * swing) / swing;
		else
			diode = 0.f;
		float g1 = g * bend(hp * kOtaDrive);
		float g2 = g * bend(bp * kOtaDrive);
		hp = (in - s2 - (d + g2) * s1) / (1.f + d * g1 + g1 * g2);
		bp = g1 * hp + s1;
		lp = g2 * bp + s2;
		s1 = bp + g1 * hp;
		s2 = lp + g2 * bp;
		if (!std::isfinite(s1 + s2 + hp + bp + lp))
			reset();
	}
};

/** One real pole, used as a coupling capacitor. */
struct Coupling {
	float y = 0.f;
	float process(float x, float k) {
		y += (x - y) * k;
		return x - y;
	}
};

inline float poleGain(float hz, float sampleTime) {
	return 1.f - std::exp(-2.f * kPi * clampf(hz * sampleTime, 0.f, 0.49f));
}

// --- Envelope ------------------------------------------------------------------------------------

struct Envelope {
	float v = 0.f;
	bool attacking = false, gateWas = false;

	void reset() {
		v = 0.f;
		attacking = gateWas = false;
	}

	float process(bool gate, float attackGain, float decayGain, float sustain) {
		if (gate && !gateWas)
			attacking = true;
		if (!gate)
			attacking = false;
		gateWas = gate;
		if (attacking) {
			v += (kEnvAttackTarget - v) * attackGain;
			if (v >= kEnvPeak) {
				v = kEnvPeak;
				attacking = false;
			}
		}
		else
			v += ((gate ? sustain : 0.f) - v) * decayGain;
		return v;
	}
};

// --- What the knobs come to ------------------------------------------------------------------------

/** Everything that depends on the knobs alone, worked out again only when
one of them has moved. */
struct Settings {
	Params params;
	float sampleTime = 0.f;
	bool valid = false;

	float oct1 = 0.f, oct2 = 0.f, width1 = 0.5f, width2 = 0.5f;
	float fm1 = 0.f, pwm1 = 0.f, fm2 = 0.f, pwm2 = 0.f;
	float vcfOct = 0.f, vcfMod = 0.f, damping = 1.f;
	float mix1 = 0.f, mix2 = 0.f, mixExt = 0.f;
	float notch = 0.f;
	bool bandpass = false;
	float attack1 = 1.f, decay1 = 1.f, sustain1 = 0.f;
	float attack2 = 1.f, decay2 = 1.f, sustain2 = 0.f;
	float lfoStep = 0.f;
	float mixPole = 0.f, vcaPole = 0.f;

	void update(const Params& p, float dt) {
		if (valid && dt == sampleTime && std::memcmp(&p, &params, sizeof(Params)) == 0)
			return;
		params = p;
		sampleTime = dt;
		valid = true;

		oct1 = vcoKnobOctaves(p.vco1Freq);
		oct2 = vcoKnobOctaves(p.vco2Freq);
		width1 = pulseWidth(p.vco1Pw);
		width2 = pulseWidth(p.vco2Pw);
		fm1 = p.vco1Mod < 0.f ? fmOctPerVolt(-p.vco1Mod) : 0.f;
		pwm1 = p.vco1Mod > 0.f ? pwmPerVolt(p.vco1Mod) : 0.f;
		fm2 = p.vco2Mod < 0.f ? fmOctPerVolt(-p.vco2Mod) : 0.f;
		pwm2 = p.vco2Mod > 0.f ? pwmPerVolt(p.vco2Mod) : 0.f;

		vcfOct = vcfKnobOctaves(p.vcfFreq);
		vcfMod = (p.vcfMod < 0.f ? -1.f : 1.f) * vcfModOctPerVolt(std::fabs(p.vcfMod));
		damping = resonanceDamping(p.vcfRes) + kResidualDamping;
		mix1 = mixGain(std::fabs(p.mixVco1));
		mix2 = mixGain(std::fabs(p.mixVco2));
		mixExt = mixGain(std::fabs(p.mixExt));
		bandpass = p.notch < kNotchClick;
		notch = clampf(p.notch, 0.f, 1.f);

		attack1 = lagGain(dt, envAttackTau(p.env1Attack));
		decay1 = lagGain(dt, envDecayTau(p.env1Decay));
		sustain1 = envSustainVolts(p.env1Sustain);
		attack2 = lagGain(dt, envAttackTau(p.env2Attack));
		decay2 = lagGain(dt, envDecayTau(p.env2Decay));
		sustain2 = envSustainVolts(p.env2Sustain);

		// The triangle runs between -1 and +1: four units per period.
		lfoStep = 4.f * lfoHz(p.lfo) * dt;
		mixPole = poleGain(kMixCouplingHz, dt);
		vcaPole = poleGain(kVcaCouplingHz, dt);
	}
};

// --- The module -------------------------------------------------------------------------------------

struct Engine {
	float sampleRate = 48000.f, sampleTime = 1.f / 48000.f;
	Settings set;
	Vco vco1, vco2;
	Svf vcf;
	// (2026-11-05, PushRack "Analog character") Set by the host, off here
	// (the replica, to the sample): octaves added to each VCO (the drift),
	// and the filter at twice the rate (the shared half-band of
	// core/Halfband.hpp around it: the tanh of its two OTAs fold back less).
	float drift[2] = {};
	bool filter2x = false;
	halfband::Up2<> vcfUp;
	halfband::Down2<> vcfDownLp, vcfDownBp, vcfDownHp;
	Envelope env1, env2;
	Gate gate1, gate2, lfoTrig, vco2Sync;
	float vco2SyncWas = 0.f;
	Coupling mixC1, mixC2, mixC3, vcaC;
	float lfoTri = 0.f, lfoDir = 1.f;

	void setSampleRate(float rate) {
		sampleRate = clampf(rate, 8000.f, 768000.f);
		sampleTime = 1.f / sampleRate;
		set.valid = false;
	}

	void reset() {
		vco1.reset();
		vco2.reset();
		vcf.reset();
		vcfUp.reset();
		vcfDownLp.reset();
		vcfDownBp.reset();
		vcfDownHp.reset();
		env1.reset();
		env2.reset();
		gate1 = Gate();
		gate2 = Gate();
		lfoTrig = Gate();
		vco2Sync = Gate();
		vco2SyncWas = 0.f;
		mixC1 = mixC2 = mixC3 = vcaC = Coupling();
		lfoTri = 0.f;
		lfoDir = 1.f;
	}

	static float source(int which, float env, float ext, float lfo) {
		return which == SRC_ENV ? env : (which == SRC_EXT ? ext : lfo);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		set.update(p, sampleTime);
		const Settings& s = set;
		float v[IN_COUNT];
		for (int i = 0; i < IN_COUNT; i++)
			v[i] = in.on[i] ? sane(in.v[i]) : 0.f;

		// --- Envelopes ---------------------------------------------------------
		bool g1 = gate1.process(v[IN_GATE1]);
		// The gate jumper: ENV 2 follows the gate of ENV 1.
		bool g2 = in.on[IN_GATE2] ? gate2.process(v[IN_GATE2]) : g1;
		// The time knobs, moved by their control voltages (v is 0 when the jack
		// is empty: then the gains of the knobs alone are used as they are).
		float attack1 = s.attack1, decay1 = s.decay1, attack2 = s.attack2, decay2 = s.decay2;
		if (v[IN_ENV1_ATTACK_CV] != 0.f)
			attack1 = lagGain(sampleTime, envAttackTau(knobCv(p.env1Attack, v[IN_ENV1_ATTACK_CV])));
		if (v[IN_ENV1_DECAY_CV] != 0.f)
			decay1 = lagGain(sampleTime, envDecayTau(knobCv(p.env1Decay, v[IN_ENV1_DECAY_CV])));
		if (v[IN_ENV2_ATTACK_CV] != 0.f)
			attack2 = lagGain(sampleTime, envAttackTau(knobCv(p.env2Attack, v[IN_ENV2_ATTACK_CV])));
		if (v[IN_ENV2_DECAY_CV] != 0.f)
			decay2 = lagGain(sampleTime, envDecayTau(knobCv(p.env2Decay, v[IN_ENV2_DECAY_CV])));
		float e1 = env1.process(g1, attack1, decay1, s.sustain1);
		float e2 = env2.process(g2, attack2, decay2, s.sustain2);

		// --- LFO -----------------------------------------------------------------
		bool trigWas = lfoTrig.high;
		if (lfoTrig.process(v[IN_LFO_TRIG]) && !trigWas)
			lfoTri = 0.f;
		float lfoStep = s.lfoStep;
		if (v[IN_LFO_CV] != 0.f)
			lfoStep = 4.f * lfoHz(knobCv(p.lfo, v[IN_LFO_CV])) * sampleTime;
		lfoTri += lfoDir * lfoStep;
		if (lfoTri > 1.f) {
			lfoTri = 2.f - lfoTri;
			lfoDir = -1.f;
		}
		else if (lfoTri < -1.f) {
			lfoTri = -2.f - lfoTri;
			lfoDir = 1.f;
		}
		float lfo = kLfoVolts * std::tanh(kLfoShape * lfoTri);

		// --- VCOs ----------------------------------------------------------------
		float src1 = source(p.vco1Source, e1, v[IN_VCO1_MOD], lfo);
		float src2 = source(p.vco2Source, e2, v[IN_VCO2_MOD], lfo);
		float cv1 = v[IN_VCO1_CV];
		// The CV jumper: VCO 2 follows the control voltage of VCO 1.
		float cv2 = in.on[IN_VCO2_CV] ? v[IN_VCO2_CV] : cv1;
		float hz1 = kVcoBottomHz * std::exp2(clampf(s.oct1 + cv1 + s.fm1 * src1 + drift[0], -12.f, 12.f));
		float hz2 = kVcoBottomHz * std::exp2(clampf(s.oct2 + cv2 + s.fm2 * src2 + drift[1], -12.f, 12.f));
		float width1 = s.width1 - s.pwm1 * src1, width2 = s.width2 - s.pwm2 * src2;
		if (v[IN_PW1_CV] != 0.f)
			width1 += kPwPerVolt * v[IN_PW1_CV];
		if (v[IN_PW2_CV] != 0.f)
			width2 += kPwPerVolt * v[IN_PW2_CV];
		vco1.step(std::min(hz1, 20000.f), sampleTime, width1, false, 0.f);
		// VCO 2 is reset by VCO 1 (the SYNC switch) or by its own SYNC IN; the
		// edge is placed within the sample where it crossed the threshold.
		bool sync = p.sync && vco1.wrapped;
		float syncX = vco1.wrapX;
		bool syncWas = vco2Sync.high;
		if (vco2Sync.process(v[IN_VCO2_SYNC]) && !syncWas && !sync) {
			float rise = v[IN_VCO2_SYNC] - vco2SyncWas;
			sync = true;
			syncX = rise > 1e-6f ? clampf((v[IN_VCO2_SYNC] - kGateOn) / rise, 0.f, 1.f) : 0.f;
		}
		vco2SyncWas = v[IN_VCO2_SYNC];
		vco2.step(std::min(hz2, 20000.f), sampleTime, width2, sync, syncX);
		float saw1 = kSawLow + kSawSpan * vco1.saw, pulse1 = kPulseHigh * vco1.pulse;
		float saw2 = kSawLow + kSawSpan * vco2.saw, pulse2 = kPulseHigh * vco2.pulse;

		// --- Mixer -----------------------------------------------------------------
		float a = mixC1.process(p.mixVco1 < 0.f ? saw1 : pulse1, s.mixPole) * s.mix1;
		float b = mixC2.process(p.mixVco2 < 0.f ? saw2 : pulse2, s.mixPole) * s.mix2;
		float c = mixC3.process(p.mixExt < 0.f ? v[IN_EXT1] : v[IN_EXT2], s.mixPole) * s.mixExt;
		// A12 inverts.
		float sum = -(a + b + c);

		// --- Filter ----------------------------------------------------------------
		float srcF = source(p.vcfSource, e2, v[IN_VCF_MOD], lfo);
		float vcfMod = s.vcfMod, damping = s.damping;
		if (v[IN_VCF_MOD_CV] != 0.f) {
			float k = clampf(p.vcfMod + 0.2f * v[IN_VCF_MOD_CV], -1.f, 1.f);
			vcfMod = (k < 0.f ? -1.f : 1.f) * vcfModOctPerVolt(std::fabs(k));
		}
		if (v[IN_RES_CV] != 0.f)
			damping = resonanceDamping(knobCv(p.vcfRes, v[IN_RES_CV])) + kResidualDamping;
		float hz = vcfHzOfOctaves(s.vcfOct + v[IN_VCF_CV] + vcfMod * srcF);
		hz = clampf(hz, 0.5f, std::min(kVcfMaxHz, 0.45f * sampleRate));
		float vlp, vbp, vhp;
		if (filter2x) {
			float a, b;
			vcfUp.process(sum, a, b);
			float g = std::tan(0.5f * kPi * hz * sampleTime);
			vcf.step(g, damping, a);
			float lp0 = vcf.lp, bp0 = vcf.bp, hp0 = vcf.hp;
			vcf.step(g, damping, b);
			vlp = vcfDownLp.process(lp0, vcf.lp);
			vbp = vcfDownBp.process(bp0, vcf.bp);
			vhp = vcfDownHp.process(hp0, vcf.hp);
		}
		else {
			vcf.step(std::tan(kPi * hz * sampleTime), damping, sum);
			vlp = vcf.lp;
			vbp = vcf.bp;
			vhp = vcf.hp;
		}
		float notch = vlp + (vhp - vlp) * s.notch;

		// --- VCA -------------------------------------------------------------------
		float control = e1;
		if (p.vcaOn)
			control = in.on[IN_VCA_CTRL] ? v[IN_VCA_CTRL] : kVcaOnVolts;
		float gain = kVcaGainPerVolt * std::max(0.f, control - kVcaDrop);
		if (in.on[IN_VCA_CV])
			gain *= clampf(0.1f * v[IN_VCA_CV], 0.f, 1.f);
		float audio = vcaC.process(s.bandpass ? vbp : notch, s.vcaPole) * gain;

		out.v[OUT_VCO1_SAW] = saw1;
		out.v[OUT_VCO1_PULSE] = pulse1;
		out.v[OUT_VCO2_SAW] = saw2;
		out.v[OUT_VCO2_PULSE] = pulse2;
		out.v[OUT_LP] = outputClip(kAudioScale * vlp);
		out.v[OUT_BP] = outputClip(kAudioScale * vbp);
		out.v[OUT_HP] = outputClip(kAudioScale * vhp);
		out.v[OUT_NOTCH] = outputClip(kAudioScale * notch);
		out.v[OUT_ENV1] = e1;
		out.v[OUT_ENV2] = e2;
		out.v[OUT_LFO] = lfo;
		out.v[OUT_VCA] = outputClip(kAudioScale * audio);
		out.v[OUT_VCO1_SYNC] = vco1.phase < 0.5f ? 10.f : 0.f;
		out.v[OUT_MIX] = outputClip(kAudioScale * (a + b + c));
		out.v[OUT_LFO_TRI] = kLfoTriVolts * lfoTri;
		out.v[OUT_LFO_SQUARE] = lfoDir > 0.f ? kLfoSquareVolts : -kLfoSquareVolts;
		out.led = g1;
	}
};

}  // namespace sem
