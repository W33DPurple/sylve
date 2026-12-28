#pragma once
// The editor of the panel (core/Editor.hpp), the Rack side: the same widget on
// the seven machines. Everything the Push sets, set with the mouse on the
// machine's own panel:
//
//   row 1   the element (A / B, the tracks...) on the left, then the eight
//           tabs of Device (SOURCE FILTRE AMPLI FX MOD PAS MACHINE +), the
//           Push's names and colours (the tab shown lit in the element's
//           colour, the others dim, a tab the machine has not dark), PUSH on
//           the right = follow the Push (the tab and the element it shows);
//   row 2   the machine's buttons (what the Push does by a button: Undo,
//           Redo, New, Double...), or, while the locks of a step are edited,
//           the banner of that step;
//   below   the tab: all its sub-pages at once, titled as at the Push, eight
//           cells each (cell n = encoder n), side by side when they fit, then
//           its graphic views (an envelope whose points are dragged, the curve
//           of the filter, the LFO), then its own buttons; rows that do not
//           fit scroll (wheel off the cells, or the arrows).
//
// LIVE, before SOURCE (core/Live.hpp, when the machine hands its LIVE page:
// EditorConfig::withLive): the eight encoders of Note, big, named and valued
// as Note shows them. A control of a tab = that very cell (the same ask, the
// same Undo); its own control = turned as Note turns it (askLiveTurn). Right
// click = what it turns (facades/LiveMenu.hpp); any cell's menu: Put on LIVE.
//
// A cell: a knob (drag = set, Shift = fine; wheel; double click = default),
// a switch of segments (a click each), a list (a click = the menu). Right
// click = the menu: a value typed, the default, "Modulate by MOD 1-4" (the
// jack's target set), the MOD that aim at it. Hover = the whole name and the
// value. A setting a cabled MOD jack moves shows the arc of what it plays at.
// While the locks of a step are edited (EditorLink::lockStep: the step grid's
// menu opens it), a turn writes the step's lock, right click = unlock.
//
// The widget only asks (core::EditorLink, a queue) and reads what the surface
// published (atomics): it never touches the audio thread's state.
#include "AppLinks.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#define APP_SPOTS , appcore::Spots
#else
#define APP_SPOTS
#endif
#include "Facade.hpp"
#include "InsertMenu.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "CernesDraw.hpp"  // (CERNES) the knob as a cut trunk
#include "../core/Editor.hpp"
#include "../core/SharedFxPage.hpp"  // (dekel fx2) CORE FX in the FX tab
#include "../core/CoreBuses.hpp"     // (2026-11-22, console) CORE BUSES in its place
#include "../core/PaintCache.hpp"  // (r4 perf) drawn into a framebuffer, again only when it changed
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the page of rack scenes shown

#include <algorithm>
#include <cstring>
#include <functional>
#include <memory>
#include <string>

namespace facade {

/// What a button of the machine is.
enum EditorButtonKind : uint8_t {
	EB_BUTTON,  // EditorLink::act(id, arg)
	EB_TOGGLE,  // the same, lit while the published state is not 0
	EB_MENU,    // a click = the menu the machine fills (EditorConfig::actionMenu)
	EB_UNDO,    // Undo of the machine
	EB_REDO,    // Redo
};
struct EditorButton {
	const char* label;     // <= 7 characters
	const char* tip;       // the tooltip
	int id;                // the machine's action (EditorLink::act), or the menu's
	uint8_t kind;
	int8_t tab;            // -1 = the bar (always there), else shown with that tab
	int arg;               // the argument (EB_BUTTON / EB_TOGGLE)
	bool argIsElement;     // the argument is the element shown (FAM INIT of A or B)
};

/// What a machine hands to the editor.
struct EditorConfig {
	core::EditorLink* link = nullptr;       // null in the module browser
	core::ModIn* mod = nullptr;             // the jacks (CV IN, CV OUT, the menu "Modulate by")
	const core::ModTable* mods = nullptr;
	core::Insert* ins = nullptr;            // the insert (FX:INSERT), or null
	core::Insert* insOf[core::kEditElementsMax] = {};  // one an element (CANOPEE: a layer), else `ins`
	/// (2026-11-02) The flat pages where insOf is the insert, a bit a page
	/// (FORET: FX 2/5, 3/5 are the track's, 4/5, 5/5 the master's); 0 = on
	/// every page (CANOPEE). On those pages there is no POSITION (one place).
	/// The panel's ask says its page (EditAsk::b), so the machine knows which.
	uint64_t insOfPages = 0;
	/// (2026-11-03) The same, asked page by page (BRUME: its FX pages move with
	/// the length of SOURCE); when set, it wins over insOfPages.
	std::function<bool(int page)> insOfPage;
	/// Where the MOD jacks play, when the machine's refs are not its ModTable's
	/// (CANOPEE): true and what `ref` plays at. Null: ModIn::shownModulated.
	std::function<bool(int ref, float& v)> modulated;
	/// Builds the table (UI thread): at once, and again when key() changes.
	std::function<void(core::EditorTable&)> build;
	std::function<uint32_t()> key;
	/// A value in words, as the Push writes it (UI thread; read what you need
	/// with link->shown()). Null: core::editPlainText.
	std::function<void(const core::EditCell&, float, char*, size_t)> format;
	const EditorButton* buttons = nullptr;
	int buttonCount = 0;
	bool undoIsKey = false;  // UNDO and REDO are keys of the panel, not of this bar (ROSEE): the app's own bar shows them
	/// The menu of an EB_MENU button `id`.
	std::function<void(int id, ui::Menu*)> buttonMenu;
	/// A label with its state ("OCT +1"); false = the button's own label.
	std::function<bool(int id, int state, char*, size_t)> buttonLabel;
	/// What EditorLink::lockStep names (the banner, "Unlock"): null = "STEP n".
	/// FORET: a step of a track, or the alternate sound of a track.
	std::function<void(int lockStep, char*, size_t)> lockName;
	/// (2026-11-03) The menu of a list cell, the machine's own (FORET: the
	/// voices by family); `set` sends a value. False: the positions, as ever.
	std::function<bool(const core::EditCell&, float value, ui::Menu*, const std::function<void(float)>& set)> listMenu;
	/// (2026-12-24, familles) The families of a list cell that only the machine knows (its
	/// engines): its menu is then a submenu a family. The filters, the styles, the tables are
	/// known by their names (core/Families.hpp); an empty List: one row, as ever.
	std::function<core::families::List(const core::EditCell&)> familyList;
	/// (lot2012 atelier2) More lines in a cell's menu (right click), the machine's
	/// own (ATELIER: the type of a filter's Drive on its Drive); `set` sends a
	/// value to another setting than the cell's (ref, value). Null: none.
	std::function<void(const core::EditCell&, ui::Menu*, const std::function<void(int, float)>& set)> cellMenuMore;
	NVGcolor element[core::kEditElementsMax];  // the colour of each element (the tab lit)
	NVGcolor bg = nvgRGB(0x14, 0x0e, 0x0b);
	NVGcolor plate = nvgRGB(0x2b, 0x1e, 0x17);
	NVGcolor ink = nvgRGB(0xEE, 0xE0, 0xC8);
	NVGcolor dim = nvgRGB(0x8a, 0x6a, 0x50);
	NVGcolor off = nvgRGB(0x30, 0x22, 0x1a);
	NVGcolor tabDim = nvgRGB(0x7a, 0x66, 0x28);  // the Push's dim yellow
	NVGcolor modInk = nvgRGB(0x50, 0xE0, 0xE0);
	NVGcolor lockInk = nvgRGB(0xF4, 0xD0, 0x50);
	core::EditMetrics metrics;
	/// The LIVE tab (the charter § 11): the machine's LIVE page and the module
	/// that publishes it (Instrument::liveShown, askLiveTurn). Null: no LIVE tab.
	core::Live* live = nullptr;
	Instrument* liveOf = nullptr;
	NVGcolor liveInk = nvgRGB(0x96, 0xCC, 0x7A);  // the LIVE tab: a colour of its own, quiet
	/// (2026-11-19, CERNES) The colours of the panel's look (facades/Look.hpp),
	/// called when the look the panel is drawn in changes; null = never restyled.
	std::function<void(EditorConfig&, int style)> restyle;
	void withLive(core::Live* l, Instrument* m) {
		live = l;
		liveOf = l ? m : nullptr;
	}
	EditorConfig() {
		for (NVGcolor& c : element)
			c = nvgRGB(0xF2, 0xA0, 0x3A);
	}
};

namespace editor_detail {

inline NVGcolor alpha(NVGcolor c, float a) {
	c.a = a;
	return c;
}
inline void box(NVGcontext* vg, float x, float y, float w, float h, NVGcolor c, float r = 2.f) {
	r *= look::roundness();  // (CERNES) a little softer; 1 in the current look
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x, y, w, h, r);
	nvgFillColor(vg, c);
	nvgFill(vg);
}
inline void frame(NVGcontext* vg, float x, float y, float w, float h, NVGcolor c, float r = 2.f) {
	r *= look::roundness();
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x + 0.5f, y + 0.5f, w - 1.f, h - 1.f, r);
	nvgStrokeColor(vg, c);
	nvgStrokeWidth(vg, 1.f);
	nvgStroke(vg);
}

/// (2026-11-19, fix5 panneaux) Text at a size readable at 100 % zoom (`size`,
/// core::kEditFont...), made smaller only as much as `maxW` asks, never under
/// `minSize`; what still does not fit is cut at `maxW` (no overlap on the
/// neighbour). The words of before were drawn at 5 to 6.5 pt everywhere.
inline void fit(NVGcontext* vg, Vec p, const char* s, float maxW, float size, float minSize, NVGcolor color,
                int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE) {
	std::shared_ptr<window::Font> f = boldFont();
	if (!f || f->handle < 0 || !s || !*s)
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	float w = nvgTextBounds(vg, 0.f, 0.f, s, nullptr, nullptr);
	if (maxW > 0.f && w > maxW && w > 0.f) {
		size = std::max(minSize, size * maxW / w);
		nvgFontSize(vg, size);
		w = nvgTextBounds(vg, 0.f, 0.f, s, nullptr, nullptr);
	}
	bool cut = maxW > 0.f && w > maxW + 0.5f;
	if (cut) {
		nvgSave(vg);
		float x0 = (align & NVG_ALIGN_LEFT) ? p.x : (align & NVG_ALIGN_RIGHT) ? p.x - maxW : p.x - maxW / 2.f;
		nvgIntersectScissor(vg, x0, p.y - size, maxW, 2.f * size);
		align = NVG_ALIGN_LEFT | (align & (NVG_ALIGN_TOP | NVG_ALIGN_MIDDLE | NVG_ALIGN_BOTTOM | NVG_ALIGN_BASELINE));
		p.x = x0;  // the start shown, the end cut
	}
	nvgTextAlign(vg, align);
	nvgFillColor(vg, color);
	nvgText(vg, p.x, p.y, s, nullptr);
	if (cut)
		nvgRestore(vg);
}

/// A field of the menu: a value typed, Enter sets it.
struct ValueField : ui::TextField {
	std::function<void(float)> done;
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			char* end = nullptr;
			float v = std::strtof(text.c_str(), &end);
			if (end != text.c_str() && done)
				done(v);
			if (ui::MenuOverlay* o = getAncestorOfType<ui::MenuOverlay>())
				o->requestDelete();
			e.consume(this);
		}
		if (!e.getTarget())
			ui::TextField::onSelectKey(e);
	}
};

}  // namespace editor_detail

