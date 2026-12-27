#pragma once
// The panel of Push GRAINE (instruments/Graine.cpp includes this file after the
// module, in its own translation unit). Drawn in code (NanoVG), in the CERNES
// look (src/core/CHARTE_CERNES.md, facades/Look.hpp): a seed-brown wood, a
// sprouting-green resin, seeds in the band. 48 HP (the numbers:
// core/cernes/GraineGeom.hpp):
//
//   the slots     eight columns: the file's name, its wave and where it plays,
//                 its tempo and key, its mode; a click = play / choose it. A
//                 WAV dropped on the panel goes into the slot chosen.
//   the patterns  the 32 scenes, A1-D8
//   the bay       MOD IN 1-4 with their trims, CV OUT 1-2; TRIG IN, TRIG OUT,
//                 OUT L / R
#include "../core/ScenePages.hpp"
#include "Editor.hpp"  // (lot 1212 graine2) the editor of the panel
#include "Facade.hpp"
#include "InsertMenu.hpp"  // (lot 1212 graine2) each slot's insert
#include "Look.hpp"
#include "SlotNames.hpp"
#include "../core/cernes/GraineGeom.hpp"

#include <cmath>
#include <osdialog.h>

namespace {

namespace GG = cernes::graineGeom;

inline const cernes::Identity& graineId() { return cernes::identity(cernes::kIdGraine); }
inline NVGcolor gResin(float a = 1.f) { return cernes::rgb(graineId().resin, a); }
/// The colour of a slot on the panel (the hue of its pads on the Push).
inline NVGcolor slotInk(int s, float a = 1.f) {
	static const uint32_t c[graine::kSlots] = {0xF0A040, 0xF0D040, 0xA8E040, 0x60D060, 0x50E0C0, 0x4090E0, 0xB070F0, 0xE050E0};
	return cernes::rgb(c[s < 0 ? 0 : (s >= graine::kSlots ? graine::kSlots - 1 : s)], a);
}

void paintGrainePanel(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = graineId();
	plate(vg, GG::kPanelW, kPanelH, id);
	well(vg, GG::kEditorX, GG::kEditorY, GG::kEditorW, GG::kEditorH, 8.f);  // (graine2) the editor
	header(vg, GG::kPanelW, id, "samples  \xC2\xB7  play, tweak, sequence, launch");
	well(vg, GG::kSlotsX, GG::kSlotsY, GG::kSlotsW, GG::kSlotsH, 8.f);
	text(vg, GG::bayCol(0) - 20.f, GG::kBayLabelY, "MOD IN", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	text(vg, GG::bayCol(4) - 20.f, GG::kBayLabelY, "CV OUT", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	static const char* const kOut[6] = {"IN L", "IN R", "TRIG IN", "TRIG", "L", "R"};  // (graine2) IN L / R: RESAMPLE's source
	for (int c = 0; c < 6; c++)
		text(vg, GG::bayCol(6 + c), GG::kBayLabelY, kOut[c], kFontLabel, gResin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

// --- (graine2) the editor of the panel (the charter, section 10) -----------------------------------
const facade::EditorButton kGraineButtons[] = {
	{"PLAY", "Play the slot shown, as row 8 of the pads (its launch, its pad mode)", pushgraine::EA_PLAY, facade::EB_TOGGLE, -1, 0, true},
	{"STOP", "Stop the slot shown (row 5)", pushgraine::EA_STOP, facade::EB_BUTTON, -1, 0, true},
	{"GEN", "A new phrase in the style of MACHINE (Shift + New)", pushgraine::EA_GEN, facade::EB_BUTTON, -1, 0, false},
	{"MUTATE", "The phrase varied, its start kept (New)", pushgraine::EA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"ANCHOR", "The phrase that plays becomes the anchor (Delete + New)", pushgraine::EA_ANCHOR, facade::EB_BUTTON, -1, 0, false},
	{"RESAMP", "RESAMPLE into the slot shown: 4 bars from the next bar (Record). While no slot has a file: of the other machines", pushgraine::EA_RESAMPLE, facade::EB_TOGGLE, -1, 0, true},
	{"USER", "The eight slots into your bank (User)", pushgraine::EA_USER_SAVE, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
};
/// A value as the Push writes it, from what the surface published.
inline void graineFormat(const core::EditCell& cell, float v, char* out, size_t size) {
	const int id = cell.t.ref;
	if (id >= 0 && id < graine::P_COUNT)
		graine::valueText(id, v, out, size);
	else if (id >= pushgraine::kEditKnob && id < pushgraine::kEditTrkLen)
		graine::knobText((id - pushgraine::kEditKnob) % graine::K_COUNT, v, out, size);
	else if (id >= pushgraine::kEditMute && id < pushgraine::kEditStyle)
		std::snprintf(out, size, "%s", v > 0.5f ? "MUTED" : "off");
	else if (id == pushgraine::kEditStyle)
		std::snprintf(out, size, "%s", graine::kGenNames[pushgraine::clampi(static_cast<int>(std::lround(v)), 0, graine::GS_COUNT - 1)]);
	else if (id == pushgraine::kEditResSrc)  // (app, souris) the words of the Push
		pushgraine::Surface::resSourceName(static_cast<int>(std::lround(v)), out, size);
	else if (id == pushgraine::kEditGenFiles)
		std::snprintf(out, size, "%s", pushgraine::kGenFilesNames[pushgraine::clampi(static_cast<int>(std::lround(v)), 0, pushgraine::GF_COUNT - 1)]);
	else if (id == pushgraine::kEditResDest)
		std::snprintf(out, size, "%s", pushgraine::kResDestNames[pushgraine::clampi(static_cast<int>(std::lround(v)), 0, pushgraine::RD_COUNT - 1)]);
	else if (id == pushgraine::kEditResLen)
		std::snprintf(out, size, "%s", pushgraine::kResLenNames[pushgraine::clampi(static_cast<int>(std::lround(v)), 0, pushgraine::RL_COUNT - 1)]);
	else if (id == pushgraine::kEditResMute)
		std::snprintf(out, size, "%s", v > 0.5f ? "on" : "off");
	else if (id == pushgraine::kEditChain + pushgraine::CH_NEXT && v < 0.f)
		std::snprintf(out, size, "--");
	else if (id == pushgraine::kEditChain + pushgraine::CH_NEXT)
		std::snprintf(out, size, "%c%d", 'A' + static_cast<int>(std::lround(v)) / 8, static_cast<int>(std::lround(v)) % 8 + 1);
	else
		std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
}
inline facade::EditorConfig graineEditor(Graine* module) {
	facade::EditorConfig c;
	pushgraine::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushgraine::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	for (int i = 0; i < graine::kSlots; i++)
		c.element[i] = slotInk(i);
	if (s) {  // FX 2/4, 3/4: the insert of the slot shown (one place, no POSITION)
		for (int i = 0; i < graine::kSlots; i++)
			c.insOf[i] = &s->engine.ins[i];
		c.insOfPages = (1ull << pushgraine::DP_INSERT) | (1ull << pushgraine::DP_INSERT2);
	}
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x2A2418);
	c.tabDim = cernes::rgb(0x5A4C28);
	c.liveInk = cernes::rgb(0xD8C890);
	c.metrics.cellW = std::floor(((GG::kEditorW - 10.f) / GG::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [](core::EditorTable& t) { pushgraine::editorBuild(t); };
	c.key = []() { return 1u; };
	c.format = graineFormat;
	// (app, souris) Res.Src: what RESAMP records, said in full, the machines by their name.
	c.listMenu = [module](const core::EditCell& cell, float value, ui::Menu* menu, const std::function<void(float)>& set) {
		if (cell.t.ref != pushgraine::kEditResSrc)
			return false;
		const int now = static_cast<int>(std::lround(value));
		auto item = [now, set](ui::Menu* to, int src, const std::string& right) {
			char n[16];
			pushgraine::Surface::resSourceName(src, n, sizeof(n));
			to->addChild(createCheckMenuItem(n, right, [now, src]() { return now == src; }, [set, src]() { set(static_cast<float>(src)); }));
		};
		menu->addChild(createMenuLabel("RESAMP records"));
		item(menu, pushgraine::RS_OWN, "what GRAINE plays");
		item(menu, pushgraine::RS_MASTER, "the whole mix");
		item(menu, pushgraine::RS_MINUS, "the mix without GRAINE");
		item(menu, pushgraine::RS_IN, "the IN jacks");
		facade::slotRows(menu, "One machine", pushgraine::RS_SLOT1, now, module, set);
		menu->addChild(createSubmenuItem("A track of RECOLTE", now >= pushgraine::RS_REC1 && now < pushgraine::RS_BUS1 ? CHECKMARK_STRING : "", [item](ui::Menu* sub) {
			for (int k = pushgraine::RS_REC1; k < pushgraine::RS_BUS1; k++)
				item(sub, k, "");
		}));
		menu->addChild(createSubmenuItem("A return of the console", now >= pushgraine::RS_BUS1 ? CHECKMARK_STRING : "", [item](ui::Menu* sub) {
			for (int k = pushgraine::RS_BUS1; k < pushgraine::RS_COUNT; k++)
				item(sub, k, "");
		}));
		return true;
	};
	c.buttons = kGraineButtons;
	c.buttonCount = static_cast<int>(sizeof(kGraineButtons) / sizeof(kGraineButtons[0]));
	return c;
}

/// The slots and the patterns: what moves, in a framebuffer repainted only when it changes.
struct GraineDisplay : widget::TransparentWidget {
	facade::FbCache cache{0.f};
	Graine* module = nullptr;
	void step() override {
		core::PaintSig g;
		if (module)
			g.add(module->surface_->front().paintSig());
		cache.step(this, g.h);
		widget::TransparentWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		using namespace graine;
		NVGcontext* vg = args.vg;
		static const pushgraine::Surface::Shown* rest = [] {
			pushgraine::Surface::Shown* r = new pushgraine::Surface::Shown;
			static const char* const names[3] = {"breakbeat_145", "voice_long", "acid_F#m_150"};
			for (int k = 0; k < 3; k++) {
				std::snprintf(r->file[k], sizeof(r->file[k]), "%s", names[k]);
				for (int w = 0; w < 64; w++)
					r->wave[k][w] = static_cast<uint8_t>(120.0 + 110.0 * std::sin(w * (0.4 + k * 0.3)) * std::sin(w * 0.07 + k));
				r->bpm10[k] = static_cast<int16_t>(k == 1 ? 0 : (k == 0 ? 1450 : 1500));
				r->key[k] = static_cast<int8_t>(k == 2 ? 6 + 12 : -1);
				r->mode[k] = static_cast<int8_t>(k == 0 ? M_SLICE : (k == 1 ? M_ONE : M_LOOP));
			}
			r->head[0] = 20;
			r->lit[0] = 1;
			return r;
		}();
		const pushgraine::Surface::Shown& s = module ? module->surface_->front() : *rest;
		char b[48];
		for (int c = 0; c < kSlots; c++) {
			const float x = GG::colX(c), w = GG::kColW - 6.f;
			const bool has = s.file[c][0] != 0;
			NVGcolor ink = slotInk(c, has ? 1.f : 0.35f);
			std::snprintf(b, sizeof(b), "%d %s", c + 1, has ? s.file[c] : "--");
			textCut(vg, x, GG::kNameY, b, kFontMin, c == s.sel ? gResin() : ink, w, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			if (c == s.sel)
				ring(vg, x + w - 4.f, GG::kNameY, 3.f, gResin(), 1.2f);
			// The wave: 64 bars, the playhead.
			const float mid = GG::kWaveY + GG::kWaveH * 0.5f, bw = w / 64.f;
			nvgBeginPath(vg);
			for (int i = 0; i < 64; i++) {
				float h = has ? std::fmax(0.5f, s.wave[c][i] / 255.f * GG::kWaveH * 0.5f) : 0.5f;
				nvgRect(vg, x + i * bw, mid - h, std::fmax(0.6f, bw - 0.4f), 2.f * h);
			}
			nvgFillColor(vg, alpha(ink, s.lit[c] ? 0.95f : 0.55f));
			nvgFill(vg);
			if (s.head[c] >= 0) {
				nvgBeginPath(vg);
				nvgRect(vg, x + s.head[c] * bw, GG::kWaveY, 1.2f, GG::kWaveH);
				nvgFillColor(vg, cernes::ink());
				nvgFill(vg);
			}
			char key[8] = "";
			if (s.key[c] >= 0)
				std::snprintf(key, sizeof(key), "%s%s", kKeyNames[s.key[c] % 12], s.key[c] >= 12 ? "m" : "");
			if (s.bpm10[c] > 0)
				std::snprintf(b, sizeof(b), "%.1f %s", s.bpm10[c] / 10.0, key);
			else
				std::snprintf(b, sizeof(b), "%s", has ? (key[0] ? key : "free") : "");
			textCut(vg, x, GG::kInfoY, b, kFontMin, dim(), w, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			char mode[16];
			knobText(K_MODE, s.mode[c], mode, sizeof(mode));
			textCut(vg, x, GG::kModeY, has ? mode : "", kFontMin, dim(), w, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		std::snprintf(b, sizeof(b), "ENERGY %d%%%s%s", static_cast<int>(std::lround(s.energy * 100.f)), s.loading ? "  \xC2\xB7  LOADING" : "",
		              s.mod ? "  \xC2\xB7  MOD" : "");
		textCut(vg, GG::kSlotsX + 8.f, GG::kSlotsY + GG::kSlotsH - 5.f, b, kFontSection, dim(), GG::kSlotsW - 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		// The 32 patterns.
		for (int i = 0; i < kScenes; i++) {
			float kx = kMargin + (i % 8) * GG::kScenePitch, ky = GG::kScenesY + (i / 8) * (GG::kSceneH + 4.f);
			char word[16];
			std::snprintf(word, sizeof(word), "%c%d %s", 'A' + i / 8, i % 8 + 1, s.name[i]);
			bool used = (s.used >> i) & 1;
			key(vg, kx, ky, GG::kScenePitch - 4.f, GG::kSceneH, i == s.sceneNow, used ? gResin() : alpha(dim(), 0.4f), word, kFontMin * 0.8f);
		}
	}
};

/// A place of the panel that answers a click.
struct GraineHit : widget::OpaqueWidget APP_SPOTS {
	int number = 0;
#ifdef PUSHRACK_APP
	/// "#slot 3".
	bool spot(const char* word, math::Rect& out) override { return number > 0 && numbered(word, "#slot") == number && place(this, box.zeroPos(), out); }
#endif
	std::function<void()> click;
	void onButton(const event::Button& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && click) {
			click();
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
};

const facade::Help kGraineHelp = {
	"GRAINE \xC2\xB7 the machine of the samples: eight slots, a file each (any length), played, tweaked, sequenced and "
	"launched on Core's tempo",
	"Shift + Browse on the Push: THE FILES (a button of the row above the pads = into that slot); or drop a WAV on the panel",
	{
		"Modes (SOURCE 1/2): ONE = the file as a sound, its 16 cue points on the pads; BOUCLE = a loop on Core's tempo (TEMPO: "
		"VARI = its speed, STRETCH = its hits on the tempo, its pitch kept; its tempo from its name or found by ear); TRANCHES = "
		"its slices on the pads (CUT: ATTACKS, EQUAL, BEAT, HAND); NOTES = played in Core's key, eight voices, GLIDE.",
		"Note: row 8 = the eight slots (tap = play or launch on its grid: LAUNCH now, 1/16, beat, bar, 2 or 4 bars), row 7 = "
		"choose a slot silently, row 5 = stop it, rows 1-2 = its cue points or slices (NOTES: rows 1-4 = the keyboard). "
		"Shift + slot = lock; Delete + slot = the file goes; Duplicate + slot + slot = its settings copied.",
		"PAD: ONESHOT, GATE (while held), BOUCLE (loops while held), BASCULE (a tap starts it looping, a tap stops it). "
		"CHOKE: slots of a group silence each other. FOLLOW: after F.BARS bars, AGAIN, NEXT, RANDOM or STOP.",
		"Encoders (Note): TUNE START END CUTOFF RESO HOLD DECAY LEVEL of the slot chosen. FILTER: F.ENV closes the filter after "
		"the hit (muffles it), F.DECAY how fast. AMP: HOLD on the tempo (1/16 to 2 bars), then DECAY. KEY (SOURCE 2/2): "
		"from the file's key to Core's.",
		"Clip = the launcher: a column a slot, a row a pattern of the page (Left / Right: A B C D). Tap = the slot takes its "
		"settings of that pattern and is launched; tap what plays = stopped.",
		"Scene buttons: the 32 patterns (A1-D8), each with the slots' settings, the sequence and which slots play. Tap: on "
		"the next bar; Shift + tap: now; hold: store; Delete + tap: clear; Duplicate + tap: copy; hold one + tap another: chain.",
		"(graine2) FILTER 2/2: TYPE (GRAINE = its own low-pass; LP 12 ... VOWEL = FORET's filters on the slot), DRV TYPE, "
		"DOWNSMP (bits then rate), EQ LOW / HIGH. FX 2/4 INSERT, 3/4 INSERT 2: an effect of the house on the slot, A then B "
		"(Shift + encoder 3 = B; Add Effect opens it). A step held + an encoder of FILTER or INSERT (2 MIX, 4-8) = a lock. "
		"A track: 1 to 128 steps (SEQ encoder 2, one at a time; Shift = 16), STEPS Left / Right = pages of 32.",
		"(graine2) RESAMPLE: MACHINE encoder 2 = its source (OWN, MASTER, MST-GRN = the master without GRAINE, IN L/R, "
		"SLOT 1-16); Shift + Record = it starts when the sound comes. Shift + Browse: the buttons above the display = "
		"LIBRARY, BANK (your folder: right click > Sample bank; encoder 1 the file, 2 the folder), PREVIEW, REREAD; WAV and AIFF. "
		"TEMPO CYCLIC = the old Akai stretch: short cycles repeated, heard; SOURCE 5/9: STRETCH (off the tempo), CYCLE (AUTO = the "
		"file's note, else 64 to 8192 samples), CYC.XF. "
		"SOURCE 6/9 VOICE: TRANSWAV = one cycle of the file at the note played, its place moved (W.POS, W.SCAN; after the Ensoniq "
		"EPS); TAPE = a strip of tape a key, 8 s, a soft start, a wow of its own (after the Mellotron); CMI and LM-1 = 8 bits a "
		"voice, the pitch by the clock, a filter a voice (after the Fairlight and the Linn), in mono; SP1200 = 12 bits at 26 kHz, the pitch by skipped samples, a fixed filter or (C.TRACK left) one that closes. Their settings: 7/9. "
		"DISC = the file as a record: a hit = a scratch on the tempo (8/9: D.MOVE, TIME, SPAN, WEIGHT, FADER), TAPESTOP, BACKSPIN; the "
		"touch strip or D.HAND = your hand on it (Shift + the strip = ENERGY). "
		"ELASTIC = the pitch, the time and the formants apart (after the V-Synth; 9/9: E.FORM, E.TIME 0 = held, left = backwards, "
		"E.SIZE periods a grain, E.FLAT the melody flat, E.TRACK the formants follow). "
		"User = the eight slots into your bank (a file moved is said). Session: Shift + the strip slides the slots to pattern B.",
		facade::kInitHelp,
		facade::kLiveHelp,
		facade::kEditorHelp,
	},
	false,
};

#ifdef PUSHRACK_APP
struct GraineWidget : ModuleWidget, appcore::Does {
	/// (app) The example of the help "Play your own music again": four bars of the other machines into an
	/// empty slot, then played. The settings of RESAMP are as before at the end (Surface::takeEnds).
	int takeSlot = -1;
	bool takeBegan = false;
	double takeAt = 0.0, takeOver = 0.0;
	bool appDo(const char* verb, const char*, int, std::string& said) override {
		if (!m)
			return false;
		pushgraine::Surface& s = *m->surface_;
		const pushgraine::Surface::Shown& f = s.front();
		const bool on = s.editor.actionState(pushgraine::EA_RESAMPLE) != 0;
		const double now = system::getTime();
		if (!std::strcmp(verb, "resamp")) {
			if (on)
				return said = "RESAMP is already recording.", false;
			int to = pushgraine::clampi(s.editor.panelElement.load(std::memory_order_relaxed), 0, graine::kSlots - 1);
			if (f.file[to][0])
				for (to = 0; to < graine::kSlots && f.file[to][0]; to++) {
				}
			if (to >= graine::kSlots)
				return said = "The eight slots have a file: empty one first. Nothing was changed.", false;
			takeSlot = to;
			takeBegan = false;
			takeAt = now;
			takeOver = 0.0;
			s.editor.panelElement.store(to, std::memory_order_relaxed);
			s.editor.act(pushgraine::EA_TAKE, to);
			said = string::f("Slot %d records four bars of the other machines, from the next bar...", to + 1);
			return true;
		}
		if (takeSlot < 0)
			return false;
		if (!std::strcmp(verb, "more")) {
			if (on)
				return takeBegan = true;
			if (!takeBegan)
				return now - takeAt < 3.0;
			if (takeOver <= 0.0)
				takeOver = now;
			return !f.file[takeSlot][0] && now - takeOver < 5.0;  // the file is read, then in its slot
		}
		if (!std::strcmp(verb, "end")) {
			if (!f.file[takeSlot][0])
				return said = "Nothing was recorded.", false;
			int peak = 0;
			for (uint8_t w : f.wave[takeSlot])
				peak = std::max(peak, static_cast<int>(w));
			if (peak < 1) {  // under -48 dB
				s.editor.act(pushgraine::EA_DROP, takeSlot);
				takeSlot = -1;
				return said = "The other machines were silent: there was nothing to record. Start one, then try again.", false;
			}
			s.editor.act(pushgraine::EA_PLAY, takeSlot);
			said = string::f("Slot %d holds four bars of the other machines, and plays them.", takeSlot + 1);
			return true;
		}
		if (!std::strcmp(verb, "back")) {
			s.editor.act(pushgraine::EA_DROP, takeSlot);
			takeSlot = -1;
			return true;
		}
		return false;
	}
#else
struct GraineWidget : ModuleWidget {
#endif
	Graine* m = nullptr;
	bool roomMade = false;
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(graineId());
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

	GraineWidget(Graine* module) {
		setModule(module);
		m = module;
		box.size = Vec(GG::kPanelW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintGrainePanel(vg); });
		GraineDisplay* display = new GraineDisplay;
		display->module = module;
		display->box.size = box.size;
		addChild(display);
		look::addTag(this, module, Vec(GG::kPanelW - cernes::kMargin - 200.f, 10.f), 200.f);
		look::addEditor(this, graineEditor(module), Vec(GG::kEditorX + 5.f, GG::kEditorY + 5.f), Vec(GG::kEditorW - 10.f, GG::kEditorH - 10.f),
		                GG::kEditorZoom);  // (graine2)
		for (int c = 0; c < graine::kSlots; c++) {
			GraineHit* h = new GraineHit;
			h->number = c + 1;
			h->box.pos = Vec(GG::colX(c), GG::kSlotsY + 4.f);
			h->box.size = Vec(GG::kColW - 6.f, GG::kSlotsH - 24.f);
			h->click = [module, c]() {
				if (!module)
					return;
				module->askSlot.store(c, std::memory_order_release);
				module->surface_->editor.panelElement.store(c, std::memory_order_relaxed);  // the editor goes to the slot clicked
			};
			addChild(h);
			// (graine2) the slot's insert: its effect named, a click = the menu (A, or B when shown)
			facade::addInsert(this, module ? &module->surface_->engine.ins[c] : nullptr,
			                  Vec(GG::colX(c) + 0.5f * (GG::kColW - 6.f), GG::kSlotsY + 133.f), slotInk(c), GG::kColW - 10.f);
		}
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushgraine::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(GG::bayCol(i), GG::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, Graine::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, GG::kBayModLabelY));
			look::addKnob(this, Vec(c.x, GG::kBayTrimY), Graine::MODAMT_PARAM + i, cernes::kKnobTrim, gResin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(GG::bayCol(4 + o), GG::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, Graine::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, GG::kBayModLabelY));
		}
		look::addJack(this, Vec(GG::bayCol(6), GG::kBayJackY), Graine::IN_L_INPUT, false);  // (graine2)
		look::addJack(this, Vec(GG::bayCol(7), GG::kBayJackY), Graine::IN_R_INPUT, false);
		look::addJack(this, Vec(GG::bayCol(8), GG::kBayJackY), Graine::TRIG_INPUT, false);
		look::addJack(this, Vec(GG::bayCol(9), GG::kBayJackY), Graine::TRIG_OUTPUT, true);
		look::addJack(this, Vec(GG::bayCol(10), GG::kBayJackY), Graine::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(GG::bayCol(11), GG::kBayJackY), Graine::OUT_R_OUTPUT, true);
	}

	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
		if (m) {
			m->serviceUser();
			m->serviceFiles();
		}
	}
	/// A WAV dropped on the panel: into the slot chosen (the next ones for several).
	void onPathDrop(const PathDropEvent& e) override {
		if (!m)
			return;
		int slot = m->surface_->sel;
		for (const std::string& p : e.paths) {
			if (slot >= graine::kSlots)
				break;
			std::string ext = system::getExtension(p);
			for (char& ch : ext)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
			if (!graine::FolderLib::soundExt(ext))  // (graine2) AIFF too
				continue;
			m->loadFileInto(slot++, p);
		}
		e.consume(this);
	}

	void appendContextMenu(ui::Menu* menu) override {
		Graine* mod = dynamic_cast<Graine*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kGraineHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushgraine::modTable(), mod);
		core::EditorLink* link = &mod->surface_->editor;  // (graine2) follow the tab and the slot the Push shows
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
		// (graine2) His bank: its folder (a setting, saved for every patch), the lists read again.
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Sample bank (Shift + Browse, BANK)...", mod->bankRoot_.empty() ? "none" : system::getFilename(mod->bankRoot_), [mod]() {
			char* path = osdialog_file(OSDIALOG_OPEN_DIR, mod->bankRoot_.empty() ? nullptr : mod->bankRoot_.c_str(), nullptr, nullptr);
			if (path) {
				mod->setBankRoot(path);
				std::free(path);
			}
		}));
		menu->addChild(createMenuItem("Read the files again", "", [mod]() { mod->rereadWanted_.store(true); }));
		menu->addChild(createSubmenuItem("Load a WAV into a slot", "", [mod](ui::Menu* sub) {
			for (int s = 0; s < graine::kSlots; s++)
				sub->addChild(createMenuItem(string::f("Slot %d", s + 1), "", [mod, s]() {
					osdialog_filters* filters = osdialog_filters_parse("Audio:wav,WAV,aif,aiff,aifc,AIF,AIFF");  // (2026-12-21) no comma in the name: osdialog's parser asserts on one before the ':' (Rack aborted)
					char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
					osdialog_filters_free(filters);
					if (path) {
						mod->loadFileInto(s, path);
						std::free(path);
					}
				}));
		}));
	}
};

}  // namespace
