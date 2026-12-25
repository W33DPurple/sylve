#pragma once
// (2026-12-25, moteurs 5) CHAIN: Kurzweil's VAST (K2000, 1991): a voice is a chain of small
// functions chosen by an algorithm, and the ones that made its sound bend the wave itself:
//   SHAPER    reads a sine by the wave: at 0.25 a saw is one sine, at 0.5 two, at 1 four; over 1
//             parts of it stay at zero
//   SHAPE 2   two of them, the second at 0.75 of the first
//   WRAP      thirty times too loud, and what passes the top comes back by the bottom; then a
//             SHAPER at 0.25, that joins the two edges
//   SAW SHP   a saw of its own added to the wave, then the SHAPER
//   SAW DST   the same, wrapped, squared, less 3/8 ("no discontinuity is left")
//   SHP MOD   a sine whose SHAPER is moved by the wave
//   PWM DST   the wave pushed off the middle, then against the walls
//   RES SHP   a resonant low-pass, then the SHAPER: vowels
//   ALGO      which of the eight
//   SOURCE    the wave (the machine: a sample), at the note
//   DRIVE     how much the function bends
//   BLEND     the second wave in it (SHAPE 2 and WRAP: how much of the second stage as well; RES SHP: how high the filter)
//   DAMP      a low-pass before it: what is bent has fewer partials
//   RATIO     the second wave, in multiples of the note
//   OFFSET    the wave pushed off the middle: even partials
// Sources: ref/moteurs/chain/SOURCES.md. (est.): SHAPER as sin(4 pi A x), the gains of WRAP (1 to
// 30) and of PWM DST, every range. Made at twice the rate.
#include "../../../core/Halfband.hpp"
#include "Common.hpp"

namespace puces {

struct Chain {
	enum { ALGO, SOURCE, DRIVE, BLEND, DAMP, RATIO, OFFSET };
	enum { SHAPER, SHAPE2, WRAP, SAWSHP, SAWDST, SHPMOD, PWMDST, RESSHP };
	static constexpr const char* kAlgos = "SHAPER|SHAPE 2|WRAP|SAW SHP|SAW DST|SHP MOD|PWM DST|RES SHP";
	static constexpr const char* kSources = "SINE|TRI|SAW|PULSE|ORGAN|REED";
	static constexpr const char* kRatios = "1/2|1|2|3|4|5|7|9";
	halfband::Down2<> down;
	Dc dc;
	racine::basse::Osc osc, two;
	float inc = 0.f, inc2 = 0.f, drive = 0.3f, driveTo = 0.3f, blend = 0.f, blendTo = 0.f, off = 0.f, offTo = 0.f;
	float ga = 1.f, l1 = 0.f, l2 = 0.f, gf = 0.1f, f1 = 0.f, f2 = 0.f, t2 = 0.f;
	int algo = 0, source = 0;
	bool fresh = true;

