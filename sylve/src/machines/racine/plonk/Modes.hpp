// Plonk: the six objects as tables of modes. Free of <rack.hpp>.
//
// The firmware of Plonk is closed. The manual says what each object is
// [Manual p.16]: "String: a plain string. Beam: a rectangular beam with
// constant cross-section. Marimba: a beam with variable cross-section,
// producing more harmonic overtones. Drumhead: circular membrane. Membrane:
// rectangular membrane. Plate: rectangular plate", and that the engine comes
// from Applied Acoustics Systems, whose Chromaphone uses the same objects with
// the same words [Chromaphone p.44] and describes them as sums of partials
// whose frequencies, amplitudes (set by the hit position) and decays define
// the object [Chromaphone p.38-39, 46]. That is modal synthesis [JOS, "Modal
// Representation"]: each object is built here from the textbook solutions of
// its equation of motion, a frequency ratio and a mode shape per partial.
//
//   String    ideal string: ratios n, shapes sin(n pi x)   [Wiki String vibration]
//   Beam      free-free Euler-Bernoulli beam: ratios (b_n / b_1)^2 with
//             b_n L = 4.7300, 7.8532, 10.9956, 14.1372, 17.2788, then
//             (2n+1) pi / 2; shapes cosh + cos - s (sinh + sin)  [Wiki Euler-Bernoulli]
//   Marimba   a tuned bar: the first overtone two octaves above the
//             fundamental (4.0), the second three octaves and a major third
//             (10.0) [LaFavre: a C2 bar at 65.70, 262.8 and 662.2 Hz]; above, those of
//             the free beam scaled to continue from 10.0 (est.); shapes of the
//             free beam (est.: the undercut bar has its own shapes, close to
//             these for the first modes)
//   Drumhead  circular membrane clamped at its rim: ratios j_mk / j_01 of the
//             zeros of the Bessel functions, shapes J_m(j_mk r) cos(m t)
//                                                            [Wiki Circular membrane]
//   Membrane  rectangular membrane fixed at its edges, sides 1 and a: ratios
//             sqrt(m^2 + (n/a)^2) / sqrt(1 + 1/a^2), shapes sin sin   [Russell]
//   Plate     rectangular plate simply supported (Kirchhoff): ratios
//             (m^2 + (n/a)^2) / (1 + 1/a^2), shapes sin sin   [Wiki Vibration of plates]
//
// The aspect ratios of the membrane and of the plate are not published
// (est.: 1.25 and 1.5, two ratios that keep the partials from coinciding).
//
// Hit position [Manual p.16]: "Varies from the edge (0) to the middle of the
// object (127)"; "when the resonator is excited in the middle, many of its
// partials are completely attenuated ... the string loses all of its even
// harmonics". Where along the object the edge-to-middle path runs (est.):
// along the string from 2 % of its length to its middle; along the bar from
// its free end to its middle; along a radius of the drumhead from 96 % of the
// radius to the centre; along the diagonal of the rectangles from 3 % to the
// centre. (The exact edge would silence a string or a clamped membrane.)
//
// The shapes are tabulated over 129 positions at the first use (the Bessel
// functions are slow), and read with linear interpolation.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace plonk {

enum ObjectType { STRING, BEAM, MARIMBA, DRUMHEAD, MEMBRANE, PLATE, NUM_TYPES };

/** Partials of an object, at most (est.: Chromaphone offers 4 to 70 modes
[Chromaphone p.44]; 64 keep a plate dense and cost little). */
constexpr int kMaxModes = 64;
constexpr int kPositions = 129;

