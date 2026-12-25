#pragma once
// (2026-11-05) wave 3, zone MIX: what Push Core saves and shows with the mouse
// of the rack macros (core/RackMacro.hpp) and the cue (core/Cue.hpp): the
// patch ("macros", "cue"; absent = none, nothing cued: the patch of before)
// and the items of Core's right-click menu. UI thread; the macros are changed
// through MacroAsk (Core's audio thread takes them with their Undo).
#include "../plugin.hpp"
#include "BankMenu.hpp"
#include "Cue.hpp"
#include "RackMacro.hpp"

#include <functional>
#include <string>

namespace rackmix {

inline json_t* macrosToJson(const core::MacroSet& s) {
	json_t* arr = json_array();
	for (const core::Macro& m : s.m) {
		json_t* o = json_object();
		json_object_set_new(o, "name", json_string(m.name));
		json_object_set_new(o, "value", json_real(m.value));
		json_t* ts = json_array();
		for (const core::MacroTarget& t : m.t) {
			if (!t.used())
				continue;
			json_t* x = json_object();
			json_object_set_new(x, "module", json_integer(t.module));
			json_object_set_new(x, "target", json_integer(t.target));
			json_object_set_new(x, "kind", json_integer(t.kind));
			json_object_set_new(x, "base", json_real(t.base));
			json_object_set_new(x, "depth", json_real(t.depth));
			json_object_set_new(x, "who", json_string(t.who));
			json_object_set_new(x, "name", json_string(t.name));
			json_object_set_new(x, "range", json_integer(t.range));  // (2026-11-13, r1)
			if (t.range && t.lmax > 0.f)  // (2026-11-14, r2 B3) the control's maximum when learnt
				json_object_set_new(x, "max", json_real(t.lmax));
			json_array_append_new(ts, x);
		}
		json_object_set_new(o, "targets", ts);
		json_array_append_new(arr, o);
	}
	return arr;
}
/// Absent (a patch of before): eight empty macros.
inline void macrosFromJson(json_t* arr, core::MacroSet& s) {
	s = core::MacroSet();
	for (int n = 0; n < core::kRackMacros; n++) {
		json_t* o = json_is_array(arr) ? json_array_get(arr, n) : nullptr;
		if (!json_is_object(o))
			continue;
		core::Macro& m = s.m[n];
		if (json_t* v = json_object_get(o, "name"))
			s.rename(n, json_string_value(v));
		if (json_t* v = json_object_get(o, "value"))
			m.value = core::macroClamp01(static_cast<float>(json_number_value(v)));
		json_t* ts = json_object_get(o, "targets");
		size_t k = 0, at = 0;
		json_t* x;
		json_array_foreach(ts, k, x) {
			if (at >= static_cast<size_t>(core::kMacroTargets))
				break;
			core::MacroTarget t;
			t.module = static_cast<int64_t>(json_integer_value(json_object_get(x, "module")));
			t.target = static_cast<int32_t>(json_integer_value(json_object_get(x, "target")));
			t.kind = json_integer_value(json_object_get(x, "kind")) == core::MK_PARAM ? core::MK_PARAM : core::MK_AUTO;
			t.base = static_cast<float>(json_number_value(json_object_get(x, "base")));
			float d = static_cast<float>(json_number_value(json_object_get(x, "depth")));
			t.depth = d < -1.f ? -1.f : (d > 1.f ? 1.f : d);
			const char* w = json_string_value(json_object_get(x, "who"));
			const char* nm = json_string_value(json_object_get(x, "name"));
			std::snprintf(t.who, sizeof(t.who), "%s", w ? w : "");
			std::snprintf(t.name, sizeof(t.name), "%s", nm ? nm : "");
			// (2026-11-13, r1) Absent: learnt before 13/11, over the ranges of then.
			json_t* rg = json_object_get(x, "range");
			t.range = rg && json_integer_value(rg) == 1 ? 1 : 0;
			// (2026-11-14, r2 B3) Absent (before r2): unknown, today's range (as before).
			json_t* mx = json_object_get(x, "max");
			t.lmax = t.range && json_is_number(mx) && json_number_value(mx) > 0.0 ? static_cast<float>(json_number_value(mx)) : -1.f;
			if (t.used())
				m.t[at++] = t;
		}
	}
}

inline json_t* cueToJson(const core::CueSet& c) {
	json_t* o = json_object();
	json_object_set_new(o, "level", json_real(c.level));
	json_object_set_new(o, "blend", json_real(c.blend));
	json_object_set_new(o, "metro", json_boolean(c.metro > 0.5f));
	json_t* on = json_array();
	for (uint8_t x : c.on)
		json_array_append_new(on, json_boolean(x != 0));
	json_object_set_new(o, "on", on);
	return o;
}
/// Absent (a patch of before): nothing cued, the defaults.
inline void cueFromJson(json_t* o, core::CueSet& c) {
	c = core::CueSet();
	if (!json_is_object(o))
		return;
	if (json_t* v = json_object_get(o, "level"))
		c.level = math::clamp(static_cast<float>(json_number_value(v)), 0.f, 1.f);
	if (json_t* v = json_object_get(o, "blend"))
		c.blend = math::clamp(static_cast<float>(json_number_value(v)), 0.f, 1.f);
	c.metro = json_is_true(json_object_get(o, "metro")) ? 1.f : 0.f;
	json_t* on = json_object_get(o, "on");
	for (int i = 0; i < core::kCueChannels; i++)
		c.on[i] = json_is_true(json_array_get(on, i)) ? 1 : 0;
}

using Ask = std::function<void(const core::MacroAsk&)>;

/// "Rack macros" of Core's menu: each macro, its value, its controls (range,
/// remove), learn with the mouse, rename, clear.
inline void macroMenu(ui::Menu* menu, const core::MacroSet& set, Ask ask, std::atomic<int>* mouseLearn,
                      std::function<void()> armMouse) {
	menu->addChild(createMenuLabel("Session > Device (rack) > Device = the RACK MACRO page"));
	const core::MacroSet* sp = &set;  // Core's: the menu reads it as it is now
	for (int n = 0; n < core::kRackMacros; n++) {
		char label[48], name[16];
		set.label(n, name, sizeof(name));
		std::snprintf(label, sizeof(label), "%d  %s  (%d)", n + 1, name, set.m[n].count());
		menu->addChild(createSubmenuItem(label, "", [=](ui::Menu* sub) {
			sub->addChild(createCheckMenuItem("Learn with the mouse: touch one knob of a machine", "",
				[=]() { return mouseLearn->load() == n; },
				[=]() {
					if (mouseLearn->load() == n)
						mouseLearn->store(-1);
					else {
						armMouse();
						mouseLearn->store(n);
					}
				}));
			sub->addChild(createSubmenuItem("Value", "", [=](ui::Menu* vm) {
				for (int p : {0, 25, 50, 75, 100})
					vm->addChild(createMenuItem(string::f("%d %%", p), "", [=]() {
						core::MacroAsk a;
						a.op = core::MacroAsk::VALUE;
						a.macro = static_cast<int8_t>(n);
						a.v = p / 100.f;
						ask(a);
					}));
			}));
			sub->addChild(new ui::MenuSeparator);
			for (int i = 0; i < core::kMacroTargets; i++) {
				const core::MacroTarget& t = sp->m[n].t[i];
				if (!t.used())
					continue;
				char line[48];
				core::MacroSet::targetText(t, line, sizeof(line));
				sub->addChild(createSubmenuItem(line, "", [=](ui::Menu* tm) {
					for (int p : {-100, -50, -25, 25, 50, 100})
						tm->addChild(createMenuItem(string::f("Range %+d %%", p), "", [=]() {
							core::MacroAsk a;
							a.op = core::MacroAsk::DEPTH;
							a.macro = static_cast<int8_t>(n);
							a.index = static_cast<int8_t>(i);
							a.v = p / 100.f;
							ask(a);
						}));
					tm->addChild(createMenuItem("Remove from the macro", "", [=]() {
						core::MacroAsk a;
						a.op = core::MacroAsk::REMOVE;
						a.macro = static_cast<int8_t>(n);
						a.index = static_cast<int8_t>(i);
						ask(a);
					}));
				}));
			}
			if (sp->m[n].count() == 0)
				sub->addChild(createMenuLabel("No control yet"));
			sub->addChild(new ui::MenuSeparator);
			sub->addChild(createSubmenuItem("Rename", "", [=](ui::Menu* rm) {
				bankmenu::NameField* f = bankmenu::addField(rm, sp->m[n].name);
				f->done = [=](const std::string& text) {
					core::MacroAsk a;
					a.op = core::MacroAsk::RENAME;
					a.macro = static_cast<int8_t>(n);
					std::snprintf(a.name, sizeof(a.name), "%s", text.c_str());
					ask(a);
					return std::string();
				};
			}));
			sub->addChild(createMenuItem("Clear its controls", "", [=]() {
				core::MacroAsk a;
				a.op = core::MacroAsk::CLEAR;
				a.macro = static_cast<int8_t>(n);
				ask(a);
			}));
		}));
	}
}

/// "Cue (headphones)": the channels cued, CUE LEVEL, CUE MIX, the click.
/// `names[i]`: the machine of channel i ("" = none). Plain values: written
/// here as the menu's other settings are (Core reads them at each sample).
inline void cueMenu(ui::Menu* menu, core::CueSet* cue, const std::string* names) {
	menu->addChild(createMenuLabel("CUE L/R outputs   Push: Shift + Solo + a machine's button"));
	for (int i = 0; i < core::kCueChannels; i++)
		menu->addChild(createBoolMenuItem(string::f("Ch %d %s", i + 1, names[i].c_str()), "",
			[=]() { return cue->on[i] != 0; },
			[=](bool v) { cue->on[i] = v ? 1 : 0; }));
	menu->addChild(createIndexSubmenuItem("Cue level", {"-inf", "-12 dB", "-6 dB", "-3 dB", "0 dB"},
		[=]() {
			float l = cue->level;
			return l < 0.13f ? 0 : l < 0.6f ? 1 : l < 0.78f ? 2 : l < 0.92f ? 3 : 4;
		},
		[=](int v) {
			static const float kLv[5] = {0.f, 0.501f, 0.708f, 0.841f, 1.f};
			cue->level = kLv[v];
		}));
	menu->addChild(createIndexSubmenuItem("Cue mix", {"Cue alone", "75 / 25", "50 / 50", "25 / 75", "Main alone"},
		[=]() { return math::clamp(static_cast<int>(std::lround(cue->blend * 4.f)), 0, 4); },
		[=](int v) { cue->blend = v / 4.f; }));
	menu->addChild(createBoolMenuItem("Metronome in the cue", "",
		[=]() { return cue->metro > 0.5f; },
		[=](bool v) { cue->metro = v ? 1.f : 0.f; }));
}

}  // namespace rackmix
