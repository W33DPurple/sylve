#pragma once
// The eight tabs of Device and the first line of the display: the same on the
// seven machines (the unified charter, § 2 and § 5). Pure C++17, no Rack
// dependency, nothing allocated (tests/test_charter.cpp).
//
// A machine declares its tabs in a TabSet: for each of the eight standard tabs
// (SOURCE, FILTRE, AMPLI, FX, MOD, PAS, MACHINE, +), how many sub-pages it has
// there (0 = the tab is dark and skipped, at its place), and the name of its
// own "+" tab ("SOUND", "KIT", "STYLE"...). The pages are numbered flat, from
// 1, tab after tab: RACINE with SOURCE 2 pages and the seven others 1 page has
// pages 1-2 = SOURCE 1/2 and 2/2, 3 = FILTRE, ..., 9 = +. Page 0 = no page up.
//
//   the row above the pads, while a page is up = the eight tabs: the tab shown
//            lit, the others dim, a tab the machine has not dark (drawTabs);
//            a press = that tab, on the sub-page it was left on (TabNav::press);
//   Device   (Push Core asks the machine: Instrument::kDeviceNext) = the next
//            sub-page of the same tab, round (TabNav::next); with no page up,
//            the tab shown last (TabNav::open);
//   Add Effect = the FX tab directly (TabNav::press(TAB_FX));
//   line 4 of the display = the eight names, the one shown in brackets
//            (tabsLine, written with Canvas::setBottom);
//   line 1   = the common header (header(): "RACINE  A:REESE  FILTRE 1/2  /2").
#include "Shared.hpp"
#include "Fence.hpp"  // (corr2 surface) no word on a slot of the display

#include <cstdio>
#include <cstring>

namespace core {

enum Tab : uint8_t { TAB_SOURCE, TAB_FILTRE, TAB_AMPLI, TAB_FX, TAB_MOD, TAB_PAS, TAB_MACHINE, TAB_PLUS, TAB_COUNT };
constexpr const char* kTabNames[TAB_COUNT] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "MACHINE", "+"};

struct TabSet {
	uint8_t pages[TAB_COUNT];  // sub-pages of each tab, 0 = the machine has no such tab
	const char* plusName;      // what "+" is on this machine ("SOUND"), <= 7 characters
	/// (2026-11-05, the live batch) The machine's own name of each tab, at the
	/// place of the charter's (ECORCE: INPUT CUT GLUE EQ ENERGY - LIMIT), <= 7
	/// characters; nullptr (every machine before) = kTabNames. "+" keeps plusName.
	const char* const* names = nullptr;

	/// The name of tab `t` as line 4 and the header write it: "FILTRE",
	/// "+SOUND", or the machine's own.
	void tabName(int t, char* out, size_t size) const {
		if (t == TAB_PLUS)
			std::snprintf(out, size, "+%s", plusName ? plusName : "");
		else if (t >= 0 && t < TAB_COUNT)
			std::snprintf(out, size, "%s", names && names[t] && names[t][0] ? names[t] : kTabNames[t]);
		else if (size)
			out[0] = 0;
	}
	bool active(int tab) const { return tab >= 0 && tab < TAB_COUNT && pages[tab] > 0; }
	/// Pages in all (page 0, none, not counted).
	int total() const {
		int n = 0;
		for (uint8_t p : pages)
			n += p;
		return n;
	}
	/// The flat page of sub-page `sub` (0-based) of `tab`, 0 = none.
	int page(int tab, int sub = 0) const {
		if (!active(tab))
			return 0;
		int n = 1;
		for (int t = 0; t < tab; t++)
			n += pages[t];
		return n + (sub < 0 ? 0 : (sub >= pages[tab] ? pages[tab] - 1 : sub));
	}
	/// The tab of flat page `p` (-1 for page 0 or a page past the end).
	int tabOf(int p) const {
		if (p < 1)
			return -1;
		int n = 1;
		for (int t = 0; t < TAB_COUNT; t++) {
			if (p < n + pages[t])
				return t;
			n += pages[t];
		}
		return -1;
	}
	/// Its sub-page within the tab, 0-based.
	int subOf(int p) const {
		int t = tabOf(p);
		return t < 0 ? 0 : p - page(t, 0);
	}
	/// Count the pages Device visits, keeping absolute IDs for direct shortcuts.
	template <class Hidden>
	void walkTitle(int p, char* out, size_t size, Hidden hidden, const char* detail = "") const {
		const int t = tabOf(p);
		if (t < 0 || hidden(p)) {
			std::snprintf(out, size, "%s", *detail ? detail : (t < 0 ? "" : kTabNames[t]));
			return;
		}
		int rank = 0, count = 0;
		const int first = page(t);
		for (int q = first; q < first + pages[t]; ++q)
			if (!hidden(q)) {
				++count;
				if (q <= p) ++rank;
			}
		char name[12];
		tabName(t, name, sizeof(name));
		if (count > 1)
			std::snprintf(out, size, "%s %d/%d%s%s", name, rank, count, *detail ? " " : "", detail);
		else
			std::snprintf(out, size, "%s", name);
	}
	/// "FILTRE", "SOURCE 2/2", "+SOUND".
	void title(int p, char* out, size_t size) const {
		int t = tabOf(p);
		if (t < 0) {
			if (size)
				out[0] = 0;
			return;
		}
		char name[12];
		tabName(t, name, sizeof(name));
		if (pages[t] > 1)
			std::snprintf(out, size, "%s %d/%d", name, subOf(p) + 1, pages[t]);
		else
			std::snprintf(out, size, "%s", name);
	}
};

