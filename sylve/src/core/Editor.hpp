#pragma once
#include "StepOffset.hpp"
// The editor of the panel (the lot "tout au Rack", 26/10/2026): everything the
// Push sets on a machine can be set with the mouse on the machine's own panel,
// without a Push. Pure C++17, no Rack header, nothing allocated after
// construction (tests/test_editor.cpp; RACINE, the pilot). The Rack side (the
// widget: tabs, knobs, switches, menus, the graphic views) is facades/Editor.hpp.
//
//   EditorTable  every cell of the editor, built from the machine's own
//                description of its Device tabs: the `describe` that fills its
//                ModTable (core/ModIn.hpp), page by page, encoder by encoder,
//                element by element. Nothing is described twice: same names,
//                same order as at the Push, a setting added later shows by
//                itself. Plus what the Push draws with a common piece (the
//                insert, CV IN, CV OUT: EditPage), the graphic views a machine
//                adds (an envelope, a filter, an LFO: EditView), and the names
//                of its elements (RACINE: A / B; FORET: the tracks).
//   editorPlace  where each sub-page of a tab goes in the room the panel has:
//                eight cells a sub-page (cell n = encoder n), titled as at the
//                Push, side by side when they fit, then the views, then the
//                tab's own buttons; the rows that do not fit scroll.
//   EditorLink   between the two threads: the values the panel shows (atomics,
//                published by the surface), what the Push shows (the panel can
//                follow it), the state of the machine's buttons, the locks of
//                the step the panel edits; and the queue of what the panel
//                asks (EditAsk: a value set, a gesture ended, a lock, the
//                insert, an amount, a button of the machine, Undo, a scene).
//                The audio thread takes the asks (take()) and does them with
//                its Undo: a drag = one entry (keepGesture with the ask's
//                gesture, endGesture on EA_END), as an encoder at the Push.
//
// How a machine plugs it: README_charte.md, § 10 (RACINE: PushRacine.hpp,
// editorBuild(), Surface::takeEditorAsks(), Surface::publishEditor()).
#include "Live.hpp"
#include "ModIn.hpp"
#include "SpscQueue.hpp"
#include "Tabs.hpp"
#ifdef PUSHRACK_APP
#include "AppSteps.hpp"
#endif

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr int kEditCellsMax = 4096;    // FORET: 9 elements x 17 pages x 8
constexpr int kEditPagesMax = 64;      // flat pages of a TabSet
constexpr int kEditViewsMax = 64;
constexpr int kEditElementsMax = 16;
constexpr int kEditValuesMax = 4096;   // the refs a machine publishes (RACINE: 94 params + 3)
constexpr int kEditActionsMax = 64;    // the machine's buttons (their state)
constexpr int kEditLocksMax = 16;      // the locks of a step
constexpr int kEditCols = push::kEncoders;  // a sub-page: eight cells, as the encoders
/// The gestures of the panel, for the Undo of the machine: far from the ids the
/// machines give their encoders (< 1000).
constexpr int kEditGestureBase = 100000;
/// (28/12) The insert on one step ("Settings of this step only"): the ref of its slot in EA_LOCK, EA_UNLOCK and
/// showLock(). `slot` is EA_INSERT's: -3 the effect (heard on this step only), -2 MIX, 0..7 a setting. `element`
/// a track, a layer; `second` = SLOT B. A machine says which it keeps: EditorConfig::insLocks.
constexpr int kEditInsLock = 20000;
constexpr int editInsLock(int element, bool second, int slot) { return kEditInsLock + element * 32 + (second ? 16 : 0) + slot + 3; }
constexpr bool isEditInsLock(int ref) { return ref >= kEditInsLock && ref < kEditInsLock + 32 * 32; }
constexpr int editInsElement(int ref) { return (ref - kEditInsLock) / 32; }
constexpr bool editInsSecond(int ref) { return ((ref - kEditInsLock) & 16) != 0; }
constexpr int editInsSlot(int ref) { return ((ref - kEditInsLock) & 15) - 3; }

