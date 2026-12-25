// The whole instrument: the microcomputer, the common analog board (LFO,
// WHEEL-MOD, master summers, glide), the five voices, the noise source, the
// voice summer and the volume VCA, wired as in the Prophet-5. Free of
// <rack.hpp> (see tests/ and tools/render.cpp). Sources: see Voice.hpp.
//
// Which revision 3: the voice board is the same for 3.0, 3.1 and 3.2. The
// common analog board is taken from the 3.2 sheet (SD354) where it differs
// from 3.0 (SD334): the PITCH wheel summer has 24.9k of feedback instead of
// 100k, and the MOD wheel commands an amplifier instead of dividing the
// modulation itself. The two manuals describe a wheel that bends "about a
// 5th" [Manual 1-4], "at least a fifth" [Tech 4-4]: with any one travel of the
// wheel the 100k of the 3.0 sheet would give four times that.
#pragma once
#include "Cpu.hpp"

namespace prophet5 {

// --- LFO [Tech 2-4, SD334, CEM3340] ----------------------------------------------
// U376, an eleventh CEM3340, with C382 0.1 uF and R3138 2.21M of reference:
// 3 I / (2 Vcc C) = 6.8 Hz at the reference current. Its control input gets
// R3135 487k from +15 V, 31 uA, and LFO FREQ CV through R3136 110k, 0 to 91
// uA. The generator is exp(-22 (Rs / Rt) (1 - Ic Rz / 3.0)) of the reference
// [CEM3340, page 3]: at the reference for 3.0 / Rz = 100 uA (Rz R3107 30.1k),
// 7.12 time constants below it with no current (Rs R3137 1.82k, Rt R3108
// 5.62k). 0.049 Hz at 0 and 33 Hz at 10 ("from approximately 0.04 Hz (or, 1
// cycle every 25 seconds) to 20 Hz" [Manual 2-9]: the resistors give more at
// the top).
static constexpr float kLfoHzRef = 3.f * (15.f / 2.21e6f) / (2.f * 15.f * 0.1e-6f);
static constexpr float kLfoDepth = 22.f * 1.82f / 5.62f;
static constexpr float kLfoPivotAmps = 3.f / 30.1e3f;
/** Frequency of the LFO for LFO FREQ CV. */
inline float lfoHz(float volts) {
	float amps = 15.f / 487e3f + clampf(volts, 0.f, kDacVolts) / 110e3f;
	return kLfoHzRef * std::exp(-kLfoDepth * (1.f - amps / kLfoPivotAmps));
}
/** The same for a position of its knob. */
inline float lfoKnobHz(float knob) {
	return lfoHz(potVolts(knob));
}
// "Its pulse width is fixed at 50% (square wave)": R3110 10k and R3111 2k from
// +15 V, 2.5 V on pin 5. The three shapes go to one input of an OTA (330
// ohms, R3140): the sawtooth and the triangle through 160k (R3133, R3131), the
// pulse through 200k (R3132). The triangle is centred first, like that of
// oscillator B, on a reference written 4.97 V on the sheet.
static constexpr float kLfoSawIn = kSawVolts * kOtaIn / 160330.f;
static constexpr float kLfoPulseIn = kPulseVolts * kOtaIn / 200330.f;
static constexpr float kLfoTriInPerVolt = kOtaIn / 160330.f;
static constexpr float kLfoTriRef = 4.97f;

struct Lfo {
	double phase = 0.0;       // in double: at 0.05 Hz a sample is a millionth of a cycle
	float volts = -1.f, hz = 0.f;

