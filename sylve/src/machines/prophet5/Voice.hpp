// One Prophet-5 voice (revision 3): the two CEM3340 oscillators, the CA3280
// mixer and POLY-MOD amplifiers, the CEM3320 filter, the CA3280 final VCA and
// the two CEM3310 envelope generators, wired as on schematic SD431. Free of
// <rack.hpp> so it can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Tech] Sequential Circuits Prophet-5 Technical Manual TM1000D.2, second
//       edition, October 1981 (revisions 3.0, 3.1 and 3.2), in
//       ref/Prophet5_technical_manual_TM1000D2.pdf: theory of operation
//       (section 2), the schematics of section 3 (SD333 patch CV sample/holds,
//       SD334 common analog, SD430 voice board sample/holds, noise and audio
//       output, SD431 voice 1) and of section 10 (SD354, the common analog of
//       revision 3.2), the functional tests and trims of section 4.
//       "[Tech SD431] R4357" is a part read on that sheet.
//       https://archive.org/details/synthmanual-sequential-circuits-prophet-5-service-manual
//   [Manual] Prophet-5 Operation Manual CM1000D, 2/82,
//       ref/Prophet5_operation_manual_CM1000D.pdf,
//       https://archive.org/details/synthmanual-sequential-circuits-prophet-5-owners-manual
//   [CEM3340] Curtis data sheet, ref/CEM3340_CEM3345_datasheet.pdf
//   [CEM3320] Curtis data sheet, ref/CEM3320_datasheet_Curtis.pdf
//   [CEM3310] Curtis data sheet, ref/CEM3310_datasheet_Curtis.pdf
//   [CA3280] RCA data sheet File No. 1174, as reprinted in the appendix of the
//       Pro-One technical manual (PROONE/ref of this repository, pages 66-68;
//       the scan of the Prophet-5 manual has lost its own appendix)
//   [Druid-VCF] Electric Druid, "CEM3320 filter designs",
//       ref/electricdruid_cem3320_filter_designs.html
//   [Zavalishin] Vadim Zavalishin, "The Art of VA Filter Design" (trapezoidal
//       integrators, feedback loop solved without a one-sample delay)
// Whatever is not from one of them is marked "(est.)".
//
// The oscillator core (Vco, Stepped), the filter solver (Cem3320), the
// envelope generator (Cem3310), the decimator and the small helpers are copied
// from PROONE/src/dsp/Voice.hpp of this repository (the Pro-One uses the same
// three chips) and adapted: every component value around them was read again
// on the Prophet-5 sheets, and differs where the comments say so.
//
// Inside, voltages and currents are those of the machine: the sawtooth of a
// CEM3340 is 0 to 10 V, an envelope 0 to 5 V, a control voltage from the
// computer 0 to 10 V. At the edges they follow the Rack conventions.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace prophet5 {

static constexpr int kVoices = 5;
static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
// What the TUNE routine makes of the oscillators: the keys are named C0 to C5
// and with the FREQUENCY knob at 0 they play those notes. "A-440" is then the
// key A4 at 0, and the key A2 (the A above the third C, "middle A") with both
// knobs "set up two octaves (from 0)", the "normal keyboard range" [Tech 4-1,
// 4-4; Manual 1-2]. The documents never say it in one sentence; two things on
// the sheets agree with it. The CEM3340, with the 357k bias of its control
// input and no voltage from the computer, runs at 10 Hz: C0 (16.35 Hz) is
// 0.7 V above, in the middle of what the DAC has left for the tuning biases
// (10.67 V less 9 V), where a lower zero would ask for a negative bias the DAC
// cannot give. And in LO FREQ, with the knob at 0, oscillator B only leaves
// its lowest frequency for the keys above C3, which is what the test says
// ("controlled by highest keys (C3-C5)" [Tech 4-2]).
static constexpr float kFreqC0 = 16.35160f;
// The filters are trimmed with their own figures: CUTOFF at 2.000 V, the key
// A3 held, 440 Hz [Tech 4-20]: 8.18 Hz with no voltage at all.
static constexpr float kFilterTuneHz = 440.f, kFilterTuneVolts = 5.75f;
static constexpr float kFilterHz0 = kFilterTuneHz / 53.81737f;  // 440 / 2^5.75
// kT/q at 27 degrees, for the discrete transistors, the diodes and the OTAs.
static constexpr float kVt = 0.02585f;
// The Curtis chips are specified at 60 mV per decade, 18 mV per octave
// [CEM3320, CEM3310].
static constexpr float kCemVoltsPerDecade = 0.060f;
// What an op-amp or the output of an OTA on +/-15 V can give (est.).
static constexpr float kRail = 13.5f;
// "The diode drop, which is also the negative bias value (0.6V)" [Tech 2-4]:
// taken for the base-emitter drop of the 2N4250 converters as well.
static constexpr float kVbe = 0.6f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** A pot used as a divider (wiper at fraction t of its track) whose wiper
feeds a resistor: what reaches the load, as a fraction of what the top of the
pot would give. `ratio` is the pot over the load resistor. */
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
constant of 50 s is millions of samples. */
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
	uint32_t state = 0x50F5u;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

