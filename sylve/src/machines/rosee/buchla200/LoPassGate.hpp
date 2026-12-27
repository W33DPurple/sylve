// Model 292 Quad Lopass Gate. One gate is the model of the Easel replica
// (EASEL/src/dsp/LoPassGate.hpp, same author, GPL), which follows the circuit
// analysis of J. Parker and S. D'Angelo, "A Digital Model of the Buchla
// Lowpass-Gate", DAFx-13 (2013): equation and table numbers below refer to
// that paper, which analyses this very module. Three parts, as in the
// hardware:
//
//   control voltage -> vactrol lag -> LED driver -> LED current -> resistance
//   resistance Rf (twice, one photoresistor per filter arm) -> audio filter
//
// Component values are those of the 292C drawing (Buchla & Associates,
// B2920C, 9/25/77, ref/Buchla_2920C_200.jpg; section C shown, the three
// others are the same), which agree with the tables of the paper:
//   driver (IC9): pot 10k from +15 V through R2 150k, jack through R6 100k,
//     R8 20k trimmer, R9 33k, R10 4.7k, D1 1N5228B (3.9 V), R11 470 ohms;
//   filter: C5 910 pF with R26 4.7 M to ground (the paper has 1 nF and 5 M),
//     C3 220 pF, C4 .0047 uF;
//   C2 .002 uF and R5 470k across R6: a fast edge at the jack gets a short
//     extra push.
//   The four outputs go through R29 33k each to IC13, whose gain is
//     1 + R125 30k / R124 10k = 4: "all" is their plain sum.
#pragma once
#include "../../../core/Quantum.hpp"
#include "Common.hpp"

namespace b292 {

using b200::clampf;
using b200::sanitize;

/** The mode switch, top to bottom. */
enum GateMode { MODE_LOPASS, MODE_COMBO, MODE_GATE };

struct LoPassGate {
	// Normalised light level of the vactrol, 0..1.
	float vac = 0.f;
	double sx = 0.0, so = 0.0, sd = 0.0;
	static constexpr double kC1 = 910e-12;   // C5
	static constexpr double kR = 4.7e6;      // R26

	void reset() {
		vac = 0.f;
		sx = so = sd = 0.0;
	}

	/** LED driver and vactrol (section 3 of the paper): control voltage `vb`
	in volts to the resistance of each photoresistor in ohms. The offset
	trimmer is fully down and the scale trimmer fully up, which closes the gate
	at 0 V and opens it completely at 10 V. */
	static double resistance(double vb) {
		// Table 2
		const double R3 = 150e3, R5 = 100e3, R6 = 20e3, R7 = 33e3, R8 = 4.7e3, R9 = 470.0;
		const double R1 = 0.9999 * 10e3, R2 = 0.0001 * 10e3;
		const double Vs = 15.0;
		// Zener, op-amp gain, LED
		const double VB = 3.9, G = 2e5, VT = 26e-3, n = 3.9696;
		// The paper stops its model at 10 uA, where each photoresistor is still
		// 35 megohms and bass leaks through a closed gate. A dark vactrol goes
		// far higher, so the driver law is followed further down here.
		const double ifMin = 1e-8, ifMax = 40e-3;
		// Spline standing in for the Lambert function, and its linear end
		const double k0 = 1.468e2, k1 = 4.9202e-1, k2 = 4.1667e-4, k3 = 7.3915e-9;
		const double kl = 6.3862;
		const double gamma = 1e-4;

		const double alpha = 1.0 + (R6 + R7) * (1.0 / R3 + 1.0 / R5);
		const double beta = (1.0 / alpha - 1.0) / (R6 + R7) - 1.0 / R8;
		const double bound = 600.0 * alpha * n * VT / (G * (R6 + R7 - 1.0 / (alpha * beta)));

		double ia = vb / R5 + Vs / (R3 * (1.0 + R1 / R2));
		double v3;
		if (ia <= -bound) {
			v3 = -ia / (alpha * beta);
		}
		else if (ia < bound) {
			double x = G * ia * (R6 + R7 - 1.0 / (alpha * beta)) / (alpha * n * VT);
			double w = k0 + x * (k1 + x * (k2 + x * k3));
			v3 = -(alpha / G) * n * VT * w - ia / (alpha * beta);
		}
		else {
			v3 = kl * alpha / G * n * VT - ia * (R6 + R7);
		}

		double current;
		if (ia <= alpha * (ifMin - beta * v3))
			current = ifMin;
		else if (ia <= VB / (R6 + R7))
			current = beta * v3 + ia / alpha;
		else if (ia <= (gamma * G * VB + alpha * R9 * (VB * beta + ifMax)) / (gamma * G * (R6 + R7) + R9))
			current = gamma * G * (ia * (R6 + R7) - VB) / (alpha * R9) - beta * VB + ia / alpha;
		else
			current = ifMax;
		current = std::min(std::max(current, ifMin), ifMax);

		// Equation 39
		return 1136.2129956 + 3.4645912 / std::pow(current, 1.4);
	}

