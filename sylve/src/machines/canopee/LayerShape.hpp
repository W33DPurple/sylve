#pragma once
// (29/12) WHAT A LAYER OF CANOPEE (POLLEN, SOURCE) HAS WHATEVER ITS ENGINE: the envelope of its own
// filter, its drive, the rest of its fold. The settings and the envelope are core/SoundShape.hpp's, as
// on the other machines; here is what a layer keeps of them, and its drive at the level it came in with.
//
// The volume envelope of that list is not used: every engine has one of its own, a voice at a time
// (Host::addEnv gives the stages an engine lacks). FOLD, SYMM and F.ENV stay where they were
// (LayerSettings::fold...): Set::v of those three is never read.
//
// Free of <rack.hpp>, nothing allocated.
#include "../../core/SoundShape.hpp"

#include <cmath>

namespace canopee {

/// The settings of core::shape a layer has, in the order of the page.
constexpr int kLayerShape[] = {core::shape::SH_FAMT, core::shape::SH_FATK, core::shape::SH_FDEC, core::shape::SH_FSUS, core::shape::SH_FREL,
                               core::shape::SH_DRIVE, core::shape::SH_DTYPE, core::shape::SH_DPLACE, core::shape::SH_FVEL, core::shape::SH_FPLACE};
constexpr int kLayerShapes = static_cast<int>(sizeof(kLayerShape) / sizeof(kLayerShape[0]));
/// As a layer opens: nothing added; its fold before its filter, where it always was.
inline core::shape::Set layerShape() {
	core::shape::Set s;
	s.v[core::shape::SH_FPLACE] = 0.f;
	return s;
}
/// Does setting `i` differ from what a layer opens with (what a patch writes)?
inline bool layerShapeSet(const core::shape::Set& s, int i) { return s.v[i] != (i == core::shape::SH_FPLACE ? 0.f : core::shape::kDefs[i].def); }

/// The drive of a layer at one of its two places (core::shape::DriveAt), its level held as MeloFold holds
/// the fold's: a layer plays 10 to 20 dB under the full scale the curves are levelled for, and a clip there
/// would come out as much louder. The gain is the one a quiet sine asks for (the type and the amount alone:
/// it follows the knob at once), times what the sound itself showed in its loud parts: a tail keeps what a
/// drive does to it, and the next attack is not held down by it.
struct HeldDrive {
	core::shape::DriveAt at;
	double eIn = 0.0, eOut = 0.0, top = 0.0;
	float learnt = 1.f, guess = 1.f, guessAmt = -1.f, now = 1.f, amt = 0.f, sr = 0.f;
	int guessType = -1, count = 0;
	static constexpr int kEvery = 16;