/// Where a machine is in its tabs: the page up (0 = none) and the sub-page
/// each tab was left on. Plain data, kept by the machine's surface.
struct TabNav {
	int shown = 0;                   // the flat page up, 0 = none
	int lastTab = -1;                // the tab shown last (Device reopens it)
	uint8_t sub[TAB_COUNT] = {};     // the sub-page each tab was left on

	int tab(const TabSet& s) const { return s.tabOf(shown); }
	bool open() const { return shown > 0; }
	/// Shows flat page `p` (0 = closes the pages), remembering where its tab is.
	void show(const TabSet& s, int p) {
		int t = s.tabOf(p);
		if (t < 0) {
			shown = 0;
			return;
		}
		shown = p;
		lastTab = t;
		sub[t] = static_cast<uint8_t>(s.subOf(p));
	}
	/// A button of the row above the pads while a page is up, or Add Effect
	/// (TAB_FX): that tab on the sub-page it was left on. False: the machine
	/// has no such tab (nothing changes).
	bool press(const TabSet& s, int t) {
		if (!s.active(t))
			return false;
		show(s, s.page(t, sub[t]));
		return true;
	}
	/// The page Device opens when none is up: the tab shown last, else the
	/// first tab the machine has.
	int reopen(const TabSet& s) const {
		if (s.active(lastTab))
			return s.page(lastTab, sub[lastTab]);
		for (int t = 0; t < TAB_COUNT; t++)
			if (s.active(t))
				return s.page(t, 0);
		return 0;
	}
	/// Device pressed (Shift: `back`): with no page up, the tab shown last; on a
	/// page, the next sub-page of the same tab, round. The page to show.
	int next(const TabSet& s, bool back = false) const {
		int t = s.tabOf(shown);
		if (t < 0)
			return reopen(s);
		int n = s.pages[t], at = s.subOf(shown);
		at = (at + (back ? n - 1 : 1)) % n;
		return s.page(t, at);
	}
};

