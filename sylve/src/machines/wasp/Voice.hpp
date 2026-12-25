// What makes and steers the sound of the Wasp around its filter: the note
// dividers and the two phase-locked loops of the oscillators, the sawtooth and
// pulse generators, the noise register, the control oscillator, the two
// envelope generators and the filter controller. Free of <rack.hpp>.
//
// Sources: see Circuit.hpp.
#pragma once
#include "Circuit.hpp"

namespace wasp {

// --- Potentiometers [Sch] --------------------------------------------------------
// The drawings give the law of each pot, "LIN" or "LOG". The usual log law has
// 15 % of the resistance at half travel; that figure and the smooth curve
// through it are (est.) (as in TAURUS/src/dsp/Voice.hpp).
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

/** Fraction of the track of a log pot between its low end and the wiper. */
inline float taperLog(float x) {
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

// Three knobs of the Wasp carry a switch at the end of their travel: turned
// "to the left until it clicks" [Manual p.5] they open it (REPEAT on the two
// envelope generators, POWER OFF on VOLUME). Here the bottom of the travel of
// the Rack knob is the click, and the rest is the pot.
static constexpr float kClick = 0.06f;
inline bool clicked(float knob) {
	return knob < kClick;
}
/** Position of the pot, 0 to 1, for a knob with a click. */
inline float afterClick(float knob) {
	return clampf((knob - kClick) / (1.f - kClick), 0.f, 1.f);
}

// --- LM3900 [3900] -----------------------------------------------------------------
// A current-differencing amplifier: each input is a base-emitter junction to
// ground, about 0.55 V, and the output moves until the current into the
// inverting input equals the one into the other. On 5 V its output swings
// from 0.15 V to about 4.2 V: "variable typically between 0.3 and 4.2 volts"
// [Test 30], "+4.1 to +4.3" at the top of a clipped sawtooth [Test 13].
static constexpr float kNortonVolts = 0.55f;
static constexpr float kNortonLow = 0.15f, kNortonHigh = 4.2f;
static constexpr float kNortonDrive = 5.f - kNortonVolts;  // across a resistor from the supply
static constexpr float kNortonBias = 30e-9f;               // inverting input, typical [3900]

// --- Keyboard and note dividers [Test 10, 11; Sch "Note dividers", IC25, IC26] ----
// Twenty-five keys, C to C. The keyboard code is one of twelve notes and one
// of three octaves; the note programs an eight-bit down counter (40103) that
// divides the master oscillator, the octave chooses that oscillator or its
// half or quarter (4013, 4052). The table of [Test 11] gives the number at
// the inputs of the counter for each note, from the top C down: 7A 81 89 91
// 9A A3 AD B7 C2 CE DA E7 (its "8A" for A sharp is a slip: the bits printed
// beside it are 10001001). A 40103 preset synchronously counts that number
// plus one [40103]: 123 130 138 146 155 164 174 184 195 207 219 232, each the
// nearest whole number to 123 x 2^(n/12). That rounding is the tuning of the
// Wasp: no note but A (the one PR3 is set on, "to A440 using a tuning fork"
// [Test 70]) is exactly in tune.
static constexpr int kKeys = 25;
// By pitch class, C to B. The C is the "top C" of its group of twelve.
static constexpr int kDivide[12] = {123, 232, 219, 207, 195, 184, 174, 164, 155, 146, 138, 130};
// Semitones from the A of the same group.
static constexpr int kFromA[12] = {3, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2};

/** Frequency of a note of the Wasp over what equal temperament asks, the A
being in tune: within 4.4 cents, flat for most notes. */
inline double dividerError(int pitchClass) {
	int pc = ((pitchClass % 12) + 12) % 12;
	return (double) kDivide[9] / kDivide[pc] / std::exp2(kFromA[pc] / 12.);
}

// The divided frequency for the middle C of the keyboard: the top C comes out
// of the dividers at "approx 2 kHz" [Test 11], which is C7 (2093 Hz) when the
// A below it is 440 Hz on the 8' range [Test 70]: the keyboard is C3 to C5 on
// 8', and the phase-locked loops run from 523 Hz to 2093 Hz.
static constexpr double kMiddleHz = 4. * kFreqC4;
// Footages: 32', 16', 8', 4', 2' [Manual p.3]. A seven-stage counter (4024)
// divides the output of the loop; the switch takes its 16th, 8th, 4th, half,
// or the loop itself [Sch S1, S3].
static constexpr int kFootages = 5;

// --- Bend, tune, pitch modulation [Sch "Master oscillators"; Tech] -------------------
// The two master oscillators are 555 timers near 250 kHz [Test 11] whose
// control pins are moved together by one inverter (IC11 pins 11-10) that sums
// the BEND pot, the TUNE preset and the control oscillator.
// BEND (VR1 50k linear across the supply): its wiper, held by R1-R2 (10k +
// 10k), reaches a second divider R3-R4 through two diodes head to tail, D1 and
// D2, which do not conduct until the wiper is half a volt away from the
// middle: "approximately one tone up or down with 90 degrees centre dead
// band" [Tech].
static constexpr double kBendPot = 50e3, kBendDivider = 5e3;
static constexpr float kTone = 0.122462f;  // 2^(2/12) - 1

/** Voltage that BEND puts on the second divider, from the middle of the
supply: 0 in the dead band, +/-1.96 V at the ends. */
inline double bendVolts(double knob) {
	double x = clampd(knob, 0., 1.);
	double rp = kBendPot * x * (1. - x);
	double open = (kVdd * x * kBendDivider + 0.5 * kVdd * rp) / (kBendDivider + rp) - 0.5 * kVdd;
	double rs = rp * kBendDivider / (rp + kBendDivider) + kBendDivider;
	// Across the diodes: d + i(d) rs = open.
	double sign = open < 0. ? -1. : 1., target = std::fabs(open), lo = 0., hi = target, slope;
	for (int i = 0; i < 50; i++) {
		double mid = 0.5 * (lo + hi);
		if (mid + diodePair(mid, slope) * rs < target)
			lo = mid;
		else
			hi = mid;
	}
	return sign * diodePair(0.5 * (lo + hi), slope) * kBendDivider;
}
static const double kBendFull = bendVolts(1.);

/** What BEND adds to the frequency of both oscillators, as a fraction: one
tone at each end [Tech]. The master oscillators are moved by a voltage on
their control pins, in hertz rather than in octaves. */
inline float bendOf(float knob) {
	return kTone * (float) (bendVolts(knob) / kBendFull);
}

// PITCH, oscillator 2 [Sch VR12 5k linear, R9 4.7k, C1 330 pF]: the pot is the
// discharge resistor of the second 555, so that the period of oscillator 2
// grows in a straight line as it is turned down. "From about 1 octave below to
// slightly above OSC1" [Test 38], "over more than one octave, encompassing
// oscillator 1 pitch" [Tech]: twice the period of oscillator 1 at one end,
// and two semitones above it at the other (est.: the propagation delays of a
// 555 at 250 kHz are not on the drawing).
static constexpr float kPitchTop = 0.890899f;  // 2^(-2/12): period at the top of the travel
/** Frequency of oscillator 2 over that of oscillator 1. */
inline float pitchRatio(float knob) {
	return 1.f / (kPitchTop + (2.f - kPitchTop) * (1.f - clampf(knob, 0.f, 1.f)));
}
/** Where PITCH is in unison with oscillator 1. */
static constexpr float kPitchUnison = 1.f - (1.f - kPitchTop) / (2.f - kPitchTop);

// --- Glide: the phase-locked loops [Sch "Glide circuit", IC7, IC14; Test 11, 39] ----
// Each oscillator is the voltage-controlled oscillator of a 4046, locked on
// the divided frequency by its second phase comparator. The comparator
// reaches the control pin through the GLIDE pot (VR11, two 1 M log tracks)
// and R47 10k; C17 2.2 uF and R49 10k go from that pin to ground. With GLIDE
// at zero the loop takes a few tens of milliseconds over two octaves; turned
// up, C17 charges through a megohm: "up to 3 second sweep over two octaves"
// [Tech]. The pitch therefore moves at a nearly constant number of hertz per
// second, faster going down than up, and settles with a small swing.
// The oscillator of the loop "will remain at about 3 kHz" when the comparator
// holds its control pin at the supply [Test 11]; it starts a threshold above
// ground (1.1 V, est.) and is linear in between.
static constexpr double kVcoMaxHz = 3000., kVcoStartVolts = 1.1;
static constexpr double kVcoHzPerVolt = kVcoMaxHz / (kVdd - kVcoStartVolts);
static constexpr double kLoopCap = 2.2e-6, kLoopZero = 10e3;
static constexpr double kGlideSeries = 10e3 + 1e3;  // R47, and the output of the comparator (est.)
static constexpr double kGlidePot = 1e6;
// "The tuning of the two oscillators is offset during the glide" [Manual p.3]:
// the two tracks and the two capacitors are not alike. Oscillator 2 is given
// 8 % more (est.).
static constexpr double kGlideMismatch = 1.08;

struct Loop {
	double reference = 0., vco = 0.;  // phases, in cycles
	int comparator = 0;               // +1 pulling up, -1 pulling down
	double volts = kVcoStartVolts + kMiddleHz / kVcoHzPerVolt;  // on C17
	double hz = kMiddleHz;            // of the oscillator, over the last step

	void reset(double frequency) {
		reference = vco = 0.;
		comparator = 0;
		volts = kVcoStartVolts + std::min(frequency, kVcoMaxHz * 0.98) / kVcoHzPerVolt;
		hz = frequency;
	}

	/** The loop moved by a number of octaves (a counter stage more or less
	after it): its oscillator and what it locks on are both shifted. */
	void shift(int octaves) {
		double factor = std::exp2((double) octaves);
		volts = clampd(kVcoStartVolts + (volts - kVcoStartVolts) * factor, 0., kVdd);
		reference *= factor;
		vco *= factor;
		reference -= std::floor(reference);
		vco -= std::floor(vco);
	}

	/** One step of `dt` seconds on a frequency `target`; `ohm` is what lies
	between the comparator and the control pin. Returns the cycles of the
	oscillator over the step. Every edge of the two signals is placed inside
	the step, and the comparator is the three-state one of the 4046: up from
	an edge of the divided frequency, down from an edge of the oscillator. */
	double process(double target, double ohm, double cap, double dt) {
		double left = dt, cycles = 0.;
		for (int guard = 0; guard < 16 && left > 0.; guard++) {
			double amps = 0.;
			if (comparator > 0)
				amps = (kVdd - volts) / (ohm + kLoopZero);
			else if (comparator < 0)
				amps = -volts / (ohm + kLoopZero);
			double pin = volts + amps * kLoopZero;
			double f = kVcoHzPerVolt * std::max(pin - kVcoStartVolts, 0.);
			double tr = target > 0. ? (1. - reference) / target : 1e9;
			double tv = f > 0. ? (1. - vco) / f : 1e9;
			// What comes first: the end of the step, an edge of the divided
			// frequency, or an edge of the oscillator.
			double t = left;
			int edge = 0;
			if (tr <= t) {
				t = tr;
				edge = 1;
			}
			if (tv < t) {
				t = tv;
				edge = 2;
			}
			t = std::max(t, 0.);
			volts += amps * t / cap;
			reference += target * t;
			vco += f * t;
			cycles += f * t;
			left -= t;
			if (edge == 1) {
				reference = 0.;
				comparator = comparator < 0 ? 0 : 1;
			}
			else if (edge == 2) {
				vco = 0.;
				comparator = comparator > 0 ? 0 : -1;
			}
		}
		volts = clampd(volts, 0., kVdd);
		hz = cycles / dt;
		return cycles;
	}
};

// --- Sawtooth and pulse generators [Sch "Sawtooth generators", "Pulse generator"] ----
// The output of each loop also clocks a monostable (4013, 33k and 1000 pF, 25
// to 30 us [Test 13]) whose pulses, averaged by an LM3900 with 1 M and 0.01 uF,
// make the KEYBOARD VOLTAGE: "about +1.40 volts for the lowest key to about
// +3.30 volts for the highest key, independent of footage" [Test 13], a
// voltage that rises in a straight line with the frequency of the loop.
static constexpr float kKeyVoltsLow = 1.40f, kKeyVoltsHigh = 3.30f;
static constexpr float kKeyVoltsSlope = (kKeyVoltsHigh - kKeyVoltsLow) / (float) (1.5 * kMiddleHz);
static constexpr float kKeyVoltsZero = kKeyVoltsLow - kKeyVoltsSlope * (float) (0.5 * kMiddleHz);
static constexpr float kKeyVoltsTau = 1e6f * 0.01e-6f;  // R58, C23
inline float keyVolts(float loopHz) {
	return std::min(kKeyVoltsZero + kKeyVoltsSlope * loopHz, kNortonHigh);
}
// That voltage, through the resistor the footage switch chooses (R42 to R46:
// 56k, 120k, 220k, 470k, 1 M for 2' to 32'), is the current that an LM3900
// integrates on C22 0.0068 uF: a rising sawtooth, which starts again when a
// second monostable (IC16, the same 25 us) closes a 4016 across the capacitor
// at each cycle of the chosen footage. Its foot is the input voltage of the
// LM3900, "+0.4 to +0.8"; its top "+3.0 to +3.5" on the highest key of 2' and
// "+4.1 to +4.3" on the lowest key of 32', where "there may be top clipping
// for up to 10 % of the period" [Test 13]. The resistors are not exactly an
// octave apart, so that each footage has its own height; a mirror gain of 0.9,
// the low end of [3900], puts the two measured tops within reach (est.).
static constexpr float kFootageOhm[kFootages] = {56e3f, 120e3f, 220e3f, 470e3f, 1e6f};  // 2' first
static constexpr float kSawCap = 0.0068e-6f;
static constexpr float kMirrorGain = 0.9f;
static constexpr float kResetSeconds = 25e-6f;
// Pulse, oscillator 1 only: the sawtooth, through C24 0.47 uF and an inverter
// of gain 1 (IC11, 220k and 220k on the hand-drawn sheet), meets a current
// from the supply through R50 100k and the WIDTH pot (VR2 2 M log) at the
// input of two inverters in a row, through R59 39k. The capacitor centres the
// sawtooth, so that with the pot at 2 M the pulse is half the cycle; with the
// pot at zero the 100k shifts the crossing by 0.92 V. "Adjustable from 10 % to
// 50 % duty cycle" [Tech]: with a sawtooth of 3.3 V the circuit as drawn stops
// near 22 %.
static constexpr float kPulseSeries = 39e3f, kPulseFixed = 100e3f, kPulsePot = 2e6f;
static constexpr float kPulseCouple = 0.47e-6f * 220e3f;  // C24, R60
static constexpr float kLogicHigh = 5.f;
// Oscillator 2 has no pulse generator: its "square" is the output of its
// footage divider, half the cycle [Sch S4, R99].

/** polyBLEP, the two-sample polynomial correction of a step (V. Valimaki and
A. Huovilainen, "Antialiasing oscillators in subtractive synthesis", IEEE
Signal Processing Magazine, 2007): what a step of +2 at phase 0 leaves on the
samples next to it. The steps of the sawtooth and of the pulses are corrected
with it at the rate of the voice, 176.4 kHz or more. */
inline float polyBlep(float t, float dt) {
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

struct Generator {
	double phase = 0.;
	// Set once per sample of the engine.
	float step = 0.f;       // cycles per step
	float rise = 3.f;       // volts the sawtooth would gain over a whole cycle
	float held = 0.f;       // part of the cycle the capacitor is held
	float pulseEnd = 0.5f;  // where the pulse falls
	// Outputs of the last step.
	float saw = kNortonVolts, pulse = 0.f;
	float mean = 2.2f;      // of the sawtooth, as C24 holds it

	/** Top of the sawtooth and its mean over a cycle. */
	float top() const {
		return std::min(kNortonVolts + rise * (1.f - held), kNortonHigh);
	}
	float cycleMean() const {
		float span = kNortonHigh - kNortonVolts, full = rise * (1.f - held);
		if (full <= span)
			return kNortonVolts + 0.5f * full * (1.f - held);
		float ramp = span / rise;
		return kNortonVolts + span * (0.5f * ramp + (1.f - held - ramp));
	}

	void process() {
		phase += step;
		if (phase >= 1.)
			phase -= std::floor(phase);
		float u = (float) phase;
		float naive = u < held ? kNortonVolts : std::min(kNortonVolts + rise * (u - held), kNortonHigh);
		saw = naive - 0.5f * (top() - kNortonVolts) * polyBlep(u, step);
		if (pulseEnd >= 1.f) {
			// The sawtooth never reaches the threshold: the output stays high.
			pulse = kLogicHigh;
			return;
		}
		float t = u - pulseEnd;
		if (t < 0.f)
			t += 1.f;
		pulse = (u < pulseEnd ? kLogicHigh : 0.f) + 0.5f * kLogicHigh * (polyBlep(u, step) - polyBlep(t, step));
	}
};

// --- Noise [Sch "Noise generator", IC33, IC34; Test 43] -----------------------------
// "Generated digitally using an 18-stage shift register with feedback": a
// 4006 whose four registers are in a row, fed by the exclusive-or of its
// stages 18, 17 and 4, inverted. Its clock is a division of the keyboard
// scanning clock (period 35 to 45 us [Test 7]): "a clock frequency of 5 kHz"
// [Test 43], taken here as the quarter of 25 kHz (est.). The noise is a
// two-level signal that changes at most 6250 times a second, far from white
// above a few kilohertz. The level pot is VR13 50k log, then R102 330k.
static constexpr float kNoiseClockHz = 6250.f;
static constexpr int kNoiseStages = 18;

struct NoiseRegister {
	uint32_t bits = 0;
	float phase = 0.f;

	void reset() {
		bits = 0;
		phase = 0.f;
	}
	/** Stage 17: the output. */
	bool out() const {
		return (bits >> 16) & 1u;
	}
	void clock() {
		uint32_t in = ~((bits >> 17) ^ (bits >> 16) ^ (bits >> 3)) & 1u;
		bits = ((bits << 1) | in) & ((1u << kNoiseStages) - 1u);
	}
	void process(float dt) {
		phase += kNoiseClockHz * dt;
		if (phase >= 1.f) {
			phase -= 1.f;
			clock();
		}
	}
};

// --- Control oscillator [Sch "L.F.O.", IC18, IC17; Test 15 to 19; Tech] ---------------
// An integrator (inverter, C36 0.47 uF) and a comparator made of two more
// inverters (R106 33k, R109 100k), which sends its square wave back to the
// integrator through R110 3.3k, the FREQ pot (VR3 2 M reverse log) and R105
// 3.3k. From the thresholds of the comparator a half cycle lasts 1.07 times
// the resistance times the capacitor (est. from the values): 0.5 Hz to 300 Hz.
// "1 Hz to 100 Hz approx" [Tech]; "exceeds 100 Hz", "a minimum of typically
// one sweep per 3 seconds" [Test 18, 48].
static constexpr float kLfoCap = 0.47e-6f, kLfoSeries = 3.3e3f, kLfoPot = 2e6f;
static constexpr float kLfoHalf = 1.07f;
/** Half a cycle of the control oscillator, seconds. */
inline float lfoHalfSeconds(float knob) {
	return kLfoHalf * (kLfoSeries + kLfoPot * taperLog(1.f - knob)) * kLfoCap;
}
// The six positions of its switch [Manual p.4]. What reaches the filter and
// the oscillators comes out of one more inverter (IC18 pins 5-6); the levels
// are those of [Test 15 to 17]: the "sinewave" is a triangle between 1.8 V and
// 3.7 V (the test sheet draws it so, and puts the word in quotes), the square
// has the same height, the sawtooths and the sampled noise reach 1.3 V and
// 3.9 V, the noise 2.1 V and 3.5 V.
enum LfoWave { LFO_SINE, LFO_RISING, LFO_FALLING, LFO_SQUARE, LFO_NOISE, LFO_RANDOM, LFO_WAVES };
static constexpr float kLfoCentre = 2.75f, kLfoSwing = 0.95f, kLfoNoise = 0.7f;
static constexpr float kLfoWideCentre = 2.6f, kLfoWide = 1.3f;
/** The middle of each waveform, which is what the pitch is modulated around. */
inline float lfoCentre(int wave) {
	return wave == LFO_RISING || wave == LFO_FALLING || wave == LFO_RANDOM ? kLfoWideCentre : kLfoCentre;
}
// Sawtooth: a diode (D5 or D6) shunts the FREQ pot in one direction, and the
// integrator comes back through the two 3.3k alone, in about 3 ms (est.).
// Random: D7 shunts everything, the return is a pulse of a fraction of a
// millisecond (0.3 ms, est.) during which two gates of a 4016 let an inverter
// follow the noise through R101 47k, with R103 33k and C37 1000 pF from its
// output to its input; it then holds. In 33 us it has taken the level of the
// last bit of the noise: the "random" of the Wasp is mostly one of two
// voltages, with something in between when the bit has just changed.
static constexpr float kLfoFlyback = 3e-3f, kLfoSample = 0.3e-3f;
static constexpr float kHoldTau = 33e3f * 1000e-12f;

struct ControlOscillator {
	float ramp = 0.f;    // the integrator, 0 to 1
	bool rising = true;
	float held = 0.f;    // sampled noise, -1 to 1
	float out = kLfoCentre;

	void reset() {
		ramp = 0.f;
		rising = true;
		held = 0.f;
	}

	float process(int wave, float half, bool noise, float dt) {
		float up = half, down = half;
		if (wave == LFO_RISING)
			down = std::min(kLfoFlyback, half);
		else if (wave == LFO_FALLING)
			up = std::min(kLfoFlyback, half);
		else if (wave == LFO_RANDOM)
			down = std::min(kLfoSample, half);
		if (rising) {
			ramp += dt / up;
			if (ramp >= 1.f) {
				ramp = 1.f;
				rising = false;
			}
		}
		else {
			ramp -= dt / down;
			if (ramp <= 0.f) {
				ramp = 0.f;
				rising = true;
			}
		}
		if (wave == LFO_RANDOM && !rising)
			held += ((noise ? 1.f : -1.f) - held) * (1.f - std::exp(-dt / kHoldTau));
		switch (wave) {
			case LFO_SINE: out = kLfoCentre + kLfoSwing * (2.f * ramp - 1.f); break;
			case LFO_RISING:
			case LFO_FALLING: out = kLfoWideCentre + kLfoWide * (2.f * ramp - 1.f); break;
			case LFO_SQUARE: out = kLfoCentre + (rising ? kLfoSwing : -kLfoSwing); break;
			case LFO_NOISE: out = kLfoCentre + (noise ? kLfoNoise : -kLfoNoise); break;
			default: out = kLfoWideCentre + kLfoWide * held; break;
		}
		return out;
	}
};

// PITCH MOD [Sch VR4 50k linear, R102 680 ohm, R108 47k, IC11 pins 9-8]: the
// gain of an inverter, from 680/47k to (50k + 680)/47k. "Pitch of oscillators
// 1 and 2 can be modulated by approx. +/-1 tone" [Tech], for the triangle. The
// 680 ohm leave 1.3 % of that with the knob at zero, 3 cents each way. ("There
// is some bleed through of LFO modulation in the VCO when the modulation
// control is at minimum" [Brown], who traced what he heard to the supply of a
// 4016; the part that R102 leaves is the only one modelled, and only with
// TUNING on WASP.)
static constexpr float kPitchModPot = 50e3f, kPitchModSeries = 680.f;
/** Fraction of the full pitch modulation for a position of the knob. */
inline float pitchModOf(float knob, bool residue) {
	float ohm = kPitchModPot * clampf(knob, 0.f, 1.f) + (residue ? kPitchModSeries : 0.f);
	return ohm / (kPitchModPot + kPitchModSeries);
}

// --- VCA envelope generator [Sch "V.C.A. envelope generator"; Test 20 to 24; Tech] -----
// An LM3900 with C25 2.2 uF from its output to its inverting input. A flip-
// flop (IC20) set by the key starts the attack: 5 V through ATTACK (VR7 2 M
// log) and R74 3.3k into the other input, a straight rise, which ends when
// the output crosses the threshold of an inverter (2.65 V): "linear attack
// rate variable from 3 mSec. to 2 Sec." [Tech]. The decay is DECAY (VR8 2 M
// log) and R76 1k from the output back to the inverting input: an exponential
// toward the input voltage of the amplifier. "+0.6 to +0.8" at the bottom and
// "+2.6 to +2.8" at the top [Test 20].
static constexpr float kEnvCap = 2.2e-6f;
static constexpr float kAttackSeries = 3.3e3f, kDecaySeries = 1e3f, kEnvPot = 2e6f;
static const float kEnvPeak = (float) inverterBias();
// SUSTAIN LEVEL (VR9 50k linear, R85 10k to ground, R84 33k and R83 1 M at the
// base of Tr3): while the key is held, the decay stops where the voltage at
// the wiper has fallen to what keeps Tr3 just conducting (0.44 V, est. from
// those values), and a gate of the 4016 feeds the amplifier through R115 10k
// to hold it there. With the knob down the wiper is on the output and the
// note decays fully; turned up it sees a sixth of it, and the level held is
// the peak: "the maximum sustained level must just exceed the peak level"
// [Test 23].
static constexpr float kSustainWiper = 0.44f;
static constexpr float kSustainPot = 50e3f, kSustainFoot = 10e3f;
/** Voltage held while the key is down, for a position of the pot. */
inline float sustainVolts(float pot) {
	return kSustainWiper * (kSustainPot + kSustainFoot) / (kSustainFoot + kSustainPot * (1.f - clampf(pot, 0.f, 1.f)));
}
static constexpr float kSustainRate = kNortonDrive / (10e3f * kEnvCap);  // R115
// REPEAT (the switch of VR9, open): when the output has fallen under about
// 0.7 V with the key still held, Tr4 sets the flip-flop again: "continuous
// attack/decay cycles while the keyboard is being touched" [Tech].
static constexpr float kRepeatVolts = 0.7f;
// To the VCA [Sch R38 10k, R37 18k, IC6 pin 5]: the bias pin of the CA3080 is
// a junction to ground (0.6 V at 100 uA, est.), fed by 10k from the envelope
// and bled by 18k. Under about a volt nothing is left for the amplifier: the
// first fifth of an attack is silent, and a decay reaches silence in a time
// and a half of its time constant.
static constexpr float kVcaFeed = 10e3f, kVcaBleed = 18e3f;
static constexpr float kBiasPinVolts = 0.6f, kBiasPinAmps = 100e-6f;

/** Bias current of the VCA for an envelope voltage. */
inline float vcaAmps(float volts) {
	// (v - p) / 10k - p / 18k = i, with p = 0.6 + Vt ln(i / 100 uA).
	double lo = 1e-13, hi = 1e-3;
	for (int n = 0; n < 60; n++) {
		double mid = std::sqrt(lo * hi);
		double pin = kBiasPinVolts + kVt * std::log(mid / kBiasPinAmps);
		if ((volts - pin) / kVcaFeed - pin / kVcaBleed > mid)
			lo = mid;
		else
			hi = mid;
	}
	return (float) std::sqrt(lo * hi);
}

/** vcaAmps as a table, from 0 V to 5 V. */
struct VcaLaw {
	static constexpr int kSize = 1024;
	float amps[kSize + 1];
	VcaLaw() {
		for (int i = 0; i <= kSize; i++)
			amps[i] = vcaAmps(5.f * i / kSize);
	}
	float get(float volts) const {
		float x = clampf(volts, 0.f, 5.f) * (kSize / 5.f);
		int i = std::min((int) x, kSize - 1);
		return amps[i] + (amps[i + 1] - amps[i]) * (x - i);
	}
};

struct VcaEnvelope {
	float volts = kNortonVolts;
	bool attack = false, gateWas = false;
	bool fired = false;  // the flip-flop was set during the last step

	void reset() {
		volts = kNortonVolts;
		attack = gateWas = fired = false;
	}

	/** `attackOhm` and `decayOhm` are the pots with their series resistors,
	`sustain` the voltage held (0 with REPEAT). */
	float process(bool gate, bool repeat, float sustain, float attackOhm, float decayOhm, float dt) {
		fired = false;
		if (gate && !gateWas)
			fired = true;
		if (repeat && gate && !attack && volts < kRepeatVolts)
			fired = true;
		gateWas = gate;
		if (fired)
			attack = true;
		if (!gate)
			attack = false;
		float left = dt;
		if (attack) {
			// The attack ends where the output crosses the threshold, inside
			// the step: the peak is the same whatever the note started from.
			float rate = kNortonDrive / (attackOhm * kEnvCap);
			if (volts + rate * left < kEnvPeak) {
				volts += rate * left;
				return volts;
			}
			left -= std::max(kEnvPeak - volts, 0.f) / rate;
			volts = kEnvPeak;
			attack = false;
		}
		if (gate && !repeat && volts <= sustain)
			volts = std::min(volts + kSustainRate * left, sustain);
		else {
			float amps = (volts - kNortonVolts) / decayOhm - kNortonBias;
			volts -= amps / kEnvCap * left;
			if (gate && !repeat)
				volts = std::max(volts, sustain);
		}
		volts = clampf(volts, kNortonVolts, kNortonHigh);
		return volts;
	}
};

// --- Control envelope generator [Sch "Control (filter) envelope generator";
//     Test 25 to 28; Tech] ---------------------------------------------------------
// "A simpler version of the VCA envelope generator": an LM3900 with C26 4.7 uF,
// a flip-flop clocked by the flip-flop of the VCA envelope, straight slopes
// both ways (5 V through ATTACK 2 or DECAY 2, each a 2 M log pot and 3.3k):
// "linear attack and decay rates separately adjustable from 15 mSec. to 6
// Sec." [Tech]. It rises to the reset threshold of its flip-flop and comes
// back to the bottom of the swing of the amplifier, whatever the key does:
// "+2.6 to +2.8" and "+0.2 to +0.4" [Test 25].
static constexpr float kCtrlCap = 4.7e-6f, kCtrlSeries = 3.3e3f;
static constexpr float kCtrlFloor = 0.2f, kCtrlSet = 0.3f;
// DELAY (VR18 2 M log, C38 0.47 uF): the flip-flop charges the capacitor
// through the pot, and the attack starts when it has reached the threshold of
// a 4016 gate, half the supply: "via delay adjustable up to 1 Sec." [Tech].
static constexpr float kDelayCap = 0.47e-6f, kDelayPot = 2e6f, kDelayRest = 1e3f;
// REPEAT (the switch of VR18, open): Tr5 sets the flip-flop whenever the
// output is at the bottom: "continuous attack/decay cycles" [Tech], key or no
// key: a second, slow control oscillator.
// Output to the filter controller [Sch R114 56k, R69 560k to the supply].
static constexpr float kCtrlOutOhm = 56e3f, kCtrlPullOhm = 560e3f;
static constexpr float kCtrlSourceOhm = 1.f / (1.f / kCtrlOutOhm + 1.f / kCtrlPullOhm);

struct ControlEnvelope {
	float volts = kCtrlFloor, delay = 0.f;
	bool set = false;

	void reset() {
		volts = kCtrlFloor;
		delay = 0.f;
		set = false;
	}

	float process(bool trigger, bool repeat, float delayOhm, float attackOhm, float decayOhm, float dt) {
		if (trigger || (repeat && volts < kCtrlSet))
			set = true;
		float left = dt;
		if (set) {
			delay += ((float) kVdd - delay) * (1.f - std::exp(-dt / (delayOhm * kDelayCap)));
			if (delay < 0.5f * (float) kVdd)
				return volts;
			// As for the VCA envelope, the top is reached inside the step.
			float rate = kNortonDrive / (attackOhm * kCtrlCap);
			if (volts + rate * left < kEnvPeak) {
				volts += rate * left;
				return volts;
			}
			left -= std::max(kEnvPeak - volts, 0.f) / rate;
			volts = kEnvPeak;
			set = false;
			delay = 0.f;
		}
		volts = std::max(volts - kNortonDrive / (decayOhm * kCtrlCap) * left, kCtrlFloor);
		return volts;
	}

	/** What the filter controller sees. */
	float out() const {
		return volts + ((float) kVdd - volts) * kCtrlOutOhm / (kCtrlOutOhm + kCtrlPullOhm);
	}
};

// --- Filter controller [Sch "Filter controller", IC12, Tr1, Tr2; Test 29, 30; Tech] ----
// Three 1 M linear pots, FREQ (VR5), the control oscillator amount (VR14) and
// the control envelope amount (VR15), each with its wiper fed and its two ends
// on the two inputs of an LM3900 (R73 100k from output to input): a pot at
// half travel gives as much to each input and nothing comes out; turned
// either way it moves the output up or down, "continuously variable control
// from +Ve to -Ve" [Tech], and faster near the ends than near the middle.
static constexpr float kCtrlFeedback = 100e3f, kCtrlPot = 1e6f;
static constexpr float kFreqFeed = 150e3f;                       // R70, from the supply
static constexpr float kLfoEnd = 47e3f, kLfoPull = 56e3f;        // R65, R66; R67, R68
static constexpr float kCtrlRest = kNortonDrive / 220e3f;        // R71: 2 V at the output
/** Difference of the currents a pot sends to the two inputs, for one volt
between its wiper and the inputs: `source` is what feeds the wiper. */
inline float balance(float knob, float source) {
	float x = clampf(knob, 0.f, 1.f);
	return (2.f * x - 1.f) / (source + x * (1.f - x) * kCtrlPot);
}
// Its output (0.3 V to 4.2 V [Test 30]) unbalances a pair of transistors, Tr2
// and Tr1 (R77 22k, R78 1k, and R79-R80, 3.3k + 3.3k): 1/24.65 of what it has
// left 2.5 V by lies between their bases. A second LM3900 holds the current of
// Tr2 at what the KEYBOARD VOLTAGE sends through R141 5.6k and R72 12k, and the
// current of Tr1, shared by R21 and R22 (4.7k each) between the two CA3080 of
// the filter, is that current times e^(dV/Vt): the knobs act in octaves, 18 mV
// each, and the keyboard in hertz. "Turnover frequency is also proportionally
// controlled by keyboard" [Tech].
static constexpr float kPairDivider = 22e3f + 1e3f + 1.65e3f;
static constexpr float kPairVolts = 1e3f / kPairDivider;
static constexpr float kPairRest = 2.5f;
static constexpr float kKeyOhm = 5.6e3f + 12e3f;
static constexpr float kKeyTau = 0.47e-6f / (1.f / 5.6e3f + 1.f / 12e3f);  // C48
// The collector of Tr1 cannot rise past about 3.4 V ("3.3 - 3.5 volts with the
// control on" [Test 29]): 585 uA in each CA3080 at most, which is 15 kHz.
static constexpr float kFilterAmpsMax = (3.4f - 0.65f) / 4.7e3f;
static constexpr float kOctaveVolts = (float) kVt * 0.693147181f;

}  // namespace wasp
