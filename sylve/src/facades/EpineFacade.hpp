#pragma once
#ifdef PUSHRACK_APP
#include "../core/AppSay.hpp"
#endif
// The panel of Push ÉPINE (instruments/Epine.cpp includes this file after the
// module, in its own translation unit). Drawn in code (NanoVG), in the CERNES
// look (src/core/CHARTE_CERNES.md, facades/Look.hpp): a plum wood, a magenta
// resin, bramble stems in the band, the brand disc with two rings.
// 60 HP (the numbers: core/cernes/EpineGeom.hpp):
//
//   the pads     (top left) the 64 pads as an 8 x 8 grid of discs in the colour
//                of their family (lit when they ring, a ring when locked, a dot
//                when empty); a click = the Push's tap (plays it, chooses it).
//                Beside: the pad chosen (family, place, its wave and the lines
//                drawn on it with the mouse, or its eight knobs: EpineDraw.hpp)
//                and the lane of its row (16 steps)
//   the bay      (top right) MOD IN 1-4 with their trims, CV OUT 1-2; TRIG IN,
//                TRIG OUT, OUT L / R
//   the keys     the 32 patterns (the rack's page shown); GEN in each style of
//                the page shown, MUTATE, DICE, the page
//   the editor   (the foot, magnified 1.5) every tab of Device, the LIVE tab
#include "../core/ScenePages.hpp"
#include "Editor.hpp"
#include "Facade.hpp"
#include "FindSound.hpp"
#include "InsertMenu.hpp"
#include "Look.hpp"
#include "PatternButton.hpp"
#include "../core/Bars.hpp"
#include "StepCopy.hpp"
#include "StepDrag.hpp"
#include "../core/cernes/EpineGeom.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#endif

#include <osdialog.h>

#include <cmath>