	bool active(bool on) const { return at.active(on); }
	void reset() {
		at.reset();
		eIn = eOut = top = 0.0;
		learnt = guess = now = 1.f;
		guessAmt = -1.f;
		amt = 0.f;
		guessType = -1;
		count = 0;
	}
	/// What brings a sine at -14 dB back to its level.
	static float quietGain(int type, float amount) {
		constexpr int n = 16;
		constexpr float p = 0.2f;
		double sum = 0.0, sum2 = 0.0;
		for (int k = 0; k < n; k++) {
			const double y = core::drive::staticCurve(type, amount, p * std::sin(2.f * core::drive::kPi * (static_cast<float>(k) + 0.5f) / n));
			sum += y;
			sum2 += y * y;
		}
		const double mean = sum / n, rms = std::sqrt(std::fmax(sum2 / n - mean * mean, 1e-12)) * core::drive::compOf(type, amount);
		const float g = static_cast<float>(p * 0.70710678 / std::fmax(rms, 1e-6));
		return g < 0.01f ? 0.01f : (g > 4.f ? 4.f : g);
	}
	/// One stereo sample, in place (volts). Call only while active().
	void process(float& l, float& r, bool on, int type, float amount, float rate) {
		if (rate != sr)
			sr = rate > 1000.f ? rate : 48000.f;
		const bool from = at.in <= 0.f;
		if (from) {
			if (!on)
				return;
			reset();
			amt = amount;
		}
		const float inL = l, inR = r;
		at.process(l, r, on, type, amt, sr, 5.f);
		const double in = 0.02 * (static_cast<double>(inL) * inL + static_cast<double>(inR) * inR), out = 0.02 * (static_cast<double>(l) * l + static_cast<double>(r) * r);
		if (at.in >= 1.f && at.cross <= 0.f) {  // what is heard is the drive alone
			const double k = 1.0 / (0.1 * sr);
			eIn += k * (in - eIn);
			eOut += k * (out - eOut);
		}
		if (count <= 0) {
			count = kEvery;
			if (on) {  // the amount follows the knob (a lock, a cable) in about 5 ms
				amt += 0.07f * (amount - amt);
				if (std::fabs(amount - amt) < 1e-4f)
					amt = amount;
			}
			const int played = at.set[at.lead].type;
			if (played != guessType || amt != guessAmt) {
				guessType = played;
				guessAmt = amt;
				guess = quietGain(played, amt);
				if (from)
					now = guess;
			}
			const double fall = static_cast<double>(kEvery) / (8.0 * sr);
			top = std::fmax(eIn, top * (1.0 - fall));
			if (at.in >= 1.f && at.cross <= 0.f && eIn > 1e-7 && eIn > 0.15 * top && eOut > 1e-12) {
				float want = static_cast<float>(std::sqrt(eIn / eOut)) / guess;
				want = want < 0.1f ? 0.1f : (want > 8.f ? 8.f : want);
				learnt += static_cast<float>(kEvery) / (0.15f * sr) * (want - learnt);
			}
		}
		count--;
		float g = guess * learnt;
		g = (g < 0.01f ? 0.01f : (g > 2.f ? 2.f : g)) * (1.f - 0.16f * amt);  // -1.5 dB at the top: a brighter sound at the same level
		now += (g - now) / (0.005f * sr);
		const float w = 1.f + at.in * (now - 1.f);
		l *= w;
		r *= w;
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = std::isfinite(inL) ? inL : 0.f;
			r = std::isfinite(inR) ? inR : 0.f;
			reset();
		}
	}
};

/// What a layer holds of it while it plays (Layer::shape).
struct LayerShape {
	core::shape::Envs env;  // the filter's
	core::shape::Set play;  // the settings as they play (the locks, the cables), every 16 samples
	HeldDrive drive[2];     // before, after the filter
	core::drive::MeloFold foldAfter;
	float vel = 1.f;        // of the last note
	float amount = 0.f, level = 0.f;  // the envelope's reach (glided), where it is

	LayerShape() : play(layerShape()) {}
	/// A note: the envelope of the filter starts again from where it is.
	void strike(int velocity) {
		vel = velocity < 1 ? 0.f : (velocity > 127 ? 1.f : static_cast<float>(velocity) / 127.f);
		if (env.filt.on)
			env.filt.start(0, true);
	}
	/// Every `n` samples; `held`: a key of the layer is down.
	void step(bool held, float rate, int n) {
		typedef ownpoly::AddedEnv<1> E;
		const bool was = env.filt.on;
		env.set(play, true, rate, n);
		if (!env.filt.on)
			return;
		if (!was) {  // just turned on: it rises under a note held, waits for one otherwise
			env.filt.level[0] = level = 0.f;
			env.filt.stage[0] = held ? E::AE_RISE : E::AE_SHUT;
			env.filt.wait[0] = 0;
		}
		else if (!held && env.filt.stage[0] != E::AE_DOWN && env.filt.stage[0] != E::AE_SHUT)
			env.filt.stop(0);
	}
	/// Once a sample: what the envelope adds to the cutoff, in octaves.
	float octaves(float rate) {
		const float to = play.v[core::shape::SH_FAMT];
		if (to == 0.f && amount == 0.f)
			return 0.f;
		if (env.filt.on)
			level = env.filt.next(0);
		amount += (to - amount) / (0.005f * (rate > 1000.f ? rate : 48000.f));
		if (std::fabs(to - amount) < 1e-5f)
			amount = to;
		return core::shape::kFilterOctaves * amount * level;
	}
	/// Its drive at place `p` (0 before, 1 after the filter).
	void driven(int p, float& l, float& r, float rate) {
		const bool on = play.v[core::shape::SH_DRIVE] > 1e-4f && (play.v[core::shape::SH_DPLACE] >= 0.5f) == (p == 1);
		if (drive[p].active(on))
			drive[p].process(l, r, on, static_cast<int>(play.v[core::shape::SH_DTYPE]), play.v[core::shape::SH_DRIVE], rate);
	}
};

}  // namespace canopee