// --- Voltage to current converters [Tech 2-5, fig. 2-4 detail B, SD333] ------
// "All 3280 'CVs' are converted to control currents by a 2N4250 PNP
// transistor": its base is on 0 V and its emitter is fed from the sample/hold
// through a resistor. Nothing flows until the voltage is a diode drop above
// 0 V: the first 0.6 of a dial does nothing. The knee is that of a junction,
// rounded over two kT/q (est.). The collector current of one converter is
// shared by the five voices through five equal resistors.
/** Collector current for a voltage and its emitter resistor. Exactly zero at
0 V, so that a shut amplifier is silent and not merely quiet. */
inline float pnpAmps(float volts, float ohms) {
	const float knee = 2.f * kVt;
	const float zero = 1.3422e-5f;  // what the knee would still give at 0.02 V
	float x = (volts - kVbe) / knee;
	float soft = x > 20.f ? x : std::log1p(std::exp(x));
	return std::max(0.f, soft - zero) * knee / ohms;
}

// --- CA3280 [Tech 2-5, CA3280] ------------------------------------------------
// With its linearising diodes cut off (Id tied to -15 V: the two mixer
// amplifiers, POLY-MOD OSC B, the noise amplifiers) the output is the control
// current times the tanh of the input over two kT/q [CA3280 fig. 12b: it
// saturates within +/-50 mV]. The signals are brought to it by 150k or 200k
// onto 330 ohms: 22 mV for a sawtooth, where the tanh is already bent: 9 % of
// compression, a little second harmonic. That is the colour of the mixer.
static constexpr float kOtaVolts = 2.f * kVt;
static constexpr float kOtaIn = 330.f;
/** tanh for the three amplifiers of a voice, which are computed twice per
sample: its Pade approximant of order 5 over 4, exact to a millionth up to 1
(where a full sawtooth and a full pulse together leave it) and to a
thousandth up to its limit. */
inline float otaTanh(float x) {
	x = clampf(x, -3.5f, 3.5f);
	float x2 = x * x;
	return clampf(x * (945.f + x2 * (105.f + x2)) / (945.f + x2 * (420.f + 15.f * x2)), -1.f, 1.f);
}
// With the diodes (FINAL VCA, POLY-MOD ENV, FILT ENV AMT) the output is the
// control current times the signal current over the diode current, straight
// until the signal current reaches the diode current and flat beyond
// [CA3280 fig. 12a, "peak input current with linearizing diode: +/-Id"].
/** That transfer, its corners rounded a little (est.). */
inline float otaDiodes(float x) {
	float a = std::fabs(x);
	if (a <= 0.9f)
		return x;
	float y = a >= 1.1f ? 1.f : 1.f - 2.5f * (1.1f - a) * (1.1f - a);
	return x < 0.f ? -y : y;
}
/** Current of the linearising diodes for the resistor that feeds them from
+15 V. */
inline float diodeAmps(float ohms) {
	return (15.f - 0.7f) / ohms;
}

// --- Oscillators [Tech 2-4, SD431, CEM3340] ----------------------------------
// U454 (A) and U441 (B). Each sums at pin 15 its own sample/hold (R4321,
// R4206) and the common analog voltage A SUM or B SUM (R4322, R4205), all
// 100k "matched to .01%": one volt per octave. Oscillator A also takes the
// POLY-MOD bus through R4357 301k: 0.33 octave per volt.
static constexpr float kPmodFreqOct = 100.f / 301.f;
// Timing capacitor 1000 pF (C4119, C481), reference current 15 V over 2.21M
// (R4326, R4209): 3 I / (2 Vcc C) = 679 Hz at the reference [CEM3340]. With no
// control current at all the exponential generator is 22 Rs / Rt time
// constants below it (Rs R4325 1.82k, Rt R4293 5.62k), 0.55 Hz, and "a
// negative input current will produce the same output as a zero input
// current" [CEM3340, page 3]: that is where oscillator B stops going down in
// LO FREQ ("a range of approximately 0.4 Hz ... to 30 Hz" [Manual 2-4]). (The
// scale is one octave for 10 uA with Rz, R4292 26.7k and the SCALE trimmer,
// at 29.2k: the middle of the trimmer.)
static constexpr float kVcoFloorHz = 3.f * (15.f / 2.21e6f) / (2.f * 15.f * 1e-9f) * 8.05e-4f;  // exp(-22 * 1.82 / 5.62)
static constexpr float kVcoTopHz = 25000.f;  // beyond, nothing to hear

