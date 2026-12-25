#pragma once
// (2026-12-25, lot 2412 moteurs 3) ADD 8BIT: the additive synthesizer of the Casio SK-1.
// Documented (ref/moteurs/sk1/SOURCES.md): nine sines as the drawbars of an organ (16, 8,
// 5 1/3, 4, 2 2/3, 2, 1 3/5, 1 1/3, 1 feet), eight bits at 9.38 kHz. It is that rate and
// those bits, heard, that the organ and ADDITIVE do not have. Est.: the four highest
// under one setting (HIGHS), the level of each, no partial over half the rate, LO-FI
// (the rate and the bits together; at 30 % those of the instrument).
#include "Common.hpp"

namespace rare {

struct SkAdd {
	enum { D16, D8, D5, D4, D2, HIGHS, LOFI };
	float ph = 0.f, inc = 0.005f, clock = 0.f, rate = 0.2f, held = 0.f, lev[9] = {}, cur[9] = {}, scale = 1.f, q = 128.f;
	core::mot::Edge edge;
	bool fresh = true;
	void reset() {
		ph = clock = held = 0.f;
		edge.reset();
		fresh = true;
	}
	void slow(const In& in) {
		static constexpr float kMul[9] = {0.5f, 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 6.f, 8.f};
		inc = in.inc;
		const float x = in.q[LOFI], fs = 14000.f * core::mot::exp2(-1.95f * x);
		rate = clamp(fs / in.sr, 0.001f, 1.f);
		q = core::mot::exp2(8.3f - 4.2f * x);  // half the steps: 8 bits at 30 %
		const float hi = clamp01(in.q[HIGHS] + 0.5f * in.lfo);
		const float half = 0.5f * (fs < in.sr ? fs : in.sr);
		float sum = 0.f;
		for (int i = 0; i < 9; i++) {
			const float d = i < 5 ? clamp01(in.q[i] * (i ? 1.f + 0.5f * in.lfo : 1.f)) : hi * (0.8f - 0.12f * static_cast<float>(i - 5));
			const float hz = kMul[i] * inc * in.sr;
			lev[i] = d * d * clamp(8.f * (1.f - hz / half), 0.f, 1.f);
			sum += lev[i] * lev[i];
			if (fresh)
				cur[i] = lev[i];
		}
		scale = 1.f / (0.7f + 1.1f * std::sqrt(sum));
		fresh = false;
	}
	float next() {
		ph += 0.5f * inc;  // of the 16 feet
		ph -= std::floor(ph);
		clock += rate;
		if (clock >= 1.f) {
			clock -= 1.f;
			static constexpr float kN[9] = {1.f, 2.f, 3.f, 4.f, 6.f, 8.f, 10.f, 12.f, 16.f};
			float y = 0.f;
			for (int i = 0; i < 9; i++) {
				cur[i] += 0.08f * (lev[i] - cur[i]);
				if (cur[i] > 1e-4f)
					y += cur[i] * sine(kN[i] * ph);
			}
			y = std::floor(clamp(0.72f * scale * y, -1.f, 1.f) * q + 0.5f) / q;
			edge.step(y - held, rate > 0.999f ? 0.f : clock / rate);
			held = y;
		}
		return 1.5f * edge.out(held);
	}
};

}  // namespace rare
