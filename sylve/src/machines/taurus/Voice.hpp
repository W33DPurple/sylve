// The Taurus voice: the two sawtooth oscillators, the mixer, the transistor
// ladder filter with its regeneration, the two contour generators and the
// loudness modulator, with the four resistor networks the preset lines switch
// in. Free of <rack.hpp> so it can be rendered and tested with the host
// compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Manual] Moog Music, "Taurus Pedal Synthesizer, Owners and Service
//       Manual", no. 993-040749-001, 1978 (ref/Taurus_205A_owners_service_manual.pdf,
//       text in ref/Taurus_205A_owners_service_manual_ocr.txt), pages 1 to 10:
//       what every control does, the specifications (p. 4), how the variable
//       preset is set up (p. 9),
//       https://archive.org/details/moog_Moog_Taurus_Model_205A_Owners_Service_Manual
//   [Service] the technical section of the same manual, by paragraph: 1.3 and
//       1.4 keyboard, 1.5 and 1.6 contour generators, 1.7 oscillators, 1.8
//       filter, 1.9 loudness modulator, 1.10 control circuitry, 4.2 to 4.7
//       tuning and adjustments
//   [Parts] its replacement parts list, p. 39: the law of the sliders
//   [Fig. 7-4] its overall schematic diagram, model 205A, drawing
//       993-042109-001 (ref/Taurus_205A_schematic_1of2_11x17.pdf and
//       ref/Taurus_205A_schematic_2of2.pdf), from which the component values
//       below were read ("[Fig. 7-4] R513" and so on). Rails: V+ = +15 V,
//       V- = -15 V, VCC = +5 V (the logic only),
//       https://archive.org/details/moog_Moog_Taurus_Model_205A_Schematic_1_of_2_11_x_17
//       A later printing of the same diagram (ref/synthfool_Moog_Taurus_Schematic.pdf,
//       with the notes of [Addendum]) has R602 49.9k, R702 and R705 24.9k,
//       R708 4.99k and R712 20k where this one has 47k, 25k, 27k, 4.7k and
//       22k: all of them in series with a trimmer, which takes up the
//       difference. Everything else used here is the same on both.
//   [Addendum] Norlin factory service bulletin 1178, 10/79, addendum to that
//       manual (ref/synthfool_Taurus1_addendum.pdf): corrected tuning
//       procedures, schematic updates,
//       http://www.synthfool.com/docs/Moog/taurus1/
//   [Leskovar] J. Leskovar, "Taurus I note divider chain"
//       (ref/synthfool_T1_Note_Divider_Chain.pdf): the thirteen resistors of
//       the keyboard string and the voltage of every tap
//   [CD4016] Texas Instruments, CD4016B data sheet
//       (ref/CD4016B_datasheet_TI.pdf): on-state resistance of the gates the
//       preset lines close
//   [Huovilainen] A. Huovilainen, "Non-linear digital implementation of the
//       Moog ladder filter", DAFx-04: the ladder as four stages
//       dV/dt = I/(2C) (tanh(Vin/2Vt) - tanh(V/2Vt)), cutoff = I/(8 pi C Vt)
//   [Stilson] T. Stilson, J. Smith, "Analyzing the Moog VCF with
//       considerations for digital implementation", ICMC 1996: loop gain 4 at
//       the onset of oscillation, which is then at the cutoff frequency
// Whatever is not from one of them is marked "(est.)".
//
// Voltages are the volts of the circuit. The output of the loudness modulator
// is about +/-5 V at full loudness, which is also the level of Rack: nothing
// is rescaled on the way out.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace taurus {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kLn2 = 0.693147181f;
static constexpr float kFreqC4 = 261.6256f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What a jack may bring: anything. Not-a-number and infinities become 0. */
inline float sane(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** tanh, by its continued fraction cut at the seventh order: within 2e-4 up
to 4.5, where it is taken as 1 (as in MINIMOOG/src/dsp/Voice.hpp). */
inline float tanhFast(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2)))
		/ (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

// --- Supplies, junctions, switches ------------------------------------------
static constexpr float kSupply = 15.f;  // V+ [Service 1.11]
// One silicon junction, wherever the manual counts "diode drops" (the 1N4148
// of the contours, each half of a D16P1 Darlington, the 2N3906): "V+ minus
// five diode drops or approximately 12.5 V" [Service 1.5.2], "12 V TRIG" on
// the drawing. 0.6 V each, whatever the current (est.).
static constexpr float kDiode = 0.6f;
// A gate of a CD4016 that is on: "280 ohm typical on-state resistance for 15 V
// operation" [CD4016]. It only matters beside the 47 ohm and 1k parts.
static constexpr float kGateOhm = 280.f;
static constexpr float kVt = 0.02585f;  // kT/q at 300 K
static constexpr float kTwoVt = 2.f * kVt;

// --- Potentiometers [Parts, Fig. 7-4] ----------------------------------------
// The parts list and the drawing give the law of each one: linear, audio
// ("AUD") or reverse audio ("RA"). The usual audio law has 15 % of the
// resistance at half travel; that figure and the smooth curve through it are
// (est.), the manual does not give the curve.
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

/** Fraction of the track of an audio pot between its low end and the wiper. */
inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
}
/** The same for a reverse audio pot: it rises fast, then slowly. That it is
counted from the low end of the slider is what the EMPHASIS slider needs to
oscillate at "8" (see the filter below). */
inline float taperRA(float x) {
	return 1.f - taperA(1.f - x);
}

/** A function of a knob, recomputed only when the knob moves. */
struct Cached {
	float x = -1e9f, y = 0.f;
	template <typename F>
	float get(float newX, F f) {
		if (newX != x) {
			x = newX;
			y = f(x);
		}
		return y;
	}
};

/** 1 - exp(-dt / tau), recomputed only when tau changes. */
struct LagCoef {
	float tau = -1.f, dt = -1.f, k = 1.f;
	float get(float newTau, float newDt) {
		if (newTau != tau || newDt != dt) {
			tau = newTau;
			dt = newDt;
			k = tau > 1e-7f ? 1.f - std::exp(-dt / tau) : 1.f;
		}
		return k;
	}
};

