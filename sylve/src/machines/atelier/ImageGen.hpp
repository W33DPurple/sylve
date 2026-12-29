#pragma once
// Pictures drawn at random to be heard (ImageSound.hpp): GEN, and MUTATE that moves the one there is. Thin lines on a
// black ground: a line is a note, a point a grain, a slope a glide. Two GEN in a row are never of the same kind.
// Pure C++17, no Rack.
#include "ImageSound.hpp"
#include <array>

namespace imagesound {

struct Rnd {
	uint32_t s;
	explicit Rnd(uint32_t seed) : s(seed * 2654435761u ^ 0x9E3779B9u) { next(), next(); }
	uint32_t next() { s ^= s << 13, s ^= s >> 17, s ^= s << 5; return s ? s : (s = 1u); }
	float uni() { return static_cast<float>(next() >> 8) / 16777216.f; }
	float in(float a, float b) { return a + (b - a) * uni(); }
	int below(int n) { return n <= 1 ? 0 : static_cast<int>(next() >> 8) % n; }
	bool chance(float p) { return uni() < p; }
};

enum Kind { K_LINES, K_ARCHES, K_RAIN, K_SPIRAL, K_BANDS, K_TERRAIN, K_VOWELS, K_FAN, K_STAIRS, K_WAVES, K_CLOUDS, K_COUNT };
constexpr const char* kKindNames[K_COUNT] = {"LINES", "ARCHES", "RAIN", "SPIRAL", "BANDS", "TERRAIN", "VOWELS", "FAN", "STAIRS", "WAVES", "CLOUDS"};

/// A picture being drawn, x and y in columns and rows; a brighter stroke wins.
struct Canvas {
	std::vector<float> light = std::vector<float>(kPixels, 0.f), side = std::vector<float>(kPixels, 0.f);
	bool scan = true;
	float top = 0.75f;
	void dot(float x, float y, float level, float place, float thick = 0.8f) {
		const int reach = static_cast<int>(std::ceil(2.2f * thick));
		const int cx = static_cast<int>(std::lround(x));
		if (cx < 0 || cx >= kW || level <= 0.01f) return;
		for (int k = static_cast<int>(std::floor(y)) - reach; k <= static_cast<int>(std::ceil(y)) + reach; k++) {
			if (k < 0 || k >= kH) continue;
			const float d = (static_cast<float>(k) - y) / thick, a = level * std::exp(-d * d);
			const size_t i = static_cast<size_t>(k) * kW + static_cast<size_t>(cx);
			if (a > light[i]) light[i] = a, side[i] = place;
		}
	}
	/// Column by column, or row by row where it stands up: no hole in it.
	void line(float x0, float y0, float x1, float y1, float a0, float a1, float place, float thick = 0.8f) {
		const int n = 1 + static_cast<int>(std::ceil(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))));
		for (int i = 0; i <= n; i++) {
			const float u = static_cast<float>(i) / static_cast<float>(n);
			dot(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, a0 + (a1 - a0) * u, place, thick);
		}
	}
	/// The row of partial `ratio` over row `base`: in SCAN the rows are octaves, in TABLE harmonics of the note played.
	float row(float base, float ratio) const {
		if (scan) return base + static_cast<float>((kH - 1) * std::log2(std::max(0.01f, ratio)) / std::log2(topHz(top) / kLowest));
		return ((base + 1.f) * ratio) - 1.f;
	}
	float octave() const { return static_cast<float>((kH - 1) / std::log2(topHz(top) / kLowest)); }
	float lit() const {
		size_t n = 0;
		for (float v : light) n += v > 0.15f;
		return static_cast<float>(n) / kPixels;
	}
	void take(const Picture& p) {
		for (int y = 0; y < kH; y++)
			for (int x = 0; x < kW; x++) light[static_cast<size_t>(y) * kW + static_cast<size_t>(x)] = p.lightAt(x, y), side[static_cast<size_t>(y) * kW + static_cast<size_t>(x)] = p.sideAt(x, y);
	}
	/// Its brightest point at 1; too full, the dark of it goes, so that it stays a sound and not a noise.
	void give(Picture& p) {
		const float high = *std::max_element(light.begin(), light.end());
		if (high > 0.01f) for (float& v : light) v /= high;
		for (int k = 0; k < 12 && lit() > 0.24f; k++)
			for (float& v : light) v = std::max(0.f, (v - 0.08f) / 0.92f);
		for (int y = 0; y < kH; y++)
			for (int x = 0; x < kW; x++) {
				const size_t i = static_cast<size_t>(y) * kW + static_cast<size_t>(x);
				p.put(x, y, light[i] < 0.02f ? 0.f : light[i], light[i] < 0.02f ? 0.f : side[i]);
			}
	}
};

