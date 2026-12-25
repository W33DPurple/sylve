#pragma once
// How the Push is drawn, shared by the two panels that show it: Push Core (the
// whole device, VirtualPush) and Push Session (its pad grid and scene
// buttons). One pad, one cap, one frame of a side strip: drawn here once so
// that the two modules read as one family and cannot drift apart.
#include "../plugin.hpp"
#include "../push/Push1.hpp"
#include "PushGeometry.hpp"

namespace pushdraw {

/// Millimetres of the device -> pixels of a widget.
struct View {
	math::Vec origin;                   // pixel of the device's top-left corner
	float s = pushpanel::kScale;        // pixels per millimetre
	math::Vec at(float x, float y) const { return math::Vec(origin.x + x * s, origin.y + y * s); }
	math::Rect rect(const pushlayout::Box& b) const {
		return math::Rect(at(b.cx - b.w / 2, b.cy - b.h / 2), math::Vec(b.w * s, b.h * s));
	}
	float len(float mm) const { return mm * s; }
	/// A widget pixel back in millimetres (hit-testing).
	math::Vec mm(math::Vec px) const { return px.minus(origin).div(s); }
};

extern const NVGcolor kBody;      // the casing of the Push
extern const NVGcolor kStripBg;   // the side strips (Rack's side of the panel)
extern const NVGcolor kPadOff;
extern const NVGcolor kCapOff;
extern const NVGcolor kOutline;
extern const NVGcolor kText;
extern const NVGcolor kTextMid;
extern const NVGcolor kTextDim;
extern const NVGcolor kLegend;    // an unlit legend on a cap
extern const NVGcolor kLitText;   // a legend on a lit cap
extern const NVGcolor kWell;
extern const NVGcolor kGreen;     // connected / focused / signal

NVGcolor rgb(uint32_t c, float a = 1.f);
NVGcolor scale(NVGcolor c, float k);
NVGcolor alpha(NVGcolor c, float a);

/// Brightness of a single-LED state at time t (the blinking is done here).
float ledLevel(push::Led led, double t);
uint32_t triRgb(push::ButtonColor c);
/// Colour of a pad at time t (pulse and blink animations).
NVGcolor padColorAt(const push::PadState& s, double t);
inline bool padIsOff(const push::PadState& s) {
	return s.color == push::PushColor::Off && s.anim == push::PadAnim::Steady;
}

void text(NVGcontext* vg, const std::shared_ptr<window::Font>& font, math::Vec p, const char* s, float size,
          NVGcolor color, int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
/// Largest size <= `size` at which `s` is no wider than maxW.
float fitSize(NVGcontext* vg, const std::shared_ptr<window::Font>& font, const char* s, float size, float maxW);

/// A soft coloured halo around a lit control.
void glow(NVGcontext* vg, math::Rect r, float radius, NVGcolor color, float strength);
/// A rubber cap: rounded, slightly lit from above.
void key(NVGcontext* vg, math::Rect r, float radius, NVGcolor fill, bool lit);

// --- the Push ---------------------------------------------------------------
void body(NVGcontext* vg, math::Rect r, float radius);
/// Halo of a lit pad: draw those of the whole grid before the pads themselves,
/// so that a halo lies under the neighbouring pads.
void padHalo(NVGcontext* vg, math::Rect r, float radius, const push::PadState& s, double t);
void pad(NVGcontext* vg, math::Rect r, float radius, const push::PadState& s, double t, float pressure);
/// A tri-colour cap (the two rows under the display, the scene buttons).
/// Returns its brightness, for whoever writes on it.
float triButton(NVGcontext* vg, math::Rect r, push::TriState s, double t);
/// Largest legend that fits a cap: one or two lines, top-left, never above maxSize.
float legendSize(NVGcontext* vg, const std::shared_ptr<window::Font>& font, const char* const lines[2],
                 math::Vec cap, float maxSize);
void legend(NVGcontext* vg, const std::shared_ptr<window::Font>& font, math::Rect cap, const char* const lines[2],
            float size, NVGcolor color);
/// Scene button `index` (0 = top) with its note length printed on it.
void sceneButton(NVGcontext* vg, const std::shared_ptr<window::Font>& font, math::Rect r, int index,
                 push::TriState s, double t);

// --- the side strips --------------------------------------------------------
/// A section of a strip, its legend in the title band under the top border.
void frame(NVGcontext* vg, const std::shared_ptr<window::Font>& font, const pushpanel::Frame& f,
           const char* legend, NVGcolor legendColor = kTextMid);
/// The light disc under an input (Rack convention).
void well(NVGcontext* vg, math::Vec c);
/// The ring round an audio output.
void ring(NVGcontext* vg, math::Vec c, NVGcolor color);

}  // namespace pushdraw
