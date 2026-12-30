#pragma once
// The drawing kit of the application's shell: one font, one palette, a few widgets.
#include <rack.hpp>
#include "../../src/core/Wheel.hpp"
#include <functional>
#include <string>

namespace shell { void cursor(int shape); }  // Shell.hpp
namespace appcore { uint64_t nextMixGesture(); }

namespace kit {
using namespace rack;
using math::Vec;
using math::Rect;

inline NVGcolor hex(uint32_t c, float a = 1.f) { return nvgRGBAf(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, a); }
inline NVGcolor alpha(NVGcolor c, float a) { c.a *= a; return c; }
constexpr uint32_t kGround = 0x0D0B09, kPanel = 0x15110D, kRaised = 0x211A14, kHover = 0x2C231B, kLine = 0x3A2F25;
constexpr uint32_t kText = 0xEFE6D2, kDim = 0xA3967F, kFaint = 0x6E6353;
constexpr uint32_t kAccent = 0xE89A3C, kGreen = 0x8FCB6B, kRed = 0xE8543F;

inline void font(NVGcontext* vg, bool bold) {
	std::shared_ptr<window::Font> f = APP->window->loadFont(asset::system(
	    bold ? "machines/res/fonts/BarlowSemiCondensed-SemiBold.ttf" : "machines/res/fonts/BarlowSemiCondensed-Medium.ttf"));
	if (f) nvgFontFaceId(vg, f->handle);
	nvgTextLetterSpacing(vg, 0.f);
}
inline float textW(NVGcontext* vg, const std::string& s, float size, bool bold = false) {
	font(vg, bold);
	nvgFontSize(vg, size);
	return nvgTextBounds(vg, 0, 0, s.c_str(), nullptr, nullptr);
}
/// Called after OpaqueWidget::onButton: the button is this page's, no child took it. Rack's OpaqueWidget keeps the left
/// one only, and a page that waits to be the target never had its right clicks.
inline bool mine(widget::Widget* w, const widget::Widget::ButtonEvent& e) {
	if (!e.isConsumed()) e.consume(w);
	return e.getTarget() == w;
}
/// `maxW` > 0: cut with an ellipsis.
inline void text(NVGcontext* vg, float x, float y, std::string s, float size, NVGcolor c, int align = NVG_ALIGN_LEFT, bool bold = false, float maxW = 0.f) {
	if (maxW > 0.f && textW(vg, s, size, bold) > maxW) {
		while (!s.empty() && textW(vg, s + "…", size, bold) > maxW) {
			while (!s.empty() && (uint8_t(s.back()) & 0xC0) == 0x80) s.pop_back();  // the tail of a UTF-8 letter
			if (!s.empty()) s.pop_back();
		}
		s += "…";
	}
	font(vg, bold);
	nvgFontSize(vg, size);
	nvgTextAlign(vg, align | NVG_ALIGN_MIDDLE);
	nvgFillColor(vg, c);
	nvgText(vg, x, y, s.c_str(), nullptr);
}
inline void box(NVGcontext* vg, Rect r, NVGcolor c, float radius = 6.f) {
	nvgBeginPath(vg);
	if (radius > 0.f) nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, radius);
	else nvgRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
	nvgFillColor(vg, c);
	nvgFill(vg);
}
inline void frame(NVGcontext* vg, Rect r, NVGcolor c, float radius = 6.f, float w = 1.f) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, r.pos.x + w / 2, r.pos.y + w / 2, r.size.x - w, r.size.y - w, radius);
	nvgStrokeColor(vg, c);
	nvgStrokeWidth(vg, w);
	nvgStroke(vg);
}
inline void dot(NVGcontext* vg, Vec p, float r, NVGcolor c) {
	nvgBeginPath(vg);
	nvgCircle(vg, p.x, p.y, r);
	nvgFillColor(vg, c);
	nvgFill(vg);
}
/// Volts -> 0..1 of a meter (-48 dB .. +6 dB around 10 V).
inline float meterPos(float volts) {
	const float db = 20.f * std::log10(std::max(volts, 1e-5f) * 0.1f);
	return math::clamp((db + 48.f) / 54.f, 0.f, 1.f);
}
inline NVGcolor meterColor(float volts) { return volts > 10.f ? hex(kRed) : volts > 7.f ? hex(kAccent) : hex(kGreen); }

using Fn = std::function<void()>;

