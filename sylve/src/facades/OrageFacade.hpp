#pragma once
// The panel of Push ORAGE (instruments/Orage.cpp includes this file after the
// module, in its own translation unit). ORAGE is no replica: the panel is drawn
// here in NanoVG.
//
// (2026-11-19, CERNES) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a violet-black wood, violet resin, lightning in the title
// band, the brand disc with seven rings; each family keeps the hue of its row
// of pads on the Push (push::paletteRgb of pushorage::kHue). 82 HP (58 before).
// The layout was thought again around what one plays (the numbers:
// core/cernes/OrageGeom.hpp):
//
//   the chain    (top, the first thing seen) the six families in the order
//                they run, each the map of its row of pads ("8 FILTER", the row
//                on the Push counted from the bottom) and its eight effects in
//                the order of the pads: dim at rest, in the family's hue when
//                they play, cream held, a dot latched; OFF / SOLO. A click on a
//                family = on / off
//   the storm    (top right) a transition (or a riser) as a rising arc, its
//                countdown inside, its kind under it; TENSION; what the slots
//                record / play, how many effects are latched or held
//   the editor   (left, magnified 1.5) everything the Push sets: the eight
//                tabs of Device, the bar UNDO REDO UNLATCH TAILS LATCH FX PRESET
//                USER; the knobs ENERGY, TRANS AMT, CEILING are in MACHINE
//   SCENES       the eight ORAGE scenes as keys (click = next bar, Shift =
//                now, held = store as the Push, right click = the menu); the mode or the
//                scene crossfader beside them
//   the scope    the master before (cream) and after (violet), left over
//                right, the spectrum under it; UNLATCH, MASTER INSERT (lit when
//                ORAGE is Core's master insert, no cable), what GATE plays
//   the foot     IN L / R, SC, ENERGY, GATE, SLOT, VOX; IMPACT, PROGRESS; OUT
//                L / R; MOD 1-4 with AMOUNT and target (right click = the menu
//                tab > control); CV OUT 1-2; what Push Core's encoders play on
//                ORAGE's page and the TRANS MAP
// Everything live reads what the audio thread publishes (Surface::shown:
// atomics). The ids of the params and the jacks did not change (the knobs
// ENERGY, TRANS AMT, CEILING left the panel on 2026-10-26: their params stay).
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "Look.hpp"  // (2026-11-19, CERNES)
#include "../core/cernes/OrageGeom.hpp"

