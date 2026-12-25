#include "VirtualPush.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace push;
using namespace pushdraw;
namespace pl = pushlayout;

namespace {

const NVGcolor kLedWhite = nvgRGB(0xf6, 0xf4, 0xec);
const NVGcolor kDisplayText = nvgRGB(0xff, 0xb0, 0x30);  // the amber of the character LCD

/// Colour of a single-LED button when lit: Play is green and Record red on the
/// device, the others are white.
NVGcolor ledColor(push::Button b) {
	switch (b) {
		case push::Button::Play: return nvgRGB(0x4c, 0xe8, 0x60);
		case push::Button::Record: return nvgRGB(0xff, 0x48, 0x38);
		default: return kLedWhite;
	}
}

/// Outline of a cap: a rounded rectangle, or the pentagon of an arrow key.
void capPath(NVGcontext* vg, Rect r, pl::Point point, float radius) {
	float x0 = r.pos.x, y0 = r.pos.y, x1 = r.pos.x + r.size.x, y1 = r.pos.y + r.size.y;
	float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
	nvgBeginPath(vg);
	switch (point) {
		case pl::Point::None:
			nvgRoundedRect(vg, x0, y0, r.size.x, r.size.y, radius);
			return;
		case pl::Point::Down:
			nvgMoveTo(vg, x0, y0);
			nvgLineTo(vg, x1, y0);
			nvgLineTo(vg, x1, y1 - r.size.x / 2);
			nvgLineTo(vg, cx, y1);
			nvgLineTo(vg, x0, y1 - r.size.x / 2);
			break;
		case pl::Point::Up:
			nvgMoveTo(vg, x0, y1);
			nvgLineTo(vg, x1, y1);
			nvgLineTo(vg, x1, y0 + r.size.x / 2);
			nvgLineTo(vg, cx, y0);
			nvgLineTo(vg, x0, y0 + r.size.x / 2);
			break;
		case pl::Point::Right:
			nvgMoveTo(vg, x0, y0);
			nvgLineTo(vg, x0, y1);
			nvgLineTo(vg, x1 - r.size.y / 2, y1);
			nvgLineTo(vg, x1, cy);
			nvgLineTo(vg, x1 - r.size.y / 2, y0);
			break;
		case pl::Point::Left:
			nvgMoveTo(vg, x1, y0);
			nvgLineTo(vg, x1, y1);
			nvgLineTo(vg, x0 + r.size.y / 2, y1);
			nvgLineTo(vg, x0, cy);
			nvgLineTo(vg, x0 + r.size.y / 2, y0);
			break;
	}
	nvgClosePath(vg);
}

/// A single-LED cap, lit to level k in `lit`.
void cap(NVGcontext* vg, Rect r, pl::Point point, NVGcolor lit, float k) {
	if (k > 0.f)
		glow(vg, r, 2.f, lit, k * 0.7f);
	if (point == pl::Point::None) {
		key(vg, r, 2.f, k > 0.f ? nvgLerpRGBA(kCapOff, lit, k) : kCapOff, k > 0.f);
		return;
	}
	NVGcolor fill = k > 0.f ? nvgLerpRGBA(kCapOff, lit, k) : kCapOff;
	capPath(vg, r, point, 2.f);
	nvgFillPaint(vg, nvgLinearGradient(vg, r.pos.x, r.pos.y, r.pos.x, r.pos.y + r.size.y,
	                                   scale(fill, k > 0.f ? 1.f : 1.15f), scale(fill, k > 0.f ? 0.82f : 0.9f)));
	nvgFill(vg);
	nvgLineJoin(vg, NVG_ROUND);
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 0.8f);
	nvgStroke(vg);
}

