#pragma once
// (lot 2412, moteurs) What the inserts of x2412b share: a stereo ring, an
// all-pass, a small reverb (the SPACE of two of them), a draw. The memory is
// made in setSampleRate() (the UI thread, sons4::Lazy). Free of <rack.hpp>.
#include "../sons4/Kit4.hpp"
#include "../x2412/ErbeVerb.hpp"  // holdLoop
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ins25 {
using sons4::clamp01;
using sons4::clampf;

struct Rng {
	uint32_t s = 0x51F7A2C3u;
	float bi() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
	float uni() { return 0.5f + 0.5f * bi(); }
	int below(int n) { return std::min(n - 1, static_cast<int>(uni() * static_cast<float>(n))); }
	bool chance(float p) { return uni() < p; }
};

/// A stereo ring; a power of two, positions counted from the start for ever.
struct Ring {
	std::vector<float> d;
	uint32_t mask = 0;
	int64_t w = 0;  // the next frame written
	void prepare(float seconds, float sr) {
		uint32_t n = 1024;
		while (static_cast<float>(n) < seconds * sr + 64.f)
			n <<= 1;
		if (d.size() != 2u * n) {
			d.assign(2u * n, 0.f);
			mask = n - 1u;
		}
		clear();
	}
	void clear() {  // what was written since, from the first frame on
		std::fill(d.begin(), d.begin() + static_cast<std::ptrdiff_t>(2 * std::min(w, size())), 0.f);
		w = 0;
	}
	int64_t size() const { return static_cast<int64_t>(mask) + 1; }
	void put(float l, float r) {
		const size_t i = 2u * (static_cast<uint32_t>(w) & mask);
		d[i] = l;
		d[i + 1] = r;
		w++;
	}
	/// At the absolute place `p`, a straight line between two frames.
	void read(double p, float& l, float& r) const {
		const int64_t i = static_cast<int64_t>(std::floor(p));
		const float f = static_cast<float>(p - static_cast<double>(i));
		const size_t a = 2u * (static_cast<uint32_t>(i) & mask), b = 2u * (static_cast<uint32_t>(i + 1) & mask);
		l = d[a] + f * (d[b] - d[a]);
		r = d[a + 1] + f * (d[b + 1] - d[a + 1]);
	}
	/// One side, a cubic (for what is heard bare and in tune).
	float cubic(double p, int side) const {
		const int64_t i = static_cast<int64_t>(std::floor(p));
		const float f = static_cast<float>(p - static_cast<double>(i));
		auto at = [&](int64_t k) { return d[2u * (static_cast<uint32_t>(k) & mask) + static_cast<size_t>(side)]; };
		const float x0 = at(i - 1), x1 = at(i), x2 = at(i + 1), x3 = at(i + 2);
		const float c1 = 0.5f * (x2 - x0), c2 = x0 - 2.5f * x1 + 2.f * x2 - 0.5f * x3, c3 = 0.5f * (x3 - x0) + 1.5f * (x1 - x2);
		return ((c3 * f + c2) * f + c1) * f + x1;
	}
};

/// A mono line that all-passes, or only delays; its reading point may move.
struct Line {
	std::vector<float> d;
	int cap = 0, w = 0;
	void prepare(int n) {
		if (n + 4 > cap) {
			cap = n + 4;
			d.assign(static_cast<size_t>(cap), 0.f);
		}
	}
	void clear() {
		std::fill(d.begin(), d.end(), 0.f);
		w = 0;
	}
	float read(float t) const {
		const int i = static_cast<int>(t);
		const float f = t - static_cast<float>(i);
		int a = w - i;
		if (a < 0)
			a += cap;
		const int b = a == 0 ? cap - 1 : a - 1;
		return d[static_cast<size_t>(a)] + f * (d[static_cast<size_t>(b)] - d[static_cast<size_t>(a)]);
	}
	void put(float x) {
		if (++w >= cap)
			w = 0;
		d[static_cast<size_t>(w)] = x;
	}
	float allpass(float x, float t, float g) {
		const float z = read(t - 1.f);
		const float v = x - g * z;
		put(v);
		return z + g * v;
	}
};

/// A small reverb: four all-passes, then two loops that feed each other (after
/// the plate loop Griesinger is credited with; the lengths are this file's own).
struct SmallVerb {
	Line ap[4], lap[2], loop[2];
	float sr = 48000.f, lp[2] = {}, ph = 0.f;
	static constexpr float kAp[4] = {0.0047f, 0.0036f, 0.0127f, 0.0093f};
	static constexpr float kLap[2] = {0.0226f, 0.0305f}, kLoop[2] = {0.1069f, 0.0951f};
	void setSampleRate(float rate) {
		sr = rate;
		for (int i = 0; i < 4; i++)
			ap[i].prepare(static_cast<int>(kAp[i] * sr) + 2);
		for (int i = 0; i < 2; i++) {
			lap[i].prepare(static_cast<int>((kLap[i] + 0.001f) * sr) + 2);
			loop[i].prepare(static_cast<int>(kLoop[i] * sr) + 2);
		}
		reset();
	}
	void reset() {
		for (Line& l : ap)
			l.clear();
		for (int i = 0; i < 2; i++) {
			lap[i].clear();
			loop[i].clear();
			lp[i] = 0.f;
		}
	}
	/// The reverb alone. `time` 0..0.98: the gain of the loop; `damp` 0..1 (1 = bright).
	void process(float l, float r, float time, float damp, float& ol, float& orr) {
		float x = 0.5f * (l + r);
		for (int i = 0; i < 4; i++)
			x = ap[i].allpass(x, kAp[i] * sr, 0.625f);
		ph += 0.5f / sr;
		if (ph >= 1.f)
			ph -= 1.f;
		const float tri = 4.f * std::fabs(ph - 0.5f) - 1.f;
		const float e[2] = {loop[0].read(kLoop[0] * sr), loop[1].read(kLoop[1] * sr)};
		for (int i = 0; i < 2; i++) {
			lp[i] += damp * (e[1 - i] - lp[i]);
			const float m = (kLap[i] + (i ? -0.0004f : 0.0004f) * tri) * sr;
			loop[i].put(lap[i].allpass(x + time * lp[i], m, -0.5f));
		}
		ol = e[0];
		orr = e[1];
	}
};

}  // namespace ins25