#ifdef PUSHRACK_APP
struct EditorWidget : widget::OpaqueWidget, appcore::Spots {
	math::Rect tabRect(int t) const {
		const float tw = (box.size.x - kFollowW - tabsX()) / core::TAB_COUNT;
		return t == core::kEditTabLive ? math::Rect(Vec(tabsX() - liveW(), 0.f), Vec(liveW() - 2.f, kTabsH)) : math::Rect(Vec(tabsX() + t * tw, 0.f), Vec(tw - 2.f, kTabsH));
	}
	bool onScreen(const math::Rect& r, math::Rect& out) {
		out = math::Rect(getAbsoluteOffset(r.pos), r.size.mult(getAbsoluteZoom()));
		return r.size.x > 0.f;
	}
	/// "SEQ tab": the tab SEQ. -1: not such a word, or not here.
	int tabNamed(const char* word) const {
		char name[24], is[24] = "";
		if (tabWord(word, name, sizeof(name)))
			for (int t = 0; t < core::TAB_COUNT; t++) {
				if (table->tabs) table->tabs->tabName(t, is, sizeof(is));
				if (tabOn(t) && same(is, name)) return t;
			}
		return -1;
	}
	bool spot(const char* word, math::Rect& out) override {
		if (same(word, "#editor"))
			return onScreen(box.zeroPos(), out);
		math::Rect r;
		if (const int t = tabNamed(word); t >= 0)
			return onScreen(tabRect(t), out);
		auto inBody = [&](const core::EditBox& b) { return math::Rect(Vec(b.x, b.y + bodyY()), Vec(b.w, b.h)); };
		// What is shown now first: the buttons, the tabs, then the controls of the tab.
		for (int i = 0, k = 0; i < cfg.buttonCount && k < barN; i++)
			if (cfg.buttons[i].tab < 0) {
				if (same(cfg.buttons[i].label, word))
					r = math::Rect(Vec(barEdge[k], kTabsH + kGap), Vec(barEdge[k + 1] - barEdge[k] - 2.f, kBarH));
				k++;
			}
		// "Source" written so is RECOLTE's control, "SOURCE" the tab.
		for (int i = 0; i < placed.cells && r.size.x <= 0.f && std::any_of(word, word + std::strlen(word), [](char c) { return c >= 'a' && c <= 'z'; }); i++)
			if (!liveTab() && !std::strcmp(live[i].cell.t.name, word))
				r = inBody(placed.cell[i].box);
		for (int t = 0; t < core::TAB_COUNT && r.size.x <= 0.f; t++) {
			char name[24] = "";
			if (table->tabs) table->tabs->tabName(t, name, sizeof(name));
			if (tabOn(t) && same(name, word))
				r = tabRect(t);
		}
		if (r.size.x <= 0.f && liveOn() && same(word, "LIVE"))
			r = tabRect(core::kEditTabLive);
		for (int i = 0, n = 0; i < cfg.buttonCount && r.size.x <= 0.f && placed.actions.w > 0.f; i++)
			if (cfg.buttons[i].tab == tab) {
				if (same(cfg.buttons[i].label, word))
					r = inBody(tabButtonBox(n));
				n++;
			}
		for (int i = 0; i < placed.cells && r.size.x <= 0.f; i++)
			if (!liveTab() && same(live[i].cell.t.name, word))
				r = inBody(placed.cell[i].box);
		if (r.size.x <= 0.f && elements() > 1)
			for (int e = 0; e < elements(); e++)
				if (same(table->elementName[e], word))
					r = math::Rect(Vec(e * elemW(), 0.f), Vec(elemW() - 1.f, kTabsH));
		return onScreen(r, out);
	}
	bool elsewhere(const char* word, math::Rect& out, bool go) override {
		int in = -1, page = -1;
		if (const int t = tabNamed(word); t >= 0) {
			if (go && t != tab)
				setTab(t);
			return onScreen(tabRect(t), out);
		}
		for (int i = 0; i < table->count && in < 0; i++)
			if (same(table->c[i].t.name, word) && tabOn(table->c[i].t.tab))
				in = table->c[i].t.tab, page = table->c[i].page;
		for (int i = 0; i < cfg.buttonCount && in < 0; i++)
			if (cfg.buttons[i].tab >= 0 && same(cfg.buttons[i].label, word) && tabOn(cfg.buttons[i].tab))
				in = cfg.buttons[i].tab;
		if (in < 0)
			return false;
		if (go) {
			if (in != tab)
				setTab(in);
			const int perRow = std::max(1, static_cast<int>((box.size.x - 12.f + cfg.metrics.gapX) / (core::kEditCols * cfg.metrics.cellW + cfg.metrics.gapX)));
			scroll = page > 0 && table->tabs ? table->tabs->subOf(page) / perRow : 99;
		}
		return onScreen(tabRect(in), out);
	}
	bool says(const char* word, std::string& out) override {
		const bool all = same(word, "*");
		auto text = [&](const core::EditCell& c, float v) {
			char w[24] = "";
			format(c, v, w, sizeof(w));
			return std::string(w);
		};
		std::string seen;
		for (int i = 0; i < table->count; i++) {
			const core::EditCell& c = table->c[i];
			if (!all) {
				if (!same(c.t.name, word) || (c.t.prefix[0] && c.element != element))
					continue;
				return out = text(c, cfg.link ? cfg.link->shown(c.t.ref) : c.deflt()), true;
			}
			const int n = c.positions();
			if (n < 2)
				continue;
			int bare = 0;
			std::string list;
			for (int k = 0; k < n; k++) {
				const std::string w = text(c, c.t.min + static_cast<float>(k));
				bare += !w.empty() && w.find_first_not_of("+-0123456789") == std::string::npos;
				if (k < 6 || k == n - 1)
					list += (k ? " " : "") + (k == n - 1 && k > 6 ? "... " + w : w);
			}
			char tabName[24] = "";
			if (table->tabs)
				table->tabs->tabName(c.t.tab, tabName, sizeof(tabName));
			const std::string line = std::string(tabName) + " / " + c.t.name + " (" + std::to_string(n) + "): " + list + "\n";
			if (bare > n / 2 && seen.find(line) == std::string::npos)
				seen += line;
		}
		out = seen;
		return true;
	}
	bool button(const char* word, bool press, std::string* tip) override {
		for (int i = 0; i < cfg.buttonCount; i++)
			if (cfg.buttons[i].tab < 0 && same(cfg.buttons[i].label, word)) {
				if (press)
					pressButton(i);
				if (tip)
					*tip = cfg.buttons[i].tip ? cfg.buttons[i].tip : "";
				return true;
			}
		if (const bool redo = same(word, "REDO"); cfg.undoIsKey && cfg.link && (redo || same(word, "UNDO"))) {
			if (press)
				cfg.link->undo(redo);
			if (tip)
				*tip = redo ? "Redo" : "Undo";
			return true;
		}
		return false;
	}
	bool pages(int& now, int& all) override {
		now = placed.scroll, all = placed.rows - placed.rowsShown + 1;
		return placed.scrolls();
	}
	void pageBy(int by) override {
		const int all = placed.rows - placed.rowsShown + 1;
		if (all > 1)
			scroll = ((placed.scroll + by) % all + all) % all;
	}
	int grip() const override {
		return (hover >= 0 && hover < placed.cells && live[hover].cell.kind == core::EK_KNOB && live[hover].target != T_TEXT) || hoverHit.what == 6 ? 1 : 0;
	}
	/// What the mouse is on, in words: the tabs, the elements, the arrows (the controls and the buttons have their own).
	std::string hitTip(int what, int index) const {
		char n[24] = "";
		switch (what) {
			case 1: return string::f("%s: what the controls below change", index >= 0 && index < core::kEditElementsMax ? table->elementName[index] : "");
			case 2: {
				if (!table->tabs || !tabOn(index))
					return "";
				table->tabs->tabName(index, n, sizeof(n));
				const bool here = index == tab;
				if (here && placed.scrolls())
					return string::f("%s, page %d of %d\nclick again = the next page, wheel below = the pages", n, placed.scroll + 1, placed.rows - placed.rowsShown + 1);
				return std::string(n) + (here ? ": the page shown" : "\nclick = this page, wheel = from page to page");
			}
			case 3: return string::f("The panel follows the page the Push shows: %s\nclick = change", cfg.link && cfg.link->follow.load() ? "yes" : "no");
			case 4: return index >= 0 && index < cfg.buttonCount && !cfg.buttons[index].tip ? std::string(cfg.buttons[index].label) : "";
			case 6: return "Drag the points";
			case 7: return index < 0 ? "Page before" : "Next page";
			case 8: return "Click = done with this step";
			case 9: return "LIVE: eight controls to play with\nright click on one = choose what it turns";
			default: return "";
		}
	}
	appcore::Tip hoverTip;
#else
struct EditorWidget : widget::OpaqueWidget {
#endif
	EditorConfig cfg;
	std::unique_ptr<core::EditorTable> table = std::make_unique<core::EditorTable>();
	core::EditPlaced placed;
	uint32_t builtKey = 0xFFFFFFFFu;
	int tab = core::TAB_SOURCE, element = 0, scroll = 0;
	int followSeen = -1;
	int styleSeen = -1;  // (CERNES) the look the colours were set for

	// What a cell is now: a cell of the table, or one of a page Core draws
	// (the insert, the jacks), with its value.
	enum Target : uint8_t { T_TABLE, T_INSERT, T_MODAMT, T_MODSLOT, T_TEXT, T_INSFX, T_LIVE, T_COREFX };
	struct Live {
		core::EditCell cell;
		uint8_t target = T_TABLE;
		int slot = 0;           // the insert's slot, the jack
		float value = 0.f;
		bool locked = false;    // the value is the lock of the step edited
		bool modulated = false;
		float played = 0.f;
		char text[24] = {};
#ifdef PUSHRACK_APP
		uint8_t srcs = 0, src[3] = {};  // (app LIENS) what moves it
#endif
	};
	Live live[core::EditPlaced::kMaxCells];
	char shownText[core::EditPlaced::kMaxCells][24] = {};
	uint32_t textHash = 0;
	int wordsIn = 0, wordsSerial = 0;  // the words asked again now and then (Core's key moves a name)

