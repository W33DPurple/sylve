// The Minimoog Model D voice: three oscillators, the noise source, the
// external input preamplifier, the mixer, the transistor ladder filter, the
// two contour generators and the amplifier. Free of <rack.hpp> so it can be
// rendered and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [SM] Moog Music, "Minimoog Service Manual" (ref/service_manual.pdf, text in
//       ref/service_manual.txt): specifications (section 1), circuit
//       descriptions (section 2: 2.3 oscillator board, 2.4 modulation mix,
//       2.5 noise, 2.8 filter, 2.9 amplifier, 2.10 contours, 2.19 keyboard),
//       checkout procedure (section 5), parts list (section 7),
//       https://archive.org/details/moog_Moog_Minimoog_Service_Manual
//   [1446] and the like: the R.A. Moog drawings of ref/schematics.pdf, by
//       drawing number, https://archive.org/details/moog_MINIMOOG-D_SCHEMATICS
//         1436 keyboard circuit            1437 contour generators
//         1428 waveform switching          1431 noise generator
//         1442 external input preamp       1444 modulation mix amplifier
//         1445 voltage controlled amplifier 1446 filter, mixer, control mixer
//         1449 left hand controller        OB-001 oscillator board
//   [OM] Moog Music, "the minimoog synthesizer operation manual"
//       (ref/owners_manual.pdf), https://archive.org/details/synthmanual-moog-minimoog-owners-manual
//   [Panel] the scales printed on the front panel, read on
//       ref/Minimoog_panel.jpg (Wikimedia Commons, CC BY 2.0)
//   [Huovilainen] A. Huovilainen, "Non-linear digital implementation of the
//       Moog ladder filter", DAFx-04: the ladder as four stages
//       dV/dt = I/(2C) (tanh(Vin/2Vt) - tanh(V/2Vt)), cutoff = I/(8 pi C Vt)
//   [D'Angelo] S. D'Angelo, V. Välimäki, "An improved virtual analog model of
//       the Moog ladder filter", ICASSP 2013: the same equations derived from
//       the circuit, with the feedback entering the input pair
//   [Stilson] T. Stilson, J. Smith, "Analyzing the Moog VCF with
//       considerations for digital implementation", ICMC 1996: loop gain 4 at
//       the onset of oscillation, which is then at the cutoff frequency
// Whatever is not from one of them is marked "(est.)".
//
// Voltages follow the Rack conventions at the edges: audio is +/-5 V nominal,
// pitch is 1 V/oct with 0 V = C4. Inside, they are the volts of the circuit.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace modeld {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What a jack may bring: anything. Not-a-number and infinities become 0. */
inline float sanitize(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** tanh, by its continued fraction cut at the seventh order: within 2e-4 up
to 4.5, where it is taken as 1. */
inline float tanhFast(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2)))
		/ (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

// --- Potentiometers ---------------------------------------------------------
// The drawings give the law of some pots ("AUD." for the audio law) but not
// its curve. The usual audio law has 15 % of the resistance at half travel;
// that figure and the smooth curve through it are (est.).
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

/** Fraction of the track of an audio pot under the wiper. */
inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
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

// --- Keyboard and ranges [SM 5.3, OM] ---------------------------------------
// 44 keys from F to C [SM 1]. Tuning procedure [SM 5.3]: on 2' the low A is
// 440 Hz and the high A 3520 Hz; on 32' the high A is 220 Hz. On 8' the low A
// is therefore 110 Hz: the lowest key is F2, 19 semitones under C4, and the
// keyboard voltage is 0 V there (the low end of the resistor string is
// grounded, 1 V per octave [SM 2.19]).
static constexpr int kKeys = 44;
static constexpr float kLowKeyVolts = -19.f / 12.f;  // F2 on 8', as a Rack pitch

// RANGE: LO, 32', 16', 8', 4', 2'. "All positions except the lowest are
// separated by one octave" [OM p.4]. LO: with OSC. 3 CONTROL off, the
// frequency knob at its minimum (3 octaves down) and the sawtooth, clicks
// "two to five seconds apart" [SM 5.36]. Oscillator 3 then sits on the lowest
// key: 21.8 Hz on 32', 2.7 Hz with the knob down. Three octaves under 32'
// gives a click every 2.9 s; two octaves 1.5 s, four 5.9 s. LO is taken as
// three octaves under 32' (est., the divider of the switch is not legible).
static constexpr float kRangeOct[6] = {-5.f, -2.f, -1.f, 0.f, 1.f, 2.f};

// TUNE: 4 to 6 semitones from end to end [SM 5.35]; the scale printed around
// the knob runs from -2.5 to +2.5 [Panel]: one semitone per division.
static constexpr float kTuneSemitones = 2.5f;
// OSCILLATOR-2 and -3 frequency: 14 to 17 semitones from end to end
// [SM 5.35]; the printed scale runs from -7 to +7 [Panel]: semitones.
static constexpr float kFreqSemitones = 7.f;
// Oscillator 3 with OSC. 3 CONTROL off: "+/- 3 octaves" [SM 2.3], "a frequency
// sweep of 6 octaves rather than one octave" [OM p.5].
static constexpr float kFreqWideOct = 3.f;
// PITCH wheel: 13 to 17 semitones from end to end [SM 5.35].
static constexpr float kBendSemitones = 7.5f;

// --- Oscillator waveforms [SM 2.3, 1428] -------------------------------------
// Sawtooth and triangle: "+1.75 VDC to -1.75 VDC" [SM 2.3]. Rectangular:
// "0 VDC to -3.5 VDC" (the comparator IC18A swings between the negative rail
// and ground, divided by R131, R132).
static constexpr float kSawPeak = 1.75f;
static constexpr float kPulseLow = -3.5f;
// Width of the rectangular waves. The comparator looks at the sawtooth and at
// a control voltage: 0 V gives the square, -2.5 V "a 15 percent duty cycle"
// [SM 2.3]. The waveform switch takes that voltage on a divider from -10 V
// [1428]: R034 1.5k, R033 1k, R032 7.5k, so 0 V, -1.5 V and -2.5 V. Between
// 50 % at 0 V and 15 % at -2.5 V the comparator is linear on the ramp:
// 50 - 35 * 1.5 / 2.5 = 29 % for the wide rectangle.
static constexpr float kDuty[3] = {0.5f, 0.5f - 0.35f * 1.5f / 2.5f, 0.15f};
// Sawtooth-triangle: the sawtooth through R030 47k and the triangle through
// R031 10k meet at the switch [1428]: 10/57 of the first, 47/57 of the second,
// from 8.25k instead of nearly nothing, into the 25k of the VOLUME pot:
// 25 / 33.25 of the level.
static constexpr float kSharkSaw = 10.f / 57.f;
static constexpr float kSharkTri = 47.f / 57.f;
static constexpr float kSharkLoad = 25.f / (25.f + 47.f * 10.f / 57.f);

enum Wave {
	W_TRIANGLE,
	W_SHARK,  // sawtooth-triangle; reverse sawtooth on oscillator 3
	W_SAW,
	W_SQUARE,
	W_WIDE,
	W_NARROW,
};

/** One oscillator: a sawtooth core, the triangle folded from it, the
rectangle compared from it [SM 2.3]. The edges are rounded over two samples
(polyBLEP for the steps, its integral for the corners of the triangle) so that
they do not alias; the engine also runs it above the audio rate. */
struct Oscillator {
	float phase = 0.f;

	/** Residue of a band-limited step of height 1 at distance d (in samples)
	from the step, before (d < 0) or after it. */
	static float blep(float d) {
		if (d >= 0.f && d < 1.f)
			return -0.5f * (1.f - d) * (1.f - d);
		if (d < 0.f && d > -1.f)
			return 0.5f * (1.f + d) * (1.f + d);
		return 0.f;
	}
	/** The same for a corner: a slope that changes by 1 per sample. */
	static float blamp(float d) {
		if (d < 0.f)
			d = -d;
		if (d >= 1.f)
			return 0.f;
		float u = 1.f - d;
		return u * u * u / 6.f;
	}
	/** Distance, in samples, from the event at phase `at` (the nearest one,
	before or after). */
	float distance(float at, float dphi) const {
		float d = phase - at;
		if (d > 0.5f)
			d -= 1.f;
		else if (d < -0.5f)
			d += 1.f;
		return d / dphi;
	}

	/** Advances by one sample and gives the chosen waveform, in volts.
	`reverse` is oscillator 3, whose second position is the reverse sawtooth. */
	float process(float dphi, int wave, bool reverse) {
		dphi = clampf(dphi, 1e-7f, 0.45f);
		phase += dphi;
		if (phase >= 1.f)
			phase -= 1.f;

		// The ramp rises and falls back at phase 0, as drawn on the panel.
		float d0 = distance(0.f, dphi);
		switch (wave) {
			case W_SAW:
				return kSawPeak * (2.f * phase - 1.f - 2.f * blep(d0));
			case W_TRIANGLE:
			case W_SHARK: {
				if (wave == W_SHARK && reverse)
					return -kSawPeak * (2.f * phase - 1.f - 2.f * blep(d0));
				// The converter Q16 inverts the ramp over its first half and
				// follows it over the second [SM 2.3]: the triangle peaks
				// where the sawtooth resets and is lowest at mid-ramp.
				float tri = 2.f * std::fabs(2.f * phase - 1.f) - 1.f;
				tri += 8.f * dphi * (blamp(distance(0.5f, dphi)) - blamp(d0));
				if (wave == W_TRIANGLE)
					return kSawPeak * tri;
				float saw = 2.f * phase - 1.f - 2.f * blep(d0);
				return kSawPeak * kSharkLoad * (kSharkTri * tri + kSharkSaw * saw);
			}
			default: {
				// At ground for the duty cycle, at -3.5 V for the rest. Which
				// of the two is the short part is (est.); the ear cannot tell.
				float duty = kDuty[wave - W_SQUARE];
				float p = phase < duty ? 0.f : kPulseLow;
				return p - kPulseLow * (blep(d0) - blep(distance(duty, dphi)));
			}
		}
	}
};

// --- Noise [SM 2.5, 1431] ----------------------------------------------------
// An avalanche transistor (Q15), amplified: white, "-4 dBm" on the drawing
// ("until the white noise output is -5 dB" in the text): 0.49 V RMS. Pink is
// white through a "-3 dB/octave filter" (R16, C3, R8, C2, R13), "-4.8 dBm":
// 0.445 V RMS. Red is pink through a "100 Hz lowpass filter" (R12, C7) and
// the amplifier Q6. The switch gives white or pink to the mixer, and pink or
// red to the modulation [SM 2.5].
static constexpr float kWhiteRms = 0.49f;
static constexpr float kPinkRms = 0.445f;
// The level of the red noise is not on the drawing: taken as that of the pink
// (est.).
static constexpr float kRedRms = 0.445f;
// Those levels are taken as measured over the audio band.
static constexpr float kNoiseBand = 20000.f;

struct Noise {
	uint32_t seed = 0x2545F491u;
	float poleCoef[4] = {}, pole[4] = {};
	float redCoef = 0.f, redState = 0.f;
	float whiteGain = 1.f, pinkGain = 1.f, redGain = 1.f;
	float white = 0.f, pink = 0.f, red = 0.f;

	// -3 dB per octave from four sections, one per decade: a pole at 20 Hz,
	// 200 Hz, 2 kHz and 20 kHz, each followed by a zero half a decade above.
	// The values of the real network were not read: (est.).
	static constexpr int kSections = 4;
	static constexpr float kPole[kSections] = {20.f, 200.f, 2000.f, 20000.f};
	static constexpr float kZeroRatio = 0.316228f;  // pole / zero
	static constexpr float kRedCorner = 100.f;

	void setSampleRate(float sr) {
		for (int i = 0; i < kSections; i++)
			poleCoef[i] = 1.f - std::exp(-2.f * kPi * kPole[i] / sr);
		redCoef = 1.f - std::exp(-2.f * kPi * kRedCorner / sr);
		// Uniform numbers in +/-1 have an RMS of 1/sqrt(3) spread up to
		// sr / 2; the part of it under 20 kHz must be 0.49 V.
		float density = 1.f / std::sqrt(3.f) / std::sqrt(0.5f * sr);  // per sqrt(Hz), gain 1
		whiteGain = kWhiteRms / (density * std::sqrt(kNoiseBand));
		// Power of the pink and red filters over the band, by a sum over
		// 400 steps of equal ratio from 1 Hz to 20 kHz.
		double pinkPower = 0., redPower = 0.;
		const int steps = 400;
		double ratio = std::pow((double) kNoiseBand, 1. / steps);
		double f = 1.;
		for (int i = 0; i < steps; i++) {
			double f1 = f * ratio, fm = std::sqrt(f * f1);
			double h = 1.;
			for (int j = 0; j < kSections; j++) {
				double fz = kPole[j] / kZeroRatio;
				h *= (1. + (fm / fz) * (fm / fz)) / (1. + (fm / kPole[j]) * (fm / kPole[j]));
			}
			pinkPower += h * (f1 - f);
			redPower += h / (1. + (fm / kRedCorner) * (fm / kRedCorner)) * (f1 - f);
			f = f1;
		}
		pinkGain = kPinkRms / (density * whiteGain * (float) std::sqrt(pinkPower));
		redGain = kRedRms / (density * whiteGain * pinkGain * (float) std::sqrt(redPower));
		reset();
	}

	void reset() {
		pole[0] = pole[1] = pole[2] = pole[3] = redState = 0.f;
	}

	void process() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		float u = (float) (int32_t) seed * (1.f / 2147483648.f);
		white = u * whiteGain;
		float x = white;
		for (int i = 0; i < kSections; i++) {
			pole[i] += poleCoef[i] * (x - pole[i]);
			x = kZeroRatio * x + (1.f - kZeroRatio) * pole[i];
		}
		pink = x * pinkGain;
		redState += redCoef * (pink - redState);
		red = redState * redGain;
	}
};