struct Btn : widget::OpaqueWidget {
	std::string label;
	std::function<std::string()> dynamic;  // replaces `label`
	Fn action, right;
	std::function<bool()> lit, enabled;
	NVGcolor tint = hex(kAccent);
	float size = 14.f;
	bool bold = false, flat = false, left = false;
	std::string tip;  // what it does, said while the mouse rests on it
	bool hover = false;
	double hoverAt = 0.0;
	ui::Tooltip* said = nullptr;

	~Btn() override { hush(); }
	void hush() {
		if (!said) return;
		if (said->parent) said->parent->removeChild(said);
		delete said;
		said = nullptr;
	}
	void onEnter(const EnterEvent& e) override { hover = true, hoverAt = system::getTime(); }
	void onLeave(const LeaveEvent& e) override { hover = false, hush(); }
	void step() override {
		if (hover && !tip.empty() && !said && system::getTime() > hoverAt + 0.35) APP->scene->addChild(said = new ui::Tooltip), said->text = tip;
		if (said && (!hover || said->text != tip)) hush();
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS) hush(), hoverAt = 1e18;  // pressed: it has been understood
		if (e.action == GLFW_PRESS && (!enabled || enabled())) {
			if (e.button == GLFW_MOUSE_BUTTON_LEFT && action) action();
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT && right) right();
		}
		OpaqueWidget::onButton(e);
	}
	void draw(const DrawArgs& a) override {
		const bool on = lit && lit(), ok = !enabled || enabled();
		const Rect r = box.zeroPos();
		if (on) kit::box(a.vg, r, tint, 5.f);
		else if (!flat || hover) kit::box(a.vg, r, hex(hover && ok ? kHover : kRaised), 5.f);
		const NVGcolor c = on ? hex(kGround) : alpha(hex(kText), ok ? 1.f : 0.35f);
		std::string s = dynamic ? dynamic() : label;
		static const std::string kDown = "▾";  // not in the font: drawn
		float room = 0.f;
		if (s.size() > 3 && s.compare(s.size() - 3, 3, kDown) == 0) {
			s = string::trim(s.substr(0, s.size() - 3));
			room = 14.f;
			const float x = r.size.x - 13.f, y = r.size.y / 2.f;
			nvgBeginPath(a.vg);
			nvgMoveTo(a.vg, x - 4.f, y - 2.f), nvgLineTo(a.vg, x + 4.f, y - 2.f), nvgLineTo(a.vg, x, y + 3.f);
			nvgClosePath(a.vg);
			nvgFillColor(a.vg, on ? hex(kGround) : hex(kDim));
			nvgFill(a.vg);
		}
		if (left) text(a.vg, 9.f, r.size.y / 2 + 0.5f, s, size, c, NVG_ALIGN_LEFT, bold || on, r.size.x - 16.f - room);
		else text(a.vg, (r.size.x - room) / 2, r.size.y / 2 + 0.5f, s, size, c, NVG_ALIGN_CENTER, bold || on, r.size.x - 6.f - room);
	}
};

/// A value turned by dragging or with the wheel; a double click puts it back.
struct Fader : widget::OpaqueWidget {
	std::function<float()> get;  // 0..1
	std::function<void(float)> set;
	std::function<std::string()> value;
	std::function<bool()> enabled;
	float home = 0.8f;
	float notch = 0.02f;  // a notch of the wheel
	bool vertical = false, centred = false;
	NVGcolor tint = hex(kAccent);
	std::function<float()> meterL, meterR;  // volts
	std::function<float()> mean, held;      // volts: the average, solid over the peak; the peak held, a line
	float grab = 0.f;
	double last = -1.0;

