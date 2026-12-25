#pragma once
// (lot 2512c, effets) UNSTABLE: a fuzz whose loop starts to sing; after the Z.Vex Fuzz
// Factory. FUZZ's germanium clips and no more, LARSEN builds a loudspeaker's howl; here
// the fuzz itself feeds back: play loud and it obeys, let go and it squeals, two notes
// fight in between.
//
// Its instructions (ref/moteurs/fuzzfactory/SOURCES.md): GATE to the right stops the
// squeals, or tunes them; COMP adds attack to the left, softer to the right, and
// pinches at the end; DRIVE the distortion and the squeal's pitch; STAB "all the way
// right" is stable, down it goes soft, and sets the pitch. (est.): one loop through a
// moving band-pass stands for the circuit; every figure. KEY: the squeal on Core's scale.
#include "Common.hpp"

namespace ins28 {
constexpr const char* kLabelsOffOn[] = {"OFF", "ON"};

struct UnstableFx {
	float sr = 48000.f, g = 10.f, loop = 0.f, env = 0.f, open = 0.f, bias = 0.f, sag = 0.f, rest = 0.f, dcK = 0.f, trim = 1.f, held = 0.f, poleK = 0.6f;
	int tick = 0;
	Knobs<5> k;
	ins25::Rng rng;
	struct Side {
		housefx::Os4 os;
		Svf f;
		OnePole dc, top;
		float y = 0.f;
	} s[2];
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dcK = poleOf(30.f, sr);
		poleK = poleOf(7500.f, sr);
		reset();
	}
	void reset() {
		for (Side& a : s) {
			a.os.reset();
			a.f.reset();
			a.dc.z = a.top.z = a.y = 0.f;
		}
		env = open = sag = held = 0.f;
		tick = 0;
		k.reset();
	}
	static int latency() { return 6; }
	/// The squeal's note, semitones from C4.
	static float semis(float stab, float drive) { return -20.f + 62.f * std::min(clamp01(stab) / 0.75f, 1.f) + 14.f * (clamp01(drive) - 0.5f); }
	/// q: GATE, COMP, DRIVE, STAB, LEVEL, KEY.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		const float in = std::max(std::fabs(l), std::fabs(r)) * 0.2f;
		env += (in > env ? 0.02f : 60.f / sr) * (in - env);
		// The gate: how long after the last sound the loop may go on by itself.
		if (in > 0.004f)
			held = expMap(1.f - k[0], 0.03f, 12.f);
		else if (held > 0.f)
			held -= 1.f / sr;
		open += ((held > 0.f ? 1.f : 0.f) - open) * (held > 0.f ? 400.f : 60.f) / sr;
		if (open < 1e-5f)
			open = 0.f;
		if (--tick <= 0) {
			tick = 16;
			g = sons4::dbToGain(12.f + 46.f * k[2]) / (1.f + 5.f * k[1] * std::min(env, 1.f));
			const float free = clamp01((0.75f - k[3]) / 0.5f);
			loop = 0.3f * free * (0.35f + 0.65f * free);
			float st = semis(k[3], k[2]);
			if (q[5] > 0.5f)
				st = sons4::nearestInScale(st, c.root, c.mood);
			for (Side& a : s)
				a.f.set(261.6256f * std::exp2(st / 12.f), 1.2f + 5.f * free, 4.f * sr);
			bias = 0.15f + 1.7f * k[1] * k[1];
			rest = std::tanh(bias);
			trim = 1.f / (1.f + 0.25f * k[2]) * (1.f + 0.9f * k[1] * k[1]);
		}
		float* io[2] = {&l, &r};
		for (int ch = 0; ch < 2; ch++) {
			if (ch && mono) {
				r = l;
				break;
			}
			Side& a = s[ch];
			float u[4];
			a.os.up(0.2f * *io[ch], u);
			const float lp = loop * open, hiss = 2e-6f * open * rng.bi();
			for (float& x : u) {
				a.f.run(a.y);
				x = a.y = std::tanh(g * (x + hiss + lp * a.f.k * a.f.bp) + bias) - rest;
			}
			const float y = a.dc.hp(a.os.down(u), dcK);
			*io[ch] = sons4::knee12(5.f * k[4] * trim * open * a.top.lp(y, poleK));
		}
	}
};
}  // namespace ins28
