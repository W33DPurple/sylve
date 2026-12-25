#pragma once
// (2026-12-11, long WAV) The tempo of a WAV file loaded into a RECOLTE track,
// found on the UI thread (it allocates: never on the audio thread). Pure C++17
// (tests/test_recolte_long_wav.cpp).
//
//   1. the energy of the file (mono) every 5 ms over 40 ms, its log;
//   2. the attacks: the rise of that log from a hop to the next (half-wave),
//      smoothed over 15 ms, its mean taken off;
//   3. its autocorrelation (each lag divided by the hops it sums);
//   4. each tempo from `lo` to `hi` BPM (steps of 0.02) scored by a comb: the
//      autocorrelation at 1, 2, 3, 4 beats (interpolated between the lags);
//      the best, refined by a parabola through its neighbours.
//
// The confidence: the comb's mean at the best tempo over the attacks' energy
// (the autocorrelation at lag 0), times how strong the attacks are (a held
// note's ripple is regular, but no tempo), 0..1. A tempo whose double scores
// almost as well is taken for its double (172, not 86). Clicks or drums: 0.6 and more; a
// voice with clear syllables: 0.2-0.5; noise, a held note, a pad: under 0.1.
// RECOLTE plays a file whose confidence is under kTempoSure in RAW.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace recolte {

struct TempoGuess {
	float bpm = 0.f;         // 0: not found (too short, silent)
	float confidence = 0.f;  // 0..1
};
constexpr float kTempoSure = 0.2f;
constexpr float kTempoLo = 70.f, kTempoHi = 180.f;

/// `data`: interleaved stereo, `frames` frames at `rate`.
inline TempoGuess detectTempo(const int16_t* data, int frames, float rate, float lo = kTempoLo, float hi = kTempoHi) {
	TempoGuess g;
	if (!data || frames <= 0 || rate < 1000.f || lo <= 0.f || hi <= lo)
		return g;
	const int hop = std::max(1, static_cast<int>(std::lround(rate / 200.0)));
	const double fps = rate / static_cast<double>(hop);
	const int H = frames / hop;
	const int maxLag = static_cast<int>(std::ceil(4.0 * 60.0 / lo * fps)) + 2;
	if (H < static_cast<int>(4.0 * fps) || H < maxLag + 16)  // under 4 s (or 4 beats at `lo`): no guess
		return g;
	// 1. log energy per hop, over a window of 40 ms (eight hops: the ripple of a
	// low held note stays out), a floor at -60 dB of the full scale (silence is
	// not an attack).
	std::vector<double> hopE(static_cast<size_t>(H));
	for (int h = 0; h < H; h++) {
		double acc = 0.0;
		const int16_t* p = data + static_cast<size_t>(h) * hop * 2;
		for (int i = 0; i < hop; i++) {
			double x = static_cast<double>(p[2 * i]) + p[2 * i + 1];
			acc += x * x;
		}
		hopE[static_cast<size_t>(h)] = acc;
	}
	std::vector<float> e(static_cast<size_t>(H));
	const double floor = 1e-6 * 4.0 * 32767.0 * 32767.0;
	for (int h = 0; h < H; h++) {
		double acc = 0.0;
		int n = 0;
		for (int k = 0; k < 8 && h + k < H; k++, n++)
			acc += hopE[static_cast<size_t>(h + k)];
		e[static_cast<size_t>(h)] = static_cast<float>(std::log(floor + acc / (static_cast<double>(n) * hop)));
	}
	// 2. the rises, smoothed (a triangle of 7 hops), the mean taken off.
	std::vector<float> f(static_cast<size_t>(H), 0.f), s(static_cast<size_t>(H), 0.f);
	for (int h = 1; h < H; h++)
		f[static_cast<size_t>(h)] = std::max(0.f, e[static_cast<size_t>(h)] - e[static_cast<size_t>(h - 1)]);
	// How strong the attacks are: the rise over 40 ms that one hop in 400
	// passes (two a second; 70 BPM has 1.2 beats a second): a held note's
	// ripple, a pad: a few tenths of a neper; a click, a hit, a syllable out of
	// silence: more than two (17 dB). Weak: the comb's answer is no
	// tempo, whatever its regularity.
	std::vector<float> sorted(static_cast<size_t>(H), 0.f);
	for (int h = 8; h < H; h++)  // the rise over the window (40 ms)
		sorted[static_cast<size_t>(h)] = std::max(0.f, e[static_cast<size_t>(h)] - e[static_cast<size_t>(h - 8)]);
	size_t q = sorted.size() - 1 - sorted.size() / 400;
	std::nth_element(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(q), sorted.end());
	const double strength = std::max(0.0, std::min(1.0, sorted[q] / 2.0));
	static const float kTri[7] = {1.f, 2.f, 3.f, 4.f, 3.f, 2.f, 1.f};
	double mean = 0.0;
	for (int h = 0; h < H; h++) {
		float a = 0.f;
		for (int k = -3; k <= 3; k++) {
			int j = h + k;
			if (j >= 0 && j < H)
				a += kTri[k + 3] * f[static_cast<size_t>(j)];
		}
		s[static_cast<size_t>(h)] = a / 16.f;
		mean += a / 16.f;
	}
	mean /= H;
	for (float& v : s)
		v -= static_cast<float>(mean);
	// 3. the autocorrelation up to four beats at `lo`.
	std::vector<double> ac(static_cast<size_t>(maxLag + 2), 0.0);
	for (int L = 0; L <= maxLag + 1; L++) {
		double acc = 0.0;
		const float* a = s.data();
		const float* b = s.data() + L;
		int n = H - L;
		for (int i = 0; i < n; i++)
			acc += static_cast<double>(a[i]) * b[i];
		ac[static_cast<size_t>(L)] = acc / n;
	}
	if (!(ac[0] > 1e-9))
		return g;
	auto at = [&](double lag) {
		int i = static_cast<int>(lag);
		double x = lag - i;
		if (i < 0 || i + 1 > maxLag + 1)
			return 0.0;
		return ac[static_cast<size_t>(i)] * (1.0 - x) + ac[static_cast<size_t>(i + 1)] * x;
	};
	auto comb = [&](double bpm) {
		double beat = 60.0 / bpm * fps;
		return (at(beat) + at(2.0 * beat) + at(3.0 * beat) + at(4.0 * beat)) / 4.0;
	};
	// 4. the tempi scored, the best refined.
	const double step = 0.02;
	double best = lo, bv = -1e300;
	for (double b = lo; b <= hi + 1e-9; b += step) {
		double v = comb(b);
		if (v > bv) {
			bv = v;
			best = b;
		}
	}
	// The double of the best scores almost as well (each other beat of a fast
	// tempo also falls on the slow one's): the fast one.
	if (2.0 * best <= hi && comb(2.0 * best) >= 0.85 * bv) {
		best *= 2.0;
		bv = comb(best);
		for (double b = best - 0.2; b <= best + 0.2; b += step) {
			double v = comb(b);
			if (v > bv) {
				bv = v;
				best = b;
			}
		}
	}
	if (best > lo + step && best < hi - step) {
		double y0 = comb(best - step), y2 = comb(best + step);
		double d = y0 - 2.0 * bv + y2;
		if (d < 0.0)
			best += 0.5 * step * (y0 - y2) / d;
	}
	g.bpm = static_cast<float>(best);
	g.confidence = static_cast<float>(std::max(0.0, std::min(1.0, bv / ac[0])) * strength);
	return g;
}

}  // namespace recolte