// Waveforms [CEM3340]: sawtooth 0 to 10 V, triangle 0 to 5 V; the pulse is an
// open emitter pulled to 0 V by 10k (R4295, R4187): Vcc - 0.3 V - 1.3k * I,
// 13 V when high.
static constexpr float kSawVolts = 10.f, kTriVolts = 5.f, kPulseVolts = 13.f;
// Each shape goes through its 4016 and a resistor onto the 330 ohms of an OTA
// input: 150k for the sawtooth and the triangle, 200k for the pulse (R4364,
// R4366; R4241, R4285, R4250; to POLY-MOD R4243, R4280, R4251).
static constexpr float kSawIn = kSawVolts * kOtaIn / 150330.f;      // 21.95 mV
static constexpr float kPulseIn = kPulseVolts * kOtaIn / 200330.f;  // 21.41 mV
static constexpr float kTriInPerVolt = kOtaIn / 150330.f;
// The triangle of oscillator B is first centred by U451: twice the triangle
// less TRI REF, 4.99k under 10k from +15 V, which the five shifters pull down
// to 4.63 V on average ("4.57V" is written on the sheet for the switch off)
// [Tech 2-4, SD430, SD431]: -4.63 to +5.37 V.
static constexpr float kTriRef = 4.63f;
/** Output of the DC level-shifter for a triangle 0..1. */
inline float triShifted(float tri) {
	return 2.f * kTriVolts * tri - kTriRef;
}

// PULSE WIDTH [Tech SD334, SD431, CEM3340]. The computer gives 0 to 10 V; two
// inverting stages bring it to pin 5 times 52.3k / 100k (R347, R348 then
// R4162, R4163 for A; R373, R349 then R350, R351 for B): 0 to 5.23 V, where
// the chip wants 0 V for 0 % and 5 V for 100 %. The square is at 4.8 on the
// dial ("approximately 5" [Manual 2-3]) and the pulse degenerates to dc at
// both ends.
static constexpr float kPwGain = 52.3f / 100.f;
// POLY-MOD reaches the pulse width of A through R4172 30.1k into the second,
// inverting stage: -1.74 V per volt of the bus, 35 % narrower per volt.
static constexpr float kPmodPwVolts = -52.3f / 30.1f;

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
ramp is below the pulse width voltage.

Hard sync: Q401, R4296, R4297 and C4107 are the "conventional hard sync" of
[CEM3340 fig. 5]: the falling edge of the sawtooth of oscillator B, through
200 pF, turns on a PNP that pulls the triangle of oscillator A down, and "this
method will produce the same waveforms generated by the conventionally
synchronized sawtooth oscillators": the ramp starts again from the bottom.
"This occurs independently of whatever OSC B waveforms are switched on"
[Tech 2-4]. */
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

// --- Mixer [Tech 2-5, SD431, SD430, SD333] -------------------------------------
// Two halves of U464, one per oscillator. The sawtooth (and the triangle of B)
// goes to the + input and the pulse to the - input: with both shapes on, the
// pulse is taken away from the sawtooth. Their outputs are currents, into
// pin 1 of the CEM3320. MIX OSC A and MIX OSC B: 0 to 10 V into 33k (R328,
// R322), 285 uA at 10, a fifth of it for each voice through 3.3k (R4368,
// R4369): 57 uA.
static constexpr float kMixOhms = 33e3f;
// Pin 1 is the summing node of the first filter stage, which has R4410 100k
// from its output back to it, 90.9k with the megohm the chip puts across it
// [CEM3320]: a current comes out of it as volts over 90.9k. One sawtooth at
// 10 is 2.1 V peak to peak there, where the Pro-One puts 3.8 V: the Prophet
// drives its filter less.
static constexpr float kStageR = 100.f * 1000.f / 1100.f;  // kilohms
// NOISE: one source for the five voices (see Synth.hpp), brought to each
// pin 1 by 100k (R4367 and its four sisters).
static constexpr float kNoiseOhms = 100e3f;

