#pragma once
// (lot 0812B, A15) THE ROOT OF A CHORD, WHATEVER ITS INVERSION. Pure C++17, no
// Rack header (tests/test_lot0812b_theorie.cpp).
//
// core::HarmonyFrame::fromPitches publishes the lowest note as the root: a
// keyboard's chord, as the charter says. CANOPEE leads its voices (inversions:
// 10 to 62 % of the time its lowest note is not the root), so it publishes
// with fromChord(): the pitch class with the most of its chord above it.
#include "HarmonyLink.hpp"

#include <cstdint>

namespace core {

/// The root of the chord a mask spells: the pitch class with the most of its
/// chord above it (the fifth 6, the third 4, the flat fifth 3 when no fifth
/// and a minor third, the seventh 2, the ninth 1); on a tie, `lowPc` (the
/// lowest note), else the lowest class after it.
inline int rootOfMask(uint16_t mask, int lowPc) {
	lowPc = ((lowPc % 12) + 12) % 12;
	auto has = [&](int pc, int i) { return ((mask >> ((pc + i) % 12)) & 1u) != 0; };
	int best = -1, bestScore = -1;
	for (int k = 0; k < 12; k++) {
		int pc = (lowPc + k) % 12;  // the lowest note first: it wins a tie
		if (!((mask >> pc) & 1u))
			continue;
		int score = 0;
		if (has(pc, 7))
			score += 6;
		else if (has(pc, 6) && has(pc, 3))
			score += 3;
		if (has(pc, 3) || has(pc, 4))
			score += 4;
		if (has(pc, 10) || has(pc, 11))
			score += 2;
		if (has(pc, 2))
			score += 1;
		if (score > bestScore) {
			bestScore = score;
			best = pc;
		}
	}
	return best < 0 ? lowPc : best;
}
/// A chord a synth plays, as HarmonyFrame::fromPitches(), with its true root.
inline HarmonyFrame chordFrame(const float* volts, int n) {
	HarmonyFrame f = HarmonyFrame::fromPitches(volts, n);
	if (f.chord)
		f.rootPc = rootOfMask(f.mask, f.rootPc);
	return f;
}

}  // namespace core
