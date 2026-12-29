#pragma once
// The panel of Push BRUME (instruments/Brume.cpp includes this file after the
// module, in its own translation unit). Drawn in code (NanoVG): BRUME is no
// replica, it has no picture to copy.
//
// (2026-11-19, CERNES) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a blue-grey wood, a resin of mist, sheets of mist in the
// title band, the brand disc with six rings. 74 HP (58 before). The layout was
// thought again around what one plays (the numbers: core/cernes/BrumeGeom.hpp):
//
//   the sky      (top left, the first thing seen) the atmosphere big (or the
//                one it goes towards, the morph or the voyage as a line that
//                fills), VOYAGE / ABSORB / FREEZE as lights; the eight layers
//                as layers of mist over the horizon: the height of a band is
//                its level, its waves move with its modulation, its colour is
//                the layer's (the hues of its pads on the Push), a muted one
//                red, its engine named at its left end, the layer the editor
//                shows marked; the live spectrum of BRUME's output behind (32
//                bands, read in the window's thread from a ring the module fills)
//   the editor   (bottom left, magnified 1.5) everything the Push sets: the
//                selector 1-8 = the layer it shows, the eight tabs, PUSH =
//                follow; the bar of the Push's buttons
//   SCENES       (top right) the eight atmospheres as keys (click = next bar,
//                Shift = now, held = store as the Push, right click =
//                the menu); ENERGY
//                (the breath) under them
//   the bay      (right) IN (ABS L, ABS R, V/OCT, GATE) and OUT L / R; the
//                eight LAYER OUT in their colours; the eight MODULATOR OUT;
//                MOD IN 1-4 with their AMOUNT and target, CV OUT 1-2 (a right
//                click on a jack or its label = the menu tab > layer > control)
// The ids of the params and the jacks did not change.
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "FindSound.hpp"
#include "InsertMenu.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "SlotNames.hpp"
#include "Look.hpp"  // (2026-11-19, CERNES)
#include "../core/cernes/BrumeGeom.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSay.hpp"
#include "../core/AppSpot.hpp"
#endif

#include <cmath>
#include <osdialog.h>  // (ultime) the Grains layer's file

namespace {

namespace G = cernes::brumeGeom;
const float kBrumeWidth = G::kW;  // 1110 (870 before CERNES)

// (v2 FRICHE) The same panel for FRICHE (struct Friche, instruments/Brume.cpp):
// its identity (the rust, the girders), its words; the resin is the one of the
// panel drawn (the look's chrome, set by the widget's Scope).
inline const cernes::Identity& brumeId(bool friche = false) { return cernes::identity(friche ? cernes::kIdFriche : cernes::kIdBrume); }
inline NVGcolor resin(float a = 1.f) {
	NVGcolor c = look::chrome().accent;
	c.a = a;
	return c;
}

NVGcolor layerColor(int l, float alpha) {
	static const unsigned char rgb[brume::kLayers][3] = {
		{232, 228, 218}, {112, 132, 172}, {172, 152, 204}, {122, 152, 92},
		{150, 204, 204}, {204, 142, 162}, {142, 192, 232}, {192, 152, 102},
	};
	return nvgRGBAf(rgb[l][0] / 255.f, rgb[l][1] / 255.f, rgb[l][2] / 255.f, alpha);
}

/// The motif of the band: sheets of mist drifting one over the other, their
/// edges wavering, fading downwards.
inline void brumeMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	// (2026-11-20) Soft wisps, feathered all round: no hard edge where the
	// motif starts and stops, thinner towards both ends.
	NVGcolor res = rgb(id.resin);
	const float span = std::max(1.f, x1 - x0);
	// (2026-11-20, round 2) Long overlapping streaks, so each sheet reads as
	// one drifting band and not as blurred words.
	for (int k = 0; k < 3; k++) {
		float y = 10.f + k * 8.f, ph = 1.7f * k;
		for (float x = x0 + 60.f + 55.f * k; x < x1 - 60.f; x += 110.f) {
			float t = (x - x0) / span;
			float fade = std::sin(float(M_PI) * t);
			float cy = y + 3.f * std::sin(x * 0.006f + ph);
			float bw = 200.f + 50.f * std::sin(x * 0.011f + ph), bh = 2.f + 1.5f * fade;
			float a = (0.05f + 0.02f * (2 - k)) * fade;
			nvgBeginPath(vg);
			nvgRect(vg, x - bw / 2.f - 16.f, cy - bh / 2.f - 14.f, bw + 32.f, bh + 28.f);
			nvgFillPaint(vg, nvgBoxGradient(vg, x - bw / 2.f, cy - bh / 2.f, bw, bh, bh / 2.f, 16.f, alpha(res, a), alpha(res, 0.f)));
			nvgFill(vg);
		}
	}
}

