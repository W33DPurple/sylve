#pragma once
// (lot 2512c, effets) DISPERSE: a sound whose notes arrive one after the other, the lows
// late: a kick turns into a drop, a hat into a laser, a chord into a spring. PHASER adds
// a few such filters to the dry sound and makes notches: here there are up to sixty-four
// of them, no dry sound, and nothing changes but the time.
//
// A place among Sylve's effects, not a replica. J. O. Smith, Introduction to Digital
// Filters and the CCRMA pages on dispersion filters (ref/moteurs/disperse/SOURCES.md): a
// chain of all-passes delays each frequency by its own time, most at the place of its
// poles. (est.): the ranges. MOVE, SPREAD, FEED: the house's.
#include "Common.hpp"

namespace ins28 {

struct DisperseFx {
	static constexpr int kStages = 64;
	float sr = 48000.f, env = 0.f, part = 0.f, at = 8.f;
	int whole = 0;
	bool start = true;
	int tick = 0;
	float amountOf = -1.f, stages = 0.f;  // the last AMOUNT worked out
	Knobs<6> k;
	struct Side {
		float z1[kStages] = {}, z2[kStages] = {}, c1 = 0.f, c2 = 0.f, last = 0.f, dc = 0.f;
		int ran = 0;
	} s[2];
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		reset();
	}
	void reset() {
		s[0] = s[1] = Side();
		env = part = 0.f;
		whole = 0;
		start = true;
		tick = 0;
		k.reset();
	}
	static float hz(float v) { return expMap(v, 40.f, 9000.f); }
	/// q: FREQ, AMOUNT, PINCH, MOVE, SPREAD, FEED.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		k.run(q, sr);
		const float in = 0.2f * std::max(std::fabs(l), std::fabs(r));
		env += (in > env ? 0.01f : 9.f / sr) * (in - env);
		if (--tick <= 0) {
			tick = 16;
			// The place slides (25 ms): sixty-four filters that jump would crack.
			const float Q = expMap(k[2], 0.35f, 7.f), to = std::log2(hz(k[0])) + sons4::bip(k[3]) * 3.f * std::min(1.f, 1.4f * env);
			at += (start ? 1.f : std::min(1.f, 16.f * 40.f / sr)) * (to - at);
			for (int c = 0; c < 2; c++) {
				const float w = 6.2831853f * clampf(std::exp2(at + (c ? 0.6f : -0.6f) * k[4]), 20.f, 0.44f * sr) / sr;
				const float al = std::sin(w) / (2.f * Q), a0 = 1.f / (1.f + al);
				s[c].c1 = -2.f * std::cos(w) * a0;
				s[c].c2 = (1.f - al) * a0;
			}
		}
		// A stage is there or not: between the two it would dig a notch, so one at a time comes
		// in or goes, 2 ms each.
		if (k[1] != amountOf) {
			amountOf = k[1];
			stages = static_cast<float>(kStages) * std::pow(k[1], 1.4f);
		}
		const int want = static_cast<int>(std::lround(stages));
		if (start) {
			whole = want;
			start = false;
		}
		const float step = 500.f / sr;
		if (whole < want) {
			part += step;
			if (part >= 1.f)
				part = 0.f, whole++;
		}
		else if (part > 0.f || whole > want) {
			part -= step;
			if (part < 0.f) {
				if (whole > want)
					part += 1.f, whole--;
				else
					part = 0.f;
			}
		}
		float* io[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			if (c && mono) {
				r = l;
				break;
			}
			Side& a = s[c];
			const float fb = 0.86f * k[5];
			float x = *io[c] - fb * sons4::softLimit(a.last, 8.f);
			const float c1 = a.c1, c2 = a.c2;
			const int run = std::min(kStages, whole + (part > 0.f ? 1 : 0));
			for (int i = a.ran; i < run; i++)  // a stage that comes in starts from what passes now
				a.z1[i] = a.z2[i] = (1.f - c2) * x;
			a.ran = run;
			for (int i = 0; i < run; i++) {
				const float y = c2 * x + a.z1[i];
				a.z1[i] = c1 * (x - y) + a.z2[i];
				a.z2[i] = x - c2 * y;
				x = i < whole ? y : x + part * (y - x);
			}
			a.dc += (30.f / sr) * (x - a.dc);
			a.last = x - a.dc;
			*io[c] = sons4::knee12(x * (1.f - 0.3f * k[5]));
		}
	}
};
}  // namespace ins28