// --- Mixer [1446] ------------------------------------------------------------
// Each oscillator goes through its VOLUME pot (R6, R7, R8, 25k), its switch
// and 33k (R45, R47, R49) to the "audio input node"; the noise through R10
// 25k and R48 12k; the external preamplifier straight through R46 33k (its
// pot is before it). The node goes through C605 10 uF to the base of Q603,
// one side of the pair that drives the ladder, and through R610 470 to the
// bias chain, held by C606 200 uF: 470 ohm to ground for the signal. A source
// at full volume arrives divided by (33k + 470) / 470 = 71: the 1.75 V of a
// sawtooth become 24.6 mV, half of what the pair takes before it bends
// (2 Vt = 52 mV). Three oscillators together overdrive it: that is the
// "overload" of the mixer.
// The law of the VOLUME pots is not on the drawing: audio (est.).
static constexpr float kNodeOhm = 470.f;
static constexpr float kOscMixOhm = 33000.f;
static constexpr float kNoiseMixOhm = 12000.f;
static constexpr float kPotOhm = 25000.f;

/** What reaches the node, as a fraction of the source, for a VOLUME knob. */
inline float mixGain(float knob, float mixOhm) {
	float t = taperA(knob);
	return t * kNodeOhm / (kPotOhm * t * (1.f - t) + mixOhm + kNodeOhm);
}
// C605 against the 33.5k of one source: 10 uF * 33.5k = 0.33 s, 0.48 Hz
// (more sources in parallel raise it a little; not modelled).
static constexpr float kInputHiss = 4e-6f;  // of the 0.49 V of the white noise: 2 uV
// (lot 0812) The level a host's drive before the ladder takes as its full scale
// (VoiceControls::preFilter): the peak of the mixer node after C605 with the
// three oscillators of RACINE's MOOG (measured: 0.024 V, tools/lot0812_drive_measure.cpp).
static constexpr float kPreFilterVolts = 0.02f;
static constexpr float kInputHighpassHz = 1.f / (2.f * kPi * 10e-6f * 33470.f);

