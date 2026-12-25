#pragma once
// (2026-12-25, moteurs 5) GENDY: Xenakis's dynamic stochastic synthesis (GENDYN, 1991). The
// wave is a line through a few points; at each turn every point steps at random, up or down
// and sooner or later, and bounces between two walls. Nothing is an oscillator: the timbre is
// the walk.
//   POINTS  how many, 2 to 16
//   AMP     the walls of their heights: 0 the line stays a sine drawn with POINTS
//   TIME    the walls of the time between them
//   LAW     the distribution of the steps: LINEAR, CAUCHY, LOGIST, ARCSINE, EXPON
//   LOCK    the period kept to the note; 0 the times add up to what they want: the pitch walks
//   SPEED   steps a second, to one each turn
//   SMOOTH  between the points: stairs, lines, curves
// Sources: ref/moteurs/gendy/SOURCES.md. (est.): one walk (Xenakis: a walk of the steps too),
// LOCK, SMOOTH, the size of a step against the walls (a third).
#include "../../../core/Halfband.hpp"
#include "Common.hpp"

namespace puces {

struct Gendy {
	enum { POINTS, AMP, TIME, LAW, LOCK, SPEED, SMOOTH };
	static constexpr const char* kLaws = "LINEAR|CAUCHY|LOGIST|ARCSINE|EXPON";
	static constexpr int kMax = 16;
	halfband::Down2<> down;
	Dc dc;
	Noise rnd;
	float amp[kMax] = {}, tim[kMax] = {}, was = 0.f, to = 0.f, x = 0.f, len = 1.f, sum = 12.f, inc2 = 0.f;
	float wallA = 0.5f, wallT = 0.3f, lock = 1.f, smooth = 0.5f, steep = 1.f, curve = 0.f, walks = 0.f, walkInc = 0.f, gain = 1.f;
	int n = 12, seg = 0, law = 0;
	bool walking = false, fresh = true;

	void reset() {
		down.reset();
		dc.reset();
		for (int i = 0; i < kMax; i++)
			amp[i] = tim[i] = 0.f;
		seg = 0;
		x = walks = 0.f;
		was = to = 0.f;
		fresh = true;
	}
	float point(int i) const {
		const float s = 0.8f * sine(static_cast<float>(i) / static_cast<float>(n) + 0.02f);
		return s * (1.f - 0.75f * wallA) + amp[i];
	}
	float length(int i) const { return exp2(2.4f * tim[i]); }
	float draw() {
		const float u = 0.5f + 0.4995f * rnd.next();  // 0..1, open
		float v;
		switch (law) {
			case 0: v = 2.f * u - 1.f; break;
			case 1: v = 0.12f * std::tan(3.14159265f * (u - 0.5f)); break;
			case 2: v = 0.22f * std::log(u / (1.f - u)); break;
			case 3: v = std::sin(3.14159265f * (u - 0.5f)) < 0.f ? -std::sqrt(1.f - u) : std::sqrt(u); break;
			default: v = -0.45f * std::log(u) * (rnd.next() < 0.f ? -1.f : 1.f); break;
		}
		return clamp(v, -2.f, 2.f);
	}
	static float bounce(float v, float wall) {
		if (wall < 1e-5f)
			return 0.f;
		for (int k = 0; k < 6 && (v > wall || v < -wall); k++)
			v = v > wall ? 2.f * wall - v : -2.f * wall - v;
		return clamp(v, -wall, wall);
	}
	void slow(const In& a) {
		const int want = 2 + pos(a.q[POINTS] * 14.f, 14);
		law = pos(a.q[LAW], 4);
		wallA = clamp01(a.q[AMP] + 0.6f * a.tone);
		wallT = clamp01(a.q[TIME]);
		lock = clamp01(a.q[LOCK]);
		const float s = clamp01(a.q[SMOOTH]);
		steep = s < 0.5f ? exp2(6.f - 12.f * s) : 1.f;
		curve = s > 0.5f ? 2.f * s - 1.f : 0.f;
		const float sp = clamp01(a.q[SPEED]);
		walkInc = sp < 0.01f ? 0.f : (sp > 0.985f ? 1.f : sooner(1.f, 1.5f * exp2(9.f * sp) / a.hz));  // walks a turn
		inc2 = 0.5f * clamp(a.inc, 0.f, 0.45f);
		dc.setSampleRate(a.sr);
		if (fresh) {
			n = want;
			fresh = false;
			for (int k = 0; k < 8; k++)  // the walk has begun before the note
				for (int i = 0; i < n; i++)
					walkOne(i);
			turn();
			was = point(0);
			to = point(1 % n);
			len = length(0);
			dc.x1 = 0.f;
		}
		pending = want;
		gain = 1.1f + 0.35f * wallA;
	}
	int pending = 12;
	void walkOne(int i) {
		amp[i] = bounce(amp[i] + 0.35f * wallA * draw(), wallA);
		tim[i] = bounce(tim[i] + 0.35f * wallT * draw(), wallT);
	}
	void turn() {
		n = pending < 2 ? 2 : pending;
		sum = 0.f;
		for (int i = 0; i < n; i++)
			sum += length(i);
	}
	float half() {
		// free: the lengths are what they are, against n of the middle ones; locked: against their sum
		x += inc2 * (static_cast<float>(n) + lock * (sum - static_cast<float>(n)));
		for (int guard = 0; guard < 2 * kMax && x >= len; guard++) {
			x -= len;
			if (++seg >= n) {
				seg = 0;
				walks += walkInc;
				walking = walks >= 1.f;
				if (walking) {
					walks -= 1.f;
					for (int i = 0; i < n; i++)  // the times of the next turn, all at once: its sum is right
						tim[i] = bounce(tim[i] + 0.35f * wallT * draw(), wallT);
				}
				turn();
			}
			was = to;
			const int k = seg + 1 < n ? seg + 1 : 0;
			if (walking)
				amp[k] = bounce(amp[k] + 0.35f * wallA * draw(), wallA);
			to = point(k);
			len = length(seg);
		}
		float f = x / len;
		if (curve > 0.f)
			f += curve * (f * f * (3.f - 2.f * f) - f);
		else if (steep > 1.f)
			f = clamp01((f - 0.5f) * steep + 0.5f);
		return was + f * (to - was);
	}
	float next(float) {
		const float a = half(), b = half();
		return gain * dc.process(down.process(a, b));
	}
};

}  // namespace puces