	bool ok() const { return !enabled || enabled(); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT && ok() && get && set) {
			auto write = set;
			const float v = home;
			createMenu()->addChild(createMenuItem(string::f("Initialize (%.1f %%)", double(100.f * v)), "",
				[write, v] { write(v); }, std::fabs(get() - v) < 1e-6f));
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && ok()) {
			const double now = system::getTime();
			if (now - last < 0.3) set(home);
			last = now;
		}
	}
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		if (ok()) shell::cursor(vertical ? 1 : 2);
	}
	uint64_t gesture = 0;
	void onDragStart(const DragStartEvent&) override { gesture = appcore::nextMixGesture(), grab = get ? get() : 0.f; }
	void onDragEnd(const DragEndEvent&) override { gesture = 0; }
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || !ok()) return;
		const float fine = (APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.2f : 1.f;
		grab += fine * (vertical ? -e.mouseDelta.y / box.size.y : e.mouseDelta.x / box.size.x);
		set(math::clamp(grab, 0.f, 1.f));
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!ok()) return;
		if (notch > 0.021f) {  // places: one a notch
			if (const int d = core::wheelNotch(e.scrollDelta.y)) set(math::clamp(get() + d * notch, 0.f, 1.f));
		}
		else set(math::clamp(get() + e.scrollDelta.y / 50.f * notch, 0.f, 1.f));
		e.consume(this);
	}
	void draw(const DrawArgs& a) override {
		const float v = math::clamp(get ? get() : 0.f, 0.f, 1.f), dim = ok() ? 1.f : 0.3f;
		const Vec s = box.size;
		if (vertical) {
			kit::box(a.vg, box.zeroPos(), hex(kGround), 4.f);
			const float in = s.y - 8.f;
			int k = 0;
			for (auto* m : {&meterL, &meterR}) {
				if (*m) {
					const float volts = (*m)(), h = meterPos(volts) * in, w = (s.x - 10.f) / 2.f;
					kit::box(a.vg, Rect(Vec(4.f + k * (w + 2.f), 4.f + in - h), Vec(w, h)), alpha(meterColor(volts), (mean ? 0.4f : 0.75f) * dim), 2.f);
				}
				k++;
			}
			if (mean) {
				const float h = meterPos(mean()) * in;
				kit::box(a.vg, Rect(Vec(4.f, 4.f + in - h), Vec(s.x - 8.f, h)), alpha(hex(kGreen), 0.7f * dim), 2.f);
			}
			if (held)
				if (const float volts = held(), h = meterPos(volts); h > 0.f)
					kit::box(a.vg, Rect(Vec(4.f, 4.f + in * (1.f - h)), Vec(s.x - 8.f, 1.5f)), alpha(meterColor(volts), dim), 0.f);
			const float y = 4.f + in * (1.f - v);
			kit::box(a.vg, Rect(Vec(0, y - 5.f), Vec(s.x, 10.f)), alpha(hex(kText), dim), 3.f);
			kit::box(a.vg, Rect(Vec(3, y - 1.f), Vec(s.x - 6, 2.f)), hex(kGround), 0.f);
		}
		else {
			kit::box(a.vg, box.zeroPos(), hex(kGround), 4.f);
			if (centred) {
				const float c = s.x / 2, x = s.x * v;
				kit::box(a.vg, Rect(Vec(std::min(c, x), 2), Vec(std::fabs(x - c), s.y - 4)), alpha(tint, 0.8f * dim), 1.f);
				kit::box(a.vg, Rect(Vec(c - 0.5f, 0), Vec(1, s.y)), hex(kLine), 0.f);
			}
			else kit::box(a.vg, Rect(Vec(2, 2), Vec((s.x - 4) * v, s.y - 4)), alpha(tint, 0.8f * dim), 3.f);
			if (value) text(a.vg, s.x / 2, s.y / 2 + 0.5f, value(), 12.f, alpha(hex(kText), dim), NVG_ALIGN_CENTER, false, s.x - 4.f);
		}
	}
};

/// A text field in the shell's colours.
struct Field : ui::TextField {
	Fn enter;
	void draw(const DrawArgs& a) override {
		const bool sel = APP->event->getSelectedWidget() == this;
		kit::box(a.vg, box.zeroPos(), hex(kGround), 5.f);
		frame(a.vg, box.zeroPos(), hex(sel ? kAccent : kLine), 5.f);
		const float y = box.size.y / 2 + 0.5f;
		if (text.empty() && !sel) kit::text(a.vg, 9, y, placeholder, 14.f, hex(kFaint));
		if (sel && selection != cursor) {
			const float a0 = textW(a.vg, text.substr(0, std::min(cursor, selection)), 14.f), a1 = textW(a.vg, text.substr(0, std::max(cursor, selection)), 14.f);
			kit::box(a.vg, Rect(Vec(9 + a0, 5), Vec(a1 - a0, box.size.y - 10)), alpha(hex(kAccent), 0.4f), 2.f);
		}
		nvgSave(a.vg);
		nvgIntersectScissor(a.vg, 5, 0, box.size.x - 10, box.size.y);
		kit::text(a.vg, 9, y, text, 14.f, hex(kText));
		if (sel) kit::box(a.vg, Rect(Vec(9 + textW(a.vg, text.substr(0, cursor), 14.f), 6), Vec(1.2f, box.size.y - 12)), hex(kText), 0.f);
		nvgRestore(a.vg);
	}
	int getTextPosition(Vec p) override {
		int best = 0;
		for (int i = 1; i <= int(text.size()); i++) {
			if (i < int(text.size()) && (uint8_t(text[i]) & 0xC0) == 0x80) continue;
			if (9 + textW(APP->window->vg, text.substr(0, i), 14.f) <= p.x + 3.f) best = i;
		}
		return best;
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			if (enter) enter();
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.key == GLFW_KEY_ESCAPE) {
			APP->event->setSelectedWidget(nullptr);
			e.consume(this);
			return;
		}
		TextField::onSelectKey(e);
	}
};

