// The MS-20: keyboard, two VCOs, mixer, high-pass and low-pass filters, VCA,
// two envelope generators, the modulation generator, and everything behind
// the patch panel (sample and hold, modulation VCA, noise, external signal
// processor). Free of <rack.hpp> so it can be rendered and tested with the
// host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Service] Korg MS-20 service notes, ref/MS20_service_notes.pdf
//       (https://archive.org/details/synthmanual-korg-ms-20-service-notes):
//       specifications (p.1), circuit diagram 1 (p.3: KLM-127, the synthesizer
//       board, with two KORG35 filter modules), circuit diagram 2 (p.4:
//       KLM-128, the patch panel board, and KLM-129, the external signal
//       processor), parts list (p.7), adjustment procedure (p.9). Component
//       references such as "R117" are those of these two diagrams; where the
//       same number exists on several boards the board is named.
//   [Study] Tim Stinchcombe, "A Study of the Korg MS10 & MS20 Filters" (2006),
//       ref/MS20_study.pdf: the Sallen-Key structure inside the KORG35 (fig.
//       3, eq. 6), its high-pass use (section 7, fig. 24), the diode-limited
//       amplifier (section 5, fig. 16), the exponential control and its
//       bunching at the top (section 3.2, fig. 14).
//   [Panel] the lettering of the front panel, ref/ph_ms20.jpg and
//       ref/ph_patch.jpg (ranges printed under the jacks, the flow chart).
// Whatever is not from one of them is marked "(est.)".
//
// The filter revision is the early one: the diagram in [Service] is the
// KORG35 version (IC9 and IC10), not the later LM13600 daughter board.
//
// Voltages follow the Rack conventions where the hardware has its own:
//   - pitch is 1 V/oct with 0 V = C4 (the MS-20 is Hz/V: 8 V for the top C,
//     half as much an octave lower [Service p.1, p.9]);
//   - triggers are positive gates (the MS-20 shorts to ground: "S-trig");
//   - audio is +/-5 V nominal.
// Control voltages keep the volts of the hardware (+/-2.5 V triangle, 0 to
// +5 V envelopes...).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ms20 {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

// --- Potentiometers [Service p.3, p.4, p.7] ----------------------------------
// The diagrams give the law of each pot: "B" is linear, "A" the audio law, "C"
// the reversed audio law. The usual A law has 15 % of the track at half
// travel; that figure and the smooth curve through it are (est.).
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
}

/** A pot used as a divider (wiper at fraction t of its track) whose wiper
feeds a resistor: what reaches the load, as a fraction of what the top of the
pot would give. `ratio` is the pot over the load resistor. */
inline float loaded(float t, float ratio) {
	t = clampf(t, 0.f, 1.f);
	return t / (1.f + ratio * t * (1.f - t));
}

/** exp(-dt / tau), 0 for a time constant of nothing. */
inline float decayFactor(float dt, float tau) {
	return tau > 1e-7f ? std::exp(-dt / tau) : 0.f;
}

// --- Keyboard [Service p.1, p.3, p.9] ---------------------------------------
// 37 keys, C to C. A chain of 403 and 427 ohm resistors gives a voltage that
// doubles with each octave (8 V for the top C, adjusted so that each C is half
// the next). The switches tap the chain towards its top: of several keys the
// highest wins (est.: read from the chain, the diagram does not say it), and
// the trigger bus is a single one: a second key does not retrigger.
// Here the keyboard gives 1 V/oct: -1 V for the lowest C, +2 V for the top C,
// so that the second C is the C4 of Rack with SCALE on 8' (est.: the absolute
// pitch of the hardware is set by the PITCH ADJ trimmers).
static constexpr int kKeys = 37;
static constexpr float kLowestKeyVolts = -1.f;
// What the top C is in Hz/V: 8 V [Service p.1]. So 0 V of Rack is 2 V there.
static constexpr float kHzVoltsAtZero = 8.f / 4.f;

// --- Portamento [Service p.3, p.7] ------------------------------------------
// IC4 buffer, R30 680 ohm and VR10 (2M A) into C6 0.22 uF (polypropylene, the
// one of the parts list), buffered by the CA3140: an RC lag of 0.15 ms to
// 0.44 s. It acts on the Hz/V voltage, so the glide is a straight exponential
// in frequency, not in pitch: going up it starts fast, going down it lingers
// near the top. The FET Q23 lets the capacitor follow only while a key is
// down: it holds the last note, and a glide stops when the key is let go.
static constexpr float kPortaSeries = 680.f, kPortaPot = 2e6f, kPortaCap = 0.22e-6f;
inline float portamentoTau(float knob) {
	return (kPortaSeries + kPortaPot * taperA(knob)) * kPortaCap;
}

// --- VCOs [Service p.1, p.3] --------------------------------------------------
// Each VCO is a current-controlled sawtooth core (VCO 1: C2 6200 pF, VCO 2:
// C11 3000 pF) fed through the SCALE switch: eight 100k 0.1 % resistors in
// series, tapped so that the input resistance doubles from one position to
// the next. VCO 1: 32', 16', 8', 4'; VCO 2: 16', 8', 4', 2'.
// Everything that is not the keyboard reaches the pair Q6 / Q7 (2SC1583) as a
// base voltage: IC4 with R39 110k, then R40 5.11k over R38 100 ohm. One volt
// at a 100k input (R43, R44) is 1.1 * 100 / 5210 = 21.1 mV, and the pair
// doubles its current every 17.8 mV (25 C): 1.19 octave per volt. The panel
// and the specification call it "OCT/V" [Service p.1].
static constexpr float kFmOctPerVolt = 1.1f * 100.f / 5210.f / 0.0178f;
// MG/T.EXT and EG1/EXT: VR15 and VR16, 100k A, each into 100k.
static constexpr float kFmPotLoad = 1.f;
// MASTER TUNE: +/-100 cents [Service p.1]. (VR11 100k B between the rails
// through R36 10M gives +/-15 V * 110k / 10M * 100 / 5210 = 3.2 mV, 213 cents
// nominal; the specification is kept.)
static constexpr float kMasterTuneOct = 100.f / 1200.f;
// VCO 2 PITCH: +/-1 octave [Service p.1].
static constexpr float kPitchOct = 1.f;
// Waveforms as they reach the mixer: the white noise is 5 V peak to peak
// [Service p.4, J25] and goes to the WAVE FORM switch of VCO 1 as it is; the
// other waveforms are taken as the same 5 V peak to peak (est.: their
// dividers cannot all be read).
static constexpr float kWaveVolts = 2.5f;
// VCO 1 PW: VR9 (1M B) moves the threshold of the comparator IC2 on the
// sawtooth, "1:1 to 1:infinity" [Service p.1]: 50 % at 0, a pulse that
// thins out towards 10. That it stops at 1.5 % is (est.).
inline float pulseWidth(float knob) {
	return 0.5f * (1.f - 0.97f * clampf(knob, 0.f, 1.f));
}
// VCO 2 narrow pulse: the comparator IC6 has its threshold fixed by R70 100k
// to +15 V and R69 22k: 2.7 V. On a sawtooth of +/-5 V around 0 V (C12) that
// is 23 % of the cycle; the size of the sawtooth there is (est.).
static constexpr float kNarrowPulse = 0.23f;
// RING: the 4011 gates of IC1 combine the pulse of VCO 1 (through D1, with
// the width set by PW) and the square of VCO 2 as an exclusive OR: a product
// of two rectangular waves, not an analogue multiplier.