	// The LIVE tab: the eight encoders of Note, big (cell n = LIVE n). A cell
	// of the editor when it turns one (the same ask as its tab), else turned
	// as Note turns it (Instrument::askLiveTurn).
	core::EditLiveSlot liveSlot[core::kLiveSlots];
	bool liveOn() const { return cfg.live && cfg.liveOf && cfg.mods; }
	bool liveTab() const { return tab == core::kEditTabLive && liveOn(); }
	float liveW() const { return liveOn() ? 26.f : 0.f; }
	void placeLive() {
		placed = core::EditPlaced();
		placed.tab = core::kEditTabLive;
		core::LiveShown::Page p = cfg.liveOf->liveShown.read();
		core::EditBox b[core::kLiveSlots];
		core::editorLivePlace(box.size.x - 12.f, bodyH(), b);
		for (int s = 0; s < core::kLiveSlots; s++) {
			core::editorLiveSlot(*table, *cfg.mods, p, s, liveSlot[s]);
			core::EditPlaced::Cell& c = placed.cell[placed.cells++];
			c.index = liveSlot[s].absent ? -1 : liveSlot[s].cell;
			c.col = s;
			c.box = b[s];
		}
	}
	/// Right click on LIVE n: what it turns (the menu of the module's LIVE).
	void liveMenu(int s) {
		const core::EditLiveSlot& ls = liveSlot[s];
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("LIVE %d: %s = %s", s + 1, ls.name, ls.value)));
		liveSlotMenu(menu, cfg.live, cfg.mods, s, ls.target < 0 && ls.name[0] ? std::string(ls.name) : std::string("its own"));
	}

	// (dekel fx2) CORE FX (core/SharedFxPage.hpp): the last section of the FX
	// tab on a machine with a REVERB/ECHO/DUCK page (Instrument::sendDuckPage),
	// the same eight roles as the Push's page, Core's real settings set through
	// core::busesLink() (turns left for Core: its Undo, its steps).
	Instrument* inst = nullptr;  // the module (null in the module browser)
	core::BusesPage coreFxPage;  // (2026-11-22, console) CORE BUSES in place of CORE FX (core/CoreBuses.hpp)
	bool coreFx = false;         // shown (step())
	static int64_t frameNow() { return APP->engine->getFrame(); }
	/// A tab the panel can show: the machine's, or FX for CORE FX alone (CHANT twinned).
	bool tabOn(int t) const { return (table->tabs && table->tabs->active(t)) || (t == core::TAB_FX && coreFx); }

	// The mouse.
	int hover = -1, pressed = -1, dragCell = -1, dragView = -1, dragHandle = -1;
	int hoverButton = -1;  // (accueil) a button: its tooltip says what it does
	float dragNorm = 0.f, dragAcc = 0.f;
	int gesture = 0;
	int dragKey = 0;           // the setting (or the view) taken: cellKey(), viewKey()
	float viewAt[4] = {};      // the settings of the view dragged, as asked (0..1)
	uint8_t viewMoved = 0;     // which of them this drag moved
	int wheelKey = 0;          // the last notch of the wheel: its setting, when, the value asked
	double wheelTime = -1.0;
	float wheelValue = 0.f;
	ui::Tooltip* tip = nullptr;
	int tipCell = -2;

	// The rows: tabs, buttons, then the tab.
	static constexpr float kTabsH = 13.f, kBarH = 12.f, kGap = 2.f;
	float bodyY() const { return kTabsH + kGap + (hasBar() ? kBarH + kGap : 0.f); }
	float bodyH() const { return box.size.y - bodyY(); }
	bool hasBar() const {
		for (int i = 0; i < cfg.buttonCount; i++)
			if (cfg.buttons[i].tab < 0)
				return true;
		return cfg.link != nullptr;  // the lock banner
	}
	/// (accueil) The buttons of the bar, one width while every word fits, else
	/// each as wide as its word asks. The edges, left to right; set by the drawing.
	static constexpr int kBarMax = 24;
	float barEdge[kBarMax + 1] = {};
	int barN = 0;
	void layBar(NVGcontext* vg) {
		float want[kBarMax], sum = 0.f, widest = 0.f;
		barN = 0;
		std::shared_ptr<window::Font> f = boldFont();
		if (f && f->handle >= 0)
			nvgFontFaceId(vg, f->handle);
		nvgFontSize(vg, core::kEditFontSmall);
		for (int i = 0; i < cfg.buttonCount && barN < kBarMax; i++) {
			if (cfg.buttons[i].tab >= 0)
				continue;
			char label[24];
			buttonWord(cfg.buttons[i], label, sizeof(label));
			want[barN] = nvgTextBounds(vg, 0.f, 0.f, label, nullptr, nullptr) + 6.f;
			sum += want[barN];
			widest = std::max(widest, want[barN]);
			barN++;
		}
		if (!barN)
			return;
		const float each = box.size.x / barN, more = (box.size.x - sum) / barN;  // `more` < 0: every word gives a little
		barEdge[0] = 0.f;
		for (int k = 0; k < barN; k++)
			barEdge[k + 1] = barEdge[k] + (widest <= each ? each : want[k] + more);
	}
	/// The word of a button now.
	void buttonWord(const EditorButton& b, char* out, size_t size) const {
		int state = cfg.link ? cfg.link->actionState(b.id) : 0;
		if (!(cfg.buttonLabel && cfg.buttonLabel(b.id, state, out, size)))
			std::snprintf(out, size, "%s%s", b.label, b.kind == EB_MENU ? " v" : "");
	}
	int elements() const { return table->elements; }
	float elemW() const { return elements() > 1 ? 18.f : 0.f; }
	static constexpr float kFollowW = 30.f;
	/// Where the eight tabs of Device start (after the elements and LIVE).
	float tabsX() const { return elemW() * elements() + (elements() > 1 ? 2.f : 0.f) + liveW(); }

	// (2026-11-19, r4 perf) The drawing goes into a framebuffer, painted again
	// only when what it reads changed (core/PaintCache.hpp): 30 to 60 cells of
	// text and arcs were drawn at every frame on every machine on screen.
	struct Paint : widget::Widget {
		EditorWidget* owner = nullptr;
		void draw(const DrawArgs& args) override {
			if (owner)
				owner->paint(args);
		}
	};
	widget::FramebufferWidget* fb_ = nullptr;
	Paint* paint_ = nullptr;
	core::PaintGate gate_;
	void ensureFb() {
		if (fb_)
			return;
		fb_ = new widget::FramebufferWidget;
		paint_ = new Paint;
		paint_->owner = this;
		fb_->addChild(paint_);
		addChild(fb_);
	}
	/// What paint() reads, summed up (each frame, after step() resolved the cells).
	uint32_t paintSignature() const {
		core::PaintSig g;
		g.add(textHash);
		g.addInt(wordsSerial);
		g.addInt(tab), g.addInt(element), g.addInt(scroll);
		g.addInt(hover), g.addInt(pressed), g.addInt(dragCell), g.addInt(dragView), g.addInt(dragHandle);
		g.addInt(placed.cells), g.addInt(placed.sections), g.addInt(placed.views), g.addInt(placed.rows);
		g.addBool(coreFx), g.addBool(liveTab());
#ifdef PUSHRACK_APP
		g.addInt(hoverHit.what == 7 ? hoverHit.index : 0), g.addInt(placed.rowsShown);
#endif
		g.addFloat(box.size.x), g.addFloat(box.size.y);
		for (int i = 0; i < placed.cells; i++) {
			g.addBool(live[i].modulated);
			if (live[i].modulated)
				g.addFloat(live[i].played);
#ifdef PUSHRACK_APP
			g.addInt(live[i].srcs | live[i].src[0] << 2 | live[i].src[1] << 10 | live[i].src[2] << 18);
#endif
		}
		if (liveTab())
			for (int s = 0; s < core::kLiveSlots; s++) {
				g.addText(liveSlot[s].name);
				g.addText(liveSlot[s].value);
				g.addInt(liveSlot[s].target);
			}
		for (int v = 0; v < placed.views; v++)
			for (int k = 0; k < 4; k++)
				g.addFloat(viewNorm(v, k, -1.f));
		if (cfg.link) {
			g.addBool(cfg.link->follow.load(std::memory_order_relaxed));
			g.addInt(lockStep());
			g.addInt(cfg.link->pushPage.load(std::memory_order_relaxed));
			for (int i = 0; i < cfg.buttonCount; i++) {
				int state = cfg.link->actionState(cfg.buttons[i].id);
				g.addInt(state);
				char label[24];
				if (cfg.buttonLabel && cfg.buttonLabel(cfg.buttons[i].id, state, label, sizeof(label)))
					g.addText(label);
			}
		}
		if (coreFx) {
			const core::BusesLink& link = core::busesLink();
			bool here = link.present(frameNow());
			g.addBool(here);
			if (here)
				for (int b = 0; b < 4; b++) g.addInt(link.state(b)), g.addInt(link.type(b)), g.addFloat(link.ret(b));
		}
		return g.h;
	}
	void draw(const DrawArgs& args) override {
		if (!fb_) {
			paint(args);
			return;
		}
		Widget::draw(args);  // the framebuffer
	}

	~EditorWidget() override { dropTip(); }

	// --- the table, the state ------------------------------------------------------
	void rebuild() {
		uint32_t k = cfg.key ? cfg.key() : 0u;
		if (k == builtKey && table->count > 0)
			return;
		builtKey = k;
		if (cfg.build)
			cfg.build(*table);
	}
	int lockStep() const { return cfg.link ? cfg.link->lockStep.load(std::memory_order_relaxed) : -1; }
	void lockWho(int st, char* out, size_t size) const {
		if (cfg.lockName)
			cfg.lockName(st, out, size);
		else
			std::snprintf(out, size, "STEP %d", st + 1);
	}
	/// The insert of the element shown.
	/// The insert of the element shown, on flat page `page`.
	bool insOfHere(int page) const {
		if (cfg.insOfPage)
			return cfg.insOfPage(page);
		return !cfg.insOfPages || (page >= 0 && page < 64 && ((cfg.insOfPages >> page) & 1u));
	}
	core::Insert* insert(int page) const {
		return insOfHere(page) && element >= 0 && element < core::kEditElementsMax && cfg.insOf[element] ? cfg.insOf[element] : cfg.ins;
	}
	/// POSITION is there (not on a page of insOfPages: a track's insert has one place).
	bool insPositioned(int page) const { return !((cfg.insOfPages || cfg.insOfPage) && insOfHere(page)); }
	float value(int ref) const { return cfg.link ? cfg.link->shown(ref) : 0.f; }
	void format(const core::EditCell& c, float v, char* out, size_t size) const {
		if (cfg.format)
			cfg.format(c, v, out, size);
		else
			core::editPlainText(c, v, out, size);
		if (c.t.stepped && c.t.min == 0.f && c.t.max == 1.f)  // a switch the machine wrote as a number
			if (const char* n = out + (*out == '+'); (*n == '0' || *n == '1') && !n[1])
				std::snprintf(out, size, "%s", *n == '1' ? "ON" : "OFF");
	}

	/// What placed cell `i` is now.
	void resolve(int i, Live& l) {
		const core::EditPlaced::Cell& pc = placed.cell[i];
		l = Live();
		if (liveTab() && pc.index < 0) {
			// LIVE n turned as Note turns it (its own control), or "--".
			const core::EditLiveSlot& ls = liveSlot[pc.col];
			l.slot = pc.col;
			l.target = ls.absent ? T_TEXT : T_LIVE;
			l.cell.t.set("", "", ls.name, -1, 0.f, 1.f, false);
			std::snprintf(l.text, sizeof(l.text), "%s", ls.value);
			return;
		}
		if (pc.index >= 0) {
			l.cell = table->c[pc.index];
			l.target = T_TABLE;
			// (v6 textures) no module (the browser's preview): the cell's default, not 0
			// (FRICHE's engines read "Mangrove", BRUME's first engine)
			l.value = cfg.link ? value(l.cell.t.ref) : l.cell.deflt();
			float v;
			if (cfg.link && lockStep() >= 0 && cfg.link->lockOf(l.cell.t.ref, v)) {
				l.locked = true;
				l.value = v;
			}
			if (cfg.modulated ? cfg.modulated(l.cell.t.ref, v) : (cfg.mod && cfg.mod->shownModulated(l.cell.t.ref, v))) {
				l.modulated = true;
				l.played = v;
			}
#ifdef PUSHRACK_APP
			if (cfg.mod && l.cell.mod >= 0)  // (app LIENS)
				for (const core::ModRoute& ro : cfg.mod->a.route)
					if (l.srcs < 3 && ro.target == l.cell.mod && ro.amount != 0.f && !ro.off)
						l.src[l.srcs++] = ro.source;
#endif
			if (l.cell.kind == core::EK_TEXT) {  // shown only (CANOPEE: what the pressure moves)
				l.target = T_TEXT;
				format(l.cell, l.value, l.text, sizeof(l.text));
			}
			else if (liveTab()) {  // LIVE n: a knob, whatever its kind in its tab
				l.cell.kind = core::EK_KNOB;
				l.slot = pc.col;
			}
			return;
		}
		uint8_t kind = placed.sec[pc.section].kind;
		core::EditCell& c = l.cell;
		c.enc = static_cast<int8_t>(pc.col);
		int page = placed.sec[pc.section].page;
		c.page = static_cast<int16_t>(page);  // the insert's page, for words() and the ask
		if (kind == core::EP_COREFX) {  // (fx2) a role of CORE FX, as Core published it
			core::CoreBusCell sc;
			coreFxPage.cell(core::busesLink(), frameNow(), pc.col, sc);
			l.slot = pc.col;
			std::snprintf(l.text, sizeof(l.text), "%s", sc.value);
			if (sc.none) {
				l.target = T_TEXT;
				c.kind = core::EK_TEXT;
				c.t.set("", "", sc.name, -1, 0.f, 1.f, false);
				return;
			}
			l.target = T_COREFX;
			c.t.set("", "", sc.name, -1, 0.f, sc.list ? static_cast<float>(sc.positions - 1) : sc.hi, sc.list);
			c.kind = sc.list ? core::EK_LIST : core::EK_KNOB;
			c.def = sc.def;
			l.value = sc.value01;
			return;
		}
		if ((kind == core::EP_INSERT || kind == core::EP_INSERT2) && insert(page)) {
			core::InsertState st = insert(page)->shown.read();
			int sub = kind == core::EP_INSERT2 ? 1 : 0;
			bool positioned = insPositioned(page);
			int slot = core::insertSlotOf(st, sub, pc.col, positioned);
			l.slot = slot;
			char name[16], val[24];
			core::insertColumn(st, sub, pc.col, name, sizeof(name), val, sizeof(val), positioned);
			if (slot == core::kInsertNothing) {
				l.target = T_TEXT;
				return;
			}
			l.target = T_INSERT;
			c.t.set("", "", name, slot, 0.f, 1.f, false);
			if (slot == -3) {
				l.target = T_INSFX;
				c.kind = core::EK_LIST;
				c.t.stepped = true;
				c.t.max = core::IFX_COUNT - 1;
				l.value = st.editFx();  // (v2) the slot shown
				std::snprintf(l.text, sizeof(l.text), "%s", val);
			}
			else if (slot == -2) {
				c.def = 1.f;
				l.value = st.editMix();
			}
			else if (slot == -1 && st.edit) {  // slot B shown: its BAND, not the POSITION of both
				l.slot = core::kInsertBandB;
				c.t.ref = core::kInsertBandB;
				c.kind = core::EK_KNOB;
				c.turned = true;
				c.t.stepped = true;
				c.t.max = static_cast<float>(core::band::kWalk - 1);
				l.value = static_cast<float>(core::band::walkOf(st.bandMode(), st.bandHz, st.bandOct));
			}
			else if (slot == -1) {
				c.kind = core::EK_SWITCH;
				c.t.stepped = true;
				l.value = st.pos;
			}
			else if (slot == core::kInsertSlotAB) {  // (v2) SLOT A / B
				c.kind = core::EK_SWITCH;
				c.t.stepped = true;
				l.value = st.edit;
			}
			else {
				const core::InsertParam& q = core::insertSpec(st.editFx()).p[slot];
				c.def = q.def;
				l.value = st.p[st.editFx()][slot];
				if (q.steps > 0) {
					c.t.stepped = true;
					c.t.max = static_cast<float>(q.steps - 1);
					c.kind = q.steps <= 3 ? core::EK_SWITCH : core::EK_LIST;
				}
			}
			return;
		}
		if (kind == core::EP_CVIN && cfg.mod && cfg.mods) {
			if (pc.col < core::kModIns) {
				l.target = T_MODSLOT;
				l.slot = pc.col;
				c.kind = core::EK_LIST;
				char n[8];
				std::snprintf(n, sizeof(n), "MOD %d", pc.col + 1);
				c.t.set("", "", n, -1, 0.f, 1.f, true);
				cfg.mods->label(cfg.mod->shownTarget[pc.col].load(std::memory_order_relaxed), l.text, sizeof(l.text));
			}
			else {
				int s = pc.col - core::kModIns;
				l.target = T_MODAMT;
				l.slot = s;
				char n[12];
				std::snprintf(n, sizeof(n), "AMT %d%s", s + 1, cfg.mod->shownWired[s].load(std::memory_order_relaxed) ? "*" : "");
				c.t.set("", "", n, -1, -1.f, 1.f, false);
				c.def = core::kModAmountDefault;
				l.value = cfg.mod->shownAmount[s].load(std::memory_order_relaxed);
			}
			return;
		}
		if (kind == core::EP_CVOUT && cfg.mod && cfg.mods) {
			if (pc.col < core::kCvOuts) {
				l.target = T_MODSLOT;
				l.slot = core::kModIns + pc.col;
				c.kind = core::EK_LIST;
				char n[8];
				std::snprintf(n, sizeof(n), "OUT %d", pc.col + 1);
				c.t.set("", "", n, -1, 0.f, 1.f, true);
				cfg.mods->sourceName(cfg.mod->shownSource[pc.col].load(std::memory_order_relaxed), l.text, sizeof(l.text));
			}
			else if (pc.col < 2 * core::kCvOuts) {
				int o = pc.col - core::kCvOuts;
				l.target = T_TEXT;
				c.kind = core::EK_TEXT;
				char n[10];
				std::snprintf(n, sizeof(n), "VOLTS %d", o + 1);
				c.t.set("", "", n, -1, 0.f, 1.f, false);
				std::snprintf(l.text, sizeof(l.text), "%+.2fV", cfg.mod->shownVolts[o].load(std::memory_order_relaxed));
			}
			else {  // nothing there: no knob drawn
				l.target = T_TEXT;
				c.kind = core::EK_TEXT;
			}
			return;
		}
		l.target = T_TEXT;
	}
	/// The words of a cell's value.
	void words(const Live& l, float v, char* out, size_t size) const {
		if (l.target == T_TEXT || l.target == T_MODSLOT || l.target == T_INSFX || l.target == T_LIVE) {
			std::snprintf(out, size, "%s", l.text);
			return;
		}
		if (l.target == T_INSERT) {
			core::Insert* ins = insert(l.cell.page);
			core::InsertState st = ins ? ins->shown.read() : core::InsertState();
			if (l.slot == -2)
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			else if (l.slot == -1)
				std::snprintf(out, size, "%s%s", v >= 0.5f ? "POST" : "PRE", st.slideOff() ? " cut" : "");
			else if (l.slot == core::kInsertBandB) {
				int m = 0;
				float hz = 1000.f, oct = 2.f;
				core::band::fromWalk(static_cast<int>(std::lround(v)), m, hz, oct);
				core::band::text(m, hz, oct, out, size);
			}
			else if (l.slot == core::kInsertSlotAB)  // (v2)
				std::snprintf(out, size, "%s", v >= 0.5f ? "B" : "A");
			else
				core::insertValueText(st.editFx(), l.slot, v, out, size);
			return;
		}
		if (l.target == T_MODAMT) {
			core::ModIn::amountText(v, out, size);
			return;
		}
		if (l.target == T_COREFX) {  // (fx2) Core's words
			coreFxPage.textAt(core::busesLink(), frameNow(), l.slot, v, out, size);
			return;
		}
		format(l.cell, v, out, size);
	}

	// --- asking --------------------------------------------------------------------------
	int newGesture() { return core::kEditGestureBase + (++gesture & 0xFFFF); }
	/// The setting a cell shows (its place on the screen may show another one a frame later).
	int cellKey(const Live& l) const {
		const int ref = l.target == T_TABLE ? l.cell.t.ref + 1 : ((l.cell.page & 0xFF) << 5) + ((l.slot + 4) & 0x1F);
		return (l.target << 25) | ((ref & 0x1FFF) << 12) | ((element & 0xF) << 8) | ((lockStep() + 1) & 0xFF);
	}
	int viewKey(int v) const { return ((placed.view[v].index * 64 + element) << 8) + ((lockStep() + 1) & 0xFF); }
	/// The mouse lets go of what it holds: the place shows another setting.
	void dropDrag() {
		if (dragCell < 0 && dragView < 0)
			return;
		APP->window->cursorUnlock();
		if (cfg.link)
			cfg.link->end(core::kEditGestureBase + (gesture & 0xFFFF));
		dragCell = dragView = -1;
	}
	void send(const Live& l, float v, int g) {
		if (!cfg.link)
			return;
		v = l.cell.clamp(v);
#ifdef PUSHRACK_APP
		touchSeen(l, v);
#endif
		switch (l.target) {
			case T_TABLE: {
				int st = lockStep();
				if (st >= 0 && l.cell.t.ref >= 0) {
					core::EditAsk e;
					e.op = core::EA_LOCK;
					e.a = static_cast<int16_t>(l.cell.t.ref);
					e.b = st;
					e.v = v;
					e.gesture = g;
					cfg.link->ask(e);
				}
				else
					cfg.link->set(l.cell.t.ref, v, g, l.cell.element);
				break;
			}
			case T_INSERT:
			case T_INSFX: {
				core::EditAsk e;
				e.op = core::EA_INSERT;
				e.a = static_cast<int16_t>(l.slot);
				e.v = v;
				e.gesture = g;
				e.element = static_cast<int8_t>(element);
				e.b = l.cell.page;  // which insert (FORET: the track's, or the master's)
				cfg.link->ask(e);
				break;
			}
			case T_COREFX:  // (fx2) the turns that bring Core's setting there
				coreFxPage.setTo(core::busesLink(), frameNow(), l.slot, v);
				break;
			case T_MODAMT: {
				core::EditAsk e;
				e.op = core::EA_MODAMT;
				e.a = static_cast<int16_t>(l.slot);
				e.v = v;
				e.gesture = g;
				cfg.link->ask(e);
				break;
			}
			default: break;
		}
	}
	void sendOnce(const Live& l, float v) {
		int g = newGesture();
		send(l, v, g);
		if (cfg.link)
			cfg.link->end(g);
	}
	/// A list: its positions in a menu.
	void listMenu(int i) {
		Live l = live[i];
		ui::Menu* menu = createMenu();
		if (l.target == T_INSFX) {
			core::Insert* in = insert(l.cell.page);
			// (v2) SLOT B shown: the catalogue sets B (EA_INSERT, the slot shown)
			if (in && in->shown.edit.load(std::memory_order_relaxed)) {
				EditorWidget* me = this;
				insertMenuWith(menu, "INSERT B: the effect after the first", [in]() { return in->shown.fx2.load(std::memory_order_relaxed); },
				               [me, l](int f) { me->sendOnce(l, static_cast<float>(f)); });
				return;
			}
			insertMenu(menu, in);
			return;
		}
		if (l.target == T_MODSLOT) {
			modMenu(menu, cfg.mod, cfg.mods, l.slot);
			return;
		}
		EditorWidget* me = this;
		if (cfg.listMenu && cfg.listMenu(l.cell, l.value, menu, [me, l](float v) { me->sendOnce(l, v); }))
			return;
		menu->addChild(createMenuLabel(l.cell.t.name));
		int n = l.cell.positions();
		if (n > core::families::kLongList && n <= core::families::kMax) {  // (familles)
			std::vector<std::string> names;
			for (int k = 0; k < n; k++) {
				char w[24] = "";
				words(l, l.cell.t.min + k, w, sizeof(w));
				names.push_back(w);
			}
			core::families::List fam = cfg.familyList ? cfg.familyList(l.cell) : core::families::List();
			core::families::Named known;
			if (fam.count != n)
				for (const core::families::Vocab* v : {&core::families::kFilterVocab, &core::families::kStyleVocab, &core::families::kTableVocab, &core::families::kTapVocab})
					if (known.take(*v, n, [&](int k) { return names[k].c_str(); })) {
						fam = known.list;
						break;
					}
			if (fam.count == n) {
				const float lo = l.cell.t.min;
				const int now = static_cast<int>(std::lround(l.value - lo));
				familyMenu(menu, fam, [now]() { return now; }, [names](int k) { return names[k]; }, [me, l, lo](int k) { me->sendOnce(l, lo + static_cast<float>(k)); });
				return;
			}
		}
		for (int k = 0; k < n && k < 128; k++) {
			float v = l.cell.t.min + k;
			char w[24];
			words(l, v, w, sizeof(w));
			EditorWidget* self = this;
			menu->addChild(createCheckMenuItem(w, "", [=]() { return std::lround(l.value) == std::lround(v); }, [=]() { self->sendOnce(l, v); }));
		}
	}
	/// Right click on a cell.
	void cellMenu(int i) {
		Live l = live[i];
		if (l.target == T_TEXT)
			return;
		if (l.target == T_MODSLOT || l.target == T_INSFX) {
			listMenu(i);
			return;
		}
		EditorWidget* self = this;
		ui::Menu* menu = createMenu();
		char head[64], w[24];
		if (l.target == T_TABLE)
			table->where(placed.cell[i].index, head, sizeof(head));
		else
			std::snprintf(head, sizeof(head), "%s", l.cell.t.name);
		menu->addChild(createMenuLabel(head));
		words(l, l.value, w, sizeof(w));
		menu->addChild(createMenuLabel(std::string(l.locked ? "Lock of the step: " : "Value: ") + w));
		// A value typed, in the setting's own units.
		menu->addChild(createMenuLabel(string::f("Type a value (%g .. %g), Enter:", l.cell.t.min, l.cell.t.max)));
		editor_detail::ValueField* field = new editor_detail::ValueField;
		field->box.size.x = 120.f;
		field->text = string::f("%g", l.value);
		field->done = [=](float v) { self->sendOnce(l, v); };
		menu->addChild(field);
		APP->event->setSelectedWidget(field);
		field->selectAll();
		char d[24];
		words(l, l.cell.deflt(), d, sizeof(d));
		menu->addChild(createMenuItem("Default", d, [=]() { self->sendOnce(l, l.cell.deflt()); }));
		if (l.target == T_TABLE && cfg.cellMenuMore)  // (lot2012 atelier2)
			cfg.cellMenuMore(l.cell, menu, [self, l](int ref, float v) {
				if (!self->cfg.link)
					return;
				const int g = self->newGesture();
				self->cfg.link->set(ref, v, g, l.cell.element);
				self->cfg.link->end(g);
			});
		if (l.target == T_TABLE && lockStep() >= 0 && l.locked) {
			int st = lockStep();
			char who[32];
			lockWho(st, who, sizeof(who));
			menu->addChild(createMenuItem(string::f("Unlock (%s)", who), "", [=]() {
				core::EditAsk e;
				e.op = core::EA_UNLOCK;
				e.a = static_cast<int16_t>(l.cell.t.ref);
				e.b = st;
				self->cfg.link->ask(e);
			}));
		}
		// The jacks: this setting as the target of MOD 1-4.
		if (l.target == T_TABLE && l.cell.mod >= 0 && cfg.mod && cfg.mods) {
			menu->addChild(new MenuSeparator);
			core::ModIn* mod = cfg.mod;
			int target = l.cell.mod;
			for (int s = 0; s < core::kModIns; s++) {
				bool here = mod->shownTarget[s].load(std::memory_order_relaxed) == target;
				char other[24] = "";
				if (!here)
					cfg.mods->label(mod->shownTarget[s].load(std::memory_order_relaxed), other, sizeof(other));
				menu->addChild(createCheckMenuItem(string::f("Modulate by MOD %d", s + 1), here ? "" : other, [=]() { return mod->shownTarget[s].load() == target; },
				                                   [=]() { mod->askSet(s, mod->shownTarget[s].load() == target ? -1 : target); }));
			}
			modRouteMenu(menu, mod, target);  // (2026-11-05) MOD by gesture, at the mouse
			int cv = cfg.mods->sourceOfTarget(target);
			for (int o = 0; o < core::kCvOuts; o++)
				menu->addChild(createCheckMenuItem(string::f("Give it at CV OUT %d", o + 1), "", [=]() { return mod->shownSource[o].load() == cv; },
				                                   [=]() { mod->askSet(core::kModIns + o, mod->shownSource[o].load() == cv ? core::CVS_OFF : cv); }));
		}
		// The LIVE page: this setting on an encoder of Note (the LEARN of the Push).
		if (l.target == T_TABLE && l.cell.mod >= 0 && liveOn()) {
			core::Live* lv = cfg.live;
			Instrument* m = cfg.liveOf;
			int target = l.cell.mod;
			std::string on;
			for (int s = 0; s < core::kLiveSlots; s++)
				if (lv->shownTarget[s].load(std::memory_order_relaxed) == target)
					on += (on.empty() ? "LIVE " : ",") + std::to_string(s + 1);
			if (!(cfg.mod && cfg.mods))
				menu->addChild(new MenuSeparator);
			menu->addChild(createSubmenuItem("Put on LIVE 1-8", on, [lv, m, target](ui::Menu* sub) {
				core::LiveShown::Page p = m->liveShown.read();
				for (int s = 0; s < core::kLiveSlots; s++) {
					bool here = lv->shownTarget[s].load(std::memory_order_relaxed) == target;
					sub->addChild(createCheckMenuItem(string::f("LIVE %d", s + 1), here ? "" : p.name[s], [lv, s, target]() { return lv->shownTarget[s].load() == target; },
					                                  [lv, s, target]() { lv->askSet(s, lv->shownTarget[s].load() == target ? -1 : target); }));
				}
			}));
		}
	}

	// --- events --------------------------------------------------------------------------
	/// Where a point is: 0 nothing, 1 the element, 2 a tab, 3 follow, 4 a button,
	/// 5 a cell, 6 a view, 7 the scroll arrows, 8 the lock banner, 9 the LIVE tab.
	struct Hit {
		int what = 0, index = -1;
	};
