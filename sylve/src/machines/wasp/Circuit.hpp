// The analog half of the Wasp that makes its sound: the CMOS inverter used as
// an amplifier, the state-variable filter built from three of them and two
// transconductance amplifiers, and the VCA with its inverter output stage.
// Free of <rack.hpp> so it can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments of src/dsp by their short name:
//   [Manual] Electronic Dream Plant, "Wasp Performer's Manual", 1978
//       (ref/polynominal_edp-wasp-manual.pdf): the panel drawing (p. 2 and 7),
//       what every control does (p. 3 to 5),
//       https://www.polynominal.com/edp-wasp/edp-wasp-manual.pdf
//   [Tech] its "Technical Data" page (p. 6): ranges of the bend, the glide,
//       the control oscillator, the filter and the two envelope generators
//   [Test n] Key Micro Systems Ltd, "Test instructions - Wasp", J. A. Gaeth,
//       20 March 1981, eleven sheets, step n (pages 2 to 12 of
//       ref/polynominal_edp-wasp-service-manual.pdf): voltages and waveforms
//       at the test points, the division factors of every note,
//       https://www.polynominal.com/edp-wasp/edp-wasp-service-manual.pdf
//   [Sch] the circuit diagram in the same file: the hand-drawn "Wasp
//       synthesiser p.c.b." sheet (page 13) and its section-by-section
//       redrawing (pages 14 to 26), from which the component values below
//       were read ("[Sch] R30" and so on). Supply: +5 V from a 78L05 (IC13),
//       single rail. Where the two drawings differ, the hand-drawn one is
//       followed and the difference is noted.
//   [4069] Texas Instruments, CD4069UB data sheet SCHS054E
//       (ref/CD4069UB_datasheet_TI.pdf): static characteristics at VDD = 5 V,
//       Fig. 2 and 3 (typical transfer and supply current), Fig. 4 and 6
//   [SCHA004] Texas Instruments, "Understanding buffered and unbuffered
//       CD4xxxB series device characteristics"
//       (ref/TI_SCHA004_buffered_unbuffered_CD4xxxB.pdf), Fig. 8: linear gain
//       of an unbuffered gate, 28 dB at VDD = 5 V
//   [AN-88] National Semiconductor, "CMOS linear applications", 1973
//       (ref/AN88_CMOS_linear_applications_National.pdf): the inverter with
//       feedback biases itself on the steep part of its transfer curve
//   [3080] Intersil, CA3080 data sheet (ref/CA3080_datasheet.pdf):
//       transconductance proportional to the bias current, 9600 uS at 500 uA
//   [3900] Texas Instruments, LM3900 data sheet (ref/LM3900_datasheet_TI.pdf):
//       current-differencing amplifier, mirror gain 0.9 to 1.1, inverting
//       input bias 30 nA typical
//   [40103] Texas Instruments, CD40103B data sheet
//       (ref/CD40103B_datasheet_TI.pdf): synchronous preset, the count of a
//       divider is the number at its inputs plus one
//   [Haible] J. Haible, "wasp filter clone works", synth-diy list, 26 January
//       1998 (ref/haible_wasp_filter_notes_schmitzbits.txt): the inverters are
//       the dominant source of distortion, the maximum Q is lower than on
//       other state-variable filters
//   [A-124] Doepfer, A-124 Wasp filter manual (ref/Doepfer_A124_manual.pdf):
//       a module made from this circuit; "the filter can't go into self
//       oscillation"
//   [Brown] D. Brown, "WASP synthesizer", repair notes
//       (ref/modularsynthesis_wasp_repair.html): the two 555 master
//       oscillators, the phase-locked loops for the glide, a bleed of the
//       control oscillator into the pitch at minimum,
//       https://modularsynthesis.com/wasp/wasp.htm
//   [Poly] polynominal.com, "EDP Wasp" (ref/polynominal_edp_wasp_page.html):
//       "VCF is resonant (but not self-oscillating)"
// Whatever is not from one of them is marked "(est.)".
//
// Voltages are the volts of the circuit, between 0 V and the +5 V rail.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wasp {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline double clampd(double x, double lo, double hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What a jack may bring: anything. Not-a-number and infinities become 0. */
inline float sane(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

// --- Supply and junctions -----------------------------------------------------
static constexpr double kVdd = 5.0;       // 78L05 [Sch IC13]; "+5 volt supplies" [Test 6]
static constexpr double kVt = 0.02585;    // kT/q at 300 K
// The 1N914/1N4148 of the drawings, by the usual model parameters of that
// diode: saturation current 2.5 nA, emission coefficient 1.75 (est.).
static constexpr double kDiodeIs = 2.5e-9;
static constexpr double kDiodeVt = 1.75 * kVt;

/** Current of two diodes head to tail for a voltage across them, and its
slope. Past 0.9 V the exponential is continued by its tangent, so that a
solver that overshoots stays finite. */
inline double diodePair(double v, double& slope) {
	const double limit = 0.9;
	double a = std::fabs(v);
	double u = std::min(a, limit) / kDiodeVt;
	double e = std::exp(u), inv = 1. / e;
	double i = kDiodeIs * (e - inv);
	slope = kDiodeIs * (e + inv) / kDiodeVt;
	if (a > limit)
		i += slope * (a - limit);
	return v < 0. ? -i : i;
}

// --- CD4069UB inverter at 5 V ---------------------------------------------------
// One inverter is an N-channel and a P-channel transistor, drains together
// [4069]. Each is given the square law with its two regions and a slope in
// saturation:
//   - 0.8 mA/V2 for both: "output low (sink) current, VO = 0.4 V, VIN = 5 V,
//     VDD = 5 V: 1 mA typical", and the same figure for the source current at
//     4.6 V [4069 6.6]. (The law then gives more than the 4.2 mA of Fig. 4 with
//     the gate at 5 V; an amplifier never has its gate there.)
//   - thresholds 1.8 V (N) and 1.5 V (P): on Fig. 3 the supply current at 5 V
//     flows for inputs between about 1.75 V and 3.5 V. The inverter with
//     feedback then settles at 2.65 V, not at half the supply, and the
//     low-pass output of the filter at 3 x 2.65 - 5 = 2.95 V: "it will
//     typically sit at about +3 volts" [Test 31]. (est.)
//   - slope 0.12 /V: it makes the gain of the inverter 25 at its bias point,
//     the "28 dB" of an unbuffered gate at VDD = 5 V [SCHA004 Fig. 8]. (est.)
// With these the transfer curve is that of Fig. 2 and 3 of [4069]: 5 V up to
// 1.8 V at the input, 4 V at 2.6 V, the steep part over 0.13 V, a tail that
// reaches 0 V at 3.5 V. Around its bias point the pair is almost linear (the
// two square laws cancel); what it adds to the sound is the fall of its gain
// when the output comes within 0.85 V of ground or of the supply, where one
// transistor leaves saturation, and it does so at different distances on the
// two sides.
static constexpr double kMosK = 0.8e-3;
static constexpr double kVtn = 1.8, kVtp = 1.5;
static constexpr double kLambda = 0.12;

/** Drain current of one transistor for its gate and drain voltages, both
counted from its source, with the two slopes. */
inline double mosCurrent(double vgs, double vds, double vt, double& dGate, double& dDrain) {
	double vov = vgs - vt;
	if (vov <= 0.) {
		dGate = dDrain = 0.;
		return 0.;
	}
	double clm = 1. + kLambda * vds;
	if (vds < vov) {
		double f = vov * vds - 0.5 * vds * vds;
		dGate = kMosK * vds * clm;
		dDrain = kMosK * ((vov - vds) * clm + kLambda * f);
		return kMosK * f * clm;
	}
	double half = 0.5 * kMosK * vov * vov;
	dGate = kMosK * vov * clm;
	dDrain = half * kLambda;
	return half * clm;
}

/** Current that leaves the output of an inverter for the voltages at its
input and at its output; dIn and dOut are its slopes (both negative). */
inline double inverterCurrent(double vin, double vout, double& dIn, double& dOut) {
	double ng, nd, pg, pd;
	double in = mosCurrent(vin, vout, kVtn, ng, nd);
	double ip = mosCurrent(kVdd - vin, kVdd - vout, kVtp, pg, pd);
	dIn = -pg - ng;
	dOut = -pd - nd;
	return ip - in;
}

/** Output of an inverter with nothing connected to it (its transfer curve). */
inline double inverterTransfer(double vin) {
	double lo = 0., hi = kVdd, a, b;
	for (int i = 0; i < 60; i++) {
		double mid = 0.5 * (lo + hi);
		if (inverterCurrent(vin, mid, a, b) > 0.)
			lo = mid;
		else
			hi = mid;
	}
	return 0.5 * (lo + hi);
}

/** Where an inverter with a resistor from its output to its input settles. */
inline double inverterBias() {
	double lo = 0., hi = kVdd, a, b;
	for (int i = 0; i < 60; i++) {
		double mid = 0.5 * (lo + hi);
		if (inverterCurrent(mid, mid, a, b) > 0.)
			lo = mid;
		else
			hi = mid;
	}
	return 0.5 * (lo + hi);
}

// --- CA3080 ---------------------------------------------------------------------
// Output current = bias current x tanh(differential input / 2 Vt): the
// transconductance is the bias current over 52 mV, "9600 uS" at 500 uA [3080].
static constexpr double kOtaVolts = 2. * kVt;

// --- Filter [Sch "Filter", IC3, IC4, IC5; Tech; Haible] -------------------------
// A state-variable filter on one +5 V rail. IC5 (pins 1-2) sums the input,
// the low-pass output (R31 33k, with C11 68 pF across it) and a part of the
// band-pass output (R29 33k from the wiper of the 'Q' pot), with R30 33k from
// its output to its input: its output is the high-pass. Each integrator is a
// CA3080 that takes the previous output through 100k (R20, R26) and 1k (R19,
// R25) to a divider of two 33k across the supply, and feeds the input of an
// inverter with 1000 pF (C13, C12) from its output: the band-pass (pin 10),
// then the low-pass (pin 12). FILTER SELECT S6 sends one of the three to the
// VCA. "12 dB/octave roll off in low or high pass. 6 dB/octave in band pass"
// [Tech].
static constexpr double kR30 = 33e3, kR31 = 33e3, kR29 = 33e3;
static constexpr double kC11 = 68e-12;
static constexpr double kIntegratorCap = 1e-9;
// R20 + R19 + the two 33k in parallel: the 1k sees a 117.5th of the voltage,
// and 117.5k is what the output of the inverter is loaded with.
static constexpr double kOtaDivider = 100e3 + 1e3 + 16.5e3;
static constexpr double kOtaInput = 1e3 / kOtaDivider;
static constexpr double kDividerVolts = 2.5;  // two 33k across 5 V
/** Cutoff of the filter for the bias current of each CA3080. */
inline double filterHz(double amps) {
	return amps / kOtaVolts * kOtaInput / (2. * 3.14159265358979 * kIntegratorCap);
}
// 'Q' [Sch VR6 100k linear, R27, R28 100k, C9 0.22 uF, D3, D4]. The pot hangs
// from the band-pass output to C9, which is a ground for audio; its wiper
// feeds the summing inverter through R29. At the band-pass end the filter is
// as damped as it goes ("maximally flat"), at the C9 end nothing is fed back
// but what leaks: "to verge of oscillation" [Tech]. R27 and R28 make half of
// the band-pass voltage, and two diodes take it to the summing input: when
// the resonance grows past about a volt they damp it, the "automatic overload
// limiter" [Tech]. Their half-voltage sits at 2.5 V and the input of the
// inverter at 2.65 V, so that they already conduct a little at rest: that
// leak is what keeps the filter from oscillating with 'Q' at its end.
static constexpr double kQPot = 100e3, kR27 = 100e3, kR28 = 100e3, kC9 = 0.22e-6;
static constexpr double kPotEnd = 100.;  // what is left of a track at its end (est.)
// The input: the mixing resistors meet at C10 0.22 uF, which goes to the
// summing input [Sch].
static constexpr double kC10 = 0.22e-6;

/** Solves a small dense system in place by elimination with pivoting; false
if it is singular. */
template <int N>
inline bool solveLinear(double a[N][N], double b[N]) {
	for (int c = 0; c < N; c++) {
		int pivot = c;
		double best = std::fabs(a[c][c]);
		for (int r = c + 1; r < N; r++)
			if (std::fabs(a[r][c]) > best) {
				best = std::fabs(a[r][c]);
				pivot = r;
			}
		if (best < 1e-18)
			return false;
		if (pivot != c) {
			for (int k = c; k < N; k++)
				std::swap(a[c][k], a[pivot][k]);
			std::swap(b[c], b[pivot]);
		}
		double inv = 1. / a[c][c];
		for (int r = c + 1; r < N; r++) {
			double f = a[r][c] * inv;
			if (f == 0.)
				continue;
			for (int k = c + 1; k < N; k++)
				a[r][k] -= f * a[c][k];
			b[r] -= f * b[c];
		}
	}
	for (int r = N - 1; r >= 0; r--) {
		double acc = b[r];
		for (int k = r + 1; k < N; k++)
			acc -= a[r][k] * b[k];
		b[r] = acc / a[r][r];
	}
	return true;
}

static constexpr int kFilterPasses = 40;

/** The filter as its circuit: the voltages of its five nodes are found at
every step from the currents that meet at each (Newton's method, starting
from the previous step), the two integrating capacitors by the trapezoidal
rule. Nothing in it is a "filter coefficient": cutoff is the bias current of
the CA3080, Q the position of a pot. */
struct Filter {
	// What the controls and the sample rate fix.
	double dt = 1. / 192000.;
	double gUp = 1. / kQPot, gDown = 1. / kPotEnd;  // the two parts of the 'Q' pot
	double wB = 0., wS = 0., wX = 0., w0 = 0., yB = 0., yS = 0., yX = 0., y0 = 0.;
	double gC11 = 0.;
	// The mixing node: the conductance of what hangs on it.
	double gBus = 1. / 61e3;

	// Node voltages: summing input, high-pass, band-pass, low-pass, the
	// middle of R27-R28; and what follows from them.
	double s = 2.65, h = 2.5, b = 2.5, l = 2.95, x = 2.5;
	double w = 2.5, y = 2.5;
	// Capacitors: C13 and C12 (input of the inverter minus its output), C11,
	// C10, and the currents of the two CA3080 at the last step.
	double q1 = 0., q2 = 0., c11 = 0.3, c10 = 0.;
	double i1 = 0., i2 = 0.;
	int iterations = 0;  // of the last step, for the tests
	bool converged = true;

	void setSampleRate(double rate) {
		dt = 1. / rate;
		gC11 = kC11 / dt;
		setQ(0.f);
	}

	/** 'Q' knob, 0 to 1: the wiper goes from the band-pass output to C9. */
	void setQ(float knob) {
		double q = clampd(knob, 0., 1.);
		gUp = 1. / (kPotEnd + q * kQPot);
		gDown = 1. / (kPotEnd + (1. - q) * kQPot);
		// The wiper w and the top of C9, y, from the band-pass output, the
		// summing input, the middle of R27-R28 and what C9 held:
		//   (gUp + gDown + 1/R29) w - gDown y = gUp b + s / R29
		//   -gDown w + (1/R28 + gDown + C9/dt) y = x / R28 + C9/dt y'
		double g29 = 1. / kR29, g28 = 1. / kR28, cy = kC9 / dt;
		double a = gUp + gDown + g29, d = g28 + gDown + cy;
		double det = a * d - gDown * gDown;
		wB = gUp * d / det;
		wS = g29 * d / det;
		wX = gDown * g28 / det;
		w0 = gDown * cy / det;
		yB = gDown * gUp / det;
		yS = gDown * g29 / det;
		yX = a * g28 / det;
		y0 = a * cy / det;
	}

	/** The conductance of the mixing node (it changes with the switches). */
	void setBus(double siemens) {
		gBus = siemens;
	}

	/** One step. `mix` is the voltage the mixing resistors would give with
	nothing after them, `amps` the bias current of each CA3080, `warp` what
	the trapezoidal rule asks of the step so that the cutoff falls where the
	circuit puts it (1 at low frequencies). */
	void process(double mix, double amps, double warp = 1.) {
		const double g30 = 1. / kR30, g31 = 1. / kR31, g29 = 1. / kR29;
		const double g27 = 1. / kR27, g28 = 1. / kR28, gh = 1. / kOtaDivider;
		const double kd = kOtaInput / kOtaVolts;
		const double ki = warp * dt / (2. * kIntegratorCap);
		double u[5] = {s, h, b, l, x};
		bool done = false;
		iterations = 0;
		for (int it = 0; it < kFilterPasses && !done; it++) {
			iterations++;
			double us = u[0], uh = u[1], ub = u[2], ul = u[3], ux = u[4];
			double uw = wB * ub + wS * us + wX * ux + w0 * y;
			double uy = yB * ub + yS * us + yX * ux + y0 * y;
			// The two CA3080: each inverts.
			double t1 = std::tanh((uh - kDividerVolts) * kd);
			double o1 = -amps * t1, d1 = -amps * kd * (1. - t1 * t1);
			double t2 = std::tanh((ub - kDividerVolts) * kd);
			double o2 = -amps * t2, d2 = -amps * kd * (1. - t2 * t2);
			// Inputs of the two integrating inverters.
			double g1 = ub + q1 + ki * (o1 + i1);
			double g2 = ul + q2 + ki * (o2 + i2);
			double aIn, aOut, bIn, bOut, cIn, cOut, dd;
			double ia = inverterCurrent(us, uh, aIn, aOut);
			double ib = inverterCurrent(g1, ub, bIn, bOut);
			double ic = inverterCurrent(g2, ul, cIn, cOut);
			double id = diodePair(ux - us, dd);
			double ic11 = gC11 * (ul - us - c11);
			double iin = (mix - c10 - us) * gBus;

			double f[5], j[5][5] = {};
			// Summing input.
			f[0] = iin + (uh - us) * g30 + (ul - us) * g31 + ic11 + (uw - us) * g29 + id;
			j[0][0] = -gBus - g30 - g31 - gC11 + (wS - 1.) * g29 - dd;
			j[0][1] = g30;
			j[0][2] = wB * g29;
			j[0][3] = g31 + gC11;
			j[0][4] = wX * g29 + dd;
			// High-pass output.
			f[1] = ia - (uh - us) * g30 - (uh - kDividerVolts) * gh;
			j[1][0] = aIn + g30;
			j[1][1] = aOut - g30 - gh;
			// Band-pass output.
			f[2] = o1 + ib - (ub - kDividerVolts) * gh - (ub - ux) * g27 - (ub - uw) * gUp;
			j[2][0] = gUp * wS;
			j[2][1] = d1 + bIn * ki * d1;
			j[2][2] = bIn + bOut - gh - g27 - gUp * (1. - wB);
			j[2][4] = g27 + gUp * wX;
			// Low-pass output.
			f[3] = o2 + ic - (ul - us) * g31 - ic11;
			j[3][0] = g31 + gC11;
			j[3][2] = d2 + cIn * ki * d2;
			j[3][3] = cIn + cOut - g31 - gC11;
			// Middle of R27-R28.
			f[4] = (ub - ux) * g27 - (ux - uy) * g28 - id;
			j[4][0] = g28 * yS + dd;
			j[4][2] = g27 + g28 * yB;
			j[4][4] = -g27 - g28 * (1. - yX) - dd;

			double step[5] = {-f[0], -f[1], -f[2], -f[3], -f[4]};
			if (!solveLinear<5>(j, step))
				break;
			// Newton's step, shortened when it has not settled after a few
			// passes: the corners of the transistor law can send it back and
			// forth.
			double damping = it < 6 ? 1. : (it < 14 ? 0.5 : 0.25);
			double biggest = 0.;
			for (int k = 0; k < 5; k++) {
				double d = damping * clampd(step[k], -0.4, 0.4);
				u[k] = clampd(u[k] + d, -0.5, kVdd + 0.5);
				biggest = std::max(biggest, std::fabs(d));
			}
			done = biggest < 2e-7;
		}
		converged = done;
		s = u[0];
		h = u[1];
		b = u[2];
		l = u[3];
		x = u[4];
		w = wB * b + wS * s + wX * x + w0 * y;
		y = yB * b + yS * s + yX * x + y0 * y;
		const double kd2 = kOtaInput / kOtaVolts;
		double o1 = -amps * std::tanh((h - kDividerVolts) * kd2);
		double o2 = -amps * std::tanh((b - kDividerVolts) * kd2);
		q1 += ki * (o1 + i1);
		q2 += ki * (o2 + i2);
		i1 = o1;
		i2 = o2;
		c11 = l - s;
		c10 += (mix - c10 - s) * gBus * dt / kC10;
	}

	/** As it is after having been on for a while with nothing at its input:
	every output where its direct-current loop puts it. */
	void settle(double mix = 0.) {
		double bias = inverterBias();
		s = bias;
		h = b = x = w = y = kDividerVolts;
		l = 3. * bias - 2. * kDividerVolts;
		q1 = bias - b;
		q2 = bias - l;
		i1 = i2 = 0.;
		c11 = l - s;
		c10 = mix - s;
		// With the integrators fast the loop finds its rest in a few
		// milliseconds, whatever the cutoff will be.
		int n = (int) (0.03 / dt);
		for (int i = 0; i < n; i++) {
			c10 = mix - s;
			process(mix, 300e-6);
		}
		c10 = mix - s;
	}

	bool finite() const {
		return std::isfinite(s) && std::isfinite(h) && std::isfinite(b) && std::isfinite(l) && std::isfinite(x)
			&& std::isfinite(q1) && std::isfinite(q2) && std::isfinite(y);
	}
};

// --- VCA [Sch "V.C.A.", IC6, IC5 pins 9-8] ----------------------------------------
// The chosen output of the filter goes through R33 100k and C15 0.1 uF to the
// inverting input of a CA3080, which a divider of two 33k holds at 2.5 V; R36
// 33k joins it to the other input, held by two more 33k. The CA3080 sees
// 0.073 of the signal: 73 mV for a volt, which is more than it takes without
// bending (52 mV is where its tanh has lost a quarter). The VCA of the Wasp
// rounds whatever the filter makes loud.
static constexpr double kVcaInOhm = 100e3, kVcaInCap = 0.1e-6;
static constexpr double kVcaNode = 1. / (1. / 16.5e3 + 1. / (33e3 + 16.5e3));  // 12.4k
static constexpr double kVcaInput = kVcaNode / (kVcaInOhm + kVcaNode) * 33e3 / (33e3 + 16.5e3);
// Its current goes to the input of one more inverter of IC5, with the VOLUME
// pot (VR10 50k log) and R32 680 ohm from output to input: the pot is the
// gain of that stage, and the inverter can only swing between its rails, so
// that VOLUME turned up is also an overdrive.
static constexpr double kVolumePot = 50e3, kVolumeSeries = 680.;
// C14 4.7 uF takes the output to the LINE OUT socket and, by R123 33k and
// R124 150k, to the power amplifier [Sch "Power amp", IC23 LM386].
static constexpr double kOutCap = 4.7e-6;
static constexpr double kOutLoad = 1. / (1. / 33e3 + 1. / 200e3);

struct Vca {
	double dt = 1. / 192000.;
	double c15 = 2.5, c14 = 2.65, out = 2.65;
	double kIn = 0., kOut = 0.;

	void setSampleRate(double rate) {
		dt = 1. / rate;
		kIn = 1. - std::exp(-dt / ((kVcaInOhm + kVcaNode) * kVcaInCap));
		kOut = 1. - std::exp(-dt / (kOutLoad * kOutCap));
	}

	void settle(double filterVolts) {
		c15 = filterVolts;
		out = c14 = inverterBias();
	}

	/** One step: the voltage chosen by FILTER SELECT, the bias current of the
	CA3080 and the resistance of VOLUME. Returns the voltage after C14. */
	double process(double filterVolts, double amps, double feedbackOhm) {
		double ac = filterVolts - c15;
		c15 += kIn * ac;
		double i = -amps * std::tanh(ac * kVcaInput / kOtaVolts);
		// The inverter: its input is i x R above its output, and it gives what
		// the pot and the load take.
		double o = out;
		const double gl = 1. / kOutLoad;
		for (int it = 0; it < 8; it++) {
			double dIn, dOut;
			double f = inverterCurrent(o + i * feedbackOhm, o, dIn, dOut) + i - (o - c14) * gl;
			double d = clampd(-f / (dIn + dOut - gl), -0.5, 0.5);
			o = clampd(o + d, 0., kVdd);
			if (std::fabs(d) < 1e-7)
				break;
		}
		out = o;
		double v = o - c14;
		c14 += kOut * v;
		return v;
	}
};

}  // namespace wasp
