#pragma once
// THE LIVE PAGE of the seven machines (lot 3, 26/10/2026; the charter, § 11).
// Pure C++17, no Rack header (tests/test_live.cpp). The Rack side (the "LIVE"
// submenu of the module's right-click menu, the patch) is facades/LiveMenu.hpp.
//
// The LIVE page is no new page: it is the eight encoders of Note, the ones
// that already play the machine. By default each stays exactly what it was
// (the same control, the same name, the same Shift). The player may put any
// setting of the machine's MOD table (core/ModIn.hpp, every key of every tab:
// nothing described a second time) in the place of one of them:
//
//   * LEARN: a finger on encoder n in Note, then Device: "LIVE 3: TURN A
//     CONTROL"; the first control turned in any tab (its value does not move)
//     takes the place of encoder n ("LIVE 3 > FILTRE:A:RESO"). Note (or the
//     same gesture again) = learn off. The LEARN of the MOD jacks, with the
//     encoder itself in the place of the pad.
//   * Delete held + a finger on encoder n in Note = back to what it was
//     ("LIVE 3 > Drive (default)").
//   * The right-click menu of the module: LIVE > encoder n > tab > control,
//     or Default.
//
// An encoder given a setting turns it as its tab does (the same value, the
// same law, Shift fine, a step held = its lock where the tab locks, the
// machine's Undo); the display of Note shows its name and value in place of
// the old one. What is assigned (LiveAssign) is the player's layout, like the
// MOD jacks: saved with the patch by key ("live": [key | null] x 8), kept by
// the Undo, never in the scenes nor in the machine's bank. An old patch has
// no "live": every encoder is what it was.
//
// LiveShown: what a machine shows of its LIVE page to the others (Push Core's
// console, the panel's menu, later the panel's editor), written at each
// redraw by the audio thread, read by any thread (two buffers, as the
// console's texts).
//
// PAGE 2 (2026-11-03, the night of live play): eight LIVE encoders more,
// LIVE 9-16, played by Push Core's deck (core/PlayDeck.hpp: Shift + Right on
// the Session page, ORAGE's page or the console with a machine's button held)
// and never by the machine's own Note page. They have no control of their own:
// each is a setting given by LEARN (a finger on it on the deck + Device: Core
// arms it, the machine is shown, turn a control in a tab), by the menu
// (LIVE > Encoder 9-16), or the machine's default for it (`def`: FORET's
// eight track levels, ORAGE's family levels; nothing elsewhere: "--").
// Delete + a finger on it on the deck = back to its default. Saved in the
// same "live" array (16 keys when page 2 holds something, 8 as before when
// not); kept by the Undo with page 1 (LiveAssign). An old patch: page 2 at
// its defaults, page 1 untouched.
#include "ModIn.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr int kLiveSlots = push::kEncoders;  // page 1: the eight encoders of Note
constexpr int kLiveAll = 2 * kLiveSlots;     // with page 2 (LIVE 9-16, the deck only)
constexpr int kLiveText = 12;  // a name or a value, NUL included (8 shown)

/// What the player put on the LIVE page: plain data, copied whole by the Undo.
struct LiveAssign {
	int16_t target[kLiveAll];  // index in the machine's ModTable, -1 = the encoder's own (the default)
	LiveAssign() { clear(); }
	void clear() {
		for (int16_t& t : target)
			t = -1;
	}
	bool any() const {
		for (int16_t t : target)
			if (t >= 0)
				return true;
		return false;
	}
	/// Page 2 holds something of the player's (the patch writes 16 keys then).
	bool anyPage2() const {
		for (int s = kLiveSlots; s < kLiveAll; s++)
			if (target[s] >= 0)
				return true;
		return false;
	}
	bool same(const LiveAssign& b) const {
		for (int s = 0; s < kLiveAll; s++)
			if (target[s] != b.target[s])
				return false;
		return true;
	}
};

/// The eight encoders as the others read them (any thread).
struct LiveShown {
	struct Page {
		char name[kLiveAll][kLiveText];
		char value[kLiveAll][kLiveText];
		int16_t target[kLiveAll];
	};
	Page page[2] = {};
	std::atomic<int> front{0};
	std::atomic<bool> on{false};  // the machine has a LIVE page

	/// Audio thread: the back buffer to fill, then done().
	Page& back() { return page[1 - front.load(std::memory_order_relaxed)]; }
	void done() { front.store(1 - front.load(std::memory_order_relaxed), std::memory_order_release); }
	const Page& read() const { return page[front.load(std::memory_order_acquire)]; }
};

struct Live {
	LiveAssign a;
	int learning = -1;    // the encoder learning, -1 none
	int lastLearned = -1;
	uint8_t touched = 0;  // the encoders of the LIVE page under a finger (bit n)

	// The asks of the right-click menu (UI thread), taken on the audio thread;
	// what the panel shows (publish()).
	std::atomic<int> ask{-1};
	std::atomic<int> shownTarget[kLiveAll];
	/// Page 2: the machine's default setting of LIVE 9-16 (an index of its
	/// table, -1 = none), set once at construction; not the player's (never
	/// saved, never undone). Page 1 has none: its default is its own control.
	int16_t def[kLiveAll];