#ifdef PUSHRACK_APP
	Hit hoverHit;
#endif
	Hit hitAt(Vec p) const {
		Hit h;
		if (p.y < kTabsH) {
			if (p.x < elemW() * elements()) {
				h.what = 1;
				h.index = static_cast<int>(p.x / elemW());
			}
			else if (p.x >= box.size.x - kFollowW)
				h.what = 3;
			else if (p.x < tabsX())
				h.what = liveOn() && p.x >= tabsX() - liveW() ? 9 : 0;
			else {
				float tw = (box.size.x - kFollowW - tabsX()) / core::TAB_COUNT;
				h.what = 2;
				h.index = std::min(core::TAB_COUNT - 1, static_cast<int>((p.x - tabsX()) / tw));
			}
			return h;
		}
		if (hasBar() && p.y >= kTabsH + kGap && p.y < kTabsH + kGap + kBarH) {
			if (lockStep() >= 0) {
				h.what = 8;
				return h;
			}
			int n = 0;
			for (int i = 0; i < cfg.buttonCount; i++)
				n += cfg.buttons[i].tab < 0;
			if (n > 0) {
				int k = std::min(n - 1, static_cast<int>(p.x / (box.size.x / n)));
				if (barN == std::min(n, kBarMax))
					for (k = 0; k < barN - 1 && p.x >= barEdge[k + 1];)
						k++;
				for (int i = 0; i < cfg.buttonCount; i++)
					if (cfg.buttons[i].tab < 0 && k-- == 0) {
						h.what = 4;
						h.index = i;
					}
			}
			return h;
		}
		float bx = p.x, by = p.y - bodyY();
		if (by < 0.f)
			return h;
		if (placed.scrolls() && bx >= box.size.x - 10.f) {
			h.what = 7;
			h.index = by < bodyH() / 2 ? -1 : 1;
			return h;
		}
		int c = core::editorCellAt(placed, bx, by);
		if (c >= 0) {
			h.what = 5;
			h.index = c;
			return h;
		}
		for (int v = 0; v < placed.views; v++)
			if (placed.view[v].box.in(bx, by)) {
				h.what = 6;
				h.index = v;
				return h;
			}
		if (placed.actions.w > 0.f && placed.actions.in(bx, by)) {
			int k = tabButtonAt(bx, by);
			if (k >= 0) {
				h.what = 4;
				h.index = k;
			}
		}
		return h;
	}
	/// The buttons of the tab, in the slot left for them: four a row.
	int tabButtonAt(float x, float y) const {
		int n = 0;
		for (int i = 0; i < cfg.buttonCount; i++) {
			if (cfg.buttons[i].tab != tab)
				continue;
			core::EditBox b = tabButtonBox(n++);
			if (b.in(x, y))
				return i;
		}
		return -1;
	}
	core::EditBox tabButtonBox(int n) const {
		core::EditBox b;
		const core::EditBox& a = placed.actions;
		b.w = a.w / 4.f - 4.f;
		b.h = 13.f;
		b.x = a.x + (n % 4) * (a.w / 4.f) + 2.f;
		b.y = a.y + cfg.metrics.titleH + (n / 4) * 15.f;
		return b;
	}
	void pressButton(int i) {
		if (!cfg.link || i < 0 || i >= cfg.buttonCount)
			return;
		const EditorButton& b = cfg.buttons[i];
		switch (b.kind) {
			case EB_UNDO: cfg.link->undo(false); break;
			case EB_REDO: cfg.link->undo(true); break;
			case EB_MENU:
				if (cfg.buttonMenu) {
					ui::Menu* menu = createMenu();
					menu->addChild(createMenuLabel(b.tip ? b.tip : b.label));
					cfg.buttonMenu(b.id, menu);
				}
				break;
			default: cfg.link->act(b.id, b.argIsElement ? element : b.arg); break;
		}
	}
	void setTab(int t) {
		if (!(t == core::kEditTabLive && liveOn()) && !tabOn(t))
			return;
		tab = t;
		scroll = 0;
		if (cfg.link)
			cfg.link->panelTab.store(t, std::memory_order_relaxed);
	}
	void setElement(int e) {
		element = e < 0 ? 0 : (e >= elements() ? elements() - 1 : e);
		if (cfg.link)
			cfg.link->panelElement.store(element, std::memory_order_relaxed);
	}

	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS)
			return;
		Hit h = hitAt(e.pos);
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			if (h.what == 5) {
				if (liveTab())
					liveMenu(placed.cell[h.index].col);
				else
					cellMenu(h.index);
				e.consume(this);
			}
			else if (h.what == 9) {
				core::Live* lv = cfg.live;
				ui::Menu* menu = createMenu();
				menu->addChild(createMenuLabel("LIVE: the 8 encoders of Note"));
				menu->addChild(createMenuItem("All eight back to default", "", [lv]() { lv->askAll(); }));
				e.consume(this);
			}
			else if (h.what == 3 || h.what == 2)
				e.consume(this);
			else if (h.what == 4 && appcore::genMenu() && h.index >= 0 && h.index < cfg.buttonCount && same(cfg.buttons[h.index].label, "GEN")) {
				if (auto* mw = getAncestorOfType<app::ModuleWidget>(); mw && mw->module)
					appcore::genMenu()(mw->module->id), e.consume(this);
			}
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		e.consume(this);
		pressed = -1;
		dragCell = dragView = -1;