namespace {

namespace EG = cernes::epineGeom;

inline const cernes::Identity& epineId() { return cernes::identity(cernes::kIdEpine); }
inline NVGcolor eResin(float a = 1.f) { return cernes::rgb(epineId().resin, a); }
/// The colour of a family on the panel (the hue of its pads on the Push).
inline NVGcolor famInk(int f, float a = 1.f) {
	static const uint32_t c[] = {0xF0D040, 0x60C8F0, 0xA8E040, 0x50E0E0, 0x4090E0, 0xF0A040, 0x6070F0,
	                                           0xF05040, 0x40E0A0, 0x60D060, 0xF070B0, 0xE050E0, 0xB070F0};
	// (lot 0812D) one colour per family of its own; the hosted ones take kFamHue
	static_assert(sizeof(c) / sizeof(c[0]) == epine::F_HOSTED, "famInk: one colour per own family");
	if (f >= epine::F_HOSTED && f < epine::F_COUNT) {
		// (lot 0412) the hosted families and SAMPLE: the hue of their pads (kFamHue)
		static const uint32_t hue[16] = {0xF0F0F0, 0xF05040, 0xF0A040, 0xF0D040, 0xA8E040, 0x60D060, 0x40E0A0, 0x50E0C0,
		                                 0x50E0E0, 0x60C8F0, 0x4090E0, 0x6070F0, 0xB070F0, 0xE050E0, 0xF070B0, 0xF06080};
		return cernes::rgb(hue[(epine::kFamHue[f] / 4) & 15], a);
	}
	return cernes::rgb(c[f < 0 ? 0 : (f >= epine::F_HOSTED ? epine::F_HOSTED - 1 : f)], a);
}

/// (lot 16) The pad chosen as the panel knows it: what its lines, movers and effect are, for the words.
inline epine::Sound shownSound(const pushepine::Surface* s) {
	epine::Sound x;
	if (!s)
		return x;
	const pushepine::Surface::Shown& f = s->front();
	std::copy(f.k, f.k + epine::K_COUNT, x.k);
	std::copy(f.draw, f.draw + epine::DR_COUNT, x.draw);
	std::copy(f.move, f.move + epine::kMovers, x.move);
	x.fx = f.fx;
	x.on = f.fam[f.sel] >= 0;
	x.fam = static_cast<uint8_t>(x.on ? f.fam[f.sel] : 0);
	return x;
}

}  // namespace
#include "EpineDraw.hpp"
namespace {

void paintEpinePanel(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = epineId();
	plate(vg, EG::kW, kPanelH, id);
	header(vg, EG::kW, id, "psy one-shots  \xC2\xB7  generated, 64 pads");
	well(vg, EG::kPadsX, EG::kPadsY, EG::kPadsW, EG::kPadsH, 8.f);
	well(vg, EG::kEditorX, EG::kEditorY, EG::kEditorW, EG::kEditorH, 8.f);
	text(vg, EG::kBayX, EG::kBayTitleY, "MOD IN", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	text(vg, EG::bayCol(4) - 20.f, EG::kBayTitleY, "CV OUT", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	static const char* const kRow2[4] = {"TRIG IN", "TRIG", "L", "R"};
	for (int c = 0; c < 4; c++)
		text(vg, EG::bayCol(c), EG::kRow2LabelY, kRow2[c], kFontLabel, eResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

/// The pads' well and the GEN keys: what moves, in a framebuffer repainted only when it changes.
struct EpineDisplay : widget::TransparentWidget {
	facade::FbCache cache{0.f};
	Epine* module = nullptr;
	const EpineGraph* graph = nullptr;  // (lot 16) over the eight knobs, unless KNOBS is chosen
	facade::StepDrag drag;  // (souris) a step of the lane, its velocity or its probability
	facade::StepCopy copy;  // (28/12) Ctrl + drag a step of the lane onto another
	void step() override {
		core::PaintSig g;
		if (module) {
			const pushepine::Surface::Shown& s = module->surface_->front();
			if (s.queued >= 0)
				g.addBlink(system::getTime(), 0.5);  // the scene that waits
			g.add(s.paintSig());
		}
		g.addInt(session::shownPage());
		g.addInt(drag.sign());
		g.addInt(copy.sign()), g.addInt(core::meter::ticksPerBar());
		g.addBool(graph && graph->knobs);
		g.addInt(module ? module->genPanelPage : 0);
		cache.step(this, g.h);
		widget::TransparentWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		using namespace epine;
		NVGcontext* vg = args.vg;
		static const pushepine::Surface::Shown* rest = [] {
			pushepine::Surface::Shown* r = new pushepine::Surface::Shown;
			Kit k;
			genKit(k, GS_PSY, 1u);
			for (int p = 0; p < kPads; p++)
				r->fam[p] = static_cast<int8_t>(k.pad[p].fam);
			for (int i = 0; i < K_COUNT; i++)
				r->k[i] = k.pad[0].k[i];
			r->lit[padOf(6, 2)] = 2;
			r->lit[padOf(3, 5)] = 1;
			r->cell[0][0] = 1;
			r->cell[0][10] = 3;
			r->genStyle = GS_PSY;
			for (int8_t& n : r->chainNext)
				n = -1;
			return r;
		}();
		const pushepine::Surface::Shown& s = module ? module->surface_->front() : *rest;
		// The grid: row 8 at the top.
		for (int row = 0; row < kRows; row++)
			for (int col = 0; col < kCols; col++) {
				int p = padOf(row, col);
				float cx = EG::kGridX + (col + 0.5f) * EG::kCell, cy = EG::kGridY + (kRows - 1 - row + 0.5f) * EG::kCell;
				int f = s.fam[p];
				if (f < 0) {
					disc(vg, cx, cy, 1.6f, faint());
					continue;
				}
				NVGcolor c = famInk(f);
				if (s.lit[p] == 2)
					disc(vg, cx, cy, EG::kDiscR + 0.5f, ink());
				else
					disc(vg, cx, cy, EG::kDiscR, alpha(c, s.lit[p] ? 1.f : (p == s.sel ? 0.95f : 0.5f)));
				if (s.lock[p])
					ring(vg, cx, cy, EG::kDiscR + 1.5f, ink(0.8f), 1.f);
				if (p == s.sel)
					ring(vg, cx, cy, EG::kDiscR + 2.5f, eResin(), 1.4f);
			}
		// The pad chosen.
		const float x = EG::kInfoX, y0 = EG::kPadsY;
		int f = s.fam[s.sel];
		char b[96];  // (lot2012 epine64) 64 -> 96: the line of ENERGY may say LEN
		if (f < 0)
			std::snprintf(b, sizeof(b), "PAD %d  \xC2\xB7  EMPTY (GEN)", s.sel + 1);
		else
			std::snprintf(b, sizeof(b), "%s  \xC2\xB7  ROW %d  PAD %d%s", kFamNames[f], rowOf(s.sel) + 1, colOf(s.sel) + 1, s.lock[s.sel] ? "  \xC2\xB7  LOCK" : "");
		textCut(vg, x, y0 + 14.f, b, kFontLabel, f < 0 ? dim() : famInk(f), EG::kInfoW - 156.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		// Its eight knobs: two rows of four, a bar each.
		const float colW = EG::kInfoW / 4.f;
		for (int k = 0; graph && graph->knobs && k < 8; k++) {
			float kx = x + (k % 4) * colW, ky = y0 + 34.f + (k / 4) * 26.f;
			char v[16];
			knobText(k, s.k[k], v, sizeof(v));
			const char* own = f >= 0 ? hostKnobName(f, k) : nullptr;  // (lot 16) as the Push names it
			std::snprintf(b, sizeof(b), "%s %s", own ? own : knob(k).shortName, v);
			textCut(vg, kx, ky, b, kFontMin, dim(), colW - 6.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			const KnobDef& d = knob(k);
			float u = (s.k[k] - d.min) / (d.max - d.min);
			u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
			nvgBeginPath(vg);
			nvgRect(vg, kx, ky + 8.f, colW - 10.f, 3.f);
			nvgFillColor(vg, faint());
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgRect(vg, kx, ky + 8.f, (colW - 10.f) * u, 3.f);
			nvgFillColor(vg, f < 0 ? dim() : famInk(f, 0.85f));
			nvgFill(vg);
		}
		// The lane of its row: sixteen steps.
		{
			int r = rowOf(s.sel);
			const float ly = y0 + 92.f, cw = EG::kInfoW / 16.f;
			// (lot2012 epine64) a longer sequence: the 16 steps of its page (seqWin), none past its length
			for (int i = 0; i < kSteps; i++) {
				const int st = s.seqWin + i;
				if (s.seqLen > kSteps && st >= s.seqLen)
					break;
				float cx = x + (i + 0.5f) * cw;
				int c = s.cell[r][st];
				if (c > 0) {
					int pf = s.fam[padOf(r, c - 1)];
					// Its velocity is its size; one that does not play every time is paler, with its number.
					const float vel = module ? s.laneVel[i] / 127.f : 0.8f;
					const int prob = module ? s.laneProb[i] : 100;
					disc(vg, cx, ly, 2.4f + 4.2f * vel, alpha(st == s.seqStep ? ink() : (pf < 0 ? dim() : famInk(pf)), facade::probFade(prob)));
					facade::probMark(vg, cx + facade::kProbMarkW / 2.f, ly, prob);
				}
				else
					ring(vg, cx, ly, 3.5f, st == s.seqStep ? ink() : (st % 4 == 0 ? dim() : faint()), 1.f);
			}
			if (const int i = drag.step - s.seqWin; drag.on(drag.step, r) && i >= 0 && i < kSteps)
				facade::stepBubble(vg, drag, Vec(x + (i + 0.5f) * cw, ly), EG::kPadsX + EG::kPadsW, ink(), eResin());
			copy.draw(vg, eResin(), [&](int st, math::Rect& r) {
				r = math::Rect(Vec(x + (st - s.seqWin) * cw, ly - 9.f), Vec(cw, 18.f));
				return st >= s.seqWin && st < s.seqWin + kSteps;
			});
		}
		char lenTxt[72] = "";  // (lot2012 epine64) a sequence not of 16 steps: its length, the steps the lane shows
		if (s.seqLen != kSteps)
			std::snprintf(lenTxt, sizeof(lenTxt), "  \xC2\xB7  LEN %d = %s (%d-%d)", s.seqLen, core::barsWord(s.seqLen).t, s.seqWin + 1, s.seqLen < s.seqWin + kSteps ? s.seqLen : s.seqWin + kSteps);
		std::snprintf(b, sizeof(b), "ENERGY %d%%%s%s%s%s%s", static_cast<int>(std::lround(s.energy * 100.f)), s.autoStore ? "  \xC2\xB7  AUTO STORE" : "",
		              s.rec ? "  \xC2\xB7  REC" : "", s.mod ? "  \xC2\xB7  MOD" : "", s.seqView ? "  \xC2\xB7  SEQ" : "", lenTxt);
		textCut(vg, x, y0 + EG::kPadsH - 12.f, b, kFontSection, dim(), EG::kInfoW, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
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
			key(vg, EG::kSceneX + b8 * EG::kScenePitch, EG::kKeysY, EG::kSceneW, EG::kKeyH, now || blink, now ? eResin() : eResin(0.55f), word,
			    std::strlen(word) > 3 ? kFontMin * 0.8f : kFontMin, !((s.used >> i) & 1));
		}
		// GEN: the eight styles of the page shown, MUTATE, DICE, the page.
		int gp = module ? module->genPanelPage : 0;
		int pages = (GS_COUNT + 7) / 8;
		gp = gp < 0 ? 0 : (gp >= pages ? pages - 1 : gp);
		for (int g = 0; g < EG::kGenKeys; g++) {
			float kx = EG::kGenX + g * EG::kGenPitch;
			char word[16];
			int st = gp * 8 + g;
			if (g < 8)
				std::snprintf(word, sizeof(word), "%s", st < GS_COUNT ? kGenNames[st] : "");
			else if (g == 8)
				std::snprintf(word, sizeof(word), "MUTATE");
			else if (g == 9)
				std::snprintf(word, sizeof(word), "DICE");
			else
				std::snprintf(word, sizeof(word), "%d/%d >", gp + 1, pages);
			bool lit = g < 8 && st < GS_COUNT && s.genStyle == st;
			key(vg, kx, EG::kGenY, EG::kGenW, EG::kKeyH, lit, eResin(), word, std::strlen(word) > 5 ? kFontMin * 0.8f : kFontMin);
		}
	}
};

/// A place of the panel that answers a click.
struct EpineHit : widget::OpaqueWidget {
	std::function<void()> click;
	std::function<bool(int)> press;  // (souris) a step of the lane: the mods; true = it is dragged (`drag`)
	std::function<void()> dragged;
	facade::StepDrag* drag = nullptr;
	facade::StepCopyHit copy;
	void onDragMove(const event::DragMove& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(this, e);
		if (drag && e.button == GLFW_MOUSE_BUTTON_LEFT && drag->move(e.mouseDelta.y))
			dragged();
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const event::DragEnd& e) override {
		if (drag && e.button == GLFW_MOUSE_BUTTON_LEFT && drag->release())
			click();
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && copy.release())
			click();
		OpaqueWidget::onDragEnd(e);
	}
	void onButton(const event::Button& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && (copy.press(this, e) || (press && press(e.mods & RACK_MOD_MASK)))) {
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && click) {
			click();
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
};

const facade::EditorButton kEpineButtons[] = {
	{"PSY", "GEN: psytrance", pushepine::PA_GEN + epine::GS_PSY, facade::EB_BUTTON, -1, 0, false},
	{"FOREST", "GEN: forest psy", pushepine::PA_GEN + epine::GS_FOREST, facade::EB_BUTTON, -1, 0, false},
	{"DARKPSY", "GEN: dark psy", pushepine::PA_GEN + epine::GS_DARK, facade::EB_BUTTON, -1, 0, false},
	{"PSYCHILL", "GEN: psychill", pushepine::PA_GEN + epine::GS_PSYCHILL, facade::EB_BUTTON, -1, 0, false},
	{"DUB", "GEN: dub", pushepine::PA_GEN + epine::GS_DUB, facade::EB_BUTTON, -1, 0, false},
	{"TEKNO", "GEN: tekno", pushepine::PA_GEN + epine::GS_TEKNO, facade::EB_BUTTON, -1, 0, false},
	{"MUTATE", "Every pad moves a little (New)", pushepine::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"DICE", "The pad chosen drawn again", pushepine::PA_DICE, facade::EB_BUTTON, -1, 0, false},
	{"SAVE", "The kit into your bank (User)", pushepine::PA_USER_SAVE, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
};

inline facade::EditorConfig epineEditor(Epine* module) {
	facade::EditorConfig c;
	pushepine::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.ins = s ? &s->ins : nullptr;  // (29/12) the insert of the whole machine: FX > INSERT, INSERT 2
	c.insLocks = [](int, int) { return 1 | 4; };  // a step: SLOT A, its switches too
	c.mods = &pushepine::modTable();
	c.mod = s ? &s->mod : nullptr;  // (corr3) what plays on a cell, and its menu
	c.modulated = [s](int ref, float& v) {  // a knob of the pad chosen: that pad's own target
		if (!s)
			return false;
		if (ref >= pushepine::kEditPad && ref < pushepine::kEditPad + epine::K_COUNT)
			ref = pushepine::knobModRef(s->front().sel, ref - pushepine::kEditPad);
		return s->mod.shownModulated(ref, v);
	};
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.element[0] = eResin();
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x241820);
	c.tabDim = cernes::rgb(0x5A3A50);
	c.liveInk = cernes::rgb(0xF0B0E0);
	c.metrics.cellW = std::floor(((EG::kEditorW - 10.f) / EG::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [s](core::EditorTable& t) {
		if (!s)
			return pushepine::editorBuild(t);
		const pushepine::Surface::Shown& f = s->front();
		pushepine::editorBuild(t, f.sel, f.fam[f.sel], f.fx, f.life.line);
#ifdef PUSHRACK_APP  // the depths of the three lines, one at a time on the panel: all of them for the page of the window
		auto o = std::make_unique<core::EditorTable>();
		for (int d = 0; d < epine::DR_COUNT; d++) {
			pushepine::editorBuild(*o, f.sel, f.fam[f.sel], f.fx, d);
			t.also(*o);
		}
#endif
	};
	c.key = [s]() -> uint32_t {  // (corr3) the pad chosen, its family: the names and the targets of its knobs
		if (!s)
			return 1u;
		const pushepine::Surface::Shown& f = s->front();
		return 2u + static_cast<uint32_t>(f.sel) * 256u + static_cast<uint32_t>(f.fam[f.sel] + 1) + static_cast<uint32_t>(f.fx * epine::DR_COUNT + f.life.line) * 65536u;  // (lot 16) its effect, the line drawn
	};
	c.familyList = [](const core::EditCell& cell) { return cell.t.ref == pushepine::kEditFamily ? epine::kFamTable.list() : core::families::List(); };  // (familles)
	c.format = [s](const core::EditCell& cell, float v, char* out, size_t size) {
		int id = cell.t.ref;
		int n = static_cast<int>(std::lround(v));
		if (id == pushepine::kEditChain + pushepine::CH_NEXT) {
			if (n < 0)
				std::snprintf(out, size, "--");
			else
				std::snprintf(out, size, "P%s", session::sceneTag(n));
		}
		else if (id == pushepine::kEditChain + pushepine::CH_BARS)
			std::snprintf(out, size, "%d bar%s", n, n == 1 ? "" : "s");
		else if (id == pushepine::kEditAutoStore || id == pushepine::kEditRec)
			std::snprintf(out, size, "%s", v > 0.5f ? "ON" : "off");
		else if (id == pushepine::kEditLock)
			std::snprintf(out, size, "%s", v > 0.5f ? "LOCKED" : "off");
		else if (id == pushepine::kEditFamily)
			std::snprintf(out, size, "%s", epine::kFamNames[n < 0 ? 0 : (n >= epine::F_COUNT ? epine::F_COUNT - 1 : n)]);
		else if (id == pushepine::kEditStyle)
			std::snprintf(out, size, "%s", epine::kGenNames[n < 0 ? 0 : (n >= epine::GS_COUNT ? epine::GS_COUNT - 1 : n)]);
		else if (id >= pushepine::kEditPad && id < pushepine::kEditPad + epine::K_COUNT)
			epine::padKnobText(shownSound(s), id - pushepine::kEditPad, v, out, size);
		else if (id >= pushepine::kEditLife && id < pushepine::kEditLife + epine::LF_COUNT)  // (lot 16)
			epine::lifeText(shownSound(s), s ? s->front().life : epine::LifeCursor(), id - pushepine::kEditLife, n, out, size);
		else if (id >= pushepine::kEditFile && id < pushepine::kEditFile + pushepine::FC_COUNT) {
			if (s)
				s->fileText(id - pushepine::kEditFile, out, size);
			else
				std::snprintf(out, size, "--");
		}
		else if (id >= pushepine::kEditLayer && id < pushepine::kEditLayer + pushepine::LC_COUNT)  // (corr3) all as on the Push
			pushepine::layerValueText(id - pushepine::kEditLayer, v, out, size);
		else if (id >= pushepine::kEditBurst && id < pushepine::kEditBurst + pushepine::BU_COUNT)
			pushepine::burstValueText(id - pushepine::kEditBurst, n, out, size);
		else if (id == pushepine::kEditSmpLen)
			std::snprintf(out, size, "%.2fs", static_cast<double>(v));
		else if (id >= pushepine::kEditShape && id <= pushepine::kEditLast)  // (29/12)
			core::shape::text(id - pushepine::kEditShape, v, out, size);
		else if (id == pushepine::kEditFEnv)
			std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f)));
		else if (id == pushepine::kEditSmpSrc)
			std::snprintf(out, size, "%s", epine::kSmpSourceNames[n < 0 ? 0 : (n >= epine::kSmpSources ? epine::kSmpSources - 1 : n)]);
		else if (id == pushepine::kEditFModel)
			std::snprintf(out, size, "%s", n > 0 ? core::ownFilterName(n) : "ORIG");
		else if (id >= 0 && id < epine::P_COUNT)
			epine::valueText(id, v, out, size);
		else
			core::editPlainText(cell, v, out, size);
	};
	c.buttons = kEpineButtons;
	c.buttonCount = static_cast<int>(sizeof(kEpineButtons) / sizeof(kEpineButtons[0]));
	return c;
}

const facade::Help kEpineHelp = {
	"\xC3\x89PINE \xC2\xB7 the one-shot sounds of psytrance and psychill, generated: zaps, lasers, acid squelches, bubbles, drops, "
	"short risers and downlifters, impacts, tape stops, alien babble, sirens, glitches, vocal chops",
	"64 pads, a row a family; GEN draws a whole page in a style, MUTATE moves it, DICE draws one pad again; no preset list",
	{
		"Note: the 64 pads are 64 sounds, a row a family (its colour), the pitch climbing from left to right. Tap = play (the velocity: "
		"louder and brighter); the pressure opens the sound (PRESS in SORTIE: pitch, tone, rate). Shift + tap = lock the pad (GEN, "
		"MUTATE and DICE pass it by); Delete + tap = empty it; Duplicate + tap + tap = copy the first onto the second.",
		"Beside the pads: the wave and the note of the pad chosen. PITCH, TONE, LEVEL = a line drawn along the sound: drag a point, "
		"drag the line to bend it, double-click = a point more or less, right button = shapes, how long, how far. KNOBS = its eight knobs. "
		"On the Push: AMP 2/3 DRAWN, 3/3 Attack Hold Decay. FILTER 1/2 filter envelope and second drive, 2/2 fold.",
		"Files: drop WAV, AIFF, MP3 or FLAC on the pads (several, or a folder: a pad each), or SOURCE 5/5 FILE on the Push: Folder, File, Start, Slices, "
		"Reverse, Stretch (the time apart from the pitch), Formant, Chop (its hits over the row).",
		"Encoders: PITCH SWEEP LENGTH SPACE DRIVE TONE SPREAD LEVEL of the pad tapped (Shift = fine). Device > SOURCE 2/5: FAMILY SHAPE "
		"RATE CURVE RESO FM NOISE CRUSH, under the names they have in the family; SOURCE 3/5: PAN, LOCK, MODEL, BURST (one strike = 1 to 16 hits: GAP, CLIMB, ACCEL); SOURCE 4/5 LAYER B: B FAMILY (OFF below the first) MIX DELAY TRANS, B LENGTH TONE SWEEP DRIVE. Touch strip: ENERGY (below the middle the sequence thins out, above it "
		"the space grows).",
		"Clip = the sequence: a row of pads is the lane of that row of sounds, eight steps (Left / Right: 1-8 / 9-16). Tap an empty "
		"step = the pad of that row last played; tap a full step = cleared; a step held + encoder 1 = which pad, encoder 2 = how hard. "
		"On the panel, " RACK_MOD_CTRL_NAME " + drag a step of the lane = copied where it is let go. "
		"SEQ: SEQ on/off, QUANT (a tap lands on the next 1/16, 1/8, beat or bar while Core runs), REC (the taps are written), MUTES.",
		"New = MUTATE (a pad held: only that pad); a pad held + Shift + New = DICE it; New held + a pad of row 1 = GEN in a style "
		"(PSY FOREST DARKPSY PSYCHILL DUB TEKNO FULL-ON GOA; Right = HI-TECH AMBIENT DOWNTMPO INDUS); Shift + New = GEN again; "
		"Delete + New = back. MACHINE: STYLE, TARGET (SOUNDS, SEQ, ALL), MUTATE amount.",
		"FX 1/3 SPACE: the machine's reverb and echo on the tempo (each pad sends its SPACE), Space = ORIG, ROOM, PLATE, HALL, CAVE or BLOOM; FX 2/3: Core's "
		"buses; FX 3/3: an effect of the pad's own (DISPERSE COMB FLANGE PHASER SHIFT RING FOLD STUTTER ECHO ROOM VOWEL) on encoders 1-4, the insert "
		"of the whole machine on 5-8: the effect (Shift: by family), MIX, PRE (the pads, their room and echo left as they are) or POST (all of it) "
		"(Shift: slot B, a second effect after the first), its first setting; every setting on the panel, FX > INSERT. FX > PAD INSERT in the app adds one house effect to the selected pad (16 per kit). MOD 4/5 and 5/5: two movers a pad. "
		"SEQ 2/3 GEN: LIFE = how many pads get lines, movers and effects; SERIES = the sounds of a row are one sound's answers (ROWS), or the whole kit is of one matter (KIT). + GLOBAL: eight "
		"offsets on every pad at once (what MOD routes and LIVE move best).",
		"Scene buttons: the 32 patterns (A1-D8), each with its 64 sounds, its sequence and its controls. Tap: on the next bar; Shift + "
		"tap: now; hold: store; Delete + tap: clear; Duplicate + tap: copy; hold one + tap another: chain. AUTO STORE (SEQ).",
		core::kInsertHelp,
		facade::kEditorHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
	},
	false,
};

#ifdef PUSHRACK_APP
struct EpineWidget : ModuleWidget, appcore::Does {
	bool padKept_ = false;  // Paste has one
	int pageGesture_ = 0;   // of a line drawn on its page: a drag, an entry of Undo
	/// What its page (res/pages/epine.js) draws that is no setting. Of the pad chosen, "sel": "dr", its three lines, the points
	/// [x 0..255, y, bend -100..100]; "mv", the eight steps of its two movers; "w", what it last sounded like: the seconds of the
	/// picture, those of its LENGTH, the top and the foot of each column. "pen": the pad of each row that a click writes; "lit":
	/// the 64 pads, 1 just struck; "sh": sixteen columns each. A column is a letter, 35 + 0..56.
	static std::string quotedFx(const char* t) {
		std::string out = "\"";
		for (; t && *t; ++t) {
			if (*t == '"' || *t == '\\')
				out += '\\';
			out += *t;
		}
		return out + "\"";
	}
	std::string pageState() const {
		const pushepine::Surface::Shown& s = m->surface_->front();
		std::string o = string::f("{\"sel\":%d,\"pen\":[", s.sel);
		for (int r = 0; r < epine::kRows; r++)
			o += string::f(r ? ",%d" : "%d", s.pen[r]);
		o += "],\"dr\":[";
		for (int l = 0; l < epine::DR_COUNT; l++) {
			const epine::Drawn& d = s.draw[l];
			o += l ? ",[" : "[";
			for (int i = 0; i < std::min<int>(d.n, epine::kDrawPts); i++)
				o += string::f(i ? ",[%d,%d,%d]" : "[%d,%d,%d]", d.x[i], d.y[i], d.bend[i]);
			o += "]";
		}
		o += "],\"mv\":[";
		for (int i = 0; i < epine::kMovers; i++)
			for (int k = 0; k < epine::kMoveSteps; k++)
				o += string::f(k ? ",%d" : i ? "],[%d" : "[%d", s.move[i].step[k]);
		const epine::Trace& t = s.trace;
		const int n = std::min<int>(t.n, epine::kTraceCols);
		int top = 8;
		for (int i = 0; i < n; i++)
			top = std::max(top, std::max<int>(t.hi[i], -t.lo[i]));
		o += string::f("]],\"w\":[%.4f,%.4f,\"", t.seconds(), t.body);
		for (int i = 0; i < n; i++)
			o += static_cast<char>(35 + 56 * std::max<int>(t.hi[i], 0) / top);
		o += "\",\"";
		for (int i = 0; i < n; i++)
			o += static_cast<char>(35 + 56 * std::max<int>(-t.lo[i], 0) / top);
		o += "\"],\"lit\":\"";
		for (int p = 0; p < epine::kPads; p++)
			o += s.lit[p] == 2 ? '1' : '0';
		o += "\",\"sh\":\"";
		for (int p = 0; p < epine::kPads; p++)
			for (int c = 0; c < pushepine::Surface::kSmallCols; c++)
				o += static_cast<char>(35 + s.mini[p][c]);
		const auto& a = s.padInsert;
		const auto& spec = core::insertSpec(a.fx);
		o += string::f("\",\"pi\":{\"fx\":%d,\"f\":%d,\"i\":%d,\"count\":%d,\"full\":%d,\"mix\":%.9g,\"params\":[",
		               int(a.fx), int(spec.family), appcore::insertPlace(a.fx), s.insertCount, int(s.insertFull), double(a.mix));
		for (int k = 0; k < spec.count; ++k) {
			const auto& d = spec.p[k];
			char value[48];
			core::insertValueText(a.fx, k, a.p[k], value, sizeof(value));
			if (k)
				o += ',';
			o += "[" + quotedFx(d.name) + string::f(",%.9g,%.9g,", double(a.p[k]), double(d.def)) + quotedFx(value) + ",[";
			for (int j = 0; j < d.steps; ++j) {
				if (j)
					o += ',';
				o += d.labels ? quotedFx(d.labels[j]) : quotedFx(std::to_string(j + 1).c_str());
			}
			o += "]]";
		}
		return o + "]}}";
	}
	/// Of the pad chosen, `n` 1 when a gesture begins. "line", "line point x y bend" (point 8: one more, 9: the one `x` away);
	/// "form", "line form" of the ten; "mstep", "mover step value".
	bool drawn(const char* verb, const char* word, int n) {
		using namespace pushepine;
		int a[5] = {};
		if (std::sscanf(word, "%d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4) < 2 || a[0] < 0 || a[1] < 0)
			return false;
		if (n || !pageGesture_)
			pageGesture_ = 0x5000 | ((pageGesture_ + 1) & 0x0FFF);  // beside EpineGraph's
		const auto put = [this](int ref, int v) { return m->surface_->editor.set(ref, static_cast<float>(v), core::kEditGestureBase + pageGesture_); };
		if (!std::strcmp(verb, "mstep")) {
			const int at = kEditLife + epine::LF_MOVE + a[0] * epine::MC_COUNT;
			return a[0] < epine::kMovers && a[1] < epine::kMoveSteps && put(at + epine::MC_STEP, a[1]) && put(at + epine::MC_VALUE, a[2]);
		}
		if (a[0] >= epine::DR_COUNT)
			return false;
		if (!std::strcmp(verb, "form"))
			return put(kEditLife + epine::LF_LINE, a[0]) && put(kEditLife + epine::LF_FORM, a[1]);
		const int v = math::clamp(a[2], 0, 255);
		return a[1] < kDrawRefs && put(kEditDraw + a[0] * kDrawRefs + a[1], a[1] == kDrawDel ? v : v | (math::clamp(a[3], -100, 100) + 100) << 8 | (math::clamp(a[4], -100, 100) + 100) << 16);
	}
	/// The gestures of its page on a pad: `word` the pad, 0..63 (none: the one chosen); "padonto": onto pad `n`.
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		if (!m)
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		if (is("state"))
			return said = pageState(), true;
		if (is("shelf")) {
			// A page of names, never the path. Looking starts a scan, not a load.
			auto& files = m->surface_->files;
			std::lock_guard<std::mutex> lock(files.mutex);
			const auto* shelf = files.shelf.load(std::memory_order_acquire);
			if (!shelf) {
				files.scanWanted.store(true, std::memory_order_release);
				return said = "[-1]", true;
			}
			const int folder = std::atoi(word);
			const int count = folder < 0 ? int(shelf->folder.size()) : folder < int(shelf->folder.size())
				? std::min(10000, int(shelf->folder[folder].path.size())) : 0;
			said = "[" + std::to_string(count);
			for (int i = std::max(0, n); i < count && i - n < 8; ++i) {
				const auto& f = shelf->folder[folder < 0 ? i : folder];
				const std::string title = folder < 0 ? f.title : std::filesystem::u8path(f.path[i]).filename().u8string();
				said += "," + appcore::quoted(title.c_str());
			}
			said += "]";
			return true;
		}
		if (is("line") || is("form") || is("mstep"))
			return drawn(verb, word, n);
		const pushepine::Surface& s = *m->surface_;
		const int pad = math::clamp(word[0] ? std::atoi(word) : s.front().sel, 0, epine::kPads - 1);
		const auto act = [&](int what, int to, int from = 0) { return m->surface_->editor.act(pushepine::PA_PAD, what << 16 | from << 8 | to); };
		const bool all = is("chopabove");
		if (is("file"))
			return openFile(m, pad), true;
		if (is("choprow") || all) {
			if (s.filePlace(s.kit.pad[pad]) < 0)
				return said = "A file on this pad first", false;
			return said = all ? "Cut over the rows" : "Cut over the row", act(all ? pushepine::PD_CHOPALL : pushepine::PD_CHOP, pad);
		}
		const auto& view = s.front();
		const auto room = [&](int p) { return view.choices.room(p); };
		if (is("padfx")) {
			int p, k, fx;
			float v;
			if (std::sscanf(word, "%d %d %d %f", &p, &k, &fx, &v) != 4 || p != view.sel || k < -2 ||
			    k >= core::kInsertParams || fx != view.padInsert.fx || !std::isfinite(v))
				return false;
			auto& surface = *m->surface_;
			core::EditAsk e;
			e.op = core::EA_SET;
			e.element = static_cast<int8_t>(p);
			e.a = static_cast<int16_t>(pushepine::kEditPadIns + k + 2);
			e.b = fx;
			e.v = v;
			if (k == -2) {
				if (n < 0 || n >= core::IFAM_COUNT || v < 0.f || v >= core::IFX_COUNT)
					return false;
				const int choice = n ? appcore::insertNth(n, int(v)) : 0;
				if (choice == fx)
					return true;
				if (choice && !room(p))
					return said = "Pad inserts full (16/16) - free one", false;
				e.v = float(choice);
				e.b = -1;
				if (choice) {
					auto a = view.padInsert;
					a.choose(choice);
					e.b = surface.engine.padRack.stageUi(p, a, surface.ins.srShared.load());
					if (e.b < 0)
						return said = "Insert change pending", false;
				}
			}
			else {
				if (n || !pageGesture_)
					pageGesture_ = 0x5000 | ((pageGesture_ + 1) & 0x0fff);
				e.gesture = core::kEditGestureBase + pageGesture_;
			}
			if (surface.editor.ask(e))
				return true;
			if (k == -2 && e.b >= 0)
				surface.engine.padRack.spare.store(e.b);
			return said = "Edit queue full", false;
		}
		if (is("padswap"))
			return n >= 0 && n < epine::kPads && act(pushepine::PD_SWAP, n, pad);
		if (is("pastepad") || is("padonto")) {
			const bool paste = is("pastepad");
			if (paste && !padKept_)
				return said = "Copy one first", false;
			const int to = paste ? pad : n;
			if (to < 0 || to >= epine::kPads || (!paste && to == pad))
				return false;
			const auto a = paste ? view.copiedInsert : view.choices.get(pad);
			if (a.fx && !room(to))
				return said = "Pad inserts full (16/16) - free one", false;
			auto& surface = *m->surface_;
			core::EditAsk e;
			e.op = core::EA_ACTION;
			e.a = pushepine::PA_PAD;
			e.b = (paste ? pushepine::PD_PASTE : pushepine::PD_ONTO) << 16 | pad << 8 | to;
			if (a.fx) {
				const int i = surface.engine.padRack.stageUi(to, a, surface.ins.srShared.load());
				if (i < 0)
					return said = "Insert change pending", false;
				e.element = static_cast<int8_t>(i + 1);
			}
			if (surface.editor.ask(e))
				return said = paste ? "Pasted" : "Copied", true;
			if (e.element > 0)
				surface.engine.padRack.spare.store(e.element - 1);
			return said = "Edit queue full", false;
		}
		if (is("lock"))
			return act(pushepine::PD_LOCK, pad);
		if (is("dice"))
			return act(pushepine::PD_DICE, pad);
		if (is("copypad"))
			return padKept_ = true, said = string::f("Pad %d copied", pad + 1), act(pushepine::PD_KEEP, pad);
		if (is("emptypad"))
			return act(pushepine::PD_EMPTY, pad);
		if (is("clearrow"))
			return said = string::f("Row %d cleared", pad / 8 + 1), act(pushepine::PD_ROW, pad);
		if (is("emptykit"))
			return said = "Emptied, but the locked ones", act(pushepine::PD_KIT, 0);
		return false;
	}
#else
struct EpineWidget : ModuleWidget {
#endif
	Epine* m = nullptr;
	bool roomMade = false;
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(epineId());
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

	EpineWidget(Epine* module) {
		setModule(module);
		m = module;
		box.size = Vec(EG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintEpinePanel(vg); });
		EpineDisplay* display = new EpineDisplay;
		display->module = module;
		display->box.size = box.size;
		addChild(display);
		EpineGraph* graph = new EpineGraph;  // (lot 16) the wave, the note, the lines drawn
		graph->m = module;
		graph->box = math::Rect(Vec(EG::kInfoX, EG::kPadsY + 8.f), Vec(EG::kInfoW, 74.f));
		display->graph = graph;
		addChild(graph);
		look::addTag(this, module, Vec(EG::kW - cernes::kMargin - 220.f, 10.f), 220.f);
		// (29/12) The insert, in the band: its effect named, a click = the menu (its step() makes the big engines, on this thread).
		facade::InsertLabel* il = facade::addInsert(this, module ? &module->surface_->ins : nullptr, Vec(EG::kW - cernes::kMargin - 220.f - 80.f, 18.f), cernes::ink(), 140.f);
		il->prefix = "INSERT";
		// The pads: a click = the Push's tap.
		for (int row = 0; row < epine::kRows; row++)
			for (int col = 0; col < epine::kCols; col++) {
				EpineHit* h = new EpineHit;
				h->box.pos = Vec(EG::kGridX + col * EG::kCell, EG::kGridY + (epine::kRows - 1 - row) * EG::kCell);
				h->box.size = Vec(EG::kCell, EG::kCell);
				int pad = epine::padOf(row, col);
				h->click = [module, pad]() {
					if (module)
						module->askPad.store(pad, std::memory_order_release);
				};
				addChild(h);
			}
		for (int i = 0; i < epine::kSteps; i++) {  // (corr3) the lane of the pad's row: a click writes a step, or clears it
			EpineHit* h = new EpineHit;
			const float cw = EG::kInfoW / 16.f;
			h->box.pos = Vec(EG::kInfoX + i * cw, EG::kPadsY + 92.f - 8.f);
			h->box.size = Vec(cw, 16.f);
			h->click = [module, i]() {
				if (!module)
					return;
				const pushepine::Surface::Shown& s = module->surface_->front();
				const int st = s.seqWin + i;
				if (st < s.seqLen)
					module->askStep.store(epine::rowOf(s.sel) * epine::kStepsMax + st, std::memory_order_release);
			};
			// (souris) Alt + drag: its velocity, Alt + Shift + drag: its probability.
			h->drag = &display->drag;
			h->press = [module, display, i](int mods) {
				if (!module)
					return false;
				const pushepine::Surface::Shown& s = module->surface_->front();
				const int st = s.seqWin + i, row = epine::rowOf(s.sel);
				return st < s.seqLen && s.cell[row][st] > 0 && display->drag.press(mods, st, row, s.laneVel[i], s.laneProb[i]);
			};
			if (module) {
				h->copy.copy = &display->copy;
				h->copy.step = [module, i]() {
					const pushepine::Surface::Shown& s = module->surface_->front();
					return s.seqWin + i < s.seqLen ? s.seqWin + i : -1;
				};
				h->copy.has = [module](int st) {
					const pushepine::Surface::Shown& s = module->surface_->front();
					return s.cell[epine::rowOf(s.sel)][st] > 0;
				};
				h->copy.under = [module, cw](Vec p) {
					const pushepine::Surface::Shown& s = module->surface_->front();
					const int i = static_cast<int>(std::floor((p.x - EG::kInfoX) / cw));
					return i >= 0 && i < epine::kSteps && std::fabs(p.y - EG::kPadsY - 92.f) < 16.f && s.seqWin + i < s.seqLen ? s.seqWin + i : -1;
				};
				h->copy.paste = [module](int from, int to) {
					module->surface_->editor.act(pushepine::PA_STEPCOPY, epine::rowOf(module->surface_->front().sel) << 16 | from << 8 | to);
				};
			}
			h->dragged = [module, display]() {
				facade::StepDrag& d = display->drag;
				module->surface_->editor.act(d.what == facade::StepDrag::VEL ? pushepine::PA_VEL : pushepine::PA_PROB,
				                             pushepine::Surface::stepArg(d.track, d.step, d.now, d.seq() == facade::StepDrag::DS_NEXT));
			};
			addChild(h);
		}
		for (int g = 0; g < EG::kGenKeys; g++) {
			EpineHit* h = new EpineHit;
			h->box.pos = Vec(EG::kGenX + g * EG::kGenPitch, EG::kGenY);
			h->box.size = Vec(EG::kGenW, EG::kKeyH);
			h->click = [module, g]() {
				if (!module)
					return;
				const int pages = (epine::GS_COUNT + 7) / 8;
				if (g == 10) {
					module->genPanelPage = (module->genPanelPage + 1) % pages;
					return;
				}
				int st = module->genPanelPage * 8 + g;
				if (g == 8)
					module->askAction.store(pushepine::PA_MUTATE, std::memory_order_release);
				else if (g == 9)
					module->askAction.store(pushepine::PA_DICE, std::memory_order_release);
				else if (st < epine::GS_COUNT)
					module->askAction.store(pushepine::PA_GEN + st, std::memory_order_release);
			};
			addChild(h);
		}
		facade::addPatternButton(this, Vec(EG::kPadsX + EG::kPadsW - facade::kPatternButtonW, EG::kKeysY + 2.5f), cernes::ink(), eResin());
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(EG::kSceneX, EG::kKeysY), Vec(8 * EG::kScenePitch, EG::kKeyH), 0.f,
		                        EG::kScenePitch);
		look::addEditor(this, epineEditor(module), Vec(EG::kEditorX + 5.f, EG::kEditorY + 5.f), Vec(EG::kEditorW - 10.f, EG::kEditorH - 10.f), EG::kEditorZoom);

		// The bay.
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushepine::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(EG::bayCol(i), EG::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Epine::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, EG::kBayLabelY));
			look::addKnob(this, Vec(c.x, EG::kBayTrimY), Epine::MODAMT_PARAM + i, cernes::kKnobTrim, eResin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(EG::bayCol(4 + o), EG::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Epine::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, EG::kBayLabelY));
		}
		look::addJack(this, Vec(EG::bayCol(0), EG::kRow2JackY), Epine::TRIG_INPUT, false);
		look::addJack(this, Vec(EG::bayCol(1), EG::kRow2JackY), Epine::TRIG_OUTPUT, true);
		look::addJack(this, Vec(EG::bayCol(2), EG::kRow2JackY), Epine::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(EG::bayCol(3), EG::kRow2JackY), Epine::OUT_R_OUTPUT, true);
	}

	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (m) {
			m->surface_->engine.padRack.prepareUi(m->surface_->front().upcoming, m->surface_->ins.srShared.load(), false);
			m->surface_->engine.padRack.serviceUi();
			m->serviceUser();
			m->serviceFiles();  // (lot 16)
			const std::string told = m->surface_->files.told();
			if (!told.empty()) {
				WARN("PushRack EPINE: %s", told.c_str());
#ifdef PUSHRACK_APP
				if (facade::AppLinks::get().say)
					facade::AppLinks::get().say(("EPINE: " + told).c_str());
#endif
			}
		}
	}
	/// (lot 16) Sounds dropped: on the pad under the mouse, else on the pad chosen; the next ones after it.
	void onPathDrop(const PathDropEvent& e) override {
		if (!m)
			return;
		int pad = m->surface_->front().sel;
		const int col = static_cast<int>(std::floor((e.pos.x - EG::kGridX) / EG::kCell)), row = epine::kRows - 1 - static_cast<int>(std::floor((e.pos.y - EG::kGridY) / EG::kCell));
		if (col >= 0 && col < epine::kCols && row >= 0 && row < epine::kRows)
			pad = epine::padOf(row, col);
		m->padFiles(e.paths, pad);
		e.consume(this);
	}
	static void openFile(Epine* mod, int pad = -1) {
		osdialog_filters* filters = osdialog_filters_parse("Audio:wav,aif,aiff,aifc,mp3,flac,ogg,m4a");
		char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
		osdialog_filters_free(filters);
		if (path) {
			mod->padFiles({path}, pad < 0 ? mod->surface_->front().sel : pad);
			std::free(path);
		}
	}

	void appendContextMenu(ui::Menu* menu) override {
		Epine* mod = dynamic_cast<Epine*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kEpineHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushepine::modTable(), mod);
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [mod]() { return mod->surface_->editor.follow.load(); },
		                                  [mod](bool v) { mod->surface_->editor.follow.store(v); }));
		// (lot 16)
		facade::addFindSound(menu, mod);
		menu->addChild(createMenuItem("Load a sound file on the pad chosen...", "or drop files on the pads", [mod]() { openFile(mod); }));
		if (mod->surface_->filePlace(mod->surface_->kit.pad[mod->surface_->front().sel]) >= 0) {
			menu->addChild(createMenuItem("Chop it over its row, a hit a pad", "", [mod]() { mod->surface_->editor.act(pushepine::PA_CHOP); }));
			menu->addChild(createMenuItem("Chop it over its row and the ones above", "", [mod]() { mod->surface_->editor.act(pushepine::PA_CHOPALL); }));
		}
		menu->addChild(createSubmenuItem("GEN in a style", "", [mod](ui::Menu* sub) {
			for (int g = 0; g < epine::GS_COUNT; g++)
				sub->addChild(createMenuItem(epine::kGenNames[g], "", [mod, g]() { mod->askAction.store(pushepine::PA_GEN + g, std::memory_order_release); }));
		}));
		menu->addChild(createMenuItem("MUTATE", "New", [mod]() { mod->askAction.store(pushepine::PA_MUTATE, std::memory_order_release); }));
		menu->addChild(createMenuItem("DICE the pad chosen", "pad + Shift + New", [mod]() { mod->askAction.store(pushepine::PA_DICE, std::memory_order_release); }));
		menu->addChild(createMenuItem("Save the kit in the bank", "", [mod]() { mod->askAction.store(pushepine::PA_USER_SAVE, std::memory_order_release); }));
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