// --- External input [SM 2.12, 1442] ------------------------------------------
// EXTERNAL INPUT VOLUME (R9, 1M) then Q1201-Q1203: gain 1 + R1208 / R1206
// = 1 + 200k / 1k = 201 ("a 200 gain amplifier"), "10 millivolts minimum,
// 2 volts maximum" at the jack [SM 1]. The amplifier runs between +10 V and
// -10 V: its output is taken to clip at +/-8 V (est.).
static constexpr float kPreampGain = 201.f;
static constexpr float kPreampClip = 8.f;
// "When the AC input voltage reaches approximately 1.2 volts, the OVERLOAD
// lamp illuminates and is held for a suitable period" [SM 2.12]: 1.2 V RMS,
// 1.7 V peak (est. that RMS is meant); held by C1205 0.64 uF into R1211 100k
// and R1212 680k: 0.5 s.
static constexpr float kOverloadVolts = 1.7f;
static constexpr float kOverloadHold = 0.64e-6f * 780e3f;
// A Rack cable carries ten times what the instrument does: its HIGH output
// is "0.5 volts typical" [SM 1] where Rack expects 5 V. Both ends are scaled
// by that factor, so the output patched to the external input does what it
// does on the instrument.
static constexpr float kRackVolts = 10.f;

// --- Filter [SM 2.8, 1446, Huovilainen] --------------------------------------
// Four stages of two transistors (Q603 to Q612, TIS97) and a capacitor
// (C601 to C604; 0.068 uF polyester in the parts list [SM 7]), driven by the
// pair Q603/Q604 and fed by the current source Q601/Q602. With V the voltage
// across a capacitor and u = V / 2Vt:
//   du1/dt = w (tanh(x - k u4) - tanh(u1)),  du(n)/dt = w (tanh(u(n-1)) - tanh(u(n)))
// where x is the voltage at the base of Q603 over 2 Vt, k the gain of the
// feedback through EMPHASIS and w = I / (4 C Vt) the cutoff [Huovilainen].
static constexpr float kTwoVt = 2.f * 0.02585f;  // at 300 K

