#pragma once
// The LIVE page on the Rack side (core/Live.hpp, the charter § 11): the same
// on the seven machines.
//
//   * the module's right-click menu: "LIVE" > the eight encoders of Note, each
//     showing what it turns now ("1  Cutoff", "3  A:Reso"); an encoder >
//     "Default (its own)" or tab > control (the elements in submenus, as the
//     MOD jacks' menu). The menu only asks (core::Live::askSet, an atomic): the
//     machine takes the ask on the audio thread, with its entry of Undo.
//       facade::addLiveMenu(menu, &surface->live, &table, module);
//   * the patch: "live" = [key | null] x 8, null = the encoder's own; x 16
//     when page 2 (LIVE 9-16, core/Live.hpp, 2026-11-03) holds something of
//     the player's (null there = its default).
//       json_object_set_new(rootJ, "live", facade::liveToJson(live, table));
//       facade::liveFromJson(json_object_get(rootJ, "live"), live, table);
//
// For the panel's editor (facades/Editor.hpp, to come): a LIVE tab reads the
// eight encoders from the module (Instrument::liveShown: names, values,
// targets, double-buffered, any thread) and the keys from
// core::Live::shownTarget + the table; it asks with core::Live::askSet.
#include "Facade.hpp"
#include "../core/Instrument.hpp"
#include "../core/Live.hpp"

#include <cstring>
#include <string>
#include <vector>