// --- Mixer [Service p.3] ------------------------------------------------------
// IC8, feedback R73 100k. VCO 1 LEVEL is VR13 (100k A) into R75 100k, VCO 2
// LEVEL is VR14 (100k B) into R77 100k, EXT SIGNAL IN (J13) comes in through
// R90 100k: gain 1 for each.
static constexpr float kMixPotLoad = 1.f;

// --- Filters [Service p.3, Study] --------------------------------------------
// Both are the same circuit around a KORG35: two transistors used as
// resistors R1, R2, two capacitors C1 = 3300 pF (C26, C29) and C2 = 1000 pF
// (C15, C28), an amplifier of gain k1 = 1 + 270k / 4.7k = 58.4 (R99 or R117
// over R116) with two diodes back to back across its feedback resistor, and
// the PEAK pot (VR19, VR22: 10k B) that returns part of its output to the foot
// of C1 through 5.6k over 220 ohm (R106/R107, R113/R111): at most
// 220 / 5820 = 1 / 26.5, a loop gain of 2.21 [Study p.12].
//   low-pass: the signal comes in through R1, C2 goes to ground [Study fig.3]
//   high-pass: R1 goes to ground, the signal comes in at the foot of C2; it
//       is a 6 dB/octave high-pass with a resonance [Study section 7]
static constexpr float kAmpRf = 270e3f, kAmpRg = 4.7e3f;
static constexpr float kFilterC1 = 3.3e-9f, kFilterC2 = 1e-9f;
static constexpr float kPeakDivider = 220.f / 5820.f;
static constexpr float kPeakPot = 10e3f, kPeakLoad = 5820.f;
// R1 over R2. With C1 = 3.3 C2, [Study eq. 6] oscillates when the loop gain
// reaches 1 + (1 + r) / (3.3 r). The study doubts its own first guess of 1/3
// (which would need 2.21, the very top of the pot); the two transistors are
// driven alike, so r = 1 here (est.): 1.61, reached at 8.7 on the PEAK knob
// because the 5.8k of the divider loads the pot.
static constexpr float kFilterRatio = 1.f;
// The diodes are 1S1555 [Service p.7]; taken as an ordinary small silicon
// diode, Is = 2.5 nA, n = 1.75 (est.). They start to round a signal of a
// quarter of a volt at the output of the amplifier, that is 4 mV at its
// input, and one VCO at full level is already 5.8 mV: the MS-20 filter is
// never clean, and at high PEAK it is the diodes that set the level.
static constexpr float kDiodeIs = 2.52e-9f;
static constexpr float kDiodeVt = 1.752f * 0.02585f;
// Into the high-pass: the mixer through R100 20k over R104 47 ohm.
static constexpr float kHpfInput = 47.f / 20047.f;
// Into the low-pass: the high-pass output through R108 2.2k over R109 47 ohm.
static constexpr float kLpfInput = 47.f / 2247.f;
// Cutoff control. The summer IC12 (R93 100k) takes the EG2/EXT pot (VR17 or
// VR24, 100k A) through R78 or R130 100k, the MG/T.EXT pot (VR18, VR23: 100k
// A) through R79 or R131 100k, and the CUTOFF FREQUENCY pot (VR20, VR21:
// 100k B between +15 V and -15 V) through R91 or R129 470k. The external
// inputs are "2 OCT/V" [Service p.1], so the knob is +/-15 V * 100 / 470 =
// +/-3.19 V: 12.8 octaves from end to end.
static constexpr float kCutoffOctPerVolt = 2.f;
static constexpr float kCutoffKnobVolts = 15.f * 100.f / 470.f;
static constexpr float kCutoffPotLoad = 1.f;
// The specification gives 50 Hz to 15 kHz for the knob [Service p.1], which
// is 8.2 octaves, not 12.8: the exponential converter of the KORG35 runs out
// of current at the top and the frequencies bunch up there [Study p.28, fig.
// 14]. So: 50 Hz at the bottom, a pure exponential that the converter caps as
// I / (1 + I / Imax), and the cap chosen so that the top of the knob is
// 15 kHz. Where between the two the 500 Hz of the factory adjustment
// [Service p.9] falls cannot be checked (its figure 2 is unreadable): here it
// is at 2.6 on the knob (est.).
static constexpr float kCutoffBottom = 50.f;
static constexpr float kCutoffCeiling = 15672.f;
inline float cutoffOfVolts(float volts) {
	float e = kCutoffBottom * std::exp2(kCutoffOctPerVolt * (clampf(volts, -12.f, 12.f) + kCutoffKnobVolts));
	return kCutoffCeiling * e / (kCutoffCeiling + e);
}
/** Cutoff frequency for a position of a CUTOFF FREQUENCY knob alone. */
inline float cutoffHz(float knob) {
	return cutoffOfVolts((2.f * clampf(knob, 0.f, 1.f) - 1.f) * kCutoffKnobVolts);
}
/** What the PEAK pot returns of the amplifier output. */
inline float peakFeedback(float knob) {
	float rb = kPeakPot * clampf(knob, 0.f, 1.f), ra = kPeakPot - rb;
	float down = rb * kPeakLoad / (rb + kPeakLoad);
	return down / (ra + down + 1e-3f) * kPeakDivider;
}

// --- VCA and output [Service p.3, p.1] ---------------------------------------
// Q19 (a selected 2SC945) between R123 6.2k and IC11 (R118 180k). Its control
// comes from EG 2 through R124 1M (or R126 680k, by the rank of Q19) and from
// the INITIAL GAIN jack J22 through the diode D22 and R122 1M: the two add,
// and the jack does nothing until it is a diode drop above 0 V. The gain is
// taken as proportional to that sum, full for the 5 V of the envelope peak
// (est.: the law of the transistor cannot be derived from the diagram).
static constexpr float kInitialGainDrop = 0.5f;
// Volts at SIGNAL OUT for one volt at the output of the low-pass amplifier,
// VOLUME at 10 (est.): chosen so that one sawtooth at full level through the
// open filter is about +/-5 V. (The hardware gives 2 V peak to peak.)
static constexpr float kOutScale = 20.f;

// --- Modulation generator [Service p.3, p.1] ---------------------------------
// Integrator IC14 (TL081, C22 0.1 uF) and comparator IC15. The triangle is
// 5 V peak to peak (J3), the rectangle 0 / +5 V (J7: the comparator through
// D14 and R145 4.3k over R146 2.7k). The integrator is fed from the FREQUENCY
// pot VR25 (10k B, R147 2.2k above, R148 47 ohm below), across the comparator
// output (taken as +/-13 V): 50 mV to 10.7 V. WAVE FORM (VR26, 1M B) shares
// its megohm between the rising and the falling slope through the FETs Q17 and
// Q18, so the period does not depend on it:
//   T = 5 V * 0.1 uF * 1M / V = 0.5 / V: 0.10 Hz to 21 Hz
// (specification: 0.1 to 20 Hz).
static constexpr float kMgSat = 13.f;
inline float mgHz(float knob) {
	float drive = kMgSat * (47.f + 10000.f * clampf(knob, 0.f, 1.f)) / 12247.f;
	return drive / 0.5f;
}
// The steep side of the sawtooth is what the conducting FET leaves: 0.2 % of
// the period (est.).
static constexpr float kMgEdge = 0.002f;
// TOTAL (J4) replaces the triangle; either way it goes through R71 10k over
// R72 100k and the buffer IC6 to the three MG/T.EXT knobs.
static constexpr float kTotalGain = 100.f / 110.f;