// Control mixer [1446]: every control voltage reaches the base of Q601
// through its own resistor. The external input R51 is 100k and gives one
// octave per volt ("+2.00 volts ... should rise to 1760" from 440 [SM 5.16]):
// a control through R gives 100k / R octaves per volt.
//   CUTOFF FREQUENCY: the pot between +10 V and -10 V into R55 200k: 10
//       octaves, one per division of its -5 to +5 scale ("a rotation of
//       approximately 2 divisions" for two octaves [SM 5.18]).
//   The RANGE trimmer is set so that the filter, oscillating, is at 440 Hz
//       with the knob at -1.1 and no keyboard control [SM 5.13].
static constexpr float kCutoffRefHz = 440.f;
static constexpr float kCutoffRefDial = -1.1f;
//   KEYBOARD CONTROL 1: R53 300k, a third of an octave per octave ("high A
//       ... should be 880 +/- 50 Hz", three octaves above the low A at 440
//       [SM 5.15]); 2: R54 150k, two thirds; both: one octave per octave.
static constexpr float kTrack1 = 100.f / 300.f;
static constexpr float kTrack2 = 100.f / 150.f;
//   Modulation: R52 33k, 3.03 octaves per volt.
static constexpr float kFilterModOctPerVolt = 100.f / 33.f;
//   Contour: AMOUNT OF CONTOUR (R17, 5k) into R601 47k, 2.13 octaves per
//       volt: 8.5 octaves for the 4.0 V of the contour. The checkout sees
//       less, "from 440 Hz to 35 kHz +/- 10 kHz" [SM 5.17], 6.3 octaves,
//       because the filter does not go that high; the specification says
//       "0 to 4 octaves" [SM 1]. The drawing is followed. The law of the pot
//       is not given: linear (est.).
static constexpr float kContourOctPerVolt = 100.f / 47.f;
// The top of the range is where the current source stops: "at least 16 kHz"
// [SM 5.13], 35 kHz in [SM 5.17]. Here the filter is held under 30 kHz, and
// under what the solver can take (see Ladder).
static constexpr float kCutoffMaxHz = 30000.f;
static constexpr float kCutoffMinHz = 2.f;

