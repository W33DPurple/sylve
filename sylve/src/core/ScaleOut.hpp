#pragma once
// (2026-11-19, REANALYSE4 console) SCALE OUT: Push Core's scale itself, out
// to the modular beside it. Pure C++17, no Rack (tests/test_r4_console.cpp).
//
// One polyphonic jack, twelve channels, one per pitch class from C (channel
// 1) to B (channel 12), as the "Poly External Scale" convention read by
// several quantizers of the library: 10 V = the root, 8 V = a note of the
// scale, 0 V = a note out of it. Split into twelve gates (any poly split),
// each one is high on a note of the scale; the root is the one at 10 V.
// It follows the key that plays (the ROOT / MOOD trimmers, Scales, a scene's
// key), sample for sample with QUANT OUT.
#include "../theory/Theory.hpp"

namespace scaleout {

constexpr int kChannels = 12;
constexpr float kRootVolts = 10.f, kInVolts = 8.f;

/// The twelve voltages of the scale `s` on `root` (0 = C).
inline void volts(const theory::Scale& s, int root, float out[kChannels]) {
	int r = theory::floorMod(root, 12);
	for (int pc = 0; pc < kChannels; pc++)
		out[pc] = pc == r ? kRootVolts : (theory::inScale(s, r, pc) ? kInVolts : 0.f);
}

}  // namespace scaleout
