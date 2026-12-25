// Jupiter 8: one voice ("module") of the instrument, after the circuit diagram
// of the module board. Free of <rack.hpp>: the tests and the renders build it
// with the host compiler.
//
// Sources, cited in the comments as
//   [Service p.N]  Roland JP-8 Service Notes, second edition (December 1982):
//                  ref/JP-8_service_notes_2nd_archive.pdf, printed page N
//   [Manual p.N]   Roland JP-8 Owner's Manual: ref/JP-8_owners_manual.pdf
//   [AS3109]       datasheet of the AS3109, the reissue of the IR3109
//   [ED]           Electric Druid, "Roland filter designs with the IR3109"
// and `(est.)` wherever a value is an estimate and not a reading.
//
// The signal path of a voice [Service p.12]:
//
//   VCO-1 (triangle, sawtooth, pulse, square) --+
//        ^ cross modulation                      +-- SOURCE MIX -- HPF -- VCF -- VCA
//   VCO-2 (sine, sawtooth, pulse, noise) -------+
//
// Both VCOs are discrete sawtooth oscillators (a CA3046 pair as exponential
// converter, a TL080 integrator on 1000 pF reset by a FET, a TL080
// comparator at 10 V). The filter is an IR3109 with 240 pF on each stage, its
// output taken after two or four stages; the resonance, the level and every
// modulation depth go through BA662 transconductance amplifiers; the two
// envelopes are IR3R01 chips. Signals are in volts as on the diagram: the
// waveforms are 10 V peak to peak, one voice leaves the board at 3 V peak to
// peak.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace jupiter8 {

static constexpr float kPi = 3.14159265358979f;
static constexpr int kVoices = 8;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

inline float sane(float x) {
	return std::isfinite(x) ? clampf(x, -1000.f, 1000.f) : 0.f;
}

/** 2^x within 0.02 cent, for what needs one at every sample (the pitch of
each VCO, the cutoff, the cross modulation): the integer part goes into the
exponent of the float, the rest through six terms of the series. */
inline float fastExp2(float x) {
	x = clampf(x, -30.f, 30.f);
	float whole = std::floor(x);
	float f = (x - whole) * 0.69314718f;
	float p = 1.f + f * (1.f + f * (0.5f + f * (0.16666667f + f * (0.041666667f + f * (0.0083333333f + f * 0.0013888889f)))));
	uint32_t bits = (uint32_t) ((int) whole + 127) << 23;
	float scale;
	std::memcpy(&scale, &bits, sizeof(scale));
	return p * scale;
}

/** tan(x) for 0 <= x < 1.45, within 0.01 % up to 1.1 (a cutoff of 33 kHz at
96 kHz): a quotient of two polynomials. */
inline float fastTan(float x) {
	float x2 = x * x;
	return x * (945.f - x2 * (105.f - x2)) / (945.f - x2 * (420.f - 15.f * x2));
}

