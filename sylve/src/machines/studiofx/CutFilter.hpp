// The Altec 9067B variable high and low pass filter: two passive sections in
// one 3 1/2 inch panel, the 9069B (LO FREQ CUT OFF, a high-pass) and the 9068B
// (HI FREQ CUT OFF, a low-pass), between a 600 ohm source and a 600 ohm load.
// Nothing here knows about Rack.
//
// Documents (ref/):
//   [C]  Altec catalogue of 1966, the page on the 9067A / 9068A / 9069A, as
//        quoted in full by a seller (web/reverb_3644813_description.txt): the
//        twenty cut-off frequencies, "the attenuation rate remains constant at
//        18 db per octave", "both controls have an 'off' position", "the entire
//        filter may be switched in and out ... or either or both sections may
//        be switched individually", "zero insertion loss", "the silent action
//        of positive detents allows frequency cut-off changes to be made
//        during actual sound processing";
//   [A]  Altec advertisement, Recording Engineer/Producer, December 1970, p.18
//        (Altec_9067B_REP_1970-12_p18.pdf): "10 positions of LF and HF cutoff
//        and 18 dB per octave", "zero insertion loss", "no distortion";
//   [P]  photographs of three 9067B (photo_altec9067b_*.jpg): the legends of
//        the panel, and the labels of the two cans, "TYPE 9069B, Z 600" and
//        "TYPE 9068B, Z 600";
//   [G1] groupdiy.com, "Altec 9067b passive filter" (web/groupdiy_com_threads_
//        altec_9067b_passive_filter_51217_.txt): the owner of a unit describes
//        the cans, "a single L and two Cs for the highpass unit, and two Ls
//        and one C for the lowpass unit", tapped toroids switched with the
//        capacitors, "constant-K Tee section", and gives the formulas of the
//        high-pass, C = 2 / (4 pi f Z) for each series capacitor and
//        L = Z / (4 pi f) for the shunt coil;
//   [G2] groupdiy.com, "Altec 9069B multitap inductor" (web/groupdiy_com_
//        threads_altec_9069b_multitap_inductor_74452_.txt): the values a
//        builder used for a working copy, taps of 6.3, 9.3, 15.4, 23.5, 46,
//        92, 200, 330, 481 and 698 mH and capacitors of 35.2 nF to 3.77 uF.
//        They are the formulas of [G1] at 7.5 kc ... 70 c/s within 3 %
//        (6 % for one capacitor, rounded to 1 uF).
// No factory schematic was found: the topology is that of [G1] and [G2] and
// of the outline printed on the cans, the values are the constant-k formulas
// at the frequencies of the panel.
//
// 1. The sections. A constant-k T section between equal resistances Z is, in
//    modern words, a third-order Butterworth filter: normalised, the low-pass
//    is 1 - 2 - 1 (series coil, shunt capacitor, series coil) and the
//    high-pass its dual. Hence 18 dB per octave and 3 dB down at the frequency
//    of the panel (tests). "Zero insertion loss": in the pass band the load
//    gets half the electromotive force of the source, which is what it gets
//    with the filter out; the output here is twice the voltage on the load.
//      high-pass: series capacitors C = 1 / (2 pi f Z), shunt coil L = Z / (4 pi f)
//      low-pass:  series coils L = Z / (2 pi f), shunt capacitor C = 1 / (pi f Z)
//    The low-pass values are the textbook dual of [G1]; nobody has published
//    the inside of a 9068B (est. as to the actual parts, not as to the type).
//
// 2. Both sections in. They are in series with nothing between them, so they
//    load each other when their frequencies are close: the two are solved here
//    as one network of six reactive parts. Two symmetric sections between
//    equal resistances give the same response in either order (reciprocity),
//    so the order, unknown, does not matter.
//
// 3. Losses. Coils and capacitors are ideal (est.): the catalogue says zero
//    insertion loss and no figure for the Q of the toroids was found.
//
// 4. Stepping. On the unit a rotary switch changes a tap of the toroid and a
//    set of capacitors. Here a step keeps what the parts hold (the voltage of
//    the capacitors, the flux of the coils: on a tapped toroid the flux stays
//    and the current scales as 1 / sqrt(L)), and the old and the new network
//    are crossfaded over kFadeSeconds: no click, and the change is still a
//    step, not a glide. A step asked for during a fade waits for its end.
#pragma once
#include "Common.hpp"

#include <complex>