// --- Presets [Service 1.10.2, Fig. 7-4] ---------------------------------------
// Four lines, A to D, of which one is high: A is the VARIABLE preset (SW901,
// G5, G9), B is TAURUS (SW902), C is TUBA (SW903), D is BASS (SW904). Each
// closes one gate of five CD4016 (IC201 loudness contour, IC401 filter
// contour, IC701 oscillator B, IC801 mix, IC503 regeneration) and feeds one
// resistor of the cutoff summer: a preset is those six resistor networks.
// On line A the networks are the sliders of the VARIABLES box.
enum Preset { VARIABLE, TAURUS, TUBA, BASS, PRESETS };

// A line that is on is pulled to V+ by 4.7k (R902 to R905) and loaded by
// 100k + 100k to V- (R906 to R913); line A also feeds the 100k of the CUT-OFF
// slider and takes its pull-up from point H, 14.9 V: 13.6 V on A, 14.3 V on
// the others. (The legend of the drawing says "ON = 14.85 V"; the resistors
// are followed.)
static constexpr float kLineAVolts = (14.9f / 4.7f - 15.f / 200.f) / (1.f / 4.7f + 1.f / 100.f + 1.f / 200.f);
static constexpr float kLineVolts = (15.f / 4.7f - 15.f / 200.f) / (1.f / 4.7f + 1.f / 200.f);

// --- Keyboard [Service 1.3, 1.4, Fig. 7-4, Leskovar] --------------------------
// Thirteen pedals, low C to high C, "low note priority": a pedal breaks the
// buss above it and connects what is left to its tap.
static constexpr int kPedals = 13;
// Octave divider: twelve 1k resistors from V+ to ground (R101 to R112),
// tapped at 1.25 V, 2.5 V, 5 V and 10 V for the 16', 8', 4' and 2' ranges; a
// CD4016 (IC103) sends one of them, through the follower A101, to the top of
// the note divider chain.
static constexpr float kOctaveVolts[4] = {1.25f, 2.5f, 5.f, 10.f};
// Note divider chain: R118 to R129 (2346.05 down to 1242.78 ohm, each the
// twelfth root of two times the next, 20.9k together), then R130 20.45k and
// the SCALE trimmer R131, set so that the low C is half of the high C
// [Service 4.2]. The high C is at the top; pedal n (0 is the low C) taps
// 2^((n - 12) / 12) of it [Leskovar]. The voltage is proportional to the
// frequency, not to the pitch: 10 V is the highest note of oscillator A.
inline float pedalFraction(int n) {
	return std::exp2((n - 12) / 12.f);
}
static constexpr float kChainOhm = 2.f * 20900.f;
/** Resistance of the chain seen from a tap at that fraction of its top. */
inline float chainOhm(float fraction) {
	float f = clampf(fraction, 0.5f, 1.f);
	return kChainOhm * f * (1.f - f);
}
// "Control voltage range is 600 mV to 12 V" [Service 1.4.1]: the pedals give
// 0.625 V to 10 V; a voltage patched from outside is kept under 12 V.
static constexpr float kKeyVoltsMax = 12.f;

// Sample and hold, glide [Service 1.4.2, Fig. 7-4]. The buss reaches the hold
// capacitor C112 (0.1 uF) through R137 5.6k, then either gate T1 (glide off)
// or the GLIDE slider R142 (5 M audio) and gate T2, then gate T4 and R152
// 47 ohm. T4 is closed by the trigger: the capacitor follows the pedals while
// one is down and holds when they are released, so the pitch stays during the
// decay, and a glide stops where it is. Since the voltage is the frequency,
// the glide is an exponential approach in hertz. "Glide rate: 0 to 0.5 second
// time constant" [Manual p.4]: 5 M * 0.1 uF.
static constexpr float kHoldCap = 0.1e-6f;
static constexpr float kHoldSeriesOhm = 5600.f + 47.f + 2.f * kGateOhm;
static constexpr float kGlidePotOhm = 5e6f;

// --- Fine tuning [Service 1.7.2, Fig. 7-4] ------------------------------------
// The oscillators compare their ramp with a reference made from V+ by the
// inverter A103B: R147 47.5k in, R149 15k and the TUNE pot R150 (2.5k, linear
// [Parts]) around it: -4.74 V to -5.53 V. The frequency goes as its inverse:
// +8.3 % to -7.1 % about the middle of the knob ("fine tune range +/-8 %"
// [Manual p.4], "+/-1-1/2 semitones" [Manual p.6]). The oscillators are tuned
// with the knob at 5 [Service 4.4]. Which way the knob raises the pitch is
// not documented: clockwise (est.).
static constexpr float kRefInOhm = 47500.f, kRefFeedbackOhm = 15000.f, kTunePotOhm = 2500.f;
/** The reference, in volts (the sawtooths run from 0 V down to minus this). */
inline float refVolts(float knob) {
	return kSupply * (kRefFeedbackOhm + kTunePotOhm * (1.f - clampf(knob, 0.f, 1.f))) / kRefInOhm;
}
static constexpr float kRefCentre = kSupply * (kRefFeedbackOhm + 0.5f * kTunePotOhm) / kRefInOhm;  // 5.13 V