// --- Filter [Tech 2-6, SD431, CEM3320, Druid-VCF] ------------------------------
// U469, wired as in the Pro-One: four stages, each a current-controlled cell
// that charges 150 pF (C4151, C4150, C4169, C4170), with 100k from its output
// to its input (R4410, R4411, R4456, R4455; 90.9k with the megohm of the chip)
// and 91k from the stage before (R4413, R4409, R4453): unity gain, 24 dB per
// octave. The cell cannot give more than 3 times its input current: its pole
// stops at 35 kHz.
static constexpr float kPoleHz0 = 0.9f / (2.f * kPi * kStageR * 1e3f * 150e-12f);
static constexpr float kPoleHzMax = kPoleHz0 * 3.f / 0.9f;
static constexpr float kStageGain = kStageR / 91.f;
// Pin 12 is driven by FILT FREQ SMR, U433: an inverting summer whose feedback
// (R4133 FIL SCALE 50k and R4145 162k, 187k when trimmed) and divider (R4458
// 187k onto R4459 1.82k) make 18 mV, one octave, of a volt through 100k
// (R4144 from FILT S/H, R4143 from FILT SUM CV). "Its scale matches the VCO
// scale of 1V/OCT, so is also adjusted in semitones by 83-mV DAC steps"
// [Tech 2-6]. POLY-MOD comes in through R4181 54.9k: 1.82 octave per volt.
static constexpr float kPmodFilterOct = 100.f / 54.9f;
// C464 1000 pF across that feedback: everything that moves the cutoff goes
// through a lowpass at 851 Hz. Oscillator B modulating the filter at audio
// rate is duller than the same oscillator modulating oscillator A.
static constexpr float kFilterCvHz = 1.f / (2.f * kPi * 187e3f * 1e-9f);
// The cell is "current-in, current-out": Iout = (Iref - Iin) A, Iref 63 uA,
// its input a diode to ground [CEM3320]. It is straight as long as that diode
// conducts: 5.7 V across the 90.9k. And an output swings 12 V peak to peak
// around its rest [CEM3320]: 6 V each way (est.: taken as symmetrical).
static constexpr float kStageDrive = 63e-6f * kStageR * 1e3f;
static constexpr float kStageSwing = 6.f;
// Resonance: the output of the fourth stage goes through C4164 2.2 uF and
// R4460 68k (1.06 Hz) to the buffer U474, 1 + R4500 240k / R4499 100k = 3.4,
// then R4416 51k onto R4415 3k (to ground through C4145 10 uF) and the 3.6k of
// pin 8: 1 / 32.2. The cell behind pin 8 is a transconductance amplifier, its
// output tied to the input of the first stage; [CEM3320 fig. 6] gives its
// transconductance, 1 mS at 100 uA and bending over: 2.25 mS * I / (I + 125
// uA) follows that curve. FILT RESONANCE CV is 0 to 10 V into R4414 200k: 0
// to 50 uA.
static constexpr float kBufferGain = 3.4f;
static constexpr float kCouplingHz = 1.064f;
inline float resAmps(float volts) {
	return std::max(0.f, volts) / 200e3f;
}
inline float resSiemens(float amps) {
	return 2.25e-3f * amps / (amps + 125e-6f);
}
// With those figures the loop gain reaches 4, where four equal poles
// oscillate, at 5.7 on the dial. The test wants "all filters oscillate
// between 7 and 9-1/2 on dial" [Tech 4-5] and the owner's manual "beyond 7"
// [Manual 2-6]. The Pro-One of this repository, same chip and same network,
// had to take 22 % off the loop to meet its own test; the same 22 % here puts
// the start at 7.8, inside both statements (est.).
static constexpr float kResStart = 0.778f;
/** Small-signal gain of the resonance loop for the voltage of FILT RESONANCE
CV. `start`: where on the dial (0..1) this filter starts to oscillate. */
inline float resLoop(float volts, float start = kResStart) {
	return 4.f * resSiemens(resAmps(volts)) / resSiemens(resAmps(10.f * start));
}
// A transconductance amplifier gives no more than its control current, which
// is what holds the oscillation: that current into the 90.9k of the first
// stage, as a tanh (est.: the large-signal curve is not in the data sheet).
inline float resLimit(float volts) {
	return resAmps(volts) * kStageR * 1e3f;
}

