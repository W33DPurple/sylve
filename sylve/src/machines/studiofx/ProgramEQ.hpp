// The EQP-1A program equaliser: a passive network of resistors, capacitors and
// one tapped inductor, which loses about 24 dB, and an amplifier that gives
// them back. The network is solved as a circuit (nodal analysis), not
// imitated with shelves and peaks: every curve, and the way the low BOOST and
// ATTEN work against each other, comes out of the component values. Nothing
// here knows about Rack.
//
// Documents (ref/):
//   [M]  Pulse Techniques "Program equalizer model EQP-1A", owner's manual
//        (EQP-1A_manual.pdf): specifications p.1, curves p.3, operating
//        instructions p.4, "Tubes & potentiometers" p.5 (values and tapers of
//        the five pots), a hand drawing of the network of the earlier EQP-1R
//        p.6 (same topology: 620 ohm termination, 1 M across the key), the
//        amplifier E-72,658-2 p.7;
//   [G]  Gyraf Audio, "Pultec PEQ1A type EQ", reverse-engineered schematic of
//        an EQP-1A, November 2001, corrected with the factory filter drawing
//        (gyraf_pultech.gif): the network with every value;
//   [VW] Vintage Windings, data of the EQ-1A replacement inductor
//        (vintagewindings.com): inductance and capacitor for each of the
//        seven frequencies, winding resistance 14 to 34 ohms.
//
// The network ([G], pots from [M] p.5). Nodes, from the input transformer:
//
//   Vs --Rs-- IN --[HF BOOST 10k lin: IN..W1..A]-- A
//   W1 --C(kcs)-- N1 --L(kcs)-- N2 --[BANDWIDTH 2.5k lin + winding]-- A
//   A --[HF ATTEN 1k lin: A..W2..B]-- B
//   W2 --75R-- N3 --C(atten sel)-- B
//   B --[LF BOOST 10k log, as a rheostat]-- ground,  B --C(cps)-- ground
//   A --[LF ATTEN 100k log, as a rheostat] || C(cps)-- C --1k-- D
//   D --10k-- B,   D --RL-- ground,   output = D
//
// In words: the 10 k of HF BOOST and the 1 k of HF ATTEN are a divider that
// throws away 21 dB. A series L-C from the wiper of HF BOOST shorts the top
// of that divider at one frequency (the peak; BANDWIDTH is the resistance in
// series). A capacitor from the wiper of HF ATTEN shorts the bottom (the high
// shelf cut). LF BOOST lifts the foot of the divider off the ground, but only
// where its capacitor lets it: the bass. LF ATTEN is a resistor in series
// with the output, bridged by a capacitor for everything but the bass. The
// two low capacitors are different (2.2 uF and 0.1 uF at 20 cps), so the
// boost turns over lower than the cut: with both up, the bass rises and the
// low mids dip. That is the "trick" the manual warns against (p.4).
//
// The key IN/OUT "is equivalent to returning ALL boost and attenuate controls
// to their zero positions. The amplifier remains in the circuit." ([M] p.4):
// that is what OUT does here.
#pragma once
#include "Common.hpp"

#include <complex>