/// One kind of drawing over what is there, as bright as `level`.
inline void draw(Canvas& c, int kind, Rnd& d, float level) {
	const float oct = c.octave(), two = 2.f * static_cast<float>(kPi);
	auto place = [&d]() { return d.chance(0.35f) ? 0.f : d.in(-1.f, 1.f); };
	// the rows a GEN may use: a chord, spread over the octaves (in TABLE a few harmonics)
	std::vector<float> rows;
	{
		static const float kChords[6][5] = {{1.f, 1.5f, 2.f, 3.f, 4.f}, {1.f, 1.2f, 1.5f, 2.f, 2.4f}, {1.f, 1.333f, 1.5f, 2.f, 2.667f}, {1.f, 1.25f, 1.5f, 1.875f, 2.5f}, {1.f, 1.189f, 1.414f, 1.682f, 2.f}, {1.f, 1.125f, 1.5f, 1.688f, 2.25f}};
		const float* k = kChords[d.below(6)];
		const float base = c.scan ? d.in(0.3f, 1.4f) * oct : 0.f;
		for (int o = 0; o < 5; o++)
			for (int i = 0; i < 5; i++) {
				const float y = c.scan ? c.row(base, k[i] * std::ldexp(1.f, o)) : std::round(k[i] * std::ldexp(1.f, o) * 2.f) - 1.f;
				if (y >= 0.f && y < kH - 2) rows.push_back(y);
			}
		if (rows.empty()) rows.push_back(4.f);
	}
	auto any = [&](float low, float high) {  // a row of the chord, between two heights 0..1
		for (int k = 0; k < 12; k++) {
			const float y = rows[static_cast<size_t>(d.below(static_cast<int>(rows.size())))];
			if (y >= low * kH && y <= high * kH) return y;
		}
		return rows[static_cast<size_t>(d.below(static_cast<int>(rows.size())))];
	};
	/// A pulse: 1 on the steps it plays, dying away until the next.
	std::array<bool, 16> beat{};
	const int steps = d.chance(0.6f) ? 16 : 8, hits = 3 + d.below(5), turn = d.below(steps);
	for (int i = 0; i < steps; i++) beat[static_cast<size_t>(i)] = ((i + turn) * hits) % steps < hits;
	auto pulse = [&](int x, int shift, float fall) {
		const int wide = kW / steps, at = (x / wide + shift) % steps;
		return beat[static_cast<size_t>(at)] ? std::exp(-fall * static_cast<float>(x % wide) / static_cast<float>(wide)) : 0.f;
	};
	switch (kind) {
		case K_LINES: {  // the partials of one or two notes, each with its own life
			for (int note = 0, n = 1 + d.below(2); note < n; note++) {
				const float base = c.scan ? any(0.f, 0.35f) : 0.f, odd = d.chance(0.35f) ? 2.f : 1.f, off = d.chance(0.3f) ? d.in(0.96f, 1.06f) : 1.f;
				const int many = 5 + d.below(12);
				const float sway = d.chance(0.4f) ? d.in(0.3f, 1.6f) : 0.f, speed = static_cast<float>(1 + d.below(7));
				for (int h = 0; h < many; h++) {
					const float y = c.row(base, std::pow(1.f + odd * static_cast<float>(h), h ? off : 1.f)), a = level * std::pow(0.86f, static_cast<float>(h));
					const float from = h ? d.in(0.f, 0.45f) * kW : 0.f, to = h ? from + d.in(0.25f, 1.f) * (kW - from) : kW - 1.f, s = place(), rise = d.in(0.02f, 0.6f), ph = d.in(0.f, two);
					for (int x = static_cast<int>(from); x < static_cast<int>(to); x++) {
						const float u = (static_cast<float>(x) - from) / std::max(1.f, to - from), e = u < rise ? u / rise : 1.f - (u - rise) / (1.f - rise);
						c.dot(static_cast<float>(x), y + sway * std::sin(ph + two * speed * static_cast<float>(x) / kW), a * std::sqrt(std::max(0.f, e)), s);
					}
				}
			}
			break;
		}
		case K_ARCHES: {
			for (int k = 0, n = 3 + d.below(6); k < n; k++) {
				const float wide = d.in(0.2f, 1.f) * kW, from = d.in(-0.1f, 1.f) * (kW - 0.6f * wide), foot = any(0.f, 0.5f), tall = d.in(0.4f, 3.f) * oct * (d.chance(0.25f) ? -0.5f : 1.f), s = place(), a = level * d.in(0.5f, 1.f);
				for (int echo = 0, m = 1 + d.below(3); echo < m; echo++)
					for (float x = 0.f; x < wide; x += 0.5f) {
						const float u = x / wide;
						c.dot(from + x, foot + (tall + static_cast<float>(echo) * 0.5f * oct) * std::sin(static_cast<float>(kPi) * u), a * std::pow(0.6f, static_cast<float>(echo)) * std::pow(std::sin(static_cast<float>(kPi) * u), 0.4f), s);
					}
			}
			break;
		}
		case K_RAIN: {
			const int n = 40 + d.below(110);
			const float slope = d.chance(0.5f) ? d.in(-0.3f, 0.3f) : 0.f, lens = d.in(0.5f, 1.6f), dense = d.in(0.6f, 2.f);
			for (int k = 0; k < n; k++) {
				const float x = std::pow(d.uni(), dense) * kW, y = any(0.05f, 1.f), a = level * d.in(0.25f, 1.f), s = place(), len = lens * d.in(3.f, 26.f);
				for (float t = 0.f; t < len; t += 1.f) c.dot(x + t, y + slope * t, a * std::exp(-3.f * t / len), s, 0.65f);
			}
			break;
		}
		case K_SPIRAL: {
			for (int k = 0, n = 1 + d.below(2); k < n; k++) {
				const float cx = d.in(0.3f, 0.7f) * kW, cy = d.in(0.35f, 0.65f) * kH, turns = d.in(2.f, 5.f), big = d.in(0.35f, 0.62f), sq = d.in(0.32f, 0.56f) * kW / (big * kH), ph = d.in(0.f, two), way = d.chance(0.5f) ? 1.f : -1.f;
				const int m = 2600;
				for (int i = 0; i < m; i++) {
					const float u = static_cast<float>(i) / m, r = big * kH * std::pow(u, 0.8f), a = ph + way * two * turns * u, sx = std::cos(a);
					c.dot(cx + sq * r * sx, cy + r * std::sin(a), level * (0.35f + 0.65f * u), sx, 0.7f);
				}
			}
			break;
		}
		case K_BANDS: {
			for (int k = 0, n = 3 + d.below(5); k < n; k++) {
				const float y = any(k ? 0.12f : 0.f, k ? 1.f : 0.3f), s = k ? place() : 0.f, a = level * d.in(0.5f, 1.f), fall = d.in(0.5f, 6.f), bend = d.chance(0.35f) ? d.in(-0.8f, 0.8f) * oct : 0.f;
				const int shift = d.below(steps), wide = kW / steps, tones = 1 + d.below(3);
				for (int x = 0; x < kW; x++) {
					const float e = pulse(x, shift, fall), u = static_cast<float>(x % wide) / static_cast<float>(wide);
					for (int t = 0; t < tones && e > 0.f; t++) c.dot(static_cast<float>(x), c.row(y, static_cast<float>(1 + t)) + bend * std::exp(-5.f * u), a * e * std::pow(0.6f, static_cast<float>(t)), s);
				}
			}
			break;
		}
		case K_TERRAIN: {
			for (int k = 0, n = 3 + d.below(5); k < n; k++) {
				std::vector<float> h(kW + 1, 0.f);
				const float rough = d.in(0.42f, 0.62f), s = place(), base = any(0.f, 0.85f), a = level * d.in(0.45f, 1.f);
				float amp = d.in(0.5f, 1.8f) * oct;
				h[0] = d.in(-amp, amp), h[kW] = d.in(-amp, amp);
				for (int step = kW; step > 1; step /= 2, amp *= rough)
					for (int i = step / 2; i < kW; i += step) h[static_cast<size_t>(i)] = 0.5f * (h[static_cast<size_t>(i - step / 2)] + h[static_cast<size_t>(i + step / 2)]) + d.in(-amp, amp);
				for (int x = 0; x + 1 < kW; x++) {
					const float y0 = base + h[static_cast<size_t>(x)], y1 = base + h[static_cast<size_t>(x + 1)];
					c.line(static_cast<float>(x), y0, static_cast<float>(x + 1), y1, a, a, s);
				}
			}
			break;
		}
		case K_VOWELS: {  // the harmonics of a voice, lit by three bumps that go from a vowel to the next
			static const float kF[6][3] = {{730.f, 1090.f, 2440.f}, {270.f, 2290.f, 3010.f}, {300.f, 870.f, 2240.f}, {530.f, 1840.f, 2480.f}, {570.f, 840.f, 2410.f}, {440.f, 1020.f, 2240.f}};
			const int n = 2 + d.below(4);
			std::array<int, 6> said{};
			for (int i = 0; i < 6; i++) said[static_cast<size_t>(i)] = i ? (said[static_cast<size_t>(i - 1)] + 1 + d.below(5)) % 6 : d.below(6);
			const float f0 = d.in(80.f, 150.f), sway = d.chance(0.7f) ? d.in(0.01f, 0.03f) : 0.f, fall = d.in(-0.35f, 0.35f), s = place();
			for (int x = 0; x < kW; x++) {
				const float u = static_cast<float>(x) / kW, at = u * static_cast<float>(n), w = at - std::floor(at), m = w * w * (3.f - 2.f * w);
				const int v = static_cast<int>(at);
				const float hz = f0 * (1.f + fall * u) * (1.f + sway * std::sin(two * 6.f * u * 2.f));
				for (int h = 1; h < 40; h++) {
					const float f = static_cast<float>(h) * hz;
					float a = h == 1 ? 0.5f : 0.f;
					for (int k = 0; k < 3; k++) {
						const float to = kF[said[static_cast<size_t>(v)]][k] * (1.f - m) + kF[said[static_cast<size_t>(v + 1)]][k] * m, z = (f - to) / (70.f + 0.09f * to);
						a += (k ? 0.75f - 0.15f * static_cast<float>(k) : 1.f) * std::exp(-z * z);
					}
					const float y = c.scan ? static_cast<float>((kH - 1) * std::log2(f / kLowest) / std::log2(topHz(c.top) / kLowest)) : static_cast<float>(h - 1);
					c.dot(static_cast<float>(x), y, level * std::min(1.f, a) * (0.55f + 0.45f * std::sin(static_cast<float>(kPi) * w)), s * std::sin(static_cast<float>(h)), 0.6f);
				}
			}
			break;
		}
		case K_FAN: {  // glides from one point, or towards it
			for (int k = 0, n = 1 + d.below(3); k < n; k++) {
				const bool in = d.chance(0.5f);
				const float x0 = in ? d.in(0.5f, 1.f) * kW : d.in(0.f, 0.4f) * kW, y0 = any(0.f, 0.6f), goal = in ? 0.f : kW - 1.f;
				for (int r = 0, m = 3 + d.below(7); r < m; r++) {
					const float y1 = any(0.f, 1.f), s = d.in(-1.f, 1.f), bend = d.in(0.5f, 2.4f), a = level * d.in(0.4f, 1.f);
					float px = x0, py = y0;
					for (int i = 1; i <= 64; i++) {
						const float u = static_cast<float>(i) / 64.f, x = x0 + (goal - x0) * u, y = y0 + (y1 - y0) * std::pow(u, bend);
						c.line(px, py, x, y, a * (1.f - 0.7f * u), a * (1.f - 0.7f * u), s, 0.7f);
						px = x, py = y;
					}
				}
			}
			break;
		}
		case K_STAIRS: {  // an arpeggio, its echoes on the other side
			const int n = d.chance(0.5f) ? 16 : 8, wide = kW / n, voices = 1 + d.below(3);
			for (int v = 0; v < voices; v++) {
				size_t at = static_cast<size_t>(d.below(static_cast<int>(rows.size())));
				const float fall = d.in(1.f, 5.f), a = level * (v ? 0.65f : 1.f), s = d.in(-0.8f, 0.8f), rest = d.in(0.f, 0.35f);
				for (int i = 0; i < n; i++) {
					at = (at + static_cast<size_t>(1 + d.below(3)) * (d.chance(0.7f) ? 1u : rows.size() - 1u)) % rows.size();
					if (d.chance(rest)) continue;
					for (int e = 0; e < 3; e++)
						for (int t = 0; t < 2 * wide; t++)
							for (int h = 1; h <= 3; h++) c.dot(static_cast<float>((i + 3 * e) * wide + t), c.row(rows[at], static_cast<float>(h)), a * std::pow(0.45f, static_cast<float>(e)) * std::pow(0.5f, static_cast<float>(h - 1)) * std::exp(-fall * static_cast<float>(t) / static_cast<float>(wide)), e & 1 ? -s : s);
				}
			}
			break;
		}
		case K_WAVES: {  // lines that breathe together
			const int n = 5 + d.below(9);
			const float f = static_cast<float>(1 + d.below(5)), skew = d.in(0.05f, 0.6f), tall = d.in(0.1f, 0.8f) * oct, beat2 = static_cast<float>(1 + d.below(8));
			for (int k = 0; k < n; k++) {
				const float y = any(0.f, 1.f), a = level * d.in(0.5f, 1.f), s = n > 1 ? 2.f * static_cast<float>(k) / static_cast<float>(n - 1) - 1.f : 0.f;
				for (int x = 0; x < kW; x++) {
					const float u = static_cast<float>(x) / kW, q = 0.5f + 0.5f * std::sin(two * (beat2 * u + skew * 2.f * static_cast<float>(k)));
					c.dot(static_cast<float>(x), y + tall * std::sin(two * (f * u + skew * static_cast<float>(k))), a * q * q, s);
				}
			}
			break;
		}
		default: {  // K_CLOUDS: heaps of short strokes that open and close
			for (int k = 0, n = 3 + d.below(4); k < n; k++) {
				const float cx = (static_cast<float>(k) + d.uni()) / static_cast<float>(n) * kW, cy = any(0.1f, 0.95f), wx = d.in(0.05f, 0.25f) * kW, wy = d.in(0.2f, 1.f) * oct, s = place();
				for (int i = 0, m = 25 + d.below(50); i < m; i++) {
					const float gx = d.uni() + d.uni() + d.uni() - 1.5f, gy = d.uni() + d.uni() + d.uni() - 1.5f, len = d.in(2.f, 14.f), a = level * d.in(0.3f, 1.f) * std::exp(-2.f * (gx * gx + gy * gy));
					const float x = cx + gx * wx, y = cy + gy * wy, up = d.in(-0.12f, 0.12f);
					c.line(x, y, x + len, y + up * len, a, 0.3f * a, std::max(-1.f, std::min(1.f, s + 0.6f * gy)), 0.6f);
				}
			}
			break;
		}
	}
}