/// (2026-11-13, r1) A tab's button held + scene button n (top = 1) = that
/// tab's sub-page n, at once: every page within two presses (jeu.md P1). The
/// tab's press still reaches the machine (its tab, as ever); the scene
/// buttons pressed meanwhile, and their releases, are taken here (they do not
/// launch the machine's scenes). Instrument::process() keeps one.
struct TabJump {
	int held = -1;  // the tab whose button is held, -1 = none
	bool taken[push::kSceneButtons] = {};
	void lower(int index, bool down) {
		if (down)
			held = index;
		else if (held == index)
			held = -1;
	}
	/// A scene button. -1: not taken (the machine's, as before); 0: taken,
	/// nothing to show (a release, or a sub-page the tab has not); else the
	/// flat page to show.
	int scene(const TabSet& s, int index, bool down) {
		if (index < 0 || index >= push::kSceneButtons)
			return -1;
		if (!down) {
			bool was = taken[index];
			taken[index] = false;
			return was ? 0 : -1;
		}
		if (held < 0 || !s.active(held))
			return -1;
		taken[index] = true;
		return index < s.pages[held] ? s.page(held, index) : 0;
		}
		/// (2026-11-14, r2, bugs.md M-b) The machine lost the Push, or its pages
		/// closed, while a tab's button was held: its release went elsewhere. The
		/// hold is forgotten (the scene buttons are the machine's again).
		void drop() { *this = TabJump(); }
		};

		/// (2026-11-14, r2, jeu.md J8) The name of sub-page `sub` of a tab from the
		/// machine's list "PAS|GEN|EUCLIDE|STEP" (Instrument::subPageNames). False when
		/// there is no list or it does not have exactly `count` names (a page added
		/// since: the numbers are shown rather than wrong names).
		inline bool subPageName(const char* list, int sub, int count, char* out, size_t size) {
		if (!list || !list[0] || sub < 0 || sub >= count || !size)
		return false;
		int n = 1;
		for (const char* c = list; *c; c++)
		n += *c == '|' ? 1 : 0;
		if (n != count)
		return false;
		const char* at = list;
		for (int k = 0; k < sub; k++)
		at = std::strchr(at, '|') + 1;
		const char* end = std::strchr(at, '|');
		size_t len = end ? static_cast<size_t>(end - at) : std::strlen(at);
		if (len >= size)
		len = size - 1;
		std::memcpy(out, at, len);
		out[len] = 0;
		return true;
		}
		/// (2026-11-14, r2, J8) Line 4 while a tab's button is held: what each scene
		/// button (top = 1) opens, "1 PAS", "2 GEN"... (the tab and its number when
		/// the machine names none), the scene buttons past its sub-pages left empty.
		inline void subPagesLine(Canvas& cv, const TabSet& s, int tab, const char* names) {
		char buf[24], nm[16], tn[12];
		s.tabName(tab, tn, sizeof(tn));
		for (int i = 0; i < push::kSceneButtons; i++) {
		if (!s.active(tab) || i >= s.pages[tab]) {
			cv.setBottomColumn(i, "");
			continue;
		}
		if (subPageName(names, i, s.pages[tab], nm, sizeof(nm)))
			std::snprintf(buf, sizeof(buf), "%d %s", i + 1, nm);
		else
			std::snprintf(buf, sizeof(buf), "%d %.4s%d", i + 1, tn, i + 1);
		buf[push::kDisplayColumnWidth] = 0;
		// (2026-11-18, REANALYSE2 gestes) A name cut by the column ended on its
		// cut ("7 RV/EC/" for RV/EC/DK): the dangling separator goes ("7 RV/EC").
		for (size_t len = std::strlen(buf); len > 2 && (buf[len - 1] == '/' || buf[len - 1] == ' '); len--)
			buf[len - 1] = 0;
		cv.setBottomColumn(i, buf);
		}
		}

/// The row above the pads while a page is up: the tab shown lit in `on`, the
/// other tabs of the machine dim, the tabs it has not dark.
inline void drawTabs(Canvas& cv, const TabSet& s, int shownPage, push::ButtonColor on = push::ButtonColor::Amber,
                     push::ButtonColor others = push::ButtonColor::Yellow) {
	int t = s.tabOf(shownPage);
	for (int i = 0; i < TAB_COUNT; i++) {
		if (!s.active(i))
			cv.setLower(i, push::ButtonColor::Off, push::Led::Off);
		else if (i == t)
			cv.setLower(i, on, push::Led::Full);
		else
			cv.setLower(i, others, push::Led::Dim);
	}
}

/// Line 4 of the display while a page is up: the eight names over their
/// buttons, the one shown in brackets, a tab the machine has not left empty.
inline void tabsLine(Canvas& cv, const TabSet& s, int shownPage) {
	int t = s.tabOf(shownPage);
	char buf[16];
	size_t prev = 0;  // (corr2 surface) the length of the column before ("[FILTER]" is 8: the next keeps its space)
	for (int i = 0; i < TAB_COUNT; i++) {
		if (!s.active(i)) {
			cv.setBottomColumn(i, "");
			prev = 0;
			continue;
		}
		char name[12];
		s.tabName(i, name, sizeof(name));
		// (2026-11-18, REANALYSE2 gestes) A name of seven letters lost its last one
		// in the brackets ("[MACHIN]", "[+CLIMA]"): it is marked ">MACHINE".
		// (corrjeu) "+ATELIER", "+LISIERE": eight letters, the last column holds them; shown: ">ATELIER".
		if (i == TAB_PLUS && std::strlen(name) == 8)
			std::snprintf(buf, sizeof(buf), "%s%.8s", i == t ? ">" : "", i == t ? name + 1 : name);
		else if (i == t && std::strlen(name) >= 7)
			std::snprintf(buf, sizeof(buf), ">%.7s", name);
		else if (i == t)
			std::snprintf(buf, sizeof(buf), "[%.6s]", name);
		else if (std::strlen(name) >= 7 && prev < 8)  // (corr2 surface, S14) seven letters: no lead space, so
			std::snprintf(buf, sizeof(buf), "%.7s", name);  // a space stays before the next ("SEQ/GEN >TARGETS")
		else
			std::snprintf(buf, sizeof(buf), " %.7s", name);
		prev = std::strlen(buf);
		cv.setBottomColumn(i, buf);
	}
}

