#pragma once
// The assignable jacks on a panel (core/ModIn.hpp): the same on the seven
// machines. A MOD jack or a CV OUT jack with a right-click menu (tab ->
// control, in the order and with the names of the Push, "None" first), and its
// label under it ("A:CUTOFF", "PITCH", "--"), which opens the same menu on a
// click. The menu only asks (core::ModIn::askSet, an atomic): the machine
// takes the ask on the audio thread, with its entry of Undo.
//
//   facade::addModIn(widget, module, Module::MOD_INPUT + i, mod, &table, i, jackPos, labelPos, ink);
//   facade::addCvOut(widget, module, Module::CVOUT_OUTPUT + o, mod, &table, o, jackPos, labelPos, ink);
//
// `mod` is null in the module browser (no module): the jacks and labels are
// drawn, without menus.
#include "Facade.hpp"
#include "../core/ModIn.hpp"

#include <cstring>
#include <string>

namespace facade {

/// The menu of slot `slot`: 0..3 = MOD 1-4 (what it modulates), 4..5 = CV OUT
/// 1-2 (what it gives).
inline void modMenu(ui::Menu* menu, core::ModIn* mod, const core::ModTable* table, int slot) {
	if (!mod || !table || slot < 0 || slot >= core::kModSlots)
		return;
	bool out = slot >= core::kModIns;
	int o = slot - core::kModIns;
	auto current = [mod, slot, out, o]() {
		return out ? mod->shownSource[o].load(std::memory_order_relaxed) : mod->shownTarget[slot].load(std::memory_order_relaxed);
	};
	char buf[48];
	core::ModIn::slotName(slot, buf, sizeof(buf));
	menu->addChild(createMenuLabel(std::string(out ? "CV " : "") + buf + (out ? ": what it gives" : ": what it modulates")));
	if (!out) {
		menu->addChild(createCheckMenuItem("None", "", [current]() { return current() < 0; }, [mod, slot]() { mod->askSet(slot, -1); }));
	}
	else {
		// OFF, LFO, ENERGY, MORPH, then the machine's own sources.
		for (int s = 0; s < core::CVS_COMMON + table->naturalCount; s++) {
			if (!table->sourceValid(s))
				continue;
			table->sourceName(s, buf, sizeof(buf));
			menu->addChild(createCheckMenuItem(s == core::CVS_OFF ? "Off" : buf, "", [current, s]() { return current() == s; },
			                                   [mod, slot, s]() { mod->askSet(slot, s); }));
		}
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("A control, as it plays:"));
	}
	// Tab -> control, the tabs in their order.
	for (int tab = 0; tab < core::TAB_COUNT; tab++) {
		int first = -1, here = -1;
		for (int i = 0; i < table->count; i++)
			if (table->t[i].tab == tab) {
				if (first < 0)
					first = i;
				int value = out ? table->sourceOfTarget(i) : i;
				if (value == current())
					here = i;
			}
		if (first < 0)
			continue;
		char name[16], right[24] = "";
		table->tabName(tab, name, sizeof(name));
		if (here >= 0)
			table->label(here, right, sizeof(right));
		menu->addChild(createSubmenuItem(name, right, [mod, table, slot, out, tab, current](ui::Menu* sub) {
			// The controls of `tab` whose element is `prefix` (nullptr: all).
			auto items = [mod, table, slot, out, tab, current](ui::Menu* m, const char* prefix) {
				for (int i = 0; i < table->count; i++) {
					if (table->t[i].tab != tab || (prefix && std::strcmp(table->t[i].prefix, prefix)))
						continue;
					char lb[24];
					table->label(i, lb, sizeof(lb));
					int value = out ? table->sourceOfTarget(i) : i;
					m->addChild(createCheckMenuItem(lb, "", [current, value]() { return current() == value; },
					                                [mod, slot, value]() { mod->askSet(slot, value); }));
				}
			};
			// Many elements (three or more, FORET: the track chosen, then
			// tracks 1-8): one submenu an element, the machine's own first.
			int n = 0, firstOf[core::kModTargetsMax];
			int groups = 0;
			for (int i = 0; i < table->count; i++) {
				if (table->t[i].tab != tab)
					continue;
				n++;
				bool seen = false;
				for (int g = 0; g < groups && !seen; g++)
					seen = !std::strcmp(table->t[firstOf[g]].prefix, table->t[i].prefix);
				if (!seen)
					firstOf[groups++] = i;
			}
			int named = 0;
			for (int g = 0; g < groups; g++)
				named += table->t[firstOf[g]].prefix[0] != 0;
			if (named < 3 || n <= 16) {  // RACINE's A and B stay one list
				items(sub, nullptr);
				return;
			}
			items(sub, "");
			for (int g = 0; g < groups; g++) {
				const char* pre = table->t[firstOf[g]].prefix;
				if (!pre[0])
					continue;
				std::string title = std::string(pre) + ":";
				int here = -1;
				for (int i = 0; i < table->count; i++)
					if (table->t[i].tab == tab && !std::strcmp(table->t[i].prefix, pre) && (out ? table->sourceOfTarget(i) : i) == current())
						here = i;
				char right[24] = "";
				if (here >= 0)
					table->label(here, right, sizeof(right));
				else if (pre[0] == '*')
					std::snprintf(right, sizeof(right), "the one selected");
				std::string p(pre);
				sub->addChild(createSubmenuItem(title, right, [items, p](ui::Menu* m) { items(m, p.c_str()); }));
			}
		}));
	}
}

