#pragma once
// (2026-12-26, lot 2612) PARTIALS: a voice of the DK Synergy (1981). Documented (ref/moteurs/synergy/SOURCES.md): an additive
// instrument whose every oscillator has its OWN envelope of pitch besides its envelope of level, up to 16 points each, two
// sets read between by the velocity; a sine or a triangle; harmonics 1 to 30, a detune and a random movement an oscillator;
// and patches where an oscillator modulates the phase of the next. So the partials of a note may start scattered and fall
// into place one by one, which a spectrum with one envelope cannot do.
// Est.: ten partials and one modulator a voice, the five spectra (no factory sound), the shape of the envelopes.
#include "Common.hpp"

namespace eighty {

struct Partials {
	enum { SPECTRUM, SCATTER, FALL, STAGGER, PHASE, WANDER, TRIANGLE };
	static constexpr int kN = 10;
	float ph[kN + 1] = {}, inc[kN + 1] = {}, amp[kN] = {}, step[kN] = {}, wob[kN] = {}, goal[kN] = {}, pm = 0.f, pmTo = 0.f, tri = 0.f, time = 0.f;
	racine::basse::Noise rnd;
	int count = 0;
	bool first = true;
	void reset() {
		for (int i = 0; i <= kN; i++)
			ph[i] = 0.f;
		for (int i = 0; i < kN; i++)
			amp[i] = step[i] = wob[i] = goal[i] = 0.f;
		time = 0.f;
		count = 0;
		first = true;
	}
	void slow(const In& in) {
		// ORGAN, REED, BRASS, GLASS, BELL: the harmonics and how loud, one table a corner of the travel.
		static constexpr float kH[5][kN] = {{1, 2, 3, 4, 6, 8, 10, 12, 16, 5}, {1, 3, 5, 7, 9, 11, 13, 15, 17, 2}, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {1, 4, 7, 10, 13, 16, 2, 19, 22, 25}, {1, 2.756f, 5.404f, 2, 8.933f, 3.011f, 6.8f, 11.2f, 13.34f, 0.5f}};
		static constexpr float kA[5][kN] = {{1.f, .7f, .45f, .5f, .3f, .28f, .15f, .12f, .1f, .1f}, {1.f, .75f, .6f, .5f, .35f, .3f, .2f, .16f, .1f, .1f}, {.8f, .9f, 1.f, .8f, .65f, .5f, .4f, .3f, .22f, .16f}, {1.f, .6f, .5f, .4f, .3f, .25f, .3f, .16f, .12f, .1f}, {.9f, .7f, .55f, .5f, .4f, .4f, .3f, .22f, .16f, .3f}};
		// Where each comes from, in octaves, and when: the same at every note, so the instrument has a face.
		static constexpr float kFrom[kN] = {0.12f, -0.9f, 1.1f, -1.4f, 0.8f, 1.6f, -0.6f, 1.9f, -1.8f, 0.5f};
		const float dt = 16.f / in.sr;
		if (first) {  // the notes of a chord do not wander together
			rnd.s += static_cast<uint32_t>(in.key + 1) * 2654435761u;
			rnd.s = rnd.s ? rnd.s : 1u;
		}
		const float x = clamp01(in.q[SPECTRUM]) * 3.999f;
		const int a = static_cast<int>(x);
		const float t = x - static_cast<float>(a), soft = 0.45f + 0.55f * in.vel;
		const float fall = 0.012f * std::pow(300.f, in.q[FALL]), late = in.q[STAGGER], far1 = 2.f * in.q[SCATTER] * in.q[SCATTER] * soft;
		const bool walk = --count <= 0;
		if (walk)
			count = static_cast<int>(0.09f / dt);
		float sum = 0.f;
		float to[kN];
		for (int i = 0; i < kN; i++) {
			if (walk)
				goal[i] = rnd.next();
			wob[i] += (goal[i] - wob[i]) * dt * 14.f;
			const float n = static_cast<float>(i) / kN, own = fall * (1.f + 3.f * late * n);
			const float e = far1 > 0.f ? std::exp(-time / own) : 0.f;
			const float h = kH[a][i] + (kH[a + 1][i] - kH[a][i]) * (t < 0.35f ? 0.f : t > 0.65f ? 1.f : (t - 0.35f) / 0.3f);  // they glide from one to the other
			const float oct = far1 * kFrom[i] * e + 0.11f * in.q[WANDER] * in.q[WANDER] * wob[i] * (i ? 1.f : 0.2f) + 0.004f * in.lfo * n;
			const float f = in.inc * h * exp2(oct);
			inc[i] = f < 0.46f ? f : 0.f;
			// The level: the high ones come later and leave sooner as STAGGER goes.
			const float come = late > 0.f ? 1.f - std::exp(-time / (0.002f + 0.28f * late * late * n)) : 1.f;
			const float leave = late > 0.f ? std::exp(-time * late * late * n * 1.6f) : 1.f;
			float g = (kA[a][i] + (kA[a + 1][i] - kA[a][i]) * t) * come * leave * (i ? soft + (1.f - soft) * (1.f - n) * (1.f - n) : 1.f);
			g *= f < 0.35f ? 1.f : (f < 0.46f ? (0.46f - f) / 0.11f : 0.f);
			to[i] = g;
			sum += g * g;
		}
		const float even = 0.85f / std::sqrt(sum + 0.35f);
		for (int i = 0; i < kN; i++) {
			to[i] *= even;
			if (first)
				amp[i] = to[i];
			step[i] = (to[i] - amp[i]) * (1.f / 16.f);
		}
		// The modulator: on the second harmonic at rest, thrown with the others at the start.
		inc[kN] = clamp(in.inc * (x > 2.5f ? 3.5f : 2.f) * exp2(1.3f * far1 * std::exp(-time / fall)), 0.f, 0.4f);
		pmTo = 0.75f * in.q[PHASE] * in.q[PHASE] * soft * (0.35f + 0.65f * in.env);
		if (first)
			pm = pmTo;
		tri = in.q[TRIANGLE];
		time += dt;
		first = false;
	}
	float next() {
		ph[kN] += inc[kN];
		ph[kN] -= std::floor(ph[kN]);
		pm += 0.01f * (pmTo - pm);
		const float m = pm > 1e-5f ? pm * sine(ph[kN]) : 0.f;
		float y = 0.f;
		for (int i = 0; i < kN; i++) {
			ph[i] += inc[i];
			ph[i] -= std::floor(ph[i]);
			float p = ph[i] + (i < 6 ? m : 0.f);
			p -= std::floor(p);
			amp[i] += step[i];
			float s = sine(p);
			if (tri > 0.f && i < 4)  // a triangle, its corners rounded: the third and the fifth
				s += tri * (0.42f * sine(3.f * p - std::floor(3.f * p)) + 0.24f * sine(5.f * p - std::floor(5.f * p)));
			y += amp[i] * s;
		}
		return y;
	}
};

}  // namespace eighty
