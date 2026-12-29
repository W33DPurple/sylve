#pragma once
// Two sounds made one: B melted into the wave of A (a sound of ATELIER, or a file, into a kick). Not a
// morph from one to the other, not one laid over the other. Off the audio thread; pure C++17.
//
//   1 START   both begin on their attack
//   2 PHASE   the turn of A's lowest partial is followed from the first cycle to the last, its fall included
//   3 LOCK    B is cut into cycles, all begun at the same point of their wave, and read BY THE TURN OF A: its
//             harmonics are A's own, they fall with it, and nothing cancels from one hit to the next
//   4 GRIP    B takes the swell and the fall of A
//   5 SPLIT   under it, A alone, and under half an octave over A's lowest partial while that one falls: the weight and
//             the fall stay whole
//   6 MELT    above it, each takes its place: where one is loud the other makes room, band by band
//   7 WEIGHT  B's wave is turned until its crests fall in the hollows of A's, and what still goes over A's own peak is
//             taken from what is above the split, not from the weight
//
// What comes out: a sound (to be a sample), and its cycles (to be a wavetable, 2048 samples each: the USER tables of
// ONDE). A wavetable keeps the colour and how it moves; not the click, nor the fall of the pitch: `fall` gives that one apart.
#include "../machines/confluence/Fourier.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <tuple>
#include <vector>

