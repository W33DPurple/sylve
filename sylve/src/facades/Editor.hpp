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
// click = the menu: a value typed, the default, what moves it ("Modulate by LFO",
// pressure...; LINKS in the app), then "With a cable" (the jacks MOD 1-4, CV OUT).
// Hover = the whole name and the value. A setting a cabled MOD jack moves shows the arc of what it plays at.
// While the locks of a step are edited (EditorLink::lockStep: the step grid's
// menu opens it), a turn writes the step's lock, right click = unlock.
//
// The widget only asks (core::EditorLink, a queue) and reads what the surface
// published (atomics): it never touches the audio thread's state.
#include "AppLinks.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSheet.hpp"
#include "../core/AppMore.hpp"
#include "../core/AppSpot.hpp"
#include "../core/Wheel.hpp"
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
#include <deque>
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
	/// (28/12) What a step (`lockStep`) keeps of the insert of flat page `page`: bits, 1 = SLOT A's MIX and main
	/// settings, 2 = SLOT B's, 4 = its switches too, 8 = all its settings, not the main ones only. Null: nothing. What it does not keep stands still while a
	/// step alone is edited: it moved on every step.
	std::function<int(int page, int lockStep)> insLocks;
	/// Where the MOD jacks play, when the machine's refs are not its ModTable's
	/// (CANOPEE): true and what `ref` plays at. Null: ModIn::shownModulated.
	std::function<bool(int ref, float& v)> modulated;
	/// Builds the table (UI thread): at once, and again when key() changes.
	std::function<void(core::EditorTable&)> build;
	std::function<uint32_t()> key;
	/// A value in words, as the Push writes it (UI thread; read what you need
	/// with link->shown()). Null: core::editPlainText.
	std::function<void(const core::EditCell&, float, char*, size_t)> format;
	/// (lot 25) A setting that does nothing now (the time of an echo at 0): true and why, in a few
	/// words. Its cell is drawn dim and its tooltip says it; it turns as ever. Null: never.
	std::function<bool(const core::EditCell&, char* why, size_t)> idle;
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
#ifdef PUSHRACK_APP
	/// The settings the panel has no knob for (core/AppMore.hpp). Null: none.
	std::function<void(appcore::MoreList&)> more;
	std::function<uint32_t()> moreKey;  // the list changes when it does
#endif
	NVGcolor element[core::kEditElementsMax];  // the colour of each element (the tab lit)
	/// What the numbers of the selector are ("Track", "Layer"): said by the tooltip, its first letter
	/// before the number ("T4"). Alone under the scenes, 1-8 was taken for them. Null: the name as it is.
	const char* elementWord = nullptr;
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
	std::function<void(const std::string&)> done;
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			if (!text.empty() && done)
				done(text);
			if (ui::MenuOverlay* o = getAncestorOfType<ui::MenuOverlay>())
				o->requestDelete();
			e.consume(this);
		}
		if (!e.getTarget())
			ui::TextField::onSelectKey(e);
	}
};

/// "40 ms", "1.5k", "-6 dB": the number in base units (s, Hz) and its unit; false = not a number.
struct Written {
	double v = 0.0;
	std::string unit;
	bool read(const char* s) {
		while (*s == ' ')
			s++;
		char* end = nullptr;
		std::string plain(s);
		for (char& c : plain)
			if (c == ',')
				c = '.';
		v = std::strtod(plain.c_str(), &end);
		if (end == plain.c_str() || !std::isfinite(v))
			return false;
		unit.clear();
		for (const char* c = end; *c && unit.size() < 8; c++)
			if (*c != ' ')
				unit += static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
		return true;
	}
	/// The unit of `other` when none was written, then ms and k brought to s and to units.
	void base(const std::string& other) {
		if (unit.empty())
			unit = other;
		if (unit == "ms")
			v *= 0.001, unit = "s";
		else if (unit == "k" || unit == "khz")
			v *= 1000.0, unit = "hz";
	}
};

}  // namespace editor_detail

#ifdef PUSHRACK_APP
// ATELIER and LISIERE keep their stereo output on the panel, outside the sound editor.
inline void outputLevel(appcore::MoreList& list, engine::ParamQuantity* level) {
	if (!level) return;
	list.add("LEVEL_PARAM", "Master", level->getMinValue(), level->getMaxValue(), level->getDefaultValue(), false,
	         [level] { return level->getValue(); }, [level](float v) { level->setValue(v); })
		.words = [](float v) { return string::f("%.0f %%", v * 100.f); };
}

struct EditorWidget : widget::OpaqueWidget, appcore::Spots, appcore::Sheet, appcore::Steps, appcore::Mores {
	void appMore(std::vector<appcore::More>& out) override {
		appcore::MoreList l{out, cfg.link};
		if (cfg.more)
			cfg.more(l);
	}
	uint32_t appMoreKey() override { return cfg.moreKey ? cfg.moreKey() : 0; }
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
			case 1: return string::f("%s%s%s: what the controls below change", elementWord(index), elementWord(index)[0] ? " " : "", index >= 0 && index < core::kEditElementsMax ? table->elementName[index] : "");
			case 2: {
				if (!table->tabs || !tabOn(index))
					return "";
				table->tabs->tabName(index, n, sizeof(n));
				const bool here = index == tab;
				if (here && placed.scrolls())
					return string::f("%s, page %d of %d\nclick again = the next page, wheel on the arrows = the pages", n, placed.scroll + 1, placed.rows - placed.rowsShown + 1);
				return std::string(n) + (here ? ": the page shown" : "\nclick = this page, wheel = from page to page");
			}
			case 3: return string::f("The panel follows the page the Push shows: %s\nclick = change", cfg.link && cfg.link->follow.load() ? "yes" : "no");
			case 4: return index >= 0 && index < cfg.buttonCount && !cfg.buttons[index].tip ? std::string(cfg.buttons[index].label) : "";
			case 6: return "Drag the points";
			case 7: return index < 0 ? "Page before" : "Next page";
			case 8: return index ? "Click = every setting as on the other steps again" : "Click = done with this step";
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
	int hunt = 0;       // (souris) a page asked with the mouse: on this way (+1, -1) to one that has something
	bool huntTab = false;
	int followSeen = -1;
	int styleSeen = -1;  // (CERNES) the look the colours were set for