namespace cf9067 {

using sfx::clampf;

// --- The panel ([C], [P]) --------------------------------------------------
static constexpr int kSteps = 10;
// LO FREQ CUT OFF: OFF, then these. Position 0 is OFF.
static constexpr float kLoHz[kSteps] = {70.f, 100.f, 150.f, 250.f, 500.f, 1000.f, 2000.f, 3000.f, 5000.f, 7500.f};
// HI FREQ CUT OFF: these, then OFF. Position 10 is OFF.
static constexpr float kHiHz[kSteps] = {250.f, 500.f, 1000.f, 2000.f, 3000.f, 4000.f, 5000.f, 6000.f, 8000.f, 10000.f};
static constexpr int kLoOff = 0;
static constexpr int kHiOff = kSteps;
// The right-hand switch: which sections the IN position puts in the line.
enum Select { SELECT_LO, SELECT_BOTH, SELECT_HI };

// --- The network ([P]: "Z 600") --------------------------------------------
static constexpr double kZ = 600.0;
static constexpr double kPi = 3.14159265358979323846;

/** Crossfade between the network before a step and the one after (est.: long
enough to hide the transient of a switched reactance, short enough to be
heard as a step). */
static constexpr float kFadeSeconds = 0.005f;

/** One CV step per volt (added for Rack), and the margin a voltage must go
beyond the middle between two steps before the step changes (est.). */
static constexpr float kCvVoltsPerStep = 1.f;
static constexpr float kCvHysteresis = 0.1f;

/** Which sections are in the line, and where. */
struct Config {
	bool hp = false, lp = false;
	int lo = kLoOff, hi = kHiOff;
	bool operator==(const Config& o) const {
		return hp == o.hp && lp == o.lp && (!hp || lo == o.lo) && (!lp || hi == o.hi);
	}
	bool operator!=(const Config& o) const {
		return !(*this == o);
	}
};

inline Config configOf(bool in, int select, int lo, int hi) {
	Config c;
	c.lo = std::min(std::max(lo, 0), kSteps);
	c.hi = std::min(std::max(hi, 0), kSteps);
	c.hp = in && select != SELECT_HI && c.lo != kLoOff;
	c.lp = in && select != SELECT_LO && c.hi != kHiOff;
	return c;
}

/** The parts of the two sections, in henrys and farads. */
struct Parts {
	double hpC = 0.0, hpL = 0.0;   // each series capacitor, the shunt coil
	double lpL = 0.0, lpC = 0.0;   // each series coil, the shunt capacitor
};

/** `warp` is 1 for the real parts; the simulation scales each section so that
the trapezoidal rule puts its corner where the panel says (see Coefs). */
inline Parts partsOf(const Config& c, double warpHp = 1.0, double warpLp = 1.0) {
	Parts p;
	if (c.hp) {
		double f = kLoHz[c.lo - 1] * warpHp;
		p.hpC = 1.0 / (2.0 * kPi * f * kZ);
		p.hpL = kZ / (4.0 * kPi * f);
	}
	if (c.lp) {
		double f = kHiHz[c.hi] * warpLp;
		p.lpL = kZ / (2.0 * kPi * f);
		p.lpC = 1.0 / (kPi * f * kZ);
	}
	return p;
}

/** Response of the real network at `hz`, as a ratio to the level with the
filter out. Chain matrices of the series and shunt arms, between kZ and kZ. */
inline std::complex<double> response(const Config& c, double hz) {
	typedef std::complex<double> Cx;
	Parts p = partsOf(c);
	Cx s(0.0, 2.0 * kPi * hz);
	// [A B; C D] of the chain so far.
	Cx A = 1.0, B = 0.0, C = 0.0, D = 1.0;
	auto series = [&](Cx z) {
		B = A * z + B;
		D = C * z + D;
	};
	auto shunt = [&](Cx y) {
		A = A + B * y;
		C = C + D * y;
	};
	if (c.hp) {
		series(1.0 / (s * p.hpC));
		shunt(1.0 / (s * p.hpL));
		series(1.0 / (s * p.hpC));
	}
	if (c.lp) {
		series(s * p.lpL);
		shunt(s * p.lpC);
		series(s * p.lpL);
	}
	// Vload / E = Z / (A Z + B + C Z^2 + D Z); twice that is the ratio wanted.
	return 2.0 * kZ / (A * kZ + B + C * kZ * kZ + D * kZ);
}

inline double responseDb(const Config& c, double hz) {
	return 20.0 * std::log10(std::max(std::abs(response(c, hz)), 1e-12));
}

// --- The simulation --------------------------------------------------------
// State: what each part holds.
//   0 vC1  first series capacitor of the high-pass
//   1 vC2  second series capacitor
//   2 iLh  shunt coil of the high-pass
//   3 iL1  first series coil of the low-pass
//   4 vC3  shunt capacitor of the low-pass
//   5 iL2  second series coil
// With e the electromotive force of the source and R = kZ at both ends:
//   both in:  the current of the source is iLh + iL1 (the second capacitor is
//             in series with the first coil), so
//               C dvC1/dt = iLh + iL1         C dvC2/dt = iL1
//               Lh diLh/dt = e - R (iLh + iL1) - vC1
//               L diL1/dt = e - R (iLh + iL1) - vC1 - vC2 - vC3
//               Cl dvC3/dt = iL1 - iL2        L diL2/dt = vC3 - R iL2
//             output 2 R iL2
//   high-pass only: the second capacitor feeds the load; the node of the coil
//             is at m = (e - R iLh + vC2 - vC1) / 2 and the load at b = m - vC2
//               C dvC1/dt = iLh + b / R       C dvC2/dt = b / R
//               Lh diLh/dt = m                output 2 b
//   low-pass only: L diL1/dt = e - R iL1 - vC3, then as above.
static constexpr int kStates = 6;

/** The trapezoidal rule on dx/dt = A x + B e: x' = M x + N (e + e'), and the
output C x' + D e'. Worked out when a switch moves. */
struct Coefs {
	Config config;
	Parts parts;
	double M[kStates][kStates] = {};
	double N[kStates] = {};
	double C[kStates] = {};
	double D = 1.0;
	bool through = true;   // neither section in: a wire