// EMPHASIS [1446]: the output of the buffer goes through C609 and the pot R14
// (50k, "ccw audio", used as a variable resistor) to R609 (1k trimmer,
// "REGEN. CAL.") and R608 150, on the base of Q604, the other side of the
// input pair. The feedback is what R608 + R609 keep of it:
//   k = K Rs / (R14(x) + Rs)
// The trimmer is set so that "regeneration should start when the EMPHASIS
// control is between 7.5 and 8.0 on the dial" [SM 5.12]; a ladder oscillates
// from k = 4 [Stilson]: k = 4 at 7.75. That fixes K once Rs and the law of
// the pot are known; they are not: Rs = 1150 ohm (trimmer at its end) and
// the audio law of taperA, reversed (est.).
static constexpr float kEmphasisPot = 50000.f;
static constexpr float kEmphasisRs = 1150.f;
static constexpr float kRegenDial = 0.775f;
static constexpr float kRegenK = 4.f;

inline float emphasisOhm(float knob) {
	return kEmphasisPot * taperA(1.f - knob);
}
/** Gain of the feedback loop for a position of EMPHASIS (0..1). */
inline float emphasisK(float knob) {
	return kRegenK * (emphasisOhm(kRegenDial) + kEmphasisRs) / (emphasisOhm(knob) + kEmphasisRs);
}

// The ladder is read between the two sides of its last capacitor through
// C607 and C608, 0.22 uF, into R619 47k and R620 220k (38.7k): 18.7 Hz.
static constexpr float kOutputHighpassHz = 1.f / (2.f * kPi * 0.22e-6f * 38730.f);

/** The four stages, solved by the fourth-order Runge-Kutta method: explicit,
so the feedback acts within the sample with no delay to compensate, and exact
enough that the oscillation stays in tune (error under 0.3 % at w T = 0.7).
The method is stable while |w T| times the farthest pole stays under 2.78;
with the pole at w (1 + k^(1/4)), that asks the cutoff to stay under
0.11 times the rate the engine runs it at: 19.4 kHz at 176.4 kHz. */
struct Ladder {
	float u[4] = {};
	float lastX = 0.f;
	static constexpr float kMaxCutoffPerRate = 0.11f;

	void reset() {
		u[0] = u[1] = u[2] = u[3] = lastX = 0.f;
	}

	static void slope(const float* s, float x, float k, float w, float* d) {
		float t0 = tanhFast(s[0]), t1 = tanhFast(s[1]), t2 = tanhFast(s[2]), t3 = tanhFast(s[3]);
		d[0] = w * (tanhFast(x - k * s[3]) - t0);
		d[1] = w * (t0 - t1);
		d[2] = w * (t1 - t2);
		d[3] = w * (t2 - t3);
	}

	/** One sample. x: input over 2 Vt, k: feedback, wT: 2 pi cutoff / rate.
	Returns the voltage across the last capacitor, over 2 Vt. */
	float process(float x, float k, float wT) {
		float xm = 0.5f * (x + lastX);
		float k1[4], k2[4], k3[4], k4[4], s[4];
		slope(u, lastX, k, wT, k1);
		for (int i = 0; i < 4; i++)
			s[i] = u[i] + 0.5f * k1[i];
		slope(s, xm, k, wT, k2);
		for (int i = 0; i < 4; i++)
			s[i] = u[i] + 0.5f * k2[i];
		slope(s, xm, k, wT, k3);
		for (int i = 0; i < 4; i++)
			s[i] = u[i] + k3[i];
		slope(s, x, k, wT, k4);
		for (int i = 0; i < 4; i++) {
			u[i] += (k1[i] + 2.f * k2[i] + 2.f * k3[i] + k4[i]) * (1.f / 6.f);
			// The capacitors cannot hold more than a few Vt: this only
			// catches what a not-a-number at the input would do.
			if (!(u[i] > -50.f && u[i] < 50.f))
				u[i] = 0.f;
		}
		lastX = x;
		return u[3];
	}
};