/// The icons printed on the caps that carry no word. `mm` is one millimetre.
void icon(NVGcontext* vg, Rect r, pl::Icon ic, pl::Point point, float mm, NVGcolor color) {
	Vec c = r.getCenter();
	nvgStrokeColor(vg, color);
	nvgStrokeWidth(vg, std::max(0.9f, 0.75f * mm));
	nvgLineCap(vg, NVG_ROUND);
	nvgLineJoin(vg, NVG_ROUND);
	nvgBeginPath(vg);
	switch (ic) {
		case pl::Icon::None: return;
		case pl::Icon::Play:  // triangle outline, about 9 mm
			nvgMoveTo(vg, c.x - 3.4f * mm, c.y - 4.5f * mm);
			nvgLineTo(vg, c.x + 4.4f * mm, c.y);
			nvgLineTo(vg, c.x - 3.4f * mm, c.y + 4.5f * mm);
			nvgClosePath(vg);
			break;
		case pl::Icon::Record:  // circle outline, about 8.5 mm
			nvgCircle(vg, c.x, c.y, 4.25f * mm);
			break;
		case pl::Icon::In:
		case pl::Icon::Out: {
			// Hooked arrow in the top-left corner: a short stroke down, then a
			// shaft with its head. Out is the mirror image.
			float xa = r.pos.x + 2.2f * mm, xb = r.pos.x + 8.8f * mm, y0 = r.pos.y + 1.9f * mm, y1 = r.pos.y + 4.5f * mm;
			float from = ic == pl::Icon::In ? xa : xb, to = ic == pl::Icon::In ? xb : xa;
			float back = ic == pl::Icon::In ? -1.5f * mm : 1.5f * mm;
			nvgMoveTo(vg, from, y0);
			nvgLineTo(vg, from, y1);
			nvgLineTo(vg, to, y1);
			nvgMoveTo(vg, to + back, y1 - 1.4f * mm);
			nvgLineTo(vg, to, y1);
			nvgLineTo(vg, to + back, y1 + 1.4f * mm);
			break;
		}
		case pl::Icon::ChevronUp:
		case pl::Icon::ChevronDown:
		case pl::Icon::ChevronLeft:
		case pl::Icon::ChevronRight: {
			// On the square part of the pentagon, away from its point.
			float away = 1.3f * mm;
			if (point == pl::Point::Down) c.y -= away;
			if (point == pl::Point::Up) c.y += away;
			if (point == pl::Point::Right) c.x -= away;
			if (point == pl::Point::Left) c.x += away;
			float a = 2.7f * mm, b = 1.4f * mm;  // half width, half depth
			if (ic == pl::Icon::ChevronUp || ic == pl::Icon::ChevronDown) {
				float s = ic == pl::Icon::ChevronUp ? 1.f : -1.f;
				nvgMoveTo(vg, c.x - a, c.y + s * b);
				nvgLineTo(vg, c.x, c.y - s * b);
				nvgLineTo(vg, c.x + a, c.y + s * b);
			}
			else {
				float s = ic == pl::Icon::ChevronLeft ? 1.f : -1.f;
				nvgMoveTo(vg, c.x + s * b, c.y - a);
				nvgLineTo(vg, c.x - s * b, c.y);
				nvgLineTo(vg, c.x + s * b, c.y + a);
			}
			break;
		}
	}
	nvgStroke(vg);
}

