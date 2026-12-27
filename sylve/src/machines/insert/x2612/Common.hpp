#pragma once
// (lot 6, effets) What the inserts of the lot share, on top of x2512c's Common.hpp:
// a pitch shifter whose ratio may move at every sample (two heads that turn, each jump
// where the wave looks the same), a gate that hears whether a machine plays.
// Free of <rack.hpp>; nothing allocates in process().
#include "../x2512c/Common.hpp"

namespace ins29 {
using ins25::Ring;
using ins25::Rng;
using ins28::Knobs;
using ins28::OnePole;
using ins28::poleOf;
using ins28::Svf;
using sons4::clamp01;
using sons4::clampf;
using sons4::expMap;
using sons4::pos;

inline float dbOf(float x) { return 20.f * std::log10(std::max(x, 1e-7f)); }
inline float gainOf(float db) { return std::exp(0.11512925f * db); }
inline float smooth01(float x) {
	x = clamp01(x);
	return x * x * (3.f - 2.f * x);
}

/// Two heads in a Ring, both sides together: what was there `behind` frames ago, at
/// another pitch. At a ratio of exactly 1 one head alone, late by `behind` and no more.
struct Shift {
	float ph = 0.f, win = 1.f, off[2] = {}, still = 1.f;
	void reset() {
		ph = 0.f;
		win = 1.f;
		off[0] = off[1] = 0.f;
		still = 1.f;
	}
	static float mono(const Ring& m, int64_t p) {
		const size_t i = 2u * (static_cast<uint32_t>(p) & m.mask);
		return m.d[i] + m.d[i + 1];
	}
	/// How far the head at `at` moves to read what the one at `with` reads.
	static float match(const Ring& m, double at, double with, float reachS, float sr) {
		constexpr int kPoints = 40;
		const int gap = std::max(1, static_cast<int>(0.018f * sr) / kPoints);
		float want[kPoints], loud = 0.f;
		for (int i = 0; i < kPoints; i++) {
			want[i] = mono(m, m.w - 3 - static_cast<int64_t>(with) - i * gap);
			loud += want[i] * want[i];
		}
		if (loud < 1e-4f)
			return 0.f;
		auto score = [&](int o) {
			float x = 0.f, e = 1e-3f;
			for (int i = 0; i < kPoints; i++) {
				const float y = mono(m, m.w - 3 - static_cast<int64_t>(at) - o - i * gap);
				x += y * want[i];
				e += y * y;
			}
			return x * std::fabs(x) / e;
		};
		const int reach = static_cast<int>(reachS * sr), from = std::max(-reach, -static_cast<int>(at)), by = std::max(2, static_cast<int>(sr / 9000.f));
		int best = 0;
		float top = score(0);
		for (int o = from; o <= reach; o += by)
			if (const float s = score(o); s > top)
				top = s, best = o;
		const int mid = best;
		for (int o = std::max(from, mid - by + 1); o < mid + by; o++)
			if (const float s = score(o); s > top)
				top = s, best = o;
		return static_cast<float>(best);
	}
	void read(const Ring& m, double behind, float ratio, float sr, float& l, float& r, float seconds = 0.05f) {
		if (win < 2.f)
			win = seconds * sr;
		const bool low = ph < 0.5f;
		ph += (1.f - ratio) / win;
		int in = 0;
		if (ph >= 1.f || ph < 0.f) {
			ph -= std::floor(ph);
			const float had = win;
			win = seconds * sr;
			off[1] += (ph >= 0.5f ? ph - 0.5f : ph + 0.5f) * (had - win);  // another window: the head that is heard stays where it reads
			in = 1;
		}
		else if ((ph < 0.5f) != low)
			in = 2;
		const float a = ph, b = a >= 0.5f ? a - 0.5f : a + 0.5f, reach = std::min(0.011f, 0.35f * seconds);
		if (still < 0.999f) {
			if (in == 1)
				off[0] = match(m, behind + a * win, behind + b * win + off[1], reach, sr);
			else if (in == 2)
				off[1] = match(m, behind + b * win, behind + a * win + off[0], reach, sr);
		}
		still += ((ratio == 1.f ? 1.f : 0.f) - still) * std::min(1.f, 1.f / (0.008f * sr));
		if (ratio == 1.f && still > 0.9999f)
			still = 1.f;
		const double w = static_cast<double>(m.w) - 3.0;
		l = r = 0.f;
		if (still < 0.9999f) {
			const float s = std::sin(sons4::kPi * a), wa = s * s;
			const double pa = w - std::max(0.0, behind + a * win + off[0]), pb = w - std::max(0.0, behind + b * win + off[1]);
			l = wa * m.cubic(pa, 0) + (1.f - wa) * m.cubic(pb, 0);
			r = wa * m.cubic(pa, 1) + (1.f - wa) * m.cubic(pb, 1);
		}
		if (still > 0.0001f) {
			l += still * (m.cubic(w - behind, 0) - l);
			r += still * (m.cubic(w - behind, 1) - r);
		}
	}
};

/// Does the machine play? What comes in against its own loudest of late: 34 dB under it,
/// or under 3 mV, nothing is played.
struct Presence {
	float env = 0.f, top = 0.f;
	void reset() { env = top = 0.f; }
	bool run(float l, float r, float sr) {
		const float a = std::max(std::fabs(l), std::fabs(r));
		env = a > env ? a : env * (1.f - std::min(1.f, 1.f / (0.035f * sr)));
		top = std::max(env, top * (1.f - std::min(1.f, 1.f / (12.f * sr))));
		return env > std::max(0.02f * top, 0.003f);
	}
};
}  // namespace ins29