	void reset() {
		phase = 0.0;
	}
	void process(float newVolts, float dt) {
		if (newVolts != volts) {
			volts = newVolts;
			hz = lfoHz(volts);
		}
		phase += (double) hz * dt;
		if (phase >= 1.0)
			phase -= std::floor(phase);
	}
	/** Volts at the input of its OTA for the three SHAPE switches. */
	float in(bool sawOn, bool triOn, bool squareOn) const {
		float saw = (float) phase;
		float tri = saw < 0.5f ? 2.f * saw : 2.f - 2.f * saw;
		return (sawOn ? kLfoSawIn * saw : 0.f)
			+ (triOn ? kLfoTriInPerVolt * (2.f * kTriVolts * tri - kLfoTriRef) : 0.f)
			+ (squareOn && saw < 0.5f ? kLfoPulseIn : 0.f);
	}
};

// --- Noise [Tech SD430, SD334; Druid-Noise] --------------------------------------
// [Druid-Noise] Electric Druid, "Noise Generator" data sheet and "White Noise
// Source for MM5837 / MM5437 replacement", ref/electricdruid_NoiseGen1_
// datasheet.pdf: "the Rev 3 uses separate chips for each job", U427 for the
// white noise of the mixer and U375 for the pink noise of WHEEL-MOD, and of
// the MM5837: "it uses a 17-bit LFSR at a rate which is somewhere between
// 24KHz and 56KHz. The datasheet doesn't commit itself to offering a 'typical'
// rate". A shift register of 17 bits comes round every 131 071 bits, a few
// seconds: the noise of a Prophet-5 has a pattern. 40 kHz for one chip and 36
// kHz for the other (est.); the taps are those of the usual 17-bit register
// of maximal length, 17 and 14 (est.: the data sheet of the chip was not
// found).
static constexpr float kNoiseClockHz = 40000.f, kPinkClockHz = 36000.f;

/** An MM5837 seen through a sample period: the mean of its bits (+/-1) over
that time. */
struct DigitalNoise {
	uint32_t reg = 0x1ACE5u;
	float at = 0.f;           // how far into the present bit
	float bit = 1.f;