/// How a cell is drawn and set.
enum EditKind : uint8_t {
	EK_KNOB,    // a continuous setting: a small rotary knob, its value under it
	EK_SWITCH,  // a few positions (<= 3): segments, one click each
	EK_LIST,    // more positions: a box with the value, a click = the menu
	EK_TEXT,    // shown only (CV OUT volts)
};
/// How a sub-page is drawn: by its cells, or by a common piece of Core.
enum EditPage : uint8_t {
	EP_CELLS,    // the cells the machine described
	EP_INSERT,   // FX: INSERT (core/Insert.hpp: effect, MIX, POSITION, five settings)
	EP_INSERT2,  // FX: INSERT 2 (all the settings of the effect)
	EP_CVIN,     // MOD: CV IN (the targets of MOD 1-4, their amounts)
	EP_CVOUT,    // MOD: CV OUT (the sources of CV OUT 1-2, their volts)
	EP_EMPTY,    // nothing of its own (shown as its title only)
	EP_COREFX,   // (dekel fx2) CORE FX: Core's shared reverb and echo (core/SharedFxPage.hpp), after FX's sub-pages
};
/// (fx2) The title of CORE FX in the editor (the Push's header: "FX:CORE FX").
constexpr const char* kEditCoreFxTitle = "FX:CORE BUSES";  // (2026-11-22, console) CORE FX became CORE BUSES
/// A graphic view, set with the mouse (facades/Editor.hpp draws them).
enum EditViewKind : uint8_t {
	EV_ADSR,    // ref 0..3 = attack, decay, sustain, release (release -1: an AD(S))
	EV_FILTER,  // ref 0 = cutoff, 1 = resonance, 2 = env amount (or -1), 3 = filter type (or -1)
	EV_LFO,     // ref 0 = rate, 1 = wave, 2 = depth
	EV_COUNT,
};

/// One cell of the editor: what encoder `enc` of flat page `page` turns when
/// element `element` is edited.
struct EditCell {
	ModTarget t;          // key, element prefix, name, ref, min, max, stepped: the ModTable's
	float def = NAN;      // the value of a double click (NAN: min)
	int16_t page = 0;     // the flat page (1..)
	int8_t enc = 0;       // the encoder, 0..7: the column of the cell
	int8_t element = 0;   // 0..elements-1
	uint8_t kind = EK_KNOB;
	int16_t mod = -1;     // the same setting in the ModTable (the menu "Modulate by"), -1 = none
	bool turned = false;  // stepped, but a knob all the same (a length: too many positions to list)
	int8_t commonSlot = -1;  // same dial on the common page, if any
	int16_t own = -1;     // (lot 7) the machine's own number of the page behind it (CANOPEE: the engine's page), -1 = none
	const char* help = nullptr;  // (lot 19) what it does, a line of the tooltip (a text that stays), nullptr = none

	int positions() const { return t.stepped ? static_cast<int>(std::lround(t.max - t.min)) + 1 : 0; }
	float deflt() const { return std::isnan(def) ? t.min : def; }
	/// `v` kept in the range, rounded when stepped.
	float clamp(float v) const {
		if (!std::isfinite(v))
			v = deflt();
		if (t.stepped)
			v = static_cast<float>(std::lround(v));
		return v < t.min ? t.min : (v > t.max ? t.max : v);
	}
	/// 0..1 of the travel.
	float norm(float v) const { return t.max > t.min ? (clamp(v) - t.min) / (t.max - t.min) : 0.f; }
	float denorm(float n) const { return clamp(t.min + (n < 0.f ? 0.f : (n > 1.f ? 1.f : n)) * (t.max - t.min)); }
};

struct EditView {
	uint8_t kind = EV_ADSR;
	int16_t page = 0;
	int8_t element = 0;
	int16_t cell[4] = {-1, -1, -1, -1};  // the cells it sets (indices of the table)
	char title[16] = {};
};

struct EditorTable {
	EditCell c[kEditCellsMax];
	int count = 0;
	int built = 0;  // those of build(), in the order of the pages; also() puts its own after them
	const TabSet* tabs = nullptr;
	int elements = 1;
	char elementName[kEditElementsMax][6] = {};
	uint8_t pageKind[kEditPagesMax] = {};  // EditPage
	char pageTitle[kEditPagesMax][24] = {};  // (dekel vue) 16 -> 24: "FX:REVERB/ECHO/DUCK"
	EditView v[kEditViewsMax];
	int views = 0;

