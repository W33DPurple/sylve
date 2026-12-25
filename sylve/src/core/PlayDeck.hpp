#pragma once
// THE FINGER KEEPS ITS KNOB (2026-11-03): the eight encoders of the Session
// page play the machines of the rack, and of Push Core's console the machine
// whose button is held, without leaving the page. Pure C++17, no Rack header
// (tests/test_playdeck.cpp); Push Core does the Rack side (core/PushCore.cpp:
// which machine, the turns sent to it, the display, the patch).
//
// An encoder plays one LIVE encoder of one machine (core/Live.hpp: the eight
// encoders of the machine's Note page, each assignable by LEARN, and since
// 2026-11-03 its page 2, LIVE 9-16): a DeckBind, the machine's module id
// (Rack's, which a saved patch keeps) and the LIVE encoder. What it plays
// comes, in this order, from
//   1. its PIN: Shift + the finger held on the encoder half a second without
//      turning (kPinSeconds; Shift held at the touch and still held then)
//      pins it to what it plays, at that moment; it stays after the finger
//      leaves. The same gesture again = unpinned. (Until 2026-11-03 a tap
//      pinned: a brush pinned too; it no longer does.) A pin of a machine no
//      longer in the rack sleeps (the encoder follows the page) and wakes
//      when it comes back. Saved with the patch, in the Undo. On the display
//      its name is in brackets: "[Cutoff]".
//   2. the FINGER on it: touched, it keeps what it played at the touch until
//      the finger leaves, whatever machine is chosen meanwhile (touch encoder
//      1 on RACINE's Cutoff, choose FORET: 2-8 are FORET's, 1 stays RACINE's
//      Cutoff until it is let go);
//   3. the PAGE: Deck::follow(), what the page asks of its free encoders now
//      (the Session page: the chosen machine's eight LIVE encoders, or LIVE 1
//      of the machine on each pad column; the console: the machine held, or
//      nothing = the console's own encoder).
// A hold with Shift is told from Shift + a turn (fine) by the turn: a touch
// that turned never pins.
//
// PAGE 2 (2026-11-03): Shift + Right on the deck = the machines' LIVE 9-16
// (Deck::page 1), Shift + Left = back to LIVE 1-8. The binds of the page add
// 8 to the LIVE encoder; a finger or a pin keeps the one it had.
#include "Undo.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr int kDeckEncoders = 8;
constexpr int kDeckSlots = 16;       // the LIVE encoders a machine has (core::kLiveAll: two pages)
constexpr double kPinSeconds = 0.5;  // Shift + a finger held that long, unturned: pinned (or freed)
/// (2026-11-05, live) Not a LIVE encoder: the machine's level on the mixer
/// channel that carries it (the VOLUMES page of the Session page's rack view).
constexpr int kDeckVolume = 64;  // (never a LIVE encoder: those are 0-15)

/// What an encoder plays: LIVE encoder `slot` of the machine `id`.
struct DeckBind {
	int64_t id = -1;   // the module id; -1 = nothing (the page's own encoder)
	int8_t slot = -1;  // its LIVE encoder, 0-15 (8-15: page 2)

	static DeckBind of(int64_t id, int slot) {
		DeckBind b;
		if (id >= 0 && ((slot >= 0 && slot < kDeckSlots) || slot == kDeckVolume)) {
			b.id = id;
			b.slot = static_cast<int8_t>(slot);
		}
		return b;
	}
	bool on() const { return id >= 0 && ((slot >= 0 && slot < kDeckSlots) || slot == kDeckVolume); }
	/// (2026-11-05) The machine's mixer level, not one of its LIVE encoders.
	static DeckBind volume(int64_t id) { return of(id, kDeckVolume); }
	bool isVolume() const { return id >= 0 && slot == kDeckVolume; }
	/// One of the machine's LIVE encoders (what liveShown names, askLiveTurn turns).
	bool isLive() const { return on() && !isVolume(); }
	bool operator==(const DeckBind& b) const { return on() == b.on() && (!on() || (id == b.id && slot == b.slot)); }
	bool operator!=(const DeckBind& b) const { return !(*this == b); }
};

/// The pins: plain data, copied whole by the Undo.
struct DeckPins {
	DeckBind pin[kDeckEncoders];
	int count() const {
		int n = 0;
		for (const DeckBind& b : pin)
			n += b.on();
		return n;
	}
	bool any() const { return count() > 0; }
};