// --- Oscillators [Service 1.7, 4.4, 4.5, Fig. 7-4] ------------------------------
// An integrator (A601, C601 0.068 uF polystyrene) fed by the keyboard voltage
// through R601 + R602, reset by the FET Q601 when the ramp reaches the
// reference (comparator and one-shot A602): f = V / (R C Vref), "sawtooth 0 to
// -5 V". Oscillator A "covers range of 33 Hz to 526 Hz": the low C on 16' is
// C1 and the high C on 2', 10 V, is C5, 523.25 Hz ("52.3 Hz/volt" on a Moog
// service sheet of 1985, ref/synthfool_T1_mod_for_1v_per_oct_out.jpg). The
// trimmer R601 (10k, beside R602 47k) sets it [Service 4.4]: 54.8k in all.
// (4.4 asks for "523 Hz" on the high C with the OCTAVE slider on "Medium" and
// the OCTAVE light on, which is 4'; 4.5 then finds the A pedal at 220 Hz with
// the same settings, an octave lower. The range of 1.7.2, the 10 V of the
// drawing and 4.5 agree with each other and are followed.)
static constexpr float kOscCap = 0.068e-6f;
static constexpr float kTopHz = 2.f * kFreqC4;  // high C on 2'
static constexpr float kOscAOhm = kOctaveVolts[3] / (kTopHz * kOscCap * kRefCentre);
/** Frequency of oscillator A for a keyboard voltage and a reference. */
inline float oscAHz(float keyVolts, float ref) {
	return keyVolts / (kOscAOhm * kOscCap * ref);
}
// The reset takes 20 us, during which the ramp waits at the top; R604 330 ohm
// and the FET make up for it, so the frequency stays proportional to the
// voltage [Service 1.7.2]. That flat is 1 % of the period at 523 Hz and is
// not drawn here: the ramp falls and jumps back.

// Oscillator B is the same circuit (A701, C701, Q701) with about half the
// input resistance: the BEAT pot R710 (1k), the trimmer R711 (10k) and R712
// 22k, behind the gate of IC701 that the preset closes:
//   A  the wiper of OSC B FREQ, R707 (10k), between the keyboard voltage and
//      R708 4.7k + trimmer R709 (10k) to ground
//   B  R702 25k + trimmer R703 (10k)
//   C  trimmer R704 (10k)
//   D  R705 27k + trimmer R706 (10k)
// The trimmers are set, with BEAT at 2.5 [Service 4.5, Addendum]:
//   R711 for 484 Hz on the A pedal (220 Hz) with OSC B FREQ at 10: 2.2 times
//        oscillator A ("an octave + 1-1/2 semitones");
//   R709 for 198 Hz with OSC B FREQ at 0: 0.9 times ("lower by 1-1/2
//        semitones");
//   R703 (TAURUS) and R706 (BASS) for zero beat: unison;
//   R704 (TUBA) for zero beat "at +1 octave (oscillator B at twice the
//        frequency of oscillator A)".
static constexpr float kOscBPotOhm = 10000.f;
static constexpr float kBeatPotOhm = 1000.f;
static constexpr float kBeatCal = 0.25f;
static constexpr float kOscBTop = 484.f / 220.f, kOscBBottom = 198.f / 220.f;
// Gate, BEAT at 2.5, R711 and R712: 24.9k, so R711 is at 1.9k.
static constexpr float kOscBInOhm = kOscAOhm / kOscBTop;
// R708 + R709: 9.59k, so R709 is at 4.9k.
static constexpr float kOscBTailOhm = kOscBBottom * kOscBInOhm * kOscBPotOhm
	/ (kOscAOhm - kOscBBottom * (kOscBInOhm + kOscBPotOhm));
// What the trimmers of B, C and D leave in series: 29.9k (R703 at 4.9k), 2.5k
// (R704), 29.9k (R706 at 2.9k).
static constexpr float kOscBSeriesOhm[PRESETS] = {0.f, kOscAOhm - kOscBInOhm, 0.5f * kOscAOhm - kOscBInOhm,
	kOscAOhm - kOscBInOhm};
// BEAT: R710 in series, 1k of the 54.8k of a unison: +1.4 % to -0.5 % about
// the zero beat of the service procedure, twice that on TUBA ("beat rate
// +/-2 %" [Manual p.6]). The oscillators being linear, it is a ratio: the
// beats are twice as fast an octave higher. Which way the knob sharpens
// oscillator B is not documented: clockwise (est.). The law of OSC B FREQ is
// not in the parts list: linear (est.).

/** Frequency of oscillator B over that of oscillator A. */
inline float oscBRatio(int preset, float slider, float beat) {
	float in = kOscBInOhm + kBeatPotOhm * (kBeatCal - clampf(beat, 0.f, 1.f));
	if (preset != VARIABLE)
		return kOscAOhm / (kOscBSeriesOhm[preset] + in);
	float x = clampf(slider, 0.f, 1.f);
	float up = kOscBPotOhm * (1.f - x), down = kOscBPotOhm * x + kOscBTailOhm;
	return down / (up + down) * kOscAOhm / (in + up * down / (up + down));
}

// "Stability: +/-0.1 % short term" [Manual p.4]. Each oscillator wanders
// slowly within a tenth of that, so that a zero beat is never a frozen phase:
// 0.01 % RMS, over ten seconds or so (est.).
static constexpr float kDriftRms = 1e-4f;
static constexpr float kDriftTau = 8.f;

/** Two-sample polynomial correction of a step of +2 that happens when the
phase wraps (as in SH101/src/dsp/Voice.hpp). */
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

/** One oscillator: the fraction of the reference the integrator has reached,
0 just after the reset, 1 just before the next. The sawtooth is minus that
times the reference. The oscillators run all the time, at the frequency the
hold capacitor asks for, and nothing ever synchronises them [Service 1.7.2:
C602, C603 "prevent spikes ... which might cause synchronization between the
two oscillators"]. */
struct Oscillator {
	float phase = 0.f;

	/** `step` is the frequency over the sample rate. */
	float process(float step) {
		step = clampf(step, 0.f, 0.45f);
		phase += step;
		if (phase >= 1.f)
			phase -= 1.f;
		return phase - 0.5f * polyBlep(phase, step);
	}