// --- Envelope generator 1 [Service p.3, p.4, p.1] ------------------------------
// Delay: C39 6.8 uF charges through VR27 (2M A) until a 4007 inverter
// switches, at half the supply: 0.69 * 2M * 6.8 uF = 9.4 s ("10 sec"). It is
// emptied through D25 and R194 3.3k when the trigger ends: 22 ms.
// Then C38 3.3 uF is switched by the 4007 to VR28 (attack, 2M A) or to VR29
// (release, 2M A, with R159 1k and R160 2k): plain RC curves of up to 6.6 s,
// which is the "10 sec" of the specification to arrive within 22 %.
// The on resistance of the 4007 switches is taken as 500 ohm (est.).
// The capacitor rests at +10 V and falls to 0 V; IC18 turns that into:
//   REVERSE OUT (J11, R164/R165 2.7k): +5 V at rest, 0 V when on
//   to the VCOs (KLM-128 R1 1k over R2 2k): -5 V at rest, 0 V when on
//   EG 1 OUT (J12, R19 1k, R18 2k to +15 V): 0 V at rest, +5 V when on
//   to the modulation VCA (R20 10k, R21 20k to +15 V): the same, 0 to +5 V
static constexpr float kEg1DelayTau = 2e6f * 6.8e-6f, kEg1DelayEmpty = 3.3e3f * 6.8e-6f;
static constexpr float kEg1Cap = 3.3e-6f, kEg1Pot = 2e6f;
static constexpr float kEg1AttackSeries = 500.f, kEg1ReleaseSeries = 3000.f;
inline float eg1DelaySeconds(float knob) {
	return 0.6931f * kEg1DelayTau * taperA(knob);
}
inline float eg1AttackTau(float knob) {
	return (kEg1AttackSeries + kEg1Pot * taperA(knob)) * kEg1Cap;
}
inline float eg1ReleaseTau(float knob) {
	return (kEg1ReleaseSeries + kEg1Pot * taperA(knob)) * kEg1Cap;
}

// --- Envelope generator 2 [Service p.3, p.1] -----------------------------------
// One capacitor, C40 6.8 uF (tantalum), behind the TL081 IC21.
//   attack   VR33 (2M A) from the divider R180 470 / R179 680 on +15 V:
//            8.87 V behind 278 ohm. Q21 ends the attack when the output
//            reaches (0.6 + 15 * 43 / 193) * 193 / 150 = 5.07 V (R181 43k,
//            R176 150k to -15 V): 0.85 time constant, 1.6 ms to 11.5 s
//            ("10 sec").
//   decay    VR32 (1M A) and R178 1k towards the SUSTAIN voltage: time
//            constant 6.8 ms to 6.8 s.
//   sustain  VR31 (10k B): 0 to 5 V [Service p.1].
//   release  VR31b (1M A) to ground: time constant up to 6.8 s; its series
//            resistance is taken as 1k (est.).
// HOLD TIME: C42 10 uF is charged at the start of the trigger and empties
// through VR34 (2M A) into a 4069 inverter: the envelope behaves as if the key
// were held for 0.69 * 2M * 10 uF = 13.9 s at most ("20 sec"), counted from
// the moment the key goes down (est.: the reading of that part of the diagram
// is not certain).
static constexpr float kEg2Cap = 6.8e-6f;
static constexpr float kEg2AttackVolts = 15.f * 680.f / 1150.f;
static constexpr float kEg2AttackSeries = 470.f * 680.f / 1150.f;
static constexpr float kEg2Peak = (0.6f + 15.f * 43.f / 193.f) * 193.f / 150.f;
static constexpr float kEg2SustainVolts = 5.f;
inline float eg2AttackTau(float knob) {
	return (kEg2AttackSeries + 2e6f * taperA(knob)) * kEg2Cap;
}
inline float eg2AttackSeconds(float knob) {
	return eg2AttackTau(knob) * std::log(kEg2AttackVolts / (kEg2AttackVolts - kEg2Peak));
}
inline float eg2DecayTau(float knob) {
	return (1000.f + 1e6f * taperA(knob)) * kEg2Cap;
}
inline float eg2HoldSeconds(float knob) {
	return 0.6931f * 2e6f * 10e-6f * taperA(knob);
}

// --- Sample and hold [Service p.4, KLM-128] ------------------------------------
// IN (J2) is buffered and reaches C1 0.1 uF through R4 470 ohm and the FET F1
// while the comparator IC2 says so: it follows the input for as long as the
// clock is active (47 us time constant) and holds when the clock ends. On the
// hardware "active" is CLOCK pulled below 1.36 V (R6 10k over R9 1k on
// +15 V); here it is a positive gate. With nothing in CLOCK (R38 220k to
// +15 V) it never samples.
static constexpr float kShTau = 470.f * 0.1e-6f;

// --- Modulation VCA [Service p.4, KLM-128] -------------------------------------
// IN (J10, R17 100k, IC3 with R15 75k), a photocoupler, IC3 again (R14 2.2k
// and the trimmer VR2). The lamp of the photocoupler is driven by TR1 from the
// CONTROL INPUT (J15, R22 10k), which EG 1 feeds (0 to +5 V) when nothing is
// plugged there. Unity gain at +5 V (the trimmer); a cadmium sulphide cell
// follows the current as a power law and takes its time: exponent 0.8, 3 ms
// up, 20 ms down (est.).
static constexpr float kMvcaExponent = 0.8f, kMvcaRise = 0.003f, kMvcaFall = 0.020f;

// --- Noise [Service p.4, KLM-128; p.1] -----------------------------------------
// TR3 (2SC644) in breakdown, TR2, IC4 with the trimmer VR3: white noise,
// 5 V peak to peak, taken as a normal law of 0.83 V RMS (six sigma).
// "Pink" is that noise through IC4 with R35 6.8k, R28 220k and C2 0.022 uF: a
// gain of 32 and a single pole at 1 / (2 pi 220k 22 nF) = 33 Hz, so it falls by
// 6 dB per octave over the whole audio band (a red noise, in fact). Its size
// depends on how far up the white noise goes: 20 kHz is assumed (est.), which
// gives 1.3 V RMS, the "5 V peak to peak" of the specification.
static constexpr float kWhiteRms = 0.83f;
static constexpr float kPinkGain = 220.f / 6.8f, kPinkPole = 32.9f, kNoiseBand = 20000.f;

// --- Wheel and momentary switch [Service p.4, p.1] ------------------------------
// The wheel is a 10k B pot with a centre click, -5 V to +5 V at its jack. The
// switch shorts its jack to ground; here it gives a positive gate.
static constexpr float kWheelVolts = 5.f;
static constexpr float kGateVolts = 10.f;
// Gate inputs: on above 2 V, off below 1 V (est.).
static constexpr float kGateOn = 2.f, kGateOff = 1.f;