namespace eqp1a {

using sfx::clampf;

// --- Component values ------------------------------------------------------
// Source: a 600 ohm line through the 1:1 input transformer, terminated by
// 620 ohms ([M] p.6 and p.7): seen from the network, 600 || 620.
static constexpr double kSource = 305.0;
static constexpr double kHighBoostPot = 10e3;    // [M] p.5: JU-1031, linear
static constexpr double kHighAttenPot = 1e3;     // [M] p.5: JU-1021, linear
static constexpr double kBandwidthPot = 2.5e3;   // [M] p.5: JU-2521, linear
static constexpr double kLowBoostPot = 10e3;     // [M] p.5: JA-1031, audio
static constexpr double kLowAttenPot = 100e3;    // [M] p.5: JA-1041, audio
static constexpr double kAttenSeries = 75.0;     // [G]; 82 ohms on the EQP-1R of [M] p.6
static constexpr double kOutSeries = 1e3;        // [G]: C to D
static constexpr double kOutShunt = 10e3;        // [G]: D to B
// What is left of a pot at the end of its track (est.).
static constexpr double kPotEnd = 1.0;
// The interstage transformer and what loads its secondary, seen from D.
// [M] p.7 shows 43 k across the secondary of the Triad HS-29; with a step-up
// of 1:2 that is 10.75 k at the primary (the ratio is (est.); [G] measured a
// 10k:10k+10k part loaded by 15 k per half, 7.5 k). With this load the low
// boost tops at 13.9 dB against the 13.5 dB of [M] p.1; the low cut then
// bottoms at 23 dB where the manual says 17.5 dB.
static constexpr double kLoad = 10.75e3;

// LOW FREQUENCY selector, CPS 20 / 30 / 60 / 100 ([G]).
static constexpr int kCpsCount = 4;
static constexpr double kLowBoostCap[kCpsCount] = {2.2e-6, 1.0e-6, 470e-9, 330e-9};
static constexpr double kLowAttenCap[kCpsCount] = {100e-9, 47e-9, 22e-9, 15e-9};
static constexpr int kCpsLabel[kCpsCount] = {20, 30, 60, 100};

// HIGH FREQUENCY selector, KCS 3 / 4 / 5 / 8 / 10 / 12 / 16: tap of the
// inductor and capacitor ([VW]; each pair resonates on the engraved
// frequency within 1 %). [G] lists other pairs measured on one unit (15 nF
// and 175 mH at 3 kc ...), some of which fall beside the engraving.
static constexpr int kKcsCount = 7;
static constexpr double kPeakInductor[kKcsCount] = {156e-3, 87.9e-3, 67.5e-3, 48.2e-3, 31.4e-3, 31.4e-3, 29.9e-3};
static constexpr double kPeakCap[kKcsCount] = {18e-9, 18e-9, 15e-9, 8.2e-9, 8.2e-9, 5.6e-9, 3.3e-9};
// Winding resistance: [VW] gives 14 ohms at the first tap and 34 at the
// last; in between, spread by inductance (est.).
static constexpr double kPeakResistance[kKcsCount] = {34.0, 27.0, 23.0, 19.0, 15.0, 15.0, 14.0};
static constexpr int kKcsLabel[kKcsCount] = {3, 4, 5, 8, 10, 12, 16};

// ATTEN SEL 5 / 10 / 20. [G] draws three capacitors, 150 n, 47 n and 47 n,
// on a switch that adds them: 47 n at 20 kc, 94 n at 10, 197 n at 5, each
// step an octave. That the 5 kc position does not also keep the third
// capacitor (244 n) is (est.).
static constexpr int kAttenCount = 3;
static constexpr double kHighAttenCap[kAttenCount] = {197e-9, 94e-9, 47e-9};
static constexpr int kAttenLabel[kAttenCount] = {5, 10, 20};

// --- The amplifier ---------------------------------------------------------
// [M] p.1: "no loss, no gain", 0.15 % of distortion at +10 dBm, +21 dBm at
// most. A push-pull amplifier makes odd harmonics, and stays very clean
// until it runs out. In the level convention of the plugin +21 dBm would be
// 35 V; a module that puts 35 V on a cable when a boost is turned up is of
// no use in Rack, so the ceiling is brought down to 11 V and the knee kept
// sharp: at +4 dBu the distortion is still that of the real amplifier
// (about 0.06 %), at +10 dBm it is already more. Ceiling and knee are (est.).
static constexpr float kCeiling = 11.f;
static constexpr float kOutputLimit = 12.f;

struct Settings {
	float lowBoost = 0.f, lowAtten = 0.f;      // 0..1 (the knobs marked 0 to 10)
	float highBoost = 0.f, highAtten = 0.f;
	float bandwidth = 0.f;                     // 0 sharp .. 1 broad
	int cps = 0;                               // 0..3
	int kcs = 0;                               // 0..6
	int attenSel = 0;                          // 0..2
};

// --- The circuit -----------------------------------------------------------
enum Node { IN, W1, N1, N2, A, W2, N3, B, C, D, NODES, GROUND = -1 };

/** The five parts that store energy, in this order everywhere. */
enum Reactive { PEAK_CAP, PEAK_COIL, ATTEN_CAP, LOW_BOOST_CAP, LOW_ATTEN_CAP, REACTIVES };
static constexpr int kPlus[REACTIVES] = {W1, N1, N3, B, A};
static constexpr int kMinus[REACTIVES] = {N1, N2, B, GROUND, C};
static constexpr bool kIsCoil[REACTIVES] = {false, true, false, false, false};

/** Every value of the network for one position of the controls. */
struct Elements {
	double boostTop, boostBottom;     // HF BOOST: IN..W1, W1..A
	double peakSeries;                // BANDWIDTH + winding
	double attenTop, attenBottom;     // HF ATTEN: A..W2, W2..B
	double lowBoost, lowAtten;        // the two rheostats
	double value[REACTIVES];          // farads, or henries for the coil