/// A jack with the menu of its slot after Rack's own (right click).
template <class TBase = PJ301MPort>
struct ModJack : TBase {
	core::ModIn* mod = nullptr;
	const core::ModTable* table = nullptr;
	int slot = 0;
	void appendContextMenu(ui::Menu* menu) override {
		if (!mod)
			return;
		menu->addChild(new MenuSeparator);
		modMenu(menu, mod, table, slot);
	}
};

/// The label under a jack: what it modulates / gives ("A:CUTOFF", "--"); a
/// click opens the menu.
struct ModLabel : widget::OpaqueWidget {
	core::ModIn* mod = nullptr;
	const core::ModTable* table = nullptr;
	int slot = 0;
	NVGcolor ink = nvgRGB(0xEE, 0xE0, 0xC8);
	NVGcolor dimInk = nvgRGBA(0, 0, 0, 0);  // (2026-11-19, fix5 panneaux) clear = the ink, faint (a fixed brown before)
	// (2026-11-20, perf GPU) painted into a framebuffer, again only when its word
	// or its look changes (a text drawn at every frame before).
	FbCache cache{0.f, 4.f};

	void step() override {
		char buf[24];
		bool set = word(buf, sizeof(buf));
		core::PaintSig g;
		g.addText(buf), g.addBool(set);
		g.addBytes(&ink, sizeof(ink)), g.addBytes(&dimInk, sizeof(dimInk));
		g.addFloat(box.size.x), g.addFloat(box.size.y);
		addLookSig(g);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	/// What it reads: its word, and whether something is set.
	bool word(char* buf, size_t n) const {
		std::snprintf(buf, n, "--");
		bool set = false;
		if (mod && table) {
			if (slot >= core::kModIns) {
				int s = mod->shownSource[slot - core::kModIns].load(std::memory_order_relaxed);
				table->sourceName(s, buf, n);
				set = s != core::CVS_OFF;
			}
			else {
				int i = mod->shownTarget[slot].load(std::memory_order_relaxed);
				table->label(i, buf, n);
				set = i >= 0;
			}
		}
		return set;
	}
	void paint(const DrawArgs& args) {
		char buf[24] = "--";
		bool set = false;
		if (mod && table) {
			if (slot >= core::kModIns) {
				int s = mod->shownSource[slot - core::kModIns].load(std::memory_order_relaxed);
				table->sourceName(s, buf, sizeof(buf));
				set = s != core::CVS_OFF;
			}
			else {
				int i = mod->shownTarget[slot].load(std::memory_order_relaxed);
				table->label(i, buf, sizeof(buf));
				set = i >= 0;
			}
		}
		// (CERNES) a CERNES panel gives its inks and its size (look::chrome())
		NVGcolor in = look::styled() ? look::chrome().labelInk : ink;
		NVGcolor dim = look::styled() ? look::chrome().labelDim : dimInk;
		NVGcolor faint = in;
		faint.a *= 0.5f;
		text(args.vg, Vec(box.size.x / 2, box.size.y / 2), buf, look::styled() ? look::chrome().labelSize : 7.5f, set ? in : (dim.a > 0.f ? dim : faint));  // (REANALYSE4 panneaux) 7 before
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && (e.button == GLFW_MOUSE_BUTTON_RIGHT || e.button == GLFW_MOUSE_BUTTON_LEFT) && mod) {
			ui::Menu* menu = createMenu();
			modMenu(menu, mod, table, slot);
			e.consume(this);
		}
	}
};

