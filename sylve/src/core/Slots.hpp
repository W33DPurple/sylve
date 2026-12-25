#pragma once
// Who gets a button of the row under the display. Pure C++17, no Rack
// dependency (tests/test_slots.cpp); Push Core's widget fills the entries from
// the rack and writes the result into the instruments.
//
// The row only holds what is played. Every PushRack module is numbered in rack
// order (rows from the top, each row from the left), but two kinds of module
// do not take a button:
//   * Push Session: the Session button shows its page from anywhere;
//   * a Push Knobs that sits directly next to a PushRack machine: the Device
//     button reaches it from that machine, after the machine's own pages. A
//     machine takes one Knobs this way (the first one in rack order); a second
//     Knobs beside the same machine keeps its button.
// A Knobs that is alone, or next to a replica of another plugin (an effect),
// keeps its button as before.
#include "Shared.hpp"

#include <cstdint>

namespace slots {

struct Entry {
	float x = 0.f, y = 0.f;  // position in the rack
	int64_t id = -1;         // the module
	bool session = false;    // Push Session: never on the row
	int64_t wantsHost = -1;  // a Knobs: the machine next door it could be reached from, -1 = none
	// Out.
	int order = -1;          // rack order among every entry
	int slot = -1;           // button of the row (0-15), -1 = none
	int64_t host = -1;       // the machine whose Device button reaches this one, -1 = none
};

/// Numbers the entries. Returns how many buttons of the row are taken (more
/// than core::kSlots means some instruments have none). `everything`: the rule
/// of before, one button per module (what the tests compare with).
inline int assign(Entry* e, int n, bool everything = false) {
	// Rack order, by insertion: n is small and nothing is allocated.
	int idx[core::Registry::kMaxInstruments];
	if (n > core::Registry::kMaxInstruments)
		n = core::Registry::kMaxInstruments;
	for (int i = 0; i < n; i++) {
		int at = i;
		while (at > 0) {
			const Entry& p = e[idx[at - 1]];
			bool after = p.y != e[i].y ? p.y > e[i].y : p.x > e[i].x;
			if (!after)
				break;
			idx[at] = idx[at - 1];
			at--;
		}
		idx[at] = i;
	}
	for (int i = 0; i < n; i++) {
		e[i].order = -1;
		e[i].host = -1;
	}
	int used = 0;
	for (int k = 0; k < n; k++) {
		Entry& en = e[idx[k]];
		en.order = k;
		bool onRow = true;
		if (!everything) {
			if (en.session)
				onRow = false;
			else if (en.wantsHost >= 0) {
				// The machine must be there, be on the row itself, and have no
				// other Knobs already.
				bool there = false, taken = false;
				for (int j = 0; j < n; j++) {
					if (e[j].id == en.wantsHost && !e[j].session && e[j].wantsHost < 0)
						there = true;
					if (&e[j] != &en && e[j].host == en.wantsHost && e[j].order >= 0 && e[j].order < k)
						taken = true;
				}
				if (there && !taken) {
					en.host = en.wantsHost;
					onRow = false;
				}
			}
		}
		en.slot = onRow && used < core::kSlots ? used : -1;
		if (onRow)
			used++;
	}
	return used;
}

/// (2026-11-18) The slot a button of the upper row reaches: `index` 0-7,
/// `shownPage` the page of the row shown (0: machines 1-8, 1: 9-16), `has(slot)`
/// true when a machine sits there. Shift peeks at the other page; where that
/// page has no machine at this place (a rack of eight or fewer, or a hole),
/// Shift + the button is the machine of the page shown (it reached nothing:
/// "Shift + its button = go to it" on Session did nothing in a small rack).
template <typename Has>
inline int upperSlot(int index, int shownPage, bool shift, Has&& has) {
	int shown = shownPage * core::kSlotPage + index;
	if (!shift)
		return shown;
	int other = (1 - shownPage) * core::kSlotPage + index;
	return has(other) ? other : shown;
}

}  // namespace slots