	Live() {
		for (auto& t : shownTarget)
			t.store(-1, std::memory_order_relaxed);
		for (int16_t& d : def)
			d = -1;
	}

	static bool valid(int s) { return s >= 0 && s < kLiveAll; }
	static bool page2(int s) { return s >= kLiveSlots && s < kLiveAll; }
	/// The setting encoder `s` turns: the player's, else the default of page 2.
	int effective(int s) const { return !valid(s) ? -1 : a.target[s] >= 0 ? a.target[s] : def[s]; }
	bool assigned(int s) const { return effective(s) >= 0; }
	int target(int s) const { return effective(s); }
	/// The setting encoder `s` was given, nullptr = its own.
	const ModTarget* targetOf(const ModTable& table, int s) const {
		int i = effective(s);
		return i >= 0 && table.valid(i) ? &table.t[i] : nullptr;
	}
	/// Page 2: LIVE 9-16's default is the setting `index` of the table.
	void setDefault(int s, int index) {
		if (page2(s))
			def[s] = static_cast<int16_t>(index);
	}

	// --- the gestures ------------------------------------------------------------------
	/// A finger on (or off) encoder `s` while the LIVE page is up.
	void touch(int s, bool down) {
		if (s < 0 || s >= kLiveSlots)
			return;
		uint8_t bit = static_cast<uint8_t>(1u << s);
		touched = down ? static_cast<uint8_t>(touched | bit) : static_cast<uint8_t>(touched & ~bit);
	}
	/// The fingers are gone (another mode, the focus lost).
	void untouch() { touched = 0; }
	/// Device pressed while the LIVE page is up: a finger on an encoder = LEARN
	/// for that encoder (the lowest one touched); the same again = off. The
	/// encoder learning, -1 none (nothing touched: Device as ever).
	int arm() {
		if (!touched)
			return -1;
		int s = 0;
		while (!(touched >> s & 1u))
			s++;
		learning = learning == s ? -1 : s;
		return s;
	}
	void cancel() { learning = -1; }
	/// Push Core's deck: LEARN for LIVE encoder `s` (page 2: no finger on the
	/// machine's own encoders tells it); the same again = off.
	int armSlot(int s) {
		if (!valid(s))
			return -1;
		learning = learning == s ? -1 : s;
		return learning;
	}
	/// Learning, and the control turned is a setting of the table.
	bool learnWants(const ModTable& table, int ref) const { return learning >= 0 && table.findRef(ref) >= 0; }
	/// The setting `ref` takes the place of the encoder learning (its value
	/// does not move: the machine does not turn it); learning ends.
	bool learnTurn(const ModTable& table, int ref) {
		int i = table.findRef(ref);
		if (learning < 0 || i < 0)
			return false;
		a.target[learning] = static_cast<int16_t>(i);
		lastLearned = learning;
		learning = -1;
		return true;
	}
	/// Encoder `s` back to its own control (Delete + a finger on it).
	void reset(int s) {
		if (valid(s))
			a.target[s] = -1;  // page 2: back to its default
		if (learning == s)
			learning = -1;
	}

	// --- the words ------------------------------------------------------------------------
	static void slotName(int s, char* out, size_t size) { std::snprintf(out, size, "LIVE %d", s + 1); }
	/// "LIVE 3: TURN A CONTROL" while learning, "" otherwise.
	void learnText(char* out, size_t size) const {
		if (learning < 0) {
			if (size)
				out[0] = 0;
			return;
		}
		std::snprintf(out, size, "LIVE %d: TURN A CONTROL", learning + 1);
	}
	/// "LIVE 3 > FILTRE:A:RESO", or "LIVE 3 > Drive (default)" with the name
	/// of the encoder's own control.
	void assignedText(int s, const ModTable& table, const char* ownName, char* out, size_t size) const {
		if (valid(s) && a.target[s] >= 0 && table.valid(a.target[s])) {
			char w[40];
			table.where(a.target[s], w, sizeof(w));
			std::snprintf(out, size, "LIVE %d > %s", s + 1, w);
		}
		else if (page2(s) && table.valid(def[s])) {
			char w[40];
			table.where(def[s], w, sizeof(w));
			std::snprintf(out, size, "LIVE %d > %s (default)", s + 1, w);
		}
		else if (page2(s))
			std::snprintf(out, size, "LIVE %d > nothing (default)", s + 1);
		else
			std::snprintf(out, size, "LIVE %d > %s (default)", s + 1, ownName && ownName[0] ? ownName : "its own");
	}
	/// The name over an encoder given a setting: the setting's name as its tab
	/// shows it, the element in front when it is one ("A:Reso", "3:Decay";
	/// "*" = the one selected: the name alone). Eight characters at most.
	static void nameOf(const ModTarget& m, char* out, size_t size) {
		if (m.prefix[0] && m.prefix[0] != '*')
			std::snprintf(out, size, "%s:%s", m.prefix, m.name);
		else
			std::snprintf(out, size, "%s", m.name);
		if (size > static_cast<size_t>(push::kDisplayColumnWidth))
			out[push::kDisplayColumnWidth] = 0;
	}