	void build(const Config& c, double rate) {
		config = c;
		// The trapezoidal rule moves a corner f to (rate / pi) tan(pi f / rate):
		// each section is designed lower by that ratio and lands on f.
		auto warp = [&](double f) {
			double x = kPi * std::min(f, 0.45 * rate) / rate;
			return std::tan(x) / x;
		};
		double wh = c.hp ? warp(kLoHz[c.lo - 1]) : 1.0;
		double wl = c.lp ? warp(kHiHz[c.hi]) : 1.0;
		parts = partsOf(c, wh, wl);
		const Parts& p = parts;
		double A[kStates][kStates] = {};
		double B[kStates] = {};
		for (int i = 0; i < kStates; i++)
			C[i] = 0.0;
		D = 0.0;
		through = !c.hp && !c.lp;
		const double R = kZ;
		if (c.hp && c.lp) {
			A[0][2] = 1.0 / p.hpC;
			A[0][3] = 1.0 / p.hpC;
			A[1][3] = 1.0 / p.hpC;
			A[2][2] = -R / p.hpL;
			A[2][3] = -R / p.hpL;
			A[2][0] = -1.0 / p.hpL;
			B[2] = 1.0 / p.hpL;
			A[3][2] = -R / p.lpL;
			A[3][3] = -R / p.lpL;
			A[3][0] = -1.0 / p.lpL;
			A[3][1] = -1.0 / p.lpL;
			A[3][4] = -1.0 / p.lpL;
			B[3] = 1.0 / p.lpL;
			A[4][3] = 1.0 / p.lpC;
			A[4][5] = -1.0 / p.lpC;
			A[5][4] = 1.0 / p.lpL;
			A[5][5] = -R / p.lpL;
			C[5] = 2.0 * R;
		}
		else if (c.hp) {
			// m = (e - R iLh + vC2 - vC1) / 2, b = m - vC2 = (e - R iLh - vC1 - vC2) / 2
			A[0][2] = 1.0 / p.hpC - 0.5 / p.hpC;
			A[0][0] = -0.5 / (R * p.hpC);
			A[0][1] = -0.5 / (R * p.hpC);
			B[0] = 0.5 / (R * p.hpC);
			A[1][2] = -0.5 / p.hpC;
			A[1][0] = -0.5 / (R * p.hpC);
			A[1][1] = -0.5 / (R * p.hpC);
			B[1] = 0.5 / (R * p.hpC);
			A[2][2] = -0.5 * R / p.hpL;
			A[2][1] = 0.5 / p.hpL;
			A[2][0] = -0.5 / p.hpL;
			B[2] = 0.5 / p.hpL;
			C[2] = -R;
			C[0] = -1.0;
			C[1] = -1.0;
			D = 1.0;
		}
		else if (c.lp) {
			A[3][3] = -R / p.lpL;
			A[3][4] = -1.0 / p.lpL;
			B[3] = 1.0 / p.lpL;
			A[4][3] = 1.0 / p.lpC;
			A[4][5] = -1.0 / p.lpC;
			A[5][4] = 1.0 / p.lpL;
			A[5][5] = -R / p.lpL;
			C[5] = 2.0 * R;
		}
		else {
			D = 1.0;
		}
		// (I - h A / 2) [M | N] = [I + h A / 2 | h B / 2], by elimination.
		double h2 = 0.5 / rate;
		double a[kStates][kStates + kStates + 1];
		for (int i = 0; i < kStates; i++) {
			for (int j = 0; j < kStates; j++) {
				a[i][j] = (i == j ? 1.0 : 0.0) - h2 * A[i][j];
				a[i][kStates + j] = (i == j ? 1.0 : 0.0) + h2 * A[i][j];
			}
			a[i][2 * kStates] = h2 * B[i];
		}
		for (int col = 0; col < kStates; col++) {
			int pivot = col;
			for (int r = col + 1; r < kStates; r++)
				if (std::fabs(a[r][col]) > std::fabs(a[pivot][col]))
					pivot = r;
			if (pivot != col)
				for (int j = 0; j <= 2 * kStates; j++)
					std::swap(a[col][j], a[pivot][j]);
			double inv = 1.0 / a[col][col];
			for (int j = 0; j <= 2 * kStates; j++)
				a[col][j] *= inv;
			for (int r = 0; r < kStates; r++) {
				if (r == col)
					continue;
				double f = a[r][col];
				if (f == 0.0)
					continue;
				for (int j = 0; j <= 2 * kStates; j++)
					a[r][j] -= f * a[col][j];
			}
		}
		for (int i = 0; i < kStates; i++) {
			for (int j = 0; j < kStates; j++)
				M[i][j] = a[i][kStates + j];
			N[i] = a[i][2 * kStates];
		}
	}
};

/** What the parts of one channel hold. */
struct NetworkState {
	double x[kStates] = {};
	double ePrev = 0.0;

