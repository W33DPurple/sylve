// What every key goes through once they are mixed: the keyboard volume
// balance, the three RESONATORS, the amplitude modulator, the ENSEMBLE and the
// two VCAs. The printed diagram of the panel gives the order [Sch p23]:
// signal generators, filters, envelope modifiers, resonators, amplitude
// modulator, ensemble, VCA 1, VCA 2, final out; the DIRECT OUT is taken after
// the envelope modifiers.
#pragma once
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "Mod.hpp"

namespace ps3100 {

// --- KEYBOARD VOLUME BALANCE [Sch p13, p5] ---------------------------------------
// The group amplifiers of a gate board feed, through 10k each, a string of
// two 220 ohm resistors between the pins L OUT and U OUT. The balance mixer
// [Sch p5, KLM-62D, X-1211] receives LOWER through 1.2k and UPPER through 1k
// on two amplifiers of equal gain, and the KBD BAL pot lies between their
// outputs. With the four boards in a row (est., as for the filter balance)
// the string is 1760 ohm between 1.2k and 1k: a key at p (0 the lowest, 1 the
// highest) sends (1200 + 1760 p) / 3960 of its current to UPPER, the rest to
// LOWER. In the middle of the pot every key has the same level; at one end
// the top key is 2.5 times louder than the bottom one.
inline float volumeBalance(float balance, int key, int keys) {
	float p = key / (float) (keys - 1);
	float upper = (1200.f + 1760.f * p) / 3960.f;
	float b = 0.5f + 0.5f * clampf(balance, -1.f, 1.f);
	return 2.f * ((1.f - b) * (1.f - upper) + b * upper);
}

// --- RESONATORS [Sch p1, KLM-62 X-1212; p4, KLM-62D X-1213] -----------------------
// "Each of the three resonators may be set to resonate at a peak anywhere
// from 100Hz to 10kHz" [Manual 1-4].
//   In: a Sallen-Key high-pass around IC11, C101 = C102 = 0.033 uF, R102 150k
// in the feedback and R103 68k to ground: 47.75 Hz with Q = 0.5 sqrt(68/150)
// = 0.34, that is two real poles at 18.5 and 123 Hz. Everything that leaves
// by FINAL OUT has been through it: the fundamental of a low A (55 Hz) is 8
// dB down. DIRECT OUT has not.
//   Three band-pass cells side by side, each a multiple-feedback cell whose
// two resistors are the two halves of a lamp-and-photocell part (HTV P873D):
// in through C105 (0.082 uF for the "yellow" rank), C108 (820 pF) from output
// to input; the table of the sheet keeps the two in the ratio 100 for every
// rank. With both halves equal, f = 1 / (2 pi R sqrt(C1 C2)), Q = 0.5 sqrt(C1
// / C2) = 5 whatever the frequency, and the gain at the peak is C1 / (2 C2) =
// 50. They are fed through R105 1k over R106 27 ohm (1/38), so that a cell at
// its peak gives 1.31 times what comes in, and summed by IC13 at gain 1.
//   RESONANCE INTENSITY is a pot between the high-passed signal and that sum,
// with 1.5k from the wiper to each end (est. for the pot itself: 10k). The
// two resistors hold the mixture near half and half over the middle of the
// travel and let it go to one side only near the ends.
//   Frequencies [Sch p4]: each lamp is driven by an exponential converter
// (Q102~Q104 against Q101) whose base receives, through 270k each over 2.7k,
// the PEAK pot of the cell, RES MOD 1, RES MOD 2 and a trimmer: every volt
// weighs the same. The pots are 10k linear from +10 V with 10k from the
// wiper to ground (R135~R137), which bends their law. 0 V is taken as 100 Hz
// and 10 V as 10 kHz: 0.664 octave per volt.
//   RES MOD 1 is MG2 itself when the "by MG2" switch is on: +/-2.74 V, +/-1.8
// octave on the three peaks together. RES MOD 2 is the PEAK jack through the
// EXT MOD INT knob.
//   A photocell is slow. 20 ms here (est.): a stepped voltage makes the peaks
// glide from one step to the next.
static constexpr float kResoHighpassHz = 47.75f;
static constexpr float kResoHighpassQ = 0.3366f;
static constexpr float kResoQ = 5.f;
static constexpr float kResoPeakGain = 50.f * 27.f / 1027.f;
static constexpr float kResoOctPerVolt = 0.6644f;
static constexpr float kResoLowHz = 100.f;
static constexpr float kResoLag = 0.02f;

/** Volts at the wiper of a PEAK pot. */
inline float resoPotVolts(float knob) {
	float x = clampf(knob, 0.f, 1.f);
	return 10.f * x / (1.f + x * (1.f - x));
}
/** Peak frequency for a pot and what the modulation adds, in volts. */
inline float resoHz(float knob, float modVolts = 0.f) {
	return kResoLowHz * fastd::exp2F(kResoOctPerVolt * (resoPotVolts(knob) + modVolts));
}
/** How much of the untouched signal the INTENSITY pot lets through; the rest
is the three peaks. */
inline float resoDryShare(float knob) {
	float x = clampf(knob, 0.f, 1.f);
	float toDry = 1.f / (10000.f * x + 1.f) + 1.f / 1500.f;
	float toWet = 1.f / (10000.f * (1.f - x) + 1.f) + 1.f / 1500.f;
	return toDry / (toDry + toWet);
}

struct Resonators {
	StateVariable highpass, cell[3];
	float volts[3] = {};      // what the lamps have reached
	float g[3] = {0.1f, 0.1f, 0.1f};
	float highG = 0.003f;
	float lagA = 1.f;
	float sampleRate = 48000.f;
	int divider = 0;
	float dry = 0.f;          // the high-passed signal, for the direction of the mix