// --- Contour generators [SM 2.10, 1437] --------------------------------------
// A flip-flop, a timing capacitor (C803, C806: 10 uF) and a follower. A key
// sets the flip-flop: the capacitor charges towards +9.3 V through R809 100
// and ATTACK TIME (R012, R013: 1M audio). When the follower reaches the peak
// the flip-flop falls back and the capacitor goes down through DECAY TIME
// (R015, R016: 1M audio) to the SUSTAIN LEVEL voltage, where it stays as long
// as a key is held. When the keys are released it goes to ground: through
// DECAY TIME again if the DECAY switch is on, through R1401 1.5k if it is off
// (15 ms: "abruptly").
// Peaks written on the drawing: filter contour "+4.0V" (rest +0.1 V),
// loudness contour "+4.5V" (rest -0.3 V).
static constexpr float kContourSupply = 9.3f;
static constexpr float kFilterContourPeak = 4.0f;
static constexpr float kLoudnessContourPeak = 4.5f;
static constexpr float kContourCap = 10e-6f;
static constexpr float kContourMinOhm = 100.f;     // R809, R829
static constexpr float kContourMaxOhm = 1e6f;      // the pots
static constexpr float kReleaseOffTau = 1500.f * kContourCap;  // R1401

// What the pots give is printed around the knobs [Panel]: "10" (m-sec.) at
// 0.107 of the travel, "200" at 0.2, "600" at 0.4, "1" (sec.) at 0.6, "5" at
// 0.72, "10" at 0.86. Those figures are taken as the time constant R C (they
// follow the two slopes of an audio pot: 100k, a tenth of the track, at 0.6),
// joined by straight lines on a logarithmic scale; the ends are the
// components: 100 ohm * 10 uF = 1 ms, and 1M * 10 uF = 10 s, already reached
// at the "10" mark.
inline float contourTau(float knob) {
	static const float x[8] = {0.f, 0.107f, 0.2f, 0.4f, 0.6f, 0.72f, 0.86f, 1.f};
	static const float t[8] = {0.001f, 0.01f, 0.2f, 0.6f, 1.f, 5.f, 10.f, 10.f};
	knob = clampf(knob, 0.f, 1.f);
	int i = 0;
	while (i < 6 && knob > x[i + 1])
		i++;
	float f = (knob - x[i]) / (x[i + 1] - x[i]);
	return t[i] * std::pow(t[i + 1] / t[i], f);
}
/** Time the attack takes to reach the peak: the capacitor aims at 9.3 V and
is stopped at the peak. */
inline float attackSeconds(float knob, float peak) {
	return contourTau(knob) * std::log(kContourSupply / (kContourSupply - peak));
}

struct Contour {
	float v = 0.f;        // voltage of the timing capacitor
	bool rising = false;  // the flip-flop
	bool gate = false;
	float peak = kFilterContourPeak;
	// Recomputed only when a knob moves.
	Cached attackCoef, decayCoef;
	float releaseOffCoef = 1.f;
	float sampleTime = 1.f / 48000.f;

	void setSampleRate(float sr) {
		sampleTime = 1.f / sr;
		releaseOffCoef = 1.f - std::exp(-sampleTime / kReleaseOffTau);
		attackCoef.x = decayCoef.x = -1e9f;
	}

	void reset() {
		v = 0.f;
		rising = gate = false;
	}

	/** One sample. attack, decay, sustain: knobs, 0..1. `trigger`: the keys
	(or the gate) have just gone from none to some. `release`: the DECAY
	switch. Returns the capacitor voltage, 0 to the peak. */
	float process(bool newGate, bool trigger, float attack, float decay, float sustain, bool release) {
		float dt = sampleTime;
		auto coef = [dt](float knob) { return 1.f - std::exp(-dt / contourTau(knob)); };
		gate = newGate;
		if (trigger && gate)
			rising = true;
		if (!gate) {
			// The trigger driver holds the flip-flop down and empties the
			// capacitor.
			rising = false;
			v -= v * (release ? decayCoef.get(decay, coef) : releaseOffCoef);
		}
		else if (rising) {
			v += (kContourSupply - v) * attackCoef.get(attack, coef);
			if (v >= peak) {
				v = peak;
				rising = false;
			}
		}
		else {
			// The sustain driver (Q817, Q809) only pulls down: a capacitor
			// under the sustain level stays where it is.
			float level = clampf(sustain, 0.f, 1.f) * peak;
			if (v > level)
				v += (level - v) * decayCoef.get(decay, coef);
		}
		return v;
	}
};