/// Several lines, folded at the width; the end stays in sight.
struct Area : Field {
	std::vector<NVGtextRow> rows(NVGcontext* vg) {
		font(vg, false);
		nvgFontSize(vg, 15.f);
		nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		std::vector<NVGtextRow> r(200);
		r.resize(nvgTextBreakLines(vg, text.c_str(), text.c_str() + text.size(), box.size.x - 24, r.data(), int(r.size())));
		return r;
	}
	int first(int n) const { return std::max(0, n + 1 - int((box.size.y - 14) / 20.f)); }
	void draw(const DrawArgs& a) override {
		const bool sel = APP->event->getSelectedWidget() == this;
		kit::box(a.vg, box.zeroPos(), hex(kGround), 5.f);
		frame(a.vg, box.zeroPos(), hex(sel ? kAccent : kLine), 5.f);
		if (text.empty() && !sel) kit::text(a.vg, 12, 20, placeholder, 15.f, hex(kFaint));
		const auto r = rows(a.vg);
		const int from = first(int(r.size())), lo = std::min(cursor, selection), hi = std::max(cursor, selection);
		float x = 12.f, y = 20.f;  // the cursor
		for (int k = from; k < int(r.size()); k++) {
			const int b = int(r[k].start - text.c_str()), e = int(r[k].end - text.c_str());
			const float ly = 20.f + (k - from) * 20.f;
			auto at = [&](int i) { return 12.f + textW(a.vg, text.substr(b, math::clamp(i, b, e) - b), 15.f); };
			if (sel && lo < hi && lo < e && hi > b) kit::box(a.vg, Rect(Vec(at(lo), ly - 9), Vec(at(hi) - at(lo), 18)), alpha(hex(kAccent), 0.4f), 2.f);
			kit::text(a.vg, 12, ly, text.substr(b, e - b), 15.f, hex(kText));
			if (cursor >= b) x = at(cursor), y = ly;
		}
		if (!text.empty() && text.back() == '\n' && cursor == int(text.size())) x = 12.f, y = 20.f + (int(r.size()) - from) * 20.f;
		if (sel) kit::box(a.vg, Rect(Vec(x, y - 9), Vec(1.2f, 18)), hex(kText), 0.f);
	}
	int getTextPosition(Vec p) override {
		NVGcontext* vg = APP->window->vg;
		const auto r = rows(vg);
		if (r.empty()) return 0;
		const int k = math::clamp(first(int(r.size())) + int((p.y - 10.f) / 20.f), 0, int(r.size()) - 1);
		const int b = int(r[k].start - text.c_str()), e = int(r[k].end - text.c_str());
		int best = b;
		for (int i = b + 1; i <= e; i++) {
			if (i < e && (uint8_t(text[i]) & 0xC0) == 0x80) continue;
			if (12 + textW(vg, text.substr(b, i - b), 15.f) <= p.x + 3.f) best = i;
		}
		return best;
	}
	void onSelectText(const SelectTextEvent& e) override {
		if (text.size() < 3000) Field::onSelectText(e);
		else e.consume(this);
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if ((e.action == GLFW_PRESS || e.action == GLFW_REPEAT) && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) return insertText("\n"), e.consume(this);
		Field::onSelectKey(e);
	}
};

template <class T>
T* put(widget::Widget* parent, T* w, float x, float y, float width, float h) {
	w->box = Rect(Vec(x, y), Vec(width, h));
	parent->addChild(w);
	return w;
}
inline Btn* button(widget::Widget* parent, float x, float y, float w, float h, std::string label, Fn action) {
	Btn* b = put(parent, new Btn, x, y, w, h);
	b->label = std::move(label);
	b->action = std::move(action);
	return b;
}
}  // namespace kit
