// The SH-101 voice: the modulator (LFO), the VCO with its sub-oscillator and
// noise, the source mixer, the VCF, the VCA and the envelope generator. Free of
// <rack.hpp> so it can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Manual] Roland SH-101 owner's manual, 1982 (what every control does, the
//       trigger modes, the key priorities),
//       https://archive.org/details/synthmanual-roland-sh-101-owners-manual
//   [Service] Roland SH-101 service notes, first edition, Nov 1982, in
//       ref/SH-101_service_manual.pdf: specifications (p. 1), CPU program
//       (p. 3), adjustments (p. 4), bender and jack boards (p. 5), and the
//       circuit diagram of the control and synth boards (p. 7), from which the
//       component values below were read ("[Service p.7] R130" and so on).
//       Rails on that diagram: filled arrow = +15 V (about +14 V after TR3),
//       open arrow = +15 V reference, dot and bar = +5 V, which is the signal
//       "ground" of the whole analogue path, hatched = 0 V, down arrow = -5 V.
//   [OML] Open Music Labs, errata of that diagram (unlabelled and misdrawn
//       parts: R31, R35 = 47k, R137 = 33k, R160 = 47k, VR15 to 0 V, VR18 to
//       +5 V, the keyboard CV goes through VR8), ref/openmusiclabs_wiki_Sh101_archived.html
//   [Druid-VCF] Electric Druid, "Roland filter designs with the IR3109 or
//       AS3109", with his redraw of the SH-101 filter,
//       https://electricdruid.net/roland-filter-designs-with-the-ir3109-or-as3109/
//   [Druid-VCO] Electric Druid, "CEM3340 VCO designs" (the SH-101 oscillator:
//       ramp and pulse outputs of the CEM3340, pulse width comparator),
//       https://electricdruid.net/cem3340-vco-voltage-controlled-oscillator-designs/
//   [AS3109] datasheet of the IR3109 clone, ref/AS3109_datasheet.pdf
//       (-19 mV per octave at the control pin, input resistance 560 ohm)
//   [CEM3340] Curtis datasheet, ref/CEM3340_CEM3345_datasheet.pdf (saw 0 to
//       2/3 of the supply, PWM input 0 V = 0 %, 5 V = 100 %)
//   [Zavalishin] Vadim Zavalishin, "The Art of VA Filter Design" (trapezoidal
//       integrators, feedback loop solved without a one-sample delay)
// Whatever is not from one of them is marked "(est.)".
//
// Voltages follow the Rack conventions: audio is +/-5 V nominal, pitch is
// 1 V/oct with 0 V = C4.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../../core/Halfband.hpp"

namespace sh101 {

static constexpr float kPi = 3.14159265358979f;
// The service notes tune A4 to 442 Hz; here 0 V is the C4 of Rack (A4 = 440 Hz)
// and the TUNE knob covers the difference (+8 cents).
static constexpr float kFreqC4 = 261.6256f;

// TUNE: +/-50 cents [Manual, Service p.1]. (VR9 100k between +5 V and 0 V
// into R90 4.7M against the 100k of the summer gives 106 mV, +/-64 cents
// nominal; the specification is kept.)
static constexpr float kTuneVolts = 50.f / 1200.f;

// --- Potentiometers ---------------------------------------------------------
// The parts list [Service p.8] gives the law of each one: "B" is linear, "A"
// is the audio law. The usual A law has 15 % of the resistance at half travel;
// that figure and the smooth curve through it are (est.), the service notes do
// not give the curve.
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Fraction of the track of an A pot under the wiper. */
inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
}

/** taperA, recomputed only when the slider moves. */
struct TaperA {
	float x = -1.f, y = 0.f;
	float get(float newX) {
		if (newX != x) {
			x = newX;
			y = taperA(x);
		}
		return y;
	}
};

/** A pot used as a divider (wiper at fraction t of its track) whose wiper
feeds a resistor: what reaches the load, as a fraction of what the top of the
pot would give. `ratio` is the pot over the load resistor. The ends are exact,
the middle sags. */
inline float loaded(float t, float ratio) {
	t = clampf(t, 0.f, 1.f);
	return t / (1.f + ratio * t * (1.f - t));
}

// --- LFO [Service p.7] ------------------------------------------------------
// Integrator IC3a (R15 120k, C9 0.1 uF: 12 ms) and comparator IC3b. The
// comparator looks at the collector of TR5, which is at 0.1 V when on and at
// 11.67 V when off (R35 47k to +15 V, R31 47k then R169 47k to +5 V [OML]):
// the triangle runs between those two, 11.57 V. The integrator is fed from
// the RATE pot VR10 (100k A, R168 220 at the bottom, to +5 V), whose top is
// the output of IC3b: -5 V or +13.5 V (IR9022), 10 V and 8.5 V from the +5 V
// the integrator rests on. At the top of the slider:
//   rise 11.57 / (10 / 12 ms) = 13.9 ms, fall 11.57 / (8.5 / 12 ms) = 16.3 ms,
//   33.1 Hz (specification: 30 Hz [Service p.1]).
// Lower down the wiper gives a fraction k of that voltage through its own
// resistance: f = 33.1 Hz * k * 120k / (120k + Rth). At the bottom
// k = 220 / 100220: 0.073 Hz (specification: 0.1 Hz).
// The two slopes are taken as equal here (the real ones are 46 % / 54 %).
static constexpr float kLfoTop = 33.1f;