/// The plate: the wood, the band, the wells, the labels of the bay (once, in a framebuffer).
void paintBrume(NVGcontext* vg, bool friche = false) {
	using namespace cernes;
	const Identity& id = brumeId(friche);
	plate(vg, G::kW, kPanelH, id);
	if (friche)  // (v2 FRICHE)
		header(vg, G::kW, id, "dark rolling drones  \xC2\xB7  eight layers on the tempo", -1.f, cernes::motif);
	else
		header(vg, G::kW, id, "drones and slow textures  \xC2\xB7  eight layers", -1.f, brumeMotif);
	well(vg, G::kSkyX, G::kSkyY, G::kSkyW, G::kSkyH, 8.f);
	well(vg, G::kEditorX, G::kEditorY, G::kEditorW, G::kEditorH, 8.f);
	section(vg, G::kRightX, G::kSceneTitleY, "SCENES", G::kW - kMargin);
	text(vg, G::kRightX, G::kEnergyY, friche ? "MENACE" : "ENERGY", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	// The bay.
	sectionCentered(vg, G::ioCol(0) - 22.f, G::ioCol(3) + 22.f, G::kIoTitleY, "IN");
	sectionCentered(vg, G::ioCol(4) - 22.f, G::ioCol(5) + 22.f, G::kIoTitleY, "OUT");
	static const char* const io[6] = {"ABS L", "ABS R", "V/OCT", "GATE", "L", "R"};
	for (int c = 0; c < 6; c++)
		text(vg, G::ioCol(c), G::kIoLabelY, io[c], kFontLabel, c < 4 ? ink() : resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	sectionCentered(vg, G::rowCol(0) - 18.f, G::rowCol(7) + 18.f, G::kLayerTitleY, "LAYER OUT");
	sectionCentered(vg, G::rowCol(0) - 18.f, G::rowCol(7) + 18.f, G::kModOutTitleY, "MODULATOR OUT");
	char n[16];
	for (int l = 0; l < brume::kLayers; l++) {
		std::snprintf(n, sizeof(n), "%d", l + 1);
		text(vg, G::rowCol(l), G::kLayerNumY, n, kFontLabel, layerColor(l, 1.f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		text(vg, G::rowCol(l), G::kModOutNumY, n, kFontLabel, layerColor(l, 0.8f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int i = 0; i < core::kModIns; i++) {
		std::snprintf(n, sizeof(n), "MOD %d", i + 1);
		text(vg, G::kModX + i * G::kModPitch + G::kTrimDX / 2.f, G::kModTitleY, n, kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int o = 0; o < core::kCvOuts; o++) {
		std::snprintf(n, sizeof(n), "CV %d", o + 1);
		text(vg, G::kCvX + o * G::kCvPitch, G::kModTitleY, n, kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	vline(vg, (G::kModX + 3 * G::kModPitch + G::kTrimDX + G::kCvX) / 2.f, G::kModTitleY - 6.f, kPanelH - 10.f, ink(0.08f));
}

/// The layer the editor shows (its selector, or the Push's when it follows).
inline int brumeShownLayer(const core::EditorLink* link) {
	if (!link)
		return 0;
	int l = link->follow.load(std::memory_order_relaxed) ? link->pushElement.load(std::memory_order_relaxed) : link->panelElement.load(std::memory_order_relaxed);
	return std::max(0, std::min(brume::kLayers - 1, l));
}

/// (souris) M and S beside the name of each layer: a click = its mute, its solo (what Shift + its button and
/// Solo + its button do on the Push); its name: the layer the editor shows.
struct BrumeSky : widget::Widget APP_SPOTS {
	Brume* module = nullptr;
	enum Hit { H_NONE, H_MUTE, H_SOLO, H_NAME };
	static Hit hitAt(Vec p, int& l) {
		if (p.x < G::kMuteX || p.x > G::kNameX + 70.f)
			return H_NONE;
		l = static_cast<int>(std::floor((G::kLayerBase + 2.5f - p.y) / G::kLayerGap));
		if (l < 0 || l >= brume::kLayers)
			return H_NONE;
		return p.x < G::kMuteX + G::kMsW + 1.f ? H_MUTE : p.x < G::kSoloX + G::kMsW + 1.f ? H_SOLO : H_NAME;
	}
	static math::Rect keyBox(Hit h, int l) {
		return h == H_NAME ? math::Rect(Vec(G::kNameX, G::msY(l)), Vec(60.f, G::kMsH))
		                   : math::Rect(Vec(h == H_MUTE ? G::kMuteX : G::kSoloX, G::msY(l)), Vec(G::kMsW, G::kMsH));
	}
	Hit over = H_NONE;
	int overLayer = -1;
#ifdef PUSHRACK_APP
	appcore::Tip hoverTip;
	/// "#mute 3", "#solo 3", "#layer 3".
	bool spot(const char* word, math::Rect& out) override {
		static const struct { const char* w; Hit h; } kWords[3] = {{"#mute", H_MUTE}, {"#solo", H_SOLO}, {"#layer", H_NAME}};
		for (const auto& k : kWords)
			if (const int l = numbered(word, k.w); l > 0 && l <= brume::kLayers)
				return place(this, keyBox(k.h, l - 1), out);
		return false;
	}
#endif
	void setOver(Hit h, int l) {
		if (h == over && l == overLayer)
			return;
		over = h, overLayer = l;
#ifdef PUSHRACK_APP
		hoverTip.say(h == H_NONE ? std::string() : h == H_MUTE ? string::f("Mute layer %d", l + 1) : h == H_SOLO ? string::f("Solo layer %d", l + 1)
		                                         : string::f("Layer %d: show its settings", l + 1));
#endif
	}
	void onHover(const event::Hover& e) override {
		int l = -1;
		const Hit h = module ? hitAt(e.pos, l) : H_NONE;
		setOver(h, h == H_NONE ? -1 : l);
		if (h != H_NONE)
			e.consume(this);
		else
			Widget::onHover(e);
	}
	void onLeave(const event::Leave& e) override {
		setOver(H_NONE, -1);
		Widget::onLeave(e);
	}
	void onButton(const event::Button& e) override {
		int l = -1;
		const Hit h = module && e.button == GLFW_MOUSE_BUTTON_LEFT ? hitAt(e.pos, l) : H_NONE;
		if (h == H_NONE) {
			Widget::onButton(e);
			return;
		}
		if (e.action == GLFW_PRESS) {
			core::EditorLink& link = module->surface_->editor;
			if (h == H_NAME)
				link.panelElement.store(l, std::memory_order_relaxed);
			else
				link.act(h == H_MUTE ? pushbrume::PA_MUTE : pushbrume::PA_SOLO, l);
		}
		e.consume(this);
	}
	bool friche = false;  // (v2 FRICHE) the browser's picture: FRICHE's engines
	float time = 0.f;
	float bands[32] = {};

	// (r4 perf) The window and the coefficients worked out once (32 x 1024 cos of
	// the library at every frame before, 1 to 2 ms of the UI thread): the same floats.
	float coeffSr = 0.f, coeffOf[32] = {};
	float lastV[32] = {};  // (perf GPU, 2) the bands last worked out
	unsigned spectrumFrame = 0;
	static const float* hann() {
		static const struct W {
			float v[1024];
			W() {
				for (int i = 0; i < 1024; i++)
					v[i] = 0.5f - 0.5f * std::cos(2.f * float(M_PI) * i / (1024 - 1));
			}
		} table;
		return table.v;
	}
	void spectrum() {
		if (!module)
			return;
		const int n = 1024;
		int w = module->scopeWrite_.load(std::memory_order_acquire);
		float sr = APP->engine->getSampleRate();
		if (sr != coeffSr) {
			coeffSr = sr;
			for (int b = 0; b < 32; b++) {
				float hz = 40.f * std::pow(2.f, b * 9.f / 31.f);  // 40 Hz to 20 kHz
				coeffOf[b] = 2.f * std::cos(2.f * float(M_PI) * hz / sr);
			}
		}
		// (2026-11-20, perf GPU) a silent window gives v = 0 in every band (the
		// formula below: -120 dB): 32 x 1024 products skipped; and a band that has
		// sunk under 1e-4 (0.01 px high) is 0, so that a silent sky stops painting.
		bool silent = true;
		for (int i = 0; i < n && silent; i++)
			silent = module->scope_[(w - n + i) & (Brume::kScope - 1)] == 0.f;
		if (silent) {
			for (int b = 0; b < 32; b++) {
				lastV[b] = 0.f;
				bands[b] += (0.f - bands[b]) * 0.3f;
				if (std::fabs(bands[b]) < 1e-4f)
					bands[b] = 0.f;
			}
			return;
		}
		// (2026-11-20, perf GPU, 2) the 32 bands worked out every other frame (the
		// sky is painted at 30 Hz at most); the smoothing goes on at each frame
		// towards the last ones (the eye sees no difference; drawing, not sound).
		// (v10, rapport PERF) every fourth frame (15 Hz at 60 images a second; the
		// smoothing glides between): half the Goertzel of before, the sky alike.
		if ((spectrumFrame++ & 3) != 0) {
			for (int b = 0; b < 32; b++)
				bands[b] += (lastV[b] - bands[b]) * 0.3f;
			return;
		}
		const float* hw = hann();
		for (int b = 0; b < 32; b++) {
			float coeff = coeffOf[b];
			float s1 = 0.f, s2 = 0.f;
			for (int i = 0; i < n; i++) {
				float x = module->scope_[(w - n + i) & (Brume::kScope - 1)];
				float win = hw[i];
				float s0 = x * win + coeff * s1 - s2;
				s2 = s1;
				s1 = s0;
			}
			float mag = std::sqrt(std::fmax(0.f, s1 * s1 + s2 * s2 - coeff * s1 * s2)) / (n * 0.25f);
			float db = 20.f * std::log10(mag + 1e-6f);
			float v = math::clamp((db + 70.f) / 70.f, 0.f, 1.f);
			lastV[b] = v;
			bands[b] += (v - bands[b]) * 0.3f;
		}
	}

	// (r4 perf, screens) The clock of the waves and the spectrum's smoothing go on
	// at each frame; the picture is painted into a framebuffer at 30 Hz at most,
	// again only when it changed.
	facade::FbCache cache{1.f / 30.f};
	// (corr genres, G-15) The words over the mist (the layers' names, the
	// atmosphere, FREEZE ABSORB VOYAGE) in a framebuffer of their own, painted
	// again only when they change (as FORET's and CANOPEE's screens): the mist
	// that moves at 30 Hz while a layer sounds no longer draws them each time.
	facade::FbCache textCache{1.f / 30.f};
	BrumeSky() {
		cache.painter = [this](const DrawArgs& a) { paintPart(a, 0); };
		textCache.painter = [this](const DrawArgs& a) { paintPart(a, 1); };
	}
	void step() override {
		// (corr3) Hidden (Sylve shows one machine): the sky waits, the image is made again when it is back.
		const widget::Widget* shown = this;
		while (shown && shown->visible)
			shown = shown->parent;
		if (shown)
			return;
		// (2026-11-20, perf GPU) the mist moves while a layer sounds; all silent,
		// it stands still (it drifted at 30 images a second, sound or not).
		bool heard = !module;
		if (module) {
			const pushbrume::Surface::Shown& s = module->surface_->front();
			for (int l = 0; l < brume::kLayers && !heard; l++)
				heard = s.level[l] > 1e-6f;
		}
		if (heard)
			time += 1.f / 60.f;
		spectrum();
		core::PaintSig g;
		g.addFloat(time);
		// (v10, rapport PERF) the bands as the eye sees them (96 px high: a step of
		// 0.75 px): the smoothing's last thousandths no longer repaint the sky.
		uint8_t seen[32];
		for (int b = 0; b < 32; b++)
			seen[b] = static_cast<uint8_t>(math::clamp(bands[b], 0.f, 1.f) * 127.f + 0.5f);
		g.addBytes(seen, sizeof(seen));
		if (module) {
			const pushbrume::Surface::Shown& s = module->surface_->front();
			g.addBytes(&s, sizeof(s));
			g.addFloat(module->surface_->engine.voyageLength);
			g.addInt(brumeShownLayer(&module->surface_->editor));
			if (s.target >= 0 && s.target < brume::kScenes)
				g.addText(module->surface_->engine.scene[s.target].name);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		core::PaintSig t;  // (corr genres, G-15) what the words show, nothing of the mist
		if (module) {
			const pushbrume::Surface::Shown& s = module->surface_->front();
			for (int l = 0; l < brume::kLayers; l++)
				t.addInt(s.kind[l]), t.addInt(s.muted[l] ? 1 : 0), t.addInt(s.notes[l] ? 1 : 0);
			t.addInt(module->surface_->editor.actionState(pushbrume::PA_SOLO));
			t.addInt(over), t.addInt(overLayer);
			t.addInt(s.current), t.addInt(s.target), t.addText(s.atmos);
			if (s.target >= 0 && s.target < brume::kScenes)
				t.addText(module->surface_->engine.scene[s.target].name);
			const float prog = s.target >= 0 ? s.morph
			                 : (s.voyage && s.voyageStep >= 0 ? 1.f - s.voyageLeft / std::fmax(1.f, module->surface_->engine.voyageLength) : 0.f);
			t.addInt(static_cast<int>(math::clamp(prog, 0.f, 1.f) * 400.f));  // the bar, to the pixel
			t.addInt(s.freeze ? 1 : 0), t.addInt(s.absorb ? 1 : 0), t.addInt(s.voyage ? 1 : 0);
			t.addInt(brumeShownLayer(&module->surface_->editor));
		}
		textCache.step(this, t.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paintPart(args, 0);
		if (!textCache.draw(args))
			paintPart(args, 1);
	}
	void paint(const DrawArgs& args) {
		paintPart(args, 0);
		paintPart(args, 1);
	}
	/// part 0: the sky, the spectrum, the mist; part 1: the words over them.
	void paintPart(const DrawArgs& args, int part) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const float w = box.size.x, h = box.size.y;
		// The sky in the well: the night above, the pearl of the horizon.
		const float horizon = G::kLayerBase + 2.f;
		if (part == 0) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, 0.f, 0.f, w, h, 8.f);
			nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, 20.f, 0.f, horizon, nvgRGBA(0, 0, 0, 0), resin(0.10f)));
			nvgFill(vg);
		}
		// The module browser: four layers sounding, named by their engines.
		static const pushbrume::Surface::Shown* restOf[2] = {nullptr, nullptr};
		const pushbrume::Surface::Shown*& rest = restOf[friche ? 1 : 0];
		if (!rest) {
			const bool f = friche;
			pushbrume::Surface::Shown* r = new pushbrume::Surface::Shown;
			for (int l = 0; l < brume::kLayers; l++) {
				r->kind[l] = f ? brume::friche::kHomeKind[l] : brume::kHomeKind[l];
				r->level[l] = l < 4 ? 1.6f - 0.3f * l : 0.f;
				r->notes[l] = l < 4 ? 1 : 0;
				r->mod[l] = 0.3f * l;
			}
			r->current = 0;
			std::snprintf(r->atmos, sizeof(r->atmos), "%s", f ? "USINE" : "AUBE");
			r->used = 0x0F;
			rest = r;
		}
		const pushbrume::Surface::Shown& s = module ? module->surface_->front() : *rest;
		const int shownLayer = module ? brumeShownLayer(&module->surface_->editor) : 0;
		const float left = 8.f, right = w - 8.f;
		if (part == 0) {  // (corr genres, G-15)
			// The spectrum behind (worked out in step(); the browser: a soft hill).
			float bw = (right - left) / 32.f;
			for (int b = 0; b < 32; b++) {
				float v = module ? bands[b] : 0.55f * std::exp(-(b - 9.f) * (b - 9.f) / 60.f) + 0.12f;
				float bh = v * 96.f;
				rrect(vg, left + b * bw + 1.f, horizon - bh, bw - 2.f, bh, 1.f, resin(0.07f));
			}
			// The layers of mist, the first nearest the horizon.
			nvgSave(vg);
			nvgIntersectScissor(vg, 2.f, 2.f, w - 4.f, h - 4.f);
			for (int l = brume::kLayers - 1; l >= 0; l--) {
				float level = math::clamp(s.level[l] * 0.35f, 0.f, 1.f);
				float base = G::kLayerBase - l * G::kLayerGap;
				float height = 3.f + G::kLayerTall * std::sqrt(level);
				float speed = 0.15f + 0.1f * l;
				float wobble = 0.3f + 0.7f * math::clamp(std::fabs(s.mod[l]), 0.f, 1.f);
				NVGcolor c = s.muted[l] ? rgb(kMute, 0.30f) : layerColor(l, 0.10f + 0.5f * std::sqrt(level));
				nvgBeginPath(vg);
				nvgMoveTo(vg, left, base);
				for (int x = 0; x <= 48; x++) {
					float px = left + (right - left) * x / 48.f;
					float ph = x * 0.3f + time * speed + l * 1.7f;
					float y = base - height * (0.55f + 0.45f * wobble * std::sin(ph) * std::sin(ph * 0.37f + time * 0.11f));
					nvgLineTo(vg, px, y);
				}
				nvgLineTo(vg, right, base + 6.f);
				nvgLineTo(vg, left, base + 6.f);
				nvgClosePath(vg);
				nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, base - height, 0.f, base + 6.f, c, nvgRGBAf(c.r, c.g, c.b, 0.f)));
				nvgFill(vg);
			}
			nvgRestore(vg);
			return;
		}
		// Their names, over the mist: the layer the editor shows marked.
		const int solo = module ? module->surface_->editor.actionState(pushbrume::PA_SOLO) : 0;
		for (int l = 0; l < brume::kLayers; l++) {
			float base = G::kLayerBase - l * G::kLayerGap;
			char name[32];
			std::snprintf(name, sizeof(name), "%d  %s", l + 1, brume::kindName(s.kind[l]));
			const bool alone = (solo >> l) & 1, silent = s.muted[l] || (solo && !alone);  // not heard: muted, or another one alone
			NVGcolor c = s.muted[l] ? rgb(kMute) : layerColor(l, silent ? 0.3f : s.notes[l] ? 1.f : 0.5f);
			if (l == shownLayer)
				rrect(vg, 7.f, base - 9.f, 2.f, 9.f, 1.f, resin());
			const bool here = l == overLayer;
			key(vg, G::kMuteX, G::msY(l), G::kMsW, G::kMsH, s.muted[l], rgb(kMute), "M", kFontMin, !(here && over == H_MUTE));
			key(vg, G::kSoloX, G::msY(l), G::kMsW, G::kMsH, alone, rgb(kSolo), "S", kFontMin, !(here && over == H_SOLO));
			text(vg, G::kNameX, base - 4.5f, name, kFontLabel, here && over == H_NAME ? ink() : c);
			if (silent)
				text(vg, G::kNameX + width(vg, name, kFontLabel) + 8.f, base - 4.5f, s.muted[l] ? "MUTE" : "SOLO ELSEWHERE", kFontSection, s.muted[l] ? rgb(kMute) : dim());
		}
		hline(vg, 4.f, w - 4.f, horizon, ink(0.25f));

		// The atmosphere, the morph, the voyage.
		char line[64];
		NVGcolor lc = ink();
		if (s.target >= 0 && module)
			std::snprintf(line, sizeof(line), "%d %s  \xE2\x80\xBA  %d %s", s.current + 1, s.current >= 0 ? s.atmos : "", s.target + 1,
			              module->surface_->engine.scene[s.target].name);
		else if (s.current >= 0)
			std::snprintf(line, sizeof(line), "%d  %s", s.current + 1, s.atmos);
		else {
			std::snprintf(line, sizeof(line), "NO ATMOSPHERE");
			lc = dim();
		}
		text(vg, 14.f, G::kLine1Y, line, kFontBig, lc);
		float lw = width(vg, line, kFontBig);
		float prog = s.target >= 0 ? s.morph
		           : (s.voyage && s.voyageStep >= 0 && module ? 1.f - s.voyageLeft / std::fmax(1.f, module->surface_->engine.voyageLength) : 0.f);
		if (prog > 0.f) {
			const float px = 14.f, pw = std::max(120.f, lw);
			rrect(vg, px, G::kLine1Y + 13.f, pw, 3.f, 1.5f, nvgRGBA(0, 0, 0, 140));
			rrect(vg, px, G::kLine1Y + 13.f, pw * math::clamp(prog, 0.f, 1.f), 3.f, 1.5f, resin());
		}
		// VOYAGE, ABSORB, FREEZE: lights at the right of the first line.
		struct St { const char* w; bool on; };
		const St sts[3] = {{"FREEZE", s.freeze}, {"ABSORB", s.absorb}, {"VOYAGE", s.voyage}};
		float x = w - 14.f;
		for (const St& st : sts) {
			float tw = width(vg, st.w, kFontLabel);
			text(vg, x, G::kLine1Y + 0.5f, st.w, kFontLabel, st.on ? ink() : faint(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			light(vg, x - tw - 9.f, G::kLine1Y, st.on, resin(), 3.5f);
			x -= tw + 28.f;
		}
	}
};

/// The scenes and ENERGY (the right): repainted only when they change.
struct BrumeSide : widget::Widget {
	Brume* module = nullptr;
	facade::FbCache cache{0.f};
	void step() override {
		core::PaintSig g;
		if (module) {
			const pushbrume::Surface::Shown& s = module->surface_->front();
			g.addInt(s.current), g.addInt(s.queued), g.addInt(s.used), g.addFloat(s.breath);
			if (s.queued >= 0)  // (corr3) only a scene that waits blinks
				g.addBlink(system::getTime(), 0.5);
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
		using namespace cernes;
		NVGcontext* vg = args.vg;
		int current = 0, queued = -1, used = 0x0F;
		float breath = 0.5f;
		if (module) {
			const pushbrume::Surface::Shown& s = module->surface_->front();
			current = s.current, queued = s.queued, used = s.used, breath = s.breath;
		}
		bool blinkOn = std::fmod(system::getTime(), 0.5) < 0.25;
		char n[4];
		for (int b = 0; b < 8; b++) {  // (patterns32) the rack's page shown: "B3"
			const int i = session::buttonPattern(b);
			float x = G::kRightX + b * G::kScenePitch;
			bool u = (used >> i) & 1, now = current == i, blink = queued == i && blinkOn;
			std::snprintf(n, sizeof(n), "%s", session::sceneTag(i));
			key(vg, x, G::kSceneY, G::kSceneW, G::kSceneH, now || blink, now ? resin() : resin(0.55f), n, kFontLabel, !u);
		}
		const float gx = G::kRightX + 62.f, gw = G::kW - kMargin - gx, gy = G::kEnergyY;
		rrect(vg, gx, gy - 4.f, gw, 8.f, 4.f, nvgRGBA(0, 0, 0, 130));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, gx, gy - 4.f, std::max(8.f, gw * math::clamp(breath, 0.f, 1.f)), 8.f, 4.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, resin(0.35f), ink()));
		nvgFill(vg);
		vline(vg, gx + gw * 0.5f, gy - 6.f, gy + 6.f, ink(0.4f));
	}
};

// --- the editor of the panel (2026-10-26) ------------------------------------------------------
/// The buttons of the Push on BRUME (pushbrume::PanelAction), in the bar and
/// in the tabs SOURCE, AMPLI, MOD, PAS and + ESPACE. "the layer" = the layer
/// the editor shows (its selector, 1-8).
enum BrumeMenu { BM_NOTES = 1000, BM_TARGETS, BM_ATMOS, BM_SOUND, BM_USER, BM_GEN, BM_MUTATE, BM_LOCKS };
const facade::EditorButton kBrumeButtons[] = {
	{"UNDO", "Undo (sixteen levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	{"NOTES", "The notes of the layer: the pads of its column (tap = sounds and stays, again = fades)", BM_NOTES, facade::EB_MENU, -1, 0, false},
	// (2026-11-03) New = MUTATE, Shift + New = GEN, Delete + New = back to the anchor.
	{"MUTATE", "A variation of the anchor, slow (New); SEQ 2/4 sets how far", pushbrume::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"ANCHOR", "Back to MUTATE's anchor (Delete + New); lit = a variation plays", pushbrume::PA_ANCHOR, facade::EB_TOGGLE, -1, 0, false},
	{"GEN", "A whole atmosphere in a style (Shift + New; + a pad of the bottom row = that style)", BM_GEN, facade::EB_MENU, -1, 0, false},
	{"CLEAR", "The notes of the layer go, even under the pedal (Delete + its button)", pushbrume::PA_CLEAR, facade::EB_BUTTON, -1, 0, true},
	{"SOLO", "The layer alone (Track: row 2)", pushbrume::PA_SOLO, facade::EB_TOGGLE, -1, 0, true},
	{"ABSORB", "Absorb on / off (Accent): another sound into the grains and the SMR", pushbrume::PA_ABSORB, facade::EB_TOGGLE, -1, 0, false},
	{"FREEZE", "The drone held as a cloud / let go (Repeat)", pushbrume::PA_FREEZE, facade::EB_TOGGLE, -1, 0, false},
	{"TAPE", "The tape loop takes one whole loop (Record)", pushbrume::PA_TAPE, facade::EB_TOGGLE, -1, 0, false},
	{"VOYAGE", "The voyage on / off: the atmospheres follow each other (Shift + Clip)", pushbrume::PA_VOYAGE, facade::EB_TOGGLE, -1, 0, false},
	{"PEDAL", "Every note held (pedal 1)", pushbrume::PA_PEDAL, facade::EB_TOGGLE, -1, 0, false},
	{"ATMOS", "A factory atmosphere (Browse; hold an empty scene to keep it)", BM_ATMOS, facade::EB_MENU, -1, 0, false},
	{"SOUND", "A sound of the layer's engine (Browse)", BM_SOUND, facade::EB_MENU, -1, 0, false},
	{"USER", "Your bank: save, load (User)", BM_USER, facade::EB_MENU, -1, 0, false},
	// SOURCE: the sounds of the engine, a chord.
	{"SOUND", "A sound of the layer's engine", BM_SOUND, facade::EB_MENU, core::TAB_SOURCE, 0, false},
	{"NOTES", "The notes of the layer", BM_NOTES, facade::EB_MENU, core::TAB_SOURCE, 0, false},
	{"CHORD", "A new chord for the layer (MUTATE HARMONY: Shift + New + the first pad of row 2)", pushbrume::PA_NEW, facade::EB_BUTTON, core::TAB_SOURCE, 0, true},
	// AMPLI: the gestures of Track.
	{"SOLO", "The layer alone", pushbrume::PA_SOLO, facade::EB_TOGGLE, core::TAB_AMPLI, 0, true},
	{"CLEAR", "Its notes go", pushbrume::PA_CLEAR, facade::EB_BUTTON, core::TAB_AMPLI, 0, true},
	{"NOTES", "The notes of the layer", BM_NOTES, facade::EB_MENU, core::TAB_AMPLI, 0, false},
	{"PEDAL", "Every note held (pedal 1)", pushbrume::PA_PEDAL, facade::EB_TOGGLE, core::TAB_AMPLI, 0, false},
	// MOD: the targets of the modulator (Clip, row 5).
	{"TARGETS", "What the layer's modulator moves, and on which layers (Clip: row 5)", BM_TARGETS, facade::EB_MENU, core::TAB_MOD, 0, false},
	// PAS: the voyage.
	{"VOYAGE", "The voyage on / off", pushbrume::PA_VOYAGE, facade::EB_TOGGLE, core::TAB_PAS, 0, false},
	{"LOCKS", "The locks of a step of the voyage: edit them here, clear them (Clip: a step held + an encoder)", BM_LOCKS, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"GEN", "GEN in a style", BM_GEN, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"MUTATE", "MUTATE: every kind, or one (HARMONY, LAYERS, VOYAGE, MOTION, SPACE)", BM_MUTATE, facade::EB_MENU, core::TAB_PAS, 0, false},
	// + ESPACE: Absorb, Freeze, the tape.
	{"ABSORB", "Absorb on / off (Accent)", pushbrume::PA_ABSORB, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"FREEZE", "Freeze (Repeat)", pushbrume::PA_FREEZE, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"TAPE", "The tape takes one loop (Record)", pushbrume::PA_TAPE, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"TAILS", "The echo and the reverb emptied in 30 ms (Delete + Repeat)", pushbrume::PA_TAILS, facade::EB_BUTTON, core::TAB_PLUS, 0, false},  // (FINAL)
};

/// A mask of the modulator's targets in letters: L T O P S H X (level, timbre,
/// tone, pan, send, pitch, position), "-" = none.
inline void brumeTargets(int bits, char* out, size_t size) {
	static const char kLetters[brume::T_COUNT] = {'L', 'T', 'O', 'P', 'S', 'H', 'X'};
	size_t n = 0;
	for (int t = 0; t < brume::T_COUNT && n + 1 < size; t++)
		if ((bits >> t) & 1)
			out[n++] = kLetters[t];
	if (n == 0 && size > 1)
		out[n++] = '-';
	if (size)
		out[n < size ? n : size - 1] = 0;
}

facade::EditorConfig brumeEditor(Brume* module, bool friche = false) {
	facade::EditorConfig c;
	c.elementWord = "Layer";
	pushbrume::Surface* s = module ? module->surface_.get() : nullptr;
	core::EditorLink* link = s ? &s->editor : nullptr;
	c.link = link;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); }, c.moreKey = [s] { return s->appMoreKey(); };
#endif
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushbrume::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.ins = s ? &s->engine.ins : nullptr;
	// (2026-11-03) FX 4/5, 5/5 of each layer: its own insert (one place).
	for (int l = 0; l < brume::kLayers; l++)
		c.insOf[l] = s ? &s->engine.layerIns[l] : nullptr;
	c.lockName = [](int st, char* out, size_t size) { std::snprintf(out, size, "VOYAGE STEP %d", st + 1); };
	for (int l = 0; l < brume::kLayers; l++)
		c.element[l] = layerColor(l, 1.f);
	// (2026-11-19, CERNES) the editor in the wood and the cream of the panel,
	// magnified 1.5 (look::addEditor): one sub-page a row, its cells as wide as the room gives.
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x24242C);
	c.tabDim = cernes::rgb(0x44485A);  // the tabs at rest: the mist in the wood
	c.liveInk = cernes::rgb(0xB8C0DC);
	c.metrics.cellW = std::floor(((G::kEditorW - 10.f) / G::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	// The engine of each layer names its macros and native controls; SOURCE is
	// as long as the engine of the layer shown (the Push's when following).
	auto kindOf = [link, friche](int l) {
		return link ? std::max(0, std::min(brume::K_COUNT - 1, static_cast<int>(std::lround(link->shown(pushbrume::kEditKind + l)))))
		            : (friche ? brume::friche::kHomeKind[l] : brume::kHomeKind[l]);
	};
	auto shownLayer = [link]() {
		if (!link)
			return 0;
		int l = link->follow.load(std::memory_order_relaxed) ? link->pushElement.load(std::memory_order_relaxed) : link->panelElement.load(std::memory_order_relaxed);
		return std::max(0, std::min(brume::kLayers - 1, l));
	};
	c.key = [kindOf, shownLayer]() {
		uint32_t k = static_cast<uint32_t>(pushbrume::nativePages(kindOf(shownLayer())));
		for (int l = 0; l < brume::kLayers; l++)
			k = k * 31u + static_cast<uint32_t>(kindOf(l));
		return k;
	};
	std::shared_ptr<core::TabSet> tabs = std::make_shared<core::TabSet>(pushbrume::kTabShape);
	c.insOfPage = [tabs](int page) { return tabs->tabOf(page) == core::TAB_FX && tabs->subOf(page) >= pushbrume::kFxLayerInsert; };
	c.build = [kindOf, shownLayer, tabs, friche](core::EditorTable& t) {
		int kinds[brume::kLayers];
		for (int l = 0; l < brume::kLayers; l++)
			kinds[l] = kindOf(l);
		pushbrume::editorBuild(t, *tabs, kinds, shownLayer(), friche);  // (v10) no PULSE page on BRUME
	};
	// The words of the display (Surface::formatValue), from the values published.
	c.familyList = [](const core::EditCell& cell) {  // (familles) the engine of a layer
		const int ref = cell.t.ref - brume::kBBase;
		return ref >= 0 && ref < brume::kLayers * brume::B_COUNT && ref % brume::B_COUNT == brume::B_ENGINE ? brume::kKindTable.list() : core::families::List();
	};
	c.format = [kindOf, module](const core::EditCell& cell, float v, char* out, size_t size) {
		int ref = cell.t.ref, l = cell.element;
		// (29/12) What it absorbs: the machine of a slot by its name
		if (ref == brume::pG(brume::G_ABSORB_SRC) && facade::slotWord(static_cast<int>(std::lround(v)) - brume::kAbsorbSlot1, module, out, size))
			return;
		if (ref >= pushbrume::kEditShape) {  // (29/12)
			core::shape::text((ref - pushbrume::kEditShape) % core::shape::SH_COUNT, v, out, size);
			return;
		}
		if (ref >= pushbrume::kEditSurf) {  // (2026-11-03) the doses, AUTO STORE, GEN's settings
			pushbrume::SurfDef d = pushbrume::surfDef(ref - pushbrume::kEditSurf);
			pushbrume::Surface::formatValue(d.kind, d.steps, d.min, d.max, v, out, size);
			return;
		}
		if (ref >= pushbrume::kEditNative || (ref >= brume::kMacroBase && ref < brume::kRackParams)) {
			const brume::NativeTable& t = brume::nativeTable(kindOf(l));
			int i = ref >= pushbrume::kEditNative ? ref - pushbrume::kEditNative - l * brume::kNativeMax : pushbrume::shownAt(kindOf(l), (ref - brume::kMacroBase) % brume::kMacros);
			if (i < 0 || i >= t.count) {
				std::snprintf(out, size, "-");
				return;
			}
			const brume::NativeDef& d = t.defs[i];
			float x = ref >= pushbrume::kEditNative ? v : brume::nativeAt(d, v);  // a macro: 0..1 of its travel
			pushbrume::Surface::formatValue(d.kind, d.steps, d.min, d.max, x, out, size);
			return;
		}
		if (ref >= brume::kModBase && ref < brume::kGlobalBase && (ref - brume::kModBase) % brume::M_COUNT == brume::M_TARGETS) {
			brumeTargets(static_cast<int>(std::lround(v)), out, size);
			return;
		}
		const brume::ParamDef& d = ref >= brume::kExtraBase ? brume::extraDef(ref - brume::kExtraBase) : brume::param(ref);
		pushbrume::Surface::formatValue(d.kind, d.steps, d.min, d.max, v, out, size);
	};
	c.buttons = kBrumeButtons;
	c.buttonCount = static_cast<int>(sizeof(kBrumeButtons) / sizeof(kBrumeButtons[0]));
	c.buttonMenu = [module, link, kindOf](int id, ui::Menu* menu) {
		if (!link)
			return;
		int l = std::max(0, std::min(brume::kLayers - 1, link->panelElement.load()));
		if (id == BM_NOTES) {
			int notes = static_cast<int>(std::lround(link->shown(pushbrume::kEditNotes + l)));
			menu->addChild(createMenuLabel(string::f("Layer %d (%s): a click = it sounds and stays / fades", l + 1, brume::kindName(kindOf(l)))));
			for (int r = brume::kRows - 1; r >= 0; r--)
				menu->addChild(createCheckMenuItem(string::f("Row %d: %s", r + 1, pushbrume::kRowNames[r]), "", [=]() { return (notes >> r) & 1; },
				                                   [=]() { link->act(pushbrume::PA_NOTE, l | (r << 4)); }));
		}
		else if (id == BM_TARGETS) {
			int bits = static_cast<int>(std::lround(link->shown(brume::pM(l, brume::M_TARGETS))));
			bool all = std::lround(link->shown(brume::pM(l, brume::M_LAYER))) == 8;
			menu->addChild(createMenuLabel(string::f("Modulator %d moves:", l + 1)));
			for (int t = 0; t < brume::T_COUNT; t++)
				menu->addChild(createCheckMenuItem(brume::targetName(t), "", [=]() { return (bits >> t) & 1; }, [=]() { link->act(pushbrume::PA_TARGET, l | (t << 4)); }));
			menu->addChild(new MenuSeparator);
			menu->addChild(createCheckMenuItem("On every layer (ALL)", "", [=]() { return all; }, [=]() { link->act(pushbrume::PA_TARGET, l | (brume::T_COUNT << 4)); }));
		}
		else if (id == BM_ATMOS) {
			int now = link->actionState(pushbrume::PA_ATMOS);
			(void) now;
			const brume::Atmos* table = module && module->friche_ ? pushbrume::Surface::fricheFactory() : brume::factory::table();  // (v2 FRICHE)
			for (int i = 0; i < brume::factory::kCount; i++)
				menu->addChild(createMenuItem(string::f("%d  %s", i + 1, table[i].name), "", [=]() { link->act(pushbrume::PA_ATMOS, i); }));
		}
		else if (id == BM_SOUND) {
			int kind = kindOf(l);
			menu->addChild(createMenuLabel(string::f("Layer %d, %s:", l + 1, brume::kindName(kind))));
			// (2026-11-04) EMPTY first: the layer silent (Undo takes it back).
			menu->addChild(createMenuItem("EMPTY", "silent", [=]() { link->act(pushbrume::PA_EMPTY, l); }));
			for (int i = 0; i < brume::kSoundsPerKind; i++)
				menu->addChild(createMenuItem(brume::sound(kind, i).name, "", [=]() { link->act(pushbrume::PA_SOUND, l | (i << 4)); }));
		}
		else if (id == BM_GEN) {
			int style = static_cast<int>(std::lround(link->shown(pushbrume::kEditSurf + pushbrume::S_GENSTYLE)));
			menu->addChild(createMenuLabel("GEN: a whole atmosphere (Undo takes it back)"));
			const bool fr = module && module->friche_;  // (v2 FRICHE) each machine its own ((v2 styles melo) sixteen)
			for (int k = 0; k < brume::gen::machineStyles(fr); k++) {  // (v4 balayage) BRUME twenty
				const int i = brume::gen::styleOf(fr, k);
				menu->addChild(createCheckMenuItem(brume::gen::styleName(i), "", [=]() { return style == i; }, [=]() { link->act(pushbrume::PA_GEN, i); }));
			}
		}
		else if (id == BM_MUTATE) {
			menu->addChild(createMenuItem("MUTATE (every kind)", "New", [=]() { link->act(pushbrume::PA_MUTATE, 0); }));
			for (int k = 0; k < brume::gen::MK_COUNT; k++)
				menu->addChild(createMenuItem(std::string("MUTATE ") + brume::gen::kindName(k), "", [=]() { link->act(pushbrume::PA_MUTATE, k + 1); }));
			menu->addChild(new MenuSeparator);
			menu->addChild(createMenuItem("Back to the anchor", "Delete + New", [=]() { link->act(pushbrume::PA_ANCHOR); }));
		}
		else if (id == BM_LOCKS) {
			int with = link->actionState(pushbrume::PA_VOYLOCKS), editing = link->lockStep.load();
			for (int st = 0; st < brume::kVoyageSteps; st++) {
				bool has = (with >> st) & 1;
				menu->addChild(createMenuItem(string::f("Step %d: %s", st + 1, editing == st ? "done" : "edit its locks"), has ? "locks" : "",
				                              [=]() { link->lockStep.store(editing == st ? -1 : st); }));
			}
			menu->addChild(new MenuSeparator);
			for (int st = 0; st < brume::kVoyageSteps; st++)
				if ((with >> st) & 1)
					menu->addChild(createMenuItem(string::f("Clear the locks of step %d", st + 1), "Delete + step", [=]() { link->act(pushbrume::PA_VOYLOCKS, st); }));
		}
		else if (id == BM_USER && module) {
			menu->addChild(createMenuItem("Save the atmosphere as it plays", "User", [link]() { link->act(pushbrume::PA_USER_SAVE); }));
			int n = module->userBank_.count();
			if (n > 0)
				menu->addChild(new MenuSeparator);
			for (int i = 0; i < n; i++)
				menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
		}
	};
	return c;
}

const facade::Help kBrumeHelp = {
	"BRUME · drones and slow textures · eight layers on the eight columns of the Push",
	"Nothing to patch: Push Core hears it. ABSORB L/R: another machine into the grains and the SMR · V/OCT + GATE (or CHANT next door): notes",
	{
		"Note = the FIELD. A column is a layer (1 slow oscillators, 2 strings, 3 resonators, 4 spectral resonator, 5 grains, "
		"6 bowed string, 7 coloured noise, 8 tape loop), a row adds to its drone: root, fifth, octave, tenth, twelfth, "
		"fourteenth, two octaves, ninth (partials 1-8 in just intonation with Tuning on MACHINE). Tap = the note sounds and stays "
		"(velocity = its level); a short tap on a note that sounds = it fades; hold or press it = it swells (Press to, on AMP). "
		"Note again = KEYS: a keyboard in key for the layer chosen (a pad right = the next note, a row up = three; In / Out = another layer); "
		"the same eight notes a layer, which follow the key. Shift + Note = CHROMATIC (a semitone right, a fourth up; the key's notes lit, the others dark and silent), again = IN KEY; kept with the patch. Note = the FIELD again.",
		"Row above the pads: the layer the encoders and Device turn (Shift + button: mute it); In / Out = the layer before / after. "
		"Encoders: Level, Timbre, Tone, Swell, Release, Space, Move, Pan; Shift + encoder n: layer n (a console). Strip: ENERGY.",
		"(lot 0312) TANPURA, an engine (Device > SOURCE 1, Engine): four strings plucked by themselves on the tempo, PA (or MA, NI) "
		"SA SA and the low SA, SA = the lowest pad held (the root row: Core's tonic). Encoders: Rate (a pluck every 1/8 .. 1/1), "
		"Jawari (the buzz of the bridge, it opens after the pluck), String 1 (PA MA NI), Damp, Symp (the sympathetic strings), Bright, "
		"Spread, Drift (the strings wander, the hand plucks a little early or late). GEN FOREST and PSYCHILL draw it (engines ALL).",
		"(lot 0312) CHAOS, an engine: an attractor on each pad held (four). Encoders: Attract (ROSSLER, CHUA, LOGISTIC), Chaos (a plain "
		"cycle .. the full band; Timbre too), Lock (free .. on the note), Smooth (raw .. round; Position too), Drift (Chaos wanders), "
		"Sub (a sine an octave under), Drive, Detune (a second attractor beside, left and right). GEN DARK, DARKPSY, VOID (engines ALL).",
		"(lot 0312) XPANDER, an engine: six voices of the Oberheim Xpander, two VCOs each and its filter of fifteen modes, a matrix of three "
		"slots (source > destination x amount). Encoders: Mode, Wave 1, Wave 2, Detune, PW, Sync, FM, Cutoff / Reso, Env Amt, Env Atk, Env Dec, "
		"LFO 1, LFO 2, then M1-M3 Src / Dst / Amt; Timbre = cutoff, Position = width. GEN DEEP, RISE, PSYCHILL, DOWNTEMPO (engines ALL). "
		"(lot 0412) Its whole matrix on the last SOURCE page, MATRIX: 20 slots (M1-M3 the first), 5 LFOs (shape, rate, delay, sync), 5 DADSR, "
		"4 ramps, the lag; encoder 1 the view, 2 the slot / LFO / ENV / RAMP, 3-7 its settings, Shift fine. GEN and MUTATE draw it.",
		"(lot 0312) BINAURAL, an engine: a sine in each ear, Beat apart (0.5 .. 12 Hz), an isochronic pulse on the tempo; headphones for "
		"the beat, Width 0 or Pulse on speakers. Encoders: Beat, Pulse, Rate (1/2 .. 1/32), Soft, Width, Harm, Noise, Drift, Fold (the "
		"carriers folded into 100-800 Hz); Timbre = the beat, Position = the pulse's depth. GEN PSYCHILL, AMBIENT (engines ALL).",
		"(lot 0312) SYNTHI, an engine: the Synthi AKS on its patchboard, the first note osc 1, the second osc 2. Encoders: Patch (DRONE, XMOD, "
		"RING, BLEEP, WIND, CHAOS, TRAPEZ, RUN), X-Mod, Rate, Cutoff, Respnse, Trapez, Spring, Stick X / Y, Pin 1-4, Osc 3, Interval, "
		"Detune, Shape, Colour; Timbre / Position = the joystick. GEN gives it a column in most styles (engines ALL), MUTATE moves its pins.",
		"(lot 2412) BASCHET, an engine: the Cristal Baschet, a wet finger on a glass rod for each note, its pressure (the pad's, PRESS = SWELL) makes it "
		"speak, swell and brighten. Encoders: Force, Speed, Grip, Ring, Whisker (the metal rods, on the harmonic Wh Tune), Panel, Hand; Timbre = the "
		"edge of the friction, Position = the force. GEN gives it a column in the calm styles (engines ALL).",
		"(lot 2412) SCANNED, an engine: scanned synthesis (Verplank, Mathews, Shaw; the Qu-Bit Scanned's hammers): a ring of masses and springs moves "
		"slowly, the note reads it round. Encoders: Hammer (SINE, SAW, NOISE, PULSES), Strength (the shape that stays), Damping, Tension, Centre, "
		"Strike (when the hammer falls again), Stir; Timbre = dark / edges, Position = the hammer's place. GEN gives it a column in some styles.",
		"(lot 2412) ANS, an engine: Murzin's photoelectric synthesizer: pure tones, 72 an octave, lit by strokes scratched on a plate that slides by. "
		"Encoders: Image (the throw of dice that draws the plate, 0-99), Strokes, Slope, Length, Height, Chord (the strokes on the note's harmonics), "
		"Speed (0 = the plate stands still); Timbre = its lows / highs, Position = the strokes. MUTATE draws another plate. GEN gives it a column.",
		"(lot 2412) DRONECMD, an engine (after Eric Archer's Grendel Drone Commander): two square or triangle oscillators through an overdriven band-pass "
		"that two LFOs sweep, the second locked to 2-16 times the first. Encoders: Waves, Osc 2, Beat, Mix, Rate (on the clock), Shape (left falls, middle "
		"a click, right rises), Depth, Pulse, P.Depth, Reso; Timbre = the band-pass, Position moves it too. GEN gives it a column in some styles.",
		"(lot 2412) RESONA, an engine: Mutable Rings, a resonator for each note held. Encoders: Model (MODAL bars and bells, SYMPA strings in sympathy, "
		"STRING, FM), Struct (harmonic .. metal, the strings apart), Damping (how long it rings), Breath (blown), Strike (on the note only, or "
		"note after note every 4 bars .. 8th), Wide; Timbre = the brightness, Position = where it is struck. Its layer's SOURCE and Feed drive it: "
		"another column or machine rings the chord. ",
		"(lot 2512) FOURSES, an engine: four slopes stacked in one tube, each bouncing on its neighbours. Encoders: Rates, Bounce, Lock (they go back "
		"in place every 1 .. 16 turns of the note: in tune; FREE = they do not), Pulse, Drift, Wide. WEIRD, an engine: the Weird Sound Generator, "
		"two squares that hold each other through a filter that sings. Encoders: Wacky (the second, in semitones), Meet, Zany (what shakes it, on the "
		"clock), Jump (by how much), Unusual (the shake slides), Odd (the filter's resonance), Drift. GEN gives them a column in some styles.",
		"(lot 2412) ADDITIVE has five encoders more, the Verbos Harmonic Oscillator's: Scan (0 = as before), Center, "
		"Span (a band of harmonics moved over the eight), Travel (it moves by itself), FM.",
		"(LOT0412) SYNTHI's MATRIX: Device > SOURCE, its last page (Shift + Device from SOURCE 1): the pads = a quarter of the 16 x 16 "
		"patchboard (rows = sources, columns = destinations; Left / Right = the quarter). Tap = a pin in / out (Shift: green), a pad held + "
		"an encoder = white / red / green, Delete + pad = as the patch, Delete + Shift + pad = all; encoders 3-8 Patch, X-Mod, Rate, Cutoff, "
		"Respnse, Trapez. Saved, in the atmospheres and the Undo.",
		"Clip = TIME: row 8 the voyage steps, row 7 the atmosphere of a step, row 6 the modulators, row 5 their targets, rows 4-1 the field; "
		"the row above the pads = the eight tabs of Device (VOYAGE = Shift + Clip, FREEZE = Repeat). Track = the console: row 1 mute, row 2 solo, rows 3-8 level. Device = SOURCE (engine, macros, its controls), FILTER, AMP, "
		"FX (Space, Reverb, Echo, Duck, Own Rvb, Own Echo, the doses; then INSERT, INSERT 2, LAYER INSERT, LAYER INSERT 2, SENDS, SEND/DUCK), MOD, SEQ (the voyage; GEN; CLIP), MACHINE, + SPACE (reverb, echo; then Detail, Absorb and Freeze, PULSE).",
		"Scene buttons: the 32 atmospheres (A1-D8: the buttons = the rack's page shown). Tap: on the next bar, then the morph. Shift + tap: now. Hold: store (empty, or the one that plays). Delete + tap: clear. "
		"Duplicate + tap: copy. Undo takes a recall back (sixteen levels, Shift + Undo = redo). User = the atmosphere into your bank.",
		"Accent = ABSORB (held + encoder 1 = its source: the jacks, a slot of the Push, a layer; the display says when nothing comes), "
		"Repeat = FREEZE, Record = the tape takes one loop, Octave = the layer's octave, pedal 1 = hold every note.",
		"New = MUTATE: a slow variation of the anchor (the sound before the first MUTATE); Delete + New = back to it. Shift + New = GEN: a "
		"whole atmosphere (and its voyage) in the style of SEQ 2/4; Shift + New + a pad of the bottom row = that style (DEEP FOREST SHIMMER "
		"DUB DARK DAWN CHOIR RISE; Shift + New + Right = page 2: PSYCHILL AMBIENT DOWNTMPO GOA FULL-ON TRIBE DARKPSY HI-TECH; "
		"Right again = page 3, the hard ones: TEKNO HARDTEK HRDTECHN HARDCORE, dark beds over the rolling tail, driven), of row 2 = one kind of MUTATE (HARMONY = a new chord, LAYERS, VOYAGE, MOTION, SPACE).",
		"Clip: a step of the voyage held + an encoder (a Device tab, or the layer's eight) = that control locked on the step; Delete too = "
		"unlocked; Delete + a step = its locks off. FX > LAYER INSERT: an insert on the selected layer (FX, its first page: the doses). MACHINE 8: AUTO STORE.",
		facade::kEditorHelp,
		"BRUME's editor: the selector 1-8 = the layer it shows (its own: the Push's selection does not move). SOURCE is as long as "
		"the engine of the layer shown (1 its setup, 2 its eight macros, then its controls), named as on the display. The bar = UNDO, "
		"REDO, NOTES (the pads of the layer's column: a click = it sounds and stays, again = it fades), MUTATE, ANCHOR, GEN, CLEAR, SOLO, ABSORB, FREEZE, "
		"TAPE, VOYAGE, PEDAL, ATMOS, SOUND, USER (save, load); SOURCE adds SOUND NOTES CHORD, AMP SOLO CLEAR NOTES PEDAL, MOD TARGETS "
		"(what the modulator moves, ALL layers), SEQ VOYAGE, + SPACE ABSORB FREEZE TAPE. The scenes at the top right: click = next bar, "
		"Shift + click = now, held = store (if empty, or it plays), right click = go, store, copy, clear.",
		facade::kModHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
		"BRUME's insert: PRE = on the dry mix (the sends go to the echo and the reverb as they are, in parallel); POST = at the output, "
		"after the space and the duck. Each atmosphere keeps its insert (it comes half way through the morph); a factory atmosphere "
		"leaves it as it is. The layer outputs stay dry.",
		"LAYER 1-8: a cable in a layer's own output takes that layer out of the mix (L / R, what Core hears, the space, Freeze).",
		"BRUME's jacks: a target is a layer (3:TONE), the layer chosen (*:TONE, it follows the selection), a macro, a native control "
		"of an engine (3:PS Cutoff, heard while layer 3 holds the PS-3100) or the machine's. CV OUT: LFO (the modulator of the layer "
		"chosen), ENERGY, MORPH, BREATH, VOYAGE, LEVEL of the layer chosen, L1..L8 LEVEL. MOD 1-8 below are the modulators, as before.",
	},
	true,
};

/// (v2 FRICHE) FRICHE's help: what differs from BRUME's (the rest is BRUME's).
const facade::Help kFricheHelp = {
	"FRICHE · dark rolling drones · eight layers on the tempo, the industrial engines",
	"Nothing to patch: Push Core hears it. ABSORB L/R: another machine into the grains and the spectral layers · V/OCT + GATE: notes",
	{
		"Note = the layers (a column a layer, a row a note; tap = in, tap again = out, held or pressed = it swells to the front). "
		"The engines: 1 RUMBLE (the kick's tail rolling on the 1/16), 2 SUBHARM (subharmonics in polyrhythm), 3 METAL (sheets and "
		"chains struck and scraped), 4 HUM (the mains, the transformer, the neon), 5 GRAINS (another machine in grains), 6 FEEDBACK "
		"(a larsen on the note), 7 SHEPARD (the endless rise), 8 LYRA (the Lyra-8: eight voices crossed in FM pairs, the hyper LFO, a two-line delay, the distortion); SPECTRAL (another "
		"machine sung back as partials), STORM, SYNTHI (the Synthi AKS: its patchboard of pins, GEN poses them, MUTATE moves them; SOURCE's last page = its MATRIX on the pads) too, and every engine of BRUME (Device > SOURCE 1, Engine).",
		"The encoders of Note: ROLL (the division the gates follow), GRIT (the dirt of every layer), DEPTH (the low end), METAL (a "
		"metal ring over the mix), MOTION (the filters sweeping on the tempo), SPACE, DARK (the mix closed), LEVEL. The strip: MENACE "
		"(louder, dirtier, the gates tighter, in one gesture).",
		"Note again = the GATE view: a row a layer (row 8 = layer 1), a pad a step of its gate (1-8, Octave up = 9-16); tap = the step "
		"on / off; Delete + a pad = the layer's gate emptied; Duplicate + a pad = its gate on every layer that plays. Encoders: ROLL, "
		"DIV (the layer's own division or ROLL), GATE (how deep it cuts), FILT (the filter it opens on its steps), MOTION, GRIT, PAGE, "
		"FILL (n steps spread evenly); Shift + FILL = DRIFT (the gate wanders three turns in four, then comes home). Each atmosphere keeps its gates.",
		"New = MUTATE (the gates too); Shift + New = GEN, Shift + New + a pad of the bottom row = that style: INDUS, TEKNO (tribe, "
		"hardtek), HARD (hard techno, hardcore), DARKPSY (dark, forest), HITECH, GOA (goa, full-on), VOID (ambient, psychill in the "
		"dark), FACTORY (downtempo machinery). Browse: FRICHE's eight factory atmospheres. Everything else is as on BRUME: the scenes, "
		"the voyage, Absorb, Freeze, the inserts, the MOD jacks, the separate outputs.",
		facade::kEditorHelp,
		facade::kModHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
	},
	true,
};

#ifdef PUSHRACK_APP
struct BrumeWidget : ModuleWidget, appcore::Does {
	/// (app) What its page (res/pages/brume.js, friche.js) shows that is no setting: the atmosphere that plays ("a", -1: none; "n",
	/// its name), the one it goes to ("t"), the layer that holds the tape ("l", -1: none), if the tape records ("r").
	static std::string pageState(Brume* m) {
		const auto& s = m->surface_->front();
		int tape = -1;
		for (int l = brume::kLayers - 1; l >= 0; l--)
			if (s.kind[l] == brume::K_TAPE)
				tape = l;
		const char* name = s.atmos[0] ? s.atmos : s.current >= 0 ? session::sceneTag(s.current) : "";
		return string::f("{\"a\":%d,\"t\":%d,\"l\":%d,\"r\":%d,\"n\":", s.current, s.target >= 0 ? s.target : s.queued, tape,
		                 m->surface_->editor.actionState(pushbrume::PA_TAPE) ? 1 : 0) + appcore::quoted(name) + "}";
	}
	/// (app) "live": where the slow movement of each layer is, -1..1. "sound": sound `n` >> 4 of the engine of layer `n` & 15.
	/// "take": the tape takes a loop. Then the list LAYER, on layer `word` (0..7; none: `n`, the one it shows).
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		Brume* m = dynamic_cast<Brume*>(module);
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		const int l = math::clamp(word[0] ? std::atoi(word) : n, 0, brume::kLayers - 1), next = (l + 1) % brume::kLayers;
		if (!m)
			return false;
		if (is("state"))
			return said = pageState(m), true;
		if (is("live")) {
			said = "[";
			for (int i = 0; i < brume::kMods; i++)
				said += string::f(i ? ",%.2f" : "%.2f", m->surface_->shownModCv[i].load(std::memory_order_relaxed) / 5.f);
			return said += "]", true;
		}
		if (is("sound"))
			return n >= 0 && (n & 15) < brume::kLayers && n >> 4 < brume::kSoundsPerKind && m->surface_->editor.act(pushbrume::PA_SOUND, n);
		if (is("take")) {
			if (m->surface_->engine.ownerOf(brume::K_TAPE) < 0)
				return said = "No layer plays the engine Tape", false;
			return m->surface_->editor.act(pushbrume::PA_TAPE, 0);
		}
		if (is("tonext")) {
			const brume::Engine& e = m->surface_->engine;
			if (!e.mayTake(next, e.layer[l].want))
				return said = "This engine plays on one layer only", false;
			return said = string::f("On layer %d", next + 1), m->surface_->editor.act(pushbrume::PA_NEXT, l);
		}
		if (is("gen"))  // in the style chosen; its button on the panel opens their list
			return m->surface_->editor.act(pushbrume::PA_GEN, math::clamp(static_cast<int>(std::lround(m->surface_->editor.shown(pushbrume::kEditSurf + pushbrume::S_GENSTYLE))), 0, brume::gen::ST_COUNT - 1));
		int what = -1;
		if (is("newchord")) what = pushbrume::PA_NEW, said = "Another chord";
		else if (is("clearnotes")) what = pushbrume::PA_CLEAR, said = "Its notes go";
		else if (is("silent")) what = pushbrume::PA_EMPTY, said = "Silent";
		else if (is("anchor")) what = pushbrume::PA_ANCHOR;
		else if (is("gatenone")) what = pushbrume::PA_GATENONE, said = "No gate";
		else if (is("gateall")) what = pushbrume::PA_GATEALL, said = "On every layer that plays";
		return what >= 0 && m->surface_->editor.act(what, l);
	}
#else
struct BrumeWidget : ModuleWidget {
#endif
	bool roomMade = false;  // look::makeRoom, once (58 -> 74 HP)
	const bool friche_;     // (v2 FRICHE) FRICHE's panel
	const look::Chrome& chrome() const {
		static const look::Chrome b = look::chromeOf(brumeId(false));
		static const look::Chrome f = look::chromeOf(brumeId(true));
		return friche_ ? f : b;
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}

	explicit BrumeWidget(Brume* module, bool friche = false) : friche_(friche) {
		setModule(module);
		box.size = Vec(kBrumeWidth, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [friche](NVGcontext* vg) { paintBrume(vg, friche); });
		BrumeSky* sky = new BrumeSky;
		sky->module = module;
		sky->friche = friche;
		sky->box.pos = Vec(G::kSkyX, G::kSkyY);
		sky->box.size = Vec(G::kSkyW, G::kSkyH);
		addChild(sky);
		BrumeSide* side = new BrumeSide;
		side->module = module;
		side->box.size = Vec(kBrumeWidth, G::kEnergyY + 10.f);
		addChild(side);
		look::addTag(this, module, Vec(kBrumeWidth - cernes::kMargin - 220.f, 10.f), 220.f);
		// The insert: its effect named, a click = the menu (facades/InsertMenu.hpp).
		facade::addInsert(this, module ? &module->surface_->engine.ins : nullptr, Vec(kBrumeWidth - cernes::kMargin - 220.f - 80.f, 18.f), cernes::ink(), 140.f);
		// The scenes (the grammar of every machine, facades/Editor.hpp), over their keys.
		facade::addEditorScenes(this, module ? &module->surface_->editor : nullptr, Vec(G::kRightX, G::kSceneY), Vec(8 * G::kScenePitch, G::kSceneH),
		                        0.f, G::kScenePitch);
		// The editor, magnified (its words at 12 px): everything the Push sets.
		look::addEditor(this, brumeEditor(module, friche), Vec(G::kEditorX + 5.f, G::kEditorY + 5.f), Vec(G::kEditorW - 10.f, G::kEditorH - 10.f), G::kEditorZoom);
		// The bay.
		const int ins[4] = {Brume::ABSORB_L_INPUT, Brume::ABSORB_R_INPUT, Brume::VOCT_INPUT, Brume::GATE_INPUT};
		for (int c = 0; c < 4; c++)
			look::addJack(this, Vec(G::ioCol(c), G::kIoJackY), ins[c], false);
		look::addJack(this, Vec(G::ioCol(4), G::kIoJackY), Brume::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(G::ioCol(5), G::kIoJackY), Brume::OUT_R_OUTPUT, true);
		for (int l = 0; l < brume::kLayers; l++) {
			look::addJack(this, Vec(G::rowCol(l), G::kLayerJackY), Brume::LAYER_OUTPUT + l, true, layerColor(l, 1.f));
			look::addJack(this, Vec(G::rowCol(l), G::kModOutJackY), Brume::MOD_OUTPUT + l, true, layerColor(l, 0.8f));
		}
		// The assignable jacks: MOD IN 1-4 with their AMOUNT and target, CV OUT 1-2.
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushbrume::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(G::kModX + i * G::kModPitch, G::kModJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Brume::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x + G::kTrimDX / 2.f, G::kModTargetY), G::kModPitch - 4.f);
			look::addKnob(this, Vec(c.x + G::kTrimDX, G::kModJackY), Brume::MODAMT_PARAM + i, cernes::kKnobTrim, resin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(G::kCvX + o * G::kCvPitch, G::kModJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Brume::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, G::kModTargetY), G::kCvPitch - 2.f);
		}
	}

	/// UI thread, each frame (2026-11-03): the layers' inserts get their Space
	/// Echo and the house's Big here when chosen (the mix's: its label).
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		if (Brume* m = dynamic_cast<Brume*>(module)) {
			m->surface_->engine.serviceLayerInserts();
			m->surface_->collectGrains();  // (ultime) the Grains buffer of before, freed here
		}
		ModuleWidget::step();
	}

	void appendContextMenu(ui::Menu* menu) override {
		Brume* m = dynamic_cast<Brume*>(module);
		if (!m)
			return;
		facade::appendMenu(menu, m, friche_ ? kFricheHelp : kBrumeHelp);
		facade::addLiveMenu(menu, &m->surface_->liveSet, &pushbrume::modTable(), m);
		// The editor: follow the tab and the layer the Push shows (saved with the patch).
		core::EditorLink* link = &m->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
		// (ultime) A file or a take (a WAV of RECOLTE's) into the Grains layer: held, saved with the patch.
		menu->addChild(new MenuSeparator);
		facade::addFindSound(menu, m);
		menu->addChild(createMenuItem("Grains: load a WAV (its first 10 s)...", m->surface_->engine.grains.held ? "held" : "", [m]() {
			osdialog_filters* filters = osdialog_filters_parse("WAV:wav,WAV");
			char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
			osdialog_filters_free(filters);
			if (!path)
				return;
			std::string err;
			if (!m->loadGrains(path, err))
				osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, string::f("Grains: %s", err.c_str()).c_str());
			std::free(path);
		}));
		if (m->surface_->engine.grains.held)
			menu->addChild(createMenuItem("Grains: back to the living capture", "", [m]() { m->surface_->grainsFreeAsk.store(true); }));
	}
};

/// (v2 FRICHE) FRICHE's panel: BRUME's, in its own wood and words.
struct FricheWidget : BrumeWidget {
	explicit FricheWidget(Brume* module) : BrumeWidget(module, true) {}
};

}  // namespace
