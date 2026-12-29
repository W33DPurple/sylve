#pragma once
// (28/12) The menu of a step (a right click): its own echo, reverb, insert. They were behind "Settings of this
// step only" and a tab: a musician who never saw Sylve did not find them, and the insert went to every step.
#include "../core/Editor.hpp"
#include "../core/Insert.hpp"
#include "InsertMenu.hpp"

namespace facade {

inline void stepFxAsk(core::EditorLink* link, uint8_t op, int step, int ref, float v, int element = 0) {
	static int serial = 0;
	core::EditAsk e;
	e.op = op;
	e.a = static_cast<int16_t>(ref);
	e.b = step;
	e.v = v;
	e.element = static_cast<int8_t>(element);
	e.gesture = core::kEditGestureBase + 0x20000 + (++serial & 0xFFFF);
	link->ask(e);
	link->end(e.gesture);
}

/// "Any setting on this step": what is turned in the editor then goes to this step alone.
inline void stepOnlyMenu(ui::Menu* menu, core::EditorLink* link, int step, int element = -1) {
	const bool now = link->lockStep.load() == step;
	menu->addChild(createMenuItem(now ? "Any setting, this step only: done" : "Any setting, this step only", now ? "" : "then turn a knob", [=]() {
		link->lockStep.store(now ? -1 : step);
		if (!now && element >= 0)
			link->panelElement.store(element);
	}));
}

/// "Echo on this step >": the setting `ref` (0..1) of the step alone.
inline void stepLevelMenu(ui::Menu* menu, const char* name, core::EditorLink* link, int step, int ref) {
	float now = -1.f;
	link->lockOf(ref, now);  // known when the panel edits this step
	menu->addChild(createSubmenuItem(name, now >= 0.f ? string::f("%d %%", static_cast<int>(std::lround(now * 100.f))) : "", [=](ui::Menu* sub) {
		sub->addChild(createMenuItem("As the other steps", "", [=]() { stepFxAsk(link, core::EA_UNLOCK, step, ref, 0.f); }));
		for (int p : {0, 10, 25, 50, 75, 100})
			sub->addChild(createMenuItem(p ? string::f("%d %%", p) : "None", "", [=]() { stepFxAsk(link, core::EA_LOCK, step, ref, p / 100.f); }));
	}));
}

/// "Insert on this step >": the effect of `ins` on this step alone. None yet: one is chosen, the other steps
/// stay dry. One there: how much of it this step takes. `element` the insert's (a track, a layer), `voice` the
/// element the step belongs to where the insert is everyone's (ROSEE).
inline void stepInsertMenu(ui::Menu* menu, core::EditorLink* link, core::Insert* ins, int step, int element = 0, int voice = 0) {
	const int fx = ins ? ins->shownFx.load(std::memory_order_relaxed) : core::IFX_NONE;
	const int effect = core::editInsLock(element, false, -3), dose = core::editInsLock(element, false, -2);
	if (!ins)
		return;
	if (fx == core::IFX_NONE) {
		menu->addChild(createSubmenuItem("Insert on this step", "none", [=](ui::Menu* sub) {
			insertMenuWith(sub, "An effect heard on this step only", []() { return static_cast<int>(core::IFX_NONE); }, [=](int f) {
				if (f != core::IFX_NONE)
					stepFxAsk(link, core::EA_LOCK, step, effect, static_cast<float>(f), voice);
			});
		}));
		return;
	}
	menu->addChild(createSubmenuItem("Insert on this step", core::insertSpec(fx).name, [=](ui::Menu* sub) {
		sub->addChild(createMenuLabel(string::f("%s, how much of it here", core::insertSpec(fx).longName)));
		sub->addChild(createMenuItem("Only on this step", "", [=]() { stepFxAsk(link, core::EA_LOCK, step, effect, static_cast<float>(fx), voice); }));
		sub->addChild(createMenuItem("As the other steps", "", [=]() { stepFxAsk(link, core::EA_UNLOCK, step, dose, 0.f, voice); }));
		for (int p : {0, 25, 50, 75, 100})
			sub->addChild(createMenuItem(p ? string::f("%d %%", p) : "None here", "", [=]() { stepFxAsk(link, core::EA_LOCK, step, dose, p / 100.f, voice); }));
	}));
}

}  // namespace facade