inline float lfoHzOfTaper(float t) {
	float rb = 0.22f + 100.f * t, ra = 100.f * (1.f - t);  // kilohms
	float k = rb / 100.22f, rth = ra * rb / 100.22f;
	return kLfoTop * k * 120.f / (120.f + rth);
}
/** Frequency of the LFO for a position of the RATE slider. */
inline float lfoHz(float slider) {
	return lfoHzOfTaper(taperA(slider));
}

// --- Modulation depths [Service p.7, p.5] -----------------------------------
// The WAVE FORM switch S2 sends the triangle through R170 47k into R188 47k
// (to +5 V): half of +/-5.8 V, +/-2.9 V at the buffer IC18a, which feeds the
// two MOD sliders (both 100k A). The square is taken as the same size; the
// sizes of RANDOM and NOISE there are (est.).
static constexpr float kModVolts = 2.9f;
// VCO MOD: wiper of VR11 into R1 150k of the bender board, IC3a with R3 100k
// (x 0.667), then R91 100k, IC12b (x -1), R103 100k into the CEM3340, which
// is at 1 V/oct for 100k: 2.9 * 0.667 = 1.93 octaves each side.
static constexpr float kVcoModOct = kModVolts * 100.f / 150.f;
static constexpr float kVcoModLoad = 100.f / 150.f;
// The cutoff summer IC18b (feedback R192 33k) is followed by R128 4.7k,
// (R126 1.8k + TH1 1k) parallel R127 5.6k = 1.87k, and R125 820 to +5 V at
// the control pin of the IR3109: 820 / 7387 = 0.111. With -19 mV/oct at the
// pin [AS3109] one octave is 0.171 V at the output of the summer. (Check: the
// keyboard comes in through R193 150k, 0.22 V per volt; VR8 "VCF WIDTH", 47k
// in series with the 100k of VR21, brings that to 0.171 at 28k, the middle of
// its travel.)
static constexpr float kSummerVoltsPerOct = 0.019f * (4.7f + 1.867f + 0.82f) / 0.82f;
// VCF MOD: VR20 into R191 100k: 2.9 V * 33/100 / 0.171 = 5.6 octaves.
static constexpr float kVcfModOct = kModVolts * 0.33f / kSummerVoltsPerOct;
static constexpr float kVcfModLoad = 1.f;
// VCF ENV: VR19 (100k B) from the envelope, 5.49 V at its peak (see below),
// into R189 100k: 5.49 * 0.33 / 0.171 = 10.6 octaves.
static constexpr float kEnvVolts = 5.49f;
static constexpr float kVcfEnvOct = kEnvVolts * 0.33f / kSummerVoltsPerOct;
static constexpr float kVcfEnvLoad = 1.f;
// FREQ: VR17 (100k B) between +15 V and 0 V, wiper into R186 200k, the summer
// resting on +5 V: 33k * (15 x - 5) / (200k + 100k x (1 - x)) volts, from
// -0.825 V to +1.65 V, 14.5 octaves (the specification says 10 Hz to 20 kHz,
// 11 octaves; the resistors say more, and the bottom of the slider closes the
// filter completely).
inline float cutoffSliderOct(float x) {
	x = clampf(x, 0.f, 1.f);
	return 33.f * (15.f * x - 5.f) / (200.f + 100.f * x * (1.f - x)) / kSummerVoltsPerOct;
}
// Where the top of the slider is, with KYBD at 0: 20 kHz [Service p.1]. (From
// the 250 Hz at 0 V of [AS3109] and the fixed inputs R187 680k and R193 the
// same point comes out at 28 kHz, half an octave higher.)
static constexpr float kCutoffTop = 20000.f;
// KYBD: the keyboard voltage goes through VR8 and VR21 (100k B) to the base of
// the follower TR42, then R193 150k; the service adjustment sets VR8 for one
// octave per octave with the slider at 10 [Service p.4]. The slider divides
// the voltage itself, which is 2.0 V for the lowest C with TRANSPOSE on M
// (lowest F 1.417 V [Service p.3]): raising KYBD opens the filter for every
// key, by x * (key voltage) octaves. 0 V here is that C, hence the 2 V.
static constexpr float kKybdOffsetVolts = 2.f;
/** Cutoff frequency for a position of the FREQ slider, KYBD at 0. */
inline float cutoffHz(float slider) {
	return kCutoffTop * std::exp2(cutoffSliderOct(slider) - cutoffSliderOct(1.f));
}

// --- Bender [Service p.5] ---------------------------------------------------
// Bender on the VCO: about 1200 cents at most [Manual]. The lever voltage is
// buffered by IC3b and shared out by VR4 (VCO) and VR5 (VCF), both 100k B.
// VR4 goes through R4 100k into the summer of gain 1: so the lever gives 1 V
// at its end. (The travel of the lever pot itself cannot be read.)
static constexpr float kBendVolts = 1.f;
static constexpr float kBendVcoOct = kBendVolts;
// VR5 goes into R185 100k of the cutoff summer [Druid-VCF]: 1 V * 0.33 / 0.171
// = 1.93 octaves for the octave of the VCO.
static constexpr float kBendVcfOct = kBendVolts * 0.33f / kSummerVoltsPerOct;
static constexpr float kBendLoad = 1.f;
// Lever pushed away: the LFO triangle goes through R13 100k / R7 2.2k into the
// differential pair TR2 (tail TR3, R25 68k: about 63 uA) and IC2a (R12 22k),
// which round it towards a sine and give about +/-1.25 V at the top of the
// LFO MOD pot VR6 (100k A). Its wiper goes straight to the VCO summer (R2
// 150k: x 0.667) and to the cutoff summer (R184 220k: 0.15 / 0.171), NOT
// through the VCO and VCF bender sliders. The 1.25 V and the amount of
// rounding depend on readings that are not certain: (est.).
static constexpr float kLeverLfoVolts = 1.25f;
static constexpr float kLeverLfoVcoOct = kLeverLfoVolts * 100.f / 150.f;
static constexpr float kLeverLfoVcfOct = kLeverLfoVolts * (33.f / 220.f) / kSummerVoltsPerOct;
static constexpr float kLeverLfoLoad = 100.f / 89.f;  // 150k parallel 220k
static constexpr float kLeverLfoDrive = 1.5f;