	// (2026-12-24, lot 2412 moteurs) What the Minitaur's oscillators have and the
	// Taurus' have not (Voice::minitaur): a square, the hard sync.
	/** The square of the same ramp, 0 or 1, both edges corrected. */
	float square(float step) {
		step = clampf(step, 0.f, 0.45f);
		phase += step;
		if (phase >= 1.f)
			phase -= 1.f;
		return squareNow(step);
	}
	float squareNow(float step) const {
		const float half = phase >= 0.5f ? phase - 0.5f : phase + 0.5f;
		return (phase < 0.5f ? 0.f : 1.f) + 0.5f * polyBlep(half, step) - 0.5f * polyBlep(phase, step);
	}
};

// --- Mixer [Service 1.7.2, Fig. 7-4] -------------------------------------------
// Each preset has its divider between the two oscillators, and its gate in
// IC801:
//   A  the B-MIX-A slider R801 (10k), oscillator A at its upper end
//   B  R802 4.7k from A, R803 5.1k from B: 52 % of A, 48 % of B
//   C  R804 100 from A, R805 9.1k from B: 99 % of A, 1 % of B
//   D  R806 4.7k from A, R807 5.1k from B
// The law of R801 is not in the parts list: linear (est.).
static constexpr float kMixPotOhm = 10000.f;
static constexpr float kMixAOhm[PRESETS] = {0.f, 4700.f, 100.f, 4700.f};
static constexpr float kMixBOhm[PRESETS] = {0.f, 5100.f, 9100.f, 5100.f};

struct Mix {
	float a = 0.f, b = 0.f;  // what the divider keeps of each oscillator
	float ohm = 0.f;         // its resistance, seen from the filter
};

inline Mix mixOf(int preset, float slider) {
	float ra, rb;
	if (preset == VARIABLE) {
		float x = clampf(slider, 0.f, 1.f);
		ra = kMixPotOhm * (1.f - x);
		rb = kMixPotOhm * x;
	}
	else {
		ra = kMixAOhm[preset];
		rb = kMixBOhm[preset];
	}
	Mix m;
	m.a = rb / (ra + rb);
	m.b = ra / (ra + rb);
	m.ohm = ra * rb / (ra + rb);
	return m;
}

// The mix goes through R513 68k and C501 0.1 uF to the base of Q510, one side
// of the pair that drives the ladder, which R520 1k ties to the bias string
// (held by C502, 220 uF): 1/70 of it arrives, the 5.1 V of a sawtooth become
// 72 mV peak to peak, against the 52 mV (2 Vt) the pair takes before it
// bends. C501 against those 70k is a high-pass at 22 Hz: it takes the 2.5 V
// mean of the sawtooths away, and some of the fundamental of the lowest
// notes.
static constexpr float kFilterInOhm = 68000.f;    // R513
static constexpr float kFilterBiasOhm = 1000.f;   // R520
static constexpr float kFilterInCap = 0.1e-6f;    // C501
// The transistors of the input pair add their own hiss, a few microvolts
// (est.): without it nothing would start the oscillation of a filter that is
// fed nothing.
static constexpr float kInputHiss = 2e-6f;

// --- Filter [Service 1.8, 4.6, Addendum, Fig. 7-4, Huovilainen] ----------------
// "The patented transistor ladder type first used in the Minimoog": four
// stages of two transistors (Q502 to Q509) and a capacitor (C504 to C507,
// 0.1 uF), driven by the pair Q510/Q511 (CA3046) and fed by the exponential
// transistor Q512 through R522 1k. With V the voltage across a capacitor and
// u = V / 2Vt:
//   du1/dt = w (tanh(x - fb) - tanh(u1)),  du(n)/dt = w (tanh(u(n-1)) - tanh(u(n)))
// where x is the voltage at the base of Q510 over 2 Vt, fb the regeneration
// at the base of Q511 and w = I / (4 C Vt) the cutoff [Huovilainen].
//
// The voltage across the top capacitor goes to the two inputs of the CA3080
// A501, which runs on 30 uA (R525 470k from 14.3 V). Its output current is
// that bias times tanh(u4): "these two converter transistors provide a voltage
// which is essentially the log of the ladder current" and the amplifier takes
// the logarithm back out. It works into R526 470k beside the way to the
// loudness modulator, C301 0.22 uF then R304 33k + R306 2.2k: 32.7k above a
// few hertz ("namely, 33K"), with C508 500 pF across it, a pole at 9.7 kHz.
static constexpr float kOutBiasAmps = (kSupply - 0.7f) / 470e3f;         // A501: R525
static constexpr float kOutLoadOhm = 470e3f;                             // R526
static constexpr float kVcaInOhm = 33000.f + 2200.f;                     // R304 + R306
static constexpr float kVcaInCap = 0.22e-6f;                             // C301
static constexpr float kOutShare = kOutLoadOhm / (kOutLoadOhm + kVcaInOhm);  // 0.93
static constexpr float kOutOhm = kOutShare * kVcaInOhm;                  // the two in parallel
static constexpr float kOutPoleHz = 1.f / (2.f * kPi * 500e-12f * kOutOhm);  // C508
// Volts at the output of A501 when the ladder is fully one way: 1.0 V.
static constexpr float kOutVolts = kOutBiasAmps * kOutOhm;

// Regeneration: the follower Q513 feeds C509 10 uF, then the gate of IC503
// the preset closes with its resistor
//   A  the EMPHASIS slider R529 (50k reverse audio), down to nothing at 10
//   B  R530 51k     C  R531 10k     D  R532 51k
// then the trimmer R524 (1k, "REGEN") and R523 330 ohm to the bias string;
// the wiper of R524 is the base of Q511. With Rs the resistor of the preset:
//   k = (1.0 V / 2 Vt) * w * 1330 / (Rs + gate + 1330)
// where w is what the wiper keeps. R524 is set for "threshold of oscillation"
// with EMPHASIS at 8 [Service 4.6]; a ladder oscillates from k = 4 [Stilson].
// Only a reverse audio law counted from the bottom of the slider leaves the
// slider little enough at 8 (1.6k of the 50k) for the trimmer to do it: w is
// then 0.50, the middle of its travel; a linear slider would need w = 1.8.
// (This model starts to oscillate between 7.5 and 8 when nothing is played,
// a little under a loop gain of 4 because C508 and C301 turn the phase more
// than four bare poles do, and around 8 with the note of the procedure held:
// tests.)
static constexpr float kEmphasisPotOhm = 50000.f;
static constexpr float kEmphasisOhm[PRESETS] = {0.f, 51000.f, 10000.f, 51000.f};
static constexpr float kRegenTailOhm = 1000.f + 330.f;  // R524 + R523
static constexpr float kRegenCap = 10e-6f;              // C509
static constexpr float kRegenDial = 0.8f;
static constexpr float kRegenK = 4.f;