namespace {

typedef Orage M;
namespace G = cernes::orageGeom;
const float kPanelWidth = G::kW;  // 1230 (870 before CERNES)
const float kH = RACK_GRID_HEIGHT;

inline const cernes::Identity& orageId() { return cernes::identity(cernes::kIdOrage); }
inline NVGcolor resin(float a = 1.f) { return cernes::rgb(orageId().resin, a); }

NVGcolor rgbOf(push::PushColor c, float alpha = 1.f) {
	uint32_t rgb = push::paletteRgb(c);
	return nvgRGBA((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, static_cast<unsigned char>(255.f * clamp(alpha, 0.f, 1.f)));
}
NVGcolor hueOf(int family, float alpha = 1.f) {
	return rgbOf(pushorage::kHue[family < 0 ? 0 : family % orage::kFamilies], alpha);
}

/// A lightning bolt from (x, y), `h` high, its branches (filled).
inline void boltShape(NVGcontext* vg, float x, float y, float h, float lean) {
	nvgMoveTo(vg, x, y);
	nvgLineTo(vg, x + lean * h - 0.16f * h, y + 0.45f * h);
	nvgLineTo(vg, x + lean * h + 0.02f * h, y + 0.43f * h);
	nvgLineTo(vg, x + 2.f * lean * h - 0.12f * h, y + h);
	nvgLineTo(vg, x + lean * h + 0.16f * h, y + 0.36f * h);
	nvgLineTo(vg, x + lean * h - 0.01f * h, y + 0.38f * h);
	nvgLineTo(vg, x + 0.12f * h, y);
	nvgClosePath(vg);
}

/// The motif of the band: a line of clouds at the top, bolts falling from it
/// (a glow, the bolt), thin forks beside.
inline void orageMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	NVGcolor res = rgb(id.resin);
	Rand r(0x0BA6Eu);
	// (2026-11-20) The clouds feathered (soft puffs, thinner at both ends):
	// the hard ellipses made a muddy strip.
	const float span = std::max(1.f, x1 - x0);
	for (float x = x0 + 20.f; x < x1 - 20.f; x += r.in(26.f, 40.f)) {
		float fade = std::sin(float(M_PI) * (x - x0) / span);
		float cy = r.in(0.f, 4.f), rad = r.in(16.f, 26.f);
		nvgBeginPath(vg);
		nvgCircle(vg, x, cy, rad);
		nvgFillPaint(vg, nvgRadialGradient(vg, x, cy, rad * 0.2f, rad, alpha(res, 0.07f * fade), alpha(res, 0.f)));
		nvgFill(vg);
	}
	for (float x = x0 + r.in(20.f, 50.f); x < x1 - 10.f; x += r.in(70.f, 120.f)) {
		float bh = r.in(h * 0.7f, h * 0.95f), lean = r.in(-0.08f, 0.08f);
		nvgBeginPath(vg);
		boltShape(vg, x, 3.f, bh, lean);
		nvgStrokeColor(vg, alpha(res, 0.10f));
		nvgStrokeWidth(vg, 3.f);
		nvgLineJoin(vg, NVG_ROUND);
		nvgStroke(vg);
		nvgFillColor(vg, alpha(res, 0.16f));
		nvgFill(vg);
		// A fork.
		float fx = x + lean * bh, fy = 3.f + bh * 0.42f;
		nvgBeginPath(vg);
		nvgMoveTo(vg, fx, fy);
		nvgLineTo(vg, fx + r.in(6.f, 10.f), fy + bh * 0.2f);
		nvgLineTo(vg, fx + r.in(8.f, 14.f), fy + bh * 0.35f);
		nvgStrokeColor(vg, alpha(res, 0.10f));
		nvgStrokeWidth(vg, 0.8f);
		nvgStroke(vg);
	}
}

inline float inX(int i) { return G::kInX + i * G::kInPitch; }
inline float outX(int i) { return G::kOutX + i * G::kOutPitch; }
inline float mainX(int i) { return G::kMainX + i * G::kMainPitch; }
inline float modX(int i) { return G::kModX + i * G::kModPitch; }
inline float cvX(int o) { return G::kCvX + o * G::kCvPitch; }
inline float cardX(int pos) { return G::kChainX + G::kCardX + pos * G::kCardPitch; }
const float kCardTop = G::kChainY + G::kCardY;

// --- the painted panel (once, in a framebuffer) --------------------------------------------
void paintPanel(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = orageId();
	plate(vg, G::kW, kPanelH, id);
	header(vg, G::kW, id, "effects and transitions  \xC2\xB7  on the master", -1.f, orageMotif);
	well(vg, G::kChainX, G::kChainY, G::kChainW, G::kChainH, 8.f);
	well(vg, G::kEditorX, G::kRow2Y, G::kEditorW, G::kRow2H, 8.f);
	well(vg, G::kScopeX, G::kScopeY, G::kScopeW, G::kScopeH, 6.f);
	// The storm: the arc's track, TENSION.
	nvgBeginPath(vg);
	nvgArc(vg, G::kArcCx, G::kArcCy, G::kArcR, 0.75f * M_PI, 2.25f * M_PI, NVG_CW);
	nvgStrokeColor(vg, nvgRGBA(0, 0, 0, 150));
	nvgStrokeWidth(vg, 6.f);
	nvgLineCap(vg, NVG_ROUND);
	nvgStroke(vg);
	nvgLineCap(vg, NVG_BUTT);
	section(vg, G::kTensionX, G::kTensionTitleY, "TENSION", G::kW - kMargin);
	section(vg, G::kRightX, G::kSceneTitleY, "SCENES", G::kModeX - 10.f);
	// The scope's words.
	text(vg, G::kScopeX + 9.f, G::kScopeY + 18.f, "L", kFontSection, faint());
	text(vg, G::kScopeX + 9.f, G::kScopeY + 40.f, "R", kFontSection, faint());
	text(vg, G::kScopeX + G::kScopeW - 10.f, G::kScopeY + 9.f, "AFTER", kFontSection, resin(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	text(vg, G::kScopeX + G::kScopeW - 56.f, G::kScopeY + 9.f, "BEFORE", kFontSection, dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	// The foot: the inputs in cream, the outputs in the resin.
	static const char* const ins[7] = {"IN L", "IN R", "SC", "ENERGY", "GATE", "SLOT", "VOX"};
	const float ly = G::kFootLabelY;
	for (int i = 0; i < 7; i++)
		text(vg, inX(i), ly, ins[i], kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, outX(0), ly, "IMPACT", kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, outX(1), ly, "PROGRESS", kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, mainX(0), ly, "L", kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, mainX(1), ly, "R", kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	char n[16];
	for (int i = 0; i < core::kModIns; i++) {
		std::snprintf(n, sizeof(n), "MOD %d", i + 1);
		text(vg, modX(i) + G::kTrimDX / 2.f, ly, n, kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int o = 0; o < core::kCvOuts; o++) {
		std::snprintf(n, sizeof(n), "CV %d", o + 1);
		text(vg, cvX(o), ly, n, kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	const float y0 = G::kFootY + 4.f, y1 = kPanelH - 10.f;
	vline(vg, (inX(6) + outX(0)) / 2.f, y0, y1, ink(0.08f));
	vline(vg, (outX(1) + mainX(0)) / 2.f + 4.f, y0, y1, ink(0.08f));
	vline(vg, (mainX(1) + modX(0)) / 2.f, y0, y1, ink(0.08f));
	vline(vg, (modX(3) + G::kTrimDX + cvX(0)) / 2.f, y0, y1, ink(0.08f));
	vline(vg, G::kLinesX - 14.f, y0, y1, ink(0.08f));
}

/// A place of the panel that answers a click (a family, UNLATCH):
/// the drawing is the display's; the click goes to the module as an ask.
struct Hit : widget::OpaqueWidget {
	std::function<void(bool shift)> click;
	void onButton(const event::Button& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && click) {
			click((e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT);
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
};

/// A family of the chain: its name = the family heard or not (Track, row 1); one
/// of its effects = taken, again = let go (Shift + its pad).
struct ChainHit : widget::OpaqueWidget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// An effect by its name.
	bool spot(const char* word, math::Rect& out) override {
		for (int k = 0; module && k < orage::kPerFamily; k++)
			if (same(orage::kFx[family() * orage::kPerFamily + k].name, word))
				return place(this, math::Rect(Vec(5.f + (k % 2) * (box.size.x / 2.f), G::kFxRow0 + G::kFxRowPitch * (k / 2) - 7.f), Vec(box.size.x / 2.f - 8.f, 14.f)), out);
		return false;
	}
#endif
	M* module = nullptr;
	int pos = 0;
	Vec at = Vec(-1.f, -1.f);
	/// The effect under `p` (0-7), -1 = the title.
	static int cell(Vec p) {
		int row = static_cast<int>(std::floor((p.y - (G::kFxRow0 - G::kFxRowPitch / 2.f)) / G::kFxRowPitch));
		return p.y < G::kFxRow0 - G::kFxRowPitch / 2.f ? -1 : clamp(row, 0, 3) * 2 + (p.x >= G::kCardW / 2.f ? 1 : 0);
	}
	int family() const { return orage::kOrder[clamp(module->surface_->shown.order.load(std::memory_order_relaxed), 0, orage::kOrders - 1)][pos]; }
	void onButton(const event::Button& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && module) {
			int k = cell(e.pos);
			if (k < 0)
				module->askFamily.fetch_or(1u << family(), std::memory_order_acq_rel);
			else
				module->surface_->editor.act(pushorage::PA_LATCH, family() * orage::kPerFamily + k);
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void onHover(const HoverEvent& e) override {
		at = e.pos;
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		at = Vec(-1.f, -1.f);
		OpaqueWidget::onLeave(e);
	}
	void draw(const DrawArgs& args) override {  // what a click would take
		if (at.x < 0.f || !module)
			return;
		int k = cell(at);
		if (k < 0)
			cernes::rrect(args.vg, 4.f, 5.f, box.size.x - 8.f, 19.f, 4.f, cernes::ink(0.09f));
		else
			cernes::rrect(args.vg, 5.f + (k % 2) * (box.size.x / 2.f), G::kFxRow0 + G::kFxRowPitch * (k / 2) - 7.f, box.size.x / 2.f - 8.f, 14.f, 3.f, cernes::ink(0.09f));
	}
};

// --- the live part ---------------------------------------------------------------------------
struct OrageDisplay : widget::Widget {
	M* module = nullptr;
	float preSpec[24] = {}, postSpec[24] = {};
	// (2026-11-20, perf GPU, 2) the bands worked out every other frame (the scope
	// is painted at 30 Hz at most); the smoothing goes on at each frame towards
	// the last ones worked out (drawing, not sound).
	float preLast[24] = {}, postLast[24] = {};
	unsigned spectrumFrame = 0;
	static void smoothTo(float* out, const float* last) {
		for (int b = 0; b < 24; b++) {
			float v = last[b];
			out[b] = v > out[b] ? v : out[b] * 0.88f + v * 0.12f;
			if (v == 0.f && out[b] < 1e-4f)
				out[b] = 0.f;
		}
	}

	/// Another machine is on the screen: Sylve hides this one's panel, Rack steps its
	/// widgets all the same. Nothing is worked out for a picture nobody sees.
	static bool offScreen(const widget::Widget* w) {
		for (; w; w = w->parent)
			if (!w->visible)
				return true;
		return false;
	}
	float bandSr = 0.f, bandW[24] = {};  // the 24 bands' coefficients, for that sample rate
	/// Goertzel energy of 24 bands (log, 40 Hz to 16 kHz) over the last 512
	/// samples of a ring, smoothed for the eye.
	void spectrum(const std::atomic<float>* ringL, const std::atomic<float>* ringR, int pos, float* out, float sr, float* last) {
		const int n = 512;
		static float win[512];
		static bool made = false;
		if (!made) {
			for (int i = 0; i < n; i++)
				win[i] = 0.5f - 0.5f * std::cos(2.f * M_PI * i / (n - 1));
			made = true;
		}
		float x[512];
		bool silent = true;
		for (int i = 0; i < n; i++) {
			int k = (pos - n + i + pushorage::Shown::kRing) % pushorage::Shown::kRing;
			x[i] = 0.5f * (ringL[k].load(std::memory_order_relaxed) + ringR[k].load(std::memory_order_relaxed)) * win[i];
			silent = silent && x[i] == 0.f;
		}
		// (2026-11-20, perf GPU) a silent window gives v = 0 in every band (-130 dB
		// below): the bands only sink, and under 1e-4 (0.01 px) they are 0, so
		// that a silent screen stops painting.
		if (silent) {
			for (int b = 0; b < 24; b++) {
				last[b] = 0.f;
				out[b] = out[b] * 0.88f;
				if (out[b] < 1e-4f)
					out[b] = 0.f;
			}
			return;
		}
		if (sr != bandSr) {
			bandSr = sr;
			for (int b = 0; b < 24; b++) {
				float hz = 40.f * std::pow(400.f, b / 23.f);
				bandW[b] = 2.f * std::cos(2.f * M_PI * hz / sr);
			}
		}
		for (int b = 0; b < 24; b++) {
			const float w = bandW[b];
			float s1 = 0.f, s2 = 0.f;
			for (int i = 0; i < n; i++) {
				float s0 = x[i] + w * s1 - s2;
				s2 = s1;
				s1 = s0;
			}
			float p = s1 * s1 + s2 * s2 - w * s1 * s2;
			float db = 10.f * std::log10(std::max(p, 1e-9f)) - 40.f;
			float v = clamp((db + 40.f) / 60.f, 0.f, 1.f);
			last[b] = v;
			out[b] = v > out[b] ? v : out[b] * 0.88f + v * 0.12f;
		}
	}

	void drawScope(NVGcontext* vg, const pushorage::Shown* sh, int pos) {
		using namespace cernes;
		const int n = pushorage::Shown::kRing;
		const float x0 = G::kScopeX + 20.f, x1 = G::kScopeX + G::kScopeW - 8.f;
		const float laneH = 18.f;
		for (int ch = 0; ch < 2; ch++) {
			float cy = G::kScopeY + 18.f + ch * 22.f;
			hline(vg, x0, x1, cy, ink(0.06f));
			for (int which = 0; which < 2; which++) {
				nvgBeginPath(vg);
				const int pts = 200;
				for (int i = 0; i < pts; i++) {
					float v;
					if (sh) {
						const std::atomic<float>* ring = which == 0 ? (ch ? sh->preR : sh->preL) : (ch ? sh->postR : sh->postL);
						int k = (pos - n + i * (n / pts) + n) % n;
						v = clamp(ring[k].load(std::memory_order_relaxed) / 10.f, -1.f, 1.f);
					}
					else {  // the module browser: a beat, the after a little louder
						float u = i / static_cast<float>(pts);
						v = (which ? 0.75f : 0.5f) * std::sin(u * 60.f + ch) * std::exp(-std::fmod(u * 4.f, 1.f) * 3.f);
					}
					float px = x0 + (x1 - x0) * i / (pts - 1);
					float py = cy - v * laneH * 0.5f;
					if (i == 0)
						nvgMoveTo(vg, px, py);
					else
						nvgLineTo(vg, px, py);
				}
				nvgStrokeColor(vg, which == 0 ? ink(0.35f) : resin());
				nvgStrokeWidth(vg, which == 0 ? 0.9f : 1.3f);
				nvgStroke(vg);
			}
		}
		// The spectrum under it: after in violet, before a cream line.
		float base = G::kScopeY + G::kScopeH - 5.f, top = G::kScopeY + 54.f;
		float bw = (x1 - x0) / 24.f;
		for (int b = 0; b < 24; b++) {
			float x = x0 + b * bw;
			float post = sh ? postSpec[b] : 0.6f * std::exp(-(b - 6.f) * (b - 6.f) / 40.f) + 0.1f;
			float pre = sh ? preSpec[b] : post * 0.8f;
			float h = (base - top) * post;
			rrect(vg, x + 1.f, base - h, bw - 2.f, h, 1.f, resin(0.7f));
			hline(vg, x + 1.f, x + bw - 1.f, base - (base - top) * pre, ink(0.5f));
		}
	}

	void drawStorm(NVGcontext* vg, const pushorage::Shown* sh) {
		using namespace cernes;
		int kind = sh ? sh->kind.load(std::memory_order_relaxed) : 0;
		float p = sh ? clamp(sh->progress.load(std::memory_order_relaxed), 0.f, 1.f) : 0.f;
		float left = sh ? sh->barsLeft.load(std::memory_order_relaxed) : 0.f;
		bool on = kind > 0 || p > 0.f;
		const float cx = G::kArcCx, cy = G::kArcCy, r = G::kArcR;
		if (on && p > 0.f) {
			float a0 = 0.75f * M_PI, a1 = a0 + 1.5f * M_PI * p;
			nvgBeginPath(vg);
			nvgArc(vg, cx, cy, r, a0, a1, NVG_CW);
			nvgStrokeColor(vg, resin(0.3f));
			nvgStrokeWidth(vg, 11.f);
			nvgLineCap(vg, NVG_ROUND);
			nvgStroke(vg);
			nvgBeginPath(vg);
			nvgArc(vg, cx, cy, r, a0, a1, NVG_CW);
			nvgStrokeColor(vg, p > 0.9f ? ink() : resin());
			nvgStrokeWidth(vg, 4.f);
			nvgStroke(vg);
			nvgLineCap(vg, NVG_BUTT);
			light(vg, cx + r * std::cos(a1), cy + r * std::sin(a1), true, ink(), 3.5f);
		}
		static const char* kNames[5] = {"RISER", "BUILD", "CUT", "BREAKDOWN", "FADE"};
		char buf[32];
		if (on) {
			std::snprintf(buf, sizeof(buf), "%.1f", left);
			text(vg, cx, cy - 4.f, buf, 26.f, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, cx, cy + 15.f, "BARS", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
			text(vg, cx, cy + r + 4.f, kNames[kind < 0 || kind > 4 ? 0 : kind], kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		else {
			text(vg, cx, cy, "CALM", kFontScreen, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 1.f);
		}
		// TENSION.
		float e = sh ? clamp(sh->energy.load(std::memory_order_relaxed), 0.f, 1.f) : 0.35f;
		const float gx = G::kTensionX, gw = G::kW - kMargin - gx, gy = G::kTensionY;
		rrect(vg, gx, gy - 4.f, gw, 8.f, 4.f, nvgRGBA(0, 0, 0, 130));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, gx, gy - 4.f, std::max(8.f, gw * e), 8.f, 4.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, resin(0.35f), ink()));
		nvgFill(vg);
		// The slots, what is latched and held.
		int rec = sh ? sh->slotRecording.load(std::memory_order_relaxed) : -1, play = sh ? sh->slotPlaying.load(std::memory_order_relaxed) : -1;
		if (rec >= 0)
			std::snprintf(buf, sizeof(buf), "REC  T%d", rec + 1);
		else if (play >= 0)
			std::snprintf(buf, sizeof(buf), "T%d  PLAYS", play + 1);
		else
			std::snprintf(buf, sizeof(buf), "NO SLOT PLAYING");
		// (2026-11-20, retouche) The state in plain words, at the screen size (13 px).
		const float sw = gw - 14.f;
		light(vg, gx + 4.f, G::kStateY, rec >= 0 || play >= 0, rec >= 0 ? rgb(kRec) : resin(), 3.5f);
		textCut(vg, gx + 14.f, G::kStateY + 0.5f, buf, kFontScreen, rec >= 0 ? rgb(kRec) : play >= 0 ? ink() : faint(), sw);
		uint64_t lat = sh ? sh->latched.load(std::memory_order_relaxed) : 0, held = sh ? sh->held.load(std::memory_order_relaxed) : 0;
		int nl = 0, nh = 0;
		for (int e2 = 0; e2 < orage::kEffects; e2++) {
			nl += (lat >> e2) & 1u;
			nh += (held >> e2) & 1u;
		}
		if (!nl && !nh)
			std::snprintf(buf, sizeof(buf), "NOTHING LATCHED");
		else if (!nh)
			std::snprintf(buf, sizeof(buf), "%d LATCHED", nl);
		else if (!nl)
			std::snprintf(buf, sizeof(buf), "%d HELD", nh);
		else
			std::snprintf(buf, sizeof(buf), "%d LATCHED  \xC2\xB7  %d HELD", nl, nh);
		textCut(vg, gx + 14.f, G::kStateY + 20.f, buf, kFontScreen, nl || nh ? ink() : faint(), sw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		// The order of the chain, in words (the cards on the left run in it).
		static const char* const kOrderWords[orage::kOrders] = {"FILTER FIRST", "REPEAT FIRST", "DESTROY LAST"};
		int order = sh ? clamp(sh->order.load(std::memory_order_relaxed), 0, orage::kOrders - 1) : 0;
		textCut(vg, gx + 14.f, G::kStateY + 40.f, kOrderWords[order], kFontScreen, dim(), sw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
	}

	void drawChain(NVGcontext* vg, const pushorage::Shown* sh) {
		using namespace cernes;
		uint64_t act = sh ? sh->active.load(std::memory_order_relaxed) : 0;
		uint64_t lat = sh ? sh->latched.load(std::memory_order_relaxed) : 0;
		uint64_t held = sh ? sh->held.load(std::memory_order_relaxed) : 0;
		uint32_t vars = sh ? sh->variants.load(std::memory_order_relaxed) : 0;  // (v4 balayage)
		uint32_t famOn = sh ? sh->famOn.load(std::memory_order_relaxed) : 0x3Fu, solo = sh ? sh->solo.load(std::memory_order_relaxed) : 0u;
		int order = sh ? clamp(sh->order.load(std::memory_order_relaxed), 0, orage::kOrders - 1) : 0;
		const float w = G::kCardW, h = G::kCardH;
		for (int s = 0; s < orage::kFamilies; s++) {
			int f = orage::kOrder[order][s];
			float x = cardX(s), y = kCardTop;
			uint64_t mask = uint64_t(0xFF) << (f * orage::kPerFamily);
			bool lit = (act & mask) != 0;
			bool off = !((famOn >> f) & 1u), soloed = (solo >> f) & 1u;
			NVGcolor hue = hueOf(f);
			float dimA = off ? 0.45f : 1.f;
			rrect(vg, x, y, w, h, 6.f, lit ? hueOf(f, 0.13f) : ink(0.035f));
			if (lit)
				rstroke(vg, x, y, w, h, 6.f, hueOf(f, 0.85f), 1.4f);
			rrect(vg, x + 8.f, y + 9.f, 3.f, 12.f, 1.5f, hueOf(f, lit ? 1.f : 0.6f * dimA));
			char title[16];
			std::snprintf(title, sizeof(title), "%d  %s", pushorage::rowOf(f * orage::kPerFamily) + 1, orage::kFamilyNames[f]);
			text(vg, x + 16.f, y + 15.f, title, kFontLabel, hueOf(f, lit ? 1.f : 0.8f * dimA), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
			if (off || soloed)
				text(vg, x + w - 8.f, y + 15.f, off ? "OFF" : "SOLO", kFontSection, off ? rgb(kMute) : rgb(kSolo), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			for (int k = 0; k < orage::kPerFamily; k++) {
				int e = f * orage::kPerFamily + k;
				bool a = (act >> e) & 1u, l = (lat >> e) & 1u, hd = (held >> e) & 1u;
				float ex = x + 10.f + (k % 2) * (w / 2.f), ey = y + G::kFxRow0 + G::kFxRowPitch * (k / 2);
				NVGcolor c = hd ? ink() : (a || l) ? hue : hueOf(f, 0.42f * dimA);
				// (v4 balayage) A favourite's variant playing: its name ("SIREN UP", "SHEPARD").
				int fv = pushorage::shownVariant(vars, e);
				const char* nm = fv >= 0 ? pushorage::kFavVar[fv].name : orage::kFx[e].name;
				text(vg, ex, ey, nm, kFontLabel, c);
				if (l)
					disc(vg, ex + width(vg, nm, kFontLabel) + 4.f, ey, 1.8f, hue);
			}
			if (s < orage::kFamilies - 1) {
				float ax = x + w + 3.f, ay = y + h / 2.f, ag = G::kCardPitch - w - 6.f;
				NVGcolor c = lit ? ink(0.8f) : ink(0.25f);
				hline(vg, ax, ax + ag - 1.f, ay, c);
				nvgBeginPath(vg);
				nvgMoveTo(vg, ax + ag - 4.f, ay - 3.f);
				nvgLineTo(vg, ax + ag, ay);
				nvgLineTo(vg, ax + ag - 4.f, ay + 3.f);
				nvgStrokeColor(vg, c);
				nvgStrokeWidth(vg, 1.f);
				nvgStroke(vg);
			}
		}
	}

	void drawScenes(NVGcontext* vg, const pushorage::Shown* sh) {
		using namespace cernes;
		uint32_t used = sh ? sh->scenesUsed.load(std::memory_order_relaxed) : 0x0Fu;
		int now = sh ? sh->sceneNow.load(std::memory_order_relaxed) : 0, next = sh ? sh->sceneNext.load(std::memory_order_relaxed) : -1;
		bool blink = std::fmod(system::getTime(), 0.5) < 0.25;
		for (int b = 0; b < 8; b++) {  // (patterns32) the rack's page shown: "B3"
			const int s = session::buttonPattern(b);
			bool u = (used >> s) & 1u;
			char buf[4];
			std::snprintf(buf, sizeof(buf), "%s", session::sceneTag(s));
			bool isNow = s == now && u, isNext = s == next && blink;
			key(vg, G::kRightX + b * G::kScenePitch, G::kSceneY, G::kSceneW, G::kSceneH, isNow || isNext, isNow ? resin() : resin(0.55f), buf, kFontLabel, !u);
		}
		static const char* kModes[3] = {"NOTE", "CLIP", "TRACK"};
		int mode = sh ? clamp(sh->mode.load(std::memory_order_relaxed), 0, 2) : 0;
		float xf = sh ? sh->xfade.load(std::memory_order_relaxed) : -1.f;
		const float fx = G::kModeX, fw = G::kW - kMargin - fx, my = G::kSceneY + G::kSceneH / 2.f;
		if (xf >= 0.f) {
			// The scene crossfader: how far from the scene that played to the one to come.
			text(vg, fx, G::kSceneTitleY, "XFADE", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
			rrect(vg, fx, my - 4.f, fw, 8.f, 4.f, nvgRGBA(0, 0, 0, 130));
			rrect(vg, fx, my - 4.f, std::max(8.f, fw * clamp(xf, 0.f, 1.f)), 8.f, 4.f, resin());
		}
		else {
			text(vg, fx, G::kSceneTitleY, "MODE", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
			text(vg, fx, my + 0.5f, kModes[mode], kFontScreen, resin());
		}
	}

	void drawSide(NVGcontext* vg, const pushorage::Shown* sh) {
		using namespace cernes;
		bool any = sh && sh->latched.load(std::memory_order_relaxed) != 0;
		key(vg, G::kSideX, G::kUnlatchY, G::kSideW, G::kUnlatchH, any, rgb(kSolo), "UNLATCH", kFontLabel, !any && sh);
		bool ins = module && module->insertOn.load(std::memory_order_relaxed);
		// (2026-11-20, retouche) In plain words, at the screen size (13 px).
		const float sw = G::kSideW - 15.f;
		light(vg, G::kSideX + 5.f, G::kInsertLineY, ins, resin(), 3.5f);
		textCut(vg, G::kSideX + 15.f, G::kInsertLineY + 0.5f, ins ? "ON CORE'S MASTER" : "NOT ON THE MASTER", kFontScreen, ins ? ink() : faint(), sw);
		char buf[48];
		std::snprintf(buf, sizeof(buf), "GATE PLAYS %s", orage::kFx[module ? module->surface_->gateFx : 0].name);
		textCut(vg, G::kSideX + 15.f, G::kGateLineY + 0.5f, buf, kFontScreen, dim(), sw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
	}

	/// The foot, right: what Push Core's encoders play on ORAGE's page (the
	/// machine whose deck is open, core/LiveLanes.hpp) and the TRANS MAP (the
	/// slot each Session transition plays; "+" = with ORAGE's own sound).
	void drawDeckAndMap(NVGcontext* vg) {
		using namespace cernes;
		// (2026-11-20, retouche) In plain words, at the screen size: TRANSITIONS
		// lists only the Session transitions given a slot ("BUILT-IN SOUNDS"
		// when none is); the line of Core's knobs shows only when they play
		// another machine's deck (ORAGE's own page says nothing new).
		const char* who = nullptr;
		int pins = 0;
		std::vector<std::string> mapped;
		if (module) {
			int64_t on = module->lanes_.deckOn.load(std::memory_order_relaxed);
			pins = module->lanes_.deckPins.load(std::memory_order_relaxed);
			if (on >= 0)
				core::Registry::get().forEach([&](Instrument* inst) {
					if (!who && inst->id == on)
						who = inst->pushName();
				});
			static const char* kK[5] = {"", "BUILD", "CUT", "BREAK", "FADE"};
			const pushorage::Surface& s = *module->surface_;
			for (int k = 1; k < 5; k++) {
				int sl = s.mapSlot[k];
				if (sl >= 0 && sl < orage::kSlots)
					mapped.push_back(string::f("%s \xE2\x80\xBA T%d", kK[k], sl + 1));
			}
		}
		const float x = G::kLinesX, xw = G::kW - kMargin - x;
		text(vg, x, G::kFootLabelY, "TRANSITIONS", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		float y = G::kFootLabelY + 18.f;
		if (mapped.empty()) {
			textCut(vg, x, y, "BUILT-IN SOUNDS", kFontScreen, faint(), xw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
			y += 17.f;
		}
		for (size_t i = 0; i < mapped.size(); i += 2) {
			std::string line = mapped[i] + (i + 1 < mapped.size() ? "   " + mapped[i + 1] : std::string());
			textCut(vg, x, y, line.c_str(), kFontScreen, ink(), xw);
			y += 17.f;
		}
		if (who && y < G::kFootLabelY + 50.f) {
			std::string enc = string::f("KNOBS \xE2\x80\xBA %s%s", who, pins > 0 ? string::f("  (%d pinned)", pins).c_str() : "");
			textCut(vg, x, y, enc.c_str(), kFontScreen, resin(), xw);
		}
	}

	// (2026-11-19, r4 perf, screens) The two spectra (and their smoothing) at each
	// frame; the picture painted into a framebuffer at 30 Hz at most, again only
	// when what it shows changed.
	facade::FbCache cache{1.f / 30.f};
	/// (2026-11-20, perf GPU) The scope and the spectrum in a framebuffer of
	/// their own (OrageScope, over it, at 30 Hz while it sounds); the rest (the
	/// chain, the storm, the scenes, the words) again only when it changes. The
	/// whole screen, its 220 letters, was painted again 30 times a second.
	bool scopeApart = false;
	void step() override {
		if (offScreen(this))
			return;
		core::PaintSig g;
		bool waits = false;  // a scene waits for the bar: its button blinks
		if (module) {
			const pushorage::Shown& sh = module->surface_->shown;
			waits = sh.sceneNext.load(std::memory_order_relaxed) >= 0;
			int pos = sh.ringPos.load(std::memory_order_relaxed);
			float sr = module->surface_->sr;
			if ((spectrumFrame++ & 1) == 0) {
				spectrum(sh.preL, sh.preR, pos, preSpec, sr, preLast);
				spectrum(sh.postL, sh.postR, pos, postSpec, sr, postLast);
			}
			else {
				smoothTo(preSpec, preLast);
				smoothTo(postSpec, postLast);
			}
			if (scopeApart) {  // not the rings, not where they are written
				const char* a = reinterpret_cast<const char*>(&sh.active);
				g.addBytes(a, reinterpret_cast<const char*>(&sh + 1) - a);
			}
			else {
				g.addBytes(&sh, sizeof(sh));
				g.addBytes(preSpec, sizeof(preSpec));
				g.addBytes(postSpec, sizeof(postSpec));
			}
			g.addBool(module->insertOn.load(std::memory_order_relaxed));
			g.add(static_cast<uint32_t>(module->lanes_.deckOn.load(std::memory_order_relaxed)));
			g.addInt(module->lanes_.deckPins.load(std::memory_order_relaxed));
			g.addInt(module->surface_->gateFx);
			const pushorage::Surface& s = *module->surface_;
			g.addBytes(s.mapSlot, sizeof(s.mapSlot));
			g.addBytes(s.mapOnly, sizeof(s.mapOnly));
		}
		if (waits)
			g.addBlink(system::getTime(), 0.5);
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
		widget::Widget::draw(args);  // OrageScope (the framebuffer is hidden)
	}
	void paint(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		const pushorage::Shown* sh = module ? &module->surface_->shown : nullptr;
		int pos = sh ? sh->ringPos.load(std::memory_order_relaxed) : 0;
		drawChain(vg, sh);
		drawStorm(vg, sh);
		drawScenes(vg, sh);
		if (!scopeApart)
			drawScope(vg, sh, pos);
		drawSide(vg, sh);
		drawDeckAndMap(vg);
	}
};

/// (2026-11-20, perf GPU) ORAGE's scope and spectrum, over the display, in a
/// framebuffer of their own at 30 Hz at most, again only when the rings or the
/// bands moved (nothing else of the display overlaps them).
struct OrageScope : widget::Widget {
	OrageDisplay* d = nullptr;
	facade::FbCache cache{1.f / 30.f};
	void step() override {
		if (OrageDisplay::offScreen(this))
			return;
		core::PaintSig g;
		if (d && d->module) {
			const pushorage::Shown& sh = d->module->surface_->shown;
			const std::memory_order r = std::memory_order_relaxed;
			int pos = sh.ringPos.load(r);
			const int n = pushorage::Shown::kRing;
			bool heard = false;
			for (int i = 0; i < n && !heard; i++)
				heard = sh.preL[i].load(r) != 0.f || sh.preR[i].load(r) != 0.f || sh.postL[i].load(r) != 0.f || sh.postR[i].load(r) != 0.f;
			if (heard) {  // a silent ring draws the same flat lines wherever it is written
				g.addInt(pos);
				g.addBytes(sh.preL, sizeof(sh.preL)), g.addBytes(sh.preR, sizeof(sh.preR));
				g.addBytes(sh.postL, sizeof(sh.postL)), g.addBytes(sh.postR, sizeof(sh.postR));
			}
			g.addBytes(d->preSpec, sizeof(d->preSpec));
			g.addBytes(d->postSpec, sizeof(d->postSpec));
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		if (!d)
			return;
		const pushorage::Shown* sh = d->module ? &d->module->surface_->shown : nullptr;
		d->drawScope(args.vg, sh, sh ? sh->ringPos.load(std::memory_order_relaxed) : 0);
	}
};

const facade::Help kOrageHelp = {
	"ORAGE · performance effects and the sound of the transitions, on the master",
	"No cable: ORAGE is Push Core's master insert. Or cable Core's Main out into IN L/R and OUT L/R to the interface. "
	"Or on a send of Core, no cable: menu On a send bus of Push Core = Send A > Return A (or B, C, D), SEND on",
	{
		"With the mouse: in the chain on the panel, a click on an effect keeps it on, another lets it go; a click on the title of a box "
		"is its whole family. Below the tabs: GEN writes the transition of the slot shown, MODEL chooses its shape (BUILD, CUT, BREAKDOWN, "
		"FADE, or GEN in a style); it plays from the next bar. SLOTS: a slot written plays, an empty one offers the same choices.",
		"Note: rows 3-8 of pads (from the bottom) are 48 effects, a family a row: filters, repeats, space, destroy, risers, cuts. "
		"Hold = on, let go = off; Shift + pad = latched. Press harder = deeper; hit harder = it comes in faster. Several at once "
		"run in a fixed order, shown on the display and on the panel. The bottom line of the display names the eight pads of the row "
		"touched last; Shift held = the map of the rows. Each box of the chain on the panel is the map of its row.",
		"Encoders (Note): 1-4 the controls of the effect held (or touched last), 5 TENSION, 6 COLOR (the DJ filter: left low-pass, "
		"right high-pass, centre a wire), 7 the depth of its LFO, 8 ECHO (a throw into DELAY, then DUB). "
		"Touch strip = the dose of what is held; nothing held, TENSION (high-pass, drive, space: the build-up). Shift + strip = the "
		"scene crossfader: from what plays to the next scene (tap a scene button while touching it to choose); let go at the right "
		"end = that scene. The switches (kills, SILENCE, GAP, MONO, repeats, STUTTER, REVERSE, HALFSPD, GATER, TAPESTOP, FREEZE) play "
		"at 100 % from the press; Accent held = everything at 100 %. A pad held + a tap on Shift (or pedal 1) = kept as it plays. "
		"The risers go on the touch and run to their downbeat (a new touch stops them). Pan & Send held on any machine = ORAGE's pads, "
		"row, encoders 1-4, strip, Record and scenes there.",
		"Rows 1-2 (the two lowest): the favourites, sixteen of the effects at hand (row 1: LP, HP, KILL LO, RPT 1/8, RPT 1/16, REVERB, "
		"DELAY, DUB; row 2: GATER, STUTTER, TAPESTOP, SIREN UP, FREEZE, NOISE UP, SHEPARD, IMPACT on a new ORAGE), the same effects as "
		"their pads above. A favourite can be a VARIANT: SIREN UP / SIREN DN / TRILL (REVCYM), SHEPARD (PITCH UP), SHEP DN / WHOOSH "
		"(DOWNLIFT) play that sound at once, without turning Rc Kind, Pu Range or Dl Kind (they stay as they were). Duplicate + an "
		"effect + a favourite keeps the variant in use (a variant favourite, or the KIND its knob is at). "
		"The sixteen recorded transitions are in Clip (rows 2-1): hold one + Record, the pads turn into the effects, play for the bars "
		"of Fixed Length (4 when free). Record in Note = the slot edited if empty, else the first empty one. Shift + slot in Clip = it "
		"plays from the next bar and lands on a downbeat, with an impact.",
		"Clip = the transition editor: rows 8-5 = the time (a row a bar, a pad an eighth), row 4 = the family of the lane drawn (7 = "
		"ENERGY), row 3 = its effect, rows 2-1 = the slots. Tap = draw (the pad's velocity), a short tap = erase, hold a pad + another = "
		"a line, hold + encoder 2 = the level. Row = the eight tabs of Device; Left / Right = the pages, Fixed Length + a pad = the "
		"length, Delete + a lane pad = CLR LANE, Delete + a slot = CLEAR, Shift + a slot = PLAY, +TRANS 1/7 encoder 4 = LAND.",
		"Track = the families: a column each, row 1 mute, row 2 solo, rows 3-8 the level; column 7 the transition sounds, 8 TENSION. "
		"Device = the eight tabs (SOURCE the effect selected, FILTER filters and kills, DESTROY destroy and dynamics, SPACE the "
		"spaces, MOD its LFO, REPEAT the repeats, MACHINE settings / families / chain, +TRANS the slot, Clip's tools and the risers). "
		"Add Effect = FX.",
		"Scene buttons: 32 ORAGE scenes, A1 to D8, eight at a time (the whole machine). Tap = on the next bar (Shift = now), hold = store (empty, or the one that plays), Delete = clear, "
		"Duplicate = the scene that plays copied there. Session moves them with the rack. Undo = sixteen levels, Shift + Undo = redo. "
		"User = save the set (scenes + slots) in the bank; Browse, User = the bank.",
		"Row above the pads (Note, Track): UNLATCH, TAILS (cut the reverbs), QUANT, TRANS, -, BYPASS, HOLD, ORDER, lit when on "
		"(also in Device). SEND is in Device (MACHINE 3/3). Scenes: tap the one that plays = nothing (Shift + it = again, now); "
		"Select + scene = as stored; a scene held + encoders 1-2 = Next and Bars of its chain. Favourites: Duplicate + an effect + "
		"a favourite = it goes there; Delete + that favourite = the factory one.",
		"Jacks: SC = PUMP and DUCK (nothing there: FORET's kick on the side-chain bus); ENERGY CV; GATE holds an effect (the menu: which; "
		"poly = the next ones); SLOT plays the slot edited (poly = T1, T2...); IMPACT trigger; PROGRESS 0-10 V.",
		facade::kEditorHelp,
		facade::kInitHelp,
		"ORAGE's editor (left, under the chain): SOURCE = the effect selected (Effect chooses it; the last pad played too), its four controls, its "
		"family's level, BASE, QUANT, RESET; FILTER / DESTROY / SPACE / REPEAT = the 48 effects two by two (scroll: wheel, arrows), LP and HP as "
		"curves; MOD = the LFO of the effect selected (drag its crest), CV IN, CV OUT; "
		"MACHINE = 1/3 TENSION, COLOR, ECHO, TRANS, TRANS AMT, CEILING, ORDER, RACK NRG, 2/3 the family levels, 3/3 the chain, MORPH, HOLD, "
		"AUTO STORE, SEND, BYPASS, and the families on / SOLO; +TRANS = the slot "
		"edited (slot, stretch, depth, land, lane), PLAY LAND LEN -/+ CLR LANE CLEAR SLOTS. The bar: UNDO REDO UNLATCH TAILS, LATCH "
		"(the effect selected), FX (latch any effect), PRESET, USER. Scenes: click = next bar, Shift + click = now, held = store (if empty, or it plays), right "
		"click = the menu. Drawing the curves stays on the Push (Clip).",
		facade::kModHelp,
		facade::kLiveHelp,
		"ORAGE's targets: the four controls and the LFO of each of the 48 effects (LP:RANGE, LP:LFO RATE), or of the effect held last "
		"(*:CTRL 1, *:LFO RATE, *:LEVEL: it follows your hands), the family levels, ENERGY, MORPH, TRANS, BASE, QUANT, ORDER, DUCK. "
		"Never CEILING, SEND, BYPASS nor HOLD: ORAGE is on the master. CV OUT also gives FX DEPTH (how deep the effect held last plays) "
		"and PMP/DUCK (what PUMP and DUCK take away); LFO = the LFO of the effect held last.",
	},
	false,
};

// --- the editor of the panel (facades/Editor.hpp) -------------------------------------------
/// The buttons of the Push on ORAGE (pushorage::PanelAction): the bar, SOURCE,
/// MACHINE (the families, the pads of Track) and + COURBES (the row of Clip).
enum OrageMenu { OM_FX = 1000, OM_PRESET, OM_USER, OM_SLOTS, OM_MODEL };
const facade::EditorButton kOrageButtons[] = {
	{"UNDO", "Undo (sixteen levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	// A transition written, then played: in the bar, a mouse finds them at once.
	{"GEN", "GEN: a transition written into the slot edited; it plays from the next bar (Shift + New)", pushorage::PA_SLOT_GEN, facade::EB_BUTTON, -1, 0, false},
	{"MODEL", "The slot edited filled with BUILD, CUT, BREAKDOWN or FADE, or a GEN in a style; it plays from the next bar", OM_MODEL, facade::EB_MENU, -1, 0, false},
	{"SLOTS", "The sixteen transitions: one plays from the next bar", OM_SLOTS, facade::EB_MENU, -1, 0, false},
	{"UNLATCH", "Every latched effect off (UNLATCH)", pushorage::PA_UNLATCH, facade::EB_BUTTON, -1, 0, false},
	{"TAILS", "The tails of the spaces cut (TAILS)", pushorage::PA_TAILS, facade::EB_BUTTON, -1, 0, false},
	{"LATCH", "The effect selected latched / off (Shift + its pad)", pushorage::PA_LATCH, facade::EB_TOGGLE, -1, -1, false},
	{"FX", "The 48 effects: latch / unlatch (Shift + pad)", OM_FX, facade::EB_MENU, -1, 0, false},
	{"PRESET", "The factory presets (Browse)", OM_PRESET, facade::EB_MENU, -1, 0, false},
	{"USER", "Your bank: save, load a set (User)", OM_USER, facade::EB_MENU, -1, 0, false},
	// SOURCE: the effect selected.
	{"RESET", "Its controls back to where they started (Delete + pad)", pushorage::PA_FX_RESET, facade::EB_BUTTON, core::TAB_SOURCE, -1, false},
	// (2026-11-12, final) RETURN with nothing held: TENSION back to 0 by the next downbeat.
	{"TEN TO 0", "TENSION back to 0 by the next downbeat (RETURN, button 5 of Note's row)", pushorage::PA_TEN_RETURN, facade::EB_BUTTON,
	 core::TAB_MACHINE, 0, false},
	// MACHINE: the families, as the pads of Track (row 1 on / off, row 2 solo).
	{"FILTER", "The filters heard (Track, column 1, row 1)", pushorage::PA_FAM_ON + 0, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"REPEAT", "The repeats heard (Track, column 2, row 1)", pushorage::PA_FAM_ON + 1, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SPACE", "The spaces heard (Track, column 3, row 1)", pushorage::PA_FAM_ON + 2, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"DESTROY", "The destroyers heard (Track, column 4, row 1)", pushorage::PA_FAM_ON + 3, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"RISER", "The risers heard (Track, column 5, row 1)", pushorage::PA_FAM_ON + 4, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"CUT", "The cuts heard (Track, column 6, row 1)", pushorage::PA_FAM_ON + 5, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SOLO FLT", "The filters alone (Track, column 1, row 2)", pushorage::PA_SOLO + 0, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SOLO RPT", "The repeats alone (Track, column 2, row 2)", pushorage::PA_SOLO + 1, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SOLO SPC", "The spaces alone (Track, column 3, row 2)", pushorage::PA_SOLO + 2, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SOLO DST", "The destroyers alone (Track, column 4, row 2)", pushorage::PA_SOLO + 3, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SOLO RIS", "The risers alone (Track, column 5, row 2)", pushorage::PA_SOLO + 4, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"SOLO CUT", "The cuts alone (Track, column 6, row 2)", pushorage::PA_SOLO + 5, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	// + COURBES: the row of Clip, on the slot edited.
	{"PLAY", "The slot edited plays from the next bar (again: stop)", pushorage::PA_SLOT_PLAY, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"LAND", "An impact on its last downbeat (LAND)", pushorage::PA_SLOT_LAND, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"LEN -", "A bar less (LEN -)", pushorage::PA_LEN_DOWN, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"LEN +", "A bar more (LEN +)", pushorage::PA_LEN_UP, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"CLR LANE", "The lane drawn cleared (CLR LANE)", pushorage::PA_LANE_CLEAR, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"CLEAR", "The slot cleared (CLEAR)", pushorage::PA_SLOT_CLEAR, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
};

/// What fills slot `i` (kSlots = the one edited): the four models, GEN, GEN in a style.
inline void orageFillMenu(ui::Menu* menu, core::EditorLink* link, int i) {
	static const char* const kModel[4] = {"BUILD", "CUT", "BREAKDOWN", "FADE"};
	static const char* const kModelIs[4] = {"4 bars rising, an impact", "1 bar, its last beat silent", "4 bars closing down", "8 bars of space"};
	for (int k = 0; k < 4; k++)
		menu->addChild(createMenuItem(kModel[k], kModelIs[k], [link, i, k]() { link->act(pushorage::PA_SLOT_FILL, i * 256 + k + 1); }));
	menu->addChild(createMenuItem("GEN", "another one each time", [link, i]() { link->act(pushorage::PA_SLOT_FILL, i * 256); }));
	menu->addChild(createSubmenuItem("GEN in a style", "", [link, i](ui::Menu* sub) {
		for (int st = 0; st < orage::styles::TS_COUNT; st++)
			sub->addChild(createMenuItem(orage::styles::kStyleNames[st], "", [link, i, st]() { link->act(pushorage::PA_SLOT_FILL, i * 256 + 16 + st); }));
	}));
}

inline facade::EditorConfig orageEditor(Orage* module) {
	facade::EditorConfig c;
	pushorage::Surface* s = module ? module->surface_.get() : nullptr;
	core::EditorLink* link = s ? &s->editor : nullptr;
	c.link = link;
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushorage::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	// (2026-11-19, CERNES) the editor in the wood and the cream of the panel,
	// magnified 1.5 (look::addEditor): one sub-page a row, its cells as wide as the room gives.
	c.element[0] = resin();
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x262030);
	c.tabDim = cernes::rgb(0x4A3C62);  // the tabs at rest: violet in the wood
	c.liveInk = cernes::rgb(0xC8B0F0);
	c.metrics.cellW = std::floor(((G::kEditorW - 10.f) / G::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	// SOURCE and MOD show the effect selected: rebuilt when it changes.
	auto focus = [link]() {
		return link ? clamp(static_cast<int>(std::lround(link->shown(pushorage::kExtra + pushorage::X_FX))), 0, orage::kEffects - 1) : 0;
	};
	c.key = [focus]() { return static_cast<uint32_t>(focus()); };
	c.build = [focus](core::EditorTable& t) { pushorage::editorBuild(t, focus()); };
	// The words of the Push, from what the surface published.
	c.format = [link, focus](const core::EditCell& cell, float v, char* out, size_t size) {
		int ref = cell.t.ref;
		if (ref >= pushorage::kExtra) {
			pushorage::Surface::extraTextIn(ref - pushorage::kExtra, v, out, size, focus());  // (2026-11-05) wave 3: the XY axes name its controls
			return;
		}
		int id = orage::isParam(ref) ? ref : pushorage::selParam(focus(), pushorage::selSlotOf(ref));
		if (!orage::isParam(id)) {
			core::editPlainText(cell, v, out, size);
			return;
		}
		float k[orage::P_ALL];
		for (int i = 0; i < orage::P_ALL; i++)
			k[i] = link && orage::isParam(i) ? link->shown(i) : orage::paramRange(i).def;
		k[id] = v;
		pushorage::Surface::paramValueIn(k, id, out, size);
	};
	c.buttons = kOrageButtons;
	c.buttonCount = static_cast<int>(sizeof(kOrageButtons) / sizeof(kOrageButtons[0]));
	c.buttonMenu = [module, link](int id, ui::Menu* menu) {
		if (!link || !module)
			return;
		if (id == OM_FX) {
			for (int f = 0; f < orage::kFamilies; f++)
				menu->addChild(createSubmenuItem(orage::kFamilyNames[f], "", [link, f](ui::Menu* sub) {
					for (int k = 0; k < orage::kPerFamily; k++) {
						int e = f * orage::kPerFamily + k;
						sub->addChild(createCheckMenuItem(orage::kFx[e].name, "",
						                                  [link, e]() {
							                                  uint32_t w = static_cast<uint32_t>(link->actionState(e < 32 ? pushorage::PA_LATCHED_LO : pushorage::PA_LATCHED_HI));
							                                  return ((w >> (e % 32)) & 1u) != 0;
						                                  },
						                                  [link, e]() { link->act(pushorage::PA_LATCH, e); }));
					}
				}));
			menu->addChild(createMenuItem("Every one off (UNLATCH)", "", [link]() { link->act(pushorage::PA_UNLATCH); }));
		}
		else if (id == OM_PRESET) {
			for (int p = 0; p < pushorage::kPresetCount; p++)
				menu->addChild(createMenuItem(pushorage::kPresets[p].name, "", [link, p]() { link->act(pushorage::PA_PRESET, p); }));
		}
		else if (id == OM_USER) {
			menu->addChild(createMenuItem("Save the set (scenes + slots)", "User", [link]() { link->act(pushorage::PA_USER_SAVE); }));
			int n = module->userBank_.count();
			if (n > 0)
				menu->addChild(new MenuSeparator);
			for (int i = 0; i < n; i++)
				menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
		}
		else if (id == OM_MODEL)
			orageFillMenu(menu, link, orage::kSlots);
		else if (id == OM_SLOTS) {
			pushorage::Surface* s = module->surface_.get();
			for (int i = 0; i < orage::kSlots; i++) {
				int bars = s->slot[i].bars;  // a glance from the UI thread, for the label only
				if (bars <= 0) {  // empty: what fills it
					menu->addChild(createSubmenuItem(string::f("T%d  empty: fill it", i + 1), "", [link, i](ui::Menu* sub) { orageFillMenu(sub, link, i); }));
					continue;
				}
				menu->addChild(createCheckMenuItem(string::f("T%d  (%d bar%s)", i + 1, bars, bars > 1 ? "s" : ""), "",
				                                   [link, i]() { return link->actionState(pushorage::PA_SLOT_TAP) == i; },
				                                   [link, i]() { link->act(pushorage::PA_SLOT_TAP, i); }));
			}
			int from = clamp(static_cast<int>(std::lround(link->shown(pushorage::kExtra + pushorage::X_SLOT))), 0, orage::kSlots - 1);
			menu->addChild(createSubmenuItem(string::f("Copy T%d (the slot edited) to", from + 1), "Duplicate + slot + slot", [link, from](ui::Menu* sub) {
				for (int i = 0; i < orage::kSlots; i++)
					if (i != from)
						sub->addChild(createMenuItem(string::f("T%d", i + 1), "", [link, i]() { link->act(pushorage::PA_SLOT_COPY, i); }));
			}));
		}
	};
	return c;
}

struct OrageWidget : ModuleWidget {
	Orage* m = nullptr;
	bool roomMade = false;  // look::makeRoom, once (58 -> 82 HP)
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(orageId());
		return c;
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}

	OrageWidget(Orage* module) {
		setModule(module);
		m = module;
		box.size = Vec(kPanelWidth, kH);  // the size first: the jacks are placed in it
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintPanel(vg); });
		OrageDisplay* display = new OrageDisplay;
		display->module = module;
		display->box.size = box.size;
		addChild(display);
		{  // (perf GPU) its scope and spectrum apart, over it
			OrageScope* scope = new OrageScope;
			scope->d = display;
			scope->box.size = display->box.size;
			display->addChild(scope);
			display->scopeApart = true;
		}
		look::addTag(this, module, Vec(kPanelWidth - cernes::kMargin - 240.f, 10.f), 240.f);

		// The editor, magnified (its words at 12 px): everything the Push sets.
		look::addEditor(this, orageEditor(module), Vec(G::kEditorX + 5.f, G::kRow2Y + 5.f), Vec(G::kEditorW - 10.f, G::kRow2H - 10.f), G::kEditorZoom);
		// Clickable: the scenes (the grammar of every machine, facades/Editor.hpp),
		// the families of the chain, UNLATCH.
		facade::addEditorScenes(this, module ? &module->surface_->editor : nullptr, Vec(G::kRightX, G::kSceneY), Vec(8 * G::kScenePitch, G::kSceneH), 0.f,
		                        G::kScenePitch);
		for (int pos = 0; pos < orage::kFamilies; pos++) {
			ChainHit* h = new ChainHit;
			h->box.pos = Vec(cardX(pos), kCardTop);
			h->box.size = Vec(G::kCardW, G::kCardH);
			h->module = module;
			h->pos = pos;
			addChild(h);
		}
		{
			Hit* h = new Hit;
			h->box.pos = Vec(G::kSideX, G::kUnlatchY);
			h->box.size = Vec(G::kSideW, G::kUnlatchH);
			h->click = [module](bool) {
				if (module)
					module->askUnlatch.store(true, std::memory_order_release);
			};
			addChild(h);
		}
		// ENERGY, TRANS AMT, CEILING: in the editor (MACHINE); their params stay.

		const int ins[7] = {M::IN_L_INPUT, M::IN_R_INPUT, M::SC_INPUT, M::ENERGY_INPUT, M::GATE_INPUT, M::SLOT_INPUT, M::VOX_INPUT};
		for (int i = 0; i < 7; i++)
			look::addJack(this, Vec(inX(i), G::kFootJackY), ins[i], false);
		look::addJack(this, Vec(outX(0), G::kFootJackY), M::IMPACT_OUTPUT, true);
		look::addJack(this, Vec(outX(1), G::kFootJackY), M::PROGRESS_OUTPUT, true);
		look::addJack(this, Vec(mainX(0), G::kFootJackY), M::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(mainX(1), G::kFootJackY), M::OUT_R_OUTPUT, true);

		// The assignable jacks (core/ModIn.hpp): MOD 1-4 with their AMOUNT and target, CV OUT 1-2.
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushorage::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(modX(i), G::kFootJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, M::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x + G::kTrimDX / 2.f, G::kFootTargetY), G::kModPitch - 6.f);
			look::addKnob(this, Vec(c.x + G::kTrimDX, G::kFootJackY), M::MODAMT_PARAM + i, cernes::kKnobTrim, resin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(cvX(o), G::kFootJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, M::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, G::kFootTargetY), G::kCvPitch - 2.f);
		}
	}

	/// The bank's disk (the UI thread): Push Core's widget does it too, this
	/// keeps the bank of the menu working with no Push Core in the rack.
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (m)
			m->serviceUser();
	}

	void appendContextMenu(ui::Menu* menu) override {
		Orage* mod = dynamic_cast<Orage*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kOrageHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushorage::modTable(), mod);
		// The editor: follow the tab the Push shows (saved with the patch).
		core::EditorLink* link = &mod->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool v) { link->follow.store(v); }));
		menu->addChild(createBoolMenuItem("Master insert (no cable in IN L / R)", "",
			[mod]() { return mod->insertWanted.load(); },
			[mod](bool v) { mod->insertWanted.store(v); }));
		// CLAIRIERE: a send bus of Push Core, no cable (core/SendBus.hpp). On a
		// bus ORAGE gives only what it adds (SEND on).
		menu->addChild(createIndexSubmenuItem("On a send bus of Push Core (no cable in IN L / R)",
			{"No", "Send A > Return A", "Send B > Return B", "Send C > Return C", "Send D > Return D"},  // (2026-11-20, volume2) four buses
			[mod]() { return mod->coreBus.load(); },
			[mod](int v) {
				mod->coreBus.store(v);
				if (v > 0)
					mod->params[Orage::PANEL_PARAM + orage::G_SEND].setValue(1.f);
			}));
		// (r2) SEND C: the machines of the Push slots, each by its send (+ TRANSIT 7/7 SEND C).
		menu->addChild(createBoolMenuItem("Push Core's Send C: fed by each machine (no cable, no bus)", "",
			[mod]() { return mod->sendCOn.load(); },
			[mod](bool v) {
				mod->sendCOn.store(v);
				if (v)
					mod->params[Orage::PANEL_PARAM + orage::G_SEND].setValue(1.f);
			}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Init ORAGE (effects, scenes, slots; Undo on the Push)", "",
			[mod]() { mod->askInit.store(true, std::memory_order_release); }));
		menu->addChild(createSubmenuItem("Factory presets", "", [mod](ui::Menu* sub) {
			for (int p = 0; p < pushorage::kPresetCount; p++)
				sub->addChild(createMenuItem(pushorage::kPresets[p].name, "", [mod, p]() { mod->askPreset.store(p, std::memory_order_release); }));
		}));
		menu->addChild(createMenuItem("Save the set in the bank (scenes + slots)", "",
			[mod]() { mod->askUserSave.store(true, std::memory_order_release); }));
		menu->addChild(createSubmenuItem("Load a set of the bank", "", [mod](ui::Menu* sub) {
			int n = mod->userBank_.count();
			if (n == 0)
				sub->addChild(createMenuLabel("(empty: save a set first)"));
			for (int i = 0; i < n; i++)
				sub->addChild(createMenuItem(mod->userBank_.name(i), "", [mod, i]() { mod->userBank_.askLoad(i); }));
		}));
		// (v4 balayage) The favourites by name (a variant by its own: SIREN UP, SHEPARD...).
		menu->addChild(createSubmenuItem("Favourites (Note, rows 1-2)", "", [mod](ui::Menu* sub) {
			for (int r = 0; r < 2; r++)
				for (int c = 0; c < 8; c++)
					sub->addChild(createMenuLabel(string::f("%d.%d  %s", r + 1, c + 1, mod->surface_->noteName(r, c))));
			sub->addChild(createMenuLabel("Duplicate + an effect + a favourite = it goes there"));
		}));
		menu->addChild(createSubmenuItem("Gate input plays", orage::kFx[mod->surface_->gateFx].name, [mod](ui::Menu* sub) {
			for (int f = 0; f < orage::kFamilies; f++)
				sub->addChild(createSubmenuItem(orage::kFamilyNames[f], "", [mod, f](ui::Menu* sub2) {
					for (int k = 0; k < orage::kPerFamily; k++) {
						int e = f * orage::kPerFamily + k;
						sub2->addChild(createCheckMenuItem(orage::kFx[e].name, "",
							[mod, e]() { return mod->surface_->gateFx == e; },
							[mod, e]() { mod->askGateFx.store(e, std::memory_order_release); }));
					}
				}));
		}));
	}
};

}  // namespace
