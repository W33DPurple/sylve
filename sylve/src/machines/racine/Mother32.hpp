#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): MOTHER 32, the Moog Mother-32
// (2015): one VCO, white noise, a mixer, the ladder in LOW PASS or HI PASS, an LFO
// that runs up to the audio rates. A whole voice: its filter is its own.
//
// Sources (ref/moteurs/mother32/SOURCES.md):
//   [M] Moog, "Mother-32 User's Manual": saw or pulse, the two blended by MIX once
//       the PULSE output is patched into EXT. AUDIO (p. 11 of the text read);
//       MIX blends the VCO and the white noise; 24 dB low-pass that sings above
//       3 o'clock; 24 dB high-pass without resonance, "if the RESONANCE control is
//       turned up at all ... this will reintroduce bottom end"; the VCF output
//       patched into EXT. AUDIO makes MIX the high-pass' resonance, up to singing;
//       cutoff 20 Hz to 20 kHz; pulse width to 0 or 100 %.
//   [S] Sound On Sound, "Moog Mother-32": the LFO, triangle and square, 0.1 to 600 Hz.
// (est.): how deep the LFO goes (two octaves, 45 % of the width), the levels, the
// amount of bottom RESONANCE brings back in HI PASS, the bend of the ladder, the
// LFO that starts again with PhaseRst (the machine's LFO is free).
#include "BasseParts.hpp"

namespace racine {

struct Mother32Source {
	basse::Osc osc;
	basse::Noise noise;
	basse::Dc dc;
	float lfo = 0.f, sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	void reset() {
		osc.reset();
		noise.reset();
		dc.reset();
		lfo = 0.f;
	}
	void start(bool fixed) {
		if (fixed) {
			osc.reset();
			noise.reset();
			lfo = 0.f;
		}
	}
	static float lfoHz(float x) { return 0.1f * basse::exp2(12.55075f * basse::clamp01(x)); }  // [S] 0.1 .. 600 Hz
	/// Volts. `wave` 0 saw .. 1 pulse, `mix` 0 VCO .. 1 noise, `width` 0..1 = 50 to 4 %,
	/// `rate` 0..1, `toFrq` and `toPw` -1..1: up = the triangle, down = the square.
	float process(float hz, float wave, float mix, float width, float rate, float toFrq, float toPw) {
		lfo += basse::clamp(lfoHz(rate) / sr, 0.f, 0.45f);
		lfo -= std::floor(lfo);
		const float tri = basse::triangle(lfo + 0.25f), squ = lfo < 0.5f ? 1.f : -1.f;
		if (toFrq != 0.f)
			hz *= basse::exp2(2.f * toFrq * std::fabs(toFrq) * (toFrq > 0.f ? tri : -squ));
		float w = 0.5f - 0.46f * basse::clamp01(width);
		if (toPw != 0.f)
			w += 0.45f * toPw * (toPw > 0.f ? tri : -squ);
		wave = basse::clamp01(wave);
		mix = basse::clamp01(mix);
		const float o = osc.process(hz / sr, 1.f - wave, 0.f, -0.75f * wave, w);  // the pulse the way round that adds to the saw
		return dc.process(5.f * ((1.f - mix) * o + 0.8f * mix * noise.next()));
	}
};

struct Mother32Filter {
	basse::Ladder ladder;
	basse::Twice twice;
	float sr = 48000.f, last = 0.f, high = 0.f, glide = 0.005f;
	bool primed = false;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
	}
	void reset() {
		ladder.reset();
		twice.reset();
		last = high = 0.f;
		primed = false;
	}
	/// `mode` 0 LOW PASS, 1 HI PASS; `patch` 0..1 the VCF output patched back into the mixer.
	float process(float x, float hz, float reso, int mode, float patch) {
		high += (primed ? glide : 1.f) * ((mode ? 1.f : 0.f) - high);  // the switch without its click
		primed = true;
		const float g = basse::warp(hz, 2.f * sr), r = basse::clamp01(reso), k = 5.2f * r, fb = 1.15f * basse::clamp01(patch);
		const float y = twice.run(x, [&](float v) {
			ladder.step(v + fb * last, g, k * (1.f - 0.6f * high), 9.f);
			const float* t = ladder.y;
			const float lp = t[4] * (1.f + 0.25f * k), hp = t[0] - 4.f * t[1] + 6.f * t[2] - 4.f * t[3] + t[4] + 0.5f * r * t[4];
			const float o = lp + high * (hp - lp);
			last = 7.f * basse::sat(o / 7.f);
			return o;
		});
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		return y / (1.f + 0.5f * fb);
	}
};

}  // namespace racine