namespace modes_detail {

constexpr double kPi = 3.14159265358979323846;

/** Bessel function of the first kind, integer order: (1/pi) times the
integral of cos(m t - x sin t) over [0, pi]. The integrand is periodic and
smooth, so the trapezoidal rule converges very fast. */
inline double besselJ(int m, double x) {
	const int n = 64;  // aliasing terms J_{2n-m}(x): negligible for m + x below 100
	double sum = 0.0;
	for (int i = 0; i <= n; i++) {
		double t = kPi * i / n;
		double w = (i == 0 || i == n) ? 0.5 : 1.0;
		sum += w * std::cos(m * t - x * std::sin(t));
	}
	return sum / n;
}

/** The k-th positive zero of J_m, by a scan and bisection. */
inline std::vector<double> besselZeros(int m, int count) {
	std::vector<double> zeros;
	double step = 0.1, x = (m == 0 ? 0.5 : m * 1.0 + 0.5);
	double prev = besselJ(m, x);
	while ((int) zeros.size() < count && x < 30.0) {
		double x2 = x + step, cur = besselJ(m, x2);
		if ((prev < 0.0) != (cur < 0.0)) {
			double a = x, b = x2, fa = prev;
			for (int it = 0; it < 30; it++) {
				double c = 0.5 * (a + b), fc = besselJ(m, c);
				if ((fc < 0.0) == (fa < 0.0)) {
					a = c;
					fa = fc;
				}
				else
					b = c;
			}
			zeros.push_back(0.5 * (a + b));
		}
		x = x2;
		prev = cur;
	}
	return zeros;
}

/** Root b_n L of the free-free beam, cos(b) cosh(b) = 1 [Wiki Euler-Bernoulli]. */
inline double beamRoot(int n) {
	static const double first[5] = {4.7300407449, 7.8532046241, 10.9956078380, 14.1371654913, 17.2787596574};
	return n < 5 ? first[n] : (2 * n + 3) * kPi / 2.0;
}

/** Shape of free-free mode `n` at x in [0, 1], normalised to a unit mean
square over the bar (its value at a free end is 2). Written so that no
large exponentials cancel. */
inline double beamShape(int n, double x) {
	double b = beamRoot(n);
	double sh = std::sinh(b) - std::sin(b);
	// sigma = (cosh b - cos b) / (sinh b - sin b); 1 - sigma written exactly:
	double oneMinusSigma = (std::cos(b) - std::sin(b) - std::exp(-b)) / sh;
	double sigma = 1.0 - oneMinusSigma;
	// cosh(bx) - sigma sinh(bx) = e^{-bx} (1 + sigma) / 2 + e^{bx} (1 - sigma) / 2
	double hyper = std::exp(-b * x) * (1.0 + sigma) / 2.0 + std::exp(b * x) * oneMinusSigma / 2.0;
	return hyper + std::cos(b * x) - sigma * std::sin(b * x);
}

struct Mode {
	double ratio;
	int m, n;  // indices of the mode (meaning depends on the object)
};

}  // namespace modes_detail

/** The partials of the six objects: ratio to the first partial, and the
amplitude at which a strike at each of 129 positions excites them. */
struct ModeTables {
	float ratio[NUM_TYPES][kMaxModes];
	float shape[NUM_TYPES][kPositions][kMaxModes];
	int count[NUM_TYPES];

	static constexpr double kMembraneAspect = 1.25;  // (est.)
	static constexpr double kPlateAspect = 1.5;      // (est.)

	ModeTables() {
		using namespace modes_detail;
		for (int t = 0; t < NUM_TYPES; t++) {
			std::vector<Mode> list = modesOf(t);
			count[t] = std::min((int) list.size(), kMaxModes);
			for (int k = 0; k < count[t]; k++) {
				ratio[t][k] = (float) list[k].ratio;
				double norm = modeNorm(t, list[k]);
				for (int p = 0; p < kPositions; p++)
					shape[t][p][k] = (float) (shapeOf(t, list[k], (double) p / (kPositions - 1)) / norm);
			}
			for (int k = count[t]; k < kMaxModes; k++) {
				ratio[t][k] = 1e9f;
				for (int p = 0; p < kPositions; p++)
					shape[t][p][k] = 0.f;
			}
		}
	}

