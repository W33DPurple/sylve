#pragma once
// (lot 2512c, effets) HAMMER: a compressor that goes from nothing to a brick wall and
// gets dirty on the way; after the Empirical Labs Distressor. 1176, LA-2A, 670 each have
// one gesture; here eight curves, the last one flattens a drum room to a slab, and
// harmonics of the second or third order that grow with what is taken away.
//
// Sources (ref/moteurs/distressor/SOURCES.md): curves from 1:1 (the colour alone) to
// NUKE; 10:1 "opto" with its own detector and a release to 20 s; attack 50 us to 50 ms,
// release 0.05 to 3.5 s; a high-pass and a 6 kHz emphasis before the detector; two
// distortions. (est.): the knees, the threshold, the amount of the harmonics.
#include "Common.hpp"

namespace ins28 {
constexpr int kHammerRatios = 8;
constexpr const char* kLabelsHammer[kHammerRatios] = {"1:1", "2:1", "3:1", "4:1", "6:1", "OPTO", "20:1", "NUKE"};
constexpr const char* kLabelsHammerColor[] = {"CLEAN", "2ND", "3RD"};
constexpr const char* kLabelsHammerDet[] = {"FLAT", "NO BASS", "BITE", "BOTH"};

struct HammerFx {
	float sr = 48000.f, env = -60.f, slow = -60.f, gr = 0.f, c2 = 0.f, c3 = 0.f, in = 1.f, out = 1.f, dcK = 0.f;
	int tick = 0;
	float atOf = -1.f, atS = 0.f, relOf = -1.f, relS = 0.f;  // the last ATTACK and RELEASE worked out
	Knobs<7> k;
	OnePole dc[2];
	sons4::Biquad hp, bite;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dcK = poleOf(8.f, sr);
		hp.set(sons4::Biquad::HP, 100.f, 0.7f, sr);
		bite.setGain(sons4::Biquad::PEAK, 6000.f, 0.9f, 9.f, sr);
		reset();
	}
	void reset() {
		env = slow = -60.f;
		gr = c2 = c3 = 0.f;
		dc[0].z = dc[1].z = 0.f;
		hp.reset();
		bite.reset();
		tick = 0;
		k.reset();
	}
	static float attack(float v) { return expMap(v, 0.00005f, 0.05f); }
	static float release(float v) { return expMap(v, 0.05f, 3.5f); }
	/// q: INPUT, ATTACK, RELEASE, RATIO, COLOR, DETECT, OUTPUT.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		k.run(q, sr);
		const int ratio = pos(q[3], kHammerRatios), color = pos(q[4], 3), det = pos(q[5], 4);
		constexpr float slope[kHammerRatios] = {0.f, 0.5f, 0.667f, 0.75f, 0.833f, 0.9f, 0.95f, 1.f};
		constexpr float knee[kHammerRatios] = {1.f, 16.f, 12.f, 10.f, 8.f, 14.f, 4.f, 2.f};
		// What each curve gives back, so that turning RATIO compares sounds, not levels.
		constexpr float back[kHammerRatios] = {0.f, 0.46f, 0.61f, 0.7f, 0.78f, 0.8f, 0.88f, 0.92f};
		if (--tick <= 0) {
			tick = 16;
			const float push = 40.f * k[0] - 8.f;
			in = sons4::dbToGain(push);
			out = sons4::dbToGain(24.f * k[6] - 12.f - push + back[ratio] * std::max(0.f, push + 4.f) + (ratio ? 3.f * clamp01(0.1f * push) : 0.f));
		}
		float x = 0.2f * (std::fabs(l) > std::fabs(r) ? l : r) * in;
		if (det & 1)
			x = hp.process(x);
		if (det & 2)
			x = bite.process(x);
		const float db = 8.6859f * std::log(std::fabs(x) + 1e-5f);
		// The detector falls in decibels a second; the opto forgets fast at first, then slowly.
		if (k[1] != atOf)
			atOf = k[1], atS = attack(k[1]);
		if (k[2] != relOf)
			relOf = k[2], relS = release(k[2]);
		const float at = atS * (ratio == 5 ? 6.f : 1.f), rel = relS;
		if (db > env)
			env += (db - env) * std::min(1.f, 1.f / (at * sr));
		else
			env += (db - env) / (rel * (ratio == 7 ? 0.35f : 1.f) * sr) * (ratio == 7 ? 1.f : 0.5f);
		slow += (env - slow) * (env > slow ? 8.f : 0.9f) / sr;
		const float level = ratio == 5 ? std::max(env, slow - 3.f) : env;
		const float over = level + 14.f, kn = knee[ratio];
		float take = over <= -0.5f * kn ? 0.f : over >= 0.5f * kn ? over : (over + 0.5f * kn) * (over + 0.5f * kn) / (2.f * kn);
		take *= slope[ratio];
		gr += (take - gr) * std::min(1.f, 1.f / (0.00004f * sr));
		const float g = in * std::exp(-0.115129f * gr);
		c2 += ((color == 1 ? 1.f : 0.f) - c2) * (90.f / sr);
		c3 += ((color == 2 ? 1.f : 0.f) - c3) * (90.f / sr);
		const float dirt = 0.35f + 0.65f * std::min(1.f, gr / 18.f);
		float* io[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			float y = 0.2f * *io[c] * g;
			const float z = 2.2f * y / (1.f + std::fabs(0.6f * y));
			y += dirt * (0.22f * c2 * z * z - 0.13f * c3 * z * z * z);
			y = std::fabs(y) > 0.9f ? (y > 0.f ? 1.f : -1.f) * (0.9f + 0.6f * std::tanh((std::fabs(y) - 0.9f) / 0.6f)) : y;
			*io[c] = sons4::knee12(5.f * out * dc[c].hp(y, dcK));
		}
	}
};
}  // namespace ins28