/// Line 4 outside Device: what the eight buttons of the row above the pads
/// do (nullptr or "" = a dark button).
inline void rowLine(Canvas& cv, const char* const names[push::kRowButtons]) {
	for (int i = 0; i < push::kRowButtons; i++)
		cv.setBottomColumn(i, names[i] ? names[i] : "");
}

/// The first line of the display, the same on every machine (charter § 5):
///   MACHINE  edited  WHERE  badges
/// e.g. "RACINE  A:REESE  CLIP P1  /2 REC", "FORET  3:SNARE  FILTRE 1/2".
/// `edited`: what the encoders edit (the sound A or B, the track, the voice);
/// `where`: the mode ("NOTE", "CLIP P1", "TRACK") or the tab title; `badges`:
/// RATE off NORMAL (core::kRateBadge), REC, LATCH... separated by spaces.
/// It takes the two left blocks (34 characters); the right half stays the
/// machine's (and the two-second messages').
/// (2026-11-18, REANALYSE2 gestes) It never runs into the right half: at most
/// 33 characters, the 34th a space. A line too long (CANOPEE  S1:JUNO
/// FX:REVERB/ECHO/DUCK, "DUCKlen 16", "LAYER INSERATMOS") first loses the
/// double spaces, then the edited name shrinks (to four characters) so the
/// page and the badges stay; only then is the end cut.
/// (corr2 surface, S14 / G23) A word never sits on the slot between the two
/// blocks (columns 17|18 of the screen: "S1+S2  P|AS", "A:CMOS  SO|URCE",
/// "L1:Mangrov|e"): headerFence() moves it to the right block, or breaks it
/// after a ':' '/' '>', or the header takes its shorter form; a header that
/// did not touch the slot is written as before, to the character.
inline bool headerFence(char* buf, size_t size, int room) { return fenceFit(buf, size, room); }

inline void header(Canvas& cv, const char* machine, const char* edited, const char* where, const char* badges = "") {
	constexpr int kRoom = 2 * push::kDisplayBlockWidth - 1;
	const char* m = machine ? machine : "";
	const char* ed = edited ? edited : "";
	const char* w = where ? where : "";
	const char* b = badges ? badges : "";
	char buf[96];
	std::snprintf(buf, sizeof(buf), "%s  %s  %s%s%s", m, ed, w, b[0] ? "  " : "", b);
	const bool wide = static_cast<int>(std::strlen(buf)) <= kRoom;
	if (!wide) {  // the line of before
		std::snprintf(buf, sizeof(buf), "%s %s %s%s%s", m, ed, w, b[0] ? " " : "", b);
		int over = static_cast<int>(std::strlen(buf)) - kRoom;
		int edLen = static_cast<int>(std::strlen(ed));
		if (over > 0 && edLen > 4) {
			int keep = edLen - over < 4 ? 4 : edLen - over;
			std::snprintf(buf, sizeof(buf), "%s %.*s %s%s%s", m, keep, ed, w, b[0] ? " " : "", b);
		}
	}
	// (corr2 surface, S14) its word off the slot: the same line if it can, else the short
	// forms, the edited name shrinking (to four characters, then, for the longest pages with
	// two badges, "FX:INSERT 2 AUTO REC", to nothing: the page's columns name it) when only
	// that frees the slot; nothing frees it: the line of before
	char t[96];
	std::snprintf(t, sizeof(t), "%s", buf);
	bool done = headerFence(t, sizeof(t), kRoom);
	const int edLen = static_cast<int>(std::strlen(ed));
	for (int keep = edLen; !done && keep >= 0; keep--) {
		if (keep > 0)
			std::snprintf(t, sizeof(t), "%s %.*s %s%s%s", m, keep, ed, w, b[0] ? " " : "", b);
		else
			std::snprintf(t, sizeof(t), "%s %s%s%s", m, w, b[0] ? " " : "", b);
		done = headerFence(t, sizeof(t), kRoom);
	}
	if (done)
		std::snprintf(buf, sizeof(buf), "%s", t);
	buf[kRoom] = 0;
	cv.setBlock(0, 0, buf);
	cv.setBlock(0, 1, std::strlen(buf) > static_cast<size_t>(push::kDisplayBlockWidth) ? buf + push::kDisplayBlockWidth : "");
}

}  // namespace core