	void reset() {
		highpass.reset();
		for (int i = 0; i < 3; i++) {
			cell[i].reset();
			volts[i] = 0.f;
		}
		divider = 0;
	}
	void setSampleRate(float sr) {
		sampleRate = sr;
		highG = std::tan(kPi * kResoHighpassHz / sr);
		lagA = 1.f - std::exp(-8.f / (kResoLag * sr));
	}
	/** `target`: volts on each converter, pot and modulation together. */
	float process(float in, const float* target, float intensity) {
		if (divider-- <= 0) {
			divider = 7;
			for (int i = 0; i < 3; i++) {
				volts[i] += lagA * (target[i] - volts[i]);
				float hz = clampf(kResoLowHz * fastd::exp2F(kResoOctPerVolt * volts[i]), 10.f, 0.45f * sampleRate);
				g[i] = std::tan(kPi * hz / sampleRate);
			}
		}
		highpass.step(in, highG, 1.f / kResoHighpassQ);
		dry = highpass.high;
		float wet = 0.f;
		for (int i = 0; i < 3; i++) {
			cell[i].step(dry, g[i], 1.f / kResoQ);
			// band / Q is the band-pass with a gain of 1 at its peak.
			wet += cell[i].band * (kResoPeakGain / kResoQ);
		}
		float share = resoDryShare(intensity);
		return share * dry + (1.f - share) * wet;
	}
};

// --- AMPLITUDE MODULATOR [Sch p5, KLM-62D, X-1211] -----------------------------------------
// A FET (Q301) as a variable resistor in front of IC31, its gate moved by the
// modulation through C303 0.1 uF, and the signal itself added back through
// R303 to cancel what passes without modulation (RING BAL, CANCEL trimmers):
// a balanced modulator, signal times modulation. The INTENSITY pot lies
// between the signal and that product. "When the AM knob is set to 5,
// modulation is 100% and the result is a tremolo effect. If you turn the AM
// knob up to 10, modulation is 200% giving the same effect as a ring
// modulator" [Manual 1-5]: half and half is (1 + m) / 2, the whole way is m
// alone. The modulation is what leaves the modulation VCA, 5 V p-p for a
// product of +/-1, and only when the switch under the knob is on. The
// capacitor takes any steady voltage out of it: 0.17 Hz with the 9.4M behind
// it.
struct AmplitudeModulator {
	OnePole block;

	void setSampleRate(float sr) {
		block.setCutoff(0.17f, sr);
	}
	void reset() {
		block.y = 0.f;
	}
	float process(float in, float modVolts, bool on, float intensity) {
		float m = on ? clampf(block.highpass(modVolts) / kMgVolts, -1.5f, 1.5f) : 0.f;
		float a = clampf(intensity, 0.f, 1.f);
		return in * ((1.f - a) + a * m);
	}
};

// --- ENSEMBLE [Sch p14, KLM-76, X-1206, "MODEL PS 3100"] -------------------------------------
// Two MN3004 bucket brigades of 512 stages side by side. Each has its own
// clock, a two-transistor multivibrator (C412, C413 150 pF, R417, R418 130k)
// whose two timing resistors do not return to a fixed voltage but to a slow
// oscillator, three CD4069 inverters in a ring, each with 1M in series and
// 3.3M across its capacitor: 0.039 uF for the first line, 0.047 uF for the
// second. Such a ring turns where each stage lags by 60 degrees: f = tan(60)
// / (2 pi 3.3M C), 2.14 Hz and 1.78 Hz.
//   The multivibrator runs between ground and -14.9 V while the resistors
// reach up to between 0 and +14.9 V: its period is 2 R C ln(1 + 14.9 / V),
// V from 14.9 to 29.8 V. The clock goes from 37 to 63 kHz, and the delay,
// 256 clock periods, from 6.9 to 4.0 ms. The swing of the ring is taken as
// 90 % of its supply and its waveform as a sine (est.).
//   Before each line two low-pass stages (IC-44: 47k, 47k, 470 pF, 100 pF and
// 22k, 22k, 1000 pF, 470 pF), after it a third (Q405: 47k, 47k, 680 pF, 150
// pF) and 22k with 1000 pF: about 10 kHz, then 7 kHz. Each line leaves
// through 0.033 uF and 100k: 48 Hz.
//   The mixer IC-32 takes the direct signal through 180k and the two lines
// through 100k each, 100k back: 0.56 of the direct sound and each line at 1.
// With the switch off the signal does not go through any of this.
// The lines are plain delays here: no clock noise, no loss along the
// brigade.
struct Ensemble {
	static constexpr int kSize = 4096;  // 6.9 ms at any rate Rack offers
	static constexpr float kStages = 256.f;
	static constexpr float kClockRC = 2.f * 130e3f * 150e-12f;