	/// Every cell, from the tabs: for each flat page, each element, each
	/// encoder, `describe(page, encoder, element, EditCell&)` fills the cell's
	/// ModTarget (the very describe of the ModTable can fill `cell.t`), maybe
	/// `def` and `kind`, and returns true, or false for nothing there. Unlike
	/// the ModTable, a setting shown on two pages is a cell on each (the panel
	/// shows what the Push shows). The kind, when the machine left EK_KNOB on
	/// a stepped setting: EK_SWITCH up to three positions, EK_LIST beyond.
	/// Allocates nothing; may be called again (the UI thread rebuilds it when
	/// the names change: RACINE's TONE 1 / TONE 2 follow the family).
	template <class Describe>
	void build(const TabSet& tabSet, int elementCount, Describe describe) {
		tabs = &tabSet;
		elements = elementCount < 1 ? 1 : (elementCount > kEditElementsMax ? kEditElementsMax : elementCount);
		count = 0;
		views = 0;
		// The pages Core draws and their titles are set again after (setPage):
		// a rebuild with other tabs (BRUME: SOURCE as long as the engine) must
		// not keep the old ones on pages that moved.
		std::memset(pageKind, 0, sizeof(pageKind));
		std::memset(pageTitle, 0, sizeof(pageTitle));
		int pages = tabSet.total();
		for (int p = 1; p <= pages && p < kEditPagesMax; p++)
			for (int el = 0; el < elements; el++)
				for (int e = 0; e < kEditCols && count < kEditCellsMax; e++) {
					EditCell cell;
					if (!describe(p, e, el, cell) || cell.t.ref < 0)
						continue;
					cell.page = static_cast<int16_t>(p);
					cell.enc = static_cast<int8_t>(e);
					cell.element = static_cast<int8_t>(el);
					cell.t.tab = static_cast<int8_t>(tabSet.tabOf(p));
					cell.t.page = static_cast<int16_t>(p);
					if (cell.kind == EK_KNOB && cell.t.stepped && !cell.turned)
						cell.kind = cell.positions() <= 3 ? EK_SWITCH : EK_LIST;
					c[count++] = cell;
				}
		built = count;
	}
	/// The cells of `o` that are not here, after the others: a page that shows one section at a time keeps them all for the
	/// window (sheetCell). The panel takes the first cell of a place, as before.
	void also(const EditorTable& o) {
		const auto at = [](const EditCell& x) { return (x.page * kEditElementsMax + x.element) * kEditCols + x.enc; };
		for (int i = 0, j = 0; i < o.built && count < kEditCellsMax; i++) {
			const EditCell& x = o.c[i];
			while (j < built && at(c[j]) < at(x))
				j++;
			bool here = j < built && at(c[j]) == at(x) && c[j].element == x.element && !std::strcmp(c[j].t.key, x.t.key);
			for (int k = 0; k < count && !here; k++)
				here = c[k].element == x.element && !std::strcmp(c[k].t.key, x.t.key);
			if (!here)
				c[count++] = x;
		}
	}
	/// The names of the elements ("A", "B"; "1".."8"), shown by the selector.
	void setElement(int el, const char* name) {
		if (el >= 0 && el < kEditElementsMax)
			std::snprintf(elementName[el], sizeof(elementName[el]), "%s", name ? name : "");
	}
	/// Flat page `page` is drawn by a common piece (EP_INSERT...), titled `title`
	/// (nullptr: the TabSet's title, "SOURCE 2/2").
	void setPage(int page, uint8_t kind, const char* title = nullptr) {
		if (page < 1 || page >= kEditPagesMax)
			return;
		pageKind[page] = kind;
		if (title)
			std::snprintf(pageTitle[page], sizeof(pageTitle[page]), "%s", title);
	}
	/// The title of a sub-page, as the Push says it.
	void title(int page, char* out, size_t size) const {
		if (page > 0 && page < kEditPagesMax && pageTitle[page][0])
			std::snprintf(out, size, "%s", pageTitle[page]);
		else if (tabs)
			tabs->title(page, out, size);
		else if (size)
			out[0] = 0;
	}
	/// The cell of `ref` for `element` (a machine setting: any element), -1 = none.
	int find(int ref, int element = 0) const {
		int any = -1;
		for (int i = 0; i < count; i++)
			if (c[i].t.ref == ref) {
				if (c[i].element == element)
					return i;
				if (any < 0)
					any = i;
			}
		return any;
	}
	int findKey(const char* key) const {
		if (!key || !key[0])
			return -1;
		for (int i = 0; i < count; i++)
			if (!std::strcmp(c[i].t.key, key))
				return i;
		return -1;
	}
	/// A graphic view on page `page` for `element`, over the settings `refs`
	/// (-1 = absent). False when full or when none of them is a cell.
	bool addView(uint8_t kind, int page, int element, const char* title, int r0, int r1 = -1, int r2 = -1, int r3 = -1) {
		if (views >= kEditViewsMax)
			return false;
		EditView w;
		w.kind = kind;
		w.page = static_cast<int16_t>(page);
		w.element = static_cast<int8_t>(element);
		std::snprintf(w.title, sizeof(w.title), "%s", title ? title : "");
		int refs[4] = {r0, r1, r2, r3};
		bool any = false;
		for (int k = 0; k < 4; k++) {
			w.cell[k] = static_cast<int16_t>(refs[k] < 0 ? -1 : find(refs[k], element));
			any = any || w.cell[k] >= 0;
		}
		if (!any)
			return false;
		v[views++] = w;
		return true;
	}
	/// The ModTable index of each cell (UI side: the menu "Modulate by MOD n").
	void linkMods(const ModTable& mods) {
		for (int i = 0; i < count; i++)
			c[i].mod = static_cast<int16_t>(mods.find(c[i].t.key));
	}
	/// Some cell of `tab` belongs to an element (the selector means something there).
	bool tabHasElements(int tab) const {
		for (int i = 0; i < count; i++)
			if (c[i].t.tab == tab && c[i].t.prefix[0])
				return true;
		return false;
	}
	/// "A:FILTRE / Cutoff" (the tooltip of a cell).
	void where(int i, char* out, size_t size) const {
		if (i < 0 || i >= count) {
			if (size)
				out[0] = 0;
			return;
		}
		char t[16];
		title(c[i].page, t, sizeof(t));
		std::snprintf(out, size, "%s%s%s / %s", c[i].t.prefix, c[i].t.prefix[0] ? ":" : "", t, c[i].t.name);
	}
};