/** The CEM3320 as the Prophet-5 wires it: four equal lowpass stages in a row
and the resonance cell from the buffered output back to the first stage.

Works in volts at the stage outputs, counted from their rest and with the
inversion of each stage taken out. The stages are trapezoidal integrators and
the loop is solved without delay [Zavalishin], the tanh of the resonance cell
included (Newton); the limits of the cells are then applied stage by stage.
(From PROONE/src/dsp/Voice.hpp.) */
struct Cem3320 {
	float s[4] = {};
	float coupling = 0.f;     // C4164: what the buffer does not see
	float buffer = 0.f;       // output of U474, volts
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

// --- FILT ENV AMT and POLY-MOD [Tech 2-4 to 2-7, SD431, SD333, CA3280] --------
// FILT ENV AMT, half of U422 with its diodes (R451 121k): the filter envelope
// through R452 47.5k, R450 47.5k on the other input. Its control current is
// the fifth of (CV - 0.6 V) / 5.1k (R321): 0.37 mA at 10. The output current
// goes straight into the summing node of FILT FREQ SMR, where 10 uA are an
// octave: 16.4 octaves for the whole envelope at 10, 1.75 octave per mark of
// the dial.
static constexpr float kEnvAmtOhms = 5.1e3f;
static constexpr float kEnvAmtLinear = (15.f - 0.7f) / 121e3f * 95e3f;  // volts of envelope for Is = Id
static constexpr float kFilterOctPerAmp = 1.f / 10e-6f;
// POLY-MOD: two amplifiers whose output currents meet on R4108 30k, in front
// of the follower U431 (PMOD BUFFER).
//   FILT ENV  the other half of U422 with its diodes (R446 120k), the
//             envelope through R445 22k, R447 22k on the other input; control
//             current the fifth of (CV - 0.6 V) / 3k (R326), 0.63 mA at 10.
//             The whole envelope at 10 would be 17.9 V: the bus stops at the
//             rail before.
//   OSC B     half of U428, diodes cut off; the three shapes of oscillator B,
//             after their switches, all on the + input (330 ohms R4105);
//             control current the fifth of (CV - 0.6 V) / 5.6k (R320), 0.34 mA
//             at 10. At 10 the sawtooth is 0 to 4 V, the triangle +/-2.1 V:
//             the triangle sweeps oscillator A over +/-0.7 octave and the
//             filter over +/-3.8 octaves.
static constexpr float kPmodEnvOhms = 3e3f, kPmodOscBOhms = 5.6e3f;
static constexpr float kPmodEnvLinear = (15.f - 0.7f) / 120e3f * 44e3f;
static constexpr float kPmodBusOhms = 30e3f;

// --- Final VCA [Tech 2-5, SD431, CA3280] ---------------------------------------
// Half of U477 with its diodes: R4546 68k from +15 V gives them 0.21 mA, and
// the buffer of the filter comes through R4548 20k, R4547 20k on the other
// input: straight up to 8.4 V, flat beyond. One sawtooth at 10 on the mixer is
// 3.5 V there: the Prophet keeps a voice clean where the Pro-One, with the
// same amplifier, clips two oscillators.
static constexpr float kVcaLinear = (15.f - 0.7f) / 68e3f * 40e3f;
// Its control current comes from Q410, base on 0 V, emitter on the amplifier
// envelope through R4496 3.3k: nothing until the envelope is 0.6 V, then a
// straight line to 1.33 mA at its 5 V. Nothing compensates that drop here: a
// slow attack is silent for its first tenth, and a release is cut 18 dB under
// the sustain level.
static constexpr float kVcaOhms = 3.3e3f;
// The output is a current, into the trimmer of the voice (R4529 25k, VOICE
// VOLUME, left at its maximum: "turn down louder voices to volume of the
// softest voice" [Tech 4-22]) and the voice summer (see Synth.hpp).

// --- Envelope generators [Tech 2-7, SD431, SD430, CEM3310] ---------------------
// U412 (amplifier) and U417 (filter), each with Rx 24.3k (R418, R439) and Cx
// 39 nF (C424, C441): 0.95 ms, multiplied by exp(-Vc / Vt) for the voltage of
// each time input, 60 mV per decade [CEM3310].
static constexpr float kEnvTau = 24.3e3f * 39e-9f;
static constexpr float kEnvAsymptote = 6.5f, kEnvPeak = 5.f;
// "The computer inverts its normal 0 to +10V output so +10V corresponds to
// minimum, and 0 corresponds to maximum time" and a network brings it to the
// pin: 24.3k from the CV (R415), 13k from -5 V (R407), 806 ohms to ground
// (R402), the same for the six times [Tech 2-7, SD430]: +20 mV at 10 V, -283
// mV at 0 V. The time constant goes from 0.44 ms to 49 s:
//   attack   towards 6.5 V, ended at 5 V: 1.47 time constant, 0.65 ms to 72 s;
//            0.69 s at 6 on the dial ("approx 1-sec attack" [Tech 4-5])
//   decay    0.47 s of time constant at 6 ("approx 1-sec decay")
//   release  49 s of time constant at 10 ("greater than 20-sec release"), and
//            at 6 one second down to where the amplifier shuts ("1-sec
//            release" [Tech 4-6])
// ("approximately 1 millisecond to 30 seconds ... setting 5, for example,
// gives a period of approximately 1/2 second" [Manual 2-6]: 0.15 s of time
// constant here.)
static constexpr float kEnvPinGain = (1.f / 24.3f) / (1.f / 24.3f + 1.f / 13.f + 1.f / 0.806f);
static constexpr float kEnvPinOffset = (-5.f / 13.f) / (1.f / 24.3f + 1.f / 13.f + 1.f / 0.806f);
/** Time constant of a stage for the (inverted) voltage the computer gives. */
inline float envTau(float volts) {
	float pin = kEnvPinGain * clampf(volts, 0.f, 10.67f) + kEnvPinOffset;
	return kEnvTau * std::pow(10.f, -pin / kCemVoltsPerDecade);
}
/** Time the attack takes, for a time constant. */
inline float attackSeconds(float tau) {
	return tau * std::log(kEnvAsymptote / (kEnvAsymptote - kEnvPeak));
}
// SUSTAIN: the 0 to 10 V of the computer halved by two 4.75k (R405, R406).
static constexpr float kSustainGain = 0.5f;

/** A CEM3310. It has a gate and a trigger: the attack needs both, and a
trigger during a gate starts it again from where the output is. A gate alone
only brings the output to the sustain level, "approaching it asymptotically
with a RC time constant of RxCx (exp(Vca / Vt) + 1)" [CEM3310]. Output in
volts, 0 to 5. (From PROONE/src/dsp/Voice.hpp.) */
struct Cem3310 {
	double level = 0.0;
	bool attacking = false;
	LagCoef ka, kd, kr, kf;

	void reset() {
		level = 0.0;
		attacking = false;
	}

