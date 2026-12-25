#pragma once
// (2026-12-25, lot 2412 moteurs 3) FORMANT: the formant synthesis of the Yamaha FS1R,
// a voice of it. Documented (ref/moteurs/fs1r/SOURCES.md): operators whose output is a
// formant with a centre frequency, a width and a skirt, free of the pitch of the note;
// beside each a noise operator with the same centre; FM between the operators; a
// formant narrow enough is a sine. Est.: how the chip makes a formant (here a pair of
// harmonics crossfaded under a window of the note's period, the known "phase-aligned
// formant" way), four pairs instead of eight, every range.
//   VOWEL A E I O U   SIZE the formants together, +-1 octave   WIDTH, SKIRT
//   BREATH the noise operators   FM an operator an octave up, into the formants
//   SWEEP the envelope opens the formants
#include "Common.hpp"

namespace rare {

struct Formant {
	enum { VOWEL, SIZE, WIDTH, SKIRT, BREATH, FM, SWEEP };
	float ph = 0.f, inc = 0.005f, skirt = 0.f, breath = 0.f, fm = 0.f;
	float r[4] = {1.f, 1.f, 1.f, 1.f}, rTo[4] = {1.f, 1.f, 1.f, 1.f}, k2[4] = {}, amp[4] = {}, cur[4] = {};
	core::mot::Svf air[2];
	float gA[2] = {0.1f, 0.1f};
	Noise noise;
	bool fresh = true;
	void reset() {
		ph = 0.f;
		air[0].reset(), air[1].reset();
		fresh = true;
	}
	void slow(const In& in) {
		// The average formants of men, Peterson and Barney 1952 (F4 est.); levels est.
		static constexpr float kHz[5][4] = {{730, 1090, 2440, 3400}, {530, 1840, 2480, 3500}, {270, 2290, 3010, 3600}, {570, 840, 2410, 3300}, {300, 870, 2240, 3200}};
		static constexpr float kAmp[5][4] = {{1.f, 0.6f, 0.22f, 0.12f}, {1.f, 0.45f, 0.3f, 0.14f}, {1.f, 0.32f, 0.26f, 0.16f}, {1.f, 0.55f, 0.1f, 0.06f}, {1.f, 0.35f, 0.07f, 0.04f}};
		static constexpr float kBw[4] = {70.f, 95.f, 130.f, 180.f};
		inc = in.inc;
		const float v = clamp01(in.q[VOWEL] + 0.5f * in.lfo) * 4.f;
		const int a = v >= 4.f ? 3 : static_cast<int>(v);
		const float t = v - static_cast<float>(a), f0 = inc * in.sr;
		const float shift = core::mot::exp2(2.f * in.q[SIZE] - 1.f - 2.f * in.q[SWEEP] * (1.f - in.env));
		const float wide = 0.6f * core::mot::exp2(4.6f * in.q[WIDTH]);
		skirt = in.q[SKIRT];
		breath = in.q[BREATH] * in.q[BREATH];
		fm = 0.55f * in.q[FM] * in.q[FM];  // cycles
		for (int i = 0; i < 4; i++) {
			const float hz = kHz[a][i] * core::mot::exp2(t * std::log2(kHz[a + 1][i] / kHz[a][i])) * shift;
			rTo[i] = clamp(hz / f0, 1.f, 0.42f / inc);
			const float x = 0.85f * kBw[i] * wide / f0;
			k2[i] = x * x;
			// a narrow window is short: its level kept
			amp[i] = (kAmp[a][i] + t * (kAmp[a + 1][i] - kAmp[a][i])) * std::sqrt(1.f + 1.25f * x) * (hz > 0.45f * in.sr ? 0.f : 1.f);
			if (i == 1 || i == 2)
				gA[i - 1] = core::mot::warp(hz, in.sr);
			if (fresh)
				r[i] = rTo[i], cur[i] = amp[i];
		}
		fresh = false;
	}
	float next() {
		ph += inc;
		ph -= std::floor(ph);
		const float w = sine(0.5f * ph), w2 = w * w, m = fm > 0.f ? fm * sine(2.f * ph + 0.25f) : 0.f;
		float y = 0.f;
		for (int i = 0; i < 4; i++) {
			r[i] += 0.01f * (rTo[i] - r[i]);
			cur[i] += 0.01f * (amp[i] - cur[i]);
			const float n = std::floor(r[i]), p = r[i] - n;
			const float car = (1.f - p) * sine(n * ph + m + 0.25f) + p * sine((n + 1.f) * ph + m + 0.25f);
			// the window: a bell (its spectrum falls fast), or a Cauchy bump (wide skirts)
			const float z = k2[i] * w2;
			const float win = (1.f - skirt) * core::mot::exp2(-1.4427f * z) + skirt / (1.f + 3.f * z);
			y += (i & 1 ? -cur[i] : cur[i]) * win * car;
		}
		y *= 1.f - 0.6f * breath;
		if (breath > 1e-5f) {
			const float n = noise.next();
			for (int k = 0; k < 2; k++) {
				air[k].step(n, gA[k], 0.12f);
				y += breath * (k ? 0.35f : 0.6f) * air[k].bp;
			}
		}
		return y;
	}
};

}  // namespace rare
