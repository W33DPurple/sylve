#pragma once
// (2026-11-18, lot SONS4, agent effets) TREMOLO: the level moved by an LFO,
// on Push Core's tempo or free.
//   RATE    FREE (SPEED in Hz), or a note of Core's tempo: 1/32 .. 1 BAR
//           (straight, triplets, dotted), the phase read from Core's clock, so
//           that the dips land on the beat;
//   SPEED   FREE's rate, 0.1 .. 20 Hz;
//   DEPTH   how deep the dips go (100 % = to silence);
//   SHAPE   SINE, TRI, SQUARE (softened by SMOOTH: no click), RAMP UP, RAMP DN;
//   MODE    TREMOLO (both sides), PAN (the sound goes from side to side, at
//           equal power: the auto-pan), HARMONIC (the Fender "harmonic
//           vibrato": under 700 Hz and over it in opposition, through a
//           Linkwitz-Riley crossover that adds up flat);
//   STEREO  TREMOLO: the right side's LFO late, 0 .. 180 degrees (at 180 the
//           tremolo becomes a pan that keeps both sides sounding);
//   PHASE   where the dips sit in the beat (0 .. 1 of a cycle);
//   SMOOTH  a lag on the gain (0.2 .. 20 ms): SQUARE goes from a hard chop to
//           a round pulse.
// Loudness: what a tremolo takes away on average is given back halfway (the
// level drops by half the decibels a plain tremolo would), and nothing goes
// louder than the input by more than 3 dB.
#include "Kit4.hpp"

namespace sons4 {

enum TremKnob { TR_RATE, TR_SPEED, TR_DEPTH, TR_SHAPE, TR_MODE, TR_STEREO, TR_PHASE, TR_SMOOTH, kTremKnobs };
constexpr int kTremRates = 11;
constexpr const char* kLabelsTremRate[kTremRates] = {"FREE", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/2", "1 BAR"};
constexpr float kTremBeats[kTremRates] = {0.f, 0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 2.f / 3.f, 1.f, 2.f, 4.f};
constexpr int kTremShapes = 5;
constexpr const char* kLabelsTremShape[kTremShapes] = {"SINE", "TRI", "SQUARE", "RAMP UP", "RAMP DN"};
constexpr int kTremModes = 3;
constexpr const char* kLabelsTremMode[kTremModes] = {"TREMOLO", "PAN", "HARMONIC"};

struct Tremolo {
	float sr = 48000.f;
	double freePhase = 0.0;
	float gl = 1.f, gr = 1.f, gh = 1.f;  // the smoothed gains (gh: HARMONIC's highs)
	Split2 split[2];

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		split[0].at = split[1].at = -1.f;
		reset();
	}
	void reset() {
		freePhase = 0.0;
		gl = gr = gh = 1.f;
		split[0].reset();
		split[1].reset();
	}
	/// The LFO, 0..1 (1 = full level), at phase `p` (0..1).
	static float shape(int sh, float p) {
		switch (sh) {
			case 1: return p < 0.5f ? 2.f * p : 2.f - 2.f * p;
			case 2: return p < 0.5f ? 1.f : 0.f;
			case 3: return p;
			case 4: return 1.f - p;
			default: return 0.5f + 0.5f * std::cos(kTwoPi * p);
		}
	}
	void process(float& l, float& r, const float* q, bool mono, const Ctx& c) {
		const int rate = pos(q[TR_RATE], kTremRates);
		float ph;
		if (rate == 0) {
			freePhase += static_cast<double>(expMap(q[TR_SPEED], 0.1f, 20.f)) / sr;
			freePhase -= std::floor(freePhase);
			ph = static_cast<float>(freePhase);
		}
		else {
			double p = c.beats / kTremBeats[rate];
			ph = static_cast<float>(p - std::floor(p));
		}
		ph += clamp01(q[TR_PHASE]);
		ph -= std::floor(ph);
		const float depth = clamp01(q[TR_DEPTH]);
		const int sh = pos(q[TR_SHAPE], kTremShapes), mode = pos(q[TR_MODE], kTremModes);
		const float a = lag(0.0002f + 0.02f * clamp01(q[TR_SMOOTH]) * clamp01(q[TR_SMOOTH]), sr);
		// Half of what the plain tremolo takes away on average comes back.
		const float mean = 1.f - 0.5f * depth;
		const float comp = std::min(1.4125f, 1.f / std::sqrt(std::max(mean, 0.05f)));
		float x = shape(sh, ph);
		if (mode == 1) {
			// PAN: equal power, the centre at x = 0.5.
			float th = 0.25f * kPi * (1.f + depth * (2.f * x - 1.f));
			float tl = 1.41421356f * std::cos(th), tr = 1.41421356f * std::sin(th);
			gl += a * (tl - gl);
			gr += a * (tr - gr);
			if (mono) {
				float m = l;
				l = m * gl;
				r = m * gr;
			}
			else {
				l *= gl;
				r *= gr;
			}
			l = knee12(l);
			r = knee12(r);
			return;
		}
		float pr = ph + 0.5f * clamp01(q[TR_STEREO]);
		pr -= std::floor(pr);
		float xr = mode == 2 ? x : shape(sh, pr);
		float tl = (1.f - depth + depth * x) * comp, tr = (1.f - depth + depth * xr) * comp;
		gl += a * (tl - gl);
		gr += a * (tr - gr);
		if (mode == 2) {
			// HARMONIC: the lows on the LFO, the highs against it.
			split[0].set(700.f, sr);
			split[1].set(700.f, sr);
			float inv = (1.f - depth + depth * (1.f - x)) * comp;
			gh += a * (inv - gh);
			float lo, hi;
			split[0].process(l, lo, hi);
			float yl = lo * gl + hi * gh;
			if (mono) {
				l = r = knee12(yl);
				return;
			}
			split[1].process(r, lo, hi);
			float yr = lo * gl + hi * gh;
			l = knee12(yl);
			r = knee12(yr);
			return;
		}
		float m = l;
		l = knee12(m * gl);
		r = knee12((mono ? m : r) * gr);
	}
};

}  // namespace sons4
