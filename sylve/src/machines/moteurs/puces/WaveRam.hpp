#pragma once
// (2026-12-25, moteurs 5) WAVE RAM: 32 values and a pointer that goes round them: the wave
// channel of the Game Boy (4 bits), the HuC6280 of the PC Engine (5 bits), the SCC of Konami's
// cartridges (8). What only they do: a program WRITES the wave while it plays, a value at a
// time; and on the HuC6280 the second channel bends the first one's frequency by its own steps.
//   WAVE A  64, drawn here: the shapes everybody drew, then dice
//   WAVE B  the other one
//   MORPH   how many of the 32 values are already B's: MOTION and ENV>TONE rewrite them
//   WRITE   the program goes on by itself: the pointer of the writes, 0 still, to a mess
//   FM      the second channel on the frequency
//   RATIO   its multiple of the note
//   BITS    of a value
// Sources: ref/moteurs/waveram/SOURCES.md. (est.): the waves, WRITE's speeds, the depth of FM.
#include "Common.hpp"

namespace puces {

struct WaveRam {
	enum { WAVE_A, WAVE_B, MORPH, WRITE, FM, RATIO, BITS };
	static constexpr const char* kRatios = "1/4|1/2|1|2|3|4|5|7";
	static constexpr const char* kBits = "2|3|4|5|8";
	static constexpr int kWaves = 64;
	struct Waves {
		float v[kWaves][32], mean[kWaves];
		Waves() {
			Noise n;
			for (int w = 0; w < kWaves; w++) {
				float lo = 1e9f, hi = -1e9f;
				for (int i = 0; i < 32; i++) {
					const float t = (static_cast<float>(i) + 0.5f) / 32.f;
					float y;
					switch (w) {
						case 0: y = sine(t); break;
						case 1: y = 2.f * t - 1.f; break;
						case 2: y = racine::basse::triangle(t); break;
						case 3: y = t < 0.5f ? 1.f : -1.f; break;
						case 4: y = t < 0.25f ? 1.f : -1.f; break;
						case 5: y = sine(t) + 0.6f * sine(3.f * t); break;
						case 6: y = sine(t) + sine(2.f * t) + 0.7f * sine(4.f * t); break;
						case 7: y = sine(t + 0.3f * sine(2.f * t)); break;
						case 8: y = std::fabs(sine(0.5f * t)); break;
						case 9: y = t < 0.5f ? sine(t) : 0.f; break;
						case 10: y = (2.f * t - 1.f) * sine(5.f * t); break;
						case 11: y = i % 5 < 2 ? 1.f - t : t - 1.f; break;
						case 12: y = sine(t) * sine(8.f * t); break;
						case 13: y = (i & 1) ? 1.f - 2.f * t : 2.f * t - 1.f; break;
						case 14: y = sine(t * t * 4.f); break;
						case 15: y = std::floor(4.f * t) * 0.5f - 0.75f + 0.3f * sine(4.f * t); break;
						default: {
							// dice: a walk, a few partials or a few plateaus
							const int kind = w % 3;
							y = 0.f;
							if (kind == 0)
								y = (i ? v[w][i - 1] : 0.f) * 0.85f + n.next();
							else if (kind == 1) {
								for (int h = 1; h < 8; h++) {
									const uint32_t r = (static_cast<uint32_t>(w * 31 + h) * 2654435761u) >> 20;
									y += static_cast<float>(r & 63) / 64.f / std::sqrt(static_cast<float>(h)) * sine(static_cast<float>(h) * t + static_cast<float>(r >> 6) / 64.f);
								}
							}
							else {
								const int len = 2 + w % 5;
								const uint32_t r = (static_cast<uint32_t>(w * 97 + i / len) * 2654435761u) >> 24;
								y = static_cast<float>(r) / 127.5f - 1.f;
							}
							break;
						}
					}
					v[w][i] = y;
					lo = std::fmin(lo, y), hi = std::fmax(hi, y);
				}
				mean[w] = 0.f;
				for (float& y : v[w]) {
					y = 2.f * (y - lo) / (hi - lo + 1e-6f) - 1.f;
					mean[w] += y / 32.f;
				}
			}
		}
		static const Waves& get() {
			static const Waves w;
			return w;
		}
	};
	const Waves* waves = &Waves::get();
	Edge e;
	Dc dc;
	const float *a = nullptr, *b = nullptr;
	float ph = 0.f, inc = 0.f, mp = 0.f, mi = 0.f, fm = 0.f, cur = 0.f, morph = 0.f, writes = 0.f, writeInc = 0.f, levels = 7.5f, middle = 0.f;
	int at = 0, modAt = 0, hold = 0;
	bool fresh = true;

	void reset() {
		e.reset();
		dc.reset();
		ph = mp = writes = 0.f;
		at = modAt = hold = 0;
		fresh = true;
	}
	void slow(const In& in) {
		static constexpr float kMul[8] = {0.25f, 0.5f, 1.f, 2.f, 3.f, 4.f, 5.f, 7.f}, kLev[5] = {1.5f, 3.5f, 7.5f, 15.5f, 127.5f};
		a = waves->v[pos(in.q[WAVE_A], kWaves - 1)];
		b = waves->v[pos(in.q[WAVE_B], kWaves - 1)];
		middle = waves->mean[pos(in.q[WAVE_A], kWaves - 1)];  // off the frequency: the note stays
		inc = clamp(in.inc, 0.f, 0.45f);
		mi = clamp(in.inc * kMul[pos(in.q[RATIO], 7)] + sooner(0.2f, 0.0012f * in.hz) / in.sr, 0.f, 0.45f);
		fm = 0.92f * in.q[FM] * in.q[FM];
		morph = 32.f * clamp01(in.q[MORPH] + in.tone);
		const float w = in.q[WRITE];
		writeInc = w < 0.005f ? 0.f : exp2(9.f * w) / in.sr;  // values a sample: one a second to five hundred
		levels = kLev[pos(in.q[BITS], 4)];
		if (fresh) {
			fresh = false;
			cur = value();
			e.prev = cur;
			dc.x1 = cur;
		}
		dc.setSampleRate(in.sr);
	}
	static int order(int i) { return (i * 13 + 5) & 31; }  // the writes do not follow the wave: no edge that runs along it
	float value() const {
		const float m = morph + 32.f * writes;
		const int k = order(at);
		// the writer goes round for ever: B over A, then A over B
		const float d = m - static_cast<float>(k) - 0.5f;
		const bool isB = d > 0.f && (static_cast<int>(d) & 63) < 32;
		return std::floor((isB ? b[at] : a[at]) * levels + 0.5f) / levels;
	}
	float next(float) {
		writes += writeInc * (1.f / 32.f);
		if (writes >= 2.f)
			writes -= 2.f;
		if (fm > 0.f) {
			mp += mi;
			mp -= mp >= 1.f ? 1.f : 0.f;
			modAt = static_cast<int>(mp * 32.f) & 31;
		}
		const float run = inc * (1.f + (fm > 0.f ? fm * (a[modAt] - middle) : 0.f)) * 32.f;
		ph += run;
		int guard = 0;
		while (ph >= 1.f && guard++ < 16) {
			ph -= 1.f;
			at = (at + 1) & 31;
			const float y = value();
			e.step(y - cur, run > 0.f ? ph / run : 0.f);
			cur = y;
		}
		if (ph >= 1.f)
			ph -= std::floor(ph);
		return dc.process(e.out(cur));
	}
};

}  // namespace puces