// --- Portamento [Service p.5] -----------------------------------------------
// VR2 (2M A) and C10 0.33 uF in front of the buffer IC2b: an RC lag of up to
// 0.66 s. The "0 to 5 s" of the specification is the time to arrive: 7.6 time
// constants, a cent away after two octaves.
static constexpr float kPortamentoTau = 2e6f * 0.33e-6f;

// --- Pulse width [Service p.7, CEM3340] -------------------------------------
// The PWM pin wants 0 to 5 V for 0 to 100 %. It gets the wiper of VR12 (100k
// B, bottom on +5 V) through the follower TR25 (-0.6 V) and the divider R96
// 100k / (R94 100k + VR4), trimmed for 50 % with the slider down: 2.5 / 4.4 =
// 0.568. The top of the slider is fed
//   MAN: from +15 V through R178 120k: 9.55 V, pin at 5.08 V, 101.6 %;
//   ENV: from the envelope through R190 18k: 9.65 V at the peak, 102.9 %;
//   LFO: from the triangle (0.1 to 11.67 V) through R176 82k, with R177 150k
//        to +15 V: 5.24 to 10.13 V, from 52.7 % to 108 %.
// So the pulse gets as thin as one likes and vanishes just before the end of
// the slider ("50 % - 0 %" [Service p.1]).
static constexpr float kPulseSpanMan = 0.516f;
static constexpr float kPulseSpanEnv = 0.529f;
static constexpr float kPulseLfoMid = 0.305f, kPulseLfoSwing = 0.278f;

// --- Source mixer [Service p.7, Druid-VCF] ----------------------------------
// Each level pot (100k B) feeds the first stage of the filter through its own
// resistor; the stage has R114 68k from its output back to its input, so a
// source comes out of it multiplied by 68k / R. In volts at that point:
//   saw    0 to 10 V from the CEM3340 (2/3 of 15 V), R111 470k: +/-0.723 V
//   pulse  collector of TR24, R92 68k to +15 V into the 100k pot: 10.85 V
//          peak to peak, R110 680k: +/-0.543 V
//   sub    4013 on +15 V through R181/R182 47k into the 100k pot: 10.2 V peak
//          to peak, R112 820k: +/-0.423 V (the 25 % pulse comes through the
//          diodes D38, D39 and is taken as the same size (est.))
//   noise  R109 150k; its level at IC12a cannot be read from the diagram:
//          0.36 V RMS, about as loud as the saw (est.)
static constexpr float kSawVolts = 5.f * 68.f / 470.f;
static constexpr float kPulseVolts = 5.425f * 68.f / 680.f;
static constexpr float kSubVolts = 5.1f * 68.f / 820.f;
static constexpr float kNoiseVolts = 0.36f;
static constexpr float kSawLoad = 100.f / 470.f, kPulseLoad = 100.f / 680.f, kSubLoad = 100.f / 820.f,
	kNoiseLoad = 100.f / 150.f;
// The noise is not white: C31 10 nF across R83 47k parallel R87 47k (677 Hz),
// then IC12a with R86 220k and C32 240 pF (3.0 kHz) [Service p.7].
static constexpr float kNoisePole1 = 677.f, kNoisePole2 = 3010.f;
// As a modulation source, against the +/-1 of the triangle (est.).
static constexpr float kNoiseModRms = 0.3f;
// C45 10 uF after the four resistors (87k in parallel): 0.18 Hz. It is what
// makes a pulse that has vanished silent.
static constexpr float kMixHighpass = 0.18f;

// --- VCF [Service p.7, Druid-VCF, AS3109] -----------------------------------
// Four stages, each an OTA with 240 pF, its input a 560 ohm resistor to +5 V
// fed by 68k from the stage before and 68k from its own output. The OTA sees
// (in + out) * 560 / 68k and bends as tanh(v / 52 mV): in volts at the
// outputs, a saturation of 52 mV * 68k / 560 = 6.3 V. The sources are well
// under a volt, so the stages are nearly linear; only the first is bent here.
static constexpr float kStageSat = 0.052f * 68.f / 0.56f;
// Resonance: the output goes to the RES pot VR18 (100k B, to +5 V), then the
// phase splitter TR26 (R136 15k collector, R131 10k emitter: -1.5 at the
// collector, +1 at the emitter), the follower TR27, C52, R129 5.6k, the two
// diodes D30/D31 to +5 V, and R113 15k into the first stage (x 68k / 15k).
// Small signals: 1.5 * 15k / (5.6k + 15k) * 68 / 15 = 4.95 at the top of the
// slider. Four equal poles oscillate at 4: at 8.1 on the slider.
static constexpr float kFbThevenin = 1.5f * 15.f / 20.6f;
static constexpr float kFbGain = 68.f / 15.f;
static constexpr float kLoopGain = kFbThevenin * kFbGain;
// The diodes see 5.6k parallel 15k = 4.08k. 1S2473, taken as an ordinary small
// silicon diode: Is = 2.5 nA, n = 1.75 (est.).
static constexpr float kDiodeA = 2.f * 2.52e-9f * 4078.f;  // volts
static constexpr float kDiodeB = 1.752f * 0.02585f;        // volts
// The level lost to the resonance is given back at the output: the emitter of
// TR26 (the wiper of RES, not inverted) is added to the filter output, R132
// 150k beside R130 150k [Druid-VCF]: the output is multiplied by 1 + RES.

