#pragma once
// RECOLTE, FILTRE encoder 8 WEAR: a loop that wears a little more each time it
// comes round, after the Tape Decay mode of the Instruo Lubadh ("how long
// recordings take to degrade", from an old tape to a new one). Pure, nothing
// allocated; the take itself is never touched (the Undo, the WAV files).
//
//   0        nothing: the track, to the sample
//   up       fewer and fewer turns to an old tape: 64 .. 2
//   back at 0, or another take: a new tape
//
// (est.): what age does: the highs go first (18 kHz to 900 Hz), the lows thin,
// the level sinks by 9 dB, the oxide comes off in holes that stay at the same
// place of the loop and grow turn after turn.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace recolte {

struct Wear {
	static constexpr int kSpots = 24;
	double age = 0.0;  // 0 new .. 1 old
	float lp[2][2] = {}, hp[2] = {}, hole = 1.f, a = 1.f, b = 0.f, gain = 1.f, mix = 0.f;
	uint32_t gen = 0;
	int count = 0;
	static double turnsOf(float v) { return 64.0 * std::pow(2.0, -5.0 * static_cast<double>(v < 0.f ? 0.f : (v > 1.f ? 1.f : v))); }
	void renew() {
		age = 0.0;
		hole = 1.f;
		gain = 1.f;
		mix = 0.f;
		count = 0;
		for (auto& c : lp)
			c[0] = c[1] = 0.f;
		hp[0] = hp[1] = 0.f;
	}
	bool rests(float v) const { return !(v > 0.f) && mix <= 0.f; }
	/// `turn` = the part of a turn this sample is; `at` 0..1 = where in the loop.
	void sample(float v, uint32_t take, double turn, double at, float sr, float& l, float& r) {
		if (take != gen) {
			gen = take;
			renew();
		}
		if (rests(v))
			return;
		mix = v > 0.f ? std::min(1.f, mix + 1.f / (0.02f * sr)) : std::max(0.f, mix - 1.f / (0.02f * sr));
		if (mix <= 0.f) {
			renew();
			return;
		}
		if (v > 0.f)
			age = std::min(1.0, age + std::fabs(turn) / turnsOf(v));
		if ((count++ & 15) == 0) {
			const float o = static_cast<float>(age);
			a = 1.f - std::exp(-6.2831853f * std::min(18000.f * std::exp2(-4.32f * o), 0.45f * sr) / sr);
			b = 6.2831853f * (8.f + 110.f * o * o) / sr;
			gain = std::pow(10.f, -9.f * o * o / 20.f);
			// The holes: each has its place, the age it opens at, its width.
			float want = 1.f;
			for (int k = 0; k < kSpots; k++) {
				const float place = part(0.618034f * static_cast<float>(k) + 0.37f), opens = 0.15f + 0.8f * part(0.7548777f * static_cast<float>(k));
				if (o <= opens)
					continue;
				const float wide = 0.004f + 0.018f * (o - opens);
				float d = std::fabs(static_cast<float>(at) - place);
				d = std::min(d, 1.f - d);
				if (d < wide)
					want = std::min(want, 1.f - std::min(1.f, 1.6f * (o - opens) + 0.25f) * (1.f - d / wide));
			}
			holeTo = want;
		}
		hole += (holeTo - hole) * (1.f / (0.003f * sr));
		float* x[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			lp[c][0] += a * (*x[c] - lp[c][0]);
			lp[c][1] += a * (lp[c][0] - lp[c][1]);
			hp[c] += b * (lp[c][1] - hp[c]);
			*x[c] += mix * (gain * hole * (lp[c][1] - hp[c]) - *x[c]);
		}
	}

private:
	float holeTo = 1.f;
	static float part(float x) { return x - std::floor(x); }
};

}  // namespace recolte
