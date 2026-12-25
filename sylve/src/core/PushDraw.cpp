#include "PushDraw.hpp"

#include <algorithm>
#include <cmath>

using namespace push;

namespace pushdraw {

const NVGcolor kBody = nvgRGB(0x2b, 0x2b, 0x2e);
const NVGcolor kStripBg = nvgRGB(0x22, 0x23, 0x27);
const NVGcolor kPadOff = nvgRGB(0x3d, 0x3e, 0x43);
const NVGcolor kCapOff = nvgRGB(0x35, 0x36, 0x3a);
const NVGcolor kOutline = nvgRGB(0x14, 0x14, 0x17);
const NVGcolor kText = nvgRGB(0xe4, 0xe6, 0xea);
const NVGcolor kTextMid = nvgRGB(0xc2, 0xc5, 0xcb);
const NVGcolor kTextDim = nvgRGB(0x9a, 0x9d, 0xa4);
const NVGcolor kLegend = nvgRGB(0xc4, 0xc6, 0xcc);
const NVGcolor kLitText = nvgRGB(0x14, 0x14, 0x16);
const NVGcolor kWell = nvgRGB(0xd6, 0xd8, 0xdd);
const NVGcolor kGreen = nvgRGB(0x50, 0xe0, 0x60);

NVGcolor rgb(uint32_t c, float a) {
	return nvgRGBAf(((c >> 16) & 0xFF) / 255.f, ((c >> 8) & 0xFF) / 255.f, (c & 0xFF) / 255.f, a);
}

NVGcolor scale(NVGcolor c, float k) {
	return nvgRGBAf(c.r * k, c.g * k, c.b * k, c.a);
}

NVGcolor alpha(NVGcolor c, float a) {
	c.a = a;
	return c;
}

uint32_t triRgb(ButtonColor c) {
	switch (c) {
		case ButtonColor::Red: return 0xFF3A2A;
		case ButtonColor::Amber: return 0xFF9A1E;
		case ButtonColor::Yellow: return 0xFFE23C;
		case ButtonColor::Green: return 0x3CE85A;
		case ButtonColor::Off: break;
	}
	return 0x000000;
}

float ledLevel(Led led, double t) {
	bool on2Hz = std::fmod(t, 0.5) < 0.25;
	bool on1Hz = std::fmod(t, 1.0) < 0.5;
	switch (led) {
		case Led::Off: return 0.f;
		case Led::Dim: return 0.4f;
		case Led::DimBlinkSlow: return on1Hz ? 0.4f : 0.f;
		case Led::DimBlinkFast: return on2Hz ? 0.4f : 0.f;
		case Led::Full: return 1.f;
		case Led::FullBlinkSlow: return on1Hz ? 1.f : 0.f;
		case Led::Blink: return on2Hz ? 1.f : 0.f;
	}
	return 0.f;
}

/// Period in seconds of a pad animation (at 120 bpm, purely cosmetic).
static double animPeriod(PadAnim a) {
	switch (a) {
		case PadAnim::PulseFast: case PadAnim::BlinkFast: return 0.25;
		case PadAnim::PulseMedFast: case PadAnim::BlinkMedFast: return 0.375;
		case PadAnim::PulseQuarter: case PadAnim::BlinkQuarter: return 0.5;
		case PadAnim::PulseBeat: case PadAnim::BlinkBeat: return 1.0;
		case PadAnim::PulseTwoBeats: case PadAnim::BlinkTwoBeats: return 2.0;
		default: return 0.0;
	}
}

NVGcolor padColorAt(const PadState& s, double t) {
	NVGcolor c1 = rgb(paletteRgb(s.color));
	if (s.anim == PadAnim::Steady || s.anim == PadAnim::FadeInFast
	    || s.anim == PadAnim::FadeInMed || s.anim == PadAnim::FadeInSlow)
		return c1;
	NVGcolor c2 = rgb(paletteRgb(s.color2));
	double period = animPeriod(s.anim);
	double phase = std::fmod(t, period) / period;
	bool pulse = static_cast<uint8_t>(s.anim) <= static_cast<uint8_t>(PadAnim::PulseTwoBeats);
	if (pulse) {
		float k = 0.5f - 0.5f * std::cos(static_cast<float>(phase * 2.0 * M_PI));
		return nvgLerpRGBA(c1, c2, k);
	}
	return phase < 0.5 ? c1 : c2;
}

void text(NVGcontext* vg, const std::shared_ptr<window::Font>& font, Vec p, const char* s, float size,
          NVGcolor color, int align) {
	if (!font || font->handle < 0 || !s)
		return;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, size);
	nvgTextAlign(vg, align);
	nvgFillColor(vg, color);
	nvgText(vg, p.x, p.y, s, nullptr);
}

