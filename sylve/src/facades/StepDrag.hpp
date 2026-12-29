#pragma once
// (souris) The velocity and the probability of a step by hand, on the grid itself, the same on every
// machine with steps:
//   Alt + drag up / down on a step            its velocity
//   Alt + Shift + drag up / down on a step    its probability
// with the number over the step while it moves. Alt + click without a move stays what it was (the last
// step). A plain click, a plain drag: as before. A step of less than 100 % carries its number
// (probMark), the same mark everywhere. One drag = one entry of the machine's Undo: seq() goes with each
// ask, DS_FIRST keeps the entry, DS_NEXT does not (DS_MENU: an ask of a menu, its own entry).
#include "Editor.hpp"

#include <cmath>
#include <cstdio>

namespace facade {

struct StepDrag {
	enum What : uint8_t { NONE, VEL, PROB };
	enum Seq { DS_MENU = 0, DS_FIRST = 1, DS_NEXT = 2 };
	static constexpr float kPerPixel = 0.6f;  // the whole range in some 200 pixels
	static constexpr float kStart = 4.f;      // pixels before it is a drag
	What what = NONE;
	int step = -1, track = -1;
	int now = 0;
	bool moved = false;

	/// Alt pressed on a step: `mods` of the event. False: no Alt, nothing.
	bool press(int mods, int st, int tr, int vel, int prob) {
		what = NONE;
		if (!(mods & GLFW_MOD_ALT) || st < 0)
			return false;
		what = (mods & GLFW_MOD_SHIFT) ? PROB : VEL;
		from_ = now = what == PROB ? prob : vel;
		step = st;
		track = tr;
		px_ = 0.f;
		moved = first_ = false;
		return true;
	}
	/// The mouse moved by `dy` pixels: true = `now` is another value, to be asked with seq().
	bool move(float dy) {
		if (what == NONE)
			return false;
		px_ += dy;
		if (!moved) {
			if (std::fabs(px_) < kStart)
				return false;
			moved = true;
			px_ = 0.f;
		}
		const int lo = what == VEL ? 1 : 0, hi = what == VEL ? 127 : 100;
		int v = from_ - static_cast<int>(std::lround(px_ * kPerPixel));
		// Past an end: the way back starts at once.
		if (v > hi)
			px_ = static_cast<float>(from_ - hi) / kPerPixel, v = hi;
		else if (v < lo)
			px_ = static_cast<float>(from_ - lo) / kPerPixel, v = lo;
		if (v == now)
			return false;
		now = v;
		return true;
	}
	int seq() {
		const int s = first_ ? DS_NEXT : DS_FIRST;
		first_ = true;
		return s;
	}
	/// Let go. True: it never moved, it is the click it was.
	bool release() {
		const bool click = what != NONE && !moved;
		what = NONE;
		return click;
	}
	bool on(int st, int tr = -1) const { return what != NONE && moved && step == st && track == tr; }
	/// For the caches of the panels.
	int sign() const { return what != NONE && moved ? (step + 1) * 4096 + now * 4 + static_cast<int>(what) : 0; }

private:
	int from_ = 0;
	float px_ = 0.f;
	bool first_ = false;
};

/// A word over a step (its centre) while it is dragged; inside `w` (the width of the panel drawn).
inline void wordBubble(NVGcontext* vg, const char* t, Vec c, float w, NVGcolor ink, NVGcolor edge, float bw = 48.f) {
	const float bh = 17.f, x = std::max(1.f, std::min(w - bw - 1.f, c.x - bw / 2.f)), y = std::max(1.f, c.y - bh / 2.f);
	editor_detail::box(vg, x, y, bw, bh, nvgRGBA(0x0A, 0x08, 0x06, 0xF0), 4.f);
	editor_detail::frame(vg, x, y, bw, bh, edge, 4.f);
	editor_detail::fit(vg, Vec(x + bw / 2.f, y + bh / 2.f + 0.5f), t, bw - 6.f, 11.f, core::kEditFontMin, ink);
}
inline void stepBubble(NVGcontext* vg, const StepDrag& d, Vec c, float w, NVGcolor ink, NVGcolor edge) {
	char t[16];
	std::snprintf(t, sizeof(t), d.what == StepDrag::VEL ? "VEL %d" : "%d %%", d.now);
	wordBubble(vg, t, c, w, ink, edge);
}

constexpr float kProbMarkW = 14.f;
/// The mark of a step that does not play every time: its number in a small dark plate, its right end at `x`,
/// its middle at `y`. Nothing at 100 %.
inline void probMark(NVGcontext* vg, float x, float y, int prob) {
	if (prob >= 100 || prob < 0)
		return;
	char t[8];
	std::snprintf(t, sizeof(t), "%d", prob);
	const float w = prob >= 10 ? kProbMarkW : 9.f;
	editor_detail::box(vg, x - w, y - 5.f, w, 10.f, nvgRGBA(0x0A, 0x08, 0x06, 0xE0), 2.f);
	editor_detail::fit(vg, Vec(x - w / 2.f, y + 0.5f), t, w, 9.f, core::kEditFontMin, nvgRGB(0xFF, 0xE9, 0xC2));
}
/// How strong such a step is drawn (its fill is paler the less it plays).
inline float probFade(int prob) { return prob >= 100 ? 1.f : 0.4f + 0.45f * static_cast<float>(prob < 0 ? 0 : prob) / 100.f; }

}  // namespace facade