	void set(const Settings& s) {
		double hb = clampf(s.highBoost, 0.f, 1.f), ha = clampf(s.highAtten, 0.f, 1.f);
		int cps = std::min(std::max(s.cps, 0), kCpsCount - 1);
		int kcs = std::min(std::max(s.kcs, 0), kKcsCount - 1);
		int sel = std::min(std::max(s.attenSel, 0), kAttenCount - 1);
		// Wiper at the IN end for the most boost, at the A end for the most cut.
		boostTop = std::max((1.0 - hb) * kHighBoostPot, kPotEnd);
		boostBottom = std::max(hb * kHighBoostPot, kPotEnd);
		attenTop = std::max((1.0 - ha) * kHighAttenPot, kPotEnd);
		attenBottom = std::max(ha * kHighAttenPot, kPotEnd);
		peakSeries = clampf(s.bandwidth, 0.f, 1.f) * kBandwidthPot + kPeakResistance[kcs];
		lowBoost = std::max((double) sfx::audioTaper(s.lowBoost) * kLowBoostPot, kPotEnd);
		lowAtten = std::max((double) sfx::audioTaper(s.lowAtten) * kLowAttenPot, kPotEnd);
		value[PEAK_CAP] = kPeakCap[kcs];
		value[PEAK_COIL] = kPeakInductor[kcs];
		value[ATTEN_CAP] = kHighAttenCap[sel];
		value[LOW_BOOST_CAP] = kLowBoostCap[cps];
		value[LOW_ATTEN_CAP] = kLowAttenCap[cps];
	}
};

/** The nodal matrix: `y[i]` is the admittance of reactive part i (j w C or
1 / (j w L) for the response; the conductance of its companion model for the
simulation). T is double or std::complex<double>. */
template <typename T>
struct Nodal {
	T g[NODES][NODES];

	void stamp(int p, int q, T y) {
		g[p][p] += y;
		if (q != GROUND) {
			g[q][q] += y;
			g[p][q] -= y;
			g[q][p] -= y;
		}
	}

	void build(const Elements& e, const T* y) {
		for (int i = 0; i < NODES; i++)
			for (int j = 0; j < NODES; j++)
				g[i][j] = T(0.0);
		stamp(IN, GROUND, T(1.0 / kSource));
		stamp(IN, W1, T(1.0 / e.boostTop));
		stamp(W1, A, T(1.0 / e.boostBottom));
		stamp(N2, A, T(1.0 / e.peakSeries));
		stamp(A, W2, T(1.0 / e.attenTop));
		stamp(W2, B, T(1.0 / e.attenBottom));
		stamp(W2, N3, T(1.0 / kAttenSeries));
		stamp(B, GROUND, T(1.0 / e.lowBoost));
		stamp(A, C, T(1.0 / e.lowAtten));
		stamp(C, D, T(1.0 / kOutSeries));
		stamp(D, B, T(1.0 / kOutShunt));
		stamp(D, GROUND, T(1.0 / kLoad));
		for (int i = 0; i < REACTIVES; i++)
			stamp(kPlus[i], kMinus[i], y[i]);
	}

	/** Solves g x = rhs for `count` right-hand sides at once (Gauss, partial
	pivoting). The matrix is destroyed. */
	void solve(T rhs[][NODES], int count) {
		for (int col = 0; col < NODES; col++) {
			int pivot = col;
			for (int r = col + 1; r < NODES; r++)
				if (std::abs(g[r][col]) > std::abs(g[pivot][col]))
					pivot = r;
			if (pivot != col) {
				for (int c = 0; c < NODES; c++)
					std::swap(g[col][c], g[pivot][c]);
				for (int k = 0; k < count; k++)
					std::swap(rhs[k][col], rhs[k][pivot]);
			}
			T inv = T(1.0) / g[col][col];
			for (int r = col + 1; r < NODES; r++) {
				T f = g[r][col] * inv;
				if (f == T(0.0))
					continue;
				for (int c = col; c < NODES; c++)
					g[r][c] -= f * g[col][c];
				for (int k = 0; k < count; k++)
					rhs[k][r] -= f * rhs[k][col];
			}
		}
		for (int k = 0; k < count; k++)
			for (int r = NODES - 1; r >= 0; r--) {
				T acc = rhs[k][r];
				for (int c = r + 1; c < NODES; c++)
					acc -= g[r][c] * rhs[k][c];
				rhs[k][r] = acc / g[r][r];
			}
	}
};

/** Output of the network over the source voltage at `hz`: the reference the
tests compare the simulation with. */
inline std::complex<double> networkResponse(const Settings& s, double hz) {
	typedef std::complex<double> Cx;
	Elements e;
	e.set(s);
	Cx jw(0.0, 2.0 * 3.14159265358979323846 * hz);
	Cx y[REACTIVES];
	for (int i = 0; i < REACTIVES; i++)
		y[i] = kIsCoil[i] ? Cx(1.0) / (jw * e.value[i]) : jw * e.value[i];
	Nodal<Cx> n;
	n.build(e, y);
	Cx rhs[1][NODES] = {};
	rhs[0][IN] = Cx(1.0 / kSource);
	n.solve(rhs, 1);
	return rhs[0][D];
}

/** Loss of the network with every control at zero (a pure divider then). */
inline double flatLoss() {
	return std::abs(networkResponse(Settings(), 1000.0));
}

/** What the unit does at `hz`, in dB, the amplifier making up the loss. */
inline double responseDb(const Settings& s, double hz) {
	return 20.0 * std::log10(std::abs(networkResponse(s, hz)) / flatLoss());
}

/** The network in time: each capacitor and the coil become a conductance and
a current source that remembers the last sample (trapezoidal rule). With the
controls still, the node voltages are a fixed linear function of the source
and of the five memories: a 6 x 6 table, rebuilt only when a control moves. */
struct Discrete {
	double conductance[REACTIVES] = {};
	double table[REACTIVES][REACTIVES + 1] = {};   // voltage across each part
	double outRow[REACTIVES + 1] = {};             // voltage of D