struct Deck {
	DeckBind free[kDeckEncoders];  // what the page asks (follow())
	DeckBind held[kDeckEncoders];  // what each one played when the finger came
	DeckPins pins;
	uint8_t touched = 0;   // bit n: a finger on encoder n
	uint8_t turned = 0;    // bit n: turned since its finger came
	uint8_t shiftTap = 0;  // bit n: Shift was held when its finger came (and the hold has not pinned yet)
	double since[kDeckEncoders] = {};  // when each finger came
	int page = 0;          // 0: LIVE 1-8, 1: LIVE 9-16 (Shift + Left / Right)
	UndoStack<DeckPins> undo;

	static bool valid(int n) { return n >= 0 && n < kDeckEncoders; }
	static uint8_t bit(int n) { return static_cast<uint8_t>(1u << n); }

	/// What the page asks of its free encoders now.
	void follow(const DeckBind page[kDeckEncoders]) {
		for (int n = 0; n < kDeckEncoders; n++)
			free[n] = page[n];
	}
	/// `asleep` bit n: the pin of encoder n is a machine not in the rack.
	DeckBind at(int n, uint8_t asleep = 0) const {
		if (!valid(n))
			return DeckBind();
		if (pins.pin[n].on() && !(asleep & bit(n)))
			return pins.pin[n];
		if (touched & bit(n))
			return held[n];
		return free[n];
	}
	bool pinned(int n) const { return valid(n) && pins.pin[n].on(); }
	/// It plays something else than its page asks (a finger or a pin keeps it).
	bool kept(int n, uint8_t asleep = 0) const { return valid(n) && at(n, asleep) != free[n]; }

	/// What a hold did: nothing, a pin, a pin taken off, Shift + a hold on an
	/// encoder that plays nothing.
	enum Tap { NONE, PINNED, UNPINNED, EMPTY };

	/// A finger on (`down`) or off encoder `n`; `shift`: Shift held now;
	/// `now`: the time in seconds (the hold that pins: hold()). A touch never
	/// pins by itself any more (2026-11-03): always NONE.
	Tap touch(int n, bool down, bool shift, uint8_t asleep = 0, double now = 0.0) {
		if (!valid(n))
			return NONE;
		if (down) {
			if (touched & bit(n))
				return NONE;  // told twice
			held[n] = at(n, asleep);
			touched |= bit(n);
			turned &= static_cast<uint8_t>(~bit(n));
			shiftTap = shift ? static_cast<uint8_t>(shiftTap | bit(n)) : static_cast<uint8_t>(shiftTap & ~bit(n));
			since[n] = now;
			return NONE;
		}
		touched &= static_cast<uint8_t>(~bit(n));
		shiftTap &= static_cast<uint8_t>(~bit(n));
		turned &= static_cast<uint8_t>(~bit(n));
		return NONE;
	}
	/// Encoder `n` is held with Shift long enough, never turned.
	bool holding(int n, double now) const {
		return valid(n) && (touched & shiftTap & bit(n)) && !(turned & bit(n)) && now - since[n] >= kPinSeconds;
	}
	/// At each frame: Shift + a finger held kPinSeconds on an encoder, unturned,
	/// Shift still held (`shift`), pins it (or frees it); once a touch.
	/// `which`: that encoder (-1 none); one a call, the next one at the next.
	Tap hold(double now, bool shift, int& which) {
		which = -1;
		if (!shift) {
			shiftTap = 0;  // Shift let go before the half second: no pin this touch
			return NONE;
		}
		for (int n = 0; n < kDeckEncoders; n++)
			if (holding(n, now)) {
				which = n;
				shiftTap &= static_cast<uint8_t>(~bit(n));
				return toggle(n);
			}
		return NONE;
	}
	/// The pin of encoder `n` on (what its finger holds) or off, in the Undo.
	Tap toggle(int n) {
		if (!valid(n))
			return NONE;
		if (pins.pin[n].on()) {
			if (DeckPins* s = undo.keep("encoder %d unpinned", n + 1))
				*s = pins;
			pins.pin[n] = DeckBind();
			return UNPINNED;
		}
		if (!held[n].on())
			return EMPTY;
		if (DeckPins* s = undo.keep("encoder %d pinned", n + 1))
			*s = pins;
		pins.pin[n] = held[n];
		return PINNED;
	}
	/// Shift + Left / Right: page 1 or 2 of the machines' LIVE encoders.
	/// False: it was there already.
	bool setPage(int p) {
		p = p > 0 ? 1 : 0;
		if (page == p)
			return false;
		page = p;
		return true;
	}
	/// Encoder `n` turned (a touch that turned never pins).
	void turn(int n) {
		if (valid(n))
			turned |= bit(n);
	}
	/// The fingers are gone (the page left under them): nothing is pinned.
	void untouch() { touched = turned = shiftTap = 0; }
	/// Undo (`redo`: Shift + Undo) of the pins. False: nothing to take back.
	bool undoPins(bool redo, char* msg, size_t size) {
		DeckPins live = pins;
		bool ok = redo ? undo.redo(live, msg, size) : undo.undo(live, msg, size);
		if (ok)
			pins = live;
		return ok;
	}
	/// The patch (Push Core writes them in JSON): the eight pins, id -1 = none.
	void savePins(int64_t ids[kDeckEncoders], int slots[kDeckEncoders]) const {
		for (int n = 0; n < kDeckEncoders; n++) {
			ids[n] = pins.pin[n].on() ? pins.pin[n].id : -1;
			slots[n] = pins.pin[n].on() ? pins.pin[n].slot : -1;
		}
	}
	/// A patch of before the pins has none: every encoder follows its page.
	void loadPins(const int64_t ids[kDeckEncoders], const int slots[kDeckEncoders]) {
		for (int n = 0; n < kDeckEncoders; n++)
			pins.pin[n] = DeckBind::of(ids[n], slots[n]);
		undo.clear();
		untouch();
	}
	void clearPins() {
		pins = DeckPins();
		undo.clear();
		untouch();
	}
};