float fitSize(NVGcontext* vg, const std::shared_ptr<window::Font>& font, const char* s, float size, float maxW) {
	if (!font || font->handle < 0 || !s)
		return size;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, size);
	float w = nvgTextBounds(vg, 0, 0, s, nullptr, nullptr);
	return w > maxW && w > 0.f ? size * maxW / w : size;
}

void glow(NVGcontext* vg, Rect r, float radius, NVGcolor color, float strength) {
	if (strength <= 0.f)
		return;
	float spread = 6.f * strength;
	NVGpaint p = nvgBoxGradient(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, radius, spread * 2.f,
	                            alpha(color, 0.55f * strength), alpha(color, 0.f));
	nvgBeginPath(vg);
	nvgRect(vg, r.pos.x - spread * 2, r.pos.y - spread * 2, r.size.x + spread * 4, r.size.y + spread * 4);
	nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, radius);
	nvgPathWinding(vg, NVG_HOLE);
	nvgFillPaint(vg, p);
	nvgFill(vg);
}

void key(NVGcontext* vg, Rect r, float radius, NVGcolor fill, bool lit) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, radius);
	NVGpaint p = nvgLinearGradient(vg, r.pos.x, r.pos.y, r.pos.x, r.pos.y + r.size.y,
	                               scale(fill, lit ? 1.f : 1.15f), scale(fill, lit ? 0.82f : 0.9f));
	nvgFillPaint(vg, p);
	nvgFill(vg);
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 0.8f);
	nvgStroke(vg);
	// Highlight along the top edge.
	nvgBeginPath(vg);
	nvgRoundedRect(vg, r.pos.x + 1.5f, r.pos.y + 1.2f, r.size.x - 3.f, r.size.y * 0.35f, radius * 0.6f);
	nvgFillColor(vg, nvgRGBAf(1, 1, 1, lit ? 0.18f : 0.06f));
	nvgFill(vg);
}

// ---------------------------------------------------------------------------
// The Push
// ---------------------------------------------------------------------------
void body(NVGcontext* vg, Rect r, float radius) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, radius);
	nvgFillPaint(vg, nvgLinearGradient(vg, r.pos.x, r.pos.y, r.pos.x, r.pos.y + r.size.y,
	                                   scale(kBody, 1.08f), scale(kBody, 0.94f)));
	nvgFill(vg);
	// The edge of the casing: a dark line, a faint light one inside it.
	nvgStrokeColor(vg, kOutline);
	nvgStrokeWidth(vg, 1.f);
	nvgStroke(vg);
	nvgBeginPath(vg);
	nvgRoundedRect(vg, r.pos.x + 1.5f, r.pos.y + 1.5f, r.size.x - 3.f, r.size.y - 3.f, radius);
	nvgStrokeColor(vg, nvgRGBAf(1, 1, 1, 0.05f));
	nvgStroke(vg);
}

void padHalo(NVGcontext* vg, Rect r, float radius, const PadState& s, double t) {
	if (padIsOff(s))
		return;
	NVGcolor c = padColorAt(s, t);
	float lum = 0.3f * c.r + 0.6f * c.g + 0.1f * c.b;
	glow(vg, r, radius, c, math::clamp(lum * 1.2f, 0.15f, 1.f));
}

