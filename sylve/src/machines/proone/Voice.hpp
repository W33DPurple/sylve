// The Pro-One voice: the two CEM3340 oscillators, the mixer with its noise
// source and external input, the CEM3320 filter, the CA3280 final VCA, the two
// CEM3310 envelope generators and the modulation section. Free of <rack.hpp>
// so it can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Tech] Sequential Circuits Pro-One Technical Manual TM100A, Dec 1981, in
//       ref/ProOne_technical_manual.pdf: functional tests (section 1), theory
//       of operation (section 2), the schematics SD112 (oscillators, filter,
//       amplifier, envelope generators) and SD121 (microcomputer, keyboard,
//       LFO, modulation), the parts list (section 6) and the data sheets of
//       the appendix. "[Tech SD112] R1147" is a part read on that sheet.
//       https://archive.org/details/Sequential_Pro_One_Technical_Manual
//   [Manual] Pro-One Operation Manual CM100B (what every control does, the
//       ranges it quotes), ref/ProOne_operation_manual.pdf,
//       https://archive.org/details/Sequential_Pro_One_Manual
//   [CEM3340] Curtis data sheet, ref/CEM3340_CEM3345_datasheet.pdf
//   [CEM3320] Curtis data sheet, ref/CEM3320_datasheet_Curtis.pdf
//   [CEM3310] Curtis data sheet, ref/CEM3310_datasheet_Curtis.pdf
//   [CA3280] RCA data sheet, reprinted in the appendix of [Tech]
//   [Druid-VCF] Electric Druid, "CEM3320 filter designs" (the Pro-One filter
//       redrawn; the output buffer has a gain of 3.4),
//       https://electricdruid.net/cem3320-filter-designs/
//   [Zavalishin] Vadim Zavalishin, "The Art of VA Filter Design" (trapezoidal
//       integrators, feedback loop solved without a one-sample delay)
// Whatever is not from one of them is marked "(est.)".
//
// Inside, voltages are those of the machine: the sawtooth of a CEM3340 is 0 to
// 10 V, an envelope 0 to 5 V. At the edges they follow the Rack conventions:
// audio is +/-5 V nominal, pitch is 1 V/oct with 0 V = C4.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace proone {