/// An encoder seen from above: the skirt, then the top of the knob. They are
/// endless, so there is no pointer; a touched one lights up.
void knob(NVGcontext* vg, Vec c, float r, float capR, bool touched) {
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, r);
	nvgFillColor(vg, nvgRGB(0x17, 0x17, 0x1a));
	nvgFill(vg);
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, r * 0.9f);
	nvgFillPaint(vg, nvgRadialGradient(vg, c.x, c.y, capR, r, nvgRGB(0x3a, 0x3b, 0x40), nvgRGB(0x1e, 0x1f, 0x22)));
	nvgFill(vg);
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, capR);
	nvgFillPaint(vg, nvgRadialGradient(vg, c.x - capR * 0.3f, c.y - capR * 0.3f, capR * 0.2f, capR * 1.2f,
	                                   touched ? nvgRGB(0x8e, 0x91, 0x9a) : nvgRGB(0x56, 0x58, 0x60),
	                                   touched ? nvgRGB(0x48, 0x4a, 0x52) : nvgRGB(0x2c, 0x2d, 0x32)));
	nvgFill(vg);
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 0.8f);
	nvgStroke(vg);
	if (touched) {
		nvgBeginPath(vg);
		nvgCircle(vg, c.x, c.y, r - 0.5f);
		nvgStrokeColor(vg, nvgRGBAf(1, 1, 1, 0.7f));
		nvgStrokeWidth(vg, 1.f);
		nvgStroke(vg);
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------
VirtualPush::VirtualPush() {
	// The slot between Core's two strips; the device is a hair narrower.
	box.size = Vec(pushpanel::kRightX - pushpanel::kLeftWidth, RACK_GRID_HEIGHT);
	view_.origin = Vec(pushpanel::kDeviceX - pushpanel::kLeftWidth, 0.f);
}

Rect VirtualPush::buttonRect(push::Button b) const {
	const pl::ButtonCap* c = pl::findButton(b);
	return c ? view_.rect(c->box) : Rect();
}

Rect VirtualPush::encoderRect(Encoder e) const {
	const pl::EncoderCap& c = pl::encoderCap(e);
	return view_.rect(pl::Box{c.cx, c.cy, 2 * c.r, 2 * c.r});
}

VirtualPush::Hit VirtualPush::hitTest(Vec pos) const {
	Vec mm = view_.mm(pos);
	return pl::hitTest(mm.x, mm.y);
}

void VirtualPush::send(const PushEvent& e) {
	if (host)
		host->virtualEvent(e);
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------
void VirtualPush::onButton(const ButtonEvent& e) {
	OpaqueWidget::onButton(e);
	// Only a left press on a control of the Push is ours. Anything else (a right
	// click, a release, a press on the casing) is given back, so that the module
	// widget handles it: context menu, dragging the module.
	bool press = e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS;
	Hit h = press ? hitTest(e.pos) : Hit();
	if (!press || h.kind == Kind::None) {
		if (e.getTarget() == this)
			e.unconsume();
		return;
	}
	e.consume(this);
	held_ = h;
	dragAccum_ = 0.f;
	dragPos_ = e.pos;
	switch (h.kind) {
		case Kind::Pad:
			pressure_ = 0;
			send(PushEvent::padDown(h.a, h.b, 100));
			break;
		case Kind::Upper: send(PushEvent::upperButton(h.a, true)); break;
		case Kind::Lower: send(PushEvent::lowerButton(h.a, true)); break;
		case Kind::Scene: send(PushEvent::sceneButton(h.a, true)); break;
		case Kind::Button: send(PushEvent::buttonPress(h.button, true)); break;
		case Kind::Encoder: send(PushEvent::encoderTouch(h.encoder, true)); break;
		case Kind::Strip:
			send(PushEvent::stripTouch(true));
			send(PushEvent::stripValue(pl::stripValueAt(view_.mm(e.pos).y)));
			break;
		case Kind::None: break;
	}
}

void VirtualPush::onDragStart(const DragStartEvent& e) {
	if (e.button != GLFW_MOUSE_BUTTON_LEFT)
		return;
	e.consume(this);
}

void VirtualPush::onDragMove(const DragMoveEvent& e) {
	if (e.button != GLFW_MOUSE_BUTTON_LEFT)
		return;
	float dy = e.mouseDelta.y / APP->scene->rackScroll->getZoom();
	switch (held_.kind) {
		case Kind::Pad: {
			// Drag up = more pressure, mirrors pressing harder.
			int p = math::clamp(static_cast<int>(pressure_ - dy * 1.5f), 0, 127);
			if (p != pressure_) {
				pressure_ = p;
				send(PushEvent::padPressure(held_.a, held_.b, p));
			}
			break;
		}
		case Kind::Encoder: {
			dragAccum_ -= dy;
			while (dragAccum_ >= 3.f) {
				dragAccum_ -= 3.f;
				send(PushEvent::encoderTurn(held_.encoder, 1));
			}
			while (dragAccum_ <= -3.f) {
				dragAccum_ += 3.f;
				send(PushEvent::encoderTurn(held_.encoder, -1));
			}
			break;
		}
		case Kind::Strip:
			dragPos_ = dragPos_.plus(e.mouseDelta.div(APP->scene->rackScroll->getZoom()));
			send(PushEvent::stripValue(pl::stripValueAt(view_.mm(dragPos_).y)));
			break;
		default: break;
	}
}

void VirtualPush::onDragEnd(const DragEndEvent& e) {
	if (e.button != GLFW_MOUSE_BUTTON_LEFT)
		return;
	switch (held_.kind) {
		case Kind::Pad: send(PushEvent::padUp(held_.a, held_.b)); break;
		case Kind::Upper: send(PushEvent::upperButton(held_.a, false)); break;
		case Kind::Lower: send(PushEvent::lowerButton(held_.a, false)); break;
		case Kind::Scene: send(PushEvent::sceneButton(held_.a, false)); break;
		case Kind::Button: send(PushEvent::buttonPress(held_.button, false)); break;
		case Kind::Encoder: send(PushEvent::encoderTouch(held_.encoder, false)); break;
		case Kind::Strip:
			// The hardware strip springs back to its centre on release.
			send(PushEvent::stripValue(0.5f));
			send(PushEvent::stripTouch(false));
			break;
		case Kind::None: break;
	}
	held_ = Hit();
}

void VirtualPush::onHoverScroll(const HoverScrollEvent& e) {
	Hit h = hitTest(e.pos);
	if (h.kind != Kind::Encoder)
		return;
	e.consume(this);
	int d = e.scrollDelta.y > 0 ? 1 : (e.scrollDelta.y < 0 ? -1 : 0);
	if (d != 0)
		send(PushEvent::encoderTurn(h.encoder, d));
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------
struct VirtualPush::Paint : widget::Widget {
	VirtualPush* owner = nullptr;
	void draw(const DrawArgs& args) override {
		if (owner)
			owner->paint(args);
	}
};

void VirtualPush::step() {
	if (!fb_) {
		fb_ = new widget::FramebufferWidget;
		paint_ = new Paint;
		paint_->owner = this;
		fb_->addChild(paint_);
		addChild(fb_);
	}
	fb_->box = math::Rect(Vec(0.f, 0.f), box.size);
	paint_->box = fb_->box;
	core::PaintSig g;
	bool animating = false;
	g.addFloat(box.size.x), g.addFloat(box.size.y);
	if (host) {
		core::pushSurfaceSig(host->surface(), system::getTime(), g, animating);
		for (int r = 0; r < kPadRows; r++)
			for (int c = 0; c < kPadCols; c++)
				g.addFloat(host->padPressure(r, c));
		for (const pl::EncoderCap& e : pl::kEncoders)
			g.addBool(host->encoderTouched(e.id));
		g.addFloat(host->stripValue());
	}
	if (gate_.due(g.h, APP->window->getLastFrameDuration(), animating))
		fb_->setDirty();
	OpaqueWidget::step();
}

void VirtualPush::draw(const DrawArgs& args) {
	if (!fb_) {
		paint(args);
		return;
	}
	Widget::draw(args);  // the framebuffer
}

void VirtualPush::paint(const DrawArgs& args) {
	NVGcontext* vg = args.vg;
	if (!mono_)
		mono_ = APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
	if (!sans_)
		sans_ = APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf"));
	if (!legendsMeasured_ && sans_ && sans_->handle >= 0) {
		for (int i = 0; i < kButtonCount; i++)
			legendSize_[i] = legendSize(vg, sans_, pl::kButtons[i].legend, view_.rect(pl::kButtons[i].box).size, 7.5f);
		legendsMeasured_ = true;
	}
	double t = system::getTime();

	drawBody(vg);
	drawEncoders(vg);
	drawDisplay(vg);
	drawRows(vg, t);
	drawButtons(vg, t);
	drawStrip(vg);
	drawPads(vg, t);
}

void VirtualPush::drawBody(NVGcontext* vg) {
	body(vg, Rect(view_.at(0, 0), Vec(view_.len(pl::kWidth), view_.len(pl::kHeight))), view_.len(pl::kCornerRadius));

	// The wordmark is debossed, tone on tone: a shadow and the light catching
	// its lower edge.
	if (!wordmark)
		return;
	Rect logo = view_.rect(pl::kLogo);
	float size = fitSize(vg, sans_, pl::kLogoText, logo.size.y * 1.25f, logo.size.x);
	Vec p(logo.pos.x, logo.pos.y + logo.size.y / 2);
	text(vg, sans_, p.plus(Vec(0.5f, 0.6f)), pl::kLogoText, size, nvgRGBAf(1, 1, 1, 0.07f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	text(vg, sans_, p, pl::kLogoText, size, nvgRGBAf(0, 0, 0, 0.42f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
}

void VirtualPush::drawEncoders(NVGcontext* vg) {
	for (const pl::EncoderCap& e : pl::kEncoders)
		knob(vg, view_.at(e.cx, e.cy), view_.len(e.r), view_.len(e.capR), host && host->encoderTouched(e.id));
}

void VirtualPush::drawDisplay(NVGcontext* vg) {
	Rect win = view_.rect(pl::kDisplayWindow);
	nvgBeginPath(vg);
	nvgRoundedRect(vg, win.pos.x, win.pos.y, win.size.x, win.size.y, 2.f);
	nvgFillColor(vg, nvgRGB(0x09, 0x08, 0x07));
	nvgFill(vg);
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 1.f);
	nvgStroke(vg);
	Rect lit = view_.rect(pl::kDisplayLit);
	nvgBeginPath(vg);
	nvgRect(vg, lit.pos.x, lit.pos.y, lit.size.x, lit.size.y);
	nvgFillPaint(vg, nvgLinearGradient(vg, lit.pos.x, lit.pos.y, lit.pos.x, lit.pos.y + lit.size.y,
	                                   nvgRGB(0x21, 0x14, 0x08), nvgRGB(0x17, 0x0e, 0x06)));
	nvgFill(vg);

	// The character cells show faintly, in four blocks with a gap between
	// them, as on the LCD.
	float pitch = view_.len(pl::kCharPitch), charW = view_.len(pl::kCharW), charH = view_.len(pl::kCharH);
	nvgBeginPath(vg);
	for (int l = 0; l < kDisplayLines; l++)
		for (int b = 0; b < 4; b++) {
			Vec p = view_.at(pl::kBlockX0[b], pl::kLineY0[l]);
			nvgRect(vg, p.x, p.y, (kDisplayBlockWidth - 1) * pitch + charW, charH);
		}
	nvgFillColor(vg, nvgRGBAf(1.f, 0.6f, 0.15f, 0.07f));
	nvgFill(vg);

	if (!mono_ || mono_->handle < 0)
		return;
	// One character per cell, at the cell's own place: a cell is about twice
	// as tall as it is wide, so the monospace font is set to the cell's height
	// and squeezed to its pitch. No character can reach its neighbour.
	nvgFontFaceId(vg, mono_->handle);
	nvgFontSize(vg, charH / 0.8f);
	nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_BASELINE);
	float advance = nvgTextBounds(vg, 0, 0, "0", nullptr, nullptr);
	float squeeze = advance > 0.f ? std::min(1.f, 0.92f * pitch / advance) : 1.f;
	nvgFillColor(vg, kDisplayText);
	static const char blank[kDisplayWidth] = {' '};
	nvgSave(vg);
	nvgScale(vg, squeeze, 1.f);
	for (int l = 0; l < kDisplayLines; l++) {
		const char* line = host ? host->surface().line(l) : blank;
		for (int i = 0; i < kDisplayWidth; i++) {
			char ch = line[i];
			if (ch == ' ' || ch == 0)
				continue;
			Vec p = view_.at(pl::kBlockX0[i / kDisplayBlockWidth], pl::kLineY0[l]);
			float x = p.x + (i % kDisplayBlockWidth) * pitch + charW / 2;
			nvgText(vg, x / squeeze, p.y + charH * 0.86f, &ch, &ch + 1);
		}
	}
	nvgRestore(vg);
}

void VirtualPush::drawRows(NVGcontext* vg, double t) {
	for (int i = 0; i < kRowButtons; i++) {
		triButton(vg, view_.rect(pl::kUpper[i]), host ? host->surface().upper(i) : TriState(), t);
		triButton(vg, view_.rect(pl::kLower[i]), host ? host->surface().lower(i) : TriState(), t);
	}
	for (int i = 0; i < kSceneButtons; i++)
		sceneButton(vg, sans_, view_.rect(pl::kScene[i]), i, host ? host->surface().scene(i) : TriState(), t);
}

void VirtualPush::drawButtons(NVGcontext* vg, double t) {
	for (int i = 0; i < kButtonCount; i++) {
		const pl::ButtonCap& c = pl::kButtons[i];
		Rect r = view_.rect(c.box);
		float k = ledLevel(host ? host->surface().button(c.id) : Led::Off, t);
		cap(vg, r, c.point, ledColor(c.id), k);
		NVGcolor ink = k > 0.5f ? kLitText : kLegend;
		if (c.icon != pl::Icon::None)
			icon(vg, r, c.icon, c.point, view_.len(1.f), ink);
		else
			legend(vg, sans_, r, c.legend, legendSize_[i], ink);
	}
}

void VirtualPush::drawStrip(NVGcontext* vg) {
	Rect r = view_.rect(pl::kStrip);
	nvgBeginPath(vg);
	nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 2.f);
	nvgFillColor(vg, nvgRGB(0x1b, 0x1b, 0x1e));
	nvgFill(vg);
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 0.8f);
	nvgStroke(vg);
	Rect touch = view_.rect(pl::kStripTouch);
	nvgBeginPath(vg);
	nvgRoundedRect(vg, touch.pos.x, touch.pos.y, touch.size.x, touch.size.y, 1.5f);
	nvgFillColor(vg, nvgRGB(0x26, 0x26, 0x29));
	nvgFill(vg);

	float v = host ? host->stripValue() : 0.5f;
	// Where the finger is: a faint line across the surface...
	float y = touch.pos.y + (1.f - v) * touch.size.y;
	nvgBeginPath(vg);
	nvgRect(vg, touch.pos.x + 1.f, y - 0.75f, touch.size.x - 2.f, 1.5f);
	nvgFillColor(vg, nvgRGBAf(1, 1, 1, 0.45f));
	nvgFill(vg);
	// ... and the LED column along the left edge, the light sliding from one
	// LED to the next.
	float at = (1.f - v) * (pl::kStripLeds - 1);
	float led = std::max(0.9f, view_.len(pl::kStripLedDiameter) / 2);
	for (int i = 0; i < pl::kStripLeds; i++) {
		Vec c = view_.at(pl::kStripLedX, pl::kStripLedY0 + i * pl::kStripLedPitch);
		float k = math::clamp(1.f - std::fabs(i - at), 0.f, 1.f);
		if (k > 0.f) {
			nvgBeginPath(vg);
			nvgCircle(vg, c.x, c.y, led * 2.6f);
			nvgFillPaint(vg, nvgRadialGradient(vg, c.x, c.y, led * 0.5f, led * 2.6f,
			                                   alpha(kLedWhite, 0.5f * k), alpha(kLedWhite, 0.f)));
			nvgFill(vg);
		}
		nvgBeginPath(vg);
		nvgCircle(vg, c.x, c.y, led);
		nvgFillColor(vg, nvgLerpRGBA(nvgRGB(0x3c, 0x3c, 0x40), kLedWhite, k));
		nvgFill(vg);
	}
}

void VirtualPush::drawPads(NVGcontext* vg, double t) {
	float radius = view_.len(pl::kPadCornerRadius);
	// Halos first so they sit under the neighbouring pads.
	for (int row = 0; row < kPadRows; row++)
		for (int col = 0; col < kPadCols; col++)
			padHalo(vg, view_.rect(pl::padBox(row, col)), radius, host ? host->surface().pad(row, col) : PadState(), t);
	for (int row = 0; row < kPadRows; row++)
		for (int col = 0; col < kPadCols; col++)
			pad(vg, view_.rect(pl::padBox(row, col)), radius, host ? host->surface().pad(row, col) : PadState(), t,
			    host ? host->padPressure(row, col) : 0.f);
	// The small diamond in the web at the very centre of the grid.
	Vec c = view_.at((pl::kPadCx[3] + pl::kPadCx[4]) / 2, (pl::kPadCy[3] + pl::kPadCy[4]) / 2);
	float d = view_.len(2.1f);
	nvgBeginPath(vg);
	nvgMoveTo(vg, c.x, c.y - d);
	nvgLineTo(vg, c.x + d, c.y);
	nvgLineTo(vg, c.x, c.y + d);
	nvgLineTo(vg, c.x - d, c.y);
	nvgClosePath(vg);
	nvgFillColor(vg, kBody);
	nvgFill(vg);
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 0.8f);
	nvgStroke(vg);
}