	float process(bool gate, bool trigger, float tauA, float tauD, float sustainVolts, float tauR, float dt) {
		if (!gate)
			attacking = false;
		else if (trigger)
			attacking = true;
		if (!gate) {
			level -= level * kr.get(tauR, dt);
			if (level < 1e-7)
				level = 0.0;
		}
		else if (attacking) {
			level += (kEnvAsymptote - level) * ka.get(tauA, dt);
			if (level >= kEnvPeak) {
				level = kEnvPeak;
				attacking = false;
			}
		}
		else {
			double target = clampf(sustainVolts, 0.f, kEnvPeak);
			if (level > target)
				level += (target - level) * kd.get(tauD, dt);
			else
				level += (target - level) * kf.get(kEnvTau * (1.f + kEnvTau / tauA), dt);
		}
		return (float) level;
	}
};

// --- The voice -----------------------------------------------------------------

/** What the patch asks of the five voices alike: the latched switches, and
the patch CVs already turned into what the circuits make of them. Written by
the computer at each of its loops (Cpu.hpp). */
struct Patch {
	bool sawA = true, pulseA = false, sync = false;
	bool sawB = false, triB = false, pulseB = false;
	bool pmodFreqA = false, pmodPwA = false, pmodFilter = false;
	// Control currents of the amplifiers, amperes for one voice.
	float mixA = 0.f, mixB = 0.f;
	float envAmt = 0.f, pmodEnv = 0.f, pmodOscB = 0.f;
	float resVolts = 0.f;     // FILT RESONANCE CV
	// Envelopes: time constants and sustain level (volts).
	float filterA = kEnvTau, filterD = kEnvTau, filterS = 5.f, filterR = kEnvTau;
	float ampA = kEnvTau, ampD = kEnvTau, ampS = 5.f, ampR = kEnvTau;
	// Added for Rack: both oscillators start again at each note.
	bool phaseReset = false;
};

/** What one voice gets for itself: its three sample/holds and its gate. */
struct VoiceCv {
	float oscA = 0.f, oscB = 0.f;  // OSC S/H: keyboard, FREQUENCY, FINE and tuning, volts
	float filter = 0.f;            // FILT S/H: keyboard, volts
	bool gate = false;
};

/** The common analog voltages, the same for the five voices (Synth.hpp). */
struct Sums {
	float a = 0.f, b = 0.f;        // A SUM, B SUM: volts, one per octave
	float filter = 0.f;            // FILT SUM CV: 0 V is 440 Hz
	float pwA = 2.5f, pwB = 2.5f;  // volts on the way to pin 5 of the oscillators
};

/** How one voice differs from the four others. "There will always be slight
variations between the voices. If not excessive these differences help to
'warm' the Prophet's sound" [Tech 4-0]. The documents give tolerances, not
the differences of one machine: every figure here is an estimate, kept small
and inside them. */
struct Character {
	// Resistors "matched to .01%" between a sample/hold and the common voltage
	// [Tech SD431]: what the common voltage is multiplied by.
	float sumA = 1.f, sumB = 1.f;
	// Under the range it was tuned over (a negative sum of control voltages:
	// LO FREQ) an oscillator is on its own: "fixed freq. Slight variation
	// between voices" [Tech 4-2]. A scale error there, per volt.
	float lowB = 0.f;
	// Filter: "there is no computer-correction of filter tuning as there is for
	// the oscillators, so the filters will never track as well" [Tech 4-20].
	float filterOct = 0.f;    // how far its trimmers left it, octaves
	float filterScale = 1.f;  // octaves per volt
	float resStart = kResStart;  // "within 1-1/2 marks of each other" [Tech 4-5]
	// Envelope capacitors are 5 % parts.
	float filterEnvTime = 1.f, ampEnvTime = 1.f;
	// "Pulse degenerates near same extreme knob settings for all voices": the
	// resistors of the two pulse width stages are not matched.
	float pwA = 1.f, pwB = 1.f;  // what the voltage at pin 5 is multiplied by
};

struct Voice {
	static constexpr int kOversample = 2;
	float sampleRate = 48000.f, dt = 1.f / 48000.f;
	float fastRate = 96000.f, fastDt = 1.f / 96000.f;
	Vco a, b;
	Cem3320 filter;
	Cem3310 filterEnv, ampEnv;
	Noise thermal;
	Character character;
	float pmod = 0.f;         // POLY-MOD bus, volts, as the sample before left it
	float cutoffCv = 0.f, cutoffK = 1.f;  // C464
	float cutoffWas = 1e9f, cutoffHz = 0.f;
	float vmPitch = 0.f, vmGain = 1.f;  // (parnote) octaves and loudness the sources per note give this voice
	float vmOct = 0.f;  // (lot1512 son, 10) octaves VEL / ENV of CANOPEE's MOD add to this voice's cutoff (0: as before)
	bool gateWas = false;
	bool cold = true;         // nothing has been played since the reset
	float resKnob = -1.f, resStartWas = -1.f, loop = 0.f, limit = 0.f;
	// Taps, read-only on the signal path, for the tests.
	float tapHzA = 0.f, tapHzB = 0.f, tapCutoff = 0.f, tapMix = 0.f, tapFilter = 0.f, tapPmod = 0.f;
	float tapDutyA = 0.f, tapDutyB = 0.f, tapEnvF = 0.f, tapEnvA = 0.f, tapVca = 0.f;
	bool tapTrigger = false;

