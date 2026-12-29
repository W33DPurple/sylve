// (2026-12-26) PHASE RESET over a note that still sounds, for the bodies of RACINE and
// SPORE. The oscillators going back to their start cut the wave where it stood: a tick
// on a round bass with a long tail. There, and only there, the new note comes in from
// the wave left behind, gone on along its slope, over 4 ms. How far depends on what is
// left of the last note: under -20 dB of its peak nothing is touched, to the sample
// (notes that stand apart keep their attack), from -10 dB on it is whole.

#pragma once
#include <cmath>

namespace racine {

struct PhaseSeam {
	static constexpr float kFade = 0.004f;   // seconds
	static constexpr float kSlope = 0.001f;  // how long the slope left behind goes on
	static constexpr float kRise = 0.0015f;  // (lot 24) from silence, a wave that does not start at zero
	static constexpr float kBlock = 0.012f;  // the tail is the peak of the last one or two of these

	float cur = 0.f, last = 0.f;      // peaks of the block that runs, and of the one before
	float blockLeft = kBlock;
	float peak = 0.f;                 // of the note since it started
	float before = 0.f, now = 0.f;    // the last two samples
	float was = 0.f, slope = 0.f;     // the wave left behind, volts and volts per second
	float left = 0.f, depth = 0.f;    // the fade: 1 to 0; how much of it
	float fade = kFade;               // seconds of the one that runs

	void reset() { *this = PhaseSeam(); }

	/// One sample of the body; `restart`: its oscillators started again at this one.
	/// (lot 24) `rest`: nothing sounded, and its wave does not start at zero: 1.5 ms up from there;
	/// `over` false: nothing to do over a note that still sounds (its oscillators went on).
	float process(float y, bool restart, float dt, bool rest = false, bool over = true) {
		if (restart) {
			const float tail = cur > last ? cur : last;
			float d = peak > 0.02f ? (tail / peak - 0.1f) / 0.2f : 0.f;
			d = d < 0.f ? 0.f : (d > 1.f ? 1.f : d);
			if (rest && d <= 0.f) {
				depth = left = 1.f;
				was = now;
				slope = 0.f;
				fade = kRise;
			}
			if (over && d > 0.f) {
				fade = kFade;
				depth = d;
				left = 1.f;
				was = now;
				// (a bright wave's last step is no slope: held to a third of the tail)
				const float most = 0.3f * tail / kSlope;
				slope = (now - before) / dt;
				slope = slope > most ? most : (slope < -most ? -most : slope);
			}
			peak = 0.f;
		}
		if (left > 0.f) {
			was += slope * dt;
			slope -= slope * (dt / kSlope < 1.f ? dt / kSlope : 1.f);
			y += depth * left * left * (3.f - 2.f * left) * (was - y);
			left -= dt / fade;
		}
		const float a = std::fabs(y);
		cur = a > cur ? a : cur;
		peak = a > peak ? a : peak;
		if ((blockLeft -= dt) <= 0.f) {
			blockLeft += kBlock;
			last = cur;
			cur = 0.f;
		}
		before = now;
		now = y;
		return y;
	}
};

}  // namespace racine