	void reset(uint32_t seed) {
		reg = seed & 0x1FFFFu;
		if (!reg)
			reg = 1;
		at = 0.f;
		bit = 1.f;
	}
	float next(float bitsPerSample) {
		float acc = 0.f, left = bitsPerSample;
		for (int guard = 0; guard < 64 && left > 0.f; guard++) {
			float take = std::min(1.f - at, left);
			acc += take * bit;
			at += take;
			left -= take;
			if (at >= 1.f) {
				at = 0.f;
				uint32_t fed = ((reg >> 16) ^ (reg >> 13)) & 1u;
				reg = ((reg << 1) | fed) & 0x1FFFFu;
				bit = (reg & 1u) ? 1.f : -1.f;
			}
		}
		return bitsPerSample > 0.f ? acc / bitsPerSample : bit;
	}
};

// White noise: U427 through C458 0.1 uF and R4131 200k onto R4132 10k, at the
// input of half of U430 whose diodes are cut off. A twentieth of the swing of
// the chip is far more than the 50 mV the amplifier takes: it is driven from
// one limit to the other, and gives its control current one way or the other:
// two levels. That current is (MIX NOISE CV - 0.6 V) / 75k (R327), 125 uA at
// 10, into R4129 10k: +/-1.2 V, as loud into the filter as a sawtooth.
static constexpr float kNoiseCvOhms = 75e3f, kNoiseLoadOhms = 10e3f;
static constexpr float kNoiseDrive = 0.974f;  // tanh of 112 mV over 2 Vt
// Pink noise: U375 through R395 47k into an inverting amplifier with R393
// 100k and C372 10 nF: 2.1 times, and 6 dB per octave above 159 Hz. R394 300k
// from +15 V takes the mean of the chip away, which tells its swing: 4.7 V
// (est.: no document gives it). Then R3119 20k onto R3120 330 at the input of
// half of U378.
static constexpr float kPinkVolts = 0.5f * 4.7f * 100.f / 47.f;
static constexpr float kPinkHz = 1.f / (2.f * kPi * 100e3f * 10e-9f);
static constexpr float kPinkIn = kOtaIn / 20330.f;

// --- WHEEL-MOD [Tech 2-3, SD334, SD354] --------------------------------------------
// SOURCE MIX is one voltage for two amplifiers, "CV inversion to the LFO VCA
// allows the NOISE and LFO levels to move in opposite directions": Q307 gives
// the noise amplifier (CV - 0.6 V) / 8.2k (R3116), Q308, its emitter on 10 V
// behind 6.67k (R3128 10k, R3130 20k) and its base on the CV, gives the LFO
// amplifier what is left: 1.41 mA at 0 and nothing above 9.4.
static constexpr float kMixNoiseOhms = 8.2e3f, kMixLfoOhms = 6667.f, kMixLfoVolts = 10.f;
// Both outputs meet on R3113 10k (8.83k with the 75k that follows): the
// triangle alone is +/-2.45 V there, the sawtooth and the square 0 to 4.8 V.
static constexpr float kSourceOhms = 1.f / (1.f / 10e3f + 1.f / 75330.f);
// MOD wheel, revision 3.2 [Tech 8-3, SD354]. R2 is across +15 V and feeds a
// summer through R3166 130k, with 100k of feedback and R3119 154k from -15 V:
// 9.74 V less 0.77 of the wheel. Q310, like Q308, turns that into the control
// current of a last amplifier (half of U381, the source through R3172 75k onto
// R3173 330, the output on R3169 10k), which a buffer gives to the five
// destinations. Nothing passes for the first 0.44 V of the wheel: "when the
// wheel is fully down no modulation will occur" [Manual 1-4].
static constexpr float kWheelSummerVolts = 15.f * 100.f / 154.f, kWheelSummerGain = 100.f / 130.f;
static constexpr float kWheelIn = kOtaIn / 75330.f, kWheelLoadOhms = 10e3f;
// A wheel turns its pot over a part of the track only; that part is not
// written anywhere. A third of it (est.), the figure the Pro-One of this
// repository came to for the same wheel box: it is what makes the PITCH wheel
// bend "about a 5th" below.
static constexpr float kWheelTravel = 0.327f;
static constexpr float kWheelVolts = 15.f * kWheelTravel;
// What a volt of WHEEL-MOD does: 0.55 octave on an oscillator (R3104, R3103
// 182k against 100k), 7.5 octaves on the filter (R399 13.3k), 3.5 V at pin 5,
// 70 % of pulse width (R397, R398 15k). With the wheel at its top the
// triangle of the LFO is +/-1 V: a vibrato of half an octave each way.
static constexpr float kWmodFreqOct = 100.f / 182.f, kWmodFilterOct = 100.f / 13.3f, kWmodPw = 100.f / 15.f;

// --- PITCH wheel and MASTER TUNE [Tech 2-3, 4-11, SD354] -----------------------------
// R1, 100k between R3106 4.7k to +15 V and the trimmer R3129 to -15 V
// (trimmed until the centre reads 0 V), R3100 100k from its wiper to ground,
// then the two diodes D315 and D316 head to tail, the "deadband" which lets
// the wheel be a little off centre, and R3102 100k into the summer U367, whose
// feedback R378 is 24.9k on the 3.2 sheet: a quarter of an octave per volt.
// With a third of the track the wheel bends 7.6 semitones each way.
static constexpr float kBendGain = 24.9f / 100.f;
// 1N914, taken as an ordinary small silicon diode: Is = 2.5 nA, n = 1.75
// (est., as in PROONE).
static constexpr float kDiodeIs = 2.52e-9f, kDiodeN = 1.752f;

/** Two diodes head to tail in series with a resistance r, fed from vin:
solves v + 2 Is r sinh(v / (n Vt)) = vin for the voltage across the diodes
(Newton, from above, where it cannot overshoot). (From PROONE.) */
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

/** Octaves the PITCH wheel (-1..1) adds to the ten oscillators. */
inline float bendOct(float wheel) {
	float p = 0.5f + 0.5f * kWheelTravel * clampf(wheel, -1.f, 1.f);  // along the track, from the bottom
	float up = 4.7f + 100.f * (1.f - p), down = 4.7f + 100.f * p;  // kilohms
	float g = 1.f / up + 1.f / down + 1.f / 100.f;
	float volts = (15.f / up - 15.f / down) / g, source = 1e3f / g;
	float across = diodePair(volts, source + 100e3f);
	return (volts - across) / (source + 100e3f) * 100e3f * kBendGain;
}

// MASTER TUNE: R104 between +5 V and 0 V into R377 1M: 5 uA for its travel,
// 0.12 octave through the 24.9k. While the computer tunes, the knob is
// replaced by R376 2.21M from +5 V, 2.26 uA: the oscillators are in tune with
// the knob a little under its middle (2.26 V), from where it gives -68 to +82
// cents.
static constexpr float kMasterTuneCentre = 1.f / 2.21f;
inline float masterTuneOct(float knob) {
	return 5.f * (clampf(knob, 0.f, 1.f) - kMasterTuneCentre) / 1e6f * 24.9e3f;
}
// C387 and C368, two 0.1 uF in series across R378: 128 Hz.
static constexpr float kPitchHz = 1.f / (2.f * kPi * 24.9e3f * 0.05e-6f);
// The second stage of each master summer has 10 nF across its 100k (C364,
// C362, C363): 159 Hz, which rounds the square of the LFO.
static constexpr float kSumHz = 1.f / (2.f * kPi * 100e3f * 10e-9f);

// --- Glide [Tech 2-5, 4-4, SD334] ----------------------------------------------------
// UNISON CV goes through half of U381, which charges C376 0.1 uF in front of
// a follower: a slew, of the control current over the capacitor, that ends as
// a tanh once the difference is under 2 Vt. The current comes from half of
// Q309, which shares the 0.48 mA of R3126 (30k from +15 V) with its
// diode-connected twin; its base is on GLIDE CV divided by R3124 100k and
// R3125 2.7k: 0 to 0.26 V, each 60 mV dividing the current by ten. R3123 100k
// to the amplifier cannot pass more than 0.14 mA: at 0 the slew is 1400 V per
// second, "no glide". At 10 it is 0.18 V per second, 27 s for five octaves
// ("minimum: 5 secs to slew 5 octaves" [Tech 4-4]); at 6, half a second for
// five octaves ("medium glide").
static constexpr float kGlideAmps = (15.f - 0.62f) / 30e3f, kGlideAmpsMax = 14.2f / 100e3f;
static constexpr float kGlideFarads = 0.1e-6f;
static constexpr float kGlideBasePerVolt = 2.7f / 102.7f;
static constexpr float kGlideLinear = 2.f * kVt;
/** Volts per second of the glide for GLIDE CV. */
inline float glideRate(float volts) {
	float amps = kGlideAmps / (1.f + std::exp(clampf(volts * kGlideBasePerVolt / kVt, -30.f, 30.f)));
	return std::min(amps, kGlideAmpsMax) / kGlideFarads;
}

struct Glide {
	double out = 0.0;         // in double: at 10 a sample moves it by 4 microvolts
	float volts = -1.f, rate = 0.f;