/// A value as a plain text, when the machine has no words of its own: a
/// number for a stepped setting, the travel in % otherwise.
inline void editPlainText(const EditCell& cell, float v, char* out, size_t size) {
	if (cell.t.stepped)
		std::snprintf(out, size, cell.t.min < 0.f ? "%+d" : "%d", static_cast<int>(std::lround(v)));
	else if (cell.t.min < 0.f && cell.t.max > 0.f)
		std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(100.f * v / (cell.t.max > -cell.t.min ? cell.t.max : -cell.t.min))));
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(100.f * cell.norm(v))));
}

// --- the layout of a tab ----------------------------------------------------------------
struct EditBox {
	float x = 0.f, y = 0.f, w = 0.f, h = 0.f;
	bool in(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
	bool overlaps(const EditBox& b) const { return x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h; }
};
/// The sizes of the editor (panel pixels).
/// (2026-11-19, fix5 panneaux) The sizes of the words of the panel's editor, in
/// pixels of the panel (= points at 100 % zoom): readable at 100 % (5 to 6.5
/// before). A word that does not fit its room is drawn smaller, never under
/// kEditFontMin, and cut past it (facades/Editor.hpp, editor_detail::fit).
constexpr float kEditFont = 8.f;        // a control's name and value, the tabs, LIVE
constexpr float kEditFontSmall = 7.5f;  // the buttons, the titles of the sub-pages, a switch's words
constexpr float kEditFontNote = 7.5f;   // the notes beside a title ("at the Push", scroll 1/3); 6.5 before REANALYSE4 panneaux
constexpr float kEditFontMin = 7.5f;    // the least a word is made to fit; 6.5 before REANALYSE4 panneaux (7.5 pt at least)

struct EditMetrics {
	float cellW = 36.f;   // a cell: name, knob, value
	float cellH = 44.f;
	float titleH = 9.f;   // the title of a sub-page, over its cells
	float gapX = 16.f;    // between two sub-pages side by side
	float gapY = 2.f;
};
/// What a tab looks like in a given room: its sub-pages (each a title and
/// eight cells), its views, the room left for its buttons; the rows that do
/// not fit are scrolled (`scroll`, in rows).
struct EditPlaced {
	struct Section {
		int page = 0;
		uint8_t kind = EP_CELLS;
		EditBox title, body;
	};
	struct Cell {
		int index = -1;   // in the table (-1 on a page drawn by a common piece)
		int section = 0;
		int col = 0;      // the encoder
		EditBox box;
	};
	struct View {
		int index = -1;   // in the table's views
		EditBox box;
	};
	static constexpr int kMaxSections = 16, kMaxCells = 16 * kEditCols, kMaxViews = 8;
	Section sec[kMaxSections];
	int sections = 0;
	Cell cell[kMaxCells];
	int cells = 0;
	View view[kMaxViews];
	int views = 0;
	EditBox actions;          // the slot left for the tab's own buttons (w = 0: none)
	int tab = -1, element = 0;
	int rows = 0;             // rows of slots in all
	int rowsShown = 0;        // that fit
	int scroll = 0;           // the first row shown
	bool scrolls() const { return rows > rowsShown; }
};

/// Places tab `tab` for `element` in a room `w` x `h` (origin 0, 0): the
/// sub-pages of the tab in their order, then its views, then (when
/// `tabActions`) a slot for its buttons. A slot is the size of a sub-page
/// (eight cells); as many a row as fit. `scroll` is kept within the rows.
/// (dekel fx2) `coreFx`: the machine has a REVERB/ECHO/DUCK page (Instrument::
/// sendDuckPage()): the FX tab ends with CORE FX (EP_COREFX, page -1, eight
/// cells of no table), even when FX has no sub-page of its own (CHANT twinned).
inline void editorPlace(const EditorTable& t, int tab, int element, float w, float h, int scroll, const EditMetrics& m, EditPlaced& out,
                        bool tabActions = false, bool coreFx = false) {
	out = EditPlaced();
	out.tab = tab;
	out.element = element;
	bool core = coreFx && tab == TAB_FX;
	if (!t.tabs || !(t.tabs->active(tab) || core))
		return;
	float slotW = kEditCols * m.cellW, rowH = m.titleH + m.cellH + m.gapY;
	int perRow = static_cast<int>((w + m.gapX) / (slotW + m.gapX));
	perRow = perRow < 1 ? 1 : perRow;
	int fit = static_cast<int>((h + m.gapY) / rowH);
	fit = fit < 1 ? 1 : fit;
	// The slots: the sub-pages, the views, the buttons.
	int first = t.tabs->page(tab, 0), n = t.tabs->active(tab) ? t.tabs->pages[tab] : 0;
	int nCore = core ? 1 : 0;  // (fx2) CORE FX right after the sub-pages
	int viewIdx[EditPlaced::kMaxViews], nViews = 0;
	for (int i = 0; i < t.views && nViews < EditPlaced::kMaxViews; i++)
		if (t.v[i].page >= first && t.v[i].page < first + n && t.v[i].element == element)
			viewIdx[nViews++] = i;
	int slots = n + nCore + nViews + (tabActions ? 1 : 0);
	out.rows = (slots + perRow - 1) / perRow;
	out.rowsShown = fit < out.rows ? fit : out.rows;
	int maxScroll = out.rows - out.rowsShown;
	out.scroll = scroll < 0 ? 0 : (scroll > maxScroll ? maxScroll : scroll);
	for (int s = 0; s < slots; s++) {
		int row = s / perRow - out.scroll, col = s % perRow;
		if (row < 0 || row >= out.rowsShown)
			continue;
		EditBox slot;
		slot.x = col * (slotW + m.gapX);
		slot.y = row * rowH;
		slot.w = slotW;
		slot.h = m.titleH + m.cellH;
		if (s < n) {
			if (out.sections >= EditPlaced::kMaxSections)
				continue;
			EditPlaced::Section& sec = out.sec[out.sections];
			sec.page = first + s;
			sec.kind = sec.page < kEditPagesMax ? t.pageKind[sec.page] : static_cast<uint8_t>(EP_CELLS);
			sec.title = slot;
			sec.title.h = m.titleH;
			sec.body = slot;
			sec.body.y += m.titleH;
			sec.body.h = m.cellH;
			for (int e = 0; e < kEditCols && out.cells < EditPlaced::kMaxCells; e++) {
				int index = -1;
				if (sec.kind == EP_CELLS) {
					for (int i = 0; i < t.count && index < 0; i++)
						if (t.c[i].page == sec.page && t.c[i].enc == e && t.c[i].element == element)
							index = i;
					if (index < 0)
						continue;
				}
				else if (sec.kind == EP_EMPTY)
					continue;
				EditPlaced::Cell& c = out.cell[out.cells++];
				c.index = index;
				c.section = out.sections;
				c.col = e;
				c.box = sec.body;
				c.box.x += e * m.cellW;
				c.box.w = m.cellW;
			}
			out.sections++;
		}
		else if (s < n + nCore) {
			if (out.sections >= EditPlaced::kMaxSections)
				continue;
			EditPlaced::Section& sec = out.sec[out.sections];
			sec.page = -1;
			sec.kind = EP_COREFX;
			sec.title = slot;
			sec.title.h = m.titleH;
			sec.body = slot;
			sec.body.y += m.titleH;
			sec.body.h = m.cellH;
			for (int e = 0; e < kEditCols && out.cells < EditPlaced::kMaxCells; e++) {
				EditPlaced::Cell& c = out.cell[out.cells++];
				c.index = -1;
				c.section = out.sections;
				c.col = e;
				c.box = sec.body;
				c.box.x += e * m.cellW;
				c.box.w = m.cellW;
			}
			out.sections++;
		}
		else if (s < n + nCore + nViews) {
			EditPlaced::View& v = out.view[out.views++];
			v.index = viewIdx[s - n - nCore];
			v.box = slot;
		}
		else
			out.actions = slot;
	}
}

/// The cell (index in `p.cell`) under a point, -1 = none.
inline int editorCellAt(const EditPlaced& p, float x, float y) {
	for (int i = 0; i < p.cells; i++)
		if (p.cell[i].box.in(x, y))
			return i;
	return -1;
}

// --- between the threads --------------------------------------------------------------------
/// What the panel asks (UI thread), done by the surface (audio thread).
enum EditOp : uint8_t {
	EA_SET,     // ref `a` of element `element` to value `v` (gesture: the Undo groups it)
	EA_END,     // the gesture `gesture` ended (the mouse let go): the next is another entry
	EA_LOCK,    // the lock of ref `a` on step `b` to `v` (in the units of the setting)
	EA_UNLOCK,  // the lock of ref `a` on step `b` off
	EA_INSERT,  // the insert of element `element`: slot `a` (-3 effect, -2 MIX, -1 POSITION, 0..7) to `v`
	EA_MODAMT,  // the amount of MOD `a` (0..3) to `v` (-1..1)
	EA_ACTION,  // the machine's button `a`, argument `b`
	EA_UNDO,    // Undo (`a` = 1: Redo)
	EA_SCENE,   // scene `b`: SceneOp `a`
#ifdef PUSHRACK_APP
	EA_STEP,    // (app) word `a` of step `b` of line `element` to `v`, in the step's own units (core/AppSteps.hpp)
	EA_HEAD,    // (app) word `a` of the head of the sequence, `b` what it wants
#endif
};
/// The gestures of the scenes, the same on every machine (charter: tap = next
/// bar, Shift + tap = now, held = store (core/SceneHold.hpp: an empty scene
/// or the one edited, never over another filled one), Delete + = cleared,
/// Duplicate + = the scene that plays copied there).
enum SceneOp : uint8_t { SC_GO, SC_NOW, SC_STORE, SC_CLEAR, SC_COPY,
	// (2026-11-04) scene `b` chains to scene `element` (core/SceneChain.hpp);
	// `element` -1 = no chain. EditorLink::chainScene() asks it. A set, not
	// the Push's toggle: a scene that chains there already stays so (the menu
	// was drawn before the machine's last change).
	SC_CHAIN,
	// (2026-12-01) the panel's cell held: the Push's hold (core/SceneHold.hpp);
	// SC_STORE is the menu's "Replace", which stores anywhere.
	SC_HOLD };

struct EditAsk {
	uint8_t op = EA_SET;
	int8_t element = 0;
	int16_t a = 0;
	int32_t b = 0;
	float v = 0.f;
	int32_t gesture = -1;
};

struct EditorLink {
#ifdef PUSHRACK_APP
	appcore::StepsBoard steps;  // what the page of the machine shows of its steps
#endif
	// UI -> audio.
	SpscQueue<EditAsk, 256> asks;
	// Audio -> UI (publish(): at each redraw of the Push, and every few
	// hundred samples when the Push is elsewhere).
	std::atomic<float> value[kEditValuesMax];
	std::atomic<int> pushPage{0};      // the flat page the Push shows (0 = none)
	std::atomic<int> pushElement{0};   // the element the Push edits
	std::atomic<int> action[kEditActionsMax];  // the state of each button of the machine (lit, a number)
	std::atomic<int> lockShownStep{-1};          // the step whose locks are below
	std::atomic<int> lockRef[kEditLocksMax];
	std::atomic<float> lockValue[kEditLocksMax], lockMark[kEditLocksMax];
	// (28/12) The locks heard NOW, of the element the panel shows (a step that plays): its knobs go to them, as the
	// Push's do. The machine packs the same loop twice: lockPass(0) the step edited, lockPass(1) the one that plays.
	std::atomic<int> heardRef[kEditLocksMax];
	std::atomic<float> heardValue[kEditLocksMax];
	int lockTo = 0;  // audio only: 1 = showLock() writes the locks heard
	// UI only, kept by the module in the patch ("editor"): the option
	// "follow the Push", the tab and element the panel shows, the step whose
	// locks it edits (the audio thread publishes them).
	std::atomic<bool> follow{false};
	std::atomic<int> panelTab{-1};
	std::atomic<int> panelElement{0};
	std::atomic<int> lockStep{-1};
	// (2026-11-04) The chains of the scenes (core/SceneChain.hpp), for the
	// panel's menu "Chain to...": `chains` true = the machine chains its scenes
	// (the menu shows), sceneNext[s] the scene s chains to (-1 none). The
	// machine publishes them (showChain()).
	std::atomic<bool> chains{false};
	std::atomic<int> sceneNext[32];  // (patterns32) the 32 scenes of a machine
	std::atomic<float> shownArp[7] = {};  // the seven encoders of ARP
	uint32_t asked[2] = {};  // UI only: the Undo, the Redo asked so far (app/ui/Undo.cpp)
	// (app) Audio -> UI: what a button of the panel did besides what it says, a literal for the foot of the window.
	std::atomic<const char*> says{nullptr};
	std::atomic<int> mutateKind{0};  // UI only: what MUTATE of the page changes (core/AppMore.hpp)

