#pragma once
// (2026-11-18, lot SONS4, agent effets) MULTIBAND: a compressor in three
// bands, downwards and upwards (the "OTT" of future bass and EDM, and the
// multiband of a master). The same object is the insert MULTIBAND and the
// optional stage MULTI of ECORCE (between its GLUE and its LIMIT).
//   split   Linkwitz-Riley, 24 dB an octave, at LO X (60 .. 600 Hz) and HI X
//           (1 .. 8 kHz): the three bands add up flat (Kit4.hpp's Split3, the
//           interface of the SONS3 multiband drive's crossover: the same laws
//           mbLoHz / mbHiHz);
//   detect  in each band, the louder side (the image stays put), a peak
//           follower; the low band slower (10 / 150 ms), the mid (5 / 100 ms),
//           the high faster (2 / 60 ms), all scaled by TIME (x0.25 .. x4);
//   down    over -16 dB (of 5 V), a ratio up to 8:1 (6 dB of soft knee);
//   up      under -34 dB, a ratio up to 1:4 (at most +18 dB), faded out
//           between -56 and -66 dB: silence and a tail's last breath are not
//           lifted, the insert falls silent with the sound;
//   DEPTH   how much of both (0 = a flat crossover), with a make-up that
//           keeps a mix near its level;
//   STYLE   -100 % = downwards only, 0 = both (OTT), +100 % = upwards only;
//   LOW, MID, HIGH  each band's level after it, +/-12 dB.
// No look-ahead: no latency. The output stays under 12 V (knee).
#include "Kit4.hpp"

namespace sons4 {

enum MbcKnob { MC_DEPTH, MC_TIME, MC_STYLE, MC_LOX, MC_HIX, MC_LOW, MC_MID, MC_HIGH, kMbcKnobs };
/// The crossovers' laws: those of the SONS3 multiband drive (mbLoHz, mbHiHz).
inline float mbcLoHz(float v) { return 60.f * std::pow(10.f, clamp01(v)); }
inline float mbcHiHz(float v) { return 1000.f * std::pow(8.f, clamp01(v)); }

struct Multiband {
	float sr = 48000.f;
	Split3 split[2];
	float env[3] = {0.f, 0.f, 0.f};
	float grDb[3] = {0.f, 0.f, 0.f};  // what each band does now (dB, + = lifted), a readout
	float timeFor = -1.f;
	float aUp[3] = {}, aDown[3] = {};
	// (FIX2, re-analysis: the insert at the top was +12.7 dB over the sound and on
	// its 12 V knee two thirds of the time) `guarded` (the insert sets it; ECORCE's
	// MULTI not): once the output passes 2 V RMS, no more than 6 dB over what comes
	// in (powers over 0.4 s, down in 0.15 s, back in 1.5 s), before the knee.
	bool guarded = false;
	// (corr2 console, A7) The bands added back without their gains: the sound in
	// through the same crossover (an all-pass). The insert's dry side under MIX
	// is this, in phase with the bands (MIX 50 % hollowed 3 kHz by -15.6 dB).
	float apL = 0.f, apR = 0.f;
	float gIn = 0.f, gOut = 0.f, gGain = 1.f, aG = 0.f, aGDown = 0.f, aGUp = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		split[0].loFor = split[0].hiFor = split[1].loFor = split[1].hiFor = -1.f;
		timeFor = -1.f;
		aG = lag(0.4f, sr);
		aGDown = lag(0.15f, sr);
		aGUp = lag(1.5f, sr);
		reset();
	}
	void reset() {
		split[0].reset();
		split[1].reset();
		for (int b = 0; b < 3; b++)
			env[b] = grDb[b] = 0.f;
		gIn = gOut = 0.f;
		gGain = 1.f;
	}
	void times(float t) {
		if (t == timeFor)
			return;
		timeFor = t;
		float k = std::pow(4.f, 2.f * clamp01(t) - 1.f);
		const float att[3] = {0.010f, 0.005f, 0.002f}, rel[3] = {0.150f, 0.100f, 0.060f};
		for (int b = 0; b < 3; b++) {
			aUp[b] = lag(att[b] * k, sr);
			aDown[b] = lag(rel[b] * k, sr);
		}
	}
	/// The gain (dB) of a band at level `lvl` (dB of 5 V).
	static float curve(float lvl, float down, float up) {
		float g = 0.f;
		const float td = -16.f, kneeW = 6.f;
		float rd = 1.f + 7.f * down;
		float over = lvl - td;
		if (over > kneeW * 0.5f)
			g -= over * (1.f - 1.f / rd);
		else if (over > -kneeW * 0.5f) {
			float u = over + kneeW * 0.5f;
			g -= (1.f - 1.f / rd) * u * u / (2.f * kneeW);
		}
		const float tu = -34.f;
		if (up > 0.f && lvl < tu) {
			float ru = 1.f + 3.f * up;
			float lift = std::min(18.f, (tu - lvl) * (1.f - 1.f / ru));
			float fade = clampf((lvl + 66.f) / 10.f, 0.f, 1.f);
			g += lift * fade;
		}
		return g;
	}
	void process(float& l, float& r, const float* q, bool mono) {
		const float inL = l, inR = mono ? l : r;
		times(q[MC_TIME]);
		float lo = mbcLoHz(q[MC_LOX]), hi = mbcHiHz(q[MC_HIX]);
		split[0].set(lo, hi, sr);
		if (!mono)
			split[1].set(lo, hi, sr);
		float b0[3], b1[3];
		split[0].process(l, b0[0], b0[1], b0[2]);
		if (mono)
			for (int b = 0; b < 3; b++)
				b1[b] = b0[b];
		else
			split[1].process(r, b1[0], b1[1], b1[2]);
		apL = b0[0] + b0[1] + b0[2];  // (corr2 console, A7)
		apR = b1[0] + b1[1] + b1[2];
		const float depth = clamp01(q[MC_DEPTH]);
		const float style = bip(q[MC_STYLE]);
		const float down = std::min(1.f, 1.f - style), up = std::min(1.f, 1.f + style);
		const float makeup = depth * (2.f + 3.f * down);
		const float bandDb[3] = {12.f * bip(q[MC_LOW]), 12.f * bip(q[MC_MID]), 12.f * bip(q[MC_HIGH])};
		float yl = 0.f, yr = 0.f;
		for (int b = 0; b < 3; b++) {
			float x = std::max(std::fabs(b0[b]), std::fabs(b1[b]));
			env[b] += (x > env[b] ? aUp[b] : aDown[b]) * (x - env[b]);
			float lvl = gainToDb(env[b] * 0.2f + 1e-7f);
			float g = depth > 0.f ? depth * curve(lvl, down, up) : 0.f;
			grDb[b] = g;
			float gain = dbToGain(g + makeup + bandDb[b]);
			yl += b0[b] * gain;
			yr += b1[b] * gain;
		}
		if (mono)
			yr = yl;
		if (guarded) {
			gIn += aG * (0.5f * (inL * inL + inR * inR) - gIn);
			gOut += aG * (0.5f * (yl * yl + yr * yr) - gOut);
			if (gIn > 1e-6f) {
				// (a quiet sound may still be lifted its 18 dB: held only once the
				// output passes 2 V RMS, -14 dBFS)
				float want = std::min(1.f, std::max(2.f * std::sqrt(gIn), 2.f) / std::sqrt(gOut + 1e-12f));
				gGain += (want < gGain ? aGDown : aGUp) * (want - gGain);
			}
			yl *= gGain;
			yr *= gGain;
		}
		l = knee12(yl);
		r = knee12(yr);
	}
};

}  // namespace sons4
