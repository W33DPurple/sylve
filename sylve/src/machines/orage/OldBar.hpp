#pragma once
// (lot 6, effets) The bar before, kept under a kill. KILL LO, MID and HI cut a band; with
// KL Old (KM, KH) at 1 BAR .. 4 BARS the band that goes is taken over by what it played a bar
// (two, four) ago, for as long as the pad stays down: hold KILL LO, change the scene, and the
// old bass runs under the new one until it is let go, the new bass landing then. All three
// held: the whole of the last bar. KL Fade: a little less at each turn. At CUT (0, as every
// patch saved before): the kill alone, sample for sample.
//
// The memory is written all the time with what comes in, just before the kills: a pad pressed
// again finds the bar that was really played, not the loop of the time before. The first turn
// of a loop is copied aside as it is heard; the next ones are read there. Eight seconds at
// least: a length that does not fit is halved. Free of <rack.hpp>; sized by setSampleRate() only.
#include "../clairiere/Strip.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace orage {
struct OldBar {
	std::vector<float> d, loop;  // what came in, the length held
	int64_t mask = 0, w = 0, len = 0, begun = 0;
	bool held = false;
	float sr = 48000.f, give[3] = {};
	clairiere::Isolator iso;
	void setSampleRate(float rate) {
		sr = rate;
		int64_t n = 1;
		while (n < static_cast<int64_t>(8.f * sr))
			n <<= 1;
		d.assign(static_cast<size_t>(2 * n), 0.f);
		loop.assign(static_cast<size_t>(2 * n), 0.f);
		mask = n - 1;
		reset();
	}
	/// Nothing held any more; what was heard stays in memory.
	void reset() {
		held = false;
		len = 0;
		give[0] = give[1] = give[2] = 0.f;
	}
	void put(float l, float r) {
		const size_t i = static_cast<size_t>(2 * (w & mask));
		d[i] = l;
		d[i + 1] = r;
		w++;
	}
	/// The chain is a wire, or its CUT family is off: the memory goes on.
	void idle(float l, float r) {
		held = false;
		put(l, r);
	}
	void hold(double samples) {
		int64_t n = static_cast<int64_t>(samples + 0.5);
		while (n > mask - 64)
			n /= 2;
		len = std::max<int64_t>(n, 64);
		begun = w;
		held = true;
		iso.reset();
		give[0] = give[1] = give[2] = 0.f;
	}
	/// One sample: `l`, `r` what comes in; the old ones in `ol`, `orr` (nothing when not held).
	void step(float l, float r, float& ol, float& orr) {
		ol = orr = 0.f;
		if (!held) {
			put(l, r);
			return;
		}
		const int64_t since = w - begun;
		const size_t j = static_cast<size_t>(2 * (since % len));
		if (since < len) {
			const size_t i = static_cast<size_t>(2 * ((w - len) & mask));
			ol = d[i];
			orr = d[i + 1];
			// The two ends of the loop joined over 8 ms: it starts on what followed its end.
			const float x = std::min(1.f, static_cast<float>(since) / (0.008f * sr));
			loop[j] = l + x * (ol - l);
			loop[j + 1] = r + x * (orr - r);
		}
		else {
			ol = loop[j];
			orr = loop[j + 1];
		}
		put(l, r);
	}
	/// How much of itself is left after the turns done, FADE at `fade`.
	float worn(float fade) const {
		if (fade <= 0.f || len <= 0)
			return 1.f;
		return std::exp(-2.3f * fade * fade * static_cast<float>(w - begun) / static_cast<float>(len));
	}
};
}  // namespace orage