// --- External signal processor [Service p.4, KLM-129; p.1] ----------------------
// Amplifier: IC7 with R51 2.2k in and, as feedback, SIGNAL LEVEL (VR7, 1M B)
// beside R53 1M: a gain of 0 to 227; then IC7 again, R49 220k over R50 10k:
// 22. It is made for microphones and guitars, and the op-amps clip at +/-13 V.
// A Rack signal of +/-5 V is taken as 5 mV there (est., the only liberty
// taken with the levels of this section), and the two outputs are brought
// back by the same amount: AMP OUT (R47 22k over R46 2.7k) is +/-5 V when the
// amplifier clips, the band-pass OUT (R39 10k over R40 2.7k) twice that.
static constexpr float kEspPad = 0.001f;
static constexpr float kEspAmpOut = 5.f / 13.f;
static constexpr float kEspBpfOut = kEspAmpOut * (2.7f / 12.7f) / (2.7f / 24.7f);
inline float espGain(float knob) {
	float x = clampf(knob, 0.f, 1.f);
	return (1e6f * x / (1.f + x)) / 2200.f * 22.f;
}
// Band-pass: LOW CUT is a two-pole high-pass (C12, C10 0.033 uF, two gangs of
// VR6 100k C with R52 2k): 1 / (2 pi R C) from 47 Hz to 2.4 kHz. HIGH CUT is a
// four-pole low-pass (C8, C9, C5, C7 0.015 uF, four gangs of VR5 100k C with
// 2k each): 104 Hz to 5.3 kHz. Equal resistors and capacitors around unity
// gain buffers: each pair is two real poles. (C5 reads "0.15" on the scan;
// taken as a misprint.) The law of the C pots is taken as exponential (est.).
inline float espLowCutHz(float knob) {
	return 47.f * std::pow(2410.f / 47.f, clampf(knob, 0.f, 1.f));
}
inline float espHighCutHz(float knob) {
	return 104.f * std::pow(5305.f / 104.f, clampf(knob, 0.f, 1.f));
}
// Envelope follower, on the output of the amplifier (not of the band-pass):
// D4, R48 1k, C1 1 uF, R3 22k: up in 1 ms, down in 22 ms; IC1 doubles it and
// R11 / R35 (2.7k) halve it again at ENV OUT.
static constexpr float kFollowerDrop = 0.6f, kFollowerRise = 0.96e-3f, kFollowerFall = 22e-3f;
// Trigger: IC1 compares twice the envelope with THRESHOLD LEVEL (VR3 10k B
// between R20 680 ohm to +15 V and R1 820 ohm): 1.07 V to 14.1 V, with R21
// 3.3k over R19 100k of hysteresis: 0.8 V.
inline float espThreshold(float knob) {
	return 15.f * (820.f + 10000.f * clampf(knob, 0.f, 1.f)) / 11500.f;
}
static constexpr float kEspHysteresis = 0.8f;
// PEAK lamp: TR5 through R5 100k with R6 150k to -15 V: lit above 11 V, just
// before the amplifier clips.
static constexpr float kEspPeakVolts = 11.f;
// F-V converter, on the output of the band-pass: a comparator, a one-shot
// (C2 12000 pF with R16 220k: 0.69 * 220k * 12 nF = 1.82 ms) and a two-pole
// smoothing filter (C11, C6 0.056 uF, R37 10k and two more gangs of the LOW
// CUT pot: 26 Hz to 237 Hz). The output is the share of the time the one-shot
// is on: 8.4 V when it never rests [Service p.1], at 1 / 1.82 ms = 549 Hz.
// That is 15.3 mV per hertz, twice the 7.65 mV per hertz of the keyboard at
// 8': CV ADJUST (VR4, 10k A over R38 1k) brings it down to unison and below.
// The jack gives 1 V/oct here: the logarithm of that Hz/V voltage. With no
// signal the hardware gives 0 V, which stops an oscillator; here the floor is
// -5 V.
static constexpr float kFvPulse = 0.6931f * 220e3f * 12e-9f;
static constexpr float kFvVolts = 8.4f;
static constexpr float kFvFloor = -5.f;
inline float fvSmoothHz(float lowCutKnob) {
	return 26.f * std::pow(237.f / 26.f, clampf(lowCutKnob, 0.f, 1.f));
}
inline float cvAdjust(float knob) {
	return (1.f + 10.f * taperA(knob)) / 11.f;
}

// -----------------------------------------------------------------------------

enum Vco1Wave { W1_TRIANGLE, W1_SAW, W1_PULSE, W1_NOISE };
enum Vco2Wave { W2_SAW, W2_SQUARE, W2_PULSE, W2_RING };

enum InputId {
	IN_TOTAL,
	IN_FREQ,
	IN_EXT_SIGNAL,
	IN_HPF_CUTOFF,
	IN_LPF_CUTOFF,
	IN_INITIAL_GAIN,
	IN_VCO12_CV,
	IN_VCO2_CV,
	IN_TRIG,
	IN_EG1_TRIG,
	IN_CLOCK,
	IN_SH,
	IN_MVCA_CONTROL,
	IN_MVCA,
	IN_ESP,
	IN_COUNT
};

enum OutputId {
	OUT_SIGNAL,
	OUT_PHONES,
	OUT_MG_TRI,
	OUT_MG_RECT,
	OUT_EG1,
	OUT_EG1_REV,
	OUT_EG2_REV,
	OUT_KBD_CV,
	OUT_TRIG,
	OUT_SH,
	OUT_MVCA,
	OUT_PINK,
	OUT_WHITE,
	OUT_WHEEL,
	OUT_MOMENTARY,
	OUT_ESP_AMP,
	OUT_ESP_BPF,
	OUT_ESP_FV,
	OUT_ESP_ENV,
	OUT_ESP_TRIG,
	OUT_COUNT
};

enum LedId { LED_MG, LED_KBD, LED_ESP_PEAK, LED_ESP_TRIG, LED_COUNT };

/** The knobs: 0..1 for 0 to 10, -1..1 for the two with a centre. */
struct Params {
	int vco1Wave = W1_SAW;
	float pw = 0.f;
	int vco1Scale = 2;  // 32', 16', 8', 4'
	int vco2Wave = W2_SAW;
	float pitch = 0.f;  // -1..1
	int vco2Scale = 1;  // 16', 8', 4', 2'
	float portamento = 0.f;
	float masterTune = 0.f;  // -1..1
	float vco1Level = 1.f, vco2Level = 0.f;
	float hpfCutoff = 0.f, hpfPeak = 0.f;
	float lpfCutoff = 1.f, lpfPeak = 0.f;
	float fmMg = 0.f, fmEg1 = 0.f;
	float hpfMg = 0.f, hpfEg2 = 0.f;
	float lpfMg = 0.f, lpfEg2 = 0.f;
	float mgWave = 0.5f, mgFreq = 0.5f;
	float eg1Delay = 0.f, eg1Attack = 0.f, eg1Release = 0.f;
	float eg2Hold = 0.f, eg2Attack = 0.f, eg2Decay = 0.f, eg2Sustain = 1.f, eg2Release = 0.f;
	float volume = 1.f;
	float espLevel = 0.f, espLowCut = 0.f, espHighCut = 1.f, espCvAdjust = 0.5f, espThreshold = 0.5f;
};

/** The panel as the module opens: one sawtooth, the low-pass half open with
a little PEAK and EG 2 on its cutoff. */
inline Params panelDefaults() {
	Params p;
	p.lpfCutoff = 0.5f;
	p.lpfPeak = 0.35f;
	p.lpfEg2 = 0.6f;
	p.eg2Decay = 0.5f;
	p.eg2Sustain = 0.5f;
	p.eg2Release = 0.3f;
	p.volume = 0.8f;
	p.espLevel = 0.3f;
	p.espThreshold = 0.3f;
	return p;
}