	void reset(float to) {
		out = to;
	}
	float process(float target, float glideCv, float dt) {
		if (glideCv != volts) {
			volts = glideCv;
			rate = glideRate(volts);
		}
		// The difference d follows d' = -rate tanh(d / a):
		// sinh(d / a) = sinh(d0 / a) exp(-rate t / a). (From PROONE.)
		double d = target - out;
		double z = std::fabs(d) / kGlideLinear;
		if (z < 1e-6) {
			out = target;
			return target;
		}
		double q = (double) rate * dt / kGlideLinear;
		double left;
		if (z - q > 8.0)
			left = z - q;
		else if (z > 12.0)
			left = std::asinh(0.5 * std::exp(z - q));
		else
			left = std::asinh(std::sinh(z) * std::exp(-std::min(q, 80.0)));
		out = target - (d < 0.0 ? -left : left) * kGlideLinear;
		return (float) out;
	}
};

// --- Voice summer and volume [Tech 2-8, SD430, CA3280] -----------------------------
// Each final VCA gives its current to its 25k trimmer and, through 39k
// (R4565 to R4569), to one node in front of a follower; the A-440 tone comes
// to the same node through R4498 10k, C4183 0.1 uF to ground and R4519 20k,
// which is 30k to ground when the tone is off. For one voice, with the four
// others silent, that is 3.50k for its current at the bottom of the spectrum
// and 3.05k above 200 Hz, where C4183 shunts the 10k: a shelf of 1.2 dB.
static constexpr float kSummerOhmsLow = 3503.f, kSummerOhmsHigh = 3049.f;
static constexpr float kSummerHz = 1.f / (2.f * kPi * 0.1e-6f * 7826.f);
// The volume VCA: half of U479 with its diodes (R4561 68k), R4564 15k and
// R4563 15k: straight up to 6.3 V at the node, flat beyond. One voice with one
// sawtooth at 10 is 2 V there: five voices with the mixer at 10 reach the
// limit, as on the machine ("these MIXER knobs are also used to set overall
// volume of the patch" [Manual 2-5]).
static constexpr float kVolumeLinear = (15.f - 0.7f) / 68e3f * 30e3f;
// Its control current: VOLUME, 100k under +5 V (or under AMPLIFIER CONTROL
// VOLTAGE IN), wiper loaded by R4535 100k, then (V - 0.6 V) / 4.7k (R4542):
// 0.94 mA at 10, into R4562 20k and R4543 100k: +/-4.9 V for one sawtooth.
static constexpr float kVolumeOhms = 4.7e3f, kOutputOhms = 1.f / (1.f / 20e3f + 1.f / 100e3f);
static constexpr float kVolumeTau = 0.22e-6f * 20e3f;  // C4184 on the wiper
static constexpr float kOutputHz = 1.f / (2.f * kPi * 2.2e-6f * 120e3f);  // C4189
// Volts of Rack for one volt at AUDIO OUT: what makes one voice with one
// sawtooth at 10 on the mixer, filter and amplifier open, VOLUME at 10,
// +/-5 V (est.: the resistors give +/-4.7 V).
static constexpr float kOutScale = 1.06f;
// A-440: the 2.5 MHz of the processor divided by 5682 [Tech 2-13], 439.99 Hz,
// a square from a timer on 5 V: 4 V (est.).
static constexpr float kA440Hz = 2.5e6f / 5682.f, kA440Volts = 4.f;
static constexpr float kA440Gain = (36.f / 46.f) * (16.f / 36.f);

/** What comes in from outside the panel. */
struct Inputs {
	KeyInputs keys;
	// Added for Rack: each adds to its wheel, over the travel of the wheel.
	float bend = 0.f;         // -1..1
	float wheel = 0.f;        // 0..1
	// Rear panel of the machine
	float filterCv = 0.f;     // FILTER CONTROL VOLTAGE IN: a volt is an octave
	float amplifierCv = 0.f;  // AMPLIFIER CONTROL VOLTAGE IN: in place of the 5 V of VOLUME
	bool amplifierOn = false;
};

struct Outputs {
	float audio = 0.f;        // AUDIO OUT
	float seqCv = 0.f;        // SEQUENCER VOLTAGE OUT: 0 V is middle C here (the machine gives 2 V more)
	float seqGate = 0.f;      // TRIGGER OUT, "actually a +15V gate": 10 V here
};

struct Engine {
	Cpu cpu;
	Voice voice[kVoices];
	Lfo lfo;
	Glide glide;
	DigitalNoise white, pinkSource;
	Decimator down;
	float sampleRate = 48000.f, dt = 1.f / 48000.f, fastDt = 1.f / 96000.f;
	float pink = 0.f, pinkK = 0.f;
	float pitch = 0.f, pitchK = 0.f, sumK = 0.f;
	float bendWas = 2.f, bend = 0.f;
	Sums sums;
	bool sumsCold = true;
	float shelf = 0.f, shelfK = 0.f;
	float volume = 0.f, volumeK = 0.f;
	float outputDc = 0.f, outputK = 0.f;
	double a440Phase = 0.0;
	float a440 = 0.f, a440K = 0.f;
	Stepped a440Edge;
	float filterBase[kVoices] = {}, filterDriftRate[kVoices] = {}, filterDriftPhase[kVoices] = {};
	// Taps for the tests: the WHEEL-MOD bus, its source, the node of the voice
	// summer.
	float tapWmod = 0.f, tapSource = 0.f, tapNode = 0.f;

