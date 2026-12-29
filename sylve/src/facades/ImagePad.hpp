#pragma once
// (1.6) The picture of ATELIER's page IMAGE, over its well: drawn with the mouse, a line going over it as it is heard
// (machines/atelier/Imager.hpp). What is dim is in the picture but silent: Floor, Contrast and Outline chose it so.
// Included by AtelierFacade.hpp, after the module.
#include "Look.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#include "../core/Wheel.hpp"
#endif

#include <osdialog.h>

namespace {

#ifdef PUSHRACK_APP
struct ImagePadBase : widget::OpaqueWidget, appcore::Spots {};
#else
struct ImagePadBase : widget::OpaqueWidget {};
#endif

struct ImagePad : ImagePadBase {
	enum Key { K_NONE = -1, K_BRUSH, K_ERASER, K_SIZE, K_LIGHT, K_LEFT, K_MIDDLE, K_RIGHT, K_UNDO, K_HEAR, K_LOOP, K_GEN, K_MUTATE, K_LOAD, K_GIVE, K_CLEAR, K_COUNT };
	static const char* word(int k) {
		static const char* const kWords[K_COUNT] = {"BRUSH", "ERASER", "SIZE", "LIGHT", "LEFT", "MIDDLE", "RIGHT", "UNDO PIC", "HEAR", "LOOP", "GEN PIC", "MUT PIC", "LOAD", "GIVE", "CLEAR"};
		return kWords[k];
	}
	static const char* tip(int k) {
		static const char* const kTips[K_COUNT] = {
			"Draw: bright = loud. The wheel over the picture = the size", "Erase (the right button does it too)", "The size of the brush: a thin line is a note, a thick one a noise",
			"The light of the brush: how loud", "Draw at the left", "Draw in the middle", "Draw at the right", "Undo on the picture (Ctrl + Z over it; Ctrl + Shift + Z = redo)",
			"Hear it; again = silence", "Over and over, while you draw", "A new picture, made to be heard", "The same picture, moved", "A PNG or a JPG (or drop it here)",
			"A wavetable in USER 1-8, ATELIER's whole sound, or a WAV", "All black"};
		return kTips[k];
	}
	static constexpr float kPicX = 6.f, kPicY = 24.f, kPicW = 318.f, kPicH = 134.f;
	Atelier* m = nullptr;
	float size = 0.25f, light = 1.f, side = 0.f;
	bool eraser = false;
	bool painting = false, erasing = false;  // a stroke under way, with which end
	int sliding = K_NONE, hover = K_NONE;
	Vec last;            // of the stroke, on the picture
	Vec mouse = Vec(-1.f, -1.f);
	struct Tex { NVGcontext* vg = nullptr; int img = 0; uint32_t of = 0; } tex[2];  // the window's, a framebuffer's
	std::vector<uint8_t> pixels;
	uint32_t pixelsOf = 0, pixelsN = 0;

	atelier::Imager& image() const { return m->at_->image; }
	static math::Rect keyRect(int k) {
		static const float kWide[K_COUNT] = {42.f, 46.f, 56.f, 56.f, 15.f, 15.f, 15.f, 59.f, 38.f, 38.f, 53.f, 53.f, 38.f, 42.f, 42.f};
		const int from = k < K_HEAR ? 0 : K_HEAR;
		float x = kPicX;
		for (int i = from; i < k; i++) x += kWide[i] + 2.f;
		return math::Rect(Vec(x, k < K_HEAR ? 5.f : 162.f), Vec(kWide[k], 15.f));
	}
	static math::Rect picRect() { return math::Rect(Vec(kPicX, kPicY), Vec(kPicW, kPicH)); }
	static int keyAt(Vec p) {
		for (int k = 0; k < K_COUNT; k++) if (keyRect(k).contains(p)) return k;
		return K_NONE;
	}
	/// A point of the widget as a column and a row (the lowest: 0).
	static Vec onPicture(Vec p) {
		return Vec((p.x - kPicX) / kPicW * imagesound::kW - 0.5f, imagesound::kH - 0.5f - (p.y - kPicY) / kPicH * imagesound::kH);
	}
	Vec here() { return APP->scene->getMousePos().minus(getAbsoluteOffset(Vec())).div(std::max(0.01f, getAbsoluteZoom())); }
	float rows() const { return 0.4f * std::pow(30.f, size); }

