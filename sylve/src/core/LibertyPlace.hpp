#pragma once
// (lot1512 surface) LIBERTE AT ITS PLACE. Pure C++17, no Rack header
// (tests/test_lot1512_surface.cpp).
//
// The owner, 15/12: LIBERTE on the nine machines that did not show it
// (FORET, RACINE, SPORE, CANOPEE, ROSEE, BRUME, CHANT, LIANE, ORAGE), at one
// place on all. Encoder 6 of their GEN page holds a setting of its own, so
// the place is Select + encoder 1 (Style: LIBERTE says how far GEN leaves the
// style; (2026-12-24, familles) Shift + encoder 1 before: Shift is the next family of
// styles, as on every long list) on the GEN page of every machine that has one (Instrument::
// genPageShown), ÉPINE, GRAINE and SEVE too (their encoder 6 stays). Line 1
// shows the dose there (block 3). Shift + New held + encoder 8 goes on
// everywhere (LIANE and ORAGE have no GEN page: that gesture only).
#include <cstddef>
#include <cstdio>
#include "Liberty.hpp"  // (lot2012 retourA) kFreeFloor

namespace core {

/// The turn is LIBERTE's: Select held, encoder 1 (0-based 0), a detent, on the
/// GEN page of a machine that has LIBERTE.
inline bool libertyPlaceTurn(bool has, bool genPage, bool select, int encoder, int delta) {
	return has && genPage && select && encoder == 0 && delta != 0;
}
/// Block 3 of line 1 on the GEN page: "LIBERTE 20% Sel1" (17 characters at most).
/// (lot2012 retourA) `freeStyle`: the machine's style is FREE, a GEN plays at
/// least kFreeFloor: "LIB 50% FREE Sel1" (the dose played, not the hand's).
inline void libertyPlaceText(char* out, size_t size, float liberty, bool freeStyle = false) {
	float a = liberty < 0.f ? 0.f : (liberty > 1.f ? 1.f : liberty);
	if (freeStyle && a < kFreeFloor) {
		std::snprintf(out, size, "LIB %d%% FREE Sel1", static_cast<int>(kFreeFloor * 100.f + 0.5f));
		return;
	}
	int pct = static_cast<int>(a * 100.f + 0.5f);
	std::snprintf(out, size, "LIBERTE %d%% Sel1", pct);
}

}  // namespace core
