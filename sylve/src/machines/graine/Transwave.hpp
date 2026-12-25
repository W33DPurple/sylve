#pragma once
// GRAINE, VOICE TRANSWAV: one cycle of the file loops at the note played while
// the place it is taken from moves, as the transwaves of the Ensoniq EPS / ASR.
// Pure C++17, no Rack header (tests/moteurs/transwave.cpp;
// ref/moteurs/ensoniq_transwave/SOURCES.md).
//
// Documented: a forward loop exactly one cycle long, moved through the sample
// by an envelope or the wheel; the pitch stays, the timbre goes by; the hard
// part on the machine is the clicks, and it was done on samples prepared for it.
// Here (est.): the file is cut into cycles once, when it is loaded, on the
// periods found by PitchMap.hpp; the cycles are put in phase and at one level
// (W.EVEN), so any pitched file does. Built off the audio thread.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

#include "PitchMap.hpp"

namespace transwave {

constexpr int kCycles = 128;     // places kept along the file, at most
constexpr int kLog = 10;         // 1024 points a cycle, 256 partials
constexpr int kSize = 1 << kLog;
constexpr int kMips = 8;         // each half the partials, half the points
constexpr int kTotal = 2 * kSize;  // a cycle and its mips (the last places free)
constexpr double kSeam = 0.25;   // how much of a cycle closes on itself (est.)
constexpr double kC4 = 261.6255653005986;
inline int mipAt(int m) { return 2 * kSize - (2 * kSize >> m); }

using C = std::complex<double>;
inline void fft(std::vector<C>& a, bool back) {
	const size_t n = a.size();
	for (size_t i = 1, j = 0; i < n; i++) {
		size_t bit = n >> 1;
		for (; j & bit; bit >>= 1)
			j ^= bit;
		j ^= bit;
		if (i < j)
			std::swap(a[i], a[j]);
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		const double ang = 6.283185307179586 / static_cast<double>(len) * (back ? 1.0 : -1.0);
		std::vector<C> w(len / 2);
		for (size_t k = 0; k < len / 2; k++)
			w[k] = C(std::cos(ang * k), std::sin(ang * k));
		for (size_t i = 0; i < n; i += len)
			for (size_t k = 0; k < len / 2; k++) {
				const C u = a[i + k], v = a[i + k + len / 2] * w[k];
				a[i + k] = u + v;
				a[i + k + len / 2] = u - v;
			}
	}
}

struct Bank {
	int n = 0;                 // cycles, 0 = none
	double note = kC4;         // the note they play at 0 semitone, on a semitone of A 440
	std::vector<int16_t> d;    // n x kTotal
	std::vector<float> gain;   // the level each had
	std::vector<float> even;   // the level that puts them all alike
	bool ok() const { return n > 0; }
};

/// `mono(double frame)`: the file. Allocates: any thread but the audio one.
template <class Mono>
void build(const Mono& mono, int frames, double rate, const pitchmap::Map& map, Bank& b) {
	b = Bank();
	if (frames < 256 || rate < 4000.0)
		return;
	const double usual = map.period > 0.0 ? map.period : rate / kC4;
	b.note = map.period > 0.0 ? 440.0 * std::pow(2.0, std::floor(12.0 * std::log2(rate / map.period / 440.0) + 0.5) / 12.0) : kC4;
	const int n = std::max(1, std::min(kCycles, static_cast<int>(frames / usual)));
	b.d.assign(static_cast<size_t>(n) * kTotal, 0);
	b.gain.assign(static_cast<size_t>(n), 0.f);
	b.even.assign(static_cast<size_t>(n), 0.f);
	std::vector<C> now(kSize), before(kSize), x(kSize);
	std::vector<double> level(static_cast<size_t>(n), 0.0), loud;
	bool have = false;
	for (int i = 0; i < n; i++) {
		const double mid = (i + 0.5) * frames / n;
		// The period there; an octave wrong is put back when the file says so.
		double per = usual;
		double far = 1e18;
		for (const pitchmap::Point& p : map.p)
			if (p.period > 0.0 && std::fabs(p.at - mid) < far) {
				far = std::fabs(p.at - mid);
				per = p.period;
			}
		if (far > 0.1 * rate)
			per = usual;
		const double ratio = per / usual;
		if (std::fabs(ratio - 0.5) < 0.04)
			per *= 2.0;
		else if (std::fabs(ratio - 2.0) < 0.12) {
			double e = 0.0, d = 0.0;
			const double at = std::max(0.0, mid - per);
			for (int k = 0; k < 256; k++) {
				const double q = at + k * per / 256.0, a = mono(q), c = mono(q + 0.5 * per);
				e += a * a + c * c;
				d += (a - c) * (a - c);
			}
			if (d < 0.2 * e)
				per *= 0.5;
		}
		per = std::min(per, frames * 0.45);
		const double at = std::max(per, std::min(mid, frames - per - 2.0));
		auto smooth = [&](double q) {
			const double f = std::floor(q);
			return mono(f) + (mono(f + 1.0) - mono(f)) * (q - f);
		};
		double sum = 0.0;
		for (int k = 0; k < kSize; k++) {
			const double u = static_cast<double>(k) / kSize;
			double v = smooth(at + u * per);
			if (u > 1.0 - kSeam) {  // the end goes into what comes before the start
				const double t = (u - 1.0 + kSeam) / kSeam;
				v += (smooth(at + (u - 1.0) * per) - v) * t;
			}
			now[static_cast<size_t>(k)] = v;
			sum += v;
		}
		for (C& v : now)
			v -= sum / kSize;
		fft(now, false);
		for (int k = kSize / 4; k <= kSize - kSize / 4; k++)
			now[static_cast<size_t>(k)] = 0.0;
		// Turned to lie on the cycle before (the best place of their correlation): they blend without a hole.
		double power = 0.0;
		for (const C& v : now)
			power += std::norm(v);
		if (have && power > 0.0) {
			for (int k = 0; k < kSize; k++)
				x[static_cast<size_t>(k)] = std::conj(before[static_cast<size_t>(k)]) * now[static_cast<size_t>(k)];
			fft(x, true);
			int best = 0;
			for (int k = 1; k < kSize; k++)
				if (x[static_cast<size_t>(k)].real() > x[static_cast<size_t>(best)].real())
					best = k;
			for (int k = 1; k < kSize / 2; k++) {
				const double a = 6.283185307179586 * k * best / kSize;
				now[static_cast<size_t>(k)] *= C(std::cos(a), std::sin(a));
				now[static_cast<size_t>(kSize - k)] = std::conj(now[static_cast<size_t>(k)]);
			}
		}
		if (power > 0.0) {
			before = now;
			have = true;
		}
		// Written at the full scale; the level apart.
		double peak = 0.0;
		std::vector<double> all(kTotal, 0.0);
		for (int m = 0; m < kMips; m++) {
			const int size = kSize >> m, top = size / 4;
			std::vector<C> y(static_cast<size_t>(size));
			for (int k = 1; k < top; k++) {
				y[static_cast<size_t>(k)] = now[static_cast<size_t>(k)];
				y[static_cast<size_t>(size - k)] = now[static_cast<size_t>(kSize - k)];
			}
			if (top <= 1) {
				y[1] = now[1];
				y[static_cast<size_t>(size - 1)] = now[static_cast<size_t>(kSize - 1)];
			}
			fft(y, true);
			for (int k = 0; k < size; k++) {
				const double v = y[static_cast<size_t>(k)].real() / kSize;
				all[static_cast<size_t>(mipAt(m) + k)] = v;
				peak = std::max(peak, std::fabs(v));
			}
		}
		level[static_cast<size_t>(i)] = std::sqrt(power) / kSize;
		if (peak > 0.5) {
			b.gain[static_cast<size_t>(i)] = static_cast<float>(peak / 32767.0);
			for (int k = 0; k < kTotal; k++)
				b.d[static_cast<size_t>(i) * kTotal + static_cast<size_t>(k)] = static_cast<int16_t>(std::lround(all[static_cast<size_t>(k)] * 32767.0 / peak));
			loud.push_back(level[static_cast<size_t>(i)]);
		}
	}
	if (loud.empty()) {
		b = Bank();
		return;
	}
	std::nth_element(loud.begin(), loud.begin() + static_cast<std::ptrdiff_t>(loud.size() * 3 / 4), loud.end());
	const double want = loud[loud.size() * 3 / 4];
	for (int i = 0; i < n; i++)  // a cycle under the rest by more than 30 dB is left there (a tail's noise)
		if (level[static_cast<size_t>(i)] > 0.0)
			b.even[static_cast<size_t>(i)] = b.gain[static_cast<size_t>(i)] * static_cast<float>(std::min(32.0, want / level[static_cast<size_t>(i)]));
	b.n = n;
}

/// W.SCAN -1..1 -> times the file's own speed (0 = held; the middle is wide).
inline double scanOf(float v) {
	const double a = std::fabs(v);
	return a < 0.01 ? 0.0 : (v < 0.f ? -4.0 : 4.0) * a * a;
}

struct Reader {
	double ph = 0.0;
	float at = -1.f;  // the place heard (cycles), a few ms behind the one asked
	void reset() {
		ph = 0.0;
		at = -1.f;
	}
	static float cycle(const int16_t* d, int size, double ph) {
		const double p = ph * size;
		const int i = static_cast<int>(p), k = size - 1;
		const float t = static_cast<float>(p - i);
		const float y0 = d[(i - 1) & k], y1 = d[i & k], y2 = d[(i + 1) & k], y3 = d[(i + 2) & k];
		const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
	/// One sample (int16 units): the cycle at `place` 0..1 of the file, at `hz`.
	/// `smooth` 0..1: one cycle in eight, by steps .. all blended.
	float sample(const Bank& b, double place, double hz, float smooth, float even, double sr) {
		const float want = static_cast<float>((place < 0.0 ? 0.0 : (place > 1.0 ? 1.0 : place)) * (b.n - 1));
		at = at < 0.f ? want : at + (want - at) * static_cast<float>(1.0 / (0.004 * sr));
		const double inc = hz / sr;
		int m = 0;
		while (m < kMips - 1 && (kSize >> m) / 4 * inc > 0.6)  // what folds lands over 0.4 of the rate
			m++;
		const int size = kSize >> m;
		// To the left fewer cycles are used (one in eight at the end): the steps of a transwave of a dozen waves (est.).
		const float hop = 1.f + 7.f * (1.f - smooth), u = at / hop;
		const int k = static_cast<int>(u);
		const int i = std::min(b.n - 1, static_cast<int>(k * hop + 0.5f)), j = std::min(b.n - 1, static_cast<int>((k + 1) * hop + 0.5f));
		const float wide = 0.08f + 0.92f * smooth;
		float t = (u - k - 0.5f) / wide + 0.5f;
		t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
		const int16_t* d = b.d.data() + mipAt(m);
		const size_t si = static_cast<size_t>(i), sj = static_cast<size_t>(j);
		float x = cycle(d + si * kTotal, size, ph) * (b.gain[si] + (b.even[si] - b.gain[si]) * even);
		if (t > 0.f)
			x += (cycle(d + sj * kTotal, size, ph) * (b.gain[sj] + (b.even[sj] - b.gain[sj]) * even) - x) * t;
		ph += inc;
		ph -= std::floor(ph);
		return x;
	}
};

}  // namespace transwave