namespace core {
namespace blend {

struct Settings {
	float amount = 0.5f;  // 0: A alone, 1: above the split, B alone
	float lock = 1.f;     // B's own pitch, to A's wave
	float grip = 1.f;     // B's own shape, to A's
	float split = 110.f;  // Hz
	float melt = 0.7f;    // laid over, to each in its place
	float tune = 0.f;     // B, semitones: over its own pitch, or, locked, over A's note (then a pure interval: it still fits its wave)
};
struct Sound { std::vector<float> l, r; double rate = 48000.0; };  // r empty: mono
struct Result {
	Sound sound;
	std::vector<float> table;  // 2048 samples a cycle, each peak at most 1
	int cycles = 0;
	float seconds = 0.f;       // from the first cycle to the last, evenly spread: how long the table takes to go by
	float hz = 0.f;            // where A settles
	std::vector<float> fall;   // semitones above it, every 5 ms: the pitch envelope the wavetable needs
	std::vector<float> loud;   // how loud, 0..1, at the same times
	bool followed = false;     // A's turn was found: LOCK acts
	bool pitched = false;      // B has a pitch
};

constexpr int kCycle = 2048;
constexpr double kTwoPi = 6.283185307179586476925;

inline std::vector<float> mid(const Sound& s) {
	std::vector<float> m = s.l;
	for (size_t i = 0; i < m.size() && i < s.r.size(); i++) m[i] = 0.5f * (m[i] + s.r[i]);
	return m;
}
/// Fourth order, no delay: there and back. Nothing under (or over) the whole of it is moved in time.
inline std::vector<float> lowpass(const std::vector<float>& x, double hz, double sr) {
	std::vector<float> y = x;
	const double k = std::tan(3.14159265358979323846 * std::min(hz, 0.45 * sr) / sr), q = 0.70710678, n = 1.0 / (1.0 + k / q + k * k);
	const double b0 = k * k * n, b1 = 2 * b0, a1 = 2 * (k * k - 1) * n, a2 = (1 - k / q + k * k) * n;
	for (int pass = 0; pass < 2; pass++) {
		double s1 = 0, s2 = 0;
		for (float& v : y) {
			const double in = v, out = b0 * in + s1;
			s1 = b1 * in - a1 * out + s2, s2 = b0 * in - a2 * out, v = float(out);
		}
		std::reverse(y.begin(), y.end());
	}
	return y;
}
/// The same, `hz` at each sample (a filter that may move: Simper's).
inline std::vector<float> lowpass(const std::vector<float>& x, const std::vector<float>& hz, double sr) {
	std::vector<float> y = x;
	const size_t n = y.size();
	for (int pass = 0; pass < 2; pass++) {
		double e1 = 0, e2 = 0, g = 0, a1 = 0, a2 = 0, a3 = 0;
		for (size_t k = 0; k < n; k++) {
			const size_t i = pass ? n - 1 - k : k;
			if (k % 16 == 0) g = std::tan(3.14159265358979323846 * std::min(double(hz[i]), 0.45 * sr) / sr), a1 = 1.0 / (1.0 + g * (g + 1.41421356)), a2 = g * a1, a3 = g * a2;
			const double v3 = y[i] - e2, v1 = a1 * e1 + a2 * v3, v2 = e2 + a2 * e1 + a3 * v3;
			e1 = 2 * v1 - e1, e2 = 2 * v2 - e2, y[i] = float(v2);
		}
	}
	return y;
}
inline float top(const std::vector<float>& x) { float m = 0.f; for (float v : x) m = std::max(m, std::fabs(v)); return m; }
/// The first sample of its attack, half a millisecond before.
inline size_t attack(const std::vector<float>& x, double sr) {
	const float t = 0.03f * top(x);
	size_t i = 0;
	while (i < x.size() && std::fabs(x[i]) <= t) i++;
	return i >= x.size() ? 0 : i - std::min(i, size_t(0.0005 * sr));
}
/// How loud, smoothed over `ms`, no delay.
inline std::vector<float> shape(const std::vector<float>& x, double sr, double ms) {
	std::vector<float> e(x.size());
	const double c = std::exp(-1.0 / (ms * 0.001 * sr));
	double s = 0;
	for (size_t i = 0; i < x.size(); i++) s = std::max(double(std::fabs(x[i])), s * c), e[i] = float(s);
	const int w = std::max(1, int(0.001 * sr));  // its corners taken off
	double run = 0;
	std::vector<float> o(x.size());
	for (size_t i = 0; i < x.size() + size_t(w); i++) {
		if (i < x.size()) run += e[i];
		if (i >= size_t(2 * w + 1)) run -= e[i - size_t(2 * w + 1)];
		if (i >= size_t(w)) o[i - size_t(w)] = float(run / (2 * w + 1));
	}
	return o;
}

/// The turn of A's lowest partial (in cycles) at each sample, from where it rises through nought.
struct Turn { std::vector<double> at; double hz = 0.0; bool ok = false; double begin = 0.0, end = 0.0; };
inline Turn follow(const std::vector<float>& x, double sr) {
	Turn t;
	// the wave without its click: low enough at each moment, from the lowest first
	std::vector<double> up;
	std::vector<float> y = lowpass(x, 350.0, sr);
	const std::vector<float> e = shape(y, sr, 30.0);
	const float loud = top(y);
	if (loud < 1e-5f) return t;
	double last = -1e9;
	for (size_t i = 1; i < y.size(); i++) {
		if (!(y[i - 1] <= 0.f && y[i] > 0.f) || e[i] < 0.004f * loud) continue;
		const double z = double(i - 1) + double(-y[i - 1]) / (double(y[i]) - y[i - 1] + 1e-30);
		if (z - last < sr / 600.0) continue;  // a ripple
		up.push_back(z), last = z;
	}
	if (up.size() < 4) return t;
	// steady enough to be a pitch: a cycle is close to the one before
	int bad = 0;
	for (size_t i = 2; i < up.size(); i++) {
		const double p = up[i - 1] - up[i - 2], q = up[i] - up[i - 1];
		if (q > 1.6 * p || q < 0.62 * p) bad++;
	}
	t.ok = bad * 5 <= int(up.size());
	std::vector<double> len;
	for (size_t i = up.size() / 2; i + 1 < up.size(); i++) len.push_back(up[i + 1] - up[i]);
	std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
	t.hz = sr / len[len.size() / 2];
	t.begin = up.front(), t.end = up.back();
	// between two: a cubic through the rises, whose slope is the mean of its neighbours' (never backwards)
	const size_t n = up.size();
	std::vector<double> slope(n);
	for (size_t i = 0; i < n; i++) {
		const double a = i ? 1.0 / (up[i] - up[i - 1]) : 0.0, b = i + 1 < n ? 1.0 / (up[i + 1] - up[i]) : 0.0;
		slope[i] = i && i + 1 < n ? 2.0 * a * b / (a + b) : i ? a : b;
	}
	t.at.resize(x.size());
	size_t k = 0;
	for (size_t i = 0; i < x.size(); i++) {
		const double p = double(i);
		while (k + 2 < n && p >= up[k + 1]) k++;
		if (p < up[0]) t.at[i] = (p - up[0]) * slope[0];
		else if (p >= up[n - 1]) t.at[i] = double(n - 1) + (p - up[n - 1]) * (t.hz / sr);
		else {
			const double h = up[k + 1] - up[k], u = (p - up[k]) / h, u2 = u * u, u3 = u2 * u;
			t.at[i] = double(k) + (3 * u2 - 2 * u3) + h * (slope[k] * (u3 - 2 * u2 + u) + slope[k + 1] * (u3 - u2));
		}
	}
	return t;
}

/// The pitch of a piece of `x`, 0: none. The mean difference of the wave with itself, a cycle later.
inline double pitch(const float* x, int n, double sr) {
	const int lo = int(sr / 1200.0), hi = std::min(n / 2, int(sr / 35.0));
	if (hi <= lo + 2) return 0.0;
	std::vector<double> d(size_t(hi + 1), 1.0);
	double sum = 0.0, power = 0.0;
	for (int i = 0; i < n; i += 2) power += double(x[i]) * x[i];
	if (power < 1e-9) return 0.0;
	int best = 0;
	for (int lag = 1; lag <= hi; lag++) {
		double a = 0.0;
		for (int i = 0; i + hi < n; i += 2) { const double v = double(x[i]) - x[i + lag]; a += v * v; }
		sum += a, d[size_t(lag)] = sum > 0 ? a * lag / sum : 1.0;
	}
	for (int lag = lo; lag < hi; lag++)
		if (d[size_t(lag)] < 0.18 && d[size_t(lag)] <= d[size_t(lag + 1)] && d[size_t(lag)] <= d[size_t(lag - 1)]) { best = lag; break; }
	if (!best) return 0.0;
	const double a = d[size_t(best - 1)], b = d[size_t(best)], c = d[size_t(best + 1)], den = a - 2 * b + c;
	return sr / (best + (std::fabs(den) > 1e-12 ? 0.5 * (a - c) / den : 0.0));
}

/// The cycles of a sound, one a line, kCycle samples, their first partial a sine from nought; seven sizes of brightness.
struct Cycles {
	static constexpr int kLevels = 10;  // 1024 harmonics, 512, ... 2
	std::vector<std::vector<float>> level;
	std::vector<double> at;  // where each was, samples
	std::vector<float> size;
	int n = 0;
	bool pitched = false;
	float read(int l, int c, double turn) const {
		const double p = (turn - std::floor(turn)) * kCycle;
		const int i = int(p) & (kCycle - 1);
		const float f = float(p - std::floor(p));
		const float* w = &level[size_t(l)][size_t(c) * kCycle];
		return w[i] + f * (w[(i + 1) & (kCycle - 1)] - w[i]);
	}
};
inline float cubic(const std::vector<float>& x, double p) {
	const long i = long(std::floor(p));
	const float f = float(p - i);
	auto v = [&](long k) { return k < 0 || k >= long(x.size()) ? 0.f : x[size_t(k)]; };
	const float a = v(i - 1), b = v(i), c = v(i + 1), d = v(i + 2);
	return b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
}
/// Cuts `x` where `where` says a cycle begins and how long it is (samples); each goes round without a step.
template <class Where>
inline Cycles cut(const std::vector<float>& x, int count, Where&& where) {
	Cycles c;
	static const confluence::Fourier f(kCycle);
	c.level.assign(Cycles::kLevels, {});
	for (auto& l : c.level) l.assign(size_t(count) * kCycle, 0.f);
	std::vector<float> re(kCycle), im(kCycle), sr(kCycle), si(kCycle);
	for (int k = 0; k < count; k++) {
		double from = 0.0, len = 0.0;
		if (!where(k, from, len) || len < 8.0) continue;
		const double seam = 0.25;  // of a cycle: its end melts into what came before its beginning
		for (int i = 0; i < kCycle; i++) {
			const double u = double(i) / kCycle;
			float v = cubic(x, from + u * len);
			if (u > 1.0 - seam) { const float w = float((u - 1.0 + seam) / seam); v += (cubic(x, from + (u - 1.0) * len) - v) * w; }
			re[size_t(i)] = v, im[size_t(i)] = 0.f;
		}
		f.run(re.data(), im.data());
		const double turn = std::atan2(re[1], -im[1]);  // a sine from nought: -i
		const int row = c.n++;
		double power = 0.0;
		for (int h = 1; h < kCycle / 2; h++) {
			const double a = -turn * h, co = std::cos(a), s = std::sin(a);
			const float r = float(re[size_t(h)] * co - im[size_t(h)] * s), j = float(re[size_t(h)] * s + im[size_t(h)] * co);
			sr[size_t(h)] = r, si[size_t(h)] = j, power += double(r) * r + double(j) * j;
		}
		for (int l = 0; l < Cycles::kLevels; l++) {
			const int most = (kCycle / 2) >> l;
			std::fill(re.begin(), re.end(), 0.f), std::fill(im.begin(), im.end(), 0.f);
			for (int h = 1; h < most; h++)  // the inverse, by the same transform: the other sign, twice the half
				re[size_t(h)] = 2.f * sr[size_t(h)] / kCycle, im[size_t(h)] = -2.f * si[size_t(h)] / kCycle;
			f.run(re.data(), im.data());
			for (int i = 0; i < kCycle; i++) c.level[size_t(l)][size_t(row) * kCycle + size_t(i)] = re[size_t(i)];
		}
		c.at.push_back(from), c.size.push_back(float(std::sqrt(2.0 * power) / kCycle));
	}
	return c;
}
inline Cycles cyclesOf(const std::vector<float>& x, double sr) {
	const int win = int(0.06 * sr), most = 64;
	const int hop = std::max(int(0.008 * sr), int((x.size() > size_t(win) ? x.size() - size_t(win) : 1) / most + 1));
	std::vector<double> from, len;
	double was = 0.0;
	int found = 0, asked = 0;
	for (size_t p = 0; p + size_t(win) <= x.size() && int(from.size()) < most; p += size_t(hop)) {
		double hz = pitch(&x[p], win, sr);
		asked++;
		if (hz > 0.0) was = hz, found++;
		from.push_back(double(p)), len.push_back(sr / (was > 0.0 ? was : 110.0));
	}
	if (from.empty()) from.push_back(0.0), len.push_back(sr / 110.0);
	Cycles c = cut(x, int(from.size()), [&](int k, double& a, double& b) { a = from[size_t(k)], b = len[size_t(k)]; return true; });
	c.pitched = found * 2 >= asked && found > 0;
	return c;
}

/// The interval nearest to `st` semitones whose waves fall together again after a few cycles.
inline double pure(float st) {
	static const double k[12] = {1.0, 16.0 / 15, 9.0 / 8, 6.0 / 5, 5.0 / 4, 4.0 / 3, 7.0 / 5, 3.0 / 2, 8.0 / 5, 5.0 / 3, 7.0 / 4, 15.0 / 8};
	const int s = int(std::lround(st)), o = int(std::floor(s / 12.0));
	return std::ldexp(k[s - 12 * o], o);
}
/// B read by the turn of A.
/// `offset`: its wave turned, in cycles.
inline std::vector<float> locked(const Cycles& c, const Turn& t, size_t n, double sr, float tune, double offset = 0.0) {
	std::vector<float> y(n, 0.f);
	if (!c.n) return y;
	const double times = pure(tune);
	size_t k = 0;
	for (size_t i = 0; i < n; i++) {
		const double turn = t.at[i] * times + offset, speed = std::max(1e-6, (i + 1 < n ? t.at[i + 1] - t.at[i] : t.at[i] - t.at[i - 1]) * times);
		while (k + 1 < c.at.size() && c.at[k + 1] <= double(i)) k++;
		const size_t to = std::min(k + 1, c.at.size() - 1);
		const float w = to == k ? 0.f : float(std::max(0.0, std::min(1.0, (double(i) - c.at[k]) / (c.at[to] - c.at[k]))));
		int l = 0;  // no harmonic above half the rate
		while (l + 1 < Cycles::kLevels && ((kCycle / 2) >> l) * speed > 0.45) l++;
		y[i] = c.read(l, int(k), turn) * (1.f - w) + c.read(l, int(to), turn) * w;
	}
	(void) sr;
	return y;
}

/// A and B above the split, each in its place: `share` 0 added as they are, 1 the loudest of a band takes it.
inline void melt(std::vector<float>& a, std::vector<float>& b, double sr, float share, float ga, float gb) {
	constexpr int N = 1024, H = N / 4;
	static const confluence::Fourier f(N);
	if (share <= 0.f) { for (size_t i = 0; i < a.size(); i++) a[i] *= ga, b[i] *= gb; return; }
	std::vector<float> win(N), oa(a.size() + 2 * N, 0.f), ob(oa.size(), 0.f), re(N), im(N);
	for (int i = 0; i < N; i++) win[size_t(i)] = float(0.5 - 0.5 * std::cos(kTwoPi * i / N));
	std::vector<int> band(N / 2 + 1);  // a third of an octave
	int bands = 0;
	for (int k = 0; k <= N / 2; k++) band[size_t(k)] = std::max(0, int(3.0 * std::log2(std::max(1.0, k * sr / N / 60.0)))), bands = std::max(bands, band[size_t(k)] + 1);
	std::vector<double> pa(static_cast<size_t>(bands)), pb(pa.size()), wa(pa.size(), 1.0), wb(pa.size(), 1.0);
	for (long at = -N + H; at < long(a.size()); at += H) {
		for (int i = 0; i < N; i++) {
			const long p = at + i;
			const bool in = p >= 0 && p < long(a.size());
			re[size_t(i)] = in ? a[size_t(p)] * ga * win[size_t(i)] : 0.f, im[size_t(i)] = in ? b[size_t(p)] * gb * win[size_t(i)] : 0.f;
		}
		f.run(re.data(), im.data());
		std::fill(pa.begin(), pa.end(), 0.0), std::fill(pb.begin(), pb.end(), 0.0);
		for (int k = 1; k < N / 2; k++) {
			float x, y;
			f.split(re.data(), im.data(), k, x, y);
			pa[size_t(band[size_t(k)])] += double(x) * x, pb[size_t(band[size_t(k)])] += double(y) * y;
		}
		for (int k = 0; k < bands; k++) {
			const size_t z = size_t(k);
			const double all = pa[z] + pb[z] + 1e-12, sa = pa[z] / all, sb = pb[z] / all;
			// what the two weigh together stays: only who holds the band changes
			double x = 1.0 + share * (sa * sa * (3 - 2 * sa) - 1.0), y = 1.0 + share * (sb * sb * (3 - 2 * sb) - 1.0);
			const double keep = std::sqrt(all / (pa[z] * x * x + pb[z] * y * y + 1e-12));
			x *= std::min(keep, 1.6), y *= std::min(keep, 1.6);
			wa[z] += 0.6 * (x - wa[z]), wb[z] += 0.6 * (y - wb[z]);  // no jump from one look to the next
		}
		// the two spectra apart, weighed, together again: A in the real part, B in the other
		std::vector<float> r2(N, 0.f), i2(N, 0.f);
		for (int k = 1; k < N / 2; k++) {
			const int j = N - k;
			const float ar = 0.5f * (re[size_t(k)] + re[size_t(j)]), ai = 0.5f * (im[size_t(k)] - im[size_t(j)]), br = 0.5f * (im[size_t(k)] + im[size_t(j)]), bi = 0.5f * (re[size_t(j)] - re[size_t(k)]);
			const float x = float(wa[size_t(band[size_t(k)])]), y = float(wb[size_t(band[size_t(k)])]);
			const float Ar = ar * x, Ai = ai * x, Br = br * y, Bi = bi * y;
			r2[size_t(k)] = Ar - Bi, i2[size_t(k)] = Ai + Br, r2[size_t(j)] = Ar + Bi, i2[size_t(j)] = Br - Ai;
		}
		for (int i = 0; i < N; i++) i2[size_t(i)] = -i2[size_t(i)];
		f.run(r2.data(), i2.data());
		for (int i = 0; i < N; i++) {
			const long p = at + i;
			if (p < 0 || p >= long(oa.size())) continue;
			const float g = win[size_t(i)] / (1.5f * N);  // Hann twice, four times over: 1.5
			oa[size_t(p)] += r2[size_t(i)] * g, ob[size_t(p)] += -i2[size_t(i)] * g;
		}
	}
	for (size_t i = 0; i < a.size(); i++) a[i] = oa[i], b[i] = ob[i];
}

inline double power(const std::vector<float>& x, size_t from, size_t to) {
	double p = 0.0;
	for (size_t i = from; i < std::min(to, x.size()); i++) p += double(x[i]) * x[i];
	return p;
}

/// Both at the same rate. It lasts as long as A.
inline Result make(const Sound& A, const Sound& B, const Settings& s) {
	Result out;
	const double sr = A.rate;
	const std::vector<float> am = mid(A), bm0 = mid(B);
	if (am.empty()) return out;
	const size_t a0 = attack(am, sr), b0 = attack(bm0, sr), n = am.size() - a0;
	const bool wide = !A.r.empty() || !B.r.empty();
	std::vector<float> a(am.begin() + long(a0), am.end()), b(bm0.begin() + long(std::min(b0, bm0.size())), bm0.end());
	const Turn turn = follow(a, sr);
	out.followed = turn.ok, out.hz = float(turn.hz);
	const Cycles c = cyclesOf(b, sr);
	out.pitched = c.pitched;
	const float lock = turn.ok ? std::max(0.f, std::min(1.f, s.lock)) : 0.f;

	auto channel = [&](const std::vector<float>& x, const std::vector<float>& own) {
		std::vector<float> xa(x.begin() + long(std::min(a0, x.size())), x.end());
		xa.resize(n, 0.f);
		std::vector<float> xb(n, 0.f);
		const double speed = std::pow(2.0, s.tune / 12.0);
		if (lock < 1.f)
			for (size_t i = 0; i < n; i++) xb[i] = cubic(own, double(b0) + double(i) * speed);
		return std::pair<std::vector<float>, std::vector<float>>(std::move(xa), std::move(xb));
	};
	const std::vector<float> ea = shape(a, sr, 25.0);
	const size_t early = size_t(0.25 * sr);
	std::vector<float> split(n, s.split);
	if (turn.ok)
		for (size_t i = 0; i < n; i++) split[i] = std::max(s.split, float(1.5 * sr * std::max(0.0, i + 1 < n ? turn.at[i + 1] - turn.at[i] : turn.at[i] - turn.at[i - 1])));
	double offset = 0.0;
	if (lock > 0.f) {  // the crests of B in the hollows of A
		const size_t some = std::min(n, size_t(0.15 * sr));
		const std::vector<float> w0 = lowpass(a, split, sr);
		float least = 1e30f;
		for (int k = 0; k < 16; k++) {
			std::vector<float> x = locked(c, turn, some, sr, s.tune, k / 16.0);
			const std::vector<float> under = lowpass(x, split, sr);
			double pa = 0, pb = 1e-12;
			for (size_t i = 0; i < some; i++) x[i] = (x[i] - under[i]) * ea[i], pa += double(w0[i]) * w0[i], pb += double(x[i]) * x[i];
			const float g = float(0.6 * std::sqrt(pa / pb));
			float m = 0.f;
			for (size_t i = 0; i < some; i++) m = std::max(m, std::fabs(w0[i] + g * x[i]));
			if (m < least) least = m, offset = k / 16.0;
		}
	}
	const std::vector<float> read = lock > 0.f ? locked(c, turn, n, sr, s.tune, offset) : std::vector<float>(n, 0.f);
	float gain = 0.f;  // the same on both sides
	auto side = [&](const std::vector<float>& x, const std::vector<float>& own) {
		auto [xa, xb] = channel(x, own);
		for (size_t i = 0; i < n; i++) xb[i] += lock * (read[i] - xb[i]);
		// the shape of A on B
		const std::vector<float> eb = shape(xb, sr, 25.0);
		const float tb = std::max(1e-6f, top(eb)), ta = std::max(1e-6f, top(ea)), g = std::max(0.f, std::min(1.f, s.grip));
		for (size_t i = 0; i < n; i++) {
			const float have = std::max(eb[i] / tb, 0.01f), want = ea[i] / ta;
			xb[i] *= std::pow(want / have, g);
		}
		std::vector<float> lowA = lowpass(xa, split, sr), lowB = lowpass(xb, split, sr);
		for (size_t i = 0; i < n; i++) xa[i] -= lowA[i], xb[i] -= lowB[i];
		if (gain == 0.f) {  // as loud as A there, or as its low part when A has nothing above
			const double pa = std::max(power(xa, 0, early), 0.05 * power(lowA, 0, early)), pb = power(xb, 0, early);
			gain = pb > 1e-12 ? float(std::min(64.0, std::sqrt(pa / pb))) : 1.f;
		}
		const float m = std::max(0.f, std::min(1.f, s.amount));
		melt(xa, xb, sr, s.melt * 4.f * m * (1.f - m), std::cos(0.5f * 3.14159265f * m), gain * std::sin(0.5f * 3.14159265f * m) * 1.41421356f);
		for (size_t i = 0; i < n; i++) xa[i] += xb[i];
		return std::pair<std::vector<float>, std::vector<float>>(std::move(lowA), std::move(xa));
	};
	out.sound.rate = sr;
	const std::vector<float> bl = B.l, br = B.r.empty() ? B.l : B.r;
	auto [lowL, upL] = side(A.l, bl);
	std::vector<float> lowR, upR;
	if (wide) std::tie(lowR, upR) = side(A.r.empty() ? A.l : A.r, br);
	{  // what goes over A's peak is taken from above the split, a millisecond around
		const float peak = std::max(std::max(top(A.l), top(A.r)), 1.02f * std::max(top(lowL), top(lowR)));
		std::vector<float> g(n, 1.f);
		auto hold = [&](const std::vector<float>& low, const std::vector<float>& up) {
			for (size_t i = 0; i < low.size(); i++)
				if (std::fabs(low[i] + up[i]) > peak) g[i] = std::min(g[i], std::max(0.f, (peak - (up[i] > 0.f ? low[i] : -low[i])) / std::fabs(up[i])));
		};
		hold(lowL, upL), hold(lowR, upR);
		const size_t w = std::max<size_t>(1, size_t(0.0007 * sr));
		std::vector<float> least(n, 1.f);
		for (size_t i = 0; i < n; i++)
			if (g[i] < 1.f)
				for (size_t k = i > w ? i - w : 0; k < std::min(n, i + w + 1); k++) least[k] = std::min(least[k], g[i]);
		double run = 0.0;
		for (size_t k = 0; k < std::min(n, w); k++) run += least[k];
		for (size_t i = 0; i < n; i++) {  // its mean over the same width: smooth, and never more than was allowed
			run += i + w < n ? least[i + w] : 1.f;
			if (i > w) run -= least[i - w - 1];
			const float m = float(run / double(std::min(i, w) + w + 1));
			lowL[i] += m * upL[i];
			if (wide) lowR[i] += m * upR[i];
		}
	}
	out.sound.l = std::move(lowL), out.sound.r = std::move(lowR);
	// no louder than A was, its end closed
	const float t = std::max(top(out.sound.l), top(out.sound.r)), was = std::max(top(A.l), top(A.r));
	const float g = t > 1e-6f ? was / t : 1.f;
	const size_t close = std::min(n, size_t(0.004 * sr)), open = std::min(n, size_t(0.0005 * sr));  // (1.6) and its start: it began up to 2.7 V high, a click
	for (auto* v : {&out.sound.l, &out.sound.r})
		for (size_t i = 0; i < v->size(); i++) (*v)[i] *= g * (i + close > n ? float(n - i) / close : 1.f) * (i < open ? float(i) / open : 1.f);

	// its cycles: from the first whole one to where it is 36 dB down
	if (turn.ok) {
		const std::vector<float> m = mid(out.sound), e = shape(m, sr, 25.0);
		const float loud = top(e);
		size_t last = n;
		while (last > 0 && e[last - 1] < 0.016f * loud) last--;
		std::vector<double> rise;
		for (size_t i = 1; i < last; i++)
			if (std::floor(turn.at[i]) > std::floor(turn.at[i - 1]) && turn.at[i] >= 0.5) rise.push_back(double(i - 1) + (std::floor(turn.at[i]) - turn.at[i - 1]) / (turn.at[i] - turn.at[i - 1]));
		const int have = int(rise.size()) - 1, want = std::min(32, have);
		if (want >= 1) {
			const Cycles w = cut(m, want, [&](int k, double& from, double& len) {
				const double at = want == 1 ? rise[0] : rise[0] + (rise[size_t(have - 1)] - rise[0]) * k / (want - 1);  // evenly in time, not in cycles
				const int i = std::min(have - 1, int(std::lower_bound(rise.begin(), rise.end(), at - 0.5) - rise.begin()));
				from = rise[size_t(i)], len = rise[size_t(i) + 1] - rise[size_t(i)];
				return true;
			});
			out.seconds = float((rise[size_t(have - 1)] - rise[0]) / sr);
			out.cycles = w.n, out.table.assign(w.level[0].begin(), w.level[0].begin() + long(size_t(w.n) * kCycle));
			for (int k = 0; k < w.n; k++) {
				float p = 1e-9f;
				for (int i = 0; i < kCycle; i++) p = std::max(p, std::fabs(out.table[size_t(k) * kCycle + size_t(i)]));
				for (int i = 0; i < kCycle; i++) out.table[size_t(k) * kCycle + size_t(i)] /= p;
			}
		}
		const size_t step = size_t(0.005 * sr);
		for (size_t i = 0; i + step < last; i += step) out.fall.push_back(float(12.0 * std::log2(std::max(1e-3, (turn.at[i + step] - turn.at[i]) / double(step) * sr / turn.hz)))),
			out.loud.push_back(e[i] / std::max(1e-9f, loud));
	}
	return out;
}

}  // namespace blend
}  // namespace core