	// What a cell is now: a cell of the table, or one of a page Core draws
	// (the insert, the jacks), with its value.
	enum Target : uint8_t { T_TABLE, T_INSERT, T_MODAMT, T_MODSLOT, T_TEXT, T_INSFX, T_LIVE, T_COREFX };
	struct Live {
		float mark = 0.f;
		core::EditCell cell;
		uint8_t target = T_TABLE;
		int slot = 0;           // the insert's slot, the jack
		int insRef = -1;        // (28/12) core::editInsLock of this slot on the step edited, -1 = it keeps none
		float value = 0.f;
		bool locked = false;    // the value is the lock of the step edited
		bool modulated = false;
		bool byStep = false;    // (28/12) ... by the step that plays: a lock of it (EditorLink::playedOf)
		float played = 0.f;
		char text[24] = {};
		char idle[80] = {};     // (lot 25) why it does nothing now, or empty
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
	/// (souris) The bar in the same order on every machine: UNDO REDO, GEN MUTATE ANCHOR DICE, x2 QUANT, what the
	/// machine has of its own, its lists, the bank. The Push does not read it.
	std::vector<EditorButton> ordered;
	void sameOrder() {
#ifdef PUSHRACK_APP
		if (!cfg.buttons || cfg.buttons == ordered.data() || !cfg.buttonCount)
			return;
		auto rank = [](const EditorButton& b) {
			static const char* const kFirst[] = {"UNDO", "REDO", "GEN", "MUTATE", "ANCHOR", "DICE", "x2", "QUANT"};
			if (b.tab >= 0)
				return 100;
			for (int i = 0; i < 8; i++)
				if (!std::strcmp(b.label, kFirst[i]))
					return i;
			return !std::strcmp(b.label, "USER") || !std::strcmp(b.label, "SAVE") ? 22 : b.kind == EB_MENU ? 21 : 20;
		};
		ordered.assign(cfg.buttons, cfg.buttons + cfg.buttonCount);
		std::stable_sort(ordered.begin(), ordered.end(), [&](const EditorButton& a, const EditorButton& b) { return rank(a) < rank(b); });
		cfg.buttons = ordered.data();
#endif
	}
	/// Nothing on the page placed: its settings are the Push's alone, or another element's.
	bool bare() {
		if (placed.views || placed.actions.w > 0.f)
			return false;
		for (int i = 0; i < placed.cells; i++) {
			Live l;
			resolve(i, l);
			if (l.target != T_TEXT || l.text[0])
				return false;
		}
		return true;
	}
	/// The mouse asked for a page that is bare: the next one that has something on that way, else back; no
	/// page of the tab for this element (LIANE: 1 to 4 have only SEQ, M the others): the element that has them.
	void settle(bool tabButtons) {
		const int way = hunt, first = placed.scroll;
		const bool whole = huntTab;
		hunt = 0, huntTab = false;
		auto at = [&](int e, int row) {
			core::editorPlace(*table, tab, e, box.size.x - 12.f, bodyH(), row, cfg.metrics, placed, tabButtons, coreFx);
			return !bare();
		};
		if (liveTab() || !way || !bare())
			return;
		const int last = placed.rows - placed.rowsShown;
		for (int r = first + way; r >= 0 && r <= last; r += way)
			if (at(element, r))
				return;
		for (int r = whole ? 0 : first - way; r >= 0 && r <= last && r != first; r += whole ? 1 : -way)
			if (at(element, r))
				return;
		for (int e = 0; whole && e < elements(); e++)
			for (int r = 0; e != element && r <= last; r++)
				if (at(e, r)) {
					setElement(e);
					return;
				}
		at(element, first);
	}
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
			g.addBool(live[i].idle[0] != 0);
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
			g.addInt(lockStep()), g.addInt(locksHere());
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
	static constexpr float kUnlockW = 74.f;
	/// How many settings the step edited has of its own.
	int locksHere() const {
		const int st = lockStep();
		int n = 0;
		if (st >= 0 && st == cfg.link->lockShownStep.load(std::memory_order_relaxed))
			for (int i = 0; i < core::kEditLocksMax; i++)
				n += cfg.link->lockRef[i].load(std::memory_order_relaxed) >= 0;
		return n;
	}
	/// They all go: the step plays as the others.
	void unlockAll() {
		if (!locksHere())
			return;
		int refs[core::kEditLocksMax];  // read before the first one goes: the machine packs its list again
		for (int i = 0; i < core::kEditLocksMax; i++)
			refs[i] = cfg.link->lockRef[i].load(std::memory_order_relaxed);
		for (const int ref : refs) {
			if (ref < 0)
				continue;
			core::EditAsk e;
			e.op = core::EA_UNLOCK;
			e.a = static_cast<int16_t>(ref);
			e.b = lockStep();
			cfg.link->ask(e);
		}
	}
	/// "Track" before a numbered element; "" when its name says it all.
	const char* elementWord(int e) const {
		const bool number = e >= 0 && e < core::kEditElementsMax && table->elementName[e][0] >= '0' && table->elementName[e][0] <= '9';
		return cfg.elementWord && number ? cfg.elementWord : "";
	}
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
	/// (28/12) The lock of slot `slot` of the insert `st` on the step edited, or -1 (EditorConfig::insLocks).
	int insLockRef(const core::InsertState& st, int page, int slot) const {
		const int bits = cfg.insLocks && lockStep() >= 0 ? cfg.insLocks(page, lockStep()) : 0;
		if (!(bits & (st.edit ? 2 : 1)) || slot < -3 || slot == -1 || slot >= core::kInsertParams)
			return -1;
		if (slot == -3 && st.edit)
			return -1;
		if (slot >= 0) {
			const core::InsertSpec& sp = core::insertSpec(st.editFx());
			bool main = (bits & 8) != 0;
			for (int m = 0; m < core::kInsertMain; m++)
				main = main || sp.main[m] == slot;
			if (!main || (sp.p[slot].steps > 0 && !(bits & 4)))
				return -1;
		}
		return core::editInsLock(insOfHere(page) && cfg.insOf[element] ? element : 0, st.edit != 0, slot);
	}
	/// The locks heard while it plays are of the insert of this page (FORET: a track's; ROSEE: the machine's, its voices' keep none).
	bool insHeard(int page) const { return cfg.insLocks ? cfg.insLocks(page, 0) != 0 : !cfg.insOf[element] || insOfHere(page); }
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