// --- VCA [Service p.7] ------------------------------------------------------
// BA662: the two 150k end on R139 1k, so the OTA sees 1/152 of the signal and
// bends as tanh(v / 52 mV): a saturation of 7.9 V in filter volts.
static constexpr float kVcaSat = 0.052f * 152.f;
// Its control current comes from TR28, base on +5 V, through R133 12k: nothing
// flows until the control voltage is one diode drop (taken as 0.6 V) above
// +5 V, then the gain rises in a straight line.
//   ENV: the envelope (5.49 V at its peak) through R197 3.3k: closed below
//        0.6 / 5.49 of the envelope. A release of 4.7 s time constant is
//        silent after 10.4 s: the "10 s" of the specification.
static constexpr float kVcaEnvThreshold = 0.6f / kEnvVolts;
//   GATE: TR30 to +15 V through R142 12k, R41 33k to +5 V, C57 47 nF: 9.48 V,
//        4.48 V above +5 V, and the same current as the envelope at its peak
//        within 1.5 %. Up with 12k // 33k // 12k = 5.1k: 0.24 ms. Down towards
//        5.16 V with 33k // 12k = 8.8k: 0.41 ms.
static constexpr float kGateVolts = 4.48f;
static constexpr float kVcaGateThreshold = 0.6f / kGateVolts;
static constexpr float kGateRiseTau = 0.00024f, kGateFallTau = 0.00041f;
static constexpr float kGateRest = 0.16f / kGateVolts;
// Volts at the output for one volt in the filter, VOLUME at 10: what makes the
// saw alone +/-5 V, the level of Rack (est.: the real output is "0 dBm max").
static constexpr float kOutScale = 5.f / kSawVolts;

// --- Envelope [Service p.7] -------------------------------------------------
// One capacitor, C59 4.7 uF, buffered by IC16b, resting on +5 V. Three
// transistor switches reach it through the three 1M A sliders:
//   attack   TR34 from +15 V, R141 270
//   decay    TR35 from the sustain voltage (TR37/TR36), R164 150
//   release  TR31 to +5 V, R148 220
// The comparator IC16a ends the attack when the capacitor reaches the top of
// the SUSTAIN pot VR24 (100k B between R158 82k to +15 V and +5 V): 5 + 10 *
// 100 / 182 = 10.49 V, 5.49 V above its rest. The attack aims at 14.9 V, 1.80
// times the peak, and takes ln(1.8 / 0.8) = 0.81 time constant: 3.8 s at the
// top (specification 4 s), 1.0 ms at the bottom (1.5 ms). Decay and release
// are plain RC curves of up to 4.7 s.
static constexpr float kEnvCap = 4.7e-6f;
static constexpr float kEnvPot = 1e6f;
static constexpr float kAttackSeries = 270.f, kDecaySeries = 150.f, kReleaseSeries = 220.f;
static constexpr float kAttackTarget = 9.9f / 5.495f;

/** Time constant of a stage for a position of its slider. */
inline float envTau(float slider, float series) {
	return (series + kEnvPot * taperA(slider)) * kEnvCap;
}
/** Time the attack takes for a position of its slider. */
inline float attackSeconds(float slider) {
	return envTau(slider, kAttackSeries) * std::log(kAttackTarget / (kAttackTarget - 1.f));
}

enum PwmMode { PWM_LFO, PWM_MAN, PWM_ENV };
enum SubMode { SUB_1OCT, SUB_2OCT, SUB_2OCT_PULSE };
enum VcaMode { VCA_ENV, VCA_GATE };
enum TrigMode { TRIG_GATE_TRIG, TRIG_GATE, TRIG_LFO };
enum LfoWave { LFO_TRIANGLE, LFO_SQUARE, LFO_RANDOM, LFO_NOISE };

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
	uint32_t state = 0x1E101u;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

// ---------------------------------------------------------------------------
// Modulator
// ---------------------------------------------------------------------------

/** The LFO. Its square wave is the clock of the CPU (arpeggio, sequencer,
random voltage) and of the envelope in LFO mode; the CPU can reset it so that
"the LFO's output waveform will always start from its head" [Manual].
The square is high during the first half, while the triangle rises (est.). */
struct Lfo {
	float phase = 0.f;
	float triangle = -1.f;
	bool square = true;
	TaperA rate;
	float taper = -1.f, hz = 0.f;

	void reset() {
		phase = 0.f;
		triangle = -1.f;
		square = true;
	}

	void process(float rateSlider, float dt) {
		float t = rate.get(rateSlider);
		if (t != taper) {
			taper = t;
			hz = lfoHzOfTaper(t);
		}
		phase += hz * dt;
		if (phase >= 1.f)
			phase -= std::floor(phase);
		square = phase < 0.5f;
		triangle = square ? 4.f * phase - 1.f : 3.f - 4.f * phase;
	}
};

// ---------------------------------------------------------------------------
// VCO
// ---------------------------------------------------------------------------

