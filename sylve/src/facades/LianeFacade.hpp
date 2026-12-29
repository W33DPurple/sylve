#pragma once
// The panel of Push LIANE (instruments/Liane.cpp includes this file after the
// module, in its own translation unit). Drawn in code (NanoVG), in the CERNES
// look (src/core/CHARTE_CERNES.md, facades/Look.hpp): a moss wood, the resin of
// a vine, two vines twisting in the band, the brand disc with four rings.
// 60 HP (the numbers: core/cernes/LianeGeom.hpp):
//
//   the lianes   (top left) the four lianes as rows of eight discs (lit = the
//                step plays, ringed = silent, white = it just played), their
//                target and division beside; a click on a disc = the step on /
//                off (the Push's tap), on a name = the liane chosen
//   the bay      (top right) MOD IN 1-4 with their trims, CV OUT 1-2; GATE 1-4,
//                OUT L / R; PITCH 1-4
//   the keys     the 32 patterns (the rack's page shown); GEN in each style and
//                MUTATE
//   the editor   (the foot, magnified 1.5) every tab of Device, the LIVE tab
#include "../core/ScenePages.hpp"
#include "Editor.hpp"
#include "Facade.hpp"
#include "InsertMenu.hpp"  // (lot 0612) the insert's label and menu
#include "Look.hpp"
#include "MuteSolo.hpp"
#include "PatternButton.hpp"
#include "StepCopy.hpp"
#include "../core/cernes/LianeGeom.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#endif

#include <cmath>