/** Resistance of the regeneration path of a preset. */
inline float emphasisOhm(int preset, float slider) {
	if (preset != VARIABLE)
		return kEmphasisOhm[preset];
	return kEmphasisPotOhm * (1.f - taperRA(clampf(slider, 0.f, 1.f)));
}
/** Gain of the regeneration loop for that resistance: 0.24 on TAURUS and
BASS, 1.1 on TUBA, 0.25 to 8 on the slider. */
inline float emphasisK(float ohm) {
	float atDial = kEmphasisPotOhm * (1.f - taperRA(kRegenDial)) + kGateOhm + kRegenTailOhm;
	return kRegenK * atDial / (ohm + kGateOhm + kRegenTailOhm);
}
// C509 cuts the regeneration under 5 to 12 Hz, and C301 lets the output of
// A501 rise under 20 Hz (its load goes from 32.7k to 470k): "this compensation
// technique provides for uniform regeneration level in the filter to well
// below 30 Hz" [Service 1.8.2]. Both are in the model.

// Cutoff [Service 1.8.2, Fig. 7-4]. Every control voltage reaches the base of
// the follower Q501 through its own resistor, with R512 1k to ground; Q501
// drives the base of Q512, whose current doubles every Vt ln 2 = 17.9 mV
// ("about 18 mV per octave"). Into the 962 ohm of the node:
//   CUT-OFF  the slider R501 (100k linear), fed by line A, into R502 82k:
//            8.9 octaves ("approximately 7 octaves")
//   B, C, D  R503 5.1M, R504 1.8M, R505 3.9M from the preset lines: 0.15,
//            0.43 and 0.20 octave
//   contour  the follower Q402 into R506 100k: 6.1 octaves for its 11.4 V
//            ("approximately 7 octaves")
//   FILTER   the foot slider R507 (100k linear) from V+ into R508 220k: 3.7
//            octaves ("3 octaves" [Manual p.4], "approximately 4" [Service])
//   keyboard R511 270k: 0.2 octave per volt, 1.9 octaves from the low C on
//            16' to the high C on 2' ("approximately 2-1/2 octaves"); the
//            cutoff follows the voltage, which is the frequency, not the pitch
//   trimmer  R509 (100k) from V- into R510 100k
// The manual rounds; the resistors are followed.
static constexpr float kNodeOhm = 1000.f;        // R512
static constexpr float kCutoffPotOhm = 100e3f, kCutoffOhm = 82e3f;        // R501, R502
static constexpr float kPresetCutoffOhm[PRESETS] = {0.f, 5.1e6f, 1.8e6f, 3.9e6f};
static constexpr float kContourOhm = 100e3f;     // R506
static constexpr float kFootFilterPotOhm = 100e3f, kFootFilterOhm = 220e3f;  // R507, R508
static constexpr float kKeyTrackOhm = 270e3f;    // R511
// R510 and the trimmer, about two thirds of the way to V-.
static constexpr float kTrimOhm = 100e3f + 22.75e3f;
static constexpr float kVoltsPerOctave = kVt * kLn2;

/** Octaves the CUT-OFF slider opens the filter by, the other controls staying
where they are: its current into the 962 ohm of the node. */
inline float cutoffSliderOctaves(float slider) {
	float x = clampf(slider, 0.f, 1.f);
	return kLineAVolts * x / (kCutoffOhm + kCutoffPotOhm * x * (1.f - x)) * 962.f / kVoltsPerOctave;
}

// The trimmer R509 is set so that the filter, oscillating, is at "40 Hz +/-
// 2 Hz" on the VARIABLE preset with CUT-OFF, the contour and the foot slider
// down, EMPHASIS at 10, the OCTAVE slider on LO and the high C held
// [Addendum, 4.6]. This is the cutoff with nothing at the summer, not even the
// keyboard, found by running that procedure on this model (tests): the high C
// on 16' (the OCTAVE light is taken as off) brings 0.25 octave, and the
// oscillation is a fifth under the cutoff: the stages are driven far into
// their bend with EMPHASIS at 10, and the loop turns through C509 and C301.
static constexpr float kCutoffZeroHz = 41.2f;
// Q512 runs out of collector voltage behind R522 at about 3.5 mA: 55 kHz. Here
// the filter is held under 20 kHz, and under what the solver can take. (The
// specification gives "high cutoff (foot slider up, programmable preset up):
// 5000 Hz +/- 20 %" [Service 1.8.1], seven octaves above the 40 Hz, where the
// resistors give twelve and a half: not reproduced.)
static constexpr float kCutoffMaxHz = 20000.f;
static constexpr float kCutoffMinHz = 2.f;

/** The four stages and the output amplifier, solved by the fourth-order
Runge-Kutta method as in MINIMOOG/src/dsp/Voice.hpp: explicit, so the
regeneration acts within the sample with no delay to compensate. The fifth
state is the output of A501 behind the pole of C508; it is what goes back to
the input. The two slow capacitors of the loop (C301, C509) are stepped once
per sample, outside the solver.
Stable while the cutoff stays under 0.11 times the rate it runs at. */
struct Ladder {
	float u[5] = {};      // the four capacitors over 2 Vt, the output of A501 over kOutVolts
	float lastX = 0.f;
	float coupling = 0.f; // C301, on the same scale as u[4]
	float regen = 0.f;    // C509
	float poleT = 0.3f, couplingCoef = 0.f;
	static constexpr float kMaxCutoffPerRate = 0.11f;

