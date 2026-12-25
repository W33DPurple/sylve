#pragma once
// (lot 2512, effets) DEJAVU: chance that remembers, a source for SEVE; after the
// Marbles of Mutable Instruments. TURING flips bits of one loop; here values and
// their rhythm are drawn together, and one knob goes from all new, through a loop
// that hardly changes, a loop locked in the middle, to the same loop out of order.
//
// The manual (ref/moteurs/marbles/SOURCES.md): DEJA VU at noon = the loop locked;
// before it, new values come in; after it, jumps inside the loop; LENGTH; gates
// from a coin toss, or with bursts, or jittered; SPREAD up to only the extremes.
// (est.): the odds (a square), the notch, the four rhythms, EDGE's curve.
// Pure, nothing allocated.
#include <cmath>
#include <cstdint>

namespace seve {

constexpr int kDejaMax = 16, kDejaLens = 7;
constexpr int kDejaLen[kDejaLens] = {4, 5, 6, 7, 8, 12, 16};
enum DejaRhythm : uint8_t { DJ_EVERY, DJ_COIN, DJ_BURST, DJ_LATE, kDejaRhythms };
constexpr const char* kDejaRhythmNames[kDejaRhythms] = {"", " COIN", " BURST", " LATE"};
constexpr int kDejaPlays = kDejaRhythms * kDejaLens;

/// What it remembers: saved with the patch, kept by Undo.
struct DejaLoop {
	int16_t x[kDejaMax] = {}, r[kDejaMax] = {};  // the values (-32767..32767), the rhythm's draws (0..32767)
	bool primed = false;
};
struct DejaVu {
	DejaLoop loop;
	int pos = 0;
	float held = 0.f;
	int gave = -1;  // the part of the step already given

	template <class R>
	void draw(int i, R rand01) {
		loop.x[i] = static_cast<int16_t>(std::lround((2.f * rand01() - 1.f) * 32767.f));
		loop.r[i] = static_cast<int16_t>(std::lround(rand01() * 32767.f));
	}
	template <class R>
	void drawAll(R rand01) {
		for (int i = 0; i < kDejaMax; i++)
			draw(i, rand01);
		loop.primed = true;
	}
	/// The odds of a surprise at `deja`: all at both ends, none round the middle.
	static float odds(float deja) {
		const float d = 2.f * deja - 1.f;
		return std::fabs(d) < 0.04f ? 0.f : (d * d > 1.f ? 1.f : d * d);
	}
	/// The next step of a loop of `len`.
	template <class R>
	void step(float deja, int len, R rand01) {
		const bool odd = rand01() < odds(deja);
		pos = odd && deja > 0.5f ? static_cast<int>(rand01() * 0.9999f * static_cast<float>(len)) : (pos + 1) % len;
		if (odd && deja < 0.5f)
			draw(pos, rand01);
		gave = -1;
	}
	/// EDGE: 0 anywhere, 1 only the two ends.
	static float edged(float x, float edge) {
		const float e = (1.f - edge) * (1.f - edge);
		return e < 0.001f ? (x < 0.f ? -1.f : 1.f) : std::copysign(std::pow(std::fabs(x), e), x);
	}
	/// The value at `frac` (0..1) of the step.
	float at(float frac, float edge, int len, int rhythm) {
		const float r = static_cast<float>(loop.r[pos]) / 32767.f;
		int part = 0;
		switch (rhythm) {
			case DJ_COIN: part = r < 0.55f ? 0 : -1; break;
			case DJ_BURST: part = static_cast<int>(frac * static_cast<float>(r < 0.45f ? 1 : r < 0.7f ? 2 : r < 0.88f ? 3 : 4)); break;
			case DJ_LATE: part = frac >= 0.6f * r ? 0 : -1; break;
			default: break;
		}
		if (part > gave) {
			gave = part;
			value = static_cast<float>(loop.x[(pos + part * 3) % len]) / 32767.f;
		}
		if (value != from || edge != by) {
			from = value;
			by = edge;
			held = edged(value, edge);
		}
		return held;
	}

private:
	float value = 0.f, from = 2.f, by = -1.f;
};

}  // namespace seve