	void reset() {
		down.reset();
		dc.reset();
		osc.reset();
		two.reset();
		l1 = l2 = f1 = f2 = t2 = 0.f;
		fresh = true;
	}
	void slow(const In& a) {
		static constexpr float kMul[8] = {0.5f, 1.f, 2.f, 3.f, 4.f, 5.f, 7.f, 9.f};
		algo = pos(a.q[ALGO], 7);
		source = pos(a.q[SOURCE], 5);
		inc = 0.5f * clamp(a.inc, 0.f, 0.45f);
		inc2 = clamp(inc * kMul[pos(a.q[RATIO], 7)] + 0.15f / a.sr, 0.f, 0.45f);
		driveTo = clamp01(a.q[DRIVE] + 0.6f * a.tone);
		blendTo = clamp01(a.q[BLEND]);
		offTo = clamp01(a.q[OFFSET]);
		if (fresh)
			drive = driveTo, blend = blendTo, off = offTo;
		fresh = false;
		const float d = clamp01(a.q[DAMP]);
		ga = d < 0.005f ? 1.f : 1.f - std::exp(-6.2831853f * clamp(a.hz * 48.f * exp2(-6.f * d), 20.f, 20000.f) / (2.f * a.sr));
		gf = racine::basse::warp(clamp(a.hz * exp2(5.f * blendTo), 30.f, 12000.f), 2.f * a.sr);
		dc.setSampleRate(a.sr);
	}
	/// adj 0.25: the whole of x is one sine.
	static float shaper(float x, float adj) {
		const float p = 2.f * adj * x;  // cycles
		return p > 4.f || p < -4.f ? 0.f : sine(p + 8.f);
	}
	static float wrap(float x) { return x - 2.f * std::floor(0.5f * (x + 1.f)); }
	float wave() {
		const float t = osc.t;
		switch (source) {
			case 0: osc.process(inc, 0.f, 0.f, 0.f, 0.5f); return sine(t);
			case 1: return osc.process(inc, 0.f, 1.f, 0.f, 0.5f);
			case 2: return osc.process(inc, 1.f, 0.f, 0.f, 0.5f);
			case 3: return osc.process(inc, 0.f, 0.f, 1.f, 0.3f);
			case 4: osc.process(inc, 0.f, 0.f, 0.f, 0.5f); return 0.5f * sine(t) + 0.25f * sine(2.f * t) + 0.25f * sine(3.f * t) + 0.2f * sine(4.f * t);
			default: osc.process(inc, 0.f, 0.f, 0.f, 0.5f); return sine(t + 0.22f * sine(t + 0.18f * sine(2.f * t)));
		}
	}
	float half() {
		drive += 0.01f * (driveTo - drive);
		blend += 0.01f * (blendTo - blend);
		off += 0.01f * (offTo - off);
		float x = wave();
		l1 += ga * (x - l1);
		l2 += ga * (l1 - l2);
		x = (ga < 1.f ? l2 : x) + 0.6f * off;
		const float adj = 0.06f + 0.94f * drive * drive + 0.1f * drive;
		float s2 = 0.f;  // the second wave where the chain has no saw of its own: a sine
		if (algo != SAWSHP && algo != SAWDST) {
			t2 += inc2;
			t2 -= t2 >= 1.f ? 1.f : 0.f;
			s2 = sine(t2);
		}
		switch (algo) {
			case SHAPER: return shaper(x + 0.7f * blend * s2, adj);
			case SHAPE2: {
				const float a = shaper(x, adj), b = shaper(a + 0.4f * s2, 0.75f * adj);
				return a + blend * (b - a);
			}
			case WRAP: {
				const float w = wrap(x * exp2(4.9f * drive) + 0.6f * blend * s2);
				return 0.8f * w + (1.f - blend) * (shaper(w, 0.25f) - 0.8f * w);
			}
			case SAWSHP: return shaper(0.6f * x + blend * two.process(inc2, 1.f, 0.f, 0.f, 0.5f), adj);
			case SAWDST: {
				const float w = wrap(x * (0.4f + 2.6f * drive) + 1.4f * blend * two.process(inc2, 1.f, 0.f, 0.f, 0.5f));
				return 1.7f * (w * w - 0.375f);
			}
			case SHPMOD: {
				const float m = blend * x;
				return shaper(s2 * (1.f - 0.5f * blend + 0.8f * m), adj);
			}
			case PWMDST: return 0.8f * sat((x + 0.8f * blend * s2) * (0.6f + 14.f * drive * drive));
			default: {
				constexpr float k = 0.28f;
				x += 0.35f * s2;
				const float hp = (x - (k + gf) * f1 - f2) / (1.f + gf * (k + gf)), bp = gf * hp + f1, lp = gf * bp + f2;
				f1 = 1.6f * sat((gf * hp + bp) * 0.625f);
				f2 = gf * bp + lp;
				return shaper(clamp(0.7f * lp, -2.f, 2.f), adj);
			}
		}
	}
	float next(float) {
		const float a = half(), b = half();
		return dc.process(down.process(a, b));
	}
};

}  // namespace puces