// --- Modulation [SM 2.4, 1444, 1449] -----------------------------------------
// The waveform of oscillator 3 (R023 24k) and the noise (R024 24k) go to the
// two ends of MODULATION MIX (R3, 25k, wiper to ground) and from there
// through R1501 and R1502 (43k) into an inverting amplifier with R1503 91k:
// "an invertor with a gain of 2". With the knob at fraction m from OSC. 3,
// the oscillator sees 24k then (25k (1 - m) parallel 43k) to ground, the
// noise 24k then (25k m parallel 43k).
inline float modMixGain(float trackFraction) {
	float r = 25.f * clampf(trackFraction, 0.f, 1.f);
	float p = r * 43.f / (r + 43.f);
	return p / (24.f + p) * 91.f / 43.f;
}
// The amplifier feeds the MOD wheel (R1402 50k audio, a quarter of its turn
// in use). The drawing 1449 says "~12K when fully fwd.", a quarter of the
// track, which would give 0.7 octave of vibrato from a 3.5 V wave; but the
// checkout wants "13 to 23 semitones" with the wheel fully up and the square
// of oscillator 3 [SM 5.37], and the specification "0 to 1-1/4 octaves"
// [SM 1]. The oscillators take modulation at one octave per volt (51.1k, as
// the keyboard [OB-001]). The wheel is set on the checkout: 18 semitones,
// 1.5 V from the 3.5 V of the square, which is 0.84 after the amplifier:
// 1.5 / (3.5 * 0.84) = 0.51 of it at the top of the wheel. Its law over that
// quarter turn is taken as linear (est.).
static constexpr float kWheelTop = 1.5f / (3.5f * 0.8405f);

// --- Amplifier and outputs [SM 2.9, 1445] ------------------------------------
// Two transconductance stages: the first follows the loudness contour, the
// second the LOUDNESS jack, "linear control voltage/gain relationship, gain
// range spanned by 0-4 volts" [SM 1]; with nothing plugged in, the jack holds
// it fully on.
static constexpr float kLoudnessFullVolts = 4.f;
// Gain from the last capacitor of the ladder (over 2 Vt) to the HIGH output,
// in Rack volts: chosen so that one sawtooth at full volume through the open
// filter gives the +/-5 V of Rack (est.; the instrument gives "0.5 volts
// typical").
static constexpr float kOutputGain = 13.f;
// What the output stage can swing, in Rack volts (est.).
static constexpr float kOutputClip = 11.f;
static constexpr float kOutputKnee = 8.f;
// LOW output: "15 millivolts typical" against 0.5 V [SM 1], the divider R57,
// R58.
static constexpr float kLowOutput = 0.015f / 0.5f;
// A-440 [SM 2.11]: a Wien bridge at 440 Hz that "provides a low impedance
// drive to the VCA". Its level is not given: half of an oscillator (est.).
static constexpr float kA440Volts = 2.5f;

/** What the voice needs for one sample of the rate it runs at. Everything
that only changes with the knobs is prepared once per output sample by the
engine. */
struct VoiceControls {
	float pitch[3] = {};       // octaves from C4, modulation excepted
	bool modulated[3] = {};    // does the oscillator take the modulation
	int wave[3] = {W_SAW, W_SAW, W_SAW};
	float oscGain[3] = {};     // fraction reaching the mixer node, 0 if off
	float noiseGain = 0.f;
	float (*preFilter)(void* ctx, float x) = nullptr;  // (lot 0812) ModelD.hpp's Inputs
	void* preCtx = nullptr;
	bool pinkAudio = false;    // the WHITE / PINK switch
	float extGain = 0.f;       // taper of EXTERNAL INPUT VOLUME
	bool extOn = false;
	float ext = 0.f;           // the EXT. SIGNAL jack, Rack volts
	float cutoffOct = 0.f;     // octaves from 440 Hz, modulation excepted
	bool filterMod = false;
	float k = 0.f;             // feedback of the ladder
	float modOsc = 0.f;        // gain of oscillator 3 through MODULATION MIX
	float modNoise = 0.f;      // gain of the noise through it
	float wheel = 0.f;         // fraction of the amplifier the wheel gives
	float amp = 0.f;           // gain of the two amplifier stages
	float a440 = 0.f;          // volts of the reference tone
};