	Voice() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		fastRate = sampleRate * kOversample;
		fastDt = 1.f / fastRate;
		cutoffK = 1.f - std::exp(-2.f * kPi * kFilterCvHz * fastDt);
	}

	void reset() {
		a.reset();
		b.reset();
		filter.reset();
		filterEnv.reset();
		ampEnv.reset();
		thermal = Noise();
		pmod = cutoffCv = 0.f;
		cutoffWas = 1e9f;
		gateWas = false;
		cold = true;
		tapMix = tapFilter = tapPmod = tapVca = 0.f;
	}

	/** Hertz of an oscillator for the sum of its control voltages. */
	static float vcoHz(float volts) {
		return clampf(kFreqC0 * std::exp2(clampf(volts, -8.f, 12.f)), kVcoFloorHz, kVcoTopHz);
	}

	/** Volts across the inputs of a mixer amplifier, and at the input of the
	POLY-MOD amplifier, for the shapes of oscillator B. */
	static float mixerVoltsB(const Patch& p, float saw, float tri, float pulse) {
		return (p.sawB ? kSawIn * saw : 0.f) + (p.triB ? kTriInPerVolt * triShifted(tri) : 0.f)
			- (p.pulseB ? kPulseIn * pulse : 0.f);
	}
	static float pmodVoltsB(const Patch& p, float saw, float tri, float pulse) {
		return (p.sawB ? kSawIn * saw : 0.f) + (p.triB ? kTriInPerVolt * triShifted(tri) : 0.f)
			+ (p.pulseB ? kPulseIn * pulse : 0.f);
	}
	static float mixerVoltsA(const Patch& p, float saw, float pulse) {
		return (p.sawA ? kSawIn * saw : 0.f) - (p.pulseA ? kPulseIn * pulse : 0.f);
	}

