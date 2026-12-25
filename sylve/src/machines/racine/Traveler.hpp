#pragma once
// RACINE and SPORE (2026-12-25, lot 2412 moteurs 4): TRAVELER, the Korg 700 / 700S
// (1973-74): the "Traveler", a low-pass and a high-pass on two sliders side by side,
// that carry a band along the spectrum, and two waves that beat on their own, CHORUS
// I and II. A whole voice: its filters are its own.
//
// Sources (ref/moteurs/korg700/SOURCES.md): the manual and the product pages of the
// miniKORG 700FS / 700Sm:
//   - triangle, square, sawtooth, CHORUS I (the overlap a pulse width modulation
//     makes), CHORUS II (the same, a faster LFO, stronger);
//   - Traveler: the upper lever the low-pass, the lower one the high-pass;
//   - the 700S: a second oscillator, the ring modulator, the noise.
// (est.): 12 dB an octave each and the resonance on both, the depth and speed of
// the choruses, the high-pass that cannot pass the low-pass (one knob, its distance),
// the pitch that slides up into the note, every gain.
#include "BasseParts.hpp"

namespace racine {

struct TravelerSource {
	basse::Osc a1, a2, b1, b2;
	basse::Noise noise;
	basse::Dc dc;
	float lfo = 0.f, bendNow = 0.f, bendC = 0.f, sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
		bendC = std::exp(-1.f / (0.045f * rate));
	}
	void clear() {
		a1.reset();
		a2.reset(0.5f);
		b1.reset(0.31f);
		b2.reset(0.81f);
		lfo = 0.f;
		noise.reset();
	}
	void reset() {
		clear();
		bendNow = 0.f;
		dc.reset();
	}
	void start(bool fixed) {
		bendNow = 1.f;
		if (fixed)
			clear();
	}
	/// Volts. `wave` 0..1 over TRI SQUARE SAW CHORUS I CHORUS II, `osc2` its level, `semis` its interval,
	/// `ring`, `hiss` 0..1, `bend` 0..1 = the octave under it the note comes from, `speed` 0..1 of the choruses.
	float process(float hz, float wave, float osc2, float semis, float ring, float hiss, float bend, float speed) {
		const float p = 4.f * basse::clamp01(wave);
		auto near = [p](float at) { return basse::clamp01(1.f - std::fabs(p - at)); };
		const float tri = 1.25f * near(0.f), squ = near(1.f), saw = near(2.f), c1 = near(3.f), c2 = near(4.f), cho = c1 + c2;
		if (bendNow > 1e-4f) {
			hz *= basse::exp2(-bend * bendNow);
			bendNow *= bendC;
		}
		// a chorus wave: the saw and itself turned over, slid by the LFO: a pulse whose width moves
		const float rate = (c2 > 0.5f * cho ? 5.2f : 0.9f) * basse::exp2(3.f * (speed - 0.35f)) / sr;
		lfo += rate;
		lfo -= std::floor(lfo);
		const float swing = 0.30f * c1 + 0.42f * c2, slide = 6.2831853f * swing * rate * basse::sine(lfo + 0.25f);
		auto one = [&](basse::Osc& x, basse::Osc& y, float inc, float side) {
			const float main = x.process(inc, saw + cho, tri, squ, 0.5f);
			return main - cho * y.process(inc + side * slide, 1.f, 0.f, 0.f, 0.5f);
		};
		const float inc = basse::clamp(hz / sr, 0.f, 0.45f), inc2 = basse::clamp(inc * basse::exp2((semis + 0.06f) / 12.f), 0.f, 0.45f);
		const float v1 = one(a1, a2, inc, 1.f), v2 = one(b1, b2, inc2, -1.f);
		float y = (v1 + osc2 * v2) / (1.f + 0.4f * osc2);
		if (ring > 0.001f)
			y += ring * (1.5f * v1 * v2 - 0.6f * y);
		y += 0.7f * hiss * hiss * noise.next();
		return dc.process(3.6f * y);
	}
};

/// The two filters in a row, each 12 dB, both singing.
struct TravelerFilter {
	float l1 = 0.f, l2 = 0.f, h1 = 0.f, h2 = 0.f, sr = 48000.f;
	basse::Twice twice;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		l1 = l2 = h1 = h2 = 0.f;
		twice.reset();
	}
	/// `hp` 0 the high-pass out of the way (nine octaves under) .. 1 on the low-pass.
	float process(float x, float hz, float reso, float hp) {
		const float u = 1.f - basse::clamp01(hp), low = basse::warp(hz, 2.f * sr);
		const float high = basse::warp(std::fmax(8.f, hz * basse::exp2(-9.f * u * std::sqrt(u))), 2.f * sr);
		const float r = basse::clamp01(reso), k = 1.45f - 1.40f * r * (1.5f - 0.5f * r), kh = 1.45f - 1.15f * r;
		const float lift = 1.f + 0.9f * hp * hp * (1.f - 0.5f * r);  // a narrow band weighs less
		const float y = twice.run(x, [&](float v) {
			auto step = [](float in, float g, float q, float& s1, float& s2, bool top) {
				const float h = (in - (q + g) * s1 - s2) / (1.f + g * (q + g)), b = g * h + s1, l = g * b + s2;
				s1 = 7.f * basse::sat((g * h + b) * (1.f / 7.f));
				s2 = basse::clamp(g * b + l, -30.f, 30.f);
				return top ? h : l;
			};
			v = 9.f * basse::sat(v * (1.f / 9.f));
			return step(step(v, high, kh, h1, h2, true), low, k, l1, l2, false);
		});
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		return lift * y;
	}
};

}  // namespace racine
