#pragma once
// (lot1512 son, 1) THE FOLD OF THE MELODIC VOICES: the bodies' FOLD stage (core::drive::Fold:
// the triangle folder at eight times the rate, through its antiderivative) on a stereo sound
// (a CANOPÉE sound, ROSÉE's dry voice), with what a held chord needs that a bass line does not:
//   - FOLD (0..1) the gain into the folder, SYMM (-1..1) its offset (the even harmonics), as on
//     RACINE / SPORE (FILTRE 2/2 FOLD);
//   - F.ENV (-1..1): the fold follows the sound's own level (a follower, 2 ms up, 120 ms down):
//     a note struck harder or the attack of a pad folds more, its tail less (a poly sound has no
//     one envelope to read: its level is the envelope of what plays);
//   - the level compensated: what goes in and what comes out are measured (RMS, 250 ms) and
//     the out is brought back to the in, then 1.5 dB under at FOLD 1 (a fold is brighter: the
//     same RMS is heard louder). Turning FOLD thickens, it does not get louder;
//   - no click: the stage fades in from the dry sound over 10 ms when it is armed, and back to
//     the dry sound when FOLD and F.ENV come back to 0 (then it stops: no cost);
//   - nothing set: not run at all, the sound of before to the bit.
// `scale` is the caller's full scale (5 = volts, +-5 V into the curve's +-1). Free of <rack.hpp>.
#include "Drive.hpp"

#include <cmath>

namespace core {
namespace drive {

struct MeloFold {
	Fold f[2];
	float sr = 0.f, kFollowUp = 0.f, kFollowDn = 0.f, kRms = 0.f, kXf = 0.f, kAmt = 0.f;
	float follow = 0.f, amtNow = 0.f, xf = 0.f;  // xf: 0 = dry .. 1 = folded
	double eIn = 0.0, eOut = 0.0;
	float comp = 1.f;
	bool running = false;
	// (29/12) A sound of hits (a drum, a grain, a zap): over before the measure of 250 ms had spoken, it came
	// out up to 7 dB louder. Its first 60 ms settle the level in 3 ms, from what they show. Not reset().
	bool quick = false;
	int heard = 0;  // samples since the sound showed itself, while they settle
	void reset() {
		heard = 0;
		f[0].reset();
		f[1].reset();
		follow = amtNow = xf = 0.f;
		eIn = eOut = 0.0;
		comp = 1.f;
		running = false;
	}
	/// (29/12) The type of the fold (FoldType), as RACINE's.
	void setType(int t) { f[0].type = f[1].type = t < 0 ? 0 : t >= FO_COUNT ? FO_COUNT - 1 : t; }
	/// True when the settings want the stage (or it is still fading out).
	static bool wanted(float amount, float envAmt) { return amount > 0.f || envAmt != 0.f; }
	bool active(float amount, float envAmt) const { return running || wanted(amount, envAmt); }
	void rate(float r) {
		if (r == sr)
			return;
		sr = r > 1000.f ? r : 48000.f;
		kFollowUp = 1.f - std::exp(-1.f / (0.002f * sr));
		kFollowDn = 1.f - std::exp(-1.f / (0.120f * sr));
		kRms = 1.f - std::exp(-1.f / (0.250f * sr));
		kXf = 1.f / (0.010f * sr);
		kAmt = 1.f - std::exp(-1.f / (0.005f * sr));
	}
	/// One stereo sample, in place. Call only while active() (nothing set: do not call).
	void process(float& l, float& r, float amount, float symmetry, float envAmt, float rateHz, float scale = 5.f) {
		rate(rateHz);
		const bool want = wanted(amount, envAmt);
		if (!running) {
			if (!want)
				return;
			reset();
			running = true;
			amtNow = clamp01(amount);
			comp = 1.f / (1.f + 1.5f * amtNow);  // a first guess, until the measure has heard the sound
		}
		const float inv = scale > 0.f ? 1.f / scale : 0.2f;
		// The follower: the sound's own level, 0..1 of the full scale.
		const float lvl = 0.5f * (std::fabs(l) + std::fabs(r)) * inv;
		follow += (lvl > follow ? kFollowUp : kFollowDn) * (lvl - follow);
		const float target = clamp01(amount + envAmt * (follow > 1.f ? 1.f : follow));
		amtNow += kAmt * (target - amtNow);
		const float in[2] = {l, r};
		float out[2];
		for (int c = 0; c < 2; c++)
			out[c] = f[c].process(in[c] * 5.f * inv, amtNow, symmetry, sr) * 0.2f * scale;
		// The level: the RMS of the out brought to the RMS of the in (both while it plays).
		eIn += kRms * (0.5 * (static_cast<double>(in[0]) * in[0] + static_cast<double>(in[1]) * in[1]) - eIn);
		eOut += kRms * (0.5 * (static_cast<double>(out[0]) * out[0] + static_cast<double>(out[1]) * out[1]) - eOut);
		float want_c = 1.f;
		if (eOut > 1e-12 && eIn > 1e-12) {
			want_c = static_cast<float>(std::sqrt(eIn / eOut));
			const float most = quick ? 3.f : 1.5f;
			want_c = want_c < 0.25f ? 0.25f : (want_c > most ? most : want_c);
		}
		float kComp = kRms * 4.f;
		if (quick && lvl > 0.003f && static_cast<float>(heard) < 0.06f * sr) {
			heard++;
			kComp = 1.f / (0.003f * sr);
		}
		comp += kComp * (want_c - comp);
		const float g = comp * (1.f - 0.16f * amtNow);  // -1.5 dB at FOLD 1: a brighter sound at the same RMS
		// The fade between the dry sound and the folded one.
		xf += want ? kXf : -kXf;
		if (xf >= 1.f)
			xf = 1.f;
		const float w = xf <= 0.f ? 0.f : xf;
		l = in[0] + w * (g * out[0] - in[0]);
		r = in[1] + w * (g * out[1] - in[1]);
		if (!want && xf <= 0.f)
			reset();  // back to the dry sound: the stage stops
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = in[0];
			r = in[1];
			reset();
		}
	}
};

}  // namespace drive
}  // namespace core
