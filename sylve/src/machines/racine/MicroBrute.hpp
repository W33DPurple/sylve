#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): MICROBRUTE, the Arturia MicroBrute
// (2013): one VCO whose three waves each have their own animator, an overtone locked
// to it, the Steiner-Parker filter, the BRUTE FACTOR. A whole voice.
//
// Source [M] (ref/moteurs/microbrute/SOURCES.md): Arturia, "MicroBrute, manuel de
// l'utilisateur", p. 33 to 36:
//   - ULTRASAW: two copies of the sawtooth, each shifted in phase by its own
//     modulation, one at a fixed 0.5 Hz;
//   - PULSE WIDTH from the square to 90 %;
//   - METALIZER: the triangle folded and folded again, wired to the envelope;
//   - OVERTONE: a signal made from the main oscillator, from the octave under it
//     to the fifth over it, passing from one to the other;
//   - the filter after Nyle Steiner: LP, BP, HP, NOTCH, 12 dB (BP 6 dB); it sings in
//     the last quarter, more widely with the Brute Factor;
//   - BRUTE FACTOR: the headphone output into the external input, a feedback: soft
//     when low, wild over 75 %.
// (est.): the second copy's speed and the depth of the shifts, the number of folds,
// the overtone as two squares locked at 1/2 and 3/2 of the note crossfaded, every gain.
#include "BasseParts.hpp"

namespace racine {

struct MicroBruteSource {
	basse::Osc saw, copy1, copy2, pulse, under, fifth;
	basse::Dc dc;
	float t = 0.f, m1 = 0.f, m2 = 0.f, sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	void clear() {
		saw.reset();
		copy1.reset(0.27f);
		copy2.reset(0.61f);
		pulse.reset();
		under.reset();
		fifth.reset();
		t = 0.f;
		m1 = m2 = 0.f;
	}
	void reset() {
		clear();
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			clear();
	}
	/// A triangle folded: straight up to 1, then back from each wall.
	static float fold(float x) {
		x = 0.25f * (x + 1.f);
		x -= std::floor(x);
		return x < 0.5f ? 4.f * x - 1.f : 3.f - 4.f * x;
	}
	/// Volts. `metal`, `ultra` 0..1; `mix` 0 the saw .. 0.5 the three .. 1 the triangle;
	/// `over` the overtone's level, `sub5` 0 the octave under .. 1 the fifth, `width` 0..1 = 50 to 90 %.
	float process(float hz, float metal, float ultra, float mix, float over, float sub5, float width) {
		const float inc = basse::clamp(hz / sr, 0.f, 0.45f);
		mix = basse::clamp01(mix);
		ultra = basse::clamp01(ultra);
		const float lSaw = basse::clamp01(2.f - 2.f * mix), lTri = basse::clamp01(2.f * mix), lSqu = 1.f - std::fabs(2.f * mix - 1.f);
		// the shifts: a phase that swings is a pitch that swings
		const float r1 = 0.5f / sr, r2 = 0.83f / sr;
		m1 += r1;
		m1 -= std::floor(m1);
		m2 += r2;
		m2 -= std::floor(m2);
		constexpr float kSwing = 6.2831853f * 0.32f;
		float y = 0.f;
		const float s0 = saw.process(inc, 1.f, 0.f, 0.f, 0.5f);
		const float s1 = copy1.process(inc + kSwing * r1 * basse::sine(m1 + 0.25f), 1.f, 0.f, 0.f, 0.5f);
		const float s2 = copy2.process(inc + kSwing * r2 * basse::sine(m2), 1.f, 0.f, 0.f, 0.5f);
		y += lSaw * (s0 + ultra * (s1 + s2)) / (1.f + 0.55f * ultra);
		y += 0.8f * lSqu * pulse.process(inc, 0.f, 0.f, -1.f, 0.5f - 0.4f * basse::clamp01(width));
		t += inc;
		t -= std::floor(t);
		// folds only as far as the note leaves room for them
		const float folds = 1.f + 6.f * basse::clamp01(metal) * basse::clamp01(1.6f - 10.f * inc);
		y += lTri * (1.f - 0.25f * basse::clamp01(metal)) * fold(folds * basse::triangle(t));
		if (over > 0.001f) {
			sub5 = basse::clamp01(sub5);
			y += over * ((1.f - sub5) * under.process(0.5f * inc, 0.f, 0.f, 1.f, 0.5f) + sub5 * fifth.process(1.5f * inc, 0.f, 0.f, 1.f, 0.5f));
		}
		else {  // they keep in step unheard
			under.process(0.5f * inc, 0.f, 0.f, 1.f, 0.5f);
			fifth.process(1.5f * inc, 0.f, 0.f, 1.f, 0.5f);
		}
		return dc.process(4.2f * y / (0.65f + 0.45f * (lSaw + lTri + lSqu) + 0.4f * over));
	}
};

struct MicroBruteFilter {
	float s1 = 0.f, s2 = 0.f, last = 0.f, sr = 48000.f, mix[4] = {}, glide = 0.005f;
	basse::Twice twice;
	basse::Dc dc;
	bool primed = false;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
		dc.setSampleRate(rate);
	}
	void reset() {
		s1 = s2 = last = 0.f;
		twice.reset();
		dc.reset();
		primed = false;
	}
	/// `mode` LP BP HP NOTCH, `brute` 0..1 the BRUTE FACTOR.
	float process(float x, float hz, float reso, int mode, float brute) {
		for (int i = 0; i < 4; i++)
			mix[i] += (primed ? glide : 1.f) * ((i == mode ? 1.f : 0.f) - mix[i]);
		primed = true;
		const float b = basse::clamp01(brute), g = basse::warp(hz, 2.f * sr), r = basse::clamp01(reso);
		const float k = 1.7f - 2.27f * r + 0.45f * r * r;  // under 0 past three quarters: it sings
		const float fb = 3.2f * b * b, head = 8.f - 3.f * b, pre = 1.f + 1.5f * b;
		float y = twice.run(x, [&](float v) {
			// the output into the input, turned over (est.: the sense of the loop is not documented)
			const float in = head * basse::sat((pre * v - fb * last) / head);
			const float h = (in - (k + g) * s1 - s2) / (1.f + g * (k + g));
			const float bp = g * h + s1, lp = g * bp + s2;
			s1 = 7.f * basse::sat((g * h + bp) * (1.f / 7.f));  // the diodes hold the band's swing
			s2 = basse::clamp(g * bp + lp, -30.f, 30.f);
			const float o = mix[0] * lp + mix[1] * bp + mix[2] * h + mix[3] * (lp + h);
			last = 6.f * basse::sat(o * (1.f / 6.f));
			return o;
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
