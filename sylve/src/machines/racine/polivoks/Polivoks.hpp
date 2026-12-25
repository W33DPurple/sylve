// Erica Synths Black Polivoks VCF: the engine. Free of <rack.hpp>.
//
// The circuit is the one Erica Synths published as open source (the DIY
// Polivoks VCF, KiCad schematic 2016-12-04, ref/erica_diy/DIY_Polivoks_VCF.pdf,
// cited [Sch] with its part numbers); the Black Polivoks VCF V2 is the same
// circuit in the Black series panel ([Manual] and [Product] give the same
// features and specifications as the DIY guide [DIY]). The core is the
// Formanta Polivoks filter of 1982 (Marc Bareille's redrawing of the original,
// ref/bareille/polivoks_schem.pdf, cited [MB]: same topology, a few values
// differ, listed below).
//
// How it works [Sch], [MB page]: a two-integrator state-variable loop in which
// the integrators are K140UD12 (= uA776) programmable op-amps run open loop,
// without any capacitor of their own. Their internal compensation capacitor
// does the integrating; the current pushed out of pin 8 (Iset) sets their
// transconductance and their slew rate, and so the cutoff. The differential
// input of each op-amp only sees a few tens of millivolts (1 k against 39-47 k
// dividers), comparable with the linear range of its input stage: a loud
// input or a strong resonance drives the integrators into slew limiting.
// That, and the clipping of the op-amp outputs against the rails, is the
// Polivoks sound.
//
//   DA1D  input buffer, AUDIO LVL pot (100 k LOG) in front, gain 1 [Sch]
//   DA3A  integrator 1 (inverting): its - input is the node of R24 39k (input),
//         R26 47k (LP feedback), R25 47k (from the RESONANCE pot wiper) and
//         R27 1k to ground. Its output is the band-pass. [Sch]
//   DA4A  integrator 2 (non-inverting): + input = BP through R30 47k / R31 1k.
//         Its output is the low-pass. [Sch]
//   R29   RESONANCE, 100 k reverse-log, between BP (CCW) and ground (CW): the
//         BP fed back on integrator 1 is the damping; clockwise removes it.
//   DA1A + VT1 (2N3904) the cutoff converter: the summing node (100 k from the
//         CUTOFF buffer, from each CV buffer, and from +12 V by R22) is the
//         base, R23 3k from base to emitter is the op-amp's feedback, so
//         Vbe = 3k x the summed current, and the collector current, split by
//         R28 / R32 110k into the two Iset pins, is exponential in it. [Sch]
//   C12 / C11 the LP and BP outputs, each AC-coupled and loaded by 100 k, so
//         switching mode does not click; SW1; DA1B inverting buffer 56k/56k
//         that undoes the inversion of the core; C13; 1k out. [Sch]
//
// The model:
// - Each integrator: dx/dt = SR * tanh(vd / Vlin), output x - (Vlin / m) *
//   tanh(vd / Vlin), x held within the output swing. SR and the gain-bandwidth
//   come from the two columns of the uA776 datasheet (Iset 1.5 uA and 15 uA,
//   ref/uA776_SGS-Thomson.pdf p.3, [DS]); Vlin = SR / (2 pi GBW) follows from
//   them (0.16 and 0.18 V), held at 0.17 V. The second term is the
//   op-amp's second pole (at m times its unity-gain frequency): a small
//   phase lag that scales with the cutoff like everything else, and is what
//   lets the loop oscillate when the RESONANCE pot removes all the damping.
// - The low-Q response, LP pass band and slopes are those of the linear
//   loop; the high-Q response of the original measured by Bareille
//   (polivoksVCF@1kHz.gif) shows a stronger third harmonic in
//   self-oscillation (about -16 dB) than this model gives (about -33 dB).
// - The loop is solved implicitly (trapezoidal integration, the two tanh
//   linearised around the last estimate and solved twice per step) at four
//   times the sample rate (DRIVEFX's oversampler).
// - Documented: every resistor of the core, of the converter and of the
//   buffers [Sch]; the topology [Sch], [MB]; the uA776 GBW and SR at two
//   currents and its gain [DS]; the 2N3904 saturation current Is = 6.734 fA
//   (Fairchild SPICE model, ref/2N3904_Fairchild.pdf p.2); 12 dB/oct LP,
//   6 dB/oct BP, 20 Vpp input, +/-10 V CV [Manual]; the low-Q response of
//   the original measured by Bareille (ref/bareille/polivoksVCF@1kHz.gif):
//   the model reproduces it with the original's 27k and 47k.
// - Estimated, marked (est.) below: the second-pole ratio m; the GBW law
//   outside 1.5-15 uA (the datasheet's power law, extended down to the few
//   nanoamps of the lowest cutoffs); Vlin held constant; the Iset pin
//   voltage; the output swing of the op-amps at +/-12 V; the setting of the
//   cutoff span trimmer R1; the taper curves of the LOG pots; the input noise.
#pragma once
#include "Oversampler.hpp"
#include "../../../core/FastMathD.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace polivcf {