struct Inputs {
	float v[IN_COUNT] = {};
	/** A cable is plugged: it breaks the internal connection of that jack. */
	bool on[IN_COUNT] = {};
	/** Keys held: bit 0 is the lowest C. */
	uint64_t keys = 0;
	float wheel = 0.f;  // -1..1
	bool button = false;
};

struct Outputs {
	float v[OUT_COUNT] = {};
	bool leds[LED_COUNT] = {};
};

/** Linear up to 8 V, then a soft knee that ends at 11 V. */
inline float outputClip(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 8.f)
		return v;
	float over = (a - 8.f) / 3.f;
	float y = 8.f + 3.f * (over / (1.f + over));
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

struct Noise {
	uint32_t state = 0x1234ABCDu;
	float uniform() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (state >> 8) * (1.f / 8388608.f) - 1.f;  // -1..1
	}
	/** Close to a normal law of unit variance: four uniform draws. */
	float normal() {
		return (uniform() + uniform() + uniform() + uniform()) * 0.8660254f;
	}
};

// --- Band-limited steps and corners ---------------------------------------------

/** What to add around a step of +1 at phase 0 (t is the phase, dt its
increment): the polynomial band-limited step. */
inline float blep(float t, float dt) {
	if (t < dt) {
		float x = t / dt;
		return -0.5f * (1.f - x) * (1.f - x);
	}
	if (t > 1.f - dt) {
		float x = (t - 1.f) / dt;
		return 0.5f * (1.f + x) * (1.f + x);
	}
	return 0.f;
}

/** The same for a corner: a change of slope of +1 per sample at phase 0. */
inline float blamp(float t, float dt) {
	if (t < dt) {
		float x = 1.f - t / dt;
		return x * x * x * (1.f / 6.f);
	}
	if (t > 1.f - dt) {
		float x = 1.f + (t - 1.f) / dt;
		return x * x * x * (1.f / 6.f);
	}
	return 0.f;
}

inline float wrap(float p) {
	return p - std::floor(p);
}

/** One sawtooth core and the waves cut from it, all within -1..1. */
struct Vco {
	float phase = 0.f, dt = 0.001f;

	void advance(float hz, float sampleTime) {
		dt = clampf(hz * sampleTime, 1e-7f, 0.45f);
		phase += dt;
		if (phase >= 1.f)
			phase -= 1.f;
	}
	float saw() const {
		return 2.f * phase - 1.f - 2.f * blep(phase, dt);
	}
	/** High for the first `width` of the cycle. */
	float pulse(float width) const {
		float w = clampf(width, dt, 1.f - dt);
		float y = phase < w ? 1.f : -1.f;
		y += 2.f * blep(phase, dt);
		y -= 2.f * blep(wrap(phase - w), dt);
		return y;
	}
	/** The sawtooth folded on itself: down at the reset, up at mid cycle. */
	float triangle() const {
		float y = 1.f - 4.f * std::fabs(phase - 0.5f);
		y += 8.f * dt * blamp(phase, dt);
		y -= 8.f * dt * blamp(wrap(phase + 0.5f), dt);
		return y;
	}
};

// --- The KORG35 filter -------------------------------------------------------------

/** The Sallen-Key cell of [Study fig. 3 and fig. 24] with its diode-limited
amplifier, integrated by the trapezoidal rule.

  C1 d(V2 - Vf)/dt = (inL - V2) / R1 - (V2 - V3) / R2
  C2 d(V3 - inH)/dt = (V2 - V3) / R2
  out = V3 + u,  V3 = Rg (u / Rf + 2 Is sinh(u / nVt))   (the amplifier: u is
        the voltage across its feedback resistor and the two diodes)
  Vf = feedback * out

The states are w = V2 - Vf and z = V3 - inH. Each step has one unknown, u, and
V3 is an explicit function of it, so Newton's method needs no inner loop. */
struct Korg35 {
	float diodeExp = 1.f;  // exp(u / kDiodeVt) at the end of the last step
	float w = 0.f, z = 0.f, u = 0.f;
	float hw = 0.f, hz = 0.f;  // half-step increments left by the last step

	void reset() {
		w = z = u = hw = hz = 0.f;
		diodeExp = 1.f;
	}

	/** t = tan(pi fc / rate), where fc is the frequency at which the cell
	oscillates: 1 / (2 pi sqrt(R1 R2 C1 C2)). Returns the amplifier output. */
	float step(float t, float feedback, float inL, float inH) {
		// With R2 = R1 / ratio: 1 / (R1 C1) and 1 / (R2 C2), times half a step;
		// their product is the square of the oscillation frequency.
		const float spread = std::sqrt(kFilterRatio * kFilterC1 / kFilterC2);
		float g1 = t / spread, g2 = t * spread;
		float r = kFilterRatio;
		float den = 1.f / (1.f + (1.f + r) * g1);
		float cw = w + hw + g1 * inL;
		float cz = z + hz;
		float x = 0.f, a = 0.f, w1 = 0.f, z1 = 0.f;
		for (int i = 0; i < 6; i++) {
			float e = i == 0 ? diodeExp : std::exp(u / kDiodeVt), ei = 1.f / e;
			x = kAmpRg * (u / kAmpRf + kDiodeIs * (e - ei));
			float dx = kAmpRg * (1.f / kAmpRf + kDiodeIs / kDiodeVt * (e + ei));
			a = x + u;
			float da = dx + 1.f;
			// w' (1 + (1 + r) g1) = cw + g1 (r V3' - (1 + r) Vf')
			w1 = (cw + g1 * (r * x - (1.f + r) * feedback * a)) * den;
			float dw = g1 * (r * dx - (1.f + r) * feedback * da) * den;
			// z' = cz + g2 (V2' - V3'), V2' = w' + Vf'
			z1 = cz + g2 * (w1 + feedback * a - x);
			float g = x - inH - z1;
			float dg = dx - g2 * (dw + feedback * da - dx);
			float step = clampf(g / std::max(dg, 1e-6f), -0.1f, 0.1f);
			u = clampf(u - step, -1.2f, 1.2f);
			if (std::fabs(step) < 1e-7f)
				break;
		}
		// The states for the value of u just found.
		float e = std::exp(u / kDiodeVt), ei = 1.f / e;
		diodeExp = e;
		x = kAmpRg * (u / kAmpRf + kDiodeIs * (e - ei));
		a = x + u;
		w1 = (cw + g1 * (r * x - (1.f + r) * feedback * a)) * den;
		float v2 = w1 + feedback * a;
		z1 = cz + g2 * (v2 - x);
		w = w1;
		z = z1;
		hw = g1 * (inL - (1.f + r) * v2 + r * x);
		hz = g2 * (v2 - x);
		if (!std::isfinite(w + z + hw + hz + u))
			reset();
		return a;
	}
};

struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float s1 = 0.f, s2 = 0.f;

	void lowpass(float ratio, float q) {
		float w0 = 2.f * kPi * ratio, c = std::cos(w0), alpha = std::sin(w0) / (2.f * q);
		float n = 1.f / (1.f + alpha);
		b0 = b2 = (1.f - c) * 0.5f * n;
		b1 = (1.f - c) * n;
		a1 = -2.f * c * n;
		a2 = (1.f - alpha) * n;
	}
	float process(float x) {
		float y = b0 * x + s1;
		s1 = b1 * x - a1 * y + s2;
		s2 = b2 * x - a2 * y;
		return y;
	}
	void reset() {
		s1 = s2 = 0.f;
	}
};