	Engine() {
		// The five voices of this machine (see Character in Voice.hpp): fixed, so
		// that it is the same instrument every time. All (est.).
		Noise dice;
		dice.state = 0xB1A5u;
		for (int v = 0; v < kVoices; v++) {
			Character& c = voice[v].character;
			c.sumA = 1.f + 1e-4f * dice.next();
			c.sumB = 1.f + 1e-4f * dice.next();
			c.lowB = 0.005f * dice.next();
			filterBase[v] = 0.02f * dice.next();       // a quarter of a semitone
			c.filterScale = 1.f + 0.003f * dice.next();
			c.resStart = kResStart + 0.025f * dice.next();  // a quarter of a mark
			c.filterEnvTime = 1.f + 0.03f * dice.next();
			c.ampEnvTime = 1.f + 0.03f * dice.next();
			c.pwA = 1.f + 0.006f * dice.next();
			c.pwB = 1.f + 0.006f * dice.next();
			c.filterOct = filterBase[v];
			// "Filter tuning can degrade as soon as five minutes after tuning"
			// [Tech 4-20]: each filter wanders by a tenth of a semitone (est.).
			filterDriftRate[v] = 2.f * kPi / (240.f + 240.f * (0.5f + 0.5f * dice.next()));
			filterDriftPhase[v] = kPi * dice.next();
		}
		setSampleRate(48000.f);
		scatter();
	}

