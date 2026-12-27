#pragma once
// The panel of Push ATELIER (instruments/Atelier.cpp includes this file after
// the module, in its own translation unit). Drawn in code (NanoVG), in the
// CERNES look (facades/Look.hpp): CANOPEE's four rings (ONDE lives there), a
// violet wood, an orchid resin. 56 HP:
//
//   the well    the sound (its family and style), CURVE A and CURVE B as they
//               are drawn on the pads, the pattern of the sequencer (its steps,
//               the one playing), what the worker said last
//   the bay     MOD IN 1-4 and their trims, CV OUT 1-2; LEVEL, OUT L / R
//   the editor  (the right part, charter § 10) every tab of Device, LIVE
// The menu: GEN, MUTATE, LIBERTE, SEND, RENDER (the Push's gestures), the
// folder of the renders, LIVE, the editor following the Push.
#include "Editor.hpp"
#include "Facade.hpp"
#include "Look.hpp"
#include "TableMenu.hpp"  // (lot2012 atelier3) pickWavetable: USER 1-8

#include <cmath>
#include <osdialog.h>

namespace {

constexpr float kLeftW = 24.f * 15.f;     // the well and the bay
constexpr float kAtelierW = 56.f * 15.f;  // 56 HP
const float kWellX = cernes::kMargin, kWellY = cernes::kTop, kWellW = kLeftW - 2.f * cernes::kMargin, kWellH = 190.f;
const float kEditorX = kLeftW, kEditorY = cernes::kTop, kEditorW = kAtelierW - cernes::kMargin - kLeftW, kEditorH = cernes::kBottom - cernes::kTop;
constexpr float kEditorZoom = 1.2f;
// The bay: row 1 MOD IN 1-4, CV OUT 1-2 (their labels, the trims); row 2 LEVEL, L, R.
constexpr float kBayPitch = (24.f * 15.f - 2.f * 15.f) / 6.f;
inline float bayCol(int c) { return cernes::kMargin + kBayPitch * (static_cast<float>(c) + 0.5f); }
constexpr float kBayLabelY = 246.f, kBayJackY = 266.f, kBayModLabelY = 284.f, kBayTrimY = 300.f;
constexpr float kBay2LabelY = 324.f, kBay2Y = 346.f;

inline const cernes::Identity& atelierId() { return cernes::identity(cernes::kIdAtelier); }
inline NVGcolor aResin(float a = 1.f) { return cernes::rgb(atelierId().resin, a); }

void paintAtelierPanel(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = atelierId();
	plate(vg, kAtelierW, kPanelH, id);
	header(vg, kAtelierW, id, "sound design  \xC2\xB7  make, shape, send, render");
	well(vg, kWellX, kWellY, kWellW, kWellH, 8.f);
	well(vg, kEditorX, kEditorY, kEditorW, kEditorH, 8.f);
	text(vg, bayCol(0) - 20.f, kBayLabelY, "MOD IN", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	text(vg, bayCol(4) - 20.f, kBayLabelY, "CV OUT", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	text(vg, bayCol(0), kBay2LabelY, "LEVEL", kFontLabel, aResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, bayCol(4), kBay2LabelY, "L", kFontLabel, aResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, bayCol(5), kBay2LabelY, "R", kFontLabel, aResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

// The patterns' keys in the well: the eight of the rack's page shown (their clicks: EditorScenes).
const float kPatX = kWellX + 10.f, kPatY = kWellY + 90.f, kPatPitch = (kWellW - 20.f) / 8.f, kPatH = 14.f;

/// The live part of the well (a framebuffer, painted again when it changed; it reads, never writes).
struct AtelierDisplay : widget::TransparentWidget {
	facade::FbCache cache{0.f};
	Atelier* module = nullptr;
	uint32_t used = 0;  // the patterns with notes or a sound
	void step() override {
		core::PaintSig g;
		if (module) {
			const atelier::Atelier& a = *module->at_;
			const atelier::Atelier::Pub& sh = a.shown();
			const atelier::Seq& sq = module->surface_->seq;
			const atelier::Pattern& pt = sq.now();
			used = sq.used() | sh.occupied;
			g.addInt(sh.family), g.addInt(sh.style), g.addInt(sh.undos), g.addInt(sh.hist);
			g.addInt(static_cast<int>(std::lround(pushatelier::costOf(sh.s.v))));
			g.addBytes(sh.s.v + onde::P_CURVEA, sizeof(float) * onde::kCurvePts);
			g.addBytes(sh.s.v + onde::P_CURVEB, sizeof(float) * onde::kCurvePts);
			g.addInt(sq.cur), g.addInt(sq.queued), g.addInt(sq.rate), g.addInt(pt.len), g.addInt(sq.readStep());
			g.add(used);
			for (int i = 0; i < pt.len && i < atelier::kSeqSteps; i++)
				g.addBool(pt.s[i].on());
			if (sq.queued >= 0)
				g.addBlink(system::getTime(), 0.5);
			g.addBytes(a.saidText, sizeof(a.saidText));
			g.addText(a.smp.name.c_str());
		}
		g.addInt(session::shownPage());
		cache.step(this, g.h);
		widget::TransparentWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void curve(NVGcontext* vg, const float* v, float x, float y, float w, float h, NVGcolor c) const {
		nvgBeginPath(vg);
		for (int i = 0; i < onde::kCurvePts; i++) {
			const float px = x + w * static_cast<float>(i) / (onde::kCurvePts - 1);
			const float py = y + h * 0.5f * (1.f - v[i]);
			if (i == 0)
				nvgMoveTo(vg, px, py);
			else
				nvgLineTo(vg, px, py);
		}
		nvgStrokeColor(vg, c);
		nvgStrokeWidth(vg, 1.6f);
		nvgStroke(vg);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const float x = kWellX + 10.f, w = kWellW - 20.f;
		if (!module) {
			text(vg, x, kWellY + 18.f, "ATELIER", kFontSection, aResin(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
			return;
		}
		const atelier::Atelier& a = *module->at_;
		const atelier::Atelier::Pub& sh = a.shown();
		char b[64];
		std::snprintf(b, sizeof(b), "%s  %s", atelier::kFamilyNames[sh.family], atelier::kStyleNames[sh.style]);
		text(vg, x, kWellY + 16.f, b, kFontSection, aResin(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		if (!a.smp.name.empty()) {  // (part C) GEN SAMPLE's file (read on the UI thread, where it changes)
			std::snprintf(b, sizeof(b), "%.24s", a.smp.name.c_str());
			text(vg, x + w, kWellY + 16.f, b, kFontLabel, dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		std::snprintf(b, sizeof(b), "undo %d  \xC2\xB7  history %d  \xC2\xB7  ~%d %% CPU", sh.undos, sh.hist,
		              static_cast<int>(std::lround(pushatelier::costOf(sh.s.v))));
		text(vg, x, kWellY + 34.f, b, kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		// CURVE A, CURVE B
		const float cy = kWellY + 44.f, ch = 28.f;
		text(vg, x, cy + 6.f, "CURVE A", kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		text(vg, x + w * 0.52f, cy + 6.f, "CURVE B", kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		curve(vg, sh.s.v + onde::P_CURVEA, x, cy + 14.f, w * 0.46f, ch, aResin());
		curve(vg, sh.s.v + onde::P_CURVEB, x + w * 0.52f, cy + 14.f, w * 0.46f, ch, rgb(0x60D0E0));
		// the patterns: the one that plays lit, the next one blinking, an empty one off
		const atelier::Seq& sq = module->surface_->seq;
		for (int b8 = 0; b8 < 8; b8++) {
			const int p = session::buttonPattern(b8);
			const bool now = p == sq.cur, blink = p == sq.queued && std::fmod(system::getTime(), 0.5) < 0.25;
			key(vg, kPatX + kPatPitch * static_cast<float>(b8), kPatY, kPatPitch - 4.f, kPatH - 1.f, now || blink, now ? aResin() : aResin(0.55f), session::sceneTag(p), kFontMin,
			    !((used >> p) & 1u));
		}
		// the pattern: 16 steps a row
		const atelier::Pattern& pt = sq.now();
		const float sy = kWellY + 112.f, cell = w / 16.f;
		std::snprintf(b, sizeof(b), "PATTERN %s  \xC2\xB7  %d steps  \xC2\xB7  %s", session::sceneTag(sq.cur), pt.len, atelier::kRateNames[sq.rate]);
		text(vg, x, sy, b, kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		const int rows = (pt.len + 15) / 16;
		for (int i = 0; i < pt.len; i++) {
			const float px = x + cell * static_cast<float>(i % 16), py = sy + 10.f + 12.f * static_cast<float>(i / 16 < 4 ? i / 16 : 3);
			nvgBeginPath(vg);
			nvgRect(vg, px + 1.f, py, cell - 2.f, 9.f);
			nvgFillColor(vg, i == sq.readStep() ? ink() : pt.s[i].on() ? aResin(0.85f) : faint(0.35f));
			nvgFill(vg);
		}
		(void) rows;
		// what the worker said
		char said[40];
		std::memcpy(said, a.saidText, sizeof(said));
		said[sizeof(said) - 1] = 0;
		text(vg, x, kWellY + kWellH - 12.f, said, kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	}
};

const facade::Help kAtelierHelp = {
	"ATELIER: one sound of ONDE, made (GEN), moved (MUTATE), thrown (FREEDOM), shaped page by page, drawn on the pads, "
	"sequenced, sent to the ONDE of the other machines, rendered into a sample.",
	"Push Core hears it with no cable; OUT L / R for a mixer.",
	{
		"New = MUTATE (its amount: +ATELIER encoder 3); Shift + New = GEN in the style and family of +ATELIER (encoders 1, 2); "
		"Delete + New = back to the anchor (the last GEN, FREEDOM, INIT or sound loaded); FREEDOM (anything, every option more likely): its button of the lower row. Undo: 16 levels; Shift + Undo = Redo. +ATELIER encoder 4 = "
		"the history: each GEN, MUTATE and FREEDOM replayed (the same seed, the same sound).",
		"The settings of GEN, chosen before it: Shift + the GEN button (lower row, no page up) or +ATELIER 2/4. Encoder 8 alone = FREEDOM "
		"(Shift + New held + encoder 8 works too); 1 Mod (0 = no link, 200 = twice as many, deeper), 2 Speed of the LFOs, 3 Length, "
		"4 Bright, 5 Dirt, 6 Rich, 7 FX (0 = none, 200 = twice as many). 5 % a detent, Shift 1 %. At normal and 100 %, GEN as ever. "
		"Shift + New draws, the page stays up. +ATELIER 3/4 KEEP: OSC, FILTER, ENV, MOD, FX stay as they are through GEN and FREEDOM.",
		"INIT, to make a sound by hand from nothing: Delete + Browse, or Delete + the GEN button (lower row, no page up). One pure saw, no filter, no link, no effect; "
		"the locks of the pattern playing go too (its notes stay); the tables USER and DRAWN and the settings of GEN stay. One Undo takes it all back. "
		"The jacks MOD 1-4 and the routes stay plugged: the display counts them.",
		"Record (the clock running) = the pads write the pattern that plays: the nearest step, velocity, length, chords of four; again = off; one Undo "
		"a take. Double = the pattern twice as long, copied (up to 64 steps). In SEQ, Duplicate held + a step + another = the first copied there with "
		"its locks. Shift + the encoder of Table, Tbl B, Dest or Filter = the next group of the list.",
		"Device: SOURCE (OSC, UNI: In / Out = the oscillator; SUB NOISE, FOLD, MORPH, OSC MORE, GEN TABLES, USER), FILTER (RACINE's "
		"circuits among the types), AMP (ENV 1-4), FX (six effects: encoders 1-6 the effect of each, one after the other; "
		"Shift = a family at a time; Delete = the slot emptied; 7 = FX MIX; 2/8 the mix of each; 3/8-8/8 the settings of effect 1-6), MOD (MATRIX, VLFO: In / Out or encoder 8 = which of the eight, MOD, MOD 2, CV IN, CV OUT), SEQ (the sequencer), CURVES (A and B), +ATELIER.",
		"The scene buttons: a short tap = the pattern 1-8 of the rack's page and its sound (at the end of the one playing; stopped: now); Delete + scene "
		"empties it, Duplicate + scene copies the one playing there, Duplicate + scene + scene the first into the second.",
		"A link: hold a scene button (VLFO 1-4, ENV 2, ENV 3, VEL, SND M1; with Shift: VLFO 5-8, ENV 4, RANDOM, NOTE, RND NOTE) and "
		"turn the encoder of a setting. Sixteen links. MOD:MATRIX: Delete + encoder 1, 2, 3 or 4 = the link shown deleted (one Undo). "
		"Delete + the encoder of any setting = every link onto it deleted; the setting does not move.",
		"Lower row (no page up): PLAY (the pads a keyboard in Core's key), SEQ (rows 8-5 the steps, rows 4-1 the keyboard: a step "
		"held + keys = its notes, + encoders 1-4 = NOTE VEL GATE PROB; a short tap on a full step clears it), DRAW (the curve: a "
		"column a point; DRAW again = CURVE B; Left / Right = points 1-8 / 9-16), GEN, MUTATE, FREEDOM, SEND (to the machine of "
		"+ATELIER encoder 5: the machines take it once merged), RENDER (a WAV of the note of encoder 6, as long as encoder 7, in "
		"<Rack user folder>/PushRack/atelier/, for GRAINE, FORET SAMPLE, RECOLTE).",
		"MOD IN 1-4: a cable moves the setting chosen (right click on the jack, or MOD:CV IN: encoders 1-4 the target, "
		"5-8 the amount; pads of row 8 = LEARN, then turn the setting). CV OUT 1-2: ENV, PITCH, GATE, VEL, the LFO or any "
		"setting (MOD:CV OUT). FX 2/8: the mix of each slot.",
		facade::kLiveHelp,
		facade::kEditorHelp,
	},
	true,
};

// --- the panel's editor (charter § 10) -----------------------------------------------------------
enum AtelierMenu { AM_USER = 1000 };
const facade::EditorButton kAtelierButtons[] = {
	{"GEN", "A new sound in the style and family of +ATELIER (Shift + New)", pushatelier::PA_GEN, facade::EB_BUTTON, -1, 0, false},
	{"MUTATE", "The sound moved, by the amount of +ATELIER (New)", pushatelier::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"FREEDOM", "Anything: a family and a style thrown (FREEDOM, lower row)", pushatelier::PA_LIBERTE, facade::EB_BUTTON, -1, 0, false},
	{"SEND", "The sound to the ONDE of the machine of +ATELIER", pushatelier::PA_SEND, facade::EB_BUTTON, -1, 0, false},
	{"RENDER", "A WAV of the note and length of +ATELIER", pushatelier::PA_RENDER, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo (16 levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	{"USER", "Your bank: save, load (User)", AM_USER, facade::EB_MENU, -1, 0, false},
};
/// A value as the Push writes it (ONDE's words; ATELIER's own settings).
inline void atelierFormat(Atelier* module, const core::EditCell& cell, float v, char* out, size_t size) {
	static onde::Engine* words = new onde::Engine;  // the browser's (no module): ONDE's words, its defaults
	const int id = cell.t.ref;
	const int x = static_cast<int>(std::lround(v));
	auto pick = [&](const char* const* names, int n) { std::snprintf(out, size, "%s", names[x < 0 ? 0 : (x >= n ? n - 1 : x)]); };
	if (id >= 0 && id <= onde::V_AUX) {
		const onde::Engine& e = module ? *module->at_->eng : *words;
		const int p = e.pageParam(id);
		if (p >= 0 && p < onde::P_COUNT)
			e.textOf(p, v, out, size);
		else
			std::snprintf(out, size, "--");
	}
	else if (id >= pushatelier::kEditTime && id < pushatelier::kEditTime + atelier::kExtraTimes)
		pushatelier::timeText(v, out, size);
	else if (id >= pushatelier::kEditOpt && id < pushatelier::kEditOpt + atelier::kOpts)
		pushatelier::optText(id - pushatelier::kEditOpt, x, out, size);
	else if (id >= pushatelier::kEditFxFam && id < pushatelier::kEditFxFam + onde::kFxSlots)  // (atelier fx) its place in the catalogue
		std::snprintf(out, size, "%s", core::insertSpec(core::insertWalk().order[x < 0 || x >= core::IFX_COUNT ? 0 : x]).name);
	else if (id >= pushatelier::kEditFxSet && id < pushatelier::kEditEnd) {
		const int k = (id - pushatelier::kEditFxSet) / 8, i = (id - pushatelier::kEditFxSet) % 8;
		const int w = module ? static_cast<int>(std::lround(module->surface_->editor.shown(pushatelier::kEditFxFam + k))) : 0;
		const int f = core::insertWalk().order[w < 0 || w >= core::IFX_COUNT ? 0 : w];
		core::insertValueText(f, i, v, out, size);  // nothing past the effect's settings
	}
	else if (id >= pushatelier::kEditFxMix && id < pushatelier::kEditFxMix + onde::kFxSlots)
		std::snprintf(out, size, "%d %%", static_cast<int>(std::lround(v * 100.f)));
	else if (id == pushatelier::kEditDuck || id == pushatelier::kEditDuck + 1)  // (corrlis)
		pushatelier::duckText(id - pushatelier::kEditDuck, v, out, size);
	else if (id == pushatelier::kEditGen + pushatelier::kGenLiberty)  // (atgen)
		std::snprintf(out, size, "%d %%", core::libertyPercent(v));
	else if (id >= pushatelier::kEditGen && id < pushatelier::kEditGen + atelier::kGenKnobs)
		atelier::genKnobText(id - pushatelier::kEditGen, x, out, size);
	else if (id >= pushatelier::kEditKeep && id < pushatelier::kEditKeep + atelier::kKeeps)
		std::snprintf(out, size, "%s", x ? "KEEP" : "off");
	else if (id == pushatelier::kEditPas + 1)
		pick(atelier::kRateNames, atelier::kRates);
	else if (id == pushatelier::kEditPas + 2)
		std::snprintf(out, size, "%+d st", x);
	else if (id == pushatelier::kEditPas + 3)
		std::snprintf(out, size, "%s", session::sceneTag(x));
	else if (id == pushatelier::kEditPlus + pushatelier::PE_STYLE)
		pick(atelier::kStyleNames, atelier::kStyles);
	else if (id == pushatelier::kEditPlus + pushatelier::PE_FAMILY)
		pick(atelier::kFamilyNames, atelier::kFamilies);
	else if (id == pushatelier::kEditPlus + pushatelier::PE_MUTAMT)
		std::snprintf(out, size, "%d %%", static_cast<int>(std::lround(v * 100.f)));
	else if (id == pushatelier::kEditPlus + pushatelier::PE_HISTORY)
		std::snprintf(out, size, "%d", x + 1);
	else if (id == pushatelier::kEditPlus + pushatelier::PE_SEND)
		pick(onde::kSendNames, onde::kSendTargets);
	else if (id == pushatelier::kEditPlus + pushatelier::PE_RKEY)
		std::snprintf(out, size, "%s%d", theory::noteName(((x % 12) + 12) % 12), x / 12 - 1);
	else if (id == pushatelier::kEditPlus + pushatelier::PE_RLEN)
		std::snprintf(out, size, "%.1f s", static_cast<double>(v));
	else
		std::snprintf(out, size, "%d", x);
}
inline facade::EditorConfig atelierEditor(Atelier* module) {
	facade::EditorConfig c;
	pushatelier::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushatelier::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.element[0] = aResin();
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x241C28);
	c.tabDim = cernes::rgb(0x5A4C28);
	c.liveInk = cernes::rgb(0xD8C890);
	c.metrics.cellW = std::floor(((kEditorW - 10.f) / kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	// (atelier fx) FX 3-8 follow the effect of each slot: its settings' names, positions, defaults.
	auto fxOf = [s](int k) {
		const int w = s ? static_cast<int>(std::lround(s->editor.shown(pushatelier::kEditFxFam + k))) : 0;
		return static_cast<int>(core::insertWalk().order[w < 0 || w >= core::IFX_COUNT ? 0 : w]);
	};
	c.build = [fxOf](core::EditorTable& t) {
		int fx[onde::kFxSlots];
		for (int k = 0; k < onde::kFxSlots; k++)
			fx[k] = fxOf(k);
		pushatelier::editorBuild(t, fx);
	};
	c.key = [fxOf]() {
		uint32_t h = 1u;
		for (int k = 0; k < onde::kFxSlots; k++)
			h = h * 131u + static_cast<uint32_t>(fxOf(k));
		return h;
	};
	c.familyList = [](const core::EditCell& cell) { return onde::menuList(cell.positions()); };  // (familles) the MATRIX
	c.format = [module](const core::EditCell& cell, float v, char* out, size_t size) { atelierFormat(module, cell, v, out, size); };
	c.buttons = kAtelierButtons;
	c.buttonCount = static_cast<int>(sizeof(kAtelierButtons) / sizeof(kAtelierButtons[0]));
	c.buttonMenu = [module](int id, ui::Menu* menu) {  // as on the other machines
		if (id != AM_USER || !module)
			return;
		menu->addChild(createMenuItem("Save the sound that plays", "User", [module]() { module->userBank_.askSaveNamed(""); }));
		module->serviceUser();
		const int n = module->userBank_.count();
		if (n > 0)
			menu->addChild(new MenuSeparator);
		for (int i = 0; i < n; i++)
			menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
	};
	// (lot2012 atelier2) Right click on a filter's Drive: its TYPE and place (the
	// Push's FILTRE > DRIVE page, encoders 1, 2): SOFT>F, F>SOFT, HARD>F ... (onde::P_DRIVEX).
	c.cellMenuMore = [module](const core::EditCell& cell, ui::Menu* menu, const std::function<void(int, float)>& set) {
		const int id = cell.t.ref;
		const int f = module && id >= 0 && id < onde::P_COUNT ? onde::driveFilterOf(id) : -1;
		if (f < 0)
			return;
		const int dp = onde::P_DRIVEX + f;
		const onde::Engine* e = module->at_->eng.get();
		auto name = [](int i) {
			i = i < 0 ? 0 : (i >= onde::kDrivePlaces ? onde::kDrivePlaces - 1 : i);
			return i & 1 ? std::string("F>") + onde::kDriveShort[i / 2] : std::string(onde::kDriveShort[i / 2]) + ">F";
		};
		const std::function<void(int, float)> send = set;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem(string::f("Drive type F%d (FILTER > DRIVE)", f + 1), name(static_cast<int>(std::lround(e->v[dp]))), [=](ui::Menu* sub) {
			for (int i = 0; i < onde::kDrivePlaces; i++)
				sub->addChild(createCheckMenuItem(name(i), i & 1 ? "after the filter" : "before the filter",
				                                  [=]() { return static_cast<int>(std::lround(e->v[dp])) == i; },
				                                  [=]() { send(dp, static_cast<float>(i)); }));
		}));
	};
	return c;
}

struct AtelierWidget : ModuleWidget {
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(atelierId());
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
	bool roomMade = false;
	AtelierWidget(Atelier* module) {
		setModule(module);
		box.size = Vec(kAtelierW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintAtelierPanel(vg); });
		AtelierDisplay* d = new AtelierDisplay;
		d->module = module;
		d->box.size = box.size;
		addChild(d);
		facade::addEditorScenes(this, module ? &module->surface_->editor : nullptr, Vec(kPatX, kPatY), Vec(8.f * kPatPitch, kPatH), 0.f, kPatPitch);
		look::addTag(this, module, Vec(kAtelierW - cernes::kMargin - 110.f, 10.f), 110.f);
		look::addEditor(this, atelierEditor(module), Vec(kEditorX + 5.f, kEditorY + 5.f), Vec(kEditorW - 10.f, kEditorH - 10.f), kEditorZoom);
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushatelier::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(bayCol(i), kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Atelier::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, kBayModLabelY));
			look::addKnob(this, Vec(c.x, kBayTrimY), Atelier::MODAMT_PARAM + i, cernes::kKnobTrim, aResin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(bayCol(4 + o), kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Atelier::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, kBayModLabelY));
		}
		look::addKnob(this, Vec(bayCol(0), kBay2Y), Atelier::LEVEL_PARAM, cernes::kKnobMid, aResin());
		look::addJack(this, Vec(bayCol(4), kBay2Y), Atelier::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(bayCol(5), kBay2Y), Atelier::OUT_R_OUTPUT, true);
	}
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (Atelier* m = dynamic_cast<Atelier*>(module))
			m->serviceUser();
	}
	/// (part C) A WAV dropped on the panel: GEN SAMPLE's.
	void onPathDrop(const PathDropEvent& e) override {
		Atelier* mod = dynamic_cast<Atelier*>(module);
		if (!mod || e.paths.empty())
			return;
		std::string err;
		if (!mod->at_->loadSample(e.paths[0], err))  // (corr3) said
			osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, string::f("GEN SAMPLE: %s", err.c_str()).c_str());
		e.consume(this);
	}
	void appendContextMenu(ui::Menu* menu) override {
		Atelier* mod = dynamic_cast<Atelier*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kAtelierHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushatelier::modTable(), mod);
		core::EditorLink* link = &mod->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
		menu->addChild(new MenuSeparator);
		static const char* const kAsk[6] = {"GEN (Shift + New)", "MUTATE (New)", "FREEDOM (lower row)", "SEND to the machines", "RENDER a WAV",
		                                     "INIT: one saw, no filter, no link, no FX (Delete + GEN)"};
		for (int i = 0; i < 6; i++)
			menu->addChild(createMenuItem(kAsk[i], "", [mod, i]() { mod->askAction.store(i, std::memory_order_release); }));
		menu->addChild(createMenuItem("Load a sample: a table of it (GEN SAMPLE)...", mod->at_->smp.name, [mod]() {
			osdialog_filters* filters = osdialog_filters_parse("WAV:wav,WAV");
			char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
			osdialog_filters_free(filters);
			if (path) {
				std::string err;
				if (!mod->at_->loadSample(path, err))  // (corr3) said
					osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, string::f("GEN SAMPLE: %s", err.c_str()).c_str());
				std::free(path);
			}
		}));
		// (lot2012 atelier3) USER 1-8: a file for each slot (the Push: SOURCE > USER).
		menu->addChild(createSubmenuItem("Wavetables USER 1-8 (SOURCE > USER on the Push)", "", [mod](ui::Menu* sub) {
			atelier::Atelier* a = mod->at_.get();
			neurotable::Shelf* shelf = a->shelf.get();
			sub->addChild(createMenuItem("Open the folder (Documents/PushRack/Wavetables)", "", [shelf]() {
				std::string f = shelf->folder();
				if (!f.empty())
					system::openDirectory(f);
			}));
			sub->addChild(new ui::MenuSeparator);
			for (int s = 0; s < onde::kUserSlots; s++) {
				std::string path;
				{
					std::lock_guard<std::mutex> lock(a->bench);
					path = a->userPath(s);
				}
				const std::string label = string::f("USER %d  ", s + 1) + (path.empty() ? std::string("--") : neurotable::stemOf(path));
				sub->addChild(createSubmenuItem(label, "", [a, shelf, s](ui::Menu* slot) {
					slot->addChild(createMenuItem("Load a WAV...", "", [a, shelf, s]() {
						std::string p = facade::pickWavetable(shelf->folder());
						if (!p.empty())
							a->userSetUi(s, p);
					}));
					slot->addChild(createSubmenuItem("Factory wavetables", "", [a, shelf, s](ui::Menu* fac) {
						for (const std::string& p : shelf->factoryFiles())
							fac->addChild(createMenuItem(neurotable::stemOf(p), "", [a, s, p]() { a->userSetUi(s, p); }));
					}));
					slot->addChild(createMenuItem("Empty this slot", "", [a, s]() { a->userSetUi(s, std::string()); }));
				}));
			}
		}));
		const std::string dir = mod->at_->renderDir;
		menu->addChild(createMenuItem("Open the folder of the renders", "", [dir]() {
			system::createDirectories(dir);
			system::openDirectory(dir);
		}));
	}
};

}  // namespace