	static std::vector<modes_detail::Mode> modesOf(int t) {
		using namespace modes_detail;
		std::vector<Mode> list;
		switch (t) {
			case STRING:
				for (int n = 1; n <= kMaxModes; n++)
					list.push_back({(double) n, n, 0});
				break;
			case BEAM: {
				double b0 = beamRoot(0);
				for (int n = 0; n < kMaxModes; n++)
					list.push_back({std::pow(beamRoot(n) / b0, 2.0), n, 0});
			} break;
			case MARIMBA: {
				// 1 : 4 : 10 [LaFavre]; above, the beam's
				// ratios scaled so that its third mode lands on 10 (est.).
				double b0 = beamRoot(0), third = std::pow(beamRoot(2) / b0, 2.0);
				list.push_back({1.0, 0, 0});
				list.push_back({4.0, 1, 0});
				list.push_back({10.0, 2, 0});
				for (int n = 3; n < kMaxModes; n++)
					list.push_back({std::pow(beamRoot(n) / b0, 2.0) * 10.0 / third, n, 0});
			} break;
			case DRUMHEAD: {
				for (int m = 0; m <= 24; m++) {  // the 64 lowest zeros are below 30
					std::vector<double> z = besselZeros(m, 16);
					for (size_t k = 0; k < z.size(); k++)
						list.push_back({z[k], m, (int) k});
				}
				std::sort(list.begin(), list.end(), [](const Mode& a, const Mode& b) { return a.ratio < b.ratio; });
				list.resize(kMaxModes);
				// The ratio to the first zero, j01; shapeOf multiplies back.
				for (Mode& md : list)
					md.ratio /= kJ01;
			} break;
			case MEMBRANE:
			case PLATE: {
				double a = t == MEMBRANE ? kMembraneAspect : kPlateAspect;
				for (int m = 1; m <= 24; m++)
					for (int n = 1; n <= 24; n++) {
						double q = m * m + (n / a) * (n / a);
						double q1 = 1.0 + 1.0 / (a * a);
						double r = t == MEMBRANE ? std::sqrt(q / q1) : q / q1;
						list.push_back({r, m, n});
					}
				std::sort(list.begin(), list.end(), [](const Mode& x, const Mode& y) { return x.ratio < y.ratio; });
				list.resize(kMaxModes);
			} break;
		}
		return list;
	}

	static constexpr double kJ01 = 2.404825557695773;  // first zero of J0

	/** What divides a shape so that its mean square over the object is 1. */
	static double modeNorm(int t, const modes_detail::Mode& md) {
		using namespace modes_detail;
		if (t != DRUMHEAD)
			return 1.0;
		// Over the disc, with cos(m t) at t = 0 [Wiki Circular membrane]
		double j = md.ratio * kJ01;
		return md.m == 0 ? std::fabs(besselJ(1, j)) : std::fabs(besselJ(md.m + 1, j)) / std::sqrt(2.0);
	}

	/** Amplitude of a mode for a strike at `p` (0 edge, 1 middle), before
	modeNorm. */
	static double shapeOf(int t, const modes_detail::Mode& md, double p) {
		using namespace modes_detail;
		switch (t) {
			case STRING: {
				double x = 0.02 + 0.48 * p;
				// Unit mean square: sqrt(2) sin.
				return std::sqrt(2.0) * std::sin(md.m * kPi * x);
			}
			case BEAM:
			case MARIMBA:
				return beamShape(md.m, 0.5 * p);
			case DRUMHEAD: {
				double r = 0.96 * (1.0 - p);
				return besselJ(md.m, md.ratio * kJ01 * r);
			}
			case MEMBRANE:
			case PLATE: {
				double u = 0.03 + 0.47 * p;
				return 2.0 * std::sin(md.m * kPi * u) * std::sin(md.n * kPi * u);
			}
		}
		return 0.0;
	}

	static const ModeTables& get() {
		static const ModeTables tables;
		return tables;
	}
};

}  // namespace plonk
