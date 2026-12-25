#pragma once
// (2026-12-25, lot 2412 moteurs 3) NOVA: the Hammond Novachord (1939). Documented
// (ref/moteurs/novachord/SOURCES.md): twelve oscillators divided for the 72 notes, a band
// pass and an amplifier for each note, MELLOW that narrows it, six vibratos (reeds) each
// for two of the twelve notes, then for all the notes together DEEP TONE (a pole at 160
// Hz), three resonators (400, 800, 2000 Hz), BRILLIANT TONE (a pole at 2000 Hz) and FULL
// TONE, the sound itself. Est.: the wave of a divider (a saw), the six rates, the width
// of the resonators, the band of each note.
#include "Common.hpp"

namespace rare {

struct NovaVoice {
	enum { DEEP, RES1, RES2, RES3, BRILL, FULL, MELLOW };
	float ph = 0.f, inc = 0.005f;
	core::mot::Edge edge;
	Pole low, high;
	void reset() {
		edge.reset();
		low.y = high.y = 0.f;
	}
	void slow(const In& in) {
		inc = clamp(in.inc, 0.f, 0.4f);
		const float f0 = inc * in.sr;
		low.set(f0 * core::mot::exp2(5.2f - 5.2f * clamp01(in.q[MELLOW] + 0.4f * in.lfo)), in.sr);
		high.set(0.5f * f0, in.sr);
	}
	float next() {
		ph += inc;
		if (ph >= 1.f) {
			ph -= 1.f;
			edge.step(-2.f, ph / inc);
		}
		float y = low.lp(edge.out(2.f * ph - 1.f));
		return 1.3f * (y - high.lp(y));
	}
};
/// The six reeds: the semitones each adds to its two notes.
struct NovaReeds {
	float ph[6] = {0.f, 0.17f, 0.35f, 0.52f, 0.68f, 0.85f};
	void tick(float seconds, float hz) {
		static constexpr float k[6] = {0.86f, 0.92f, 0.97f, 1.03f, 1.09f, 1.17f};
		for (int i = 0; i < 6; i++) {
			ph[i] += k[i] * hz * seconds;
			ph[i] -= std::floor(ph[i]);
		}
	}
	/// a contact smoothed: a sine whose tops are pressed flat
	float of(int key) const { return core::mot::sat(1.8f * sine(ph[(((key % 12) + 12) % 12) / 2])); }
};
/// The control box, a side of it, after the sum of the notes.
struct NovaBox {
	core::mot::Svf res[3];
	Pole deep, brill;
	float g[3] = {0.1f, 0.1f, 0.1f};
	void setSampleRate(float sr) {
		static constexpr float hz[3] = {400.f, 800.f, 2000.f};
		for (int i = 0; i < 3; i++)
			g[i] = core::mot::warp(hz[i], sr);
		deep.set(160.f, sr);
		brill.set(2000.f, sr);
	}
	void reset() {
		for (auto& r : res)
			r.reset();
		deep.y = brill.y = 0.f;
	}
	/// `m`: the six levels, squared by the caller.
	float process(float x, const float* m) {
		float y = 2.6f * m[0] * deep.lp(x) + 1.5f * m[4] * (x - brill.lp(x)) + m[5] * x;
		for (int i = 0; i < 3; i++) {
			res[i].step(x, g[i], 0.28f);
			y += 0.7f * m[1 + i] * res[i].bp;
		}
		return y;
	}
};

}  // namespace rare