/// A foot under it: in TABLE the first harmonics, without which a note has no body; in SCAN a low line, now and then.
inline void ground(Canvas& c, Rnd& d) {
	if (!c.scan) {
		for (int x = 0; x < kW; x++) {
			float over = 0.f;
			for (int y = 0; y < kH; y++) over = std::max(over, c.light[static_cast<size_t>(y) * kW + static_cast<size_t>(x)]);
			const float a = std::max(0.25f, over);
			c.dot(static_cast<float>(x), 0.f, 0.55f * a, 0.f, 0.5f), c.dot(static_cast<float>(x), 1.f, 0.4f * a, 0.f, 0.5f);  // more, and every table is dull
		}
		return;
	}
	if (!d.chance(0.45f)) return;
	const float y = c.octave() * d.in(0.05f, 0.9f), fall = d.in(0.f, 1.5f), a = d.in(0.5f, 0.9f);
	const int cut = d.chance(0.5f) ? 1 : 2 + 2 * d.below(4), wide = kW / cut;
	for (int x = 0; x < kW; x++) c.dot(static_cast<float>(x), y, a * std::exp(-fall * static_cast<float>(x % wide) / static_cast<float>(wide)), 0.f);
}
inline void echo(Canvas& c, int by, float level, float up) {
	const Canvas was = c;
	for (int y = 0; y < kH; y++)
		for (int x = by; x < kW; x++) {
			const int from = y - static_cast<int>(std::lround(up));
			if (from < 0 || from >= kH) continue;
			const size_t i = static_cast<size_t>(y) * kW + static_cast<size_t>(x), j = static_cast<size_t>(from) * kW + static_cast<size_t>(x - by);
			if (was.light[j] * level > c.light[i]) c.light[i] = was.light[j] * level, c.side[i] = -was.side[j];
		}
}