/** One real pole. */
struct Pole {
	float y = 0.f;
	float low(float x, float k) {
		y += (x - y) * k;
		return y;
	}
	float high(float x, float k) {
		y += (x - y) * k;
		return x - y;
	}
};

/** Gain of a one-pole step for a cutoff frequency. */
inline float poleGain(float hz, float sampleTime) {
	return 1.f - std::exp(-2.f * kPi * clampf(hz * sampleTime, 0.f, 0.49f));
}

// --- What the knobs come to ----------------------------------------------------------

/** Everything that depends on the knobs alone, worked out again only when one
of them has moved: the laws of the pots and the exponentials of the time
constants are too many to redo for each sample. */
struct Settings {
	Params params;
	float sampleTime = 0.f;
	bool valid = false;

	float pulse = 0.5f;
	float level1 = 0.f, level2 = 0.f;
	float fmMg = 0.f, fmEg1 = 0.f, tune = 0.f, pitch = 0.f;
	float scale1 = 0.f, scale2 = 0.f;
	float hpfVolts = 0.f, hpfMg = 0.f, hpfEg2 = 0.f, hpfFeedback = 0.f;
	float lpfVolts = 0.f, lpfMg = 0.f, lpfEg2 = 0.f, lpfFeedback = 0.f;
	float glide = 0.f;
	float mgStep = 0.f, mgRise = 0.5f;
	float eg1Delay = 0.f, eg1Empty = 0.f, eg1Attack = 0.f, eg1Release = 0.f;
	float eg2Hold = 0.f, eg2Attack = 0.f, eg2Decay = 0.f, eg2Release = 0.f, eg2Sustain = 0.f;
	float volume = 0.f;
	float espGain = 0.f, espHigh = 0.f, espLow = 0.f, espSmooth = 0.f, espThreshold = 0.f, cvAdjust = 0.f;

	static int clampi(int v) {
		return v < 0 ? 0 : (v > 3 ? 3 : v);
	}

	void update(const Params& p, float dt) {
		if (valid && dt == sampleTime && std::memcmp(&p, &params, sizeof(Params)) == 0)
			return;
		params = p;
		sampleTime = dt;
		valid = true;

		pulse = pulseWidth(p.pw);
		level1 = loaded(taperA(p.vco1Level), kMixPotLoad);
		level2 = loaded(p.vco2Level, kMixPotLoad);
		fmMg = kFmOctPerVolt * loaded(taperA(p.fmMg), kFmPotLoad);
		fmEg1 = kFmOctPerVolt * loaded(taperA(p.fmEg1), kFmPotLoad);
		tune = kMasterTuneOct * clampf(p.masterTune, -1.f, 1.f);
		pitch = kPitchOct * clampf(p.pitch, -1.f, 1.f);
		scale1 = (float) (clampi(p.vco1Scale) - 2);
		scale2 = (float) (clampi(p.vco2Scale) - 1);
		hpfVolts = (2.f * clampf(p.hpfCutoff, 0.f, 1.f) - 1.f) * kCutoffKnobVolts;
		hpfMg = loaded(taperA(p.hpfMg), kCutoffPotLoad);
		hpfEg2 = loaded(taperA(p.hpfEg2), kCutoffPotLoad);
		hpfFeedback = peakFeedback(p.hpfPeak);
		lpfVolts = (2.f * clampf(p.lpfCutoff, 0.f, 1.f) - 1.f) * kCutoffKnobVolts;
		lpfMg = loaded(taperA(p.lpfMg), kCutoffPotLoad);
		lpfEg2 = loaded(taperA(p.lpfEg2), kCutoffPotLoad);
		lpfFeedback = peakFeedback(p.lpfPeak);
		glide = decayFactor(dt, portamentoTau(p.portamento));
		mgStep = mgHz(p.mgFreq) * dt;
		mgRise = clampf(p.mgWave, kMgEdge, 1.f - kMgEdge);
		eg1Delay = decayFactor(dt, kEg1DelayTau * taperA(p.eg1Delay));
		eg1Empty = decayFactor(dt, kEg1DelayEmpty);
		eg1Attack = decayFactor(dt, eg1AttackTau(p.eg1Attack));
		eg1Release = decayFactor(dt, eg1ReleaseTau(p.eg1Release));
		eg2Hold = decayFactor(dt, 2e6f * 10e-6f * taperA(p.eg2Hold));
		eg2Attack = decayFactor(dt, eg2AttackTau(p.eg2Attack));
		eg2Decay = decayFactor(dt, eg2DecayTau(p.eg2Decay));
		eg2Release = decayFactor(dt, eg2DecayTau(p.eg2Release));
		eg2Sustain = kEg2SustainVolts * clampf(p.eg2Sustain, 0.f, 1.f);
		volume = clampf(p.volume, 0.f, 1.f);
		espGain = kEspPad * ms20::espGain(p.espLevel);
		espHigh = poleGain(espLowCutHz(p.espLowCut), dt);
		espLow = poleGain(espHighCutHz(p.espHighCut), dt);
		espSmooth = poleGain(fvSmoothHz(p.espLowCut), dt);
		espThreshold = ms20::espThreshold(p.espThreshold);
		cvAdjust = ms20::cvAdjust(p.espCvAdjust);
	}
};

// --- Envelopes -------------------------------------------------------------------------

/** EG 1: delay, attack, release. `level` is 0 at rest, 1 when on. */
struct Eg1 {
	float delayCap = 0.f, level = 0.f;

	void reset() {
		delayCap = level = 0.f;
	}
	float process(bool trig, const Settings& s) {
		if (trig)
			delayCap = 1.f - (1.f - delayCap) * s.eg1Delay;
		else
			delayCap *= s.eg1Empty;
		if (trig && delayCap >= 0.5f)
			level = 1.f - (1.f - level) * s.eg1Attack;
		else
			level *= s.eg1Release;
		// Below a millionth it is at rest (and no denormal numbers).
		if (level < 1e-6f)
			level = 0.f;
		if (delayCap < 1e-6f)
			delayCap = 0.f;
		return level;
	}
};

/** EG 2: hold, attack, decay, sustain, release. `volts` is 0 to 5. */
struct Eg2 {
	enum Stage { ATTACK, DECAY, RELEASE };
	int stage = RELEASE;
	float volts = 0.f, hold = 0.f;
	bool lastTrig = false;

	void reset() {
		stage = RELEASE;
		volts = hold = 0.f;
		lastTrig = false;
	}
	float process(bool trig, const Settings& s) {
		// The hold capacitor: full when the trigger starts, then emptying.
		if (trig && !lastTrig) {
			hold = 1.f;
			stage = ATTACK;
		}
		else
			hold *= s.eg2Hold;
		lastTrig = trig;
		bool gate = trig || hold > 0.5f;
		if (!gate)
			stage = RELEASE;
		else if (stage == RELEASE)
			stage = ATTACK;

		switch (stage) {
			case ATTACK:
				volts = kEg2AttackVolts - (kEg2AttackVolts - volts) * s.eg2Attack;
				if (volts >= kEg2Peak) {
					volts = kEg2Peak;
					stage = DECAY;
				}
				break;
			case DECAY:
				volts = s.eg2Sustain + (volts - s.eg2Sustain) * s.eg2Decay;
				break;
			default:
				volts *= s.eg2Release;
				// Below a microvolt it is at rest (and no denormal numbers).
				if (volts < 1e-6f)
					volts = 0.f;
				break;
		}
		return volts;
	}
};

