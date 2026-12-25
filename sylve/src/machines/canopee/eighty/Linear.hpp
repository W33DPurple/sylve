#pragma once
// (2026-12-25, lot 2412 moteurs 4) LINEAR: a tone of the Roland D-50 (1987). Documented
// (ref/moteurs/d50/SOURCES.md): two partials a tone, each a synthesizer (saw or square,
// its width) or a PCM sound, a hundred of them of which the attacks play once and others
// loop; seven structures that add them, some through a digital ring modulator.
// Est.: our attacks and loops (eighty/Common.hpp), one knob for the balance in place of the
// structures, the ring as the product of the two partials, the attack in it too.
#include "Common.hpp"

namespace eighty {

struct Linear {
	enum { ATTACK, BLEND, WAVE, WIDTH, RING, INTERVAL, AIR };
	static float semis(int i) {
		static constexpr float k[8] = {-12.f, 0.f, 7.f, 12.f, 19.f, 24.f, 28.f, 31.f};
		return k[i < 0 ? 0 : (i > 7 ? 7 : i)];
	}
	racine::basse::Osc one, two;
	racine::basse::Dc dc;  // (mot5 son) the ring of two partials 5 cents apart, or on a harmonic: a beat under 1 Hz, 0.9 V of it
	Shot shot;
	Loop loop;
	bool struck = false;
	float inc = 0.f, inc2 = 0.f, saw = 1.f, pul = 0.f, width = 0.5f, gAtk = 0.f, gBody = 1.f, ring = 0.f, air = 0.f;
	void reset() {
		one.reset();
		two.reset(0.25f);
		dc.reset();
		struck = false;
		loop.at = 0.f;
	}
	void slow(const In& in) {
		if (!struck) {
			struck = true;
			shot.fire(static_cast<int>(in.q[ATTACK] + 0.5f));
		}
		dc.setSampleRate(in.sr);
		shot.tune(in.hz, in.sr);
		loop.tune(0, in.hz, in.sr);
		inc = clamp(in.inc, 0.f, 0.45f);
		inc2 = clamp(in.inc * exp2((semis(static_cast<int>(in.q[INTERVAL] + 0.5f)) + 0.05f) / 12.f), 0.f, 0.45f);
		saw = in.q[WAVE];
		pul = -(1.f - saw);
		width = clamp(0.5f + 0.44f * in.q[WIDTH] + 0.3f * in.lfo, 0.05f, 0.95f);
		gAtk = 1.7f * clamp01(2.f - 2.f * in.q[BLEND]);
		gBody = 0.85f * clamp01(2.f * in.q[BLEND]);
		ring = in.q[RING];
		air = 1.3f * in.q[AIR] * std::sqrt(in.q[AIR]);
	}
	float next() {
		const float p1 = one.process(inc, saw, 0.f, pul, width), a = gAtk * shot.next(), w = air * loop.next();
		float y = gBody * p1 + a + w;
		if (ring > 0.001f) {
			const float p2 = two.process(inc2, 0.f, 1.f, 0.f, 0.5f);  // round, so that the product stays a few partials
			y = (1.f - 0.6f * ring) * y + 1.5f * ring * dc.process(p2 * (gBody * p1 + 1.2f * a + w));
		}
		return 0.75f * y;
	}
};

}  // namespace eighty