	float line[2][kSize] = {};
	int write = 0;
	float lfo[2] = {0.f, 0.37f};
	StateVariable pre, post[2];
	OnePole tail[2], couple[2];
	float preG = 0.5f, postG = 0.5f;
	float sampleRate = 48000.f;

	static constexpr float kLfoHz[2] = {2.14f, 1.78f};

	void reset() {
		std::memset(line, 0, sizeof(line));
		write = 0;
		lfo[0] = 0.f;
		lfo[1] = 0.37f;
		pre.reset();
		for (int i = 0; i < 2; i++) {
			post[i].reset();
			tail[i].y = couple[i].y = 0.f;
		}
	}
	void setSampleRate(float sr) {
		sampleRate = sr;
		preG = std::tan(kPi * std::min(10500.f, 0.45f * sr) / sr);
		postG = std::tan(kPi * std::min(10600.f, 0.45f * sr) / sr);
		for (int i = 0; i < 2; i++) {
			tail[i].setCutoff(std::min(7200.f, 0.45f * sr), sr);
			couple[i].setCutoff(48.f, sr);
		}
	}
	/** Seconds of delay of a line for a place in the cycle of its slow
	oscillator. */
	static float delaySeconds(float phase) {
		float v = 14.9f + 14.9f * (0.5f + 0.45f * std::sin(2.f * kPi * phase));
		return kStages * kClockRC * std::log(1.f + 14.9f / v);
	}
	float process(float in) {
		pre.step(in, preG, 1.41f);
		float fed = pre.low;
		float out = in * (100.f / 180.f);
		for (int i = 0; i < 2; i++) {
			line[i][write] = fed;
			lfo[i] += kLfoHz[i] / sampleRate;
			if (lfo[i] >= 1.f)
				lfo[i] -= 1.f;
			float back = clampf(delaySeconds(lfo[i]) * sampleRate, 1.f, kSize - 3.f);
			int whole = (int) back;
			float f = back - whole;
			int a = (write - whole) & (kSize - 1), b = (a - 1) & (kSize - 1);
			float y = line[i][a] + f * (line[i][b] - line[i][a]);
			post[i].step(y, postG, 1.41f);
			out += couple[i].highpass(tail[i].lowpass(post[i].low));
		}
		write = (write + 1) & (kSize - 1);
		return out;
	}
};

// --- VCA 1 and VCA 2 [Sch p18, KLM-76, X-1205] -----------------------------------------------------
// Each is a photocoupler (P873-G35) between a 22k divider and an amplifier:
// the lamp is driven by an emitter follower from the control jack, rated "0V
// ~ +5V". VCA 1 is controlled by the second output of the general envelope
// generator when nothing is plugged, VCA 2 by voltage processor 1. With its
// switch off a VCA is not in the path. The law of the lamp and of the cell is
// not in the document: gain = (V / 5) squared, reached in a few milliseconds
// and left in a few tens (est.).
struct PhotoVca {
	float gain = 0.f;
	float up = 1.f, down = 1.f;

	void setSampleRate(float sr) {
		up = 1.f - std::exp(-1.f / (0.003f * sr));
		down = 1.f - std::exp(-1.f / (0.025f * sr));
	}
	void reset() {
		gain = 0.f;
	}
	float process(float in, float volts) {
		float v = clampf(volts / 5.f, 0.f, 1.f);
		float target = v * v;
		gain += (target > gain ? up : down) * (target - gain);
		return in * gain;
	}
};

}  // namespace ps3100