// --- The instrument -----------------------------------------------------------------

struct Engine {
	float sampleRate = 48000.f, sampleTime = 1.f / 48000.f;
	int oversample = 4;
	Settings s;

	// Keyboard
	int key = 12;
	float glide = 1.f;  // the portamento capacitor, as a frequency ratio to C4
	float kbdCv = 0.f;
	// Triggers
	Gate trigGate, eg1Gate, clockGate;
	Eg1 eg1;
	Eg2 eg2;
	// Modulation generator
	float mgPhase = 0.f;
	// Oscillators and filters
	Vco vco1, vco2;
	// Octaves added to each VCO by the host (PushRack's analog drift). 0
	// here: as the replica.
	float drift[2] = {};
	Noise noise;
	Korg35 hpf, lpf;
	Biquad decimator[2];
	float lastMix = 0.f;
	Pole dcBlock;
	float dcGain = 0.f, pinkGain = 0.f, pinkScale = 1.f, shFactor = 0.f, mvcaRise = 0.f, mvcaFall = 0.f;
	float followerRise = 0.f, followerFall = 0.f;
	// Patch panel
	float shHold = 0.f;
	float mvcaControl = 0.f, mvcaGain = 0.f;
	Pole pinkPole;
	// External signal processor
	Pole espHigh[2], espLow[4], fvPole[2];
	float follower = 0.f;
	bool espTrig = false, fvHigh = false;
	float fvTimer = 0.f;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sampleRate = std::isfinite(rate) ? clampf(rate, 8000.f, 768000.f) : 48000.f;
		sampleTime = 1.f / sampleRate;
		// The filters run at 176 kHz or more: the diodes make harmonics, and the
		// trapezoidal rule wants the cutoff well under its Nyquist frequency.
		oversample = sampleRate < 60000.f ? 4 : (sampleRate < 120000.f ? 2 : 1);
		// Fourth-order Butterworth before taking one sample in `oversample`.
		float ratio = std::min(20000.f, 0.45f * sampleRate) / (sampleRate * oversample);
		decimator[0].lowpass(ratio, 0.5412f);
		decimator[1].lowpass(ratio, 1.3066f);
		// C32, C33 and C35 between the filter and the output: 2 Hz (est.).
		dcGain = poleGain(2.f, sampleTime);
		pinkGain = poleGain(kPinkPole, sampleTime);
		pinkScale = kPinkGain * std::sqrt(0.5f * sampleRate / kNoiseBand);
		shFactor = decayFactor(sampleTime, kShTau);
		mvcaRise = decayFactor(sampleTime, kMvcaRise);
		mvcaFall = decayFactor(sampleTime, kMvcaFall);
		followerRise = 1.f - decayFactor(sampleTime, kFollowerRise);
		followerFall = 1.f - decayFactor(sampleTime, kFollowerFall);
		s.valid = false;
		reset();
	}

	void reset() {
		key = 12;
		glide = 1.f;
		kbdCv = 0.f;
		trigGate = eg1Gate = clockGate = Gate();
		eg1.reset();
		eg2.reset();
		mgPhase = 0.f;
		vco1 = vco2 = Vco();
		// Two free-running oscillators are never in step.
		vco2.phase = 0.37f;
		hpf.reset();
		lpf.reset();
		decimator[0].reset();
		decimator[1].reset();
		lastMix = 0.f;
		dcBlock = Pole();
		shHold = 0.f;
		mvcaControl = mvcaGain = 0.f;
		pinkPole = Pole();
		for (Pole& q : espHigh)
			q = Pole();
		for (Pole& q : espLow)
			q = Pole();
		for (Pole& q : fvPole)
			q = Pole();
		follower = 0.f;
		espTrig = fvHigh = false;
		fvTimer = 0.f;
	}

	void process(const Params& p, const Inputs& rawIn, Outputs& out) {
		const float dt = sampleTime;
		s.update(p, dt);
		float in[IN_COUNT];
		for (int i = 0; i < IN_COUNT; i++)
			in[i] = rawIn.on[i] ? sane(rawIn.v[i]) : 0.f;
		const bool* on = rawIn.on;

		// --- Keyboard: the highest key, one trigger for all ----------------------
		uint64_t keys = rawIn.keys & ((uint64_t(1) << kKeys) - 1);
		bool kbdTrig = keys != 0;
		if (kbdTrig) {
			int top = kKeys - 1;
			while (!(keys >> top & 1))
				top--;
			bool moved = top != key;
			key = top;
			float target = std::exp2(kLowestKeyVolts + key / 12.f);
			if (moved || glide != target) {
				glide = target + (glide - target) * s.glide;
				// Arrived, to a hundredth of a cent.
				if (std::fabs(glide - target) < 6e-6f * target)
					glide = target;
				kbdCv = std::log2(std::max(glide, 1e-4f));
			}
		}

		// --- What the patch panel routes -----------------------------------------
		float cv12 = on[IN_VCO12_CV] ? in[IN_VCO12_CV] : kbdCv;
		float cv2 = on[IN_VCO2_CV] ? in[IN_VCO2_CV] : cv12;
		bool trig = on[IN_TRIG] ? trigGate.process(in[IN_TRIG]) : kbdTrig;
		bool trig1 = on[IN_EG1_TRIG] ? eg1Gate.process(in[IN_EG1_TRIG]) : trig;

		// --- Modulation generator ---------------------------------------------------
		mgPhase += s.mgStep;
		if (mgPhase >= 1.f)
			mgPhase -= 1.f;
		bool mgFalling = mgPhase >= s.mgRise;
		float mgTri = mgFalling ? 2.5f - 5.f * (mgPhase - s.mgRise) / (1.f - s.mgRise) : -2.5f + 5.f * mgPhase / s.mgRise;
		float mgRect = mgFalling ? 5.f : 0.f;
		float total = (on[IN_TOTAL] ? in[IN_TOTAL] : mgTri) * kTotalGain;

		// --- Envelopes ----------------------------------------------------------------
		float e1 = eg1.process(trig1, s);
		float e2 = eg2.process(trig, s);

		// --- Oscillators --------------------------------------------------------------
		float freqIn = on[IN_FREQ] ? in[IN_FREQ] : -5.f * (1.f - e1);
		float fm = s.fmMg * total + s.fmEg1 * freqIn + s.tune;
		float oct1 = cv12 + fm + s.scale1 + drift[0];
		float oct2 = cv2 + fm + s.scale2 + s.pitch + drift[1];
		float top = 0.45f * sampleRate;
		vco1.advance(std::min(kFreqC4 * std::exp2(clampf(oct1, -16.f, 8.f)), top), dt);
		vco2.advance(std::min(kFreqC4 * std::exp2(clampf(oct2, -16.f, 8.f)), top), dt);

		float white = kWhiteRms * noise.normal();
		float pulse1 = vco1.pulse(s.pulse);
		float wave1;
		switch (p.vco1Wave) {
			case W1_TRIANGLE: wave1 = kWaveVolts * vco1.triangle(); break;
			case W1_PULSE: wave1 = kWaveVolts * pulse1; break;
			case W1_NOISE: wave1 = white; break;
			default: wave1 = kWaveVolts * vco1.saw(); break;
		}
		float wave2;
		switch (p.vco2Wave) {
			case W2_SQUARE: wave2 = vco2.pulse(0.5f); break;
			case W2_PULSE: wave2 = vco2.pulse(kNarrowPulse); break;
			case W2_RING: wave2 = -pulse1 * vco2.pulse(0.5f); break;
			default: wave2 = vco2.saw(); break;
		}
		wave2 *= kWaveVolts;
		float mix = wave1 * s.level1 + wave2 * s.level2 + in[IN_EXT_SIGNAL];

		// --- Filters ---------------------------------------------------------------------
		float hpfExt = on[IN_HPF_CUTOFF] ? in[IN_HPF_CUTOFF] : e2;
		float lpfExt = on[IN_LPF_CUTOFF] ? in[IN_LPF_CUTOFF] : e2;
		float hpfVolts = s.hpfVolts + s.hpfMg * total + s.hpfEg2 * hpfExt;
		float lpfVolts = s.lpfVolts + s.lpfMg * total + s.lpfEg2 * lpfExt;
		float osRate = sampleRate * oversample;
		float tH = warp(std::min(cutoffOfVolts(hpfVolts), 0.2f * osRate) / osRate);
		float tL = warp(std::min(cutoffOfVolts(lpfVolts), 0.2f * osRate) / osRate);
		float filtered = 0.f;
		for (int k = 1; k <= oversample; k++) {
			float x = lastMix + (mix - lastMix) * ((float) k / oversample);
			// A microvolt of noise at each amplifier: what lets a filter with
			// nothing at its input start to oscillate (est.).
			float h = hpf.step(tH, s.hpfFeedback, 0.f, x * kHpfInput + 1e-6f * noise.uniform());
			float l = lpf.step(tL, s.lpfFeedback, h * kLpfInput + 1e-6f * noise.uniform(), 0.f);
			filtered = oversample > 1 ? decimator[1].process(decimator[0].process(l)) : l;
		}
		lastMix = mix;
		filtered = dcBlock.high(filtered, dcGain);

		// --- VCA -----------------------------------------------------------------------------
		float initial = on[IN_INITIAL_GAIN] ? std::max(0.f, in[IN_INITIAL_GAIN] - kInitialGainDrop) : 0.f;
		float gain = clampf((e2 + initial) / 5.f, 0.f, 2.f);
		float audio = outputClip(filtered * gain * kOutScale * s.volume);

		// --- Sample and hold, modulation VCA, noise --------------------------------------------
		if (on[IN_CLOCK] && clockGate.process(in[IN_CLOCK]))
			shHold = in[IN_SH] + (shHold - in[IN_SH]) * shFactor;
		// The lamp and its cell lag behind the control voltage; the power law
		// is worked out only while that moves.
		float control = clampf((on[IN_MVCA_CONTROL] ? in[IN_MVCA_CONTROL] : 5.f * e1) / 5.f, 0.f, 2.f);
		if (control != mvcaControl) {
			mvcaControl = control + (mvcaControl - control) * (control > mvcaControl ? mvcaRise : mvcaFall);
			if (std::fabs(mvcaControl - control) < 1e-5f)
				mvcaControl = control;
			mvcaGain = std::pow(mvcaControl, kMvcaExponent);
		}
		float pink = -pinkScale * pinkPole.low(white, pinkGain);

		// --- External signal processor -----------------------------------------------------------
		float amp = softRail(in[IN_ESP] * s.espGain);
		float want = (amp - kFollowerDrop) * (22.f / 23.f);
		if (want > follower)
			follower += (want - follower) * followerRise;
		else
			follower -= follower * followerFall;
		follower = follower > 1e-6f ? follower : 0.f;
		if (espTrig) {
			if (2.f * follower < s.espThreshold - kEspHysteresis)
				espTrig = false;
		}
		else if (2.f * follower > s.espThreshold)
			espTrig = true;
		float band = amp;
		for (Pole& q : espHigh)
			band = q.high(band, s.espHigh);
		for (Pole& q : espLow)
			band = q.low(band, s.espLow);
		// F-V: a one-shot on each rising crossing, with a little hysteresis
		// (R29 220k, R30 1k: 60 mV).
		if (fvHigh) {
			if (band < -0.06f)
				fvHigh = false;
		}
		else if (band > 0.06f) {
			fvHigh = true;
			if (fvTimer <= 0.f)
				fvTimer = kFvPulse;
		}
		float fv = fvTimer > 0.f ? kFvVolts : 0.f;
		if (fvTimer > 0.f)
			fvTimer -= dt;
		for (Pole& q : fvPole)
			fv = q.low(fv, s.espSmooth);
		float fvVolts = fv * s.cvAdjust;
		// Under 2^-5 of the 2 V of C4 the answer is the floor: no logarithm.
		float fvOct = fvVolts > kHzVoltsAtZero / 32.f ? std::log2(fvVolts / kHzVoltsAtZero) : kFvFloor;

		// --- Jacks ---------------------------------------------------------------------------------
		out.v[OUT_SIGNAL] = audio;
		out.v[OUT_PHONES] = audio;
		out.v[OUT_MG_TRI] = mgTri;
		out.v[OUT_MG_RECT] = mgRect;
		out.v[OUT_EG1] = 5.f * e1;
		out.v[OUT_EG1_REV] = 5.f * (1.f - e1);
		out.v[OUT_EG2_REV] = -e2;
		out.v[OUT_KBD_CV] = kbdCv;
		out.v[OUT_TRIG] = kbdTrig ? kGateVolts : 0.f;
		out.v[OUT_SH] = shHold;
		out.v[OUT_MVCA] = clampf(in[IN_MVCA] * mvcaGain, -12.f, 12.f);
		out.v[OUT_PINK] = clampf(pink, -12.f, 12.f);
		out.v[OUT_WHITE] = white;
		out.v[OUT_WHEEL] = kWheelVolts * clampf(rawIn.wheel, -1.f, 1.f);
		out.v[OUT_MOMENTARY] = rawIn.button ? kGateVolts : 0.f;
		out.v[OUT_ESP_AMP] = amp * kEspAmpOut;
		out.v[OUT_ESP_BPF] = clampf(band * kEspBpfOut, -12.f, 12.f);
		out.v[OUT_ESP_FV] = clampf(fvOct, kFvFloor, 10.f);
		out.v[OUT_ESP_ENV] = follower;
		out.v[OUT_ESP_TRIG] = espTrig ? kGateVolts : 0.f;
		out.leds[LED_MG] = mgFalling;
		out.leds[LED_KBD] = trig;
		out.leds[LED_ESP_PEAK] = std::fabs(amp) > kEspPeakVolts;
		out.leds[LED_ESP_TRIG] = espTrig;
	}

	/** tan(pi x) for x up to 0.2, as x (pi + x^2 (pi^3 / 3 + x^2 (2 pi^5 / 15 +
	x^2 17 pi^7 / 315))): within 0.1 % there. */
	static float warp(float x) {
		float x2 = x * x;
		return x * (3.14159265f + x2 * (10.3354255f + x2 * (40.8026246f + x2 * 163.000238f)));
	}

	/** An op-amp running into its rails: straight to 11 V, then bending to 13 V. */
	static float softRail(float v) {
		float a = std::fabs(v);
		if (a <= 11.f)
			return v;
		float y = 11.f + 2.f * std::tanh((a - 11.f) / 2.f);
		return v < 0.f ? -y : y;
	}
};

}  // namespace ms20