/// A new picture. `last`: the kinds drawn before, the newest first; none of them comes back.
inline void gen(Picture& p, uint32_t seed, bool scan, float top, std::array<int, 4>& last) {
	Rnd d(seed);
	auto old = [&last](int k) { return std::find(last.begin(), last.end(), k) != last.end(); };
	int kind = d.below(K_COUNT);
	while (old(kind)) kind = (kind + 1) % K_COUNT;
	std::copy_backward(last.begin(), last.end() - 1, last.end());
	last[0] = kind;
	Canvas c;
	c.scan = scan, c.top = top;
	draw(c, kind, d, 1.f);
	if (d.chance(0.4f)) draw(c, (kind + 1 + d.below(K_COUNT - 1)) % K_COUNT, d, d.in(0.35f, 0.6f));
	if (d.chance(0.25f)) echo(c, kW / (d.chance(0.5f) ? 8 : 4), d.in(0.4f, 0.7f), d.chance(0.5f) ? 0.f : (scan ? c.octave() : 0.f));
	if (d.chance(0.2f))  // back the way it came
		for (int y = 0; y < kH; y++)
			for (int x = kW / 2; x < kW; x++) {
				const size_t i = static_cast<size_t>(y) * kW;
				c.light[i + static_cast<size_t>(x)] = c.light[i + static_cast<size_t>(kW - 1 - x)], c.side[i + static_cast<size_t>(x)] = -c.side[i + static_cast<size_t>(kW - 1 - x)];
			}
	if (scan) {  // it begins at once: what was silent before it goes to its end
		auto lit = [&c](int x) {
			for (int y = 0; y < kH; y++) if (c.light[static_cast<size_t>(y) * kW + static_cast<size_t>(x)] > 0.15f) return true;
			return false;
		};
		int first = 0;
		while (first < kW && !lit(first)) first++;
		for (int y = 0; first < kW && y < kH; y++)
			for (std::vector<float>* v : {&c.light, &c.side}) {
				const auto row = v->begin() + static_cast<std::ptrdiff_t>(y * kW);
				std::rotate(row, row + first, row + kW);
			}
	}
	ground(c, d);
	c.give(p);
}

