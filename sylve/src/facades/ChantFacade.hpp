#pragma once
// The panel of Push Chant (instruments/Chant.cpp includes this file after the
// module).
//
// (2026-11-19, CERNES phase 2) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a plum-dark wood, rose resin, birds in the title band, the
// brand disc with three rings. 80 HP (68 before). The layout, thought again
// around what one hears and touches:
//
//   PLAYS         (the title band) who plays CHANT's notes: a click = the machines of
//                 the rack, a box each
//   the song      (top left) the phrase as a flowing line, pitch over time, its
//                 notes as beads (the melody in the resin, the counter-melody
//                 blue), the playhead; the chord of the moment big (gold, the
//                 harmony's colour) and the phrase (P1, mode, length, grid);
//                 the harmony guide (one octave from the root: the chord gold,
//                 the mood blue, the note that sounds cream); the eight
//                 TRANSFORMS as keys (on the bar; Shift + SEQ + = SEQ -; on the
//                 span only when one is chosen)
//   the steps     (top right) the 64 steps of the phrase that plays as discs
//                 (size = velocity), each note named, a long note a bar, only
//                 the rows the length needs (2 to 4); the first line: the
//                 phrase, the page, the cursor, or the step under the mouse.
//                 The mouse (the gestures of RACINE and FORET): click = a note /
//                 erased, drag = it lasts up to there, Shift + click = soft,
//                 Alt + click = last step, wheel = pitch, right click = the
//                 menu of the step; Ctrl + click a step and another = a span.
//   the keys      the eight phrases (scenes: click = next bar, Shift = now,
//                 right click = store, copy, clear, chain) and ENERGY; the row
//                 of Clip (PAGE, LENGTH, REST, TIE, OCTAVE), PEN, PHRASE, GRID
//   the bay       (bottom left) MOD IN 1-4 with their AMOUNT, CV OUT 1-2, KEYS
//                 IN (V/OCT, GATE: play CHANT without the Push); MELODY V/OCT
//                 GATE VEL PRESS EXPR, COUNTER V/OCT GATE, CLOCK, END
//   the editor    (bottom right, magnified 1.5) everything the Push sets
//
// Every edit is asked (chant::PanelEdit, a queue) and done on the audio
// thread, with the Undo of CHANT. The row CONTINUE KEEP AGAIN GEN QUANTIZE
// DOUBLE UNDO REDO of before is the editor's (its bar, + STYLE). The ids of
// the params and jacks did not change.
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "NoteNames.hpp"
#include "PatternButton.hpp"
#include "StepCopy.hpp"
#include "StepDrag.hpp"
#include "Look.hpp"
#include "StepCard.hpp"
#include "NoteWays.hpp"
#include "../core/cernes/ChantGeom.hpp"

#include <osdialog.h>

#include <cstdio>

namespace chantpanel {

namespace CG = cernes::chantGeom;

inline const cernes::Identity& chantId() { return cernes::identity(cernes::kIdChant); }
inline NVGcolor resin(float a = 1.f) { return cernes::rgb(chantId().resin, a); }
// The harmony's colours (the Push's pads): the chord gold, the mood blue.
const NVGcolor kGold = nvgRGB(0xF2, 0xB2, 0x3A);
const NVGcolor kGoldPale = nvgRGB(0xF8, 0xD8, 0x86);
const NVGcolor kBlue = nvgRGB(0x5C, 0xB8, 0xF0);
const NVGcolor kAltered = nvgRGB(0xE0, 0x60, 0x48);  // a note outside the mood
const float kWidth = CG::kW;

// --- the motif of the band: birds ------------------------------------------------------------

/// A bird in flight: two wings, a body; `s` its span, `flap` how high the wings.
inline void bird(NVGcontext* vg, float x, float y, float s, float flap, NVGcolor c) {
	nvgBeginPath(vg);
	nvgMoveTo(vg, x - s, y - flap * s * 0.5f);
	nvgQuadTo(vg, x - s * 0.45f, y - s * (0.25f + flap * 0.4f), x, y);
	nvgQuadTo(vg, x + s * 0.45f, y - s * (0.25f + flap * 0.4f), x + s, y - flap * s * 0.5f);
	nvgStrokeColor(vg, c);
	nvgStrokeWidth(vg, 1.4f);
	nvgLineCap(vg, NVG_ROUND);
	nvgStroke(vg);
	cernes::disc(vg, x, y + 0.6f, 1.1f, c);
}
/// CHANT's motif: a line of song (a wire, a staff) the birds sit on, and a
/// flock rising off it, smaller as they go away.
inline void chantMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	cernes::Rand r(0xC4A7u);
	NVGcolor c = cernes::rgb(id.resin, 0.16f);
	// The wire, a long gentle sag.
	float wy = h - 9.f;
	nvgBeginPath(vg);
	nvgMoveTo(vg, x0, wy - 3.f);
	nvgQuadTo(vg, (x0 + x1) / 2.f, wy + 4.f, x1, wy - 3.f);
	nvgStrokeColor(vg, cernes::rgb(id.resin, 0.10f));
	nvgStrokeWidth(vg, 1.f);
	nvgStroke(vg);
	// Birds sitting on it.
	for (float x = x0 + r.in(20.f, 60.f); x < x1 - 20.f; x += r.in(90.f, 170.f)) {
		float t = (x - x0) / std::max(1.f, x1 - x0);
		float y = wy - 3.f + 7.f * 4.f * t * (1.f - t) * 0.5f;
		nvgBeginPath(vg);
		nvgEllipse(vg, x, y - 3.f, 2.6f, 3.2f);
		nvgFillColor(vg, c);
		nvgFill(vg);
		cernes::disc(vg, x + 1.f, y - 7.f, 1.8f, c);
	}
	// A flock rising, in a loose V.
	for (int k = 0; k < 3; k++) {
		float fx = x0 + (x1 - x0) * (0.18f + 0.3f * k) + r.in(-20.f, 20.f), fy = r.in(9.f, 16.f);
		int n = 3 + k % 2;
		for (int i = 0; i < n; i++)
			bird(vg, fx + i * r.in(10.f, 15.f), fy + (i % 2 ? -4.f : 3.f) + r.in(-2.f, 2.f), r.in(3.5f, 6.f), r.in(0.f, 1.f), c);
	}
	nvgLineCap(vg, NVG_BUTT);
}

// --- the plate (once) ------------------------------------------------------------------------