	void setSampleRate(float rate) {
		poleT = 2.f * kPi * kOutPoleHz / rate;
		couplingCoef = 1.f - std::exp(-1.f / (rate * kVcaInOhm * kVcaInCap));
	}

	void reset() {
		for (float& v : u)
			v = 0.f;
		lastX = coupling = regen = 0.f;
	}

	void slope(const float* s, float x, float k, float wT, float* d) const {
		float t0 = tanhFast(s[0]), t1 = tanhFast(s[1]), t2 = tanhFast(s[2]), t3 = tanhFast(s[3]);
		d[0] = wT * (tanhFast(x - k * (s[4] - regen)) - t0);
		d[1] = wT * (t0 - t1);
		d[2] = wT * (t1 - t2);
		d[3] = wT * (t2 - t3);
		d[4] = poleT * (t3 + kOutShare * coupling - s[4]);
	}

	/** One sample. x: input over 2 Vt, k: regeneration, wT: 2 pi cutoff /
	rate, regenCoef: one step of C509 against the resistance of the loop.
	Returns what flows to the loudness modulator, 1 being the whole bias of
	A501. */
	float process(float x, float k, float wT, float regenCoef) {
		float xm = 0.5f * (x + lastX);
		float k1[5], k2[5], k3[5], k4[5], s[5];
		slope(u, lastX, k, wT, k1);
		for (int i = 0; i < 5; i++)
			s[i] = u[i] + 0.5f * k1[i];
		slope(s, xm, k, wT, k2);
		for (int i = 0; i < 5; i++)
			s[i] = u[i] + 0.5f * k2[i];
		slope(s, xm, k, wT, k3);
		for (int i = 0; i < 5; i++)
			s[i] = u[i] + k3[i];
		slope(s, x, k, wT, k4);
		for (int i = 0; i < 5; i++) {
			u[i] += (k1[i] + 2.f * k2[i] + 2.f * k3[i] + k4[i]) * (1.f / 6.f);
			// The capacitors cannot hold more than a few Vt: this only
			// catches what a not-a-number at the input would do.
			if (!(u[i] > -50.f && u[i] < 50.f))
				u[i] = 0.f;
		}
		lastX = x;
		coupling += couplingCoef * (u[4] - coupling);
		regen += regenCoef * (u[4] - regen);
		if (!(coupling > -50.f && coupling < 50.f))
			coupling = 0.f;
		if (!(regen > -50.f && regen < 50.f))
			regen = 0.f;
		return u[4] - coupling;
	}
};

// --- Contour generators [Service 1.5, 1.6, Fig. 7-4] ----------------------------
// The trigger (0 V, or 15 V while a pedal is down) drives a Darlington whose
// emitter, two diodes lower, charges a 5.6 uF tantalum capacitor (C201, C402)
// through the network of the preset, a diode, the gate and 1k (R215, R416).
// The capacitor empties through another diode and the decay resistor of the
// preset, then 10k (R213, R414) and two more junctions to ground: it comes to
// rest three diode drops up, which the two junctions of the follower (Q202,
// Q402) and one more after it take away again. Both contours are counted from
// there: 0 at rest, 15 - 3 * 0.6 - 3 * 0.6 = 11.4 V at the most ("maximum
// output 12 +/- 1 V peak").
static constexpr float kContourCap = 5.6e-6f;
static constexpr float kContourSeriesOhm = 1000.f + kGateOhm;  // R215 or R416, and the gate
static constexpr float kContourDecayOhm = 10000.f;             // R213, R414
static constexpr float kContourDecayPotOhm = 500e3f;           // R209, R410: reverse audio [Parts]
static constexpr float kDriveVolts = kSupply - 2.f * kDiode;   // emitter of Q201, of Q401
static constexpr float kContourRest = 3.f * kDiode;
static constexpr float kContourMax = kDriveVolts - kDiode - kContourRest;  // 11.4 V

// Loudness contour:
//   A  SUSTAIN LEVEL R202 (1k, between the emitter of Q201 and ground), then
//      ATTACK R201 (100k audio); DECAY R209
//   B  R203 22k; R210 300k      (R204, R206 and R208, which would divide the
//   C  R205 47 ohm; R211 15k     level, are "not on board": the three fixed
//   D  R207 47 ohm; R212 43k     presets have the full contour)
// Time constants: attack 7 ms to 0.57 s on the slider ("5 to 560 msec": the
// manual counts R215 alone, 5.6 ms), 130 ms on TAURUS, 7 ms on TUBA and BASS;
// decay 63 ms to 2.9 s on the slider ("50 msec to 2.8 seconds": R213 alone
// is 56 ms), 1.7 s on TAURUS, 0.15 s on TUBA, 0.3 s on BASS.
// One printing of the drawing marks R202 "AUD", the other "SUSTAIN"; the
// parts list has two 1k sliders, both linear, and is followed.
static constexpr float kLevelPotOhm = 1000.f;      // R202, R403
static constexpr float kAttackPotOhm = 100e3f;     // R201
static constexpr float kLoudnessAttackOhm[PRESETS] = {0.f, 22000.f, 47.f, 47.f};
static constexpr float kLoudnessDecayOhm[PRESETS] = {0.f, 300e3f, 15e3f, 43e3f};
// "There is always key sustain": nothing empties the capacitor while a pedal
// is down. When it is released, the decay path above opens (Q203); with the
// DECAY light off, G4 also pulls the capacitor down through R216 10k and one
// diode, "a no decay time constant of about 56 msec".
static constexpr float kNoDecayOhm = 10000.f;      // R216

/** What a contour is charged through and towards. */
struct ContourNet {
	float level = 1.f;       // fraction of the Darlington's emitter voltage
	float attackOhm = 47.f;  // from that voltage to the diode
	float decayOhm = 0.f;    // the decay resistor of the preset
};