	/** `rate` is the rate the network runs at. The trapezoidal rule bends
	the frequency axis near half the rate; the peak circuit and the high cut
	capacitor are corrected so that the resonance and the corner stay where
	the components put them. */
	void build(const Settings& s, double rate) {
		Elements e;
		e.set(s);
		auto warp = [rate](double hz) {
			double x = 3.14159265358979323846 * std::min(hz / rate, 0.45);
			return std::tan(x) / x;
		};
		double resonance = 1.0 / (2.0 * 3.14159265358979323846 * std::sqrt(e.value[PEAK_COIL] * e.value[PEAK_CAP]));
		double k = warp(resonance);
		e.value[PEAK_COIL] /= k;
		e.value[PEAK_CAP] /= k;
		int sel = std::min(std::max(s.attenSel, 0), kAttenCount - 1);
		e.value[ATTEN_CAP] /= warp(1000.0 * kAttenLabel[sel]);

		for (int i = 0; i < REACTIVES; i++)
			conductance[i] = kIsCoil[i] ? 1.0 / (2.0 * rate * e.value[i]) : 2.0 * rate * e.value[i];
		Nodal<double> n;
		n.build(e, conductance);
		// One right-hand side for the source, one for each memory current: a
		// capacitor pushes its current into its plus node, the coil pulls it.
		double rhs[REACTIVES + 1][NODES] = {};
		rhs[0][IN] = 1.0 / kSource;
		for (int i = 0; i < REACTIVES; i++) {
			double sign = kIsCoil[i] ? -1.0 : 1.0;
			rhs[i + 1][kPlus[i]] += sign;
			if (kMinus[i] != GROUND)
				rhs[i + 1][kMinus[i]] -= sign;
		}
		n.solve(rhs, REACTIVES + 1);
		for (int k2 = 0; k2 <= REACTIVES; k2++) {
			outRow[k2] = rhs[k2][D];
			for (int i = 0; i < REACTIVES; i++)
				table[i][k2] = rhs[k2][kPlus[i]] - (kMinus[i] != GROUND ? rhs[k2][kMinus[i]] : 0.0);
		}
	}
};

/** The memories of one channel: voltage across and current through each
part. Physical quantities, so they stay valid when a control moves. */
struct NetworkState {
	double v[REACTIVES] = {}, i[REACTIVES] = {};

	void reset() {
		for (int k = 0; k < REACTIVES; k++)
			v[k] = i[k] = 0.0;
	}

	double process(const Discrete& d, double source) {
		double src[REACTIVES + 1];
		src[0] = source;
		for (int k = 0; k < REACTIVES; k++)
			src[k + 1] = i[k] + d.conductance[k] * v[k];
		double out = 0.0;
		for (int k = 0; k <= REACTIVES; k++)
			out += d.outRow[k] * src[k];
		for (int k = 0; k < REACTIVES; k++) {
			double acc = 0.0;
			for (int m = 0; m <= REACTIVES; m++)
				acc += d.table[k][m] * src[m];
			v[k] = acc;
			double gv = d.conductance[k] * acc;
			i[k] = kIsCoil[k] ? gv + src[k + 1] : gv - src[k + 1];
		}
		return out;
	}
};

struct Params : Settings {
	bool in = true;       // the IN / OUT key
	bool power = true;
};

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
};

