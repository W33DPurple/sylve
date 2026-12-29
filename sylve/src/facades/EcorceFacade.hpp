#pragma once
// The panel of Push ECORCE (instruments/Ecorce.cpp includes this file after
// the module, in its own translation unit). Drawn in code (NanoVG): ECORCE is
// no replica, it has no picture to copy. Played with the mouse as well.
//
// (2026-11-19, CERNES) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a dark copper wood, copper resin, fibres of bark in the
// title band, the brand disc with nine rings (ECORCE is the bark: the last
// ring, round the whole forest). (lot 9) 72 HP (50 before): what one watches while
// mastering first, the graph (the numbers: core/cernes/EcorceGeom.hpp):
//
//   the graph    (top left, facades/EcorceGraph.hpp) the spectrum before and after under
//                the curve of the EQ, its handles; the reduction, the stereo
//   the editor   (under it, magnified 1.5) every tab of Device under its real
//                name, the LIVE tab, the pads and SAVE as buttons, Undo / Redo
//   the meter    (top right) IN, OUT L, OUT R (peak, dBFS), the gain reduction of
//                the glue and of the limiter, SHORT TERM big against the TARGET (a
//                scale under it), INTEGRATED, MOMENTARY, the highest TRUE PEAK, A / B,
//                the switches that change what one hears, the ENERGY the strip gives
//   REFERENCE    (facades/EcorceGraph.hpp) a finished track beside ours, MATCH
//   MASTERS      the eight masters as keys (facade::EditorScenes, as every machine:
//                click = on the bar, Shift + click = now, held = store, right click = the rest)
//   PADS         the row of the pads (CUT, EQ, GLUE, LIMIT in / out, MONO,
//                LOWS, RESET, A/B: a click is a tap)
//   the jacks    IN L, IN R, ENERGY; TARGET (its knob), OUT L, OUT R
// The ids of the params and the jacks did not change.
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "Look.hpp"  // (2026-11-19, CERNES)
#include "../core/cernes/EcorceGeom.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#endif

#include <cmath>

namespace {

namespace G = cernes::ecorceGeom;
const float kEcorceWidth = G::kW;  // 1080 px

inline const cernes::Identity& ecorceId() { return cernes::identity(cernes::kIdEcorce); }
inline NVGcolor resin(float a = 1.f) { return cernes::rgb(ecorceId().resin, a); }
}  // namespace

#include "EcorceGraph.hpp"  // (lot 9)
#ifdef PUSHRACK_APP
#include "../core/AppSay.hpp"
#endif

namespace {

/// The motif of the band: the fibres of the bark, long and wavering, and the
/// cracks between them (lens-shaped, dark, a rim of resin).
inline void ecorceMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	NVGcolor res = rgb(id.resin);
	Rand r(0xEC0Cu);
	for (float x = x0 + 3.f; x < x1; x += r.in(4.f, 8.f)) {
		float sway = r.in(-3.5f, 3.5f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, x, -2.f);
		nvgBezierTo(vg, x + sway, h * 0.3f, x - sway, h * 0.7f, x + r.in(-2.f, 2.f), h + 2.f);
		nvgStrokeColor(vg, alpha(res, r.in(0.04f, 0.09f)));
		nvgStrokeWidth(vg, r.in(0.6f, 1.6f));
		nvgStroke(vg);
	}
	for (int i = 0; i < static_cast<int>((x1 - x0) / 34.f); i++) {
		float x = r.in(x0 + 8.f, x1 - 8.f), y = r.in(10.f, h - 10.f), l = r.in(6.f, 13.f), w = r.in(1.6f, 3.2f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, x, y - l);
		nvgQuadTo(vg, x + w, y, x, y + l);
		nvgQuadTo(vg, x - w, y, x, y - l);
		nvgClosePath(vg);
		nvgFillColor(vg, nvgRGBA(0, 0, 0, 80));
		nvgFill(vg);
		nvgStrokeColor(vg, alpha(res, 0.12f));
		nvgStrokeWidth(vg, 0.8f);
		nvgStroke(vg);
	}
}

