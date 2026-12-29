#pragma once
// A page drawn whole at each frame: what is drawn says where it is and what the mouse does there.
#include "Kit.hpp"
#include "../../src/core/AppSpot.hpp"
#include <map>

namespace kit {

struct Zones : widget::OpaqueWidget, appcore::Spots {
	struct Zone {
		Rect r;
		Fn click, menu, twice, end;                 // pressed; the right button; twice; let go
		std::function<void(Vec, Vec)> drag;         // moved since the last time, moved since it was pressed
		std::function<void(float)> wheel;
		int shape = 0;                              // of the mouse: 1 up and down, 2 sideways
	};
	std::vector<Zone> zones;
	std::map<std::string, Rect> words;
	Zone held;
	bool holding = false, fine = false;
	Vec mouse{-1, -1}, pressPos, moved;
	double pressAt = 0.0;
	Rect clip;
	NVGcontext* vg = nullptr;

	void begin(NVGcontext* v) { vg = v, zones.clear(), words.clear(), clip = box.zeroPos(); }
	bool over(Rect r) const { return !holding && r.contains(mouse) && clip.contains(mouse); }
	Zone& zone(Rect r, Fn click = nullptr) {
		Zone z;
		z.r = r.intersect(clip), z.click = std::move(click);
		if (r.pos.x > clip.getRight() || r.getRight() < clip.pos.x || r.pos.y > clip.getBottom() || r.getBottom() < clip.pos.y) z.r = Rect(Vec(-9, -9), Vec());
		zones.push_back(std::move(z));
		return zones.back();
	}
	Zone& btn(Rect r, const std::string& s, bool lit, Fn f, NVGcolor tint = hex(kAccent), bool ok = true, float size = 12.f, const std::string& word = "") {
		kit::box(vg, r, lit ? tint : hex(over(r) && ok ? kHover : kRaised), 4.f);
		text(vg, r.getCenter().x, r.getCenter().y + 0.5f, s, size, lit ? hex(kGround) : hex(ok ? kText : kFaint), NVG_ALIGN_CENTER, lit, r.size.x - 4.f);
		words[word.empty() ? s : word] = r;
		return zone(r, ok ? std::move(f) : Fn());
	}
	/// Pressed and let go: `f(true)`, then `f(false)`.
	Zone& hold(Rect r, const std::string& s, bool lit, std::function<void(bool)> f, NVGcolor tint, bool ok = true, float size = 12.f, const std::string& word = "") {
		Zone& z = btn(r, s, lit, [f] { f(true); }, tint, ok, size, word);
		if (ok) z.end = [f] { f(false); }, z.drag = [](Vec, Vec) {};
		return z;
	}
	void arrow(Vec p, NVGcolor c) {
		nvgBeginPath(vg), nvgMoveTo(vg, p.x - 4.f, p.y - 2.f), nvgLineTo(vg, p.x + 4.f, p.y - 2.f), nvgLineTo(vg, p.x, p.y + 3.f), nvgClosePath(vg);
		nvgFillColor(vg, c), nvgFill(vg);
	}
	void list(Rect r, const std::string& s, std::function<void(ui::Menu*)> fill, bool ok = true, const std::string& word = "") {
		kit::box(vg, r, hex(over(r) && ok ? kHover : kRaised), 4.f);
		text(vg, r.pos.x + 7.f, r.getCenter().y + 0.5f, s, 12.f, hex(ok ? kText : kFaint), NVG_ALIGN_LEFT, false, r.size.x - 22.f);
		arrow(Vec(r.getRight() - 10.f, r.getCenter().y), hex(kDim));
		words[word.empty() ? s : word] = r;
		if (ok) zone(r, [fill] { fill(createMenu()); });
	}
	/// A value 0..1 turned by dragging: `set` gets it. `home`: a double click.
	void turns(Zone& z, float v, float home, std::function<void(float)> set, bool upward, float travel, float step = 0.01f) {
		auto now = std::make_shared<float>(v);
		z.shape = upward ? 1 : 2;
		z.drag = [=](Vec d, Vec) {
			*now += (upward ? -d.y : d.x) / travel * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.15f : 1.f);
			set(math::clamp(*now, 0.f, 1.f));
		};
		z.twice = [=] { set(home); };
		z.wheel = [=](float d) { if (const int notch = core::wheelNotch(d)) set(math::clamp(v + step * notch * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.2f : 1.f), 0.f, 1.f)); };
	}
	void knob(Vec c, float radius, float v, float home, const std::string& name, const std::string& say, NVGcolor tint, std::function<void(float)> set, const std::string& word = "") {
		const Rect r(c.minus(Vec(radius + 6.f, radius + 2.f)), Vec(2.f * radius + 12.f, 2.f * radius + 14.f));
		const bool on = over(r) || (holding && held.r.contains(c));
		const float a0 = 0.75f * M_PI, a = a0 + 1.5f * M_PI * v, h = a0 + 1.5f * M_PI * home;
		auto arc = [&](float from, float to, float w, NVGcolor k) {
			nvgBeginPath(vg), nvgArc(vg, c.x, c.y, radius, std::min(from, to), std::max(from, to), NVG_CW);
			nvgStrokeWidth(vg, w), nvgStrokeColor(vg, k), nvgStroke(vg);
		};
		arc(a0, a0 + 1.5f * M_PI, 3.f, hex(kLine));
		if (std::fabs(a - h) > 0.02f) arc(h, a, 3.f, tint);
		nvgBeginPath(vg), nvgMoveTo(vg, c.x + std::cos(a) * radius * 0.35f, c.y + std::sin(a) * radius * 0.35f), nvgLineTo(vg, c.x + std::cos(a) * (radius + 1.f), c.y + std::sin(a) * (radius + 1.f));
		nvgStrokeWidth(vg, 2.f), nvgStrokeColor(vg, hex(kText)), nvgStroke(vg);
		text(vg, c.x, c.y + radius + 7.f, on ? say : name, 10.5f, hex(on ? kText : kDim), NVG_ALIGN_CENTER, false, 2.f * radius + 26.f);
		words[word.empty() ? name : word] = r;
		turns(zone(r), v, home, std::move(set), true, 130.f);
	}

	// --- the mouse
	bool spot(const char* word, Rect& out) override {
		auto it = words.find(word);
		return it != words.end() && place(this, it->second, out);
	}
	int grip() const override {
		for (int k = int(zones.size()) - 1; k >= 0; k--)
			if (zones[k].r.contains(mouse)) return zones[k].shape;
		return 0;
	}
	void onHover(const HoverEvent& e) override { mouse = e.pos, OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent&) override { mouse = Vec(-1, -1); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
		APP->event->setSelectedWidget(nullptr);
		const bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		if (!right && e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		for (int k = int(zones.size()) - 1; k >= 0; k--) {
			if (!zones[k].r.contains(e.pos)) continue;
			if (right) {
				if (zones[k].menu) Fn(zones[k].menu)();
				return;
			}
			held = zones[k];
			const double now = system::getTime();
			const bool twice = held.twice && now - pressAt < 0.3 && e.pos.minus(pressPos).norm() < 6.f;
			pressAt = now, pressPos = e.pos, moved = Vec();
			if (twice) return Fn(held.twice)();
			holding = held.drag || held.end;
			if (held.click) Fn(held.click)();
			return;
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!holding || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		const Vec d = e.mouseDelta.div(getAbsoluteZoom());
		moved = moved.plus(d), mouse = pressPos.plus(moved);
		if (held.drag && (d.x != 0.f || d.y != 0.f)) held.drag(d, moved);
	}
	void onDragEnd(const DragEndEvent&) override {
		if (!holding) return;
		holding = false;
		if (held.end) Fn(held.end)();
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		for (int k = int(zones.size()) - 1; k >= 0; k--)
			if (zones[k].r.contains(e.pos) && zones[k].wheel) {
				if (e.scrollDelta.y != 0.f) std::function<void(float)>(zones[k].wheel)(e.scrollDelta.y);
				break;
			}
		e.consume(this);
	}
};

}  // namespace kit