/** tanh within 2.5 % for |x| < 3, flat beyond (the same curve as the feedback
of JUNO106/src/dsp/Voice.hpp). */
inline float softTanh(float x) {
	x = clampf(x, -3.f, 3.f);
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

// --- Tuning --------------------------------------------------------------------
// "Press A3 key, adjust for 884 Hz ... With RANGE set in 2', press A3 key and
// adjust for 3536 Hz" [Service p.25]: at 8' the fourth A of the keyboard is
// two octaves above the reference, so its third C (the "center C" of the
// manual) is middle C. The reference of the factory is A = 442 Hz; here
// MASTER TUNE at its centre gives A = 440 Hz, as Rack expects. 0 V is that C.
static constexpr float kFreqC4 = 261.6256f;
/** VCO-2 in LOW FREQ range "will produce only low frequency signals ... not
effected by the keyboard" [Manual p.16]. How low is not written: eight octaves
under the audio range, 0.51 Hz at 16' and 4.1 Hz at 2' (est.). */
static constexpr float kLowRangeOctaves = -8.f;

// --- Control voltages ------------------------------------------------------------
// Every slider is read by the CPU and sent back as a voltage, held by one
// sample-and-hold per function [Service p.36]. Its full scale is taken as 5 V
// (est.: the ladder of the converter hangs on 5 V logic). On the module board
// most of these voltages feed the control pin of a BA662 through a resistor
// and a PNP transistor with its base at ground [Service p.12]: no current
// flows before the voltage passes the 0.6 V of the junction, so the bottom of
// the travel of those sliders does nothing.
static constexpr float kCvFull = 5.f;   // (est.)
static constexpr float kVbe = 0.6f;

/** Slider (0..1) to the control current of its BA662, as a share of the
current at the top of the travel. */
inline float throughPnp(float slider) {
	float v = kCvFull * clampf(slider, 0.f, 1.f);
	return v > kVbe ? (v - kVbe) / (kCvFull - kVbe) : 0.f;
}

// --- Levels ----------------------------------------------------------------------
// "Press A2 key, adjust VR13 for 10V p-p reading ... rotate SOURCE MIX to
// VCO-2 and adjust VR15 for 10V p-p" [Service p.27]; the diagram marks the
// sawtooth, triangle and pulse 0 to 10 V, the sine -5 to +5 V and the noise
// 10 V [Service p.12].
static constexpr float kWaveVolts = 10.f;
// SOURCE MIX: each waveform enters its level BA662 through 100 k and 470 ohm
// [Service p.12], 47 mV for 10 V against the 52 mV of the input pair. The
// waveforms sit on 0..10 V, so the amplifier bends them on one side only: a
// sawtooth leaves it bowed. The level trimmers are set for 10 V p-p after it.
static constexpr float kMixDrive = 0.09f;  // per volt

/** A waveform (volts) through the BA662 of the mixer, at full level. */
inline float mixerShape(float softTanhOfDrive) {
	// 10 V in gives 10 V out: 10 / softTanh(0.9).
	return softTanhOfDrive * 13.7001f;
}

// --- VCO modulation ----------------------------------------------------------------
/** "Note that LFO modulated VCO swing equals 2 oct's" with VCO LFO MOD at 10
[Service p.29]: one octave each way. */
static constexpr float kVcoLfoOctaves = 1.f;
/** "The adjustment sets maximum voltage of modulating waveform to the value by
which VCO's can be shifted within a 3-octave range" (ENV-1 S at 10, ENV MOD at
10: 2' to 16') [Service p.26]. */
static constexpr float kVcoEnvOctaves = 3.f;
/** ENV-1 enters that BA662 through 180 k and 330 ohm: 18 mV for 10 V, against
the 52 mV (2 kT/q) of the input pair [Service p.12]. */
static constexpr float kVcoEnvDrive = 0.352f;

// Cross modulation [Service p.12, p.26]: the waveform chosen for VCO-2 goes
// through 100 k and 330 ohm into a BA662 whose output current is added to the
// control sum of VCO-1 ahead of the exponential converter: exponential FM, by
// a waveform that sits on 0..10 V (sawtooth, pulse) or around 0 V (sine,
// noise). "The adjustment sets modulating voltage to the value by which VCO-1
// frequency is shifted by 3 octaves when CROSS MOD is set at 5", VCO-2 being a
// steady 10 V (LOW FREQ, square, held by SYNC).
static constexpr float kXmodOctavesAt5 = 3.f;
static constexpr float kXmodDrive = 0.0632f;  // per volt: 3.29 mV / 52 mV

// --- Pulse width -------------------------------------------------------------------
/** "Press C2 key, adjust MOD VR12 for 30 us space width" [Service p.26]: at
the top of the PWM slider in MANUAL the pulse is 99.2 % of the period of
middle C. At 0 it is a square [Manual p.17]. */
static constexpr float kPulseSwing = 0.492f;
/** ENV-1 reaches the PWM amplifier at 113 mV for its 10 V (15 k and 18 k, then
39 k and 1 k) [Service p.12]: the amplifier is far into its curve. */
static constexpr float kPwmEnvDrive = 2.18f;

// --- HPF ---------------------------------------------------------------------------
// One BA662, 680 pF, a FET follower; the output comes back to the input pair
// through 150 k and 470 ohm [Service p.12]: a 6 dB high-pass at
// gm / (320 * 2 pi * 680 pF), gm = I / 52 mV. The control current is the HPF
// voltage through 22 k plus 14.4 uA from +15 V through 1 M, which takes up
// half of the 0.6 V of the transistor: straight in the slider, from nothing at
// 0.28 V. At 5 V (est. full scale): 214 uA, 3.0 kHz.
static constexpr float kHpfHzPerAmp = 1.f / (0.052f * 320.15f * 2.f * kPi * 680e-12f);

inline float hpfHz(float slider) {
	float amps = (kCvFull * clampf(slider, 0.f, 1.f) - kVbe) / 22e3f + 14.4e-6f;
	return amps > 0.f ? amps * kHpfHzPerAmp : 0.f;
}

// --- VCF ---------------------------------------------------------------------------
// "VCF WIDTH: press C2 key ... display one complete cycle [2 ms/div: 50 Hz];
// set CO FREQ to 10 ... 20 us/div, 5 cycles [25 kHz]" (figures of the later
// serial numbers) [Service p.27], on the key around which KEY FOLLOW turns:
// "Key Follow's center point is center C of keyboard" [Manual p.20].
static constexpr float kCutoffBottomHz = 50.f;
static constexpr float kCutoffOctaves = 8.966f;  // log2(25000 / 50)
static constexpr float kCutoffMaxHz = 30000.f;   // (est.) where the chip stops following
/** KEY FOLLOW "0 - 120 %" [Service p.1]. */
static constexpr float kKeyFollowMax = 1.2f;
/** "Reset VCF ENV MOD to 10 ... adjust VR21 to display 16 complete cycles":
from 500 Hz to 32 kHz, six octaves [Service p.27]. */
static constexpr float kVcfEnvOctaves = 6.f;
/** The envelope enters that BA662 through 150 k and 470 ohm: 31 mV for 10 V. */
static constexpr float kVcfEnvDrive = 0.6f;
/** VCF LFO MOD at 10. The adjustment only asks for "50 percentage modulation"
of the level of a filtered note [Service p.29]; from the resistors around the
amplifier, with the trimmer where the VCO one is: about 2.5 octaves each way
(est.). */
static constexpr float kVcfLfoOctaves = 2.5f;

// The stages [Service p.12, AS3109, ED]: each is a transconductance amplifier
// that charges 240 pF, its input a node with 560 ohm to ground, fed by the
// stage before (68 k; 150 k for the first) and by its own output (68 k).
// What the amplifier sees is the difference between its input and its output,
// divided by 121: its tanh bends when that difference nears
// 52 mV * 121 = 6.3 V (est.: the datasheet of the reissue says "Rin in each
// amplifier is approximately 560 ohm", which may also be read as a resistance
// inside the chip; the stages would then bend half as much). The input of the
// first stage is 68/150 of the signal.
static constexpr float kStageInput = 68.f / 150.f;
static constexpr float kStageSat = 6.31f;

// Resonance [Service p.12]: a BA662 between the output of the fourth stage
// (0.47 uF, 100 k, 1.5 k to ground) and the input node of the first. Its
// other input takes the signal that enters the filter, through 150 k / 10 k
// and 100 k / 1.5 k: 1/17.5 of it, which gives some level back to the
// passband as the resonance goes up. Its tanh bends when the output nears
// 52 mV * 67.7 = 3.5 V.
static constexpr float kResSat = 3.52f;
static constexpr float kResFeedForward = 0.0572f;
// "RESONANCE LEVEL ... adjust VR14 for the figure" [Service p.27]: at RES 10
// the filter rings on a square wave and the ringing falls from 8 to 2
// divisions within half a period: it does not oscillate by itself. (To make
// it oscillate the factory turns VR14 right up, "The VCFs resonate", or
// closes a switch "used for factory adjustment only" [Service p.27, p.37].)
// A fall of four in 1.1 ms at 20 kHz is a loop gain of about 3.85 (est. from
// the drawing), 4 being oscillation.
static constexpr float kResMax = 3.85f;

// --- VCA ---------------------------------------------------------------------------
// "VCO1 or 2 only, waveform square, HPF 0, VCF 10, RESO 0: 3 V p-p" at the
// output of the voice [Service p.12, p.28]. The filter enters the BA662
// through 100 k and 470 ohm: its tanh bends near 52 mV * 213.8 = 11 V.
static constexpr float kVcaSat = 11.1f;
static constexpr float kVoiceVolts = 3.f / (kWaveVolts * kStageInput);  // per volt of filter output
/** Where the LEVEL slider gives those 3 V (est.: the slider of the drawing of
the adjustment). */
static constexpr float kLevelNominal = 0.7f;
/** ENV-2 opens the VCA through another BA662, entered by 100 k and 470 ohm:
47 mV for its 10 V [Service p.12]. The contour of the level is the envelope
bent by that tanh. */
static constexpr float kVcaEnvDrive = 0.9f;
/** VCA LFO MOD, positions 0 to 3: three branches of 47 k + 180 k, 47 k + 470 k
and 47 k + 470 k, shunted by transistors [Service p.36], give shares of 0,
0.23, 0.53 and 1 (the order of the two middle ones est.). The depth of
position 3 is not written: 60 % of the level each way (est.). */
static constexpr float kVcaLfoShare[4] = {0.f, 0.234f, 0.533f, 1.f};
static constexpr float kVcaLfoDepth = 0.6f;

// --- Envelopes (IR3R01) ----------------------------------------------------------
// "Attack Time 1 ms - 5 s, Decay Time 1 ms - 10 s, Sustain Level 0 - 100 %,
// Release Time 1 ms - 10 s" [Service p.1]; "adjust VR22 for 6-sec attack
// period" at the top of the slider [Service p.28]: the adjustment is followed
// for the attack, 1 ms to 6 s. The drawing of that page shows an attack that
// bends over, cut where it reaches the top: a capacitor charged towards a
// voltage above the peak, taken as 1.3 times the peak (est., as other
// integrated envelopes do). Decay and release are exponential; their "time"
// is taken as the fall of 90 % of the way (est.).
static constexpr float kAttackTarget = 1.3f;
static constexpr float kAttackShortest = 0.001f, kAttackLongest = 6.f;
static constexpr float kDecayShortest = 0.001f, kDecayLongest = 10.f;

/** Seconds from the gate to the peak. */
inline float attackSeconds(float slider) {
	return kAttackShortest * std::pow(kAttackLongest / kAttackShortest, clampf(slider, 0.f, 1.f));
}
/** Seconds for a decay or a release to cover 90 % of its way. */
inline float decaySeconds(float slider) {
	return kDecayShortest * std::pow(kDecayLongest / kDecayShortest, clampf(slider, 0.f, 1.f));
}
static const float kAttackTauPerSecond = 1.f / std::log(kAttackTarget / (kAttackTarget - 1.f));
static const float kDecayTauPerSecond = 1.f / std::log(10.f);
/** The release of a note cut short by POLY 2. */
static constexpr float kDampTau = 0.002f;

/** KEY FOLLOW of an envelope: "allows the Attack, Decay and Release lengths to
shorten in direct relation to the height of pitches played" [Manual p.21]. The
key voltage sets the duty cycle of the charging current against a sawtooth
[Service p.12, p.36]: the speed goes with the place on the keyboard, not with
the frequency. By how much is not written: unchanged at centre C, 30 % faster
per octave above, slower below (est.). `octaves` from centre C. */
inline float envKeySpeed(float octaves) {
	return clampf(1.f + 0.3f * octaves, 0.25f, 2.5f);
}

// --- Portamento --------------------------------------------------------------------
/** "Pitch changes are instantaneous with the Portamento control set at 0,
increasing in the time needed between notes as the control is turned
clockwise" [Manual p.14]. Its law is not in the documents read: the pitch
closes on the key with a time constant of 5 ms to 2 s (est.). */
inline float glideTau(float knob) {
	return knob > 0.f ? 0.005f * std::pow(400.f, clampf(knob, 0.f, 1.f)) : 0.f;
}

/** 1 - exp(-dt / tau), kept until tau or dt changes. */
struct LagCoef {
	float tau = -1.f, dt = 0.f, k = 1.f;
	float get(float newTau, float newDt) {
		if (newTau != tau || newDt != dt) {
			tau = newTau;
			dt = newDt;
			k = tau > 0.f ? 1.f - std::exp(-dt / tau) : 1.f;
		}
		return k;
	}
};

/** White noise (xorshift), -1..1. */
struct Noise {
	uint32_t seed = 0x1F123BB5u, state = 0x1F123BB5u;
	explicit Noise(uint32_t s = 0x1F123BB5u) : seed(s), state(s) {}
	void reset() {
		state = seed;
	}
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

// ---------------------------------------------------------------------------
// What a discontinuity of an oscillator leaves in the two samples around it,
// so that the waveform stays band-limited (polyBLEP). The oscillators write
// their sample one sample late, which lets an edge correct the sample before
// it.
// ---------------------------------------------------------------------------
struct EdgeBuffer {
	float held = 0.f, coming = 0.f;

	void reset() {
		held = coming = 0.f;
	}
	/** A jump of `size` that happened `since` samples (0..1) before the
	sample being written. */
	void edge(float since, float size) {
		held += size * 0.5f * since * since;
		coming -= size * 0.5f * (1.f - since) * (1.f - since);
	}
	/** Takes the new sample, gives back the one before, corrected. */
	float push(float naive) {
		float out = held;
		held = naive + coming;
		coming = 0.f;
		return out;
	}
};

enum Wave1 { W1_TRIANGLE, W1_SAW, W1_PULSE, W1_SQUARE };
enum Wave2 { W2_SINE, W2_SAW, W2_PULSE, W2_NOISE };

// ---------------------------------------------------------------------------
// The two VCOs of a voice.
//
// Each is a ramp from 0 to 10 V [Service p.12]. Triangle: the ramp folded
// about its middle by a transistor pair. Pulse: a comparator between the ramp
// and the PWM voltage, high while the ramp is under it. Square (VCO-1): the
// same against 5 V. Sine (VCO-2): the triangle through a pair of diodes, +/-5
// V; taken here as a pure sine (est.: the shaper leaves a few per cent of odd
// harmonics that are not modelled). SYNC: the square of VCO-1 resets the ramp
// of VCO-2, "forces the pitch of that oscillator to synchronize itself to
// that of VCO-1" [Manual p.16]; taken at the reset of VCO-1 (est. for the
// edge).
// ---------------------------------------------------------------------------
struct VcoPair {
	float phase1 = 0.f, phase2 = 0.f;
	EdgeBuffer out1, out2;
	float last2 = 0.f;  // the waveform of VCO-2 at the sample before, volts

	void reset() {
		phase1 = phase2 = 0.f;
		out1.reset();
		out2.reset();
		last2 = 0.f;
	}

	/** Waveforms as a share of 10 V. */
	static float shape1(int wave, float phase, float duty) {
		switch (wave) {
			case W1_TRIANGLE: return 1.f - std::fabs(2.f * phase - 1.f);
			case W1_SAW: return phase;
			case W1_PULSE: return phase < duty ? 1.f : 0.f;
			default: return phase < 0.5f ? 1.f : 0.f;
		}
	}
	static float shape2(int wave, float phase, float duty) {
		switch (wave) {
			case W2_SINE: return -0.5f * std::cos(2.f * kPi * phase);
			case W2_SAW: return phase;
			default: return phase < duty ? 1.f : 0.f;
		}
	}

	/** Edges of a pulse of width `duty` met by a ramp that went from `from`
	to `to` (not wrapped: `to` may pass 1) in one sample of `step`. */
	static void pulseEdges(EdgeBuffer& out, float from, float to, float step, float duty) {
		if (duty <= 0.f || duty >= 1.f || step <= 0.f)
			return;
		if (from < duty && to >= duty)
			out.edge((to - duty) / step, -1.f);
		if (to >= 1.f) {
			out.edge((to - 1.f) / step, 1.f);
			if (to - 1.f >= duty)
				out.edge((to - 1.f - duty) / step, -1.f);
		}
	}

	/** One sample. `step1`, `step2`: frequency over sample rate, before the
	cross modulation; `xmod`: octaves of VCO-1 for a BA662 driven flat out
	(0: none). `noise` in volts. Writes the two waveforms in volts. */
	void process(float step1, float step2, int wave1, int wave2, float duty, bool sync, float xmod, float noise, float& v1, float& v2) {
		if (xmod > 0.f)
			step1 *= fastExp2(xmod * softTanh(kXmodDrive * last2));
		step1 = clampf(step1, 0.f, 0.45f);
		step2 = clampf(step2, 0.f, 0.45f);

		// --- VCO-1 ---
		float from1 = phase1, to1 = phase1 + step1;
		bool wrapped = to1 >= 1.f;
		float since1 = wrapped ? (to1 - 1.f) / step1 : 0.f;
		phase1 = wrapped ? to1 - 1.f : to1;
		switch (wave1) {
			case W1_SAW:
				if (wrapped)
					out1.edge(since1, -1.f);
				break;
			case W1_PULSE:
				pulseEdges(out1, from1, to1, step1, duty);
				break;
			case W1_SQUARE:
				pulseEdges(out1, from1, to1, step1, 0.5f);
				break;
			default:
				break;
		}
		v1 = kWaveVolts * out1.push(shape1(wave1, phase1, duty));

		// --- VCO-2 ---
		float from2 = phase2, to2 = phase2 + step2;
		if (sync && wrapped) {
			// Where the ramp of VCO-2 was when VCO-1 reset it, and what its
			// waveform loses there.
			float at = from2 + step2 * (1.f - since1);
			if (at >= 1.f)
				at -= 1.f;
			phase2 = step2 * since1;
			if (wave2 != W2_NOISE)
				out2.edge(since1, shape2(wave2, 0.f, duty) - shape2(wave2, at, duty));
			if (wave2 == W2_PULSE && phase2 >= duty && duty > 0.f && step2 > 0.f)
				out2.edge((phase2 - duty) / step2, -1.f);
		}
		else {
			phase2 = to2 >= 1.f ? to2 - 1.f : to2;
			if (wave2 == W2_SAW && to2 >= 1.f)
				out2.edge((to2 - 1.f) / step2, -1.f);
			else if (wave2 == W2_PULSE)
				pulseEdges(out2, from2, to2, step2, duty);
		}
		if (wave2 == W2_NOISE) {
			out2.push(0.f);
			v2 = noise;
		}
		else {
			v2 = kWaveVolts * out2.push(shape2(wave2, phase2, duty));
		}
		last2 = v2;
	}

	/** The oscillators of a silent voice go on turning. */
	void idle(float step1, float step2) {
		phase1 += step1;
		phase1 -= std::floor(phase1);
		phase2 += step2;
		phase2 -= std::floor(phase2);
	}
};

// ---------------------------------------------------------------------------
// HPF: 6 dB per octave, no resonance. At 0 its amplifier has no current and
// everything passes, the 5 V on which the waveforms sit included.
// ---------------------------------------------------------------------------
struct Hpf {
	float low = 0.f;

	void reset() {
		low = 0.f;
	}
	/** `g` is tan(pi fc / rate), 0 for an HPF slider at the bottom. */
	float process(float in, float g) {
		if (g <= 0.f)
			return in;
		float v = (in - low) * g / (1.f + g);
		float lp = low + v;
		low = lp + v;
		return in - lp;
	}
};

// ---------------------------------------------------------------------------
// VCF: the four stages of the IR3109 and the BA662 of the resonance.
// ---------------------------------------------------------------------------
struct Ir3109 {
	float s[4] = {};
	float fbDc = 0.f, inDc = 0.f;  // the two coupling capacitors of the resonance
	float out2 = 0.f, out4 = 0.f;

	void reset() {
		for (float& v : s)
			v = 0.f;
		fbDc = inDc = out2 = out4 = 0.f;
	}

	/** `in`: volts at the output of the HPF. `g`: tan(pi fc / rate). `k`:
	loop gain of the resonance (4 would oscillate). `dcK`: coefficient of the
	coupling capacitors (a few hertz). Leaves the outputs of the second and
	fourth stages in out2 and out4, in volts. */
	void process(float in, float g, float k, float dcK) {
		float u = kStageInput * in;
		float G = g / (1.f + g);
		// The resonance sees neither the 5 V on which the waveforms sit nor
		// that of the filter (0.1 uF and 0.47 uF in its two inputs).
		inDc += (u - inDc) * dcK;
		float forward = kResFeedForward / kStageInput * (u - inDc);
		float feedback = 0.f;
		if (k > 0.f) {
			// Output of the fourth stage if nothing bent: G^4 (u + k (forward
			// - y4 + fbDc)) + S, solved for y4; then the feedback through the
			// tanh of its BA662.
			float G2 = G * G, G4 = G2 * G2;
			float S = (1.f - G) * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
			float y4 = (G4 * (u + k * (forward + fbDc)) + S) / (1.f + k * G4);
			feedback = k * kResSat * softTanh((forward - (y4 - fbDc)) / kResSat);
		}
		float y = u + feedback;
		// Each stage: its amplifier bends on the difference between its input
		// and its output, 1 / (1 + g) of the difference with its state.
		float bend = 1.f / ((1.f + g) * kStageSat);
		for (int i = 0; i < 4; i++) {
			float v = g * kStageSat * softTanh((y - s[i]) * bend);
			y = v + s[i];
			s[i] = y + v;
			if (i == 1)
				out2 = y;
		}
		out4 = y;
		fbDc += (out4 - fbDc) * dcK;
		if (!std::isfinite(s[0] + s[1] + s[2] + s[3]))
			reset();
	}
};

// ---------------------------------------------------------------------------
// Envelope: attack towards 1.3, decay towards the sustain, release towards 0.
// Level 0..1 (0..10 V on the board).
// ---------------------------------------------------------------------------
struct Ir3r01 {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	float level = 0.f;
	int stage = IDLE;

	void reset() {
		level = 0.f;
		stage = IDLE;
	}
	void gateOn() {
		stage = ATTACK;
	}
	void gateOff() {
		if (stage != IDLE)
			stage = RELEASE;
	}
	/** One control turn; the three coefficients are 1 - exp(-dt / tau). */
	float process(float ka, float kd, float sustain, float kr) {
		switch (stage) {
			case ATTACK:
				level += (kAttackTarget - level) * ka;
				if (level >= 1.f) {
					level = 1.f;
					stage = DECAY;
				}
				break;
			case DECAY:
				level += (sustain - level) * kd;
				break;
			case RELEASE:
				level -= level * kr;
				if (level < 1e-5f) {
					level = 0.f;
					stage = IDLE;
				}
				break;
			default:
				break;
		}
		return level;
	}
};

// ---------------------------------------------------------------------------
// What makes one voice differ from the next. The service notes give no
// tolerance: every figure here is an estimate, kept small, and all of them
// are scaled together by the VOICE SPREAD control of the strip (1 = these).
// ---------------------------------------------------------------------------
struct Tolerance {
	// Tuning left after the computer has tuned a VCO. Its converter moves by
	// "0.6 mV, nearly equals 0.7 cents in pitch" [Service p.39]: half a step
	// either way is what it cannot correct. It measures at two keys only
	// (3 V and 8 V) and draws a line between them: what the VCO does off that
	// line stays, +/-0.6 cent per octave from the middle (est.).
	float tune[2] = {}, scale[2] = {};
	float cutoff = 0.f;   // octaves: VCF TUNE set by eye on a scope, +/-0.04 (est.)
	float envTime = 0.f;  // log2 of the time ratio: "centered falling edge", +/-0.07 (est.)
	float level = 0.f;    // log2 of the level ratio, +/-0.05 (est.)
	float pulse = 0.f;    // width, +/-0.004 of the period (est.)
};

/** What the voices share: the panel as the engine has prepared it, once per
sample of Rack. */
struct Shared {
	float rate = 96000.f;     // of the voices
	float dt = 1.f / 96000.f;
	float hostDt = 1.f / 48000.f;
	int over = 2;

	// VCOs
	int wave1 = W1_SAW, wave2 = W2_SAW;
	bool sync = false, low2 = false;
	float pitch1 = 0.f, pitch2 = 0.f;  // octaves added to the key: range, tune, bender, performance LFO
	float mod1 = 0.f, mod2 = 0.f;      // 1 if the FREQ MOD switch sends LFO and ENV-1 there
	float vcoLfo = 0.f;                // octaves, the LFO already in
	float vcoEnv = 0.f;                // octaves for a full envelope
	float xmod = 0.f;                  // octaves for a BA662 flat out
	int pwmMode = 1;                   // 0 LFO, 1 manual, 2 ENV-1
	float pwm = 0.f;                   // share of the swing
	float lfo = 0.f;                   // -1..1, after the delay
	float mix1 = 1.f, mix2 = 0.f;
	float noise[2] = {};               // volts: one generator for each board of four voices
	// HPF, VCF
	float hpfG = 0.f;
	float cutoff = 0.f;                // octaves above 50 Hz at centre C: slider, LFO, bender, jack
	float keyFollow = 0.f;             // octaves per octave
	float vcfEnv = 0.f;                // octaves for a full envelope
	bool vcfEnv2 = false;
	float resonance = 0.f;             // loop gain
	bool slope24 = true;
	float dcK = 0.f;
	// VCA
	float level = 1.f;                 // slider, LFO and jack
	// Envelopes
	float tauA[2] = {}, tauD[2] = {}, tauR[2] = {};
	float sustain[2] = {1.f, 1.f};
	bool keyFollowEnv[2] = {};
	bool invert1 = false;
	float glideTau = 0.f;
	float spread = 1.f;
	bool phaseReset = false;
};

struct Voice {
	VcoPair vco;
	Hpf hpf;
	Ir3109 vcf;
	Ir3r01 env1, env2;
	Tolerance tol;
	LagCoef kA[2], kD[2], kR[2], kGlide;

	bool gate = false, active = false, damped = false;
	bool fresh = false;                // woken from silence: the filter is to be settled
	float pitch = 0.f, target = 0.f;   // volts, 0 = centre C
	int board = 0;                     // 0: voices A to D, 1: E to H

	// Prepared at each sample of Rack for the samples of the voice.
	float step1 = 0.f, step2 = 0.f, duty = 0.5f, xmod = 0.f;
	float g = 0.f, gStep = 0.f, gain = 0.f, gainStep = 0.f;
	float gNext = 0.f, gainNext = 0.f;
	float drift[2] = {};               // cents, moved by the engine
	float vmPitch = 0.f, vmGain = 1.f;  // (parnote) octaves and loudness the sources per note give this voice
	float vmOct = 0.f;                 // (lot1512 son, 10) octaves VEL / ENV of CANOPEE's MOD add to the cutoff (0: as before)
	float dc2 = 0.f;                   // the capacitor of the 12 dB output
	float out = 0.f;
	// Kept from one sample to the next while what they depend on stays put.
	float seenSpread = -1.f, envSpeed = 1.f, levelTrim = 1.f;
	float seenOct1 = -100.f, seenOct2 = -100.f, hz1 = 0.f, hz2 = 0.f;

	void reset() {
		vco.reset();
		hpf.reset();
		vcf.reset();
		env1.reset();
		env2.reset();
		gate = active = damped = fresh = false;
		pitch = target = 0.f;
		g = gStep = gain = gainStep = gNext = gainNext = 0.f;
		dc2 = out = 0.f;
	}

	/** `trigger`: the envelopes start; without it only the gate is kept (a
	key played legato in SOLO). `phaseReset`, added for Rack: the two ramps
	start again from zero. */
	void noteOn(bool trigger, bool phaseReset) {
		bool wasActive = active;
		gate = true;
		damped = false;
		if (!trigger && wasActive)
			return;
		active = true;
		fresh = fresh || !wasActive;
		if (phaseReset)
			vco.reset();
		env1.gateOn();
		env2.gateOn();
	}

	/** The filter of a silent voice is not computed. On the machine it never
	stops: its stages and its coupling capacitors rest on the steady voltage
	of the waveforms. This puts them there when the voice wakes. */
	void settle(const Shared& s) {
		auto rest = [&](int wave, bool second) {
			if (second && (wave == W2_SINE || wave == W2_NOISE))
				return 0.f;
			float top = softTanh(kMixDrive * kWaveVolts);
			bool pulse = second ? wave == W2_PULSE : wave == W1_PULSE;
			if (pulse)
				return mixerShape(top) * duty;
			if (!second && wave == W1_SQUARE)
				return mixerShape(top) * 0.5f;
			// Mean of a ramp (or a triangle) through the tanh: ln cosh(a) / a.
			float a = kMixDrive * kWaveVolts;
			return mixerShape(std::log(std::cosh(a)) / a);
		};
		float dc = s.mix1 * rest(s.wave1, false) + s.mix2 * rest(s.wave2, true);
		hpf.low = s.hpfG > 0.f ? dc : 0.f;
		float u = s.hpfG > 0.f ? 0.f : kStageInput * dc;
		for (float& v : vcf.s)
			v = u;
		vcf.inDc = vcf.fbDc = vcf.out2 = vcf.out4 = dc2 = u;
	}

	void noteOff() {
		gate = false;
		env1.gateOff();
		env2.gateOff();
	}

	/** POLY 2: "any notes played previously will have instantaneous Releases
	regardless of the patch programs" [Manual p.12]. */
	void damp() {
		if (!gate)
			damped = true;
	}

	/** Once per sample of Rack: the portamento, the envelopes and everything
	that moves slowly. */
	void control(const Shared& s) {
		// --- Portamento: "notes will slide from the last pitch for any voice
		// to the next new position for that voice" [Manual p.14].
		if (s.glideTau > 0.f)
			pitch += (target - pitch) * kGlide.get(s.glideTau, s.hostDt);
		else
			pitch = target;

		// --- Envelopes.
		if (s.spread != seenSpread) {
			seenSpread = s.spread;
			envSpeed = std::exp2(-tol.envTime * s.spread);
			levelTrim = std::exp2(tol.level * s.spread);
		}
		float e[2];
		Ir3r01* env[2] = {&env1, &env2};
		for (int i = 0; i < 2; i++) {
			float speed = envSpeed;
			if (s.keyFollowEnv[i])
				speed *= envKeySpeed(pitch);
			float kr = damped ? kR[i].get(kDampTau, s.hostDt) : kR[i].get(s.tauR[i] / speed, s.hostDt);
			e[i] = env[i]->process(kA[i].get(s.tauA[i] / speed, s.hostDt), kD[i].get(s.tauD[i] / speed, s.hostDt), s.sustain[i], kr);
		}
		if (!gate && env2.stage == Ir3r01::IDLE)
			active = false;
		if (!active) {
			// The oscillators of a silent voice go on turning, at the pitch
			// they had.
			vco.idle(step1 * s.over, step2 * s.over);
			g = gNext;
			gain = gainNext = gainStep = gStep = 0.f;
			out = 0.f;
			return;
		}
		// ENV-1 after its POLARITY switch: 0..10 V or 0..-10 V [Service p.12].
		float e1 = s.invert1 ? -e[0] : e[0];

		// --- VCOs.
		float mod = s.vcoLfo + s.vcoEnv * softTanh(kVcoEnvDrive * e1) * (1.f / softTanh(kVcoEnvDrive));
		float cents1 = (tol.tune[0] + tol.scale[0] * pitch + drift[0]) * s.spread;
		float cents2 = (tol.tune[1] + tol.scale[1] * pitch + drift[1]) * s.spread;
		float oct1 = pitch + s.pitch1 + s.mod1 * mod + cents1 * (1.f / 1200.f);
		// In LOW FREQ range the keyboard no longer reaches VCO-2 [Manual p.16].
		float oct2 = (s.low2 ? kLowRangeOctaves : pitch) + s.pitch2 + s.mod2 * mod + cents2 * (1.f / 1200.f);
		if (vmPitch != 0.f) {  // (parnote)
			oct1 += vmPitch;
			oct2 += vmPitch;
		}
		if (oct1 != seenOct1) {
			seenOct1 = oct1;
			hz1 = kFreqC4 * fastExp2(clampf(oct1, -12.f, 7.f));
		}
		if (oct2 != seenOct2) {
			seenOct2 = oct2;
			hz2 = kFreqC4 * fastExp2(clampf(oct2, -14.f, 7.f));
		}
		step1 = hz1 * s.dt;
		step2 = hz2 * s.dt;
		xmod = s.xmod;

		// --- Pulse width: square at rest, narrower with the LFO, the slider
		// or ENV-1 [Manual p.17].
		float pw = s.pwm;
		if (s.pwmMode == 0)
			pw *= s.lfo;
		else if (s.pwmMode == 2)
			pw *= softTanh(kPwmEnvDrive * e1) * (1.f / softTanh(kPwmEnvDrive));
		duty = clampf(0.5f + kPulseSwing * pw + tol.pulse * s.spread, 0.004f, 0.996f);

		// --- VCF: slider, key follow about centre C, envelope.
		float ev = s.vcfEnv2 ? e[1] : e1;
		float oct = s.cutoff + s.keyFollow * pitch + tol.cutoff * s.spread
			+ s.vcfEnv * softTanh(kVcfEnvDrive * ev) * (1.f / softTanh(kVcfEnvDrive));
		if (vmOct != 0.f)  // (lot1512 son, 10)
			oct += vmOct;
		float hz = std::min(kCutoffBottomHz * fastExp2(clampf(oct, -4.f, 12.f)), std::min(kCutoffMaxHz, 0.45f * s.rate));
		float gNew = fastTan(kPi * hz * s.dt);
		// --- VCA: ENV-2 through its BA662, times the level.
		float gainNew = s.level * levelTrim * softTanh(kVcaEnvDrive * e[1]) * (1.f / softTanh(kVcaEnvDrive)) * vmGain;
		if (fresh) {
			fresh = false;
			settle(s);
			g = gNext = gNew;
			gain = gainNext = 0.f;
		}
		g = gNext;
		gain = gainNext;
		gStep = (gNew - g) / s.over;
		gainStep = (gainNew - gain) / s.over;
		gNext = gNew;
		gainNext = gainNew;
	}

	/** One sample of the voice, in volts at the output of its board. */
	float process(const Shared& s) {
		if (!active)
			return 0.f;
		g += gStep;
		gain += gainStep;
		float v1, v2;
		vco.process(step1, step2, s.wave1, s.wave2, duty, s.sync, xmod, s.noise[board], v1, v2);
		float mix = s.mix1 * mixerShape(softTanh(kMixDrive * v1)) + s.mix2 * mixerShape(softTanh(kMixDrive * v2));
		float x = hpf.process(mix, s.hpfG);
		vcf.process(x, g, s.resonance, s.dcK);
		// SLOPE: two FETs take the output of the second or of the fourth
		// stage, each through 1 uF into 100 k [Service p.12], which takes away
		// the steady voltage on which the waveforms sit.
		float y = s.slope24 ? vcf.out4 - vcf.fbDc : vcf.out2 - dc2;
		dc2 += (vcf.out2 - dc2) * s.dcK;
		out = gain * kVoiceVolts * kVcaSat * softTanh(y / kVcaSat);
		return out;
	}
};

}  // namespace jupiter8