	/** Ten oscillators that have been running for a while are nowhere in
	particular: each starts somewhere along its ramp (fixed, est.: in UNISON
	the five fundamentals add up to about twice one of them, what five
	oscillators left to chance give on average). */
	void scatter() {
		const float a[kVoices] = {0.02f, 0.11f, 0.27f, 0.35f, 0.62f};
		const float b[kVoices] = {0.50f, 0.58f, 0.80f, 0.69f, 0.12f};
		for (int v = 0; v < kVoices; v++) {
			voice[v].a.phase = a[v];
			voice[v].b.phase = b[v];
		}
	}

	void setSampleRate(float sr) {
		for (Voice& v : voice)
			v.setSampleRate(sr);
		sampleRate = voice[0].sampleRate;
		dt = voice[0].dt;
		fastDt = voice[0].fastDt;
		cpu.setSampleRate(sampleRate);
		pinkK = 1.f - std::exp(-2.f * kPi * kPinkHz * dt);
		pitchK = 1.f - std::exp(-2.f * kPi * kPitchHz * dt);
		sumK = 1.f - std::exp(-2.f * kPi * kSumHz * dt);
		shelfK = 1.f - std::exp(-2.f * kPi * kSummerHz * fastDt);
		a440K = shelfK;
		volumeK = 1.f - std::exp(-dt / kVolumeTau);
		outputK = 1.f - std::exp(-2.f * kPi * kOutputHz * dt);
	}

