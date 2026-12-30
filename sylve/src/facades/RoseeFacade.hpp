#pragma once
// The panel of Rosée (src/instruments/Rosee.cpp includes this file after the
// module).
//
// (2026-11-19, CERNES phase 2) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a blue-night wood, the resin of dew, drops hanging in the
// title band, the brand disc with five rings. 90 HP (60 before: its 38 jacks
// were packed). The layout, thought again:
//
//   the lanes     (top left) the eight voices alive, under the sky of the day
//                 (night, dawn, noon at the top of the screen): the climate big
//                 and the weather in words; a lane a voice (its brain's name,
//                 the drops, the stages, the bits, the fireflies, its scope);
//                 click = that voice, right click = its menu
//   the stages    (top middle) the 32 stages of the voice selected as discs
//                 (size = velocity, the voice's colour), each note named, its
//                 probability / ratchet / length under it, a tie a bar, a slide
//                 a yellow glide; the first line: the voice big in its colour,
//                 its brain, its length; at the right the stage under the mouse.
//                 Click = a note (the pen's) / erased, Shift + click = soft,
//                 Alt + click = the last stage, the wheel = a degree (Shift: an
//                 octave), right click = the menu of the stage
//   the bay       (top right) MOD IN 1-4 (target under, AMOUNT under it), CV OUT 1-2
//   the keys      the eight climates (scenes), the row of Clip (PAGE, LENGTH,
//                 REST, TIE, OCTAVE), NEW DOUBLE UNDO REDO, the PEN; ENERGY
//   the editor    (bottom left, magnified 1.5) everything the Push sets
//   the voices    (bottom right) each voice's OUT, GATE, PITCH under its
//                 number, in its colour; POLY VEL / GATE / PITCH; IN: TRIG,
//                 V/OCT, ENERGY; MIX: L, R
//
// Every click is asked (pushrosee::PanelEdit, a queue) and done on the audio
// thread with its Undo. The ids of the params and jacks did not change
// (core/RoseeJacks.hpp, the places of before, is no longer read here).
#include "../core/AppSay.hpp"  // (app) what its page reads
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "InsertMenu.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "NoteNames.hpp"
#include "PatternButton.hpp"
#include "StepCopy.hpp"
#include "StepDrag.hpp"
#include "Look.hpp"
#include "StepCard.hpp"
#include "MuteSolo.hpp"
#include "../core/cernes/RoseeGeom.hpp"

#include <cmath>

namespace {

namespace WG = cernes::roseeGeom;

inline const cernes::Identity& roseeId() { return cernes::identity(cernes::kIdRosee); }
inline NVGcolor wResin(float a = 1.f) { return cernes::rgb(roseeId().resin, a); }
NVGcolor roseeRgb(uint32_t c, float a = 1.f) {
	return nvgRGBAf(((c >> 16) & 0xFF) / 255.f, ((c >> 8) & 0xFF) / 255.f, (c & 0xFF) / 255.f, a);
}
NVGcolor hueOf(int v, float a = 1.f) { return roseeRgb(push::paletteRgb(rosee::kVoiceHue[v]), a); }
// The sky of the day (night, dawn, noon).
const NVGcolor kNight = nvgRGB(0x0E, 0x16, 0x26);
const NVGcolor kDawn = nvgRGB(0x3A, 0x5C, 0x86);
const NVGcolor kNoon = nvgRGB(0x8F, 0xC2, 0xE6);
const NVGcolor kSlideYellow = nvgRGB(0xF4, 0xD0, 0x50);

// --- the motif of the band: drops -----------------------------------------------------------

/// A drop: a tear, its point up, a light on it.
inline void drop(NVGcontext* vg, float x, float y, float s, NVGcolor c) {
	nvgBeginPath(vg);
	nvgMoveTo(vg, x, y - s * 1.6f);
	nvgBezierTo(vg, x + s * 0.35f, y - s * 0.7f, x + s, y - s * 0.2f, x + s, y + s * 0.25f);
	nvgArc(vg, x, y + s * 0.25f, s, 0.f, static_cast<float>(M_PI), NVG_CW);
	nvgBezierTo(vg, x - s, y - s * 0.2f, x - s * 0.35f, y - s * 0.7f, x, y - s * 1.6f);
	nvgClosePath(vg);
	nvgFillColor(vg, c);
	nvgFill(vg);
	cernes::disc(vg, x - s * 0.35f, y + s * 0.05f, std::max(0.6f, s * 0.22f), cernes::ink(c.a * 1.4f));
}
/// ROSEE's motif: blades of grass rising from the foot of the band, a drop of
/// dew hanging at the tip of some, and a few falling.
inline void roseeMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	cernes::Rand r(0xD3E5u);
	NVGcolor c = cernes::rgb(id.resin, 0.12f);
	for (float x = x0 + r.in(6.f, 20.f); x < x1 - 6.f; x += r.in(16.f, 34.f)) {
		float bh = r.in(10.f, 24.f), lean = r.in(-7.f, 7.f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, x - 1.4f, h);
		nvgQuadTo(vg, x + lean * 0.3f, h - bh * 0.6f, x + lean, h - bh);
		nvgQuadTo(vg, x + lean * 0.3f + 1.f, h - bh * 0.6f, x + 1.4f, h);
		nvgClosePath(vg);
		nvgFillColor(vg, c);
		nvgFill(vg);
		if (r.next() < 0.45f)
			drop(vg, x + lean, h - bh + 4.5f, r.in(1.8f, 2.6f), cernes::rgb(id.resin, 0.20f));
	}
	for (int i = 0; i < static_cast<int>((x1 - x0) / 60.f); i++)
		drop(vg, r.in(x0, x1), r.in(6.f, 16.f), r.in(1.2f, 2.f), cernes::rgb(id.resin, 0.14f));
}

// --- the plate (once) ------------------------------------------------------------------------

