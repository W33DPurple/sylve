// The lo pass gate, after the circuit analysis of J. Parker and S. D'Angelo,
// "A Digital Model of the Buchla Lowpass-Gate", DAFx-13 (2013): equation and
// table numbers below refer to that paper. Three parts, as in the hardware:
//
//   control voltage -> vactrol lag -> LED driver -> LED current -> resistance
//   resistance Rf (twice, one vactrol per filter arm) -> two-pole audio filter
//
// The mode switch only changes two components of the audio filter (Table 1).
#pragma once
#include <algorithm>
#include <cmath>

namespace easel {

enum GateMode { GATE_LOPASS, GATE_COMBO, GATE_VCA };

struct LoPassGate {
	// Normalised light level of the vactrol, 0..1 (also drives the panel light).
	float vac = 0.f;
	double sx = 0.0, so = 0.0, sd = 0.0;
	static constexpr double kC1 = 910e-12;
	static constexpr double kR = 2.2e6;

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

	/** `control` is 0..1 for 0..10 V at the control input. */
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

		// Table 1: C3 closes the feedback loop in lowpass mode only, and the
		// VCA position shunts R with a small resistor.
		// Gate 1 of the 208 (card 10, B2080-10A) against the 292 of the paper:
		// C6 is 910 pF where the paper has 1 nF, C5 220 pF and C7 4.7 nF are
		// the same, and the resistor to ground R34 is 2.2 M instead of 5 M.
		// The VCA position of the 208 (R35 15k shunt, input gain raised by
		// R21 18k in the feedback tee: 126.5k / 66k = 1.92) is NOT used here:
		// it only balances with the 208's own lamp driver, which sums slider
		// and CV through 120k each into R37 + R38 (11k) and could not be read
		// completely. The 292 pair (5k, 1.68) is kept with the 292 driver.
		const double C1 = kC1, C2 = 220e-12;
		const double C3 = mode == GATE_LOPASS ? 4.7e-9 : 0.0;
		const double R = mode == GATE_VCA ? 5e3 : kR;
		const double rf = resistance(10.0 * lit);

		// Equations 5 and 6, with unity feedback (the original has no
		// resonance amplifier).
		const double a1 = 1.0 / (C1 * rf);
		const double a2 = -(1.0 / rf + 1.0 / R) / C1;
		const double b1 = 1.0 / (C2 * rf);
		const double b2 = -2.0 / (C2 * rf);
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

		// In the VCA position the switch also raises the input stage gain by
		// 4 to 5 dB, which makes up for the loss in the shunt resistor.
		return (float) (mode == GATE_VCA ? 1.68 * yo : yo);
	}
};

}  // namespace easel
