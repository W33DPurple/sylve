#pragma once
// (2026-12-26, lot 2612) GRUNGE: the voice of the DSI Evolver, whose feedback is TUNED and goes back into the
// filter. Documented (ref/moteurs/evolver/SOURCES.md): an analog oscillator and two digital ones, single cycles that modulate
// each other in frequency and in amplitude; a delay line in semitones from the output back to the filter, which "as the
// level goes up will eventually oscillate at the set frequency", and a switch that "enables nasty feedback at higher
// levels"; the filter pulls its pitch: here its delay is taken off the line, and a wide band on the note keeps the loop there
// (without it a harmonic near the resonance wins, up to 160 cents off: simulated).
// Est.: the waves (drawn from their harmonics, none is the instrument's), the second digital oscillator a fifth above and
// heard only through what it modulates, the feedback that follows the keys, the saturation, the fold.
#include "Common.hpp"

namespace eighty {

/// Twelve single cycles of 128 steps, 12 bits, read without a curve between the steps: they get dirty high up.
struct GrungeWaves {
	static constexpr int kWaves = 12, kSteps = 128;
	float t[kWaves + 1][kSteps];
	GrungeWaves() {
		auto amp = [](int w, int h) -> float {
			const float x = static_cast<float>(h);
			switch (w) {
				case 0: return h == 1 ? 1.f : 0.f;                                             // SINE
				case 1: return h & 1 ? 1.f / x : 0.f;                                          // hollow
				case 2: return 1.f / x;                                                        // full
				case 3: return h == 1 || h == 2 || h == 4 || h == 8 ? 0.7f : 0.f;              // organ
				case 4: return (h == 1 ? 0.7f : 0.f) + 1.3f * std::exp(-0.35f * (x - 6.f) * (x - 6.f));   // a formant on the 6th
				case 5: return h == 1 || h == 5 || h == 7 || h == 11 ? 0.8f / std::sqrt(x) : 0.f;         // bell
				case 6: return h < 25 ? 0.35f : 0.f;                                           // a pulse, thin
				case 7: return (h == 1 ? 0.6f : 0.f) + (h % 3 == 0 ? 1.4f / std::sqrt(x) : 0.f);          // the thirds
				case 8: return 1.1f * std::exp(-0.08f * (x - 11.f) * (x - 11.f)) + (h == 1 ? 0.8f : 0.f);  // glass
				case 9: return (h & 1 ? 1.f : -0.5f) / std::pow(x, 0.6f) * (h < 32 ? 1.f : 0.f);          // reed
				case 10: return h == 1 ? 0.5f : (h == 15 || h == 16 || h == 17 ? 0.6f : 0.f);             // a whistle that beats
				default: return h < 48 ? 0.45f * std::sin(2.7f * x * x) : 0.f;                 // scrap
			}
		};
		for (int w = 0; w < kWaves; w++) {
			float top = 1e-6f;
			for (int i = 0; i < kSteps; i++) {
				float y = 0.f;
				for (int h = 1; h <= 56; h++)
					y += amp(w, h) * sine(static_cast<float>((i * h) % kSteps) / kSteps);
				t[w][i] = y;
				top = top > std::fabs(y) ? top : std::fabs(y);
			}
			for (float& y : t[w])
				y = std::floor(2047.f * y / top + 0.5f) / 2047.f;
		}
		for (int i = 0; i < kSteps; i++)
			t[kWaves][i] = t[kWaves - 1][i];
	}
	static const GrungeWaves& get() {
		static const GrungeWaves g;
		return g;
	}
};

struct Grunge {
	enum { WAVE, DIGITAL, FM, RING, FEEDBACK, TUNE, FOLD };
	static constexpr const char* kTunes = "-24|-12|-5|0|+7|+12|+19|+24";
	static constexpr int kSize = 4096;
	const GrungeWaves* waves = nullptr;
	racine::basse::Osc saw;
	float line[kSize] = {};
	int at = 0;
	float p3 = 0.f, p4 = 0.f, last4 = 0.f, inc = 0.f, inc4 = 0.f, back = 100.f, backTo = 100.f, g = 0.f, gTo = 0.f, fold = 0.f, s1 = 0.f, s2 = 0.f, bg = 0.02f, bh = 1.f;
	float mixA = 0.7f, mixD = 0.f, fm = 0.f, ring = 0.f, blend = 0.f;
	int wave = 0;
	bool first = true;
	void reset() {
		waves = &GrungeWaves::get();
		saw.reset();
		for (float& x : line)
			x = 0.f;
		at = 0;
		p3 = p4 = last4 = s1 = s2 = 0.f;
		first = true;
	}
	void free(float x, float y, float z) {  // (lot 26) as MEMORY's
		saw.reset(x);
		p3 = y;
		p4 = z;
	}
	/// `cut`: the filter's warped corner, `k` its resonance: what they delay at the pitch of the loop is taken off it.
	void slow(const In& in, float cut, float k) {
		const float w = clamp01(in.q[WAVE] + 0.12f * in.lfo) * (GrungeWaves::kWaves - 1);
		wave = static_cast<int>(w);
		blend = w - static_cast<float>(wave);
		inc = in.inc;
		inc4 = clamp(1.4983f * in.inc, 0.f, 0.45f);
		const float d = in.q[DIGITAL];
		mixA = 0.62f * std::sqrt(1.f - d);
		mixD = 0.75f * std::sqrt(d);
		fm = 5.f * in.q[FM] * in.q[FM] * (0.5f + 0.5f * in.vel);
		ring = in.q[RING];
		static constexpr float kSemis[8] = {-24.f, -12.f, -5.f, 0.f, 7.f, 12.f, 19.f, 24.f};
		const int s = static_cast<int>(in.q[TUNE] + 0.5f);
		float f = clamp(in.inc * exp2((kSemis[s < 0 ? 0 : (s > 7 ? 7 : s)] + 0.25f * in.lfo) / 12.f), 1e-5f, 0.2f);
		while (f * static_cast<float>(kSize - 4) < 1.f)  // under what the line holds: its octave
			f *= 2.f;
		const float r = std::tan(3.14159265f * f) / cut, a = 1.f - r * r, b = 2.f * r;
		gTo = (2.5f * in.q[FEEDBACK] + 0.5f) * in.q[FEEDBACK];
		// The delay of the four poles and of their loop, whose resonance yields as the feedback saturates them (0.12: from a
		// simulation of the loop, 95 cents flat at the end of FEEDBK without it, 9 at most with it).
		float late = std::atan2(2.f * a * b, a * a - b * b + k / (1.f + 0.12f * gTo * gTo));
		if (late < 0.f)
			late += 6.2831853f;
		bg = r * cut;  // the band of feed(), on the loop's note: no delay there
		bh = 1.f / (1.f + bg * (bg + 1.f));
		backTo = (1.f - late / 6.2831853f) / f;
		while (backTo < 4.f)
			backTo += 1.f / f;
		if (first)
			back = backTo;
		first = false;
		fold = in.q[FOLD];
	}
	float read(int w, float p) const { return waves->t[w][static_cast<int>(p * GrungeWaves::kSteps) & (GrungeWaves::kSteps - 1)]; }
	/// The oscillators and what comes back: into the filter.
	float next() {
		p4 += inc4;
		p4 -= std::floor(p4);
		const float four = read(wave, p4);
		p3 += inc * (1.f + fm * last4);
		p3 -= std::floor(p3);
		last4 += 0.5f * (four - last4);
		float three = read(wave, p3);
		three += blend * (read(wave + 1, p3) - three);
		three *= 1.f - ring + 1.35f * ring * four;
		back += 0.02f * (backTo - back);
		g += 0.01f * (gTo - g);
		const int i = static_cast<int>(back);
		const float t = back - static_cast<float>(i);
		const float x0 = line[(at - i) & (kSize - 1)], x1 = line[(at - i - 1) & (kSize - 1)];
		const float x = mixA * saw.process(inc, 1.f, 0.f, 0.f, 0.5f) + mixD * three;
		return x + g * (x0 + t * (x1 - x0));
	}
	/// What leaves the filter goes into the line: held by a saturation, or thrown back by the fold.
	void feed(float y) {
		const float hp = (y - (bg + 1.f) * s1 - s2) * bh, bp = bg * hp + s1, lp = bg * bp + s2;
		s1 = bg * hp + bp;
		s2 = bg * bp + lp;
		y = bp;
		const float s = sat(y);
		const float u = fold > 0.f ? s + fold * (sine(0.25f * y * (1.f + 2.f * fold)) - s) : s;
		line[at] = u;
		at = (at + 1) & (kSize - 1);
	}
};

}  // namespace eighty
