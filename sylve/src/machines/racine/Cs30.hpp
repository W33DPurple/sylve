#pragma once
// RACINE and SPORE (2026-12-25, lot 2412 moteurs 4): CS-30, the Yamaha CS-30 (1977):
// two oscillators and TWO filters, each low-, band- or high-pass, side by side, each
// with an envelope that opens or closes it: one goes up while the other comes down.
// A whole voice: its filters are its own.
//
// Sources (ref/moteurs/cs30/SOURCES.md): the pages of its manual that were read, and
// the encyclopedia's account:
//   - two VCOs, two resonant two-pole VCFs (LP, BP, HP), two VCAs, three envelopes
//     that go to either and can be turned over;
//   - switches choose what enters each VCF; one oscillator can go through one filter
//     and the other through the other;
//   - a ring modulator.
// (est.): the three routes offered and their levels, one filter's cutoff as octaves from the other's, the
// range of the resonance, the two oscillators 5 cents apart, every gain.
#include "BasseParts.hpp"

namespace racine {

struct Cs30Source {
	basse::Osc one, two;
	basse::Dc da, db;
	float b = 0.f, sr = 48000.f;  // the second oscillator, for the second filter
	void setSampleRate(float rate) {
		sr = rate;
		da.setSampleRate(rate);
		db.setSampleRate(rate);
	}
	void reset() {
		one.reset();
		two.reset(0.4f);
		da.reset();
		db.reset();
		b = 0.f;
	}
	void start(bool fixed) {
		if (fixed) {
			one.reset();
			two.reset(0.4f);
		}
	}
	/// Volts, the first oscillator (and the ring); `b` the second. `wave` 0 saw .. 0.5 square .. 1 a thin pulse.
	float process(float hz, float wave, float osc2, float ring) {
		const float w = basse::clamp01(wave), saw = basse::clamp01(1.f - 2.f * w), width = 0.5f - 0.42f * basse::clamp01(2.f * w - 1.f);
		const float inc = basse::clamp(hz / sr, 0.f, 0.45f), pul = (1.f - saw) * (1.f + 0.6f * (0.5f - width));
		const float x = one.process(inc, saw, 0.f, -0.85f * pul, width), y = two.process(1.00289f * inc, saw, 0.f, -0.85f * pul, width);
		b = 4.2f * db.process(osc2 * y);
		return 4.2f * da.process(x + ring * (1.6f * x * y - 0.5f * x));
	}
};

struct Cs30Filter {
	enum Route { PAR, SPLIT, SERIES };
	struct Cell {
		float s1 = 0.f, s2 = 0.f, m[3] = {1.f, 0.f, 0.f};
		void reset() { s1 = s2 = 0.f; }
		float step(float x, float g, float k) {
			const float h = (x - (k + g) * s1 - s2) / (1.f + g * (k + g)), bp = g * h + s1, lp = g * bp + s2;
			s1 = 6.f * basse::sat((g * h + bp) * (1.f / 6.f));
			s2 = basse::clamp(g * bp + lp, -30.f, 30.f);
			return m[0] * lp + m[1] * bp + m[2] * h;
		}
	} c1, c2;
	float sr = 48000.f, glide = 0.005f, route[3] = {1.f, 0.f, 0.f};
	bool primed = false;
	basse::Twice twice;
	halfband::Up2<> upB;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
	}
	void reset() {
		c1.reset();
		c2.reset();
		twice.reset();
		upB.reset();
		primed = false;
	}
	/// `a`, `b` the two oscillators; a cutoff and a mode (LP BP HP) for each filter.
	float process(float a, float b, float hz1, float hz2, float reso, int way, int mode1, int mode2) {
		const float gl = primed ? glide : 1.f;
		primed = true;
		for (int i = 0; i < 3; i++) {
			route[i] += gl * ((i == way ? 1.f : 0.f) - route[i]);
			c1.m[i] += gl * ((i == mode1 ? 1.f : 0.f) - c1.m[i]);
			c2.m[i] += gl * ((i == mode2 ? 1.f : 0.f) - c2.m[i]);
		}
		const float r = basse::clamp01(reso), k = 1.5f - 1.44f * r * (1.5f - 0.5f * r);
		const float g1 = basse::warp(hz1, 2.f * sr), g2 = basse::warp(hz2, 2.f * sr);
		float b2[2];
		upB.process(b, b2[0], b2[1]);
		int at = 0;
		const float y = twice.run(a, [&](float v) {
			const float w = b2[at++], both = 0.75f * (v + w), split = route[SPLIT];
			const float in1 = both + split * (v - both);
			const float y1 = c1.step(9.f * basse::sat(in1 * (1.f / 9.f)), g1, k);
			const float in2 = route[PAR] * both + split * w + route[SERIES] * y1;
			const float y2 = c2.step(9.f * basse::sat(in2 * (1.f / 9.f)), g2, k);
			return (0.8f * route[PAR] + split) * y1 + (0.8f * route[PAR] + split + 2.f * route[SERIES]) * y2;
		});
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		return y;
	}
};

}  // namespace racine
