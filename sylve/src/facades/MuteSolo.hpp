#pragma once
// (souris) M and S on the panel, beside the name of a track, a slot, a voice, a sound: small, always there, the same
// keys and colours as on the rows of FORET. A click = what Mute held, Solo held + its button do on the Push, by the
// same request; one that waits for the bar line blinks. BRUME draws its own over its mist (BrumeSky).
#include "Editor.hpp"
#include "CernesDraw.hpp"

namespace facade {

struct MuteSolo : widget::OpaqueWidget APP_SPOTS {
	enum State { MS_MUTED = 1, MS_SOLO = 2, MS_MUTE_WAITS = 4, MS_SOLO_WAITS = 8, MS_NONE = 16 };  // MS_NONE: nothing to mute there
	std::function<int()> state;           // State, bits
	std::function<void(bool solo)> ask;
	std::string name;                     // "track 3"
	int number = 0;
	bool withSolo = true;
	int over = -1;                        // 0 M, 1 S
	FbCache cache{0.f};

	float keyW() const { return withSolo ? (box.size.x - 2.f) / 2.f : box.size.x; }
	math::Rect keyBox(int k) const { return math::Rect(Vec(k ? keyW() + 2.f : 0.f, 0.f), Vec(keyW(), box.size.y - 1.f)); }
	int keyAt(Vec p) const { return withSolo && p.x >= keyW() + 1.f ? 1 : 0; }
#ifdef PUSHRACK_APP
	appcore::Tip hoverTip;
	/// "#mute 3", "#solo 3".
	bool spot(const char* word, math::Rect& out) override {
		if (number > 0 && numbered(word, "#mute") == number)
			return place(this, keyBox(0), out);
		return withSolo && number > 0 && numbered(word, "#solo") == number && place(this, keyBox(1), out);
	}
#endif
	void setOver(int k) {
		if (k == over)
			return;
		over = k;
#ifdef PUSHRACK_APP
		hoverTip.say(k < 0 ? std::string() : (k ? "Solo " : "Mute ") + name);
#endif
	}
	void onHover(const HoverEvent& e) override {
		setOver(keyAt(e.pos));
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		setOver(-1);
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;  // the right click is for what is under it
		if (e.action == GLFW_PRESS && ask)
			ask(keyAt(e.pos) == 1);
		e.consume(this);
	}
	void step() override {
		core::PaintSig g;
		const int s = state ? state() : 0;
		g.addInt(s), g.addInt(over);
		if (s & (MS_MUTE_WAITS | MS_SOLO_WAITS))
			g.addBlink(system::getTime(), 0.5);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!state)
			paint(args);  // the browser
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && state && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		const int s = state ? state() : 0;
		const bool blink = std::fmod(system::getTime(), 0.5) < 0.25;
		for (int k = 0; k < (withSolo ? 2 : 1); k++) {
			const bool waits = s & (k ? MS_SOLO_WAITS : MS_MUTE_WAITS);
			const bool lit = waits ? blink : (s & (k ? MS_SOLO : MS_MUTED)) != 0;
			const math::Rect r = keyBox(k);
			key(args.vg, r.pos.x, r.pos.y, r.size.x, r.size.y, lit, rgb(k ? kSolo : kMute), k ? "S" : "M", kFontMin, (s & MS_NONE) || k != over);
		}
	}
};
/// `pos`, `size` in the panel (both keys); `state` and `ask` empty in the browser.
inline MuteSolo* addMuteSolo(ModuleWidget* w, Vec pos, Vec size, const char* what, int number, std::function<int()> state,
                             std::function<void(bool)> ask, bool withSolo = true) {
	MuteSolo* m = new MuteSolo;
	m->box = math::Rect(pos, size);
	m->name = string::f("%s %d", what, number);
	m->number = number;
	m->withSolo = withSolo;
	if (w->module) {
		m->state = std::move(state);
		m->ask = std::move(ask);
	}
	w->addChild(m);
	return m;
}

}  // namespace facade