/// The plate: the wood, the band, the wells, the labels of the jacks (once, in
/// a framebuffer).
void paintEcorcePanel(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = ecorceId();
	plate(vg, G::kW, kPanelH, id);
	header(vg, G::kW, id, "the master chain  \xC2\xB7  loudness", -1.f, ecorceMotif);
	well(vg, G::kGraphX, G::kGraphY, G::kGraphW, G::kGraphH, 8.f);
	well(vg, G::kEditorX, G::kEditorY, G::kEditorW, G::kEditorH, 8.f);
	well(vg, G::kMeterX, G::kMeterY, G::kMeterW, G::kMeterH, 8.f);
	well(vg, G::kRefX, G::kRefY, G::kRefW, G::kRefH, 8.f);
	// The jacks: the inputs in cream, the outputs in the resin.
	static const char* const names[6] = {"IN L", "IN R", "ENERGY", "TARGET", "OUT L", "OUT R"};
	for (int c = 0; c < 6; c++)
		text(vg, G::bayCol(c), G::kBayLabelY, names[c], kFontLabel, c < 4 ? ink() : resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	vline(vg, (G::bayCol(2) + G::bayCol(3)) / 2.f, G::kBayLabelY - 5.f, G::kBayY + 12.f, ink(0.08f));
}

/// A bar of the meter: `v` 0..1 from the foot (or from the top: a reduction).
inline void meterBar(NVGcontext* vg, float x, float y, float w, float h, float v, NVGcolor c, bool fromTop) {
	using namespace cernes;
	v = math::clamp(v, 0.f, 1.f);
	rrect(vg, x, y, w, h, 2.f, nvgRGBA(0, 0, 0, 140));
	for (int k = 1; k < 4; k++)  // the marks: -12, -24, -36 dB (or 3, 6, 9 dB of reduction)
		hline(vg, x - 2.f, x + w + 2.f, y + h * k / 4.f, ink(0.07f));
	if (v <= 0.002f)
		return;
	if (fromTop)
		rrect(vg, x, y, w, h * v, 2.f, c);
	else
		rrect(vg, x, y + h * (1.f - v), w, h * v, 2.f, c);
}
float peakNorm(float volts) {
	if (volts < 1e-5f)
		return 0.f;
	float db = 20.f * std::log10(volts / ecorce::kFullScaleVolts);
	return (db + 48.f) / 48.f;
}
NVGcolor peakColor(float volts) {
	float db = volts > 1e-5f ? 20.f * std::log10(volts / ecorce::kFullScaleVolts) : -99.f;
	return db >= -1.f ? cernes::rgb(cernes::kMute) : db >= -6.f ? cernes::rgb(cernes::kSolo) : resin();
}

/// Everything that moves but the graph and the reference: the meter, ENERGY, the masters, the pads. In a
/// framebuffer repainted only when what it shows changes.
struct EcorceDisplay : widget::TransparentWidget {
	facade::FbCache cache{1.f / 30.f};
	void step() override {
		if (ecorceOffScreen(this))  // (lot 9)
			return;
		core::PaintSig g;
		if (module) {
			const pushecorce::Surface::Shown& s = module->surface_->front();
			g.addBytes(&s, sizeof(s));
			if (s.queued >= 0)  // (corr3) painted again only while something blinks
				g.addBlink(system::getTime(), 0.5);  // a scene waiting
			if (s.learn >= 0 || s.delta || s.before || s.ref)
				g.addBlink(system::getTime(), 1.0);  // the match light
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::TransparentWidget::step();
	}
	Ecorce* module = nullptr;

	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		nvgSave(vg);
		nvgTranslate(vg, -box.pos.x, -box.pos.y);  // (lot 9) the right column alone, in the panel's numbers
		const float time = static_cast<float>(system::getTime());
		// The module browser: the meter as a mix playing, the eight factory masters.
		static const pushecorce::Surface::Shown* rest = [] {
			pushecorce::Surface::Shown* r = new pushecorce::Surface::Shown;
			for (int i = 0; i < ecorce::kScenes && i < ecorce::kPresetCount; i++) {
				std::snprintf(r->name[i], sizeof(r->name[i]), "%s", ecorce::preset(i).name);
				r->used |= 1u << i;
				r->chainNext[i] = -1;
			}
			r->sceneNow = 0;
			for (bool& on : r->stage)
				on = true;
			r->in = 3.2f, r->out[0] = 4.6f, r->out[1] = 4.4f, r->glueGr = 2.2f, r->limGr = 1.1f;
			r->range = 5.2f, r->plr = 13.5f, r->psr = 12.1f;  // (lot 10)
			r->shortTerm = -14.4f, r->integrated = -14.9f, r->mom = -13.6f, r->tpMost = -1.4f, r->energy = 0.4f;
			return r;
		}();
		const pushecorce::Surface::Shown& s = module ? module->surface_->front() : *rest;
		const float mx = G::kMeterX, my = G::kMeterY;
		// The bars: IN, OUT L, OUT R, then the gain reduction (from the top, 12 dB).
		static const char* const names[5] = {"IN", "L", "R", "GLUE", "LIM"};
		const float by = my + G::kBarTop, bh = G::kBarBottom - G::kBarTop;
		float vals[3] = {s.in, s.out[0], s.out[1]};
		for (int i = 0; i < 5; i++) {
			float x = mx + G::barX(i);
			text(vg, x + G::kBarW / 2.f, my + 9.f, names[i], kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			if (i < 3)
				meterBar(vg, x, by, G::kBarW, bh, peakNorm(vals[i]), peakColor(vals[i]), false);
			else
				meterBar(vg, x, by, G::kBarW, bh, (i == 3 ? s.glueGr : s.limGr + s.ceilGr) / 12.f, i == 3 ? resin(0.85f) : rgb(kMute, 0.85f), true);
		}
		char buf[48];
		std::snprintf(buf, sizeof(buf), "-%.1f dB", static_cast<double>(s.glueGr + s.limGr + s.ceilGr));
		text(vg, mx + (G::barX(3) + G::barX(4) + G::kBarW) / 2.f, my + G::kMeterH - 9.f, buf, kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		text(vg, mx + (G::barX(0) + G::barX(2) + G::kBarW) / 2.f, my + G::kMeterH - 9.f, "PEAK", kFontSection, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
		vline(vg, mx + G::kLufsX - 10.f, my + 10.f, my + G::kMeterH - 10.f, ink(0.08f));

		// SHORT TERM, big, against the target.
		auto lu = [](float v, char* out, size_t size) {
			if (v <= ecorce::kNoLoudness + 1.f)
				std::snprintf(out, size, "--");
			else
				std::snprintf(out, size, "%.1f", static_cast<double>(v));
		};
		bool has = s.shortTerm > ecorce::kNoLoudness + 1.f;
		bool over = has && s.shortTerm > s.target + 1.f, at = has && std::fabs(s.shortTerm - s.target) <= 1.f;
		lu(s.shortTerm, buf, sizeof(buf));
		text(vg, mx + G::kLufsX, my + G::kLufsY, buf, G::kLufsFont, over ? rgb(kMute) : at ? resin() : ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		text(vg, mx + G::kLufsX, my + 45.f, "SHORT TERM", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		// The scale: -30 .. -6 LUFS, the target a tick of cream, SHORT TERM a bar.
		{
			const float sx = mx + G::kLufsX, sw = G::kFigX - G::kLufsX - 12.f, sy = my + 60.f;
			auto at01 = [](float l) { return math::clamp((l + 30.f) / 24.f, 0.f, 1.f); };
			rrect(vg, sx, sy - 2.5f, sw, 5.f, 2.5f, nvgRGBA(0, 0, 0, 150));
			if (has)
				rrect(vg, sx, sy - 2.5f, std::max(5.f, sw * at01(s.shortTerm)), 5.f, 2.5f, over ? rgb(kMute, 0.8f) : resin(0.75f));
			float tx = sx + sw * at01(s.target);
			rrect(vg, tx - 1.f, sy - 6.f, 2.f, 12.f, 1.f, ink());
			text(vg, mx + G::kFigX, sy + 0.5f, "TARGET", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			std::snprintf(buf, sizeof(buf), "%d LUFS", static_cast<int>(std::lround(s.target)));
			text(vg, mx + G::kFigRight, sy + 0.5f, buf, kFontSection, resin(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}

		// The other figures.
		char a[16];
		struct Fig { const char* name; float v; bool alarm; };
		const Fig figs[3] = {{"INTEGRATED", s.integrated, false}, {"MOMENTARY", s.mom, false}, {"TRUE PEAK", s.tpMost, s.tpMost > -1.f}};
		for (int i = 0; i < 3; i++) {
			float y = my + 13.f + 15.f * i;
			text(vg, mx + G::kFigX, y, figs[i].name, kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			lu(figs[i].v, a, sizeof(a));
			text(vg, mx + G::kFigRight, y, a, kFontScreen, figs[i].alarm ? rgb(kMute) : ink(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		// A / B, then what changes what one hears.
		const float ly = my + 75.f, lx = mx + G::kLufsX, lw = G::kFigRight - G::kLufsX;
		if (s.learn >= 0) {  // (v2) LEARN runs
			std::snprintf(buf, sizeof(buf), "LEARN  \xC2\xB7  %s TO TARGET %d", s.learnOut ? "OUTPUT" : "INPUT", s.learn + 1);  // (lot 0812) OUTPUT after a GEN
			light(vg, lx + 4.f, ly, std::fmod(time, 1.f) < 0.5f, resin(), 3.5f);
			textCut(vg, lx + 14.f, ly + 0.5f, buf, kFontLabel, resin(), lw - 14.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		else if (s.ref) {  // (lot 9)
			light(vg, lx + 4.f, ly, std::fmod(time, 1.f) < 0.5f, rgb(0x8FB8C8), 3.5f);
			text(vg, lx + 14.f, ly + 0.5f, "YOU HEAR THE REFERENCE", kFontLabel, rgb(0x8FB8C8));
		}
		else if (s.delta) {  // (lot 0812) DELTA said: the master is only what the chain takes away
			light(vg, lx + 4.f, ly, std::fmod(time, 1.f) < 0.5f, rgb(kMute), 3.5f);
			textCut(vg, lx + 14.f, ly + 0.5f, "DELTA  \xC2\xB7  WHAT IT REMOVES", kFontLabel, rgb(kMute), lw - 14.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		else if (s.bypass && !s.before)  // (v2) BYPASS said
			textCut(vg, lx, ly + 0.5f, "BYPASS  \xC2\xB7  PICK A MASTER", kFontLabel, rgb(kSolo), lw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		else if (s.before) {
			std::snprintf(buf, sizeof(buf), "A  \xC2\xB7  BEFORE  %+.1f dB", static_cast<double>(s.matchDb));
			light(vg, lx + 4.f, ly, std::fmod(time, 1.f) < 0.5f, rgb(kSolo), 3.5f);
			text(vg, lx + 14.f, ly + 0.5f, buf, kFontLabel, rgb(kSolo));
		}
		else if (s.plr > 0.f) {  // (lot 10) nothing to say: the range of the loudness, the peaks over it, both since RESET; the peaks of now
			std::snprintf(buf, sizeof(buf), "RANGE %.1f  \xC2\xB7  PLR %.1f  \xC2\xB7  PSR %.1f", static_cast<double>(s.range), static_cast<double>(s.plr), static_cast<double>(s.psr));
			textCut(vg, lx, ly + 0.5f, buf, kFontSection, dim(), lw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		else
			text(vg, lx, ly + 0.5f, "B  \xC2\xB7  THROUGH ECORCE", kFontLabel, faint());
		std::string flags;
		auto add = [&](bool on, const char* w) {
			if (on)
				flags += flags.empty() ? w : std::string(" \xC2\xB7 ") + w;
		};
		add(s.insert, "INSERT");
		add(s.mono, "MONO");
		add(s.bass, "LOWS");
		textCut(vg, lx, my + G::kMeterH - 9.f, flags.c_str(), kFontSection, flags.find("MONO") != std::string::npos || s.bass ? rgb(kSolo) : resin(),
		        G::kFigX - G::kLufsX + 9.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

		// ENERGY, what the strip gives.
		{
			const float gx = mx + G::kFigX + 52.f, gw = mx + G::kFigRight - gx, gy = my + G::kMeterH - 9.f;
			text(vg, mx + G::kFigX + 12.f, gy, "ENERGY", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			rrect(vg, gx, gy - 3.f, gw, 6.f, 3.f, nvgRGBA(0, 0, 0, 130));
			float e = math::clamp(s.energy, 0.f, 1.f);
			if (e > 0.005f) {
				nvgBeginPath(vg);
				nvgRoundedRect(vg, gx, gy - 3.f, std::max(6.f, gw * e), 6.f, 3.f);
				nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, resin(0.35f), resin()));
				nvgFill(vg);
			}
		}

		// The masters: the one that plays lit, the next one blinking, a stored one in cream.
		for (int bi = 0; bi < 8; bi++) {
			const int i = session::buttonPattern(bi);  // (patterns32) the rack's page shown
			const float x = G::keyX(bi);
			bool used = (s.used >> i) & 1;
			bool now = s.sceneNow == i;
			bool blink = s.queued == i && std::fmod(time, 0.5f) < 0.25f;
			if (used && s.chainNext[i] >= 0)
				std::snprintf(buf, sizeof(buf), "%s \xE2\x80\xBA%s", s.name[i], session::sceneTag(s.chainNext[i]));
			else
				std::snprintf(buf, sizeof(buf), "%s", used ? s.name[i] : session::sceneTag(i));
			key(vg, x, G::keyY(G::kMastersY, bi), G::kKeyW, G::kKeyH, now || blink, now ? resin() : resin(0.55f), buf, kFontLabel, !used);
		}
		// The row of the pads: a stage in = lit, out = its word in red; MONO, BASSES, A in yellow.
		for (int t = 0; t < pushecorce::T_COUNT; t++) {
			const float x = G::keyX(t), y = G::keyY(G::kPadsY, t);
			const char* word = t == pushecorce::T_AB ? (s.delta ? "DELTA" : s.before ? "A" : "A/B") : pushecorce::kToolNames[t];  // (lot 0812) DELTA
			if (t < 4) {
				bool on = s.stage[t];
				key(vg, x, y, G::kKeyW, G::kKeyH, on, resin(), nullptr);
				text(vg, x + G::kKeyW / 2.f, y + G::kKeyH / 2.f + 0.5f, on ? word : (std::string(word) + " OFF").c_str(), kFontLabel,
				     on ? rgb(0x15100B) : rgb(kMute), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			}
			else {
				bool on = t == pushecorce::T_MONO ? s.mono : t == pushecorce::T_BASS ? s.bass : t == pushecorce::T_AB ? (s.before || s.delta) : false;
				key(vg, x, y, G::kKeyW, G::kKeyH, on, rgb(kSolo), word, kFontLabel);
			}
		}
		nvgRestore(vg);
	}
};

/// The second line of the masters: the fifth to the eighth (the first ones belong to the line above).
struct EcorceScenesB : facade::EditorScenes {
	EcorceScenesB() { x0 = -4.f * G::kKeyPitch; }
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override {
		math::Rect r;
		if (!facade::EditorScenes::spot(word, r) || r.pos.x < getAbsoluteOffset(Vec(0.f, 0.f)).x - 1.f)
			return false;
		return out = r, true;
	}
#endif
};

#ifdef PUSHRACK_APP
/// (lot 10) The figures of the meter say what they are, and what becomes of the level where every piece is played at one loudness.
struct EcorceFigures : widget::OpaqueWidget {
	appcore::Tip tip;
	Ecorce* m = nullptr;
	void onHover(const HoverEvent& e) override {
		std::string s = "RANGE: between the quiet and the loud parts, in LU (since RESET)\nPLR: the highest peak over the loudness of the piece; PSR: the same in the last 3 seconds (under 8 = squashed)";
		if (m) {
			const pushecorce::Surface::Shown& n = m->surface_->front();
			if (n.integrated > ecorce::kNoLoudness + 1.f)
				s += string::f("\nLoudness made equal, it will be moved by: %+.1f dB (songs at -14 LUFS), %+.1f dB (clips at -14, down only), %+.1f dB (songs at -16)",
				               static_cast<double>(ecorce::playedAt(ecorce::PL_SONG14, n.integrated, n.tpMost)), static_cast<double>(ecorce::playedAt(ecorce::PL_CLIP14, n.integrated, n.tpMost)),
				               static_cast<double>(ecorce::playedAt(ecorce::PL_SONG16, n.integrated, n.tpMost)));
		}
		tip.say(s);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		tip.say("");
		OpaqueWidget::onLeave(e);
	}
};
#endif

/// A place of the panel that answers a click: the drawing is the display's.
struct EcorceHit : widget::OpaqueWidget {
	std::function<void(bool shift)> click;
	std::function<void()> rightClick;  // (2026-11-04) a master: "Chain to..."
	void onButton(const event::Button& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && click) {
			click((e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT);
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT && rightClick) {
			rightClick();
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
};

// --- (2026-11-05) the editor of the panel ---------------------------------------------------
const facade::EditorButton kEcorceButtons[] = {
	{"CUT", "The cut filter in / out (pad 1 of row 1)", pushecorce::PA_TOOL + pushecorce::T_CUT, facade::EB_TOGGLE, -1, 0, false},
	{"EQ", "The equalizer in / out (pad 2)", pushecorce::PA_TOOL + pushecorce::T_EQ, facade::EB_TOGGLE, -1, 0, false},
	{"GLUE", "The glue in / out (pad 3)", pushecorce::PA_TOOL + pushecorce::T_GLUE, facade::EB_TOGGLE, -1, 0, false},
	{"LIMIT", "The limiter in / out (pad 4)", pushecorce::PA_TOOL + pushecorce::T_LIMIT, facade::EB_TOGGLE, -1, 0, false},
	{"MONO", "Listen in mono (pad 5)", pushecorce::PA_TOOL + pushecorce::T_MONO, facade::EB_TOGGLE, -1, 0, false},
	{"LOWS", "The lows alone (pad 6)", pushecorce::PA_TOOL + pushecorce::T_BASS, facade::EB_TOGGLE, -1, 0, false},
	{"RESET", "The integrated loudness and the true peak start again (pad 7)", pushecorce::PA_TOOL + pushecorce::T_RESET, facade::EB_BUTTON, -1, 0, false},
	{"A/B", "A = before ECORCE, at the same loudness (pad 8)", pushecorce::PA_TOOL + pushecorce::T_AB, facade::EB_TOGGLE, -1, 0, false},
	{"SAVE", "The controls into your bank (User)", pushecorce::PA_USER_SAVE, facade::EB_BUTTON, -1, 0, false},
	// (lot 9) the METER tab, 2/2
	{"HEAR", "The reference in the place of the master, at the same loudness", pushecorce::PA_REF_HEAR, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"MATCH", "The tone measured against the reference's, brought towards it", pushecorce::PA_REF_MATCH, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"UNDO", "Undo", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	// (v10 console, pass 2) the GEN tab
	{"GEN", "A master of the style shown, then LEARN while it plays (Shift + New)", pushecorce::PA_GEN, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"MUTATE", "The master a little different, as far as Mutate (New)", pushecorce::PA_MUTATE, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"ANCHOR", "Back to the master before the GENs (Delete + New)", pushecorce::PA_ANCHOR, facade::EB_BUTTON, core::TAB_PAS, 0, false},
};

inline facade::EditorConfig ecorceEditor(Ecorce* module) {
	facade::EditorConfig c;
	pushecorce::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.mods = &pushecorce::modTable();
	c.mod = s ? &s->mod : nullptr;  // (corr3) what plays on a cell, and its menu
	c.withLive(s ? &s->liveSet : nullptr, module);
	// (2026-11-19, CERNES) the editor in the wood and the cream of the panel,
	// magnified 1.5 (look::addEditor): one sub-page a row, its cells as wide as the room gives.
	c.element[0] = resin();
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x2A201A);
	c.tabDim = cernes::rgb(0x5A4232);  // the tabs at rest: copper in the wood
	c.liveInk = cernes::rgb(0xD8B08A);
	c.metrics.cellW = std::floor(((G::kEditorW - 10.f) / G::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [](core::EditorTable& t) { pushecorce::editorBuild(t); };
	c.key = []() { return 1u; };
	c.format = [](const core::EditCell& cell, float v, char* out, size_t size) {
		int id = cell.t.ref;
		if (id == pushecorce::kEditChain + pushecorce::CH_NEXT) {
			int n = static_cast<int>(std::lround(v));
			if (n < 0)
				std::snprintf(out, size, "--");
			else
				std::snprintf(out, size, "M%s", session::sceneTag(n));
		}
		else if (id == pushecorce::kEditChain + pushecorce::CH_BARS)
			std::snprintf(out, size, "%d bar%s", static_cast<int>(std::lround(v)), std::lround(v) == 1 ? "" : "s");
		else if (id == pushecorce::kEditGenStyle) {  // (v10, pass 2)
			int st = static_cast<int>(std::lround(v));
			std::snprintf(out, size, "%s", ecorce::styles::kStyleNames[st < 0 || st >= ecorce::styles::MS_COUNT ? 0 : st]);
		}
		else if (id == pushecorce::kEditRefHear)  // (lot 9)
			std::snprintf(out, size, "%s", v > 0.5f ? "ref" : "master");
		else if (id >= pushecorce::kEditListen && id < pushecorce::kEditEnd)  // (lot 10)
			std::snprintf(out, size, "%s", v > 0.5f ? "alone" : "off");
		else if (id == pushecorce::kEditGenMutate)
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		else if (id >= 0 && id < ecorce::P_COUNT)
			ecorce::valueText(id, v, out, size);
		else
			core::editPlainText(cell, v, out, size);
	};
	c.buttons = kEcorceButtons;
	c.buttonCount = static_cast<int>(sizeof(kEcorceButtons) / sizeof(kEcorceButtons[0]));
	return c;
}

const facade::Help kEcorceHelp = {
	"ECORCE · the mastering of the rack, after ORAGE · CUT > EQ > GLUE > LIMIT > ceiling, and the loudness meter",
	"Nothing to patch: it goes on Push Core's master by itself (after ORAGE). Cables in IN L / R: a stereo effect like any other",
	{
		"Note: row 1 of the pads = CUT, EQ, GLUE, LIMIT (tap: in / out), MONO, LOWS (the lows alone), RESET (the integrated loudness "
		"starts again), A/B (A = the mix before ECORCE, at the same loudness: louder does not pass for better). MONO, LOWS and A/B: "
		"tap = on / off, hold = only while held. Rows 2-8: the meter (IN, OUT L, OUT R, GLUE and LIMIT reduction, MOMENTARY, SHORT, "
		"INTEGRATED against the target: the green row is the target, red is over it).",
		"New held + a pad of row 1 = GEN: a master of that style into what plays (TEKNO HARD PSY DARKPSY HI-TECH PSYCHILL AMBIENT "
		"DOWNTMPO; New held + Right = page 2: TRIBE HARDTEK HARDCORE GOA FULL-ON FOREST); Shift + New = another of the last style; New alone "
		"= MUTATE (the master a third of the way towards another of its style, levels and switches kept). Delete + New = back to before the GENs. "
		"Device > GEN: Style (encoder 1) and how far MUTATE goes (8); on the panel, the GEN tab of the editor has GEN, MUTATE and ANCHOR. After "
		"a GEN that plays, ECORCE listens: what the mix lacks for that style (its lows, its mids, its highs, its peaks, its width, 3 dB at most) goes into "
		"the bands P1 to P4, PUSH and WIDTH, then LEARN sets the level (four measures at most) so that it lands on its TARGET: one Undo takes all of it back.",
		"Encoders (the LIVE page): TARGET, LO CUT, HI CUT, GLUE, AIR, PUSH (into the limiter: louder, not dirtier), CEILING, OUTPUT (Shift = fine). Touch strip: ENERGY "
		"(more glue, air, drive and width; 0 = neutral). Track: the same eight as faders.",
		"Device, the tabs under their real names: INPUT (input, width, balance, bass in mono), CUT (the 9067B), GLUE (the LA-2A), EQ "
		"(the 550B: four bands; 2/8 in, the shelves, the dynamic EQ, EQ M/S = the bands on the whole, the middle or the sides; 3/8 to 8/8 the precise bands P1 to P6), GLUE 2/3 MULTI (the multiband compressor between the glue and the limiter), "
		"ENERGY (what the strip moves), LIMIT (the 2254: drive, level, recovery; safety, ceiling, target, output; LIMIT 2/3 the chain; "
		"LIMIT 3/3 CEILING: its kind, the link of left and right, release, clipper and the circuit before the limiter: clean, tube, tape, clip, iron, air), + METER (the meter in figures, target, A/B match; 3/3 the range, PLR, PSR, what playing at one loudness will do to the level). Shift + A/B = DELTA "
		"(what the chain takes away).",
		"The graph: the tone before and after, each at the same loudness, under the curve of the chain. Drag the four bands (sideways = frequency, "
		"up and down = gain), LO and HI (the two cuts), D (the dynamic EQ: down = deeper); double click = out, right click = shelf, mid or sides. "
		"Beside it, the last 8 seconds of reduction and the stereo: LOWS OUT OF PHASE = they vanish in mono (Bass in mono, in INPUT, cures it).",
		"The precise bands, P1 to P6: double click an empty place of the graph. Any frequency, a tenth of a dB, the wheel = Q, Alt + drag = that band alone, "
		"right click = bell, shelf, notch, the middle or the sides, dynamic (it moves only over its threshold: down tames an s or a boomy note, up wakes a kick). "
		"On the Push: Device > EQ 3/8 to 8/8, encoder 8 = Listen. CEILING kinds: SOFT 1X and TRUE PK as before; CLEAN = no distortion of the lows; PUNCH = "
		"the kick keeps its front; LOUD = the least loudness lost, a little grain; SAFE = a slow hand 0.3 dB under the ceiling, for a stage or an encoder.",
		"REFERENCE: drop a finished track (WAV, AIFF) on the panel. HEAR IT = it plays in the place of the master at the same loudness, on the bar "
		"when its tempo is yours; again, Play or leaving ECORCE = your master. MATCH brings your tone towards its own (4 dB at most), the slider = "
		"how much. On the Push: Device > METER 2/3 (1 Hear, 2 RefMatch, 3 Measure). It is kept with the session (where its file is), and is not Push "
		"Core's own REF (Volume > Device > MASTER 4/4), which takes the files of a folder.",
		"A new ECORCE starts on a GEN FULL-ON with LEARN: when the rack plays, it sets OUTPUT so that the master lands on TARGET (Undo "
		"or Delete + New = master 8 BYPASS, which touches nothing; on BYPASS Push Core keeps its +4 dB). A patch of before loads as "
		"saved. LEARN (Shift + RESET, Shift + click on RESET, or the menu): ECORCE listens and sets INPUT so that the master lands "
		"on TARGET (a few rounds of 3.5 s; Undo = before; hold the master that plays, or an empty one, to keep it); after a GEN it sets "
		"OUTPUT by itself, 4 dB down at most, then INPUT (the glue and the limiter keep the style's work). DELTA (Shift + A/B): the A/B pad red. The true peak over 0 dBTP: "
		"ECORCE's button of the upper row blinks red, whatever machine you play. The master that plays: tap = nothing, Shift + tap "
		"= recalled again (your edits dropped); Select + scene = the master as stored; a master held + encoder 1 / 2 = Next / Bars "
		"of its chain.",
		"Scene buttons: the 32 masters (A1-D8: the buttons = the rack's page shown) (CLUB, STREAM, CHILL, PSY LOUD, DUB, VINYL, LIVESAFE, BYPASS). Tap: on the next bar "
		"(stopped: now). Shift + tap: now. Hold: store (empty, or the one that plays; over another: Duplicate + it). Delete + tap: clear. Duplicate + tap: copy. Hold one + tap another: the "
		"first chains to the second after its bars (Device > LIMIT 2/3 CHAIN; panel: right click a master). Undo: sixteen levels, Shift + Undo "
		"= redo. User = the controls into your bank. Loudness after ITU-R BS.1770-4 (0 dBFS = 10 V).",
		facade::kEditorHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
	},
	false,
};

#ifdef PUSHRACK_APP
struct EcorceWidget : ModuleWidget, appcore::Does {
	EcorceGraph* graph_ = nullptr;
	bool deltaPage_ = false;  // DELTA asked on its page: it goes with the page
	/// All its page draws that does not move: the masters, the ways to listen, LEARN's round, the band alone, the reference.
	std::string pageState() const {
		const pushecorce::Surface::Shown& s = m->surface_->front();
		std::string o = "{\"names\":[";
		for (int i = 0; i < ecorce::kScenes; i++)
			o += (i ? "," : "") + appcore::quoted((s.used >> i) & 1u ? s.name[i] : "");
		o += string::f("],\"aids\":[%d,%d,%d,%d],\"learn\":%d,\"out\":%d,\"alone\":%d,\"ours\":%d,\"ref\":", s.mono, s.bass, s.before, s.delta, s.learn, s.learnOut, s.listen,
		               s.ours <= ecorce::kNoLoudness + 1.f ? -9999 : static_cast<int>(std::lround(10.f * s.ours)));
		const ecorce::RefSound* r = m->surface_->ref.shown();
		const std::string lost = m->surface_->ref.lost();
		if (!r)
			return o + string::f("null,\"reads\":%d,\"lost\":%s}", m->surface_->ref.loading(), appcore::quoted(lost.c_str()).c_str());
		o += string::f("{\"n\":%s,\"l\":%d,\"bpm\":%.4g,\"on\":%d,\"at\":%d,\"w\":\"", appcore::quoted(r->name.c_str()).c_str(), r->lufs <= ecorce::kNoLoudness + 1.f ? -9999 : static_cast<int>(std::lround(10.f * r->lufs)),
		               r->tempo.bpm, s.ref, m->surface_->editor.actionState(pushecorce::PA_REF_MATCH));
		for (int i = 0; i + 1 < ecorce::RefSound::kWave; i += 2)
			o += string::f("%02x", std::max(r->wave[i], r->wave[i + 1]));
		o += "\",\"s\":[";
		double all = 0.0;  // as on the graph of the panel: its bands cover each sound twice, 3 dB over the whole of it
		for (float db : r->spectrum)
			all += std::pow(10.0, 0.1 * db);
		const float lift = 3.f - static_cast<float>(10.0 * std::log10(std::max(all, 1e-12)));
		for (int i = 0; i < ecorce::kSpecBands; i++)
			o += string::f(i ? ",%d" : "%d", static_cast<int>(std::lround(10.f * math::clamp(r->spectrum[i] + lift, -99.f, 99.f))));
		return o + string::f("]},\"reads\":%d,\"lost\":%s}", m->surface_->ref.loading(), appcore::quoted(lost.c_str()).c_str());
	}
	/// (app) What its page asks, and the list MASTER of it: the master that plays.
	bool appDo(const char* verb, const char*, int n, std::string& said) override {
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		if (!m)
			return false;
		if (is("state"))
			return said = pageState(), true;
		if (is("curves"))
			return graph_ ? (said = graph_->pageCurves(), true) : false;
		if (is("tool")) {  // a pad of the first row: 4 MONO, 5 the lows alone, 6 the meters again, 7 A / B
			if (n < 0 || n >= pushecorce::T_COUNT)
				return false;
			return m->askTool.store(n, std::memory_order_release), true;
		}
		if (is("learn"))
			return m->askTool.store(Ecorce::kAskLearn, std::memory_order_release), true;
		if (is("delta"))
			return deltaPage_ = !m->surface_->front().delta, m->askTool.store(Ecorce::kAskDelta, std::memory_order_release), true;
		if (is("alone"))  // -1: everything again
			return m->surface_->editor.act(n >= 0 && n < ecorce::kPeqBands ? pushecorce::PA_LISTEN + n : pushecorce::PA_LISTEN_OFF), true;
		if (is("hear"))
			return m->surface_->editor.act(pushecorce::PA_REF_HEAR), true;
		if (is("match"))
			return m->surface_->editor.act(pushecorce::PA_REF_MATCH), true;
		if (is("away"))
			return m->surface_->ref.ask(""), true;
		if (is("seek"))
			return m->surface_->seekAsk.store(math::clamp(static_cast<float>(n) / 1000.f, 0.f, 0.999f), std::memory_order_release), true;
		if (!is("name"))
			return false;
		const int s = m->surface_->front().sceneNow;
		if (s < 0 || s >= ecorce::kScenes)
			return said = "No master plays", false;
		Ecorce* mod = m;
		appcore::typeWord(string::f("The name of master %s", session::sceneTag(s)), m->surface_->front().name[s], 8, true, [mod, s](const std::string& t) {
			if (t.empty())
				return std::string("A name first");
			for (int part = 0; part < 2; part++) {
				core::EditAsk e;
				e.op = core::EA_ACTION;
				e.a = static_cast<int16_t>(pushecorce::PA_NAME + part);
				e.element = static_cast<int8_t>(s);  // whatever plays by then
				uint32_t letters = 0;
				for (int i = 0; i < 4; i++)
					if (const size_t at = static_cast<size_t>(part * 4 + i); at < t.size())
						letters |= static_cast<uint32_t>(t[at] & 0x7F) << (8 * i);
				e.b = static_cast<int32_t>(letters);
				mod->surface_->editor.ask(e);
			}
			return std::string();
		});
		return true;
	}
#else
struct EcorceWidget : ModuleWidget {
#endif
	Ecorce* m = nullptr;
	bool roomMade = false;  // look::makeRoom, once (24 -> 50 HP)
	bool deltaMouse = false;  // (corr3) DELTA asked here: it goes with the panel (nothing else would say it)
	bool wasHere = false;     // (lot 9) the panel on the screen: the reference goes with it
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(ecorceId());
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

	EcorceWidget(Ecorce* module) {
		setModule(module);
		m = module;
		box.size = Vec(kEcorceWidth, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintEcorcePanel(vg); });
		EcorceDisplay* display = new EcorceDisplay;
		display->module = module;
		display->box = math::Rect(Vec(G::kRightX - 4.f, cernes::kTop), Vec(G::kRightW + 8.f, G::kBayLabelY - 8.f - cernes::kTop));
		addChild(display);
#ifdef PUSHRACK_APP
		EcorceFigures* figures = new EcorceFigures;  // (lot 10)
		figures->m = module;
		figures->box = math::Rect(Vec(G::kMeterX + G::kLufsX - 6.f, G::kMeterY + 4.f), Vec(G::kMeterW - G::kLufsX + 2.f, G::kMeterH - 8.f));
		addChild(figures);
#endif
		EcorceGraph* graph = new EcorceGraph;  // (lot 9)
#ifdef PUSHRACK_APP
		graph_ = graph;
#endif
		graph->m = graph->hand.m = module;
		graph->box = math::Rect(Vec(G::kGraphX, G::kGraphY), Vec(G::kGraphW, G::kGraphH));
		addChild(graph);
		EcorceRef* ref = new EcorceRef;
		ref->m = ref->hand.m = module;
		ref->box = math::Rect(Vec(G::kRefX, G::kRefY), Vec(G::kRefW, G::kRefH));
		addChild(ref);
		look::addTag(this, module, Vec(kEcorceWidth - cernes::kMargin - 200.f, 10.f), 200.f);

		// (corr3) The masters answer as the scenes of every machine (they were recalled at once, and Shift stored).
		facade::addEditorScenes(this, module ? &module->surface_->editor : nullptr, Vec(G::kRightX, G::kMastersY), Vec(4 * G::kKeyPitch, G::kKeyH), 0.f, G::kKeyPitch)->count = 4;
		EcorceScenesB* more = new EcorceScenesB;  // (lot 9) two lines of four
		more->link = module ? &module->surface_->editor : nullptr;
		more->pitch = G::kKeyPitch;
		more->box = math::Rect(Vec(G::kRightX, G::keyY(G::kMastersY, 4)), Vec(4 * G::kKeyPitch, G::kKeyH));
		addChild(more);
		for (int t = 0; t < pushecorce::T_COUNT; t++) {
			EcorceHit* h = new EcorceHit;
			h->box.pos = Vec(G::keyX(t), G::keyY(G::kPadsY, t));
			h->box.size = Vec(G::kKeyW, G::kKeyH);
			h->click = [this, module, t](bool shift) {  // (v2) Shift + click on RESET = LEARN, (corr3) on A/B = DELTA
				const bool delta = shift && t == pushecorce::T_AB;
				if (module)
					module->askTool.store(shift && t == pushecorce::T_RESET ? Ecorce::kAskLearn : delta ? Ecorce::kAskDelta : t, std::memory_order_release);
				deltaMouse = deltaMouse || delta;
			};
			addChild(h);
		}
		// The editor, magnified (its words at 12 px): every control, every tab.
		look::addEditor(this, ecorceEditor(module), Vec(G::kEditorX + 5.f, G::kEditorY + 5.f), Vec(G::kEditorW - 10.f, G::kEditorH - 10.f), G::kEditorZoom);
		// TARGET: its knob beside the outputs (the meter's scale shows it).
		look::addKnob(this, Vec(G::bayCol(3), G::kBayY), Ecorce::PANEL_PARAM + ecorce::P_TARGET, cernes::kKnobMid, resin());

		look::addJack(this, Vec(G::bayCol(0), G::kBayY), Ecorce::IN_L_INPUT, false);
		look::addJack(this, Vec(G::bayCol(1), G::kBayY), Ecorce::IN_R_INPUT, false);
		look::addJack(this, Vec(G::bayCol(2), G::kBayY), Ecorce::ENERGY_INPUT, false);
		look::addJack(this, Vec(G::bayCol(4), G::kBayY), Ecorce::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(G::bayCol(5), G::kBayY), Ecorce::OUT_R_OUTPUT, true);
	}

	/// The bank's disk (the UI thread) with no Push Core in the rack.
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (m) {
			m->serviceUser();
			m->surface_->ref.service();  // (lot 9)
#ifdef PUSHRACK_APP
			const bool paged = graph_ && graph_->pageAsks();
			const bool here = !ecorceOffScreen(this) || paged;
			if (deltaPage_ && !paged) {
				m->askTool.store(Ecorce::kAskDeltaOff, std::memory_order_release);
				deltaPage_ = false;
			}
#else
			const bool here = !ecorceOffScreen(this);
#endif
			if (wasHere && !here && m->surface_->front().ref)
				m->askRefOff.store(true, std::memory_order_release);
			if (wasHere && !here && m->surface_->front().listen >= 0)  // (lot 10)
				m->surface_->editor.act(pushecorce::PA_LISTEN_OFF);
			wasHere = here;
		}
		if (deltaMouse && !visible && m) {
			m->askTool.store(Ecorce::kAskDeltaOff, std::memory_order_release);
			deltaMouse = false;
		}
	}

	/// (lot 9) A WAV or an AIFF dropped on the panel: the reference.
	void onPathDrop(const PathDropEvent& e) override {
		if (!m || e.paths.empty())
			return;
		m->surface_->ref.ask(e.paths[0]);
		e.consume(this);
	}

	void appendContextMenu(ui::Menu* menu) override {
		Ecorce* mod = dynamic_cast<Ecorce*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kEcorceHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushecorce::modTable(), mod);  // (2026-11-05)
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [mod]() { return mod->surface_->editor.follow.load(); },
		                                  [mod](bool v) { mod->surface_->editor.follow.store(v); }));
		menu->addChild(createBoolMenuItem("Master insert, after ORAGE (no cable in IN L / R)", "",
			[mod]() { return mod->insertWanted.load(); },
			[mod](bool v) { mod->insertWanted.store(v); }));
		menu->addChild(createMenuItem("LEARN: set INPUT so that the master lands on TARGET", "Shift+RESET",  // (v2)
			[mod]() { mod->askTool.store(Ecorce::kAskLearn, std::memory_order_release); }));
		menu->addChild(createCheckMenuItem("DELTA: hear only what the chain takes away", "Shift+A/B", [mod]() { return mod->surface_->front().delta; },
			[this, mod]() {  // (corr3)
				mod->askTool.store(Ecorce::kAskDelta, std::memory_order_release);
				deltaMouse = true;
			}));
		menu->addChild(createMenuItem("Reference: open a WAV or AIFF...", "or drop it on ECORCE", [mod]() { ecorceOpenRef(mod); }));  // (lot 9)
#ifdef PUSHRACK_APP
		menu->addChild(createSubmenuItem("Copy the master that plays to", "", [mod](ui::Menu* sub) {
			const auto& now = mod->surface_->front();
			const int page = session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed));
			for (int k = 0; k < session::kScenesPerPage; k++) {
				const int i = page * session::kScenesPerPage + k;
				if (i != now.sceneNow)
					sub->addChild(createMenuItem(std::string(session::sceneTag(i)) + "  " + ((now.used >> i) & 1u ? now.name[i] : "empty"), "",
					                             [mod, i]() { mod->surface_->editor.scene(core::SC_COPY, i); }));
			}
		}));
#endif
		menu->addChild(createMenuItem("Save the controls in the bank", "",
			[mod]() { mod->askUserSave.store(true, std::memory_order_release); }));
		menu->addChild(createSubmenuItem("Load from the bank", "", [mod](ui::Menu* sub) {
			int n = mod->userBank_.count();
			if (n == 0)
				sub->addChild(createMenuLabel("(empty: save first)"));
			for (int i = 0; i < n; i++)
				sub->addChild(createMenuItem(mod->userBank_.name(i), "", [mod, i]() { mod->userBank_.askLoad(i); }));
		}));
	}
};

}  // namespace