namespace {

namespace LG = cernes::lianeGeom;

inline const cernes::Identity& lianeId() { return cernes::identity(cernes::kIdLiane); }
inline NVGcolor lResin(float a = 1.f) { return cernes::rgb(lianeId().resin, a); }
/// The colour of a target on the panel (the hue of its machine's resin).
inline NVGcolor targetInk(int t, float a = 1.f) {
	using namespace cernes;
	switch (t) {
		case liane::TG_FORET: return rgb(identity(kIdForet).resin, a);
		case liane::TG_RACINE: return rgb(identity(kIdRacine).resin, a);
		case liane::TG_CANOPEE: return rgb(identity(kIdCanopee).resin, a);
		case liane::TG_ROSEE: return rgb(identity(kIdRosee).resin, a);
		case liane::TG_BRUME: return rgb(identity(kIdBrume).resin, a);
		case liane::TG_SPORE: return rgb(identity(kIdSpore).resin, a);
		case liane::TG_FRICHE: return rgb(identity(kIdFriche).resin, a);
		case liane::TG_CV: return ink(a);
		default: return lResin(a);
	}
}

void paintLianePanel(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = lianeId();
	plate(vg, LG::kW, kPanelH, id);
	header(vg, LG::kW, id, "polyrhythm  \xC2\xB7  plays the rack with no cable");
	well(vg, LG::kLanesX, LG::kLanesY, LG::kLanesW, LG::kLanesH, 8.f);
	well(vg, LG::kEditorX, LG::kEditorY, LG::kEditorW, LG::kEditorH, 8.f);
	text(vg, LG::kBayX, LG::kBayTitleY, "MOD IN", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	text(vg, LG::bayCol(4) - 20.f, LG::kBayTitleY, "CV OUT", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	for (int l = 0; l < liane::kLanes; l++) {
		char b[12];
		std::snprintf(b, sizeof(b), "GATE %d", l + 1);
		text(vg, LG::bayCol(l), LG::kRow2LabelY, b, kFontLabel, lResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		std::snprintf(b, sizeof(b), "PITCH %d", l + 1);
		text(vg, LG::bayCol(l), LG::kRow3LabelY, b, kFontLabel, lResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	text(vg, LG::bayCol(4), LG::kRow2LabelY, "L", kFontLabel, lResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, LG::bayCol(5), LG::kRow2LabelY, "R", kFontLabel, lResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, LG::bayCol(4) + 30.f, LG::kRow3LabelY, "OWN VOICE: L R", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

/// The lianes' well and the GEN keys: what moves, in a framebuffer repainted only when it changes.
struct LianeDisplay : widget::TransparentWidget {
	facade::FbCache cache{0.f};
	facade::StepCopy copy;  // (28/12) Ctrl + drag a step onto another (a step = its liane * 8 + its number)
	Liane* module = nullptr;
	void step() override {
		core::PaintSig g;
		if (module) {
			const pushliane::Surface::Shown& s = module->surface_->front();
			if (s.queued >= 0)
				g.addBlink(system::getTime(), 0.5);  // the scene that waits
			g.add(s.paintSig());  // (v10, perf) the flashes as drawn (lit or not), not the falling floats
		}
		g.addInt(session::shownPage());
		g.addInt(copy.sign());
		cache.step(this, g.h);
		widget::TransparentWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		using namespace liane;
		NVGcontext* vg = args.vg;
		static const pushliane::Surface::Shown* rest = [] {
			pushliane::Surface::Shown* r = new pushliane::Surface::Shown;
			Settings d;
			for (int l = 0; l < kLanes; l++) {
				r->bits[l] = r->liveBits[l] = static_cast<uint8_t>(d.lane(l, LP_BITS));
				r->len[l] = static_cast<int8_t>(d.lane(l, LP_LEN));
				r->div[l] = static_cast<int8_t>(d.lane(l, LP_DIV));
				r->target[l] = static_cast<int8_t>(l == 0 ? TG_FORET : l == 1 ? TG_RACINE : l == 2 ? TG_OWN : TG_ROSEE);
				r->laneNo[l] = static_cast<int8_t>(l + 1);
				r->step[l] = static_cast<int8_t>(l * 2);
				r->flash[l] = 1.f;
			}
			for (bool& p : r->present)
				p = true;
			for (int8_t& n : r->chainNext)
				n = -1;
			return r;
		}();
		const pushliane::Surface::Shown& s = module ? module->surface_->front() : *rest;
		const float x0 = LG::kLanesX, y0 = LG::kLanesY;
		for (int l = 0; l < kLanes; l++) {
			float y = y0 + LG::kRowY0 + l * LG::kRowPitch;
			int t = s.target[l] < 0 || s.target[l] >= TG_COUNT ? 0 : s.target[l];
			NVGcolor c = targetInk(t);
			char b[24];
			std::snprintf(b, sizeof(b), "%sLIANE %d", s.sel == l ? "\xE2\x80\xBA " : "", l + 1);
			textCut(vg, x0 + LG::kNameX, y, b, kFontLabel, s.sel == l ? ink() : dim(), LG::kMuteX - LG::kNameX - 2.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, s.sel == l);
			for (int k = 0; k < kSteps; k++) {
				float cx = x0 + LG::kDiscX + k * LG::kDiscPitch;
				if (k >= s.len[l]) {
					disc(vg, cx, y, 2.f, faint());
					continue;
				}
				bool on = (s.liveBits[l] >> k) & 1;
				bool now = s.step[l] == k;
				if (s.mute[l])
					c = rgb(kMute, 0.6f);
				if (on)
					disc(vg, cx, y, LG::kDiscR, now && s.flash[l] > 0.2f ? ink() : alpha(c, now ? 1.f : 0.7f));
				else
					ring(vg, cx, y, LG::kDiscR - 1.f, alpha(c, now ? 0.9f : 0.35f), 1.2f);
				if (s.sel == l) {
					char n[8];
					std::snprintf(n, sizeof(n), "%+d", s.notes[l][k]);
					text(vg, cx, y, n, kFontMin, on ? rgb(0x15100B) : dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				}
			}
			if (s.mute[l])
				std::snprintf(b, sizeof(b), "MUTED");
			else if (targetHasLane(t))
				std::snprintf(b, sizeof(b), "/%d  %s %d", s.div[l], kTargetNames[t], s.laneNo[l]);
			else
				std::snprintf(b, sizeof(b), "/%d  %s", s.div[l], kTargetNames[t]);
			bool missing = t > 0 && t < TG_COUNT && !s.present[t];
			textCut(vg, x0 + LG::kInfoX, y, b, kFontLabel, s.refused[t] || missing ? rgb(kMute) : c, LG::kLanesW - LG::kInfoX - 8.f,
			        NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		copy.draw(vg, lResin(), [&](int at, math::Rect& r) {
			const float d = LG::kDiscR + 3.f;
			r = math::Rect(Vec(x0 + LG::kDiscX + (at % kSteps) * LG::kDiscPitch - d, y0 + LG::kRowY0 + (at / kSteps) * LG::kRowPitch - d), Vec(2.f * d, 2.f * d));
			return true;
		});
		// ENERGY and what is on, at the foot of the well.
		char foot[64];
		std::snprintf(foot, sizeof(foot), "ENERGY %d%%%s%s", static_cast<int>(std::lround(s.energy * 100.f)), s.autoStore ? "  \xC2\xB7  AUTO STORE" : "",
		              s.mod ? "  \xC2\xB7  MOD" : "");
		text(vg, x0 + LG::kNameX, y0 + LG::kLanesH - 10.f, foot, kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		// The scenes of the page shown (their clicks: addEditorScenes): the one that plays lit,
		// the next one blinking, an empty one off; a chain says where it goes.
		for (int b8 = 0; b8 < 8; b8++) {
			const int i = session::buttonPattern(b8);
			const bool now = s.sceneNow == i, blink = s.queued == i && std::fmod(system::getTime(), 0.5) < 0.25;
			char word[12];
			if (s.chainNext[i] >= 0)
				std::snprintf(word, sizeof(word), "%s\xE2\x80\xBA%s", session::sceneTag(i), session::sceneTag(s.chainNext[i]));
			else
				std::snprintf(word, sizeof(word), "%s", session::sceneTag(i));
			key(vg, LG::kSceneX + b8 * LG::kScenePitch, LG::kKeysY, LG::kSceneW, LG::kKeyH, now || blink, now ? lResin() : lResin(0.55f), word,
			    std::strlen(word) > 3 ? kFontMin * 0.8f : kFontMin, !((s.used >> i) & 1));
		}
		// GEN: the eight styles of the page shown, MUTATE, the page (v4 balayage).
		int gp = module ? module->genPanelPage : 0;
		int pages = (GS_COUNT + 7) / 8;
		gp = gp < 0 ? 0 : (gp >= pages ? pages - 1 : gp);
		for (int g = 0; g < LG::kGenKeys; g++) {
			float x = LG::kGenX + g * LG::kGenPitch;
			char word[16];
			int st = gp * 8 + g;
			if (g < 8)
				std::snprintf(word, sizeof(word), "%s", st < GS_COUNT ? kGenNames[st] : "");
			else if (g == 8)
				std::snprintf(word, sizeof(word), "MUTATE");
			else
				std::snprintf(word, sizeof(word), "%d/%d >", gp + 1, pages);
			bool lit = g < 8 && st < GS_COUNT && s.genStyle == st;
			key(vg, x, LG::kGenY, LG::kGenW, LG::kKeyH, lit, lResin(), word, std::strlen(word) > 6 ? kFontLabel * 0.8f : kFontLabel);
		}
	}
};

/// A place of the panel that answers a click.
struct LianeHit : widget::OpaqueWidget APP_SPOTS {
	int number = 0;
#ifdef PUSHRACK_APP
	/// "#liane 3": its name.
	bool spot(const char* word, math::Rect& out) override { return number > 0 && numbered(word, "#liane") == number && place(this, box.zeroPos(), out); }
#endif
	std::function<void()> click;
	std::function<void(ui::Menu*)> menu;  // (lot 0712) right click (a step: its locks)
	facade::StepCopyHit copy;
	void onDragMove(const event::DragMove& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(this, e);
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const event::DragEnd& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && copy.release())
			click();
		OpaqueWidget::onDragEnd(e);
	}
	void onButton(const event::Button& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && copy.press(this, e)) {
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && click) {
			click();
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT && menu) {
			menu(createMenu());
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
};

/// The mouse chooses liane `l`: the editor of the panel goes to it. A step clicked: only when the editor shows a
/// liane already (M, the voice, stays). Its name clicked: always, on a tab that has settings of a liane.
inline void lianePick(Liane* m, int l, bool name) {
	core::EditorLink& e = m->surface_->editor;
	if (!name && e.panelElement.load(std::memory_order_relaxed) < 1)
		return;
	e.panelElement.store(1 + l, std::memory_order_relaxed);
	bool has = false;
	core::ModTarget t;
	for (int p = 1; p < pushliane::DP_COUNT; p++)
		if (pushliane::kTabs.tabOf(p) == e.panelTab.load(std::memory_order_relaxed))
			for (int k = 0; k < push::kEncoders; k++)
				has = has || pushliane::describeControl(p, k, 1, t);
	if (!has)
		e.panelTab.store(core::TAB_PAS, std::memory_order_relaxed);
}

const facade::EditorButton kLianeButtons[] = {
	{"POLY", "GEN: the Subharmonicon's polyrhythm", pushliane::PA_GEN + liane::GS_POLY, facade::EB_BUTTON, -1, 0, false},
	{"TRIBE", "GEN: free party", pushliane::PA_GEN + liane::GS_TRIBE, facade::EB_BUTTON, -1, 0, false},
	{"TEKNO", "GEN: tekno", pushliane::PA_GEN + liane::GS_TEKNO, facade::EB_BUTTON, -1, 0, false},
	{"PSY", "GEN: rolling psy", pushliane::PA_GEN + liane::GS_PSY, facade::EB_BUTTON, -1, 0, false},
	{"DARKPSY", "GEN: dark psy", pushliane::PA_GEN + liane::GS_DARK, facade::EB_BUTTON, -1, 0, false},
	{"CHILL", "GEN: chill", pushliane::PA_GEN + liane::GS_CHILL, facade::EB_BUTTON, -1, 0, false},
	{"LABY", "GEN: the Labyrinth (CHAOS on)", pushliane::PA_GEN + liane::GS_LABY, facade::EB_BUTTON, -1, 0, false},
	{"EUCLID", "GEN: euclidean lianes", pushliane::PA_GEN + liane::GS_EUCLID, facade::EB_BUTTON, -1, 0, false},
	{"MUTATE", "A few bits, a few notes (New)", pushliane::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"SAVE", "The controls into your bank (User)", pushliane::PA_USER_SAVE, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
};

inline facade::EditorConfig lianeEditor(Liane* module) {
	facade::EditorConfig c;
	c.elementWord = "Liane";
	pushliane::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.mods = &pushliane::modTable();
	c.mod = s ? &s->mod : nullptr;  // (corr3) what plays on a cell, and its menu
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.ins = s ? &s->ins : nullptr;  // (lot 0612) ENVOIS 2/3 INSERT, 3/3 INSERT 2
	c.insLocks = [](int, int) { return 1 | 4; };  // (28/12) SLOT A, its switches too
	c.element[0] = lResin();
	for (int l = 0; l < liane::kLanes; l++)
		c.element[1 + l] = lResin(0.75f);
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x1E2416);
	c.tabDim = cernes::rgb(0x4A5A32);
	c.liveInk = cernes::rgb(0xC8E09A);
	c.metrics.cellW = std::floor(((LG::kEditorW - 10.f) / LG::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [](core::EditorTable& t) { pushliane::editorBuild(t); };
	c.key = []() { return 1u; };
	c.format = [s](const core::EditCell& cell, float v, char* out, size_t size) {
		int id = cell.t.ref;
		if (s && liane::laneOf(id) >= 0 && liane::laneKind(id) >= liane::LP_S1) {  // (lot 0612) "+2 B", as the Push
			liane::stepNoteText(s->set.v, liane::laneOf(id), static_cast<int>(std::lround(v)), *s->scale, s->root, out, size);
			return;
		}
		if (id == pushliane::kEditChain + pushliane::CH_NEXT) {
			int n = static_cast<int>(std::lround(v));
			if (n < 0)
				std::snprintf(out, size, "--");
			else
				std::snprintf(out, size, "P%s", session::sceneTag(n));
		}
		else if (id == pushliane::kEditChain + pushliane::CH_BARS)
			std::snprintf(out, size, "%d bar%s", static_cast<int>(std::lround(v)), std::lround(v) == 1 ? "" : "s");
		else if (id == pushliane::kEditAutoStore)
			std::snprintf(out, size, "%s", v > 0.5f ? "ON" : "off");
		else if (id >= 0 && id < liane::P_COUNT)
			liane::valueText(id, v, out, size);
		else
			core::editPlainText(cell, v, out, size);
	};
	c.lockName = [](int st, char* out, size_t size) {  // (lot 0712) the step whose locks the editor writes
		std::snprintf(out, size, "LIANE %d STEP %d", st / liane::kSteps + 1, st % liane::kSteps + 1);
	};
	c.buttons = kLianeButtons;
	c.buttonCount = static_cast<int>(sizeof(kLianeButtons) / sizeof(kLianeButtons[0]));
	return c;
}

const facade::Help kLianeHelp = {
	"LIANE \xC2\xB7 four lianes divide Core's clock (the Subharmonicon) and walk eight steps that CHAOS turns (the Labyrinth); "
	"each plays a machine of the rack with no cable",
	"Nothing to patch: a liane's TARGET is FORET (a track), RACINE, CANOPEE, ROSEE (a voice), BRUME, SPORE, FRICHE, EPINE (a pad), GRAINE (a slot), POLLEN, SOURCE, or its own voice (OWN), "
	"or only its GATE / PITCH jacks (CV)",
	{
		"Note: rows 5-8 of the pads = the four lianes (row 8 = liane 1), a pad a step: tap = the step on / off, Shift + tap = the length "
		"ends there; the step that plays is white, the colour is its target's. Row 4: pads 1-4 choose the liane, 5-8 mute it. Rows 1-2: "
		"the DIVISION of the liane chosen (every 1 to 16 pulses: 3 against 4 against 5...), Shift + pad = its SHIFT. Row 3: its TARGET "
		"(OWN FORET RACINE CANOPEE ROSEE BRUME SPORE FRICHE; a machine missing from the rack is dark; Shift + a pad = CV only; EPINE, GRAINE, POLLEN and SOURCE by the Target "
		"setting, SEQ 2/3).",
		"Encoders (the LIVE page): the eight notes of the liane chosen, degrees of Core's scale (SUB mode: the subharmonics 1/1 to 1/16 "
		"of the root; FIX: the root, for drums; MUSE: the eight steps are the eight sliders of the Triadex Muse, whose shift register composes the line). Touch strip: ENERGY (below the middle the lianes thin out, above it CHAOS rises and, "
		"near the top, every hit rolls).",
		"Device: VOICE (the Subharmonicon's voice: wave, SUB 1, SUB 2, the interval of VCO 2, VCOs / subharmonics, glide, transpose), "
		"FILTER (the ladder), AMP (attack, decay, drive and its type, level), SENDS (Core's buses A-D, encoders 5-8 the liane chosen's dose of each: it follows the note the voice plays; 2/3 INSERT, 3/3 INSERT 2: an effect of the house on the voice, PRE before the sends, POST after them), MOD (ENERGY; CV IN; CV OUT), "
		"LIANE (the liane chosen: division, shift, length, density, octave, mode, gate, velocity; 2/3 target, lane (FORET's track, "
		"ROSEE's voice), bits, mute, AUTO STORE; 3/3 the chain, LINK: what a liane does with the one before "
		"(FREE, WITH it, in its GAPS, BAR 1/2 2/2 4/4, or its notes: TUNE, MIRROR, ADD), and what GEN draws: LINES, SOUND, ALL), MACHINE (RATE of the pulse, RESET in bars, CHAOS, transpose), "
		"+ LIANES (the four divisions and densities at once).",
		"New = MUTATE (a few bits, a few notes); New held + a pad of row 1 = GEN in a style (POLY TRIBE TEKNO PSY DARKPSY CHILL LABY "
		"EUCLID; New held + Right = the next of four pages, Left = back: HARDCORE HI-TECH GOA FOREST AMBIENT DOWNTMPO HARDTEK FULL-ON, "
		"DUB INDUS HARDTECH PSYCHILL TECHNO MENTAL ACIDCORE FREE, HOUSE DISCO FUNK JAZZ SWING LATIN AFRO CLASSIC; "
		"divisions, steps, notes; your targets stay; on the panel the key 1/4 > shows the next page); Shift + New = GEN again; Delete + New = back. The synths keep their rules: "
		"a cable in their GATE keeps the jack, a pad of their own held wins, a synth another driver plays refuses LIANE (red).",
		"Scene buttons: the 32 patterns (A1-D8). Tap: on the next bar; Shift + tap: now; hold: store (empty, or the one that plays); Delete + tap: clear; Duplicate "
		"+ tap: copy; hold one + tap another: the first chains to the second. AUTO STORE (LIANE 2/3): a pattern left keeps what was "
		"changed in it. A step held + an encoder = that step's lock (sends, its gate and velocity, cutoff, reso, F.env, decay, drive; on SENDS 2/3 INSERT the insert's MIX and encoders 4-8); Delete + a step held + the encoder = unlocked; the steps with locks are lit in another hue; on the panel, right click a step's disc = Locks in the editor, or its copy (also " RACK_MOD_CTRL_NAME " + drag onto another disc). FREEZE (Select + Record): the voice on the tape, the lianes keep playing the other machines.",
		facade::kEditorHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
	},
	false,
};

#ifdef PUSHRACK_APP
struct LianeWidget : ModuleWidget, appcore::Does {
	/// (app) The list LINES of its page, on the liane shown (`n`). "present": the machines a liane may play that are in the
	/// session, a 0 or a 1 each; "hear": a step (PushLiane.hpp, PA_HEAR).
	bool appDo(const char* verb, const char*, int n, std::string& said) override {
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		const int l = math::clamp(n, 0, liane::kLanes - 1), next = (l + 1) % liane::kLanes;
		int what = -1;
		if (m && is("present")) {
			for (bool here : m->surface_->front().present)
				said += here ? '1' : '0';
			return true;
		}
		if (m && is("hear"))
			return m->surface_->editor.act(pushliane::PA_HEAR, n);
		if (is("allon")) what = pushliane::LD_ON, said = "On";
		else if (is("alloff")) what = pushliane::LD_OFF, said = "Off";
		else if (is("turn")) what = pushliane::LD_TURN, said = "Turned";
		else if (is("tonext")) what = pushliane::LD_NEXT, said = string::f("On liane %d", next + 1);
		else if (is("unlock")) what = pushliane::LD_UNLOCK, said = "Unlocked";
		if (!m || what < 0)
			return said.clear(), false;
		return m->surface_->editor.act(pushliane::PA_LINE + what, l);
	}
#else
struct LianeWidget : ModuleWidget {
#endif
	Liane* m = nullptr;
	bool roomMade = false;
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(lianeId());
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

	LianeWidget(Liane* module) {
		setModule(module);
		m = module;
		box.size = Vec(LG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintLianePanel(vg); });
		LianeDisplay* display = new LianeDisplay;
		display->module = module;
		display->box.size = box.size;
		addChild(display);
		look::addTag(this, module, Vec(LG::kW - cernes::kMargin - 220.f, 10.f), 220.f);
		// (lot 0612) The insert, in the band: its effect named, a click = the menu
		// (facades/InsertMenu.hpp; its step() makes the big engines on the UI thread).
		facade::InsertLabel* il = facade::addInsert(this, module ? &module->surface_->ins : nullptr, Vec(LG::kW - cernes::kMargin - 220.f - 80.f, 18.f), cernes::ink(), 140.f);
		il->prefix = "INSERT";
		// The steps: a click = the Push's tap; a name = the liane chosen.
		for (int l = 0; l < liane::kLanes; l++) {
			float y = LG::kLanesY + LG::kRowY0 + l * LG::kRowPitch;
			for (int k = 0; k < liane::kSteps; k++) {
				LianeHit* h = new LianeHit;
				h->box.pos = Vec(LG::kLanesX + LG::kDiscX + k * LG::kDiscPitch - LG::kDiscR - 2.f, y - LG::kDiscR - 2.f);
				h->box.size = Vec(2.f * LG::kDiscR + 4.f, 2.f * LG::kDiscR + 4.f);
				h->click = [module, l, k]() {
					if (!module)
						return;
					module->askPad.store((push::kPadRows - 1 - l) * 8 + k, std::memory_order_release);
					lianePick(module, l, false);
				};
				if (module) {
					h->copy.copy = &display->copy;
					h->copy.step = [module, l, k]() { return k < module->surface_->front().len[l] ? l * liane::kSteps + k : -1; };
					h->copy.has = [module](int st) {
						const pushliane::Surface::Shown& s = module->surface_->front();
						return ((s.bits[st / liane::kSteps] >> (st % liane::kSteps)) & 1) != 0;
					};
					h->copy.under = [module](Vec p) {
						const int l = static_cast<int>(std::floor((p.y - LG::kLanesY - LG::kRowY0) / LG::kRowPitch + 0.5f));
						const int k = static_cast<int>(std::floor((p.x - LG::kLanesX - LG::kDiscX) / LG::kDiscPitch + 0.5f));
						return l >= 0 && l < liane::kLanes && k >= 0 && k < module->surface_->front().len[l] ? l * liane::kSteps + k : -1;
					};
					h->copy.paste = [module](int from, int to) { module->surface_->editor.act(pushliane::PA_STEPCOPY, from << 8 | to); };
				}
				// (lot 0712) right click: the step's locks in the editor (as RACINE's step grid)
				h->menu = [module, display, l, k](ui::Menu* menu) {
					if (!module)
						return;
					const int st = l * liane::kSteps + k;
					core::EditorLink* link = &module->surface_->editor;
					const bool editing = link->lockStep.load() == st;
					menu->addChild(createMenuLabel(string::f("Liane %d, step %d", l + 1, k + 1)));
					menu->addChild(createMenuItem("On / off", "click", [module, l, k]() {
						module->askPad.store((push::kPadRows - 1 - l) * 8 + k, std::memory_order_release);
					}));
					menu->addChild(createMenuItem(editing ? "Settings of this step only: done" : "Settings of this step only", editing ? "" : "then turn a knob",
					                              [link, st, editing]() { link->lockStep.store(editing ? -1 : st); }));
					menu->addChild(createMenuItem("Copy this step", facade::kCopyKeys, [display, st, k]() { display->copy.held = st, facade::sayCopied(k); }));
					const int from = display->copy.held;
					if (from >= 0 && from != st)
						menu->addChild(createMenuItem(string::f("Paste step %d of liane %d here", from % liane::kSteps + 1, from / liane::kSteps + 1), facade::kPasteKeys,
						                              [link, from, st]() { link->act(pushliane::PA_STEPCOPY, from << 8 | st); }));
				};
				addChild(h);
			}
			LianeHit* n = new LianeHit;
			n->number = l + 1;
			n->box.pos = Vec(LG::kLanesX + LG::kNameX - 4.f, y - 10.f);
			n->box.size = Vec(LG::kDiscX - LG::kNameX - 12.f, 20.f);
			n->click = [module, l]() {
				if (!module)
					return;
				module->askPad.store(pushliane::Surface::kChooseRow * 8 + l, std::memory_order_release);
				lianePick(module, l, true);
			};
			addChild(n);
			// (souris) its mute (row 4 of the Push, pads 5-8); a liane has no solo.
			facade::addMuteSolo(this, Vec(LG::kLanesX + LG::kMuteX, y - 7.f), Vec(15.f, 15.f), "liane", l + 1,
			                    [module, l]() { return module->surface_->front().mute[l] ? static_cast<int>(facade::MuteSolo::MS_MUTED) : 0; },
			                    [module, l](bool) { module->askPad.store(pushliane::Surface::kChooseRow * 8 + liane::kLanes + l, std::memory_order_release); }, false);
		}
		for (int g = 0; g < LG::kGenKeys; g++) {  // (v4 balayage) the styles of the page shown, MUTATE, the page
			LianeHit* h = new LianeHit;
			h->box.pos = Vec(LG::kGenX + g * LG::kGenPitch, LG::kGenY);
			h->box.size = Vec(LG::kGenW, LG::kKeyH);
			h->click = [module, g]() {
				if (!module)
					return;
				const int pages = (liane::GS_COUNT + 7) / 8;
				if (g == 9) {
					module->genPanelPage = (module->genPanelPage + 1) % pages;
					return;
				}
				int st = module->genPanelPage * 8 + g;
				if (g == 8)
					module->askAction.store(pushliane::PA_MUTATE, std::memory_order_release);
				else if (st < liane::GS_COUNT)
					module->askAction.store(pushliane::PA_GEN + st, std::memory_order_release);
			};
			addChild(h);
		}
		facade::addPatternButton(this, Vec(LG::kLanesX + LG::kLanesW - facade::kPatternButtonW, LG::kKeysY + 2.5f), cernes::ink(), lResin());
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(LG::kSceneX, LG::kKeysY), Vec(8 * LG::kScenePitch, LG::kKeyH), 0.f,
		                        LG::kScenePitch);
		look::addEditor(this, lianeEditor(module), Vec(LG::kEditorX + 5.f, LG::kEditorY + 5.f), Vec(LG::kEditorW - 10.f, LG::kEditorH - 10.f), LG::kEditorZoom);

		// The bay.
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushliane::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(LG::bayCol(i), LG::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Liane::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, LG::kBayLabelY));
			look::addKnob(this, Vec(c.x, LG::kBayTrimY), Liane::MODAMT_PARAM + i, cernes::kKnobTrim, lResin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(LG::bayCol(4 + o), LG::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Liane::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, LG::kBayLabelY));
		}
		for (int l = 0; l < liane::kLanes; l++) {
			look::addJack(this, Vec(LG::bayCol(l), LG::kRow2JackY), Liane::GATE_OUTPUT + l, true);
			look::addJack(this, Vec(LG::bayCol(l), LG::kRow3JackY), Liane::PITCH_OUTPUT + l, true);
		}
		look::addJack(this, Vec(LG::bayCol(4), LG::kRow2JackY), Liane::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(LG::bayCol(5), LG::kRow2JackY), Liane::OUT_R_OUTPUT, true);
	}

	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (m)
			m->serviceUser();
	}

	void appendContextMenu(ui::Menu* menu) override {
		Liane* mod = dynamic_cast<Liane*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kLianeHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushliane::modTable(), mod);
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [mod]() { return mod->surface_->editor.follow.load(); },
		                                  [mod](bool v) { mod->surface_->editor.follow.store(v); }));
		menu->addChild(createSubmenuItem("GEN in a style", "", [mod](ui::Menu* sub) {
			for (int g = 0; g < liane::GS_COUNT; g++)
				sub->addChild(createMenuItem(liane::kGenNames[g], "", [mod, g]() { mod->askAction.store(pushliane::PA_GEN + g, std::memory_order_release); }));
		}));
		menu->addChild(createMenuItem("MUTATE", "New", [mod]() { mod->askAction.store(pushliane::PA_MUTATE, std::memory_order_release); }));
		menu->addChild(createMenuItem("Save the controls in the bank", "", [mod]() { mod->askAction.store(pushliane::PA_USER_SAVE, std::memory_order_release); }));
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
