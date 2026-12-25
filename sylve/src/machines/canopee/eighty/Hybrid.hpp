#pragma once
// (2026-12-25, lot 2412 moteurs 4) HYBRID: the Yamaha SY77 / SY99 (1989-91), where a sampled
// sound MODULATES the operators of an FM. Documented (ref/moteurs/sy99/SOURCES.md): an operator
// can be modulated by another, by a noise, or by an AWM sample; six operators; resonant
// filters after them. Est.: three operators of the six (the carrier, its modulator, a
// feedback), the six operator waves, our loops as the samples (eighty/Common.hpp), the depths.
#include "Common.hpp"

namespace eighty {

struct Hybrid {
	enum { SOURCE, DEPTH, RATIO, INDEX, FEED, WAVE, ENV };
	static constexpr const char* kRatios = "0.5|1|2|3|4|5|7|9|11|14";
	static float ratio(int i) {
		static constexpr float k[10] = {0.5f, 1.f, 2.f, 3.f, 4.f, 5.f, 7.f, 9.f, 11.f, 14.f};
		return k[i < 0 ? 0 : (i > 9 ? 9 : i)];
	}
	static constexpr const char* kWaves = "SINE|HALF|TWICE|CORNER|HOLLOW|TEETH";
	static float shape(int w, float ph) {
		const float s = sine(ph);
		switch (w) {
			case 1: return s > 0.f ? 1.5f * s - 0.477f : -0.477f;   // the half of a sine, on its middle
			case 2: return 1.6f * std::fabs(s) - 1.0186f;            // both halves up: an octave
			case 3: return s * std::fabs(s) * 1.1f;                  // rounder at the top, a third harmonic
			case 4: return 0.75f * s + 0.55f * sine(3.f * ph);
			case 5: return 0.6f * s + 0.5f * sine(2.f * ph) + 0.4f * sine(4.f * ph);
			default: return s;
		}
	}
	float pc = 0.f, pm = 0.f, inc = 0.f, incM = 0.f, m1 = 0.f, m2 = 0.f, depth = 0.f, index = 0.f, feed = 0.f;
	float dTo = 0.f, iTo = 0.f;
	int wave = 0;
	bool fresh = true;
	Loop loop;
	racine::basse::Dc dc;  // (mot5 son) an operator bent by its feedback, a sine with corners: up to 0.9 V of direct current
	void reset() {
		dc.reset();
		pc = pm = m1 = m2 = 0.f;
		loop.at = 0.f;
		fresh = true;
	}
	void slow(const In& in) {
		dc.setSampleRate(in.sr);
		const float r = ratio(static_cast<int>(in.q[RATIO] + 0.5f));
		wave = static_cast<int>(in.q[WAVE] + 0.5f);
		inc = clamp(in.inc, 0.f, 0.45f);
		incM = clamp(in.inc * r, 0.f, 0.45f);
		loop.tune(static_cast<int>(in.q[SOURCE] + 0.5f), std::sqrt(in.hz * kRoot), in.sr);  // it follows the note half way
		const float e = 1.f + in.q[ENV] * (in.env - 1.f), room = clamp01(1.5f - 5.f * inc * r);
		iTo = 1.1f * in.q[INDEX] * in.q[INDEX] * e * room * (1.f + 0.7f * in.lfo) * (0.6f + 0.4f * in.vel);
		dTo = 0.75f * in.q[DEPTH] * in.q[DEPTH] * e * (1.f + 0.7f * in.lfo) * clamp01(1.4f - 4.f * inc);
		feed = 0.22f * in.q[FEED];
		if (fresh)
			index = iTo, depth = dTo;
		fresh = false;
	}
	float next() {
		index += 0.02f * (iTo - index);
		depth += 0.02f * (dTo - depth);
		const float s = depth * loop.next();
		const float m = sine(pm + feed * (m1 + m2) + 0.5f * s);
		m2 = m1;
		m1 = m;
		const float y = shape(wave, pc + index * m + s);
		pc += inc;
		pc -= pc >= 1.f ? 1.f : 0.f;
		pm += incM;
		pm -= pm >= 1.f ? 1.f : 0.f;
		return dc.process(0.62f * y);
	}
};

}  // namespace eighty