	/** 1 / resistance against the light level (0..1 for 0..10 V at the
	driver), read from a table: the driver law costs a power and several
	divisions, four gates would pay it at every sample. 4096 steps of 2.4 mV;
	the conductance is what the filter uses, and it is smooth where the
	resistance is not (it goes to nothing as the lamp goes out). */
	static constexpr int kTableSize = 4096;
	static const float* table() {
		static float values[kTableSize + 2];
		static qt::Built ready{false};
		if (!ready) {
			for (int i = 0; i < kTableSize + 2; i++)
				values[i] = (float) (1.0 / resistance(10.0 * i / kTableSize));
			ready = true;
		}
		return values;
	}
	static double conductance(float lit) {
		const float* values = table();
		float x = std::min(std::max(lit, 0.f), 1.f) * kTableSize;
		int i = (int) x;
		float f = x - i;
		return values[i] + f * (values[i + 1] - values[i]);
	}

	/** `control` is 0..1 for 0..10 V at the driver. */
	float step(float in, float control, int mode, float sampleRate) {
		control = std::min(std::max(control, 0.f), 1.f);

		// Vactrol lag (section 3.2): about 12 ms to light up, 250 ms to fade,
		// both shorter while the lamp is bright. One-pole, trapezoidal.
		float bright = 1.f - 0.9f * vac;
		float tau = control > vac ? 0.0005f + 0.012f * bright : 0.005f + 0.25f * bright;
		float g = 0.5f / (tau * sampleRate);
		float v = (control - vac) * g / (1.f + g);
		float lit = vac + v;
		vac = lit + v;
		return stepLit(in, lit, mode, sampleRate);
	}

	/** The filter alone, for a light level worked out elsewhere (ROSEE's gate
	that remembers, Dew.hpp). */
	float stepLit(float in, float lit, int mode, float sampleRate) {
		// Table 1: C3 closes the feedback loop in lowpass mode only, and the
		// gate position shunts R with a small resistor.
		const double C1 = kC1, C2 = 220e-12;
		const double C3 = mode == MODE_LOPASS ? 4.7e-9 : 0.0;
		const double R = mode == MODE_GATE ? 5e3 : kR;
		const double gf = conductance(lit);   // 1 / Rf

		// Equations 5 and 6, with unity feedback (the original has no
		// resonance amplifier).
		const double a1 = gf / C1;
		const double a2 = -(gf + 1.0 / R) / C1;
		const double b1 = gf / C2;
		const double b2 = -2.0 * gf / C2;
		const double b3 = b1;
		const double b4 = C3 / C2;
		const double d1 = 1.0, d2 = -1.0;

		// Equations 14 to 22: trapezoidal integration with the delay-free
		// loop solved, which stays stable while Rf is being modulated.
		const double h = 0.5 / sampleRate;
		const double dx = 1.0 / (1.0 - b2 * h);
		const double dO = 1.0 / (1.0 - a2 * h);
		const double den = 1.0 / (1.0 - dx * (h * h * b3 * dO * a1 + b4 * h * d1 * dO * a1 + b4 * d2));
		const double x = in;
		const double yx = (sx + h * b1 * x + h * b3 * dO * so + h * b4 * sd + b4 * d1 * dO * so) * dx * den;
		const double yo = (so + h * a1 * yx) * dO;
		const double yd = sd + (d1 * yo + d2 * yx) / h;
		sx += 2.0 * h * (b1 * x + b2 * yx + b3 * yo + b4 * yd);
		so += 2.0 * h * (a1 * yx + a2 * yo);
		sd = -sd - 2.0 * (d1 * yo + d2 * yx) / h;

		// In the gate position the switch also raises the input stage gain by
		// 4 to 5 dB, which makes up for the loss in the shunt resistor.
		return (float) (mode == MODE_GATE ? 1.68 * yo : yo);
	}
};

struct Params {
	float level[4] = {0.f, 0.f, 0.f, 0.f};   // the knobs, "zero" to "max"
	int mode[4] = {MODE_COMBO, MODE_COMBO, MODE_COMBO, MODE_COMBO};
};

struct Inputs {
	float audio[4] = {};
	float cv[4] = {};
};

struct Outputs {
	float out[4] = {};
	float all = 0.f;
	float light[4] = {};   // the vactrols, 0..1 (not shown on the hardware)
};

struct Engine {
	float sampleRate = 48000.f;
	LoPassGate gate[4];
	float cvZ[4] = {};
	float edgeCoef = 0.f;

	Engine() {
		// Filled here, not at the first sample.
		LoPassGate::table();
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		// C2 x R5 = .002 uF x 470k = 0.94 ms
		edgeCoef = 1.f - std::exp(-1.f / (0.94e-3f * sampleRate));
	}

	void reset() {
		for (int i = 0; i < 4; i++) {
			gate[i].reset();
			cvZ[i] = 0.f;
		}
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float all = 0.f;
		for (int i = 0; i < 4; i++) {
			// The pot gives 15 V / 150k = 100 uA at "max", the jack the same
			// at 10 V: the knob is worth 0 to 10 V, and the two add up.
			float cv = sanitize(in.cv[i]);
			// R5 + C2 across R6: what moves faster than 0.94 ms counts
			// 100k / 470k more.
			cvZ[i] += edgeCoef * (cv - cvZ[i]);
			float control = clampf(p.level[i], 0.f, 1.f) + 0.1f * (cv + 0.213f * (cv - cvZ[i]));
			float y = gate[i].step(sanitize(in.audio[i]), control, p.mode[i], sampleRate);
			if (!std::isfinite(y)) {
				gate[i].reset();
				y = 0.f;
			}
			// The output amplifiers run on +/-15 V.
			y = clampf(y, -12.f, 12.f);
			out.out[i] = y;
			out.light[i] = gate[i].vac;
			all += y;
		}
		out.all = clampf(all, -12.f, 12.f);
	}
};

}  // namespace b292
