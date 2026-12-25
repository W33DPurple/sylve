#pragma once
// (2026-12-25, lot 2412 moteurs 3) CROSS PW: a voice of the Elka Synthex. Documented
// (ref/moteurs/synthex/SOURCES.md): two oscillators counted from a clock, each able to
// modulate the pulse width of the other, a digital ring modulator, a CEM3320 filter with
// 24 dB low pass, 12 and 6 dB band pass, 12 dB high pass (the filter is Rarities.hpp's).
// Est.: the triangle of an oscillator is what moves the other's width; the ring is the
// product of the two squares; the beat of 4 cents between them; every range.
#include "Common.hpp"

namespace rare {

struct CrossPw {
	enum { WAVE, MIX, INTERVAL, WIDTH, XPWM, RING, FMODE };
	static constexpr int kIntervals = 8;
	static float semis(int i) {
		static constexpr float k[kIntervals] = {-24.f, -12.f, -5.f, 0.f, 7.f, 12.f, 19.f, 24.f};
		return k[i < 0 ? 0 : (i >= kIntervals ? kIntervals - 1 : i)];
	}
	float ph[2] = {}, inc[2] = {0.005f, 0.005f}, w[2] = {0.5f, 0.5f}, g[2] = {0.5f, 0.5f};
	float saw = 1.f, pul = 0.f, tri = 0.f, ring = 0.f, width = 0.5f, cross = 0.f;
	bool hi[2] = {true, true};
	core::mot::Edge edge;
	bool first = true;
	Pole dc;  // (mot5 son) a pulse of another width than the half carried up to 2 V of direct current
	void reset() {
		first = true;
		ph[0] = 0.f, ph[1] = 0.37f;
		hi[0] = hi[1] = true;
		edge.reset();
	}
	void slow(const In& in) {
		const int wave = static_cast<int>(in.q[WAVE] + 0.5f);
		dc.set(12.f, in.sr);
		saw = wave == 0 ? 1.f : (wave == 2 ? -0.6f : 0.f);  // (mot5 son) falling beside the pulse: rising, the two took each other away (-8 LU)
		pul = wave == 1 ? 1.f : (wave == 2 ? 0.6f : 0.f);
		tri = wave == 3 ? 1.6f : 0.f;
		inc[0] = clamp(in.inc, 0.f, 0.4f);
		inc[1] = clamp(in.inc * core::mot::exp2((semis(static_cast<int>(in.q[INTERVAL] + 0.5f)) + 0.04f) / 12.f), 0.f, 0.4f);
		width = clamp(0.5f + 0.44f * in.q[WIDTH] + 0.3f * in.lfo, 0.06f, 0.94f);
		cross = 0.45f * in.q[XPWM];
		ring = 1.1f * in.q[RING];
		g[0] = std::sqrt(1.f - in.q[MIX]) * 0.8f;
		g[1] = std::sqrt(in.q[MIX]) * 0.8f;
		if (first)
			dc.y = pul * (g[0] + g[1]) * (2.f * width - 1.f);
		first = false;
	}
	static float triangle(float p) { return 4.f * std::fabs(p - 0.5f) - 1.f; }
	float next() {
		const float t[2] = {triangle(ph[0]), triangle(ph[1])};
		for (int i = 0; i < 2; i++) {
			const float to = clamp(width + cross * t[1 - i], 0.03f, 0.97f), was = w[i];
			w[i] = to;
			const float before = ph[i];
			ph[i] += inc[i];
			if (hi[i] && ph[i] >= to) {  // it falls where the ramp meets the width
				const float gap = inc[i] - (to - was);
				flip(i, gap > 1e-6f ? (ph[i] - to) / gap : 0.f);
			}
			else if (!hi[i] && ph[i] < to && before >= was)  // the width went past the ramp
				flip(i, 0.f);
			if (ph[i] >= 1.f) {
				ph[i] -= 1.f;
				const float x = ph[i] / inc[i];
				edge.step(-2.f * saw * g[i], x);
				if (!hi[i])
					flip(i, x);
			}
		}
		const float p0 = hi[0] ? 1.f : -1.f, p1 = hi[1] ? 1.f : -1.f;
		float y = ring * p0 * p1;
		for (int i = 0; i < 2; i++)
			y += g[i] * (saw * (2.f * ph[i] - 1.f) + pul * (i ? p1 : p0) + tri * triangle(ph[i]));
		y = edge.out(y);
		if (pul > 0.f || ring > 0.f)
			y -= dc.lp(y);
		return 0.7f * y;
	}
	void flip(int i, float x) {
		const float d = hi[i] ? -2.f : 2.f;
		edge.step(d * (pul * g[i] + ring * (hi[1 - i] ? 1.f : -1.f)), x);
		hi[i] = !hi[i];
	}
};

}  // namespace rare
