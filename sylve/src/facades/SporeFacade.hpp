#pragma once
// The panel of Push SPORE (instruments/Spore.cpp includes this file after
// the module, in its own translation unit).
//
// (2026-11-19, CERNES phase 2) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): a dark earth wood, terracotta resin, roots climbing in the
// title band, the brand disc with one ring (SPORE is the soil of the forest).
// 72 HP (48 before). The layout, thought again around what one plays:
//
//   the pattern screen  (top left, the largest thing) the 64 steps as discs
//                       (size = velocity, colour = the register: red under the
//                       root's octave, amber in it, yellow above), each note
//                       named; only the rows the length needs (2 to 4); the
//                       ties as a bar, the slides as a glide to the next step.
//                       Its first line: the pattern or the line that plays, big,
//                       the view, the sound loaded; at the right the step under
//                       the mouse (or the length and the note that plays).
//                       The mouse: click = a note / erased, Shift + click =
//                       soft (40) / back to 100, Alt + click = the last step,
//                       the wheel = a degree (Shift: an octave), right click =
//                       the menu of the step. Every edit is asked
//                       (pushspore::PanelEdit) and done on the audio thread.
//   the keys            under it: the eight scenes (the grammar of every
//                       machine, facades/Editor.hpp EditorScenes), LATCH ROLL
//                       SEQ ACCENT, OCT - + (the editor's bar buttons, as keys)
//   the editor          (bottom left, magnified 1.5) everything the Push sets
//   the sound           (top right) A and B, their family big in their colour
//                       and their filter, the morph A <> B between them (drag
//                       = the dose, double click = all A), the scope of the
//                       output (the side chain over it when SC IN is patched)
//                       and the two bands, SUB and BODY
//   the bay             (bottom right) every jack: MOD IN 1-4 (target under,
//                       AMOUNT under it), CV OUT 1-2; IN (V/OCT GATE ACCENT
//                       SC IN), MIX L R; CV GATE, SUB BODY, SEND
//
// The ids of the params and jacks, the sound, the Push did not change. What
// moved: RAPPORT_CERNES_MACHINES1.md.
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
#include "TableMenu.hpp"  // (fm_wt) NEURO's wavetables
#include "Look.hpp"
#include "StepCard.hpp"
#include "../core/cernes/SporeGeom.hpp"

#include <string>

namespace {

typedef Spore RM;
namespace RG = cernes::sporeGeom;

inline const cernes::Identity& sporeId() { return cernes::identity(cernes::kIdSpore); }
inline NVGcolor rResin(float a = 1.f) { return cernes::rgb(sporeId().resin, a); }
// The colours of the pads (the Push's): A amber, B red, the slides yellow.
const NVGcolor kAmber = nvgRGB(0xF2, 0xA0, 0x3A);
const NVGcolor kRed = nvgRGB(0xD8, 0x4A, 0x36);
const NVGcolor kYellow = nvgRGB(0xF4, 0xD0, 0x50);

/// "Eb2": semitones from C4 (C4 = 0), flats where the mood has them.
void noteText(int semis, char* out, size_t size) { std::snprintf(out, size, "%s", facade::pitchText(semis).c_str()); }
/// The family's whole name ("MANGROVE", "PLONK"), from the Push's list.
std::string familyName(int f) {
	std::string all = spore::kFamilySteps;
	size_t at = 0;
	for (int i = 0; i < f && at != std::string::npos; i++) {
		at = all.find('|', at);
		if (at != std::string::npos)
			at++;
	}
	if (at == std::string::npos)
		return spore::kFamilyShort[clamp(f, 0, spore::F_COUNT - 1)];
	size_t bar = all.find('|', at);
	return all.substr(at, bar == std::string::npos ? std::string::npos : bar - at);
}
/// `list`: a whole voice goes through the filter of the list (FLT_LIST), not through its own.
std::string filterName(int fam, int ft, bool list) {
	if (!list && spore::wholeVoice(fam))
		return spore::kOwnFilter[clamp(fam, 0, spore::F_COUNT - 1)];
	std::string all = spore::kFilterSteps;
	size_t at = 0;
	for (int i = 0; i < ft && at != std::string::npos; i++) {
		at = all.find('|', at);
		if (at != std::string::npos)
			at++;
	}
	if (at == std::string::npos)
		return spore::kFilterShort[clamp(ft, 0, spore::FT_COUNT - 1)];
	size_t bar = all.find('|', at);
	return all.substr(at, bar == std::string::npos ? std::string::npos : bar - at);
}
NVGcolor registerHue(int reg) { return reg == 0 ? kRed : reg == 2 ? kYellow : kAmber; }

// --- the motif of the band: roots climbing --------------------------------------------------

void rootBranch(NVGcontext* vg, cernes::Rand& r, float x, float y, float a, float len, float w, int depth, NVGcolor c) {
	if (depth <= 0 || len < 3.f)
		return;
	float bend = r.in(-0.5f, 0.5f);
	float x1 = x + std::cos(a) * len, y1 = y + std::sin(a) * len;
	float cx = x + std::cos(a + bend) * len * 0.5f, cy = y + std::sin(a + bend) * len * 0.5f;
	nvgBeginPath(vg);
	nvgMoveTo(vg, x, y);
	nvgQuadTo(vg, cx, cy, x1, y1);
	nvgStrokeColor(vg, c);
	nvgStrokeWidth(vg, w);
	nvgLineCap(vg, NVG_ROUND);
	nvgStroke(vg);
	int kids = depth > 2 ? 2 : 1 + (r.next() < 0.5f ? 1 : 0);
	for (int k = 0; k < kids; k++)
		rootBranch(vg, r, x1, y1, a + r.in(-0.75f, 0.75f), len * r.in(0.55f, 0.78f), w * 0.68f, depth - 1, c);
}
/// SPORE's motif: root systems rising from the foot of the band, branching
/// as they climb (a tap root and its rootlets), faint in the resin.
void sporeMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	cernes::Rand r(0x2A0Cu);
	NVGcolor c = cernes::rgb(id.resin, 0.13f);
	for (float x = x0 + r.in(10.f, 40.f); x < x1 - 10.f; x += r.in(70.f, 120.f))
		rootBranch(vg, r, x, h + 1.f, -1.5708f + r.in(-0.35f, 0.35f), r.in(9.f, 13.f), 2.2f, 4, c);
	nvgLineCap(vg, NVG_BUTT);
}

// --- the plate (once) ------------------------------------------------------------------------