	/** Back to silence; the tuning is kept. */
	void reset() {
		for (Voice& v : voice)
			v.reset();
		scatter();
		cpu.reset();
		lfo.reset();
		glide.reset(0.0);
		white.reset(0x1ACE5u);
		pinkSource.reset(0x0F00Du);
		down.reset();
		pink = pitch = shelf = volume = outputDc = a440 = 0.f;
		a440Phase = 0.0;
		a440Edge.reset(0.f);
		sumsCold = true;
		bendWas = 2.f;
	}

	void process(const Controls& c, const Inputs& in, Outputs& out) {
		cpu.process(c, in.keys);
		const CommonCv& k = cpu.common;
		const Patch& patch = cpu.patch;

		// --- LFO, pink noise, WHEEL-MOD ---------------------------------------------
		lfo.process(k.lfoFreq, dt);
		pink += (kPinkVolts * pinkSource.next(kPinkClockHz * dt) - pink) * pinkK;
		float lfoAmps = pnpAmps(kMixLfoVolts - k.wmodMix, kMixLfoOhms) * std::tanh(lfo.in(k.lfoSaw, k.lfoTri, k.lfoSquare) / kOtaVolts);
		float noiseAmps = pnpAmps(k.wmodMix, kMixNoiseOhms) * std::tanh(kPinkIn * pink / kOtaVolts);
		float source = clampf(kSourceOhms * (lfoAmps + noiseAmps), -kRail, kRail);
		float wheelVolts = kWheelVolts * clampf(c.modWheel + in.wheel, 0.f, 1.f);
		float wheelAmps = pnpAmps(kMixLfoVolts - (kWheelSummerVolts - kWheelSummerGain * wheelVolts), kMixLfoOhms);
		float wmod = kWheelLoadOhms * wheelAmps * std::tanh(kWheelIn * source / kOtaVolts);
		tapSource = source;
		tapWmod = wmod;

		// --- PITCH wheel, MASTER TUNE -------------------------------------------------
		float wheel = clampf(c.pitchWheel + in.bend, -1.f, 1.f);
		if (wheel != bendWas) {
			bendWas = wheel;
			bend = bendOct(wheel);
		}
		float pitchTarget = bend + masterTuneOct(c.masterTune);

		// --- Glide ----------------------------------------------------------------------
		float uni = glide.process(k.unison, k.glide, dt);

		// --- Master summers [Tech 2-3, SD334] -----------------------------------------
		// LO FREQ: R3105 200k from +15 V, "a -7.5V offset through B SUM CV".
		// FILT MSUM: the cutoff knob, the keyboard in UNISON, the rear jack
		// (R374 100k) and R356 261k from +15 V, -5.75 V: with CUTOFF at 5.75 the
		// filters are at 440 Hz.
		float a = uni + (k.wFreqA ? kWmodFreqOct * wmod : 0.f);
		float b = (k.kbdB ? uni : 0.f) + (k.wFreqB ? kWmodFreqOct * wmod : 0.f) - (k.loFreq ? 7.5f : 0.f);
		float f = k.cutoff + (k.filterKbd ? uni : 0.f) + sane(in.filterCv) + (k.wFilter ? kWmodFilterOct * wmod : 0.f)
			- 15.f * 100.f / 261.f;
		if (sumsCold) {
			sumsCold = false;
			pitch = pitchTarget;
			sums.a = a + pitch;
			sums.b = b + pitch;
			sums.filter = f;
		}
		pitch += (pitchTarget - pitch) * pitchK;
		sums.a += (a + pitch - sums.a) * sumK;
		sums.b += (b + pitch - sums.b) * sumK;
		sums.filter += (f - sums.filter) * sumK;
		sums.pwA = kPwGain * (k.pwA + (k.wPwA ? kWmodPw * wmod : 0.f));
		sums.pwB = kPwGain * (k.pwB + (k.wPwB ? kWmodPw * wmod : 0.f));

		// The filters wander, each on its own; the tuning routine does not know
		// them. (Not with PHASE RESET: nothing may move between two notes.)
		if (cpu.loopAt == 0) {
			for (int v = 0; v < kVoices; v++)
				voice[v].character.filterOct = filterBase[v]
					+ (c.phaseReset ? 0.f : 0.008f * std::sin(filterDriftPhase[v] + filterDriftRate[v] * (float) cpu.seconds));
		}

		// --- PHASE RESET (added) ---------------------------------------------------------
		// A note that starts in silence starts from the same machine every time:
		// the shift register of the noise where it was at the note before, and
		// nothing left in the output capacitors. (A note that starts over another
		// one changes nothing here: it would be heard.)
		if (patch.phaseReset) {
			bool trigger = false, silent = true;
			for (int v = 0; v < kVoices; v++) {
				trigger = trigger || (cpu.cv[v].gate && !voice[v].gateWas);
				silent = silent && pnpAmps((float) voice[v].ampEnv.level, kVcaOhms) == 0.f;
			}
			if (trigger && silent) {
				white.reset(0x1ACE5u);
				down.reset();
				shelf = outputDc = 0.f;
			}
		}

		// --- Voices ---------------------------------------------------------------------
		float noise[Voice::kOversample], amps[Voice::kOversample];
		float noiseVolts = kNoiseDrive * kNoiseLoadOhms * pnpAmps(k.noise, kNoiseCvOhms);
		for (int n = 0; n < Voice::kOversample; n++) {
			noise[n] = noiseVolts * white.next(kNoiseClockHz * fastDt);
			amps[n] = 0.f;
		}
		for (int v = 0; v < kVoices; v++)
			voice[v].process(patch, cpu.cv[v], sums, noise, amps);

		// --- Voice summer, A-440, volume ------------------------------------------------
		float top = in.amplifierOn ? clampf(sane(in.amplifierCv), 0.f, 12.f) : 5.f;
		volume += (top * loaded(c.volume, 1.f) - volume) * volumeK;
		float volumeAmps = pnpAmps(volume, kVolumeOhms);
		for (int n = 0; n < Voice::kOversample; n++) {
			shelf += (amps[n] - shelf) * shelfK;
			if (std::fabs(shelf) < 1e-18f)
				shelf = 0.f;  // (a capacitor does not keep a denormal number)
			float node = kSummerOhmsHigh * amps[n] + (kSummerOhmsLow - kSummerOhmsHigh) * shelf;
			// The tone: a square, through 10k and 0.1 uF, then 20k to the node.
			double step = (double) kA440Hz * fastDt, before = a440Phase, after = before + step;
			if (k.a440 && before < 0.5 && after >= 0.5)
				a440Edge.step(-1.f, (float) ((after - 0.5) / step));
			if (after >= 1.0) {
				after -= 1.0;
				if (k.a440)
					a440Edge.step(1.f, (float) (after / step));
			}
			a440Phase = after;
			float square = a440Edge.push(k.a440 && after < 0.5 ? 1.f : 0.f);
			a440 += (kA440Gain * kA440Volts * square - a440) * a440K;
			if (std::fabs(a440) < 1e-18f)
				a440 = 0.f;
			node += a440;
			tapNode = node;
			down.push(clampf(kOutputOhms * volumeAmps * otaDiodes(node / kVolumeLinear), -kRail, kRail));
		}
		float volts = down.out();
		outputDc += (volts - outputDc) * outputK;
		if (std::fabs(outputDc) < 1e-18f)
			outputDc = 0.f;
		out.audio = outputClip(kOutScale * (volts - outputDc));
		out.seqCv = cpu.seqOutVolts - kKeyVoltsAtZero;
		out.seqGate = cpu.seqOutGate ? 10.f : 0.f;
	}
};

}  // namespace prophet5