	// --- the mouse ---------------------------------------------------------------------------------
	void strokeTo(Vec to, bool first) {
		image().stroke(first ? to.x : last.x, first ? to.y : last.y, to.x, to.y, rows(), erasing ? 0.f : std::max(0.05f, light), side, first);
		last = to;
		if (image().loop.load()) image().changed(false);  // heard as it is drawn
	}
	void slide(float x) {
		const math::Rect r = keyRect(sliding);
		(sliding == K_SIZE ? size : light) = math::clamp((x - r.pos.x) / r.size.x, 0.f, 1.f);
	}
	void press(int k) {
		switch (k) {
			case K_BRUSH: eraser = false; break;
			case K_ERASER: eraser = true; break;
			case K_LEFT: side = -1.f, eraser = false; break;
			case K_MIDDLE: side = 0.f, eraser = false; break;
			case K_RIGHT: side = 1.f, eraser = false; break;
			case K_UNDO: image().back(false); break;
			case K_CLEAR: image().clear(); break;
			case K_HEAR: image().press(); break;
			case K_LOOP: {
				const bool on = !image().loop.load();
				image().loop = on;
				if (on && !image().playing.load()) image().hear();
				break;
			}
			case K_GEN: m->at_->imageAsk(atelier::IO_GEN, 0, random::u32() | 1u); break;
			case K_MUTATE: m->at_->imageAsk(atelier::IO_MUTATE, 0, random::u32() | 1u); break;
			case K_LOAD: load(); break;
			case K_GIVE: giveMenu(createMenu()); break;
			default: break;
		}
	}
	void load() {
		osdialog_filters* f = osdialog_filters_parse("Picture:png,jpg,jpeg");
		char* p = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, f);
		osdialog_filters_free(f);
		if (p) image().open(p), std::free(p);
	}
	void giveMenu(ui::Menu* menu) {
		Atelier* a = m;
		menu->addChild(createMenuLabel("The picture, given"));
		for (int op : {static_cast<int>(atelier::IO_TABLE), static_cast<int>(atelier::IO_SOUND)})
			menu->addChild(createSubmenuItem(op == atelier::IO_TABLE ? "A wavetable, in USER" : "ATELIER plays it: a held note goes over the picture", "", [=](ui::Menu* s) {
				for (int k = 0; k < onde::kUserSlots; k++) {
					std::string p;
					{
						std::lock_guard<std::mutex> lock(a->at_->bench);
						p = a->at_->userPath(k);
					}
					s->addChild(createMenuItem(string::f("USER %d", k + 1), p.empty() ? "" : neurotable::stemOf(p), [=]() { a->at_->imageAsk(op, k); }));
				}
			}));
		menu->addChild(createMenuItem("A WAV of what is heard, for FORET, GRAINE and BLEND", "PushRack/atelier", [=]() { a->at_->imageAsk(atelier::IO_WAV); }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Dark and light exchanged", "", [=]() { a->at_->imageAsk(atelier::IO_NEGATIVE); }));
		menu->addChild(createMenuItem("Redo on the picture", "", [=]() { a->at_->image.back(true); }));
	}
	void onButton(const ButtonEvent& e) override {
		if (!m || e.action != GLFW_PRESS) return;
		const bool left = e.button == GLFW_MOUSE_BUTTON_LEFT, right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		if (picRect().contains(e.pos) && (left || right)) {
			if (!painting) painting = true, erasing = right || eraser, strokeTo(onPicture(e.pos), true);
			e.consume(this);
			return;
		}
		if (!left) return;  // the menu of the machine
		e.consume(this);
		const int k = keyAt(e.pos);
		if (k == K_SIZE || k == K_LIGHT) sliding = k, slide(e.pos.x);
		else if (k != K_NONE) press(k);
	}
	void onDragMove(const DragMoveEvent& e) override {
		(void) e;
		if (!m) return;
		if (painting) strokeTo(onPicture(here()), false);
		else if (sliding != K_NONE) slide(here().x);
	}
	void onDragEnd(const DragEndEvent& e) override {
		(void) e;
		if (painting && m) image().changed(true);
		painting = false, sliding = K_NONE;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!m || !picRect().contains(e.pos)) return;
		float& x = APP->window->getMods() & GLFW_MOD_SHIFT ? light : size;
		x = math::clamp(x + 0.05f * core::wheelNotch(e.scrollDelta.y + e.scrollDelta.x), 0.f, 1.f);
		e.consume(this);
	}
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		mouse = e.pos, hover = keyAt(e.pos);
#ifdef PUSHRACK_APP
		hoverTip.say(hover == K_NONE || sliding != K_NONE ? "" : tip(hover));
#endif
	}
	void onLeave(const LeaveEvent& e) override {
		OpaqueWidget::onLeave(e);
		gone();
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		if (m && e.action == GLFW_PRESS) {
			const bool redo = e.isKeyCommand(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT) || e.isKeyCommand(GLFW_KEY_Y, RACK_MOD_CTRL);
			if (redo || e.isKeyCommand(GLFW_KEY_Z, RACK_MOD_CTRL)) {
				image().back(redo);
				e.consume(this);
				return;
			}
		}
		OpaqueWidget::onHoverKey(e);
	}
	void gone() {
		mouse = Vec(-1.f, -1.f), hover = K_NONE;
#ifdef PUSHRACK_APP
		hoverTip.say("");
		if (undoOf() == this) undoOf() = nullptr, appcore::undoHere() = nullptr;
#endif
	}
#ifdef PUSHRACK_APP
	appcore::Tip hoverTip;
	static ImagePad*& undoOf() {
		static ImagePad* one = nullptr;
		return one;
	}
	void onEnter(const EnterEvent& e) override {
		OpaqueWidget::onEnter(e);
		if (!m) return;
		undoOf() = this;
		appcore::undoHere() = [this](bool redo) { return visible && (image().back(redo), true); };
	}
	bool spot(const char* w, math::Rect& out) override {
		if (same(w, "picture")) return place(this, picRect(), out);
		for (int k = 0; k < K_COUNT; k++) if (same(w, word(k))) return place(this, keyRect(k), out);
		return false;
	}
#endif
	void shown(bool on) {
		if (on == visible) return;
		visible = on;
		if (on) return;
		if (painting && m) image().changed(true);
		painting = false, sliding = K_NONE;
		gone();
	}