	// --- the menu of the panel (UI thread) and what it shows ----------------------------
	/// UI thread: encoder `s` to setting `index` of the table (-1 = its own).
	/// The ask's encoder, as takeAsk() gives it: 0-7 page 1, kLiveSlots = all
	/// (as before page 2), kLiveSlots + 1 + k = LIVE 9 + k (page 2).
	void askSet(int s, int index) {
		if (!valid(s))
			return;
		int w = s < kLiveSlots ? s : s + 1;
		ask.store((w << 16) | ((index + 1) & 0xFFFF), std::memory_order_release);
	}
	/// UI thread: the sixteen back to their own (page 2: their defaults).
	void askAll() { ask.store(kLiveSlots << 16, std::memory_order_release); }
	/// The LIVE encoder of an ask taken (-1: all of them).
	static int askedSlot(int w) { return w < kLiveSlots ? w : w == kLiveSlots ? -1 : w - 1; }
	/// Audio thread: the menu's ask, if any (the machine keeps its Undo, then
	/// applyAsk()); `s` = kLiveSlots: all back to their own.
	bool takeAsk(int& s, int& index) {
		// Polled at audio rate. Only exchange when the menu has published a request.
		const int v = ask.load(std::memory_order_relaxed) == -1 ? -1 : ask.exchange(-1, std::memory_order_acq_rel);
		if (v < 0)
			return false;
		s = v >> 16;
		index = (v & 0xFFFF) - 1;
		return s >= 0 && s <= kLiveAll;
	}
	void applyAsk(int s, int index, const ModTable& table) {
		int k = askedSlot(s);
		if (k < 0)
			a.clear();
		else if (valid(k))
			a.target[k] = static_cast<int16_t>(table.valid(index) ? index : -1);
	}
	/// The machine's words for an ask taken: "LIVE 3 > FILTRE:A:RESO", "LIVE: all default".
	void askText(int s, const ModTable& table, const char* ownName, char* out, size_t size) const {
		int k = askedSlot(s);
		if (k < 0)
			std::snprintf(out, size, "LIVE: the 16 encoders back to their own");
		else
			assignedText(k, table, ownName, out, size);
	}
	/// At each redraw: what the panel reads.
	void publish() {
		for (int s = 0; s < kLiveAll; s++)
			shownTarget[s].store(a.target[s], std::memory_order_relaxed);
	}

	// --- the patch, by key ------------------------------------------------------------------
	const char* targetKey(int s, const ModTable& table) const {
		return assigned(s) && table.valid(a.target[s]) ? table.t[a.target[s]].key : "";
	}
	/// A key saved (unknown or empty = the encoder's own).
	void setTargetKey(int s, const ModTable& table, const char* key) {
		if (valid(s))
			a.target[s] = static_cast<int16_t>(table.find(key));
	}
};

/// The display while LEARN waits: the right half of line 1 (the two blocks).
inline void liveLearnLine(const Live& live, Canvas& cv) {
	if (live.learning < 0)
		return;
	char t[40];
	live.learnText(t, sizeof(t));
	cv.setBlock(0, 2, t);
	cv.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
}

/// Push Core's console (Volume) and the LIVE pages: two gestures more, and
/// nothing else changes (no gesture, the console as before).
///   * a machine's button (the upper row) held: the eight encoders are its
///     LIVE page, the scene buttons its eight scenes (on its next bar); let
///     go = the console as it was. The press itself still gives it the Push,
///     as before; Mute / Solo + its button as before.
///   * MIX pressed while MIX is shown (it did nothing): LIVE 2/2, encoder n =
///     LIVE 1 of the machine on channel n; MIX again, or another tab = back.
struct LiveConsole {
	int held = -1;          // the slot whose button is held, -1 none
	bool overview = false;  // MIX 2/3 LIVE
	enum Encoders { CONSOLE, HELD, OVERVIEW };

	/// A button of the upper row (slot `slot`), `live`: that machine has a LIVE page.
	void slotButton(int slot, bool down, bool live) {
		if (down)
			held = live ? slot : -1;
		else if (held == slot)
			held = -1;
	}
	/// A tab of the console's row (`shown`: the tab shown). True = taken
	/// here (MIX on MIX: LIVE in or out); false = the console's own, as ever.
	bool tab(int t, int shown) {
		if (t == 0 && shown == 0) {
			overview = !overview;
			return true;
		}
		overview = false;
		return false;
	}
	/// What the eight encoders turn now.
	Encoders encoders() const { return held >= 0 ? HELD : overview ? OVERVIEW : CONSOLE; }
	/// The scene buttons are the held machine's.
	bool scenes() const { return held >= 0; }
	/// The console's page leaves (another page, Note): the hold goes, LIVE 2/2 stays.
	void release() { held = -1; }
};

}  // namespace core
