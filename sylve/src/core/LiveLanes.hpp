#pragma once
// THE MACHINES AT HAND ON ORAGE'S PAGE (2026-11-03). Pure C++17, no Rack
// header (tests/test_orage_deck.cpp). Push Core does the Rack side
// (core/PushCore.cpp: the upper row, the turns sent to the machines, the
// display); ORAGE records and replays (machines/orage/KnobLanes.hpp). ORAGE
// never drives another module: it hands the turns to Core, which sends them.
//
// With ORAGE focused (2026-11-18): a tap on a machine's button goes to it, as
// from every page; ORAGE's own button held + a machine's button = the eight
// encoders play its LIVE encoders while the pads stay ORAGE's; the same again
// = the encoders back to ORAGE (fix4: OrageHold); ORAGE's own button alone,
// or Note = the encoders back to ORAGE. A machine without a LIVE page says so
// (its button alone goes to it). On a page of ORAGE's own (Device, Clip,
// Track) the encoders are ORAGE's, the deck waits (fix4: `ownPage`).
// The finger keeps its knob, Shift + a finger held half a second pins, as
// on Session; Shift + Left / Right = page 1 / 2 of the machine's LIVE encoders.
// An effect pad held on ORAGE (Note, `fxHeld`) gives encoders 1-4 back to
// that effect while it is held; 5-8 stay the machine's; a finger already on
// 1-4 keeps what it plays, a pin wins.
//
// A machine that turns its own knobs while ORAGE records a transition slot:
// each turn that went through a deck of Core (ORAGE's page, and since
// 2026-11-03 the Session page and the console too: tell()) is told to every
// ORAGE (`heard`), which writes it in the slot recording; a slot played back
// gives its turns (`play`), which Core sends to the machine as the deck does.
// A LaneLink is ORAGE's (one per module); Core finds it by ORAGE's module id
// in the little table below.
#include "PlayDeck.hpp"
#include "SpscQueue.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

/// A turn of LIVE encoder `slot` of the machine `id`: detents (Shift = fine).
struct KnobTurn {
	int64_t id = -1;
	int8_t slot = -1;
	int8_t fine = 0;
	int16_t delta = 0;
};

struct LaneLink {
	SpscQueue<KnobTurn, 256> heard;  // Core -> ORAGE: a turn through ORAGE's deck
	SpscQueue<KnobTurn, 256> play;   // ORAGE -> Core: a turn of a slot played back
	std::atomic<int64_t> owner{-1};  // ORAGE's module id
	/// What Core's encoders play on ORAGE's page (for ORAGE's panel): the
	/// machine whose deck is open, -1 = ORAGE's own; and how many are pinned.
	std::atomic<int64_t> deckOn{-1};
	std::atomic<int> deckPins{0};
	/// ORAGE -> Core (2026-11-03): an effect pad is held in Note (encoders 1-4
	/// are that effect's while a machine's deck is open).
	std::atomic<bool> fxHeld{false};
	/// (2026-11-18, fix4) ORAGE -> Core: ORAGE shows a page of its own (a Device
	/// tab, Clip, Track): the eight encoders are ORAGE's there, the deck sleeps
	/// (it is back in Note). It used to keep them: Device on ORAGE, its tab on
	/// the display, the encoders turned the machine.
	std::atomic<bool> ownPage{false};
};

/// The ORAGEs of the rack (one is the rule; a few more are allowed).
struct LaneLinks {
	static constexpr int kMax = 4;
	std::atomic<LaneLink*> link[kMax] = {};

	bool claim(LaneLink* l, int64_t owner) {
		if (!l)
			return false;
		l->owner.store(owner, std::memory_order_relaxed);
		for (auto& c : link)
			if (c.load(std::memory_order_acquire) == l)
				return true;
		for (auto& c : link) {
			LaneLink* none = nullptr;
			if (c.compare_exchange_strong(none, l))
				return true;
		}
		return false;
	}
	void release(LaneLink* l) {
		for (auto& c : link) {
			LaneLink* me = l;
			c.compare_exchange_strong(me, nullptr);
		}
	}
	/// The link of module `owner`, nullptr = that module is no ORAGE.
	LaneLink* find(int64_t owner) const {
		if (owner < 0)
			return nullptr;
		for (const auto& c : link)
			if (LaneLink* l = c.load(std::memory_order_acquire))
				if (l->owner.load(std::memory_order_relaxed) == owner)
					return l;
		return nullptr;
	}
	/// Core (2026-11-03): a turn sent to a machine through any deck, told to
	/// every ORAGE (the one that records writes it; the others drop it).
	void tell(const KnobTurn& t) {
		for (auto& c : link)
			if (LaneLink* l = c.load(std::memory_order_acquire))
				l->heard.push(t);
	}
	/// Core: every turn the slots played back give (`send(turn)`).
	template <typename F>
	void drain(F&& send) {
		for (auto& c : link)
			if (LaneLink* l = c.load(std::memory_order_acquire)) {
				KnobTurn t;
				while (l->play.pop(t))
					send(t);
			}
	}
};
inline LaneLinks& laneLinks() {
	static LaneLinks l;
	return l;
}

