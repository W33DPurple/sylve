#pragma once
// (souris) The whole pattern with the mouse (core/PatternClip.hpp), the same on every machine with steps:
//   PatternButton      "PATTERN v" in the head of the grid of steps: a click = Copy, Paste, Double, Clear;
//   addPatternScenes   the scenes of the panel (facades/Editor.hpp EditorScenes): a right click ends with
//                      the same lines, for the scene clicked.
#include "Editor.hpp"
#include "../core/PatternMenu.hpp"

namespace facade {

struct PatternButton : widget::OpaqueWidget APP_SPOTS {
	Instrument* inst = nullptr;
	NVGcolor ink = nvgRGB(0xEE, 0xE0, 0xC8), frame = nvgRGB(0x8a, 0x6a, 0x50);
	bool over = false;
#ifdef PUSHRACK_APP
	appcore::Tip hoverTip;
	bool spot(const char* word, math::Rect& out) override {
		return same(word, "PATTERN") && place(this, box.zeroPos(), out);
	}
#endif
	void onEnter(const EnterEvent& e) override {
		over = true;
#ifdef PUSHRACK_APP
		hoverTip.say("The whole pattern: copy, paste, double, clear");
#endif
		OpaqueWidget::onEnter(e);
	}
	void onLeave(const LeaveEvent& e) override {
		over = false;
#ifdef PUSHRACK_APP
		hoverTip.say("");
#endif
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && inst && (e.button == GLFW_MOUSE_BUTTON_LEFT || e.button == GLFW_MOUSE_BUTTON_RIGHT)) {
			patternmenu::open(inst);
			e.consume(this);
		}
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			paint(args.vg);
	}
	void draw(const DrawArgs& args) override {
		if (!inst)
			paint(args.vg);  // the browser
	}
	void paint(NVGcontext* vg) {
		const float w = box.size.x, h = box.size.y;
		editor_detail::box(vg, 0.f, 0.f, w, h, nvgRGBA(0x14, 0x10, 0x0C, 0xE6), 3.f);  // some stand on the drawing of the header
		editor_detail::box(vg, 0.f, 0.f, w, h, editor_detail::alpha(frame, over ? 0.45f : 0.2f), 3.f);
		editor_detail::frame(vg, 0.f, 0.f, w, h, editor_detail::alpha(frame, over ? 1.f : 0.75f), 3.f);
		editor_detail::fit(vg, Vec((w - 9.f) / 2.f + 1.f, h / 2.f + 0.5f), "PATTERN", w - 14.f, 10.f, core::kEditFontMin, ink);
		nvgBeginPath(vg);
		nvgMoveTo(vg, w - 10.5f, h / 2.f - 1.5f);
		nvgLineTo(vg, w - 4.5f, h / 2.f - 1.5f);
		nvgLineTo(vg, w - 7.5f, h / 2.f + 2.f);
		nvgClosePath(vg);
		nvgFillColor(vg, ink);
		nvgFill(vg);
	}
};
constexpr float kPatternButtonW = 66.f, kPatternButtonH = 15.f;
/// `pos` in the panel.
inline PatternButton* addPatternButton(ModuleWidget* w, Vec pos, NVGcolor ink, NVGcolor frame, float width = kPatternButtonW) {
	PatternButton* b = new PatternButton;
	b->inst = dynamic_cast<Instrument*>(w->module);
	b->ink = ink;
	b->frame = frame;
	b->box.pos = pos;
	b->box.size = Vec(width, kPatternButtonH);
	w->addChild(b);
	return b;
}

struct PatternScenes : EditorScenes {
	Instrument* inst = nullptr;
	void onButton(const ButtonEvent& e) override {
		EditorScenes::onButton(e);
		const int i = at(e.pos);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_RIGHT || !link || i < 0 || APP->scene->children.empty())
			return;
		// The menu it has just opened.
		auto* over = dynamic_cast<ui::MenuOverlay*>(APP->scene->children.back());
		auto* menu = over && !over->children.empty() ? dynamic_cast<ui::Menu*>(over->children.front()) : nullptr;
		if (!menu)
			return;
		menu->addChild(new ui::MenuSeparator);
		patternmenu::append(menu, inst, sceneOf(i));
	}
};
/// addEditorScenes(), its menu ended by the lines of the pattern.
inline EditorScenes* addPatternScenes(ModuleWidget* w, core::EditorLink* link, Vec pos, Vec size, float x0, float pitch) {
	PatternScenes* s = new PatternScenes;
	s->inst = dynamic_cast<Instrument*>(w->module);
	s->link = link;
	s->box.pos = pos;
	s->box.size = size;
	s->x0 = x0;
	s->pitch = pitch;
	w->addChild(s);
	return s;
}

}  // namespace facade