inline ContourNet loudnessNet(int preset, float attack, float sustain, float decay) {
	ContourNet n;
	if (preset == VARIABLE) {
		float x = clampf(sustain, 0.f, 1.f);
		n.level = x;
		n.attackOhm = kLevelPotOhm * x * (1.f - x) + kAttackPotOhm * taperA(attack);
		n.decayOhm = kContourDecayPotOhm * taperRA(clampf(decay, 0.f, 1.f));
	}
	else {
		n.attackOhm = kLoudnessAttackOhm[preset];
		n.decayOhm = kLoudnessDecayOhm[preset];
	}
	return n;
}

struct LoudnessContour {
	float v = 0.f;  // C201, volts
	LagCoef ka, kd, kn;

	void reset() {
		v = 0.f;
	}

	/** One sample. Returns the contour: volts above the three diode drops, 0
	to 11.4, or less than 0 when the capacitor has been pulled under them. */
	float process(bool trigger, const ContourNet& n, bool decayOn, float dt) {
		if (trigger) {
			float target = n.level * kDriveVolts - kDiode;
			if (target > v)
				v += (target - v) * ka.get((n.attackOhm + kContourSeriesOhm) * kContourCap, dt);
		}
		else {
			if (v > kContourRest)
				v += (kContourRest - v) * kd.get((n.decayOhm + kContourDecayOhm + kContourSeriesOhm) * kContourCap, dt);
			if (!decayOn && v > kDiode)
				v += (kDiode - v) * kn.get(kNoDecayOhm * kContourCap, dt);
		}
		return v - kContourRest;
	}
};

// Filter contour: the same circuit, but the trigger reaches its Darlington
// (Q401) through C401 0.1 uF, with R401 1M to ground: a step that dies away in
// 100 ms. "This dynamic coupling provides a non-sustain filter contour": it
// rises, then falls even if the pedal is held, and its decay does not wait
// for the release.
//   A  CONTOUR AMOUNT R403 (1k, linear [Parts]), then CONTOUR ATTACK R402
//      (10k); CONTOUR DECAY R410
//   B  R404 1.2k in series, R405 15k to ground: 93 %; R411 360k
//   C  R406 20k, R407 18k: 47 %; R412 110k
//   D  R408 47 ohm, nothing to ground (R409 "not on board"); R413 47 ohm
// Time constants: attack 7 to 63 ms on the slider ("5 to 56 msec"), 13 ms on
// TAURUS, 60 ms on TUBA, 7 ms on BASS; decay 63 ms to 2.9 s on the slider,
// 2.1 s on TAURUS, 0.68 s on TUBA, 63 ms on BASS.
// The law of R402 is not in the parts list: audio, as ATTACK (est.).
// The capacitor never sees the whole trigger: charged in 7 ms at best, it
// stops where the falling drive meets it, 8.7 V over its rest on the slider,
// 8 V on BASS, 7 V on TAURUS, 1.3 V on TUBA. ("Maximum output 12 +/- 1 V peak"
// and "sufficiently long to allow the contour capacitor C402 to reach nearly
// full level" [Service 1.6] are what the parts would give with a trigger that
// stayed; C401 and R401 are followed.)
static constexpr float kContourAttackPotOhm = 10000.f;   // R402
static constexpr float kFilterSeriesOhm[PRESETS] = {0.f, 1200.f, 20000.f, 47.f};
static constexpr float kFilterShuntOhm[PRESETS] = {0.f, 15000.f, 18000.f, 0.f};  // 0: none
static constexpr float kFilterDecayOhm[PRESETS] = {0.f, 360e3f, 110e3f, 47.f};
static constexpr float kTriggerCouplingTau = 0.1e-6f * 1e6f;  // C401, R401
// When the trigger falls, C401 takes the base of Q401 as far under ground as
// it was charged, and R401 brings it back in the same 100 ms: a note played
// soon after another has a smaller contour. The base cannot go lower than the
// emitter junctions of the Darlington stand, 12 V for a D16P1 (est.).
static constexpr float kBaseFloor = -12.f;

inline ContourNet filterNet(int preset, float amount, float attack, float decay) {
	ContourNet n;
	if (preset == VARIABLE) {
		float x = clampf(amount, 0.f, 1.f);
		n.level = x;
		n.attackOhm = kLevelPotOhm * x * (1.f - x) + kContourAttackPotOhm * taperA(attack);
		n.decayOhm = kContourDecayPotOhm * taperRA(clampf(decay, 0.f, 1.f));
	}
	else {
		float series = kFilterSeriesOhm[preset], shunt = kFilterShuntOhm[preset];
		n.level = shunt > 0.f ? shunt / (series + shunt) : 1.f;
		n.attackOhm = shunt > 0.f ? series * shunt / (series + shunt) : series;
		n.decayOhm = kFilterDecayOhm[preset];
	}
	return n;
}

struct FilterContour {
	float v = 0.f;     // C402, volts
	float base = 0.f;  // base of Q401
	bool was = false;
	LagCoef ka, kd, kc;

	void reset() {
		v = base = 0.f;
		was = false;
	}

	/** One sample. Returns the contour: volts above its rest, 0 to 11.4. */
	float process(bool trigger, const ContourNet& n, float dt) {
		if (trigger != was) {
			base += trigger ? kSupply : -kSupply;
			if (base < kBaseFloor)
				base = kBaseFloor;
			was = trigger;
		}
		base -= base * kc.get(kTriggerCouplingTau, dt);
		float target = n.level * (base - 2.f * kDiode) - kDiode;
		if (target > v)
			v += (target - v) * ka.get((n.attackOhm + kContourSeriesOhm) * kContourCap, dt);
		if (v > kContourRest)
			v += (kContourRest - v) * kd.get((n.decayOhm + kContourDecayOhm + kContourSeriesOhm) * kContourCap, dt);
		return std::max(v - kContourRest, 0.f);
	}
};

