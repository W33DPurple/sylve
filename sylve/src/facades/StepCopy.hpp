#pragma once
// (28/12) A step copied onto another with the mouse, the same on every machine with steps:
//   Ctrl + drag a step onto another      copied there, with its settings and its locks
//   "Copy this step" (its card, its menu), then Ctrl + click on a step      pasted there, as often as wanted
// CHANT keeps Ctrl for its span: there it is Ctrl + Shift (which does it everywhere). With nothing copied,
// Ctrl + click without a move stays the click it was. A plain click never pastes: it writes, as ever.
#include "StepDrag.hpp"

#include <functional>
#include <string>

namespace facade {

struct StepCopy {
	enum End : uint8_t { NOTHING, CLICK, COPY };
	int held = -1;  // "Copy this step"
	int from = -1, to = -1, mods = 0;

	/// Ctrl pressed on step `st` at `p`; `has`: there is something to copy. False: no Ctrl, nothing.
	bool press(int m, int st, Vec p, bool has, bool ctrlTaken = false) {
		from = -1;
		if (st < 0 || !(m & RACK_MOD_CTRL) || (m & GLFW_MOD_ALT) || (ctrlTaken && !(m & GLFW_MOD_SHIFT)))
			return false;
		from = to = st, mods = m, has_ = has, moved_ = false;
		start_ = at_ = p;
		return true;
	}
	/// The mouse moved by `d` (in the units of the grid); `under(p)` the step at a place, -1 = none.
	void move(Vec d, const std::function<int(Vec)>& under) {
		if (from < 0)
			return;
		at_ = at_.plus(d);
		moved_ = moved_ || at_.minus(start_).norm() > StepDrag::kStart;
		to = moved_ ? under(at_) : from;
	}
	/// Let go. COPY: step `src` onto step `dst`; CLICK: the click it was, on `dst` with `mods`.
	End release(int& src, int& dst) {
		const int f = from;
		from = -1;
		if (f < 0)
			return NOTHING;
		src = moved_ ? f : held, dst = moved_ ? to : f;
		if (!moved_ && held < 0)
			return CLICK;
		if (!moved_ && held == f)  // the step copied, clicked again: let go
			held = -1;
		return dst >= 0 && src != dst && (has_ || !moved_) ? COPY : NOTHING;
	}
	/// A step is on its way: what the grid draws (copyMark).
	bool going() const { return from >= 0 && moved_ && has_; }
	/// For the caches of the panels.
	int sign() const { return (held + 1) * 7 + (going() ? (from + 1) * 4096 + to + 1 : 0); }
	/// The frames over a grid: the step copied (pale), the one on its way and where it would land. `cell` = the place
	/// of a step, false = it is not shown.
	void draw(NVGcontext* vg, NVGcolor ink, const std::function<bool(int, math::Rect&)>& cell) const {
		math::Rect r;
		const int a = going() ? from : held;
		if (a >= 0 && cell(a, r))
			editor_detail::frame(vg, r.pos.x + 1.f, r.pos.y + 1.f, r.size.x - 2.f, r.size.y - 2.f, editor_detail::alpha(ink, 0.5f), 4.f);
		if (going() && to >= 0 && to != from && cell(to, r)) {
			editor_detail::box(vg, r.pos.x + 1.f, r.pos.y + 1.f, r.size.x - 2.f, r.size.y - 2.f, editor_detail::alpha(ink, 0.22f), 4.f);
			editor_detail::frame(vg, r.pos.x + 1.f, r.pos.y + 1.f, r.size.x - 2.f, r.size.y - 2.f, ink, 4.f);
		}
	}

private:
	Vec start_, at_;
	bool has_ = false, moved_ = false;
};

/// Said at the foot of the window once step `st` is copied: what comes next.
inline void sayCopied(int st, bool shift = false) {
	if (AppLinks::get().say)
		AppLinks::get().say(string::f("Step %d copied: " RACK_MOD_CTRL_NAME "%s + click a step = paste it there", st + 1, shift ? " + Shift" : "").c_str());
}
/// The words right of "Copy this step" and "Paste" in the menus.
inline const char* const kCopyKeys = "or " RACK_MOD_CTRL_NAME " + drag it";
inline const char* const kPasteKeys = RACK_MOD_CTRL_NAME " + click";

/// A step that is a widget of its own in the panel (EPINE, LIANE); the copy is their grid's.
struct StepCopyHit {
	StepCopy* copy = nullptr;
	std::function<int()> step;            // the step it is, -1 = none
	std::function<bool(int)> has;         // something to copy there
	std::function<int(Vec)> under;        // the step at a place of the panel
	std::function<void(int, int)> paste;  // from, to
	bool press(const widget::Widget* w, const widget::Widget::ButtonEvent& e) {
		const int st = copy ? step() : -1;
		return st >= 0 && copy->press(e.mods & RACK_MOD_MASK, st, w->box.pos.plus(e.pos), has(st));
	}
	void move(widget::Widget* w, const widget::Widget::DragMoveEvent& e) {
		if (copy)
			copy->move(e.mouseDelta.div(w->getAbsoluteZoom()), under);
	}
	/// True: the click it was.
	bool release() {
		int a, b;
		const StepCopy::End end = copy ? copy->release(a, b) : StepCopy::NOTHING;
		if (end == StepCopy::COPY)
			paste(a, b);
		return end == StepCopy::CLICK;
	}
};

}  // namespace facade