	/// (28/12) The step that plays locks `ref`: the knob goes there while it does. Not while the locks of a step are
	/// edited: the knobs are that step's.
	void heardLock(Live& l, int ref) {
		float v;
		if (cfg.link && lockStep() < 0 && cfg.link->playedOf(ref, v))
			l.modulated = l.byStep = true, l.played = v;
	}
	NVGcolor playedInk(const Live& l) const { return l.byStep ? cfg.lockInk : cfg.modInk; }
	/// Setting `index` of the table, now.
	void resolveTable(int index, Live& l) {
		l.cell = table->c[index];
		l.target = T_TABLE;
		// (v6 textures) no module (the browser's preview): the cell's default, not 0
		// (FRICHE's engines read "Mangrove", BRUME's first engine)
		l.value = cfg.link ? value(l.cell.t.ref) : l.cell.deflt();
		float v;
		if (cfg.link && lockStep() >= 0 && cfg.link->lockOf(l.cell.t.ref, v, &l.mark)) {
			l.locked = true;
			l.value = v;
		}
		if (cfg.modulated ? cfg.modulated(l.cell.t.ref, v) : (cfg.mod && cfg.mod->shownModulated(l.cell.t.ref, v))) {
			l.modulated = true;
			l.played = v;
		}
		else
			heardLock(l, l.cell.t.ref);
		if (cfg.idle && !l.modulated && !cfg.idle(l.cell, l.idle, sizeof(l.idle)))
			l.idle[0] = 0;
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
			resolveTable(pc.index, l);
			if (l.target == T_TABLE && liveTab()) {  // LIVE n: a knob, whatever its kind in its tab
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
			if (lockStep() >= 0 && slot != core::kInsertNothing && slot != core::kInsertSlotAB) {  // (28/12) this step's
				float v;
				l.insRef = insLockRef(st, page, slot);
				if (l.insRef >= 0 && cfg.link && cfg.link->lockOf(l.insRef, v, &l.mark)) {
					l.locked = true;
					core::insertSet(st, slot, v);
				}
				else if (l.insRef < 0 && slot != -3)
					std::snprintf(l.idle, sizeof(l.idle), "the same on every step: click the yellow bar to change it");
			}
			else if (slot != core::kInsertNothing && slot != core::kInsertSlotAB && slot != -1 && insHeard(page))
				heardLock(l, core::editInsLock(insOfHere(page) && cfg.insOf[element] ? element : 0, st.edit != 0, slot));
			char name[16], val[24];
			core::insertColumn(st, sub, pc.col, name, sizeof(name), val, sizeof(val), positioned);
			if (slot == core::kInsertNothing) {  // no knob drawn
				l.target = T_TEXT;
				c.kind = core::EK_TEXT;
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
	/// What was typed, as the panel writes the values of that setting ("40" where it says "40 ms", "1.2k",
	/// "SAW"): the value whose text is the nearest. False: nothing of the kind there.
	bool typed(const Live& l, const std::string& text, float& out) const {
		const float a = l.cell.t.min, b = l.cell.t.max;
		if (!(b > a))
			return false;
		const int n = l.cell.t.stepped ? math::clamp(static_cast<int>(std::lround(b - a)), 1, 4000) : 2000;
		auto at = [&](int k) { return a + (b - a) * static_cast<float>(k) / static_cast<float>(n); };
		auto low = [](std::string s) {
			for (char& c : s)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			return string::trim(s);
		};
		char w[32];
		const std::string want = low(text);
		for (int k = 0; k <= n; k++) {  // the very text of a value: a name, or what the field showed
			words(l, at(k), w, sizeof(w));
			if (low(w) == want) {
				words(l, l.value, w, sizeof(w));
				out = low(w) == want ? l.value : at(k);
				return true;
			}
		}
		editor_detail::Written t, now;
		if (!t.read(text.c_str()))
			return false;
		words(l, l.value, w, sizeof(w));
		const std::string unit = now.read(w) ? now.unit : std::string();
		t.base(unit);
		double best = -1.0;
		for (int k = 0; k <= n; k++) {
			editor_detail::Written x;
			words(l, at(k), w, sizeof(w));
			if (!x.read(w))
				continue;
			x.base(unit);
			const double d = std::fabs(x.v - t.v);
			if (x.unit == t.unit && (best < 0.0 || d < best))
				best = d, out = at(k);
		}
		if (best >= 0.0)
			return true;
		out = math::clamp(static_cast<float>(t.v), a, b);  // no number on that panel: the setting's own
		return true;
	}
	/// The words of a cell's value.
	void words(const Live& l, float v, char* out, size_t size) const {
		plainWords(l, v, out, size);
		if (l.locked && v == l.value) core::offsetText(out, size, l.mark);
	}
	void plainWords(const Live& l, float v, char* out, size_t size) const {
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
				const int st = lockStep();
				if (st >= 0 && l.target == T_INSERT && l.insRef < 0 && l.slot != core::kInsertSlotAB)
					break;  // (28/12) no lock for it: the other steps stay as they are
				core::EditAsk e;
				if (st >= 0 && l.insRef >= 0 && (l.target == T_INSERT || v >= 0.5f)) {
					e.op = core::EA_LOCK;
					e.a = static_cast<int16_t>(l.insRef);
					e.b = st;
					e.v = v;
					e.gesture = g;
					e.element = static_cast<int8_t>(element);
					cfg.link->ask(e);
					break;
				}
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
	bool stepSetting(const Live& l) const {
		return lockStep() >= 0 && (l.target == T_TABLE || l.target == T_INSERT || l.insRef >= 0);
	}
	void resetStepSetting(const Live& l) {
		const int ref = l.target == T_TABLE ? l.cell.t.ref : l.insRef;
		if (!stepSetting(l) || ref < 0) return;
		core::EditAsk e;
		e.op = core::EA_UNLOCK;
		e.a = static_cast<int16_t>(ref);
		e.b = lockStep();
		cfg.link->ask(e);
	}
	void sendOnce(const Live& l, float v) {
		int g = newGesture();
		send(l, v, g);
		if (cfg.link)
			cfg.link->end(g);
	}
	/// A list: its positions in a menu.
	void listMenu(int i) { listMenu(live[i]); }
	void listMenu(const Live& l) {
		ui::Menu* menu = createMenu();
		if (l.target == T_INSFX) {
			core::Insert* in = insert(l.cell.page);
			if (in && lockStep() >= 0 && l.insRef >= 0) {  // (28/12) from a step: heard on it only
				EditorWidget* me = this;
				const bool none = in->shown.fx.load(std::memory_order_relaxed) == core::IFX_NONE;
				insertMenuWith(menu, none ? "INSERT: an effect heard on this step only" : "INSERT: the same effect = on this step only, another = on every step",
				               [in]() { return in->shown.fx.load(std::memory_order_relaxed); }, [me, l](int f) { me->sendOnce(l, static_cast<float>(f)); });
				return;
			}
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
	void cellMenu(int i) { cellMenu(live[i], placed.cell[i].index); }
	void cellMenu(const Live& l, int index) {
		if (l.target == T_TEXT)
			return;
		if (l.target == T_MODSLOT || l.target == T_INSFX) {
			listMenu(l);
			return;
		}
		EditorWidget* self = this;
		ui::Menu* menu = createMenu();
		char head[64], w[24];
		if (l.target == T_TABLE)
			table->where(index, head, sizeof(head));
		else
			std::snprintf(head, sizeof(head), "%s", l.cell.t.name);
		menu->addChild(createMenuLabel(head));
		words(l, l.value, w, sizeof(w));
		menu->addChild(createMenuLabel(std::string(l.locked ? "Lock of the step: " : "Value: ") + w));
		// A value typed, in the setting's own units.
		char lo[24], hi[24];
		words(l, l.cell.t.min, lo, sizeof(lo));
		words(l, l.cell.t.max, hi, sizeof(hi));
		menu->addChild(createMenuLabel(string::f("Type a value (%s .. %s), Enter:", lo, hi)));
		editor_detail::ValueField* field = new editor_detail::ValueField;
		field->box.size.x = 120.f;
		field->text = w;
		field->done = [=](const std::string& s) {
			float v;
			if (self->typed(l, s, v))
				self->sendOnce(l, v);
		};
		menu->addChild(field);
		APP->event->setSelectedWidget(field);
		field->selectAll();
		char d[24];
		words(l, l.cell.deflt(), d, sizeof(d));
		if (l.target == T_TABLE && cfg.cellMenuMore)  // (lot2012 atelier2)
			cfg.cellMenuMore(l.cell, menu, [self, l](int ref, float v) {
				if (!self->cfg.link)
					return;
				const int g = self->newGesture();
				self->cfg.link->set(ref, v, g, l.cell.element);
				self->cfg.link->end(g);
			});
		if ((l.target == T_TABLE || l.target == T_INSERT) && lockStep() >= 0 && l.locked) {
			int st = lockStep();
			char who[32];
			lockWho(st, who, sizeof(who));
			menu->addChild(createMenuItem(string::f("Unlock (%s)", who), "", [=]() {
				core::EditAsk e;
				e.op = core::EA_UNLOCK;
				e.a = static_cast<int16_t>(l.target == T_INSERT ? l.insRef : l.cell.t.ref);
				e.b = st;
				self->cfg.link->ask(e);
			}));
		}
		// What moves it: the LFO, the pressure, the rack's sources; then the jacks, MOD 1-4 and
		// CV OUT, in a submenu (an empty jack moves nothing: they were first, and looked like sources).
		if (l.target == T_TABLE && l.cell.mod >= 0 && cfg.mod && cfg.mods) {
			menu->addChild(new MenuSeparator);
			core::ModIn* mod = cfg.mod;
			const core::ModTable* mods = cfg.mods;
			const int target = l.cell.mod;
			modRouteMenu(menu, mod, target);  // (2026-11-05) MOD by gesture, at the mouse
#ifdef PUSHRACK_APP
			if (AppLinks::get().open)
				menu->addChild(createMenuItem("More sources: LINKS...", "", [mod, target]() { AppLinks::get().open(mod, target); }));
#endif
			std::string wired;
			for (int s = 0; s < core::kModIns; s++)
				if (mod->shownTarget[s].load(std::memory_order_relaxed) == target)
					wired += (wired.empty() ? "MOD " : ", ") + std::to_string(s + 1);
			menu->addChild(createSubmenuItem("With a cable", wired, [mod, mods, target](ui::Menu* sub) {
				sub->addChild(createMenuLabel("A jack of the panel: nothing moves without a cable in it"));
				for (int s = 0; s < core::kModIns; s++) {
					const bool here = mod->shownTarget[s].load(std::memory_order_relaxed) == target;
					char other[24] = "";
					if (!here)
						mods->label(mod->shownTarget[s].load(std::memory_order_relaxed), other, sizeof(other));
					sub->addChild(createCheckMenuItem(string::f("Moved by the jack MOD %d", s + 1), here ? "" : other, [=]() { return mod->shownTarget[s].load() == target; },
					                                  [=]() { mod->askSet(s, mod->shownTarget[s].load() == target ? -1 : target); }));
				}
				const int cv = mods->sourceOfTarget(target);
				for (int o = 0; o < core::kCvOuts; o++)
					sub->addChild(createCheckMenuItem(string::f("Give it at CV OUT %d", o + 1), "", [=]() { return mod->shownSource[o].load() == cv; },
					                                  [=]() { mod->askSet(core::kModIns + o, mod->shownSource[o].load() == cv ? core::CVS_OFF : cv); }));
			}));
		}
#ifdef PUSHRACK_APP
		if (l.target == T_TABLE && inst && AppLinks::get().learn && cfg.mods && cfg.mods->valid(l.cell.mod)) {
			const int64_t id = inst->id;
			const int ref = cfg.mods->t[l.cell.mod].autoId;
			menu->addChild(createMenuItem("Learn a MIDI knob", "", [id, ref]() { AppLinks::get().learn(id, ref); }));
		}
#endif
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
		if (stepSetting(l))
			return menu->addChild(createMenuItem("Initialize (follow knob)", "", [=]() { self->resetStepSetting(l); }, !l.locked));
		menu->addChild(createMenuItem(string::f("Initialize (%s)", d), "", [=]() {
			self->sendOnce(l, l.cell.deflt());
		}, std::fabs(l.value - l.cell.deflt()) < 1e-6f));
	}

#ifdef PUSHRACK_APP
	// --- appcore::Sheet: the page of the window, in place of this panel -------------------
	// After the cells of the table, what the panel draws by hand (EP_INSERT) and a page lists: INS1, INS2 the slots A and B
	// of the insert of an element, INS3, INS4 those of the machine's: its family, its effect in it, its place, MIX, its eight
	// settings. And, for a cell of the table that holds an effect (ATELIER, LISIERE), the same first two: its key, _FAM, _FX.
	enum SheetPart { SP_FAM, SP_FX, SP_POS, SP_MIX, SP_SET, SP_COUNT = SP_SET + core::kInsertParams };
	struct SheetIns {
		core::Insert* ins = nullptr;
		int page = 0, element = 0, slot = 0;  // slot: 0 = A, 1 = B
		bool own = false;                     // the element's; else the machine's
		int fx = core::IFX_NONE;
		bool seen = false;  // its settings are known: the machine tells those of the slot it shows
		float p[core::kInsertParams] = {};
	};
	struct SheetMore {
		int at = 0, part = 0;  // at: in sheetIns; -1 - n: cell n of the table
		int mod = -1;
		char key[32] = {};
	};
	std::vector<SheetIns> sheetIns;
	std::vector<SheetMore> sheetMore;
	int sheetBase = 0, sheetBlind = -1;  // sheetBlind: the gesture that found settings not known yet: it writes none
	uint32_t sheetMadeOf = 0;
	bool sheetMade = false;
	core::InsertState sheetState;  // for insLockRef() alone

	static int sheetEffect(int family, int n) {  // the n-th effect of a family, in their order
		int last = core::IFX_NONE;
		for (int f = 1; f < core::IFX_COUNT; f++)
			if (core::insertSpec(f).family == family) {
				last = f;
				if (n-- <= 0)
					break;
			}
		return last;
	}
	static int sheetPlace(int fx) {  // its place in its family
		int n = 0;
		for (int f = 1; f < fx; f++)
			n += core::insertSpec(f).family == core::insertSpec(fx).family;
		return n;
	}
	static int sheetWalk(float v) { return core::insertWalk().order[math::clamp(static_cast<int>(std::lround(v)), 0, core::IFX_COUNT - 1)]; }
	void sheetMake() {
		std::vector<SheetIns> was;
		was.swap(sheetIns);
		sheetMore.clear();
		sheetBase = table->count, sheetMadeOf = builtKey, sheetMade = true;
		const auto add = [this](int at, int part, const char* head) {
			static const char* const kTail[SP_SET] = {"FAM", "FX", "POS", "MIX"};
			SheetMore m;
			m.at = at, m.part = part;
			if (part < SP_SET)
				std::snprintf(m.key, sizeof(m.key), "%s_%s", head, kTail[part]);
			else
				std::snprintf(m.key, sizeof(m.key), "%s_%d", head, part - SP_SET + 1);
			// BRUME and FRICHE expose the two slots independently of the effect.
			if (at >= 0 && part >= SP_MIX && cfg.mods && cfg.mod && cfg.mod->slowLayers) {
				const SheetIns& q = sheetIns[at];
				char key[32];
				const bool dose = part == SP_MIX && !q.slot;
				if (q.own)
					std::snprintf(key, sizeof(key), "%d%.20s", q.element + 1, dose ? "_INSDOSE" : m.key);
				else
					std::snprintf(key, sizeof(key), "%.20s", dose ? "INSDOSE" : m.key);
				m.mod = cfg.mods->find(key);
			}
			sheetMore.push_back(m);
		};
		int page[2] = {-1, -1};  // the machine's, the elements'
		for (int p = core::kEditPagesMax - 1; p > 0; p--)
			if (table->pageKind[p] == core::EP_INSERT)
				page[insOfHere(p) && cfg.insOf[0]] = p;
		const int elements = std::min(table->elements, static_cast<int>(core::kEditElementsMax));
		for (int k = 0; k < 2 * (elements + 1); k++) {
			SheetIns q;
			q.own = k < 2 * elements, q.element = q.own ? k / 2 : 0, q.slot = k % 2;
			q.ins = q.own ? cfg.insOf[q.element] : cfg.ins, q.page = page[q.own];
			if (!q.ins || q.page < 0)
				continue;
			for (const SheetIns& o : was)
				if (o.ins == q.ins && o.slot == q.slot)
					q.fx = o.fx, q.seen = o.seen, std::copy(o.p, o.p + core::kInsertParams, q.p);
			char head[16];
			std::snprintf(head, sizeof(head), "INS%d", (q.own ? 1 : 3) + q.slot);
			const int at = static_cast<int>(sheetIns.size());
			sheetIns.push_back(q);
			for (int part = 0; part < SP_COUNT; part++)
				if (part != SP_POS || insPositioned(q.page))
					add(at, part, head);
		}
		for (int n = 0; n < table->count; n++) {
			const core::ModTarget& t = table->c[n].t;
			if (t.stepped && static_cast<int>(t.max) == core::IFX_COUNT - 1 && (std::strstr(t.key, "_EFFECT") || std::strstr(t.key, "FXFAM")))
				add(-1 - n, SP_FAM, t.key), add(-1 - n, SP_FX, t.key);
		}
	}
	/// The effects of the inserts, and the settings of those the machine tells.
	void sheetRead() {
		for (SheetIns& q : sheetIns) {
			const core::InsertShown& s = q.ins->shown;
			const auto effect = [](const std::atomic<int>& x) {
				const int f = x.load(std::memory_order_relaxed);
				return f < 0 || f >= core::IFX_COUNT ? static_cast<int>(core::IFX_NONE) : f;
			};
			const auto edited = [&s] { return s.edit.load(std::memory_order_relaxed) ? 1 : 0; };
			const int edit = edited(), a = effect(s.fx), b = effect(s.fx2), fx = q.slot ? b : a;
			if (fx != q.fx) {
				q.fx = fx, q.seen = false;
				for (int k = 0; k < core::kInsertParams; k++)
					q.p[k] = k < core::insertSpec(fx).count ? core::insertSpec(fx).p[k].def : 0.f;
			}
			if (edit == q.slot || a == b) {  // (the same effect in both has the same settings)
				float p[core::kInsertParams];
				for (int k = 0; k < core::kInsertParams; k++)
					p[k] = s.p[k].load(std::memory_order_relaxed);
				if (edited() == edit)
					std::copy(p, p + core::kInsertParams, q.p), q.seen = true;
			}
#ifdef INSERT_SHOWN_BOTH  // core/Insert.hpp: InsertShown tells those of the other slot too
			else {
				for (int k = 0; k < core::kInsertParams; k++)
					q.p[k] = s.other[k].load(std::memory_order_relaxed);
				q.seen = true;
			}
#endif
		}
	}
	bool sheetHas(int n) const { return n >= 0 && (n < sheetBase ? n < table->count : n - sheetBase < static_cast<int>(sheetMore.size())); }
	/// Setting `part` of an insert, as resolve() has it for the slot shown.
	Live sheetInsLive(const SheetIns& q, int part) {
		Live l;
		core::EditCell& c = l.cell;
		const core::InsertShown& s = q.ins->shown;
		c.page = static_cast<int16_t>(q.page), c.element = static_cast<int8_t>(q.element);
		l.target = part <= SP_FX ? T_INSFX : T_INSERT;
		l.slot = part <= SP_FX ? -3 : part == SP_MIX ? -2 : part == SP_POS ? -1 : part - SP_SET;
		c.t.ref = l.slot;
		if (part <= SP_FX)
			c.t.stepped = true, c.t.max = static_cast<float>(core::IFX_COUNT - 1), l.value = static_cast<float>(q.fx);
		else if (part == SP_MIX)
			c.def = 1.f, l.value = (q.slot ? s.mix2 : s.mix).load(std::memory_order_relaxed);
		else if (part == SP_POS)
			c.t.stepped = true, l.value = static_cast<float>(s.pos.load(std::memory_order_relaxed));
		else if (l.slot < core::insertSpec(q.fx).count) {
			const core::InsertParam& w = core::insertSpec(q.fx).p[l.slot];
			c.def = w.def, l.value = q.p[l.slot];
			if (w.steps > 0)
				c.t.stepped = true, c.t.max = static_cast<float>(w.steps - 1);
		}
		else
			std::snprintf(l.idle, sizeof(l.idle), "this effect has no such setting");
		if (q.own && q.element != element)
			return l;  // the locks are those of the element shown
		if (lockStep() >= 0) {
			sheetState.edit = static_cast<uint8_t>(q.slot);
			(q.slot ? sheetState.fx2 : sheetState.fx) = static_cast<uint8_t>(q.fx);
			l.insRef = insLockRef(sheetState, q.page, l.slot);
			float v;
			if (l.insRef >= 0 && cfg.link && cfg.link->lockOf(l.insRef, v, &l.mark))
				l.locked = true, l.value = c.clamp(v);
			else if (l.insRef < 0 && l.slot != -3)
				std::snprintf(l.idle, sizeof(l.idle), "the same on every step");
		}
		else if (l.slot != -1 && insHeard(q.page))
			heardLock(l, core::editInsLock(q.own ? q.element : 0, q.slot != 0, l.slot));
		return l;
	}
	Live sheetLive(int n) {
		Live l;
		const SheetMore* m = n >= sheetBase ? &sheetMore[n - sheetBase] : nullptr;
		if (m && m->at >= 0)
			return sheetInsLive(sheetIns[m->at], m->part);
		const int cell = m ? -1 - m->at : n;
		if (cell < table->count)
			resolveTable(cell, l);
		return l;
	}
	/// The effect a cell SP_FAM, SP_FX holds, from its value (Live::value).
	int sheetFx(const SheetMore& m, float v) const { return m.at < 0 ? sheetWalk(v) : math::clamp(static_cast<int>(std::lround(v)), 0, core::IFX_COUNT - 1); }
	/// Asks for it as the panel's own page does: the slot shown first (A, B), in the same gesture.
	void sheetInsSend(const SheetIns& q, const Live& l, float v, int g) {
		if (q.own && q.element != element && cfg.insOfPage)
			return;  // (BRUME: its page is the one of the element shown)
		const bool lock = lockStep() >= 0;
		if (lock && l.target == T_INSERT && l.insRef < 0)
			return;
		const int was = element;
		element = q.own ? q.element : element;
		if (!(lock && l.insRef >= 0 && (l.target == T_INSERT || v >= 0.5f))) {
			if (l.slot != -1 && (q.ins->shown.edit.load(std::memory_order_relaxed) ? 1 : 0) != q.slot) {
				Live ab = l;
				ab.target = T_INSERT, ab.slot = core::kInsertSlotAB, ab.insRef = -1;
				ab.cell.t.set("", "", "SLOT", core::kInsertSlotAB, 0.f, 1.f, true);
				send(ab, static_cast<float>(q.slot), g);
			}
			if (l.slot >= 0 && !q.seen)
				sheetBlind = g;
		}
		if (l.slot < 0 || sheetBlind != g)
			send(l, v, g);
		element = was;
	}
	int sheetCount(uint32_t& key) override {
		rebuild();
		if (!sheetMade || sheetMadeOf != builtKey || sheetBase != table->count)
			sheetMake();
		sheetRead();
		key = builtKey;
		for (size_t n = 0; n < sheetMore.size(); n++)  // another effect: other settings, another list
			if (const SheetMore& m = sheetMore[n]; m.part == SP_FX)
				key = (key ^ static_cast<uint32_t>(sheetFx(m, sheetLive(sheetBase + static_cast<int>(n)).value))) * 16777619u;
		return sheetBase + static_cast<int>(sheetMore.size());
	}
	void sheetCell(int n, appcore::SheetCell& out) override {
		if (!sheetHas(n))
			return;
		if (n >= sheetBase) {
			const SheetMore& m = sheetMore[n - sheetBase];
			const Live l = sheetLive(n);
			const core::InsertSpec& w = core::insertSpec(m.part > SP_FX ? sheetIns[m.at].fx : sheetFx(m, l.value));
			out.key = m.key, out.element = l.cell.element;
			out.name = m.part == SP_FAM ? "Family" : m.part == SP_FX ? "Effect" : m.part == SP_POS ? "Place" : m.part == SP_MIX ? "Mix" : l.slot < w.count ? w.p[l.slot].name : "";
			table->title(l.cell.page, out.page, sizeof(out.page));
			out.enc = std::max(0, m.part - SP_SET);
			out.min = 0.f, out.stepped = m.part <= SP_FX || l.cell.t.stepped;
			if (m.part <= SP_FX) {
				int most = core::IFAM_COUNT - 1;
				if (m.part == SP_FX)
					most = w.family == core::IFAM_NONE ? 0 : sheetPlace(sheetEffect(w.family, core::IFX_COUNT));
				out.max = static_cast<float>(most), out.def = 0.f;
			}
			else
				out.max = l.cell.t.max, out.def = l.cell.deflt();
			return;
		}
		const core::EditCell& c = table->c[n];
		out.key = c.t.key, out.prefix = c.t.prefix, out.name = c.t.name;
		table->title(c.page, out.page, sizeof(out.page));
		out.enc = c.enc, out.element = c.element, out.commonSlot = c.commonSlot;
		out.min = c.t.min, out.max = c.t.max, out.def = c.deflt(), out.stepped = c.t.stepped;
	}
	int sheetValue(int n, float& v, float& played) override {
		if (!sheetHas(n))
			return 0;
		const Live l = sheetLive(n);
		if (n >= sheetBase && sheetMore[n - sheetBase].part <= SP_FX) {
			const SheetMore& m = sheetMore[n - sheetBase];
			const int fx = sheetFx(m, l.value);
			v = played = static_cast<float>(m.part == SP_FAM ? core::insertSpec(fx).family : sheetPlace(fx));
			return l.locked ? 1 : 0;
		}
		v = l.value;
		played = l.modulated ? l.played : l.value;
		return (l.locked ? 1 : 0) | (l.modulated ? 2 : 0) | (l.idle[0] ? 4 : 0);
	}
	int sheetMod(int n) override {
		if (!sheetHas(n))
			return -1;
		if (n >= sheetBase && sheetMore[n - sheetBase].at >= 0) {
			const SheetMore& m = sheetMore[n - sheetBase];
			if (m.mod < 0 || m.part == SP_MIX) return m.mod;
			const core::InsertSpec& w = core::insertSpec(sheetIns[m.at].fx);
			const int k = m.part - SP_SET;
			return k >= 0 && k < w.count && !w.p[k].steps ? m.mod : -1;
		}
		const Live l = sheetLive(n);
		// pageLinks returns the first cell for a target. Use the visible insert knob for A's mix.
		if (cfg.mod && cfg.mod->slowLayers && std::strstr(l.cell.t.key, "INSDOSE")) return -1;
		return l.target == T_TABLE ? l.cell.mod : -1;
	}
	int sheetGesture = -1;
	void sheetSet(int n, float v, bool first) override {
		if (!sheetHas(n))
			return;
		if (first || sheetGesture < 0)
			sheetGesture = newGesture();
		const Live l = sheetLive(n);
		if (n >= sheetBase) {
			const SheetMore m = sheetMore[n - sheetBase];
			if (m.part <= SP_FX) {
				const int fx = sheetFx(m, l.value), family = core::insertSpec(fx).family, to = static_cast<int>(std::lround(v));
				if (m.part == SP_FAM && to == family)
					return;
				const int next = m.part == SP_FAM ? sheetEffect(to, 0) : sheetEffect(family, to);
				v = static_cast<float>(m.at < 0 ? core::insertWalk().at[next] : next);
			}
			if (m.at < 0)
				turnSeen(l, v), send(l, v, sheetGesture);
			else
				sheetInsSend(sheetIns[m.at], l, v, sheetGesture);
			return;
		}
		if (l.target != T_TABLE)
			return;
		turnSeen(l, v);
		send(l, v, sheetGesture);
	}
	void sheetEnd() override {
		if (cfg.link && sheetGesture >= 0)
			cfg.link->end(sheetGesture);
		sheetGesture = -1;
	}
	void sheetWords(int n, float v, char* out, size_t size) override {
		if (size)
			*out = 0;
		if (!sheetHas(n))
			return;
		if (n < sheetBase) {
			format(table->c[n], v, out, size);
			float played, mark = 0.f;
			if (cfg.link && cfg.link->lockOf(table->c[n].t.ref, played, &mark) && std::fabs(played - v) <= 1e-5f * (1.f + std::fabs(v)))
				core::offsetText(out, size, mark);
			return;
		}
		const SheetMore& m = sheetMore[n - sheetBase];
		const int to = static_cast<int>(std::lround(v));
		if (m.part <= SP_FX) {
			const Live l = sheetLive(n);
			const int fx = m.part == SP_FX ? sheetEffect(core::insertSpec(sheetFx(m, l.value)).family, to) : 0;
			std::snprintf(out, size, "%s", m.part == SP_FX ? (fx ? core::insertSpec(fx).name : "none") : to > 0 && to < core::IFAM_COUNT ? core::kInsertFamilyShort[to] : "none");
		}
		else if (m.part == SP_POS)
			std::snprintf(out, size, "%s", to ? "POST" : "PRE");
		else if (m.part == SP_MIX)
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		else if (m.part - SP_SET < core::insertSpec(sheetIns[m.at].fx).count)
			core::insertValueText(sheetIns[m.at].fx, m.part - SP_SET, v, out, size);
		if (lockStep() >= 0) core::offsetText(out, size, sheetLive(n).mark);
	}
	/// The menu of an insert's cell: the catalogue for its effect, its default for a setting.
	void sheetInsMenu(const SheetIns& q, int part) {
		ui::Menu* menu = createMenu();
		const auto set = [this, q, part](float v) {
			const int g = newGesture();
			sheetInsSend(q, sheetInsLive(q, part), v, g);
			if (cfg.link)
				cfg.link->end(g);
		};
		if (part <= SP_FX) {
			core::Insert* ins = q.ins;
			const bool b = q.slot != 0;
			insertMenuWith(menu, b ? "INSERT B: the effect after the first" : "INSERT: the effect on the sound",
			               [ins, b]() { return (b ? ins->shown.fx2 : ins->shown.fx).load(std::memory_order_relaxed); }, [set](int f) { set(static_cast<float>(f)); });
		}
		const Live l = sheetInsLive(q, part);
		if (stepSetting(l))
			return menu->addChild(createMenuItem("Initialize (follow knob)", "", [this, l]() { resetStepSetting(l); }, !l.locked));
		const float def = l.cell.deflt();
		char d[24];
		words(l, def, d, sizeof(d));
		menu->addChild(createMenuItem(string::f("Initialize (%s)", d), "", [set, def]() { set(def); }, std::fabs(l.value - def) < 1e-6f));
	}
	void sheetMenu(int n, bool list) override {
		if (!sheetHas(n))
			return;
		if (n >= sheetBase) {
			const SheetMore& m = sheetMore[n - sheetBase];
			if (m.at >= 0)
				return sheetInsMenu(sheetIns[m.at], m.part);
			n = -1 - m.at;
		}
		if (list)
			listMenu(sheetLive(n));
		else
			cellMenu(sheetLive(n), n);
	}
	void sheetUnlock(int n) override {
		if (sheetHas(n)) resetStepSetting(sheetLive(n));
	}
	void sheetElement(int e) override { setElement(e); }
	int sheetElementNow() const override { return element; }
	// The steps of the machine: its board (core/AppSteps.hpp).
	std::deque<core::EditAsk> stepAsks;  // those the queue had no room for yet
	int stepGesture = -1;
	bool hasSteps() const { return cfg.link && cfg.link->steps.ready(); }
	void sendStep(int op, int line, int step, int word, float v) {
		core::EditAsk e;
		e.op = static_cast<uint8_t>(op);
		e.element = static_cast<int8_t>(line);
		e.a = static_cast<int16_t>(word);
		e.b = step;
		e.v = v;
		e.gesture = stepGesture;
		cfg.link->steps.sent += op == core::EA_STEP;
		stepAsks.push_back(e);
		flushSteps();
	}
	void flushSteps() {
		while (!stepAsks.empty() && cfg.link->ask(stepAsks.front()))
			stepAsks.pop_front();
	}
	const char* stepsLine(int n) override { return hasSteps() && n >= 0 && n < cfg.link->steps.lines ? cfg.link->steps.names[n] : nullptr; }
	uint32_t stepsKey(const char* line) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		if (ln < 0)
			return 0;
		appcore::StepsBoard& b = cfg.link->steps;
		flushSteps();
		b.want();
		return b.up.load(std::memory_order_acquire) && b.done.load(std::memory_order_acquire) == b.sent ? b.rev[ln].load(std::memory_order_acquire) : 0;
	}
	void stepsRead(const char* line, std::vector<std::string>& json, int& length) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		json.clear();
		if (ln < 0)
			return;
		const appcore::StepsBoard& b = cfg.link->steps;
		length = b.length[ln].load(std::memory_order_relaxed);
		json.reserve(b.kSteps);
		for (int s = 0; s < b.kSteps; s++) {
			std::string t = "{";
			for (int w = 0; w < b.count; w++) {
				const char* name = b.words[w].name;
				const size_t size = std::strlen(name);
				const bool list = size > 2 && name[size - 1] == ']';
				t += t.size() > 1 ? ",\"" : "\"";
				t.append(name, list ? size - 2 : size);
				t += list ? "\":[" : "\":";
				bool open = true;  // before the end of the list
				for (int k = w; k < b.count && !std::strcmp(b.words[k].name, name); w = k++) {
					const int v = b.at(ln, s, k);
					open = open && v != appcore::kNoWord;
					if (open)
						t += string::f(k > w && t.back() != '[' ? ",%g" : "%g", double(v) * double(b.words[k].unit));
				}
				if (list)
					t += "]";
				else if (!open)
					t += "null";  // kNoWord: this step says nothing of it
			}
			json.push_back(t + "}");
		}
	}
	int stepsPlaying(const char* line) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		return ln < 0 ? -1 : cfg.link->steps.playing[ln].load(std::memory_order_relaxed);
	}
	std::string stepsTitle(const char* line, int& flags) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		flags = ln < 0 ? 0 : cfg.link->steps.flags[ln].load(std::memory_order_relaxed);
		std::string t;
		for (uint64_t n = ln < 0 ? 0 : cfg.link->steps.title[ln].load(std::memory_order_relaxed); n; n >>= 8)
			t += char(n & 0xFF);
		return t;
	}
	uint64_t stepsPen() override { return hasSteps() ? cfg.link->steps.pen.load(std::memory_order_relaxed) : 0; }
	int stepsNote(const char* line) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		return ln < 0 ? -1 : cfg.link->steps.root[ln].load(std::memory_order_relaxed);
	}
	void stepsWrite(const char* line, int step, const std::string& json, bool first) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		if (ln < 0 || step < 0 || step >= appcore::StepsBoard::kSteps)
			return;
		const appcore::StepsBoard& b = cfg.link->steps;
		if (first || stepGesture < 0)
			stepGesture = sheetGesture >= 0 ? sheetGesture : newGesture();  // an engine chosen and the note it gets: one Undo
		json_error_t bad;
		json_t* o = json_loads(json.c_str(), 0, &bad);
		if (!o)
			return;
		if (json_t* x = json_object_get(o, "x"); x && json_number_value(x) != 0.0)
			sendStep(core::EA_STEP, ln, step, appcore::kStepClear, 1.f);
		if (json_t* c = json_object_get(o, "cp"); json_is_number(c))
			sendStep(core::EA_STEP, ln, step, appcore::kStepCopy, float(json_number_value(c)));
		if (json_object_get(o, "end"))
			sendStep(core::EA_STEP, ln, step, appcore::kStepEnd, 1.f);
		for (const char* w : {"mute", "solo"})
			if (json_t* c = json_object_get(o, w))
				sendStep(core::EA_STEP, ln, step, *w == 'm' ? appcore::kLineMute : appcore::kLineSolo, json_number_value(c) != 0.0);
		const char* key;
		json_t* v;
		const auto of = [](json_t* q) { return json_is_true(q) ? 1.0 : json_number_value(q); };
		json_object_foreach (o, key, v) {
			const std::string name = json_is_array(v) ? std::string(key) + "[]" : key;
			const int w = b.word(name.c_str());
			if (w < 0)
				continue;
			for (int k = w; k < b.count && !std::strcmp(b.words[k].name, b.words[w].name); k++) {
				const bool there = json_is_array(v) ? size_t(k - w) < json_array_size(v) : !json_is_null(v);
				const double n = of(json_is_array(v) ? json_array_get(v, size_t(k - w)) : v) / double(b.words[k].unit);
				sendStep(core::EA_STEP, ln, step, k, there ? float(std::lround(math::clamp(float(n), -32767.f, 32767.f))) : float(appcore::kNoWord));
			}
		}
		json_decref(o);
	}
	void stepsLock(const char* line, int step) override {
		const int ln = hasSteps() ? cfg.link->steps.line(line) : -1;
		if (!cfg.link)
			return;
		if (ln >= 0 && step >= 0 && cfg.link->steps.element)
			setElement(ln);
		cfg.link->lockStep.store(ln < 0 || step < 0 ? -1 : cfg.link->steps.lockKey(ln, step), std::memory_order_relaxed);
	}
	bool stepsDo(const char* what, int arg) override {
		const int h = hasSteps() ? cfg.link->steps.headOf(what) : -1;
		if (h < 0)
			return false;
		sendStep(core::EA_HEAD, 0, arg, h, 0.f);
		return true;
	}
	int stepsState(const char* what) override {
		const int h = hasSteps() ? cfg.link->steps.headOf(what) : -1;
		return h < 0 ? -1 : cfg.link->steps.head[h].load(std::memory_order_relaxed);
	}
	const char* sheetButton(int n, int& state) override {
		if (n < 0 || n >= cfg.buttonCount)
			return nullptr;
		const EditorButton& b = cfg.buttons[n];
		state = cfg.link && (b.kind == EB_BUTTON || b.kind == EB_TOGGLE) ? cfg.link->actionState(b.id) : 0;
		return b.label;
	}
	bool sheetPress(const char* name) override {
		for (int i = 0; i < cfg.buttonCount; i++)
			if (!std::strcmp(cfg.buttons[i].label, name)) {
				pressButton(i);
				return true;
			}
		const bool redo = !std::strcmp(name, "REDO");
		if (cfg.undoIsKey && cfg.link && (redo || !std::strcmp(name, "UNDO")))  // (ROSEE) not in its bar
			return cfg.link->undo(redo), true;
		return false;
	}
	core::EditorLink* sheetLink() override { return cfg.link; }
#endif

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
				h.index = locksHere() > 0 && p.x >= box.size.x - kUnlockW;  // 1: "remove them"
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
		int all = 0;
		for (int i = 0; i < cfg.buttonCount; i++)
			all += cfg.buttons[i].tab == tab;
		const int row = all > 12 ? 5 : 4;  // three rows are seen whole
		b.w = a.w / row - 4.f;
		b.h = 13.f;
		b.x = a.x + (n % row) * (a.w / row) + 2.f;
		b.y = a.y + cfg.metrics.titleH + (n / row) * 15.f;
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
#ifdef PUSHRACK_APP
					menu->addChild(createMenuLabel(b.label));  // its sentence was read on the button
#else
					menu->addChild(createMenuLabel(b.tip ? b.tip : b.label));
#endif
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
#ifdef PUSHRACK_APP
			else if (h.what == 4 && appcore::genMenu() && h.index >= 0 && h.index < cfg.buttonCount && same(cfg.buttons[h.index].label, "GEN")) {
				if (auto* mw = getAncestorOfType<app::ModuleWidget>(); mw && mw->module)
					appcore::genMenu()(mw->module->id), e.consume(this);
			}
#endif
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
				hunt = 1, huntTab = true;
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
			case 7: scroll += h.index, hunt = h.index < 0 ? -1 : 1; break;
			case 8:
				if (h.index)
					unlockAll();
				else if (cfg.link)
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
	/// (souris) A LIVE encoder turned with the mouse: LEARN takes it, for the machine shown.
	void liveSeen(int slot) const {
		if (AppLinks::get().live)
			AppLinks::get().live(slot);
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
#ifdef PUSHRACK_APP
					liveSeen(l.slot);
#endif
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
			if (stepSetting(live[pressed])) {
				resetStepSetting(live[pressed]);
				e.consume(this);
				return;
			}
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
		const int d = core::wheelNotch(e.scrollDelta.y);
		if (!d) {  // an Apple mouse, a trackpad: not a whole notch yet
			if (h.what == 1 || h.what == 2 || h.what == 5 || (placed.scrolls() && e.pos.y >= bodyY()))
				e.consume(this);
			return;
		}
		if (h.what == 5) {
			const Live& l = live[h.index];
			if (l.target == T_TEXT || l.target == T_MODSLOT)
				return;
			bool fine = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
			if (l.target == T_LIVE) {  // a detent, as the encoder of Note
#ifdef PUSHRACK_APP
				liveSeen(l.slot);
#endif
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
						hunt = 1, huntTab = true;
						break;
					}
				}
			else
				setElement((element - d + elements()) % elements());
			e.consume(this);
		}
		else if (placed.scrolls() && e.pos.y >= bodyY()) {
			scroll -= d, hunt = d > 0 ? -1 : 1;
			e.consume(this);
		}
	}
	void onHover(const HoverEvent& e) override {
		Hit h = hitAt(e.pos);
		hover = h.what == 5 ? h.index : -1;
		hoverButton = h.what == 4 ? h.index : -1;
#ifdef PUSHRACK_APP
		hoverHit = h;
		hoverTip.above = h.what == 1 || h.what == 2 || h.what == 3 || h.what == 9;  // the row of buttons is under them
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
		sameOrder();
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
		settle(tabButtons);
		scroll = placed.scroll;
		// What each cell is now; its words only when something changed.
		uint32_t h = 2166136261u ^ static_cast<uint32_t>(tab * 31 + element * 7 + scroll);
		for (int i = 0; i < placed.cells; i++) {
			// The drag keeps its own value (what it asked) until the next frame.
			float keep = live[i].value;
			bool dragging = i == dragCell;
			resolve(i, live[i]);
			if (dragging) {
				live[i].value = keep;
				if (live[i].byStep)  // the hand sees what it sets
					live[i].modulated = live[i].byStep = false;
			}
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
#ifdef PUSHRACK_APP
				if (appcore::genMenu() && same(cfg.buttons[hoverButton].label, "GEN"))
					tip->text += "\nright click = in a style, or only the notes, only the sound";
#endif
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
			if (live[hover].idle[0])  // (lot 25)
				t += std::string(live[hover].idle) + "\n";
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
			cernes::trunk(vg, cx, cy, tr, n, l.locked ? cfg.lockInk : hue, zero, l.idle[0] != 0);
			if (l.modulated) {
				float m = l.cell.norm(l.played);
				float p0 = a0 + (a1 - a0) * std::min(n, m), p1 = a0 + (a1 - a0) * std::max(n, m);
				nvgBeginPath(vg);
				nvgArc(vg, cx, cy, tr + 2.5f, p0, std::max(p1, p0 + 0.05f), NVG_CW);
				nvgStrokeColor(vg, playedInk(l));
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
			nvgStrokeColor(vg, playedInk(l));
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
		const NVGcolor ink = l.idle[0] ? cfg.dim : cfg.ink;  // (lot 25)
		if (l.idle[0])
			hue = editor_detail::alpha(hue, 0.6f);
		editor_detail::fit(vg, Vec(b.x + b.w / 2.f, b.y + 4.5f), name, b.w - 1.f, core::kEditFont, core::kEditFontMin, l.locked ? cfg.lockInk : ink);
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
					if (l.byStep && std::lround(l.played) == std::lround(l.cell.t.min + k))  // the position the step plays
						editor_detail::frame(vg, b.x + 3.f, y0 + k * segH + 0.5f, b.w - 6.f, segH - 1.f, cfg.lockInk, 2.f);
				}
				break;
			}
			case core::EK_LIST: {
				editor_detail::box(vg, b.x + 2.f, b.y + 12.f, b.w - 4.f, 15.f, cfg.off, 2.f);
				char w[16];
				if (l.byStep) {
					char p[24];
					words(l, l.played, p, sizeof(p));
					std::snprintf(w, sizeof(w), "%.10s", p);
				}
				else
					std::snprintf(w, sizeof(w), "%.10s", shownText[i]);
				editor_detail::fit(vg, Vec(b.x + b.w / 2.f, b.y + 19.5f), w, b.w - 6.f, core::kEditFont, core::kEditFontMin, l.locked || l.byStep ? cfg.lockInk : hue);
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
				                   l.modulated ? playedInk(l) : (l.locked ? cfg.lockInk : ink));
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
		                   l.modulated ? playedInk(l) : (l.locked ? cfg.lockInk : (ls.absent ? cfg.dim : cfg.ink)));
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
			const char* word = elementWord(e);
			const std::string name = word[0] ? std::string(1, word[0]) + table->elementName[e] : table->elementName[e];
			editor_detail::fit(vg, Vec(e * elemW() + elemW() / 2.f - 1.f, kTabsH / 2.f + 0.5f), name.c_str(), elemW() - 3.f, core::kEditFont,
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
				const int own = locksHere();
				const float w = own ? box.size.x - kUnlockW : box.size.x;
				std::snprintf(t, sizeof(t), own ? "%s ONLY  -  turn a knob  -  click here = done" : "%s ONLY  -  turn a knob: this step alone has it  -  click here = done", who);
				editor_detail::fit(vg, Vec(w / 2.f, by + kBarH / 2.f + 0.5f), t, w - 4.f, core::kEditFontSmall, core::kEditFontMin, cfg.bg);
				if (own) {  // back to what the other steps play
					editor_detail::box(vg, w + 1.f, by + 1.f, kUnlockW - 2.f, kBarH - 2.f, cfg.bg, 2.f);
					std::snprintf(t, sizeof(t), "REMOVE ITS %d", own);
					editor_detail::fit(vg, Vec(w + kUnlockW / 2.f, by + kBarH / 2.f + 0.5f), t, kUnlockW - 6.f, core::kEditFontSmall, core::kEditFontMin, cfg.lockInk);
				}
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
			// (lot 25) One page a row, one row shown: the views and the buttons of a tab are pages here too, so the title
			// counts as the tab and the arrows do (it said 1/3 under a tab that said 1/4).
			if (sec.kind != core::EP_COREFX && placed.scrolls() && placed.rowsShown == 1
			    && static_cast<int>((box.size.x + cfg.metrics.gapX) / (core::kEditCols * cfg.metrics.cellW + cfg.metrics.gapX)) < 2) {
				char* last = std::strrchr(t, ' ');
				if (last && std::strchr(last, '/'))
					std::snprintf(last, sizeof(t) - (last - t), " %d/%d", placed.scroll + 1, placed.rows);
			}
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
			if (same(session::sceneTag(sceneOf(i)), word)) {
				const math::Rect r(Vec(x0 + i * pitch, 0.f), Vec(pitch - 1.f, box.size.y));
				out = math::Rect(getAbsoluteOffset(r.pos), r.size.mult(getAbsoluteZoom()));
				return true;
			}
		return false;
	}
	appcore::Tip hoverTip;
	void onHover(const HoverEvent& e) override {
		const int i = at(e.pos);
		hoverTip.say(i < 0 ? "" : string::f("Scene %s\nclick = there at the next bar, Shift + click = now\nhold = keep what plays there, right click = the rest", session::sceneTag(sceneOf(i))));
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
	int first = -1;  // the scene of the first cell; -1 = that of the page shown (patterns32)
	int sceneOf(int i) const { return first >= 0 ? first + i : session::buttonPattern(i); }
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
		i = sceneOf(i);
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
    "a switch: click a position; a list: click = its menu. Right click = a value typed, the default, what moves it (LFO, pressure, RACK LFO, KICK), then \"With a cable\": the jacks MOD 1-4 and CV OUT. "
    "A control a MOD jack moves shows the arc of what it plays at (~); one a step locks goes there, in yellow, while that step plays. The drawings are set too: drag the points of an envelope, the corner of "
    "the filter (cutoff, resonance), the crest of the LFO (rate, depth). The row of buttons = the Push's buttons (Undo, Redo, New...). "
    "Each change is an entry of the machine's Undo (a drag = one), shown on the Push. "
    "LIVE (before SOURCE) = the eight encoders of Note, big, to play: turn them as the others; right click = what each one turns; "
    "the menu of any cell: Put on LIVE 1-8.";

}  // namespace facade