	void reset() {
		for (double& v : x)
			v = 0.0;
		ePrev = 0.0;
	}

	double process(const Coefs& k, double e) {
		if (k.through) {
			ePrev = e;
			return e;
		}
		double sum = e + ePrev;
		ePrev = e;
		double next[kStates];
		double out = k.D * e;
		for (int i = 0; i < kStates; i++) {
			double acc = k.N[i] * sum;
			for (int j = 0; j < kStates; j++)
				acc += k.M[i][j] * x[j];
			next[i] = acc;
			out += k.C[i] * acc;
		}
		for (int i = 0; i < kStates; i++)
			x[i] = next[i];
		return out;
	}

	/** What is left in the parts when the switch goes from `from` to `to`: the
	capacitors keep their voltage, the coils their flux (the current scales as
	the square root of the inductances), and a section taken out of the line
	keeps nothing. */
	void carry(const Coefs& from, const Coefs& to) {
		bool hp = from.config.hp && to.config.hp, lp = from.config.lp && to.config.lp;
		if (hp) {
			x[2] *= std::sqrt(from.parts.hpL / to.parts.hpL);
		}
		else {
			x[0] = x[1] = x[2] = 0.0;
		}
		if (lp) {
			double r = std::sqrt(from.parts.lpL / to.parts.lpL);
			x[3] *= r;
			x[5] *= r;
		}
		else {
			x[3] = x[4] = x[5] = 0.0;
		}
	}
};

/** A step chosen by a knob and a voltage (added for Rack): the voltage moves
the knob by one step per volt, either way, and the result holds until the
voltage has clearly passed the middle between two steps. */
struct CvStep {
	int held = -1;

	int pick(int knob, float volts, bool connected) {
		if (!connected) {
			held = -1;
			return knob;
		}
		float pos = clampf(knob + sfx::sanitize(volts, 20.f) / kCvVoltsPerStep, 0.f, (float) kSteps);
		if (held < 0 || std::fabs(pos - held) > 0.5f + kCvHysteresis)
			held = (int) std::lround(pos);
		held = std::min(std::max(held, 0), kSteps);
		return held;
	}
};

struct Params {
	bool in = true;              // the OUT / IN switch
	int select = SELECT_BOTH;    // LO, HI LO, HI
	int lo = kLoOff;             // 0 = OFF, 1 .. 10
	int hi = kHiOff;             // 0 .. 9, 10 = OFF
};

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
};