namespace facade {

inline json_t* liveToJson(const core::Live& live, const core::ModTable& table) {
	json_t* a = json_array();
	int n = live.a.anyPage2() ? core::kLiveAll : core::kLiveSlots;  // a patch of before: 8, as ever
	for (int s = 0; s < n; s++) {
		const char* key = live.targetKey(s, table);
		json_array_append_new(a, key[0] ? json_string(key) : json_null());
	}
	return a;
}
/// Absent (a patch from before the LIVE page) = every encoder its own.
inline void liveFromJson(json_t* a, core::Live& live, const core::ModTable& table) {
	live.a.clear();
	live.learning = -1;
	if (!json_is_array(a))
		return;
	for (int s = 0; s < core::kLiveAll && s < static_cast<int>(json_array_size(a)); s++) {
		json_t* k = json_array_get(a, s);
		live.setTargetKey(s, table, json_is_string(k) ? json_string_value(k) : "");
	}
}

/// The menu of LIVE encoder `slot`: Default, then tab -> (element ->) control.
inline void liveSlotMenu(ui::Menu* menu, core::Live* live, const core::ModTable* table, int slot, const std::string& ownName) {
	auto current = [live, slot]() { return live->shownTarget[slot].load(std::memory_order_relaxed); };
	menu->addChild(createCheckMenuItem("Default: " + ownName, "", [current]() { return current() < 0; },
	                                   [live, slot]() { live->askSet(slot, -1); }));
	menu->addChild(new MenuSeparator);
	for (int tab = 0; tab < core::TAB_COUNT; tab++) {
		int first = -1, here = -1;
		for (int i = 0; i < table->count; i++)
			if (table->t[i].tab == tab) {
				if (first < 0)
					first = i;
				if (i == current())
					here = i;
			}
		if (first < 0)
			continue;
		char name[16], right[24] = "";
		table->tabName(tab, name, sizeof(name));
		if (here >= 0)
			table->label(here, right, sizeof(right));
		menu->addChild(createSubmenuItem(name, right, [live, table, slot, tab, current](ui::Menu* sub) {
			auto items = [live, table, slot, tab, current](ui::Menu* m, const char* prefix) {
				for (int i = 0; i < table->count; i++) {
					if (table->t[i].tab != tab || (prefix && std::strcmp(table->t[i].prefix, prefix)))
						continue;
					char lb[24];
					table->label(i, lb, sizeof(lb));
					m->addChild(createCheckMenuItem(lb, "", [current, i]() { return current() == i; },
					                                [live, slot, i]() { live->askSet(slot, i); }));
				}
			};
			// Three elements or more and a long list: one submenu an element,
			// the machine's own first (as the MOD jacks' menu).
			int n = 0, groups = 0, named = 0;
			std::vector<int> firstOf;
			for (int i = 0; i < table->count; i++) {
				if (table->t[i].tab != tab)
					continue;
				n++;
				bool seen = false;
				for (int g = 0; g < groups && !seen; g++)
					seen = !std::strcmp(table->t[firstOf[g]].prefix, table->t[i].prefix);
				if (!seen) {
					firstOf.push_back(i);
					groups++;
				}
			}
			for (int g = 0; g < groups; g++)
				named += table->t[firstOf[g]].prefix[0] != 0;
			if (named < 3 || n <= 16) {
				items(sub, nullptr);
				return;
			}
			items(sub, "");
			for (int g = 0; g < groups; g++) {
				const char* pre = table->t[firstOf[g]].prefix;
				if (!pre[0])
					continue;
				std::string p(pre);
				sub->addChild(createSubmenuItem(p + ":", pre[0] == '*' ? "the one selected" : "", [items, p](ui::Menu* m) { items(m, p.c_str()); }));
			}
		}));
	}
}

/// "LIVE" in the module's right-click menu: the eight encoders of Note.
inline void addLiveMenu(ui::Menu* menu, core::Live* live, const core::ModTable* table, Instrument* module) {
	if (!live || !table || !module)
		return;
	menu->addChild(new MenuSeparator);
	menu->addChild(createSubmenuItem("LIVE (the 8 encoders of Note)", "", [live, table, module](ui::Menu* m) {
		m->addChild(createMenuLabel("At the Push: a finger on an encoder of Note + Device, then turn a control"));
		m->addChild(createMenuLabel("Delete + a finger on the encoder = back to its own"));
		const core::LiveShown::Page& p = module->liveShown.read();
		for (int s = 0; s < core::kLiveAll; s++) {
			if (s == core::kLiveSlots) {
				m->addChild(new MenuSeparator);
				m->addChild(createMenuLabel("Page 2 (Push Core's deck: Shift + Right), no control of their own"));
			}
			int t = live->shownTarget[s].load(std::memory_order_relaxed);
			char right[32];
			if (table->valid(t))
				table->label(t, right, sizeof(right));
			else
				std::snprintf(right, sizeof(right), "%s", p.name[s][0] ? p.name[s] : "--");
			// The encoder's own control: its name as Note shows it when it is not
			// replaced (what the machine published), else "its own".
			std::string own = t < 0 && p.name[s][0] && std::strcmp(p.name[s], "--") ? std::string(p.name[s])
			                                                                          : std::string(s < core::kLiveSlots ? "its own" : "nothing");
			m->addChild(createSubmenuItem(string::f("Encoder %d", s + 1), std::string(right) + (t < 0 ? "" : " *"),
			                              [live, table, s, own](ui::Menu* sub) { liveSlotMenu(sub, live, table, s, own); }));
		}
		m->addChild(createMenuItem("All sixteen back to default", "", [live]() { live->askAll(); }));
	}));
}

/// For "How to play": the same words on every machine.
/// (ergo) The machines with an INIT of the sound edited (Instrument::soundInit).
constexpr const char* kInitHelp =
	"INIT: Delete held + Browse = the sound edited, bare: its engine (or its sample), its level and its notes stay; "
	"filter open, no effect, send, link nor lock that colours it. Undo gives everything back. What still moves it is counted "
	"on the display (\"2 MOD still on\": a MOD jack, P ENV).";
constexpr const char* kLiveHelp =
    "LIVE: the eight encoders of Note are the machine's live page. Each stays what it was until you give it another "
    "control: at the Push, keep a finger on the encoder, press Device and turn any control in any tab (its value does not "
    "move); Delete + a finger on the encoder = back to its own. Or right-click the module > LIVE. Saved with the patch, "
    "not in the scenes; Undo takes it back. Push Core's console (Volume): hold a machine's button = its eight LIVE "
    "encoders and its scenes; MIX again = LIVE 1 of every channel. The Session page: the machine's button = its "
    "eight LIVE encoders without leaving the page, Device = LIVE 1 of each column; a finger keeps its encoder "
    "while another machine is chosen, Shift + a finger held half a second (no turn) pins it. Shift + Right on the "
    "deck = page 2 (LIVE 9-16, set by LEARN: a finger on it + Device, or here).";

}  // namespace facade