	EditorLink() {
		for (auto& x : sceneNext)
			x.store(-1, std::memory_order_relaxed);
		for (auto& x : value)
			x.store(0.f, std::memory_order_relaxed);
		for (auto& x : action)
			x.store(0, std::memory_order_relaxed);
		for (int i = 0; i < kEditLocksMax; i++) {
			lockRef[i].store(-1, std::memory_order_relaxed);
			lockMark[i].store(0.f, std::memory_order_relaxed);
			lockValue[i].store(0.f, std::memory_order_relaxed);
			heardRef[i].store(-1, std::memory_order_relaxed);
			heardValue[i].store(0.f, std::memory_order_relaxed);
		}
	}

	// --- UI thread ---------------------------------------------------------------------
	bool ask(const EditAsk& e) { return asks.push(e); }
	bool set(int ref, float v, int gesture, int element = 0) {
		EditAsk e;
		e.op = EA_SET;
		e.a = static_cast<int16_t>(ref);
		e.v = v;
		e.gesture = gesture;
		e.element = static_cast<int8_t>(element);
		return ask(e);
	}
	bool end(int gesture) {
		EditAsk e;
		e.op = EA_END;
		e.gesture = gesture;
		return ask(e);
	}
	bool act(int id, int arg = 0) {
		EditAsk e;
		e.op = EA_ACTION;
		e.a = static_cast<int16_t>(id);
		e.b = arg;
		return ask(e);
	}
	bool scene(int op, int i) {
		EditAsk e;
		e.op = EA_SCENE;
		e.a = static_cast<int16_t>(op);
		e.b = i;
		return ask(e);
	}
	/// Scene `from` chains to scene `to` (the same again: off; -1: no chain).
	bool chainScene(int from, int to) {
		EditAsk e;
		e.op = EA_SCENE;
		e.a = SC_CHAIN;
		e.b = from;
		e.element = static_cast<int8_t>(to < 0 ? -1 : to);
		return ask(e);
	}
	int chainShown(int s) const { return s >= 0 && s < 32 ? sceneNext[s].load(std::memory_order_relaxed) : -1; }
	bool undo(bool redo) {
		EditAsk e;
		e.op = EA_UNDO;
		e.a = redo ? 1 : 0;
		if (!ask(e))
			return false;
		asked[redo]++;
		return true;
	}
	float shown(int ref) const { return ref >= 0 && ref < kEditValuesMax ? value[ref].load(std::memory_order_relaxed) : 0.f; }
	int actionState(int id) const { return id >= 0 && id < kEditActionsMax ? action[id].load(std::memory_order_relaxed) : 0; }
	/// The lock of `ref` on the step the panel edits: true and its value, or false.
	bool lockOf(int ref, float& v, float* mark = nullptr) const {
		int st = lockStep.load(std::memory_order_relaxed);
		if (st < 0 || st != lockShownStep.load(std::memory_order_relaxed))
			return false;
		for (int i = 0; i < kEditLocksMax; i++)
			if (lockRef[i].load(std::memory_order_relaxed) == ref) {
				if (mark) *mark = lockMark[i].load(std::memory_order_relaxed);
				v = lockValue[i].load(std::memory_order_relaxed);
				return true;
			}
		return false;
	}

