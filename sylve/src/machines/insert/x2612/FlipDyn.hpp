#pragma once
// (lot 6, effets) FLIPDYN: one knob from a gate, through nothing, to a brick wall, and past
// it: what is loud comes out UNDER what is quiet. A cymbal swells instead of dying, a room
// jumps out from behind the drum. No other dynamics of the catalogue turns its curve round
// (tests/moteurs/x2612_voisins.cpp: COMP, HAMMER, MULTIBAND, 1176... always rise).
//
// After Eventide's Omnipressor; its texts (ref/moteurs/flipdyn/SOURCES.md): one FUNCTION
// knob, "At the knob's centerpoint, the gain is constant", "the point of infinite
// compression ... Rotation past this point produces dynamic reversal"; the threshold is "the
// gain crossover point", gain above it on one side and under it on the other; ATTEN LIMIT
// and GAIN LIMIT, 30 dB each; the fastest attack about 0.1 ms, release 1 ms; BASS CUT in the
// detector. (est.): the law of the knob, the crossover that follows the music's own level
// (the unit's is a fixed one), the 2 ms it looks ahead, silence never lifted.
#include "Common.hpp"

namespace ins29 {
struct FlipDynFx {
	Ring m;
	Knobs<8> k;
	Svf cut;
	float sr = 48000.f, now = 0.f, was = 0.f, lvl = -60.f, ms = 1.f, g1 = 1.f, g2 = 1.f, up = 1.f, down = 1.f, make = 1.f;
	int count = 0, bucket = 0, quiet = 0, ahead = 96;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(0.03f, sr);
		ahead = static_cast<int>(0.002f * sr + 0.5f);
		cut.set(170.f, 0.7f, sr);
		reset();
	}
	void reset() {
		m.clear();
		k.reset();
		cut.reset();
		now = was = 0.f;
		lvl = -60.f;
		ms = 1.f;
		g1 = g2 = 1.f;
		bucket = quiet = count = 0;
	}
	int latency() const { return ahead; }
	/// dB of gain per dB over the crossover: -4 (a gate) .. 0 .. -1 dB (no dynamics) .. a reversal.
	static float slope(float x) {
		const float u = 2.f * clamp01(x) - 1.f;
		return u < 0.f ? 4.f * u * u : -4.f * u * u;
	}
	static float attack(float v) { return expMap(v, 0.0001f, 0.1f); }
	static float release(float v) { return expMap(v, 0.001f, 1.f); }
	/// q: FUNC, CROSS, ATTACK, RELEASE, LIFT, CUT, BASS, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		k.run(q, sr);
		m.put(l, r);
		// The detector: the highest of the last 6 to 12 ms, in dB, that rises and falls at its times.
		float d = std::max(std::fabs(l), std::fabs(r));
		cut.run(0.5f * (l + r));
		if (q[6] > 0.5f)
			d = std::fabs(cut.hp);
		now = std::max(now, d);
		if (++bucket >= static_cast<int>(0.006f * sr)) {
			bucket = 0;
			was = now;
			now = d;
		}
		const float env = std::max(now, was), e = std::max(env, 1e-6f);
		// The crossover: the music's own level, held while it is silent.
		quiet = env * env < 0.001f * ms ? quiet + 1 : 0;
		if (quiet < static_cast<int>(0.25f * sr) ? env * env >= 0.001f * ms : true)
			ms += (std::max(env * env, 1e-7f) - ms) * std::min(1.f, (env * env > ms ? 4.f : 1.f) / (1.2f * sr));
		if ((count++ & 7) == 0) {
			up = std::min(1.f, 2.3f / (attack(k[2]) * sr));
			down = std::min(1.f, 2.3f / (std::max(0.003f, release(k[3])) * sr));
			make = gainOf(24.f * (k[7] - 0.5f));
		}
		const float want = dbOf(e);
		lvl += (want - lvl) * (want > lvl ? up : down);
		const float cross = 4.343f * std::log(ms) - 4.f + 36.f * (k[1] - 0.5f);
		const float s = slope(k[0]);
		float g = s * (lvl - cross);
		g = clampf(g, -30.f * k[5], 30.f * k[4]);
		if (g > 0.f)  // nothing lifts a silence
			g *= smooth01((want + 58.f) / 24.f);
		float lin = s == 0.f ? 1.f : gainOf(g);
		lin = std::min(lin, 6.5f / std::max(e, 0.01f));  // a hit after a lifted silence: known 2 ms before
		if (s == 0.f)
			lin = 1.f;
		const float a = std::min(1.f, 1.f / (0.00035f * sr));
		g1 += a * (lin - g1);
		g2 += a * (g1 - g2);
		const size_t i = 2u * (static_cast<uint32_t>(m.w - 1 - ahead) & m.mask);
		const float out = make * (std::fabs(g2 - 1.f) < 1e-5f ? 1.f : g2);
		l = out * m.d[i];
		r = out * m.d[i + 1];
		if (mono)
			r = l;
	}
};
}  // namespace ins29
