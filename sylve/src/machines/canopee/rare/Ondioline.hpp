#pragma once
// (2026-12-25, lot 2412 moteurs 3) ONDIO: the Ondioline of Georges Jenny. Documented by
// his own manual (ref/moteurs/ondioline/SOURCES.md): a multivibrator gives a narrow pulse,
// or a wave of odd harmonics (switch B); C blunts the pulse with a low pass, F thins it
// with a small capacitor; the coils G and H, tuned by capacitors, ring at the formants,
// little damped for an oboe, much for the brass; A leaves the drive of the pentode in;
// from 1956 sub-octaves from Eccles-Jordan dividers. The Clavioline (a square, two
// filters, an amplifier that distorts) is within its settings. Est.: every frequency, the
// second coil at 2.3 times the first, the width of the pulse, the share of the bare pulse.
#include "Common.hpp"

namespace rare {

struct Ondioline {
	enum { PULSE, BLUNT, THIN, COIL, DAMP, SUB, GRIT };
	float ph = 0.f, inc = 0.005f, w = 0.1f, sub = 0.f, drive = 1.f, back = 1.f, k = 0.2f, g[2] = {0.1f, 0.1f}, ring = 1.f, bare = 0.3f, level = 1.f;
	bool hi = true;
	int div = 0;
	core::mot::Edge edge;
	core::mot::Svf coil[2];
	Pole blunt, thin, dc, dc2;  // (mot5 son) dc2: a narrow pulse against GRIT's wall came out off the middle, 0.6 V
	void reset() {
		ph = 0.f;
		hi = true;
		div = 0;
		edge.reset();
		coil[0].reset(), coil[1].reset();
		blunt.y = thin.y = dc.y = dc2.y = 0.f;
	}
	void slow(const In& in) {
		inc = clamp(in.inc, 0.f, 0.4f);
		w = clamp(0.06f + 0.44f * in.q[PULSE], 0.04f, 0.5f);
		level = 0.55f / std::sqrt(4.f * w * (1.f - w));  // a narrow pulse as loud as a wide one
		sub = 0.9f * in.q[SUB];
		drive = core::mot::exp2(5.f * in.q[GRIT]);
		back = 0.75f / core::mot::sat(0.75f * drive) * (1.f - 0.45f * in.q[GRIT]);
		blunt.set(14000.f * core::mot::exp2(-5.6f * in.q[BLUNT]), in.sr);
		thin.set(20.f * core::mot::exp2(7.6f * in.q[THIN]), in.sr);
		dc.set(12.f, in.sr);
		dc2.set(12.f, in.sr);
		const float hz = 280.f * core::mot::exp2(3.6f * clamp01(in.q[COIL] + 0.35f * in.lfo));
		g[0] = core::mot::warp(hz, in.sr);
		g[1] = core::mot::warp(2.3f * hz, in.sr);
		k = 0.09f * core::mot::exp2(4.2f * in.q[DAMP]);
		ring = std::sqrt(k) * 1.5f;
	}
	static float half(int d) { return (d & 1 ? 0.6f : -0.6f) + (d & 2 ? 0.4f : -0.4f); }
	float next() {
		ph += inc;
		if (hi && ph >= w) {
			hi = false;
			edge.step(-2.f * level, clamp01((ph - w) / inc));
		}
		if (ph >= 1.f) {
			ph -= 1.f;
			const float x = ph / inc;
			if (!hi)
				edge.step(2.f * level, x);
			hi = true;
			const int d = (div + 1) & 3;
			edge.step(sub * (half(d) - half(div)), x);
			div = d;
		}
		float y = edge.out((hi ? level : -level) + sub * half(div));
		y -= dc.lp(y);
		y = blunt.lp(y);
		y -= thin.lp(y);
		y = back * core::mot::sat(drive * y);
		y -= dc2.lp(y);
		coil[0].step(y, g[0], k);
		coil[1].step(y, g[1], k);
		return 0.35f * y + ring * (coil[0].bp + 0.6f * coil[1].bp);
	}
};

}  // namespace rare