	/// `ref` is locked on the step that plays now: true and what it plays at.
	bool playedOf(int ref, float& v) const {
		for (int i = 0; i < kEditLocksMax && ref >= 0; i++)
			if (heardRef[i].load(std::memory_order_relaxed) == ref) {
				v = heardValue[i].load(std::memory_order_relaxed);
				return true;
			}
		return false;
	}

	// --- audio thread ------------------------------------------------------------------
#ifdef PUSHRACK_APP
	bool take(EditAsk& e) {
		if (!asks.pop(e))
			return false;
		steps.taken += e.op == EA_STEP;
		return true;
	}
#else
	bool take(EditAsk& e) { return asks.pop(e); }
#endif
	void show(int ref, float v) {
		if (ref >= 0 && ref < kEditValuesMax)
			value[ref].store(v, std::memory_order_relaxed);
	}
	/// The machine chains its scenes: the panel's menu offers "Chain to...".
	void showChains(bool on) { chains.store(on, std::memory_order_relaxed); }
	void showChain(int s, int next) {
		if (s >= 0 && s < 32)
			sceneNext[s].store(next, std::memory_order_relaxed);
	}
	void showAction(int id, int state) {
		if (id >= 0 && id < kEditActionsMax)
			action[id].store(state, std::memory_order_relaxed);
	}
	/// The step whose locks the panel edits (-1 none): the machine then shows
	/// its locks with showLock(), from slot 0, and ends with showLocksEnd().
	int lockWanted() const { return lockStep.load(std::memory_order_relaxed); }
	/// Two passes of that loop: 0 = lockWanted(), 1 = `played`, the step heard now (-1: none, or the clock stopped).
	/// showLock() then writes the one or the other; showLocksEnd() closes the pass. A lock whose condition failed
	/// is not shown in pass 1: the machine skips it.
	int lockPass(int pass, int played) {
		lockTo = pass;
		return pass ? played : lockWanted();
	}
	void showLock(int slot, int ref, float v, float mark = 0.f) {
		if (slot < 0 || slot >= kEditLocksMax)
			return;
		if (lockTo) {
			heardValue[slot].store(v, std::memory_order_relaxed);
			heardRef[slot].store(ref, std::memory_order_relaxed);
			return;
		}
		lockRef[slot].store(ref, std::memory_order_relaxed);
		lockMark[slot].store(mark, std::memory_order_relaxed);
		lockValue[slot].store(v, std::memory_order_relaxed);
	}
	void showLocksEnd(int step, int used) {
		if (lockTo) {
			for (int i = used < 0 ? 0 : used; i < kEditLocksMax; i++)
				heardRef[i].store(-1, std::memory_order_relaxed);
			lockTo = 0;
			return;
		}
		for (int i = used < 0 ? 0 : used; i < kEditLocksMax; i++)
			lockRef[i].store(-1, std::memory_order_relaxed);
		lockShownStep.store(step, std::memory_order_relaxed);
	}
};

/// What the Push shows, for the option "follow the Push": the tab of flat page
/// `page` (-1 when no page is up: the panel stays where it is). A page past
/// the panel's last one is "+" (CANOPEE: the Push shows another layer, whose
/// engine has more pages than the one the panel shows).
inline int editorPushTab(const TabSet& tabs, int page) {
	if (page <= 0)
		return -1;
	int t = tabs.tabOf(page);
	return t < 0 && page > tabs.total() && tabs.active(TAB_PLUS) ? static_cast<int>(TAB_PLUS) : t;
}

// --- the LIVE tab (the charter § 10-11): the eight encoders of Note, big ----------------
/// EditorLink::panelTab of the LIVE tab, after the eight of Device. Saved in
/// "editor" as they are: a patch from before has -1 or 0..7, read the same.
constexpr int kEditTabLive = TAB_COUNT;
/// The tab a patch saved, kept in range (-1 = the panel's first).
inline int editorTabSaved(long long t) { return t < -1 ? -1 : (t > kEditTabLive ? kEditTabLive : static_cast<int>(t)); }

/// LIVE encoder `slot` on the panel: its name and value as Note shows them
/// (what the module publishes: Instrument::liveShown), and how it is turned.
struct EditLiveSlot {
	int target = -1;      // in the ModTable, -1 = the encoder's own control
	int cell = -1;        // the editor's cell of that setting (set as its tab sets it: EditorLink, its Undo)
	bool absent = false;  // "--": nothing plays there (CANOPEE: the engine is not on its layer)
	char name[kLiveText] = {};
	char value[kLiveText] = {};
	/// No cell: turned as Note turns it (Instrument::askLiveTurn, detents, the
	/// machine's Undo): the encoder's own control, or a setting the editor
	/// shows under another name (FORET's "*": the track selected).
	bool relative() const { return cell < 0; }
};
inline void editorLiveSlot(const EditorTable& t, const ModTable& mods, const LiveShown::Page& p, int slot, EditLiveSlot& out) {
	out = EditLiveSlot();
	if (slot < 0 || slot >= kLiveSlots)
		return;
	std::memcpy(out.name, p.name[slot], kLiveText);
	std::memcpy(out.value, p.value[slot], kLiveText);
	out.name[kLiveText - 1] = out.value[kLiveText - 1] = 0;
	out.target = mods.valid(p.target[slot]) ? p.target[slot] : -1;
	out.absent = !std::strcmp(out.value, "--") || !std::strcmp(out.name, "--") || !out.name[0];
	if (out.target >= 0)
		out.cell = t.findKey(mods.t[out.target].key);
}

/// The eight LIVE cells in a room `w` x `h` (origin 0, 0), cell n = encoder n:
/// one row of eight when each is at least 56 px wide, else two rows of four;
/// 96 px high at most (bigger than a tab's cells: this is the page to play).
inline void editorLivePlace(float w, float h, EditBox out[kLiveSlots]) {
	int cols = w / kLiveSlots >= 56.f ? kLiveSlots : kLiveSlots / 2, rows = kLiveSlots / cols;
	float cw = w / cols, ch = h / rows;
	ch = ch > 96.f ? 96.f : ch;
	for (int s = 0; s < kLiveSlots; s++) {
		out[s].x = (s % cols) * cw + 1.f;
		out[s].y = (s / cols) * ch;
		out[s].w = cw - 2.f;
		out[s].h = ch - 2.f;
	}
}

}  // namespace core
#ifdef PUSHRACK_APP
#include "AppMore.hpp"  // the settings with no knob on the panel: it takes EditorLink
#endif