/** The settings of the panel, in the module's units. */
struct Params {
	float cutoff = 0.5f;     // CUTOFF pot, 0..1 (linear, 100 k LIN [Sch])
	float resonance = 0.f;   // RESONANCE pot, 0..1 (100 k reverse log [Sch])
	float inLevel = 1.f;     // IN LEVEL pot, 0..1 (100 k LOG [Sch])
	float cv1Level = 0.f;    // CV1 LEVEL pot, 0..1 (100 k LIN [Sch])
	float cv2Level = 0.f;    // CV2 LEVEL pot, 0..1 (100 k LIN [Sch])
	bool bandPass = false;   // the BP/LP switch
	float fine = 0.f;        // added for Rack: octaves, -1..+1
};

/** The voltages at the jacks for one sample. */
struct Inputs {
	float in = 0.f;      // INPUT
	float cv1 = 0.f;     // CV 1
	float cv2 = 0.f;     // CV 2
	float voct = 0.f;    // added for Rack: exact 1 V/oct into the converter
};

/** The parts. Defaults are the Erica circuit [Sch]; the tests change a few to
check the model against measurements of the original [MB]. */
struct Circuit {
	// The core [Sch]
	double r24 = 39e3;    // input into the integrator 1 node   ([MB] R24 47k)
	double r25 = 47e3;    // from the RESONANCE wiper            ([MB] R25 27k)
	double r26 = 47e3;    // LP feedback                         ([MB] R16 47k)
	double r27 = 1e3;     // node to ground                      ([MB] R15 1k)
	double r30 = 47e3;    // BP into integrator 2                ([MB] R13 47k)
	double r31 = 1e3;     // its divider to ground               ([MB] R14 1k)
	double rPot = 100e3;  // R29 RESONANCE
	// The converter [Sch]
	double r23 = 3e3;     // base-emitter, the op-amp's feedback ([MB] R6 3k)
	double rSum = 100e3;  // R18, R19, R20: CUTOFF, CV1, CV2      ([MB] 47k, 162k)
	double r22 = 100e3;   // from +12 V into the node            ([MB] R7 100k)
	double rIset = 110e3; // R28, R32 into each Iset pin          ([MB] R10, R11)
	double vcc = 12.0;    // the Eurorack supply
	double r2 = 4.7e3;    // CUTOFF pot top resistor
	double r1 = 25e3;     // R1 50k trimmer in series: set mid-travel (est.)
	// 2N3904 [Fairchild SPICE model]
	double is = 6.734e-15;
	double vt = 0.025693;  // kT/q at 25 C
	// uA776 / K140UD12 [DS] p.3, Vcc +/-15 V
	double gbwLo = 0.1e6, gbwHi = 0.7e6;   // Hz at Iset 1.5 uA and 15 uA
	double avd = 4e5;                       // large-signal gain, 400 V/mV
	double m = 2.0;        // second pole / unity-gain frequency (est.): [DS]
	                       // gives 10 % overshoot at 15 uA (about 1.6) and none
	                       // at 1.5 uA (3 or more); the audio range runs below
	                       // 1.5 uA
	double vPin8 = 11.4;   // Iset pin, one junction below +12 V (est. from the
	                       // [DS] schematic: Q16/Q17 hang from V+)
	double swing = 10.0;   // op-amp output swing at +/-12 V (est.: [DS] gives
	                       // 13-14 V typical at +/-15 V, the K140UD12 label
	                       // 10 V minimum at +/-15 V, ref/K140UD12_etiketka.pdf)
	double tlSwing = 10.5; // TL07x buffers at +/-12 V (est.)
	double vlin = 0.17;    // linear range of the input stage, SR / (2 pi GBW):
	                       // 0.159 V at 1.5 uA and 0.182 V at 15 uA in [DS];
	                       // held at their mean, as the theory of a bipolar
	                       // input pair has it constant (est.)
	double noise = 40e-9;  // uA776 input noise, V/sqrt(Hz) at 1.5 uA [DS]
};

