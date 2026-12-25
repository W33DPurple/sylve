#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): SUB 37, the Moog Sub 37 (2014).
// What MOOG (the Minimoog of the house) has not: the wave as a knob, the hard
// sync, a square sub, the ladder in 6, 12, 18 or 24 dB, MULTIDRIVE, the mixer fed
// back into itself. A whole voice: its filter is its own.
//
// Sources (ref/moteurs/sub37/SOURCES.md):
//   [S] Sound On Sound, "Moog Sub 37": two oscillators from triangle to sawtooth to
//       square to pulse without a step; the sub a square an octave under osc 1; osc 2
//       7 semitones either way; the reset at each key; the mixer that overdrives the
//       filter past the middle; Feedback = the mixer's output into its own input;
//       Multidrive = two distortions, one before the filter, one after; four
//       slopes, all of them sing.
//   [M] Moog, "Subsequent 25 User's Manual" (the same family of circuits): MultiDrive
//       from "asymmetrical, tube-like warmth to aggressive hard clipping", an OTA
//       stage then a FET stage; it sings above 7 of 10; the slope is chosen by the
//       number of poles.
// The two disagree on where the stages stand: [S]'s place is kept (one each side),
// [M]'s characters. (est.): the gains, the bias, the feedback's band and its delay
// of a sample.
#include "BasseParts.hpp"

namespace racine {

struct Sub37Source {
	basse::Osc a, b, sub;
	basse::Dc dc, loopDc;
	float sr = 48000.f, loop = 0.f, loopLp = 0.f;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
		loopDc.setSampleRate(rate);
	}
	void reset() {
		a.reset();
		b.reset();
		sub.reset();
		dc.reset();
		loopDc.reset();
		loop = loopLp = 0.f;
	}
	void start(bool fixed) {
		if (fixed) {
			a.reset();
			b.reset();
			sub.reset();
		}
	}
	/// The wave knob [S]: 0 triangle, 1/3 sawtooth, 2/3 square, 1 a narrow pulse.
	static float osc(basse::Osc& o, float inc, float wave, bool sync, float syncX) {
		const float p = 3.f * basse::clamp01(wave);
		if (p < 1.f)
			return o.process(inc, p, 1.f - p, 0.f, 0.5f, sync, syncX);
		if (p < 2.f)
			return o.process(inc, 2.f - p, 0.f, 0.75f * (1.f - p), 0.5f, sync, syncX);  // turned over: it adds to the saw
		return o.process(inc, 0.f, 0.f, -0.75f, 0.5f - 0.44f * (p - 2.f), sync, syncX);
	}
	/// Volts. `detune` semitones, `subLvl` and `feedback` 0..1.
	float process(float hz, float wave, float level2, float detune, bool sync, float subLvl, float feedback) {
		const float inc = basse::clamp(hz / sr, 0.f, 0.45f);
		float y = osc(a, inc, wave, false, 0.f);
		const float o2 = osc(b, inc * basse::exp2(detune / 12.f), wave, sync && a.wrapped, a.wrapX);
		y += level2 * o2;
		y += subLvl * sub.process(0.5f * inc, 0.f, 0.f, 1.f, 0.5f);
		y *= 3.6f / (1.f + 0.35f * level2 + 0.35f * subLvl);
		if (feedback > 0.001f) {
			loopLp += basse::clamp(6.2831853f * 5000.f / sr, 0.f, 0.9f) * (loop - loopLp);
			loop = 6.f * basse::sat((y + 1.5f * feedback * loopDc.process(loopLp)) / 6.f);
			y = loop / (1.f + 0.45f * feedback);
		}
		else
			loop = y;
		return dc.process(y);
	}
};

struct Sub37Filter {
	basse::Ladder ladder;
	basse::Twice twice;
	basse::Dc dc;
	float sr = 48000.f, tap[4] = {}, glide = 0.005f;
	bool primed = false;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
		dc.setSampleRate(rate);
	}
	void reset() {
		ladder.reset();
		twice.reset();
		dc.reset();
		primed = false;
	}
	/// `slope` 0..3 = 6, 12, 18, 24 dB; `multi` 0..1 the MultiDrive.
	float process(float x, float hz, float reso, int slope, float multi) {
		for (int i = 0; i < 4; i++)  // the slope without its click
			tap[i] += (primed ? glide : 1.f) * ((i == slope ? 1.f : 0.f) - tap[i]);
		primed = true;
		const float m = basse::clamp01(multi), g = basse::warp(hz, 2.f * sr), k = 5.6f * basse::clamp01(reso);
		const float pre = 1.f + 2.5f * m, post = basse::exp2(4.5f * m), bias = 0.35f * m, still = basse::sat(bias);
		const float hard = basse::clamp01(2.f * m - 0.8f), back = basse::exp2(-1.7f * m) / (1.f + 1.1f * m);
		float y = twice.run(x, [&](float v) {
			ladder.step(pre * v, g, k, 10.f);
			const float* t = ladder.y;
			float o = (tap[0] * t[1] + tap[1] * t[2] + tap[2] * t[3] + tap[3] * t[4]) * (1.f + 0.25f * k);
			if (m <= 0.001f)
				return o;
			o = post * o * (1.f / 9.f);
			const float ota = basse::sat(o + bias) - still;            // the OTA: one side sooner than the other
			const float fet = basse::clamp(1.6f * ota, -0.8f, 0.8f);   // the FET: flat
			return 9.f * back * (ota + hard * (fet - ota));
		});
		y = dc.process(y);
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		return y;
	}
};

}  // namespace racine