inline ModLabel* addModLabel(ModuleWidget* w, core::ModIn* mod, const core::ModTable* table, int slot, Vec center, NVGcolor ink) {
	ModLabel* l = new ModLabel;
	l->mod = mod;
	l->table = table;
	l->slot = slot;
	l->ink = ink;
	l->box.size = Vec(64.f, 11.f);
	l->box.pos = center.minus(l->box.size.div(2.f));
	w->addChild(l);
	return l;
}

/// MOD jack `slot` (0..3): the input `inputId`, its menu, its label at `labelCenter`.
inline void addModIn(ModuleWidget* w, Module* module, int inputId, core::ModIn* mod, const core::ModTable* table, int slot, Vec pos,
                     Vec labelCenter, NVGcolor ink) {
	ModJack<>* j = createInputCentered<ModJack<>>(pos, module, inputId);
	j->mod = mod;
	j->table = table;
	j->slot = slot;
	w->addInput(j);
	addModLabel(w, mod, table, slot, labelCenter, ink);
}

/// CV OUT `o` (0..1): the output `outputId`, its menu, its label.
inline void addCvOut(ModuleWidget* w, Module* module, int outputId, core::ModIn* mod, const core::ModTable* table, int o, Vec pos,
                     Vec labelCenter, NVGcolor ink) {
	ModJack<>* j = createOutputCentered<ModJack<>>(pos, module, outputId);
	j->mod = mod;
	j->table = table;
	j->slot = core::kModIns + o;
	w->addOutput(j);
	addModLabel(w, mod, table, core::kModIns + o, labelCenter, ink);
}

