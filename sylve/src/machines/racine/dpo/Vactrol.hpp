// The vactrols of the DPO: "Throughout the DPO opto-isolators, commonly called
// Vactrols, are utilized as gain cells, and the result is that the module
// have a slow and organic response to control signals. This manifests itself
// in the smooth crossfading and phase reversal of the Shape parameter"
// [Manual p.5]; "Utilizes six Vactrols" [ModularGrid listing, Make Noise's own
// feature list]. Where they sit is not published (no schematic). This model
// puts them where the manual hears a slow response or a pluck (est.):
//   1, 2  the FM bus index, one per direction (A to B, B to A);
//   3     the Mod bus index;
//   4     the Shape crossfade ("the Shape circuit is slow and smooth" p.12);
//   5     STRIKE, which "briefly opens the Fold circuit to 100 %" (p.9, 13);
//   6     FOLLOW (its lag is modelled in Dpo.hpp by its own law, not here).
//
// Each one is a gain cell: an LED and a cadmium sulphide cell in a divider
// with a load resistor, gain = Rload / (Rload + Rcell). The knob (or CV) sets
// the gain the cell settles at, linearly (est.: the LED drivers are not
// published); the cell itself brings its memory, with the response of the
// VTL5C3, the part the Optomix uses (the laws below are those of
// OPTOMIX/src/dsp/Vactrol.hpp of this repository, same author, GPL, read from
// the VTL5C3 datasheet [VTL5C3] and J. Parker, S. D'Angelo, DAFx-13 [Parker]):
//   - lighting up: first order towards the target, 2.5 ms when bright
//     ("turn-on to 63 % of final R_on, typ. 2.5 ms" [VTL5C3]) and up to 12 ms
//     when it settles dim ([Parker] sec. 3.2), between the two by the
//     logarithm of the target resistance, 1 k -> 2.5 ms, 1 M -> 12 ms (est.);
//   - going dark: the conductance x falls as dx/dt = -(2/t1)(x^1.5 - xe^1.5),
//     R(t) = R0 (1 + t/t1)^2 from R0 = 1 k with t1 = 3.9 ms: 100 k at 35 ms,
//     1 M at about 120 ms, the two points of the datasheet's turn-off curve.
//     A cell lit hard darkens fast at first, then slower and slower: this is
//     what gives STRIKE its pluck and its long quiet tail.
// Load resistor: 100 k (est.), so a fully lit cell (about 1 k) passes 0.99,
// and the cell has fallen to half gain when it reaches 100 k (35 ms after a
// full strike), to a tenth at 900 k (about 115 ms).
#pragma once
#include <algorithm>
#include <cmath>

namespace dpo {

/** Conductances in units of 1 / 1 kohm: 1 is 1 k, 1e-3 is 1 M. */
static constexpr double kVacRef = 1e3;
static constexpr double kVacDark = kVacRef / 1e9;    // 1 G, the darkest (est.)
static constexpr double kVacT1 = 3.9e-3;             // [VTL5C3] turn-off curve
static constexpr double kVacTauBright = 2.5e-3;      // [VTL5C3]
static constexpr double kVacTauDim = 12e-3;          // [Parker] sec. 3.2
static constexpr double kVacLoad = 100e3;            // (est.)
/** The load in the same units: x of a cell equal to the load. */
static constexpr double kVacXLoad = kVacRef / kVacLoad;
/** The brightest the cell gets: 1 k, gain 0.990. */
static constexpr double kVacXMax = 1.0;
static constexpr double kVacGainMax = kVacXMax / (kVacXMax + kVacXLoad);

struct VactrolCell {
	double x = kVacDark;

	void reset() {
		x = kVacDark;
	}

	/** Conductance that gives the gain `g` (0..1, 1 = fully lit). */
	static double xFor(double g) {
		g = std::min(std::max(g, 0.0), 1.0) * kVacGainMax;
		return std::max(kVacXLoad * g / (1.0 - g), kVacDark);
	}

	/** Jumps to the equilibrium of `g` (used at start and by PHASE RESET). */
	void settle(double g) {
		x = xFor(g);
	}

	/** One step of `dt` seconds towards the gain `g`; `speed` scales time (the
	strip's vactrol speed trim). */
	void step(double g, double dt, double speed) {
		double xe = xFor(g);
		if (xe > x) {
			// 1 k -> 2.5 ms, 1 M -> 12 ms, by the logarithm of R (est.)
			double b = std::min(std::max(-std::log10(xe) / 3.0, 0.0), 1.0);
			double tau = kVacTauBright + (kVacTauDim - kVacTauBright) * b;
			double a = dt * speed / tau;
			x += (xe - x) * (a / (1.0 + a));
		}
		else {
			// Explicit step of dx/dt = -(2/t1)(x^1.5 - xe^1.5); the rate is at
			// most 2/t1 = 513 /s at 1 k, well inside one sample.
			double d = dt * speed * (2.0 / kVacT1) * (x * std::sqrt(x) - xe * std::sqrt(xe));
			x = std::max(x - d, xe);
		}
		if (x < kVacDark)
			x = kVacDark;
	}

	/** Gain of the divider, normalised so that a fully lit cell gives 1. */
	float gain() const {
		return (float) (x / (x + kVacXLoad) / kVacGainMax);
	}
};

}  // namespace dpo