#ifdef PUSHRACK_APP
		linkCell = -1;
#endif
		switch (h.what) {
			case 1: setElement(h.index); break;
#ifdef PUSHRACK_APP
			case 2:
				if (h.index == tab)
					pageBy(1);
				else
					setTab(h.index);
				break;
#else
			case 2: setTab(h.index); break;
#endif
			case 9: setTab(core::kEditTabLive); break;
			case 3:
				if (cfg.link)
					cfg.link->follow.store(!cfg.link->follow.load());
				break;
			case 4: pressButton(h.index); break;
			case 7: scroll += h.index; break;
			case 8:
				if (cfg.link)
					cfg.link->lockStep.store(-1);
				break;
			case 5: {
				pressed = h.index;
				const Live& l = live[h.index];
				dragKey = cellKey(l);
#ifdef PUSHRACK_APP
				if (linkPress(h.index, e.pos))
					break;
#endif
				if (l.target == T_TEXT)
					break;
				if (l.cell.kind == core::EK_LIST || l.target == T_MODSLOT || l.target == T_INSFX) {
					listMenu(h.index);
					break;
				}
				if (l.cell.kind == core::EK_SWITCH) {
					int n = l.cell.positions();
					const core::EditBox& b = placed.cell[h.index].box;
					float y0 = bodyY() + b.y + 9.f, segH = (b.h - 11.f) / (n > 0 ? n : 1);
					int k = static_cast<int>((e.pos.y - y0) / segH);
					if (k >= 0 && k < n)
						sendOnce(l, l.cell.t.min + k);
					break;
				}
				dragCell = h.index;
				dragNorm = l.cell.norm(l.value);
				dragAcc = 0.f;
				gesture = gesture + 1;
				break;
			}
			case 6: {
				dragView = h.index;
				dragHandle = viewHandle(h.index, Vec(e.pos.x, e.pos.y - bodyY()));
				dragKey = viewKey(h.index);
				viewMoved = 0;
				gesture = gesture + 1;
				break;
			}
			default: break;
		}
	}
	void onDragStart(const DragStartEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && (dragCell >= 0 || dragView >= 0))
			APP->window->cursorLock();
#ifdef PUSHRACK_APP
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && linkCell >= 0 && armedFor(linkCell) >= 0)
			APP->window->cursorLock();
#endif
	}
#ifdef PUSHRACK_APP
	/// The mouse turns cell `l` to `v`: a LEARN of the window (app/ui/Xl.inl) wants to know which.
	void turnSeen(const Live& l, float v) const {
		if (l.target != T_TABLE || v == l.value)
			return;
		AppLinks& a = AppLinks::get();
		a.turned = cfg.mods && cfg.mods->valid(l.cell.mod) ? cfg.mods->t[l.cell.mod].autoId : -1;
		a.turns++;
		touchSeen(l, v);
	}
	/// (courbes) ... to `v` with the mouse, in any way: not a lock of a step.
	void touchSeen(const Live& l, float v) const {
		const AppLinks& a = AppLinks::get();
		if (!a.touch || l.target != T_TABLE || v == l.value || lockStep() >= 0 || !cfg.mods || !cfg.mods->valid(l.cell.mod))
			return;
		auto* mw = const_cast<EditorWidget*>(this)->getAncestorOfType<app::ModuleWidget>();
		if (mw && mw->module)
			a.touch(mw->module->id, cfg.mods->t[l.cell.mod].autoId, l.value);
	}
#endif
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		if (e.mouseDelta.x == 0.f && e.mouseDelta.y == 0.f)
			return;  // sent at each frame while the button is held: a click alone writes nothing
		bool fine = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
		int g = core::kEditGestureBase + (gesture & 0xFFFF);
#ifdef PUSHRACK_APP
		if (linkCell >= 0)
			return linkDrag(e.mouseDelta.y, fine);
#endif
		if (dragCell >= 0 && dragCell < placed.cells) {
			const Live& l = live[dragCell];
			if (l.target == T_LIVE) {
				// As the encoder of Note: detents (4 px each), its law, its Shift.
				dragAcc += -e.mouseDelta.y;
				int steps = static_cast<int>(dragAcc / 4.f);
				if (steps != 0 && cfg.liveOf) {
					dragAcc -= steps * 4.f;
					cfg.liveOf->askLiveTurn(l.slot, steps, fine);
				}
			}
			else if (l.target == T_COREFX) {
				// (fx2) As Core's encoder: detents (4 px each), 2 % a step, Shift a tenth.
				dragAcc += -e.mouseDelta.y;
				int steps = static_cast<int>(dragAcc / 4.f);
				if (steps != 0) {
					dragAcc -= steps * 4.f;
					coreFxPage.nudge(core::busesLink(), frameNow(), l.slot, steps, fine);
				}
			}
			else if (l.cell.t.stepped) {
				dragAcc += -e.mouseDelta.y;
				int steps = static_cast<int>(dragAcc / (fine ? 24.f : 8.f));
				if (steps != 0) {
					dragAcc -= steps * (fine ? 24.f : 8.f);
					float v = l.cell.clamp(std::lround(l.value) + static_cast<float>(steps));
#ifdef PUSHRACK_APP
					turnSeen(l, v);
#endif
					live[dragCell].value = v;
					send(l, v, g);
				}
			}
			else {
				dragNorm += -e.mouseDelta.y / (fine ? 1500.f : 150.f);
				dragNorm = dragNorm < 0.f ? 0.f : (dragNorm > 1.f ? 1.f : dragNorm);
				float v = l.cell.denorm(dragNorm);
#ifdef PUSHRACK_APP
				turnSeen(l, v);
#endif
				live[dragCell].value = v;
				send(l, v, g);
			}
		}
		else if (dragView >= 0)
			viewDrag(dragView, dragHandle, e.mouseDelta, fine, g);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
#ifdef PUSHRACK_APP
		if (linkCell >= 0) {
			APP->window->cursorUnlock();
			linkCell = pressed = -1;
			return;
		}
