#pragma once
// (2026-11-05) wave 3, #9: THE TWINNED SYNTH NO LONGER TAKES A BUTTON.
// Pure C++17, no Rack header (tests/test_twin_row.cpp).
//
// A synth that CHANT plays as its melody (the one its twin tabs FILTRE /
// AMPLI / FX show, core/Twin.hpp) or that a Push Chords plays next door, and
// that has no patterns of its own (a replica: JUNO, VIRUS...), is reached from
// that machine, as a Knobs next to a machine is: it takes no button of the
// upper row, and no column of Session (its column only said that it sounds).
// A synth with scenes of its own (CANOPEE, an ACID) keeps its button: what it
// plays is more than the notes it is given. A note loop recorded on it keeps
// its column in Session (core/SessionColumns.hpp).
//
// Nothing changes for the sound: the button numbers of before (Instrument::slot)
// stay what gives a machine its mixer channel when it has no cable, and what
// RECOLTE's and BRUME's SLOT sources name; only the row (Instrument::rowSlot)
// leaves the twin out. Push Core's menu "Twinned synths keep their own button"
// gives back the row of before.
//
// The gesture (Push Core): on CHANT (or Chords) with such a synth, In / Out =
// the synth itself (Shift + In / Out when the machine uses In / Out); on the
// synth, In / Out (or Shift + In / Out, the same rule) or Note = back. The row
// lights the machine it is reached from; In / Out are lit dim there.
#include "Shared.hpp"

#include <cstdint>

namespace twinrow {

/// One instrument as Push Core's widget sees it, after slots::assign (the rule
/// of before: Knobs next to a machine and Push Session have no button).
struct Entry {
	int64_t id = -1;
	int order = -1;          // rack order (slots::Entry::order)
	int slot = -1;           // its button by the rule of before (-1 = none)
	bool onRow = false;      // it took a button by the rule of before (slot >= 0, or past the sixteen)
	int64_t twinOf = -1;     // the machine that plays it as a twin, -1 = none
	// Out.
	int rowSlot = -1;        // its button on the row now
	int64_t host = -1;       // reached from that machine (a twin left out of the row)
};

/// Is `e` left out of the row: a twin whose machine is on the row itself and is
/// not a twin.
inline bool leftOut(const Entry* e, int n, int i) {
	const Entry& en = e[i];
	if (en.twinOf < 0 || en.twinOf == en.id || !en.onRow)
		return false;
	for (int j = 0; j < n; j++)
		if (j != i && e[j].id == en.twinOf)
			return e[j].onRow && e[j].twinOf < 0;
	return false;
}

/// The buttons of the row with the twins left out (`hide` false: the row of
/// before, every rowSlot = slot). Returns the buttons taken.
inline int assign(Entry* e, int n, bool hide) {
	if (n > core::Registry::kMaxInstruments)
		n = core::Registry::kMaxInstruments;
	for (int i = 0; i < n; i++) {
		e[i].rowSlot = e[i].slot;
		e[i].host = -1;
	}
	if (!hide) {
		int used = 0;
		for (int i = 0; i < n; i++)
			used += e[i].onRow ? 1 : 0;
		return used;
	}
	// Rack order, by insertion (n is small, nothing allocated).
	int idx[core::Registry::kMaxInstruments];
	for (int i = 0; i < n; i++) {
		int at = i;
		while (at > 0 && e[idx[at - 1]].order > e[i].order) {
			idx[at] = idx[at - 1];
			at--;
		}
		idx[at] = i;
	}
	int used = 0;
	for (int k = 0; k < n; k++) {
		int i = idx[k];
		Entry& en = e[i];
		if (!en.onRow) {
			en.rowSlot = -1;
			continue;
		}
		if (leftOut(e, n, i)) {
			en.rowSlot = -1;
			en.host = en.twinOf;
			continue;
		}
		en.rowSlot = used < core::kSlots ? used : -1;
		used++;
	}
	return used;
}

/// In / Out pressed (Push Core): what it does. `onHost`: the focused machine
/// plays a twin left out of the row; `onTwin`: the focused one is such a twin.
/// `ownLit`: the focused machine lights In / Out itself (it uses them: then
/// only Shift + In / Out jumps). True: Push Core jumps (to the twin or back to
/// its machine) and the button goes no further.
inline bool jumps(bool onHost, bool onTwin, bool ownLit, bool shift) {
	if (!onHost && !onTwin)
		return false;
	return ownLit ? shift : true;
}

}  // namespace twinrow
