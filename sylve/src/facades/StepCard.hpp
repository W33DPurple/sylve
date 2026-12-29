#pragma once
// (28/12) The card of a step: a right click on a step of any grid. Its few settings in sight, turned in one gesture:
// the note, the velocity, the probability, the length, the repeats, its echo, its reverb, its insert. It stays open
// and follows the step clicked next. "More" = the whole menu of before (conditions, locks, copy...).
// The menu alone held some twenty rows and as many submenus: nobody found the probability.
#include "Facade.hpp"
#include "StepFx.hpp"
#include "../core/Wheel.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace facade {

struct StepRow {
	std::string name;
	float lo = 0.f, hi = 1.f, def = 0.f, now = 0.f;
	std::function<std::string(float)> words;
	std::function<void(float)> set;     // a bar, dragged
	std::function<void(int)> by;        // else two arrows: one further, one back (`words` says the value now)
};
struct StepKey {
	std::string name;
	bool on = false;
	std::function<void()> press;
};
struct StepCardSpec {
	std::string title;
	bool note = true;                   // the step sounds: its rows do something
	std::vector<StepRow> rows;
	std::vector<StepKey> keys;
	std::function<void(ui::Menu*)> fx;  // "Echo on this step", "Insert on this step"...
	std::function<void()> more;
	void bar(const char* name, int lo, int hi, int def, int now, std::function<std::string(int)> words, std::function<void(int)> set) {
		StepRow r;
		r.name = name, r.lo = float(lo), r.hi = float(hi), r.def = float(def), r.now = float(now);
		r.words = [words](float v) { return words(int(std::lround(v))); };
		r.set = [set](float v) { set(int(std::lround(v))); };
		rows.push_back(r);
	}
	void arrows(const char* name, const std::string& now, std::function<void(int)> by) {
		StepRow r;
		r.name = name, r.by = by;
		r.words = [now](float) { return now; };
		rows.push_back(r);
	}
	void key(const char* name, bool on, std::function<void()> press) {
		StepKey k;
		k.name = name, k.on = on, k.press = press;
		keys.push_back(k);
	}
};
inline std::string stepPercent(int v) { return string::f("%d %%", v); }
inline std::string stepNumber(int v) { return string::f("%d", v); }
inline std::string stepTimes(int v) { return v > 1 ? string::f("x%d", v) : "once"; }
inline std::string stepMicro(int v) { return v == 0 ? "on the grid" : string::f("%+d/24 %s", v, v < 0 ? "early" : "late"); }

struct StepCard : widget::OpaqueWidget {
	static constexpr float kW = 292.f, kHead = 30.f, kRowH = 26.f, kFoot = 34.f, kPad = 12.f, kNameW = 84.f, kWordsW = 74.f;
	std::function<bool(int, StepCardSpec&)> build;  // false: no such step, the card closes
	widget::Widget* grid = nullptr;                 // it goes with the grid it was opened on
	bool anywhere = false;                          // opened from NOTES: the grid itself is not on the screen
	int at = 0;
	StepCardSpec spec;
	int row = -1, hoverRow = -1;
	float held = 0.f, sent = 0.f;
	Vec mouse;
	bool moving = false;