	// --- what is seen --------------------------------------------------------------------------------
	void drop() {
		for (Tex& t : tex) {
			if (t.img > 0 && t.vg) nvgDeleteImage(t.vg, t.img);
			t = Tex();
		}
	}
	void onContextDestroy(const ContextDestroyEvent& e) override {
		drop();
		OpaqueWidget::onContextDestroy(e);
	}
	~ImagePad() override {
		gone();
		if (APP->window) drop();
	}
	void refresh() {
		core::PaintSig g;
		g.add(image().serial.load());
		for (const auto& k : image().knob) g.addFloat(k.load());
		if (pixelsN && g.h == pixelsOf) return;
		pixelsOf = g.h, pixelsN++;
		image().look(pixels);
	}
	int textureFor(NVGcontext* vg) {
		Tex* t = tex[0].vg == vg || !tex[0].vg ? &tex[0] : &tex[1];
		if (t->vg != vg) {
			if (t->img > 0 && t->vg) nvgDeleteImage(t->vg, t->img);
			t->vg = vg, t->img = 0;
		}
		if (t->img <= 0) t->img = nvgCreateImageRGBA(vg, imagesound::kW, imagesound::kH, 0, pixels.data());
		else if (t->of != pixelsN) nvgUpdateImage(vg, t->img, pixels.data());
		t->of = pixelsN;
		return t->img;
	}
	void draw(const DrawArgs& args) override {
		using namespace cernes;
		if (!m) return;
		NVGcontext* vg = args.vg;
		const NVGcolor resin = rgb(identity(kIdAtelier).resin);
		const NVGcolor sides[3] = {rgb(0xFF8C33), rgb(0xFFF5E0), rgb(0x33B8FF)};
		atelier::Imager& im = image();
		well(vg, 0.f, 0.f, box.size.x, box.size.y, 8.f);
		refresh();
		nvgBeginPath(vg);
		nvgRect(vg, kPicX, kPicY, kPicW, kPicH);
		nvgFillPaint(vg, nvgImagePattern(vg, kPicX, kPicY, kPicW, kPicH, 0.f, textureFor(vg), 1.f));
		nvgFill(vg);
		if (im.blank.load()) {
			text(vg, kPicX + kPicW / 2.f, kPicY + kPicH / 2.f - 8.f, "Draw here, drop a PNG or a JPG, or GEN PIC", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, kPicX + kPicW / 2.f, kPicY + kPicH / 2.f + 8.f, "low notes at the bottom, bright = loud", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		nvgSave(vg);
		nvgIntersectScissor(vg, kPicX, kPicY, kPicW, kPicH);
		if (const float at = im.at.load(); at >= 0.f) vline(vg, kPicX + kPicW * at, kPicY, kPicY + kPicH, ink(0.9f));
		if (picRect().contains(mouse)) ring(vg, mouse.x, mouse.y, std::max(1.5f, rows() * kPicH / imagesound::kH), eraser ? dim() : sides[side < 0.f ? 0 : side > 0.f ? 2 : 1], 1.f);
		nvgRestore(vg);
		rstroke(vg, kPicX, kPicY, kPicW, kPicH, 2.f, rgb(kKeyLine), 1.f);
		for (int k = 0; k < K_COUNT; k++) {
			const math::Rect r = keyRect(k);
			if (k == K_SIZE || k == K_LIGHT) {
				key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, false, resin);
				rrect(vg, r.pos.x + 1.f, r.pos.y + 1.f, (r.size.x - 2.f) * (k == K_SIZE ? size : light), r.size.y - 2.f, 3.f, alpha(resin, 0.45f));
				text(vg, r.pos.x + r.size.x / 2.f, r.pos.y + 8.f, word(k), kFontMin, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				continue;
			}
			if (k >= K_LEFT && k <= K_RIGHT) {
				const bool on = !eraser && static_cast<int>(side) == k - K_MIDDLE;
				key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, false, resin);
				disc(vg, r.pos.x + r.size.x / 2.f, r.pos.y + r.size.y / 2.f, on ? 5.5f : 3.f, alpha(sides[k - K_LEFT], on ? 1.f : 0.6f));
				continue;
			}
			const bool lit = k == K_BRUSH ? !eraser : k == K_ERASER ? eraser : k == K_HEAR ? im.playing.load() : k == K_LOOP ? im.loop.load() : false;
			key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, lit, resin, k == K_GIVE ? "GIVE v" : word(k), kFontMin, (k == K_HEAR || k == K_MUTATE || k == K_GIVE || k == K_CLEAR) && im.blank.load());
		}
		char said[40];
		std::memcpy(said, m->at_->saidText, sizeof(said));
		said[sizeof(said) - 1] = 0;
		textCut(vg, kPicX, 183.f, im.scan() ? "SCAN: time to the right" : "TABLE: Position to the right", kFontMin, dim(), 150.f);
		textCut(vg, kPicX + kPicW, 183.f, im.busy.load() ? "..." : said, kFontMin, dim(), 162.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
	}
};

}  // namespace