/// A tap on a button of the upper row with ORAGE focused (its page shown):
/// what Core does. `tapped`: the machine of the button (its module id),
/// `tappedLive`: it has a LIVE page; `host`: ORAGE; `open`: the machine whose
/// deck is open (-1 none); `deck`: ORAGE's own button held.
/// (2026-11-18) The upper row chooses the machine from ORAGE as from every
/// page (the charter, rule 3): a plain tap goes to it. It used to open the
/// machine's deck, and the way out (Shift + its button) went to the other
/// page of the row (machines 9-16, Shift's place everywhere): ORAGE kept the
/// Push. The deck: ORAGE's own button held + the machine's button.
enum class OrageTap {
	Before,  // ORAGE's own button, nothing open: as before
	Open,    // ORAGE's button held + its button: its deck opens, the page stays ORAGE's
	Close,   // the same again, or ORAGE's own button: the encoders back to ORAGE
	Go,      // its button: go to that machine (as from every page)
	NoLive,  // ORAGE's button held + a machine without a LIVE page: said, the page stays
};
inline OrageTap orageTap(int64_t tapped, bool tappedLive, int64_t host, int64_t open, bool deck = false) {
	if (tapped == host)
		return open >= 0 ? OrageTap::Close : OrageTap::Before;
	if (!deck)
		return OrageTap::Go;
	if (!tappedLive)
		return OrageTap::NoLive;
	return tapped == open ? OrageTap::Close : OrageTap::Open;
}
/// (2026-11-18, fix4) ORAGE's own button held, for "the same again = back to
/// ORAGE". ORAGE's own button pressed closes the open deck at once (OrageTap::
/// Close), so the machine's button that follows saw nothing open and opened
/// the deck again: "the same again" never closed it. Core keeps here the deck
/// that was open when ORAGE's button went down and hands it to orageTap()
/// while the button is held. `index`: ORAGE's place on the row, -1 not held.
struct OrageHold {
	int index = -1;
	int64_t open = -1;
	bool held() const { return index >= 0; }
	/// ORAGE's button down (`openBefore`: the deck open before that press).
	void press(int i, int64_t openBefore) {
		index = i;
		open = openBefore;
	}
	void release(int i) {
		if (i == index)
			index = -1;
	}
	/// The deck orageTap() is to see: the one before ORAGE's press while held.
	int64_t openFor(int64_t openNow) const { return held() ? open : openNow; }
	/// After a machine's button with ORAGE held: what is open now.
	void after(int64_t openNow) {
		if (held())
			open = openNow;
	}
};
/// (lot2012 core2) A machine's button on ORAGE's page goes to that machine on
/// its RELEASE, not on its press: held + a scene button is that machine's LIVE
/// FX (core/LiveFx.hpp), and ORAGE keeps its page and its encoders. A tap, or a
/// hold with no scene, goes to the machine as before (the charter, rule 3).
struct OrageGo {
	int slot = -1;  // Core's slot of the button held, -1 = none
	void press(int s) { slot = s; }
	/// A scene button while it is held: a LIVE FX, no go.
	void scene() { slot = -1; }
	/// The button at `index` (its place on the row of `perPage`) let go: the
	/// slot to go to now, -1 = none.
	int release(int index, int perPage) {
		if (slot < 0 || perPage <= 0 || slot % perPage != index)
			return -1;
		const int s = slot;
		slot = -1;
		return s;
	}
};
/// What the free encoders of ORAGE's page play: the machine whose deck is
/// open (its eight LIVE encoders; `page` 1: LIVE 9-16), or nothing (ORAGE's
/// own encoders). `fxHeld`: an effect pad held on ORAGE, encoders 1-4 are
/// that effect's (ORAGE's own).
inline void orageBinds(int64_t open, DeckBind out[kDeckEncoders], int page = 0, bool fxHeld = false) {
	int base = page > 0 ? kDeckEncoders : 0;
	for (int n = 0; n < kDeckEncoders; n++)
		out[n] = fxHeld && open >= 0 && n < 4 ? DeckBind() : DeckBind::of(open, base + n);
}
/// The first line of ORAGE's display with a deck open (2026-11-03): what the
/// encoders play goes in the header's "edited" place (the charter: what the
/// encoders edit), the chain ("LP>RPT 1/8>REVERB", block 3) keeps its place.
/// `header`: ORAGE's two left blocks ("ORAGE  LP  NOTE  S2 INS"); `label`:
/// deckLabel(); `fx`: an effect pad held (its name stays, "LP+ENC>RACINE").
/// `out`: 34 characters at most, NUL included in `size`.
inline void orageHeader(const char* header, const char* label, bool fx, char* out, size_t size) {
	if (!size)
		return;
	out[0] = 0;
	const char* h = header ? header : "";
	// MACHINE  edited  WHERE  badges: the tokens are two spaces apart.
	const char* a = std::strstr(h, "  ");
	const char* b = a ? std::strstr(a + 2, "  ") : nullptr;
	char machine[24] = "ORAGE", edited[24] = "", rest[40] = "";
	if (a) {
		std::snprintf(machine, sizeof(machine), "%.*s", static_cast<int>(a - h), h);
		if (b)
			std::snprintf(edited, sizeof(edited), "%.*s", static_cast<int>(b - a - 2), a + 2);
		else
			std::snprintf(edited, sizeof(edited), "%s", a + 2);
		if (b)
			std::snprintf(rest, sizeof(rest), "%s", b + 2);
	}
	char e[48];
	if (fx && edited[0])
		std::snprintf(e, sizeof(e), "%s+%s", edited, label ? label : "");
	else
		std::snprintf(e, sizeof(e), "%s", label ? label : "");
	std::snprintf(out, size, "%s  %s%s%s", machine, e, rest[0] ? "  " : "", rest);
	// Trailing spaces of the fixed-width line go.
	size_t n = std::strlen(out);
	while (n > 0 && out[n - 1] == ' ')
		out[--n] = 0;
}

}  // namespace core
