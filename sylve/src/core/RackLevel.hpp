#pragma once
// (2026-11-18, lot FIX2, agent core) The level of the rack without ECORCE.
//
// The re-analysis (REANALYSE/sortie, section C): the machines' gains (RACINE +6,
// CANOPEE -5, ROSEE +5, CHANT -2, BRUME -4) balanced the rack without raising
// it: Push Core alone came out at -15.9 (techno), -14.3 (psy), -20.0 (ambient)
// LUFS, 6 to 9 dB under a finished track; only ECORCE brought it up.
//
// Core's master now gives the rack kRackMakeupDb more when no ECORCE masters
// it (the post place of core::MasterInsert empty): -11.9 / -10.3 / -16 LUFS
// with the house's machines, the MASTER+ CEILING (-1 dBTP, on in a new Core)
// taking the crests that now pass it. With an ECORCE in the post place nothing
// changes: it was set for Core's level of before (its INPUT, DRIVE and
// TARGET), it gets it. The makeup glides (50 ms) when ECORCE comes or goes.
// (lot 0812) An ECORCE on BYPASS (every stage out) passes the sound through:
// the makeup stays (MasterInsert::postMasters; it cut 4 dB from the rack).
// A patch of before has its CEILING off (not in the path at all): there the
// makeup never takes a crest over 9 V (a peak follower lowers it, instant
// down, 2 s back up; never under 0 dB: at worst the sound of before).
// Rack-free (tests/test_fix2_core.cpp).
#include <cmath>

namespace core {

constexpr float kRackMakeupDb = 4.f;

struct RackMakeup {
	float gain = 1.f;      // the makeup now (gliding)
	float peakEnv = 0.f;   // the crests, for a CEILING off
	float glideCoef = 0.f, releaseCoef = 0.f, sr = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		glideCoef = 1.f - std::exp(-1.f / (0.05f * sr));
		releaseCoef = std::exp(-1.f / (2.f * sr));
	}
	/// Core's master (after its fader and its inserts, before the CEILING).
	/// `ecorce`: an ECORCE in the post place; `ceilingOn`: MASTER+ CEILING on.
	void process(float& l, float& r, bool ecorce, bool ceilingOn, float rate) {
		if (rate != sr)
			setSampleRate(rate);
		static const float kMakeup = std::pow(10.f, kRackMakeupDb / 20.f);
		float want = ecorce ? 1.f : kMakeup;
		gain += glideCoef * (want - gain);
		float g = gain;
		if (!ceilingOn) {
			float a = std::fabs(l) > std::fabs(r) ? std::fabs(l) : std::fabs(r);
			peakEnv = a > peakEnv ? a : peakEnv * releaseCoef;
			if (peakEnv * g > 9.f)
				g = peakEnv > 9.f ? 1.f : 9.f / peakEnv;
			if (g < 1.f)
				g = 1.f;
		}
		l *= g;
		r *= g;
	}
};

}  // namespace core
