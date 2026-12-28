#pragma once
// GRAINE: the pitch along a file, found once when it is loaded (never on the
// audio thread): CYCLIC's AUTO (whole periods of the note) and the cycles of
// TRANSWAVE read it. Pure C++17, no Rack header.
//
// The method is YIN (A. de Cheveigne, H. Kawahara, 2002, "YIN, a fundamental
// frequency estimator"), written here from the paper: the difference function,
// its cumulative mean, the first dip under a threshold; on about 12 kHz, then
// refined at the file's own rate. 40 Hz to 800 Hz.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

namespace pitchmap {

constexpr int kPoints = 256;          // places looked at, evenly along the file (a short file: fewer)
constexpr float kHzMin = 40.f, kHzMax = 800.f;
constexpr float kDip = 0.15f;         // the paper's threshold is 0.1 to 0.15
constexpr float kVoicedMax = 0.35f;   // over: no pitch there

struct Point {
	double at = 0.0;     // frame
	double period = 0.0; // frames, 0 = no pitch
};
struct Map {
	std::vector<Point> p;
	double period = 0.0; // the file's note: the median (0 = none)
};

/// `mono(double frame)`: the file. Allocates: any thread but the audio one. `stop`: given up, the map is what was found.
template <class Mono>
void build(const Mono& mono, int frames, double rate, Map& m, const std::atomic<bool>* stop = nullptr) {
	m.p.clear();
	m.period = 0.0;
	if (frames < 64 || rate < 4000.0)
		return;
	const int dec = std::max(1, static_cast<int>(std::lround(rate / 12000.0)));
	const double drate = rate / dec;
	const int lagMin = static_cast<int>(drate / kHzMax), lagMax = static_cast<int>(drate / kHzMin);
	const int span = 2 * lagMax * dec;  // frames one look needs
	const int n = std::max(1, std::min(kPoints, static_cast<int>(frames / (0.005 * rate))));
	std::vector<double> x(static_cast<size_t>(2 * lagMax + 2)), d(static_cast<size_t>(lagMax + 2));
	std::vector<double> voiced;
	auto look = [&](double at0, double& per) {
		per = 0.0;
		int lm = lagMax;
		if (span > frames)
			lm = std::max(0, frames / (2 * dec) - 1);
		if (lm <= lagMin + 2)
			return;
		const double from = std::max(0.0, std::min(at0 - lm * dec, static_cast<double>(frames - 2 * lm * dec - 1)));
		double e = 0.0;
		for (int i = 0; i < 2 * lm; i++) {
			double a = 0.0;
			for (int k = 0; k < dec; k++)
				a += mono(from + i * dec + k);
			x[static_cast<size_t>(i)] = a / dec;
			e += x[static_cast<size_t>(i)] * x[static_cast<size_t>(i)];
		}
		if (e < 1.0 * 2 * lm)  // silence (int16 units)
			return;
		double run = 0.0;
		d[0] = 1.0;
		for (int lag = 1; lag <= lm; lag++) {
			double s = 0.0;
			for (int i = 0; i < lm; i++) {
				const double q = x[static_cast<size_t>(i)] - x[static_cast<size_t>(i + lag)];
				s += q * q;
			}
			run += s;
			d[static_cast<size_t>(lag)] = run > 0.0 ? s * lag / run : 1.0;
		}
		int best = -1;
		for (int lag = lagMin; lag < lm; lag++)
			if (d[static_cast<size_t>(lag)] < kDip) {
				while (lag + 1 < lm && d[static_cast<size_t>(lag + 1)] < d[static_cast<size_t>(lag)])
					lag++;
				best = lag;
				break;
			}
		if (best < 0) {
			for (int lag = lagMin; lag < lm; lag++)
				if (best < 0 || d[static_cast<size_t>(lag)] < d[static_cast<size_t>(best)])
					best = lag;
			if (best < 0 || d[static_cast<size_t>(best)] > kVoicedMax)
				return;
		}
		// At the file's own rate, around it: the least difference, then its parabola.
		// Over several periods the lag is that many times finer (kMult).
		const int kMult = std::max(1, std::min(4, static_cast<int>(lm / std::max(1, best))));
		const int c = best * dec * kMult, wide = dec * kMult + 2;
		const int w = std::max(64, std::min(2 * lm * dec - c - wide - 1, best * dec * 2));
		if (from + c + wide + w >= frames || c - wide < 2) {
			per = best * static_cast<double>(dec);
			return;
		}
		auto diff = [&](int lag) {
			double s = 0.0;
			for (int i = 0; i < w; i++) {
				const double q = mono(from + i) - mono(from + i + lag);
				s += q * q;
			}
			return s;
		};
		int bl = c;
		double bs = 1e300;
		for (int lag = c - wide; lag <= c + wide; lag++) {
			const double s = diff(lag);
			if (s < bs) {
				bs = s;
				bl = lag;
			}
		}
		const double a = diff(bl - 1), b = diff(bl + 1), den = a + b - 2.0 * bs;
		per = (bl + (den > 0.0 ? std::max(-0.5, std::min(0.5, 0.5 * (a - b) / den)) : 0.0)) / kMult;
	};
	for (int i = 0; i < n && !(stop && stop->load(std::memory_order_relaxed)); i++) {
		Point p;
		p.at = (i + 0.5) * frames / n;
		look(p.at, p.period);
		if (p.period > 0.0)
			voiced.push_back(p.period);
		m.p.push_back(p);
	}
	if (voiced.size() * 8 < static_cast<size_t>(n))
		return;  // under one place in eight has a pitch: a noise, a drum
	std::nth_element(voiced.begin(), voiced.begin() + static_cast<std::ptrdiff_t>(voiced.size() / 2), voiced.end());
	m.period = voiced[voiced.size() / 2];
}

}  // namespace pitchmap