	/** One sample of the output rate. `noise`: the noise bus, volts, for each
	of the kOversample fast samples. Adds the output current of the final VCA,
	amperes, to `out` for each fast sample. */
	void process(const Patch& p, const VoiceCv& cv, const Sums& sums, const float* noise, float* out) {
		const Character& c = character;
		// --- Gate and trigger: C425 differentiates the gate [Tech SD431] --------
		bool trigger = cv.gate && !gateWas;
		gateWas = cv.gate;
		tapTrigger = trigger;

		// --- Envelopes ----------------------------------------------------------
		// Is the amplifier shut as this sample begins?
		bool shut = pnpAmps((float) ampEnv.level, kVcaOhms) == 0.f;
		// PHASE RESET (added): a note that starts in silence starts from nothing.
		// What is left of the envelopes of the note before, too low to be heard
		// through a shut amplifier, would make the two attacks differ by a hair.
		if (p.phaseReset && trigger && shut) {
			filterEnv.reset();
			ampEnv.reset();
		}
		float fEnv = filterEnv.process(cv.gate, trigger, p.filterA * c.filterEnvTime, p.filterD * c.filterEnvTime,
			p.filterS, p.filterR * c.filterEnvTime, dt);
		float aEnv = ampEnv.process(cv.gate, trigger, p.ampA * c.ampEnvTime, p.ampD * c.ampEnvTime,
			p.ampS, p.ampR * c.ampEnvTime, dt);
		float vca = pnpAmps(aEnv, kVcaOhms) * vmGain;

		// --- What does not move within a sample ---------------------------------
		float voltsA = cv.oscA + sums.a * c.sumA;
		float voltsB = cv.oscB + sums.b * c.sumB;
		if (vmPitch != 0.f) {  // (parnote)
			voltsA += vmPitch;
			voltsB += vmPitch;
		}
		if (voltsB < 0.f)
			voltsB *= 1.f + c.lowB;
		float pinA = sums.pwA * c.pwA, pinB = sums.pwB * c.pwB;
		float dutyB = pinB / 5.f;
		// POLY-MOD FILT ENV: its current into the 30k of the bus.
		float pmodEnv = kPmodBusOhms * p.pmodEnv * otaDiodes(fEnv / kPmodEnvLinear);
		float pmodGain = kPmodBusOhms * p.pmodOscB;
		// Filter: the two sample/holds and the envelope amount, in octaves from
		// 440 Hz.
		float filterOct = cv.filter + sums.filter + c.filterOct
			+ kFilterOctPerAmp * p.envAmt * otaDiodes(fEnv / kEnvAmtLinear);
		if (vmOct != 0.f)  // (lot1512 son, 10)
			filterOct += vmOct;
		if (p.resVolts != resKnob || c.resStart != resStartWas) {
			resKnob = p.resVolts;
			resStartWas = c.resStart;
			loop = resLoop(resKnob, c.resStart);
			limit = resLimit(resKnob);
		}
		float top = std::min(kPoleHzMax, 0.45f * fastRate);

		// Where the mean of the waves leaves the capacitors of the filter.
		auto rest = [&]() {
			float duty = clampf(pinA / 5.f, 0.f, 1.f), dutyb = clampf(dutyB, 0.f, 1.f);
			// Mean of the tanh over a cycle, by its value at the mean of each
			// part of the wave (the bend is slight).
			float meanA = duty * std::tanh(mixerVoltsA(p, 0.5f * duty, 1.f) / kOtaVolts)
				+ (1.f - duty) * std::tanh(mixerVoltsA(p, 0.5f + 0.5f * duty, 0.f) / kOtaVolts);
			float meanB = dutyb * std::tanh(mixerVoltsB(p, 0.5f * dutyb, 0.5f, 1.f) / kOtaVolts)
				+ (1.f - dutyb) * std::tanh(mixerVoltsB(p, 0.5f + 0.5f * dutyb, 0.5f, 0.f) / kOtaVolts);
			return kStageR * 1e3f * (p.mixA * meanA + p.mixB * meanB);
		};
		// A module that has just been created is a machine that has been switched
		// on for a while: C4164 has had the time to take that mean, and the first
		// note has no thump.
		if (cold) {
			cold = false;
			filter.settle(rest());
			cutoffCv = filterOct;
		}

		// --- PHASE RESET (added) --------------------------------------------------
		// Both timing capacitors discharged at the note. If the amplifier is shut
		// at that moment, nothing of what the filter holds can be heard: it is put
		// where the mean of the waves would leave it, so that nothing of the note
		// before colours the attack and one note is the next one, sample for
		// sample. If it is open (a note played over its own release), the filter
		// is left alone: emptying it would click.
		if (p.phaseReset && trigger) {
			a.restart(pinA / 5.f);
			b.restart(dutyB);
			pmod = clampf(pmodEnv + pmodGain * otaTanh(pmodVoltsB(p, 0.f, 0.f, b.pulse) / kOtaVolts), -kRail, kRail);
			if (shut) {
				filter.settle(rest());
				thermal = Noise();
				cutoffCv = filterOct + (p.pmodFilter ? kPmodFilterOct * pmod : 0.f);
			}
		}

		// Oscillator B does not move within a sample; A only does under POLY-MOD.
		const float hzB = vcoHz(voltsB), restA = vcoHz(voltsA);
		float hzA = restA, hz = 0.f, mix = 0.f, buffer = 0.f, dutyA = 0.f;
		for (int n = 0; n < kOversample; n++) {
			// Oscillator B is a source of the bus: it is read as the sample before
			// left it.
			b.process(hzB * fastDt, dutyB);
			hzA = p.pmodFreqA ? vcoHz(voltsA + kPmodFreqOct * pmod) : restA;
			dutyA = (pinA + (p.pmodPwA ? kPmodPwVolts * pmod : 0.f)) / 5.f;
			a.process(hzA * fastDt, dutyA, p.sync && b.fell, b.fellAgo);

			pmod = clampf(pmodEnv + pmodGain * otaTanh(pmodVoltsB(p, b.saw, b.tri, b.pulse) / kOtaVolts), -kRail, kRail);

			// Mixer: three currents into pin 1 of the filter.
			float amps = p.mixA * otaTanh(mixerVoltsA(p, a.saw, a.pulse) / kOtaVolts)
				+ p.mixB * otaTanh(mixerVoltsB(p, b.saw, b.tri, b.pulse) / kOtaVolts)
				+ noise[n] / kNoiseOhms;
			mix = kStageR * 1e3f * amps;

			cutoffCv += (filterOct + (p.pmodFilter ? kPmodFilterOct * pmod : 0.f) - cutoffCv) * cutoffK;
			if (cutoffCv != cutoffWas) {
				cutoffWas = cutoffCv;
				cutoffHz = kFilterTuneHz * std::exp2(clampf(c.filterScale * cutoffCv, -9.f, 8.f));
			}
			hz = clampf(cutoffHz, 1.f, top);
			// What starts the self-oscillation when nothing is fed to the filter.
			buffer = filter.process(mix + 1e-5f * thermal.next(), hz, loop, limit, fastRate);
			out[n] += vca * otaDiodes(buffer / kVcaLinear);
		}
		tapHzA = hzA;
		tapHzB = hzB;
		tapCutoff = hz;
		tapMix = mix;
		tapFilter = buffer;
		tapPmod = pmod;
		tapDutyA = dutyA;
		tapDutyB = dutyB;
		tapEnvF = fEnv;
		tapEnvA = aEnv;
		tapVca = vca;
	}
};

/** Two to one: a lowpass (windowed sinc, Kaiser, 80 dB) flat up to 0.83 of
half the output rate and shut above that half (20 and 24 kHz at 48 kHz), and
one sample kept out of two. It delays the output by 60 samples of the fast
rate, 0.6 ms. (From PROONE/src/dsp/Voice.hpp.) */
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

}  // namespace prophet5