static constexpr float kPi = 3.14159265358979f;
// "Adjust R120 OSC A OFFSET so key A2 pitch is A-440" with OCTAVE on 1 and
// FREQUENCY at 0 [Tech 5-2]: the key C2 is then middle C, the 0 V of Rack.
// (The keys are named C0 to C3 [Manual 1-6]; with OCTAVE on 1 they play C2 to
// C5.)
static constexpr float kFreqC4 = 261.6256f;
// The keyboard voltage of the machine for that key: the DAC gives 1/12 V per
// key number, C0 is number 1 and the subtracter leaves it 0.083 V, C2 is
// 2.083 V [Tech 2-12, Manual 3-4].
static constexpr float kKeyVoltsC2 = 25.f / 12.f;
// kT/q at 27 degrees, for the discrete transistors and diodes.
static constexpr float kVt = 0.02585f;
// The Curtis chips are specified at 60 mV per decade, 18 mV per octave
// [CEM3320, CEM3310].
static constexpr float kCemVoltsPerDecade = 0.060f;
static constexpr float kCemVoltsPerOctave = 0.060f * 0.30103f;
// What an op-amp on +/-15 V can give (est.).
static constexpr float kRail = 13.5f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** A pot used as a divider (wiper at fraction t of its track) whose wiper
feeds a resistor: what reaches the load, as a fraction of what the top of the
pot would give. `ratio` is the pot over the load resistor. The ends are exact,
the middle sags. Every pot of the Pro-One is linear, 100k [Tech 6-1]. */
inline float loaded(float t, float ratio) {
	t = clampf(t, 0.f, 1.f);
	return t / (1.f + ratio * t * (1.f - t));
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

/** 1 - exp(-dt / tau), recomputed only when tau changes. In double: a time
constant of 20 s is a million samples, and what is added at each one is far
under the last digit of a float. */
struct LagCoef {
	float tau = -1.f, dt = -1.f;
	double k = 1.0;
	double get(float newTau, float newDt) {
		if (newTau != tau || newDt != dt) {
			tau = newTau;
			dt = newDt;
			k = tau > 1e-7f ? -std::expm1(-(double) dt / tau) : 1.0;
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

// --- Oscillators [Tech 2-2, 2-3, SD112, CEM3340] ----------------------------
// Each oscillator sums its control voltages as currents into pin 15 of its
// CEM3340, 100k for one volt per octave (the keyboard through R121, the
// OCTAVE switch through R133, the PITCH wheel through R127 and the modulation
// through R125, all 100k).
// FREQUENCY of oscillator A: R119 between +15 V and 0 V, wiper into R131
// 1.2M: 15 V * 100k / 1.2M = 1.25 octave ("over 1V of control" [Tech 2-2]).
static constexpr float kFreqKnobOct = 15.f * 100.f / 1200.f;
static constexpr float kFreqKnobLoad = 100.f / 1200.f;
// FREQUENCY of oscillator B is wired otherwise: the top of R139 is on +15 V,
// its wiper feeds R153 300k and its bottom goes to R141 47k and the LO FREQ
// switch S116. NORMAL leaves that end open: the pot is a series resistance,
// 15 V / (300k + 100k (1 - x)), from 37.5 to 50 uA: the same 1.25 octave, but
// not quite straight. LO FREQ ties it to -15 V: the wiper then goes from
// -5.4 V to +15 V, from -16.3 to +50 uA: 5.4 octaves further down at the
// bottom, and nothing changed at the top ("if OSC B FREQUENCY is set to 10,
// the LO FREQ switch will appear to have no effect" [Tech 1-4]).
/** Octaves the FREQUENCY knob of oscillator B adds; 0 at the bottom on NORMAL. */
inline float freqKnobB(float x, bool loFreq) {
	x = clampf(x, 0.f, 1.f);
	if (!loFreq)
		return 15.f / (4.f - x) - 3.75f;
	float up = 100.f * (1.f - x), down = 100.f * x + 47.f;  // kilohms
	float volts = 15.f - 30.f * up / 147.f, source = up * down / 147.f;
	return 100.f * volts / (300.f + source) - 3.75f;
}
// MASTER TUNE: R1210 between +15 V and 0 V into R126 and R146 4.7M: +/-7.5 V
// * 100k / 4.7M = +/-0.16 octave, "a four-semitone range" [Manual 1-2].
static constexpr float kMasterTuneOct = 7.5f * 100.f / 4700.f;
// With no control current the CEM3340 does not stop: its exponential
// generator is 22 Rs / Rt time constants below the reference current
// [CEM3340: "a negative input current will produce the same output as a zero
// input current"]. Rs R134 1.82k, Rt R130 5.62k, reference R137 2.21M from
// +15 V, timing capacitor C105 1000 pF: 3 / (2 * 2.21M * 1 nF) = 679 Hz at the
// reference, 0.55 Hz at the floor, 8.9 octaves under middle C.
static constexpr float kVcoFloorOct = -8.904f;
static constexpr float kVcoTopOct = 6.6f;  // 25 kHz: beyond, nothing to hear

// PITCH wheel: R1, 100k between R118 and R117, 82k to +15 V and to -15 V; its
// wiper reaches R127 and R145 (50k together) through the two diodes D101 and
// D102 head to tail, the "deadband" which lets the wheel be a little off
// centre [Tech 2-2]. A wheel turns its pot over a part of the track only;
// that part is not written anywhere. A third of it (est.) gives +/-1.86 V at
// the wiper behind 65k, and through the diodes 0.63 octave: the "about a
// fifth" of [Manual 1-2], "at least a fourth" of [Tech 1-6]. The same third
// makes the MOD wheel at its top as deep as the DIRECT path, as [Tech 1-9]
// says it is.
static constexpr float kWheelTravel = 0.327f;
static constexpr float kBendVolts = 30.f * 100.f * 0.5f * kWheelTravel / 264.f;
static constexpr float kBendSource = 65e3f, kBendLoad = 50e3f;
// 1N914, taken as an ordinary small silicon diode: Is = 2.5 nA, n = 1.75
// (est.).
static constexpr float kDiodeIs = 2.52e-9f, kDiodeN = 1.752f;

/** Two diodes head to tail in series with a resistance r, fed from vin:
solves v + 2 Is r sinh(v / (n Vt)) = vin for the voltage across the diodes
(Newton, from above, where it cannot overshoot). */
inline float diodePair(float vin, float r) {
	float av = std::fabs(vin);
	if (av < 1e-4f)
		return vin;
	const float a = 2.f * kDiodeIs * r, b = kDiodeN * kVt;
	float v = std::min(av, b * std::asinh(av / a));
	for (int i = 0; i < 4; i++) {
		float e = std::exp(v / b);
		float sh = 0.5f * (e - 1.f / e), ch = 0.5f * (e + 1.f / e);
		v -= (v + a * sh - av) / (1.f + a / b * ch);
	}
	return vin < 0.f ? -v : v;
}

/** Octaves the PITCH wheel (-1..1) adds to both oscillators. */
inline float bendOct(float wheel) {
	float volts = kBendVolts * clampf(wheel, -1.f, 1.f);
	float across = diodePair(volts, kBendSource + kBendLoad);
	return (volts - across) * kBendLoad / (kBendSource + kBendLoad);
}

// PULSE WIDTH: the knob (R165, R187) is between -5 V and 0 V and goes through
// 100k (R169, R186) into an inverting summer, whose feedback R170, R178 is
// 100k on the diagram and 110k in the parts list [Tech SD112, 6-1]. The
// CEM3340 gives 0 % at 0 V and 100 % at 5 V [CEM3340]. With 110k and the sag
// of the loaded knob the square is at 5.6 on the dial and the pulse vanishes
// at 9.5: "normally occurs between dial markings 5 and 6" [Tech 1-3], "trim
// PULSE WIDTHs near 9, too far clockwise causes pulse to degenerate to dc"
// [Manual, Bass Clav]. With 100k it would be 6.2 and 10: 110k is kept.
static constexpr float kPulseGain = 110.f / 100.f;
// The modulation comes in through 100k too (R166, R185): 22 % per volt, a
// positive voltage narrowing the pulse.
static constexpr float kPulseModPerVolt = kPulseGain / 5.f;

/** Part of the cycle the pulse is high, before the modulation. */
inline float pulseDuty(float knob) {
	return kPulseGain * loaded(knob, 1.f);
}

// Levels [Tech SD112, the figures drawn beside the outputs].
// CEM3340: sawtooth 0 to 10 V, triangle 0 to 5 V.
static constexpr float kSawVolts = 10.f, kTriVolts = 5.f;
// Oscillator A: the pulse output is pulled to -15 V by R168 10k and R177 20k,
// +4 V high and -8 V low at their junction. The two shapes are mixed by R172
// 120k (sawtooth) and R171 200k (pulse) in front of the follower U105; a shape
// switched off has its resistor grounded.
static constexpr float kPulseAHigh = 4.f, kPulseALow = -8.f;
static constexpr float kSawAGain = 200.f / 320.f, kPulseAGain = 120.f / 320.f;
// Oscillator B and the LFO: the pulse is pulled to 0 V by 10k, 0 to 13 V. The
// sawtooth (R180, R151 100k) and the pulse (R183, R152 200k) meet on R182,
// R115 33k at the + input of a summer whose - input has 100k to 0 V and 100k
// of feedback, a gain of 2. Here a shape switched off leaves its resistor
// open: no ground is drawn on these two switches, as there is on those of
// oscillator A. The sawtooth alone is 10 V * 33 / 133 * 2 = 4.96 V, the pulse
// alone 13 V * 33 / 233 * 2 = 3.68 V, and the two together 4.41 V and 2.87 V.
// Three things agree with that reading: [Tech fig. 2-5] shows the sawtooth
// alone on a scope, 5 V; the mixer then gets the same from both oscillators,
// 6.25 V into 150k and 4.96 V into 120k ("OSC B should be as loud as OSC A"
// [Tech 1-5]); and the trill of the LFO square is the one of [Tech 1-9] (see
// the modulation below).
// The TRIANGLE switch brings the triangle to the - input through 100k, with
// 560k to -15 V which centres it: it comes out upside down between +2.7 and
// -2.3 V, and the gain of the two others rises to 3.18.
static constexpr float kPulseBHigh = 13.f;
static constexpr float kSumGain = 2.f, kSumGainTri = 3.f + 100.f / 560.f;
static constexpr float kSumTriOffset = 15.f * 100.f / 560.f;

/** Output of the summer of oscillator B or of the LFO for a sawtooth (0..1),
a triangle (0..1) and a pulse (0..1), with their three switches. */
inline float shapeSum(float saw, float tri, float pulse, bool sawOn, bool triOn, bool pulseOn) {
	// What reaches the + input: conductances in units of 1 / 100k, the
	// sawtooth 1, the pulse 1/2, R182 100 / 33.
	float load = 100.f / 33.f + (sawOn ? 1.f : 0.f) + (pulseOn ? 0.5f : 0.f);
	float in = ((sawOn ? kSawVolts * saw : 0.f) + (pulseOn ? 0.5f * kPulseBHigh * pulse : 0.f)) / load;
	float out = triOn ? in * kSumGainTri - kTriVolts * tri + kSumTriOffset : in * kSumGain;
	return clampf(out, -kRail, kRail);
}

/** A waveform with steps, given one sample late so that the sample before a
step can be rounded as well as the one after (the two-sample polynomial
correction of a band-limited step). */
struct Stepped {
	float held = 0.f;         // the sample that is about to leave
	float before = 0.f;       // correction of that sample by the steps that follow it
	float after = 0.f;        // correction of the next one by the steps before it

	void reset(float v) {
		held = v;
		before = after = 0.f;
	}
	/** A step of `height` happened d samples (0..1) before the newest sample. */
	void step(float height, float d) {
		before += 0.5f * height * d * d;
		after -= 0.5f * height * (1.f - d) * (1.f - d);
	}
	/** Takes the newest sample, returns the one before it, corrected. */
	float push(float v) {
		float out = held + before;
		held = v + after;
		before = after = 0.f;
		return out;
	}
};

/** The core of a CEM3340 seen through its sawtooth: a ramp that falls when it
reaches the top, the triangle it is folded from, and the pulse, high while the
ramp is below the pulse width voltage. (That the pulse starts with the ramp is
what [Manual 2-2] describes: an oscillator A with a wide pulse, synchronised
to a much higher oscillator B, "may degenerate to dc since the pulse is not
given a chance to discharge before being resynced".)

Hard sync: "the falling edge of the OSC B sawtooth" turns on Q101, which
discharges the timing capacitor of oscillator A [Tech 2-2]: its ramp starts
again from the bottom. */
struct Vco {
	float phase = 0.f;        // 0..1 along the ramp
	bool high = false;        // the pulse comparator
	Stepped sawOut, pulseOut;
	float triHeld = 0.f;
	// One sample late, like the two others.
	float saw = 0.f, pulse = 0.f, tri = 0.f;
	// The ramp fell of its own during the last sample, `fellAgo` samples
	// before its end: what oscillator A is synchronised to.
	bool fell = false;
	float fellAgo = 0.f;

	void reset() {
		phase = 0.f;
		high = false;
		sawOut.reset(0.f);
		pulseOut.reset(0.f);
		triHeld = saw = pulse = tri = 0.f;
		fell = false;
	}

	/** PHASE RESET: the capacitor discharged, as a sync pulse leaves it, and
	no memory of the wave before. */
	void restart(float width) {
		phase = 0.f;
		high = width > 0.f;
		sawOut.reset(0.f);
		pulseOut.reset(high ? 1.f : 0.f);
		triHeld = saw = tri = 0.f;
		pulse = high ? 1.f : 0.f;
		fell = false;
	}

	/** `inc` is the frequency over the sample rate, `width` the part of the
	cycle the pulse is high (0 or less: never, 1 or more: always). `sync`: the
	other oscillator fell `syncAgo` samples (0..1) before the end of this
	sample. */
	void process(float inc, float width, bool sync = false, float syncAgo = 0.f) {
		inc = clampf(inc, 0.f, 0.45f);
		float p = phase, t = 0.f;  // t: time since the last sample, 0..1
		// The width moved under the ramp without the ramp crossing it.
		bool now = p < width;
		if (now != high) {
			pulseOut.step(now ? 1.f : -1.f, 1.f);
			high = now;
		}
		fell = false;
		float syncAt = sync ? 1.f - clampf(syncAgo, 0.f, 1.f) : 2.f;
		for (int guard = 0; guard < 8; guard++) {
			// What comes first: the ramp reaching the width, its top, or the sync?
			float next = 1.f;
			int what = 0;
			if (inc > 0.f) {
				float top = t + (1.f - p) / inc;
				if (high && width < 1.f) {
					float cross = t + (width - p) / inc;
					if (cross < next && cross <= top) {
						next = cross;
						what = 1;
					}
				}
				if (what == 0 && top < next) {
					next = top;
					what = 2;
				}
			}
			if (syncAt >= t && syncAt < next) {
				next = syncAt;
				what = 3;
			}
			if (what == 0)
				break;
			p += (next - t) * inc;
			t = next;
			float ago = 1.f - t;
			if (what == 1) {
				high = false;
				pulseOut.step(-1.f, ago);
			}
			else {
				if (what == 2) {
					sawOut.step(-1.f, ago);
					fell = true;
					fellAgo = ago;
				}
				else {
					sawOut.step(-p, ago);
					syncAt = 2.f;
				}
				p = 0.f;
				if (!high && width > 0.f) {
					high = true;
					pulseOut.step(1.f, ago);
				}
			}
		}
		p += (1.f - t) * inc;
		phase = p;
		saw = sawOut.push(p);
		pulse = pulseOut.push(high ? 1.f : 0.f);
		tri = triHeld;
		triHeld = p < 0.5f ? 2.f * p : 2.f - 2.f * p;
	}
};

// --- Mixer [Tech 2-4, SD112] -------------------------------------------------
// The three knobs feed pin 1 of the CEM3320, the summing node of its first
// stage, through R1147 150k (OSC A), R1148 120k (OSC B) and R1152 220k
// (NOISE/EXT). That stage has R1159 100k from its output back to its input,
// 90.9k with the megohm the chip puts across it [CEM3320]: a source comes out
// of it multiplied by 90.9k / R.
static constexpr float kStageR = 100.f * 1000.f / 1100.f;  // kilohms
static constexpr float kMixA = kStageR / 150.f, kMixB = kStageR / 120.f, kMixNoise = kStageR / 220.f;
static constexpr float kMixALoad = 100.f / 150.f, kMixBLoad = 100.f / 120.f;
// The noise is the base-emitter junction of Q103 in breakdown, amplified 3
// times by U107 and then, after the NOISE/EXT knob, 214 times by the
// microphone preamplifier U108 (R1123 1M, R1121 4.7k), which is flat from
// 31 Hz (C132, C133 behind R1121) to 15.9 kHz (C136 10 pF across R1123). What
// the junction gives is not written anywhere ("to increase the noise output
// with certain later batches of transistors, R1120 was changed" [Tech 2-4]):
// 2.5 V RMS at the output of the preamplifier with the knob at 10, as loud as
// a sawtooth (est.).
static constexpr float kNoiseVolts = 2.5f;
static constexpr float kNoisePole = 15900.f;
// AUDIO IN takes the place of the noise in front of the same preamplifier.
// It was made for a microphone: +/-5 V of Rack would be clipped at once
// ("line-level audio can overdrive the input" [Manual 3-1]). The input is
// brought down so that +/-5 V with the knob at 10 feeds the filter as much as
// the sawtooth of oscillator A does (est.); louder, the preamplifier clips as
// it does on the machine.
static constexpr float kExtGain = 0.5f * kSawVolts * kSawAGain * 220.f / 150.f / 5.f;
// The audio gate: the preamplifier is rectified with a gain of 2.1 (R1119
// 100k, R1129 47k) into C130 10 nF and R1115 3.9M, 39 ms, and compared with
// 0.8 V (R1112 100k, R1114 5.6k from +15 V) with R1113 120k of hysteresis:
// the gate opens above 1.33 V and closes under 0.19 V, 0.63 and 0.09 V at the
// preamplifier [Tech 2-4, SD112].
static constexpr float kAudioGateOn = 0.63f, kAudioGateOff = 0.09f, kAudioGateTau = 0.039f;

// --- Filter [Tech 2-5, SD112, CEM3320, Druid-VCF] ----------------------------
// Four stages of the CEM3320, each a current-controlled cell that charges
// C 150 pF, with 100k from its output to its input (90.9k with the megohm of
// the chip) and 91k from the stage before: unity gain, and a pole at
//   fp = A / (2 pi * 90.9k * 150 pF) * exp(-Vc / Vt),  A = 0.9 at Vc = 0
// [CEM3320]: 10.5 kHz with pin 12 at 0 V, an octave above the data sheet
// circuit, whose capacitors are 300 pF [Druid-VCF]. The cell cannot give
// more than 3 times its input current: 35 kHz.
static constexpr float kPoleHz0 = 0.9f / (2.f * kPi * kStageR * 1e3f * 150e-12f);
static constexpr float kPoleHzMax = kPoleHz0 * 3.f / 0.9f;
static constexpr float kStageGain = kStageR / 91.f;
// Pin 12 is driven by the inverting summer U115 with R1174 2k of feedback:
// 2 mV per microampere, 0.111 octave.
//   CUTOFF     R1188 between +15 V and 0 V, into R1171 100k: 0 to 150 uA
//   offset     R1175 200k to -15 V: -75 uA. The knob covers 8.3 octaves each
//              side of 10.5 kHz: 33 Hz at 0, and "the superaudio range is
//              encountered at about 7 on the dial" [Tech 1-7] (26 kHz here).
//   KEYBOARD   R1191 from the keyboard voltage, into R1173 75k: 1.48 octave
//              per volt at 10, one at 8.1 ("with KEYBOARD AMOUNT set to 8, the
//              scale should be fairly accurate" [Tech 1-7])
//   ENVELOPE   R1190 from the filter envelope, into R1172 47k: 11.8 octaves
//              for its 5 V
//   modulation R1170 39k: 2.84 octaves per volt
static constexpr float kCutoffOctPerVolt = 2.f / kCemVoltsPerOctave;  // for a volt into a kilohm
static constexpr float kCutoffKnobOct = 15.f / 100.f * kCutoffOctPerVolt;
static constexpr float kCutoffOffsetOct = -15.f / 200.f * kCutoffOctPerVolt;
static constexpr float kKbdOct = kCutoffOctPerVolt / 75.f, kKbdLoad = 100.f / 75.f;
static constexpr float kEnvOct = kCutoffOctPerVolt / 47.f, kEnvLoad = 100.f / 47.f;
static constexpr float kFilterModOct = kCutoffOctPerVolt / 39.f;
/** Pole frequency for a position of the CUTOFF knob alone. */
inline float cutoffHz(float knob) {
	float hz = kPoleHz0 * std::exp2(kCutoffKnobOct * loaded(knob, 1.f) + kCutoffOffsetOct);
	return std::min(hz, kPoleHzMax);
}
// The cell is "current-in, current-out": Iout = (Iref - Iin) A, Iref 63 uA,
// its input a diode to ground [CEM3320]. It is straight as long as that diode
// conducts: the input current cannot go below zero, 63 uA under its rest, 5.7
// V across the 90.9k. And an output swings 12 V peak to peak around its rest
// of 6.9 V [CEM3320]: 6 V each way (est.: taken as symmetrical).
static constexpr float kStageDrive = 63e-6f * kStageR * 1e3f;
static constexpr float kStageSwing = 6.f;
// Resonance: the output of the fourth stage goes through C143 2.2 uF and
// R1145 68k (1.06 Hz) to the buffer U110, 1 + R1144 240k / R1146 100k = 3.4
// ([Tech 2-5] writes 2.4, the ratio alone; [Druid-VCF] reads 3.4 too), then
// R1162 51k onto R1163 3k and the 3.6k of pin 8: 1 / 32.2. The cell behind
// pin 8 is "the traditional transconductance type of amplifier", its output
// tied to the input of the first stage; [CEM3320 fig. 6] gives its
// transconductance, 1 mS at 100 uA and bending over: 2.25 mS * I / (I + 125
// uA) follows that curve. RESONANCE is R1189 between +15 V and 0 V into R1157
// 200k: 0 to 75 uA.
static constexpr float kBufferGain = 3.4f;
static constexpr float kResDivider = 1.636f / 52.636f;
static constexpr float kCouplingHz = 1.064f;
inline float resAmps(float knob) {
	return 75e-6f * loaded(knob, 0.5f);
}
inline float resSiemens(float amps) {
	return 2.25e-3f * amps / (amps + 125e-6f);
}
// With those figures the loop gain reaches 4, where four equal poles
// oscillate, at 4.3 on the dial. The functional test wants it "between 5 and
// 6" [Tech 1-7] and the owner's manual says "beyond 7" [Manual 2-6]: the
// loop is brought down by 22 %, inside the tolerances of the cell (20 % on
// its transconductance, 25 % on the 3.6k), so that it starts at 5.8, in the
// range of the test and as near to the owner's manual as that allows (est.).
static constexpr float kResStart = 0.58f;
/** Small-signal gain of the resonance loop for a position of the knob. */
inline float resLoop(float knob) {
	return 4.f * resSiemens(resAmps(knob)) / resSiemens(resAmps(kResStart));
}
// A transconductance amplifier gives no more than its control current, which
// is what holds the oscillation: that current into the 90.9k of the first
// stage, as a tanh (est.: the large-signal curve is not in the data sheet).
inline float resLimit(float knob) {
	return resAmps(knob) * kStageR * 1e3f;
}

/** The CEM3320 as the Pro-One wires it: four equal lowpass stages in a row,
24 dB per octave, and the resonance cell from the buffered output back to the
first stage.

Works in volts at the stage outputs, counted from their rest and with the
inversion of each stage taken out. The stages are trapezoidal integrators and
the loop is solved without delay [Zavalishin], the tanh of the resonance cell
included (Newton); the limits of the cells are then applied stage by stage. */
struct Cem3320 {
	float s[4] = {};
	float coupling = 0.f;     // C143: what the buffer does not see
	float buffer = 0.f;       // output of U110, volts
	float cutoff = -1.f, rate = 0.f, g = 0.f, G = 0.f, couplingK = 0.f;

	void reset() {
		for (float& v : s)
			v = 0.f;
		coupling = buffer = 0.f;
	}

	/** Every capacitor where a steady input `x` would leave it. */
	void settle(float x) {
		for (float& v : s) {
			v = clampf(x, -kStageSwing, kStageSwing);
			x = v * kStageGain;
		}
		coupling = s[3];
		buffer = 0.f;
	}

	/** `x`: the sources, volts at the output of the first stage. `loop`,
	`limit`: resLoop() and resLimit(). Returns the output of the buffer. */
	float process(float x, float hz, float loop, float limit, float sr) {
		if (hz != cutoff || sr != rate) {
			if (sr != rate)
				couplingK = 1.f - std::exp(-2.f * kPi * kCouplingHz / sr);
			cutoff = hz;
			rate = sr;
			g = std::tan(kPi * clampf(hz / sr, 1e-6f, 0.45f));
			G = g / (1.f + g);
		}
		// Output of the fourth stage for an input u of the first: K u + S.
		float Gk = G * kStageGain, h = 1.f - G;
		float K = G * Gk * Gk * Gk;
		float S = h * (s[3] + Gk * (s[2] + Gk * (s[1] + Gk * s[0])));
		float fb = 0.f;
		if (loop > 0.f && limit > 1e-6f) {
			// What the cell sees: the buffer, which clips at the rails.
			const float ceiling = kRail / kBufferGain;
			float a = loop / limit;
			float y = (K * x + S + K * loop * coupling) / (1.f + K * loop);
			for (int i = 0; i < 2; i++) {
				float z = clampf(y - coupling, -ceiling, ceiling);
				float th = std::tanh(a * z);
				float slope = std::fabs(y - coupling) < ceiling ? loop * (1.f - th * th) : 0.f;
				y -= (y - K * (x - limit * th) - S) / (1.f + K * slope);
			}
			fb = limit * std::tanh(a * clampf(y - coupling, -ceiling, ceiling));
		}
		float in = x - fb;
		for (int i = 0; i < 4; i++) {
			float drive = (in - s[i]) / (1.f + g);  // in - y, for y = in G + s (1 - G)
			// The input diode of the cell: one way only, and the other way round
			// at each stage, since each one inverts.
			if (i & 1)
				drive = std::min(drive, kStageDrive);
			else
				drive = std::max(drive, -kStageDrive);
			float v = g * drive;
			float y = s[i] + v;
			if (y > kStageSwing || y < -kStageSwing) {
				y = clampf(y, -kStageSwing, kStageSwing);
				s[i] = y;
			}
			else
				s[i] = y + v;
			if (!std::isfinite(s[i]))
				s[i] = 0.f;
			in = y * kStageGain;
		}
		float out = in / kStageGain;
		coupling += (out - coupling) * couplingK;
		buffer = clampf(kBufferGain * (out - coupling), -kRail, kRail);
		return buffer;
	}
};

// --- Final VCA [Tech 2-6, SD112, CA3280] --------------------------------------
// Half of a CA3280 with its linearising diodes: R1141 68k from +15 V gives
// them 0.21 mA, and the signal comes through R1142 20k and R1140 20k. With
// the diodes the output is the control current times the signal current over
// the diode current, straight until the signal current reaches the diode
// current and flat beyond [CA3280 fig. 12]: 0.21 mA * 40k = 8.4 V at the
// buffer of the filter. One sawtooth at 10 on the mixer is 6.4 V there; two
// are clipped.
static constexpr float kVcaLinear = (15.f - 0.7f) / 68e3f * 40e3f;
/** The transfer of [CA3280 fig. 12], its corners rounded a little (est.). */
inline float vcaShape(float x) {
	float a = std::fabs(x);
	if (a <= 0.9f)
		return x;
	float y = a >= 1.1f ? 1.f : 1.f - 2.5f * (1.1f - a) * (1.1f - a);
	return x < 0.f ? -y : y;
}
// The control current comes from Q104, base on 0 V, through R1143 3.9k from
// U115, which gives the VOLUME wiper times 1.021 plus 0.32 V (R1169 1k, R1168
// 47k to -15 V) "to compensate for the drop across the current-converting
// transistor" [Tech 2-7]. That drop is taken as 0.6 V: nothing flows until
// the envelope, after VOLUME, is at 0.28 V, 5.5 % of its peak, then the gain
// rises in a straight line. R1122 10k turns the output current into volts.
static constexpr float kVcaGain = 1.f + 1.f / 47.f, kVcaOffset = 15.f / 47.f - 0.6f;
/** Volts at AUDIO OUT for a full-scale signal, envelope `volts` after VOLUME. */
inline float vcaVolts(float volts) {
	return std::max(0.f, kVcaGain * volts + kVcaOffset) / 3.9e3f * 10e3f;
}
// Volts of Rack for one volt at AUDIO OUT: what makes one sawtooth at 10 on
// the mixer, filter and amplifier open, +/-5 V (est.: the machine gives +/-9.5
// V there).
static constexpr float kOutScale = 5.f / (12.37f * 0.5f * kSawVolts * kSawAGain * kMixA * kBufferGain / kVcaLinear);

// --- Envelope generators [Tech 2-7, SD112, CEM3310] ---------------------------
// Two CEM3310, each with Rx 24k (R1197, R1201) and Cx 39 nF (C156, C161):
// 0.94 ms, multiplied by exp(-Vc / Vt) for the voltage of each knob, 60 mV
// per decade [CEM3310]. The knobs are 100k, "wired from -5V to ground" through
// 1.8M for ATTACK and RELEASE (R1196, R1200, R1206, R1208) and 2.0M for DECAY
// (R1198, R1207): 263 and 238 mV at 10, 24 000 and 9 300 times.
//   attack   towards Vz 6.5 V, ended at Vp 5 V: 1.47 time constant, 1.4 ms to
//            33 s ("from 2 milliseconds to more than 6 seconds" [Manual 2-6])
//   decay    0.94 ms to 8.7 s of time constant
//   release  0.94 ms to 23 s ("a minimum of 15 seconds for the pitch to fully
//            release" [Tech 1-7])
// SUSTAIN is 0 to 5 V (100k under R1199 200k from +15 V).
static constexpr float kEnvTau = 24e3f * 39e-9f;
static constexpr float kEnvAsymptote = 6.5f, kEnvPeak = 5.f;
static constexpr float kAttackKnobVolts = 5.f * 100.f / 1900.f, kDecayKnobVolts = 5.f * 100.f / 2100.f;
static constexpr float kReleaseKnobVolts = kAttackKnobVolts;

/** Time constant of a stage for a position of its knob. */
inline float envTau(float knob, float knobVolts) {
	return kEnvTau * std::pow(10.f, clampf(knob, 0.f, 1.f) * knobVolts / kCemVoltsPerDecade);
}
/** Time the attack takes for a position of its knob. */
inline float attackSeconds(float knob) {
	return envTau(knob, kAttackKnobVolts) * std::log(kEnvAsymptote / (kEnvAsymptote - kEnvPeak));
}

/** envTau, recomputed only when the knob moves. */
struct KnobTau {
	float knob = -1.f, tau = 0.f;
	float get(float newKnob, float knobVolts) {
		if (newKnob != knob) {
			knob = newKnob;
			tau = envTau(knob, knobVolts);
		}
		return tau;
	}
};

/** A CEM3310. It has a gate and a trigger: the attack needs both, and a
trigger during a gate starts it again from where the output is. A gate alone
only brings the output to the sustain level, "approaching it asymptotically
with a RC time constant of RxCx (exp(Vca / Vt) + 1)", one to two times the
shortest [CEM3310]. Output in volts, 0 to 5. */
struct Cem3310 {
	double level = 0.0;
	bool attacking = false;
	KnobTau attack, decay, release;
	LagCoef ka, kd, kr, kf;

	void reset() {
		level = 0.0;
		attacking = false;
	}

	float process(bool gate, bool trigger, float a, float d, float sustain, float r, float dt) {
		if (!gate)
			attacking = false;
		else if (trigger)
			attacking = true;
		if (!gate) {
			level -= level * kr.get(release.get(r, kReleaseKnobVolts), dt);
		}
		else if (attacking) {
			level += (kEnvAsymptote - level) * ka.get(attack.get(a, kAttackKnobVolts), dt);
			if (level >= kEnvPeak) {
				level = kEnvPeak;
				attacking = false;
			}
		}
		else {
			double target = kEnvPeak * clampf(sustain, 0.f, 1.f);
			if (level > target)
				level += (target - level) * kd.get(decay.get(d, kDecayKnobVolts), dt);
			else
				level += (target - level) * kf.get(kEnvTau * (1.f + kEnvTau / attack.get(a, kAttackKnobVolts)), dt);
		}
		return (float) level;
	}
};

// --- Modulation [Tech 2-8, SD121] ---------------------------------------------
// Each AMOUNT knob feeds, through its ROUTE switch, a 100k of one of the two
// busses, and the 100k of the other is grounded: three 100k meet at the +
// input of each buffer. DIRECT: U101-14, "a gain of 2" (R112, R113 68k): two
// thirds of a source at 10. WHEEL: U101-1, a gain of 6.1 (R109 220k, R104
// 43k), then the MOD wheel R2 and a follower; the wheel uses about a third of
// its track (see kWheelTravel) and "the WHEEL test results will be the same as
// the DIRECT results" [Tech 1-9]: two thirds too with the wheel at its top.
static constexpr float kBusGain = 2.f / 3.f, kBusLoad = 2.f / 3.f;
// The three sources at the top of their knobs:
//   FILT ENV  0 to 5 V
//   OSC B     its summer: 0 to 5 V for the sawtooth alone, +2.7 to -2.3 V for
//             the triangle, 0 to 3.7 V for the pulse alone. Nothing takes its
//             mean away: the sawtooth and the pulse push their destination up.
//   LFO       its summer, the same figures
// and what a volt of a bus does: an octave on an oscillator (R125, R147 100k),
// 22 % of pulse width, 2.84 octaves on the filter (R1170 39k). Oscillator B at
// 10 with its sawtooth sweeps oscillator A over 3.3 octaves and the filter
// over 9.4, at audio rate. The LFO square at 10 is a trill of 2.45 octaves,
// one octave at 4.8 on the dial and 1.8 at 8: "at 4 - 5 on the dial the higher
// note will be an octave above the initial frequency. At about position 8 the
// range will be two octaves" [Tech 1-9].
enum Route { ROUTE_DIRECT, ROUTE_WHEEL };
enum Dest { DEST_DIRECT, DEST_OFF, DEST_WHEEL };

// --- The voice ---------------------------------------------------------------

/** The knobs and switches that shape the sound. Knobs are 0..1. */
struct VoiceParams {
	// Modulation
	float modEnv = 0.f, modOscB = 0.f, modLfo = 0.f;
	int routeEnv = ROUTE_DIRECT, routeOscB = ROUTE_DIRECT, routeLfo = ROUTE_DIRECT;
	int toFreqA = DEST_OFF, toPwA = DEST_OFF, toFreqB = DEST_OFF, toPwB = DEST_OFF, toFilter = DEST_OFF;
	// Oscillator A
	float freqA = 0.f;
	int octaveA = 1;  // 0..3
	bool sawA = true, pulseA = false;
	float pwA = 0.5f;
	bool sync = false;
	// Oscillator B
	float freqB = 0.f;
	int octaveB = 1;
	bool sawB = true, triB = false, pulseB = false;
	float pwB = 0.5f;
	bool loFreq = false, kybdB = true;
	// Mixer
	float mixA = 1.f, mixB = 0.f, mixNoise = 0.f;
	// Filter
	float cutoff = 1.f, resonance = 0.f, envAmount = 0.f, kbdAmount = 0.f;
	float filterA = 0.f, filterD = 0.f, filterS = 1.f, filterR = 0.f;
	// Amplifier
	float ampA = 0.f, ampD = 0.f, ampS = 1.f, ampR = 0.f;
	float masterTune = 0.f;  // -1..1
	float volume = 1.f;
	// Added for Rack: both oscillators start again at each note.
	bool phaseReset = false;
};

/** What reaches the voice at each sample. */
struct VoiceInputs {
	float pitch = 0.f;        // keyboard voltage after the glide, 1 V/oct, 0 V = C4
	float filterVolts = 0.f;  // what the KEYBOARD AMOUNT knob divides, volts of the machine
	bool gate = false;
	bool trigger = false;     // the envelopes attack at this sample, if their gate is high
	float lfo = 0.f;          // output of the LFO summer, volts
	float bend = 0.f;         // PITCH wheel, -1..1
	float wheel = 0.f;        // MOD wheel, 0..1
	float audio = 0.f;        // AUDIO IN, volts of Rack...
	bool audioOn = false;     // ...when a plug is in: it takes the place of the noise
};

/** What a destination switch lets through: the DIRECT bus, the WHEEL bus or
nothing. */
inline float pick(int dest, float direct, float wheel) {
	return dest == DEST_DIRECT ? direct : (dest == DEST_WHEEL ? wheel : 0.f);
}

/** Two to one: a lowpass (windowed sinc, Kaiser, 80 dB) flat up to 0.83 of
half the output rate and shut above that half (20 and 24 kHz at 48 kHz), and
one sample kept out of two. It delays the output by 60 samples of the fast
rate, 0.6 ms. */
struct Decimator {
	static constexpr int kTaps = 121, kSize = 128;
	float h[kTaps] = {};
	float line[kSize] = {};
	int at = 0;

	Decimator() {
		const int mid = kTaps / 2;
		const double beta = 8.0, cut = 22.0 / 96.0, pi = 3.141592653589793;
		auto bessel = [](double x) {
			double sum = 1.0, term = 1.0;
			for (int k = 1; k < 30; k++) {
				term *= (x / (2.0 * k)) * (x / (2.0 * k));
				sum += term;
			}
			return sum;
		};
		double total = 0.0;
		double taps[kTaps];
		for (int i = 0; i < kTaps; i++) {
			int n = i - mid;
			double sinc = n == 0 ? 2.0 * cut : std::sin(2.0 * pi * cut * n) / (pi * n);
			double r = (double) n / mid;
			taps[i] = sinc * bessel(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / bessel(beta);
			total += taps[i];
		}
		for (int i = 0; i < kTaps; i++)
			h[i] = (float) (taps[i] / total);
	}

	void reset() {
		for (float& v : line)
			v = 0.f;
	}
	void push(float v) {
		at = (at + 1) & (kSize - 1);
		line[at] = v;
	}
	float out() const {
		float acc = 0.f;
		for (int i = 0; i < kTaps; i++)
			acc += h[i] * line[(at - i) & (kSize - 1)];
		return acc;
	}
};

struct Voice {
	static constexpr int kOversample = 2;
	float sampleRate = 48000.f, dt = 1.f / 48000.f;
	float fastRate = 96000.f, fastDt = 1.f / 96000.f;
	Vco a, b;
	// Octaves added to each oscillator by the host (PushRack's analog drift).
	// 0 here: as the replica.
	float drift[2] = {};
	Cem3320 filter;
	Cem3310 filterEnv, ampEnv;
	Noise noise, thermal;
	Decimator down;
	float oscB = 0.f;         // output of the summer of oscillator B, volts
	float hiss = 0.f, hissK = 0.f, hissGain = 0.f;
	float audioGate = 0.f;    // C130
	bool audioGateOn = false;
	bool cold = true;         // nothing has been played since the reset
	// Taps, read-only on the signal path, for the tests: the two oscillators as
	// the mixer knobs get them, the sum that enters the filter (volts at the
	// output of its first stage), the buffer of the filter, the two busses.
	float tapA = 0.f, tapB = 0.f, tapMix = 0.f, tapFilter = 0.f, tapDirect = 0.f, tapWheel = 0.f;
	float tapHzA = 0.f, tapHzB = 0.f, tapCutoff = 0.f;
	float bendWheel = 2.f, bend = 0.f;

	Voice() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		fastRate = sampleRate * kOversample;
		fastDt = 1.f / fastRate;
		hissK = 1.f - std::exp(-2.f * kPi * kNoisePole * fastDt);
		// White noise spread evenly over -1..1 has a variance of 1/3, all of it
		// below half the sample rate; one pole at f keeps the band (pi / 2) f.
		hissGain = 1.f / std::sqrt(kPi * kNoisePole / (3.f * fastRate));
	}

	void reset() {
		a.reset();
		b.reset();
		filter.reset();
		filterEnv.reset();
		ampEnv.reset();
		down.reset();
		oscB = hiss = audioGate = 0.f;
		audioGateOn = false;
		cold = true;
		tapA = tapB = tapMix = tapFilter = tapDirect = tapWheel = 0.f;
	}

	/** Hertz for a sum of control voltages, in octaves from middle C. */
	static float vcoHz(float oct) {
		return kFreqC4 * std::exp2(clampf(oct, kVcoFloorOct, kVcoTopOct));
	}

	float process(const VoiceParams& p, const VoiceInputs& in) {
		// --- Envelopes ----------------------------------------------------------
		// Is the amplifier shut as this sample begins?
		bool shut = vcaVolts((float) ampEnv.level * clampf(p.volume, 0.f, 1.f)) == 0.f;
		float fEnv = filterEnv.process(in.gate, in.trigger, p.filterA, p.filterD, p.filterS, p.filterR, dt);
		float aEnv = ampEnv.process(in.gate, in.trigger, p.ampA, p.ampD, p.ampS, p.ampR, dt);

		// --- Modulation busses: what does not move within a sample ----------------
		float wheel = clampf(in.wheel, 0.f, 1.f);
		float env = kBusGain * loaded(p.modEnv, kBusLoad) * fEnv;
		float lfo = kBusGain * loaded(p.modLfo, kBusLoad) * in.lfo;
		float fromB = kBusGain * loaded(p.modOscB, kBusLoad);
		float direct = (p.routeEnv == ROUTE_DIRECT ? env : 0.f) + (p.routeLfo == ROUTE_DIRECT ? lfo : 0.f);
		float wheeled = (p.routeEnv == ROUTE_WHEEL ? env : 0.f) + (p.routeLfo == ROUTE_WHEEL ? lfo : 0.f);
		float directB = p.routeOscB == ROUTE_DIRECT ? fromB : 0.f;
		float wheeledB = p.routeOscB == ROUTE_WHEEL ? fromB : 0.f;

		// --- Oscillators: their control voltages ------------------------------------
		if (in.bend != bendWheel) {
			bendWheel = in.bend;
			bend = bendOct(in.bend);
		}
		float common = clampf(p.masterTune, -1.f, 1.f) * kMasterTuneOct + bend;
		float octA = sane(in.pitch) + (p.octaveA - 1) + kFreqKnobOct * loaded(p.freqA, kFreqKnobLoad) + common;
		// KYBD off: R142 is grounded, the oscillator is where a keyboard voltage
		// of 0 V would put it, a semitone under the key C0.
		float octB = (p.kybdB ? sane(in.pitch) : -kKeyVoltsC2) + (p.octaveB - 1) + freqKnobB(p.freqB, p.loFreq) + common;
		octA += drift[0];
		octB += drift[1];
		float dutyA = pulseDuty(p.pwA), dutyB = pulseDuty(p.pwB);

		// --- Mixer ------------------------------------------------------------------
		float gainA = kMixA * loaded(p.mixA, kMixALoad), gainB = kMixB * loaded(p.mixB, kMixBLoad);
		// The NOISE/EXT knob is in front of the preamplifier, which loads it with
		// a megohm: it stays straight.
		float knobN = clampf(p.mixNoise, 0.f, 1.f);

		// --- Filter -----------------------------------------------------------------
		float cutoffOct = kCutoffKnobOct * loaded(p.cutoff, 1.f) + kCutoffOffsetOct
			+ kKbdOct * loaded(p.kbdAmount, kKbdLoad) * clampf(in.filterVolts, -12.f, 12.f)
			+ kEnvOct * loaded(p.envAmount, kEnvLoad) * fEnv;
		float loop = resLoop(p.resonance), limit = resLimit(p.resonance);
		float top = std::min(kPoleHzMax, 0.45f * fastRate);

		// --- Amplifier --------------------------------------------------------------
		float level = vcaVolts(aEnv * clampf(p.volume, 0.f, 1.f)) * kOutScale;

		// Where the mean of the waves leaves the capacitors of the filter.
		auto rest = [&]() {
			float meanA = (p.sawA ? kSawAGain * 0.5f * kSawVolts : 0.f)
				+ (p.pulseA ? kPulseAGain * (kPulseALow + (kPulseAHigh - kPulseALow) * clampf(dutyA, 0.f, 1.f)) : 0.f);
			float meanB = shapeSum(0.5f, 0.5f, clampf(dutyB, 0.f, 1.f), p.sawB, p.triB, p.pulseB);
			return gainA * meanA + gainB * meanB;
		};
		// A module that has just been created is a machine that has been switched
		// on for a while: C143 has had the time to take that mean, and the first
		// note has no thump.
		if (cold) {
			cold = false;
			filter.settle(rest());
		}

		// --- PHASE RESET (added) ----------------------------------------------------
		// Both timing capacitors discharged at the note. If the amplifier is shut
		// at that moment, nothing of what the filter holds can be heard: it is put
		// where the mean of the waves would leave it, so that nothing of the note
		// before colours the attack and one note is the next one, sample for
		// sample. If it is open (notes that touch, a long release), the filter is
		// left alone: emptying it would click.
		if (p.phaseReset && in.trigger && in.gate) {
			a.restart(dutyA);
			b.restart(dutyB);
			oscB = shapeSum(0.f, 0.f, b.pulse, p.sawB, p.triB, p.pulseB);
			if (shut) {
				filter.settle(rest());
				thermal = Noise();
			}
		}

		float audio = knobN * kExtGain * sane(in.audio);
		for (int n = 0; n < kOversample; n++) {
			// Oscillator B is a source of both busses: it is read as the sample
			// before left it.
			float bus = clampf(direct + directB * oscB, -kRail, kRail);
			float busW = wheel * clampf(wheeled + wheeledB * oscB, -kRail, kRail);

			float hzB = vcoHz(octB + pick(p.toFreqB, bus, busW));
			b.process(hzB * fastDt, dutyB - kPulseModPerVolt * pick(p.toPwB, bus, busW));
			float hzA = vcoHz(octA + pick(p.toFreqA, bus, busW));
			a.process(hzA * fastDt, dutyA - kPulseModPerVolt * pick(p.toPwA, bus, busW), p.sync && b.fell, b.fellAgo);

			float sourceA = (p.sawA ? kSawAGain * kSawVolts * a.saw : 0.f)
				+ (p.pulseA ? kPulseAGain * (kPulseALow + (kPulseAHigh - kPulseALow) * a.pulse) : 0.f);
			oscB = shapeSum(b.saw, b.tri, b.pulse, p.sawB, p.triB, p.pulseB);

			// Noise, or the outside, through the preamplifier.
			float pre;
			if (in.audioOn)
				pre = audio;
			else {
				hiss += (noise.next() - hiss) * hissK;
				pre = knobN * kNoiseVolts * hissGain * hiss;
			}
			pre = clampf(pre, -kRail, kRail);

			float mix = gainA * sourceA + gainB * oscB + kMixNoise * pre;
			float hz = kPoleHz0 * std::exp2(clampf(cutoffOct + kFilterModOct * pick(p.toFilter, bus, busW), -12.f, 4.f));
			hz = clampf(hz, 1.f, top);
			// What starts the self-oscillation when nothing is fed to the filter.
			float out = filter.process(mix + 1e-5f * thermal.next(), hz, loop, limit, fastRate);
			down.push(level * vcaShape(out / kVcaLinear));

			if (n == kOversample - 1) {
				tapA = sourceA;
				tapB = oscB;
				tapMix = mix;
				tapFilter = out;
				tapDirect = bus;
				tapWheel = busW;
				tapHzA = hzA;
				tapHzB = hzB;
				tapCutoff = hz;
				// The audio gate looks at the preamplifier.
				float rectified = std::fabs(pre);
				audioGate = rectified > audioGate ? rectified : audioGate * std::exp(-dt / kAudioGateTau);
				if (audioGate > kAudioGateOn)
					audioGateOn = true;
				else if (audioGate < kAudioGateOff)
					audioGateOn = false;
			}
		}
		return down.out();
	}
};

}  // namespace proone