void sporePaint(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = sporeId();
	plate(vg, RG::kW, kPanelH, id);
	// (v2-spore) the screaming lead; its motif: spores bursting (cernes::motif, M_SPORE)
	header(vg, RG::kW, id, "the lead that screams  \xC2\xB7  source, cry, dirt", -1.f, cernes::motif);
	well(vg, RG::kScreenX, RG::kScreenY, RG::kScreenW, RG::kScreenH, 7.f);
	well(vg, RG::kColX, RG::kSoundY, RG::kColW, RG::kSoundH, 7.f);
	well(vg, RG::kEditorX, RG::kEditorY, RG::kEditorW, RG::kEditorH, 7.f);
	// The words under the keys.
	const float ly = RG::kKeyLabelY;
	sectionCentered(vg, RG::kSceneX, RG::kSceneX + 7 * RG::kScenePitch + RG::kSceneW, ly, "SCENES");
	sectionCentered(vg, RG::kPlayX, RG::kPlayX + 3 * RG::kPlayPitch + RG::kPlayW, ly, "PLAY");
	// The bay.
	zone(vg, RG::kColX, RG::kBayY, RG::kColW, kBottom - RG::kBayY, 7.f, 0.03f);
	sectionCentered(vg, RG::bayCol(0) - 20.f, RG::bayCol(3) + 20.f, RG::kBayTitleY, "MOD IN");
	sectionCentered(vg, RG::bayCol(4) - 20.f, RG::bayCol(5) + 20.f, RG::kBayTitleY, "CV OUT", rResin(0.9f));
	char n[8];
	for (int i = 0; i < 6; i++) {
		std::snprintf(n, sizeof(n), "%d", i < 4 ? i + 1 : i - 3);
		text(vg, RG::bayCol(i) - 19.f, RG::kBayJackY - 9.f, n, kFontSection, i < 4 ? dim() : rResin(0.9f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	static const char* const ins[4] = {"V/OCT", "GATE", "ACCENT", "SC IN"};
	for (int i = 0; i < 4; i++)
		text(vg, RG::bayCol(i), RG::kRow2LabelY, ins[i], kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, RG::bayCol(4), RG::kRow2LabelY, "L", kFontLabel, rResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, RG::bayCol(5), RG::kRow2LabelY, "R", kFontLabel, rResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	static const char* const outs[5] = {"CV", "GATE", "SUB", "BODY", "SEND"};
	for (int i = 0; i < 5; i++)
		text(vg, RG::outCol(i), RG::kRow3LabelY, outs[i], kFontLabel, rResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	// Hairlines between the groups.
	float gx = (RG::bayCol(3) + RG::bayCol(4)) / 2.f;
	vline(vg, gx, RG::kBayTitleY + 8.f, RG::kRow2JackY + 14.f, ink(0.08f));
	vline(vg, (RG::outCol(1) + RG::outCol(2)) / 2.f, RG::kRow3LabelY - 7.f, kBottom - 4.f, ink(0.08f));
	vline(vg, (RG::outCol(3) + RG::outCol(4)) / 2.f, RG::kRow3LabelY - 7.f, kBottom - 4.f, ink(0.08f));
	hline(vg, RG::kColX + 12.f, RG::kColX + RG::kColW - 12.f, RG::kRow2LabelY - 13.f, ink(0.06f));
}

// --- the mouse: edits asked of the audio thread ---------------------------------------------

void sporeAsk(RM* m, uint8_t op, int step, int a = 0, int b = 0) {
	if (!m)
		return;
	pushspore::PanelEdit e;
	e.op = op;
	e.step = static_cast<int8_t>(step);
	e.a = static_cast<int16_t>(a);
	e.b = static_cast<int16_t>(b);
	m->surface_->panelEdits.push(e);
}

/// Right click on a step: the step's note in the mood and its octave, accent,
/// slide, tie, rest, velocity, length, probability, condition, micro-timing,
/// ratchet, envelope; copy / paste, clear, tie from the note before; its locks
/// in the editor; the last step, the page on the Push.
void sporeStepMenu(RM* m, int st, int* copied) {
	const pushspore::Shown& sh = m->surface_->shown;
	uint32_t v = sh.steps[st].load(std::memory_order_relaxed), more = sh.stepMore[st].load(std::memory_order_relaxed);
	int kind = static_cast<int>(v & 3), degree = static_cast<int>(v >> 8) - 64;
	int vel = static_cast<int>(more & 127), prob = static_cast<int>((more >> 7) & 127), cond = static_cast<int>((more >> 14) & 63);
	int ratch = static_cast<int>((more >> 20) & 7), octave = static_cast<int>((more >> 23) & 7) - 2;
	int size = std::max(1, sh.scaleSize.load(std::memory_order_relaxed));
	char title[48], semis[8];
	noteText(sh.stepSemi[st].load(std::memory_order_relaxed), semis, sizeof(semis));
	std::snprintf(title, sizeof(title), "Step %d: %s", st + 1, kind == spore::ST_NOTE ? semis : kind == spore::ST_TIE ? "tie" : "rest");
	ui::Menu* menu = createMenu();
	menu->addChild(createMenuLabel(title));
	core::EditorLink* link = &m->surface_->editor;
	bool editing = link->lockStep.load() == st;
	menu->addChild(createMenuItem(editing ? "Settings of this step only: done" : "Settings of this step only", editing ? "" : "then turn a knob", [=]() { link->lockStep.store(editing ? -1 : st); }));
	menu->addChild(new ui::MenuSeparator);
	// (28/12) The notes by their names, those of the octave the step is in; the degree in small.
	const bool isNote = kind == spore::ST_NOTE;
	const int now = sh.stepSemi[st].load(std::memory_order_relaxed), at = isNote ? theory::floorMod(degree, size) : 0;
	const int oct = isNote ? clamp(octave + theory::floorDiv(degree, size), -2, 2) : 0;
	auto semisOf = [](int d, int o) { return static_cast<int>(std::lround(spore::stepVolts(facade::moodNow(), facade::rootNow(), d, o, 0) * 12.f)); };
	menu->addChild(createSubmenuItem("Note", isNote ? semis : "", [=](ui::Menu* sub) {
		for (int d = 0; d < size; d++)
			sub->addChild(createCheckMenuItem(facade::pitchText(semisOf(d, oct)), facade::degreeText(d), [=]() { return isNote && now == semisOf(d, oct); },
			                                  [=]() { sporeAsk(m, pushspore::PO_NOTE, st, d, oct); }));
	}));
	menu->addChild(createSubmenuItem("Octave", isNote ? string::f("%+d", oct) : "", [=](ui::Menu* sub) {
		for (int o = -2; o <= 2; o++)
			sub->addChild(createCheckMenuItem(facade::pitchText(semisOf(at, o)), string::f("%+d", o), [=]() { return isNote && oct == o; },
			                                  [=]() { sporeAsk(m, pushspore::PO_NOTE, st, at, o); }));
	}));
	menu->addChild(createCheckMenuItem("Accent", "", [=]() { return (v & 4) != 0; }, [=]() { sporeAsk(m, pushspore::PO_ACCENT, st); }));
	menu->addChild(createCheckMenuItem("Slide", "", [=]() { return (v & 8) != 0; }, [=]() { sporeAsk(m, pushspore::PO_SLIDE, st); }));
	menu->addChild(createCheckMenuItem("Tie", "", [=]() { return kind == spore::ST_TIE; }, [=]() { sporeAsk(m, pushspore::PO_TIE, st); }));
	menu->addChild(createMenuItem("Tie from the note before up to here", "", [=]() { sporeAsk(m, pushspore::PO_TIE_FROM, st); }));
	menu->addChild(createCheckMenuItem("Rest", "", [=]() { return kind == spore::ST_REST; }, [=]() { sporeAsk(m, pushspore::PO_REST, st); }));
	menu->addChild(createSubmenuItem("Velocity", string::f("%d", vel), [=](ui::Menu* sub) {
		for (int x : {40, 60, 80, 100, 127})
			sub->addChild(createCheckMenuItem(string::f("%d", x), "", [=]() { return vel == x; }, [=]() { sporeAsk(m, pushspore::PO_VEL, st, x); }));
	}));
	menu->addChild(createSubmenuItem("Length (gate)", "", [=](ui::Menu* sub) {
		for (int x : {10, 25, 50, 75, 90, 100})
			sub->addChild(createMenuItem(string::f("%d %%", x), "", [=]() { sporeAsk(m, pushspore::PO_GATE, st, x); }));
	}));
	menu->addChild(createSubmenuItem("Probability", string::f("%d %%", prob), [=](ui::Menu* sub) {
		for (int x : {100, 90, 75, 50, 25, 10})
			sub->addChild(createCheckMenuItem(string::f("%d %%", x), "", [=]() { return prob == x; }, [=]() { sporeAsk(m, pushspore::PO_PROB, st, x); }));
	}));
	menu->addChild(createSubmenuItem("Condition", spore::kCondNames[std::min(cond, static_cast<int>(spore::C_COUNT) - 1)], [=](ui::Menu* sub) {
		for (int x = 0; x < spore::C_COUNT; x++)
			sub->addChild(createCheckMenuItem(spore::kCondNames[x], "", [=]() { return cond == x; }, [=]() { sporeAsk(m, pushspore::PO_COND, st, x); }));
	}));
	menu->addChild(createSubmenuItem("Micro-timing (EARLY / LATE)", "", [=](ui::Menu* sub) {
		for (int x : {-12, -8, -4, -2, 0, 2, 4, 8, 12})
			sub->addChild(createMenuItem(x == 0 ? "on the grid" : string::f("%+d", x), "", [=]() { sporeAsk(m, pushspore::PO_MICRO, st, x); }));
	}));
	menu->addChild(createSubmenuItem("Ratchet", string::f("x%d", ratch), [=](ui::Menu* sub) {
		for (int x = 1; x <= 4; x++)
			sub->addChild(createCheckMenuItem(string::f("x%d", x), "", [=]() { return ratch == x; }, [=]() { sporeAsk(m, pushspore::PO_RATCH, st, x); }));
	}));
	// (2026-11-02) ENV: the step's envelope around the sound's (PAS 3/4 at the Push).
	int env = sh.stepEnv[st].load(std::memory_order_relaxed);
	menu->addChild(createSubmenuItem("Envelope (ENV)", env ? string::f("%+d", env) : "sound's", [=](ui::Menu* sub) {
		for (int x : {-100, -75, -50, -25, 0, 25, 50, 75, 100})
			sub->addChild(createCheckMenuItem(x == 0 ? "0: the sound's" : x < 0 ? string::f("%d: shorter", x) : string::f("%+d: longer", x), "",
			                                  [=]() { return env == x; }, [=]() { sporeAsk(m, pushspore::PO_ENV, st, x); }));
	}));
	menu->addChild(new MenuSeparator);
	menu->addChild(createMenuItem("Copy this step", facade::kCopyKeys, [=]() { *copied = st, facade::sayCopied(st); }));
	if (*copied >= 0 && *copied != st) {
		int from = *copied;
		menu->addChild(createMenuItem(string::f("Paste step %d here", from + 1), facade::kPasteKeys, [=]() { sporeAsk(m, pushspore::PO_COPY, st, from); }));
	}
	menu->addChild(createMenuItem("Clear (and its locks)", "Delete", [=]() { sporeAsk(m, pushspore::PO_CLEAR, st); }));
	menu->addChild(createMenuItem(string::f("Last step here (%d = %s)", st + 1, core::barsWord(st + 1, m->surface_->rate()).t), "Alt + click", [=]() { sporeAsk(m, pushspore::PO_LAST, st); }));
	int page = st / core::kStepsPerPage;
	menu->addChild(createMenuItem(string::f("Page %d on the Push (steps %d-%d)", page + 1, page * 32 + 1, page * 32 + 32), "",
	                              [=]() { sporeAsk(m, pushspore::PO_PAGE, st, page); }));
}

// --- the pattern screen ----------------------------------------------------------------------

/// A demo line for the module browser: (v2-spore) a lead riff two octaves up, octave jumps, a slide.
void sporeDemo(int i, uint32_t& v, int& semi, int& reg, int& vel) {
	static const int kNotes[16] = {-36, -36, -24, -36, -36, -34, -24, -36, -36, -36, -24, -31, -36, -29, -24, -27};  // + 24 below
	int k = i % 16;
	bool on = !(k == 3 || k == 9);
	v = on ? static_cast<uint32_t>(spore::ST_NOTE) : 0u;
	if (k == 6 || k == 14)
		v |= 4u;
	if (k == 11)
		v |= 8u;
	if (k == 13)
		v = spore::ST_TIE;
	semi = kNotes[k] + 24;
	reg = semi >= 0 ? 2 : semi <= -12 ? 0 : 1;
	vel = k % 4 == 0 ? 120 : k % 2 ? 70 : 96;
}

/// (28/12) The card of step `st` (a right click): StepCard.hpp.
bool sporeStepCard(RM* m, int st, int* copied, facade::StepCardSpec& c) {
	using namespace pushspore;
	if (!m || st < 0 || st >= spore::kSteps)
		return false;
	const Shown& sh = m->surface_->shown;
	const std::memory_order r = std::memory_order_relaxed;
	const uint32_t v = sh.steps[st].load(r), more = sh.stepMore[st].load(r);
	const int kind = static_cast<int>(v & 3), time = sh.stepTime[st].load(r);
	char name[8] = "";
	noteText(sh.stepSemi[st].load(r), name, sizeof(name));
	c.note = kind == spore::ST_NOTE;
	c.title = string::f("STEP %d   %s", st + 1, c.note ? name : kind == spore::ST_TIE ? "tie" : "rest");
	c.arrows("Note", c.note ? name : "--", [=](int d) { sporeAsk(m, PO_DEGREE, st, d); });
	c.arrows("Octave", string::f("%+d", static_cast<int>((more >> 23) & 7) - 2), [=](int d) { sporeAsk(m, PO_OCTAVE, st, d); });
	c.bar("Velocity", 1, 127, 100, static_cast<int>(more & 127), facade::stepNumber, [=](int x) { sporeAsk(m, PO_VEL, st, x); });
	c.bar("Probability", 0, 100, 100, static_cast<int>((more >> 7) & 127), facade::stepPercent, [=](int x) { sporeAsk(m, PO_PROB, st, x); });
	c.bar("Length", 0, 100, 0, time & 127, [](int x) { return x ? string::f("%d %%", x) : std::string("the pattern's"); }, [=](int x) { sporeAsk(m, PO_GATE, st, x); });
	c.bar("Repeats", 1, 4, 1, static_cast<int>((more >> 20) & 7), facade::stepTimes, [=](int x) { sporeAsk(m, PO_RATCH, st, x); });
	c.bar("Timing", -12, 12, 0, (time >> 8) - 12, facade::stepMicro, [=](int x) { sporeAsk(m, PO_MICRO, st, x); });
	c.key("ACCENT", (v & 4) != 0, [=]() { sporeAsk(m, PO_ACCENT, st); });
	c.key("SLIDE", (v & 8) != 0, [=]() { sporeAsk(m, PO_SLIDE, st); });
	c.key("TIE", kind == spore::ST_TIE, [=]() { sporeAsk(m, PO_TIE, st); });
	c.key("REST", kind == spore::ST_REST, [=]() { sporeAsk(m, PO_REST, st); });
	c.fx = [=](ui::Menu* menu) {
		core::EditorLink* link = &m->surface_->editor;
		facade::stepLevelMenu(menu, "Echo on this step", link, st, spore::M_ECHOSEND);
		facade::stepLevelMenu(menu, "Reverb on this step", link, st, xRef(0));
		facade::stepInsertMenu(menu, link, &m->surface_->ins, st);
		facade::stepOnlyMenu(menu, link, st);
	};
	c.more = [=]() { sporeStepMenu(m, st, copied); };
	return true;
}

#ifdef PUSHRACK_APP
struct SporeScreen : widget::OpaqueWidget, appcore::StepMenu, appcore::Spots {
	bool spot(const char* word, math::Rect& out) override {
		const int st = numbered(word, "#note") - 1;  // "#note 5": the step 5, if it holds a note
		const int i = (st >= 0 && st < spore::kSteps && m && int(m->surface_->shown.steps[st].load(std::memory_order_relaxed) & 3) == spore::ST_NOTE ? st + 1 : numbered(word, "#step")) - 1 - base;
		return i >= 0 && i < 16 * rows && place(this, math::Rect(cellOrigin(i), Vec(RG::kCellW, RG::cellH(rows))), out);
	}
	void appStepMenu(int st) override { stepCard(st, true); }
#else
struct SporeScreen : widget::OpaqueWidget {
#endif
	facade::FbCache cache{0.f};
	RM* m = nullptr;
	int hover = -1;
	int rows = 2;
	facade::StepCardHolder card;
	void stepCard(int st, bool anywhere = false) {
		if (m)
			card.toggle(this, st, [this](int at, facade::StepCardSpec& c) { return sporeStepCard(m, at, &copy.held, c); }, anywhere);
	}
	facade::StepCopy copy;  // (28/12) Ctrl + drag; the menu's Copy, then Ctrl + click
	// (lot 1212, longueurs) The screen shows 64 steps of the 128: the half where
	// the Push's page of 32 is (pages 1-2: steps 1-64, pages 3-4: 65-128).
	int base = 0;
	static int viewBase(const pushspore::Shown& s) {
		int b = (s.page.load(std::memory_order_relaxed) / 2) * 64;
		return b < 0 ? 0 : (b > spore::kSteps - 64 ? spore::kSteps - 64 : b);
	}
	void step() override {
		base = m ? viewBase(m->surface_->shown) : 0;
		const int lenNow = m ? m->surface_->shown.length.load(std::memory_order_relaxed) : 16;
		rows = RG::gridRows(lenNow - base < 1 ? 1 : (lenNow - base > 64 ? 64 : lenNow - base));
		core::PaintSig g;
		g.addInt(m ? m->surface_->rate() : 0), g.addInt(core::meter::ticksPerBar());
		g.addInt(hover);
		g.addInt(drag.sign());
		g.addInt(copy.sign());
		g.addInt(rows);
		g.addInt(base);
		if (m) {
			const pushspore::Shown& s = m->surface_->shown;
			g.addBytes(s.steps, sizeof(s.steps));
			g.addBytes(s.stepMore, sizeof(s.stepMore));
			g.addBytes(s.stepSemi, sizeof(s.stepSemi));
			g.addBytes(s.stepRegister, sizeof(s.stepRegister));
			g.addBytes(s.stepEnv, sizeof(s.stepEnv));
			for (int x : {s.mode.load(), s.step.load(), s.length.load(), s.pattern.load(), s.line.load(), s.page.load(), s.sound.load(),
			              s.transpose.load(), s.playSemi.load()})
				g.addInt(x);
			g.addBool(s.gate.load());
			g.addInt(m->surface_->editor.lockStep.load(std::memory_order_relaxed));
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	Vec cellOrigin(int i) const {
		int row = i / 16, col = i % 16;
		return Vec(RG::kGridX + col * RG::kCellW + (col / 4) * RG::kGroupGap, RG::kGridY + row * RG::cellH(rows));
	}
	/// Where the disc of step i sits, its note's place.
	Vec discAt(int i) const {
		Vec o = cellOrigin(i);
		float ch = RG::cellH(rows), r = RG::discR(rows);
		if (RG::stacked(rows))
			return Vec(o.x + RG::kCellW / 2.f, o.y + ch / 2.f - 6.f);
		return Vec(o.x + 4.f + r, o.y + ch / 2.f);
	}
	int stepAt(Vec p) const {
		for (int i = 0; i < 16 * rows && base + i < spore::kSteps; i++) {
			Vec o = cellOrigin(i);
			if (p.x >= o.x && p.x < o.x + RG::kCellW && p.y >= o.y && p.y < o.y + RG::cellH(rows))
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
		if (e.action != GLFW_PRESS || !m)
			return;
		int st = stepAt(e.pos);
		if (st < 0)
			return;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			int mods = e.mods & RACK_MOD_MASK;
			const uint32_t v = m->surface_->shown.steps[base + st].load(std::memory_order_relaxed), more = m->surface_->shown.stepMore[base + st].load(std::memory_order_relaxed);
			// (souris) Alt on a note: dragged, its velocity (+ Shift: its probability); let go at once, the click it was.
			if (copy.press(mods, base + st, e.pos, (v & 3) != 0)) {
			}
			else if (static_cast<int>(v & 3) == spore::ST_NOTE && drag.press(mods, base + st, -1, static_cast<int>(more & 127), static_cast<int>((more >> 7) & 127)))
				dragClick = mods == GLFW_MOD_ALT ? pushspore::PO_LAST : pushspore::PO_TAP;
			else
				sporeAsk(m, mods == GLFW_MOD_SHIFT ? pushspore::PO_SOFT : mods == GLFW_MOD_ALT ? pushspore::PO_LAST : pushspore::PO_TAP, base + st);
			card.follow(base + st);
			e.consume(this);
		}
		else if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			stepCard(base + st);
			e.consume(this);
		}
	}
	facade::StepDrag drag;
	uint8_t dragClick = pushspore::PO_TAP;  // Alt + click, not dragged
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.move(e.mouseDelta.y))
			sporeAsk(m, drag.what == facade::StepDrag::VEL ? pushspore::PO_VEL : pushspore::PO_PROB, drag.step, drag.now, drag.seq());
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(e.mouseDelta.div(getAbsoluteZoom()), [this](Vec p) { return stepAt(p) < 0 ? -1 : base + stepAt(p); });
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.release())
			sporeAsk(m, dragClick, drag.step);
		int a, b;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			if (const facade::StepCopy::End end = copy.release(a, b))
				sporeAsk(m, end == facade::StepCopy::COPY ? pushspore::PO_COPY : pushspore::PO_TAP, b, end == facade::StepCopy::COPY ? a : 0);
		OpaqueWidget::onDragEnd(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		int st = stepAt(e.pos);
		if (st < 0 || !m || e.scrollDelta.y == 0.f)
			return;
		const bool has = (m->surface_->shown.steps[base + st].load(std::memory_order_relaxed) & 3) == spore::ST_NOTE;
		const int notch = core::stepNotch(this, base + st, has, e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		bool shift = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
		sporeAsk(m, shift ? pushspore::PO_OCTAVE : pushspore::PO_DEGREE, base + st, notch);
		e.consume(this);
	}
	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && m && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushspore::Shown* s = m ? &m->surface_->shown : nullptr;
		const std::memory_order r = std::memory_order_relaxed;
		int len = s ? s->length.load(r) : 16, play = s ? s->step.load(r) : 5, line = s ? s->line.load(r) : -1;
		int lockStep = m ? m->surface_->editor.lockStep.load(r) : -1;
		const int base = this->base;  // (lot 1212) the first step on the screen
		if (play >= 0)
			play -= base;
		if (lockStep >= 0)
			lockStep -= base;
		char buf[160];

		// --- the first line: the pattern (or the line) big, the view, the sound.
		const float ty = 16.f;
		light(vg, RG::kGridX + 4.f, ty, s ? s->gate.load(r) : true, rResin(), 4.f);
		if (line >= 0)
			std::snprintf(buf, sizeof(buf), "LINE %s", spore::kLines[line].name);
		else
			std::snprintf(buf, sizeof(buf), "PATTERN %s", session::sceneTag((s ? s->pattern.load(r) : 0) % spore::kUserPatterns));
		text(vg, RG::kGridX + 14.f, ty + 1.f, buf, kFontBig, rResin(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		float nx = RG::kGridX + 14.f + width(vg, buf, kFontBig, 0.6f) + 10.f;
		static const char* const kViews[4] = {"KEYS", "STEP", "PATTERNS", "SOUND"};
		int sound = s ? s->sound.load(r) : 0;
		int tr = s ? s->transpose.load(r) : 0;
		std::snprintf(buf, sizeof(buf), "%s%s%s%s", kViews[(s ? s->mode.load(r) : 1) & 3], sound >= 0 ? "  \xC2\xB7  " : "",
		              sound >= 0 ? spore::factory().p[sound].name : "", tr ? string::f("  \xC2\xB7  T%+d", tr).c_str() : "");
		const float rx = RG::kScreenW - 14.f - facade::kPatternButtonW - 8.f;  // the button PATTERN at the right end
		textCut(vg, nx, ty + 1.5f, buf, kFontScreen, dim(), rx - 240.f - nx, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		// At the right: the step under the mouse, or the length and the note that plays.
		if (hover >= 0 && s) {
			const int hv = base + hover;
			uint32_t v = s->steps[hv].load(r), more = s->stepMore[hv].load(r);
			int kind = static_cast<int>(v & 3);
			if (kind == spore::ST_NOTE) {
				char nn[8];
				noteText(s->stepSemi[hv].load(r), nn, sizeof(nn));
				int prob = static_cast<int>((more >> 7) & 127), cond = static_cast<int>((more >> 14) & 63), ratch = static_cast<int>((more >> 20) & 7);
				std::string t = string::f("STEP %d  \xC2\xB7  %s  \xC2\xB7  VEL %d", hv + 1, nn, static_cast<int>(more & 127));
				if (prob < 100)
					t += string::f("  \xC2\xB7  %d %%", prob);
				if (cond > 0)
					t += string::f("  \xC2\xB7  %s", spore::kCondNames[std::min(cond, static_cast<int>(spore::C_COUNT) - 1)]);
				if (ratch > 1)
					t += string::f("  \xC2\xB7  \xC3\x97%d", ratch);
				if (v & 4)
					t += "  \xC2\xB7  ACCENT";
				if (v & 8)
					t += "  \xC2\xB7  SLIDE";
				if (v & 16)
					t += "  \xC2\xB7  LOCKS";
				text(vg, rx, ty + 1.f, t.c_str(), kFontLabel + 1.f, rResin(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			}
			else
				text(vg, rx, ty + 1.f, string::f("STEP %d  \xC2\xB7  %s%s", hv + 1, kind == spore::ST_TIE ? "TIE" : "REST", hv >= len ? "  (PAST THE LENGTH)" : "").c_str(),
				     kFontLabel + 1.f, rResin(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		else {
			int live = s ? s->playSemi.load(r) : -24;
			std::string t = string::f("LEN %d = %s", len, core::barsWord(len, m ? m->surface_->rate() : core::RATE_NORMAL).t);
			if (live > -1000) {
				char nn[8];
				noteText(live, nn, sizeof(nn));
				t += string::f("   PLAYS %s", nn);
			}
			text(vg, rx, ty + 1.f, t.c_str(), kFontScreen, ink(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}

		// --- the steps: discs, the size the velocity, the colour the register.
		if (len - base > 32) {  // the 32 steps on the pads of the Push: a bracket at the left
			int pg = s ? s->page.load(r) % 2 : 0;  // (lot 1212) the half of the screen
			float y0 = RG::kGridY + 2 * pg * RG::cellH(rows) + 3.f;
			rrect(vg, 4.f, y0, 2.5f, 2 * RG::cellH(rows) - 6.f, 1.f, rResin(0.6f));
		}
		const float dr = RG::discR(rows);
		const bool stack = RG::stacked(rows);
		const int shown = std::min(16 * rows, spore::kSteps - base);
		// The beats: a faint tick under each group of four.
		for (int i = 0; i < shown; i++) {
			Vec c = discAt(i);
			uint32_t v = 0;
			int semi = 0, reg = 1, vel = 100, prob = 100;
			if (s) {
				v = s->steps[base + i].load(r);
				semi = s->stepSemi[base + i].load(r);
				reg = s->stepRegister[base + i].load(r);
				vel = static_cast<int>(s->stepMore[base + i].load(r) & 127);
				prob = static_cast<int>((s->stepMore[base + i].load(r) >> 7) & 127);
			}
			else
				sporeDemo(i, v, semi, reg, vel);
			bool in = base + i < len;
			int kind = static_cast<int>(v & 3);
			NVGcolor hue = registerHue(reg);
			if (in && kind == spore::ST_TIE) {
				// A tie: the note before goes on through the step, a bar at the disc's height.
				Vec o = cellOrigin(i);
				rrect(vg, o.x - (i % 4 == 0 ? RG::kGroupGap : 0.f), c.y - 2.5f, RG::kCellW * (stack ? 0.5f : 0.4f) + (i % 4 == 0 ? RG::kGroupGap : 0.f) + 3.f, 5.f, 2.5f,
				      alpha(hue, 0.55f));
				ring(vg, c.x, c.y, 2.f, alpha(hue, 0.55f), 1.f);
			}
			else if (in && kind == spore::ST_NOTE) {
				NVGcolor col = (v & 4) ? mix(hue, ink(), 0.35f) : ((v & 32) ? mix(hue, rgb(kWell), 0.35f) : hue);
				if (i == play && s && s->gate.load(r))
					col = mix(col, ink(), 0.5f);
				stepDisc(vg, c.x, c.y, dr, 1, vel / 127.f, alpha(col, facade::probFade(prob)), false, true);
				char nn[8];
				noteText(semi, nn, sizeof(nn));
				if (stack)
					text(vg, c.x, c.y + dr + 9.f, nn, kFontLabel, ink(0.85f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				else
					text(vg, c.x + dr + 3.f, c.y + 0.5f, nn, kFontSection, ink(0.85f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
				if (v & 8) {  // a slide: a glide towards the next step
					Vec o = cellOrigin(i);
					float x0 = stack ? c.x + dr + 2.f : o.x + RG::kCellW - 6.f, x1 = o.x + RG::kCellW + (i % 4 == 3 ? RG::kGroupGap : 0.f) + 2.f;
					nvgBeginPath(vg);
					nvgMoveTo(vg, x0, c.y);
					nvgLineTo(vg, x1, c.y - 4.f);
					nvgStrokeColor(vg, kYellow);
					nvgStrokeWidth(vg, 2.f);
					nvgLineCap(vg, NVG_ROUND);
					nvgStroke(vg);
					nvgLineCap(vg, NVG_BUTT);
				}
				if (v & 16)  // locks
					disc(vg, c.x + dr * 0.75f, c.y - dr * 0.75f, 2.2f, ink(0.95f));
				facade::probMark(vg, cellOrigin(i).x + RG::kCellW - 1.f, stack ? c.y - dr + 2.f : cellOrigin(i).y + 5.f, prob);
			}
			else
				stepDisc(vg, c.x, c.y, dr, 0, 0.f, hue, i % 4 == 0, in);
			if (i == hover && m)
				ring(vg, c.x, c.y, dr + 2.5f, rResin(0.9f), 1.2f);
			if (i == lockStep)
				ring(vg, c.x, c.y, dr + 3.5f, rgb(kLock), 1.6f);
			if (i == play && in)
				ring(vg, c.x, c.y, dr + 1.2f, ink(0.95f), 1.5f);
		}
		if (const int i = drag.step - base; drag.on(drag.step) && i >= 0 && i < shown)
			facade::stepBubble(vg, drag, discAt(i), box.size.x, ink(), rResin());
		copy.draw(vg, rResin(), [this, shown, base](int st, math::Rect& r) {
			r = math::Rect(cellOrigin(st - base), Vec(RG::kCellW, RG::cellH(rows)));
			return st >= base && st - base < shown;
		});
	}
};

// --- the keys under the screen ---------------------------------------------------------------

const int kPlayActions[4] = {pushspore::PA_LATCH, pushspore::PA_ROLL, pushspore::PA_SEQ, pushspore::PA_ACCENT};
const char* const kPlayWords[4] = {"LATCH", "ROLL", "SEQ", "ACCENT"};

/// The eight scenes (their clicks: facades/Editor.hpp EditorScenes, over
/// them), LATCH ROLL SEQ ACCENT and OCT - + (the bar's buttons of the editor).
struct SporeKeys : widget::Widget {
	facade::FbCache cache{0.f};
	RM* m = nullptr;
	void step() override {
		core::PaintSig g;
		if (m) {
			const pushspore::Shown& s = m->surface_->shown;
			g.addInt(s.scene.load());
			g.addInt(s.pendingScene.load());
			g.add(s.scenesUsed.load());
			core::EditorLink& l = m->surface_->editor;
			for (int a : kPlayActions)
				g.addInt(l.actionState(a));
			g.addInt(l.actionState(pushspore::PA_OCT_UP));
			if (s.pendingScene.load() >= 0)  // (corr3) it blinks only while one waits
				g.addBlink(system::getTime(), 0.5);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		Widget::step();
	}
	float lx(float x) const { return x - box.pos.x; }
	void onButton(const ButtonEvent& e) override {
		if (!m || e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || e.pos.y < 0.f || e.pos.y > RG::kKeyH) {
			Widget::onButton(e);
			return;
		}
		core::EditorLink* l = &m->surface_->editor;
		for (int k = 0; k < 4; k++)
			if (e.pos.x >= lx(RG::kPlayX + k * RG::kPlayPitch) && e.pos.x < lx(RG::kPlayX + k * RG::kPlayPitch) + RG::kPlayW) {
				l->act(kPlayActions[k]);
				e.consume(this);
				return;
			}
		for (int k = 0; k < 2; k++)
			if (e.pos.x >= lx(RG::kOctX + k * RG::kOctPitch) && e.pos.x < lx(RG::kOctX + k * RG::kOctPitch) + RG::kOctW) {
				l->act(k == 0 ? pushspore::PA_OCT_DOWN : pushspore::PA_OCT_UP);
				e.consume(this);
				return;
			}
		Widget::onButton(e);
	}
	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && m && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushspore::Shown* s = m ? &m->surface_->shown : nullptr;
		int playing = s ? s->scene.load() : 0, pending = s ? s->pendingScene.load() : -1;
		uint32_t used = s ? s->scenesUsed.load() : 0x07u;
		bool blink = std::fmod(system::getTime(), 0.5) < 0.25;
		char n[16];
		for (int b = 0; b < 8; b++) {  // (patterns32) the rack's page shown: "B3"
			const int i = session::buttonPattern(b);
			bool on = i == playing, next = i == pending && blink, has = (used >> i) & 1u;
			std::snprintf(n, sizeof(n), "%s", session::sceneTag(i));
			key(vg, lx(RG::kSceneX + b * RG::kScenePitch), 0.f, RG::kSceneW, RG::kKeyH, on || next, on ? rResin() : rResin(0.5f), n, kFontLabel, !has);
		}
		core::EditorLink* l = m ? &m->surface_->editor : nullptr;
		for (int k = 0; k < 4; k++) {
			bool lit = l ? l->actionState(kPlayActions[k]) != 0 : k == 2;
			key(vg, lx(RG::kPlayX + k * RG::kPlayPitch), 0.f, RG::kPlayW, RG::kKeyH, lit, rResin(), kPlayWords[k], kFontLabel);
		}
		key(vg, lx(RG::kOctX), 0.f, RG::kOctW, RG::kKeyH, false, rResin(), "\xE2\x88\x92", kFontLabel);
		key(vg, lx(RG::kOctX + RG::kOctPitch), 0.f, RG::kOctW, RG::kKeyH, false, rResin(), "+", kFontLabel);
		int oct = l ? l->actionState(pushspore::PA_OCT_UP) : 0;
		std::snprintf(n, sizeof(n), oct ? "OCTAVE %+d" : "OCTAVE", oct);
		text(vg, lx(RG::kOctX + (RG::kOctPitch + RG::kOctW) / 2.f), RG::kKeyLabelY - RG::kKeysY, n, kFontSection, oct ? rResin() : dim(),
		     NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
	}
};

// --- the sound: A, the morph, B, the scope and the bands ------------------------------------

struct SporeSound : widget::Widget {
	// (2026-11-20, perf GPU, 2) Two layers: BASE (A, B, the morph, the scope's
	// well, the names of the bands) again only when it changes; MOVING (the
	// traces, SC, the duck, the two meters) over it at 30 Hz at most while it
	// sounds. Nothing of BASE is drawn over what moves: the same picture. The
	// whole screen (its words) was painted again 30 times a second; and a silent
	// scope no longer paints as its ring turns.
	enum Part { P_ALL, P_BASE, P_MOVING };
	facade::FbCache cache{1.f / 30.f}, moveCache{1.f / 30.f};
	RM* m = nullptr;
	SporeSound() {
		cache.painter = [this](const DrawArgs& a) { paintPart(a, P_BASE); };
		moveCache.painter = [this](const DrawArgs& a) { paintPart(a, P_MOVING); };
	}
	void step() override {
		core::PaintSig g, mv;
		if (m) {
			const pushspore::Shown& s = m->surface_->shown;
			const std::memory_order r = std::memory_order_relaxed;
			for (int x : {s.famA.load(r), s.famB.load(r), s.filterA.load(r), s.filterB.load(r), s.edit.load(r), s.lfoFast.load(r)})
				g.addInt(x);
			for (float x : {s.morph.load(r), s.energy.load(r)})
				g.addFloat(x);
			bool wired = s.scWired.load(r);
			bool heard = false;
			for (int i = 0; i < pushspore::kScope && !heard; i++)
				heard = s.scope[i].load(r) != 0.f || (wired && s.scopeSc[i].load(r) != 0.f);
			if (heard) {  // where the ring is written matters only when it holds a sound
				mv.addInt(s.scopePos.load(r));
				mv.addBytes(s.scope, sizeof(s.scope));
				if (wired)
					mv.addBytes(s.scopeSc, sizeof(s.scopeSc));
			}
			mv.addBool(wired);
			for (float x : {s.subLevel.load(r), s.bodyLevel.load(r), s.duck.load(r)})
				mv.addFloat(x);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		moveCache.step(this, mv.h);
		Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1 || !m)
			return;
		if (!cache.draw(args))
			paintPart(args, P_BASE);
		if (!moveCache.draw(args))
			paintPart(args, P_MOVING);
	}
	void soundRow(NVGcontext* vg, float y, char which, int fam, int ft, bool list, NVGcolor c, bool edited) {
		using namespace cernes;
		// The letter in a small key, full when it is the one edited (In / Out).
		const float kx = 14.f;
		if (edited)
			rrect(vg, kx, y - 9.f, 18.f, 18.f, 4.f, c);
		else
			rstroke(vg, kx, y - 9.f, 18.f, 18.f, 4.f, alpha(c, 0.7f), 1.2f);
		char l[2] = {which, 0};
		text(vg, kx + 9.f, y + 0.5f, l, kFontLabel, edited ? rgb(0x15100B) : c, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		std::string name = familyName(fam);
		text(vg, kx + 28.f, y + 1.f, name.c_str(), kFontBig, c, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		float nw = width(vg, name.c_str(), kFontBig, 0.6f);
		std::string f = filterName(fam, ft, list);
		textCut(vg, RG::kColW - 14.f, y + 1.5f, f.c_str(), kFontScreen, dim(), RG::kColW - 14.f - (kx + 28.f + nw + 12.f), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, true);
	}
	void paint(const DrawArgs& args) { paintPart(args, P_ALL); }
	void paintPart(const DrawArgs& args, Part part) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushspore::Shown* s = m ? &m->surface_->shown : nullptr;
		const std::memory_order r = std::memory_order_relaxed;
		const bool base = part != P_MOVING, moving = part != P_BASE;
		const float sy = RG::kScopeY, sh = RG::kScopeH;
		if (base)
			paintBase(vg, s, r);
		if (moving)
			paintMoving(vg, s, r);
		if (base) {
			const float bx = RG::kBandsX;
			text(vg, bx + 9.f, sy + sh - 5.f, "SUB", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, bx + 37.f, sy + sh - 5.f, "BODY", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
	}
	void paintBase(NVGcontext* vg, const pushspore::Shown* s, std::memory_order r) {
		using namespace cernes;
		int famA = s ? s->famA.load(r) : spore::F_CMOS, famB = s ? s->famB.load(r) : spore::F_FMHOT;  // (v2-spore) the demo
		int edit = s ? s->edit.load(r) : 0;
		const int bits = s ? s->lfoFast.load(r) : 0;  // Surface::shownBits()
		soundRow(vg, RG::kRowAY, 'A', famA, s ? s->filterA.load(r) : 0, (bits & 4) != 0, kAmber, edit == 0);
		soundRow(vg, RG::kRowBY, 'B', famB, s ? s->filterB.load(r) : 2, (bits & 8) != 0, kRed, edit == 1);
		// The morph A <> B: the groove of the two colours, the dose (the trunk), the morph as it plays (a tick).
		float dose = s ? s->energy.load(r) : 0.3f, morph = s ? s->morph.load(r) : 0.3f;
		const float x0 = RG::kMorphX0, x1 = RG::kMorphX1, y = RG::kMorphY;
		rrect(vg, x0, y - 3.f, x1 - x0, 6.f, 3.f, nvgRGBA(0, 0, 0, 140));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, x0 + 1.f, y - 2.f, x1 - x0 - 2.f, 4.f, 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, x0, 0.f, x1, 0.f, alpha(kAmber, 0.85f), alpha(kRed, 0.85f)));
		nvgFill(vg);
		const float t0 = x0 + 9.f, t1 = x1 - 9.f;
		for (int k = 0; k <= 4; k++)
			vline(vg, t0 + (t1 - t0) * k / 4.f, y + 6.f, y + 9.f, ink(k == 2 ? 0.45f : 0.22f));
		if (std::fabs(morph - dose) > 0.01f)
			vline(vg, t0 + (t1 - t0) * clamp(morph, 0.f, 1.f), y - 8.f, y + 8.f, ink(0.8f));
		trunk(vg, t0 + (t1 - t0) * clamp(dose, 0.f, 1.f), y, 9.f, 0.5f, mix(kAmber, kRed, clamp(dose, 0.f, 1.f)), 0.5f);
		int b = clamp(static_cast<int>(std::lround(dose * 100.f)), 0, 100);
		text(vg, (x0 + x1) / 2.f, RG::kDoseY, string::f("A %d  \xC2\xB7  B %d", 100 - b, b).c_str(), kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
		text(vg, x0, RG::kDoseY, "A", kFontSection, kAmber, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		text(vg, x1, RG::kDoseY, "B", kFontSection, kRed, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);

		// The scope of the output, a held note standing still (from a rising zero crossing).
		const float sx = RG::kScopeX, sy = RG::kScopeY, sw = RG::kScopeW, sh = RG::kScopeH;
		rrect(vg, sx, sy, sw, sh, 4.f, nvgRGBA(0, 0, 0, 90));
		hline(vg, sx + 4.f, sx + sw - 4.f, sy + sh / 2.f, rResin(0.15f));
	}
	void paintMoving(NVGcontext* vg, const pushspore::Shown* s, std::memory_order r) {
		using namespace cernes;
		const float sx = RG::kScopeX, sy = RG::kScopeY, sw = RG::kScopeW, sh = RG::kScopeH;
		auto trace = [&](auto value, int n, NVGcolor c, float w) {
			nvgBeginPath(vg);
			for (int i = 0; i < n; i++) {
				float v = value(i);
				float x = sx + 4.f + (sw - 8.f) * i / (n - 1);
				float yy = sy + sh / 2.f - clamp(v / 10.f, -1.f, 1.f) * (sh / 2.f - 4.f);
				if (i == 0)
					nvgMoveTo(vg, x, yy);
				else
					nvgLineTo(vg, x, yy);
			}
			nvgStrokeColor(vg, c);
			nvgStrokeWidth(vg, w);
			nvgStroke(vg);
		};
		if (s) {
			int pos = s->scopePos.load(r);
			int start = pos;
			for (int i = 0; i < pushspore::kScope / 2; i++) {
				int a = (pos + i) % pushspore::kScope, bb = (pos + i + 1) % pushspore::kScope;
				if (s->scope[a].load(r) <= 0.f && s->scope[bb].load(r) > 0.f) {
					start = bb;
					break;
				}
			}
			int n = pushspore::kScope / 2;
			if (s->scWired.load(r))
				trace([&](int i) { return s->scopeSc[(start + i) % pushspore::kScope].load(r); }, n, alpha(kYellow, 0.55f), 1.f);
			trace([&](int i) { return s->scope[(start + i) % pushspore::kScope].load(r); }, n, rResin(), 1.5f);
			float duck = s->duck.load(r);
			if (s->scWired.load(r))
				text(vg, sx + sw - 6.f, sy + 8.f, "SC", kFontSection, kYellow, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			if (duck < 0.99f)
				rrect(vg, sx + 6.f, sy + 5.f, 44.f * (1.f - duck), 3.f, 1.5f, kYellow);
		}
		else
			trace([&](int i) { float p = i / 63.f; return 7.f * std::sin(p * 6.2832f * 2.f) * (1.f - 0.6f * p) + 2.f * std::sin(p * 6.2832f * 6.f); }, 64, rResin(), 1.5f);
		// The two bands.
		float sub = s ? s->subLevel.load(r) : 2.4f, body = s ? s->bodyLevel.load(r) : 1.6f;
		const float bx = RG::kBandsX, mh = sh - 16.f;
		meterV(vg, bx + 6.f, sy + 2.f, 6.f, mh, clamp(sub / 4.f, 0.f, 1.f), kAmber);
		meterV(vg, bx + 34.f, sy + 2.f, 6.f, mh, clamp(body / 4.f, 0.f, 1.f), kRed);
	}
};

/// A <> B with the mouse: drag = the dose of A and B (the touch strip, the
/// MACHINE tab's A<>B), double click = all A. It asks through the editor's
/// link (EA_SET of M_MORPH): the audio thread sets it, a drag one entry of Undo.
struct SporeMorph : widget::OpaqueWidget {
	RM* module = nullptr;
	float x0 = 0.f, x1 = 1.f;  // the travel, in the widget
	float value = 0.f;
	int gesture = 0;
	int g() const { return core::kEditGestureBase + 0x10000 + (gesture & 0xFFF); }
	void send() {
		if (module)
			module->surface_->editor.set(spore::M_MORPH, value, g());
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || !module)
			return;
		if (e.action == GLFW_PRESS) {
			gesture++;
			value = spore::clampf((e.pos.x - x0) / std::max(1.f, x1 - x0), 0.f, 1.f);
			send();
			e.consume(this);
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		float zoom = getAbsoluteZoom();
		value = spore::clampf(value + e.mouseDelta.x / (zoom > 0.f ? zoom : 1.f) / std::max(1.f, x1 - x0), 0.f, 1.f);
		send();
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (module)
			module->surface_->editor.end(g());
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		gesture++;
		value = 0.f;
		send();
		if (module)
			module->surface_->editor.end(g());
	}
};

// --- the editor of the panel ----------------------------------------------------------------
/// The buttons of the Push on SPORE (pushspore::PanelAction), in the bar
/// and in the tabs PAS and + SOUND.
enum SporeMenu { RM_LINES = 1000, RM_PATCH, RM_USER, RM_GENSTYLE, RM_MUTKIND };
const facade::EditorButton kSporeButtons[] = {
	{"UNDO", "Undo (sixteen levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	{"B>A", "B copied into A (Shift + In)", pushspore::PA_COPY_BA, facade::EB_BUTTON, -1, 0, false},
	{"A>B", "A copied into B (Shift + Out)", pushspore::PA_COPY_AB, facade::EB_BUTTON, -1, 0, false},
	{"MUTATE", "MUTATE the pattern (New)", pushspore::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"DICE", "Another seed for MUTATE", pushspore::PA_DICE, facade::EB_BUTTON, -1, 0, false},
	{"ANCHOR", "MUTATE: back to the anchor, the line before the variations (Delete + New)", pushspore::PA_ANCHOR, facade::EB_BUTTON, -1, 0, false},
	{"GEN", "GEN: a new line by the GEN settings, SEQ:GEN (Shift + New)", pushspore::PA_GEN, facade::EB_BUTTON, -1, 0, false},
	{"x2", "The pattern twice (Double)", pushspore::PA_DOUBLE, facade::EB_BUTTON, -1, 0, false},
	{"QUANT", "Micro-timing back on the grid (Quantize)", pushspore::PA_QUANTIZE, facade::EB_BUTTON, -1, 0, false},
	// (2026-11-20, CERNES) LATCH, ROLL, SEQ, ACCENT and OCT - + left the bar: they
	// are keys under the pattern screen (PLAY, OCTAVE), and the bar's words were cut.
	{"LINES", "The 24 typical lines (PATTERNS)", RM_LINES, facade::EB_MENU, -1, 0, false},
	{"PATCH", "The factory patches (Browse): the sound, Shift + click = with its line", RM_PATCH, facade::EB_MENU, -1, 0, false},
	{"USER", "Your bank: save, load (User)", RM_USER, facade::EB_MENU, -1, 0, false},
	// PAS: what the row of PATTERNS does.
	{"STOP", "The line stops, back to the pattern (STOP)", pushspore::PA_LINE_STOP, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"COPY", "The line into the pattern (COPY)", pushspore::PA_LINE_COPY, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"T-LATCH", "The transposition stays (T-LATCH)", pushspore::PA_TLATCH, facade::EB_TOGGLE, core::TAB_PAS, 0, false},
	{"SYNC", "A line lands on the bar / the beat (SYNC)", pushspore::PA_SYNC, facade::EB_TOGGLE, core::TAB_PAS, 0, false},
	{"LINES", "The 24 typical lines", RM_LINES, facade::EB_MENU, core::TAB_PAS, 0, false},
	// PAS 2/2: GEN, the bass line generator.
	{"GEN", "GEN: a new line by the settings below (Shift + New)", pushspore::PA_GEN, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"STYLE", "GEN: a style, and a new line in it (Shift + New + a pad of the bottom row)", RM_GENSTYLE, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"MUT KIND", "MUTATE of one kind: notes, rhythm, accents and slides, fill, octaves (Shift + New + a pad of row 2)", RM_MUTKIND, facade::EB_MENU, core::TAB_PAS, 0, false},
	// + SOUND: FAM INIT of the sound shown.
	{"FAM INIT", "The sound shown from the start of its family (FAM INIT)", pushspore::PA_FAMINIT, facade::EB_BUTTON, core::TAB_PLUS, 0, true},
	{"B>A", "B copied into A", pushspore::PA_COPY_BA, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
	{"A>B", "A copied into B", pushspore::PA_COPY_AB, facade::EB_BUTTON, core::TAB_PLUS, 0, false},
};

facade::EditorConfig sporeEditor(RM* module) {
	facade::EditorConfig c;
	pushspore::Surface* s = module ? module->surface_.get() : nullptr;
	core::EditorLink* link = s ? &s->editor : nullptr;
	c.link = link;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); }, c.moreKey = [s] { return s->appMoreKey(); };
#endif
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushspore::jackTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.ins = s ? &s->ins : nullptr;
	c.insLocks = [](int, int) { return 1 | 4; };  // (28/12) SLOT A, its switches too
	c.element[0] = kAmber;
	c.element[1] = kRed;
	// (2026-11-19, CERNES) the wood and the cream of the panel, magnified 1.5:
	// one sub-page a row, its cells as wide as the room gives.
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x2E2620);
	c.tabDim = cernes::rgb(0x5E4434);
	c.liveInk = cernes::rgb(0xB8D08A);
	c.metrics.cellW = std::floor(((RG::kEditorW - 10.f) / RG::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	// The names of TONE 1 / TONE 2 follow the families: rebuilt when they change.
	c.key = [s]() {
		// (2026-11-05) and FX 4/4 DYN's SHOW (GLUE / DUCK).
		return s ? static_cast<uint32_t>(s->shown.famA.load() * 64 + s->shown.famB.load() + 4096 * s->shown.dynShow.load()) : 0u;
	};
	c.familyList = [](const core::EditCell& cell) {  // (familles)
		return cell.t.ref == spore::soundId(0, spore::S_FAMILY) || cell.t.ref == spore::soundId(1, spore::S_FAMILY) ? spore::kBodyTable.list() : core::families::List();
	};
	c.build = [s](core::EditorTable& t) {
		pushspore::editorBuild(t, s ? s->shown.famA.load() : spore::F_CMOS, s ? s->shown.famB.load() : spore::F_CMOS,
		                        s ? s->shown.dynShow.load() : spore::SHOW_GLUE);
#ifdef PUSHRACK_APP  // the sections FX:DYN shows one at a time, all of them for the page of the window
		auto o = std::make_unique<core::EditorTable>();
		for (int k = spore::SHOW_GLUE; k <= spore::SHOW_SENDS; k++) {
			pushspore::editorBuild(*o, s ? s->shown.famA.load() : spore::F_CMOS, s ? s->shown.famB.load() : spore::F_CMOS, k);
			t.also(*o);
		}
#endif
	};
	// The words of the Push, from what the surface published.
	neurotable::Shelf* shelf = s ? &s->tables : nullptr;  // (fm_wt)
	c.format = [link, shelf, s](const core::EditCell& cell, float v, char* out, size_t size) {
		int ref = cell.t.ref;
		if (ref >= 0 && ref < spore::kParamCount) {
			float k[spore::kParamCount];
			for (int i = 0; i < spore::kParamCount; i++)
				k[i] = link ? link->shown(i) : spore::spec(i).def;
			pushspore::Surface::valueTextIn(k, ref, v, out, size, s ? s->shown.lfoFast.load() : 0);  // (lot 0812F) FAST
		}
		else if (ref == pushspore::kEditExtra + pushspore::X_GKICK) {
			// The kick GEN hears: FORET's, or four to the floor.
			char k[16];
			pushspore::extraText(pushspore::X_GKICK, v, k, sizeof(k));
			std::snprintf(out, size, "%s %s", k, link && link->actionState(pushspore::PA_GEN) ? "FORET" : "4/4");
		}
		else if (ref >= pushspore::kEditExtra && ref < pushspore::kEditExtra + pushspore::X_COUNT)
			pushspore::extraText(ref - pushspore::kEditExtra, v, out, size);
		else if (ref == pushspore::kRackNrgRef)  // (2026-11-05) RACK NRG: OFF, ENERGY, A<>B
			std::snprintf(out, size, "%s", pushspore::kRackNrgNames[std::max(0, std::min(pushspore::RN_COUNT - 1, static_cast<int>(std::lround(v))))]);
		else if (ref >= pushspore::kSonRef && ref < pushspore::kSonRef + spore::SN_COUNT)  // (2026-11-05) sends, glue, duck
			spore::sonText(ref - pushspore::kSonRef, v, out, size);
		else if (ref == pushspore::kChordFollowRef)  // (2026-11-05) wave 3: chord follow
			std::snprintf(out, size, "%s", core::kChordFollowNames[std::max(0, std::min(core::CF_COUNT - 1, static_cast<int>(std::lround(v))))]);
		else if (ref == pushspore::kChordSrcRef)
			std::snprintf(out, size, "%s", core::kChordSourceNames[std::max(0, std::min(core::CS_COUNT - 1, static_cast<int>(std::lround(v))))]);
		else if (ref >= pushspore::kDrvTypeRef && ref < pushspore::kDrvTypeRef + 2)  // (2026-11-23, v1 drives) HARD>F, F>HARD...
			pushspore::drvTypeText(static_cast<int>(std::lround(v)), out, size);
		else if (ref == pushspore::kOutSafeRef)  // (2026-11-12) OUTPUT: RAW, SAFE
			std::snprintf(out, size, "%s", pushspore::kOutSafeNames[v >= 0.5f ? 1 : 0]);
		else if (ref >= pushspore::kLfoPlusRef && ref < pushspore::kLfoPlusRef + 2 * spore::LP_COUNT)  // (2026-11-12) LFO+
			spore::lfoPlusText((ref - pushspore::kLfoPlusRef) % spore::LP_COUNT, v, out, size);
		else if (ref >= pushspore::kSubXRef && ref < pushspore::kSubXRef + 2 * spore::SX_COUNT)  // (2026-11-13) SUB+
			spore::subXText((ref - pushspore::kSubXRef) % spore::SX_COUNT, v, out, size);
		else if (ref == pushspore::kLayerRef)  // (2026-11-13) LAYER: MORPH, STACK
			std::snprintf(out, size, "%s", spore::kLayerNames[spore::clampi(static_cast<int>(std::lround(v)), 0, spore::kLayerModes - 1)]);
		else if (pushspore::yIsTable(pushspore::yIndex(ref))) {  // (fm_wt) FACTORY, or the slot and its file
			const int src = static_cast<int>(std::lround(std::max(0.f, v)));
			if (src > 0 && shelf)
				std::snprintf(out, size, "%s", shelf->label(src - 1).c_str());
			else
				spore::tableSrcText(src, out, size);
		}
		else if (int y = pushspore::yIndex(ref); pushspore::yIsFm(y))  // (fm_wt) FM by another machine
			spore::fmText(pushspore::yFmSlot(y), pushspore::Surface::fmFromPanel(y, v), out, size);
		else if (int y = pushspore::yIndex(ref); pushspore::yIsNat(y)) {  // (1.5) the family's own, as the Push writes them: they all said "off"
			const int snd = pushspore::ySound(y), k = (y - 2) % spore::kNatMax;
			const int fam = s ? (snd ? s->shown.famB.load() : s->shown.famA.load()) : 0;
			spore::natText(fam, k, spore::natValue(fam, k, v), out, size);
		}
		else if (int y = pushspore::yIndex(ref); pushspore::yIsFmx(y) && pushspore::yFmxSlot(y) == spore::FX_XRATIO) {  // as its MODE plays it
			const float mode = link ? link->shown(pushspore::yRef(pushspore::yFmx(pushspore::ySound(y), spore::FX_XMODE))) : 0.f;
			racine::xmod::ratioText(racine::xmod::clampMode(mode), v, out, size);
		}
		else if (int y = pushspore::yIndex(ref); pushspore::yIsFmx(y))  // RATIO .. P.TIME, FAST, FOLD, X-MOD
			spore::fmxText(pushspore::yFmxSlot(y), v, out, size);
		else if (ref == pushspore::kGenTargetRef)  // (2026-11-13) GEN's TARGET
			std::snprintf(out, size, "%s", spore::kGenTargetNames[std::max(0, std::min(spore::GT_COUNT - 1, static_cast<int>(std::lround(v))))]);
		else if (ref == pushspore::kSubKeyRef)  // SUB KEY: NOTE, ROOT
			std::snprintf(out, size, "%s", spore::kSubKeyNames[v >= 0.5f ? 1 : 0]);
		else
			std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off");
	};
	// (29/12) What this sound does not read: dim, and the words say why.
	c.idle = [link](const core::EditCell& cell, char* why, size_t size) {
		const char* w = link ? pushspore::deafWhy(cell.t.ref, [link](int r) { return link->shown(r); }) : nullptr;
		if (!w)
			return false;
		std::snprintf(why, size, "%s", w);
		return true;
	};
	c.buttons = kSporeButtons;
	c.buttonCount = static_cast<int>(sizeof(kSporeButtons) / sizeof(kSporeButtons[0]));
	c.buttonLabel = [](int id, int state, char* out, size_t size) {
		if (id == pushspore::PA_OCT_DOWN || id == pushspore::PA_OCT_UP) {
			std::snprintf(out, size, "OCT%s %+d", id == pushspore::PA_OCT_UP ? "+" : "-", state);
			return true;
		}
		return false;
	};
	c.buttonMenu = [module, link](int id, ui::Menu* menu) {
		if (!link)
			return;
		if (id == RM_LINES) {
			int now = link->actionState(pushspore::PA_LINE);
			for (int i = 0; i < spore::kLineCount; i++)
				menu->addChild(createCheckMenuItem(std::string(spore::kLines[i].name) + "  (" + spore::kLines[i].style + ")", "",
				                                   [link, i]() { return link->actionState(pushspore::PA_LINE) == i; },
				                                   [link, i]() { link->act(pushspore::PA_LINE, i); }));
			menu->addChild(createMenuItem("Stop the line", now >= 0 ? "STOP" : "", [link]() { link->act(pushspore::PA_LINE_STOP); }));
		}
		else if (id == RM_PATCH) {
			for (int i = 0; i < spore::factory().count; i++) {
				const spore::FactoryPatch& p = spore::factory().p[i];
				if (i % 8 == 0 && i / 8 < spore::kFactoryPages)  // the pages of Browse, eight each
					menu->addChild(createMenuLabel(spore::kFactoryPageNames[i / 8]));
				menu->addChild(createCheckMenuItem(std::string(p.name) + "  (" + p.style + ")", "",
				                                   [link, i]() { return link->actionState(pushspore::PA_PATCH) == i; },
				                                   [link, i]() { link->act(pushspore::PA_PATCH, i | (APP->window->getMods() & GLFW_MOD_SHIFT ? pushspore::Surface::kPickLine : 0)); }));
			}
		}
		else if (id == RM_GENSTYLE) {
			for (int i = 0; i < spore::GS_COUNT; i++)
				menu->addChild(createCheckMenuItem(std::string(spore::kGenStyleNames[i]) + "  (" + spore::kGenStyleWhat[i] + ")", "",
				                                   [link, i]() { return link->actionState(pushspore::PA_GEN_STYLE) == i; },
				                                   [link, i]() { link->act(pushspore::PA_GEN_STYLE, i); }));
		}
		else if (id == RM_MUTKIND) {
			for (int k = 0; k < spore::kMutPads; k++) {
				int kind = spore::kMutPadKind[k];
				menu->addChild(createMenuItem(spore::kMutKindNames[kind], string::f("Shift + New + row 2, pad %d", k + 1),
				                              [link, kind]() { link->act(pushspore::PA_MUTATE_KIND, kind); }));
			}
			menu->addChild(createMenuItem("Back to the anchor", "Delete + New", [link]() { link->act(pushspore::PA_ANCHOR); }));
		}
		else if (id == RM_USER && module) {
			menu->addChild(createMenuItem("Save what is edited (USER nn)", "User", [link]() { link->act(pushspore::PA_USER_SAVE); }));
			int n = module->userBank_.count();
			if (n > 0)
				menu->addChild(new MenuSeparator);
			for (int i = 0; i < n; i++)
				menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
		}
	};
	return c;
}

const facade::Help kSporeHelp = {
	"SPORE: the machine of leads that scream, for the Push. A BODY of many families "
	"(CMOS, SYNTHI, FM, chaos, chips...) with its CRY and its DIRT, through many filters, a SUB under it; row 8 of the pads held = SCREECH, DIVE, SIREN and the others; two sounds A and B with an LFO each, the touch strip morphs from one to the other.",
	"No cable needed: heard through Push Core. V/OCT and GATE (or a Chords next door) play it; SC IN ducks it.",
	{
		"In / Out = edit A / B; strip = the dose A<>B. (Lit = the one edited, named on the display: A:REESE; the header says the dose, "
		"A70 B30, when B is in; the morph of the panel, between A and B, sets it with the mouse.) Shift + In = B copied into A, "
		"Shift + Out = A into B (Undo).",
		"Note = KEYS, Clip = STEP, Track = PATTERNS, Device = the eight tabs. Scene buttons = the 32 scenes (A1-D8: the buttons = the rack's page shown): tap = there on the next bar, "
		"Shift + tap = now, hold = store (empty, or the one edited); AUTO STORE on (MACHINE tab): a scene left keeps its sound, Undo takes it back. Strip = A<>B, Shift + strip = bend. Undo: sixteen levels, Shift + Undo = redo.",
		"KEYS: a keyboard in the mood, one note at a time (priority, legato slide). Lower row: LATCH, PRIO, LEGATO, ROLL, "
		"FIGURE, SEQ, TRANSP, PRESS. A rolling line: ROLL (or hold Repeat) and one pad.",
		"STEP (the grammar of every machine): rows 8-5 = 32 steps, rows 4-1 = a keyboard. Lower row: PAGE < >, LEN - +, REST, TIE, OCT - +. "
		"Tap = a note, a short tap on a note = erased, Shift + step = soft (40), Fixed Length + step = last step, Duplicate + step + step = copy, "
		"a step held + a step further = tie. A step held: the encoders are NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE, Accent = its accent, "
		"the row COND PROB RATCH EARLY LATE (the display: st5 held: ATTRS). With Device open, a step held + an encoder of a tab = its lock "
		"(st5 held: LOCKS). No step held: the encoders are the notes of the cursor's row. Record, clock stopped = step record.",
		"GEN, a bass line at once: Shift + New (let go) = a new line in the pattern edited, by the settings of SEQ:GEN: STYLE (ROLLING, "
		"ACID, OFFBEAT, DUB, FUNK, TECHNO, REESE, TRAP), DENSITY, ACCENTS, SLIDES, RANGE, SWING, KICK, MUTATE (how much New changes). "
		"Shift + New + a pad of the bottom row = that style, at once. Turning a setting re-shapes the line GEN drew (same seed). KICK: "
		"AVOID = no note on the kick, WITH = notes on it, AUTO = the style's choice; the kick is FORET's when one plays, else 4/4. "
		"Always in Core's mood; Undo takes it back. New alone = MUTATE, as ever.",
		"PATTERNS: 24 typical lines on the right, transposed by the left half; COPY puts a line into the pattern.",
		"(lot 0312) Two engines of FAMILY (group CHAOS and the voices): CHAOS, an attractor on the "
		"note (TONE 1 Chaos: a cycle .. the full band, TONE 2 Lock: free .. on the note; NATIVE Attract ROSSLER CHUA LOGISTIC, Smooth); "
		"PULSAR, a formant pulse each period, the voice (TONE 1 Formant, TONE 2 Duty; NATIVE Mode PULSAR / VOSIM, Formant TRACK / FIXED, "
		"Window, Mask, Decay, Env>Fmt). GEN SOUND: CHAOS in DARKPSY, INDUS, FOREST; PULSAR in GOA, AMBIENT CRY, PSYCHILL.",
		"(lot 0312) After them: VIRUS and WASP, RACINE's two as a lead (VIRUS: TONE 1 Shape, TONE 2 Osc 2; WASP: TONE 1 Pitch 2, TONE 2 Osc 2; "
		"their natives as in RACINE), BYTEBEAT, one-line formulas of 8-bit integers, the note in them, their rhythm on Core's tempo "
		"(TONE 1 Formula: sixteen, TONE 2 Shift: the pattern quicker; NATIVE Op OWN AND OR XOR ADD, Flip, Rate 1/4 .. 4, Bits, Smooth; no FM). "
		"Then THEREMIN: two RF oscillators beating (TONE 1 Timbre: a sine .. rich, TONE 2 the hand's vibrato; NATIVE Vib Rate, Vib Wait, "
		"Formant, Range 1-3 OCT, Snap FREE .. CALE, Hand): the pad starts the note, the touch strip is the pitch hand (up to Range octaves), "
		"the pad's pressure the volume hand; Shift + strip = A<>B. GEN SOUND: VIRUS in GOA, FULL-ON; WASP in TEKNO, HARDTEK; BYTEBEAT "
		"in HITECH, INDUS; THEREMIN in AMBIENT CRY, PSYCHILL, DOWNTEMPO.",
		"(lot 0412) After them: RACINE's three rare ones as a lead, their natives as in RACINE: POLIVOKS (TONE 1 Wave 1, TONE 2 Gen 2), "
		"KOBOL (TONE 1 Wave: the knob triangle .. pulse, TONE 2 VCO 2), XPANDER (TONE 1 Width, TONE 2 VCO 2; its own filter of fifteen modes, "
		"NATIVE Mode) with its whole matrix on SOURCE:MATRIX: 20 slots, 5 LFOs, 5 DADSR, 4 ramps, the lag; encoder 1 the view, 2 the slot "
		"/ LFO / ENV / RAMP, 3-7 its settings, Shift fine. GEN SOUND: POLIVOKS in DARKPSY, HARD TECHNO; KOBOL in TRIBE, DOWNTEMPO; XPANDER "
		"in AMBIENT CRY, FOREST, with a matrix drawn.",
		"FAMILY goes by groups: a turn stays in the group, then goes on to the next one; Shift + turn = the next group; a click on the cell = a menu a group. "
		"(lot 2412) The new ones of FAMILY, each with its own filter: BENJOLIN, two oscillators and the shift register one clocks and the other feeds, "
		"its steps back into both (TONE 1 Osc 2, TONE 2 Rungler; NATIVE Run 2, Run Filt, Sweep, Out, Loop: the pattern turns round, Clock); SYRINX, a "
		"low-pass and two resonant band-passes wired four ways (TONE 1 Peaks, TONE 2 VCO 2; NATIVE Wire, Peak Gap, Peak Q, Wave, Detune, Ring-Noi): it "
		"talks; SID, three voices of the 6581 (TONE 1 Width, TONE 2 Voices; NATIVE Wave, Mod, Voice 3, Filter, Arp, Grit); OSCAR, waves of 24 "
		"harmonics and two filters pulled apart (TONE 1 Wave, TONE 2 Osc 2; NATIVE Mode, Separat, Overdrv, Duo: the second note, Detune, PWM).",
		"(lot 2412) The basses at the end of FAMILY: DEVIL, the 303 of ACID as the Devil Fish opens it (NATIVE Overdrv, Sweep, Acc Dec, Muffler, "
		"HiReso, Filt FM; KEY TRK its filter tracking, A DECAY its VEG); MONOMACH, eleven machines of the Monomachine (Model, Width, Extra, Motion, "
		"Bits); MOTHER32 (VCF LP or HP, Width, LFO Rate, LFO>Frq, LFO>PW, Feedbk); SUB 37 (MultiDrv, Slope, Osc2 Frq, Sync, Sub, Feedbk); MBRUTE "
		"(Mode, Brute, Mix, Overtone, Sub>5th, Width). TAURUS: NATIVE Minitaur, its squares, its sync, VCO 2 an octave either way.",
		"(lot 2412) After them the digital and complex oscillators: MACRO, Mutable Plaits, ten models on one encoder (TONE 1 Timbre, TONE 2 Morph; NATIVE Model WSHAPE HARMO CHORD SWARM NOISE PARTICL "
		"TERRAIN CHIP PHASE ARP (each note takes the next one of a chord), Harmo, Aux: the module's second output, Env>Tim, Env>Mor); MACRO B, Mutable Braids, "
		"nineteen models in four families (Shift + turn = the next family; TONE 1 Timbre, TONE 2 Color; NATIVE Model, Bits, Rate, Env>Tim, Env>Col; FLUTED starts at the E over the middle C: a lower note sounds an octave or two up; BOWED sings its octave); LOQUEL, the Loquelic Iteritas (TONE 1 Damp, TONE 2 Morph; NATIVE Algo VO SS PM, "
		"Pitch A, Mod, Fold, Sync, Env>Dmp); MANIS, the Manis Iteritas (TONE 1 Smash, TONE 2 Saw Mod; NATIVE Mode, Profund, Bash, Decay, LPF); CURSUS, "
		"the Cursus Iteritas, a spectrum moved as one (TONE 1 Center, TONE 2 Width; NATIVE Set FOURIER DAUBECH WALSH, Struct, Tilt, Edge, Fold, Env>Cen); "
		"HERTZ, the Hertz Donut (TONE 1 Amount, TONE 2 Break: the discontinuity; NATIVE Dest TZ FM PHASE TIMBRE AM, Mod Pit, Shaper, Wave, Env>Amt); "
		"PISTON, the Piston Honda (TONE 1 X, TONE 2 Y in a cube of waves; NATIVE Z, Osc 2, Pitch 2, Unison, Drive, Env>X); SHIFTER, the "
		"Shapeshifter (TONE 1 Shape 1, TONE 2 Shape 2; NATIVE Combo: how the two meet, Bank, Ratio, Fold: the amount of FOLDED DIODE COMPAR, Echo, Chord: oscillator 1 in eight copies); CLUSTER, the Ensemble Oscillator, sixteen sines on the notes of a scale "
		"(TONE 1 Spread, TONE 2 Warp; NATIVE Scale, Balance, Cross: the FM of the lowest or the highest on the others, Twist, Shape: the pair of shapers, Detune). GEN draws them in its styles.",
		"(lot 2512) BLIPPOO, the Blippoo Box: two chaotic oscillators strike two peaks that stand on harmonics of the note (TONE 1 Rate, TONE 2 Rungler; "
		"NATIVE Peak, Gap, Rate 2, Sweep, Twist, Leap: the peaks jump); PUNK, the Atari Punk Console (TONE 1 Length, TONE 2 the second one; NATIVE Top, "
		"Steps: ALL walks the undertones, OCTAVES keeps the note, FREE; Detune, Env>Len, Speaker); SPELL, a talking toy by linear prediction (TONE 1 "
		"Clock, TONE 2 Bend: the circuit bent; NATIVE Phrase, Read: SING a vowel, WORD a word a note, PHRASE, RANDOM, LOOP; Speed, Rough, Breath, "
		"Buzz); MOUTH, the home computer's voice of 1982 (TONE 1 Mouth, TONE 2 Throat; NATIVE Phrase, Read, Speed, Bits, Bend, Breath).",
		"(2026-12-25) TRAVELER, the Korg 700S (TONE 1 Wave: triangle, square, saw, CHORUS I, CHORUS II; TONE 2 Osc 2; NATIVE HiPass: the lower lever of the "
		"Traveler, which follows Cutoff, Osc2 Frq, Ring, Noise, Bend: the note slides up into its pitch, Speed of the choruses); CS-30, the Yamaha CS-30 "
		"and its two filters (TONE 1 Wave, TONE 2 Osc 2; NATIVE Route PAR SPLIT SERIES, Mode 1, Mode 2 LP BP HP, Gap: the second filter in octaves from "
		"Cutoff, Env 2: the contour on it, up or down, Ring).",
		"(2026-12-25) The sound chips of the home computers. BUZZER, the envelope of the YM2149 as an oscillator (TONE 1 Gate: how far its square shuts it, "
		"TONE 2 Sync; NATIVE Shape, Square: the interval, Beat, PWM, Env>Syn, Noise). FM DAC, the YM2612 and its 9-bit converter (TONE 1 Index, TONE 2 "
		"DAC: the grain, that grows as the note dies; NATIVE Algo, Ratio, Feedbk, Mod Dec, SSG: the modulators go round, Env>Idx). RASP, the POKEY (TONE 1 "
		"Beat: the third channel's distance, TONE 2 Chan 2; NATIVE Shape: the shift registers, Cycle 15 5 3, HiPass, Interval, Crush, Env>Pha). CHAIN, the "
		"functions of VAST that bend a wave (TONE 1 Drive, TONE 2 Blend; NATIVE Algo, Source, Damp, Ratio, Offset, Env>Drv). 1 BIT, a wire that is up or "
		"down (TONE 1 Width, TONE 2 Phaser; NATIVE Mode PIN XOR TURN, Chord, Sweep, Detune, Speaker, Env>Wid). GENDY, Xenakis's stochastic synthesis (TONE 1 "
		"Amp, TONE 2 Time: how far the points walk; NATIVE Points, Law, Speed, Smooth, Lock: 0 lets the pitch walk too, Env>Amp). GEN draws them in every style.",
		"Device: SOURCE (2/2 = SUB), FILTER, AMP, FX (echo, glue, duck), MOD (LFO, pressure), SEQ, MACHINE, + = SOUND (the families "
		"on the pads, row 6 the filter; Shift held = their second page: CZ PD, EASEL, X-MOD and the filters JUPITER to BANDPASS), as tabs on "
		"the row above the pads; Device again = the next sub-page. Hold a step + turn = its lock (Delete too = unlock). "
		"Add Effect = FX. Browse: the factory patches, in pages by style, User in Browse = your own; User = save what you edit (USER 01...).",
		"THE PANEL (CERNES, 72 HP). Top left, the pattern screen: 64 steps as discs (of 128: the half of the Push's page) (the bigger, the louder; red / amber / yellow = under / in / "
		"above the root's octave), each note named, a tie a bar, a slide a yellow glide to the next step, a white dot = locks; only the rows the "
		"length needs. Its first line: the pattern (or the line) that plays, the view, the sound; at the right the step under the mouse (note, "
		"velocity, probability, condition, ratchet, accent, slide, locks), else the length and the note that plays.",
		"The steps with the mouse, the grammar of every machine: click = a note (the pen's) / erased, Shift + click = a soft "
		"note (velocity 40) or back to 100, Alt + click = the last step, " RACK_MOD_CTRL_NAME " + drag = the step copied where it is let go, wheel = its note a degree (Shift: an octave), right click = note, "
		"octave, accent, slide, tie (or from the note before), rest, velocity, length, probability, condition, micro-timing, ratchet, envelope, copy / "
		"paste, clear, its locks in the editor, last step, page on the Push. Undo at the Push takes each click back.",
		"Under the screen: the 32 scenes (A1-D8: the buttons = the rack's page shown) (click = next bar, Shift + click = now, held = store (if empty or edited), right click = go, store, replace, copy, clear, chain; SEQ CHAIN encoder 8 = the chain plays the NOTES or the whole SCENE), "
		"LATCH ROLL SEQ ACCENT (lit = on) and OCT - + (the octave written under them): the same as the editor's bar.",
		"Top right, the sound: A and B, their family big in their colour (amber, red) and their filter; the key A / B full = the one edited. "
		"Between them A <> B: drag = the dose (the touch strip), double click = all A; the white tick = the morph as it plays. Under it the "
		"scope of the output (the side chain yellow over it when SC IN is patched, the yellow bar = how much it ducks) and the two bands, SUB and BODY.",
		facade::kEditorHelp,
		facade::kInitHelp,
		"SPORE's editor (bottom left): the bar = UNDO, REDO, B>A, A>B, MUTATE, DICE, ANCHOR, GEN, x2, QUANT, LINES, PATCH, USER "
		"(save, load); LATCH ROLL SEQ ACCENT and OCT - + are the keys under the pattern screen. SEQ adds STOP, COPY, T-LATCH, SYNC, GEN, STYLE (and the GEN settings, SEQ:GEN); + SOUND adds FAM INIT. A step's locks: right click on the step > Locks, then turn in the editor.",
		"The bay (bottom right): MOD IN 1-4 with their target under the jack and their AMOUNT under it, CV OUT 1-2 with their source; "
		"IN = V/OCT, GATE, ACCENT, SC IN; MIX = L, R; then CV and GATE (the notes played), SUB and BODY (the two bands, dry of the insert), SEND "
		"(what the echo takes). An output wears two rings.",
		"FM BY ANOTHER MACHINE, no cable: SOURCE:FM (Device on SOURCE, the editor's SOURCE tab): FM From = the machine whose sound moves the pitch of the body "
		"(or VOX IN of ORAGE), FM Amt = how much (50% of the note at half way, 100% at 71, 200% at the top; the note itself stays in tune), FM Tone = a low pass on what is heard of "
		"the machine (open at the top). Of sound A and of sound B; never on the SUB. Amt and Tone: MOD, LEARN, LIVE, a step's lock, automation; From: a step's lock. "
		"SUB 808, TAURUS, PLONK, BASIMILUS and BASS GTR take no FM (the display says so). BOUNCE says no while it plays.",
		"YOUR WAVETABLES IN NEURO: SOURCE:TABLE (the page after FM; the editor's SOURCE tab). Put WAV files in Documents/PushRack/Wavetables (folders are fine). Table Src = FACTORY "
		"(TONE 2 chooses) or USER 1 to 8, eight slots shared by the machine's scenes; A and B each choose theirs (a step's lock too). File = the next file of the folder into that slot "
		"(on FACTORY: into the first empty one); Delete + File = the slot emptied. Cycle = how the file is cut: AUTO (Serum's own mark, else 2048), 256, 512, 1024, 2048, ONE. "
		"Also: right click > Wavetables, or drop a WAV on the panel. WAV mono or stereo (L and R averaged), 16, 24, 32 bits or float, up to 256 cycles. A refused file says why and "
		"the table of before plays on. Saving the patch keeps a copy of each file with it; a file found nowhere = MISSING, NEURO plays the factory table.",
		facade::kModHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
		"SPORE's insert (in the title band): PRE = on the mix after the glue, before the echo (the echo repeats the insert's sound); POST = at the output, "
		"after the echo. SUB OUT and BODY OUT stay dry; SEND takes what the echo takes.",
		"SPORE's targets: every control of the tabs, of sound A or of sound B (A:CUTOFF, B:LFODEPTH) or of the machine (VOLUME). "
		"CV OUT sources: LFO (A's and B's as the morph mixes them), ENERGY, MORPH (a scene gliding in, 0 V at rest), FILT ENV, AMP ENV, "
		"PITCH (1 V/oct), GATE, ACCENT, or a control.",
	},
	true,
};

}  // namespace

struct SporeWidget : ModuleWidget {
	typedef Spore M;
	bool roomMade = false;  // look::makeRoom, once
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(sporeId());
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

	SporeWidget(Spore* module) {
		setModule(module);
		box.size = Vec(RG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { sporePaint(vg); });
		look::addTag(this, module, Vec(RG::kW - cernes::kMargin - 250.f, 10.f), 250.f);
		// The insert, in the band: its effect named, a click = the menu (facades/InsertMenu.hpp).
		facade::InsertLabel* il = facade::addInsert(this, module ? &module->surface_->ins : nullptr, Vec(RG::kW - cernes::kMargin - 250.f - 90.f, 18.f), cernes::ink(), 150.f);
		il->prefix = "INSERT";

		SporeScreen* screen = new SporeScreen;
		screen->m = module;
		screen->box.pos = Vec(RG::kScreenX, RG::kScreenY);
		screen->box.size = Vec(RG::kScreenW, RG::kScreenH);
		addChild(screen);
		facade::addPatternButton(this, Vec(RG::kScreenX + RG::kScreenW - 14.f - facade::kPatternButtonW, RG::kScreenY + 9.f), cernes::ink(), rResin());
		SporeKeys* keys = new SporeKeys;
		keys->m = module;
		keys->box.pos = Vec(RG::kScreenX, RG::kKeysY);
		keys->box.size = Vec(RG::kScreenW, RG::kKeyLabelY + 7.f - RG::kKeysY);
		addChild(keys);
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(RG::kSceneX, RG::kKeysY), Vec(8 * RG::kScenePitch, RG::kKeyH), 0.f, RG::kScenePitch);

		look::addEditor(this, sporeEditor(module), Vec(RG::kEditorX + 5.f, RG::kEditorY + 4.f), Vec(RG::kEditorW - 10.f, RG::kEditorH - 8.f), RG::kEditorZoom);

		SporeSound* sound = new SporeSound;
		sound->m = module;
		sound->box.pos = Vec(RG::kColX, RG::kSoundY);
		sound->box.size = Vec(RG::kColW, RG::kSoundH);
		addChild(sound);
		SporeMorph* morph = new SporeMorph;
		morph->module = module;
		morph->box.pos = Vec(RG::kColX + RG::kMorphX0, RG::kSoundY + RG::kMorphY - 11.f);
		morph->box.size = Vec(RG::kMorphX1 - RG::kMorphX0, 22.f);
		morph->x0 = 9.f;
		morph->x1 = morph->box.size.x - 9.f;
		addChild(morph);

		// The bay: MOD IN 1-4 (target under, AMOUNT under it), CV OUT 1-2; IN, MIX; the outputs.
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushspore::jackTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(RG::bayCol(i), RG::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, M::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, RG::kBayLabelY));
			look::addKnob(this, Vec(c.x, RG::kBayTrimY), M::MODAMT_PARAM + i, cernes::kKnobTrim, rResin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(RG::bayCol(4 + o), RG::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, M::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, RG::kBayLabelY));
		}
		const int ins[4] = {M::VOCT_INPUT, M::GATE_INPUT, M::ACCENT_INPUT, M::SIDECHAIN_INPUT};
		for (int i = 0; i < 4; i++)
			look::addJack(this, Vec(RG::bayCol(i), RG::kRow2JackY), ins[i], false);
		look::addJack(this, Vec(RG::bayCol(4), RG::kRow2JackY), M::LEFT_OUTPUT, true);
		look::addJack(this, Vec(RG::bayCol(5), RG::kRow2JackY), M::RIGHT_OUTPUT, true);
		const int outs[5] = {M::CV_OUTPUT, M::GATE_OUTPUT, M::SUB_OUTPUT, M::BODY_OUTPUT, M::SEND_OUTPUT};
		for (int i = 0; i < 5; i++)
			look::addJack(this, Vec(RG::outCol(i), RG::kRow3JackY), outs[i], true);
	}

	void appendContextMenu(ui::Menu* menu) override {
		Spore* m = dynamic_cast<Spore*>(module);
		if (!m)
			return;
		facade::appendMenu(menu, m, kSporeHelp);
		// The editor: follow the tab the Push shows (saved with the patch).
		core::EditorLink* link = &m->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
		// A click loads the patch, as Browse does on the Push (on the audio
		// thread: Spore::menuPatch), its line with Shift or into an empty pattern; Undo
		// on the Push takes it back.
		for (const bool line : {false, true})
			menu->addChild(createSubmenuItem(line ? "Factory patch with its line" : "Factory patch", "", [m, line](ui::Menu* sub) {
				for (int i = 0; i < spore::factory().count; i++) {
					const spore::FactoryPatch& p = spore::factory().p[i];
					sub->addChild(createCheckMenuItem(std::string(p.name) + "  (" + p.style + ")", "",
					                                  [m, i]() { return m->surface_->sound == i; },
					                                  [m, i, line]() { m->menuPatch.store(i | (line || (APP->window->getMods() & GLFW_MOD_SHIFT) ? pushspore::Surface::kPickLine : 0), std::memory_order_release); }));
				}
			}));
		facade::addLiveMenu(menu, &m->surface_->liveSet, &pushspore::jackTable(), m);
		facade::addTablesMenu(menu, m, &m->surface_->tables, "NEURO");  // (fm_wt)
#ifdef PUSHRACK_APP
		menu->addChild(createMenuItem("The two sounds change places", "", [link]() { link->act(pushspore::PA_SWAP_AB); }));
		menu->addChild(createSubmenuItem("Your keys", "", [link](ui::Menu* sub) {  // (29/12) the keys PLAY of the panel, for the page
			auto one = [&](const char* text, int action) {
				sub->addChild(createCheckMenuItem(text, "", [link, action]() { return link->actionState(action) == 1; }, [link, action]() { link->act(action); }));
			};
			one("Held notes stay", pushspore::PA_LATCH);
			one("What you hold repeats", pushspore::PA_ROLL);
			one("Every note accented", pushspore::PA_ACCENT);
		}));
#endif
	}
	/// (fm_wt) A WAV dropped on the panel: a wavetable for the sound the editor shows.
	void onPathDrop(const PathDropEvent& e) override {
		Spore* m = dynamic_cast<Spore*>(module);
		if (m)
			for (const std::string& path : e.paths)
				if (string::lowercase(system::getExtension(path)) == ".wav") {
					if (!m->tableForSound(m->surface_->editor.panelElement.load(), path))
						osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "USER 1 to 8 are full: empty one first (right click > Wavetables).");
					e.consume(this);
					return;
				}
		ModuleWidget::onPathDrop(e);
	}
};