void pad(NVGcontext* vg, Rect r, float radius, const PadState& s, double t, float pressure) {
	bool off = padIsOff(s);
	key(vg, r, radius, off ? kPadOff : padColorAt(s, t), !off);
	if (pressure > 0.f) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, r.pos.x + 2.f, r.pos.y + 2.f, r.size.x - 4.f, r.size.y - 4.f, radius);
		nvgStrokeColor(vg, nvgRGBAf(1.f, 1.f, 1.f, 0.35f + 0.65f * pressure));
		nvgStrokeWidth(vg, 1.5f + 2.5f * pressure);
		nvgStroke(vg);
	}
}

float triButton(NVGcontext* vg, Rect r, TriState s, double t) {
	float k = ledLevel(s.led, t);
	NVGcolor c = rgb(triRgb(s.color));
	if (k > 0.f) {
		glow(vg, r, 2.f, c, k);
		key(vg, r, 2.f, scale(c, 0.35f + 0.65f * k), true);
	}
	else {
		key(vg, r, 2.f, kCapOff, false);
	}
	return k;
}

// A legend sits in the top-left corner of its cap, this far from the edges.
static constexpr float kLegendPadX = 1.8f, kLegendPadY = 1.2f;
static constexpr float kLegendLine = 0.95f;  // line pitch, in font sizes

float legendSize(NVGcontext* vg, const std::shared_ptr<window::Font>& font, const char* const lines[2],
                 Vec cap, float maxSize) {
	if (!font || font->handle < 0)
		return 0.f;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, 10.f);
	float w = 0.f;
	int n = 0;
	for (int i = 0; i < 2; i++)
		if (lines[i]) {
			n++;
			w = std::max(w, nvgTextBounds(vg, 0, 0, lines[i], nullptr, nullptr));
		}
	if (n == 0 || w <= 0.f)
		return 0.f;
	float byWidth = 10.f * (cap.x - 2.f * kLegendPadX) / w;
	float byHeight = (cap.y - 2.f * kLegendPadY) / (n * kLegendLine + 0.25f);
	return std::min(maxSize, std::min(byWidth, byHeight));
}

void legend(NVGcontext* vg, const std::shared_ptr<window::Font>& font, Rect cap, const char* const lines[2],
            float size, NVGcolor color) {
	if (size <= 0.f)
		return;
	// ALIGN_TOP starts at the ascender line, well above the capitals.
	float y = cap.pos.y + kLegendPadY - 0.12f * size;
	for (int i = 0; i < 2; i++)
		if (lines[i])
			text(vg, font, Vec(cap.pos.x + kLegendPadX, y + i * kLegendLine * size), lines[i], size, color,
			     NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
}

void sceneButton(NVGcontext* vg, const std::shared_ptr<window::Font>& font, Rect r, int index, TriState s,
                 double t) {
	float k = triButton(vg, r, s, t);
	const char* lines[2] = {pushlayout::kSceneLegend[index], nullptr};
	legend(vg, font, r, lines, legendSize(vg, font, lines, r.size, 7.5f), k > 0.5f ? kLitText : kLegend);
}

// ---------------------------------------------------------------------------
// The side strips
// ---------------------------------------------------------------------------
void frame(NVGcontext* vg, const std::shared_ptr<window::Font>& font, const pushpanel::Frame& f,
           const char* legend, NVGcolor legendColor) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, f.x, f.y, f.w, f.h, 4.f);
	nvgFillColor(vg, nvgRGBAf(1, 1, 1, 0.03f));
	nvgFill(vg);
	nvgStrokeWidth(vg, 1.f);
	nvgStrokeColor(vg, nvgRGBAf(1, 1, 1, 0.12f));
	nvgStroke(vg);
	if (legend)
		text(vg, font, Vec(f.x + 5.f, f.y + pushpanel::kTitleH / 2 + 0.5f), legend, 7.f, legendColor,
		     NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
}

void well(NVGcontext* vg, Vec c) {
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, pushpanel::kWellRadius);
	nvgFillColor(vg, kWell);
	nvgFill(vg);
}

void ring(NVGcontext* vg, Vec c, NVGcolor color) {
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, pushpanel::kPortRadius + 0.9f);
	nvgStrokeWidth(vg, 1.6f);
	nvgStrokeColor(vg, color);
	nvgStroke(vg);
}

}  // namespace pushdraw
