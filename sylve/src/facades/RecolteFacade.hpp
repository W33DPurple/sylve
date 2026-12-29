#pragma once
// The panel of Push RECOLTE (instruments/Recolte.cpp includes this file after
// the module). Drawn in code (NanoVG): RECOLTE is no replica.
//
// (2026-11-19, CERNES) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a straw-dark wood, wheat resin, ears of wheat in the
// title band, the brand disc with eight rings. 80 HP (36 before: the editor
// at 1.5 needs 450 px of its own, the lanes beside it the whole height). The
// layout was thought again around what one plays (the numbers:
// core/cernes/RecolteGeom.hpp):
//
//   the lanes    (left, the whole height, the first thing seen) one per track:
//                its number and source, its bars; PLAY / STOP, REC (a capture
//                from the next bar), RETRO (the last bars played), CLEAR (Undo
//                brings it back) as keys; the waveform of its take, the head
//                that plays, its eight slices; red while it captures (the bars
//                done fill), the head red while it overdubs. A click on the
//                waveform = that slice (on the next 1/16), as a pad
//   the track    (top right) the track chosen big in its colour, its state
//   SCENES       the eight scenes as keys (EditorScenes, as on every machine): a
//                click = on the next bar, Shift + click = now, hold = store, right
//                click = the rest; the tempo under them
//   the editor   (right, magnified 1.5) every tab of Device for each track
//                (1-8), the LIVE tab, the machine's buttons (Undo there)
//   the foot     IN L / R, MOD 1-4 with their AMOUNT (on the panel now) and
//                target, CV OUT 1-2, TRACK OUT 1-8 in their colours, OUT L / R
// The mouse goes to the audio thread through the surface's queue (one
// producer: this window), never into the engine directly. The ids of the
// params and the jacks did not change.
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "FindSound.hpp"
#include "InsertMenu.hpp"
#include "ModMenu.hpp"
#include "MuteSolo.hpp"
#include "PatternButton.hpp"
#include "Look.hpp"  // (2026-11-19, CERNES)
#include "SlotNames.hpp"
#include "../core/cernes/RecolteGeom.hpp"

#include <osdialog.h>  // (2026-11-13, ultime) "Load a WAV into a track..."

#include <cmath>

namespace {

namespace G = cernes::recolteGeom;
const float kRecolteWidth = G::kW;  // 1200 (540 before CERNES)

inline const cernes::Identity& recolteId() { return cernes::identity(cernes::kIdRecolte); }
inline NVGcolor resin(float a = 1.f) { return cernes::rgb(recolteId().resin, a); }

NVGcolor trackColor(int t, float alpha) {
	static const unsigned char rgb[recolte::kTracks][3] = {
		{242, 168, 58}, {170, 220, 80}, {72, 210, 190}, {110, 190, 240},
		{100, 130, 240}, {190, 120, 220}, {240, 130, 170}, {236, 220, 90},
	};
	return nvgRGBAf(rgb[t][0] / 255.f, rgb[t][1] / 255.f, rgb[t][2] / 255.f, alpha);
}

/// The motif of the band: a field of wheat, ears leaning in the wind (a stalk,
/// its grains two by two, the awns).
inline void recolteMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	NVGcolor res = rgb(id.resin);
	Rand r(0x8EC0u);
	for (float x = x0 + 6.f; x < x1; x += r.in(11.f, 19.f)) {
		float lean = r.in(0.10f, 0.32f), top = r.in(3.f, 12.f), a = r.in(0.06f, 0.11f);
		float tx = x + lean * (h - top);
		nvgBeginPath(vg);
		nvgMoveTo(vg, x, h + 1.f);
		nvgQuadTo(vg, x + 0.2f * (tx - x), (h + top) * 0.5f, tx, top + 10.f);
		nvgStrokeColor(vg, alpha(res, a * 0.8f));
		nvgStrokeWidth(vg, 0.9f);
		nvgStroke(vg);
		// The ear: grains two by two along its last 12 px, the awns from the top.
		float ang = -1.5708f + lean;
		for (int k = 0; k < 5; k++) {
			float t = k / 4.f;
			float gy = top + 10.f - t * 10.f;
			float gx = tx + lean * ((top + 10.f) - gy);
			leaf(vg, gx, gy, 4.2f, ang - 0.55f, alpha(res, a), 0.45f);
			leaf(vg, gx, gy, 4.2f, ang + 0.55f, alpha(res, a), 0.45f);
		}
		float ex = tx + lean * 10.f, ey = top;
		for (int k = -1; k <= 1; k++) {
			nvgBeginPath(vg);
			nvgMoveTo(vg, ex, ey);
			nvgLineTo(vg, ex + k * 2.5f + lean * 4.f, ey - 7.f);
			nvgStrokeColor(vg, alpha(res, a * 0.7f));
			nvgStrokeWidth(vg, 0.6f);
			nvgStroke(vg);
		}
	}
}

inline float footInX(int i) { return G::kInX + i * G::kJackPitch; }
inline float footModX(int i) { return G::kModX + i * G::kModPitch; }
inline float footCvX(int o) { return G::kCvX + o * G::kJackPitch; }
inline float footTrackX(int t) { return G::kTrackX + t * G::kTrackPitch; }
inline float footOutX(int i) { return G::kOutX + i * G::kOutPitch; }