inline void paintPlate(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = chantId();
	plate(vg, kWidth, kPanelH, id);
	header(vg, kWidth, id, "the melody  \xC2\xB7  phrase, counter, bass", -1.f, chantMotif);
	well(vg, CG::kSongX, CG::kSongY, CG::kSongW, CG::kSongH, 7.f);
	well(vg, CG::kStepX, CG::kStepY, CG::kStepW, CG::kStepH, 7.f);
	well(vg, CG::kEditorX, CG::kEditorY, CG::kEditorW, CG::kEditorH, 7.f);
	// The words under the keys.
	const float ly = CG::kKeyLabelY;
	sectionCentered(vg, CG::kSceneX, CG::kSceneX + 7 * CG::kScenePitch + CG::kSceneW, ly, "PHRASES");
	text(vg, CG::kEnergyX, ly, "ENERGY", kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	auto under = [&](int a, int b, const char* w) {
		text(vg, (CG::kToolX[a] + CG::kToolX[b] + CG::kToolW[b]) / 2.f, ly, w, kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	};
	under(0, 1, "PAGE");
	under(2, 3, "LENGTH");
	under(6, 7, "OCTAVE");
	under(8, 8, "PEN");
	under(9, 9, "PHRASE");
	under(10, 10, "GRID");
	// The bay.
	zone(vg, CG::kBayX, CG::kRow3Y, CG::kBayW, kBottom - CG::kRow3Y, 7.f, 0.03f);
	sectionCentered(vg, CG::modX(0) - 22.f, CG::modX(3) + CG::kTrimDX + 14.f, CG::kBayTitleY, "MOD IN");
	sectionCentered(vg, CG::kCvX[0] - 20.f, CG::kCvX[1] + 20.f, CG::kBayTitleY, "CV OUT", resin(0.9f));
	sectionCentered(vg, CG::kKeysInX[0] - 20.f, CG::kKeysInX[1] + 16.f, CG::kBayTitleY, "KEYS IN");
	char n[8];
	for (int i = 0; i < 4; i++) {
		std::snprintf(n, sizeof(n), "%d", i + 1);
		text(vg, CG::modX(i) - 19.f, CG::kBayJackY - 9.f, n, kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int o = 0; o < 2; o++) {
		std::snprintf(n, sizeof(n), "%d", o + 1);
		text(vg, CG::kCvX[o] - 19.f, CG::kBayJackY - 9.f, n, kFontSection, resin(0.9f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	text(vg, CG::kKeysInX[0], CG::kBayTargetY, "V/OCT", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, CG::kKeysInX[1], CG::kBayTargetY, "GATE", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	sectionCentered(vg, CG::kOutX[0] - 20.f, CG::kOutX[4] + 20.f, CG::kOutTitleY, "MELODY", resin(0.9f));
	sectionCentered(vg, CG::kOutX[5] - 20.f, CG::kOutX[6] + 20.f, CG::kOutTitleY, "COUNTER", kBlue);
	sectionCentered(vg, CG::kOutX[7] - 20.f, CG::kOutX[8] + 20.f, CG::kOutTitleY, "TIME", resin(0.9f));
	static const char* const outs[9] = {"V/OCT", "GATE", "VEL", "PRESS", "EXPR", "V/OCT", "GATE", "CLOCK", "END"};
	for (int i = 0; i < 9; i++)
		text(vg, CG::kOutX[i], CG::kOutLabelY, outs[i], kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	// (2026-12-10) TRIG IN: GEN, MUTATE (Shift + New, New; + STYLE 2/2 AUTO, Trig).
	sectionCentered(vg, CG::kTrigInX[0] - 20.f, CG::kTrigInX[1] + 16.f, CG::kOutTitleY, "TRIG IN");
	text(vg, CG::kTrigInX[0], CG::kOutLabelY, "GEN", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, CG::kTrigInX[1], CG::kOutLabelY, "MUTATE", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	hline(vg, CG::kBayX + 12.f, CG::kBayX + CG::kBayW - 12.f, CG::kOutTitleY - 11.f, ink(0.06f));
	vline(vg, (CG::modX(3) + CG::kTrimDX + CG::kCvX[0]) / 2.f, CG::kBayTitleY + 8.f, CG::kBayTargetY + 6.f, ink(0.08f));
	vline(vg, (CG::kCvX[1] + CG::kKeysInX[0]) / 2.f, CG::kBayTitleY + 8.f, CG::kBayTargetY + 6.f, ink(0.08f));
}

// --- the mouse: edits asked of the audio thread (chant::PanelEdit) ------------------------------

/// One edit into the queue; the audio thread does it (Chant::processAudio ->
/// Core::panelEdit), with its entry of the Undo.
inline void ask(Chant* m, uint8_t op, int step = -1, int a = 0, int b = 0) {
	if (!m)
		return;
	chant::PanelEdit e;
	e.op = op;
	e.step = static_cast<int8_t>(step);
	e.a = static_cast<int16_t>(a);
	e.b = static_cast<int16_t>(b);
	m->core_.panelEdits.push(e);
}

/// A right click on a scene cell: what its button does with the Push's buttons.
inline void sceneMenu(Chant* m, int s) {
	const chant::View& v = m->view();
	ui::Menu* menu = createMenu();
	std::string name = v.names[s][0] ? std::string(v.names[s]) : ((v.used >> s) & 1 ? "" : "empty");
	menu->addChild(createMenuLabel(string::f("Scene %s %s", session::sceneTag(s), name.c_str())));
	menu->addChild(createMenuItem(s == v.slot && v.playing ? "Stop / play it (it plays)" : "Play it on the next bar", "click", [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_NEXT); }));
	menu->addChild(createMenuItem("Play it now", "Shift + click", [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_NOW); }));
	menu->addChild(createMenuItem(s == v.slot ? "Store what plays here" : string::f("Store what plays (scene %s) here", session::sceneTag(v.slot)), "hold, if empty",
	                              [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_HOLD); }));
	if (s != v.slot)  // (2026-12-01) the only command that writes over a filled scene says so
		menu->addChild(createMenuItem("Replace it with what plays", "Undo brings it back", [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_STORE); }));
	if (s != v.slot)
		menu->addChild(createMenuItem(string::f("Copy scene %s here", session::sceneTag(v.slot)), "Duplicate + button", [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_COPY); }));
	menu->addChild(createMenuItem("Clear it (phrase and settings)", "Delete + button", [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_CLEAR); }));
	menu->addChild(createCheckMenuItem("In the chain", "+ STYLE, row 7", [=]() { return ((m->view().chain >> s) & 1) != 0; }, [=]() { ask(m, chant::PO_CHAIN, -1, s); }));
	// (2026-11-04) The chain of the scenes (core/SceneChain.hpp): on the Push,
	// hold this scene + tap the other one.
	menu->addChild(createSubmenuItem("Chain to...", "hold + tap", [=](ui::Menu* sub) {
		int now = m->core_.editor.chainShown(s);
		sub->addChild(createCheckMenuItem("No chain", "", [=]() { return now < 0; }, [=]() { ask(m, chant::PO_SCENE, -1, s, chant::SO_CHAIN); }));
		for (int t = 0; t < chant::kSlots; t++)
			if (t != s)
				sub->addChild(createCheckMenuItem(string::f("Scene %s", session::sceneTag(t)), "", [=]() { return now == t; }, [=]() {
					if (now != t)
						ask(m, chant::PO_SCENE, t, s, chant::SO_CHAIN);
				}));
	}));
	menu->addChild(new ui::MenuSeparator);
	patternmenu::append(menu, m, s);
}

/// "Eb5": semitones from C4 (C4 = 0), flats where the mood has them.
inline std::string noteText(int semis) { return facade::pitchText(semis); }
/// A setting of CHANT as text (its switch's name, a number, a percentage).
inline std::string settingText(int id, float v) {
	const chant::ParamSpec& s = chant::kSpec[id];
	if (s.kind == core::DEV_SWITCH && s.steps) {
		int k = static_cast<int>(std::lround(v - s.min));
		std::string all = s.steps;
		size_t at = 0;
		for (int i = 0; i < k && at != std::string::npos; i++) {
			at = all.find('|', at);
			if (at != std::string::npos)
				at++;
		}
		if (at == std::string::npos)
			return string::f("%d", k);
		size_t bar = all.find('|', at);
		return all.substr(at, bar == std::string::npos ? std::string::npos : bar - at);
	}
	if (s.snap)
		return string::f(s.min < 0.f ? "%+d" : "%d", static_cast<int>(std::lround(v)));
	if (s.kind == core::DEV_PERCENT)
		return string::f("%d%%", static_cast<int>(std::lround(100.f * (v - s.min) / (s.max - s.min))));
	return string::f("%.2f", v);
}
/// The pitch of degree `d` (alteration `c`) as the phrase plays it (transposition, octave).
inline int degreePitch(const chant::View& v, int d, int c = 0) { return v.key.pitch(d + v.transpose, c) + 12 * v.octave; }
inline int floorDiv7(int d) { return d >= 0 ? d / 7 : -((-d + 6) / 7); }

/// The demo of the module browser: the first factory phrase, a chord.
inline chant::View demoView() {
	chant::View demo;
	demo.ph = chant::factoryPhrase(0);
	demo.playStep = 6;
	demo.chordMask = 0x091;
	demo.scaleMask = 0xAB5;
	std::snprintf(demo.chord, sizeof(demo.chord), "I Basic");
	std::snprintf(demo.last, sizeof(demo.last), "VARY");
	demo.used = 0x07;
	demo.energy = 0.7f;
	demo.playing = true;
	demo.running = true;
	for (int i = 0; i < demo.ph.count; i++)
		demo.notePitch[i] = demo.key.pitch(demo.ph.n[i].degree, demo.ph.n[i].chroma);
	for (int s = 0; s < demo.ph.length && s < chant::kMaxSteps; s++)
		demo.ctrDegree[s] = (s / 4) % 2 ? -2 : 0;
	return demo;
}

// --- the steps: the 64 steps of the phrase that plays, as on the Push -------------------------

/// The step screen: the steps as discs (four rows of sixteen at most; a page
/// of the Push = two rows). The mouse does what the Push does: click = a note /
/// erased, drag a note to a step further = it lasts up to there, Shift + click
/// = soft, Alt + click = the last step, wheel = its pitch (Shift: an octave),
/// right click = the menu of the step, Ctrl + click = a span.
#ifdef PUSHRACK_APP
struct Seq : widget::OpaqueWidget, appcore::StepMenu {
	void appStepMenu(int st) override { stepCard(st, true); }
#else
struct Seq : widget::OpaqueWidget {
#endif
	facade::FbCache cache{0.f};
	Chant* module = nullptr;
	int hover = -1;
	int downStep = -1, dragTo = -1;
	bool downWasNote = false;
	facade::StepCopy copy;  // (28/12) Ctrl + Shift + drag (Ctrl alone is the span); "Copy this step", then Ctrl + Shift + click
	// The span (2026-10-27): Ctrl + click a step, Ctrl + click / drag to
	// another; the transforms act on it. -1 = none (the whole phrase).
	int spanA = -1, spanB = -1;
	bool spanDrag = false;
	int rows = 2;
	// (lot 1212, longueurs) The grid shows 64 steps of the 128: the half where the
	// Push's page of 32 is. The steps keep their numbers (cellOrigin takes it off).
	int base = 0;
	bool spanHas(int s) const { return spanA >= 0 && s >= (spanA < spanB ? spanA : spanB) && s <= (spanA < spanB ? spanB : spanA); }
	const chant::View* view() const { return module ? &module->view() : nullptr; }

	void step() override {
		{
			const int pg = module ? module->view().page : 0;
			base = clamp((pg / 2) * 64, 0, chant::kMaxSteps - 64);
			const int len = module ? module->view().ph.length : 16;
			rows = CG::gridRows(clamp(len - base, 1, 64));
		}
		core::PaintSig g;
		g.addInt(hover), g.addInt(downStep), g.addInt(dragTo), g.addBool(downWasNote), g.addInt(rows), g.addInt(base);
		g.addInt(spanA), g.addInt(spanB), g.addBool(spanDrag), g.addInt(drag.sign()), g.addInt(copy.sign()), g.addInt(module ? module->core_.rate() : 0), g.addInt(core::meter::ticksPerBar());
		if (module) {
			const chant::View& v = module->view();
			g.addBytes(&v, sizeof(v));
			g.addInt(module->core_.editor.lockStep.load(std::memory_order_relaxed));
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::OpaqueWidget::step();
	}
	Vec cellOrigin(int i) const {
		i -= base;
		int row = i / 16, col = i % 16;
		return Vec(CG::kGridX + col * CG::kCellW + (col / 4) * CG::kGroupGap, CG::kGridY + row * CG::cellH(rows));
	}
	Vec discAt(int i) const {
		Vec o = cellOrigin(i);
		float ch = CG::cellH(rows), r = CG::discR(rows);
		if (CG::stacked(rows))
			return Vec(o.x + CG::kCellW / 2.f, o.y + ch / 2.f - 6.f);
		return Vec(o.x + 4.f + r, o.y + ch / 2.f);
	}
	int stepAt(Vec p) const {
		for (int i = base; i < base + 16 * rows && i < chant::kMaxSteps; i++) {
			Vec o = cellOrigin(i);
			if (p.x >= o.x && p.x < o.x + CG::kCellW && p.y >= o.y && p.y < o.y + CG::cellH(rows))
				return i;
		}
		return -1;
	}

	void onHover(const HoverEvent& e) override {
		hover = stepAt(e.pos);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hover = -1;
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		int arg = module ? stepAt(e.pos) : -1;
		bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		if (arg < 0 || e.action != GLFW_PRESS || (e.button != GLFW_MOUSE_BUTTON_LEFT && !right)) {
			OpaqueWidget::onButton(e);
			return;
		}
		Chant* m = module;
		int mods = e.mods & RACK_MOD_MASK;
		bool shift = (mods & GLFW_MOD_SHIFT) != 0;
		if (!right)
			card.follow(arg);
		if (right)
			stepCard(arg);
		else if (mods == RACK_MOD_CTRL) {
			// The span: a first step, then another (or a drag) = from one to the other.
			// A Ctrl + click inside the span lets it go.
			if (spanA < 0)
				spanA = spanB = arg;
			else if (spanHas(arg))
				spanA = spanB = -1;
			else
				spanB = arg;
			spanDrag = spanA >= 0;
		}
		else if (copy.press(mods, arg, e.pos, view()->ph.find(arg) >= 0, true)) {
		}
		else if (mods & GLFW_MOD_ALT) {
			// (souris) On a note: dragged, its velocity (+ Shift: its probability); let go at once, the last step.
			const int i = view()->ph.find(arg);
			if (i < 0 || !drag.press(mods, arg, -1, view()->ph.n[i].vel, view()->ph.n[i].prob))
				ask(m, chant::PO_LAST, arg);
		}
		else if (shift)
			ask(m, chant::PO_SOFT, arg);
		else {
			// As a pad: an empty step is written at the press; a note is
			// erased when let go there, or lasts up to the step it is
			// dragged to (a step held + a step further). A span is let go.
			spanA = spanB = -1;
			downWasNote = view()->ph.find(arg) >= 0;
			downStep = dragTo = arg;
			if (!downWasNote)
				ask(m, chant::PO_WRITE, arg);
		}
		e.consume(this);
	}
	void onDragHover(const DragHoverEvent& e) override {
		if (e.origin == this && spanDrag) {
			int st = stepAt(e.pos);
			if (st >= 0)
				spanB = st;
		}
		if (e.origin == this && downStep >= 0) {
			int st = stepAt(e.pos);
			if (st >= 0)
				dragTo = st;
		}
		OpaqueWidget::onDragHover(e);
	}
	facade::StepDrag drag;
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.move(e.mouseDelta.y))
			ask(module, drag.what == facade::StepDrag::VEL ? chant::PO_VEL : chant::PO_PROB, drag.step, drag.now, drag.seq());
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(e.mouseDelta.div(getAbsoluteZoom()), [this](Vec p) { return stepAt(p); });
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.release())
			ask(module, chant::PO_LAST, drag.step);
		int a, b;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			if (const facade::StepCopy::End end = copy.release(a, b))
				ask(module, end == facade::StepCopy::COPY ? chant::PO_COPY : chant::PO_SOFT, b, end == facade::StepCopy::COPY ? a : 0);
		if (downStep >= 0 && module) {
			if (dragTo > downStep)
				ask(module, chant::PO_TIE_TO, downStep, dragTo);
			else if (dragTo == downStep && downWasNote)
				ask(module, chant::PO_ERASE, downStep);
		}
		downStep = dragTo = -1;
		spanDrag = false;
		OpaqueWidget::onDragEnd(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		int arg = module ? stepAt(e.pos) : -1;
		if (e.scrollDelta.y == 0.f || arg < 0) {
			OpaqueWidget::onHoverScroll(e);
			return;
		}
		const int notch = core::stepNotch(this, arg, view()->ph.find(arg) >= 0, e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		bool shift = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
		ask(module, chant::PO_PITCH, arg, notch, shift ? 1 : 0);
		e.consume(this);
	}

	// --- the menus ------------------------------------------------------------------------------
	/// The degrees of the octave of `degree`, each with its pitch (a submenu):
	/// the note of step `at`, or the pen.
	void noteItems(ui::Menu* sub, int at, int degree, int chroma, bool has, bool pen) {
		Chant* m = module;
		const chant::View& v = *view();
		int base = 7 * floorDiv7(degree);
		for (int d = base; d < base + 7; d++) {
			sub->addChild(createCheckMenuItem(noteText(degreePitch(v, d)), facade::degreeText(theory::floorMod(d, 7)), [=]() { return has && degree == d && chroma == 0; },
			                                  [=]() { ask(m, pen ? chant::PO_PEN : chant::PO_NOTE, at, d, 0); }));
		}
	}
	/// (28/12) The card of a step (a right click): StepCard.hpp.
	facade::StepCardHolder card;
	void stepCard(int st, bool anywhere = false) {
		if (module)
			card.toggle(this, st, [this](int at, facade::StepCardSpec& c) { return stepCardOf(at, c); }, anywhere);
	}
	bool stepCardOf(int st, facade::StepCardSpec& c) {
		Chant* m = module;
		if (!m || st < 0 || st >= chant::kMaxSteps)
			return false;
		const chant::View& v = *view();
		const chant::Phrase& ph = v.ph;
		const int i = ph.find(st);
		const chant::Note n = i >= 0 ? ph.n[i] : v.pen;
		const std::string name = i >= 0 ? noteText(v.notePitch[i]) : "--";
		const int ticks = ph.stepTicks(), micro = ticks > 0 ? static_cast<int>(std::lround(24.f * n.micro / static_cast<float>(ticks))) : 0;
		c.note = i >= 0;
		c.title = string::f("STEP %d   %s", st + 1, i >= 0 ? name.c_str() : ph.covering(st) >= 0 ? "held" : "empty");
		c.arrows("Note", name, [=](int d) { ask(m, chant::PO_PITCH, st, d, 0); });
		c.arrows("Octave", "", [=](int d) { ask(m, chant::PO_PITCH, st, d, 1); });
		c.bar("Velocity", 1, 127, 100, n.vel, facade::stepNumber, [=](int x) { ask(m, chant::PO_VEL, st, x); });
		c.bar("Probability", 0, 100, 100, n.prob, facade::stepPercent, [=](int x) { ask(m, chant::PO_PROB, st, x); });
		c.bar("Length", 1, 32, 1, n.len, [](int x) { return string::f(x > 1 ? "%d steps" : "%d step", x); }, [=](int x) { ask(m, chant::PO_LENGTH, st, x); });
		c.bar("Repeats", 1, chant::kMaxRatchet, 1, n.ratch, facade::stepTimes, [=](int x) { ask(m, chant::PO_RATCH, st, x); });
		c.bar("Timing", -12, 12, 0, micro, facade::stepMicro, [=](int x) { ask(m, chant::PO_MICRO, st, x); });
		c.key("ACCENT", c.note && n.vel >= 127, [=]() { ask(m, chant::PO_ACCENT, st); });
		c.key("SLIDE", c.note && n.slide != 0, [=]() { ask(m, chant::PO_SLIDE, st); });
		const bool has = c.note;
		c.key(has ? "CLEAR" : "WRITE", false, [=]() { ask(m, has ? chant::PO_CLEAR : chant::PO_WRITE, st); });
		c.more = [this, st]() { stepMenu(st); };
		return true;
	}
	void stepMenu(int st) {
		Chant* m = module;
		const chant::View& v = *view();
		const chant::Phrase& ph = v.ph;
		int i = ph.find(st);
		bool has = i >= 0;
		chant::Note n = has ? ph.n[i] : v.pen;
		int tail = has ? -1 : ph.covering(st);
		std::string title = has ? string::f("Step %d: %s", st + 1, noteText(v.notePitch[i]).c_str())
		                  : tail >= 0 ? string::f("Step %d: the tail of step %d", st + 1, ph.n[tail].start + 1)
		                  : st >= ph.length ? string::f("Step %d: past the end (%d steps)", st + 1, ph.length)
		                                    : string::f("Step %d: empty", st + 1);
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(title));
		if (has) {
			core::EditorLink* link = &m->core_.editor;
			bool editing = link->lockStep.load() == st;
			menu->addChild(createMenuItem(editing ? "Settings of this step only: done" : "Settings of this step only", editing ? "" : "then turn a knob", [=]() { link->lockStep.store(editing ? -1 : st); }));
			menu->addChild(new ui::MenuSeparator);
		}
		Seq* self = this;
		int degree = n.degree, chroma = n.chroma;
		if (!has)
			menu->addChild(createMenuItem(string::f("Write the pen's note (%s)", noteText(v.penPitch).c_str()), "click", [=]() { ask(m, chant::PO_WRITE, st); }));
		menu->addChild(createSubmenuItem(has ? "Note" : "Write a note", has ? noteText(v.notePitch[i]) : "",
		                                 [=](ui::Menu* sub) { self->noteItems(sub, st, degree, chroma, has, false); }));
		if (has) {
			menu->addChild(createSubmenuItem("Octave", "Shift + wheel", [=](ui::Menu* sub) {
				int deg = theory::floorMod(degree, 7), now = floorDiv7(degree);
				for (int o = -2; o <= 3; o++)
					sub->addChild(createCheckMenuItem(noteText(degreePitch(v, deg + 7 * o, chroma)), "", [=]() { return now == o; },
					                                  [=]() { ask(m, chant::PO_NOTE, st, deg + 7 * o, chroma); }));
			}));
			menu->addChild(createSubmenuItem("Alteration (outside the mood)", chroma ? string::f("%+d", chroma) : "", [=](ui::Menu* sub) {
				for (int c = -2; c <= 2; c++)
					sub->addChild(createCheckMenuItem(c == 0 ? std::string("none") : string::f("%+d  %s", c, noteText(degreePitch(v, degree, c)).c_str()), "",
					                                  [=]() { return chroma == c; }, [=]() { ask(m, chant::PO_NOTE, st, degree, c); }));
			}));
			menu->addChild(new ui::MenuSeparator);
			menu->addChild(createSubmenuItem("Velocity", string::f("%d", n.vel), [=](ui::Menu* sub) {
				for (int x : {20, 40, 64, 80, 100, 110, 127})
					sub->addChild(createCheckMenuItem(string::f("%d", x), x == chant::kSoftVelocity ? "Shift + click" : "", [=]() { return n.vel == x; },
					                                  [=]() { ask(m, chant::PO_VEL, st, x); }));
			}));
			menu->addChild(createCheckMenuItem("Accent (127)", "Accent + step", [=]() { return n.vel >= 127; }, [=]() { ask(m, chant::PO_ACCENT, st); }));
			menu->addChild(createSubmenuItem("Length", string::f("%d step%s", n.len, n.len > 1 ? "s" : ""), [=](ui::Menu* sub) {
				sub->addChild(createMenuLabel("or drag the note to a step further"));
				for (int x : {1, 2, 3, 4, 6, 8, 12, 16, 24, 32})
					sub->addChild(createCheckMenuItem(string::f("%d", x), "", [=]() { return n.len == x; }, [=]() { ask(m, chant::PO_LENGTH, st, x); }));
			}));
			menu->addChild(createSubmenuItem("Probability", string::f("%d %%", n.prob), [=](ui::Menu* sub) {
				for (int x : {100, 90, 75, 66, 50, 33, 25, 10})
					sub->addChild(createCheckMenuItem(string::f("%d %%", x), "", [=]() { return n.prob == x; }, [=]() { ask(m, chant::PO_PROB, st, x); }));
			}));
			menu->addChild(createSubmenuItem("Condition", chant::kCondNames[n.cond < chant::C_COUNT ? n.cond : 0], [=](ui::Menu* sub) {
				for (int x = 0; x < chant::C_COUNT; x++)
					sub->addChild(createCheckMenuItem(chant::kCondNames[x], "", [=]() { return n.cond == x; }, [=]() { ask(m, chant::PO_COND, st, x); }));
			}));
			menu->addChild(createSubmenuItem("Ratchet", string::f("x%d", n.ratch), [=](ui::Menu* sub) {
				for (int x = 1; x <= chant::kMaxRatchet; x++)
					sub->addChild(createCheckMenuItem(string::f("x%d", x), "", [=]() { return n.ratch == x; }, [=]() { ask(m, chant::PO_RATCH, st, x); }));
			}));
			int stepTicks = ph.stepTicks();
			int micro = stepTicks > 0 ? static_cast<int>(std::lround(24.f * n.micro / static_cast<float>(stepTicks))) : 0;
			menu->addChild(createSubmenuItem("Micro-timing", string::f("%+d/24", micro), [=](ui::Menu* sub) {
				for (int x : {-12, -9, -6, -4, -2, 0, 2, 4, 6, 9, 12})
					sub->addChild(createCheckMenuItem(string::f("%+d/24 of a step", x), x < 0 ? "EARLY" : x > 0 ? "LATE" : "", [=]() { return micro == x; },
					                                  [=]() { ask(m, chant::PO_MICRO, st, x); }));
			}));
			menu->addChild(createCheckMenuItem("Slide (glides into the next note)", "", [=]() { return n.slide != 0; }, [=]() { ask(m, chant::PO_SLIDE, st); }));
			menu->addChild(createSubmenuItem("Ornament", chant::kOrnamentNames[n.orn < chant::OrnCount ? n.orn : 0], [=](ui::Menu* sub) {
				for (int x = 0; x < chant::OrnCount; x++)
					sub->addChild(createCheckMenuItem(chant::kOrnamentNames[x], "", [=]() { return n.orn == x; }, [=]() { ask(m, chant::PO_ORN, st, x); }));
			}));
			// The locks: the settings this note plays with (Device, a step held + an encoder).
			menu->addChild(new ui::MenuSeparator);
			int locks = n.locks.count();
			if (locks == 0)
				menu->addChild(createMenuLabel("No lock (Push: hold the step + an encoder of a tab)"));
			else {
				menu->addChild(createMenuLabel(string::f("Locks (%d / %d): click = take it off", locks, chant::Locks::kMax)));
				for (int k = 0; k < chant::Locks::kMax; k++) {
					int id = n.locks.id[k];
					if (id < 0 || id >= chant::kParams)
						continue;
					std::string text = string::f("%s %s", chant::kSpec[id].label, settingText(id, chant::Core::lockAtBase(id, n.locks.value[k], m->core_.editor.shown(id))).c_str());
					if (core::hasOffset(n.locks.value[k])) text += string::f(" %+.0f%%", (n.locks.value[k] - 3.f) * 100.f);
					menu->addChild(createMenuItem(text, "off", [=]() { ask(m, chant::PO_LOCK_OFF, st, id); }));
				}
				menu->addChild(createMenuItem("Take every lock off", "", [=]() { ask(m, chant::PO_LOCK_OFF, st, -1); }));
			}
			menu->addChild(createSubmenuItem("Lock a setting", "", [=](ui::Menu* sub) {
				for (int id = 0; id < chant::kParams; id++) {
					if (!chant::lockable(id))
						continue;
					const chant::ParamSpec& s = chant::kSpec[id];
					int k = n.locks.find(id);
					std::string now = k >= 0 ? settingText(id, chant::Core::lockAtBase(id, n.locks.value[k], m->core_.editor.shown(id))) : "";
					sub->addChild(createSubmenuItem(s.label, now, [=](ui::Menu* sub2) {
						auto item = [&](float val) {
							int b = static_cast<int>(std::lround(1000.f * (val - s.min) / (s.max - s.min)));
							std::string t = settingText(id, val);
							sub2->addChild(createCheckMenuItem(t, "", [=]() { return now == t; }, [=]() { ask(m, chant::PO_LOCK_SET, st, id, b); }));
						};
						if (s.snap)
							for (int x = static_cast<int>(s.min); x <= static_cast<int>(s.max); x++)
								item(static_cast<float>(x));
						else
							for (int x = 0; x <= 10; x++)
								item(s.min + (s.max - s.min) * x / 10.f);
					}));
				}
			}));
		}
		menu->addChild(new ui::MenuSeparator);
		if (has || tail >= 0)
			menu->addChild(createMenuItem("Clear", "Delete + step", [=]() { ask(m, chant::PO_CLEAR, st); }));
		if (has)
			menu->addChild(createMenuItem("Copy this step", "or " RACK_MOD_CTRL_NAME " + Shift + drag it", [=]() { self->copy.held = st, facade::sayCopied(st, true); }));
		int from = copy.held;
		if (from >= 0 && from != st && st < ph.length)
			menu->addChild(createMenuItem(string::f("Paste step %d here", from + 1), RACK_MOD_CTRL_NAME " + Shift + click", [=]() { ask(m, chant::PO_COPY, st, from); }));
		if (!has && st < ph.length && st > 0)
			menu->addChild(createMenuItem("The note before lasts up to here", "TIE", [=]() { ask(m, chant::PO_ROW, st, core::ROW_TIE); }));
		menu->addChild(createMenuItem("Last step here (the length)", "Alt + click", [=]() { ask(m, chant::PO_LAST, st); }));
		int page = st / core::kStepsPerPage;
		menu->addChild(createMenuItem(string::f("Page %d on the Push (steps %d-%d)", page + 1, page * 32 + 1, page * 32 + 32), "",
		                              [=]() { ask(m, chant::PO_PAGE, st, page); }));
	}
	/// The pen: the note a click writes (Push: a key of the keyboard in Clip).
	void penMenu() {
		Chant* m = module;
		const chant::View& v = *view();
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("The pen: %s (what a click writes)", noteText(v.penPitch).c_str())));
		int degree = v.pen.degree, chroma = v.pen.chroma;
		Seq* self = this;
		menu->addChild(createSubmenuItem("Degree", "wheel", [=](ui::Menu* sub) { self->noteItems(sub, -1, degree, chroma, true, true); }));
		menu->addChild(createSubmenuItem("Octave", "Shift + wheel", [=](ui::Menu* sub) {
			int deg = theory::floorMod(degree, 7), now = floorDiv7(degree);
			for (int o = -2; o <= 3; o++)
				sub->addChild(createCheckMenuItem(noteText(degreePitch(v, deg + 7 * o, chroma)), "", [=]() { return now == o; },
				                                  [=]() { ask(m, chant::PO_PEN, -1, deg + 7 * o, chroma); }));
		}));
		menu->addChild(createSubmenuItem("Alteration", chroma ? string::f("%+d", chroma) : "", [=](ui::Menu* sub) {
			for (int c = -2; c <= 2; c++)
				sub->addChild(createCheckMenuItem(c == 0 ? std::string("none") : string::f("%+d", c), "", [=]() { return chroma == c; },
				                                  [=]() { ask(m, chant::PO_PEN, -1, degree, c); }));
		}));
	}
	/// The phrase (Device > PAS): length, division, rotate, follow.
	void phraseMenu() {
		Chant* m = module;
		const chant::View& v = *view();
		const chant::Phrase& ph = v.ph;
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Phrase %s (Device > SEQ)", session::sceneTag(v.slot))));
		int len = ph.length, div = ph.div;
		const int ticks = ph.stepTicks(), rate = m->core_.rate();
		menu->addChild(createSubmenuItem("Length", string::f("%d steps = %s", len, core::barsWord(len, rate, ticks).t), [=](ui::Menu* sub) {
			sub->addChild(createMenuLabel("or Alt + click on a step, LEN - / +"));
			for (int x : {4, 8, 12, 16, 24, 32, 48, 64, 96, 128})
				sub->addChild(createCheckMenuItem(string::f("%d steps", x), core::barsWord(x, rate, ticks).t, [=]() { return len == x; }, [=]() { ask(m, chant::PO_PHRASE, -1, chant::X_LENGTH, x); }));
		}));
		menu->addChild(createSubmenuItem("Division (a step)", chant::kDivNames[div % chant::kDivisions], [=](ui::Menu* sub) {
			for (int x = 0; x < chant::kDivisions; x++)
				sub->addChild(createCheckMenuItem(chant::kDivNames[x], "", [=]() { return div == x; }, [=]() { ask(m, chant::PO_PHRASE, -1, chant::X_DIV, x); }));
		}));
		menu->addChild(createMenuItem("Rotate: a step later", "", [=]() { ask(m, chant::PO_PHRASE, -1, chant::X_ROTATE, 1); }));
		menu->addChild(createMenuItem("Rotate: a step earlier", "", [=]() { ask(m, chant::PO_PHRASE, -1, chant::X_ROTATE, -1); }));
		bool follow = v.follow;
		menu->addChild(createCheckMenuItem("The page follows the playhead", "", [=]() { return follow; },
		                                   [=]() { ask(m, chant::PO_PHRASE, -1, chant::X_FOLLOW, follow ? 0 : 1); }));
	}
	/// The grid of Quantize (Push: Quantize held + a scene button).
	void gridMenu() {
		Chant* m = module;
		const chant::View& v = *view();
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel("Quantize grid (Quantize held + scene button)"));
		int g = v.gridIndex;
		bool rq = v.recQuant;
		for (int x = 0; x < 8; x++)
			menu->addChild(createCheckMenuItem(core::kRepeatRateNames[x], g == x && rq ? "record too" : "", [=]() { return g == x; },
			                                   [=]() { ask(m, chant::PO_GRID, -1, x); }));
	}

	// --- drawing --------------------------------------------------------------------------------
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
		static const chant::View demo = demoView();
		const chant::View& v = module ? module->view() : demo;
		const chant::Phrase& ph = v.ph;
		const float W = box.size.x;
		// --- the first line: the phrase (P1 and its name), its length, the page; at the right the step under the mouse.
		const float ty = 16.f;
		std::string name = v.names[v.slot][0] ? std::string(v.names[v.slot], strnlen(v.names[v.slot], sizeof(v.names[v.slot]))) : std::string();
		std::string title = string::f("%s%s%s", session::sceneTag(v.slot), name.empty() ? "" : "  ", name.c_str());
		light(vg, CG::kGridX + 4.f, ty, v.running && v.playing, resin(), 4.f);
		text(vg, CG::kGridX + 14.f, ty + 1.f, title.c_str(), kFontBig, resin(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		float nx = CG::kGridX + 14.f + width(vg, title.c_str(), kFontBig, 0.6f) + 10.f;
		std::string sub = string::f("%d STEPS = %s  \xC2\xB7  %s  \xC2\xB7  PAGE %d%s", ph.length, core::barsWord(ph.length, module ? module->core_.rate() : core::RATE_NORMAL, ph.stepTicks()).t, chant::kDivNames[ph.div % chant::kDivisions], v.page + 1, v.follow ? " (FOLLOWS)" : "");
		text(vg, nx, ty + 1.5f, sub.c_str(), kFontScreen, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
		const float rx = W - 14.f - facade::kPatternButtonW - 8.f;  // the button PATTERN at the right end
		if (hover >= 0) {
			std::string info;
			int i = ph.find(hover);
			if (i >= 0) {
				const chant::Note& n = ph.n[i];
				int st = ph.stepTicks();
				info = string::f("STEP %d  \xC2\xB7  %s  \xC2\xB7  VEL %d  \xC2\xB7  LEN %d", hover + 1, noteText(v.notePitch[i]).c_str(), n.vel, n.len);
				if (n.prob < 100)
					info += string::f("  \xC2\xB7  %d %%", n.prob);
				if (n.cond != chant::C_ALWAYS)
					info += string::f("  \xC2\xB7  %s", chant::kCondNames[n.cond < chant::C_COUNT ? n.cond : 0]);
				if (n.ratch > 1)
					info += string::f("  \xC2\xB7  \xC3\x97%d", n.ratch);
				int micro = st > 0 ? static_cast<int>(std::lround(24.f * n.micro / st)) : 0;
				if (micro)
					info += string::f("  \xC2\xB7  %+d/24", micro);
				if (n.orn)
					info += string::f("  \xC2\xB7  %s", chant::kOrnamentNames[n.orn < chant::OrnCount ? n.orn : 0]);
				if (n.slide)
					info += "  \xC2\xB7  SLIDE";
				if (n.locks.count())
					info += string::f("  \xC2\xB7  %d LOCK%s", n.locks.count(), n.locks.count() > 1 ? "S" : "");
			}
			else
				info = string::f("STEP %d  \xC2\xB7  %s", hover + 1, hover >= ph.length ? "PAST THE END" : ph.covering(hover) >= 0 ? "THE TAIL OF A NOTE" : "EMPTY");
			textCut(vg, rx, ty + 1.f, info.c_str(), kFontLabel + 1.f, resin(), rx - nx - width(vg, sub.c_str(), kFontScreen, 0.f, true) - 16.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		else {
			std::string t = string::f("CURSOR %d", v.cursor + 1);
			text(vg, rx, ty + 1.f, t.c_str(), kFontScreen, ink(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			if (v.stepRec) {
				float tw = width(vg, "STEP REC", kFontSection) + 12.f, x = rx - width(vg, t.c_str(), kFontScreen) - 10.f - tw;
				rrect(vg, x, ty - 7.f, tw, 15.f, 4.f, rgb(kRec));
				text(vg, x + tw / 2.f, ty + 0.5f, "STEP REC", kFontSection, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			}
		}
		// Which note starts on each step, which one sounds there.
		int start[chant::kMaxSteps], cover[chant::kMaxSteps];
		for (int s = 0; s < chant::kMaxSteps; s++)
			start[s] = cover[s] = -1;
		for (int i = 0; i < ph.count; i++) {
			const chant::Note& n = ph.n[i];
			if (n.start < chant::kMaxSteps)
				start[n.start] = i;
			for (int s = n.start; s < n.start + n.len && s < chant::kMaxSteps; s++)
				cover[s] = i;
		}
		// The page of the Push: two rows here, a bracket at the left.
		if (ph.length > 32 || rows > 2) {
			const int hp = v.page % 2;  // (lot 1212) its half of the grid
			float y0 = CG::kGridY + 2 * hp * CG::cellH(rows) + 3.f;
			if (2 * hp < rows)
				rrect(vg, 4.f, y0, 2.5f, std::min(2, rows - 2 * hp) * CG::cellH(rows) - 6.f, 1.f, resin(0.6f));
		}
		const float dr = CG::discR(rows);
		const bool stack = CG::stacked(rows);
		int dragFrom = downStep >= 0 && dragTo > downStep ? downStep : -1;
		int lockStep = module ? module->core_.editor.lockStep.load(std::memory_order_relaxed) : -1;
		for (int s = base; s < base + 16 * rows && s < chant::kMaxSteps; s++) {
			Vec c = discAt(s);
			Vec o = cellOrigin(s);
			bool in = s < ph.length;
			int i = start[s];
			// The span the transforms act on: a cream frame round the cell.
			if (spanHas(s))
				rstroke(vg, o.x + 1.f, o.y + 1.f, CG::kCellW - 2.f, CG::cellH(rows) - 2.f, 4.f, ink(0.85f), 1.4f);
			if (in && i < 0 && cover[s] >= 0) {
				// The tail of a note: a bar at the disc's height.
				const chant::Note& n = ph.n[cover[s]];
				NVGcolor hue = n.chroma != 0 ? kAltered : resin();
				float x0 = o.x - (s % 4 == 0 ? CG::kGroupGap : 0.f) - 2.f;
				bool goesOn = s + 1 < ph.length && s + 1 < chant::kMaxSteps && cover[s + 1] == cover[s] && start[s + 1] < 0;
				float x1 = goesOn ? o.x + CG::kCellW + 2.f : c.x;
				rrect(vg, x0, c.y - 2.5f, x1 - x0, 5.f, 2.5f, alpha(hue, 0.5f));
				if (!goesOn)
					disc(vg, c.x, c.y, 3.f, alpha(hue, 0.5f));
			}
			else if (dragFrom >= 0 && s > dragFrom && s <= dragTo)
				rrect(vg, o.x - 2.f, c.y - 2.5f, CG::kCellW, 5.f, 2.5f, resin(0.35f));
			if (in && i >= 0) {
				const chant::Note& n = ph.n[i];
				NVGcolor hue = n.chroma != 0 ? kAltered : resin();
				if (n.vel >= 127)
					hue = mix(hue, ink(), 0.35f);
				if (v.running && v.playing && v.playStep >= n.start && v.playStep < n.start + n.len)
					hue = mix(hue, ink(), 0.45f);
				if (n.len > 1 && s + 1 < ph.length) {  // a long note: the bar starts under its disc
					float x1 = o.x + CG::kCellW + 2.f;
					rrect(vg, c.x, c.y - 2.5f, x1 - c.x, 5.f, 2.5f, alpha(n.chroma != 0 ? kAltered : resin(), 0.5f));
				}
				stepDisc(vg, c.x, c.y, dr, 1, n.vel / 127.f, alpha(hue, facade::probFade(n.prob)), false, true);
				facade::probMark(vg, o.x + CG::kCellW - 1.f, o.y + 6.f, n.prob);
				std::string nn = noteText(v.notePitch[i]);
				if (stack)
					text(vg, c.x, c.y + dr + 9.f, nn.c_str(), kFontLabel, ink(0.88f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				else
					text(vg, c.x + dr + 3.f, c.y + 0.5f, nn.c_str(), kFontSection, ink(0.88f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
				// The marks: condition (a gold dot; the probability has its number), locks (a cream dot),
				// ratchet (ticks under the disc), ornament (~), slide (a blue glide).
				if (n.cond != chant::C_ALWAYS)
					disc(vg, c.x - dr * 0.8f, c.y - dr * 0.8f, 2.2f, kGold);
				if (n.locks.count() > 0)
					disc(vg, c.x + dr * 0.8f, c.y - dr * 0.8f, 2.2f, ink(0.95f));
				for (int k = 1; k < n.ratch; k++)
					rrect(vg, c.x - 5.f + 4.f * (k - 1), c.y + dr + (stack ? 16.f : 2.f), 2.f, 3.f, 0.5f, ink(0.7f));
				if (n.orn != chant::OrnNone)
					text(vg, c.x + dr + (stack ? 2.f : 22.f), c.y + dr * 0.6f, "~", kFontSection, kGoldPale, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
				if (n.slide) {
					nvgBeginPath(vg);
					nvgMoveTo(vg, c.x + dr + 1.f, c.y + 3.f);
					nvgLineTo(vg, o.x + CG::kCellW + 2.f, c.y - 3.f);
					nvgStrokeColor(vg, kBlue);
					nvgStrokeWidth(vg, 1.8f);
					nvgLineCap(vg, NVG_ROUND);
					nvgStroke(vg);
					nvgLineCap(vg, NVG_BUTT);
				}
			}
			else if (!(in && cover[s] >= 0))
				stepDisc(vg, c.x, c.y, dr, 0, 0.f, resin(), s % 4 == 0, in);
			// The step whose locks the editor edits, held on the Push, the mouse, the cursor, the playhead.
			if (module && s == lockStep)
				ring(vg, c.x, c.y, dr + 3.5f, rgb(kLock), 1.6f);
			else if (s == v.heldStep)
				ring(vg, c.x, c.y, dr + 2.5f, ink(), 1.4f);
			else if (s == hover && module)
				ring(vg, c.x, c.y, dr + 2.5f, resin(0.9f), 1.2f);
			else if (s == v.cursor && in)
				ring(vg, c.x, c.y, dr + 2.5f, alpha(kBlue, 0.6f), 1.f);
			if (v.running && v.playing && s == v.playStep)
				ring(vg, c.x, c.y, dr + 1.2f, ink(0.95f), 1.5f);
		}
		if (drag.on(drag.step) && drag.step >= base && drag.step < base + 16 * rows)
			facade::stepBubble(vg, drag, discAt(drag.step), W, ink(), resin());
		copy.draw(vg, resin(), [this](int st, math::Rect& r) {
			r = math::Rect(cellOrigin(st), Vec(CG::kCellW, CG::cellH(rows)));
			return st >= base && st < base + 16 * rows;
		});
	}
};

// --- the song: the phrase as a line, the chord, the guide, the transforms --------------------

/// The live part of the song: drawn on the light layer, in a framebuffer
/// repainted only when the view changes. A click on a transform = that
/// transform on the bar (on the span's notes when one is chosen).
struct Song : widget::Widget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// The keys that change the melody ("THIN", "ANSWER").
	bool spot(const char* word, math::Rect& out) override {
		for (int i = 0; i < 8; i++)
			if (same(word, chant::kTransformNames[i]))
				return place(this, math::Rect(Vec(trX(i), trY(i)), Vec(CG::kTrW, CG::kTrH)), out);
		return false;
	}
#endif
	facade::FbCache cache{0.f};
	Chant* module = nullptr;
	Seq* seq = nullptr;  // the span
	void step() override {
		core::PaintSig g;
		if (module) {
			const chant::View& v = module->view();
			g.addBytes(&v, sizeof(v));
			if (v.pending >= 0)  // (corr3) it blinks only while one waits
				g.addBlink(system::getTime(), 0.5);
		}
		if (seq)
			g.addInt(seq->spanA), g.addInt(seq->spanB);
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	static float trX(int i) { return CG::kTrX + (i % 2) * CG::kTrPitchX; }
	static float trY(int i) { return CG::kTrY + (i / 2) * CG::kTrPitchY; }
	void onButton(const ButtonEvent& e) override {
		if (module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			for (int i = 0; i < 8; i++)
				if (e.pos.x >= trX(i) && e.pos.x < trX(i) + CG::kTrW && e.pos.y >= trY(i) && e.pos.y < trY(i) + CG::kTrH) {
					bool shift = (e.mods & RACK_MOD_MASK) & GLFW_MOD_SHIFT;
					int t = i == chant::TSeqUp && shift ? static_cast<int>(chant::TSeqDown) : i;
					if (seq && seq->spanA >= 0)
						ask(module, chant::PO_TRANSFORM, std::min(seq->spanA, seq->spanB), t, std::max(seq->spanA, seq->spanB));
					else
						ask(module, chant::PO_TRANSFORM, -1, t);
					e.consume(this);
					return;
				}
		}
		widget::Widget::onButton(e);
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	float stepX(const chant::Phrase& ph, float step) const { return CG::kLineX + CG::kLineW * step / static_cast<float>(ph.length > 0 ? ph.length : 16); }
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		static const chant::View demo = demoView();
		const chant::View& v = module ? module->view() : demo;
		const chant::Phrase& ph = v.ph;
		const float LX = CG::kLineX, LY = CG::kLineY, LW = CG::kLineW, LH = CG::kLineH;
		// --- the first line: the chord big (the harmony's gold), the phrase at the right.
		const float ty = 16.f;
		text(vg, LX, ty + 1.f, v.chord[0] ? v.chord : "\xE2\x88\x92", kFontBig, kGold, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		std::string info = string::f("%s  \xC2\xB7  %s", session::sceneTag(v.slot), chant::kModeNames[v.mode % 3]);
		text(vg, CG::kSongW - 14.f, ty + 1.5f, info.c_str(), kFontScreen, ink(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, 0.f, true);
		float cw = width(vg, v.chord[0] ? v.chord : "-", kFontBig, 0.6f);
		if (v.last[0]) {
			float tw = width(vg, v.last, kFontSection) + 12.f, x = LX + cw + 12.f;
			rrect(vg, x, ty - 7.f, tw, 15.f, 4.f, resin(0.85f));
			text(vg, x + tw / 2.f, ty + 0.5f, v.last, kFontSection, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		// --- the phrase line: bars and beats.
		int st = ph.stepTicks();
		int perBar = st > 0 ? 96 / st : 16;
		for (int s = 0; s <= ph.length; s++) {
			bool bar = perBar > 0 && s % perBar == 0;
			if (!bar && (perBar < 4 || s % (perBar / 4 > 0 ? perBar / 4 : 1) != 0))
				continue;
			vline(vg, stepX(ph, static_cast<float>(s)), LY, LY + LH, ink(bar ? 0.16f : 0.06f));
		}
		int lo = 0, hi = 7;
		if (ph.count > 0)
			chant::range(ph, lo, hi);
		for (int s = 0; s < chant::kMaxSteps; s++)
			if (v.ctrDegree[s] > -128) {
				lo = std::min(lo, v.ctrDegree[s]);
				hi = std::max(hi, v.ctrDegree[s]);
			}
		lo -= 1;
		hi += 1;
		auto degY = [&](float d) { return LY + LH - LH * (d - static_cast<float>(lo)) / static_cast<float>(hi - lo > 0 ? hi - lo : 1); };
		// The counter-melody: the second line, blue.
		{
			bool started = false;
			nvgBeginPath(vg);
			for (int s = 0; s < ph.length && s < chant::kMaxSteps; s++) {
				if (v.ctrDegree[s] <= -128)
					continue;
				float x = stepX(ph, s + 0.5f), y = degY(static_cast<float>(v.ctrDegree[s]));
				if (!started)
					nvgMoveTo(vg, x, y);
				else
					nvgLineTo(vg, x, y);
				started = true;
			}
			if (started) {
				nvgStrokeColor(vg, alpha(kBlue, 0.7f));
				nvgStrokeWidth(vg, 1.5f);
				nvgStroke(vg);
			}
		}
		// The melody: a flowing line through the notes, each held as a bead.
		if (ph.count > 0) {
			nvgBeginPath(vg);
			for (int i = 0; i < ph.count; i++) {
				const chant::Note& n = ph.n[i];
				float x0 = stepX(ph, n.start), x1 = stepX(ph, static_cast<float>(n.start + n.len));
				float y = degY(static_cast<float>(n.degree));
				if (i == 0)
					nvgMoveTo(vg, x0, y);
				else {
					const chant::Note& p = ph.n[i - 1];
					float px = stepX(ph, static_cast<float>(p.start + p.len)), py = degY(static_cast<float>(p.degree));
					float mx = (px + x0) * 0.5f;
					nvgBezierTo(vg, mx, py, mx, y, x0, y);
				}
				nvgLineTo(vg, x1, y);
			}
			nvgStrokeColor(vg, resin());
			nvgStrokeWidth(vg, 2.2f);
			nvgLineCap(vg, NVG_ROUND);
			nvgLineJoin(vg, NVG_ROUND);
			nvgStroke(vg);
			nvgLineCap(vg, NVG_BUTT);
			for (int i = 0; i < ph.count; i++) {
				const chant::Note& n = ph.n[i];
				float x = stepX(ph, n.start), y = degY(static_cast<float>(n.degree));
				bool now = v.playStep >= n.start && v.playStep < n.start + n.len;
				disc(vg, x, y, 2.f + 2.6f * static_cast<float>(n.vel) / 127.f, now ? ink() : n.chroma != 0 ? kAltered : mix(resin(), ink(), 0.4f));
			}
		}
		else
			text(vg, LX + LW / 2.f, LY + LH / 2.f, "an empty phrase", kFontLabel, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		if (v.playStep >= 0) {
			float x = stepX(ph, v.playStep + 0.5f);
			vline(vg, x, LY - 3.f, LY + LH + 3.f, ink(0.75f));
		}
		// --- the harmony guide: one octave from the root.
		const float kw = CG::kGuideW / 12.f;
		for (int i = 0; i < 12; i++) {
			int pc = (v.keyRoot + i) % 12;
			float x = CG::kGuideX + kw * i;
			bool chordTone = (v.chordMask >> pc) & 1, inScale = (v.scaleMask >> pc) & 1;
			bool sounding = v.melPitch > -1000 && theory::floorMod(v.melPitch, 12) == pc;
			bool ctrNow = v.ctrPitch > -1000 && theory::floorMod(v.ctrPitch, 12) == pc;
			NVGcolor c = sounding ? ink() : ctrNow ? kBlue : chordTone ? (pc == v.rootPc ? kGold : kGoldPale) : inScale ? alpha(kBlue, 0.32f) : rgb(kKey);
			bool lit = sounding || ctrNow || chordTone || inScale;
			rrect(vg, x + 1.f, CG::kGuideY, kw - 2.f, CG::kGuideH, 3.f, c);
			if (!lit)
				rstroke(vg, x + 1.f, CG::kGuideY, kw - 2.f, CG::kGuideH, 3.f, rgb(kKeyLine), 1.f);
			text(vg, x + kw / 2.f, CG::kGuideY + CG::kGuideH - 8.f, core::pitchName(pc, facade::flatsNow()), kFontSection,
			     sounding || chordTone ? rgb(0x15100B) : ctrNow ? rgb(0x15100B) : ink(inScale ? 0.85f : 0.45f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		// --- the transforms (on the bar): lit = the last one, blinking = the one waiting.
		bool blink = std::fmod(system::getTime(), 0.5) < 0.25;
		bool span = seq && seq->spanA >= 0;
		for (int i = 0; i < 8; i++) {
			bool pending = v.pending == i || (i == chant::TSeqUp && v.pending == chant::TSeqDown);
			bool last = std::strcmp(v.last, chant::kTransformNames[i]) == 0;
			key(vg, trX(i), trY(i), CG::kTrW, CG::kTrH, pending ? blink : last, pending ? kGold : resin(), chant::kTransformNames[i], kFontLabel);
		}
		if (span)
			text(vg, CG::kTrX + CG::kTrPitchX - 3.f, CG::kTrY + 4 * CG::kTrPitchY + 1.f,
			     string::f("STEPS %d-%d", std::min(seq->spanA, seq->spanB) + 1, std::max(seq->spanA, seq->spanB) + 1).c_str(), kFontSection, ink(),
			     NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
};

// --- the keys: the phrases, ENERGY, the row of Clip, the pen, the phrase, the grid -------------

struct Keys : widget::Widget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// The scenes ("A1").
	bool spot(const char* word, math::Rect& out) override {
		for (int b = 0; b < 8; b++) {
			if (same(word, session::sceneTag(session::buttonPattern(b))))
				return place(this, math::Rect(Vec(lx(CG::kSceneX + b * CG::kScenePitch), 0.f), Vec(CG::kSceneW, CG::kKeyH)), out);
		}
		return false;
	}
#endif
	facade::FbCache cache{0.f};
	Chant* module = nullptr;
	Seq* seq = nullptr;  // its menus (pen, phrase, grid)
	void step() override {
		core::PaintSig g;
		if (module) {
			const chant::View& v = module->view();
			g.addBytes(&v, sizeof(v));
			if (v.queued >= 0)
				g.addBlink(system::getTime(), 0.5);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	float lx(float x) const { return x - box.pos.x; }
	int sceneAt(Vec p) const {
		for (int b = 0; b < 8; b++) {  // (patterns32) the cells = the rack's page shown
			float x = lx(CG::kSceneX + b * CG::kScenePitch);
			if (p.x >= x && p.x < x + CG::kSceneW && p.y >= 0.f && p.y <= CG::kKeyH)
				return session::buttonPattern(b);
		}
		return -1;
	}
	int toolAt(Vec p) const {
		if (p.y < 0.f || p.y > CG::kKeyH)
			return -1;
		for (int t = 0; t < 11; t++)
			if (p.x >= lx(CG::kToolX[t]) && p.x < lx(CG::kToolX[t]) + CG::kToolW[t])
				return t;
		return -1;
	}
	void onButton(const ButtonEvent& e) override {
		if (!module || e.action != GLFW_PRESS || (e.button != GLFW_MOUSE_BUTTON_LEFT && e.button != GLFW_MOUSE_BUTTON_RIGHT)) {
			widget::Widget::onButton(e);
			return;
		}
		bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		int s = sceneAt(e.pos);
		if (s >= 0) {
			if (right)
				sceneMenu(module, s);
			else {  // (corr3) it acts on the release, as on the other panels
				sceneDown = s;
				sceneSince = system::getTime();
				sceneShift = (e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
			}
			e.consume(this);
			return;
		}
		int t = toolAt(e.pos);
		if (t >= 0) {
			bool shift = (e.mods & RACK_MOD_MASK) & GLFW_MOD_SHIFT;
			if (t < 8) {
				if (!right)
					ask(module, chant::PO_ROW, -1, t, shift ? 1 : 0);
			}
			else if (seq) {
				if (t == 8)
					seq->penMenu();
				else if (t == 9)
					seq->phraseMenu();
				else
					seq->gridMenu();
			}
			e.consume(this);
			return;
		}
		widget::Widget::onButton(e);
	}
	/// (corr3) A scene held half a second: what plays is kept there, if it is empty (EditorScenes).
	int sceneDown = -1;
	double sceneSince = 0.0;
	bool sceneShift = false;
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || sceneDown < 0)
			return;
		if (module)
			ask(module, chant::PO_SCENE, -1, sceneDown,
			    system::getTime() - sceneSince >= core::kSceneStoreSeconds ? chant::SO_HOLD : sceneShift ? chant::SO_NOW : chant::SO_NEXT);
		sceneDown = -1;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (module && toolAt(e.pos) == 8 && e.scrollDelta.y != 0.f) {
			bool shift = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
			const int d = core::wheelNotch(e.scrollDelta.y);
			if (!d)
				return e.consume(this);
			const chant::Note& pen = module->view().pen;
			ask(module, chant::PO_PEN, -1, pen.degree + (shift ? 7 * d : d), 0);
			e.consume(this);
			return;
		}
		widget::Widget::onHoverScroll(e);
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
		static const chant::View demo = demoView();
		const chant::View& v = module ? module->view() : demo;
		bool blink = std::fmod(system::getTime(), 0.5) < 0.25;
		char n[24];
		// The eight phrases: the one that plays full, the next one blinking, the chained ones ringed.
		for (int b = 0; b < 8; b++) {  // (patterns32) the rack's page shown: "B3"
			const int s = session::buttonPattern(b);
			float x = lx(CG::kSceneX + b * CG::kScenePitch);
			bool here = s == v.slot && v.playing, next = s == v.queued && blink, used = (v.used >> s) & 1;
			std::snprintf(n, sizeof(n), "%s", session::sceneTag(s));
			key(vg, x, 0.f, CG::kSceneW, CG::kKeyH, here || next, here ? resin() : resin(0.5f), n, kFontLabel, !used);
			if ((v.chain >> s) & 1)
				rstroke(vg, x - 2.f, -2.f, CG::kSceneW + 4.f, CG::kKeyH + 4.f, 5.f, alpha(kBlue, 0.8f), 1.f);
		}
		// ENERGY: a gauge.
		float e = clamp(v.energy, 0.f, 1.f);
		float gx = lx(CG::kEnergyX), gw = CG::kEnergyW, gy = 5.f, gh = 10.f;
		rrect(vg, gx, gy, gw, gh, gh / 2.f, nvgRGBA(0, 0, 0, 130));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, gx, gy, std::max(gh, gw * e), gh, gh / 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, resin(0.35f), resin()));
		nvgFill(vg);
		vline(vg, gx + gw * 0.5f, gy - 3.f, gy + gh + 3.f, ink(0.45f));
		// The row of Clip.
		static const char* const kWords[8] = {nullptr, nullptr, "\xE2\x88\x92", "+", "REST", "TIE", "\xE2\x88\x92", "+"};
		for (int t = 0; t < 8; t++) {
			float x = lx(CG::kToolX[t]), w = CG::kToolW[t];
			bool off = (t == 0 && v.page <= 0) || (t == 1 && v.ph.length <= 32 * (v.page + 1));
			key(vg, x, 0.f, w, CG::kKeyH, false, resin(), kWords[t], kFontLabel, off);
			if (!kWords[t]) {  // PAGE: a triangle
				float cx = x + w / 2.f, cy = CG::kKeyH / 2.f, d = t == 0 ? -1.f : 1.f;
				nvgBeginPath(vg);
				nvgMoveTo(vg, cx + 4.f * d, cy);
				nvgLineTo(vg, cx - 3.f * d, cy - 4.5f);
				nvgLineTo(vg, cx - 3.f * d, cy + 4.5f);
				nvgClosePath(vg);
				nvgFillColor(vg, off ? faint() : ink());
				nvgFill(vg);
			}
		}
		// PEN, PHRASE, GRID: the value in the key, the word under it.
		key(vg, lx(CG::kToolX[8]), 0.f, CG::kToolW[8], CG::kKeyH, false, resin(), noteText(v.penPitch).c_str(), kFontLabel);
		key(vg, lx(CG::kToolX[9]), 0.f, CG::kToolW[9], CG::kKeyH, false, resin(),
		    string::f("%d  \xC2\xB7  %s", v.ph.length, chant::kDivNames[v.ph.div % chant::kDivisions]).c_str(), kFontLabel);
		key(vg, lx(CG::kToolX[10]), 0.f, CG::kToolW[10], CG::kKeyH, false, resin(), core::kRepeatRateNames[v.gridIndex & 7], kFontLabel);
		if (v.octaveShift != 0) {
			std::snprintf(n, sizeof(n), "OCT %+d", v.octaveShift);
			float cx = lx((CG::kToolX[6] + CG::kToolX[7] + CG::kToolW[7]) / 2.f);
			rrect(vg, cx - 22.f, CG::kKeyLabelY - CG::kKeysY - 7.f, 44.f, 14.f, 4.f, nvgRGBA(0x15, 0x10, 0x0B, 255));
			text(vg, cx, CG::kKeyLabelY - CG::kKeysY, n, kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
	}
};

// --- PLAYS: who plays the notes (facades/NoteWays.hpp) ------------------------------------------

/// One machine alone plays them (`to`), or the two beside CHANT (chant::PLAYS_BESIDE), or nobody:
/// those that follow CHANT by LINKS no more either.
inline void playsOnly(Chant* m, int64_t to) {
	m->core_.editor.act(chant::PA_PLAYS, to < 0 ? static_cast<int>(to) : chant::playsKey(to));
	noteway::unfollow(m);
}
/// "RACINE + SPORE"; "" = nobody.
inline std::string playsText(Chant* m) {
	std::string s;
	for (const noteway::Machine& o : noteway::machines())
		if (o.inst != m && noteway::way(m, o.inst) != noteway::NONE)
			s += (s.empty() ? "" : " + ") + o.name;
	return s;
}
/// What Plays says: the machine chosen, else the two beside, or nobody.
inline std::string playsSays(Chant* m) {
	const int64_t t = m->playsTarget_.load(std::memory_order_relaxed);
	if (t < 0)
		return m->params[chant::P_CLIP_LEFT].getValue() < 0.5f && m->params[chant::P_CLIP_RIGHT].getValue() < 0.5f ? "NOBODY" : "NEIGHBOURS";
	const std::vector<noteway::Machine> all = noteway::machines();
	const noteway::Machine* o = noteway::find(all, t);
	return o ? o->name : "GONE";
}
/// "RACINE, SPORE": the machines beside it that can play its notes.
inline std::string playsBeside(Chant* m) {
	std::string s;
	const std::vector<noteway::Machine> all = noteway::machines();
	for (engine::Module* side : {m->leftExpander.module, m->rightExpander.module})
		if (const noteway::Machine* o = side ? noteway::find(all, side->id) : nullptr)
			if (o->inst->linkVoices() > 0)
				s += (s.empty() ? "" : ", ") + o->name;
	return s.empty() ? "none now" : s;
}
/// A box of the list: the menu stays, for the next one.
struct PlaysItem : ui::MenuItem {
	WeakPtr<ModuleWidget> of;  // CHANT's panel
	int64_t id = -1;
	Chant* singer() const { return of.get() ? static_cast<Chant*>(of.get()->module) : nullptr; }
	void step() override {
		Chant* m = singer();
		const std::vector<noteway::Machine> all = noteway::machines();
		const noteway::Machine* o = m ? noteway::find(all, id) : nullptr;
		disabled = !o;
		if (o) {
			const char* what = "";
			const bool on = noteway::way(m, o->inst, &what) != noteway::NONE;
			const bool left = m->leftExpander.module == o->inst, right = m->rightExpander.module == o->inst;
			rightText = std::string(on ? what : left ? "beside it, on the left" : right ? "beside it, on the right" : noteway::joins(m, o->inst) ? "" : "alone: the others stop") + (on ? "  " CHECKMARK_STRING : "");
		}
		MenuItem::step();
	}
	void onAction(const ActionEvent& e) override {
		Chant* m = singer();
		const std::vector<noteway::Machine> all = noteway::machines();
		if (const noteway::Machine* o = m ? noteway::find(all, id) : nullptr)
			if (!noteway::tick(m, o->inst, noteway::way(m, o->inst) == noteway::NONE))
				playsOnly(m, id);  // it can only be played alone
		e.unconsume();
	}
};
/// The list of the key PLAYS: a box a machine.
inline void playsMenu(Chant* m, ModuleWidget* mw) {
	ui::Menu* menu = createMenu();
	menu->addChild(createMenuLabel("These machines play CHANT's notes, with their own sound"));
	int n = 0;
	for (const noteway::Machine& o : noteway::machines())
		if (o.inst != m && noteway::takes(o.inst)) {
			PlaysItem* it = createMenuItem<PlaysItem>(o.name);
			it->of = mw;
			it->id = o.id;
			menu->addChild(it);
			n++;
		}
	if (!n)
		menu->addChild(createMenuLabel("No machine of this session takes notes: add RACINE, SPORE, CANOP\xC3\x89" "E..."));
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createCheckMenuItem("Only the two beside CHANT", playsBeside(m), [=]() { return playsSays(m) == "NEIGHBOURS"; }, [=]() { playsOnly(m, chant::PLAYS_BESIDE); }));
	menu->addChild(createCheckMenuItem("Nobody", "", [=]() { return playsText(m).empty(); }, [=]() { playsOnly(m, chant::PLAYS_NOBODY); }));
}
/// The list of the setting Plays (MACHINE): the one chosen plays alone.
inline void playsList(Chant* m, ui::Menu* menu) {
	menu->addChild(createMenuLabel("Plays: who plays CHANT's notes"));
	menu->addChild(createCheckMenuItem("NEIGHBOURS (the two beside CHANT)", playsBeside(m), [=]() { return playsSays(m) == "NEIGHBOURS"; }, [=]() { playsOnly(m, chant::PLAYS_BESIDE); }));
	for (const noteway::Machine& o : noteway::machines())
		if (o.inst->model != m->model && o.inst->namedVoices() > 0) {  // (29/12) ROSEE, GRAINE too
			const int64_t id = o.id;
			menu->addChild(createCheckMenuItem(o.name, "alone", [=]() { return m->playsTarget_.load(std::memory_order_relaxed) == id; }, [=]() { playsOnly(m, id); }));
		}
	menu->addChild(createCheckMenuItem("NOBODY", "", [=]() { return playsSays(m) == "NOBODY"; }, [=]() { playsOnly(m, chant::PLAYS_NOBODY); }));
	menu->addChild(createMenuLabel("Several at once: PLAYS, at the top of the panel"));
}

/// The key of the title band: "PLAYS  RACINE + SPORE", a click = the list.
struct PlaysKey : widget::OpaqueWidget APP_SPOTS {
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override { return same(word, "#plays") && place(this, box.zeroPos(), out); }
	bool says(const char* word, std::string& out) override { return same(word, "#plays") && (out = who.empty() ? "NOBODY" : who, true); }
#endif
	facade::FbCache cache{0.f};
	Chant* module = nullptr;
	ModuleWidget* panel = nullptr;
	std::string who;
	bool hover = false;
	ui::Tooltip* tip = nullptr;
	~PlaysKey() override { hush(); }
	void hush() {
		if (!tip)
			return;
		if (tip->parent)
			tip->parent->removeChild(tip);
		delete tip;
		tip = nullptr;
	}
	void step() override {
		who = module ? playsText(module) : "RACINE + CANOP\xC3\x89" "E";
		if (tip)
			tip->text = who.empty() ? "Nobody plays CHANT's notes: it is silent.\nClick: choose the machines that play them"
			                        : who + (who.find(" + ") == std::string::npos ? " plays" : " play") + " CHANT's notes.\nClick: choose the machines, one or several";
		core::PaintSig g;
		g.addText(who.c_str());
		g.addBool(hover);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void onEnter(const EnterEvent& e) override {
		hover = true;
		if (module && !tip)
			APP->scene->addChild(tip = new ui::Tooltip);
		OpaqueWidget::onEnter(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hover = false;
		hush();
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		if (module && e.action == GLFW_PRESS && (e.button == GLFW_MOUSE_BUTTON_LEFT || e.button == GLFW_MOUSE_BUTTON_RIGHT)) {
			hush();
			playsMenu(module, panel);
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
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
		const float w = box.size.x, h = CG::kPlaysH, y = h / 2.f + 0.5f;
		key(vg, 0.f, 0.f, w, h, false, resin());
		if (hover)
			rstroke(vg, 0.f, 0.f, w, h, 4.f, resin(0.8f), 1.f);
		text(vg, 10.f, y, "PLAYS", kFontLabel, dim());
		const float x = 10.f + width(vg, "PLAYS", kFontLabel) + 8.f;
		textCut(vg, x, y, who.empty() ? "NOBODY: CLICK TO CHOOSE" : who.c_str(), kFontLabel, who.empty() ? rgb(kRec) : resin(), w - x - 20.f);
		nvgBeginPath(vg);  // a list opens
		nvgMoveTo(vg, w - 15.f, h / 2.f - 2.f);
		nvgLineTo(vg, w - 7.f, h / 2.f - 2.f);
		nvgLineTo(vg, w - 11.f, h / 2.f + 3.f);
		nvgClosePath(vg);
		nvgFillColor(vg, dim());
		nvgFill(vg);
	}
};

// --- the editor of the panel (facades/Editor.hpp) ---------------------------------------------
/// The buttons of the Push on CHANT (chant::PanelAction): the bar, the parts
/// (SOURCE, the pads of Track) and + STYLE (its row 5, the chain).
enum ChantMenu { CM_PHRASE = 1000, CM_USER, CM_CHAIN, CM_MUTATE };
const facade::EditorButton kChantButtons[] = {
	{"UNDO", "Undo (sixteen levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	{"LATCH", "The notes held stay (Latch)", chant::PA_LATCH, facade::EB_TOGGLE, -1, 0, false},
	{"MUTATE", "MUTATE the phrase that plays, as strong as Variation, on the bar (New)", chant::PA_NEW, facade::EB_BUTTON, -1, 0, false},
	{"GEN", "GEN: a whole new phrase, 2, 4 or 8 bars by the style, on the bar (Shift + New)", chant::PA_GEN, facade::EB_BUTTON, -1, 0, false},
	{"ANCHOR", "MUTATE back to the anchor: the phrase before the first MUTATE (Delete + New)", chant::PA_ANCHOR, facade::EB_BUTTON, -1, 0, false},
	{"x2", "The phrase twice (Double)", chant::PA_DOUBLE, facade::EB_BUTTON, -1, 0, false},
	{"QUANT", "The notes on the grid (Quantize)", chant::PA_QUANTIZE, facade::EB_BUTTON, -1, 0, false},
	{"PHRASE", "A factory phrase into the scene that plays (Browse)", CM_PHRASE, facade::EB_MENU, -1, 0, false},
	{"USER", "Your bank: save, load (User)", CM_USER, facade::EB_MENU, -1, 0, false},
	// SOURCE: the three parts, as the pads of Track (row 1 mute, row 2 solo): lit = heard.
	{"MELODY", "The melody heard (Track, column 1, row 1 = mute)", chant::PA_MUTE_MEL, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	{"COUNTER", "The counter-melody heard (Track, column 2, row 1)", chant::PA_MUTE_CTR, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	{"BASS", "The derived bass heard (Track, column 3, row 1)", chant::PA_MUTE_BASS, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	{"SOLO M", "The melody alone (Track, column 1, row 2)", chant::PA_SOLO_MEL, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	{"SOLO C", "The counter-melody alone (Track, column 2, row 2)", chant::PA_SOLO_CTR, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	{"SOLO B", "The bass alone (Track, column 3, row 2)", chant::PA_SOLO_BASS, facade::EB_TOGGLE, core::TAB_SOURCE, 0, false},
	// + STYLE: row 5 of its pads, and row 7 (the chain).
	{"CONTINUE", "CONTINUE: the phrase goes on, a proposal (row 5)", chant::PA_CONTINUE, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"KEEP", "KEEP the proposal", chant::PA_KEEP, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"AGAIN", "AGAIN: another proposal", chant::PA_AGAIN, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"GEN", "GEN: a whole new phrase, 2, 4 or 8 bars by the style (row 5, pad 4; Shift + New)", chant::PA_GEN, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"COUNTER", "The counter-melody on / off (its last mode)", chant::PA_COUNTER, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"FIT", "Fit to the chord: off, strong beats, every note", chant::PA_FIT, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"PRESS", "The pressure moves the vibrato or the brightness", chant::PA_PRESS, facade::EB_TOGGLE, core::TAB_PLUS, 0, false},
	{"ORNAMENT", "The ornament of Shift + pad: grace, mordent, trill, scoop", chant::PA_ORNAMENT, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"CHAIN", "The phrases chained (row 7)", CM_CHAIN, facade::EB_MENU, core::TAB_PLUS, 0, false},
	// (2026-11-03) Shift + New + a pad: a MUTATE of one kind, GEN in a style.
	{"MUT/GEN", "A MUTATE of one kind (Shift + New + row 2), GEN in a style (Shift + New + row 1)", CM_MUTATE, facade::EB_MENU, core::TAB_PLUS, 0, false},
};

inline facade::EditorConfig chantEditor(Chant* module) {
	facade::EditorConfig c;
	core::EditorLink* link = module ? &module->core_.editor : nullptr;
	c.link = link;
#ifdef PUSHRACK_APP
	if (module)
		c.more = [module](appcore::MoreList& l) { module->core_.appMore(l); };
#endif
	c.mod = module ? &module->core_.mod : nullptr;
	c.mods = &chant::modTable();
	c.withLive(module ? &module->core_.liveSet : nullptr, module);
	c.element[0] = resin();
	// (2026-11-19, CERNES) the wood and the cream of the panel, magnified 1.5:
	// one sub-page a row, its cells as wide as the room gives.
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x2E2620);
	c.tabDim = cernes::rgb(0x5E4048);
	c.liveInk = cernes::rgb(0xB8D08A);
	c.metrics.cellW = std::floor(((CG::kEditorW - 10.f) / CG::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [](core::EditorTable& t) { chant::editorBuild(t); };
	c.format = [module](const core::EditCell& cell, float v, char* out, size_t size) {
		if (cell.t.ref == chant::X_TARGET && module)  // (souris) the machine by its name
			std::snprintf(out, size, "%s", playsSays(module).c_str());
		else
			chant::Core::editValueText(cell.t.ref, v, out, size);
	};
	c.listMenu = [module](const core::EditCell& cell, float, ui::Menu* menu, const std::function<void(float)>&) {
		if (cell.t.ref != chant::X_TARGET || !module)
			return false;
		playsList(module, menu);
		return true;
	};
	c.idle = [module](const core::EditCell& cell, char* why, size_t size) {
		if ((cell.t.ref != chant::P_CLIP_LEFT && cell.t.ref != chant::P_CLIP_RIGHT) || !module || module->playsTarget_.load(std::memory_order_relaxed) < 0)
			return false;
		std::snprintf(why, size, "a machine is chosen in Plays");
		return true;
	};
	c.buttons = kChantButtons;
	c.buttonCount = static_cast<int>(sizeof(kChantButtons) / sizeof(kChantButtons[0]));
	c.buttonLabel = [](int id, int state, char* out, size_t size) {
		if (id == chant::PA_FIT) {
			std::snprintf(out, size, "FIT %s", state == 0 ? "OFF" : state == 1 ? "STRONG" : "ALL");
			return true;
		}
		if (id == chant::PA_PRESS) {
			std::snprintf(out, size, "%s", state ? "BRIGHT" : "VIBRATO");
			return true;
		}
		if (id == chant::PA_ORNAMENT) {
			std::snprintf(out, size, "%s", chant::kOrnamentNames[1 + (state < 0 ? 0 : (state > 3 ? 3 : state))]);
			return true;
		}
		return false;
	};
	c.buttonMenu = [module, link](int id, ui::Menu* menu) {
		if (!link || !module)
			return;
		if (id == CM_PHRASE) {
			for (int i = 0; i < chant::kFactoryCount; i++)
				menu->addChild(createCheckMenuItem(chant::kFactory[i].name, "", [link, i]() { return link->actionState(chant::PA_PHRASE) == i; },
				                                   [link, i]() { link->act(chant::PA_PHRASE, i); }));
		}
		else if (id == CM_USER) {
			menu->addChild(createMenuItem("Save the phrase that plays and its settings", "User", [link]() { link->act(chant::PA_USER_SAVE); }));
			int n = module->userBank_.count();
			if (n > 0)
				menu->addChild(new MenuSeparator);
			for (int i = 0; i < n; i++)
				menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
		}
		else if (id == CM_MUTATE) {
			menu->addChild(createMenuLabel("MUTATE of one kind (of the anchor)"));
			for (int k = 0; k < chant::MutKinds; k++)
				menu->addChild(createMenuItem(std::string("MUTATE ") + chant::kMutKindNames[k], "", [link, k]() { link->act(chant::PA_MUT_KIND, k); }));
			menu->addChild(createMenuItem("Back to the anchor", "Delete + New", [link]() { link->act(chant::PA_ANCHOR); }));
			menu->addChild(new MenuSeparator);
			menu->addChild(createMenuLabel("GEN in a style"));
			for (int s = 0; s < chant::kStyles; s++)
				menu->addChild(createMenuItem(std::string("GEN ") + chant::kStyle[s].name, "", [link, s]() { link->act(chant::PA_GEN_STYLE, s); }));
		}
		else if (id == CM_CHAIN) {
			for (int s = 0; s < chant::kSlots; s++)
				menu->addChild(createCheckMenuItem(string::f("Phrase %s in the chain", session::sceneTag(s)), "",
				                                   [link, s]() { return ((link->actionState(chant::PA_CHAIN) >> s) & 1) != 0; },
				                                   [link, s]() { link->act(chant::PA_CHAIN, s); }));
		}
	};
	return c;
}

}  // namespace chantpanel

#ifdef PUSHRACK_APP
struct ChantWidget : ModuleWidget, appcore::Does {
	/// (app) What its page draws over the phrase: `h` the chords it followed [step, how long, root, its notes a bit each], `c` the
	/// second voice, `b` the bass [step, how long, semitones], as they sounded the last time each step went by; `f` FLOW's notes
	/// [step, semitones] on its `n` steps; `k` the chord of the moment; `w` the change that waits for the bar (Transform), -1 none.
	std::string pageState(const chant::View& v) {
		using chant::AppHeard;
		const AppHeard& a = v.heard;
		const bool here = a.slot == v.slot;
		const int len = here ? std::min(static_cast<int>(v.ph.length), chant::kMaxSteps) : 0;
		std::string s = "{\"h\":[";
		bool one = false;
		for (int i = 0, l = 1; i < len; i += l) {
			for (l = 1; i + l < len && a.chord[i + l] == a.chord[i] && a.root[i + l] == a.root[i];)
				l++;
			if (!a.chord[i])
				continue;
			s += string::f("%s[%d,%d,%d,%d]", one ? "," : "", i, l, static_cast<int>(a.root[i]), static_cast<int>(a.chord[i]));
			one = true;
		}
		const auto voice = [&](const char* name, const int16_t* x, int bit, int from) {
			s += string::f("],\"%s\":[", name);
			bool any = false;
			for (int i = 0, l = 1; i < len; i += l) {
				for (l = 1; i + l < len && x[i + l] == x[i] && !(a.struck[i + l] & bit);)
					l++;
				if (x[i] == AppHeard::kSilent)
					continue;
				s += string::f("%s[%d,%d,%d]", any ? "," : "", i, l, x[i] - from);
				any = true;
			}
		};
		voice("c", a.ctr, 1, v.heardFrom);
		voice("b", a.bass, 2, v.keyRoot - 12);
		s += "],\"f\":[";
		one = false;
		for (int i = 0; here && i < v.flowSteps && i < chant::kMaxSteps; i++)
			if (a.flow[i] != AppHeard::kSilent) {
				s += string::f("%s[%d,%d]", one ? "," : "", i, a.flow[i] - v.heardFrom);
				one = true;
			}
		return s + string::f("],\"n\":%d,\"k\":[%d,%d],\"w\":%d}", v.flowSteps, v.rootPc, static_cast<int>(v.chordMask), v.pending);
	}
	/// (app) For its page: "state"; "change" and the word of a change of the phrase (kTransformNames), as its pads on the Push, on
	/// the steps of `n` alone (the first + 1, then 256 times the last), 0 = the whole phrase.
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		Chant* m = dynamic_cast<Chant*>(module);
		if (!m)
			return false;
		if (!std::strcmp(verb, "state")) {
			const chant::View v = m->view();  // a copy: the audio side publishes over it
			said = pageState(v);
			return true;
		}
		if (std::strcmp(verb, "change"))
			return false;
		const int lo = (n & 255) - 1, hi = (n >> 8) & 255;
		for (int t = 0; t <= chant::TAgain; t++) {
			if (std::strcmp(word, chant::kTransformNames[t]))
				continue;
			if (t == chant::TContinue || t == chant::TAgain)
				chantpanel::ask(m, chant::PO_ACTION, -1, t == chant::TContinue ? 0 : 2);
			else
				chantpanel::ask(m, chant::PO_TRANSFORM, lo, t, lo >= 0 ? hi : 0);
			return true;
		}
		return false;
	}
#else
struct ChantWidget : ModuleWidget {
#endif
	bool roomMade = false;  // look::makeRoom, once
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(chantpanel::chantId());
		return c;
	}
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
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

	ChantWidget(Chant* module) {
		namespace CG = cernes::chantGeom;
		setModule(module);
		// The size first: a widget placed before it has no place (the past bug).
		box.size = Vec(CG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { chantpanel::paintPlate(vg); });
		look::addTag(this, module, Vec(CG::kW - cernes::kMargin - 250.f, 10.f), 250.f);
		chantpanel::Seq* seq = new chantpanel::Seq;
		seq->module = module;
		seq->box.pos = Vec(CG::kStepX, CG::kStepY);
		seq->box.size = Vec(CG::kStepW, CG::kStepH);
		addChild(seq);
		facade::addPatternButton(this, Vec(CG::kStepX + CG::kStepW - 14.f - facade::kPatternButtonW, CG::kStepY + 9.f), cernes::ink(), chantpanel::resin());
		chantpanel::Song* song = new chantpanel::Song;
		song->module = module;
		song->seq = seq;
		song->box.pos = Vec(CG::kSongX, CG::kSongY);
		song->box.size = Vec(CG::kSongW, CG::kSongH);
		addChild(song);
		chantpanel::Keys* keys = new chantpanel::Keys;
		keys->module = module;
		keys->seq = seq;
		keys->box.pos = Vec(CG::kSceneX, CG::kKeysY);
		keys->box.size = Vec(CG::kW - 2.f * cernes::kMargin, CG::kKeyLabelY + 7.f - CG::kKeysY);
		addChild(keys);
		chantpanel::PlaysKey* plays = new chantpanel::PlaysKey;
		plays->module = module;
		plays->panel = this;
		plays->box.pos = Vec(CG::kPlaysX, CG::kPlaysY);
		plays->box.size = Vec(CG::kPlaysW, CG::kPlaysH);
		addChild(plays);
		// The editor, magnified (its words at 12 px).
		look::addEditor(this, chantpanel::chantEditor(module), Vec(CG::kEditorX + 5.f, CG::kEditorY + 4.f), Vec(CG::kEditorW - 10.f, CG::kEditorH - 8.f),
		                CG::kEditorZoom);
		// The bay: MOD IN 1-4 (AMOUNT beside, target under), CV OUT 1-2, KEYS IN; the outputs.
		core::ModIn* mod = module ? &module->core_.mod : nullptr;
		const core::ModTable* table = &chant::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(CG::modX(i), CG::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Chant::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x + CG::kTrimDX / 2.f, CG::kBayTargetY), CG::kModPitch - 6.f);
			look::addKnob(this, Vec(c.x + CG::kTrimDX, CG::kBayJackY), Chant::MODAMT_PARAM + i, cernes::kKnobTrim, chantpanel::resin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(CG::kCvX[o], CG::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Chant::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, CG::kBayTargetY), 42.f);
		}
		look::addJack(this, Vec(CG::kKeysInX[0], CG::kBayJackY), Chant::VOCT_INPUT, false);
		look::addJack(this, Vec(CG::kKeysInX[1], CG::kBayJackY), Chant::GATE_INPUT, false);
		const int outs[9] = {Chant::VOCT_OUTPUT, Chant::GATE_OUTPUT, Chant::VEL_OUTPUT, Chant::PRESS_OUTPUT, Chant::EXPR_OUTPUT,
		                     Chant::CTR_VOCT_OUTPUT, Chant::CTR_GATE_OUTPUT, Chant::CLOCK_OUTPUT, Chant::END_OUTPUT};
		for (int i = 0; i < 9; i++)
			look::addJack(this, Vec(CG::kOutX[i], CG::kOutJackY), outs[i], true, i == 5 || i == 6 ? chantpanel::kBlue : nvgRGBA(0, 0, 0, 0));
		// (2026-12-10) TRIG IN: GEN (Shift + New), MUTATE (New), a rising edge each.
		look::addJack(this, Vec(CG::kTrigInX[0], CG::kOutJackY), Chant::GEN_INPUT, false);
		look::addJack(this, Vec(CG::kTrigInX[1], CG::kOutJackY), Chant::MUTATE_INPUT, false);
	}

	void appendContextMenu(Menu* menu) override {
		static const facade::Help kHelp = {
			"Chant: the melody machine, for the Push",
			"Next to a PushRack synth: no cable (mono: the melody; poly: melody + counter; RACINE: the derived bass). "
			"Else V/OCT + GATE out; a keyboard into V/OCT + GATE in.",
			{
				"Note = NOTE: the pads are a keyboard in the key, lit by the harmony: the chord of a Push Chords or of "
				"CANOPEE gold (its root amber), the mood blue (the tonic brighter), outside the mood dim, playable. "
				"The row above the pads: VARY, ANSWER, SEQ + (Shift: SEQ -), INVERT, RETRO, RHYTHM, THIN, FILL, on the bar.",
				"Clip = STEP, as on every machine: rows 8-5 the 32 steps (up to four pages: 128 steps), rows 4-1 a keyboard. Tap a step = "
				"the note of the pen; hold a step + a key = its pitch, + a step further = tied up to there; the encoders: "
				"the notes of a row of steps, or with a step held NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE. Record "
				"with the clock stopped = step record. A step held + Shift + another step = a span: while the first is "
				"held the row = the eight transforms, on the notes that start in the span only. Else the row above the pads = the "
				"eight tabs of Device; Left / Right = the pages; in step record Delete alone = a rest, Duplicate alone = a tie.",
				"New = MUTATE (the phrase varied, as strong as Variation, on the bar); Shift + New = GEN (a whole new "
				"phrase, two bars in the style, on the bar). One Undo each. A new CHANT starts with its scenes empty: the "
				"factory phrases are in Browse (the PHRASE menu of the panel).",
				"TRIG IN (bottom of the bay): GEN = Shift + New, MUTATE = New, on a trigger (over 1 V), on the bar (Device > "
				"+ STYLE 2/5 AUTO, Trig = NOW: at once). AUTO: Every 1-16 passes of the phrase, at Chance, a MUTATE by "
				"itself; Mode ANCHOR = every MUTATE from the anchor, DRIFT = each from the last one (Delete + New = home). "
				"A run of automatic changes = one Undo.",
				"+ STYLE 3/5 GEN: set before GEN, heard at the next one (normal = the style as it is): Hook short-long, "
				"Repeat new-same, Motion steps-leaps, Range small-wide, Space full-airy, Tension calm-tense, Groove "
				"straight-syncopated, Freedom. 4/5 KEEP: RHYTHM, NOTES, HOOK, FORM, ENDING stay through GEN and MUTATE; "
				"History = the last 32 phrases GEN and MUTATE wrote, each with its settings.",
				"+ STYLE 5/5 FLOW: a melody that makes itself, note by note, without end. Flow ON (PHRASE = from the phrase, "
				"which drifts), Lock 0 = always new, 100 = the loop frozen, Steps, Fill, Spread, Bias, Chord, Jump: heard at the "
				"next note, and all eight are targets of MOD, the links, LIVE. The phrase is not touched: OFF = back to it. "
				"Shift + New = a new loop, New = MUTATE it, Shift + Record = what it just played into the phrase (Undo).",
				"Track = TRACK, the console of the three parts: melody, counter-melody, derived bass (row 1 mute, row 2 "
				"solo, rows 3-8 level; the encoders: levels, counter mode, the synths, the bass; Shift: the octaves).",
				"Device = the eight tabs: SOURCE (the phrase: octave, transposition, fit, follow, From, the voice, energy; the parts), MOD (1/3 pressure, vibrato, bend, glide, ornaments; "
				"2/3 CV IN, 3/3 CV OUT: the assignable jacks), "
				"SEQ (length, division, feel, rotate, the ornament of the step; 2/3 CLIP with the keyboard's Layout and Rows), MACHINE (where it plays: "
				"Plays, Synth <, Synth >, Ctr Side, Twin; MORPH, RATE, AUTO STORE), + STYLE (pads: style on row 8 (Shift + pad = styles 9-16; Left / Right = its page, 3/3 = TRIBE HARDTEK HARDCORE FOREST), chain, counter, CONTINUE, "
				"KEEP, AGAIN, GEN...). A step held + an encoder of a tab = its lock.",
				"Scene buttons: the 32 scenes (A1-D8: the buttons = the rack's page shown), a phrase and its settings (tap = next bar, hold = store here if empty or playing, Shift = "
				"now, Delete = clear, Duplicate = copy). Undo: sixteen levels, Shift + Undo = redo. User = the bank. "
				"AUTO STORE on (MACHINE tab, encoder 8; the editor's MACHINE too): a scene left keeps what it played "
				"(its settings, its RATE), whatever changes the scene; one Undo takes the recall and the keeping back. "
				"On for a new CHANT, off for a patch saved before it.",
				"Strip = ENERGY; Shift + strip = pitch bend. Shift + pad = the ornament. Repeat held = roll.",
				"PLAYS, at the top of the panel: the machines that play CHANT's notes. A click = the list, a box a machine (the two beside "
				"CHANT or one chosen get their part from it: the melody, the counter-melody, the bass line; any other one follows its melody, as in LINKS). "
				"The setting Plays (MACHINE) chooses one machine alone.",
				"THE PANEL (CERNES, 80 HP). Top left, the song: the phrase as a line (the melody in rose, the counter-melody blue, the "
				"playhead), the chord big in gold, the phrase (A1, its mode), the last transform; under the line the harmony guide (the chord gold, its "
				"root brighter, the mood blue, the note that sounds cream); at its right the eight TRANSFORMS (on the bar; Shift + SEQ + = SEQ -; "
				"on the span only when one is chosen).",
				"Top right, the steps: 64 steps of the phrase that plays (of 128: the half where the Push's page is) as discs (the bigger, the louder), each note named, a long note a bar, "
				"a gold dot = probability / condition, a cream dot = locks, ticks = ratchet, ~ = ornament, a blue glide = slide; only the rows the "
				"length needs. The first line: the phrase, its length and grid, the page; at the right the step under the mouse, else the cursor. "
				"Click an empty step = the pen's note, click a note = erased, drag a "
				"note to a later step = it lasts up to there, Shift + click = soft (40) / back to 100, Alt + click = the last step, " RACK_MOD_CTRL_NAME " + Shift + drag = the step copied where it is let go, "
				"wheel = its pitch (Shift: an octave), right click = note, octave, alteration, velocity, accent, length, probability, "
				"condition, ratchet, micro-timing, slide, ornament, locks, clear, copy / paste, TIE, last step, page. Ctrl + click a step and "
				"another (or Ctrl + drag) = a span, framed: the transforms on its notes only; Ctrl + click inside it lets it go.",
				"Under them, the keys: the 32 phrases (A1-D8: the buttons = the rack's page shown) (click = next bar, Shift + click = now, right click = store, copy, clear, chain; ringed blue = "
				"in the chain), ENERGY; the row of Clip: PAGE < >, LENGTH - + (Shift: a bar), REST, TIE, OCTAVE - +; PEN (the note a click writes: "
				"wheel = a degree, Shift an octave, click = its menu), PHRASE (length, division, rotate, follow), GRID (Quantize). CONTINUE KEEP "
				"AGAIN GEN are in the editor's + STYLE, QUANTIZE (QUANT), DOUBLE (x2), UNDO, REDO on its bar. Every click is an entry of the Undo, as at the Push.",
				"The bay (bottom left): MOD IN 1-4 with their AMOUNT beside and their target under, CV OUT 1-2 with their source, KEYS IN (V/OCT, "
				"GATE: a keyboard plays CHANT without the Push); MELODY V/OCT GATE VEL PRESS EXPR, COUNTER V/OCT GATE, TIME: CLOCK, END. An output wears two rings.",
				facade::kEditorHelp,
				facade::kInitHelp,
				"CHANT's editor (bottom right): SOURCE = the phrase (style, variation, seed, fit, the counter-melody) and the "
				"parts (MELODY / COUNTER / BASS lit = heard, SOLO); MOD = the expression and the vibrato (drag its crest), CV IN, "
				"CV OUT; SEQ = length, division, feel, rotate (turn it: a step a notch), follow, the ornament of the step; MACHINE; "
				"+ STYLE = the playing settings and the row 5 of the pads (CONTINUE KEEP AGAIN GEN COUNTER FIT PRESS ORNAMENT), "
				"CHAIN. The bar: UNDO REDO LATCH MUTATE GEN x2 QUANT, PHRASE (the factory phrases), USER (your bank). A step's locks: "
				"right click on a step > Settings of this step only, then turn a setting (right click = unlock).",
				facade::kModHelp,
				facade::kLiveHelp,
				"CHANT's targets: the settings it plays with, in the tabs (style, variation, density, energy, transposition, "
				"octave, the counter-melody, the parts, the expression...): the next CONTINUE / RHYTHM writes with the density "
				"and variation as they play. CV OUT sources: ROOT (the root of the chord followed, V/oct, C4 = 0 V), PHRASE "
				"(where the phrase is, 0-10 V over a pass), BASS (the derived bass, V/oct), DENS NOW (the steps of the phrase "
				"that start a note), LFO (the vibrato's), ENERGY, MORPH (a phrase change gliding in), or a setting.",
			},
			false,
		};
		Chant* m = dynamic_cast<Chant*>(module);
		facade::appendMenu(menu, m, kHelp);
		if (!m)
			return;
		facade::addLiveMenu(menu, &m->core_.liveSet, &chant::modTable(), m);
		// The editor: follow the tab the Push shows (saved with the patch).
		core::EditorLink* link = &m->core_.editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool v) { link->follow.store(v); }));
#ifdef PUSHRACK_APP
		menu->addChild(createSubmenuItem("Your keys", "", [link](ui::Menu* sub) {  // (29/12) the key LATCH of the panel, for the page
			sub->addChild(createCheckMenuItem("Held notes stay", "", [link]() { return link->actionState(chant::PA_LATCH) == 1; }, [link]() { link->act(chant::PA_LATCH); }));
		}));
#endif
		menu->addChild(createSubmenuItem("Factory phrase (into the scene that plays)", "", [=](Menu* sub) {
			for (int i = 0; i < chant::kFactoryCount; i++)
				sub->addChild(createMenuItem(chant::kFactory[i].name, "", [=]() { m->askFactory.store(i, std::memory_order_release); }));
		}));
		menu->addChild(createMenuItem("Copy the phrase (CHANT or any machine)", "", [=]() {
			m->stepClipAsk.store(1, std::memory_order_release);  // LISIERE, RACINE...: "Paste steps from CHANT"
			std::string text = m->phraseClip();
			glfwSetClipboardString(APP->window->win, text.c_str());
		}));
		menu->addChild(createMenuItem("Paste a phrase copied from CHANT", "", [=]() {
			const char* text = glfwGetClipboardString(APP->window->win);
			if (!m->pastePhrase(text))
				osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "The clipboard holds no phrase of CHANT (Copy the phrase, in this menu).");
		}));
		menu->addChild(createMenuItem("Save the phrase as a MIDI file...", "", [=]() {
			osdialog_filters* filters = osdialog_filters_parse("MIDI file:mid");
			char* path = osdialog_file(OSDIALOG_SAVE, asset::user("").c_str(), "chant.mid", filters);
			osdialog_filters_free(filters);
			if (!path)
				return;
			std::string bytes = m->phraseMidi();
			FILE* f = std::fopen(path, "wb");
			bool ok = f && std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
			if (f)
				ok = std::fclose(f) == 0 && ok;
			if (!ok)
				osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "The MIDI file could not be written there.");
			std::free(path);
		}));
	}
};
