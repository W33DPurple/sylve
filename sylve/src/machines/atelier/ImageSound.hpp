#pragma once
// A picture made a sound. Off the audio thread; pure C++17, no Rack.
//
//   TABLE  a column = a place in a wavetable, a row = a harmonic (the lowest: the fundamental), its light = how
//          loud. It plays every note; the place in the table goes over the picture from left to right.
//   SCAN   the picture read from left to right in time: low rows are low notes, high rows high ones (as many rows an
//          octave everywhere), the colour = the place, warm at the left, cold at the right. A whole sound.
//
// In both: a sum of sines, none of them above 0.45 of the rate, so nothing folds and there is no DC. Their phases are
// spread (never all from nought: a white column would be a click), and the same picture gives the same sound.
// What makes a photograph a sound and not a grey noise: `floor` (what is dark is silent), `contrast`, `edges` (its
// outlines alone); in SCAN a row gives way to a brighter neighbour.
#include "../../core/Blend.hpp"  // Sound, the size of a cycle
#include "../LevelMatch.hpp"
#include "../confluence/Fourier.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>

namespace imagesound {

constexpr int kW = 256, kH = 128, kPixels = kW * kH;
constexpr int kFrames = 64;                        // of the wavetable: four columns each
constexpr int kCycle = core::blend::kCycle;        // 2048 samples
constexpr double kLowest = 40.0;                   // Hz, SCAN's first row
constexpr double kHearHz = 130.8127826502993;      // C3: the note a TABLE is heard on
constexpr float kVolts = 0.8f, kCrest = 6.f;       // as ATELIER's GEN: its loudest 200 ms, K weighted; its crest at most
constexpr double kPi = 3.14159265358979323846;

/// What is heard of a picture: its light, and its side (-127 left .. 127 right). Row 0 is the lowest.
struct Picture {
	std::vector<uint8_t> light = std::vector<uint8_t>(kPixels, 0);
	std::vector<int8_t> side = std::vector<int8_t>(kPixels, 0);
	bool empty() const { return std::all_of(light.begin(), light.end(), [](uint8_t v) { return v == 0; }); }
	/// Kept coarse from the start: a session brings back exactly what was heard.
	void put(int x, int y, float l, float s) {
		const size_t i = static_cast<size_t>(y) * kW + static_cast<size_t>(x);
		light[i] = static_cast<uint8_t>(std::min(252, 4 * static_cast<int>(std::lround(63.f * std::max(0.f, std::min(1.f, l))))));
		side[i] = static_cast<int8_t>(16 * static_cast<int>(std::lround(7.f * std::max(-1.f, std::min(1.f, s)))));
	}
	float lightAt(int x, int y) const { return static_cast<float>(light[static_cast<size_t>(y) * kW + static_cast<size_t>(x)]) / 252.f; }
	float sideAt(int x, int y) const { return static_cast<float>(side[static_cast<size_t>(y) * kW + static_cast<size_t>(x)]) / 112.f; }
};

struct Settings {
	bool scan = true;
	float seconds = 2.f;
	float contrast = 0.6f;   // 0..1
	float floor = 0.1f;      // 0..1: under it, silence
	float edges = 0.f;       // 0 the picture, 1 its outlines
	float top = 0.75f;       // 0..1: SCAN the highest row, 1 to 16 kHz; TABLE the harmonics, 16 to 256
	uint16_t scale = 0;      // SCAN: the notes allowed, bit n = n semitones over C; 0: every pitch
	float width = 1.f;       // SCAN: how far the colours go, 0 = all in the middle
	double rate = 48000.0;
};
inline double topHz(float x) { return 1000.0 * std::pow(16.0, std::max(0.f, std::min(1.f, x))); }
inline int topHarmonic(float x) { return static_cast<int>(std::lround(16.0 * std::pow(16.0, std::max(0.f, std::min(1.f, x))))); }

struct Result {
	core::blend::Sound sound;  // what is heard: 1.0 = 10 V
	std::vector<float> table;  // kFrames cycles of 2048, the highest peak at 1
	float seconds = 0.f;
	float loud = 0.f;          // the loudest cycle played on C4, K weighted (its peak at 1)
	int partials = 0;
	bool empty = true;
};

// --- the light of a row, as a level -----------------------------------------------------------------------------------
/// The levels heard, 0..1, a row after the other from the lowest (`thin`: a row gives way to a brighter neighbour).
inline std::vector<float> levels(const Picture& p, const Settings& s, bool thin) {
	std::vector<float> v(static_cast<size_t>(kPixels));
	for (size_t i = 0; i < v.size(); i++) v[i] = static_cast<float>(p.light[i]) / 252.f;
	auto at = [](const std::vector<float>& a, int x, int y) {
		return a[static_cast<size_t>(std::max(0, std::min(kH - 1, y))) * kW + static_cast<size_t>(std::max(0, std::min(kW - 1, x)))];
	};
	const float e = std::max(0.f, std::min(1.f, s.edges));
	if (e > 0.f) {
		std::vector<float> g(v.size());
		for (int y = 0; y < kH; y++)
			for (int x = 0; x < kW; x++) {
				const float dx = at(v, x + 1, y - 1) + 2.f * at(v, x + 1, y) + at(v, x + 1, y + 1) - at(v, x - 1, y - 1) - 2.f * at(v, x - 1, y) - at(v, x - 1, y + 1);
				const float dy = at(v, x - 1, y + 1) + 2.f * at(v, x, y + 1) + at(v, x + 1, y + 1) - at(v, x - 1, y - 1) - 2.f * at(v, x, y - 1) - at(v, x + 1, y - 1);
				g[static_cast<size_t>(y) * kW + static_cast<size_t>(x)] = std::sqrt(dx * dx + dy * dy);
			}
		std::vector<float> sorted = g;  // the strongest line at 1, but for a few points
		const size_t most = sorted.size() - sorted.size() / 200;
		std::nth_element(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(most), sorted.end());
		const float full = std::max(0.05f, sorted[most]);
		for (size_t i = 0; i < v.size(); i++) v[i] += e * (std::min(1.f, g[i] / full) - v[i]);
	}
	const float high = *std::max_element(v.begin(), v.end()), f = std::max(0.f, std::min(0.95f, s.floor));
	if (high < 0.01f) return std::vector<float>(v.size(), 0.f);
	const float gamma = 0.5f * std::pow(8.f, std::max(0.f, std::min(1.f, s.contrast)));
	for (float& x : v) {
		x = (x / high - f) / (1.f - f);
		x = x <= 0.004f ? 0.f : std::pow(x, gamma);
	}
	if (!thin) return v;
	std::vector<float> o(v.size());
	for (int y = 0; y < kH; y++)
		for (int x = 0; x < kW; x++) {
			const float me = at(v, x, y);
			const float over = std::max(std::max(at(v, x, y - 1), at(v, x, y + 1)), std::max(at(v, x, y - 2), at(v, x, y + 2)));
			const float k = over > me ? me / over : 1.f;
			o[static_cast<size_t>(y) * kW + static_cast<size_t>(x)] = me * k * k;
		}
	return o;
}
/// How much of the picture speaks, 0..1.
inline float filled(const std::vector<float>& v) {
	size_t n = 0;
	for (float x : v) n += x > 0.1f;
	return v.empty() ? 0.f : static_cast<float>(n) / static_cast<float>(v.size());
}

// --- a sum of sines whose levels move ------------------------------------------------------------------------------------
struct Partial {
	double hz = 0.0, phase = 0.0;
	std::vector<float> l, r;  // its level at each column, on each side
};
inline void lay(const std::vector<Partial>& ps, size_t frames, double sr, std::vector<float>& l, std::vector<float>& r) {
	l.assign(frames, 0.f), r.assign(frames, 0.f);
	for (const Partial& p : ps) {
		const int n = static_cast<int>(p.l.size());
		if (p.hz >= 0.45 * sr || n < 1) continue;
		const double step = 2.0 * kPi * p.hz / sr, wide = static_cast<double>(frames) / n;
		const double cs = std::cos(step), sn = std::sin(step);
		// from the middle of a column to the middle of the next, straight; the first and the last held to the ends
		for (int c = -1; c < n; c++) {
			const size_t a = static_cast<size_t>(std::max(0.0, std::ceil((c + 0.5) * wide))), b = std::min(frames, static_cast<size_t>(std::ceil((c + 1.5) * wide)));
			const size_t i0 = static_cast<size_t>(std::max(0, c)), i1 = static_cast<size_t>(std::min(n - 1, c + 1));
			const float l0 = p.l[i0], l1 = p.l[i1], r0 = p.r[i0], r1 = p.r[i1];
			if (a >= b || (l0 == 0.f && l1 == 0.f && r0 == 0.f && r1 == 0.f)) continue;
			const double turn = p.phase + step * static_cast<double>(a);
			double re = std::cos(turn), im = std::sin(turn);
			const float dw = static_cast<float>(1.0 / wide);
			float w = static_cast<float>((static_cast<double>(a) - (c + 0.5) * wide) / wide);
			for (size_t i = a; i < b; i++) {
				const float x = static_cast<float>(im);
				l[i] += x * (l0 + (l1 - l0) * w), r[i] += x * (r0 + (r1 - r0) * w);
				w += dw;
				const double t = re * cs - im * sn;
				im = re * sn + im * cs, re = t;
			}
		}
	}
}
/// A number of its own for each row, 0..1, always the same.
inline double spread(uint32_t k) {
	k = (k + 1u) * 2654435761u;
	k ^= k >> 15, k *= 2246822519u, k ^= k >> 13;
	return static_cast<double>(k & 0xFFFFFFu) / 16777216.0;
}

/// No louder than a sound of ATELIER's GEN: its loudest 200 ms at kVolts, its crest under kCrest. The ends closed.
inline void settle(core::blend::Sound& s) {
	const size_t n = s.l.size();
	const size_t in = std::min(n / 2, static_cast<size_t>(0.002 * s.rate)), out = std::min(n / 2, static_cast<size_t>(0.008 * s.rate));
	levelmatch::KWeight k[2];
	const size_t hop = std::max<size_t>(1, static_cast<size_t>(0.05 * s.rate));
	double part[4] = {}, sum = 0.0, best = 0.0;
	float top = 0.f;
	for (auto& w : k) w.setRate(static_cast<float>(s.rate)), w.reset();
	for (size_t i = 0, h = 0; i < n + 4 * hop; i++) {
		float a = 0.f, b = 0.f;
		if (i < n) {
			const float g = std::min(in ? std::min(1.f, static_cast<float>(i) / static_cast<float>(in)) : 1.f, out ? std::min(1.f, static_cast<float>(n - 1 - i) / static_cast<float>(out)) : 1.f);
			a = s.l[i] *= g, b = s.r[i] *= g;
			top = std::max(top, std::max(std::fabs(a), std::fabs(b)));
		}
		const float x = k[0].process(a), y = k[1].process(b);
		sum += 0.5 * (static_cast<double>(x) * x + static_cast<double>(y) * y);
		if ((i + 1) % hop) continue;
		part[h++ % 4] = sum / static_cast<double>(hop), sum = 0.0;
		best = std::max(best, 0.25 * (part[0] + part[1] + part[2] + part[3]));
	}
	const float loud = static_cast<float>(std::sqrt(best));
	const float g = loud > 1e-9f && top > 1e-9f ? 0.1f * std::min(kVolts / loud, kCrest / top) : 0.f;
	for (size_t i = 0; i < n; i++) s.l[i] *= g, s.r[i] *= g;
}

// --- TABLE ---------------------------------------------------------------------------------------------------------------
/// The levels of the harmonics of each frame. A frame half as loud comes 3 dB down, not 6; before the first lit column and
/// after the last, the nearest lit one: a stroke in a corner is heard wherever the table is read.
inline std::vector<std::vector<float>> frames(const std::vector<float>& v, int harmonics) {
	const int each = kW / kFrames;
	std::vector<std::vector<float>> f(kFrames, std::vector<float>(static_cast<size_t>(harmonics) + 1, 0.f));
	std::vector<double> e(kFrames, 0.0);
	double most = 0.0;
	std::vector<float> col(kH);
	for (int k = 0; k < kFrames; k++) {
		for (int y = 0; y < kH; y++) {
			float sum = 0.f;
			for (int x = 0; x < each; x++) sum += v[static_cast<size_t>(y) * kW + static_cast<size_t>(k * each + x)];
			col[static_cast<size_t>(y)] = sum / static_cast<float>(each);
		}
		const double rows = harmonics > 1 ? static_cast<double>(kH - 1) / (harmonics - 1) : 0.0;
		for (int h = 1; h <= harmonics; h++) {
			const double y = (h - 1) * rows;
			const int y0 = static_cast<int>(y), y1 = std::min(kH - 1, y0 + 1);
			const float w = static_cast<float>(y - y0);
			float a = col[static_cast<size_t>(y0)] + (col[static_cast<size_t>(y1)] - col[static_cast<size_t>(y0)]) * w;
			for (int z = static_cast<int>(std::ceil(y - 0.5 * rows)); rows > 1.0 && z < y + 0.5 * rows; z++)  // no row lost between two harmonics
				if (z >= 0 && z < kH) a = std::max(a, col[static_cast<size_t>(z)]);
			a *= static_cast<float>(std::pow(h, -0.7));  // a white column: a little brighter than a saw
			f[static_cast<size_t>(k)][static_cast<size_t>(h)] = a, e[static_cast<size_t>(k)] += static_cast<double>(a) * a;
		}
		most = std::max(most, e[static_cast<size_t>(k)]);
	}
	if (most <= 0.0) return f;
	int first = -1, last = -1;
	for (int k = 0; k < kFrames; k++) {
		const size_t i = static_cast<size_t>(k);
		if (e[i] < 1e-6 * most) continue;
		const float g = static_cast<float>(std::pow(most / e[i], 0.25));
		for (float& a : f[i]) a *= g;
		if (first < 0) first = k;
		last = k;
	}
	for (int k = 0; k < first; k++) f[static_cast<size_t>(k)] = f[static_cast<size_t>(first)];
	for (int k = last + 1; k < kFrames; k++) f[static_cast<size_t>(k)] = f[static_cast<size_t>(last)];
	return f;
}
/// The cycles, `ph` the phase of each harmonic: the same in every frame, or two would cancel as the table goes by.
inline std::vector<float> cyclesOf(const std::vector<std::vector<float>>& f, const std::vector<double>& ph, int every = 1) {
	static const confluence::Fourier fourier(kCycle);
	std::vector<float> out, re(kCycle), im(kCycle);
	for (size_t k = 0; k < f.size(); k += static_cast<size_t>(every)) {
		std::fill(re.begin(), re.end(), 0.f), std::fill(im.begin(), im.end(), 0.f);
		for (size_t h = 1; h < f[k].size(); h++)  // sin(x + p), by the transform whose sign is minus
			re[h] = static_cast<float>(f[k][h] * std::sin(ph[h])), im[h] = static_cast<float>(f[k][h] * std::cos(ph[h]));
		fourier.run(re.data(), im.data());
		out.insert(out.end(), re.begin(), re.end());
	}
	return out;
}
/// The phases with the lowest crest: Schroeder's for the mean of the frames, or one of seven spread at random.
inline std::vector<double> phases(const std::vector<std::vector<float>>& f) {
	const size_t n = f[0].size();
	std::vector<double> power(n, 0.0), best;
	double all = 1e-30;
	for (const auto& k : f)
		for (size_t h = 1; h < n; h++) power[h] += static_cast<double>(k[h]) * k[h], all += static_cast<double>(k[h]) * k[h];
	float least = 1e30f;
	for (int t = 0; t < 8; t++) {
		std::vector<double> ph(n, 0.0);
		double before = 0.0, turn = 0.0;
		for (size_t h = 1; h < n; h++) {
			ph[h] = t ? 2.0 * kPi * spread(static_cast<uint32_t>(1000 * t) + static_cast<uint32_t>(h)) : -2.0 * kPi * (turn - std::floor(turn));
			before += power[h] / all, turn += before;
		}
		const float top = core::blend::top(cyclesOf(f, ph, 4));
		if (top < least) least = top, best = ph;
	}
	return best;
}
/// The size of the K weighting at `hz` (the shelf and the high-pass of LevelMatch.hpp, by their poles).
inline double weighed(double hz, double sr) {
	levelmatch::KWeight k;
	k.setRate(static_cast<float>(sr));
	auto size = [&](const levelmatch::Biquad& q) {
		const double w = 2.0 * kPi * hz / sr, c1 = std::cos(w), s1 = std::sin(w), c2 = std::cos(2 * w), s2 = std::sin(2 * w);
		const double nr = q.b0 + q.b1 * c1 + q.b2 * c2, ni = q.b1 * s1 + q.b2 * s2, dr = 1.0 + q.a1 * c1 + q.a2 * c2, di = q.a1 * s1 + q.a2 * s2;
		return std::sqrt((nr * nr + ni * ni) / std::max(1e-30, dr * dr + di * di));
	};
	return size(k.shelf) * size(k.pass);
}

// --- the whole of it -----------------------------------------------------------------------------------------------------
inline Result make(const Picture& p, const Settings& s) {
	Result out;
	const double sr = s.rate;
	const size_t n = std::max<size_t>(256, static_cast<size_t>(std::max(0.05f, std::min(32.f, s.seconds)) * sr));
	out.sound.rate = sr, out.seconds = static_cast<float>(static_cast<double>(n) / sr);

	// the table, whatever is heard: SCAN's picture can be sent as one too
	if (p.empty()) return out;
	const std::vector<float> flat = levels(p, s, false);
	if (*std::max_element(flat.begin(), flat.end()) <= 0.f) return out;
	out.empty = false;
	const std::vector<std::vector<float>> f = frames(flat, topHarmonic(s.top));
	const std::vector<double> ph = phases(f);
	out.table = cyclesOf(f, ph);
	const float peak = std::max(1e-9f, core::blend::top(out.table));
	for (float& x : out.table) x /= peak;
	for (const auto& k : f) {
		double e = 0.0;
		for (size_t h = 1; h < k.size(); h++)
			if (const double hz = 2.0 * kHearHz * static_cast<double>(h); hz < 0.45 * sr) { const double a = k[h] / peak * weighed(hz, sr); e += 0.5 * a * a; }
		out.loud = std::max(out.loud, static_cast<float>(std::sqrt(e)));
	}

	std::vector<Partial> ps;
	if (!s.scan) {
		for (size_t h = 1; h < f[0].size(); h++) {
			Partial q;
			q.hz = kHearHz * static_cast<double>(h), q.phase = ph[h];
			for (const auto& k : f) q.l.push_back(k[h]);
			q.r = q.l;
			ps.push_back(std::move(q));
		}
	}
	else {
		const std::vector<float> v = levels(p, s, true);
		const double high = topHz(s.top);
		std::map<int, size_t> have;  // in key: the rows that fall on the same note are one
		for (int y = 0; y < kH; y++) {
			const float* row = &v[static_cast<size_t>(y) * kW];
			if (*std::max_element(row, row + kW) <= 0.f) continue;
			double hz = kLowest * std::pow(high / kLowest, static_cast<double>(y) / (kH - 1));
			int note = 1000 + y;
			if (s.scale & 0xFFF) {
				const double m = 69.0 + 12.0 * std::log2(hz / 440.0);
				double away = 1e9;
				for (int k = static_cast<int>(m) - 12; k <= static_cast<int>(m) + 12; k++)
					if ((s.scale >> (((k % 12) + 12) % 12) & 1) && std::fabs(k - m) < away) away = std::fabs(k - m), note = k;
				hz = 440.0 * std::pow(2.0, (note - 69) / 12.0);
			}
			auto [it, fresh] = have.insert({note, ps.size()});
			if (fresh) {
				Partial q;
				q.hz = hz, q.phase = 2.0 * kPi * spread(static_cast<uint32_t>(note)), q.l.assign(kW, 0.f), q.r.assign(kW, 0.f);
				ps.push_back(std::move(q));
			}
			Partial& q = ps[it->second];
			const float tilt = static_cast<float>(std::pow(hz / 200.0, -0.3));
			const float wide = s.width * static_cast<float>(std::max(0.0, std::min(1.0, std::log2(hz / 120.0))));  // the lows stay in the middle
			for (int x = 0; x < kW; x++) {
				if (row[x] <= 0.f) continue;
				const float a = row[x] * tilt, side = (p.sideAt(x, y) * wide + 1.f) * 0.25f * static_cast<float>(kPi);
				const float l = a * 1.41421356f * std::cos(side), r = a * 1.41421356f * std::sin(side);
				float &ql = q.l[static_cast<size_t>(x)], &qr = q.r[static_cast<size_t>(x)];
				if (l * l + r * r > ql * ql + qr * qr) ql = l, qr = r;
			}
		}
	}
	out.partials = static_cast<int>(ps.size());
	lay(ps, n, sr, out.sound.l, out.sound.r);
	settle(out.sound);
	return out;
}

}  // namespace imagesound