struct Voice {
	Oscillator osc[3];
	Noise noise;
	Ladder ladder;
	float rate = 192000.f, sampleTime = 1.f / 192000.f;
	float inHp = 0.f, inHpCoef = 0.f;
	float outHp = 0.f, outHpCoef = 0.f;
	float osc3Out = 0.f;
	float a440Phase = 0.f;
	// Taps, read-only on the signal path, at the rate of the voice: the three
	// oscillators and the noise before the mixer (volts of the circuit), the
	// mixer node after C605 (volts at the base of Q603) and the filter before
	// the amplifier (Rack volts).
	float tapOsc[3] = {}, tapNoise = 0.f, tapMixer = 0.f, tapFilter = 0.f;
	float preampPeak = 0.f;  // for the OVERLOAD lamp
	float maxCutoff = 19000.f;

	void setSampleRate(float sr) {
		rate = sr;
		sampleTime = 1.f / sr;
		noise.setSampleRate(sr);
		inHpCoef = 1.f - std::exp(-2.f * kPi * kInputHighpassHz / sr);
		outHpCoef = 1.f - std::exp(-2.f * kPi * kOutputHighpassHz / sr);
		maxCutoff = std::min(kCutoffMaxHz, Ladder::kMaxCutoffPerRate * sr);
		reset();
	}

	void reset() {
		ladder.reset();
		noise.reset();
		inHp = outHp = osc3Out = preampPeak = 0.f;
	}

	/** One sample, in Rack volts, before the VOLUME knobs. */
	float process(const VoiceControls& c) {
		noise.process();

		// Modulation: what the wheel passes on, in volts. The amplifier
		// inverts: the rectangle of oscillator 3, which sits between 0 and
		// -3.5 V, pushes the pitch up.
		float mod = 0.f;
		if (c.wheel > 0.f) {
			float modNoise = c.pinkAudio ? noise.red : noise.pink;
			mod = -(c.modOsc * osc3Out + c.modNoise * modNoise) * c.wheel;
		}
		float bend = mod != 0.f ? std::exp2(mod) : 1.f;

		// Oscillators, into the mixer node.
		float node = 0.f;
		for (int i = 0; i < 3; i++) {
			float f = kFreqC4 * std::exp2(c.pitch[i]);
			if (c.modulated[i])
				f *= bend;
			float v = osc[i].process(f * sampleTime, c.wave[i], i == 2);
			if (i == 2)
				osc3Out = v;
			tapOsc[i] = v;
			node += v * c.oscGain[i];
		}
		tapNoise = c.pinkAudio ? noise.pink : noise.white;
		node += (c.pinkAudio ? noise.pink : noise.white) * c.noiseGain;

		// External input: the pot, the preamplifier and its lamp.
		if (c.ext != 0.f || preampPeak > 1e-6f) {
			float pre = clampf(c.ext / kRackVolts * c.extGain * kPreampGain, -kPreampClip, kPreampClip);
			float level = std::fabs(pre);
			if (level > preampPeak)
				preampPeak = level;
			else
				preampPeak -= preampPeak * sampleTime / kOverloadHold;
			if (c.extOn)
				node += pre * kNodeOhm / (kOscMixOhm + kNodeOhm);
		}

		// C605. The transistors of the input pair add their own hiss, a few
		// microvolts (est.): without it nothing would start the oscillation
		// of a filter that is fed nothing.
		inHp += inHpCoef * (node - inHp);
		tapMixer = node - inHp;
		float fed = node - inHp;
		if (c.preFilter)
			fed = kPreFilterVolts * c.preFilter(c.preCtx, fed * (1.f / kPreFilterVolts));
		float x = (fed + kInputHiss * noise.white) / kTwoVt;

		// Ladder.
		float oct = c.cutoffOct;
		if (c.filterMod)
			oct += mod * kFilterModOctPerVolt;
		float fc = clampf(kCutoffRefHz * std::exp2(clampf(oct, -12.f, 12.f)), kCutoffMinHz, maxCutoff);
		float y = ladder.process(x, c.k, 2.f * kPi * fc * sampleTime);

		// C607, C608, then the amplifier.
		outHp += outHpCoef * (y - outHp);
		tapFilter = (y - outHp) * kOutputGain;
		float out = (y - outHp) * kOutputGain * c.amp;

		if (c.a440 > 0.f) {
			a440Phase += 440.f * sampleTime;
			if (a440Phase >= 1.f)
				a440Phase -= 1.f;
			out += c.a440 * std::sin(2.f * kPi * a440Phase);
		}
		// The output stage runs out of supply: straight up to kOutputKnee,
		// rounded from there to kOutputClip.
		float level = std::fabs(out);
		if (level > kOutputKnee) {
			float room = kOutputClip - kOutputKnee;
			level = kOutputKnee + room * tanhFast((level - kOutputKnee) / room);
			out = out < 0.f ? -level : level;
		}
		return out;
	}

	bool overload() const {
		return preampPeak > kOverloadVolts;
	}
};

}  // namespace modeld