struct Engine {
	static constexpr int kControlPeriod = 16;   // host samples between two looks at the knobs

	Discrete discrete;
	NetworkState state[2];
	sfx::Halfband2x<8> first[2];     // host rate <-> twice
	sfx::Halfband2x<4> second[2];    // twice <-> four times
	Settings smooth, built;
	double makeup = 1.0;
	float sampleRate = 48000.f;
	float networkRate = 192000.f;
	int factor = 4;
	float cSmooth = 1.f;
	int countdown = 0;
	bool valid = false;

	Engine() {
		makeup = 1.0 / flatLoss();
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		// The trapezoidal rule is exact far below half the rate only: the
		// network runs at 176 kHz or more, where the 16 kc peak and the
		// 20 kc cut keep their shape within 0.15 dB (tests).
		factor = sampleRate < 80000.f ? 4 : (sampleRate < 160000.f ? 2 : 1);
		networkRate = factor * sampleRate;
		cSmooth = sfx::lagCoef(0.012f, kControlPeriod / sampleRate);
		reset();
	}

	void reset() {
		for (int c = 0; c < 2; c++) {
			state[c].reset();
			first[c].reset();
			second[c].reset();
		}
		valid = false;
		countdown = 0;
	}

	/** Delay of the unit in host samples: that of the oversampling filters. */
	float latency() const {
		return factor == 4 ? 31.f + 7.5f : (factor == 2 ? 31.f : 0.f);
	}

	void control(const Params& p) {
		Settings target = p;
		if (!p.in)
			target.lowBoost = target.lowAtten = target.highBoost = target.highAtten = 0.f;
		if (!valid) {
			smooth = target;
		}
		else {
			float* s[5] = {&smooth.lowBoost, &smooth.lowAtten, &smooth.highBoost, &smooth.highAtten, &smooth.bandwidth};
			const float t[5] = {target.lowBoost, target.lowAtten, target.highBoost, target.highAtten, target.bandwidth};
			for (int k = 0; k < 5; k++) {
				*s[k] += cSmooth * (t[k] - *s[k]);
				if (std::fabs(t[k] - *s[k]) < 1e-4f)
					*s[k] = t[k];
			}
			smooth.cps = target.cps;
			smooth.kcs = target.kcs;
			smooth.attenSel = target.attenSel;
		}
		bool same = valid && smooth.lowBoost == built.lowBoost && smooth.lowAtten == built.lowAtten
			&& smooth.highBoost == built.highBoost && smooth.highAtten == built.highAtten
			&& smooth.bandwidth == built.bandwidth && smooth.cps == built.cps && smooth.kcs == built.kcs
			&& smooth.attenSel == built.attenSel;
		if (!same) {
			discrete.build(smooth, networkRate);
			built = smooth;
			valid = true;
		}
	}

	/** Network and amplifier, at the rate of the network. */
	float stage(int c, float x) {
		return sfx::softCeiling((float) (makeup * state[c].process(discrete, x)), kCeiling);
	}

	float twice(int c, float x) {
		float a, b;
		second[c].up(x, a, b);
		a = stage(c, a);
		b = stage(c, b);
		return second[c].down(a, b);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float x[2];
		x[0] = sfx::sanitize(in.audio[0]);
		x[1] = in.second ? sfx::sanitize(in.audio[1]) : x[0];
		if (!p.power) {
			// As for the leveller: OFF is a bypass here, silence on the unit.
			out.audio[0] = x[0];
			out.audio[1] = x[1];
			return;
		}
		if (--countdown <= 0) {
			countdown = kControlPeriod;
			control(p);
		}
		int channels = in.second ? 2 : 1;
		for (int c = 0; c < channels; c++) {
			float y;
			if (factor == 1) {
				y = stage(c, x[c]);
			}
			else {
				float a, b;
				first[c].up(x[c], a, b);
				if (factor == 4) {
					a = twice(c, a);
					b = twice(c, b);
				}
				else {
					a = stage(c, a);
					b = stage(c, b);
				}
				y = first[c].down(a, b);
			}
			// The filter that brings a flattened wave back to the host rate
			// rings a little above the ceiling: cut what sticks out.
			out.audio[c] = clampf(y, -kOutputLimit, kOutputLimit);
		}
		if (channels == 1)
			out.audio[1] = out.audio[0];
	}
};

}  // namespace eqp1a