/// The Session page: what its free encoders play. `chosen`: the machine
/// chosen (its module id, -1 none); `rack`: the rack view; `column[n]`: the
/// machine on pad column n when it has a LIVE page (-1 otherwise). The
/// chosen machine's eight LIVE encoders, or (the rack view, or no machine
/// chosen) LIVE 1 of the machine of each column.
/// `page` 1 (2026-11-03): LIVE 9-16 of the machine, LIVE 9 of each column.
inline void sessionBinds(int64_t chosen, bool rack, const int64_t column[kDeckEncoders], DeckBind out[kDeckEncoders], int page = 0) {
	int base = page > 0 ? kDeckEncoders : 0;
	for (int n = 0; n < kDeckEncoders; n++)
		out[n] = chosen >= 0 && !rack ? DeckBind::of(chosen, base + n) : DeckBind::of(column[n], base);
}

/// (2026-11-05, live) The Session page's rack view, page 2 = VOLUMES: encoder
/// n = the level of the machine on pad column n (its module id, -1 none).
inline void volumeBinds(const int64_t column[kDeckEncoders], DeckBind out[kDeckEncoders]) {
	for (int n = 0; n < kDeckEncoders; n++)
		out[n] = DeckBind::volume(column[n]);
}

/// Push Core's console: the machine whose button is held (its eight LIVE
/// encoders), LIVE 2/2 (LIVE 1 of the machine on channel n), or nothing (the
/// console's own encoders). `mode`: 0 the console, 1 a button held, 2 LIVE 2/2
/// (core::LiveConsole::Encoders).
inline void consoleBinds(int mode, int64_t held, const int64_t channel[kDeckEncoders], DeckBind out[kDeckEncoders], int page = 0) {
	int base = page > 0 ? kDeckEncoders : 0;
	for (int n = 0; n < kDeckEncoders; n++)
		out[n] = mode == 1 ? DeckBind::of(held, base + n) : mode == 2 ? DeckBind::of(channel[n], base) : DeckBind();
}

/// The two lines over an encoder: the name of the LIVE encoder, "RAC:Cuto"
/// when its machine is not the one the page plays (`foreign`); pinned, the
/// name in brackets ("[Cutoff]", "[RAC:Cu]"; 2026-11-03: it was a "^" before
/// the value, too discreet). Eight characters each.
inline void deckColumn(const char* machine, bool foreign, bool pinned, const char* name, const char* value,
                       char nameOut[16], char valueOut[16]) {
	char n[24];
	if (foreign && machine && machine[0])
		std::snprintf(n, sizeof(n), "%.3s:%s", machine, name ? name : "");
	else
		std::snprintf(n, sizeof(n), "%s", name ? name : "");
	if (pinned)
		std::snprintf(nameOut, 16, "[%.6s]", n);
	else
		std::snprintf(nameOut, 16, "%.8s", n);
	std::snprintf(valueOut, 16, "%s", value ? value : "");
	nameOut[8] = 0;
	valueOut[8] = 0;
}