/// The plate: the wood, the band, the wells, the foot's labels (once, in a framebuffer).
void recoltePlate(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = recolteId();
	plate(vg, G::kW, kPanelH, id);
	header(vg, G::kW, id, "live looper  \xC2\xB7  eight tracks", -1.f, recolteMotif);
	well(vg, G::kLanesX, G::kLanesY, G::kLanesW, G::kLanesH, 8.f);
	well(vg, G::kRightX, G::kCardY, G::kCardW, G::kCardH, 8.f);
	well(vg, G::kRightX, G::kEditorY, G::kRightW, G::kEditorH, 8.f);
	section(vg, G::kScenesX, G::kSceneTitleY, "SCENES", G::kW - kMargin);
	// The foot.
	const float ly = G::kFootLabelY;
	text(vg, footInX(0), ly, "IN L", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, footInX(1), ly, "IN R", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	char n[16];
	for (int i = 0; i < core::kModIns; i++) {
		std::snprintf(n, sizeof(n), "MOD %d", i + 1);
		text(vg, footModX(i) + G::kTrimDX / 2.f, ly, n, kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int o = 0; o < core::kCvOuts; o++) {
		std::snprintf(n, sizeof(n), "CV %d", o + 1);
		text(vg, footCvX(o), ly, n, kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int t = 0; t < recolte::kTracks; t++) {
		std::snprintf(n, sizeof(n), "T%d", t + 1);
		text(vg, footTrackX(t), ly, n, kFontLabel, trackColor(t, 1.f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	text(vg, footOutX(0), ly, "L", kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, footOutX(1), ly, "R", kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	const float y0 = G::kFootY + 4.f, y1 = kPanelH - 10.f;
	vline(vg, (footInX(1) + footModX(0)) / 2.f, y0, y1, ink(0.08f));
	vline(vg, (footModX(3) + G::kTrimDX + footCvX(0)) / 2.f, y0, y1, ink(0.08f));
	vline(vg, (footCvX(1) + footTrackX(0)) / 2.f, y0, y1, ink(0.08f));
	vline(vg, (footTrackX(7) + footOutX(0)) / 2.f, y0, y1, ink(0.08f));
}

struct RecolteView : widget::Widget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// "#loop 3": the loop of the track 3.
	bool spot(const char* word, math::Rect& out) override {
		const int t = numbered(word, "#loop") - 1;
		return t >= 0 && t < recolte::kTracks && place(this, laneRect(t), out);
	}
#endif
	// (2026-11-19, r4 perf, screens) painted into a framebuffer only when what it
	// shows changes (facades/Facade.hpp FbCache).
	facade::FbCache cache{0.f};
	void step() override {
		core::PaintSig g;
		if (module) {
			const pushrecolte::Surface::Shown& s = module->surface_->front();
			g.addBytes(&s, sizeof(s));
			bool waits = s.queuedScene >= 0;
			for (bool armed : s.armed)
				waits = waits || armed;
			if (waits)  // a scene or a take that waits: nothing else blinks
				g.addBlink(system::getTime(), 0.5);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	Recolte* module = nullptr;
	float time = 0.f;

	static constexpr int kButtons = 4;
	static Rect buttonRect(int t, int b) {
		return Rect(Vec(G::kLanesX + G::kKeyX + b * G::kKeyPitch, G::kLanesY + G::kLane0Y + t * G::kLanePitch + (G::kLaneH - G::kKeySize) / 2.f),
		            Vec(G::kKeySize, G::kKeySize));
	}
	static Rect laneRect(int t) { return Rect(Vec(G::kLanesX + G::kWaveX, G::kLanesY + G::kLane0Y + t * G::kLanePitch), Vec(G::kWaveW, G::kLaneH)); }
	static Rect sceneRect(int s) { return Rect(Vec(G::kScenesX + s * G::kScenePitch, G::kSceneY), Vec(G::kSceneW, G::kSceneH)); }
	/// (lot 0812G recolte2) Step `k` of the selected track, at the foot of its
	/// card (where the head's bar is when the track has no steps).
	static Rect stepRect(int k) {
		const float w = (G::kCardW - 36.f) / recolte::kLaneLoopSteps;
		return Rect(Vec(G::kRightX + 20.f + k * w, G::kCardY + G::kCardH - 13.f), Vec(w - 1.5f, 11.f));
	}

	void send(pushrecolte::MouseCmd::Kind k, int track, int arg = 0) {
		if (!module)
			return;
		pushrecolte::MouseCmd c;
		c.kind = k;
		c.track = static_cast<int8_t>(track);
		c.arg = static_cast<int8_t>(arg);
		module->surface_->mouse.push(c);
		// What chooses its track brings the editor of the panel to it.
		using C = pushrecolte::MouseCmd;
		if (k == C::SELECT || k == C::TOGGLE || k == C::SLICE || k == C::CAPTURE || k == C::RETRO || k == C::DUB)
			module->surface_->editor.panelElement.store(track, std::memory_order_relaxed);
	}

	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !module) {
			Widget::onButton(e);
			return;
		}
		bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		if (e.button != GLFW_MOUSE_BUTTON_LEFT && !right) {
			Widget::onButton(e);
			return;
		}
		if (right) {
			Widget::onButton(e);  // the module's menu
			return;
		}
		// (lot 0812G recolte2) A step of the selected track: empty = the slice it is in, full = off.
		for (int k = 0; k < module->surface_->front().laneCount; k++)
			if (stepRect(k).contains(e.pos)) {
				send(pushrecolte::MouseCmd::STEP, module->surface_->front().selected, k);
				e.consume(this);
				return;
			}
		for (int t = 0; t < recolte::kTracks; t++) {
			for (int b = 0; b < kButtons; b++)
				if (buttonRect(t, b).contains(e.pos)) {
					static const pushrecolte::MouseCmd::Kind kinds[kButtons] = {
						pushrecolte::MouseCmd::TOGGLE, pushrecolte::MouseCmd::CAPTURE, pushrecolte::MouseCmd::RETRO, pushrecolte::MouseCmd::CLEAR};
					send(kinds[b], t);
					e.consume(this);
					return;
				}
			Rect lane = laneRect(t);
			if (lane.contains(e.pos)) {
				// The mark at the left of the mouse (SLICES onsets move them): the slice drawn there.
				const float u = (e.pos.x - lane.pos.x) / lane.size.x;
				int k = recolte::kSlices - 1;
				while (k > 0 && module->surface_->front().mark[t][k] > u)
					k--;
				send(pushrecolte::MouseCmd::SLICE, t, k);
				e.consume(this);
				return;
			}
		}
		Widget::onButton(e);
	}

	/// PLAY a triangle, REC a dot, RETRO a triangle backwards with a bar, CLEAR a cross.
	static void buttonSign(NVGcontext* vg, Rect r, int b, NVGcolor c) {
		Vec m = r.getCenter();
		nvgBeginPath(vg);
		if (b == 0) {
			nvgMoveTo(vg, m.x - 3.f, m.y - 4.5f);
			nvgLineTo(vg, m.x + 4.5f, m.y);
			nvgLineTo(vg, m.x - 3.f, m.y + 4.5f);
			nvgClosePath(vg);
			nvgFillColor(vg, c);
			nvgFill(vg);
		}
		else if (b == 1) {
			nvgCircle(vg, m.x, m.y, 4.f);
			nvgFillColor(vg, c);
			nvgFill(vg);
		}
		else if (b == 2) {
			nvgMoveTo(vg, m.x + 4.5f, m.y - 4.5f);
			nvgLineTo(vg, m.x - 2.f, m.y);
			nvgLineTo(vg, m.x + 4.5f, m.y + 4.5f);
			nvgClosePath(vg);
			nvgRect(vg, m.x - 5.f, m.y - 4.5f, 1.8f, 9.f);
			nvgFillColor(vg, c);
			nvgFill(vg);
		}
		else {
			nvgMoveTo(vg, m.x - 3.5f, m.y - 3.5f);
			nvgLineTo(vg, m.x + 3.5f, m.y + 3.5f);
			nvgMoveTo(vg, m.x + 3.5f, m.y - 3.5f);
			nvgLineTo(vg, m.x - 3.5f, m.y + 3.5f);
			nvgStrokeColor(vg, c);
			nvgStrokeWidth(vg, 1.7f);
			nvgLineCap(vg, NVG_ROUND);
			nvgStroke(vg);
			nvgLineCap(vg, NVG_BUTT);
		}
	}

	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	/// (lot 0812G recolte2) The sixteen steps of the selected track: a step set
	/// in its colour with its slice (1-8, "=" the loop as it is) and its first
	/// flag (R REV, H HALF, S STUT), CUT in red, a lock as a line under it, PROB /
	/// COND dimmer; the step playing outlined; an empty step a faint cell.
	static void stepLane(NVGcontext* vg, const pushrecolte::Surface::Shown& s, NVGcolor tc) {
		using namespace cernes;
		using P = pushrecolte::Surface;
		for (int k = 0; k < s.laneCount; k++) {  // (lot2012 recolte2) the page shown (12 in 3/4)
			Rect r = stepRect(k);
			const uint8_t m = s.laneMark[k], f = s.laneFlags[k];
			const bool on = m & P::SM_ON, cut = f & recolte::LF_CUT;
			NVGcolor fill = !on ? ink(k % 4 == 0 ? 0.10f : 0.05f) : cut ? rgb(kRec, 0.75f) : alpha(tc, m & P::SM_DICE ? 0.45f : 0.85f);
			rrect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 2.f, fill);
			if (on) {
				char c[4] = {};
				c[0] = s.laneSlice[k] >= 0 ? static_cast<char>(s.laneSlice[k] < 9 ? '1' + s.laneSlice[k] : s.laneSlice[k] < 35 ? 'A' + s.laneSlice[k] - 9 : '+') : '=';
				c[1] = f & recolte::LF_REV ? 'R' : f & recolte::LF_HALF ? 'H' : f & recolte::LF_STUT ? 'S' : 0;
				text(vg, r.pos.x + r.size.x / 2.f, r.pos.y + r.size.y / 2.f + 0.5f, c, kFontMin, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				if (m & P::SM_LOCK)
					rrect(vg, r.pos.x + 2.f, r.pos.y + r.size.y + 0.5f, r.size.x - 4.f, 1.2f, 0.6f, ink(0.8f));
			}
			if (k == s.laneNow) {
				nvgBeginPath(vg);
				nvgRoundedRect(vg, r.pos.x - 0.5f, r.pos.y - 0.5f, r.size.x + 1.f, r.size.y + 1.f, 2.f);
				nvgStrokeColor(vg, ink());
				nvgStrokeWidth(vg, 1.2f);
				nvgStroke(vg);
			}
		}
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		time = static_cast<float>(system::getTime());  // (r4 perf) Rack's clock: a cached screen is not drawn at each frame
		// The module browser: three takes playing, the others empty, scene 1.
		static const pushrecolte::Surface::Shown* rest = [] {
			pushrecolte::Surface::Shown* r = new pushrecolte::Surface::Shown;
			for (int t = 0; t < recolte::kTracks; t++) {
				r->empty[t] = t >= 3;
				r->playing[t] = t < 3;
				r->bars[t] = t == 1 ? 2 : 4;
				r->head[t] = t < 3 ? 0.18f + 0.27f * t : -1.f;
				r->insert[t] = core::IFX_NONE;
				for (int k = 0; k < recolte::kSlices; k++)
					r->mark[t][k] = k / static_cast<float>(recolte::kSlices);
				for (int i = 0; i < recolte::kOverview && t < 3; i++) {
					float u = i / static_cast<float>(recolte::kOverview);
					float beat = std::fmod(u * (t == 1 ? 8.f : 16.f), 1.f);
					r->peak[t][i] = (0.12f + 0.3f * std::exp(-beat * (t == 0 ? 7.f : 3.f))) * (t == 2 ? 0.8f + 0.2f * std::sin(u * 40.f) : 1.f);
				}
				std::snprintf(r->source[t], sizeof(r->source[t]), "%s", t == 0 ? "FORET" : t == 1 ? "CHANT" : t == 2 ? "MASTER" : "MASTER");
			}
			r->used = 0x07;
			r->current = 0;
			r->running = true;
			r->ringBars = 8;
			return r;
		}();
		const pushrecolte::Surface::Shown& s = module ? module->surface_->front() : *rest;

		// The scenes: the one that plays lit, the next one blinking, a stored one in cream.
		for (int bi = 0; bi < 8; bi++) {
			const int i = session::buttonPattern(bi);  // (patterns32) the rack's page shown
			Rect r = sceneRect(bi);
			bool used = (s.used >> i) & 1;
			bool now = s.current == i;
			bool blink = s.queuedScene == i && std::fmod(time, 0.5f) < 0.25f;
			char n[12];
			if (s.chainNext[i] >= 0)  // (2026-11-04) a scene that chains: where it goes
				std::snprintf(n, sizeof(n), "%s\xE2\x80\xBA%s", session::sceneTag(i), session::sceneTag(s.chainNext[i]));
			else
				std::snprintf(n, sizeof(n), "%s", session::sceneTag(i));
			key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, now || blink, now ? resin() : resin(0.55f), n, kFontLabel, !used);
		}
		char line[80];
		std::snprintf(line, sizeof(line), "%.0f BPM  \xC2\xB7  %s  \xC2\xB7  MEMORY %d BAR%s%s", s.bpm, s.running ? "PLAYING" : "STOPPED", s.ringBars,
		              s.ringBars == 1 ? "" : "S", s.stutter ? "  \xC2\xB7  STUTTER" : "");
		text(vg, G::kScenesX, G::kTempoY, line, kFontLabel, s.running ? ink() : dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);

		// The track chosen: its number and source big in its colour, its state, its head.
		{
			int t = std::max(0, std::min(recolte::kTracks - 1, s.selected));
			const float x0 = G::kRightX, y0 = G::kCardY, w = G::kCardW, h = G::kCardH;
			NVGcolor tc = trackColor(t, 1.f);
			rrect(vg, x0 + 6.f, y0 + 10.f, 3.f, h - 20.f, 1.5f, tc);
			std::snprintf(line, sizeof(line), "TRACK %d", t + 1);
			text(vg, x0 + 20.f, y0 + 15.f, line, kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
			const char* state = s.rec[t] ? "REC" : s.armed[t] ? "ARMED" : s.empty[t] ? "EMPTY" : s.dub[t] ? "DUB" : s.muted[t] ? "MUTE" : s.playing[t] ? "PLAYING" : "STOPPED";
			NVGcolor sc = s.rec[t] || s.armed[t] || s.dub[t] || s.muted[t] ? rgb(kRec) : s.playing[t] ? tc : dim();
			bool lit = s.rec[t] || s.dub[t] || s.playing[t] || (s.armed[t] && std::fmod(time, 0.5f) < 0.25f);
			light(vg, x0 + w - 16.f, y0 + 15.f, lit, sc, 3.5f);
			text(vg, x0 + w - 26.f, y0 + 15.5f, state, kFontLabel, sc, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			textCut(vg, x0 + 20.f, y0 + 40.f, s.source[t], kFontBig + 4.f, tc, w - 40.f);
			std::snprintf(line, sizeof(line), "%d BAR%s%s%s%s", s.bars[t], s.bars[t] == 1 ? "" : "S", s.solo[t] ? "  \xC2\xB7  SOLO" : "",
			              s.insert[t] != core::IFX_NONE ? "  \xC2\xB7  INSERT" : "", s.queued[t] ? "  \xC2\xB7  NEXT BAR" : "");
			text(vg, x0 + 20.f, y0 + 61.f, line, kFontLabel, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
			float head = s.head[t] >= 0.f ? s.head[t] : 0.f;
			if (s.laneAny)
				stepLane(vg, s, tc);  // (lot 0812G recolte2) its steps instead of the head's bar
			else {
				rrect(vg, x0 + 20.f, y0 + h - 10.f, w - 36.f, 3.f, 1.5f, nvgRGBA(0, 0, 0, 120));
				if (!s.empty[t])
					rrect(vg, x0 + 20.f, y0 + h - 10.f, (w - 36.f) * math::clamp(head, 0.f, 1.f), 3.f, 1.5f, alpha(tc, s.playing[t] ? 0.9f : 0.35f));
			}
		}

		// The lanes.
		for (int t = 0; t < recolte::kTracks; t++) {
			Rect lane = laneRect(t);
			bool sel = s.selected == t;
			NVGcolor tc = trackColor(t, 1.f);
			float ly = lane.pos.y;
			// The track chosen: a band of its colour behind its row.
			if (sel)
				rrect(vg, G::kLanesX + 4.f, ly - 1.f, G::kLanesW - 8.f, G::kLaneH + 2.f, 5.f, alpha(tc, 0.10f));
			// Its number and source, its bars.
			char n[24];
			std::snprintf(n, sizeof(n), "%d", t + 1);
			text(vg, G::kLanesX + G::kNameX, ly + 9.f, n, kFontLabel, tc, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			// (2026-11-20, retouche) A track that has recorded nothing (and does not
			// record) shows a dim dash, no source, no bars; the selected one keeps
			// its source and length (what REC will capture).
			bool blank = s.empty[t] && !s.rec[t] && !s.armed[t] && !sel;
			if (blank)
				text(vg, G::kLanesX + G::kNameX + 12.f, ly + 9.f, "\xE2\x80\x94", kFontLabel, faint(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			else {
				textCut(vg, G::kLanesX + G::kNameX + 12.f, ly + 9.f, s.source[t], kFontLabel, alpha(tc, sel ? 1.f : 0.8f), G::kKeyX - G::kNameX - 16.f);
				std::snprintf(n, sizeof(n), "%d BAR%s", s.bars[t], s.bars[t] == 1 ? "" : "S");
				text(vg, G::kLanesX + G::kNameX + 12.f, ly + 21.f, n, kFontSection, s.empty[t] ? faint() : dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
			}
			// The keys.
			for (int b = 0; b < kButtons; b++) {
				Rect r = buttonRect(t, b);
				bool lit = (b == 0 && s.playing[t]) || (b == 1 && (s.rec[t] || (s.armed[t] && std::fmod(time, 0.5f) < 0.25f)));
				NVGcolor lc = b == 1 ? rgb(kRec) : tc;
				key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, lit, lc, nullptr);
				bool off = (b == 0 || b == 3) && s.empty[t];
				buttonSign(vg, r, b, lit ? rgb(0x15100B) : b == 1 ? rgb(kRec, off ? 0.5f : 0.9f) : off ? faint() : ink());
			}
			// The lane: the take, its slices, its head.
			rrect(vg, lane.pos.x, lane.pos.y, lane.size.x, lane.size.y, 4.f, sel ? alpha(tc, 0.08f) : ink(0.035f));
			if (s.rec[t] || s.armed[t]) {
				float done = s.bars[t] > 0 ? static_cast<float>(s.recDone[t]) / s.bars[t] : 0.f;
				rrect(vg, lane.pos.x, lane.pos.y, lane.size.x * std::min(1.f, done), lane.size.y, 4.f, rgb(kRec, 0.35f));
			}
			if (!s.empty[t]) {
				NVGcolor c = s.muted[t] ? rgb(kMute, 0.55f) : alpha(tc, s.playing[t] ? 0.9f : 0.4f);
				float mid = lane.pos.y + lane.size.y / 2.f, half = lane.size.y / 2.f - 3.f;
				nvgBeginPath(vg);
				for (int i = 0; i < recolte::kOverview; i++) {
					float x = lane.pos.x + lane.size.x * (i + 0.5f) / recolte::kOverview;
					float a = std::max(0.5f, std::min(1.f, s.peak[t][i] * 2.f) * half);
					nvgMoveTo(vg, x, mid - a);
					nvgLineTo(vg, x, mid + a);
				}
				nvgStrokeColor(vg, c);
				nvgStrokeWidth(vg, std::max(1.f, lane.size.x / recolte::kOverview * 0.75f));
				nvgStroke(vg);
				for (int k = 1; k < recolte::kSlices; k++) {
					float x = lane.pos.x + lane.size.x * s.mark[t][k];  // (2026-11-13, ultime) SLICES onsets move them
					vline(vg, x, lane.pos.y + 1.f, lane.pos.y + 6.f, ink(0.35f));
					vline(vg, x, lane.pos.y + lane.size.y - 6.f, lane.pos.y + lane.size.y - 1.f, ink(0.35f));
				}
				if (s.head[t] >= 0.f) {
					float x = lane.pos.x + lane.size.x * s.head[t];
					rrect(vg, x - 0.9f, lane.pos.y, 1.8f, lane.size.y, 0.9f, s.dub[t] ? rgb(kRec) : ink());
				}
			}
			else if (!s.rec[t] && !s.armed[t]) {
				// (2026-11-20) An empty lane still says something: a dotted line
				// where the take will be, EMPTY, what fills it.
				float mid = lane.pos.y + lane.size.y / 2.f;
				for (float x = lane.pos.x + 90.f; x < lane.pos.x + lane.size.x - 8.f; x += 8.f)
					rrect(vg, x, mid - 0.5f, 3.f, 1.f, 0.5f, alpha(tc, 0.22f));
				text(vg, lane.pos.x + 10.f, mid, "EMPTY", kFontSection, alpha(tc, 0.55f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
			}
			// What the track is doing beyond playing, at the right of its lane.
			std::string flags;
			auto add = [&](bool on, const char* w) {
				if (on)
					flags += flags.empty() ? w : std::string("  ") + w;
			};
			add(s.muted[t], "MUTE");
			add(s.solo[t], "SOLO");
			add(s.dub[t], "DUB");
			add(s.insert[t] != core::IFX_NONE, "FX");
			add(s.empty[t] && ((s.missing >> t) & 1), "WAV MISSING");
			add(s.clearAsked == t, "DELETE? AGAIN");
			if (!flags.empty()) {
				float fw = width(vg, flags.c_str(), kFontSection) + 10.f;
				float fx = lane.pos.x + lane.size.x - fw - 2.f;
				rrect(vg, fx, lane.pos.y + 3.f, fw, 13.f, 3.f, rgb(kWell, 0.85f));
				text(vg, fx + 5.f, lane.pos.y + 10.f, flags.c_str(), kFontSection, s.clearAsked == t || s.muted[t] ? rgb(kMute) : ink(),
				     NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			}
		}
	}
};

// --- (2026-11-05) the editor of the panel ---------------------------------------------------
constexpr int kRecolteUser = 100;  // the menu of the bank, on the panel only
const facade::EditorButton kRecolteButtons[] = {
	{"REC", "Capture into the track from the next bar (New; again = cancelled)", pushrecolte::PA_NEW, facade::EB_TOGGLE, -1, 0, true},
	{"RETRO", "The last bars of the memory become the loop, in phase (Shift + New)", pushrecolte::PA_RETRO, facade::EB_BUTTON, -1, 0, true},
	{"DUB", "Overdub (Record): passes of one loop; again = the pass ends", pushrecolte::PA_DUB, facade::EB_TOGGLE, -1, 0, true},
	{"PLAY", "Play / stop on the bar (Clip: tap the track again)", pushrecolte::PA_PLAY, facade::EB_TOGGLE, -1, 0, true},
	{"MUTE", "Mute (Shift + its button, or Mute held + it)", pushrecolte::PA_MUTE, facade::EB_TOGGLE, -1, 0, true},
	{"SOLO", "Solo (Solo held + its button)", pushrecolte::PA_SOLO, facade::EB_TOGGLE, -1, 0, true},
	{"STUTTER", "Repeat: every playing track repeats its last 1/16 (a click = on, again = off)", pushrecolte::PA_STUTTER, facade::EB_TOGGLE, -1, 0, false},
	{"USER", "Your bank: save, load (User)", kRecolteUser, facade::EB_MENU, -1, 0, false},
	// (reana3) SCRATCH: the loop as a record (Shift + Repeat; Shift + the strip = by hand)
	{"SCRATCH", "Scratch the track: the loop as a record, its moves on the clock (Shift + Repeat; a click = on, again = off)", pushrecolte::PA_SCRATCH,
	 facade::EB_TOGGLE, -1, 0, true},
	{"MOVE", "The scratch's move: BABY, CHIRP, STAB, TEAR, FLARE, TRANSFORM, SCRIBBLE, DICE (scenes while Repeat is held)",
	 pushrecolte::PA_SCRATCH_MOVE, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo (the last take replaced comes back)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	{"MON", "Hear the IN jacks (Accent)", pushrecolte::PA_MONITOR, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	{"MARK", "A splice here, while it records or plays (GENES; a pad of its column while it records)", pushrecolte::PA_MARK, facade::EB_BUTTON, core::TAB_SOURCE, 0, true},
	{"UNMARK", "The nearest splice goes", pushrecolte::PA_UNMARK, facade::EB_BUTTON, core::TAB_SOURCE, 0, true},
	{"CLEAR", "The loop goes (Delete + its button, twice; Undo = back)", pushrecolte::PA_CLEAR, facade::EB_BUTTON, core::TAB_AMPLI, 0, true},
	{"HALF", "Half speed (Octave -)", pushrecolte::PA_HALF, facade::EB_TOGGLE, core::TAB_PAS, 0, true},
	{"REV", "Backwards (Octave +)", pushrecolte::PA_REV, facade::EB_TOGGLE, core::TAB_PAS, 0, true},
	{"LEN -", "Shorter: 16, 8, 4, 2, 1 bars (Fixed Length + Left)", pushrecolte::PA_LEN_DOWN, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"LEN +", "Longer (Fixed Length + Right)", pushrecolte::PA_LEN_UP, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"SL GEN", "A new order of the slices, as far as SL AMT (on the bar while it plays; Undo = back)", pushrecolte::PA_SLGEN, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"INTACT", "The slices back in order (SL GEN to the left)", pushrecolte::PA_SLBACK, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	// (2026-12-11, long WAV) the tempo of the file the track holds (AMPLI encoders 7-8)
	{"BPM x2", "The file's tempo doubled: it plays half as fast (AMP encoder 8 to the right)", pushrecolte::PA_FILE_X2, facade::EB_BUTTON,
	 core::TAB_AMPLI, 0, true},
	{"BPM /2", "The file's tempo halved: it plays twice as fast (AMP encoder 8 to the left)", pushrecolte::PA_FILE_HALF, facade::EB_BUTTON,
	 core::TAB_AMPLI, 0, true},
	{"RAW", "The file at its own speed, whatever the tempo (again: back to its File BPM; Shift + AMP encoder 8)", pushrecolte::PA_FILE_RAW,
	 facade::EB_BUTTON, core::TAB_AMPLI, 0, true},
};

/// A value as the Push writes it, from what the surface published.
inline void recolteFormat(const core::EditCell& cell, float v, char* out, size_t size) {
	int id = cell.t.ref;
	if (id == pushrecolte::kEditChain + pushrecolte::CH_NEXT) {
		int n = static_cast<int>(std::lround(v));
		if (n < 0)
			std::snprintf(out, size, "--");
		else
			std::snprintf(out, size, "%s", session::sceneTag(n));  // (patterns32) "B3"
		return;
	}
	if (id == pushrecolte::kEditChain + pushrecolte::CH_BARS) {
		std::snprintf(out, size, "%d bar%s", static_cast<int>(std::lround(v)), std::lround(v) == 1 ? "" : "s");
		return;
	}
	if (id >= pushrecolte::kEditDuck && id < pushrecolte::kEditMore) {  // the words of the Push
		const int i = static_cast<int>(std::lround(v));
		if (id == pushrecolte::kEditDuck + pushrecolte::DK_REL)
			std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(pushrecolte::duckReleaseSeconds(v) * 1000.f)));
		else if (id == pushrecolte::kEditStyle)
			std::snprintf(out, size, "%s", i > 0 ? core::rackgen::genreName(i - 1) : "ITS OWN");
		else if (id == pushrecolte::kEditStretch)
			std::snprintf(out, size, "%s", i ? "ON" : "OFF");
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		return;
	}
	if (id >= pushrecolte::kEditGene && id < pushrecolte::kEditGeneEnd) {  // (moteurs) GENES
		const int n = recolte::GR_EVERY - recolte::GN_ON;
		pushrecolte::Surface::geneText(recolte::GN_ON + (id - pushrecolte::kEditGene) % n, v, out, size);
		return;
	}
	if (id >= pushrecolte::kEditFileBpm && id < pushrecolte::kEditFileEnd) {  // (2026-12-11, long WAV)
		if (v < 0.f)
			std::snprintf(out, size, "--");
		else if (v < recolte::kFileBpmMin)
			std::snprintf(out, size, "RAW");
		else
			std::snprintf(out, size, "%.1f BPM", static_cast<double>(v));
		return;
	}
	if (id == pushrecolte::kEditSliceAmt) {  // (v10)
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		return;
	}
	if (id >= pushrecolte::kEditLfo && id < pushrecolte::kEditEnd) {  // (v10) the words of the Push
		core::ModLfo l;
		l.rate = l.shape = static_cast<int>(std::lround(v));
		l.sync = v > 0.5f;
		l.knobText(id - pushrecolte::kEditLfo, out, size);
		return;
	}
	if (id < 0 || id >= recolte::kParamCount) {
		core::editPlainText(cell, v, out, size);
		return;
	}
	if (id >= recolte::pShape0) {  // (29/12)
		core::shape::text(recolte::shapeCtl(id), v, out, size);
		return;
	}
	if (id >= recolte::pKeep(0) && id < recolte::pKeep(0) + recolte::kTracks) {
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		return;
	}
	if (id < recolte::kGlobalBase && id % recolte::T_COUNT == recolte::T_FILTER) {
		if (std::fabs(v) < 0.02f)
			std::snprintf(out, size, "open");
		else
			std::snprintf(out, size, "%s %d", v < 0.f ? "LP" : "HP", static_cast<int>(std::lround(std::fabs(v) * 99.f)));
		return;
	}
	pushrecolte::Surface::formatValue(recolte::param(id), v, out, size);
}

/// (app, souris) A track's source as the Push writes it (Surface::sourceName), the machine of a slot by its name.
inline void recolteSource(int src, const Recolte* module, char* out, size_t size) {
	using namespace recolte;
	if (src == kSrcMaster)
		std::snprintf(out, size, "MASTER");
	else if (src == kSrcMasterMinus)
		std::snprintf(out, size, "MST-REC");
	else if (src == kSrcJacks)
		std::snprintf(out, size, "IN");
	else if (src >= kSrcBus1)
		std::snprintf(out, size, "BUS %c", 'A' + std::min(src - kSrcBus1, kSrcBuses - 1));
	else if (trackSource(src) >= 0)
		std::snprintf(out, size, "T%d OUT", trackSource(src) + 1);
	else if (src >= kSrcChIn1)
		std::snprintf(out, size, "CH%d %s", (src - kSrcChIn1) % kSrcChs + 1, src >= kSrcChFx1 ? "FX" : "IN");
	else {
		const std::string n = facade::slotMachine(src - kSrcSlot1, module);
		if (n.empty())
			std::snprintf(out, size, "slot%d -", src);
		else
			std::snprintf(out, size, "%d %s", src, n.c_str());
	}
}

inline facade::EditorConfig recolteEditor(Recolte* module) {
	facade::EditorConfig c;
	c.elementWord = "Track";
	pushrecolte::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.mods = &pushrecolte::modTable();
	c.mod = s ? &s->mod : nullptr;  // (corr3) what plays on a cell, and its menu
	c.withLive(s ? &s->liveSet : nullptr, module);
	for (int t = 0; t < recolte::kTracks; t++)
		c.element[t] = trackColor(t, 1.f);
	// (2026-11-13, ultime) FX 2/3, 3/3: the insert of the track shown (one place, no POSITION).
	if (s) {
		for (int t = 0; t < recolte::kTracks; t++)
			c.insOf[t] = &s->engine.trackIns[t];
		c.insOfPages = (1ull << pushrecolte::kTabs.page(core::TAB_FX, 1)) | (1ull << pushrecolte::kTabs.page(core::TAB_FX, 2));
	}
	// (2026-11-19, CERNES) the editor in the wood and the cream of the panel,
	// magnified 1.5 (look::addEditor): one sub-page a row, its cells as wide as the room gives.
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x2A2418);
	c.tabDim = cernes::rgb(0x5A4C28);  // the tabs at rest: wheat in the wood
	c.liveInk = cernes::rgb(0xD8C890);
	c.metrics.cellW = std::floor(((G::kRightW - 10.f) / G::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [](core::EditorTable& t) { pushrecolte::editorBuild(t); };
	c.key = []() { return 1u; };
	// (app, souris) Source: the words of the Push, the machine of a slot by its name.
	auto isSource = [](const core::EditCell& cell) { return cell.t.ref >= 0 && cell.t.ref < recolte::kGlobalBase && cell.t.ref % recolte::T_COUNT == recolte::T_SOURCE; };
	c.format = [module, isSource](const core::EditCell& cell, float v, char* out, size_t size) {
		if (isSource(cell))
			recolteSource(static_cast<int>(std::lround(v)), module, out, size);
		else
			recolteFormat(cell, v, out, size);
	};
	c.listMenu = [module, isSource](const core::EditCell& cell, float value, ui::Menu* menu, const std::function<void(float)>& set) {
		if (!isSource(cell))
			return false;
		const int now = static_cast<int>(std::lround(value));
		auto item = [now, set](ui::Menu* to, int src, const std::string& right) {
			char n[24];
			recolteSource(src, nullptr, n, sizeof(n));
			to->addChild(createCheckMenuItem(n, right, [now, src]() { return now == src; }, [set, src]() { set(static_cast<float>(src)); }));
		};
		auto rows = [now, item, menu](const char* label, int first, int count) {
			menu->addChild(createSubmenuItem(label, now >= first && now < first + count ? CHECKMARK_STRING : "", [item, first, count](ui::Menu* sub) {
				for (int k = first; k < first + count; k++)
					item(sub, k, "");
			}));
		};
		menu->addChild(createMenuLabel("This track records"));
		item(menu, recolte::kSrcMaster, "the whole mix");
		item(menu, recolte::kSrcMasterMinus, "the mix without RECOLTE");
		item(menu, recolte::kSrcJacks, "the IN jacks");
		facade::slotRows(menu, "One machine", recolte::kSrcSlot1, now, module, set);
		rows("A channel of the console", recolte::kSrcChIn1, 2 * recolte::kSrcChs);
		rows("A track of RECOLTE", recolte::kSrcTrack1, recolte::kTracks);
		rows("A return of the console", recolte::kSrcBus1, recolte::kSrcBuses);
		return true;
	};
	c.buttons = kRecolteButtons;
	c.buttonCount = static_cast<int>(sizeof(kRecolteButtons) / sizeof(kRecolteButtons[0]));
	c.buttonMenu = [module](int id, ui::Menu* menu) {  // (souris) as on the other machines: save, load
		if (id != kRecolteUser || !module)
			return;
		core::EditorLink* link = &module->surface_->editor;
		menu->addChild(createMenuItem("Save the eight loops (WAV files)", "User", [link]() { link->act(pushrecolte::PA_USER_SAVE); }));
		module->serviceUser();
		const int n = module->userBank_.count();
		if (n > 0)
			menu->addChild(new MenuSeparator);
		for (int i = 0; i < n; i++)
			menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
	};
	return c;
}

const facade::Help kRecolteHelp = {
	"RECOLTE · live audio looper · eight tracks on the eight columns of the Push, on Core's bars",
	"Nothing to patch: each track records MASTER (Core's mix), the machine of a slot, or IN L/R; Push Core hears RECOLTE",
	{
		"Note = the SLICES: a column is a track, rows 8-1 its eight slices. Tap = that slice on the next 1/16 (then the loop is "
		"back in phase), hold = it loops. Encoders (the LIVE page): Level, Pan, Filter (left low-pass, right high-pass), Reso, Half, "
		"Rev, KEEP (what an overdub pass keeps of the one before), START (the slice the loop starts on). Source: Device > SOURCE or "
		"Clip. Mute: Shift + the track's button, or Mute held + it; Solo held + it = solo. Delete + it = the loop goes, pressed twice.",
		"New = capture into the selected track (or the one whose button is held) from the next bar: Fixed Length + scene sets the "
		"bars (1-16), else the track's LEN (Clip). Record = overdub on a loop (Record again = the pass ends). Shift + Record = RETRO: "
		"the last bars played become the loop, in phase. Shift + New = GEN of the track's steps.",
		"Clip = the bars of each track: tap = select, again = play / stop on the bar; row = the eight tabs of Device; Left / Right = bars 1-8 / 9-16, Fixed Length + a pad = the length (RETRO = Shift + "
		"Record, DUB = Record, MON = Accent); "
		"encoders = the eight sources. Track = the console: row 1 mute, row 2 solo, rows 3-8 level.",
		"Scene buttons: the 32 scenes (A1-D8: the buttons = the rack's page shown) (which tracks play). Tap = next bar, Shift = now, hold = store (empty, or the one that plays); the scene that plays: tap = "
		"nothing, Shift + tap = from its start; Select + scene = as stored, now; a scene held + encoder 1 / 2 = Next / Bars of its "
		"chain. Repeat = STUTTER (scenes = rate). Shift + Repeat = SCRATCH of the selected track (the loop as a record; scenes = "
		"the move: BABY, CHIRP, STAB, TEAR, FLARE, TRANSFORM, SCRIBBLE, DICE; let go with Shift = it stays, Repeat = stop); Shift + "
		"the strip = the record by hand. Octave - = HALF, Octave + = REV. Strip = SWEEP filter (Device > MACHINE, RACK NRG: "
		"what Session's ENERGY does, off by default). The memory of RETRO keeps its source when another track is selected. Undo "
		"sixteen levels: the last take replaced comes back.",
		"Device: SOURCE, FILTER, AMP, FX, SEQ, MACHINE. AMP encoder 5 FADE (off, 1 beat, 1 bar, 2, 4, 8 bars): the track's start fades "
		"in and its stop fades out over that long (a scene, the track's button, Clip); tapped again while it fades out, it comes back. User = the eight loops into your bank as WAV files. The loops are saved "
		"with the patch (16-bit WAV files in its folder). The panel: click a lane = a slice; the buttons PLAY, REC, RETRO, CLEAR; "
		"scenes on top (click = next bar, Shift + click = now, hold = store, right click = copy, clear, chain). "
		"Hold a scene + tap another = the first chains to the second after its bars (Device > SEQ 3/3 CHAIN: Next, Bars).",
		"Device > SOURCE 2/2 GENES (after the Make Noise Morphagene): the take in splices, free of the clock. V.Speed (middle = "
		"stopped, left = backwards), GeneSize (whole splice, then shorter), Slide, Morph (a hole, then up to four genes at once, "
		"then thrown), Organize (which splice), Splice (right = a mark, left = the nearest goes), "
		"Shift (gene after gene on the clock, 1/32 to a bar, as the Phonogene; past the middle the place freezes, then runs at its own pace, "
		"the pitch apart). Device > FILTER encoder 8 Wear: the loop ages each time it comes round, over 64 to 2 turns (0 = a new tape; "
		"the take itself is kept). While a track records, a pad of "
		"its column in Note marks a splice. No mark: Organize goes through the slices.",
		"TRACK 1-8: a cable in a track's own output takes that track out of the mix (L / R, what Core hears and sends to its space).",
		"A WAV into a track: the menu \"Load a WAV into a track...\", or Shift + Browse on the Push (encoder 1 the file, 2 the family, "
		"a track's button = load; Undo brings the loop back). Its bars: the nearest of 1-16 at the tempo, PITCH keeps. Device > SEQ: "
		"SLICES (eighths, or onsets: the edges on the attacks), TRANSPOSE (-24..+24, the tempo kept), PLAY (loop, or one-shot: a pad "
		"plays its slice once, no clock needed). FX 2/4, 3/4: the track's insert. MOD: the LFO of the routes (Rate, Shape, Sync). "
		"Shift + a slice held + Duplicate = the eight slices for FORET (REC 1-8).",
		"STEPS (Shift + Clip): 16 steps over the selected track's loop, rows 8-7; row 6 picks the track; rows 4-1 = what the step "
		"held gets (none held: the pen a tap writes): row 4 its slice, row 3 REV HALF STUT CUT LOOP 1:2 2:2 50%, row 2 VOL, row 1 "
		"FILTER. Tap = written, brief tap on a full step = off, Delete + step = off; a step held + encoders = SLICE VOL FILTER PROB "
		"COND - - SLIDE. Shift + encoder 8 = VARY: the steps change by themselves three turns in four, then come back as written. "
		"Shift + New = GEN of the steps (SL GEN's draw), New = MUTATE, Delete + New = steps off. Clip = back. "
		"A scene keeps the steps of the tracks, the bank (User) too. The panel: the selected track's steps at the foot of its "
		"card (click = its slice / off). Session, another scene held + Shift + New = the steps' GEN written there, not launched.",
		facade::kEditorHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
	},
	true,
};

#ifdef PUSHRACK_APP
struct RecolteWidget : ModuleWidget, appcore::Does {
	/// (app) What its page (res/pages/recolte.js) draws that is no setting: {"ring": the bars in memory, "st" STUTTER, "sc"
	/// SCRATCH, "k": [the loop played as notes or -1, its slice], "t": a list a loop: bits (1 a take, 2 it plays, 4 it will at
	/// the bar, 8 recording, 16 it waits to record, 32 overdub, 64 a new order at the bar, 128 a file, 256 its file is
	/// missing), the number of its take, the bars recorded, its bars, its slices, the one START is on, the tempo of its file,
	/// its order (0: as recorded), where its slices start (0: equal parts), its marks}.
	std::string pageState() {
		const pushrecolte::Surface& u = *rm()->surface_;
		const pushrecolte::Surface::Shown& s = u.front();
		const int plays = u.editor.actionState(pushrecolte::PA_PLAY);
		std::string o = string::f("{\"ring\":%d,\"st\":%d,\"sc\":%d,\"k\":[%d,%d],\"t\":[", s.ringBars, int(s.stutter), int(s.scratch), s.keysTrack, s.keysSlice);
		const auto list = [&o](const int16_t* v, int n) {
			for (int j = 0; j < n; j++)
				o += string::f(j ? ",%d" : "[%d", int(v[j]));
			o += n ? "]" : "[]";
		};
		for (int t = 0; t < recolte::kTracks; t++) {
			const int bits = int(!s.empty[t]) | (plays >> t & 1) << 1 | int(s.queued[t]) << 2 | int(s.rec[t]) << 3 | int(s.armed[t]) << 4 | int(s.dub[t]) << 5
			                 | int(s.waits[t]) << 6 | int(s.file[t]) << 7 | (s.missing >> t & 1) << 8;
			const int n = std::max(1, std::min(s.slices[t], int(recolte::kMaxSlices)));
			o += string::f("%s[%d,%u,%d,%d,%d,%d,%.1f,", t ? "," : "", bits, s.take[t], s.recDone[t], s.bars[t], n, s.start[t], s.fileBpm[t]);
			if (s.ordered[t])
				for (int j = 0; j < recolte::kSlices; j++)
					o += string::f(j ? ",%d" : "[%d", int(s.order[t][j]));
			o += s.ordered[t] ? "]," : "0,";
			bool equal = true;
			for (int j = 0; j < n; j++)
				equal = equal && std::abs(s.cut[t][j] - j * 10000 / n) < 2;
			if (equal)
				o += "0";
			else
				list(s.cut[t], n);
			o += ",";
			list(s.markAt[t], std::max(0, std::min(s.marks[t], genes::kSplicesMax)));
			o += "]";
		}
		return o + "]}";
	}
	/// Where each loop is, 0..9999: in its take, then in the loop as it is heard; -1: it is silent.
	std::string pageHeads() {
		const pushrecolte::Surface::Shown& s = rm()->surface_->front();
		std::string o;
		for (int t = 0; t < recolte::kTracks; t++)
			o += string::f("%s%d,%d", t ? "," : "", s.head[t] < 0.f ? -1 : int(s.head[t] * 9999.f), s.phase[t] < 0.f ? -1 : int(s.phase[t] * 9999.f));
		return o;
	}
	/// The shape of a take: '0' to 'o', 64 heights, a letter for each of its 512 parts.
	std::string pageWave(int t) {
		const uint8_t* w = rm()->surface_->front().fine[clamp(t, 0, recolte::kTracks - 1)];
		const float top = std::max(48.f, float(*std::max_element(w, w + recolte::kFine)));
		std::string o(recolte::kFine, '0');
		for (int i = 0; i < recolte::kFine; i++)
			o[i] = static_cast<char>('0' + static_cast<int>(63.f * w[i] / top));
		return o;
	}
	Recolte* rm() { return dynamic_cast<Recolte*>(module); }
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		if (!rm())
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		if (is("state"))
			return said = pageState(), true;
		if (is("heads"))
			return said = pageHeads(), true;
		if (is("wave"))
			return said = pageWave(n), true;
		using U = pushrecolte::Surface;
		static const struct {
			const char* word;
			int action;
		} kDoes[] = {{"play", pushrecolte::PA_PLAY}, {"rec", pushrecolte::PA_NEW}, {"retro", pushrecolte::PA_RETRO}, {"dub", pushrecolte::PA_DUB},
		             {"clear", pushrecolte::PA_CLEAR}, {"stutter", pushrecolte::PA_STUTTER}, {"scratch", pushrecolte::PA_SCRATCH},
		             {"order", pushrecolte::PA_SLGEN}, {"straight", pushrecolte::PA_SLBACK}, {"twice", pushrecolte::PA_FILE_X2}, {"half", pushrecolte::PA_FILE_HALF},
		             {"slice", U::AA_SLICE}, {"place", U::AA_PLACE}, {"keys", U::AA_KEYS}, {"keysoff", U::AA_KEYS_OFF}, {"note", U::AA_NOTE},
		             {"mark", U::AA_MARK}, {"unmark", U::AA_UNMARK}, {"markto", U::AA_MARK_TO}, {"copy", U::AA_COPY}, {"give", U::AA_GIVE}};
		if (is("give") && rm()->surface_->front().empty[clamp(n & 15, 0, recolte::kTracks - 1)])  // (29/12) the loop is in the first four bits
			return said = "This loop is empty", false;
		if (is("give") && word[0])  // the slice in words, 1 the first
			n = U::appArg(n, std::atoi(word) - 1);
		for (const auto& d : kDoes)
			if (is(d.word))
				return rm()->surface_->editor.act(d.action, n);
		return false;
	}
#else
struct RecolteWidget : ModuleWidget {
#endif
	bool roomMade = false;
	int inScan_ = 0;  // (lot 0812H entree)
	/// (lot 0812H entree) The channel of Push Core (1-8) that the output cabled
	/// into IN L also feeds (Rack's Audio module into both), 0 = none.
	static int inAlsoCore(Recolte* m) {
		Module* from = nullptr;
		int out = -1;
		for (int64_t id : APP->engine->getCableIds()) {
			engine::Cable* c = APP->engine->getCable(id);
			if (c && c->inputModule == m && c->inputId == Recolte::IN_L_INPUT) {
				from = c->outputModule;
				out = c->outputId;
				break;
			}
		}
		if (!from)
			return 0;
		for (int64_t id : APP->engine->getCableIds()) {
			engine::Cable* c = APP->engine->getCable(id);
			// Core's inputs 0-15 are its channels' L then R (eight of each).
			if (c && c->outputModule == from && c->outputId == out && c->inputModule && c->inputModule->model == modelPushCore &&
			    c->inputId < 16)
				return c->inputId % 8 + 1;
		}
		return 0;
	}  // look::makeRoom, once (36 -> 80 HP)
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(recolteId());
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

	RecolteWidget(Recolte* module) {
		setModule(module);
		box.size = Vec(kRecolteWidth, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { recoltePlate(vg); });
		RecolteView* view = new RecolteView;
		view->module = module;
		view->box.size = Vec(kRecolteWidth, G::kFootY);
		addChild(view);
		for (int t = 0; t < recolte::kTracks; t++)  // (souris) the mute and the solo of each track
			facade::addMuteSolo(this, Vec(G::kLanesX + G::kMsX, G::kLanesY + G::kLane0Y + t * G::kLanePitch + (G::kLaneH - G::kKeySize) / 2.f), Vec(G::kMsW, G::kKeySize + 1.f),
			                    "track", t + 1, [module, t]() {
				const pushrecolte::Surface::Shown& s = module->surface_->front();
				return (s.muted[t] ? facade::MuteSolo::MS_MUTED : 0) | (s.solo[t] ? facade::MuteSolo::MS_SOLO : 0);
			}, [module, t](bool solo) { module->surface_->editor.act(solo ? pushrecolte::PA_SOLO : pushrecolte::PA_MUTE, t); });
		// The scenes' clicks: as on the other machines (Shift = now, hold = store, right click = the rest).
		facade::addPatternButton(this, Vec(G::kRightX + G::kCardW - 14.f - facade::kPatternButtonW, G::kCardY + 50.5f), cernes::ink(), resin());
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(G::kScenesX, G::kSceneY), Vec(8 * G::kScenePitch, G::kSceneH), 0.f, G::kScenePitch);
		look::addTag(this, module, Vec(kRecolteWidth - cernes::kMargin - 240.f, 10.f), 240.f);
		// (2026-11-05) The editor, magnified (its words at 12 px): everything the Push sets, with the mouse.
		look::addEditor(this, recolteEditor(module), Vec(G::kRightX + 5.f, G::kEditorY + 5.f), Vec(G::kRightW - 10.f, G::kEditorH - 10.f), G::kEditorZoom);
		// The foot: the inputs, the assignable jacks, the tracks, the stereo L / R last.
		float y = G::kFootJackY;
		look::addJack(this, Vec(footInX(0), y), Recolte::IN_L_INPUT, false);
		look::addJack(this, Vec(footInX(1), y), Recolte::IN_R_INPUT, false);
		for (int t = 0; t < recolte::kTracks; t++)
			look::addJack(this, Vec(footTrackX(t), y), Recolte::TRACK_OUTPUT + t, true, trackColor(t, 1.f));
		look::addJack(this, Vec(footOutX(0), y), Recolte::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(footOutX(1), y), Recolte::OUT_R_OUTPUT, true);
		// (r1) The assignable jacks: MOD 1-4 and their AMOUNT (a knob on the panel
		// since CERNES; MOD 2/3 CV IN on the Push), CV OUT 1-2, the name under each
		// (right click = the menu).
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushrecolte::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(footModX(i), y);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Recolte::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x + G::kTrimDX / 2.f, G::kFootTargetY), G::kModPitch - 6.f);
			look::addKnob(this, Vec(c.x + G::kTrimDX, y), Recolte::MODAMT_PARAM + i, cernes::kKnobTrim, resin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(footCvX(o), y);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Recolte::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, G::kFootTargetY), G::kJackPitch - 2.f);
		}
	}

	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (auto* m = dynamic_cast<Recolte*>(module)) {
			m->collectTrash();
			m->surface_->engine.serviceBuffers();  // (v10 console) a buffer ready for the next spare
			m->surface_->engine.serviceInserts();  // (2026-11-13, ultime) the Space Echo, the Big of a track's insert
			m->serviceFiles();                     // (2026-11-13, ultime) Shift + Browse: the files
			if (++inScan_ >= 30) {                 // (lot 0812H entree) MONITOR IN: is IN on Core too?
				inScan_ = 0;
				m->surface_->inAlsoCore.store(inAlsoCore(m), std::memory_order_relaxed);
			}
		}
		if (module)
			core::SliceShelf::get().service();  // (2026-11-05) wave 3: a slice copied for FORET, to its file
	}

	void appendContextMenu(ui::Menu* menu) override {
		Recolte* m = dynamic_cast<Recolte*>(module);
		if (!m)
			return;
		facade::appendMenu(menu, m, kRecolteHelp);
		facade::addLiveMenu(menu, &m->surface_->liveSet, &pushrecolte::modTable(), m);  // (2026-11-05)
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [m]() { return m->surface_->editor.follow.load(); },
		                                  [m](bool v) { m->surface_->editor.follow.store(v); }));
		menu->addChild(createMenuLabel("Memory: 10 buffers of 64 s (48 kHz, 16 bits), 123 MB, allocated with the module."));
		facade::addFindSound(menu, m);
		// (2026-11-13, ultime) A WAV file into a track (by the spare: Undo brings
		// back the loop it replaces); its bars the nearest of 1-16 at the tempo
		// now, PITCH keeps. The Push: Shift + Browse.
		menu->addChild(createSubmenuItem("Load a WAV into a track...", "", [m](ui::Menu* sub) {
			for (int t = 0; t < recolte::kTracks; t++)
				sub->addChild(createMenuItem(string::f("Track %d...", t + 1), m->surface_->front().empty[t] ? "empty" : "replaces its loop", [m, t]() {
					osdialog_filters* filters = osdialog_filters_parse("WAV:wav,WAV");
					char* p = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
					osdialog_filters_free(filters);
					if (!p)
						return;
					m->loadFileInto(t, p);
					std::free(p);
				}));
		}));
		// (reana2) A loop out to a file (a DAW, another patch): as recorded, the
		// file the patch keeps of it.
		menu->addChild(createSubmenuItem("Save a track's loop as a WAV file...", "", [m](ui::Menu* sub) {
			for (int t = 0; t < recolte::kTracks; t++) {
				bool empty = m->surface_->front().empty[t];
				ui::MenuItem* it = createMenuItem(string::f("Track %d...", t + 1), empty ? "empty" : "", [m, t]() {
					osdialog_filters* filters = osdialog_filters_parse("WAV:wav,WAV");
					std::string name = string::f("RECOLTE T%d.wav", t + 1);
					char* p = osdialog_file(OSDIALOG_SAVE, nullptr, name.c_str(), filters);
					osdialog_filters_free(filters);
					if (!p)
						return;
					std::string path = p;
					std::free(p);
					if (system::getExtension(path).empty())
						path += ".wav";
					m->saveTrackWav(t, path);
				});
				it->disabled = empty;
				sub->addChild(it);
			}
		}));
		// (2026-11-13, ultime) Each track's insert (FX 2/4 TRK INSERT on the Push).
		menu->addChild(createSubmenuItem("Track insert", "", [m](ui::Menu* sub) {
			for (int t = 0; t < recolte::kTracks; t++) {
				int f = m->surface_->engine.trackIns[t].shownFx.load(std::memory_order_relaxed);
				sub->addChild(createSubmenuItem(string::f("Track %d", t + 1), f == core::IFX_NONE ? "none" : core::insertSpec(f).name,
				                                [m, t](ui::Menu* im) { facade::insertMenu(im, &m->surface_->engine.trackIns[t]); }));
			}
		}));
		// (sons2, breaks) the whole loop and its hits, one break for one FORET track (the Push: Shift + a slice held + Duplicate).
		menu->addChild(createSubmenuItem("A track's loop as a break for FORET (REC 1, sliced)", "", [m](ui::Menu* sub) {
			for (int t = 0; t < recolte::kTracks; t++)
				sub->addChild(createMenuItem(string::f("Track %d", t + 1), "", [m, t]() {
					pushrecolte::MouseCmd c;
					c.kind = pushrecolte::MouseCmd::BREAK_COPY;
					c.track = static_cast<int8_t>(t);
					m->surface_->mouse.push(c);
				}, m->surface_->front().empty[t]));  // (29/12) an empty loop has nothing to give
		}));
		menu->addChild(createSubmenuItem("All 8 slices of a track for FORET (REC 1-8)", "", [m](ui::Menu* sub) {
			for (int t = 0; t < recolte::kTracks; t++)
				sub->addChild(createMenuItem(string::f("Track %d", t + 1), "", [m, t]() {
					pushrecolte::MouseCmd c;
					c.kind = pushrecolte::MouseCmd::SLICE_ALL;
					c.track = static_cast<int8_t>(t);
					m->surface_->mouse.push(c);
				}, m->surface_->front().empty[t]));
		}));
		// (2026-11-05) wave 3: a slice for FORET (the Push: a slice held + Duplicate).
		menu->addChild(createSubmenuItem("Copy a slice for FORET (REC 1)", "", [m](ui::Menu* sub) {
			for (int t = 0; t < recolte::kTracks; t++)
				sub->addChild(createSubmenuItem(string::f("Track %d", t + 1), "", [m, t](ui::Menu* sl) {
					for (int k = 0; k < recolte::kSlices; k++)
						sl->addChild(createMenuItem(string::f("Slice %d", k + 1), "", [m, t, k]() {
							pushrecolte::MouseCmd c;
							c.kind = pushrecolte::MouseCmd::SLICE_COPY;
							c.track = static_cast<int8_t>(t);
							c.arg = static_cast<int8_t>(k);
							m->surface_->mouse.push(c);
						}));
				}));
		}));
		// (lot1512 liste, 23) A slice of a FILE take: sped up (VARI) or time-stretched.
		menu->addChild(createBoolMenuItem("Slices of a file take: time-stretch (pitch kept)", "", [m]() { return m->surface_->sliceStretch; },
		                                  [m](bool v) { m->surface_->sliceStretch = v; }));
		// (2026-11-13, ultime, C.13) The folder grows with each slice: keep the newest.
		menu->addChild(createMenuItem("Clean the folder of the slices (keep the 64 newest)", "", []() {
			core::SliceShelf& sh = core::SliceShelf::get();
			if (!sh.busy())
				sh.prune();
		}));
		menu->addChild(createMenuItem("Open the folder of the slices (PushRack/Slices)", "", []() {
			std::string dir = asset::user("PushRack/Slices");
			system::createDirectories(dir);
			system::openDirectory(dir);
		}));
	}
};

}  // namespace