#endif
		if (dragCell >= 0 || dragView >= 0) {
			APP->window->cursorUnlock();
			if (cfg.link)
				cfg.link->end(core::kEditGestureBase + (gesture & 0xFFFF));
		}
		dragCell = dragView = -1;
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (pressed >= 0 && pressed < placed.cells && live[pressed].cell.kind == core::EK_KNOB && live[pressed].target != T_TEXT && live[pressed].target != T_LIVE) {
			const float v = live[pressed].cell.deflt();
			if (dragCell == pressed) {  // held by the second press: the drag goes on from the default, one gesture
				send(live[pressed], v, core::kEditGestureBase + (gesture & 0xFFFF));
				dragNorm = live[pressed].cell.norm(v);
				dragAcc = 0.f;
				live[pressed].value = v;
			}
			else
				sendOnce(live[pressed], v);
			e.consume(this);
		}
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		Hit h = hitAt(e.pos);
		if (e.scrollDelta.y == 0.f)
			return;
		int d = e.scrollDelta.y > 0.f ? 1 : -1;
		if (h.what == 5) {
			const Live& l = live[h.index];
			if (l.target == T_TEXT || l.target == T_MODSLOT)
				return;
			bool fine = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
			if (l.target == T_LIVE) {  // a detent, as the encoder of Note
				if (cfg.liveOf)
					cfg.liveOf->askLiveTurn(l.slot, d, fine);
				e.consume(this);
				return;
			}
			if (l.target == T_COREFX && !l.cell.t.stepped) {  // (fx2) a detent of Core's encoder
				coreFxPage.nudge(core::busesLink(), frameNow(), l.slot, d, fine);
				e.consume(this);
				return;
			}
			// A quick notch starts from the last one: a machine publishes 30 times a second.
			const int key = cellKey(l);
			const double now = system::getTime();
			const float from = key == wheelKey && now - wheelTime < 0.2 ? wheelValue : l.value;
			float v = l.cell.t.stepped ? from + d : from + d * (l.cell.t.max - l.cell.t.min) * (fine ? 0.001f : 0.01f);
			// One gesture a setting: a second without a notch ends it (the Undo's own rule).
			send(l, v, 0x20000000 | key);
			wheelKey = key;
			wheelTime = now;
			wheelValue = l.cell.clamp(v);
			live[h.index].value = wheelValue;
			e.consume(this);
		}
		else if (h.what == 2 || h.what == 1) {
			if (h.what == 2)
				for (int k = 1; k < core::TAB_COUNT; k++) {
					int t = (tab - d * k + 8 * core::TAB_COUNT) % core::TAB_COUNT;
					if (tabOn(t)) {
						setTab(t);
						break;
					}
				}
			else
				setElement((element - d + elements()) % elements());
			e.consume(this);
		}
		else if (placed.scrolls() && e.pos.y >= bodyY()) {
			scroll -= d;
			e.consume(this);
		}
	}
	void onHover(const HoverEvent& e) override {
		Hit h = hitAt(e.pos);
		hover = h.what == 5 ? h.index : -1;
		hoverButton = h.what == 4 ? h.index : -1;
#ifdef PUSHRACK_APP
		hoverHit = h;
		hoverTip.say(h.what == 5 ? "" : hitTip(h.what, h.index));
#endif
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hover = hoverButton = -1;
		dropTip();
#ifdef PUSHRACK_APP
		hoverHit = Hit();
		hoverTip.say("");
#endif
		OpaqueWidget::onLeave(e);
	}
	static constexpr int kTipButton = 1000;  // tipCell: a button
	/// A long sentence in lines of about seventy letters.
	static std::string folded(std::string s) {
		for (size_t from = 0; s.size() - from > 76;) {
			size_t at = s.rfind(' ', from + 70);
			if (at == std::string::npos || at <= from)
				break;
			s[at] = '\n';
			from = at + 1;
		}
		return s;
	}
	void dropTip() {
		if (tip) {
			if (tip->parent)
				tip->parent->removeChild(tip);
			delete tip;
			tip = nullptr;
		}
		tipCell = -2;
	}

	// --- the views --------------------------------------------------------------------------
	/// Handle `k` of view `v` sets something (FORET's FILTER ENV has no decay, no sustain).
	bool handleOn(int v, int k) const { return table->v[placed.view[v].index].kind != core::EV_ADSR || k != 1 || viewCell(v, 1) || viewCell(v, 2); }
	/// The handle of view `v` near `p` (body coordinates).
	int viewHandle(int v, Vec p) const {
		Vec pts[4];
		int n = viewPoints(v, pts);
		int best = -1;
		float bd = 1e9f;
		for (int k = 0; k < n; k++) {
			float d = pts[k].minus(p).norm();
			if (d < bd && handleOn(v, k)) {
				bd = d;
				best = k;
			}
		}
		return best;
	}
	const core::EditCell* viewCell(int v, int k) const {
		int c = table->v[placed.view[v].index].cell[k];
		return c >= 0 ? &table->c[c] : nullptr;
	}
	float viewNorm(int v, int k, float dflt = 0.f) const {
		const core::EditCell* c = viewCell(v, k);
		if (!c)
			return dflt;
		if (v == dragView && ((viewMoved >> k) & 1))
			return viewAt[k];  // what the hand asked
		float x = 0.f;
		return c->norm(lockStep() >= 0 && cfg.link->lockOf(c->t.ref, x) ? x : value(c->t.ref));
	}
	core::EditBox viewInner(int v) const {
		core::EditBox b = placed.view[v].box;
		b.x += 4.f;
		b.y += cfg.metrics.titleH + 2.f;
		b.w -= 8.f;
		b.h -= cfg.metrics.titleH + 5.f;
		return b;
	}
	/// The handles of a view (body coordinates): ADSR = peak, sustain, release
	/// end; FILTER = the corner; LFO = the crest.
	int viewPoints(int v, Vec* pts) const {
		const core::EditView& w = table->v[placed.view[v].index];
		core::EditBox b = viewInner(v);
		if (w.kind == core::EV_ADSR) {
			// No sustain (an AD, ROSEE's gate function): the decay goes down to nothing.
			float q = b.w / 4.f, a = viewNorm(v, 0), d = viewNorm(v, 1), s = viewNorm(v, 2, 0.f), r = viewNorm(v, 3);
			float x1 = b.x + q * a, x2 = x1 + q * d, x3 = x2 + q, x4 = x3 + q * r;
			pts[0] = Vec(x1, b.y);
			pts[1] = Vec(x2, b.y + b.h * (1.f - s));
			if (!viewCell(v, 3))
				return 2;
			pts[2] = Vec(x4, b.y + b.h);
			return 3;
		}
		if (w.kind == core::EV_FILTER) {
			float c = viewNorm(v, 0), r = viewNorm(v, 1);
			pts[0] = Vec(b.x + b.w * c, b.y + b.h * (0.55f - 0.5f * r));
			return 1;
		}
		float depth = viewNorm(v, 2, 1.f);
		pts[0] = Vec(b.x + b.w * (0.1f + 0.8f * viewNorm(v, 0)), b.y + b.h * (0.5f - 0.5f * depth));
		return 1;
	}
	void viewSet(int v, int k, float dn, int g) {
		const core::EditCell* c = viewCell(v, k);
		if (!c || dn == 0.f)
			return;
		Live l;
		l.cell = *c;
		l.target = T_TABLE;
		const float at = viewNorm(v, k) + dn;
		viewAt[k] = at < 0.f ? 0.f : (at > 1.f ? 1.f : at);
		viewMoved |= 1 << k;
		send(l, c->denorm(viewAt[k]), g);
	}
	void viewDrag(int v, int handle, Vec delta, bool fine, int g) {
		if (v < 0 || v >= placed.views || handle < 0)
			return;
		const core::EditView& w = table->v[placed.view[v].index];
		core::EditBox b = viewInner(v);
		float f = fine ? 0.1f : 1.f;
		float dx = delta.x * f, dy = delta.y * f;
		if (w.kind == core::EV_ADSR) {
			float q = b.w / 4.f;
			if (handle == 0)
				viewSet(v, 0, dx / q, g);
			else if (handle == 1) {
				viewSet(v, 1, dx / q, g);  // one gesture: the two settings under one Undo
				viewSet(v, 2, -dy / b.h, g);
			}
			else
				viewSet(v, 3, dx / q, g);
		}
		else if (w.kind == core::EV_FILTER) {
			viewSet(v, 0, dx / b.w, g);
			viewSet(v, 1, -dy / (0.5f * b.h), g);
		}
		else {
			viewSet(v, 0, dx / (0.8f * b.w), g);
			viewSet(v, 2, -dy / (0.5f * b.h), g);
		}
	}

	// --- each frame ---------------------------------------------------------------------------
	void step() override {
		// (CERNES) the colours of the look the panel is drawn in
		bool restyled = false;
		if (cfg.restyle && look::current() != styleSeen) {
			styleSeen = look::current();
			cfg.restyle(cfg, styleSeen);
			restyled = true;
		}
		rebuild();
		// (relecture) A machine that is not on the screen: its page waits (the table stays
		// built, the LINKS page reads it), only its messages go out.
		if (app::ModuleWidget* mw = getAncestorOfType<app::ModuleWidget>(); mw && !mw->visible) {
#ifdef PUSHRACK_APP
			if (cfg.link && cfg.link->says.load(std::memory_order_relaxed))
				if (const char* s = cfg.link->says.exchange(nullptr, std::memory_order_acq_rel); s && AppLinks::get().say)
					AppLinks::get().say(s);
#endif
			dropDrag();
			dropTip();
			hover = hoverButton = -1;
			return;
		}
		coreFx = inst && inst->sendDuckPage() > 0;  // (fx2) CORE FX at the end of FX
		if (cfg.link) {
			int t = cfg.link->panelTab.load(std::memory_order_relaxed);
			if (t >= 0 && t != tab && (tabOn(t) || (t == core::kEditTabLive && liveOn())))
				tab = t;
			element = cfg.link->panelElement.load(std::memory_order_relaxed);
#ifdef PUSHRACK_APP
			if (cfg.link->says.load(std::memory_order_relaxed))
				if (const char* s = cfg.link->says.exchange(nullptr, std::memory_order_acq_rel); s && AppLinks::get().say)
					AppLinks::get().say(s);
#endif
			if (cfg.link->follow.load(std::memory_order_relaxed) && table->tabs) {
				int page = cfg.link->pushPage.load(std::memory_order_relaxed);
				int pt = core::editorPushTab(*table->tabs, page);
				int seen = page * 64 + cfg.link->pushElement.load(std::memory_order_relaxed);
				if (pt >= 0 && seen != followSeen) {
					followSeen = seen;
					setTab(pt);
					setElement(cfg.link->pushElement.load(std::memory_order_relaxed));
					// The sub-page the Push shows, in view.
					float slotW = core::kEditCols * cfg.metrics.cellW;
					int perRow = std::max(1, static_cast<int>((box.size.x + cfg.metrics.gapX) / (slotW + cfg.metrics.gapX)));
					scroll = table->tabs->subOf(page) / perRow;
				}
			}
		}
		if (element >= elements())
			element = 0;
		if (!liveTab() && !tabOn(tab))
			for (int t = 0; table->tabs && t < core::TAB_COUNT; t++)
				if (tabOn(t)) {
					tab = t;
					break;
				}
		bool tabButtons = false;
		for (int i = 0; i < cfg.buttonCount; i++)
			tabButtons = tabButtons || cfg.buttons[i].tab == tab;
		if (liveTab())
			placeLive();
		else
			core::editorPlace(*table, tab, element, box.size.x - 12.f, bodyH(), scroll, cfg.metrics, placed, tabButtons, coreFx);
		scroll = placed.scroll;
		// What each cell is now; its words only when something changed.
		uint32_t h = 2166136261u ^ static_cast<uint32_t>(tab * 31 + element * 7 + scroll);
		for (int i = 0; i < placed.cells; i++) {
			// The drag keeps its own value (what it asked) until the next frame.
			float keep = live[i].value;
			bool dragging = i == dragCell;
			resolve(i, live[i]);
			if (dragging)
				live[i].value = keep;
			uint32_t bits;
			std::memcpy(&bits, &live[i].value, sizeof(bits));
			h = (h ^ bits ^ static_cast<uint32_t>(live[i].locked)) * 16777619u;
			for (const char* t = live[i].text; *t; t++)
				h = (h ^ static_cast<uint8_t>(*t)) * 16777619u;
		}
		// The place held shows another setting now (the Push changed the tab or the track).
		if ((dragCell >= 0 && (dragCell >= placed.cells || cellKey(live[dragCell]) != dragKey))
		    || (dragView >= 0 && (dragView >= placed.views || viewKey(dragView) != dragKey)))
			dropDrag();
#ifdef PUSHRACK_APP
		if (linkCell >= 0 && (linkCell >= placed.cells || cellKey(live[linkCell]) != dragKey)) {
			APP->window->cursorUnlock();
			linkCell = -1;
		}
#endif
		// Twice a second even if no value moved: the key of Core changes a word (TUNE of FORET).
		if (h != textHash || --wordsIn <= 0) {
			textHash = h;
			wordsIn = 20;
			for (int i = 0; i < placed.cells; i++) {
				char w[sizeof(shownText[0])] = {};
				words(live[i], live[i].value, w, sizeof(w));
				if (std::strcmp(w, shownText[i])) {
					std::memcpy(shownText[i], w, sizeof(w));
					wordsSerial++;
				}
			}
		}
		// The tooltip: the whole name and the value.
		const int tipOf = hover >= 0 ? hover : hoverButton >= 0 ? kTipButton + hoverButton : -1;
		if (tipOf != tipCell) {
			dropTip();
			if (hover < 0 && hoverButton >= 0 && hoverButton < cfg.buttonCount && cfg.buttons[hoverButton].tip) {
				tip = new ui::Tooltip;
				tip->text = folded(cfg.buttons[hoverButton].tip);
				APP->scene->addChild(tip);
				tipCell = tipOf;
			}
			if (hover >= 0 && hover < placed.cells && live[hover].target != T_TEXT) {
				tip = new ui::Tooltip;
				APP->scene->addChild(tip);
				tipCell = hover;
			}
		}
		if (tip && hover >= 0 && hover < placed.cells) {
			char head[64];
			if (placed.cell[hover].index >= 0)
				table->where(placed.cell[hover].index, head, sizeof(head));
			else
				std::snprintf(head, sizeof(head), "%s", live[hover].cell.t.name);
			const char* how = live[hover].cell.kind == core::EK_KNOB ? "drag / wheel (Shift fine), double click = default, right click = menu"
			                : live[hover].cell.kind == core::EK_SWITCH ? "click a position, wheel, right click = menu"
			                                                            : "click = the list, wheel, right click = menu";
			std::string t = std::string(head) + " = " + shownText[hover] + (live[hover].locked ? "  (lock of the step)" : "") + "\n";
			if (live[hover].cell.help)  // (lot 19)
				t += folded(live[hover].cell.help) + "\n";
			t += how;
			if (live[hover].target == T_COREFX)  // (fx2)
				t = std::string("CORE BUSES / ") + head + " = " + shownText[hover] + "  (Push Core's, for all machines)\n" + how;
			if (liveTab()) {
				// LIVE n > FILTRE:A:Reso, or its own control.
				const core::EditLiveSlot& ls = liveSlot[placed.cell[hover].col];
				char w[48];
				if (ls.target >= 0)
					cfg.mods->where(ls.target, w, sizeof(w));
				else
					std::snprintf(w, sizeof(w), "%s (its own)", ls.name);
				t = string::f("LIVE %d > %s = %s\n", placed.cell[hover].col + 1, w, ls.value)
				    + (live[hover].target == T_LIVE ? "drag / wheel (Shift fine): as the encoder of Note; right click = what it turns"
				                                    : "drag / wheel (Shift fine), double click = default; right click = what it turns");
			}
			if (t != tip->text)
				tip->text = t;
		}
		// (r4 perf) the framebuffer painted again only when the drawing changed;
		// a drag (cell or view) repaints at each frame, as before.
		ensureFb();
		fb_->box = math::Rect(Vec(0.f, 0.f), box.size);
		paint_->box = fb_->box;
		if (gate_.due(paintSignature(), APP->window->getLastFrameDuration(), dragCell >= 0 || dragView >= 0 || restyled))
			fb_->setDirty();
		OpaqueWidget::step();
	}

	// --- drawing ------------------------------------------------------------------------------
	/// A knob in cell `b`; `cyAt` / `r`: the LIVE tab's bigger one (cyAt < 0 = a tab's cell).
	void drawKnob(NVGcontext* vg, const core::EditBox& b, const Live& l, NVGcolor hue, float cyAt = -1.f, float r = 8.f) {
		float cx = b.x + b.w / 2.f, cy = cyAt >= 0.f ? cyAt : b.y + 20.f;
		const float a0 = 0.75f * M_PI, a1 = 2.25f * M_PI;
		// (2026-11-19, CERNES) the cut trunk (facades/CernesDraw.hpp): the rings light
		// from the heart in the element's colour, the slit is the angle; a MOD jack's
		// arc outside it, as in the current look.
		if (look::current() == look::CERNES) {
			float tr = cyAt >= 0.f ? r + 2.f : 10.5f;
			float n = l.cell.norm(l.value);
			float zero = l.cell.t.min < 0.f && l.cell.t.max > 0.f ? l.cell.norm(0.f) : 0.f;
			cernes::trunk(vg, cx, cy, tr, n, l.locked ? cfg.lockInk : hue, zero);
			if (l.modulated) {
				float m = l.cell.norm(l.played);
				float p0 = a0 + (a1 - a0) * std::min(n, m), p1 = a0 + (a1 - a0) * std::max(n, m);
				nvgBeginPath(vg);
				nvgArc(vg, cx, cy, tr + 2.5f, p0, std::max(p1, p0 + 0.05f), NVG_CW);
				nvgStrokeColor(vg, cfg.modInk);
				nvgStrokeWidth(vg, 1.5f);
				nvgStroke(vg);
			}
			return;
		}
		nvgBeginPath(vg);
		nvgArc(vg, cx, cy, r, a0, a1, NVG_CW);
		nvgStrokeColor(vg, cfg.off);
		nvgStrokeWidth(vg, std::max(2.5f, 0.2f * r));
		nvgStroke(vg);
		float n = l.cell.norm(l.value);
		float zero = l.cell.t.min < 0.f && l.cell.t.max > 0.f ? l.cell.norm(0.f) : 0.f;
		float from = a0 + (a1 - a0) * std::min(zero, n), to = a0 + (a1 - a0) * std::max(zero, n);
		if (to > from + 1e-3f) {
			nvgBeginPath(vg);
			nvgArc(vg, cx, cy, r, from, to, NVG_CW);
			nvgStrokeColor(vg, l.locked ? cfg.lockInk : hue);
			nvgStroke(vg);
		}
		// What a MOD jack makes it play at: an arc from the knob to there.
		if (l.modulated) {
			float m = l.cell.norm(l.played);
			float p0 = a0 + (a1 - a0) * std::min(n, m), p1 = a0 + (a1 - a0) * std::max(n, m);
			nvgBeginPath(vg);
			nvgArc(vg, cx, cy, r + 3.f, p0, std::max(p1, p0 + 0.05f), NVG_CW);
			nvgStrokeColor(vg, cfg.modInk);
			nvgStrokeWidth(vg, 1.5f);
			nvgStroke(vg);
		}
		float a = a0 + (a1 - a0) * n;
		float pr = std::max(5.f, 0.55f * r);
		editor_detail::box(vg, cx - pr, cy - pr, 2.f * pr, 2.f * pr, cfg.plate, pr);
		nvgBeginPath(vg);
		nvgMoveTo(vg, cx, cy);
		nvgLineTo(vg, cx + std::cos(a) * (r - 1.f), cy + std::sin(a) * (r - 1.f));
		nvgStrokeColor(vg, cfg.ink);
		nvgStrokeWidth(vg, 1.2f);
		nvgStroke(vg);
	}

#ifdef PUSHRACK_APP
	// (app LIENS) A dot a source on the control it moves; a click = its links. With
	// a source armed, a drag on a control sets how much it moves it.
	int linkCell = -1;
	float linkAmount = 0.f;
	bool linkGoing = false;
	Vec linkDot(int i, int k) const { return Vec(placed.cell[i].box.x + placed.cell[i].box.w - 5.f - 8.f * k, placed.cell[i].box.y + 13.f); }
	int armedFor(int i) const {
		const auto& a = AppLinks::get();
		const int s = i >= 0 && i < placed.cells && a.armed && cfg.mod && live[i].target == T_TABLE && live[i].cell.mod >= 0 ? a.armed(cfg.mod) : -1;
		return s >= 0 && core::noteSource(s) && !(cfg.mod->seenTable && cfg.mod->sourceFits(*cfg.mod->seenTable, live[i].cell.mod, s)) ? -1 : s;  // (parnote)
	}
	bool linkPress(int i, Vec p) {
		const auto& a = AppLinks::get();
		for (int k = 0; k < live[i].srcs; k++)
			if (a.open && p.minus(Vec(0, bodyY())).minus(linkDot(i, k)).norm() < 5.f)
				return a.open(cfg.mod, live[i].cell.mod), true;
		const int s = armedFor(i);
		if (s < 0)
			return false;
		linkCell = i, linkAmount = 0.f, linkGoing = false;
		for (const core::ModRoute& ro : cfg.mod->a.route)
			if (ro.target == live[i].cell.mod && ro.source == s)
				linkAmount = ro.amount;
		return true;
	}
	void linkDrag(float dy, bool fine) {
		const int s = armedFor(linkCell);
		if (s < 0)
			return;
		linkAmount = std::max(-1.f, std::min(1.f, linkAmount - dy / (fine ? 1000.f : 150.f)));
		AppLinks::get().turn(cfg.mod, live[linkCell].cell.mod, s, linkAmount, linkGoing);
		linkGoing = true;
	}
	void drawLinks(NVGcontext* vg, int i) {
		const auto& a = AppLinks::get();
		for (int k = 0; a.ink && k < live[i].srcs; k++) {
			const Vec c = linkDot(i, k);
			nvgBeginPath(vg);
			nvgCircle(vg, c.x, c.y, 3.f);
			nvgFillColor(vg, a.ink(cfg.mod, live[i].src[k]));
			nvgFill(vg);
			nvgStrokeColor(vg, cfg.bg);
			nvgStrokeWidth(vg, 1.f);
			nvgStroke(vg);
		}
	}
