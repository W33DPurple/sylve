#pragma once
// The steps of one machine into another in the Rack menu (2026-11-04): the
// mouse's way to Duplicate + Clip (core/StepClip.hpp), for every machine with
// a note sequence. facade::appendMenu and InstrumentPanel call it.
//   "Copy steps"                     the steps edited into the clipboard
//   "Paste steps from RACINE (16)"   the clipboard into the steps edited
// The menu only asks (Instrument::stepClipAsk); the machine does it on its
// audio thread, with its Undo, and its display says what was done.
#include "../plugin.hpp"
#include "Instrument.hpp"

namespace stepclipmenu {

inline void appendStepClipMenu(Menu* menu, Instrument* inst) {
	if (!inst || !inst->stepsHas())
		return;
	menu->addChild(new MenuSeparator);
	menu->addChild(createMenuLabel("Steps (Duplicate + Clip)"));
	menu->addChild(createMenuItem("Copy steps", "", [inst]() { inst->stepClipAsk.store(1, std::memory_order_release); }));
	int64_t from = -1;
	int len = 0;
	char name[12] = {};
	bool full = core::stepBoard().peek(from, len, name, sizeof(name));
	if (full) {
		std::string label = string::f("Paste steps from %s (%d)", name, len);
		menu->addChild(createMenuItem(label, from == inst->id ? "its own" : "", [inst]() { inst->stepClipAsk.store(2, std::memory_order_release); }));
	}
	else {
		ui::MenuItem* none = createMenuItem("Paste steps (nothing copied yet)", "");
		none->disabled = true;
		menu->addChild(none);
	}
}

}  // namespace stepclipmenu
