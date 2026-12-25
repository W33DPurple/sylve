#pragma once
// (lot 2512c, effets) CHAINSAW: the wall of the Swedish death metal of 1990; after the
// Boss HM-2 with everything up. FUZZ, RAT, SCREAM distort a sound and round it; here a
// curve with a hole in its middle between two hard stages, then two tall humps.
//
// Sources (ref/moteurs/hm2/SOURCES.md): several distortion stages, one of them a
// crossover; LOW a single filter at 80-90 Hz; COLOR MIX HIGH two peaks a third apart
// near 1 kHz, the "suspension bridge" of its curve; gyrators. (est.): the gains, the
// bells' widths, the slew, the top. TIGHT, GNASH: the house's.
#include "Common.hpp"

namespace ins28 {

struct ChainsawFx {
	float sr = 48000.f, g = 1.f, hole = 0.1f, slew = 0.5f, dcK = 0.f, trim = 1.f;
	int tick = 0;
	Knobs<6> k;
	struct Side {
		sons4::Biquad tight, body, low, hi1, hi2, top;
		housefx::Os4 os;
		OnePole dc;
		float z = 0.f;
	} s[2];
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dcK = poleOf(25.f, sr);
		slew = poleOf(9000.f, 4.f * sr);
		for (Side& a : s) {
			a.body.setGain(sons4::Biquad::PEAK, 1000.f, 0.7f, 6.f, sr);
			a.top.set(sons4::Biquad::LP, 5600.f, 0.8f, sr);
		}
		reset();
	}
	void reset() {
		for (Side& a : s) {
			for (sons4::Biquad* b : {&a.tight, &a.body, &a.low, &a.hi1, &a.hi2, &a.top})
				b->reset();
			a.os.reset();
			a.dc.z = a.z = 0.f;
		}
		tick = 0;
		k.reset();
	}
	static int latency() { return 6; }
	/// q: GAIN, LOW, HIGH, TIGHT, GNASH, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		k.run(q, sr);
		if (--tick <= 0) {
			tick = 32;
			g = sons4::dbToGain(14.f + 42.f * k[0]);
			hole = 0.004f + 0.7f * k[4] * k[4];
			const float lo = 34.f * (k[1] - 0.5f), hi = 34.f * (k[2] - 0.5f);
			for (Side& a : s) {
				a.tight.set(sons4::Biquad::HP, expMap(k[3], 30.f, 700.f), 0.7f, sr);
				a.low.setGain(sons4::Biquad::PEAK, 87.f, 1.1f, lo, sr);
				a.hi1.setGain(sons4::Biquad::PEAK, 960.f, 1.3f, 0.6f * hi, sr);
				a.hi2.setGain(sons4::Biquad::PEAK, 1280.f, 1.3f, 0.6f * hi, sr);
			}
			// The humps are paid for: the level stays about where it was.
			trim = sons4::dbToGain(-0.34f * std::max(lo, 0.f) - (hi > 0.f ? 0.5f : 0.1f) * hi + 1.f * k[4]);
		}
		float* io[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			if (c && mono) {
				r = l;
				break;
			}
			Side& a = s[c];
			float u[4];
			a.os.up(a.body.process(a.tight.process(0.2f * *io[c])), u);
			for (float& x : u) {
				const float v = g * x, one = v > 0.f ? v / (1.f + v) : v / (1.f - 0.7f * v);
				const float m = std::fabs(one), two = 5.f * one * m / (m + hole);
				a.z += slew * (two - a.z);
				x = std::tanh(a.z);
			}
			float y = a.os.down(u);
			y = a.dc.hp(y, dcK);
			y = a.top.process(a.hi2.process(a.hi1.process(a.low.process(y))));
			*io[c] = sons4::knee12(5.2f * k[5] * trim * y);
		}
	}
};
}  // namespace ins28