/** Two-sample polynomial correction of a step of +2 that happens when the
phase wraps. */
inline float polyBlep(float t, float dt) {
	if (dt <= 0.f)
		return 0.f;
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

/** The CEM3340 and what hangs on it. The ramp is the core; the pulse comes
from a comparator between the ramp and the pulse width voltage [Druid-VCO].
The sub-oscillator is the 4013 (IC17), two flip-flops clocked by the saw
through TR41 [Service p.7]: one octave down, two octaves down, and the two
combined by D38/D39 into a pulse 25 % wide two octaves down. Which edge clocks
them and the polarity of the outputs are not audible and are chosen freely
(est.). */
struct Vco {
	float phase = 0.f;
	int count = 0;  // cycles, modulo 4: the two flip-flops
	float saw = 0.f, pulse = 0.f, sub = 0.f;
	// Hard sync (the CEM3340 has the pin; the SH-101 leaves it unused): a
	// reset asked for from outside is carried out one sample later, so that
	// the sample before it can be rounded like the one after. `syncAge` is how
	// long before that later sample the ramp restarts, in samples.
	bool syncArmed = false;
	float syncAge = 0.f;

	void reset() {
		phase = 0.f;
		count = 0;
		syncArmed = false;
	}

	static float subLevel(int mode, int c) {
		switch (mode) {
			case SUB_1OCT: return (c & 1) ? -1.f : 1.f;
			case SUB_2OCT: return (c & 2) ? -1.f : 1.f;
			default: return (c & 3) == 3 ? 1.f : -1.f;
		}
	}

	/** `step` is the frequency over the sample rate. A width of 0 (or 1) is a
	pulse that has vanished: a steady level. `sync`: an edge on the sync input
	crossed its threshold `syncX` samples (0..1) before this one. */
	void process(float step, float width, int subMode, bool sync = false, float syncX = 0.f) {
		step = clampf(step, 0.f, 0.45f);
		width = clampf(width, 0.f, 1.f);
		if (syncArmed) {
			// The ramp was at `before` when it was sent back to its start,
			// syncAge samples ago; the flip-flops of the sub-oscillator are
			// clocked by that reset as by any other.
			syncArmed = false;
			float before = phase + (1.f - syncAge) * step;
			if (before >= 1.f) {
				before -= 1.f;
				count = (count + 1) & 3;
			}
			float was = subLevel(subMode, count);
			count = (count + 1) & 3;
			phase = syncAge * step;
			float k = (1.f - syncAge) * (1.f - syncAge);
			saw = 2.f * phase - 1.f + before * k;
			if (width <= 0.f)
				pulse = -1.f;
			else if (width >= 1.f)
				pulse = 1.f;
			else
				pulse = (phase < width ? 1.f : -1.f) - (before < width || phase >= width ? 0.f : k);
			float now = subLevel(subMode, count);
			sub = now - 0.5f * (now - was) * k;
			if (sync)
				arm(step, width, subMode, syncX);
			return;
		}
		phase += step;
		if (phase >= 1.f) {
			phase -= 1.f;
			count = (count + 1) & 3;
		}
		float wrap = polyBlep(phase, step);
		saw = 2.f * phase - 1.f - wrap;
		if (width <= 0.f)
			pulse = -1.f;
		else if (width >= 1.f)
			pulse = 1.f;
		else {
			float t = phase + 1.f - width;
			if (t >= 1.f)
				t -= 1.f;
			pulse = (phase < width ? 1.f : -1.f) + wrap - polyBlep(t, step);
		}

		// The flip-flops only change when the ramp resets.
		float now = subLevel(subMode, count);
		sub = now;
		if (phase < step)
			sub += wrap * 0.5f * (now - subLevel(subMode, (count + 3) & 3));
		else if (phase > 1.f - step)
			sub += wrap * 0.5f * (subLevel(subMode, (count + 1) & 3) - now);
		if (sync)
			arm(step, width, subMode, syncX);
	}

	/** Books the reset for the next sample and rounds this one towards it. */
	void arm(float step, float width, int subMode, float syncX) {
		syncArmed = true;
		syncAge = clampf(syncX, 0.f, 1.f);
		float at = phase + (1.f - syncAge) * step;  // where the ramp will be
		int c = count;
		if (at >= 1.f) {
			at -= 1.f;
			c = (c + 1) & 3;
		}
		float k = syncAge * syncAge;
		saw -= at * k;
		if (width > 0.f && width < 1.f && at >= width && syncAge * step < width)
			pulse += k;
		sub += 0.5f * (subLevel(subMode, (c + 1) & 3) - subLevel(subMode, c)) * k;
	}
};

// ---------------------------------------------------------------------------
// VCF
// ---------------------------------------------------------------------------

/** Two diodes head to tail to the reference, fed through a resistance: solves
v + a sinh(v / b) = vin (Newton, from above, where it cannot overshoot). */
inline float diodeClip(float vin) {
	float av = std::fabs(vin);
	if (av < 1e-3f)
		return vin;
	float v = std::min(av, kDiodeB * std::asinh(av / kDiodeA));
	for (int i = 0; i < 3; i++) {
		float e = std::exp(v / kDiodeB);
		float sh = 0.5f * (e - 1.f / e), ch = 0.5f * (e + 1.f / e);
		v -= (v + kDiodeA * sh - av) / (1.f + kDiodeA / kDiodeB * ch);
	}
	return vin < 0.f ? -v : v;
}

/** The IR3109 filter: four identical OTA-capacitor lowpass stages in a row
(68k, 240 pF), 24 dB/octave, and the resonance loop described above. With four
equal poles the loop oscillates at the cutoff frequency when the feedback
reaches 4, as a sine: the diodes only shave its top, and what they shave is
filtered again [Druid-VCF].

The stages are trapezoidal integrators and the loop is solved without delay
[Zavalishin] as if it were linear; the diodes are then applied to the feedback
found that way. Works in volts at the stage outputs. */
struct Ir3109 {
	float s[4] = {};
	float cutoff = -1.f, sampleRate = 0.f, G = 0.f;

	void reset() {
		for (float& v : s)
			v = 0.f;
	}

	/** `res` is the RES slider, 0..1. Returns the output of the fourth stage. */
	float process(float in, float hz, float res, float sr) {
		if (hz != cutoff || sr != sampleRate) {
			cutoff = hz;
			sampleRate = sr;
			float g = std::tan(kPi * clampf(hz / sr, 1e-6f, 0.45f));
			G = g / (1.f + g);
		}
		float x = kStageSat * std::tanh(in / kStageSat);
		// Output of the fourth stage for an input u: G^4 u + S.
		float h = 1.f - G;
		float S = h * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float G4 = G * G * G * G;
		float y4 = (G4 * x + S) / (1.f + kLoopGain * res * G4);
		float y = x;
		if (res > 0.f)
			y -= kFbGain * diodeClip(kFbThevenin * res * y4);
		for (float& state : s) {
			float v = (y - state) * G;
			y = v + state;
			state = y + v;
			if (!std::isfinite(state))
				state = 0.f;
		}
		return y;
	}
};

// ---------------------------------------------------------------------------
// Envelope generator
// ---------------------------------------------------------------------------

/** The one ADSR of the instrument (see the constants above). It only knows a
gate: the "trigger" of the GATE+TRIG mode is a short gap that the CPU makes in
the gate (see Cpu.hpp), so a retriggered note attacks again from the level
where it was. 0 is the rest of the capacitor (+5 V), 1 the peak. */
struct Envelope {
	enum Stage { RELEASE, ATTACK, DECAY };
	float level = 0.f;
	int stage = RELEASE;
	bool gate = false;
	TaperA attack, decay, release;
	LagCoef ka, kd, kr;

	void reset() {
		level = 0.f;
		stage = RELEASE;
		gate = false;
	}

	/** `retrigger` (a patch point the hardware lacks): the attack starts
	again from where the envelope is, as after the gap the CPU makes in the
	gate in GATE+TRIG mode. */
	float process(bool g, float a, float d, float sustain, float r, float dt, bool retrigger = false) {
		if (g && (!gate || retrigger))
			stage = ATTACK;
		else if (!g)
			stage = RELEASE;
		gate = g;
		if (stage == ATTACK) {
			float tau = (kAttackSeries + kEnvPot * attack.get(a)) * kEnvCap;
			level += (kAttackTarget - level) * ka.get(tau, dt);
			if (level >= 1.f) {
				level = 1.f;
				stage = DECAY;
			}
		}
		else if (stage == DECAY) {
			float tau = (kDecaySeries + kEnvPot * decay.get(d)) * kEnvCap;
			level += (clampf(sustain, 0.f, 1.f) - level) * kd.get(tau, dt);
		}
		else {
			float tau = (kReleaseSeries + kEnvPot * release.get(r)) * kEnvCap;
			level -= level * kr.get(tau, dt);
		}
		return level;
	}
};

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------

/** The sliders, knobs and switches that shape the sound. Sliders are 0..1. */
struct VoiceParams {
	float tune = 0.f;  // -1..1
	int range = 1;     // 16', 8', 4', 2'
	float vcoMod = 0.f;
	float pulseWidth = 0.f;
	int pwmMode = PWM_MAN;
	float pulseLevel = 0.f, sawLevel = 1.f, subLevel = 0.f, noiseLevel = 0.f;
	int subMode = SUB_1OCT;
	float cutoff = 1.f, resonance = 0.f, vcfEnv = 0.f, vcfMod = 0.f, vcfKybd = 0.f;
	int vcaMode = VCA_ENV;
	float attack = 0.f, decay = 0.5f, sustain = 1.f, release = 0.2f;
	int trigMode = TRIG_GATE_TRIG;
	int lfoWave = LFO_TRIANGLE;
	float portamento = 0.f;
	float bendVco = 0.f, bendVcf = 0.f, lfoMod = 0.f;
	float volume = 1.f;
};

/** What reaches the voice at each sample. */
struct VoiceInputs {
	float pitch = 0.f;    // keyboard CV (or CV IN), 1 V/oct, 0 V = C4
	float shift = 0.f;    // range and key transpose: the VCO only [Service]
	bool gate = false;
	bool clock = false;   // the clock line, for the LFO trigger mode
	bool glide = false;   // portamento allowed on this note
	float triangle = 0.f;
	bool square = false;
	float random = 0.f;
	float bend = 0.f;     // lever, -1..1
	float push = 0.f;     // lever pushed away: 0..1
	float cutoffCv = 0.f; // volts, 1 V/oct
	// Patch points the hardware lacks. As constructed, nothing is patched and
	// the voice is the stock one, sample for sample.
	float fm = 0.f;          // 1 V/oct, added to the VCO after everything else
	bool sync = false;       // an edge on the sync input: the ramp of the VCO restarts...
	float syncX = 0.f;       // ...it crossed the threshold that many samples (0..1) ago
	float pwmCv = 0.f;       // 10 % of pulse width per volt; positive narrows, as the slider
	float filterIn = 0.f;    // audio into the filter with the sources, 5 V = the saw at 10
	// Added to a slider, 10 V for its whole travel, the sum kept within it.
	float resCv = 0.f, vcfEnvCv = 0.f;
	float attackCv = 0.f, decayCv = 0.f, releaseCv = 0.f;
	float vcaCv = 10.f;      // linear gain after the VCA, 10 V = unity
	float envIn = 0.f;       // 0..10 V, takes the place of the envelope (VCF, VCA, PWM)...
	bool envInOn = false;    // ...when this is set
	float vcfEnvIn = 0.f;    // (29/12) 0..1, an envelope of its own for the VCF alone...
	bool vcfEnvOn = false;   // ...when this is set
	bool envTrig = false;    // the envelope attacks again at this sample, if its gate is high
	// (lot 0812) A host's drive between the oscillators and the filter (RACINE
	// and SPORE's Drv Pos PRE), at the rate of the voice, 1.0 = the saw at 10 (kSawVolts).
	// None (as constructed): the stock voice, sample for sample.
	float (*preFilter)(void* ctx, float x) = nullptr;
	void* preCtx = nullptr;
};

/** A slider (0..1) moved by a control voltage, 10 V for its whole travel.
With no voltage the slider is passed as it is. */
inline float sliderCv(float slider, float cv) {
	cv = sane(cv);
	return cv == 0.f ? slider : clampf(slider + 0.1f * cv, 0.f, 1.f);
}

struct Voice {
	float vcfEnvNow = 0.f, gainNow = 0.f;  // (29/12) 0..1, what moved the VCF and the VCA at the last sample
	float sampleRate = 48000.f, dt = 1.f / 48000.f;
	Vco vco;
	Ir3109 filter;
	// (2026-11-05, PushRack "Analog character") Set by the host, off here
	// (the replica, to the sample): octaves added to the VCO (the drift), and
	// the filter at twice the rate (the shared half-band of core/Halfband.hpp
	// around it: the tanh of its stages and the diodes of its loop fold back
	// less).
	float drift = 0.f;
	bool filter2x = false;
	halfband::Up2<> filterUp;
	halfband::Down2<> filterDown;
	Envelope env;
	Noise noise, thermal;
	float pitch = 0.f;  // after the portamento
	float gateLevel = 0.f;
	float envOut = 0.f;
	// Taps, read-only on the signal path: the noise generator (unit RMS), the
	// source mixer and the filter output (volts at the filter stages; times
	// kOutScale for the level of the output). The VCO waveforms are vco.saw,
	// vco.pulse and vco.sub, each +/-1.
	float tapNoise = 0.f, tapMixer = 0.f, tapFilter = 0.f;
	float noise1 = 0.f, noise2 = 0.f;  // the two poles of the noise
	float noiseK1 = 0.f, noiseK2 = 0.f, noiseGain = 0.f;
	float mixDc = 0.f, mixK = 0.f;     // C45
	LagCoef glideCoef, gateUp, gateDown;
	TaperA glideTaper, vcoModTaper, vcfModTaper, lfoModTaper, volumeTaper;
	float cutoffSlider = -1.f, cutoffOct = 0.f;

	Voice() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		noiseK1 = 1.f - std::exp(-2.f * kPi * kNoisePole1 * dt);
		noiseK2 = 1.f - std::exp(-2.f * kPi * kNoisePole2 * dt);
		// White noise spread evenly over -1..1 has a variance of 1/3, all of it
		// below half the sample rate. Two poles f1 and f2 keep the band
		// (pi / 2) f1 f2 / (f1 + f2) of it.
		float band = 0.5f * kPi * kNoisePole1 * kNoisePole2 / (kNoisePole1 + kNoisePole2);
		noiseGain = 1.f / std::sqrt(band / (1.5f * sampleRate));
		mixK = 1.f - std::exp(-2.f * kPi * kMixHighpass * dt);
	}

	void reset() {
		vco.reset();
		filter.reset();
		filterUp.reset();
		filterDown.reset();
		env.reset();
		pitch = 0.f;
		gateLevel = 0.f;
		envOut = 0.f;
		tapNoise = tapMixer = tapFilter = 0.f;
		noise1 = noise2 = 0.f;
		mixDc = 0.f;
	}

	float process(const VoiceParams& p, const VoiceInputs& in) {
		// --- Noise generator: unit RMS after its two poles --------------------
		noise1 += (noise.next() - noise1) * noiseK1;
		noise2 += (noise1 - noise2) * noiseK2;
		float hiss = noise2 * noiseGain;
		tapNoise = hiss;

		// --- Modulator: what the WAVE FORM switch sends to the MOD sliders ----
		float mod;
		switch (p.lfoWave) {
			case LFO_TRIANGLE: mod = in.triangle; break;
			case LFO_SQUARE: mod = in.square ? 1.f : -1.f; break;
			case LFO_RANDOM: mod = in.random; break;
			default: mod = clampf(kNoiseModRms * hiss, -1.5f, 1.5f); break;
		}

		// --- Envelope ---------------------------------------------------------
		// LFO mode: "the envelope curve will repeat at the same rate as the LFO"
		// while a key is held [Manual].
		bool envGate = p.trigMode == TRIG_LFO ? (in.gate && in.clock) : in.gate;
		envOut = env.process(envGate, sliderCv(p.attack, in.attackCv), sliderCv(p.decay, in.decayCv), p.sustain,
			sliderCv(p.release, in.releaseCv), dt, in.envTrig);
		// A patched envelope takes the place of this one wherever it goes; the
		// internal one goes on, for its output.
		float envelope = in.envInOn ? clampf(sane(in.envIn) * 0.1f, 0.f, 1.f) : envOut;

		// --- Controllers ------------------------------------------------------
		float bend = clampf(in.bend, -1.f, 1.f);
		// Pushing the lever away sends the LFO, rounded by a differential pair,
		// to the LFO MOD pot, and from there to the VCO and the VCF directly.
		float lever = 0.f;
		float push = clampf(in.push, 0.f, 1.f);
		if (push > 0.f && p.lfoMod > 0.f) {
			static const float norm = 1.f / std::tanh(kLeverLfoDrive);
			lever = push * loaded(lfoModTaper.get(p.lfoMod), kLeverLfoLoad) * norm
				* std::tanh(kLeverLfoDrive * in.triangle);
		}

		// Portamento: an RC lag on the keyboard voltage.
		float target = sane(in.pitch);
		float tau = kPortamentoTau * glideTaper.get(p.portamento);
		if (in.glide && tau > 1e-5f)
			pitch += (target - pitch) * glideCoef.get(tau, dt);
		else
			pitch = target;

		// --- VCO ---------------------------------------------------------------
		float volts = pitch + in.shift + (p.range - 1) + p.tune * kTuneVolts
			+ kVcoModOct * loaded(vcoModTaper.get(p.vcoMod), kVcoModLoad) * mod
			+ kBendVcoOct * loaded(p.bendVco, kBendLoad) * bend + kLeverLfoVcoOct * lever;
		volts += sane(in.fm) + drift;
		float hz = kFreqC4 * std::exp2(clampf(volts, -10.f, 8.f));
		float width = 0.5f;
		float pw = clampf(p.pulseWidth, 0.f, 1.f);
		switch (p.pwmMode) {
			case PWM_MAN: width -= kPulseSpanMan * pw; break;
			case PWM_LFO: width -= pw * (kPulseLfoMid + kPulseLfoSwing * in.triangle); break;
			default: width -= kPulseSpanEnv * pw * envelope; break;
		}
		if (in.pwmCv != 0.f)
			width -= 0.1f * sane(in.pwmCv);
		vco.process(hz * dt, width, p.subMode, in.sync, in.syncX);

		// --- Source mixer: volts at the first stage of the filter --------------
		float mix = kPulseVolts * loaded(p.pulseLevel, kPulseLoad) * vco.pulse
			+ kSawVolts * loaded(p.sawLevel, kSawLoad) * vco.saw
			+ kSubVolts * loaded(p.subLevel, kSubLoad) * vco.sub
			+ kNoiseVolts * loaded(p.noiseLevel, kNoiseLoad) * hiss;
		if (in.filterIn != 0.f)
			mix += kSawVolts * 0.2f * sane(in.filterIn);
		mixDc += (mix - mixDc) * mixK;
		mix -= mixDc;
		tapMixer = mix;
		if (in.preFilter)
			mix = kSawVolts * in.preFilter(in.preCtx, mix * (1.f / kSawVolts));
		// What starts the self-oscillation when nothing is fed to the filter.
		mix += 1e-5f * thermal.next();

		// --- VCF ---------------------------------------------------------------
		// The keyboard voltage reaches the filter after the portamento, with the
		// TRANSPOSE switch but without the key transpose [Manual].
		if (p.cutoff != cutoffSlider) {
			cutoffSlider = p.cutoff;
			cutoffOct = cutoffSliderOct(p.cutoff) - cutoffSliderOct(1.f);
		}
		float octaves = cutoffOct + clampf(p.vcfKybd, 0.f, 1.f) * (pitch + kKybdOffsetVolts)
			+ kVcfEnvOct * loaded(sliderCv(p.vcfEnv, in.vcfEnvCv), kVcfEnvLoad) * (in.vcfEnvOn ? clampf(in.vcfEnvIn, 0.f, 1.f) : envelope)
			+ kVcfModOct * loaded(vcfModTaper.get(p.vcfMod), kVcfModLoad) * mod
			+ kBendVcfOct * loaded(p.bendVcf, kBendLoad) * bend + kLeverLfoVcfOct * lever + sane(in.cutoffCv);
		float cutoff = kCutoffTop * std::exp2(clampf(octaves, -20.f, 6.f));
		cutoff = clampf(cutoff, 0.5f, std::min(24000.f, 0.45f * sampleRate));
		float res = clampf(sliderCv(p.resonance, in.resCv), 0.f, 1.f);
		float filtered;
		if (filter2x) {
			float a, b;
			filterUp.process(mix, a, b);
			float ya = filter.process(a, cutoff, res, 2.f * sampleRate);
			float yb = filter.process(b, cutoff, res, 2.f * sampleRate);
			filtered = filterDown.process(ya, yb) * (1.f + res);
		}
		else
			filtered = filter.process(mix, cutoff, res, sampleRate) * (1.f + res);
		tapFilter = filtered;

		// --- VCA ---------------------------------------------------------------
		vcfEnvNow = in.vcfEnvOn ? clampf(in.vcfEnvIn, 0.f, 1.f) : envelope;
		float gain;
		if (p.vcaMode == VCA_GATE) {
			if (in.gate)
				gateLevel += (1.f - gateLevel) * gateUp.get(kGateRiseTau, dt);
			else
				gateLevel += (kGateRest - gateLevel) * gateDown.get(kGateFallTau, dt);
			gain = (gateLevel - kVcaGateThreshold) / (1.f - kVcaGateThreshold);
		}
		else {
			gateLevel = 0.f;
			gain = (envelope - kVcaEnvThreshold) / (1.f - kVcaEnvThreshold);
		}
		gain = std::max(gain, 0.f) * clampf(sane(in.vcaCv) * 0.1f, 0.f, 1.f);
		gainNow = gain;
		// VOLUME: VR1 of the bender board, 100k A [Service p.5].
		float volume = volumeTaper.get(p.volume);
		return kVcaSat * std::tanh(filtered / kVcaSat) * gain * volume * kOutScale;
	}
};

}  // namespace sh101