/** A one-pole high-pass, for the coupling capacitors. */
struct DcBlock {
	double x1 = 0.0, y1 = 0.0, a = 1.0;
	void setup(double hz, double sr) {
		a = std::exp(-2.0 * kPi * hz / sr);
	}
	double process(double x) {
		double y = a * (y1 + x - x1);
		x1 = x;
		y1 = y;
		return y;
	}
	void reset() {
		x1 = y1 = 0.0;
	}
};

/** The taper of a "LOG" (audio, A) pot: 10 % of the track at mid travel
(est.: the usual A curve; the schematic only says LOG). */
inline double logTaper(double x) {
	x = std::min(1.0, std::max(0.0, x));
	return (std::pow(81.0, x) - 1.0) / 80.0;
}

/** The fraction of the BP that reaches the wiper of the RESONANCE pot
(reverse log, BP at the CCW end, ground at CW [Sch]): the A curve of the
travel that is left. 1 at 0 (most damping), 0 at full travel. */
inline double resonanceFraction(double travel) {
	return logTaper(1.0 - travel);
}

struct Engine {
	Circuit c;
	double sr = 48000.0;
	int factor = 4;
	double h = 1.0 / 192000.0;   // the step of the core

	// The core: integrator states (TPT form) and the last differential inputs,
	// around which the next step linearises the tanh.
	double s1 = 0.0, s2 = 0.0;
	double vd1 = 0.0, vd2 = 0.0;
	double bp = 0.0, lp = 0.0;
	double lastLp = 0.0, lastBp = 0.0;   // the coupled outputs, for the tests
	Oversampler os;     // the input up, the LP down
	Oversampler osBp;   // the BP down
	DcBlock inCap, lpCap, bpCap, outCap;
	uint32_t rng = 0x2545F491u;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sr = rate;
		factor = Oversampler::factorFor(sr);
		os.setFactor(factor);
		osBp.setFactor(factor);
		h = 1.0 / (sr * factor);
		// C1 10 uF into R6 100k // AUDIO LVL 100k [Sch]: 0.32 Hz
		inCap.setup(1.0 / (2.0 * kPi * 50e3 * 10e-6), sr);
		// C12, C11 10 uF into 100k // R35 56k [Sch]: 0.44 Hz
		double rl = 1.0 / (1.0 / 100e3 + 1.0 / 56e3);
		lpCap.setup(1.0 / (2.0 * kPi * rl * 10e-6), sr);
		bpCap.setup(1.0 / (2.0 * kPi * rl * 10e-6), sr);
		// C13 10 uF into R38 56k [Sch]: 0.28 Hz
		outCap.setup(1.0 / (2.0 * kPi * 56e3 * 10e-6), sr);
		reset();
	}

	void reset() {
		s1 = s2 = vd1 = vd2 = bp = lp = 0.0;
		os.reset();
		osBp.reset();
		inCap.reset();
		lpCap.reset();
		bpCap.reset();
		outCap.reset();
		rng = 0x2545F491u;
		knobs = Knobs();  // (lot 0812E) worked out again at the next sample
		kn.made = false;
		nzH = 0.0;
	}

	// -----------------------------------------------------------------------
	// The cutoff converter
	// -----------------------------------------------------------------------

	/** Exponent of the uA776 gain-bandwidth against Iset, from the two
	columns of [DS]: 0.1 MHz at 1.5 uA, 0.7 MHz at 15 uA. */
	double gbwExponent() const {
		if (c.gbwHi != gbwAt[0] || c.gbwLo != gbwAt[1]) {  // (lot 0812E) two log, once
			gbwAt[0] = c.gbwHi;
			gbwAt[1] = c.gbwLo;
			gbwAt[2] = std::log(c.gbwHi / c.gbwLo) / std::log(10.0);
		}
		return gbwAt[2];
	}
	mutable double gbwAt[3] = {-1.0, -1.0, 0.0};

	/** The volts the CUTOFF pot sends to its buffer: 12 V through R1 (trim)
	and R2 into the 100 k track [Sch]. */
	double cutoffVolts(double travel) const {
		travel = std::min(1.0, std::max(0.0, travel));
		return travel * c.vcc * 100e3 / (100e3 + c.r2 + c.r1);
	}

	/** A CV buffer (TL072, gain 1 [Sch]): the diodes VD1-VD6 clamp at the
	rails plus a junction; the op-amp itself stops at its swing. */
	double cvBuffer(double v) const {
		return std::min(c.tlSwing, std::max(-c.tlSwing, v));
	}

	/** Base-emitter voltage of VT1 from what the panel and the jacks send:
	R23 times the current into the node. Added for Rack: FINE and the V/OCT
	input, an exact octave per volt of cutoff (the converter's own scale
	divided by the GBW exponent, so that the cutoff, not Iset, moves by an
	octave). */
	double vbe(const Params& p, const Inputs& in) const {
		double i = cutoffVolts(p.cutoff) / c.rSum;
		i += cvBuffer(in.cv1) * std::min(1.0, std::max(0.0, (double) p.cv1Level)) / c.rSum;
		i += cvBuffer(in.cv2) * std::min(1.0, std::max(0.0, (double) p.cv2Level)) / c.rSum;
		i += c.vcc / c.r22;
		double v = c.r23 * i;
		v += ((double) in.voct + (double) p.fine) * c.vt * std::log(2.0) / gbwExponent();
		return v;
	}

	/** Current out of each Iset pin: the collector current of VT1, split in
	two by R28 / R32, and limited where VT1 saturates (its collector can not
	go below its emitter, -Vbe, by more than about 0.2 V). */
	double isetFromVbe(double v) const {
		// (lot 0812E) exp and pow in double from core/FastMathD.hpp (the
		// library's, x87, cost more than the rest of a sample when an
		// envelope moves the cutoff); the same to 1e-15.
		double ic = c.is * fastd::expd(std::min(v, 0.95) / c.vt);
		double icMax = 2.0 * (c.vPin8 + v - 0.2) / c.rIset;
		icMax = std::max(icMax, 1e-9);
		double r = ic / icMax;
		ic = ic / fastd::powd(1.0 + r * r * r * r, 0.25);
		return 0.5 * ic;
	}

	/** Unity-gain angular frequency and slew rate of the uA776 at a set
	current: the gain-bandwidth on the power law through the two columns of
	[DS] (extended outside 1.5-15 uA: est.), the slew rate Vlin times it (which
	gives 0.75 V/us at 15 uA and 0.11 V/us at 1.5 uA, [DS] 0.8 and 0.1). */
	void opamp(double iset, double& wt, double& slew) const {
		double x = std::max(iset, 1e-12) / 1.5e-6;
		// (lot 0812E) the library's pow kept here: powd flipped one float
		// of tests/test_r1_racine_oldpatch.cpp by one unit.
		double gbw = c.gbwLo * std::pow(x, gbwExponent());
		wt = 2.0 * kPi * gbw;
		slew = c.vlin * wt;
	}

	/** The fixed parts of the integrator 1 node for a RESONANCE setting: the
	wiper's fraction k of the BP and the conductances, as a parallel
	resistance rp and the source resistance of the wiper. */
	struct Node {
		double a, b, cRes;   // node voltage = a*input + b*LP + cRes*BP
	};
	// (lot 0812E inserts, CPU) What the knobs and the jacks set, kept while
	// they stay (process()). `c` is read there too: change it before playing,
	// or call reset() after.
	struct Knobs {
		float cutoff = NAN, resonance = 0.f, inLevel = 0.f, cv1Level = 0.f, cv2Level = 0.f, fine = 0.f;
		float cv1 = 0.f, cv2 = 0.f, voct = 0.f;
		double h = 0.0;
		bool operator==(const Knobs& o) const {
			return cutoff == o.cutoff && resonance == o.resonance && inLevel == o.inLevel && cv1Level == o.cv1Level &&
			       cv2Level == o.cv2Level && fine == o.fine && cv1 == o.cv1 && cv2 == o.cv2 && voct == o.voct && h == o.h;
		}
	} knobs;
	struct Derived {
		double inTaper = 0.0, wt = 0.0, slew = 0.0, warp = 1.0;
		Node n{0.0, 0.0, 0.0};
		bool made = false;
	} kn;
	double nzH = 0.0, nzRms = 0.0;
	/** (lot 0812E) The second channel of a stereo pair (the same circuit,
	the same knobs at the same sample) takes what the first worked out. */
	void takeKnobsFrom(const Engine& o) {
		knobs = o.knobs;
		kn = o.kn;
	}
	Node node(double resonance) const {
		double k = resonanceFraction(resonance);
		double rw = c.rPot * k * (1.0 - k);
		double rr = c.r25 + rw;
		double g = 1.0 / c.r27 + 1.0 / c.r24 + 1.0 / c.r26 + 1.0 / rr;
		double rp = 1.0 / g;
		return {rp / c.r24, rp / c.r26, rp * k / rr};
	}

	/** The linear cutoff (Hz) of the loop for a unity-gain frequency: the
	square root of the product of the two integrators' loop gains. */
	double cutoffHz(double wt, const Node& n) const {
		double div = c.r31 / (c.r30 + c.r31);
		return wt * std::sqrt(n.b * div) / (2.0 * kPi);
	}

	/** Cutoff (Hz) for given settings, small signal, as the tests read it. */
	double cutoffFor(const Params& p, const Inputs& in) const {
		double wt, slew;
		opamp(isetFromVbe(vbe(p, in)), wt, slew);
		return cutoffHz(wt, node(p.resonance));
	}

	// -----------------------------------------------------------------------
	// The core, one step at the oversampled rate
	// -----------------------------------------------------------------------

	double noiseSample(double rms) {
		// Two uniforms: a triangular density, close enough for a seed.
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		double a = (rng & 0xFFFFFF) / 16777216.0;
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		double b = (rng & 0xFFFFFF) / 16777216.0;
		return (a + b - 1.0) * rms * 2.449;
	}

	static double tanhOver(double z) {
		// tanh(z) / z, 1 at 0
		if (std::fabs(z) < 1e-4)
			return 1.0 - z * z / 3.0;
		return std::tanh(z) / z;
	}

	/** u: the input buffer's output (V). wt, slew: the op-amps. */
	void step(double u, double wt, double slew, const Node& n, double warp) {
		const double vlin = c.vlin;
		const double div = c.r31 / (c.r30 + c.r31);
		const double lam = wt / c.avd;   // leak of the finite gain
		const double hh = 0.5 * h;
		if (h != nzH) {  // (lot 0812E) a sqrt a step, the same while the rate stays
			nzH = h;
			nzRms = c.noise * std::sqrt(0.5 / h);
		}
		const double nz = nzRms;
		u += noiseSample(nz) / std::max(n.a, 1e-6);

		double x1 = 0.0, x2 = 0.0, v2 = 0.0, y1 = 0.0, v4 = 0.0, y2 = 0.0;
		double e1 = vd1, e2 = vd2;
		for (int pass = 0; pass < 2; pass++) {
			double g1 = tanhOver(e1 / vlin), g2 = tanhOver(e2 / vlin);
			double c1 = wt * g1 * warp, c2 = wt * g2 * warp;
			double d1 = g1 / c.m, d2 = g2 / c.m;
			// y1 = x1 + d1 v2 (integrator 1 is inverting: vd1 = -v2)
			// y2 = x2 - d2 v4,  v4 = div y1
			// v2 = a u + b y2 + cRes y1
			double e = n.cRes - n.b * d2 * div;
			double den = 1.0 - d1 * e;
			double p1 = 1.0 / den, p2 = d1 * n.b / den, p0 = d1 * n.a * u / den;
			// v2 = q0 + q1 x1 + q2 x2
			double q0 = n.a * u + e * p0, q1 = e * p1, q2 = n.b + e * p2;
			// (1 + hh lam) x1 = s1 - hh c1 v2
			// (1 + hh lam) x2 = s2 + hh c2 div y1
			double l = 1.0 + hh * lam;
			double a11 = l + hh * c1 * q1, a12 = hh * c1 * q2, b1 = s1 - hh * c1 * q0;
			double a21 = -hh * c2 * div * p1, a22 = l - hh * c2 * div * p2, b2 = s2 + hh * c2 * div * p0;
			double det = a11 * a22 - a12 * a21;
			x1 = (b1 * a22 - a12 * b2) / det;
			x2 = (a11 * b2 - a21 * b1) / det;
			// The output swing: the integrating node stops at the rail.
			x1 = std::min(c.swing, std::max(-c.swing, x1));
			x2 = std::min(c.swing, std::max(-c.swing, x2));
			v2 = q0 + q1 * x1 + q2 * x2;
			y1 = p0 + p1 * x1 + p2 * x2;
			v4 = div * y1;
			e1 = -v2;
			e2 = v4;
		}
		// (lot 0812E inserts, CPU) each tanh once (they were taken twice).
		const double t4 = std::tanh(v4 / vlin), t2 = std::tanh(v2 / vlin);
		y2 = x2 - (vlin / c.m) * t4;
		y1 = x1 + (vlin / c.m) * t2;
		vd1 = e1;
		vd2 = e2;
		// TPT state update with the exact (non-linear) derivatives.
		double f1 = -slew * warp * t2 - lam * x1;
		double f2 = slew * warp * t4 - lam * x2;
		s1 = x1 + hh * f1;
		s2 = x2 + hh * f2;
		s1 = std::min(c.swing, std::max(-c.swing, s1));
		s2 = std::min(c.swing, std::max(-c.swing, s2));
		bp = std::min(c.swing, std::max(-c.swing, y1));
		lp = std::min(c.swing, std::max(-c.swing, y2));
	}

	/** One sample. Returns the OUT jack's voltage. */
	float process(const Params& p, const Inputs& in) {
		// Input: C1, the AUDIO LVL pot (LOG), DA1D (gain 1, TL074) [Sch].
		// (lot 0812E inserts, CPU) The pots' laws, the converter and the
		// op-amps (two log, an exp, three pow, a tan a sample) worked out again
		// only when a knob, a CV or the rate moves: the same numbers.
		Knobs k{p.cutoff, p.resonance, p.inLevel, p.cv1Level, p.cv2Level, p.fine, in.cv1, in.cv2, in.voct, h};
		if (!(k == knobs)) {
			// (the cutoff alone moves at each sample under an envelope: the
			// IN LEVEL and RESONANCE laws are kept apart)
			if (p.inLevel != knobs.inLevel || !kn.made)
				kn.inTaper = logTaper(p.inLevel);
			if (p.resonance != knobs.resonance || !kn.made)
				kn.n = node(p.resonance);
			kn.made = true;
			knobs = k;
			double wt, slew;
			opamp(isetFromVbe(vbe(p, in)), wt, slew);
			const Node n = kn.n;
			// Keep the cutoff where the oversampled loop is still accurate, and
			// pre-warp the trapezoidal integration so that it is at its place.
			double fs = 1.0 / h;
			double f0 = cutoffHz(wt, n);
			double fMax = std::min(60e3, 0.3 * fs);
			if (f0 > fMax) {
				double r = fMax / f0;
				wt *= r;
				slew *= r;
				f0 = fMax;
			}
			double w0h = kPi * f0 * h;
			kn.warp = std::tan(w0h) / w0h;
			kn.wt = wt;
			kn.slew = slew;
		}
		double x = inCap.process(in.in) * kn.inTaper;
		x = std::min(c.tlSwing, std::max(-c.tlSwing, x));
		const double wt = kn.wt, slew = kn.slew, warp = kn.warp;
		const Node n = kn.n;

		double up[4] = {}, downLp[4] = {}, downBp[4] = {};
		os.up(x, up);
		for (int k = 0; k < factor; k++) {
			step(up[k], wt, slew, n, warp);
			downLp[k] = lp;
			downBp[k] = bp;
		}
		// Both outputs keep their coupling capacitor charged through its
		// 100 k, so the switch finds both centred on 0 V (no click [Product]).
		double acLp = lpCap.process(os.down(downLp));
		double acBp = bpCap.process(osBp.down(downBp));
		lastLp = acLp;
		lastBp = acBp;
		double ac = p.bandPass ? acBp : acLp;
		// DA1B inverts (the core inverts the LP), C13, 1 k [Sch].
		double out = outCap.process(-ac);
		out = std::min(c.tlSwing, std::max(-c.tlSwing, out));
		return (float) out;
	}
};

}  // namespace polivcf