struct Engine {
	Coefs now, before;
	NetworkState state[2], stateBefore[2];
	sfx::Halfband2x<8> first[2];     // host rate <-> twice
	sfx::Halfband2x<4> second[2];    // twice <-> four times
	float sampleRate = 48000.f;
	double networkRate = 192000.0;
	int factor = 4;
	// The crossfade, counted in samples of the network.
	int fadeLength = 1, fadeLeft = 0;
	bool hadSecond = false;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		// The trapezoidal rule bends the slope of a filter whose corner is near
		// half the rate: the network runs at 176 kHz or more, where the 10 kc
		// low-pass is within 1 dB of the real one up to 20 kHz (tests).
		factor = sampleRate < 80000.f ? 4 : (sampleRate < 160000.f ? 2 : 1);
		networkRate = (double) factor * sampleRate;
		fadeLength = std::max(1, (int) std::lround(kFadeSeconds * networkRate));
		Config keep = now.config;
		now.build(keep, networkRate);
		reset();
	}

	void reset() {
		for (int c = 0; c < 2; c++) {
			state[c].reset();
			stateBefore[c].reset();
			first[c].reset();
			second[c].reset();
		}
		fadeLeft = 0;
	}

	/** Delay of the unit in host samples: that of the oversampling filters
	(measured, tests). */
	float latency() const {
		return factor == 4 ? 37.75f : (factor == 2 ? 30.5f : 0.f);
	}

	bool fading() const {
		return fadeLeft > 0;
	}

	void control(const Params& p) {
		Config want = configOf(p.in, p.select, p.lo, p.hi);
		if (fadeLeft > 0 || want == now.config)
			return;
		before = now;
		now.build(want, networkRate);
		for (int c = 0; c < 2; c++) {
			stateBefore[c] = state[c];
			state[c].carry(before, now);
		}
		fadeLeft = fadeLength;
	}

	/** One sample of one channel at the rate of the network. */
	float stage(int c, float x, float weight) {
		double y = state[c].process(now, x);
		if (weight < 1.f) {
			double old = stateBefore[c].process(before, x);
			y = old + weight * (y - old);
		}
		return (float) y;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float x[2];
		x[0] = sfx::sanitize(in.audio[0]);
		x[1] = in.second ? sfx::sanitize(in.audio[1]) : x[0];
		int channels = in.second ? 2 : 1;
		if (in.second && !hadSecond) {
			// A cable has just been plugged in the right input: its parts start
			// empty rather than with what they held long ago.
			state[1].reset();
			stateBefore[1].reset();
			first[1].reset();
			second[1].reset();
		}
		hadSecond = in.second;
		control(p);

		// The weights of the new network over this host sample: a raised
		// cosine, the same for both channels.
		float w[4] = {1.f, 1.f, 1.f, 1.f};
		for (int k = 0; k < factor; k++) {
			if (fadeLeft > 0) {
				fadeLeft--;
				float t = 1.f - (float) fadeLeft / fadeLength;
				w[k] = 0.5f - 0.5f * std::cos(sfx::kPi * t);
			}
		}
		for (int c = 0; c < channels; c++) {
			float y;
			if (factor == 1) {
				y = stage(c, x[c], w[0]);
			}
			else if (factor == 2) {
				float a, b;
				first[c].up(x[c], a, b);
				a = stage(c, a, w[0]);
				b = stage(c, b, w[1]);
				y = first[c].down(a, b);
			}
			else {
				float a, b, a0, a1, b0, b1;
				first[c].up(x[c], a, b);
				second[c].up(a, a0, a1);
				a0 = stage(c, a0, w[0]);
				a1 = stage(c, a1, w[1]);
				a = second[c].down(a0, a1);
				second[c].up(b, b0, b1);
				b0 = stage(c, b0, w[2]);
				b1 = stage(c, b1, w[3]);
				b = second[c].down(b0, b1);
				y = first[c].down(a, b);
			}
			// A passive network never gives more than it gets; the bound only
			// guards against a cable carrying nonsense.
			out.audio[c] = std::isfinite(y) ? clampf(y, -100.f, 100.f) : 0.f;
		}
		if (channels == 1)
			out.audio[1] = out.audio[0];
	}
};

}  // namespace cf9067
