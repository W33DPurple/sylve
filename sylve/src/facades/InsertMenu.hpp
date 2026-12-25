#pragma once
// The insert on a panel (core/Insert.hpp): the same on every machine. The name
// of the effect chosen ("INSERT: VIBE", "INSERT --"); a click = the menu of
// the effects, family -> effect, "None" first. The menu only asks
// (core::Insert::askEffect, an atomic): the machine takes the ask on the
// audio thread, with its entry of Undo.
//
//   facade::addInsert(widget, insert, center, ink);
//
// The label is also where the Space Echo is made when it is chosen (16 MB of
// tape, core::Insert::serviceUi): its step() runs on the UI thread at each
// frame. `insert` is null in the module browser: the label is drawn, without
// a menu.
#include "Facade.hpp"
#include "../core/Insert.hpp"

namespace facade {

/// (2026-11-23, lot v2 moteurs) The catalogue in a menu, family after family as
/// encoder 1 walks it (core::insertWalk): `current()` the effect ticked, `pick(f)`
/// what a click does.
inline void insertMenuWith(ui::Menu* menu, const char* head, std::function<int()> current, std::function<void(int)> pick) {
	menu->addChild(createMenuLabel(head));
	menu->addChild(createCheckMenuItem("None", "", [current]() { return current() == core::IFX_NONE; },
	                                   [pick]() { pick(core::IFX_NONE); }));
	for (int s = 1; s < core::ISH_COUNT; s++) {  // (2026-12-24, familles) the shelves
		std::string right;
		const int here = current();
		if (here > 0 && here < core::IFX_COUNT && core::insertShelfOf(here) == s)
			right = core::insertSpec(here).name;
		menu->addChild(createSubmenuItem(core::kInsertShelfNames[s], right, [s, current, pick](ui::Menu* sub) {
			for (int w = 1; w < core::IFX_COUNT; w++) {
				const int f = core::insertWalk().order[w];
				if (core::insertShelfOf(f) != s)
					continue;
				sub->addChild(createCheckMenuItem(core::insertSpec(f).longName, "", [current, f]() { return current() == f; },
				                                  [pick, f]() { pick(f); }));
			}
		}));
	}
}
inline void insertMenu(ui::Menu* menu, core::Insert* ins) {
	if (!ins)
		return;
	insertMenuWith(menu, "INSERT: the effect on the machine's sound", [ins]() { return ins->shownFx.load(std::memory_order_relaxed); },
	               [ins](int f) { ins->askEffect(f); });
	// (v2) SLOT B: chosen on the editor's INSERT page (SLOT = B), or on the Push
	if (ins->shown.fx2.load(std::memory_order_relaxed) != core::IFX_NONE)
		menu->addChild(createMenuLabel(std::string("Slot B: ") + core::insertSpec(ins->shown.fx2.load(std::memory_order_relaxed)).longName));
}

struct InsertLabel : widget::OpaqueWidget {
	core::Insert* ins = nullptr;
	const char* prefix = "INSERT";  // CANOPEE: "UP INSERT", "LO INSERT" (one a layer)
	NVGcolor ink = nvgRGB(0xEE, 0xE0, 0xC8);

	// (2026-11-20, perf GPU) painted into a framebuffer, again only when its
	// effect or its look changes (a text drawn at every frame before).
	FbCache cache{0.f, 4.f};
	void step() override {
		if (ins)
			ins->serviceUi();
		core::PaintSig g;
		g.addInt(ins ? ins->shownFx.load(std::memory_order_relaxed) : core::IFX_NONE);
		g.addInt(ins ? ins->shown.fx2.load(std::memory_order_relaxed) : core::IFX_NONE);  // (v2)
		g.addText(prefix);
		g.addBytes(&ink, sizeof(ink));
		g.addFloat(box.size.x), g.addFloat(box.size.y);
		addLookSig(g);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		int f = ins ? ins->shownFx.load(std::memory_order_relaxed) : core::IFX_NONE;
		char buf[32];
		int f2 = ins ? ins->shown.fx2.load(std::memory_order_relaxed) : core::IFX_NONE;  // (v2) SLOT B
		if (f2 > core::IFX_NONE && f2 < core::IFX_COUNT)
			std::snprintf(buf, sizeof(buf), "%s: %s+%s", prefix, f == core::IFX_NONE ? "--" : core::insertSpec(f).name, core::insertSpec(f2).name);
		else if (f == core::IFX_NONE)
			std::snprintf(buf, sizeof(buf), "%s --", prefix);
		else
			std::snprintf(buf, sizeof(buf), "%s: %s", prefix, core::insertSpec(f).name);
		// (2026-11-19, fix5 panneaux) "none" in the panel's own ink, faint (a fixed
		// brown before, on the blue, green and violet panels too)
		NVGcolor in = look::styled() ? look::chrome().labelInk : ink;  // (CERNES) the panel's ink and size
		NVGcolor faint = in;
		faint.a *= 0.5f;
		text(args.vg, Vec(box.size.x / 2, box.size.y / 2), buf, look::styled() ? look::chrome().labelSize : 8.f, f == core::IFX_NONE ? faint : in);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && (e.button == GLFW_MOUSE_BUTTON_RIGHT || e.button == GLFW_MOUSE_BUTTON_LEFT) && ins) {
			ui::Menu* menu = createMenu();
			insertMenu(menu, ins);
			e.consume(this);
		}
	}
};

inline InsertLabel* addInsert(ModuleWidget* w, core::Insert* ins, Vec center, NVGcolor ink, float width = 80.f) {
	InsertLabel* l = new InsertLabel;
	l->ins = ins;
	l->ink = ink;
	l->box.size = Vec(width, 12.f);
	l->box.pos = center.minus(l->box.size.div(2.f));
	w->addChild(l);
	return l;
}

}  // namespace facade