// --- MOD by gesture (2026-11-05): the routes in the patch, the knob's menu ---------------
/// "modRoutes": [{"target": key, "source": "LFO"|"PRESS", "amount": -1..1}], the
/// free routes left out. By key: a later version whose ids moved still finds them.
inline void modRoutesToJson(json_t* root, const core::ModIn& mod, const core::ModTable& table) {
	json_t* arr = json_array();
	for (int r = 0; r < core::kModRoutes; r++) {
		const char* key = mod.routeKey(r, table);
		if (!key[0])
			continue;
		json_t* m = json_object();
		json_object_set_new(m, "target", json_string(key));
		json_object_set_new(m, "source", json_string(core::ModIn::routeSourceKey(mod.a.route[r].source)));
		json_object_set_new(m, "amount", json_real(mod.a.route[r].amount));
		if (mod.a.route[r].curve != core::RC_LIN)  // (corr flux F17) absent = LIN
			json_object_set_new(m, "curve", json_string(core::kRouteCurveNames[mod.a.route[r].curve < core::kRouteCurves ? mod.a.route[r].curve : 0]));
		if (mod.a.route[r].off)
			json_object_set_new(m, "off", json_true());
		json_array_append_new(arr, m);
	}
	json_object_set_new(root, "modRoutes", arr);
}
/// Absent (an older patch): no route, as before.
inline void modRoutesFromJson(json_t* root, core::ModIn& mod, const core::ModTable& table) {
	mod.a.clearRoutes();
	json_t* arr = json_object_get(root, "modRoutes");
	int n = arr ? static_cast<int>(json_array_size(arr)) : 0;
	for (int r = 0, k = 0; r < n && k < core::kModRoutes; r++) {
		json_t* m = json_array_get(arr, r);
		json_t* key = json_object_get(m, "target");
		json_t* src = json_object_get(m, "source");
		json_t* amt = json_object_get(m, "amount");
		if (!json_is_string(key) || !amt)
			continue;
		mod.setRouteKey(k, table, json_string_value(key), json_is_string(src) ? json_string_value(src) : "LFO", static_cast<float>(json_number_value(amt)));
		json_t* cu = json_object_get(m, "curve");  // (corr flux F17) absent: LIN
		mod.setRouteCurveKey(k, json_is_string(cu) ? json_string_value(cu) : nullptr);
		mod.a.route[k].off = json_is_true(json_object_get(m, "off"));
		if (mod.a.route[k].target >= 0)
			k++;
	}
}
/// (2026-11-13, ultime) "LFO +50 %, KICK -25 %": the routes on setting
/// `target` by the names of their sources (kModSourceNamesAll), "" = none.
inline std::string modRoutesText(const core::ModIn* mod, int target) {
	std::string t;
	if (!mod || target < 0)
		return t;
	for (int src = 0; src < core::kModSourcesAll; src++) {
		float now = mod->shownRoute(target, src);
		if (now == 0.f)
			continue;
		char a[16];
		core::ModIn::amountText(now, a, sizeof(a));
		if (!t.empty())
			t += ", ";
		t += std::string(core::kModSourceNamesAll[src]) + " " + a;
	}
	return t;
}
/// The menu of a setting (index `target` of the table) on the panel:
/// "Modulate by LFO", "Modulate by pressure" and (2026-11-13, ultime) the
/// rack's two sources, "Modulate by RACK LFO" (set in Push Core's menu) and
/// "Modulate by KICK" (FORET's kick followed), each a list of amounts. The
/// routes already there are named first.
inline void modRouteMenu(ui::Menu* menu, core::ModIn* mod, int target) {
	if (!mod || target < 0)
		return;
	std::string routes = modRoutesText(mod, target);
	if (!routes.empty())
		menu->addChild(createMenuLabel("Modulated by " + routes));
	static const int kAmounts[] = {100, 50, 25, 10, -10, -25, -50, -100};
	static const char* const kTitles[core::kModSourcesAll] = {"Modulate by LFO", "Modulate by pressure", "Modulate by RACK LFO",
	                                                          "Modulate by KICK"};
	for (int src = 0; src < core::kModSourcesAll; src++) {
		float now = mod->shownRoute(target, src);
		char right[16] = "";
		if (now != 0.f)
			core::ModIn::amountText(now, right, sizeof(right));
		menu->addChild(createSubmenuItem(kTitles[src], right, [mod, target, src](ui::Menu* sub) {
			sub->addChild(createCheckMenuItem("Off", "", [mod, target, src]() { return mod->shownRoute(target, src) == 0.f; },
			                                  [mod, target, src]() { mod->askRoute(target, src, 0); }));
			for (int a : kAmounts) {
				char name[12];
				std::snprintf(name, sizeof(name), "%+d %%", a);
				sub->addChild(createCheckMenuItem(name, "", [mod, target, src, a]() { return std::lround(mod->shownRoute(target, src) * 100.f) == a; },
				                                  [mod, target, src, a]() { mod->askRoute(target, src, a); }));
			}
		}));
	}
}

/// For "How to play": the same words on every machine.
constexpr const char* kModHelp =
    "MOD 1-4: a CV added to the control you choose (right-click the jack or its label: tab > control, or at the Push "
    "Device > MOD > CV IN: encoders 1-4 the target, 5-8 the amount, pads 1-4 of the top row = LEARN then turn any control). "
    "+5 V at +100 % = the whole travel; the knob does not move, the display shows the value as it plays (~). "
    "CV OUT 1-2: LFO, ENERGY, MORPH, an envelope, the pitch, the gate... or any control (Device > MOD > CV OUT). "
    "Saved with the patch, not in the scenes; Undo takes a change of target back. "
    "MOD (Add Track) held + turn any control = that control modulated by the LFO (the amount = how far you turn, both ways); "
    "+ a pad held = by the pressure; + Delete = removed; Shift + MOD = the LFO page. Right-click a control: Modulate by LFO / pressure "
    "/ RACK LFO / KICK (the rack's LFO, set in Push Core's menu, and FORET's kick followed).";

}  // namespace facade
