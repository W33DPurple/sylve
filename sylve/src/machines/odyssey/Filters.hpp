// The three voltage controlled filters of the Odyssey, each from the drawing
// of its own module: the 4023 (model 2800), the 4035 (models 2810 to 2813)
// and the 4075 (later 2810s and models 2820 to 2823). Free of <rack.hpp>.
//
// Sources, quoted in the comments below by their short name:
//   [4023] [4035] [4075] the drawings of the three modules redrawn by
//       J. Verghese for ARPtech (1996) from ARP's own: ref/arptech_4023.pdf,
//       ref/arptech_4035.pdf, ref/arptech_4075.pdf, https://till.com/arptech/
//       "[4023] R9" is a part read on that sheet.
//   [Service] ARP Odyssey Service Manual, models 2800 through 2823 (January
//       1978), ref/ARP_Odyssey_service_manual.pdf: the boards the modules sit
//       on. "[C-I]" and "[C-II]" are the schematics of board C of the model
//       2800 (PDF page 34) and of the models 2810 to 2823 (PDF page 36).
//   [Mod] "Modification for the Arp 4072/4075 filter to expand frequency
//       response", ref/arpodyssey_com_filter_mod.txt, and note 7 of [4075]
//   [Huovilainen] Antti Huovilainen, "Non-linear digital implementation of
//       the Moog ladder filter", DAFx 2004: the equations of a transistor
//       ladder
// Whatever is not from one of them is marked "(est.)".
//
// Each filter is a set of differential equations in the voltages of its own
// capacitors, solved by the fourth-order Runge-Kutta method at the rate the
// voice runs at (four times the audio rate): explicit, so the resonance loop
// acts within the sample, and exact enough that an oscillating filter stays in
// tune (the error is under 0.1 % at 16 kHz). The same method and the same
// form of the ladder equations as MINIMOOG/src/dsp/Voice.hpp of this
// repository.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace odyssey {