void roseePaint(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = roseeId();
	plate(vg, WG::kW, kPanelH, id);
	header(vg, WG::kW, id, "eight West Coast voices  \xC2\xB7  dew to storm", -1.f, roseeMotif);
	well(vg, WG::kLanesX, WG::kRow1Y, WG::kLanesW, WG::kRow1H, 7.f);
	well(vg, WG::kStepX, WG::kRow1Y, WG::kStepW, WG::kRow1H, 7.f);
	well(vg, WG::kEditorX, WG::kEditorY, WG::kEditorW, WG::kEditorH, 7.f);
	// The bay.
	zone(vg, WG::kBayX, WG::kRow1Y, WG::kBayW, WG::kRow1H, 7.f, 0.03f);
	sectionCentered(vg, WG::kBayX + 8.f, WG::bayCol(3) + 22.f, WG::kBayTitleY, "MOD IN");
	sectionCentered(vg, WG::bayCol(4) - 20.f, WG::kBayX + WG::kBayW - 8.f, WG::kBayTitleY, "CV OUT", wResin(0.9f));
	char n[8];
	for (int i = 0; i < 6; i++) {
		std::snprintf(n, sizeof(n), "%d", i < 4 ? i + 1 : i - 3);
		text(vg, WG::bayCol(i) - 19.f, WG::kBayJackY - 9.f, n, kFontSection, i < 4 ? dim() : wResin(0.9f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	// The words under the keys.
	const float ly = WG::kKeyLabelY;
	sectionCentered(vg, WG::kSceneX, WG::kSceneX + 7 * WG::kScenePitch + WG::kSceneW, ly, "CLIMATES");
	auto under = [&](int a, int b, const char* w) {
		text(vg, (WG::kToolX[a] + WG::kToolX[b] + WG::kToolW[b]) / 2.f, ly, w, kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	};
	under(0, 1, "PAGE");
	under(2, 3, "LENGTH");
	under(6, 7, "OCTAVE");
	under(12, 12, "PEN");
	text(vg, WG::kEnergyX, ly, "ENERGY", kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	// The voices' jacks.
	zone(vg, WG::kJacksX, WG::kRow3Y, WG::kJacksW, kBottom - WG::kRow3Y, 7.f, 0.03f);
	static const char* const rows[3] = {"VOICE", "GATE", "PITCH"};
	for (int r = 0; r < 3; r++)
		text(vg, WG::kRowNameX, WG::kJackRowY[r], rows[r], kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	for (int v = 0; v < rosee::kVoices; v++) {
		std::snprintf(n, sizeof(n), "%d", v + 1);
		text(vg, WG::voiceX(v), WG::kJackNumY, n, kFontLabel, hueOf(v), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	auto column = [&](float x, const char* title, const char* const* words, NVGcolor c) {
		text(vg, x + 18.f, WG::kJackNumY, title, kFontSection, c, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
		for (int r = 0; r < 3; r++)
			if (words[r])
				text(vg, x + 16.f, WG::kJackRowY[r] + 0.5f, words[r], kFontLabel, c, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	};
	static const char* const poly[3] = {"VEL", "GATE", "PITCH"};
	static const char* const ins[3] = {"TRIG", "V/OCT", "ENERGY"};
	static const char* const mixw[3] = {"L", "R", "EXT"};  // (v1-rosee) EXT: the sound from elsewhere, an input
	column(WG::kPolyX, "POLY", poly, wResin());
	column(WG::kInX, "IN", ins, ink());
	column(WG::kMixX, "MIX", mixw, wResin());
	for (float x : {(WG::voiceX(7) + WG::kPolyX) / 2.f, WG::kInX - 18.f, WG::kMixX - 22.f})
		vline(vg, x, WG::kJackNumY - 6.f, kBottom - 8.f, ink(0.08f));
}

// --- the sequencer with the mouse (2026-10-26) ----------------------------------------------
// Every click is a request (pushrosee::PanelEdit) taken on the audio thread
// (Surface::takePanelEdits): the same gesture as on the Push, its Undo.

void roseeAsk(Rosee* m, uint8_t op, int voice, int stage = -1, int a = 0, int b = 0, bool shift = false) {
	if (!m)
		return;
	pushrosee::PanelEdit e;
	e.op = op;
	e.voice = static_cast<int8_t>(voice);
	e.stage = static_cast<int8_t>(stage);
	e.a = static_cast<int16_t>(a);
	e.b = static_cast<int16_t>(b);
	e.shift = shift;
	m->surface_->panelEdits.push(e);
}
/// "Eb4": semitones from C4, flats where the mood has them.
std::string roseeNote(int semis) { return facade::pitchText(semis); }
bool modShift(int mods) { return (mods & RACK_MOD_MASK) & GLFW_MOD_SHIFT; }

/// The mouse chooses a voice: the stages and the editor of the panel go to it.
void roseePick(Rosee* m, int v) {
	roseeAsk(m, pushrosee::PO_SELECT, v);
	m->surface_->editor.panelElement.store(v, std::memory_order_relaxed);
}

/// The menu of a voice (a right click on its lane): its brain, what the Push
/// does to its sequence (New, Double, Delete, Duplicate, Record), mute, solo.
void roseeVoiceMenu(Rosee* m, int v) {
	if (!m)
		return;
	using namespace pushrosee;
	const View& w = m->surface_->view();
	const View::V o = w.v[v];
	int sel = w.sel;
	bool caught = w.caught;
	ui::Menu* menu = createMenu();
	menu->addChild(createMenuLabel(string::f("Voice %d - %s", v + 1, rosee::kBrainNames[o.brain])));
	menu->addChild(createMenuItem("Select (the Push and the editor edit it)", "click", [=]() { roseePick(m, v); }));
	menu->addChild(createSubmenuItem("Brain", rosee::kBrainNames[o.brain], [=](ui::Menu* sub) {
		for (int b = 0; b < rosee::B_COUNT; b++)
			sub->addChild(createCheckMenuItem(rosee::kBrainNames[b], "", [=]() { return o.brain == b; }, [=]() { roseeAsk(m, PO_BRAIN, v, -1, b); }));
	}));
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createMenuItem("Re-roll its seed", "New", [=]() { roseeAsk(m, PO_REROLL, v); }));
	menu->addChild(createMenuItem("Re-roll every voice", "Shift + New", [=]() { roseeAsk(m, PO_REROLL, v, -1, 0, 0, true); }));
	menu->addChild(createMenuItem("Double its stages", "Double", [=]() { roseeAsk(m, PO_DOUBLE, v); }));
	menu->addChild(createMenuItem("Clear its sequence", "Delete + voice", [=]() { roseeAsk(m, PO_CLEAR_VOICE, v); }));
	if (v != sel)
		menu->addChild(createMenuItem(string::f("Copy voice %d here", sel + 1), "Duplicate + voice", [=]() { roseeAsk(m, PO_COPY_VOICE, v); }));
	if (o.brain != rosee::B_STEPS)
		menu->addChild(createMenuItem("Catch its last bar into its stages", "Record (Clip)", [=]() { roseeAsk(m, PO_CATCH_VOICE, v); }));
	if (caught)
		menu->addChild(createMenuItem("Write the caught bars into every voice's Steps", "Shift + Record", [=]() { roseeAsk(m, PO_EXPORT, v); }));
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createCheckMenuItem("Mute", "Shift + voice", [=]() { return o.muted; }, [=]() { roseeAsk(m, PO_MUTE, v); }));
	menu->addChild(createCheckMenuItem("Solo", "Solo + voice", [=]() { return o.solo; }, [=]() { roseeAsk(m, PO_SOLO, v); }));
}

/// A control of a voice as a lock would hold it: `u` (0..1 of its travel) in words.
std::string roseeLockValue(int p, float u) {
	const rosee::ParamDef& d = rosee::lockDef(p);  // (ULTIME) + the source, SEND A / B
	float v = d.min + (d.max - d.min) * u;
	if (rosee::stepped(d))
		v = std::round(v);
	char buf[24];
	pushrosee::Surface::formatValue(d, v, buf, sizeof(buf));
	return buf;
}

/// The browser's picture: the brains at work.
const pushrosee::View& roseeDemo() {
	static pushrosee::View w = [] {
		pushrosee::View d;
		for (int v = 0; v < rosee::kVoices; v++) {
			pushrosee::View::V& o = d.v[v];
			o.brain = v % 4;
			o.len = 8;
			o.pos = (v * 3) % 8;
			for (int s = 0; s < 8; s++) {
				o.on[s] = (s + v) % 3 != 0;
				o.degree[s] = static_cast<uint8_t>((s * 2 + v) % 8);
			}
			o.bits = static_cast<uint16_t>(0xA5u ^ (v * 37u));
			o.nbits = 8;
			for (int i = 0; i < rosee::RainBrain::kDrops; i++) {
				o.dropOn[i] = i < 2;
				o.dropY[i] = 2.f + 3.f * i + v * 0.5f;
			}
			o.leaves = 0x05;
			for (int i = 0; i < rosee::FireflyBrain::kFlies; i++) {
				o.flyRow[i] = (i * 3 + v) % 8;
				o.flyGlow[i] = i == 1 ? 0.8f : 0.2f;
			}
			o.flies = 3;
			for (int i = 0; i < 48; i++)
				o.scope[i] = 0.45f * std::sin(i * (0.35f + 0.08f * v)) * std::exp(-i / 30.f);
			o.selected = v == 2;
			o.struck = true;
			o.ring = 0.2f + 0.1f * v;
			o.place = 0.3f * ((v * 3) % 7 - 3);
			o.away = 0.25f * (v % 4);
			o.row = (v * 3 + 1) % 8;
			o.semis = (v * 7) % 24 - 12;
			o.level = 0.7f;
		}
		std::snprintf(d.climateName, sizeof(d.climateName), "MORNING DEW");
		std::snprintf(d.word, sizeof(d.word), "drizzle");
		d.climate = 0;
		d.weather = 0.35f;
		d.sel = 2;
		d.selBrain = rosee::B_STEPS;
		d.selLen = 16;
		d.selPos = 5;
		std::snprintf(d.selName, sizeof(d.selName), "DROPS");
		static const int kDeg[16] = {0, 2, 4, 0, 7, 4, 2, 9, 0, 4, 7, 11, 9, 7, 4, 2};
		for (int s = 0; s < 16; s++) {
			pushrosee::View::StageView& x = d.stage[s];
			x.on = s % 5 != 3;
			x.vel = static_cast<uint8_t>(s % 4 == 0 ? 120 : 70 + (s * 13) % 40);
			x.semis = static_cast<int16_t>(kDeg[s]);
			x.prob = s == 6 ? 50 : 100;
			x.ratchet = s == 10 ? 2 : 1;
			x.strike = s != 7;
			x.tie = s == 13;
		}
		return d;
	}();
	return w;
}

// --- the lanes: the eight voices alive ---------------------------------------------------------

/// The lanes' screen: the sky of the day at its top, the climate and the
/// weather on its first line, a lane a voice. A click on a lane = that voice,
/// a right click = its menu. (lot14) Shift + click = mute; dragged up or down its
/// Level, left or right its Pan; the wheel its Level. Each strike opens a ring on its
/// row, where it lands between left and right, that widens and fades as the voice rings.
struct RoseeLanes : widget::OpaqueWidget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// "#lane 3": the voice 3.
	bool spot(const char* word, math::Rect& out) override {
		const int v = numbered(word, "#lane") - 1;
		return v >= 0 && v < rosee::kVoices && place(this, math::Rect(Vec(WG::kLaneX0 + v * WG::kLaneW, WG::kLaneNameY - 8.f), Vec(WG::kLaneW, 40.f)), out);
	}
	Vec at = Vec(-1.f, -1.f);
	int grip() const override { return laneAt(at) >= 0 ? 1 : 0; }  // (lot14) a lane is dragged
	void onHover(const HoverEvent& e) override {
		at = e.pos;
		OpaqueWidget::onHover(e);
	}
#endif
	facade::FbCache cache{1.f / 30.f};
	Rosee* module = nullptr;
	// (lot14) The hand on a lane: its voice, what it moves (V_LEVEL, V_PAN; -1 = not known
	// yet), its value (the machine publishes 30 times a second), until when its words show.
	int handVoice = -1, handParam = -1, gesture = 0;
	bool held = false;
	Vec moved;
	float handValue = 0.f;
	double shownTill = 0.0;
	core::EditorLink* link() const { return module ? &module->surface_->editor : nullptr; }
	int gestureId() const { return core::kEditGestureBase + 0x10000 + (gesture & 0xFFFF); }
	void handStart(int v, int param) {
		handVoice = v;
		handParam = param;
		handValue = link()->shown(rosee::vp(v, param));
	}
	void handTurn(float by) {
		const rosee::ParamDef& d = rosee::kVoiceParams[handParam];
		const float was = handValue;
		handValue = clamp(handValue + by * (d.max - d.min), d.min, d.max);
		shownTill = system::getTime() + 0.9;
		if (handValue == was)
			return;
		const int ref = rosee::vp(handVoice, handParam);
#ifdef PUSHRACK_APP
		// As a knob of the editor: the window may be learning it, or writing its curve.
		const core::ModTable& t = pushrosee::modTable();
		for (int k = 0; k < t.count; k++)
			if (t.t[k].ref == ref) {
				facade::AppLinks& a = facade::AppLinks::get();
				a.turned = t.t[k].autoId;
				a.turns++;
				if (a.touch)
					a.touch(module->id, t.t[k].autoId, was);
				break;
			}
#endif
		link()->set(ref, handValue, gestureId());
	}
	int laneAt(Vec p) const {
		const int v = static_cast<int>(std::floor((p.x - WG::kLaneX0) / WG::kLaneW));
		return module && v >= 0 && v < rosee::kVoices && p.y >= WG::kLaneNameY - 8.f ? v : -1;
	}
	void onDragStart(const DragStartEvent& e) override {
		held = e.button == GLFW_MOUSE_BUTTON_LEFT && handVoice >= 0;
		moved = Vec();
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!held || !link())
			return;
		const bool fine = modShift(APP->window->getMods());
		if (handParam < 0) {  // the first four pixels say which one: a click that trembles moves nothing
			moved = moved.plus(e.mouseDelta);
			if (std::max(std::fabs(moved.x), std::fabs(moved.y)) < 4.f)
				return;
			gesture++;
			handStart(handVoice, std::fabs(moved.x) > std::fabs(moved.y) ? rosee::V_PAN : rosee::V_LEVEL);
			APP->window->cursorLock();
			return;
		}
		handTurn((handParam == rosee::V_PAN ? e.mouseDelta.x : -e.mouseDelta.y) / (fine ? 1500.f : 150.f));
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (held && handParam >= 0) {
			APP->window->cursorUnlock();
			link()->end(gestureId());
		}
		held = false;
		handVoice = -1;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		const int v = laneAt(e.pos);
		if (v < 0 || held || e.scrollDelta.y == 0.f) {
			OpaqueWidget::onHoverScroll(e);
			return;
		}
		const int notch = core::wheelNotch(e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		const double now = system::getTime();
		if (v != handVoice || handParam != rosee::V_LEVEL || now > shownTill) {  // another voice, or a pause: another entry of Undo
			if (handVoice >= 0 && handParam >= 0)
				link()->end(gestureId());
			gesture++;
			handStart(v, rosee::V_LEVEL);
		}
		handTurn(static_cast<float>(notch) * (modShift(APP->window->getMods()) ? 0.002f : 0.02f));
		e.consume(this);
	}
	void step() override {
		core::PaintSig g;
		const bool shows = system::getTime() < shownTill;
		g.addInt(shows ? 1 + handVoice : 0), g.addFloat(shows ? handValue : 0.f);
		if (module) {
			const pushrosee::View& w = module->surface_->view();
			g.addBytes(&w.v, sizeof(w.v));
			g.addFloat(w.day), g.addBool(w.dayOn), g.addBool(w.caught), g.addFloat(w.morph), g.addFloat(w.sync);
			g.addText(w.climateName), g.addText(w.word);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !module)
			return;
		const int v = laneAt(e.pos);
		if (v < 0)
			return;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && modShift(e.mods)) {
			handVoice = -1;
			roseeAsk(module, pushrosee::PO_MUTE, v);  // (lot14) Shift + the voice's button
		}
		else if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			roseePick(module, v);
			handVoice = v;
			handParam = -1;
		}
		else if (e.button == GLFW_MOUSE_BUTTON_RIGHT)
			roseeVoiceMenu(module, v);
		e.consume(this);
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	void glow(NVGcontext* vg, float x, float y, float r, NVGcolor c) {
		nvgBeginPath(vg);
		nvgCircle(vg, x, y, r);
		nvgFillPaint(vg, nvgRadialGradient(vg, x, y, 0.f, r, c, cernes::alpha(c, 0.f)));
		nvgFill(vg);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushrosee::View& w = module ? module->surface_->view() : roseeDemo();
		// The sky of the day at the top of the screen (a still dawn when the day and night are off).
		float d = w.dayOn ? w.day : 0.45f;
		NVGcolor sky = d < 0.5f ? nvgLerpRGBA(kNight, kDawn, d * 2.f) : nvgLerpRGBA(kDawn, kNoon, (d - 0.5f) * 2.f);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.f, 0.f, box.size.x, 70.f, 7.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, 0.f, 0.f, 70.f, alpha(sky, 0.42f), alpha(sky, 0.f)));
		nvgFill(vg);
		// The first line: the climate big, the weather in words.
		const float ty = 16.f;
		const char* cname = w.climateName[0] ? w.climateName : "\xE2\x88\x92";
		text(vg, WG::kLaneX0, ty + 1.f, cname, kFontBig, wResin(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		float nx = WG::kLaneX0 + width(vg, cname, kFontBig, 0.6f) + 10.f;
		text(vg, nx, ty + 1.5f, w.word, kFontScreen, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
		float x = box.size.x - 14.f;
		auto tag = [&](const char* s, NVGcolor c) {
			float tw = width(vg, s, kFontSection) + 12.f;
			x -= tw;
			rrect(vg, x, ty - 7.f, tw, 15.f, 4.f, c);
			text(vg, x + tw / 2.f, ty + 0.5f, s, kFontSection, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			x -= 6.f;
		};
		if (w.caught)
			tag("CAUGHT", rgb(kRec));
		if (w.morph >= 0.f)
			tag("MORPH", wResin());
		for (int v = 0; v < rosee::kVoices; v++)
			lane(vg, v, w);
	}
	void lane(NVGcontext* vg, int v, const pushrosee::View& w) {
		using namespace cernes;
		const pushrosee::View::V& o = w.v[v];
		float x0 = WG::kLaneX0 + v * WG::kLaneW + 3.f, lw = WG::kLaneW - 6.f;
		float cx = x0 + lw / 2.f;
		const float top = WG::kLaneTop, bottom = WG::kLaneBottom;
		float rowH = (bottom - top) / 8.f;
		auto rowY = [&](float row) { return bottom - (row + 0.5f) * rowH; };
		float al = o.muted ? 0.3f : 1.f;
		NVGcolor hue = hueOf(v, al);
		rrect(vg, x0, top, lw, bottom - top, 4.f, o.selected ? hueOf(v, 0.10f) : nvgRGBA(0, 0, 0, 70));
		if (o.selected)
			rstroke(vg, x0, top, lw, bottom - top, 4.f, hueOf(v, 0.6f), 1.f);
		switch (o.brain) {
			case rosee::B_STEPS: {
				int half = o.pos >= 8 ? o.pos / 8 : 0;  // the eight of the row that plays (up to 32)
				for (int r = 0; r < 8; r++) {
					int s = half * 8 + (7 - r);
					if (s >= o.len)
						continue;
					float y = rowY(r);
					float h = 0.5f + 0.5f * o.degree[s] / 7.f;
					NVGcolor c = s == o.pos ? ink(al) : (o.on[s] ? hue : hueOf(v, 0.15f * al));
					rrect(vg, cx - lw * 0.4f * h, y - rowH * 0.3f, lw * 0.8f * h, rowH * 0.6f, 3.f, c);
				}
				break;
			}
			case rosee::B_UNCERT:
				for (int i = 0; i < 8 && i < o.nbits; i++) {
					bool on = (o.bits >> i) & 1u;
					disc(vg, cx, rowY(7 - i), on ? rowH * 0.32f : rowH * 0.12f, on ? hue : hueOf(v, 0.3f * al));
				}
				break;
			case rosee::B_CELLS: case rosee::B_PARROT:  // (lot 2512, machines)
				for (int i = 0; i < 8 && (o.brain == rosee::B_PARROT || i < o.nbits); i++) {
					const bool on = (o.bits >> i) & 1u;
					const float y = rowY(o.brain == rosee::B_PARROT ? i : 7 - i);
					rrect(vg, cx - lw * 0.3f, y - rowH * (on ? 0.3f : 0.08f), lw * 0.6f, rowH * (on ? 0.6f : 0.16f), 2.f, on ? hue : hueOf(v, 0.3f * al));
				}
				break;
			case rosee::B_RAIN:
				for (int r = 0; r < 8; r++)
					if (o.leaves & (1u << r)) {
						nvgBeginPath(vg);
						nvgEllipse(vg, cx, rowY(r) + rowH * 0.25f, lw * 0.38f, rowH * 0.12f);
						nvgFillColor(vg, nvgRGBAf(0.35f, 0.62f, 0.38f, 0.8f * al));
						nvgFill(vg);
					}
				for (int i = 0; i < rosee::RainBrain::kDrops; i++)
					if (o.dropOn[i])
						glow(vg, cx, rowY(o.dropY[i]), rowH * 0.45f, hueOf(v, 0.9f * al));
				if (o.splashRow >= 0 && o.splashAge < 0.4f) {
					float t = o.splashAge / 0.4f;
					nvgBeginPath(vg);
					nvgEllipse(vg, cx, rowY(o.splashRow) + rowH * 0.25f, lw * 0.15f + lw * 0.3f * t, rowH * 0.2f * (1.f - t) + 1.f);
					nvgStrokeColor(vg, ink((1.f - t) * al));
					nvgStrokeWidth(vg, 1.5f);
					nvgStroke(vg);
				}
				break;
			default:
				for (int i = 0; i < o.flies; i++) {
					float gl = o.flyGlow[i];
					float base = 0.15f + 0.35f * w.sync;
					glow(vg, cx + (i - 1) * lw * 0.22f, rowY(o.flyRow[i]), rowH * (0.4f + 0.6f * gl), hueOf(v, (base + gl) * al));
					if (gl > 0.5f)
						disc(vg, cx + (i - 1) * lw * 0.22f, rowY(o.flyRow[i]), 2.5f, ink(gl * al));
				}
				break;
		}
		// A strike: a white flash on its row.
		for (int r = 0; r < 8; r++)
			if (o.flash[r] > 0.f)
				glow(vg, cx, rowY(r), rowH * 0.6f, ink(0.7f * o.flash[r] * al));
		// (lot14) The last strike as it still rings: where it landed, near or far, how long.
		if (o.struck && o.ring > 0.f) {
			const float px = cx + 0.36f * lw * o.place, py = rowY(o.row);
			const float open = lw * (0.08f + 0.26f * (1.f - o.ring)) * (1.f - 0.4f * o.away);
			nvgBeginPath(vg);
			nvgEllipse(vg, px, py, open, 0.55f * open);
			nvgStrokeColor(vg, ink((0.25f + 0.65f * o.ring) * (1.f - 0.55f * o.away) * al));
			nvgStrokeWidth(vg, 1.2f);
			nvgStroke(vg);
			disc(vg, px, py, 1.3f, ink((1.f - 0.5f * o.away) * al));
		}
		// Its Level on the right edge, what it plays now over it.
		{
			const float h = bottom - top - 8.f, ex = x0 + lw - 3.f, lv = clamp(o.level, 0.f, 1.f);
			rrect(vg, ex, bottom - 4.f - h * lv, 1.5f, h * lv, 0.75f, hueOf(v, 0.35f * al));
			rrect(vg, ex, bottom - 4.f - h * o.ring, 1.5f, h * o.ring, 0.75f, hueOf(v, 0.95f * al));
		}
		// The hand: the lane brightens with the pressure.
		if (o.activity > 0.01f)
			rrect(vg, x0, top, lw, bottom - top, 4.f, hueOf(v, 0.18f * o.activity));
		if (o.frozen) {
			rrect(vg, x0 + 1.f, top + 2.f, lw - 2.f, 13.f, 3.f, rgb(kWell, 0.85f));
			text(vg, cx, top + 8.5f, "FROZEN", kFontSection, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		if (o.vOct) {
			// Its pitch comes from the V/OCT jack (V/OCT+: transposed by it).
			rrect(vg, x0 + 1.f, bottom - 15.f, lw - 2.f, 13.f, 3.f, rgb(kWell, 0.85f));
			text(vg, cx, bottom - 8.5f, o.vOct == 2 ? "V/OCT+" : "V/OCT", kFontSection, hueOf(v), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		// The scope.
		float sy = (WG::kScopeTop + WG::kScopeBottom) / 2.f, sh = (WG::kScopeBottom - WG::kScopeTop) / 2.f - 1.f;
		rrect(vg, x0, WG::kScopeTop, lw, WG::kScopeBottom - WG::kScopeTop, 3.f, nvgRGBA(0, 0, 0, 90));
		nvgBeginPath(vg);
		for (int i = 0; i < 48; i++) {
			float x = x0 + 2.f + (lw - 4.f) * i / 47.f;
			float y = sy - sh * clamp(o.scope[i] * 1.5f, -1.f, 1.f);
			if (i == 0)
				nvgMoveTo(vg, x, y);
			else
				nvgLineTo(vg, x, y);
		}
		nvgStrokeColor(vg, hue);
		nvgStrokeWidth(vg, 1.f);
		nvgStroke(vg);
		// (lot14) The note it rings on, over its scope; the setting the hand moves, over its brain's name.
		if (o.struck && o.ring > 0.f)
			text(vg, x0 + 2.f, WG::kScopeTop + 5.f, roseeNote(o.semis).c_str(), kFontSection, ink((0.35f + 0.6f * o.ring) * al), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		if (v == handVoice && handParam >= 0 && system::getTime() < shownTill) {
			const int pct = static_cast<int>(std::lround(100.f * handValue));
			const std::string s = handParam == rosee::V_LEVEL ? string::f("LVL %d", pct) : pct == 0 ? "PAN C" : string::f("PAN %s%d", pct < 0 ? "L" : "R", std::abs(pct));
			text(vg, cx, WG::kLaneNameY, s.c_str(), kFontSection, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			return;
		}
		// The brain's name over the lane (red when muted), the voice's number in the selected one.
		textCut(vg, cx, WG::kLaneNameY, rosee::kBrainNames[o.brain], kFontSection, o.muted ? rgb(kMute) : (o.selected ? hueOf(v) : dim()), lw + 4.f,
		        NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
};

// --- the stages of the voice selected --------------------------------------------------------

/// The 32 stages of the voice selected: click, Shift + click, Alt + click, the
/// wheel, the right click (the menu of the stage).
#ifdef PUSHRACK_APP
struct RoseeSteps : widget::OpaqueWidget, appcore::StepMenu {
	void appStepMenu(int unit) override {  // the grid counts in units, a stage lasts one to sixteen
		if (!module)
			return;
		const pushrosee::View& w = module->surface_->view();
		for (int s = 0; s < w.selLen && s < rosee::kStagesMax; s++)
			if ((unit -= std::max(1, static_cast<int>(w.stage[s].dur))) < 0)
				return stageCard(s, true);
	}
#else
struct RoseeSteps : widget::OpaqueWidget {
#endif
	facade::FbCache cache{0.f};
	Rosee* module = nullptr;
	int hover = -1;
	void step() override {
		core::PaintSig g;
		if (copyVoice != voice())  // the stages of another voice: nothing copied
			copyVoice = voice(), copy.held = copy.from = -1;
		g.addInt(hover), g.addInt(drag.sign()), g.addInt(copy.sign());
		if (module) {
			const pushrosee::View& w = module->surface_->view();
			g.addBytes(&w.stage, sizeof(w.stage));
			for (int x : {w.sel, w.selBrain, w.selLen, w.selPos, w.cursor, w.held, w.penSemis})
				g.addInt(x);
			g.addBool(w.stepRec);
			g.addText(w.selName);
			g.addInt(module->surface_->editor.lockStep.load(std::memory_order_relaxed));
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	static Vec cellOrigin(int s) {
		int c = s % 16, r = s / 16;
		return Vec(WG::kGridX + c * WG::kCellW + (c / 4) * WG::kGroupGap, WG::kGridY + r * WG::kCellH);
	}
	static int stageAt(Vec p) {
		for (int s = 0; s < rosee::kStagesMax && s < 32; s++) {
			Vec o = cellOrigin(s);
			if (p.x >= o.x && p.x < o.x + WG::kCellW && p.y >= o.y && p.y < o.y + WG::kCellH)
				return s;
		}
		return -1;
	}
	int voice() const { return module ? module->surface_->view().sel : 0; }
	/// (28/12) The card of a stage (a right click): StepCard.hpp. The voice is the one shown.
	facade::StepCardHolder card;
	void stageCard(int s, bool anywhere = false) {
		if (module)
			card.toggle(this, s, [this](int at, facade::StepCardSpec& c) { return stageCardOf(at, c); }, anywhere);
	}
	bool stageCardOf(int s, facade::StepCardSpec& c) {
		using namespace pushrosee;
		Rosee* m = module;
		if (!m || s < 0 || s >= rosee::kStagesMax)
			return false;
		const View& w = m->surface_->view();
		const View::StageView x = w.stage[s];
		const int v = w.sel;
		const std::string name = x.on && !x.tie ? roseeNote(x.semis) : std::string("--");
		c.note = x.on && !x.tie;
		c.title = string::f("STAGE %d   %s", s + 1, c.note ? name.c_str() : x.tie ? "tie" : "rest");
		c.arrows("Note", name, [=](int d) { roseeAsk(m, PO_DEGREE, v, s, d); });
		c.arrows("Octave", "", [=](int d) { roseeAsk(m, PO_OCTAVE, v, s, d); });
		c.bar("Velocity", 1, 127, 100, x.vel, facade::stepNumber, [=](int a) { roseeAsk(m, PO_VEL, v, s, a); });
		c.bar("Probability", 0, 100, 100, x.prob, facade::stepPercent, [=](int a) { roseeAsk(m, PO_PROB, v, s, a); });
		c.bar("Length", 1, 16, 1, x.dur, [](int a) { return string::f(a > 1 ? "%d units" : "%d unit", a); }, [=](int a) { roseeAsk(m, PO_LENGTH, v, s, a); });
		c.bar("Repeats", 1, 4, 1, x.ratchet, facade::stepTimes, [=](int a) { roseeAsk(m, PO_RATCH, v, s, a); });
		c.key("ACCENT", c.note && x.vel >= 120, [=]() { roseeAsk(m, PO_ACCENT, v, s); });
		c.key("SLIDE", c.note && !x.strike, [=]() { roseeAsk(m, PO_SLIDE, v, s); });
		c.key("TIE", x.on && x.tie, [=]() { roseeAsk(m, PO_TIE, v, s); });
		c.key("REST", !x.on, [=]() { roseeAsk(m, PO_REST, v, s); });
		c.fx = [=](ui::Menu* menu) {
			core::EditorLink* link = &m->surface_->editor;
			facade::stepLevelMenu(menu, "Reverb on this stage", link, s, kEditSendA + v);
			facade::stepLevelMenu(menu, "Echo on this stage", link, s, kEditSendB + v);
			facade::stepInsertMenu(menu, link, &m->surface_->ins, s, 0, v);
			facade::stepOnlyMenu(menu, link, s, v);
		};
		c.more = [this, s]() { stageMenu(s); };
		return true;
	}
	void onHover(const HoverEvent& e) override {
		hover = stageAt(e.pos);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hover = -1;
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !module)
			return;
		int s = stageAt(e.pos);
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			if (s >= 0)
				stageCard(s);
			else
				roseeVoiceMenu(module, voice());  // the line of the voice
			e.consume(this);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || s < 0)
			return;
		int mods = e.mods & RACK_MOD_MASK;
		// (souris) Alt on a note: dragged, its velocity (+ Shift: its probability); let go at once, the last stage.
		const pushrosee::View::StageView& x = module->surface_->view().stage[s];
		if (copy.press(mods, s, e.pos, x.on))
			return e.consume(this);
		if (x.on && !x.tie && drag.press(mods, s, voice(), x.vel, x.prob))
			return e.consume(this);
		uint8_t op = (mods & GLFW_MOD_ALT) ? pushrosee::PO_LAST : (mods & GLFW_MOD_SHIFT) ? pushrosee::PO_SOFT : pushrosee::PO_TAP;
		roseeAsk(module, op, voice(), s);
		card.follow(s);
		e.consume(this);
	}
	facade::StepDrag drag;
	facade::StepCopy copy;  // (28/12) Ctrl + drag; "Copy this stage", then Ctrl + click
	int copyVoice = -1;
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.move(e.mouseDelta.y))
			roseeAsk(module, drag.what == facade::StepDrag::VEL ? pushrosee::PO_VEL : pushrosee::PO_PROB, drag.track, drag.step, drag.now, drag.seq());
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(e.mouseDelta.div(getAbsoluteZoom()), [this](Vec p) { return stageAt(p); });
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.release())
			roseeAsk(module, pushrosee::PO_LAST, drag.track, drag.step);
		int a, b;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			if (const facade::StepCopy::End end = copy.release(a, b)) {
				if (end == facade::StepCopy::COPY)
					roseeAsk(module, pushrosee::PO_COPY, voice(), a, b);
				else
					roseeAsk(module, (copy.mods & GLFW_MOD_SHIFT) ? pushrosee::PO_SOFT : pushrosee::PO_TAP, voice(), b);
			}
		OpaqueWidget::onDragEnd(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		int s = stageAt(e.pos);
		if (s < 0 || !module || e.scrollDelta.y == 0.f)
			return;
		const int notch = core::stepNotch(this, voice() * 64 + s, module->surface_->view().stage[s].on, e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		bool shift = modShift(APP->window->getMods());
		roseeAsk(module, shift ? pushrosee::PO_OCTAVE : pushrosee::PO_DEGREE, voice(), s, notch);
		e.consume(this);
	}

	/// What holding the stage reaches on the Push, and the gestures around it.
	void stageMenu(int s) {
		using namespace pushrosee;
		Rosee* m = module;
		const View& w = m->surface_->view();
		const View::StageView x = w.stage[s];
		int v = w.sel, len = w.selLen, size = std::max(1, w.scaleSize), brain = w.selBrain;
		bool note = x.on && !x.tie;
		int octave = theory::floorDiv(x.degree, size), deg = theory::floorMod(x.degree, size);
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Stage %d - voice %d: %s", s + 1, v + 1, note ? roseeNote(x.semis).c_str() : x.tie ? "tie" : "rest")));
		// (2026-10-26) Its locks in the editor of the panel: the yellow band, a
		// control turned = its lock on this stage, right click = unlock.
		{
			core::EditorLink* link = &m->surface_->editor;
			bool editing = link->lockStep.load() == s;
			menu->addChild(createMenuItem(editing ? "Settings of this stage only: done" : "Settings of this stage only", editing ? "" : "then turn a knob", [=]() {
				link->panelElement.store(v);
				link->lockStep.store(editing ? -1 : s);
			}));
		}
		menu->addChild(new ui::MenuSeparator);
		if (brain != rosee::B_STEPS)
			menu->addChild(createMenuLabel(string::f("(the voice plays %s: an edit makes it STEPS)", rosee::kBrainNames[brain])));
		menu->addChild(createCheckMenuItem("Note", "click", [=]() { return note; }, [=]() { roseeAsk(m, PO_TAP, v, s); }));
		menu->addChild(createMenuItem("Clear the stage", "Delete + stage", [=]() { roseeAsk(m, PO_CLEAR, v, s); }));
		menu->addChild(createMenuItem("Last stage here", string::f("Alt + click (now %d)", len), [=]() { roseeAsk(m, PO_LAST, v, s); }));
		menu->addChild(new ui::MenuSeparator);
		// (28/12) The notes by their names, those of the octave the stage is in; the degree in small.
		int semi[theory::kMaxScaleSize];
		std::copy(w.degreeSemi, w.degreeSemi + theory::kMaxScaleSize, semi);
		menu->addChild(createSubmenuItem("Note", note ? roseeNote(x.semis) : "", [=](ui::Menu* sub) {
			for (int d = 0; d < size && d < theory::kMaxScaleSize; d++)
				sub->addChild(createCheckMenuItem(roseeNote(semi[d] + 12 * octave), facade::degreeText(d), [=]() { return note && deg == d; },
				                                  [=]() { roseeAsk(m, PO_NOTE, v, s, octave * size + d); }));
		}));
		menu->addChild(createSubmenuItem("Octave", note ? string::f("%+d", octave) : "", [=](ui::Menu* sub) {
			for (int o = -3; o <= 4; o++) {
				int d = o * size + deg;
				if (d < -24 || d > 36)
					continue;
				sub->addChild(createCheckMenuItem(roseeNote(semi[deg % theory::kMaxScaleSize] + 12 * o), string::f("%+d", o), [=]() { return note && octave == o; },
				                                  [=]() { roseeAsk(m, PO_NOTE, v, s, d); }));
			}
		}));
		menu->addChild(createSubmenuItem("Velocity", string::f("%d", x.vel), [=](ui::Menu* sub) {
			for (int x2 : {20, 40, 64, 80, 90, 100, 110, 127})
				sub->addChild(createCheckMenuItem(string::f("%d", x2), x2 == kSoftVelocity ? "Shift + click" : "", [=]() { return note && x.vel == x2; },
				                                  [=]() { roseeAsk(m, PO_VEL, v, s, x2); }));
		}));
		menu->addChild(createCheckMenuItem("Accent (127)", "Accent + stage", [=]() { return note && x.vel >= 120; }, [=]() { roseeAsk(m, PO_ACCENT, v, s); }));
		menu->addChild(createSubmenuItem("Probability", string::f("%d %%", x.prob), [=](ui::Menu* sub) {
			for (int p : {100, 90, 75, 66, 50, 33, 25, 10, 0})
				sub->addChild(createCheckMenuItem(string::f("%d %%", p), "", [=]() { return x.prob == p; }, [=]() { roseeAsk(m, PO_PROB, v, s, p); }));
		}));
		menu->addChild(createSubmenuItem("Ratchet", string::f("x%d", x.ratchet), [=](ui::Menu* sub) {
			for (int r = 1; r <= 4; r++)
				sub->addChild(createCheckMenuItem(string::f("x%d", r), "", [=]() { return x.ratchet == r; }, [=]() { roseeAsk(m, PO_RATCH, v, s, r); }));
		}));
		menu->addChild(createSubmenuItem("Length (units of the brain)", string::f("%d", x.dur), [=](ui::Menu* sub) {
			for (int d : {1, 2, 3, 4, 6, 8, 12, 16})
				sub->addChild(createCheckMenuItem(string::f("%d", d), "", [=]() { return x.dur == d; }, [=]() { roseeAsk(m, PO_LENGTH, v, s, d); }));
		}));
		menu->addChild(createCheckMenuItem("Slide (the pitch moves, no new strike)", "", [=]() { return note && !x.strike; }, [=]() { roseeAsk(m, PO_SLIDE, v, s); }));
		menu->addChild(createCheckMenuItem("Tie (the note before goes on)", "TIE", [=]() { return x.on && x.tie; }, [=]() { roseeAsk(m, PO_TIE, v, s); }));
		menu->addChild(createCheckMenuItem("Rest", "REST", [=]() { return !x.on; }, [=]() { roseeAsk(m, PO_REST, v, s); }));
		if (s + 1 < rosee::kStagesMax)
			menu->addChild(createSubmenuItem("Tie on up to stage", "stage held + stage", [=](ui::Menu* sub) {
				for (int t = s + 1; t < std::max(len, s + 2) && t < rosee::kStagesMax; t++)
					sub->addChild(createMenuItem(string::f("%d", t + 1), "", [=]() { roseeAsk(m, PO_TIE_TO, v, s, t); }));
			}));
		menu->addChild(createMenuItem("Copy this stage", facade::kCopyKeys, [=]() { copy.held = s, facade::sayCopied(s); }));
		menu->addChild(createSubmenuItem("Copy to stage", "Duplicate + stage + stage", [=](ui::Menu* sub) {
			for (int t = 0; t < std::max(len, 1); t++)
				if (t != s)
					sub->addChild(createMenuItem(string::f("%d", t + 1), "", [=]() { roseeAsk(m, PO_COPY, v, s, t); }));
		}));
		menu->addChild(createSubmenuItem("MOD (timbre offset)", string::f("%+d", x.mod), [=](ui::Menu* sub) {
			for (int d : {-64, -48, -32, -16, -8, 0, 8, 16, 32, 48, 63})
				sub->addChild(createCheckMenuItem(string::f("%+d", d), "", [=]() { return x.mod == d; }, [=]() { roseeAsk(m, PO_MOD, v, s, d); }));
		}));
		menu->addChild(createMenuLabel("Condition, micro-timing: none on ROSEE (PROB, the Grid)"));
		// The locks: those it has (a click = off), a new one by tab and control.
		menu->addChild(new ui::MenuSeparator);
		int locks = 0;
		for (int k = 0; k < rosee::kStageLocks; k++)
			locks += x.lockId[k] >= 0;
		if (locks == 0)
			menu->addChild(createMenuLabel("No lock (Push: hold the stage + an encoder of a tab)"));
		else {
			menu->addChild(createMenuLabel(string::f("Locks (%d / %d): click = off", locks, rosee::kStageLocks)));
			for (int k = 0; k < rosee::kStageLocks; k++) {
				int id = x.lockId[k];
				if (rosee::pseudoLock(id)) {  // (lot 1512, verrous) RATCH / VEL, their condition
					std::string t = string::f("%s %s%d %s", id == rosee::kLockRatch ? "RATCH" : "VEL", id == rosee::kLockRatch ? "x" : "",
					                          static_cast<int>(x.lockVal[k]), x.lockCond[k] ? core::trigCondName(x.lockCond[k]) : "always");
					menu->addChild(createMenuItem(t, "off", [=]() { roseeAsk(m, PO_LOCK_OFF, v, s, id); }));
					continue;
				}
				if (id < 0 || id >= rosee::kLockIds)  // (ULTIME) + the source, SEND A / B
					continue;
				std::string t = string::f("%s %s", rosee::lockDef(id).name, roseeLockValue(id, x.lockPlayed[k]).c_str());
				if (x.lockVal[k] > 255) t += string::f(" %+.0f%%", (core::unpackStep(x.lockVal[k]) - 3.f) * 100.f);
				menu->addChild(createMenuItem(t, "off", [=]() { roseeAsk(m, PO_LOCK_OFF, v, s, id); }));
			}
			menu->addChild(createMenuItem("Every lock off", "", [=]() { roseeAsk(m, PO_LOCK_OFF, v, s, -1); }));
		}
		menu->addChild(createSubmenuItem("Lock a control here", "", [=](ui::Menu* sub) {
			for (int pg = DP_CERVEAU; pg <= DP_PAS; pg++) {
				int ids[push::kEncoders], n = 0;
				for (int enc = 0; enc < push::kEncoders; enc++) {
					int slot = kPageSlots[pg][enc];
					int p = slot >= kBrainSlot ? kBrainParams[brain][clampi(slot - kBrainSlot, 0, 5)] : slot >= 0 && slot < kG ? slot : -1;
					if (p >= 0)
						ids[n++] = p;
				}
				if (n == 0)
					continue;
				sub->addChild(createSubmenuItem(kPageNames[pg], "", [=](ui::Menu* sub2) {
					for (int i = 0; i < n; i++) {
						int p = ids[i];
						sub2->addChild(createSubmenuItem(rosee::kVoiceParams[p].name, "", [=](ui::Menu* sub3) {
							const rosee::ParamDef& d = rosee::kVoiceParams[p];
							int steps = static_cast<int>(d.max - d.min);
							if (rosee::stepped(d) && steps <= 16) {
								for (int k = 0; k <= steps; k++) {
									float u = steps > 0 ? static_cast<float>(k) / steps : 0.f;
									sub3->addChild(createMenuItem(roseeLockValue(p, u), "", [=]() { roseeAsk(m, PO_LOCK, v, s, p, static_cast<int>(std::lround(u * 1000.f))); }));
								}
							}
							else
								for (int pc : {0, 10, 25, 33, 50, 66, 75, 90, 100})
									sub3->addChild(createMenuItem(roseeLockValue(p, pc / 100.f), string::f("%d %%", pc), [=]() { roseeAsk(m, PO_LOCK, v, s, p, pc * 10); }));
						}));
					}
				}));
			}
		}));
	}

	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushrosee::View& w = module ? module->surface_->view() : roseeDemo();
		int v = w.sel;
		bool steps = w.selBrain == rosee::B_STEPS;
		int lockStep = module ? module->surface_->editor.lockStep.load(std::memory_order_relaxed) : -1;
		// --- the first line: the voice big in its colour, its brain, its length; the stage under the mouse at the right.
		const float ty = 16.f;
		std::string title = string::f("V%d  %s", v + 1, w.selName);
		text(vg, WG::kGridX, ty + 1.f, title.c_str(), kFontBig, hueOf(v), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		float nx = WG::kGridX + width(vg, title.c_str(), kFontBig, 0.6f) + 10.f;
		std::string sub = steps ? string::f("STEPS  \xC2\xB7  %d STAGES", w.selLen) : string::f("PLAYS %s  \xC2\xB7  A CLICK = STEPS", rosee::kBrainNames[w.selBrain]);
		text(vg, nx, ty + 1.5f, sub.c_str(), kFontScreen, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
		const float rx = box.size.x - 14.f - facade::kPatternButtonW - 8.f;  // the button PATTERN at the right end
		if (hover >= 0) {
			const pushrosee::View::StageView& x = w.stage[hover];
			std::string info;
			if (x.on && !x.tie) {
				info = string::f("STAGE %d  \xC2\xB7  %s  \xC2\xB7  VEL %d", hover + 1, roseeNote(x.semis).c_str(), x.vel);
				if (x.prob < 100)
					info += string::f("  \xC2\xB7  %d %%", x.prob);
				if (x.ratchet > 1)
					info += string::f("  \xC2\xB7  \xC3\x97%d", x.ratchet);
				if (x.dur > 1)
					info += string::f("  \xC2\xB7  %d U", x.dur);
				if (x.mod)
					info += string::f("  \xC2\xB7  MOD %+d", x.mod);
				if (!x.strike)
					info += "  \xC2\xB7  SLIDE";
			}
			else
				info = string::f("STAGE %d  \xC2\xB7  %s%s", hover + 1, x.on ? "TIE" : "REST", hover >= w.selLen ? "  (PAST THE LENGTH)" : "");
			textCut(vg, rx, ty + 1.f, info.c_str(), kFontLabel + 1.f, wResin(), rx - nx - width(vg, sub.c_str(), kFontScreen, 0.f, true) - 14.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		else {
			std::string t = string::f("PEN %s", roseeNote(w.penSemis).c_str());
			text(vg, rx, ty + 1.f, t.c_str(), kFontScreen, ink(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			if (w.stepRec) {
				float tw = width(vg, "STEP REC", kFontSection) + 12.f, xx = rx - width(vg, t.c_str(), kFontScreen) - 10.f - tw;
				rrect(vg, xx, ty - 7.f, tw, 15.f, 4.f, rgb(kRec));
				text(vg, xx + tw / 2.f, ty + 0.5f, "STEP REC", kFontSection, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			}
		}
		// --- the stages: discs.
		float fade = steps ? 1.f : 0.45f;
		NVGcolor hue = hueOf(v, fade);
		for (int s = 0; s < 32 && s < rosee::kStagesMax; s++) {
			const pushrosee::View::StageView& x = w.stage[s];
			Vec o = cellOrigin(s);
			float cx = o.x + WG::kCellW / 2.f, cy = o.y + 17.f;
			bool in = s < w.selLen, note = x.on && !x.tie;
			if (in && x.on && x.tie) {
				// A tie: the note before goes on through it.
				float x0 = o.x - (s % 4 == 0 ? WG::kGroupGap : 0.f) - 2.f;
				rrect(vg, x0, cy - 2.5f, cx - x0, 5.f, 2.5f, alpha(hue, 0.55f));
				disc(vg, cx, cy, 3.f, alpha(hue, 0.55f));
			}
			else if (in && note) {
				NVGcolor c = x.vel >= 120 ? mix(hue, ink(fade), 0.35f) : hue;
				c = alpha(c, facade::probFade(x.prob));
				facade::probMark(vg, o.x + WG::kCellW - 1.f, o.y + 5.f, x.prob);
				stepDisc(vg, cx, cy, WG::kDiscR, 1, x.vel / 127.f, c, false, true);
				text(vg, cx, o.y + 37.f, roseeNote(x.semis).c_str(), kFontLabel, ink(0.88f * fade), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				std::string more;
				if (x.ratchet > 1)
					more += string::f("%s\xC3\x97%d", more.empty() ? "" : " ", x.ratchet);
				if (x.dur > 1)
					more += string::f("%s%du", more.empty() ? "" : " ", x.dur);
				if (!more.empty())
					text(vg, cx, o.y + 49.f, more.c_str(), kFontSection, dim(fade), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				if (!x.strike) {  // a slide: a yellow glide from the stage before
					nvgBeginPath(vg);
					nvgMoveTo(vg, o.x - 4.f, cy - 4.f);
					nvgLineTo(vg, cx - WG::kDiscR + 1.f, cy + 2.f);
					nvgStrokeColor(vg, alpha(kSlideYellow, fade));
					nvgStrokeWidth(vg, 2.f);
					nvgLineCap(vg, NVG_ROUND);
					nvgStroke(vg);
					nvgLineCap(vg, NVG_BUTT);
				}
				bool locked = false;
				for (int k = 0; k < rosee::kStageLocks; k++)
					locked = locked || x.lockId[k] >= 0;
				if (locked)
					disc(vg, cx + WG::kDiscR * 0.8f, cy - WG::kDiscR * 0.8f, 2.2f, ink(0.95f * fade));
			}
			else
				stepDisc(vg, cx, cy, WG::kDiscR, 0, 0.f, hue, s % 4 == 0, in);
			// The stage that plays, its locks in the editor, held on the Push, the mouse, the cursor.
			if (s == lockStep)
				ring(vg, cx, cy, WG::kDiscR + 3.5f, rgb(kLock), 1.6f);
			else if (s == w.held)
				ring(vg, cx, cy, WG::kDiscR + 2.5f, rgb(kLock, 0.8f), 1.2f);
			else if (s == hover && module)
				ring(vg, cx, cy, WG::kDiscR + 2.5f, wResin(0.9f), 1.2f);
			else if (s == w.cursor && in)
				ring(vg, cx, cy, WG::kDiscR + 2.5f, ink(0.3f), 1.f);
			if (s == w.selPos)
				ring(vg, cx, cy, WG::kDiscR + 1.2f, ink(0.95f), 1.5f);
		}
		if (drag.on(drag.step, v))
			facade::stepBubble(vg, drag, cellOrigin(drag.step).plus(Vec(WG::kCellW / 2.f, 17.f)), box.size.x, ink(), hueOf(v));
		copy.draw(vg, hueOf(v), [](int s, math::Rect& r) {
			r = math::Rect(cellOrigin(s), Vec(WG::kCellW, WG::kCellH));
			return s < 32;
		});
	}
};

// --- the keys: the climates, the row of Clip, the sequencer's actions, the pen, ENERGY -----------

struct RoseeKeys : widget::Widget {
	facade::FbCache cache{0.f};
	Rosee* module = nullptr;
	enum { T_NEW = push::kRowButtons, T_DOUBLE, T_UNDO, T_REDO, T_PEN, T_COUNT };
	void step() override {
		core::PaintSig g;
		if (module) {
			const pushrosee::View& w = module->surface_->view();
			for (int x : {w.climate, w.pending, w.sel, w.penSemis})
				g.addInt(x);
			g.addInt(static_cast<int>(w.used));
			g.addBool(w.undoable), g.addBool(w.redoable);
			g.addFloat(w.weather);
		}
		if (module && module->surface_->view().pending >= 0)  // only a climate that waits blinks
			g.addBlink(system::getTime(), 0.6);
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		Widget::step();
	}
	float lx(float x) const { return x - box.pos.x; }
	int toolAt(Vec p) const {
		if (p.y < 0.f || p.y > WG::kKeyH)
			return -1;
		for (int t = 0; t < WG::kTools; t++)
			if (p.x >= lx(WG::kToolX[t]) && p.x < lx(WG::kToolX[t]) + WG::kToolW[t])
				return t;
		return -1;
	}
	int voice() const { return module ? module->surface_->view().sel : 0; }
	void onButton(const ButtonEvent& e) override {
		int t = module ? toolAt(e.pos) : -1;
		if (t < 0 || e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) {
			Widget::onButton(e);
			return;
		}
		bool shift = modShift(e.mods);
		using namespace pushrosee;
		if (t < push::kRowButtons)
			roseeAsk(module, PO_TOOL, voice(), -1, t, 0, shift);
		else if (t == T_NEW)
			roseeAsk(module, PO_REROLL, voice(), -1, 0, 0, shift);
		else if (t == T_DOUBLE)
			roseeAsk(module, PO_DOUBLE, voice());
		else if (t == T_UNDO || t == T_REDO)
			roseeAsk(module, PO_UNDO, voice(), -1, t == T_REDO ? 1 : 0);
		else
			roseeAsk(module, PO_HEAR, voice());
		e.consume(this);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!module || toolAt(e.pos) != T_PEN || e.scrollDelta.y == 0.f) {
			Widget::onHoverScroll(e);
			return;
		}
		const int notch = core::wheelNotch(e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		roseeAsk(module, pushrosee::PO_PEN, voice(), -1, notch, 0, modShift(APP->window->getMods()));
		e.consume(this);
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushrosee::View& w = module ? module->surface_->view() : roseeDemo();
		bool blink = std::fmod(system::getTime(), 0.6) < 0.3;
		char n[16];
		for (int b = 0; b < 8; b++) {  // (patterns32) the rack's page shown: "B3"
			const int i = session::buttonPattern(b);
			bool on = i == w.climate, next = i == w.pending && blink;
			std::snprintf(n, sizeof(n), "%s", session::sceneTag(i));
			key(vg, lx(WG::kSceneX + b * WG::kScenePitch), 0.f, WG::kSceneW, WG::kKeyH, on || next, on ? wResin() : wResin(0.5f), n, kFontLabel, module && !((w.used >> i) & 1u));
		}
		static const char* const kWords[WG::kTools] = {nullptr, nullptr, "\xE2\x88\x92", "+", "REST", "TIE", "\xE2\x88\x92", "+", "NEW", "DOUBLE", "UNDO", "REDO", ""};
		for (int t = 0; t < WG::kTools; t++) {
			float x = lx(WG::kToolX[t]), kw = WG::kToolW[t];
			// PAGE < > dark: one page holds the 32 stages; UNDO / REDO dark when there is none.
			bool off = t < 2 || (module && t == T_UNDO && !w.undoable) || (module && t == T_REDO && !w.redoable);
			std::string word = kWords[t] ? kWords[t] : "";
			if (t == T_PEN)
				word = roseeNote(w.penSemis);
			key(vg, x, 0.f, kw, WG::kKeyH, false, wResin(), kWords[t] ? word.c_str() : nullptr, kFontLabel, off);
			if (t == T_PEN)
				rstroke(vg, x, 0.f, kw, WG::kKeyH, 4.f, hueOf(w.sel, 0.8f), 1.2f);
			if (!kWords[t]) {  // PAGE: a triangle
				float cx = x + kw / 2.f, cy = WG::kKeyH / 2.f, d = t == 0 ? -1.f : 1.f;
				nvgBeginPath(vg);
				nvgMoveTo(vg, cx + 4.f * d, cy);
				nvgLineTo(vg, cx - 3.f * d, cy - 4.5f);
				nvgLineTo(vg, cx - 3.f * d, cy + 4.5f);
				nvgClosePath(vg);
				nvgFillColor(vg, off ? faint() : ink());
				nvgFill(vg);
			}
		}
		// ENERGY: the weather, from dew to storm.
		float e = clamp(w.weather, 0.f, 1.f);
		float gx = lx(WG::kEnergyX), gw = WG::kEnergyW, gy = 5.f, gh = 10.f;
		rrect(vg, gx, gy, gw, gh, gh / 2.f, nvgRGBA(0, 0, 0, 130));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, gx, gy, std::max(gh, gw * e), gh, gh / 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, wResin(0.35f), mix(wResin(), ink(), 0.5f)));
		nvgFill(vg);
	}
};

// --- the editor of the panel (2026-10-26) ------------------------------------------------------
/// The buttons of the Push on ROSEE (pushrosee::PanelAction), in the bar and
/// in the tabs AMPLI, PAS, MACHINE and + CLIMAT. "the voice" = the voice the
/// editor shows (its selector, 1-8).
enum RoseeMenu { RM_COPY = 1000, RM_SOUND, RM_CLIMATE, RM_USER };
const facade::EditorButton kRoseeButtons[] = {
	// (2026-11-20, CERNES) UNDO, REDO, NEW and x2 left the bar: they are keys under
	// the stages (NEW DOUBLE UNDO REDO), and the bar's words were cut.
	{"NEW ALL", "Every voice re-rolled (Shift + New)", pushrosee::PA_NEW_ALL, facade::EB_BUTTON, -1, 0, false},
	{"CLEAR", "The sequence of the voice cleared (Delete + its button)", pushrosee::PA_CLEAR_VOICE, facade::EB_BUTTON, -1, 0, true},
	{"COPY", "The voice copied onto another (Duplicate + a button)", RM_COPY, facade::EB_MENU, -1, 0, false},
	{"MUTE", "The voice muted (Shift + its button)", pushrosee::PA_MUTE, facade::EB_TOGGLE, -1, 0, true},
	{"SOLO", "The voice alone (Solo + its button)", pushrosee::PA_SOLO, facade::EB_TOGGLE, -1, 0, true},
	{"FREEZE", "The voice frozen on its last bar (Shift + a pad of its column)", pushrosee::PA_FREEZE, facade::EB_TOGGLE, -1, 0, true},
	{"PEDAL", "Every voice frozen (pedal 1)", pushrosee::PA_PEDAL, facade::EB_TOGGLE, -1, 0, false},
	{"ACCENT", "Every strike of the pads at full velocity (Accent)", pushrosee::PA_ACCENT, facade::EB_TOGGLE, -1, 0, false},
	{"CATCH", "Catch the last bars and loop them / release (Record)", pushrosee::PA_CATCH, facade::EB_TOGGLE, -1, 0, false},
	{"SOUND", "A sound starting point into the voice (+ CLIMATE, Browse)", RM_SOUND, facade::EB_MENU, -1, 0, false},
	{"CLIMATE", "A factory climate back into its scene (Browse)", RM_CLIMATE, facade::EB_MENU, -1, 0, false},
	{"USER", "Your bank: save, load (User)", RM_USER, facade::EB_MENU, -1, 0, false},
	// AMPLI: the gestures of Track.
	{"MUTE", "The voice muted (Track: row 1)", pushrosee::PA_MUTE, facade::EB_TOGGLE, core::TAB_AMPLI, 0, true},
	{"SOLO", "The voice alone (Track: row 2)", pushrosee::PA_SOLO, facade::EB_TOGGLE, core::TAB_AMPLI, 0, true},
	{"FREEZE", "The voice frozen on its last bar", pushrosee::PA_FREEZE, facade::EB_TOGGLE, core::TAB_AMPLI, 0, true},
	// PAS: the sequence of the voice.
	{"NEW", "Another seed (New)", pushrosee::PA_NEW, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"x2", "Its stages twice (Double)", pushrosee::PA_DOUBLE, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"CLEAR", "Its sequence cleared", pushrosee::PA_CLEAR_VOICE, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"COPY", "Copied onto another voice", RM_COPY, facade::EB_MENU, core::TAB_PAS, 0, false},
	// MACHINE: Record (the catch).
	{"CATCH", "Catch the last bars (Catch: how many) / release (Record)", pushrosee::PA_CATCH, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"EXPORT", "The caught bars into every voice's Steps (Shift + Record)", pushrosee::PA_EXPORT, facade::EB_BUTTON, core::TAB_MACHINE, 0, false},
	{"FORGET", "The catch forgotten (Delete + Record)", pushrosee::PA_FORGET, facade::EB_BUTTON, core::TAB_MACHINE, 0, false},
	{"PEDAL", "Every voice frozen (pedal 1)", pushrosee::PA_PEDAL, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	// + CLIMAT: the pads of the climates, the sounds, the brains.
	{"SOUND", "A sound starting point into the voice (rows 7-6)", RM_SOUND, facade::EB_MENU, core::TAB_PLUS, 0, false},
	{"CLIMATE", "A factory climate back into its scene (Browse)", RM_CLIMATE, facade::EB_MENU, core::TAB_PLUS, 0, false},
	{"NEW", "The voice re-rolled", pushrosee::PA_NEW, facade::EB_BUTTON, core::TAB_PLUS, 0, true},
	{"NEW ALL", "Every voice re-rolled", pushrosee::PA_NEW_ALL, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
};

facade::EditorConfig roseeEditor(Rosee* module) {
	facade::EditorConfig c;
	c.elementWord = "Voice";
	pushrosee::Surface* s = module ? module->surface_.get() : nullptr;
	core::EditorLink* link = s ? &s->editor : nullptr;
	c.link = link;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushrosee::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.ins = s ? &s->ins : nullptr;
	c.insLocks = [](int page, int) { return pushrosee::panelVoiceInsert(page) ? 0 : 1 | 4 | 8; };  // (28/12) SLOT A of the machine's, all its settings
#ifdef PUSHRACK_APP  // the insert of each voice: its own two pages
	for (int v = 0; v < rosee::kVoices; v++)
		c.insOf[v] = s ? &s->vins[v] : nullptr;
	c.insOfPages = (1ull << pushrosee::panelFlat(pushrosee::DPX_VINS)) | (1ull << pushrosee::panelFlat(pushrosee::DPX_VINS2));
#endif
	for (int v = 0; v < rosee::kVoices; v++)
		c.element[v] = hueOf(v);
	// (2026-11-19, CERNES) the wood and the cream of the panel, magnified 1.5:
	// one sub-page a row, its cells as wide as the room gives.
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x262A2C);
	c.tabDim = cernes::rgb(0x3E5260);
	c.liveInk = cernes::rgb(0xB8D08A);
	c.metrics.cellW = std::floor(((WG::kEditorW - 10.f) / WG::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	// SOURCE 1/4 follows the brain of each voice: rebuilt when one changes.
	auto brainOf = [link](int v) {
		return link ? std::max(0, std::min(rosee::B_COUNT - 1, static_cast<int>(std::lround(link->shown(rosee::vp(v, rosee::V_BRAIN)))))) : 0;
	};
	// (lot14) SOURCE:ITS OWN follows the source of each voice, GateAmt its gate.
	auto shownInt = [link](int ref) { return link ? static_cast<int>(std::lround(link->shown(ref))) : 0; };
	auto gateOf = [shownInt](int v) { return shownInt(pushrosee::vxId(v, rosee::VX_DEW + rosee::DS_GATE)); };
	c.key = [brainOf, shownInt, gateOf, module]() {
		uint32_t k = 2166136261u + (module ? module->surface_->whole.count.load() : 0);
		for (int v = 0; v < rosee::kVoices; ++v)
			for (int j = 0; j < 6; ++j) k = k*131u + shownInt(pushrosee::fxRef(v,10*j));
		for (int v = 0; v < rosee::kVoices; v++)
			for (int x : {brainOf(v), shownInt(pushrosee::kEditSource + v), gateOf(v)})
				k = (k ^ static_cast<uint32_t>(x)) * 16777619u;
		return k;
	};
	c.build = [brainOf, shownInt, gateOf, link, module](core::EditorTable& t) {
		int b[rosee::kVoices], src[rosee::kVoices], gate[rosee::kVoices];
		for (int v = 0; v < rosee::kVoices; v++) {
			b[v] = brainOf(v);
			src[v] = shownInt(pushrosee::kEditSource + v);
			gate[v] = gateOf(v);
		}
		pushrosee::editorBuild(t, b, src, gate, link, module ? module->surface_->whole.count.load() : 0);
	};
	// The words of the Push (Surface::formatValue), from the values published.
	c.familyList = [](const core::EditCell& cell) {  // (familles) the source of a voice
		return cell.t.ref >= pushrosee::kEditSource && cell.t.ref < pushrosee::kEditInsDose ? rosee::kSourceTable.list() : core::families::List();
	};
	c.format = [brainOf, shownInt, module](const core::EditCell& cell, float v, char* out, size_t size) {
		int ref = cell.t.ref;
		if (ref >= 0 && ref < rosee::kGlobalBase && rosee::lyraFxOf(ref % rosee::VP_COUNT) >= 0 &&
		    shownInt(pushrosee::kEditSource + ref / rosee::VP_COUNT) == rosee::OS_LYRA) {
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(100.f * v)));
			return;
		}
		if (pushrosee::bankRef(ref) && pushrosee::vxOf(ref) == rosee::VX_BANK) {
			const int i = static_cast<int>(std::lround(v)), n = i-rosee::RECEIVED;
			std::snprintf(out,size,"%s",n < 0 ? pushrosee::Surface::rowName(i) : module && n < module->surface_->whole.count.load() ? module->surface_->whole.bank[n].name : "--");
			return;
		}
		if (ref >= pushrosee::kBankEnd && ref < pushrosee::fxRef(rosee::kVoices,0)) {
			core::editPlainText(cell,v,out,size);
			return;
		}
		if (pushrosee::Surface::chainEditText(ref, v, out, size))  // (2026-11-04) PAS 4/4 CHAIN
			return;
		if (ref >= pushrosee::kEditGen && ref < pushrosee::kEditMore)
			pushrosee::editMoreText(ref, v, out, size);
		else if (pushrosee::isShapeRef(ref))  // (29/12)
			core::shape::text((ref - pushrosee::kEditShape) % core::shape::SH_COUNT, v, out, size);
		else if (ref >= pushrosee::kEditSendC && ref < pushrosee::kEditSendsEnd)  // (lot14)
			core::editPlainText(cell, v, out, size);
		else if (pushrosee::isVxId(ref)) {  // (lot14)
			const int x = pushrosee::vxOf(ref);
			if (x == rosee::VX_GLIDE)
				std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(v)));
			else
				pushrosee::Surface::formatValue(rosee::vxDef(x), v, out, size);
		}
		else if (ref >= pushrosee::kEditStepMod)
			std::snprintf(out, size, "%+d", static_cast<int>(std::lround(v)));
		else {
			const bool own = ref >= 0 && ref < rosee::kVoices * rosee::VP_COUNT;  // (lot 2512, machines) CELLS, PARROT: their own words
			pushrosee::Surface::formatValue(own ? rosee::brainDef(brainOf(ref / rosee::VP_COUNT), ref % rosee::VP_COUNT) : pushrosee::refDef(ref), v, out, size);
		}
	};
	c.buttons = kRoseeButtons;
	c.undoIsKey = true;
	c.buttonCount = static_cast<int>(sizeof(kRoseeButtons) / sizeof(kRoseeButtons[0]));
	c.buttonMenu = [module, link](int id, ui::Menu* menu) {
		if (!link)
			return;
		int v = std::max(0, std::min(rosee::kVoices - 1, link->panelElement.load()));
		if (id == RM_COPY) {
			menu->addChild(createMenuLabel(string::f("Voice %d copied onto:", v + 1)));
			for (int to = 0; to < rosee::kVoices; to++)
				if (to != v)
					menu->addChild(createMenuItem(string::f("Voice %d", to + 1), "", [link, v, to]() { link->act(pushrosee::PA_COPY_VOICE, v | (to << 4)); }));
		}
		else if (id == RM_SOUND) {
			menu->addChild(createMenuLabel(string::f("Into voice %d:", v + 1)));
			for (int k = 0; k < rosee::S_COUNT; k++)
				menu->addChild(createMenuItem(rosee::kSoundNames[k], "", [link, v, k]() { link->act(pushrosee::PA_SOUND, v | (k << 4)); }));
		}
		else if (id == RM_CLIMATE) {
			for (int k = 0; k < rosee::kFactoryClimates; k++)  // (FINAL) + the minimal three
				menu->addChild(createMenuItem(string::f("%d  %s", k + 1, rosee::climateRecipe(k).name), "into its scene, played",
				                              [link, k]() { link->act(pushrosee::PA_FACTORY, k); }));
		}
		else if (id == RM_USER && module) {
			menu->addChild(createMenuItem("Save the climate as it plays", "User", [link]() { link->act(pushrosee::PA_USER_SAVE); }));
			int n = module->userBank_.count();
			if (n > 0)
				menu->addChild(new MenuSeparator);
			for (int i = 0; i < n; i++)
				menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
		}
	};
	return c;
}

const facade::Help kRoseeHelp = {
	"Rosée · eight living West Coast voices · drops, bubbles, blops, bells, crickets, glitches",
	"L / R to a mixer (or no cable: Core mixes it) · GATE / PITCH / POLY play any synth · TRIG strikes a voice · V/OCT gives it its pitch · Link = notes next door",
	{
		"Note: a column is a voice, its brain alive on it. Tap = it strikes (row = pitch, hit = velocity); pressure = expression "
		"(Device > MOD: busier, timbre, decay...); Shift + pad = the voice frozen on its last bar (again = free). Row above the pads: "
		"the voice (Shift = mute); In / Out = voice before / after; Shift + encoders = one control of the eight voices.",
		"Clip: the 32 stages of the voice's Steps on rows 8-5 (row 8 = 1-8), a keyboard on rows 4-1. Tap = a note, short tap = erased, "
		"hold a stage + encoders = NOTE VEL LENGTH PROB RATCH SLIDE, + a stage further = tie, Device tab + encoder = a lock. "
		"Record with the clock stopped = step record (Delete alone = a rest, Duplicate alone = a tie); on a voice of another brain = catch "
		"its last bar into stages. The row above the pads = the eight tabs of Device; LEN = Fixed Length + a stage.",
		"Track: row 1 mute, row 2 solo, rows 3-8 level of each voice. Device: SOURCE (brain: STEPS UNCERT RAIN FIREFLY, CELLS = lines of cells that breed the next, "
		"PARROT = it repeats another voice or your hand, later, lower; oscillator, body, air), FILTER, AMP, "
		"FX (sends, Duck, echo, reverb), MOD, SEQ, MACHINE (MORPH, ENERGY, RATE, Link), + CLIMATE. User = the climate into your bank.",
		"Scene buttons: the 32 climates (A1-D8: the buttons = the rack's page shown), on the next bar then a glide of MORPH bars (Shift: now; hold: store, if empty or playing; Delete: clear; Undo takes a recall back). "
		"Touch strip: ENERGY, the weather from dew to storm. Record: catch the last bars and loop them.",
		"THE PANEL (CERNES, 90 HP). Top left, the lanes: the eight voices alive under the sky of the day (night, dawn, noon at the top), "
		"the climate big and the weather in words (CAUGHT, MORPH when so). A click on a lane = that voice, right click = its brain, re-roll, double, "
		"clear, copy, catch its last bar into stages, mute, solo. Each strike opens a ring on its row, where it lands from left to right (small and "
		"pale = far): it widens and fades as the voice rings; the note is written over the scope, the level on the right edge. Drag a lane up or "
		"down = its Level, left or right = its Pan, the wheel = its Level (Shift: fine), Shift + click = mute.",
		"KINDS+PLACE (the last page of SOURCE, on the panel too): the kind of drop (BUBBLE the first one, PLOP an impact and its bubbles, GLUG a "
		"bottle, RILL a brook, LEAF rain on a leaf), of gate (292, GLOW a lamp that remembers the strikes: close together they open it more and "
		"longer, BONGO a gate that rings on the note, VCA a plain amplifier), of body (PLONK the six of before, BOWL HANDPAN BELL GONG KALIMBA CUP BAMBOO tuned on the "
		"note); Width, Scatter (each strike lands somewhere else), Distance (some fall farther: quieter, duller, more reverb), Vary (none is "
		"struck twice the same). GEN, MUTATE and ?SOUND draw them.",
		"In the middle, the 32 stages of the voice selected as discs (the bigger, the louder; its colour), each note named, under it its "
		"probability, ratchet, length; a tie a bar, a slide a yellow glide, a cream dot = locks. The first line: the voice and its brain, "
		"its length; at the right the stage under the mouse, else the pen. Click = a note (the pen's) / erased, Shift + click = soft (40) / 100, "
		"Alt + click = the last stage, " RACK_MOD_CTRL_NAME " + drag = the stage copied where it is let go, wheel = its note a degree (Shift: an octave), right click = note, octave, velocity, accent, probability, "
		"ratchet, length, slide, tie, rest, tie on to, copy to, MOD, locks. Each click is an entry of the Undo of the Push.",
		"Under them, the keys: the 32 climates (A1-D8: the buttons = the rack's page shown) (click = next bar, Shift + click = now, held = store (if empty, or it plays), right click = go, store, copy, clear), "
		"PAGE, LENGTH - + (Shift: 8), REST, TIE, OCTAVE, NEW (Shift: all), DOUBLE, UNDO, REDO, PEN (wheel = the note a click writes, click = heard), "
		"and ENERGY (the weather). Top right, the bay: MOD IN 1-4 (target under, AMOUNT under it), CV OUT 1-2. Bottom right, the voices' jacks: "
		"each voice's VOICE, GATE, PITCH under its number in its colour; POLY VEL / GATE / PITCH; IN: TRIG, V/OCT, ENERGY; MIX: L, R.",
		facade::kEditorHelp,
		"ROSEE's editor: the selector 1-8 = the voice it shows (its own: the Push's selection does not move; a click on a lane selects "
		"for the Push, the stages and the editor). SOURCE 1/4 shows the six controls of the voice's brain. The bar = NEW ALL, CLEAR, COPY, "
		"MUTE, SOLO, FREEZE (of the voice shown), PEDAL, ACCENT, CATCH, SOUND, CLIMATE, USER (save, load); AMP adds MUTE SOLO FREEZE, "
		"SEQ NEW x2 CLEAR COPY (of the voice shown; the keys NEW DOUBLE UNDO REDO under the stages act on the voice selected), MACHINE CATCH EXPORT FORGET PEDAL, + CLIMATE SOUND CLIMATE NEW. The climates under the stages: click = next "
		"bar, Shift + click = now, held = store (if empty, or it plays), right click = go, store, copy, clear. A stage's locks: right click on the stage > Locks, "
		"then turn in the editor.",
		facade::kModHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
		"ROSEE's insert: PRE = on the dry voices (the echo and the reverb take the voices as they are, in parallel); POST = at the "
		"output, after them. Each climate (scene) keeps its insert; the voice outputs stay dry.",
		"VOICE 1-8: a cable in a voice's own output takes that voice out of the mix (L / R, what Core hears, the echo and the reverb).",
		"(lot 0312) CHAOS, the last SOURCE of a voice (after EXT): an attractor on the voice's note. Its controls: Chaos (Timbre: a cycle "
		".. the full band), Attract (Ratio: ROSSLER, CHUA, LOGISTIC by thirds), Lock (Mod Indx: free .. on the note), Smooth (Symmetry). "
		"GEN DARKPSY draws it (once NOISE); ?SOUND can draw it, never EXT.",
		"(lot 2412) RESONA, the last SOURCE of a voice: a resonator struck at each strike (Mutable Rings). Bright (Timbre), Model (Ratio: MODAL, "
		"SYMPA, STRING, FM by quarters), Breath (Mod Indx: blown between the strikes), Struct (Symmetry: harmonic .. metal, the strings apart), "
		"Damping (Order: how long it rings). GEN draws it in the bells, the ambients, the forest; ?SOUND too.",
		"V/OCT (next to TRIG): channel n = the pitch of voice n at each of its strikes, whoever strikes it (its brain, TRIG, a pad); a mono "
		"cable = voice 1, a channel absent = that voice keeps its brain's note. The brain still decides when, how hard, how long. Right "
		"click on the module: V/OCT replaces the note (the default: 0 V = C4) or transposes it (added to the brain's note, 1 V = an "
		"octave: follow a bass, a chord). A voice that follows it: its lane says V/OCT (V/OCT+), the Push's line 4 ends its name with "
		"'~', the header says VOCT for the voice edited. No cable: nothing changes.",
		"ROSEE's jacks: a target is a voice (3:DECAY) or the voice chosen (*:DECAY, it follows the selection) or the machine's; "
		"CV OUT: ENERGY (the weather), MORPH (a climate gliding), GATE, PITCH, VEL, DENSITY of the voice chosen, DAY.",
	},
	true,
};

#ifdef PUSHRACK_APP
struct RoseeWidget : ModuleWidget, appcore::Does {
	/// (app) What its page draws and no setting says: the climate that plays, the word of the weather, the sound each voice started
	/// from, what follows the V/OCT jack.
	std::string pageState(const pushrosee::View& w) {
		std::string s = "{\"n\":" + std::to_string(w.climate + 1) + ",\"cl\":" + appcore::quoted(w.climateName) + ",\"w\":" + appcore::quoted(w.word) + ",\"so\":[";
		for (int v = 0; v < rosee::kVoices; v++)
			s += string::f("%s%d", v ? "," : "", w.v[v].sound);
		s += "],\"vo\":[";
		for (int v = 0; v < rosee::kVoices; v++)
			s += string::f("%s%d", v ? "," : "", static_cast<int>(w.v[v].vOct));
		return s + "]}";
	}
	/// (app) What moves in its lanes, as RoseeLanes draws it: the time of the day, each voice by its brain, its last strike. A height
	/// is a row (0 the lowest, 7 the highest), in hundredths; `h` the rows struck now, a bit each.
	std::string pageLive(const pushrosee::View& w) {
		std::string s = string::f("{\"d\":%d,\"v\":[", w.dayOn ? static_cast<int>(200.f * w.day) : -1);
		for (int v = 0; v < rosee::kVoices; v++) {
			const pushrosee::View::V& o = w.v[v];
			s += string::f("%s{\"c\":%d", v ? "," : "", o.brain);
			switch (o.brain) {
				case rosee::B_STEPS: s += string::f(",\"p\":%d", o.pos); break;
				case rosee::B_UNCERT:
				case rosee::B_CELLS:
				case rosee::B_PARROT: s += string::f(",\"b\":%d,\"z\":%d", static_cast<int>(o.bits), o.nbits); break;
				case rosee::B_RAIN: {
					s += string::f(",\"l\":%d,\"y\":[", static_cast<int>(o.leaves));
					bool one = false;
					for (int i = 0; i < rosee::RainBrain::kDrops; i++)
						if (o.dropOn[i]) {
							s += string::f("%s%d", one ? "," : "", static_cast<int>(100.f * o.dropY[i]));
							one = true;
						}
					s += "]";
					if (o.splashRow >= 0 && o.splashAge < 0.4f)
						s += string::f(",\"s\":[%d,%d]", o.splashRow, static_cast<int>(250.f * o.splashAge));
					break;
				}
				default:
					s += ",\"f\":[";
					for (int i = 0; i < o.flies && i < rosee::FireflyBrain::kFlies; i++)
						s += string::f("%s[%d,%d]", i ? "," : "", o.flyRow[i], static_cast<int>(100.f * o.flyGlow[i]));
					s += "]";
					break;
			}
			int struck = 0;
			for (int r = 0; r < 8; r++)
				if (o.flash[r] > 0.25f)
					struck |= 1 << r;
			if (struck)
				s += string::f(",\"h\":%d", struck);
			if (o.struck && o.ring > 0.f)
				s += string::f(",\"g\":%d,\"x\":%d,\"a\":%d,\"r\":%d,\"n\":", static_cast<int>(100.f * o.ring), static_cast<int>(100.f * o.place), static_cast<int>(100.f * o.away), o.row)
				     + appcore::quoted(roseeNote(o.semis).c_str());
			s += "}";
		}
		return s + "]}";
	}
	/// (app) A factory climate by its name into the scene `n`, played. For its page: "state", "live", and what the Push does to the
	/// voice `n`: "seed", "seeds" (every voice), "double", "copy" (onto the next one), "caught" (its last bar into its stages),
	/// "clear", "sound" (`n` = the voice + 16 times the sound).
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		Rosee* m = dynamic_cast<Rosee*>(module);
		if (!m)
			return false;
		auto is = [&](const char* q) { return std::strcmp(verb, q) == 0; };
		if (is("state") || is("live")) {
			const pushrosee::View w = m->surface_->view();  // a copy: the audio thread publishes thirty times a second
			said = is("state") ? pageState(w) : pageLive(w);
			return true;
		}
		const int v = clamp(n & 15, 0, rosee::kVoices - 1);
		if (is("seed") || is("seeds")) {
			roseeAsk(m, pushrosee::PO_REROLL, v, -1, 0, 0, is("seeds"));
			said = is("seeds") ? "EVERY VOICE HAS ANOTHER SEED" : string::f("VOICE %d HAS ANOTHER SEED", v + 1);
			return true;
		}
		if (is("double")) {
			roseeAsk(m, pushrosee::PO_DOUBLE, v);
			return true;
		}
		if (is("copy"))
			return m->surface_->editor.act(pushrosee::PA_COPY_VOICE, v | ((v + 1) % rosee::kVoices) << 4);
		if (is("caught")) {
			if (m->surface_->view().v[v].brain == rosee::B_STEPS) {
				said = string::f("VOICE %d ALREADY PLAYS ITS STEPS", v + 1);
				return false;
			}
			roseeAsk(m, pushrosee::PO_CATCH_VOICE, v);
			return true;
		}
		if (is("clear")) {
			roseeAsk(m, pushrosee::PO_CLEAR_VOICE, v);
			return true;
		}
		if (is("sound"))
			return (n >> 4) >= 0 && (n >> 4) < rosee::S_COUNT && m->surface_->editor.act(pushrosee::PA_SOUND, v | (n >> 4) << 4);
		if (!is("climate"))
			return false;
		for (int k = 0; k < rosee::kFactoryClimates; k++)
			if (appcore::Spots::same(rosee::climateRecipe(k).name, word))
				return m->surface_->editor.act(pushrosee::PA_FACTORY, k | (n + 1) << 8);
		said = std::string("No climate named ") + word;
		return false;
	}
#else
struct RoseeWidget : ModuleWidget {
#endif
	bool roomMade = false;  // look::makeRoom, once
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(roseeId());
		return c;
	}
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		// (v1-rosee) The voices' inserts get their Space Echo and the house's Big
		// here when chosen (the machine's: its label, InsertLabel).
		if (Rosee* m = dynamic_cast<Rosee*>(module))
			for (core::Insert& vi : m->surface_->vins)
				vi.serviceUi();
		ModuleWidget::step();
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}

	RoseeWidget(Rosee* module) {
		setModule(module);
		// The size first: nothing is placed before it.
		box.size = Vec(WG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { roseePaint(vg); });
		look::addTag(this, module, Vec(WG::kW - cernes::kMargin - 250.f, 10.f), 250.f);
		facade::InsertLabel* il = facade::addInsert(this, module ? &module->surface_->ins : nullptr, Vec(WG::kW - cernes::kMargin - 250.f - 90.f, 18.f), cernes::ink(), 150.f);
		il->prefix = "INSERT";

		RoseeLanes* lanes = new RoseeLanes;
		lanes->module = module;
		lanes->box.pos = Vec(WG::kLanesX, WG::kRow1Y);
		lanes->box.size = Vec(WG::kLanesW, WG::kRow1H);
		addChild(lanes);
		for (int v = 0; v < rosee::kVoices; v++)  // (souris)
			facade::addMuteSolo(this, Vec(WG::kLanesX + WG::kLaneX0 + v * WG::kLaneW + 3.f, WG::kRow1Y + WG::kMsY), Vec(WG::kLaneW - 6.f, WG::kMsH), "voice", v + 1, [module, v]() {
				const pushrosee::View::V& o = module->surface_->view().v[v];
				return (o.muted ? facade::MuteSolo::MS_MUTED : 0) | (o.solo ? facade::MuteSolo::MS_SOLO : 0)
				       | (o.muteWaits ? facade::MuteSolo::MS_MUTE_WAITS : 0) | (o.soloWaits ? facade::MuteSolo::MS_SOLO_WAITS : 0);
			}, [module, v](bool solo) { roseeAsk(module, solo ? pushrosee::PO_SOLO : pushrosee::PO_MUTE, v); });
		RoseeSteps* steps = new RoseeSteps;
		steps->module = module;
		steps->box.pos = Vec(WG::kStepX, WG::kRow1Y);
		steps->box.size = Vec(WG::kStepW, WG::kRow1H);
		addChild(steps);
		facade::addPatternButton(this, Vec(WG::kStepX + WG::kStepW - 14.f - facade::kPatternButtonW, WG::kRow1Y + 9.f), cernes::ink(), wResin());
		RoseeKeys* keys = new RoseeKeys;
		keys->module = module;
		keys->box.pos = Vec(WG::kSceneX, WG::kKeysY);
		keys->box.size = Vec(WG::kW - 2.f * cernes::kMargin, WG::kKeyH + 2.f);
		addChild(keys);
		// The climates' clicks (facades/Editor.hpp), over their keys.
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(WG::kSceneX, WG::kKeysY), Vec(8 * WG::kScenePitch, WG::kKeyH), 0.f,
		                        WG::kScenePitch);
		look::addEditor(this, roseeEditor(module), Vec(WG::kEditorX + 5.f, WG::kEditorY + 4.f), Vec(WG::kEditorW - 10.f, WG::kEditorH - 8.f), WG::kEditorZoom);

		// The bay: MOD IN 1-4 (target under, AMOUNT under it), CV OUT 1-2.
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushrosee::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(WG::bayCol(i), WG::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Rosee::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, WG::kBayLabelY));
			look::addKnob(this, Vec(c.x, WG::kBayTrimY), Rosee::MODAMT_PARAM + i, cernes::kKnobTrim, wResin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(WG::bayCol(4 + o), WG::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Rosee::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, WG::kBayLabelY));
		}
		// The voices: OUT, GATE, PITCH under each number, the rings in its colour.
		for (int v = 0; v < rosee::kVoices; v++) {
			float x = WG::voiceX(v);
			look::addJack(this, Vec(x, WG::kJackRowY[0]), Rosee::VOICE_OUTPUT + v, true, hueOf(v));
			look::addJack(this, Vec(x, WG::kJackRowY[1]), Rosee::GATE_OUTPUT + v, true, hueOf(v));
			look::addJack(this, Vec(x, WG::kJackRowY[2]), Rosee::PITCH_OUTPUT + v, true, hueOf(v));
		}
		look::addJack(this, Vec(WG::kPolyX, WG::kJackRowY[0]), Rosee::POLY_VEL_OUTPUT, true);
		look::addJack(this, Vec(WG::kPolyX, WG::kJackRowY[1]), Rosee::POLY_GATE_OUTPUT, true);
		look::addJack(this, Vec(WG::kPolyX, WG::kJackRowY[2]), Rosee::POLY_PITCH_OUTPUT, true);
		look::addJack(this, Vec(WG::kInX, WG::kJackRowY[0]), Rosee::TRIG_INPUT, false);
		look::addJack(this, Vec(WG::kInX, WG::kJackRowY[1]), Rosee::VOCT_INPUT, false);
		look::addJack(this, Vec(WG::kInX, WG::kJackRowY[2]), Rosee::ENERGY_INPUT, false);
		look::addJack(this, Vec(WG::kMixX, WG::kJackRowY[0]), Rosee::LEFT_OUTPUT, true);
		look::addJack(this, Vec(WG::kMixX, WG::kJackRowY[1]), Rosee::RIGHT_OUTPUT, true);
		look::addJack(this, Vec(WG::kMixX, WG::kJackRowY[2]), Rosee::EXT_INPUT, false);  // (v1-rosee) under R: the input of EXT
	}

	void appendContextMenu(ui::Menu* menu) override {
		Rosee* m = dynamic_cast<Rosee*>(module);
		if (!m)
			return;
		facade::appendMenu(menu, m, kRoseeHelp);
		facade::addLiveMenu(menu, &m->surface_->liveSet, &pushrosee::modTable(), m);
		// The editor: follow the tab and the voice the Push shows (saved with the patch).
		core::EditorLink* link = &m->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
#ifdef PUSHRACK_APP
		menu->addChild(createSubmenuItem("Your keys", "", [link](ui::Menu* sub) {  // (29/12) the key ACCENT of the panel, for the page
			sub->addChild(createCheckMenuItem("Every strike at full force", "", [link]() { return link->actionState(pushrosee::PA_ACCENT) == 1; }, [link]() { link->act(pushrosee::PA_ACCENT); }));
		}));
#endif
		// The V/OCT jack (2026-10-26): what it does to a voice it reaches (saved with the patch).
		pushrosee::Surface* s = m->surface_.get();
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuLabel("V/OCT jack (channel n = voice n, a mono cable = voice 1)"));
		menu->addChild(createCheckMenuItem("V/OCT: replaces the note", "0 V = C4", [s]() { return s->vOctMode == pushrosee::VO_REPLACE; },
		                                   [s]() { s->vOctMode = pushrosee::VO_REPLACE; }));
		menu->addChild(createCheckMenuItem("V/OCT: transposes the note", "1 V = an octave", [s]() { return s->vOctMode == pushrosee::VO_TRANSPOSE; },
		                                   [s]() { s->vOctMode = pushrosee::VO_TRANSPOSE; }));
		// (v1-rosee) Where each voice whose source is EXT takes its sound (the Push:
		// SOURCE SON, ModRatio's encoder; SON+ From).
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createSubmenuItem("EXT: where each voice takes its sound", "", [s](ui::Menu* sub) {
			for (int v = 0; v < rosee::kVoices; v++) {
				char n[16];
				s->extFromName(s->extFromHand(v), n, sizeof(n));
				std::string right = std::string(s->st.src[v] == rosee::OS_EXT ? "EXT < " : "") + n;
				sub->addChild(createSubmenuItem(string::f("Voice %d", v + 1), right, [s, v](ui::Menu* m2) {
					for (int p = 0; p < rosee::EF_COUNT; p++) {
						char pn[16];
						s->extFromName(p, pn, sizeof(pn));
						if (p >= rosee::EF_SLOT1 && p != rosee::EF_SPORE && !s->slotName[p - rosee::EF_SLOT1][0])
							continue;  // an empty slot of the Push
						m2->addChild(createCheckMenuItem(pn, "", [s, v, p]() { return s->extFromHand(v) == p; },
						                                 [s, v, p]() { s->st.vx[v].own[rosee::OS_EXT][0] = p == rosee::EF_AUTO ? -1.f : rosee::extFromValue(p); }));
					}
				}));
			}
		}));
		// (v1-rosee) The insert of each voice (the Push: FX V INSERT), with the mouse.
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createSubmenuItem("Voice inserts", "", [s](ui::Menu* sub) {
			for (int v = 0; v < rosee::kVoices; v++) {
				core::Insert* vi = &s->vins[v];
				int f = vi->shownFx.load(std::memory_order_relaxed);
				std::string right = f > core::IFX_NONE && f < core::IFX_COUNT ? core::insertSpec(f).name : "--";
				sub->addChild(createSubmenuItem(string::f("Voice %d", v + 1), right, [vi](ui::Menu* m2) { facade::insertMenu(m2, vi); }));
			}
		}));
	}
};

}  // namespace