#endif
	void drawCell(NVGcontext* vg, int i, NVGcolor hue) {
		const core::EditBox& b = placed.cell[i].box;
		const Live& l = live[i];
		char name[16];
		std::snprintf(name, sizeof(name), "%.12s%s", l.cell.t.name, l.locked ? "*" : "");
		editor_detail::fit(vg, Vec(b.x + b.w / 2.f, b.y + 4.5f), name, b.w - 1.f, core::kEditFont, core::kEditFontMin, l.locked ? cfg.lockInk : cfg.ink);
		if (i == hover)
			editor_detail::frame(vg, b.x, b.y, b.w, b.h, editor_detail::alpha(hue, 0.5f));
		switch (l.cell.kind) {
			case core::EK_SWITCH: {
				int n = std::max(1, l.cell.positions());
				float y0 = b.y + 10.f, segH = (b.h - 12.f) / n;
				for (int k = 0; k < n; k++) {
					bool on = std::lround(l.value) == std::lround(l.cell.t.min + k);
					editor_detail::box(vg, b.x + 3.f, y0 + k * segH + 0.5f, b.w - 6.f, segH - 1.f, on ? (l.locked ? cfg.lockInk : hue) : cfg.off, 2.f);
					char w[24];
					words(l, l.cell.t.min + k, w, sizeof(w));
					w[10] = 0;
					editor_detail::fit(vg, Vec(b.x + b.w / 2.f, y0 + k * segH + segH / 2.f), w, b.w - 7.f, std::min(core::kEditFontSmall, segH - 2.f),
					                   core::kEditFontMin, on ? cfg.bg : cfg.dim);
				}
				break;
			}
			case core::EK_LIST: {
				editor_detail::box(vg, b.x + 2.f, b.y + 12.f, b.w - 4.f, 15.f, cfg.off, 2.f);
				char w[16];
				std::snprintf(w, sizeof(w), "%.10s", shownText[i]);
				editor_detail::fit(vg, Vec(b.x + b.w / 2.f, b.y + 19.5f), w, b.w - 6.f, core::kEditFont, core::kEditFontMin, l.locked ? cfg.lockInk : hue);
				text(vg, Vec(b.x + b.w / 2.f, b.y + 34.f), "v", core::kEditFontNote, cfg.dim);
				break;
			}
			case core::EK_TEXT: {
				char w[16];
				std::snprintf(w, sizeof(w), "%.12s", shownText[i]);
				editor_detail::fit(vg, Vec(b.x + b.w / 2.f, b.y + 22.f), w, b.w - 2.f, core::kEditFont, core::kEditFontMin, cfg.ink);
				break;
			}
			default: {
				drawKnob(vg, b, l, hue);
				char w[24];
				if (l.modulated) {
					char p[20];
					words(l, l.played, p, sizeof(p));
					std::snprintf(w, sizeof(w), "~%.8s", p);
				}
				else
					std::snprintf(w, sizeof(w), "%.12s", shownText[i]);
				editor_detail::fit(vg, Vec(b.x + b.w / 2.f, b.y + 38.f), w, b.w - 1.f, core::kEditFont, core::kEditFontMin,
				                   l.modulated ? cfg.modInk : (l.locked ? cfg.lockInk : cfg.ink));
				break;
			}
		}
	}

	/// LIVE n, big: its number, its name (in the LIVE colour when it was given
	/// another control), a knob (an endless ring when it is turned as Note
	/// turns it), its value; the words are Note's (Instrument::liveShown).
	void drawLiveCell(NVGcontext* vg, int i) {
		const core::EditBox& b = placed.cell[i].box;
		const Live& l = live[i];
		const core::EditLiveSlot& ls = liveSlot[placed.cell[i].col];
		bool big = b.h >= 70.f;
		float fs = big ? 9.f : core::kEditFont;
		editor_detail::box(vg, b.x, b.y, b.w, b.h, editor_detail::alpha(cfg.bg, 0.6f), 4.f);
		editor_detail::frame(vg, b.x, b.y, b.w, b.h, editor_detail::alpha(cfg.liveInk, i == hover ? 0.8f : 0.25f), 4.f);
		char n[4];
		std::snprintf(n, sizeof(n), "%d", placed.cell[i].col + 1);
		text(vg, Vec(b.x + 4.f, b.y + 5.f), n, core::kEditFontNote, cfg.dim, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		float top = b.y + (big ? 13.f : 9.f), bottom = b.y + b.h - (big ? 10.f : 7.f);
		editor_detail::fit(vg, Vec(b.x + b.w / 2.f, top), ls.name, b.w - 14.f, fs, core::kEditFontMin, ls.absent ? cfg.dim : (ls.target >= 0 ? cfg.liveInk : cfg.ink));
		float cy = (top + bottom) / 2.f;
		float r = std::max(7.f, std::min(0.3f * b.w, (bottom - top) / 2.f - 7.f));
		if (l.target == T_TABLE)
			drawKnob(vg, b, l, cfg.liveInk, cy, r);
		else {
			// Endless: the ring, a dot on top (no position to show: Note's encoder).
			float cx = b.x + b.w / 2.f;
			nvgBeginPath(vg);
			nvgCircle(vg, cx, cy, r);
			nvgStrokeColor(vg, cfg.off);
			nvgStrokeWidth(vg, std::max(2.5f, 0.2f * r));
			nvgStroke(vg);
			if (!ls.absent)
				editor_detail::box(vg, cx - 2.f, cy - r - 2.f, 4.f, 4.f, cfg.liveInk, 2.f);
		}
		char w[24];
		if (l.target == T_TABLE && l.modulated) {
			char p[20];
			words(l, l.played, p, sizeof(p));
			std::snprintf(w, sizeof(w), "~%.8s", p);
		}
		else
			std::snprintf(w, sizeof(w), "%s", ls.value);
		editor_detail::fit(vg, Vec(b.x + b.w / 2.f, bottom), w, b.w - 4.f, fs, core::kEditFontMin,
		                   l.modulated ? cfg.modInk : (l.locked ? cfg.lockInk : (ls.absent ? cfg.dim : cfg.ink)));
	}

	void drawView(NVGcontext* vg, int v, NVGcolor hue) {
		const core::EditView& w = table->v[placed.view[v].index];
		const core::EditBox& o = placed.view[v].box;
		editor_detail::box(vg, o.x, o.y + cfg.metrics.titleH, o.w, o.h - cfg.metrics.titleH, cfg.bg, 3.f);
		editor_detail::fit(vg, Vec(o.x + 2.f, o.y + 4.5f), w.title, o.w * 0.6f, core::kEditFontSmall, core::kEditFontMin, cfg.dim, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		core::EditBox b = viewInner(v);
		nvgSave(vg);
		nvgScissor(vg, o.x, o.y + cfg.metrics.titleH, o.w, o.h - cfg.metrics.titleH);
		nvgBeginPath(vg);
		if (w.kind == core::EV_ADSR) {
			Vec p[4];
			int n = viewPoints(v, p);
			nvgMoveTo(vg, b.x, b.y + b.h);
			nvgLineTo(vg, p[0].x, p[0].y);
			nvgLineTo(vg, p[1].x, p[1].y);
			float xs = p[1].x + b.w / 4.f;
			nvgLineTo(vg, xs, p[1].y);
			if (n > 2)
				nvgLineTo(vg, p[2].x, p[2].y);
			else
				nvgLineTo(vg, xs, b.y + b.h);
			nvgStrokeColor(vg, hue);
			nvgStrokeWidth(vg, 1.5f);
			nvgStroke(vg);
			for (int k = 0; k < n; k++)
				if (handleOn(v, k))
					editor_detail::box(vg, p[k].x - 2.5f, p[k].y - 2.5f, 5.f, 5.f, cfg.ink, 2.5f);
		}
		else if (w.kind == core::EV_FILTER) {
			float c = viewNorm(v, 0), r = viewNorm(v, 1);
			float q = 0.6f + 9.f * r * r;
			for (int k = 0; k <= 48; k++) {
				float x = k / 48.f;
				float ratio = std::pow(2.f, (x - c) * 9.f);
				float den = (1.f - ratio * ratio) * (1.f - ratio * ratio) + (ratio / q) * (ratio / q);
				float db = -10.f * std::log10(std::max(den, 1e-9f));
				db = db < -30.f ? -30.f : (db > 20.f ? 20.f : db);
				float y = b.y + b.h * (0.55f - db / 60.f);
				if (k == 0)
					nvgMoveTo(vg, b.x + b.w * x, y);
				else
					nvgLineTo(vg, b.x + b.w * x, y);
			}
			nvgStrokeColor(vg, hue);
			nvgStrokeWidth(vg, 1.5f);
			nvgStroke(vg);
			// The envelope's amount: where the filter goes from there.
			if (const core::EditCell* env = viewCell(v, 2)) {
				float e = value(env->t.ref);
				float span = env->t.max > env->t.min ? (e - (env->t.min < 0.f ? 0.f : env->t.min)) / (env->t.max - env->t.min) : 0.f;
				float x0 = b.x + b.w * c, x1 = x0 + b.w * 0.5f * span;
				nvgBeginPath(vg);
				nvgMoveTo(vg, x0, b.y + b.h - 3.f);
				nvgLineTo(vg, x1, b.y + b.h - 3.f);
				nvgStrokeColor(vg, editor_detail::alpha(cfg.ink, 0.6f));
				nvgStrokeWidth(vg, 2.f);
				nvgStroke(vg);
			}
			if (const core::EditCell* type = viewCell(v, 3)) {
				char t[24];
				format(*type, value(type->t.ref), t, sizeof(t));
				editor_detail::fit(vg, Vec(o.x + o.w - 3.f, o.y + 4.5f), t, o.w * 0.4f - 4.f, core::kEditFontSmall, core::kEditFontMin, cfg.ink,
			                   NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			}
			Vec p[4];
			viewPoints(v, p);
			editor_detail::box(vg, p[0].x - 2.5f, p[0].y - 2.5f, 5.f, 5.f, cfg.ink, 2.5f);
		}
		else {
			char wave[24] = "SINE";
			if (const core::EditCell* wc = viewCell(v, 1))
				format(*wc, value(wc->t.ref), wave, sizeof(wave));
			std::string up = wave;
			for (char& ch : up)
				ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
			float depth = viewNorm(v, 2, 1.f), cycles = 1.f + 3.f * viewNorm(v, 0);
			for (int k = 0; k <= 64; k++) {
				float x = k / 64.f, ph = std::fmod(x * cycles, 1.f), y;
				if (up.find("TRI") != std::string::npos)
					y = ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph;
				else if (up.find("SAW") != std::string::npos || up.find("RAMP") != std::string::npos)
					y = 2.f * ph - 1.f;
				else if (up.find("SQ") != std::string::npos || up.find("PUL") != std::string::npos)
					y = ph < 0.5f ? 1.f : -1.f;
				else if (up.find("S&H") != std::string::npos || up.find("RND") != std::string::npos || up.find("S/H") != std::string::npos)
					y = std::sin(37.f * std::floor(x * cycles * 2.f) + 1.3f);
				else
					y = std::sin(2.f * M_PI * ph);
				float py = b.y + b.h * (0.5f - 0.45f * depth * y);
				if (k == 0)
					nvgMoveTo(vg, b.x + b.w * x, py);
				else
					nvgLineTo(vg, b.x + b.w * x, py);
			}
			nvgStrokeColor(vg, hue);
			nvgStrokeWidth(vg, 1.5f);
			nvgStroke(vg);
			editor_detail::fit(vg, Vec(o.x + o.w - 3.f, o.y + 4.5f), wave, o.w * 0.4f - 4.f, core::kEditFontSmall, core::kEditFontMin, cfg.ink,
		                   NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			Vec p[4];
			viewPoints(v, p);
			editor_detail::box(vg, p[0].x - 2.5f, p[0].y - 2.5f, 5.f, 5.f, cfg.ink, 2.5f);
		}
		nvgRestore(vg);
	}

	void drawButton(NVGcontext* vg, const EditorButton& b, float x, float y, float w, float h, NVGcolor hue) {
		int state = cfg.link ? cfg.link->actionState(b.id) : 0;
		bool lit = b.kind == EB_TOGGLE && state != 0;
		// A toggle of the element shown (ROSEE's MUTE, SOLO): a bit an element.
		if (b.kind == EB_TOGGLE && b.argIsElement)
			lit = element >= 0 && element < 31 && ((state >> element) & 1);
		editor_detail::box(vg, x, y, w, h, lit ? hue : cfg.off, 2.f);
		char label[24];
		buttonWord(b, label, sizeof(label));
		editor_detail::fit(vg, Vec(x + w / 2.f, y + h / 2.f + 0.5f), label, w - 3.f, core::kEditFontSmall, core::kEditFontMin, lit ? cfg.bg : cfg.ink);
	}

	void paint(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		NVGcolor hue = cfg.element[element >= 0 && element < core::kEditElementsMax ? element : 0];
		// Row 1: the element, the tabs, follow.
		for (int e = 0; e < elements() && elemW() > 0.f; e++) {
			bool on = e == element;
			editor_detail::box(vg, e * elemW(), 0.f, elemW() - 2.f, kTabsH, on ? cfg.element[e] : cfg.off, 2.f);
			editor_detail::fit(vg, Vec(e * elemW() + elemW() / 2.f - 1.f, kTabsH / 2.f + 0.5f), table->elementName[e], elemW() - 3.f, core::kEditFont,
			                   core::kEditFontMin, on ? cfg.bg : cfg.dim);
		}
		float tx = tabsX();
		float tw = (box.size.x - kFollowW - tx) / core::TAB_COUNT;
		if (liveOn()) {
			bool on = liveTab();
			float lx = tx - liveW();
			editor_detail::box(vg, lx, 0.f, liveW() - 2.f, kTabsH, on ? cfg.liveInk : editor_detail::alpha(cfg.liveInk, 0.22f), 2.f);
			editor_detail::fit(vg, Vec(lx + liveW() / 2.f - 1.f, kTabsH / 2.f + 0.5f), "LIVE", liveW() - 3.f, core::kEditFont, core::kEditFontMin,
			                   on ? cfg.bg : cfg.liveInk);
		}
		for (int t = 0; t < core::TAB_COUNT; t++) {
			bool active = tabOn(t), on = t == tab;
			// (2026-11-19, fix5 panneaux) a tab the machine has not: an outline, its
			// name faint (it was a box of the background's black, a hole in the row).
			if (active || on)
				editor_detail::box(vg, tx + t * tw, 0.f, tw - 2.f, kTabsH, on ? hue : editor_detail::alpha(cfg.tabDim, 0.55f), 2.f);
			else {
				nvgBeginPath(vg);
				nvgRoundedRect(vg, tx + t * tw + 0.5f, 0.5f, tw - 3.f, kTabsH - 1.f, 2.f);
				nvgStrokeColor(vg, editor_detail::alpha(cfg.dim, 0.3f));
				nvgStrokeWidth(vg, 0.8f);
				nvgStroke(vg);
			}
			char name[24];
			if (table->tabs)  // (2026-11-05) the machine's own names (ECORCE)
				table->tabs->tabName(t, name, sizeof(name));
			else if (t == core::TAB_PLUS)
				std::snprintf(name, sizeof(name), "+");
			else
				std::snprintf(name, sizeof(name), "%s", core::kTabNames[t]);
#ifdef PUSHRACK_APP
			if (on && placed.scrolls())
				std::snprintf(name + std::strlen(name), sizeof(name) - std::strlen(name), " %d/%d", placed.scroll + 1, placed.rows - placed.rowsShown + 1);
#endif
			editor_detail::fit(vg, Vec(tx + t * tw + tw / 2.f - 1.f, kTabsH / 2.f + 0.5f), name, tw - 4.f, core::kEditFont, core::kEditFontMin,
			                   on ? cfg.bg : (active ? cfg.ink : editor_detail::alpha(cfg.dim, 0.45f)));
		}
		bool follow = cfg.link && cfg.link->follow.load(std::memory_order_relaxed);
		editor_detail::box(vg, box.size.x - kFollowW + 2.f, 0.f, kFollowW - 2.f, kTabsH, follow ? kFocus : cfg.off, 2.f);
		editor_detail::fit(vg, Vec(box.size.x - kFollowW / 2.f + 1.f, kTabsH / 2.f + 0.5f), "PUSH", kFollowW - 4.f, core::kEditFontSmall, core::kEditFontMin,
		                   follow ? cfg.bg : cfg.dim);
		// Row 2: the buttons of the machine, or the locks of a step.
		if (hasBar()) {
			float by = kTabsH + kGap;
			int st = lockStep();
			if (st >= 0) {
				editor_detail::box(vg, 0.f, by, box.size.x, kBarH, editor_detail::alpha(cfg.lockInk, 0.85f), 2.f);
				char t[96];
				char who[32];
				lockWho(st, who, sizeof(who));
				std::snprintf(t, sizeof(t), "%s ONLY  -  turn a knob  -  right click on it = as the other steps  -  click here = done", who);
				editor_detail::fit(vg, Vec(box.size.x / 2.f, by + kBarH / 2.f + 0.5f), t, box.size.x - 4.f, core::kEditFontSmall, core::kEditFontMin, cfg.bg);
			}
			else {
				layBar(vg);
				int k = 0;
				for (int i = 0; i < cfg.buttonCount && k < barN; i++)
					if (cfg.buttons[i].tab < 0) {
						drawButton(vg, cfg.buttons[i], barEdge[k], by, barEdge[k + 1] - barEdge[k] - 2.f, kBarH, hue);
						k++;
					}
			}
		}
		// The tab: its sub-pages, its views, its buttons.
		nvgSave(vg);
		nvgTranslate(vg, 0.f, bodyY());
		if (liveTab())
			for (int i = 0; i < placed.cells; i++)
				drawLiveCell(vg, i);
		for (int s = 0; s < placed.sections; s++) {
			const core::EditPlaced::Section& sec = placed.sec[s];
			char t[20];
			if (sec.kind == core::EP_COREFX)
				std::snprintf(t, sizeof(t), "%s", core::kEditCoreFxTitle);
			else
				table->title(sec.page, t, sizeof(t));
			bool pushHere = cfg.link && cfg.link->pushPage.load(std::memory_order_relaxed) == sec.page;
			editor_detail::box(vg, sec.body.x, sec.body.y, sec.body.w, sec.body.h, editor_detail::alpha(cfg.bg, 0.6f), 3.f);
			editor_detail::fit(vg, Vec(sec.title.x + 2.f, sec.title.y + 4.5f), t, sec.title.w * 0.62f, core::kEditFontSmall, core::kEditFontMin,
			                   pushHere ? hue : cfg.dim, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			if (pushHere)
				editor_detail::fit(vg, Vec(sec.title.x + sec.title.w - 2.f, sec.title.y + 4.5f), "at the Push", sec.title.w * 0.36f, core::kEditFontNote, core::kEditFontMin,
				                   cfg.dim, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			if (sec.kind == core::EP_COREFX) {  // (fx2) whose they are, or no Core
				const core::BusesLink& link = core::busesLink();
				char st[48];
				if (link.present(frameNow()))
					std::snprintf(st, sizeof(st), "%s  set: Volume>Device>BUSES", core::kSharedFxShared);
				else
					std::snprintf(st, sizeof(st), "%s", core::kSharedFxNoCore);
				editor_detail::fit(vg, Vec(sec.title.x + sec.title.w - 2.f, sec.title.y + 4.5f), st, sec.title.w * 0.5f, core::kEditFontNote, core::kEditFontMin,
				                   link.present(frameNow()) ? cfg.dim : cfg.lockInk,
				     NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			}
		}
		for (int i = 0; i < placed.cells && !liveTab(); i++)
			drawCell(vg, i, hue);
#ifdef PUSHRACK_APP
		for (int i = 0; i < placed.cells; i++)
			drawLinks(vg, i);
#endif
		for (int v = 0; v < placed.views; v++)
			drawView(vg, v, hue);
		if (placed.actions.w > 0.f) {
			text(vg, Vec(placed.actions.x + 2.f, placed.actions.y + 4.5f), "BUTTONS", core::kEditFontSmall, cfg.dim, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			int n = 0;
			for (int i = 0; i < cfg.buttonCount; i++)
				if (cfg.buttons[i].tab == tab) {
					core::EditBox b = tabButtonBox(n++);
					drawButton(vg, cfg.buttons[i], b.x, b.y, b.w, b.h, hue);
				}
		}
		if (placed.scrolls()) {
			float x = box.size.x - 9.f;
			text(vg, Vec(x + 4.f, 6.f), "^", 8.f, placed.scroll > 0 ? cfg.ink : cfg.off);
			text(vg, Vec(x + 4.f, bodyH() - 6.f), "v", 8.f, placed.scroll < placed.rows - placed.rowsShown ? cfg.ink : cfg.off);
#ifdef PUSHRACK_APP
			for (int up = 0; up < 2; up++) {  // the two halves of the column are its buttons
				const bool lit = hoverHit.what == 7 && (hoverHit.index < 0) == (up == 1), can = up ? placed.scroll > 0 : placed.scroll < placed.rows - placed.rowsShown;
				const float y0 = up ? 0.f : bodyH() / 2.f + 6.f, hh = bodyH() / 2.f - 6.f, cy = up ? 10.f : bodyH() - 10.f, d = up ? 1.f : -1.f;
				editor_detail::box(vg, x - 1.f, y0, 10.f, hh, editor_detail::alpha(can ? hue : cfg.off, lit && can ? 0.9f : 0.35f), 2.f);
				nvgBeginPath(vg);
				nvgMoveTo(vg, x + 1.f, cy + 2.5f * d);
				nvgLineTo(vg, x + 4.f, cy - 2.5f * d);
				nvgLineTo(vg, x + 7.f, cy + 2.5f * d);
				nvgStrokeWidth(vg, 1.6f);
				nvgStrokeColor(vg, can ? cfg.ink : cfg.dim);
				nvgStroke(vg);
			}
#endif
			char r[8];
			std::snprintf(r, sizeof(r), "%d/%d", placed.scroll + 1, placed.rows - placed.rowsShown + 1);
			editor_detail::fit(vg, Vec(x + 4.f, bodyH() / 2.f), r, 12.f, core::kEditFontNote, core::kEditFontMin, cfg.dim);
		}
		nvgRestore(vg);
	}
};

inline EditorWidget* addEditor(ModuleWidget* w, const EditorConfig& cfg, Vec pos, Vec size) {
	EditorWidget* e = new EditorWidget;
	e->cfg = cfg;
	e->inst = dynamic_cast<Instrument*>(w->module);  // (fx2) CORE FX: its sendDuckPage()
	e->coreFxPage.show();
	e->box.pos = pos;
	e->box.size = size;
	e->rebuild();
	if (cfg.link) {
		e->tab = cfg.link->panelTab.load();
		e->element = cfg.link->panelElement.load();
	}
	w->addChild(e);
	return e;
}

/// The eight scenes on a panel, the grammar of the Push: a click = there on
/// the next bar, Shift + click = now, held half a second = what plays stored
/// there (an empty scene or the one edited: core/SceneHold.hpp); right click =
/// the menu (go, now, store as the hold, replace, clear, the scene that plays copied there). Only asks (EditorLink::scene); the machine draws them.
/// (patterns32) The eight cells are the page of rack scenes shown (Push Core,
/// Shift + Up / Down on the Session page): cell 3 on page B asks scene B3.
#ifdef PUSHRACK_APP
struct EditorScenes : widget::OpaqueWidget, appcore::Spots {
	bool spot(const char* word, math::Rect& out) override {
		for (int i = 0; i < count; i++)
			if (same(session::sceneTag(session::buttonPattern(i)), word)) {
				const math::Rect r(Vec(x0 + i * pitch, 0.f), Vec(pitch - 1.f, box.size.y));
				out = math::Rect(getAbsoluteOffset(r.pos), r.size.mult(getAbsoluteZoom()));
				return true;
			}
		return false;
	}
	appcore::Tip hoverTip;
	void onHover(const HoverEvent& e) override {
		const int i = at(e.pos);
		hoverTip.say(i < 0 ? "" : string::f("Scene %s\nclick = there at the next bar, Shift + click = now\nhold = keep what plays there, right click = the rest", session::sceneTag(session::buttonPattern(i))));
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hoverTip.say("");
		OpaqueWidget::onLeave(e);
	}
#else
struct EditorScenes : widget::OpaqueWidget {
#endif
	core::EditorLink* link = nullptr;
	float x0 = 0.f, pitch = 19.f;  // the first cell, the step between two (local)
	int count = 8;
	int down = -1;
	double since = 0.0;
	bool shift = false;
	int at(Vec p) const {
		int i = static_cast<int>((p.x - x0) / pitch);
		return p.x < x0 || i >= count ? -1 : i;
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !link)
			return;
		int i = at(e.pos);
		if (i < 0)
			return;
		i = session::buttonPattern(i);  // (patterns32) the scene of the page shown
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			core::EditorLink* l = link;
			ui::Menu* menu = createMenu();
			menu->addChild(createMenuLabel(string::f("Scene %s", session::sceneTag(i))));
			menu->addChild(createMenuItem("Go (next bar)", "click", [=]() { l->scene(core::SC_GO, i); }));
			menu->addChild(createMenuItem("Go now", "Shift + click", [=]() { l->scene(core::SC_NOW, i); }));
			menu->addChild(createMenuItem("Store what plays here", "hold, if empty", [=]() { l->scene(core::SC_HOLD, i); }));
			// (2026-12-01) The only command that writes over a filled scene says so.
			menu->addChild(createMenuItem("Replace it with what plays", "Undo brings it back", [=]() { l->scene(core::SC_STORE, i); }));
			menu->addChild(createMenuItem("Copy the scene that plays here", "Duplicate", [=]() { l->scene(core::SC_COPY, i); }));
			menu->addChild(createMenuItem("Clear", "Delete", [=]() { l->scene(core::SC_CLEAR, i); }));
			// (2026-11-04) The chain (core/SceneChain.hpp): on the Push, hold
			// this scene + tap the other one.
			if (l->chains.load(std::memory_order_relaxed)) {
				int n = session::kMachinePatterns;  // (patterns32) any of the 32, A1 ... D8
				menu->addChild(createSubmenuItem("Chain to...", "hold + tap", [=](ui::Menu* sub) {
					int now = l->chainShown(i);
					sub->addChild(createCheckMenuItem("No chain", "", [=]() { return now < 0; }, [=]() { l->chainScene(i, -1); }));
					for (int t = 0; t < n; t++)
						if (t != i)
							sub->addChild(createCheckMenuItem(string::f("Scene %s", session::sceneTag(t)), "", [=]() { return now == t; }, [=]() {
							l->chainScene(i, t);  // (2026-11-04) a set: the machine does nothing if it chains there already
						}));
				}));
			}
			e.consume(this);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			down = i;
			since = system::getTime();
			shift = (e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
			e.consume(this);
		}
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || down < 0 || !link)
			return;
		if (system::getTime() - since >= core::kSceneStoreSeconds)
			link->scene(core::SC_HOLD, down);
		else
			link->scene(shift ? core::SC_NOW : core::SC_GO, down);
		down = -1;
	}
};

inline EditorScenes* addEditorScenes(ModuleWidget* w, core::EditorLink* link, Vec pos, Vec size, float x0, float pitch) {
	EditorScenes* s = new EditorScenes;
	s->link = link;
	s->box.pos = pos;
	s->box.size = size;
	s->x0 = x0;
	s->pitch = pitch;
	w->addChild(s);
	return s;
}

/// For "How to play": the same words on every machine.
constexpr const char* kEditorHelp =
    "THE EDITOR OF THE PANEL: everything the Push sets, with the mouse. The row of tabs is Device's (SOURCE ... +), the same names; "
    "A / B (or the tracks) on the left = what is edited; PUSH on the right = the panel follows the tab the Push shows (also in this menu). "
    "A tab shows all its sub-pages at once, titled as at the Push, cell n = encoder n. A knob: drag (Shift = fine), wheel, double click = default; "
    "a switch: click a position; a list: click = its menu. Right click = a value typed, the default, Modulate by MOD 1-4, give it at CV OUT. "
    "A control a MOD jack moves shows the arc of what it plays at (~). The drawings are set too: drag the points of an envelope, the corner of "
    "the filter (cutoff, resonance), the crest of the LFO (rate, depth). The row of buttons = the Push's buttons (Undo, Redo, New...). "
    "Each change is an entry of the machine's Undo (a drag = one), shown on the Push. "
    "LIVE (before SOURCE) = the eight encoders of Note, big, to play: turn them as the others; right click = what each one turns; "
    "the menu of any cell: Put on LIVE 1-8.";

}  // namespace facade
