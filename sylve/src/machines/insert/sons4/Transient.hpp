#pragma once
// (2026-11-18, lot SONS4, agent effets) TRANSIENT: a transient shaper. Four
// followers of the level (both sides linked, so the image stays put):
//   attack  a fast one (0.3 .. 3 ms to rise) against a slow one (10 .. 60 ms
//           to rise), the same fall: the fast one is above the slow one only
//           while a sound starts; their ratio, in decibels, is the attack;
//   sustain a long fall (150 .. 600 ms) against a short one (15 .. 60 ms), the
//           same quick rise: the long one is above while a sound dies away.
// ATTACK and SUSTAIN (-100 .. +100 %) turn those into a gain (+/-18 dB at
// most), so the effect does not depend on the level of what comes in: a
// snare claps harder or softer, a kick gets shorter, a bass hollows out.
// SPEED: the times above, from the slowest to the fastest. OUTPUT: +/-12 dB.
// CLIP: a soft clip at the end (an attack raised past 8 V is rounded).
// What the shaping adds in power is taken back out (the level after it
// against the level before, over 1.5 s, -12..+12 dB): the hits change shape, the loudness stays.
// No look-ahead: no latency.
#include "Kit4.hpp"

namespace sons4 {

enum TransKnob { TS_ATTACK, TS_SUSTAIN, TS_SPEED, TS_OUTPUT, TS_CLIP, kTransKnobs };

struct Transient {
	float sr = 48000.f;
	float fast = 0.f, slow = 0.f, longE = 0.f, shortE = 0.f, gainDb = 0.f;
	float speedFor = -1.f, pin = 0.f, pout = 0.f, comp = 1.f, aMean = 0.f;
	float aFastUp = 0.f, aSlowUp = 0.f, aFall = 0.f, aUp = 0.f, aLong = 0.f, aShort = 0.f, aGain = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		speedFor = -1.f;
		aGain = lag(0.0007f, sr);
		aMean = lag(1.5f, sr);
		reset();
	}
	void reset() { fast = slow = longE = shortE = gainDb = pin = pout = 0.f;
		comp = 1.f;
	}
	void times(float speed) {
		if (speed == speedFor)
			return;
		speedFor = speed;
		float s = 1.f - clamp01(speed);  // 0 = the fastest
		aFastUp = lag(0.0003f + 0.0027f * s, sr);
		aSlowUp = lag(0.010f + 0.050f * s, sr);
		aFall = lag(0.060f + 0.140f * s, sr);
		aUp = lag(0.0005f, sr);
		aLong = lag(0.150f + 0.450f * s, sr);
		aShort = lag(0.015f + 0.045f * s, sr);
	}
	void process(float& l, float& r, const float* q, bool mono) {
		times(q[TS_SPEED]);
		float x = mono ? std::fabs(l) : std::max(std::fabs(l), std::fabs(r));
		fast += (x > fast ? aFastUp : aFall) * (x - fast);
		slow += (x > slow ? aSlowUp : aFall) * (x - slow);
		longE += (x > longE ? aUp : aLong) * (x - longE);
		shortE += (x > shortE ? aUp : aShort) * (x - shortE);
		const float floor = 1e-4f;  // -94 dB of 5 V: nothing is lifted from silence
		float att = fast > floor ? gainToDb((fast + floor) / (slow + floor)) : 0.f;
		float sus = longE > floor ? gainToDb((longE + floor) / (shortE + floor)) : 0.f;
		att = clampf(att, 0.f, 24.f);
		sus = clampf(sus, 0.f, 24.f);
		float want = 1.5f * bip(q[TS_ATTACK]) * att + 1.2f * bip(q[TS_SUSTAIN]) * sus;
		want = clampf(want, -18.f, 18.f);
		gainDb += aGain * (want - gainDb);
		float g = dbToGain(gainDb);
		float yl = l * g, yr = (mono ? l : r) * g;
		float a = mono ? l : 0.5f * (l + r), b = a * g;
		pin += aMean * (a * a - pin);
		pout += aMean * (b * b - pout);
		if (pin > 1e-6f)
			comp += aMean * 4.f * (clampf(std::sqrt((pin + 1e-9f) / (pout + 1e-9f)), 0.25f, 4.f) - comp);
		// (FIX2, re-analysis: at its defaults it doubled the crests, 5 V -> 10.4 V)
		// The shaping lifts a sound 3 dB over what came at most: an attack stands
		// out of its sustain (the sustain goes down with the loudness taken back),
		// not out of Rack's range.
		float shaped = g * comp;
		float o = (shaped > 1.4125f ? comp * 1.4125f / shaped : comp) * dbToGain(12.f * bip(q[TS_OUTPUT]));
		yl *= o;
		yr *= o;
		if (q[TS_CLIP] > 0.5f) {
			yl = 8.f * std::tanh(yl * 0.125f);
			yr = 8.f * std::tanh(yr * 0.125f);
		}
		l = knee12(yl);
		r = knee12(yr);
	}
};

}  // namespace sons4