// --- Loudness modulator [Service 1.5.2, 1.9, Fig. 7-4] ---------------------------
// A CA3080 (A301). Its bias is the loudness contour turned into a current by
// R301 15k and the LOUDNESS foot slider R302 (100k linear [Parts], in series,
// nothing at the top of its travel), through the grounded-base Q301: 0.76 mA
// at the most ("about 0.8 mA"), and 15 / 115 of it with the foot slider down,
// "the loudness control range which, in this case, is 18 dB". R309 5.1M to V-
// takes a little of it away behind R308 10k, which "provides turn-off of the
// modulator at extremely low contour levels".
static constexpr float kLoudnessOhm = 15000.f;          // R301
static constexpr float kFootLoudnessOhm = 100e3f;       // R302
static constexpr float kVcaBleedOhm = 5.1e6f;           // R309
static constexpr float kVcaSeriesOhm = 10000.f;         // R308
// The signal: what A501 puts across R306 2.2k of the 35.2k, 62 mV at the most,
// between inputs that bend as tanh(v / 2 Vt). The output current works into
// R310 12k: 9.1 V when the amplifier is fully one way, about +/-5 V for a
// sawtooth ("maximum output level of 4.8 V RMS").
static constexpr float kVcaDrive = kOutVolts * 2200.f / kVcaInOhm / kTwoVt;  // 1.2
static constexpr float kVcaLoadOhm = 12000.f;           // R310

/** Bias of the loudness modulator for a contour (volts) and a position of the
foot slider. */
inline float vcaAmps(float contour, float foot) {
	float i = contour / (kLoudnessOhm + kFootLoudnessOhm * (1.f - clampf(foot, 0.f, 1.f)));
	i -= (0.65f + i * kVcaSeriesOhm) / kVcaBleedOhm;
	return std::max(i, 0.f);
}

// Output [Service 1.9.2, Fig. 7-4]: the follower Q302, C306 0.22 uF and the
// OUTPUT LEVEL pot R313 (100k audio) on the rear panel, "a low frequency cut
// off of about 10 Hz" (7.2 Hz from the parts), then R314 10k to the jack.
static constexpr float kOutputHighpassHz = 1.f / (2.f * kPi * 0.22e-6f * 100e3f);

/** White noise (xorshift), -1..1. */
struct Noise {
	uint32_t state = 0x7A0205Au;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

/** What the voice needs for one sample of the rate it runs at; the engine
prepares it once per output sample. */
struct VoiceControls {
	float stepA = 0.f, stepB = 0.f;  // frequency of each oscillator over the rate
	float ref = kRefCentre;          // the reference: height of the sawtooths, volts
	float mixA = 0.5f, mixB = 0.5f;  // what the mix divider keeps of each
	float inGain = 0.f;              // volts at the base of Q510 per volt of the mix
	float inCoef = 0.f;              // one step of C501
	float wT = 0.f;                  // 2 pi cutoff / rate
	float k = 0.f;                   // regeneration
	float regenCoef = 0.f;           // one step of C509
	float (*preFilter)(void* ctx, float x) = nullptr;  // (lot 0812) Taurus.hpp's Inputs
	void* preCtx = nullptr;
	int minitaur = 0;  // (lot 2412 moteurs) Taurus.hpp's Params
};

/** Oscillators, mixer, filter, and the bend of the loudness modulator. Its
gain is applied by the engine, after the voice has been brought back to the
audio rate. */
struct Voice {
	Oscillator oscA, oscB;
	Ladder ladder;
	Noise hiss;
	float rate = 192000.f;
	float inMean = 0.f;  // C501
	float maxCutoff = kCutoffMaxHz;
	// Taps, read-only on the signal path: the mix (volts) and the filter
	// output (1 = the whole bias of A501).
	float tapMix = 0.f, tapFilter = 0.f;

	void setSampleRate(float sr) {
		rate = sr;
		ladder.setSampleRate(sr);
		maxCutoff = std::min(kCutoffMaxHz, Ladder::kMaxCutoffPerRate * sr);
		reset();
	}

	void reset() {
		ladder.reset();
		inMean = 0.f;
		// Nothing ties the two ramps together when the instrument is switched
		// on.
		oscA.phase = 0.f;
		oscB.phase = 0.37f;
	}

	/** One sample: the output current of the loudness modulator over its
	bias, -1..1. */
	float process(const VoiceControls& c) { return c.minitaur > 0 ? run<true>(c) : run<false>(c); }
	template <bool heir>
	float run(const VoiceControls& c) {
		// The sawtooths fall from 0 V to minus the reference.
		float mix;
		if (!heir)
			mix = -c.ref * (c.mixA * oscA.process(c.stepA) + c.mixB * oscB.process(c.stepB));
		else {
			const int m = c.minitaur;
			const bool sync = m >= 4;
			const float a = m == 2 || m == 3 ? oscA.square(c.stepA) : oscA.process(c.stepA);
			float b;
			if (sync && oscA.phase < c.stepA) {  // A fell this sample: B starts again there (at this rate, 4 to 8 times the audio's, the step is left as it is)
				oscB.phase = c.stepA > 0.f ? oscA.phase * c.stepB / c.stepA : 0.f;
				b = m == 5 ? (oscB.phase < 0.5f ? 0.f : 1.f) : oscB.phase;
			}
			else
				b = m == 1 || m == 3 || m == 5 ? oscB.square(c.stepB) : oscB.process(c.stepB);
			mix = -c.ref * 0.66f * (c.mixA * a + c.mixB * b);  // 0.66: as loud as the Taurus (est.)
		}
		tapMix = mix;
		inMean += c.inCoef * (mix - inMean);
		float fed = mix - inMean;
		if (c.preFilter) {
			const float s = 0.5f * c.ref;
			fed = s * c.preFilter(c.preCtx, fed / s);
		}
		float x = (fed * c.inGain + kInputHiss * hiss.next()) / kTwoVt;
		float y = ladder.process(x, c.k, c.wT, c.regenCoef);
		tapFilter = y;
		return tanhFast(kVcaDrive * y);
	}
};

}  // namespace taurus