	static NVGcolor c(uint32_t v, float a = 1.f) { return nvgRGBAf(((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f, a); }
	math::Rect barRect(int i) const { return math::Rect(Vec(kPad + kNameW, kHead + i * kRowH + 5.f), Vec(kW - 2 * kPad - kNameW - kWordsW, kRowH - 10.f)); }
	int keysRows() const { return int((spec.keys.size() + 3) / 4); }
	float keysY() const { return kHead + spec.rows.size() * kRowH + 4.f; }
	math::Rect keyRect(int i) const {
		const float w = (kW - 2 * kPad - 3 * 6.f) / 4.f;
		return math::Rect(Vec(kPad + (i % 4) * (w + 6.f), keysY() + (i / 4) * 26.f), Vec(w, 21.f));
	}
	float footY() const { return keysY() + keysRows() * 26.f + 4.f; }
	math::Rect footRect(int i) const { return math::Rect(Vec(kPad + i * ((kW - 2 * kPad + 6.f) / 2.f), footY()), Vec((kW - 2 * kPad - 6.f) / 2.f, 22.f)); }
	math::Rect closeRect() const { return math::Rect(Vec(kW - 30.f, 0.f), Vec(30.f, kHead)); }

	void step() override {
		StepCardSpec s;
		bool shown = grid != nullptr;
		for (widget::Widget* w = grid; w; w = w->parent)
			shown = shown && (anywhere || w->visible);
		if (!shown || !build || !build(at, s))
			return requestDelete();
		spec = std::move(s);
		box.size = Vec(kW, footY() + kFoot);
		if (parent) {
			box.pos.x = std::max(4.f, std::min(box.pos.x, parent->box.size.x - box.size.x - 4.f));
			box.pos.y = std::max(4.f, std::min(box.pos.y, parent->box.size.y - box.size.y - 4.f));
		}
		OpaqueWidget::step();
	}
	int rowAt(Vec p) const {
		const int i = int(std::floor((p.y - kHead) / kRowH));
		return p.y >= kHead && i >= 0 && i < int(spec.rows.size()) ? i : -1;
	}
	void put(float v) {
		StepRow& r = spec.rows[row];
		held = std::max(r.lo, std::min(v, r.hi));
		if (std::lround(held) != std::lround(sent))
			sent = held, r.set(held);
	}
	void onButton(const ButtonEvent& e) override {
		e.consume(this);
		if (e.action != GLFW_PRESS)
			return;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT)
			return requestDelete();
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		row = -1, moving = false;
		if (closeRect().contains(e.pos))
			return requestDelete();
		if (e.pos.y < kHead) {
			moving = true;
			return;
		}
		if (const int i = rowAt(e.pos); i >= 0) {
			const StepRow& r = spec.rows[i];
			const math::Rect b = barRect(i);
			if (r.by) {
				if (e.pos.x >= b.pos.x)
					r.by(e.pos.x < b.pos.x + (b.size.x + kWordsW) / 2.f ? -1 : 1);
				return;
			}
			row = i, sent = r.now, mouse = e.pos;
			if (e.pos.x >= b.pos.x - 4.f && e.pos.x <= b.pos.x + b.size.x + 4.f)
				put(r.lo + (r.hi - r.lo) * (e.pos.x - b.pos.x) / b.size.x);
			else
				held = r.now;
			return;
		}
		for (size_t i = 0; i < spec.keys.size(); i++)
			if (keyRect(int(i)).contains(e.pos)) {
				const auto press = spec.keys[i].press;
				return press();
			}
		if (footRect(0).contains(e.pos) && spec.fx) {
			ui::Menu* m = createMenu();
			m->addChild(createMenuLabel(spec.title));
			return spec.fx(m);
		}
		if (footRect(1).contains(e.pos) && spec.more) {
			const auto more = spec.more;
			more();
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		const Vec d = e.mouseDelta.div(getAbsoluteZoom());
		if (moving)
			box.pos = box.pos.plus(d);
		if (row < 0 || row >= int(spec.rows.size()) || !spec.rows[row].set)
			return;
		const StepRow& r = spec.rows[row];
		const bool fine = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
		put(held + d.x * (r.hi - r.lo) / barRect(row).size.x * (fine ? 0.2f : 1.f));
	}
	void onDragEnd(const DragEndEvent& e) override {
		row = -1, moving = false;
		OpaqueWidget::onDragEnd(e);
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		const int i = hoverRow;
		if (i >= 0 && i < int(spec.rows.size()) && spec.rows[i].set)
			spec.rows[i].set(spec.rows[i].def);
		e.consume(this);
	}
	void onHover(const HoverEvent& e) override {
		hoverRow = rowAt(e.pos);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hoverRow = -1;
		OpaqueWidget::onLeave(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		e.consume(this);
		const int i = rowAt(e.pos);
		const int notch = i >= 0 ? core::wheelNotch(e.scrollDelta.y) : 0;
		if (!notch)
			return;
		const StepRow& r = spec.rows[i];
		if (r.by)
			return r.by(notch);
		const float by = std::max(1.f, std::round((r.hi - r.lo) / 25.f));
		r.set(std::max(r.lo, std::min(r.now + notch * by, r.hi)));
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		if (e.action == GLFW_PRESS && e.key == GLFW_KEY_ESCAPE) {
			requestDelete();
			e.consume(this);
			return;
		}
		OpaqueWidget::onHoverKey(e);
	}
	void words(NVGcontext* vg, float x, float y, const std::string& s, float size, NVGcolor ink, int align) {
		facade::text(vg, Vec(x, y), s.c_str(), size, ink, align | NVG_ALIGN_MIDDLE);
	}
	void plate(NVGcontext* vg, math::Rect r, NVGcolor fill, float radius = 4.f) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, radius);
		nvgFillColor(vg, fill);
		nvgFill(vg);
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		const NVGcolor ink = c(0xEFE6D2), dim = c(0xA3967F), amber = c(0xE89A3C);
		plate(vg, math::Rect(Vec(-1.f, -1.f), box.size.plus(Vec(2.f, 2.f))), c(0x3A2F25), 8.f);
		plate(vg, math::Rect(Vec(), box.size), c(0x15110D), 7.f);
		plate(vg, math::Rect(Vec(), Vec(box.size.x, kHead)), c(0x211A14), 7.f);
		words(vg, kPad, kHead / 2.f, spec.title, 15.f, ink, NVG_ALIGN_LEFT);
		words(vg, kW - 15.f, kHead / 2.f, "\xC3\x97", 18.f, dim, NVG_ALIGN_CENTER);
		for (size_t i = 0; i < spec.rows.size(); i++) {
			const StepRow& r = spec.rows[i];
			const math::Rect b = barRect(int(i));
			const float y = b.pos.y + b.size.y / 2.f;
			const bool mine = row == int(i);
			const float v = mine ? held : r.now;
			if (hoverRow == int(i) || mine)
				plate(vg, math::Rect(Vec(4.f, b.pos.y - 4.f), Vec(kW - 8.f, kRowH - 2.f)), c(0x211A14));
			words(vg, kPad, y, r.name, 13.f, spec.note ? ink : dim, NVG_ALIGN_LEFT);
			if (r.by) {
				words(vg, b.pos.x + 8.f, y, "<", 15.f, amber, NVG_ALIGN_CENTER);
				words(vg, kW - kPad - 8.f, y, ">", 15.f, amber, NVG_ALIGN_CENTER);
				words(vg, (b.pos.x + kW - kPad) / 2.f, y, r.words(0.f), 14.f, ink, NVG_ALIGN_CENTER);
				continue;
			}
			plate(vg, b, c(0x2C231B));
			const float u = r.hi > r.lo ? (v - r.lo) / (r.hi - r.lo) : 0.f, zero = r.lo < 0.f ? -r.lo / (r.hi - r.lo) : 0.f;
			const float x0 = b.pos.x + b.size.x * std::min(u, zero), x1 = b.pos.x + b.size.x * std::max(u, zero);
			plate(vg, math::Rect(Vec(x0, b.pos.y), Vec(std::max(x1 - x0, 2.f), b.size.y)), spec.note ? amber : c(0x6E6353));
			words(vg, kW - kPad, y, r.words(v), 13.f, std::lround(v) == std::lround(r.def) ? dim : ink, NVG_ALIGN_RIGHT);
		}
		for (size_t i = 0; i < spec.keys.size(); i++) {
			const math::Rect k = keyRect(int(i));
			plate(vg, k, spec.keys[i].on ? amber : c(0x2C231B));
			words(vg, k.pos.x + k.size.x / 2.f, k.pos.y + k.size.y / 2.f, spec.keys[i].name, 12.f, spec.keys[i].on ? c(0x15110D) : ink, NVG_ALIGN_CENTER);
		}
		static const char* const foot[2] = {"ECHO, REVERB, INSERT", "MORE..."};
		for (int i = 0; i < 2; i++) {
			if (i == 0 ? !spec.fx : !spec.more)
				continue;
			const math::Rect f = footRect(i);
			plate(vg, f, c(0x211A14));
			words(vg, f.pos.x + f.size.x / 2.f, f.pos.y + f.size.y / 2.f, foot[i], 12.f, dim, NVG_ALIGN_CENTER);
		}
	}
};

/// The card of a grid: kept as a member, it closes with it.
struct StepCardHolder {
	StepCard* card() const {
		if (APP && APP->scene)
			for (widget::Widget* w : APP->scene->children)
				if (w == open && !w->requestedDelete)
					return open;
		return nullptr;
	}
	/// A right click on step `at` of `grid`: its card beside the mouse; on the step it shows already: closed.
	void toggle(widget::Widget* grid, int at, std::function<bool(int, StepCardSpec&)> build, bool anywhere = false) {
		StepCard* now = card();
		if (now && now->at == at)
			return now->requestDelete();
		if (now) {
			now->at = at;
			return;
		}
		for (widget::Widget* w : APP->scene->children)  // one at a time, whatever the machine
			if (StepCard* other = dynamic_cast<StepCard*>(w))
				other->requestDelete();
		open = new StepCard;
		open->grid = grid;
		open->at = at;
		open->anywhere = anywhere;
		open->build = build;
		open->box.pos = APP->scene->getMousePos().plus(Vec(18.f, 18.f));
		APP->scene->addChild(open);
	}
	/// A click on another step: the card follows.
	void follow(int at) {
		if (StepCard* now = card())
			now->at = at;
	}
	~StepCardHolder() {
		if (StepCard* now = card())
			now->grid = nullptr, now->build = nullptr, now->requestDelete();
	}

private:
	StepCard* open = nullptr;
};

}  // namespace facade