/// "PIN 1 3 8" (the encoders pinned), "" when none.
inline void pinsText(const DeckPins& p, char* out, size_t size) {
	if (!size)
		return;
	out[0] = 0;
	if (!p.any())
		return;
	size_t at = static_cast<size_t>(std::snprintf(out, size, "PIN"));
	for (int n = 0; n < kDeckEncoders && at < size; n++)
		if (p.pin[n].on())
			at += static_cast<size_t>(std::snprintf(out + at, size - at, " %d", n + 1));
}

/// What the encoders play, for line 1 (2026-11-03): "ENC>RACINE", "ENC>RACINE
/// P2" (page 2), "ENC>RACINE ^2" (two pinned), "PIN 1 3" (pins only:
/// `machine` null or empty), "" (nothing).
inline void deckLabel(const char* machine, int page, const DeckPins& p, char* out, size_t size) {
	if (!size)
		return;
	if (!machine || !machine[0]) {
		pinsText(p, out, size);
		return;
	}
	char pins[8] = "";
	if (p.any())
		std::snprintf(pins, sizeof(pins), " ^%d", p.count());
	std::snprintf(out, size, "ENC>%s%s%s", machine, page > 0 ? " P2" : "", pins);
}

/// Two Undo stacks behind one Undo button (the edits of the scenes and the
/// pins on the Session page, the console and its pins): the order of the
/// gestures, so that Undo takes back the last one, whichever. Stack 0 is the
/// page's own (when the order has nothing to say, it goes first, as before).
struct UndoOrder {
	static constexpr int kMax = 64;
	uint8_t past[kMax] = {};
	uint8_t future[kMax] = {};
	int pastCount = 0;
	int futureCount = 0;

	unsigned seen0 = 0;  // stack 0's serial when last looked at

	/// Stack 0 keeps its gestures without telling (its serial: one more at
	/// each keep): those made since the last look come in the order now. Call
	/// it before a keep of stack 1 and before Undo.
	void sync(unsigned serial0) {
		unsigned d = serial0 - seen0;
		for (unsigned i = 0; i < d && i < static_cast<unsigned>(kMax); i++)
			kept(0);
		seen0 = serial0;
	}
	/// After an Undo or a Redo of stack 0 (its serial moved): no gesture.
	void saw(unsigned serial0) { seen0 = serial0; }
	/// A gesture kept in stack `who` (0 or 1): what could be redone is gone.
	void kept(int who) {
		if (pastCount == kMax) {
			std::memmove(past, past + 1, kMax - 1);
			pastCount--;
		}
		past[pastCount++] = static_cast<uint8_t>(who ? 1 : 0);
		futureCount = 0;
	}
	void clear() { pastCount = futureCount = 0; }
	/// Undo: the stack to take back from (-1 = neither has anything). `can0`,
	/// `can1`: what each stack can undo.
	int undo(bool can0, bool can1) {
		int who = -1;
		while (pastCount > 0 && who < 0) {
			int w = past[--pastCount];
			if (w == 0 ? can0 : can1)
				who = w;
		}
		if (who < 0)
			who = can0 ? 0 : can1 ? 1 : -1;  // the order forgot (a stack cleared, a ring full)
		if (who >= 0 && futureCount < kMax)
			future[futureCount++] = static_cast<uint8_t>(who);
		return who;
	}
	/// Redo (Shift + Undo): the same, the other way.
	int redo(bool can0, bool can1) {
		int who = -1;
		while (futureCount > 0 && who < 0) {
			int w = future[--futureCount];
			if (w == 0 ? can0 : can1)
				who = w;
		}
		if (who < 0)
			who = can0 ? 0 : -1;  // never a pin the order no longer knows
		if (who >= 0) {
			if (pastCount == kMax) {
				std::memmove(past, past + 1, kMax - 1);
				pastCount--;
			}
			past[pastCount++] = static_cast<uint8_t>(who);
		}
		return who;
	}
};

}  // namespace core
