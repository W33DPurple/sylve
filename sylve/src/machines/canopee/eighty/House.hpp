#pragma once
// (2026-12-25, lot 2412 moteurs 4) HOUSE: the organ and the piano of the Korg M1 (1988) that
// house was made of. Documented (ref/moteurs/m1/SOURCES.md): the two organs are one, the
// second keeps the percussive start of the sample; the piano comes from the SG-1's, its
// rate played with. No sample of it here: everything below is est., a sum of harmonics
// in three waves (the pipe, the struck start, the string dark and bright) read as
// the machine read its own: short loops, the bright one that leaves the dark one.
#include "Common.hpp"

namespace eighty {

struct HouseWaves {
	enum { PIPE, START, DARK, BRIGHT, COUNT };
	static constexpr int kSize = 1024, kMips = 7, kTop = 64;
	float t[COUNT][kMips][kSize + 1];
	HouseWaves() {
		static float s[kSize];
		for (int i = 0; i < kSize; i++)
			s[i] = static_cast<float>(std::sin(6.283185307179586 * i / kSize));
		for (int w = 0; w < COUNT; w++) {
			float g = 1.f;
			for (int m = 0; m < kMips; m++) {
				float* o = t[w][m];
				for (int i = 0; i <= kSize; i++)
					o[i] = 0.f;
				double e = 0.0;
				for (int h = 1; h <= kTop >> m; h++) {
					const float f = static_cast<float>(h);
					float a = 0.f;
					switch (w) {
						case PIPE: a = h == 1 ? 1.f : h == 2 ? 0.8f : h == 4 ? 0.42f : h == 6 ? 0.12f : h == 8 ? 0.2f : 0.f; break;
						case START: a = h == 4 ? 0.8f : h == 6 ? 0.7f : h == 8 ? 0.8f : h == 10 ? 0.5f : h == 12 ? 0.55f : h == 16 ? 0.5f : h == 20 ? 0.3f : h == 24 ? 0.2f : 0.f; break;
						case DARK: a = std::pow(f, -1.7f) * std::fabs(std::sin(0.392699f * f)) * 2.6f; break;
						default: a = std::pow(f, -0.75f) * std::fabs(std::sin(0.392699f * f)); break;
					}
					a *= (h * h) % 7 & 2 ? -1.f : 1.f;
					for (int i = 0; i < kSize; i++)
						o[i] += a * s[(h * i) & (kSize - 1)];
				}
				for (int i = 0; m == 0 && i < kSize; i++)
					e += o[i] * o[i];
				if (m == 0)
					g = 0.45f / static_cast<float>(std::sqrt(e / kSize));
				for (int i = 0; i < kSize; i++)
					o[i] *= g;
				o[kSize] = o[0];
			}
		}
	}
	static const HouseWaves& get() {
		static const HouseWaves w;
		return w;
	}
	static float read(const float* a, float ph) {
		const float x = ph * kSize;
		int i = static_cast<int>(x);
		i = i < 0 ? 0 : (i >= kSize ? kSize - 1 : i);
		return a[i] + (x - static_cast<float>(i)) * (a[i + 1] - a[i]);
	}
};

struct House {
	enum { BLEND, CLICK, LOW, FIFTH, HARD, DETUNE, LOFI };
	float ph[2] = {}, sub = 0.f, inc[2] = {}, incSub = 0.f, start = 1.f, bright = 1.f, fall = 1.f;
	float cStart = 0.f, cBright = 0.f, cFall = 0.f, organ = 1.f, piano = 0.f, click = 0.f, low = 0.f, fifth = 0.f, hard = 0.f, push = 1.f;
	float keep = 1.f, wait = 0.f, held = 0.f, bits = 0.f;
	int mip = 0, lift = 0;
	Shot hammer;
	bool struck = false;
	void reset() {
		ph[0] = 0.f, ph[1] = 0.29f, sub = 0.f;
		start = bright = fall = 1.f;
		wait = held = 0.f;
		struck = false;
		lift = 0;
	}
	void strike() {  // while it rings: its three falls back at their top in 2 ms, no step
		struck = false;
		lift = 7;
	}
	void slow(const In& in) {
		if (!struck) {
			struck = true;
			hammer.fire(2);
		}
		hammer.tune(in.hz, in.sr);
		const float spread = 1.f + 0.0065f * in.q[DETUNE] * (1.f + 0.6f * in.lfo);
		const float base = clamp(in.inc, 0.f, 0.45f);
		inc[0] = base * spread;
		inc[1] = base / spread;
		incSub = 0.5f * base;
		mip = 0;
		while (mip < HouseWaves::kMips - 1 && inc[0] * static_cast<float>(HouseWaves::kTop >> mip) > 0.46f)
			mip++;
		const float up = in.hz / kRoot, quick = std::sqrt(up);
		cStart = std::exp(-quick / (0.085f * in.sr));
		cBright = std::exp(-quick / ((0.10f + 0.45f * in.q[HARD]) * in.sr));
		cFall = std::exp(-quick / (1.9f * in.sr));
		if (lift > 0 && --lift == 0)
			start = bright = fall = 1.f;
		else if (lift > 0) {
			auto rise = [&](float& x) {
				x = x < 1e-3f ? 1e-3f : x;
				return std::exp(-std::log(x) / (16.f * static_cast<float>(lift)));
			};
			cStart = rise(start);
			cBright = rise(bright);
			cFall = rise(fall);
		}
		const float b = clamp01(in.q[BLEND]);
		organ = std::sqrt(1.f - b);
		piano = std::sqrt(b);
		click = 1.5f * in.q[CLICK];
		low = in.q[LOW];
		fifth = 0.7f * in.q[FIFTH];
		hard = (0.25f + 0.75f * in.q[HARD]) * (0.6f + 0.4f * in.vel);
		push = 0.5f + 3.5f * in.q[HARD] * in.q[HARD];
		// the converter: from 30 kHz and nine bits to 3 kHz and three
		keep = in.q[LOFI] < 0.01f ? 1.f : clamp(30000.f * exp2(-3.2f * in.q[LOFI]) / in.sr, 0.02f, 1.f);
		bits = in.q[LOFI] < 0.01f ? 0.f : exp2(8.f - 6.f * in.q[LOFI]);
	}
	float next() {
		const HouseWaves& W = HouseWaves::get();
		float o = 0.f, p = 0.f;
		for (int k = 0; k < 2; k++) {
			if (organ > 0.01f)
				o += HouseWaves::read(W.t[HouseWaves::PIPE][mip], ph[k]) + click * start * HouseWaves::read(W.t[HouseWaves::START][mip], ph[k]);
			if (piano > 0.01f) {
				const float d = HouseWaves::read(W.t[HouseWaves::DARK][mip], ph[k]);
				p += fall * (d + hard * bright * (HouseWaves::read(W.t[HouseWaves::BRIGHT][mip], ph[k]) - 0.4f * d));
			}
			ph[k] += inc[k];
			ph[k] -= ph[k] >= 1.f ? 1.f : 0.f;
		}
		const float below = sine(sub);
		o += 1.3f * low * below + fifth * sine(3.f * sub);  // 16', then 5 1/3'
		p += fall * (0.5f * low * below + 0.5f * fifth * sine(3.f * sub));
		sub += incSub;
		sub -= sub >= 1.f ? 1.f : 0.f;
		start *= cStart;
		bright *= cBright;
		fall *= cFall;
		o = sat(push * o) * (0.55f + 0.9f / (0.5f + push));  // HARD: the organ through a stage that bends, one a voice
		float y = 0.62f * organ * o + piano * (0.85f * p + 0.35f * click * hammer.next());
		if (bits > 0.f) {
			wait += keep;
			if (wait >= 1.f) {
				wait -= 1.f;
				held = std::floor(y * bits + 0.5f) / bits;
			}
			y = held;
		}
		return 0.7f * y;
	}
};

}  // namespace eighty