static constexpr float kPi = 3.14159265358979f;
// kT/q at 27 degrees, for the transistors and the diodes.
static constexpr float kVt = 0.02585f;
static constexpr float kTwoVt = 2.f * kVt;
// What an op-amp on +/-15 V can give (est.).
static constexpr float kRail = 13.5f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** tanh, by its continued fraction cut at the seventh order: within 2e-4 up
to 4.5, where it is taken as 1. (From MINIMOOG/src/dsp/Voice.hpp.) */
inline float tanhFast(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2)))
		/ (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

// 1N4148, taken as an ordinary small silicon diode: Is = 2.5 nA, n = 1.75
// (est., the figures of PROONE/src/dsp/Voice.hpp).
static constexpr float kDiodeIs = 2.52e-9f, kDiodeN = 1.752f;

/** Two diodes head to tail in series with a resistance r, fed from vin:
solves v + 2 Is r sinh(v / (n Vt)) = vin for the voltage across the diodes
(Newton, from above, where it cannot overshoot). From PROONE/src/dsp/Voice.hpp. */
inline float diodePair(float vin, float r) {
	float av = std::fabs(vin);
	if (av < 1e-4f)
		return vin;
	const float a = 2.f * kDiodeIs * r, b = kDiodeN * kVt;
	float v = std::min(av, b * std::asinh(av / a));
	for (int i = 0; i < 6; i++) {
		float e = std::exp(v / b);
		float sh = 0.5f * (e - 1.f / e), ch = 0.5f * (e + 1.f / e);
		v -= (v + a * sh - av) / (1.f + a / b * ch);
	}
	return vin < 0.f ? -v : v;
}

/** A function tabulated on a regular grid and read along the straight line
between two points; beyond its ends it keeps their value. */
struct Table {
	std::vector<float> y;
	float lo = 0.f, perUnit = 1.f;

	template <typename F>
	void build(float from, float to, int points, F f) {
		lo = from;
		perUnit = (points - 1) / (to - from);
		y.resize(points);
		for (int i = 0; i < points; i++)
			y[i] = f(from + i / perUnit);
	}
	float operator()(float x) const {
		float t = (x - lo) * perUnit;
		if (!(t > 0.f))
			return y.front();
		int i = (int) t;
		if (i >= (int) y.size() - 1)
			return y.back();
		return y[i] + (y[i + 1] - y[i]) * (t - i);
	}
};

// --- Resonance sliders [C-I, C-II] --------------------------------------------
// Model 2800: the output of the 4023 (pin 10) comes back to its resonance
// input (pin 2, R5 100 ohm to ground inside) by two ways: R64 100k, and the
// RESONANCE slider P2 (100k linear, between the output and ground) through
// R12 12k. Inside the module that input is the damping of the loop: the slider
// at MIN sends the most. What the 100 ohm keep of the output, for a slider
// position r (0 at MIN, 1 at SELF OSC):
inline float resonanceFraction4023(float r) {
	float p = 1.f - clampf(r, 0.f, 1.f);  // the wiper, from the grounded end
	return 100.f * (1.f / 100100.f + p / (12100.f + 100e3f * p * (1.f - p)));
}
// Models 2810 to 2823: the output (pin 10) goes through the RESONANCE slider
// R73 (100k linear, between the output and ground) and R12 22k to the
// inverting input (pin 2, 3.3k to ground inside the 4035 and the 4075). Here
// the slider at MAX sends the most.
inline float resonanceFractionII(float r) {
	r = clampf(r, 0.f, 1.f);
	return r * 3.3f / (25.3f + 100.f * r * (1.f - r));
}

// --- 4023 [4023, C-I] -----------------------------------------------------------
// Two integrators in a loop: each is a CA3080 whose output current charges
// C1 or C3, 100 pF, held between the input and the output of a FET-input
// amplifier (Q1 and Z2, Q2 and Z4; C2 and C4, 1000 pF to ground, only see a
// voltage that does not move). With g the transconductance of a CA3080 and
// y1, y2 the outputs of the two amplifiers (pins 9 and 10):
//   C dy1/dt = -g (y2 / 620 - vin)           R3 61.9k and R1 100 ohm; vin on R2 100 ohm
//   C dy2/dt = -g (vres - y1 / 151 - y2 / 624)   R9 15k, R7 61.9k and R6 100 ohm
// A lowpass of two poles, 12 dB per octave, of gain 620 from pin 1 to pin 10,
// at w0 = (g / C) / 306. R7 feeds the output back the wrong way round, which
// alone would make the loop oscillate; what the RESONANCE slider sends to the
// resonance input vres (R5 100 ohm) damps it. Q = (1 / 306) / (a - 1 / 624)
// where a is resonanceFraction4023(): 0.43 at MIN ("Resonance 1/2 to self
// oscillate" [Manual, specifications]), 30 near 0.8 ("Maximum usable Q: 30"),
// and the loop oscillates above 0.86. At that point y1 is half of y2
// (sqrt(151 / 620)): "the sine wave on pin 9 is exactly half the amplitude of
// the sine wave on pin 10" [Service 3.4].
static constexpr float k23Out = 100.f / 62000.f;   // of y2 at the + input of Z1
static constexpr float k23NodeG = 1.f / 15e3f + 1.f / 61.9e3f + 1.f / 100.f;
static constexpr float k23Y1 = 1.f / 15e3f / k23NodeG;    // of y1 at the - input of Z3
static constexpr float k23Y2 = 1.f / 61.9e3f / k23NodeG;  // of y2 at the same input
// (g / C) over w0.
static const float k23Loop = 1.f / std::sqrt(k23Out * k23Y1);
// A CA3080 is a differential pair: its output current is Iabc tanh(v / 2Vt).
// The 100 ohm dividers keep v to a few millivolts for the signals of the
// instrument (8 mV for 5 V at the output).
//
// The oscillation is held by CR1 and CR2: the output divided by R10 8.2k and
// R11 470 ohm reaches the resonance input through the two diodes head to
// tail, which start to conduct when the output passes 8 V and then damp the
// loop. The sine wave of the oscillating filter is 9 to 10 V at pin 10, five
// times what a sawtooth gives there.
static constexpr float k23LimitTap = 470.f / 8670.f;
static constexpr float k23LimitOhm = 8200.f * 470.f / 8670.f + 100.f;
// Iabc comes from Q6 through R16 56k (Q3 through R17 for the other half),
// with pin 5 of the CA3080 a diode above -15 V: Q6 has no voltage left when
// the current reaches about 14 V / 56k = 0.25 mA, which is 4.8 mS (Iabc over
// 2 Vt) and 25 kHz. The filter does not go higher (est.: read from the
// resistors, not measured).
static constexpr float k23MaxHz = 0.25e-3f / kTwoVt / (2.f * kPi * 100e-12f) / 306.2f;

struct Arp4023 {
	float y1 = 0.f, y2 = 0.f;
	float lastIn = 0.f;
	Table limiter;  // volts the diodes add at the resonance input, for a voltage at pin 10

	Arp4023() {
		limiter.build(-16.f, 16.f, 4097, [](float y) {
			float tap = y * k23LimitTap;
			return 100.f * (tap - diodePair(tap, k23LimitOhm)) / k23LimitOhm;
		});
	}

	void reset() {
		y1 = y2 = lastIn = 0.f;
	}

	void slope(float a1, float a2, float vin, float damping, float w, float& d1, float& d2) const {
		float vres = damping * a2 + limiter(a2);
		d1 = -w * kTwoVt * tanhFast((k23Out * a2 - vin) / kTwoVt);
		d2 = -w * kTwoVt * tanhFast((vres - k23Y1 * a1 - k23Y2 * a2) / kTwoVt);
	}

	/** One sample. vin: volts at pin 1 (on its 100 ohm); wT: 2 pi f0 over the
	rate; damping: resonanceFraction4023(). Returns pin 10, volts. */
	float process(float vin, float wT, float damping) {
		float w = wT * k23Loop;
		float mid = 0.5f * (vin + lastIn);
		float k1a, k1b, k2a, k2b, k3a, k3b, k4a, k4b;
		slope(y1, y2, lastIn, damping, w, k1a, k1b);
		slope(y1 + 0.5f * k1a, y2 + 0.5f * k1b, mid, damping, w, k2a, k2b);
		slope(y1 + 0.5f * k2a, y2 + 0.5f * k2b, mid, damping, w, k3a, k3b);
		slope(y1 + k3a, y2 + k3b, vin, damping, w, k4a, k4b);
		y1 += (k1a + 2.f * k2a + 2.f * k3a + k4a) * (1.f / 6.f);
		y2 += (k1b + 2.f * k2b + 2.f * k3b + k4b) * (1.f / 6.f);
		// The two amplifiers cannot leave their supplies.
		if (!(y1 > -kRail && y1 < kRail))
			y1 = std::isfinite(y1) ? clampf(y1, -kRail, kRail) : 0.f;
		if (!(y2 > -kRail && y2 < kRail))
			y2 = std::isfinite(y2) ? clampf(y2, -kRail, kRail) : 0.f;
		lastIn = vin;
		return y2;
	}
};

// --- 4035 [4035, C-II, Huovilainen] ---------------------------------------------
// "A 4-pole (24 dB/oct) design built around Moog's transistor ladder"
// [ref/arptech_40235_index.html]: four pairs of a CA3086 with C5, C2, C4 and
// C1, 0.01 uF, between their emitters, above the pair Z2C/Z2B that the
// exponential current feeds. With u the voltage across a capacitor over 2 Vt:
//   du1/dt = w (tanh(x) - tanh(u1)),  du(n)/dt = w (tanh(u(n-1)) - tanh(u(n)))
// where x is the voltage between the two bases of the bottom pair over 2 Vt
// and w = I / (4 C Vt) [Huovilainen].
//
// In front of it, the "signal limiter, level shifter": the pair Z2E/Z2D, the
// two inputs on its bases (pins 1 and 2, 3.3k to ground each), R8 and R12 1k
// in its emitters, R9 56k to -15 V for both (0.254 mA), R5 and R6 1k in its
// collectors, which are the bases of the bottom pair. The voltage v between
// the two inputs and the share z (-1..1) of the current that changes side:
//   v = 2 Vt atanh(z) + 0.254 V * z,   bases: 0.254 V * z
// Small signals come out multiplied by 0.83; nothing more than 0.254 V can.
static constexpr float k35PairVolts = 1000.f * (15.f - 0.777f) / 56e3f;
// Behind it, the two sides of the last capacitor go through the followers Q1
// and Q2, C6 and C7 1 uF, and the difference amplifier Z5 (R26, R27 10.7k,
// R24, R25 787k): 73.6 times. One sawtooth, 12.7 mV at pin 1, is 0.78 V at
// pin 10: "VCF output: +1 V, -1 V" [Service 4.6, TP-2].
static constexpr float k35OutGain = 787.f / 10.7f;
// The two capacitors do not see the same resistance: C6 has R26 and R25 in
// series behind it (0.2 Hz), C7 only R27 before the virtual ground of Z5
// (14.9 Hz). Under 15 Hz the amplifier loses half of the signal.
static constexpr float k35CouplingHzA = 1.f / (2.f * kPi * 1e-6f * 797.7e3f);
static constexpr float k35CouplingHzB = 1.f / (2.f * kPi * 1e-6f * 10.7e3f);
// The loop: resonanceFractionII() of pin 10 on the inverting input. Its gain
// is 0.83 * 73.6 * 0.130 = 8 with the slider at MAX; four equal poles
// oscillate from 4, which the slider reaches at 0.81.
//
// The current of the ladder is one side of the pair Z1D/Z1E, 0.96 mA for both
// (R14 15k): far more than the 0.1 mA that 16 kHz ask. Nothing in the module
// stops the filter in the audio range; the solver does (see kMaxCutoffPerRate).

struct Arp4035 {
	float u[4] = {};
	float lastIn = 0.f;
	float dcA = 0.f, dcB = 0.f;  // what C6 and C7 hold, volts at the last capacitor
	float kA = 0.f, kB = 0.f;
	Table pair;  // voltage between the inputs -> voltage between the bases, over 2 Vt

	Arp4035() {
		pair.build(-1.6f, 1.6f, 8193, [](float v) {
			// Newton on z, from the straight line through the origin.
			float z = clampf(v / (k35PairVolts + kTwoVt), -0.9999f, 0.9999f);
			for (int i = 0; i < 30; i++) {
				float f = kTwoVt * std::atanh(z) + k35PairVolts * z - v;
				float slope = kTwoVt / (1.f - z * z) + k35PairVolts;
				z = clampf(z - f / slope, -0.99999f, 0.99999f);
			}
			return k35PairVolts * z / kTwoVt;
		});
		setSampleRate(192000.f);
	}

	void setSampleRate(float sr) {
		kA = 1.f - std::exp(-2.f * kPi * k35CouplingHzA / sr);
		kB = 1.f - std::exp(-2.f * kPi * k35CouplingHzB / sr);
	}

	void reset() {
		u[0] = u[1] = u[2] = u[3] = lastIn = dcA = dcB = 0.f;
	}

	/** Pin 10 for a voltage across the last capacitor (over 2 Vt). */
	float output(float u4) const {
		float v = kTwoVt * u4;
		return clampf(k35OutGain * (v - 0.5f * (dcA + dcB)), -kRail, kRail);
	}

	void slope(const float* s, float vin, float feedback, float w, float* d) const {
		float x = pair(vin - feedback * output(s[3]));
		float t0 = tanhFast(s[0]), t1 = tanhFast(s[1]), t2 = tanhFast(s[2]), t3 = tanhFast(s[3]);
		d[0] = w * (tanhFast(x) - t0);
		d[1] = w * (t0 - t1);
		d[2] = w * (t1 - t2);
		d[3] = w * (t2 - t3);
	}

	/** One sample. vin: volts at pin 1; wT: 2 pi cutoff over the rate;
	feedback: resonanceFractionII(). Returns pin 10, volts. */
	float process(float vin, float wT, float feedback) {
		float mid = 0.5f * (vin + lastIn);
		float k1[4], k2[4], k3[4], k4[4], s[4];
		slope(u, lastIn, feedback, wT, k1);
		for (int i = 0; i < 4; i++)
			s[i] = u[i] + 0.5f * k1[i];
		slope(s, mid, feedback, wT, k2);
		for (int i = 0; i < 4; i++)
			s[i] = u[i] + 0.5f * k2[i];
		slope(s, mid, feedback, wT, k3);
		for (int i = 0; i < 4; i++)
			s[i] = u[i] + k3[i];
		slope(s, vin, feedback, wT, k4);
		for (int i = 0; i < 4; i++) {
			u[i] += (k1[i] + 2.f * k2[i] + 2.f * k3[i] + k4[i]) * (1.f / 6.f);
			// The capacitors cannot hold more than a few Vt: this only catches
			// what a not-a-number at the input would do.
			if (!(u[i] > -50.f && u[i] < 50.f))
				u[i] = 0.f;
		}
		lastIn = vin;
		float out = output(u[3]);
		float v = kTwoVt * u[3];
		dcA += kA * (v - dcA);
		dcB += kB * (v - dcB);
		return out;
	}
};

// --- 4075 [4075, C-II, Mod] ------------------------------------------------------
// ARP's own four poles (T. Gillette and A. Pearlman, 1974). Each stage is a
// pair of PNP transistors (2N5087) whose two collector currents go to the two
// inputs of a quarter of an LM3900, a "Norton" amplifier that takes their
// difference and integrates it on C1 to C4, 4700 pF. The bases see the stage
// before and the output of the stage itself through 12.1k, on 220 ohm to the
// middle of the supply: 1/56 of the difference. With I the current of a pair:
//   C dV(n)/dt = I tanh((V(n-1) - V(n)) / (56 * 2 Vt))
// One pole at I / (2 pi C * 2.9 V), bent by a tanh of 2.9 V: much less than a
// ladder bends.
static constexpr float k75Divider = 12320.f / 220.f;
static constexpr float k75StageVolts = k75Divider * kTwoVt;
// In front, the same "signal limiter" as the 4035 but without resistors in
// the emitters: the pair Q9/Q10 shares the 0.256 mA of R24 56k between the
// 220 ohm of the two bases of the first stage: 56 mV tanh(v / 2 Vt) between
// them, which the first stage reads as 3.15 V tanh(v / 2 Vt). Small signals
// are multiplied by 61, as much as in the 4035 (0.83 * 73.6): the two modules
// are exchanged "with no modifications" [Service 1.4.3]. The output is never
// more than 3.15 V, which is what holds the oscillation.
static constexpr float k75InputVolts = k75Divider * 220.f * (15.f - 0.65f) / 56e3f;
// The fourth stage goes to pin 10 through C6 10 uF, into the 100k of the
// RESONANCE slider: 0.16 Hz.
static constexpr float k75CouplingHz = 1.f / (2.f * kPi * 10e-6f * 100e3f);
// The design error. The four pairs take their current from the collector of
// Q14 (the exponential converter, emitter on 0 V) through R2, R7, R12 and R17,
// 4.7k. Their emitters are a diode above the middle of the supply, which
// Q15/Q16 make from the -15 V: (-15 + 1.3) / 2 + 0.65 = -6.2 V, so -5.55 V.
// The collector of Q14 cannot rise above its base, 0.7 V under 0 V, by more
// than half a volt: -0.2 V. That leaves 5.35 V across 4.7k: 1.14 mA per stage,
// whatever the control voltage asks:
//   1.14 mA / (2 pi * 4700 pF * 2.9 V) = 13.3 kHz
// for the four poles, where the response is already 12 dB down (it is 3 dB
// down at 5.8 kHz). "R2, R7, R12, R17 should be changed to 2k2 for improved
// cut-off range" [4075 note 7, Mod]. The drops across the junctions are
// (est.); sellers of clones quote "12 kHz" for the original.
static constexpr float k75MaxAmps = (-0.2f + 5.55f) / 4.7e3f;
static constexpr float k75MaxHz = k75MaxAmps / (2.f * kPi * 4700e-12f * k75StageVolts);
/** The pole frequency the 4075 gives when the control voltage asks for `hz`:
the same up to its ceiling, rounded over the last 3 % (est.: the knee of a
transistor that saturates). */
inline float cutoff4075(float hz) {
	const float knee = 0.03f * k75MaxHz;
	float over = (k75MaxHz - hz) / knee;
	if (over > 20.f)
		return hz;
	return k75MaxHz - knee * std::log1p(std::exp(clampf(over, -20.f, 20.f)));
}

struct Arp4075 {
	float v[4] = {};
	float lastIn = 0.f;
	float dc = 0.f, kDc = 0.f;  // C6

	Arp4075() {
		setSampleRate(192000.f);
	}

	void setSampleRate(float sr) {
		kDc = 1.f - std::exp(-2.f * kPi * k75CouplingHz / sr);
	}

	void reset() {
		v[0] = v[1] = v[2] = v[3] = lastIn = dc = 0.f;
	}

	void slope(const float* s, float vin, float feedback, float w, float* d) const {
		float in = k75InputVolts * tanhFast((vin - feedback * (s[3] - dc)) / kTwoVt);
		const float a = w * k75StageVolts, b = 1.f / k75StageVolts;
		d[0] = a * tanhFast((in - s[0]) * b);
		d[1] = a * tanhFast((s[0] - s[1]) * b);
		d[2] = a * tanhFast((s[1] - s[2]) * b);
		d[3] = a * tanhFast((s[2] - s[3]) * b);
	}

	/** One sample. vin: volts at pin 1; wT: 2 pi cutoff over the rate (after
	cutoff4075()); feedback: resonanceFractionII(). Returns pin 10, volts. */
	float process(float vin, float wT, float feedback) {
		float mid = 0.5f * (vin + lastIn);
		float k1[4], k2[4], k3[4], k4[4], s[4];
		slope(v, lastIn, feedback, wT, k1);
		for (int i = 0; i < 4; i++)
			s[i] = v[i] + 0.5f * k1[i];
		slope(s, mid, feedback, wT, k2);
		for (int i = 0; i < 4; i++)
			s[i] = v[i] + 0.5f * k2[i];
		slope(s, mid, feedback, wT, k3);
		for (int i = 0; i < 4; i++)
			s[i] = v[i] + k3[i];
		slope(s, vin, feedback, wT, k4);
		for (int i = 0; i < 4; i++) {
			v[i] += (k1[i] + 2.f * k2[i] + 2.f * k3[i] + k4[i]) * (1.f / 6.f);
			if (!(v[i] > -20.f && v[i] < 20.f))
				v[i] = 0.f;
		}
		lastIn = vin;
		float out = v[3] - dc;
		dc += kDc * (v[3] - dc);
		return out;
	}
};

// The Runge-Kutta method is stable while the step times the farthest pole
// stays under 2.78. A ladder whose loop has a gain k has its farthest pole at
// w (1 + k^(1/4)): with k = 8, the cutoff must stay under 0.16 of the rate,
// 30 kHz at 192 kHz.
static constexpr float kMaxCutoffPerRate = 0.16f;

}  // namespace odyssey