/// The same picture, moved: two gestures out of nine.
inline void mutate(Picture& p, uint32_t seed, bool scan, float top) {
	Rnd d(seed);
	Canvas c;
	c.scan = scan, c.top = top, c.take(p);
	const float before = c.lit();
	const float two = 2.f * static_cast<float>(kPi);
	/// Each point read from elsewhere in the picture as it was.
	auto move = [&c](auto&& from) {
		const Canvas was = c;
		for (int y = 0; y < kH; y++)
			for (int x = 0; x < kW; x++) {
				float u = static_cast<float>(x), v = static_cast<float>(y);
				from(u, v);
				const int a = ((static_cast<int>(std::lround(u)) % kW) + kW) % kW, b = static_cast<int>(std::floor(v));
				const float w = v - static_cast<float>(b);
				auto at = [&](int k) { return k < 0 || k >= kH ? 0.f : was.light[static_cast<size_t>(k) * kW + static_cast<size_t>(a)]; };
				const size_t i = static_cast<size_t>(y) * kW + static_cast<size_t>(x);
				c.light[i] = at(b) + (at(b + 1) - at(b)) * w;
				const int closest = std::max(0, std::min(kH - 1, w < 0.5f ? b : b + 1));
				c.side[i] = was.side[static_cast<size_t>(closest) * kW + static_cast<size_t>(a)];
			}
	};
	const float oct = scan ? c.octave() : 4.f;
	int first = -1;
	for (int turn = 0; turn < 2; turn++) {
		int op = d.below(9);
		if (op == first) op = (op + 1) % 9;
		first = op;
		switch (op) {
			case 0: { const float by = static_cast<float>(kW / 8 * (1 + d.below(7))); move([by](float& u, float&) { u -= by; }); break; }
			case 1: { const float k = d.in(0.72f, 1.35f); move([k](float&, float& v) { v *= k; }); break; }
			case 2: {
				const float tall = d.in(0.15f, 0.6f) * oct, f = static_cast<float>(1 + d.below(6)), ph = d.in(0.f, two);
				move([=](float& u, float& v) { v -= tall * std::sin(ph + two * f * u / kW); });
				break;
			}
			case 3: move([](float& u, float&) { u = static_cast<float>(kW - 1) - u; }); break;
			case 4: echo(c, kW / 16 * (1 + d.below(6)), d.in(0.45f, 0.8f), d.chance(0.5f) ? 0.f : oct * (d.chance(0.5f) ? 1.f : 0.585f)); break;
			case 5: {  // cut by a pulse
				const int n = 4 << d.below(3), wide = kW / n;
				const float fall = d.in(1.f, 4.f), deep = d.in(0.5f, 1.f);
				for (size_t i = 0; i < c.light.size(); i++) c.light[i] *= 1.f - deep + deep * std::exp(-fall * static_cast<float>(static_cast<int>(i % kW) % wide) / static_cast<float>(wide));
				break;
			}
			case 6: draw(c, d.below(K_COUNT), d, d.in(0.35f, 0.7f)); break;
			case 7: {  // some heights go, others come out
				const float f = d.in(1.f, 5.f), ph = d.in(0.f, two), way = d.in(-1.5f, 1.5f);
				for (int y = 0; y < kH; y++)
					for (int x = 0; x < kW; x++) {
						const float q = 0.5f + 0.5f * std::sin(ph + two * (f * static_cast<float>(y) / kH + way * static_cast<float>(x) / kW));
						c.light[static_cast<size_t>(y) * kW + static_cast<size_t>(x)] *= 0.15f + 0.85f * q;
					}
				break;
			}
			default: {  // eight slices, in another order
				std::array<int, 8> o{};
				for (int i = 0; i < 8; i++) o[static_cast<size_t>(i)] = i;
				for (int i = 7; i > 0; i--) std::swap(o[static_cast<size_t>(i)], o[static_cast<size_t>(d.below(i + 1))]);
				move([&o](float& u, float&) { const int x = static_cast<int>(u); u = static_cast<float>(o[static_cast<size_t>(x / (kW / 8))] * (kW / 8) + x % (kW / 8)); });
				break;
			}
		}
	}
	if (!scan) ground(c, d);
	c.give(p);
	if (c.lit() < std::min(0.015f, 0.5f * before)) draw(c, d.below(K_COUNT), d, 0.9f), c.give(p);  // next to nothing was left
}

}  // namespace imagesound
