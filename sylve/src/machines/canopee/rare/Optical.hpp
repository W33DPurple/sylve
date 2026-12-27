#pragma once
// (2026-12-25, moteurs 5) OPTI: the Mattel / Optigan Corporation Optigan (1971). Documented
// (ref/moteurs/optigan/SOURCES.md): a transparent disc turns, each key lets light through ONE of
// its printed rings, a photocell hears it. So a note has no attack and no end of its own: it is
// caught wherever the disc is; everything it does comes back at each turn; the ring next door
// leaks in; dust ticks at the same place of every turn; the disc is off its centre and its pitch
// wavers; the band is narrow. NO recording here: the rings are drawn by this file (a sum of
// partials that breathe as they turn). Est.: the turn (1 to 3 s), what the rings hold, how much leaks.
#include "Common.hpp"

namespace rare {

struct Optical {
	enum { DISC, TURN, WOW, DUST, LEAK, WEAR, SPLICE };
	static constexpr const char* kDiscs = "ORGAN|REEDS|STRINGS|GUITAR|CHOIR";
	static constexpr int kPart = 8;
	float ph = 0.f, inc = 0.005f, amp[kPart] = {}, to[kPart] = {}, side[2] = {}, sideInc[2] = {}, leak = 0.f, second = 0.f, secInc = 0.f, two = 0.f;
	float turn = 0.f, was = 0.f, tick = 0.f, tickC = 0.9f, hiss = 0.f, hole = 1.f, sr = 48000.f, thump = 0.f, tone = 1.f;
	bool fresh = true;
	float hzWas = 0.f, discWas = 0.f, slip = 0.f;  // (corr3) this ring's own way round, when VEL or ENV turns it at another speed
	core::mot::Svf band;
	Pole low, high;
	Noise n;
	float g = 0.1f;
	void reset() {
		ph = 0.f, second = 0.31f, side[0] = 0.13f, side[1] = 0.57f;
		tick = thump = 0.f;
		hole = 1.f;
		fresh = true;
		band.reset();
		low.y = high.y = 0.f;
	}
	/// 0..1, always the same for a ring and a place.
	static float mark(int key, int k) {
		uint32_t h = static_cast<uint32_t>(key * 73856093) ^ static_cast<uint32_t>(k * 19349663) ^ 0x9E3779B9u;
		h ^= h >> 15, h *= 0x85EBCA6Bu, h ^= h >> 13, h *= 0xC2B2AE35u, h ^= h >> 16;
		return static_cast<float>(h >> 8) * (1.f / 16777216.f);
	}
	static float turnHz(float q) { return std::round(64.f / (1.f + 2.f * q)) / 64.f; }
	void slow(const In& in) {
		sr = in.sr;
		const int disc = static_cast<int>(in.q[DISC] + 0.5f);
		// the disc: one for all the keys, whenever they are pressed (whole sixteenths of a turn in 64 s)
		const float hz = turnHz(in.q[TURN]);
		// (corr3) another speed goes on from where the disc is (it jumped: thumps and dust at each detent)
		if (fresh)
			slip = in.discHz > 0.f ? (in.discHz - hz) * in.t : 0.f;  // caught where the disc is
		else if (hz != hzWas || in.disc != discWas) {
			slip += (hzWas - hz) * in.t - (in.disc - discWas);
			slip -= std::floor(slip);
		}
		hzWas = hz;
		discWas = in.disc;
		turn = hz * in.t + in.disc + slip;
		turn -= std::floor(turn);
		const float wow = 0.55f * in.q[WOW] * in.q[WOW] * (sine(turn) + 0.35f * sine(3.f * turn + 0.2f)) + 0.35f * in.lfo;
		inc = clamp(in.inc * core::mot::exp2(wow / 12.f), 0.f, 0.4f);
		secInc = inc * (disc == 1 ? 1.0052f : (disc == 2 ? 1.0035f : 1.f));
		two = disc == 1 || disc == 2 ? 0.8f : 0.f;
		sideInc[0] = clamp(inc * 0.943874f, 0.f, 0.4f), sideInc[1] = clamp(inc * 1.059463f, 0.f, 0.4f);
		leak = 0.75f * in.q[LEAK] * std::sqrt(in.q[LEAK]);
		const float f0 = inc * sr;
		static constexpr float kRing[4][kPart] = {
		    {1.f, 0.75f, 0.35f, 0.5f, 0.05f, 0.22f, 0.03f, 0.2f},    // ORGAN
		    {0.7f, 0.8f, 0.9f, 0.6f, 0.55f, 0.4f, 0.3f, 0.25f},      // REEDS
		    {1.f, 0.6f, 0.45f, 0.34f, 0.28f, 0.22f, 0.18f, 0.15f},   // STRINGS
		    {1.f, 0.8f, 0.55f, 0.3f, 0.35f, 0.15f, 0.12f, 0.08f},    // GUITAR
		};
		// GUITAR: strummed as the rings were, eight times a turn
		float strum = 1.f;
		float at = 8.f * turn;
		at -= std::floor(at);
		if (disc == 3)
			strum = (0.25f + 1.05f * std::exp(-3.2f * at)) * (at < 0.03f ? at / 0.03f : 1.f);
		for (int k = 0; k < kPart; k++) {
			const float f = f0 * static_cast<float>(k + 1);
			float a;
			if (disc >= 4) {  // CHOIR: an "ah" stays where the mouth is
				auto bump = [&](float c, float w) { const float d = (f - c) / w; return 1.f / (1.f + d * d); };
				a = 0.12f / static_cast<float>(k + 1) + 0.95f * bump(680.f, 130.f) + 0.6f * bump(1130.f, 160.f) + 0.3f * bump(2600.f, 250.f) + (k ? 0.f : 0.35f);
				a *= 0.9f;
			}
			else
				a = kRing[disc < 0 ? 0 : disc][k];
			// what was printed breathes, a whole number of times a turn
			const float breath = (disc == 0 ? 0.05f : 0.28f) * sine(static_cast<float>(1 + (k * 5 + in.key) % 7) * turn + mark(in.key, k));
			const float decay = disc == 3 ? std::exp(-0.5f * at * static_cast<float>(k)) : 1.f;
			to[k] = f < 0.42f * sr ? a * (1.f + breath) * strum * decay : 0.f;
			if (fresh)
				amp[k] = to[k];
		}
		// the dust: two or three marks a ring, at their own places; the join of the ring: a hole, a thump
		if (!fresh)
			for (int i = 0; i < 3; i++) {
				const float p = mark(in.key, 20 + i);
				if ((was < p && turn >= p) || (turn < was && (p > was || p <= turn)))
					tick += in.q[DUST] * (i ? 1.4f : 2.6f) * (mark(in.key, 30 + i) > 0.5f ? 1.f : -1.f);
			}
		const float seam = turn < 0.5f ? turn : 1.f - turn;
		const float deep = in.q[SPLICE];
		hole = 1.f - deep * clamp01(1.4f - seam / ((0.015f + 0.05f * deep) * hz + 0.001f) * 0.5f);
		if (!fresh && turn < was)
			thump += 2.8f * deep;
		was = turn;
		hiss = 0.2f * in.q[DUST] * in.q[DUST];
		tickC = std::exp(-1.f / (0.002f * sr));
		const float wear = in.q[WEAR];
		low.set(6500.f * core::mot::exp2(-3.1f * wear), sr);
		high.set(60.f + 320.f * wear * wear, sr);
		g = core::mot::warp(1500.f, sr);
		tone = 0.9f * wear;
		fresh = false;
	}
	float next() {
		ph += inc, ph -= ph >= 1.f ? 1.f : 0.f;
		float y = 0.f;
		for (int k = 0; k < kPart; k++) {
			amp[k] += 0.01f * (to[k] - amp[k]);
			if (amp[k] > 1e-4f)
				y += amp[k] * sine(static_cast<float>(k + 1) * ph);
		}
		if (two > 0.f) {
			second += secInc, second -= second >= 1.f ? 1.f : 0.f;
			y += two * (amp[0] * sine(second) + amp[1] * sine(2.f * second) + amp[2] * sine(3.f * second) + amp[4] * sine(5.f * second));
			y *= 0.72f;
		}
		if (leak > 1e-4f)
			for (int i = 0; i < 2; i++) {
				side[i] += sideInc[i], side[i] -= side[i] >= 1.f ? 1.f : 0.f;
				y += leak * (amp[0] * sine(side[i]) + amp[1] * sine(2.f * side[i]) + amp[2] * sine(3.f * side[i]));
			}
		y = 0.42f * y;
		const float r = n.next();
		tick *= tickC;
		thump *= 0.9988f;
		y = (y + hiss * r) * hole + tick * (0.7f + 0.3f * r) + 0.4f * thump;
		y = low.lp(y);
		y -= high.lp(y);
		if (tone > 0.001f) {  // the small speaker
			band.step(y, g, 0.8f);
			y += tone * (1.3f * band.bp - 0.35f * y);
		}
		return y;
	}
};

}  // namespace rare
