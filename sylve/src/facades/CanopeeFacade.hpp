#pragma once
// The panel of Push CANOPÉE (instruments/Canopee.cpp includes this file after
// the module, in its own translation unit). CANOPÉE is an original machine:
// its panel is drawn here, in NanoVG, and is the same for every engine: the
// colours and the name of each sound change with the engine it plays.
//
// (2026-11-19, CERNES) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): an olive-black wood, jade resin, leaves in the title band,
// the brand disc with four rings (CANOPEE is the fourth layer of the forest).
// 84 HP (70 before). The layout was thought again around what one plays:
//
//   the canopy      (the top row, the first thing seen) SON 1 and SON 2, each
//                   a card: the engine big in its colour (a click = the
//                   engines), SOUNDS (a click = the library), on / off / mute,
//                   what the pressure moves, COMBINE on SON 2, the level; between
//                   them the sound's name, the MORPH slider from S1 to S2, the
//                   eight scenes and INIT
//   the editor      (left, magnified 1.5: its words at 12 px) everything the
//                   Push sets (facades/Editor.hpp)
//   the sequence    (right) the 32 steps as the pads of Clip, four rows of
//                   eight: a note is a disc (its size the velocity) and its
//                   name; the row of Clip, SEQ, REC, UNDO, REDO as keys under
//                   it; what the step under the mouse holds on its first line
//   the foot        the jacks (V/OCT, GATE, VEL, MORPH in; L, R, S1, S2 out
//                   with two rings of resin), MOD IN 1-4 with their AMOUNT and
//                   target, CV OUT 1-2 with their source; GEN IN and MUT IN
//                   (2026-12-10, triggers); the scope of the output; the
//                   arpeggiator, the sequence and ENERGY
//
// The lines of help of the panel went into "How to play"; the ids of the
// params and the jacks did not change (the cables of a patch stay). What
// moved: RAPPORT_CERNES.md.
//
// It mirrors the Push: everything is read from the module at each frame. The
// mouse (the unified charter: the essentials playable without a Push): the
// morph slider, the engine of each sound (click its name: a menu), its sound
// (SOUNDS: the library by category), the eight scenes (the grammar of every
// machine: click = the next bar, Shift = now, held = store as the Push; right click:
// copy, clear), INIT, the editor (everything the Push sets); the context menu
// has the same, and the files of the hosted instruments. The sequence
// (FORET's and RACINE's gestures): click = a note (the pen) / erased, Shift +
// click = soft / back to 100, Alt + click = the last step, the wheel = its
// notes a degree of the mood (Shift: an octave), right click = the menu of the
// step. Every edit is a request the audio thread takes with its entry of the
// Undo (pushcanopee::PanelEdit).
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "FindSound.hpp"
#include "InsertMenu.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "NoteNames.hpp"
#include "StepCard.hpp"
#include "MuteSolo.hpp"
#include "PatternButton.hpp"
#include "StepCopy.hpp"
#include "StepDrag.hpp"
#include "../core/ChordName.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSay.hpp"
#include "../core/AppSpot.hpp"
#endif
#include "Look.hpp"  // (2026-11-19, CERNES)

#include <osdialog.h>

#include <algorithm>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace {

namespace G = cernes::canopeeGeom;
/// (2026-12-10) GEN IN, MUTATE IN, after CV 2: the scope gives up their room
/// (it starts after them, its right edge where it was).
constexpr float kTrigPitch = 36.f;
inline float trigX(int t) { return G::kCvX + G::kJackPitch + 40.f + t * kTrigPitch; }  // 900, 936
constexpr float kScopeX = G::kCvX + G::kJackPitch + 40.f + kTrigPitch + 20.f;          // 956
constexpr float kScopeW = G::kScopeX + G::kScopeW - kScopeX;                              // 102
const float kW = G::kW;
const float kH = 380.f;

/// (v3 POLLEN / SOURCE) The panel drawn now: CANOPEE's, POLLEN's or SOURCE's (the
/// same panel in the wood of each; CanopeeWidget sets it around its draws).
inline int& canopeeLook() {
	static int v = 0;
	return v;
}
inline const cernes::Identity& canopeeId() {
	int v = canopeeLook();
	return cernes::identity(v == pushcanopee::VAR_POLLEN ? cernes::kIdPollen : v == pushcanopee::VAR_SOURCE ? cernes::kIdSource : cernes::kIdCanopee);
}
inline NVGcolor resin(float a = 1.f) { return cernes::rgb(canopeeId().resin, a); }

const facade::Help kCanopeeHelp = {
	"CANOPEE · one block, every polysynth of the replicas, two sounds (SOUND 1, SOUND 2) played together, morphed or split",
	"No cable at all: Core mixes it · OUT L / R, S1 and S2 apart · V/OCT + GATE (poly) are more keys. "
	"The panel: SOUND 1 and SOUND 2 at the top (click the engine's name = the engines, SOUNDS = the library), between them the sound's name, MORPH, "
	"the eight scenes of the rack's page (32 in all, A1-D8) and INIT; the editor and the sequence under them; every jack at the foot (an output wears two rings), with the scope, ARP, SEQ and ENERGY.",
	{
		"Note = JOUER: chord pads of the mood (rows 5-8, counted from the bottom) above a keyboard (rows 1-4); the "
		"row above the pads is dark: its switches are in Device (MACHINE 2/3, SEQ, SOURCE).",
		"Clip = SEQ: rows 8-5 the 32 steps, rows 4-1 the keyboard, the row above the pads = the eight tabs (Left / Right = "
		"SOUND 1's / SOUND 2's line). Tap a step = the last chord played; hold a step: "
		"keys = its chord, encoders = NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE; Record stopped = step record.",
		"SOURCE, encoder 3 Engine = every instrument under its own name, by family (ANALOG, VIRTUAL, FM PD, WAVES, CHIPS, KEYS, TOYS, STRINGS, WINDS, "
		"WORLD, VOICES): a turn = the next one, Shift + a turn = the next family. It loads when let go, with a first sound; Undo brings the old one back.",
		"Track = CONSOLE: column 1 SOUND 1, column 2 SOUND 2 (dark in MORPH): row 1 on, row 2 solo, rows 3-8 the level.",
		"Device = 8 tabs: SOURCE (COMBINE, SOUND, engine), FILTER, AMP, FX (+ Duck; INSERT, INSERT 2), MOD (wheel, pressure), SEQ (seq, arp), "
		"MACHINE (COMBINE, split, morph, RATE), + = the engine's own pages. Hold a step (from Clip) + turn = its lock.",
		"In / Out = edit SOUND 1 / SOUND 2 (Shift: copy the other one onto it). COMBINE = ENSEMBLE, MORPH, SPLIT, VELSPLIT. User = save the sound in "
		"the bank (Browse, User = its page). Undo = 16 levels, Shift + Undo = redo.",
		"Scene buttons = the 32 scenes (A1-D8: the buttons = the rack's page shown) (sound, arpeggio, sequence): tap = next bar (Shift: now), held = store (empty, or the one that plays), "
		"Delete + scene = clear, Duplicate + scene = copy. MORPH (MACHINE) = their glide.",
		"Touch strip = the morph SOUND 1 > SOUND 2 in MORPH, the balance otherwise (it stays); Shift + strip = the bender. Repeat held = roll. "
		"Pad pressure: per note on the Juno-106, the Polysix, VECTOR, POLY SEM and the CS-80, for all notes on the others (MOD says where).",
		"Four engines of the house (after the others in the list): VECTOR, four waves on a cross (Prophet VS, Wavestation): X Y the point, "
		"MOTION draws a figure by itself (CIRCLE, EIGHT, SWING, SWEEP at each note, LOOP, RANDOM), the pressure of a pad pushes its note up "
		"the cross, Shift + strip moves the point left - right (it stays where the finger leaves it). ADDITIVE, BRUME's partials played in "
		"chords (Kawai K5): SLOPE bright to dark, EVEN, FORMANT, SPEC ENV opens the spectrum at each chord, pressure = brighter. POLY SEM, "
		"eight Oberheim SEMs (Four / Eight Voice): MODE LP > NOTCH > HP, BP, SPREAD = the pan pots, DRIFT, UNISON, GLIDE, pressure opens "
		"each note's filter. CS-80, two layers a voice, a high-pass and a low-pass each: the pressure of a pad brightens its own note and "
		"makes it sing (AT BRILL, AT VIB), Shift + strip = the ribbon (the pitch slides from where the finger lands, home when it lets go). "
		"GEN of SOUND (DRAW) asks these four for a sound of their own, for the style's role, not a factory sound.",
		"GEN IN / MUT IN (the foot, after CV 2): a trigger (over 1 V) = Shift + New (GEN) / New (MUTATE), on Core's bar while the "
		"sequence plays, or at once (Device > SEQ 6/6 CHAIN, encoder 5 Trig = BAR / NOW). Encoders 6-8 = AUTO: Every OFF / 1 / 2 / 4 / "
		"8 / 16 rounds of the sequence, a MUTATE at Chance (0-100 %), Mode ANCHOR (each one from the anchor, as New) or DRIFT (each one "
		"from the last: the line wanders; Delete + New = home, a GEN or a hand's edit = a new home). One entry of Undo for a run of them.",
		facade::kModHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
		"CANOPEE's inserts: one a sound, on the sound edited (S1 / S2, as every tab; in MORPH they share SOUND 1's). PRE = on the engine's sound, before the "
		"layer's level, chorus, echo and reverb; POST = after them. Kept in the sound (scenes, bank, patch); a factory sound "
		"leaves them as they are. On the panel: S1 INSERT and S2 INSERT, a click = the menu.",
		"CANOPEE's targets: the controls of the tabs for SOUND 1 (S1:CUTOFF), SOUND 2 (S2:; in MORPH they wait) or the sound edited (*: follows "
		"In / Out), the machine's (BALANCE, ENERGY, SPLIT, the Gates of the sequence and the arpeggio), and every param of each "
		"engine (+ENGINE > S1 > Juno-106 > page > control): it moves while that engine plays there, as a lock. "
		"CV OUT: PITCH (the last note, 1 V/oct), GATE, VELOCITY, PRESSURE, ARP GATE, SEQ GATE, S1 ENV / S2 ENV (how loud each "
		"sound is), ENERGY, MORPH (a scene gliding in), or a control as it plays.",
		"THE SEQUENCE WITH THE MOUSE (right of the editor, as the pads of Clip: a note is a disc, the bigger the louder, and its name): click a step = the pen (the last notes "
		"played) / erased; drag a step to a later one = it lasts up to there (drag its end back = shorter); Shift + click = soft (40) / back to 100; Alt + click = the last step; " RACK_MOD_CTRL_NAME " + drag = the step copied where it is let go; the wheel = its notes a degree "
		"of the mood (Shift: an octave); right click = the step: notes (the pen, a chord, one note), velocity, length, probability, "
		"condition, micro, ratchet, slide, accent, tie, rest, hold up to a step, its locks, copy / paste, clear. What the step under the mouse holds "
		"is written on its first line. Under it the keys of the row of Clip (LEN - / + : Shift = 16), SEQ, REC, UNDO, REDO; right click on the title = rate, gate, length. A right click "
		"on a scene = store, copy, clear. Every click is one entry of the Undo, as on the Push.",
		facade::kEditorHelp,
		"CANOPEE's editor (under SOUND 1, left of the sequence): S1 / S2 on the left = the sound edited on the panel (a click on the engine or on SOUNDS of a card goes there too; the Push's In / Out does not move; "
		"PUSH = follow it). SOURCE: COMBINE, Engine, Sound, On, Octave, Semi, Detune, and S2>S1, S1>S2; FILTER, "
		"AMP = the common controls of the engine edited (the filter and the envelope drawn, their points dragged); FX, its INSERT and "
		"INSERT 2 (one insert a sound); MOD: LFO Rate, the engine's wheel, what the pressure moves, CV IN, CV OUT; SEQ: the sequence, "
		"the arpeggiator, ROLL and its rate; MACHINE: COMBINE, the splits, balance, ENERGY, MORPH, RATE, Level, and the row of Note "
		"(LATCH, LAYOUT, VOICING, FLAVOUR, V.LEAD); + = every page of the engine the sound edits, as its instrument names them. "
		"The bar: UNDO, REDO, S2>S1, S1>S2, ARP, SEQ, SOUND (the Push's In / Out), SOLO, OCT- / OCT+, ROLL, USER (save, load). A step's locks: right "
		"click on the step > Settings of this step only (its frame turns yellow), then turn a control. Scenes: click = the next bar, "
		"Shift + click = now, held = store (if empty, or it plays), right click = copy, clear.",
	},
	true,
};

/// (v3 POLLEN) POLLEN's help: what differs from CANOPEE's (the rest is CANOPEE's).
const facade::Help kPollenHelp = {
	"POLLEN \xC2\xB7 a granular cloud played on the pads \xC2\xB7 it eats any machine of the rack, a file, or its nine seeds",
	"No cable at all: Core mixes it \xC2\xB7 OUT L / R, S1 and S2 apart \xC2\xB7 V/OCT + GATE (poly) are more keys. The panel is CANOPEE's.",
	{
		"Note = KEYS+GEST: rows 1-7 a keyboard in Core's mood (C4 = the sound as it is), each key a cloud of grains at its pitch; the pressure of a "
		"pad thickens its cloud and shortens its grains. The top row = eight gestures, held (Shift + pad = kept, again = off): FREEZE (the cloud "
		"frozen: the memory stops), SWARM, DUST (tiny grains), STRETCH (long grains, the position crawling), REVERSE, SHIMMER (octaves up), "
		"SCATTER, STUTTER (the position held, a grain each 1/16). LAYOUT (Note's row, MACHINE 2/3) turns to CHORDS, KEYS, 1 FINGER as CANOPEE's.",
		"Touch strip = POSITION (where in the sound the grains are read; it stays where the finger leaves it). Shift + strip = the bender.",
		"The engine GRAINS (Device > SOURCE, + = its pages CLOUD, SOURCE, GRAIN, AMP): POSITION SPRAY SIZE (5 ms .. 1 s) DENSITY (1.5 .. 180 a "
		"second) PITCH JITTER OCTAVE REVERSE; FROM = SEED (VOICE, CHOIR, BELLS, STRINGS, GLASS, WIND, METAL, PLUCK, BEATS), a machine of the "
		"rack without a cable (FORET ... SPORE: eight seconds of it kept without end, POSITION 0 = now, 1 = eight seconds ago) or VOX IN "
		"(ORAGE's microphone jack), or FILE; FREEZE, IN GAIN, SCAN (the position walking), DRIFT, SYNC (the grains on Core's 1/8, 1/16, "
		"1/32); SHAPE (smooth, flat, struck), SPREAD, CUTOFF, RESO; an envelope a key.",
		"A WAV into the cloud: right click > SOUND 1 / SOUND 2: load a WAV into GRAINS (eight seconds at most). A file, and a machine's cloud "
		"frozen (FREEZE on), are kept with the patch.",
		"GEN (Shift + New, + a pad of the bottom row = the style): a cloud of the style (the seeds it eats, its grains, SYNC on the tempo for "
		"the tekno and the hard ones, slow and wide for the chill ones) and the chords of the style; New = MUTATE. FROM stays what you chose: "
		"GEN never cuts the machine POLLEN eats.",
		"Everything else is CANOPEE's: two sounds (SOUND 1, SOUND 2), the sequence, the arpeggio, the 32 scenes, FREEZE, AUTO STORE, MOD, the "
		"inserts, the sends, LIVE, Undo, the editor of the panel; Device > SOURCE, Engine: GRAINS first, then every engine of CANOPEE.",
		facade::kModHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
	},
	true,
};
/// (v3 SOURCE) SOURCE's help.
const facade::Help kSourceHelp = {
	"SOURCE \xC2\xB7 the voice \xC2\xB7 a VP-330 vocoder, a talking voice (Speak & Spell), a choir, a harmonizer, sung by any machine of the rack",
	"No cable at all: Core mixes it \xC2\xB7 OUT L / R, S1 and S2 apart \xC2\xB7 V/OCT + GATE (poly) are more keys. The panel is CANOPEE's.",
	{
		"Note = KEYS+GEST: rows 1-7 a keyboard in Core's mood; the top row = eight gestures, held (Shift + pad = kept): AAH, OOH (the vowel "
		"held), ROBOT (monotone, harder), OCT+, WHISPER (breath, no voice), FREEZE (the word, the spectrum held), STUTTER (on the 1/16), TALK "
		"(the next word now, without a key). Touch strip = VOWEL (the VP-330, CHOIR: aah > ooh), FORMANT (SPEAK), DRY (HARMO).",
		"VP-330 (the vocoder): MOD = who talks (SPEAK: the talking voice, a word of the PHRASE a key; VOWELS: a voice on VOWEL; a machine of the "
		"rack; VOX IN), CARRIER = who sings (VP-330: its own saws on the keys; CANOPEE, SPORE, RACINE... without a cable: then the keys open "
		"it; NOISE: a whisper); BANDS, FORMANT, SIBIL, REACT, WIDTH, HOLD (the spectrum frozen); HUMAN (its formant choir), ENSEMBLE.",
		"SPEAK: each key says a word of the PHRASE (DIGITS, COUNT, TEKNO, ACID, PSY, RAVE, ROBOT, SPELL, ELEMENTS, PLUR, BOOM, VOWELS, TRIBE, DARK, "
		"UP, YESNO; MY 1-8 = yours, typed in the header of the panel) at its pitch: MODE WORD (the next word a note; the notes of a chord say the same word), LOOP (the phrase goes on while held, "
		"a word on Core's 1/8), ONE (always WORD), SING (a syllable a note, its vowel held with the key); VARY (no word twice the same), VIBRATO; SPEED, INFLECT (the falling voice of the toy), OCTAVE, FORMANT (a giant .. a child), BUZZ, "
		"WHISPER, LO-FI (the rate down to 4 kHz) and BITS (down to 3). CHIP (page TOY): who talks, FORMANT, SPELL (linear prediction) or MOUTH (four bits); BEND upsets the last two.",
		"CHOIR: the voices of CANOPEE (VOWEL, FORMANT, singers). HARMO: what comes FROM (the talking voice looping its PHRASE, a machine, VOX "
		"IN) taken to every key held: TUNE = its pitch found and taken to the keys (the voice played by the keys), SHIFT = C4 as it is; METHOD VOICE = the mouth keeps its size on every note (FORMANT moves it), TAPE = it goes up with the note; DRY.",
		"GEN (Shift + New + a pad of the bottom row): the voice of the style (words and the toy for the tekno, the hard ones; the choir and the "
		"vowels for the chill ones; the vocoder and the harmonies for the psy), the chords of the style. MOD, CARRIER and FROM stay what you chose.",
		"Everything else is CANOPEE's: two sounds, the sequence, the arpeggio, the 32 scenes, FREEZE, AUTO STORE, MOD, the inserts, the sends, LIVE, "
		"Undo, the editor of the panel; Device > SOURCE, Engine: VP-330, SPEAK, CHOIR, HARMO first, then every engine of CANOPEE.",
		facade::kModHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
	},
	true,
};

inline NVGcolor rgbOf(uint32_t rgb, float alpha = 1.f) {
	return nvgRGBAf(((rgb >> 16) & 0xFF) / 255.f, ((rgb >> 8) & 0xFF) / 255.f, (rgb & 0xFF) / 255.f, alpha);
}

/// The name of an engine, in the panel's one face, in its maker's spirit:
/// spacing and slant only (one family everywhere, the owner's rule).
inline void engineName(NVGcontext* vg, float x, float y, int engine, const char* name, float size, float alpha = 1.f) {
	const canopee::EngineInfo& info = canopee::kEngines[engine];
	nvgSave(vg);
	nvgTranslate(vg, x, y);
	float spacing = 0.6f;
	switch (info.style) {
		case canopee::STYLE_ROLAND: spacing = 2.f; break;
		case canopee::STYLE_YAMAHA: spacing = 2.8f; break;
		case canopee::STYLE_CLAVIA:
		case canopee::STYLE_ACCESS: nvgSkewX(vg, -0.2f); break;
		case canopee::STYLE_SEQUENTIAL: nvgSkewX(vg, -0.1f); spacing = 1.f; break;
		case canopee::STYLE_KORG: spacing = 1.2f; break;
		default: break;
	}
	cernes::text(vg, 0.f, 0.f, name, size, rgbOf(info.rgb, alpha), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, spacing);
	nvgRestore(vg);
}

/// The morph slider, the strip's twin: S1 on the left, S2 on the right. A
/// groove of the two engines' colours, a round thumb of wood with a slit.
struct MorphSlider : app::SliderKnob {
	NVGcolor a = nvgRGB(0x7C, 0xF0, 0xB0), b = nvgRGB(0xB8, 0x8C, 0xF0);
	MorphSlider() {
		horizontal = true;
		box.size = Vec(G::kMorphW, 22.f);
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		engine::ParamQuantity* pq = getParamQuantity();
		float v = pq ? pq->getScaledValue() : 0.f;
		float w = box.size.x, h = box.size.y;
		cernes::rrect(vg, 0.f, h / 2.f - 3.f, w, 6.f, 3.f, nvgRGBA(0, 0, 0, 140));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 1.f, h / 2.f - 2.f, w - 2.f, 4.f, 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, 0.f, w, 0.f, cernes::alpha(a, 0.85f), cernes::alpha(b, 0.85f)));
		nvgFill(vg);
		for (int k = 0; k <= 4; k++)
			cernes::vline(vg, 9.f + (w - 18.f) * k / 4.f, h / 2.f + 6.f, h / 2.f + 9.f, cernes::ink(k == 2 ? 0.45f : 0.22f));
		float kx = 9.f + v * (w - 18.f);
		cernes::trunk(vg, kx, h / 2.f, 9.f, 0.5f, cernes::mix(a, b, v), 0.5f);
	}
};

/// A place of the panel the mouse clicks (an engine, a sound, a scene, INIT).
struct CanopeeClick : widget::OpaqueWidget APP_SPOTS {
	const char* word_ = "";  // what is written there
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override { return word_[0] && same(word, word_) && place(this, box.zeroPos(), out); }
#endif
	std::function<void()> action;
	std::function<void()> menu;  // a right click (a scene: store, copy, clear)
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && action) {
			action();
			e.consume(this);
		}
		else if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT && menu) {
			menu();
			e.consume(this);
		}
	}
};

// --- (lot 21) the words SOURCE says, written by hand ------------------------------------------------
/// A line of MY 1 .. MY 8 changed: an entry of the window's Undo.
struct WordsUndo : history::ModuleAction {
	int slot = 0;
	std::string was, now;
	void put(const std::string& t) {
		if (Canopee* m = dynamic_cast<Canopee*>(APP->engine->getModule(moduleId)))
			m->core().mine.set(slot, t);
	}
	void undo() override { put(was); }
	void redo() override { put(now); }
};
/// Writes line `slot`; `say`: the sound edited says it from now on.
inline void writeWords(Canopee* m, int slot, const std::string& text, bool say) {
	if (!m || slot < 0 || slot >= voix::kMine)
		return;
	const std::string was = m->core().mine.text(slot);
	m->core().mine.set(slot, text);
	const std::string now = m->core().mine.text(slot);
	if (now != was) {
		WordsUndo* h = new WordsUndo;
		h->name = string::f("write MY %d", slot + 1);
		h->moduleId = m->id;
		h->slot = slot;
		h->was = was;
		h->now = now;
		APP->history->push(h);
	}
	if (say && !now.empty())
		m->askWords_.store(slot);
}
/// The line one types in: Enter keeps it and the sound says it, Esc leaves it as it was, a click elsewhere keeps it.
struct WordsField : ui::TextField {
	Canopee* module = nullptr;
	int slot = 0, seen = -1, seenSlot = -1;
	bool typing() const { return APP->event->getSelectedWidget() == this; }
	void fresh() {
		if (!module || typing())
			return;
		const int s = module->core().mine.serial();
		if (s == seen && slot == seenSlot)
			return;
		seen = s;
		seenSlot = slot;
		text = module->core().mine.text(slot);
		cursor = selection = static_cast<int>(text.size());
	}
	void step() override {
		fresh();
		ui::TextField::step();
	}
	void leave(bool keep, bool say) {
		if (keep)
			writeWords(module, slot, text, say);
		seen = -1;
		if (typing())
			APP->event->setSelectedWidget(nullptr);
	}
	void onDeselect(const DeselectEvent& e) override {
		if (seen != -1)  // neither Enter nor Esc: a click elsewhere
			writeWords(module, slot, text, false);
		seen = -1;
		ui::TextField::onDeselect(e);
	}
	void onSelectText(const SelectTextEvent& e) override {
		if (text.size() < static_cast<size_t>(voix::kMineChars) || cursor != selection)
			ui::TextField::onSelectText(e);
		else
			e.consume(this);
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			leave(true, true);
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.key == GLFW_KEY_ESCAPE) {
			leave(false, false);
			e.consume(this);
			return;
		}
		ui::TextField::onSelectKey(e);
	}
	static constexpr float kPad = 8.f, kSize = 12.f;
	static float wide(NVGcontext* vg, const std::string& s) { return cernes::width(vg, s.c_str(), kSize); }
	/// How far the line is moved to the left for the cursor to be seen.
	float slid(NVGcontext* vg) const {
		if (!typing())
			return 0.f;
		return std::max(0.f, wide(vg, text.substr(0, static_cast<size_t>(cursor))) - (box.size.x - 2.f * kPad));
	}
	int getTextPosition(Vec p) override {
		NVGcontext* vg = APP->window->vg;
		const float off = slid(vg);
		int best = 0;
		for (int i = 1; i <= static_cast<int>(text.size()); i++) {
			if (i < static_cast<int>(text.size()) && (static_cast<uint8_t>(text[static_cast<size_t>(i)]) & 0xC0) == 0x80)
				continue;
			if (kPad - off + wide(vg, text.substr(0, static_cast<size_t>(i))) <= p.x + 3.f)
				best = i;
		}
		return best;
	}
	void draw(const DrawArgs& a) override {
		const bool on = typing();
		NVGcontext* vg = a.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f, 4.f);
		nvgFillColor(vg, nvgRGBA(12, 8, 7, 235));
		nvgFill(vg);
		nvgStrokeColor(vg, on ? resin() : cernes::ink(0.22f));
		nvgStrokeWidth(vg, 1.f);
		nvgStroke(vg);
		const float y = box.size.y / 2.f + 0.5f;
		if (text.empty() && !on) {
			cernes::textCut(vg, kPad, y, "type words here, Enter: SPEAK says them", kSize, cernes::dim(), box.size.x - 2.f * kPad);
			return;
		}
		nvgSave(vg);
		nvgIntersectScissor(vg, kPad - 2.f, 0.f, box.size.x - 2.f * kPad + 4.f, box.size.y);
		const float x = kPad - slid(vg);
		if (on && selection != cursor) {
			const float a0 = wide(vg, text.substr(0, static_cast<size_t>(std::min(cursor, selection)))), a1 = wide(vg, text.substr(0, static_cast<size_t>(std::max(cursor, selection))));
			nvgBeginPath(vg);
			nvgRect(vg, x + a0, 4.f, a1 - a0, box.size.y - 8.f);
			nvgFillColor(vg, resin(0.4f));
			nvgFill(vg);
		}
		cernes::text(vg, x, y, text.c_str(), kSize, cernes::ink());
		if (on) {
			nvgBeginPath(vg);
			nvgRect(vg, x + wide(vg, text.substr(0, static_cast<size_t>(cursor))), 5.f, 1.2f, box.size.y - 10.f);
			nvgFillColor(vg, cernes::ink());
			nvgFill(vg);
		}
		nvgRestore(vg);
	}
};
/// The same line in a menu (CANOPEE and POLLEN, whose panels have no room for one).
struct WordsItem : ui::TextField {
	Canopee* module = nullptr;
	int slot = 0;
	WordsItem(Canopee* m, int s) : module(m), slot(s) {
		box.size.x = 380.f;
		placeholder = string::f("MY %d: type words, Enter", s + 1);
		text = m->core().mine.text(s);
		cursor = selection = static_cast<int>(text.size());
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			writeWords(module, slot, text, true);
			if (ui::MenuOverlay* o = getAncestorOfType<ui::MenuOverlay>())
				o->requestDelete();
			e.consume(this);
		}
		if (!e.getTarget())
			ui::TextField::onSelectKey(e);
	}
};
/// SOURCE's header: which line (a click = the eight of them), and the line.
struct WordsBar : widget::OpaqueWidget APP_SPOTS {
	static constexpr float kTag = 58.f;
	Canopee* module = nullptr;
	WordsField* field = nullptr;
	WordsBar(Canopee* m, Vec pos, Vec size) : module(m) {
		box.pos = pos;
		box.size = size;
		field = new WordsField;
		field->module = m;
		field->box.pos = Vec(kTag + 4.f, 0.f);
		field->box.size = Vec(size.x - kTag - 4.f, size.y);
		addChild(field);
	}
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override {
		if (same(word, "#words"))
			return place(this, field->box, out);
		return same(word, "MY") && place(this, math::Rect(Vec(), Vec(kTag, box.size.y)), out);
	}
#endif
	void draw(const DrawArgs& a) override {
		nvgBeginPath(a.vg);
		nvgRoundedRect(a.vg, 0.5f, 0.5f, kTag - 1.f, box.size.y - 1.f, 4.f);
		nvgFillColor(a.vg, nvgRGBA(12, 8, 7, 235));
		nvgFill(a.vg);
		nvgStrokeColor(a.vg, cernes::ink(0.22f));
		nvgStrokeWidth(a.vg, 1.f);
		nvgStroke(a.vg);
		cernes::text(a.vg, 9.f, box.size.y / 2.f + 0.5f, string::f("MY %d", field->slot + 1).c_str(), 12.f, resin());
		nvgBeginPath(a.vg);
		nvgMoveTo(a.vg, kTag - 16.f, box.size.y / 2.f - 2.f);
		nvgLineTo(a.vg, kTag - 8.f, box.size.y / 2.f - 2.f);
		nvgLineTo(a.vg, kTag - 12.f, box.size.y / 2.f + 3.f);
		nvgClosePath(a.vg);
		nvgFillColor(a.vg, cernes::ink(0.7f));
		nvgFill(a.vg);
		OpaqueWidget::draw(a);
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.getTarget() && e.getTarget() != this)
			return;
		if (e.action == GLFW_PRESS && e.pos.x < kTag && module) {
			e.consume(this);
			ui::Menu* menu = createMenu();
			menu->addChild(createMenuLabel("The words it says (Phrase MY 1 .. MY 8)"));
			for (int k = 0; k < voix::kMine; k++) {
				std::string t = module->core().mine.text(k);
				if (t.size() > 48)
					t = t.substr(0, 45) + "...";
				menu->addChild(createCheckMenuItem(string::f("MY %d", k + 1), t.empty() ? "--" : t, [=]() { return field->slot == k; },
				                                   [=]() {
					                                   field->slot = k;
					                                   if (!module->core().mine.text(k).empty())
						                                   module->askWords_.store(k);
				                                   }));
			}
			menu->addChild(new ui::MenuSeparator);
			menu->addChild(createMenuItem("Write it in phonemes, to correct a word", "", [=]() {
				writeWords(module, field->slot, voix::Mine::phonemes(module->core().mine.text(field->slot)), true);
			}, module->core().mine.text(field->slot).empty()));
			menu->addChild(createMenuLabel("Mode WORD: a word a note.  SING: a syllable a note, held"));
			menu->addChild(createMenuLabel("[T EH1 K N OW] = phonemes (1: the stress).  ~ = the vowel goes on, a note more"));
		}
	}
};

/// The menu of a jack of CANOPEE (core/ModIn.hpp): the tabs as on every
/// machine (facades/ModMenu.hpp), but "+ENGINE" by layer, engine and page:
/// the params of every engine (some 1800) would not fit one list.
inline void canopeeModMenu(ui::Menu* menu, core::ModIn* mod, const core::ModTable* table, const canopee::Canopee* c, int slot) {
	if (!mod || !table || slot < 0 || slot >= core::kModSlots)
		return;
	bool out = slot >= core::kModIns;
	int o = slot - core::kModIns;
	auto current = [mod, slot, out, o]() {
		return out ? mod->shownSource[o].load(std::memory_order_relaxed) : mod->shownTarget[slot].load(std::memory_order_relaxed);
	};
	auto valueOf = [table, out](int i) { return out ? table->sourceOfTarget(i) : i; };
	char buf[48];
	core::ModIn::slotName(slot, buf, sizeof(buf));
	menu->addChild(createMenuLabel(std::string(out ? "CV " : "") + buf + (out ? ": what it gives" : ": what it modulates")));
	if (!out)
		menu->addChild(createCheckMenuItem("None", "", [current]() { return current() < 0; }, [mod, slot]() { mod->askSet(slot, -1); }));
	else {
		for (int s = 0; s < core::CVS_COMMON + table->naturalCount; s++) {
			if (!table->sourceValid(s))
				continue;
			table->sourceName(s, buf, sizeof(buf));
			menu->addChild(createCheckMenuItem(s == core::CVS_OFF ? "Off" : buf, "", [current, s]() { return current() == s; },
			                                   [mod, slot, s]() { mod->askSet(slot, s); }));
		}
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("A control, as it plays:"));
	}
	auto item = [mod, slot, current](ui::Menu* sub, const char* text, int value) {
		sub->addChild(createCheckMenuItem(text, "", [current, value]() { return current() == value; }, [mod, slot, value]() { mod->askSet(slot, value); }));
	};
	// The tabs, the engines' pages apart.
	for (int tab = 0; tab < core::TAB_PLUS; tab++) {
		int here = -1;
		bool any = false;
		for (int i = 0; i < table->count; i++)
			if (table->t[i].tab == tab) {
				any = true;
				if (valueOf(i) == current())
					here = i;
			}
		if (!any)
			continue;
		char name[16], right[24] = "";
		table->tabName(tab, name, sizeof(name));
		if (here >= 0)
			table->label(here, right, sizeof(right));
		menu->addChild(createSubmenuItem(name, right, [table, tab, valueOf, item](ui::Menu* sub) {
			for (int i = 0; i < table->count; i++) {
				if (table->t[i].tab != tab)
					continue;
				char lb[24];
				table->label(i, lb, sizeof(lb));
				item(sub, lb, valueOf(i));
			}
		}));
	}
	// +ENGINE: UPPER / LOWER > the engine (the one that plays there marked) > its page > its control.
	int here = -1;
	for (int i = 0; i < table->count; i++)
		if (pushcanopee::modNative(table->t[i]) && valueOf(i) == current())
			here = i;
	char right[24] = "";
	if (here >= 0)
		table->label(here, right, sizeof(right));
	menu->addChild(createSubmenuItem("+ENGINE", right, [table, c, valueOf, item](ui::Menu* layers) {
		for (int l = 0; l < canopee::kLayers; l++)
			layers->addChild(createSubmenuItem(l == 0 ? "S1" : "S2", "", [table, c, valueOf, item, l](ui::Menu* engines) {
				for (int e = 0; e < canopee::E_COUNT; e++) {
					bool plays = c && c->plays(l, e);
					engines->addChild(createSubmenuItem(plays ? c->infoOn(l, e).name : canopee::kEngines[e].name, plays ? "plays" : "", [table, c, valueOf, item, l, e](ui::Menu* pages) {
						int maxPage = 0;
						for (int i = 0; i < table->count; i++) {
							canopee::Canopee::LockTarget lt = canopee::Canopee::lockTarget(table->t[i].ref);
							if (pushcanopee::modNative(table->t[i]) && lt.layer == l && lt.engine == e && table->t[i].page > maxPage)
								maxPage = table->t[i].page;
						}
						for (int pg = 0; pg <= maxPage; pg++) {
							char pname[24];
							const core::DevicePage* dp = c && pg > 0 ? c->hostOf(l, e).pages().at(pg) : nullptr;
							if (pg == 0)
								std::snprintf(pname, sizeof(pname), "%s (first page)", canopee::kEngines[e].tag);
							else
								std::snprintf(pname, sizeof(pname), "%d %s", pg + 1, dp ? dp->name : "");
							pages->addChild(createSubmenuItem(pname, "", [table, valueOf, item, l, e, pg](ui::Menu* controls) {
								for (int i = 0; i < table->count; i++) {
									const core::ModTarget& m = table->t[i];
									canopee::Canopee::LockTarget lt = canopee::Canopee::lockTarget(m.ref);
									if (!pushcanopee::modNative(m) || lt.layer != l || lt.engine != e || m.page != pg)
										continue;
									const char* own = std::strchr(m.name, ' ');  // past the tag
									item(controls, own && own[1] ? own + 1 : m.name, valueOf(i));
								}
							}));
						}
					}));
				}
			}));
	}));
}

/// A jack of the bay, with CANOPEE's menu after Rack's own (right click).
struct CanopeeModJack : look::Jack {
	core::ModIn* mod = nullptr;
	const core::ModTable* table = nullptr;
	const canopee::Canopee* cnp = nullptr;
	int slot = 0;
	void appendContextMenu(ui::Menu* menu) override {
		if (!mod)
			return;
		menu->addChild(new MenuSeparator);
		canopeeModMenu(menu, mod, table, cnp, slot);
	}
};
/// The name under a jack (facade::ModLabel), the same menu on a click.
struct CanopeeModLabel : facade::ModLabel {
	const canopee::Canopee* cnp = nullptr;
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && (e.button == GLFW_MOUSE_BUTTON_RIGHT || e.button == GLFW_MOUSE_BUTTON_LEFT) && mod) {
			ui::Menu* menu = createMenu();
			canopeeModMenu(menu, mod, table, cnp, slot);
			e.consume(this);
		}
	}
};

/// Everything that moves outside the editor and the sequence: the two cards,
/// the sound's name and the morph's ends, the scenes, the scope, the lines of
/// the arpeggiator and the sequence, ENERGY. In a framebuffer repainted only
/// when what it shows changes (30 Hz at most: the scope).
struct CanopeeDisplay : widget::Widget {
	facade::FbCache cache{1.f / 30.f};
	/// (2026-11-20, perf GPU) The scope in a framebuffer of its own
	/// (CanopeeScope, over it, at 30 Hz while it sounds); the rest (the cards,
	/// the scenes, the lines) again only when it changes. The whole display was
	/// painted again 30 times a second.
	bool scopeApart = false;
	/// What the scope draws: where its ring is written only when it holds a
	/// sound (a silent ring draws the same flat line wherever it is).
	void addScope(core::PaintSig& g) const {
		if (!module)
			return;
		bool heard = false;
		for (int i = 0; i < Canopee::kScope && !heard; i++)
			heard = module->scope_[i] != 0.f;
		if (heard)
			g.addInt(module->scopeAt_.load(std::memory_order_relaxed));
		g.addBytes(module->scope_, sizeof(module->scope_));
	}
	MorphSlider* slider = nullptr;
	void step() override {
		core::PaintSig g;
		if (module) {
			canopee::Canopee* c = &module->core();
			for (int son = 0; son < 2; son++) {
				int l = c->sonLayer(son), engine = c->sonEngine(son);
				g.addInt(l), g.addInt(engine);
				if (l >= 0 && l < canopee::kLayers) {
					g.addBool(c->mute[l]), g.addBool(c->sound.layer[l].on), g.addFloat(c->sound.layer[l].level);
					if (engine >= 0 && engine < canopee::E_COUNT)
						g.addText(c->hostOf(l, engine).pressureWhat());
				}
			}
			g.addInt(c->combine()), g.addBool(c->empty()), g.addInt(c->sonEdited());
			g.addInt(c->sound.a[canopee::kUpper].engine), g.addInt(c->sound.b[canopee::kUpper].engine);
			g.addBool(c->arp.on), g.addInt(c->arp.mode), g.addInt(c->arp.rate), g.addInt(c->arp.octaves);
			g.addBool(c->seq.playing), g.addInt(c->seq.length), g.addInt(c->seq.rate), g.addBool(c->seq.record), g.addInt(c->rateClock.rate), g.addInt(core::meter::ticksPerBar());
			g.addText(c->sound.name);
			g.addInt(c->scene), g.addInt(c->sceneQueued), g.addFloat(c->energy());
			for (int i = 0; i < canopee::Canopee::kScenes; i++)
				g.addBool(c->sceneUsed(i));
			g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
			// (2026-11-20, perf GPU) where the scope's ring is written only when it
			// holds a sound: a silent ring draws the same flat line wherever it is.
			if (!scopeApart)
				addScope(g);
			if (c->sceneQueued >= 0)  // (corr3) it blinks only while one waits
				g.addBlink(system::getTime(), 0.5);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	Canopee* module = nullptr;

	/// A sound's card: SON n and its state, the engine big in its colour, SOUNDS,
	/// what the pressure moves, COMBINE (SON 2), the level. Framed in the engine's
	/// colour when the Push edits it. In MORPH SON 2 is UPPER's B: its on / off
	/// and level are SON 1's.
	void card(NVGcontext* vg, float x0, int son) {
		using namespace cernes;
		const float w = G::kCardW, y0 = G::kCardY, h = G::kCardH;
		canopee::Canopee* c = module ? &module->core() : nullptr;
		int l = c ? c->sonLayer(son) : son;
		// (v3) the browser's picture: each machine's own engines
		const int lk = canopeeLook();
		const int demo0 = lk == pushcanopee::VAR_POLLEN ? canopee::E_GRAINS : lk == pushcanopee::VAR_SOURCE ? canopee::E_VOCODER : canopee::E_JUNO;
		const int demo1 = lk == pushcanopee::VAR_POLLEN ? canopee::E_GRAINS : lk == pushcanopee::VAR_SOURCE ? canopee::E_CHOIR : canopee::E_PROPHET5;
		int engine = c ? c->sonEngine(son) : (son == 0 ? demo0 : demo1);
		engine = engine < 0 || engine >= canopee::E_COUNT ? 0 : engine;
		bool one = c ? son == 1 && c->combine() == canopee::CB_ONE : false;
		bool muted = c && !(son == 1 && c->combine() == canopee::CB_MORPH) && c->mute[l];
		bool empty = c && c->empty();
		bool on = c ? c->sound.layer[l].on && !muted : true;
		bool focus = c ? c->sonEdited() == son : son == 0;
		const canopee::EngineInfo& info = canopee::kEngines[engine];
		NVGcolor ec = rgbOf(info.rgb);
		// The engine's colour: a band at the left edge, the frame when edited.
		rrect(vg, x0 + 6.f, y0 + 10.f, 3.f, h - 20.f, 1.5f, alpha(ec, on ? 1.f : 0.3f));
		if (focus)
			rstroke(vg, x0 - 1.f, y0 - 1.f, w + 2.f, h + 2.f, 8.f, alpha(ec, 0.75f), 1.4f);
		text(vg, x0 + 20.f, y0 + 14.f, canopee::kSonNames[son], kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		const char* state = empty ? "EMPTY" : one ? "1 SOUND" : muted ? "MUTE" : on ? "ON" : "OFF";
		NVGcolor sc = one || empty ? faint() : muted ? rgb(kMute) : on ? ec : dim();
		light(vg, x0 + w - 16.f, y0 + 14.f, on && !one && !empty, sc, 3.5f);
		text(vg, x0 + w - 26.f, y0 + 14.5f, state, kFontLabel, sc, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		engineName(vg, x0 + 20.f, y0 + 42.f, engine, c ? c->sonInfo(son).name : info.name, 26.f, on ? 1.f : 0.45f);
		// SOUNDS: the library (its click is a CanopeeClick over it).
		key(vg, x0 + w - 98.f, y0 + 31.f, 82.f, 22.f, false, ec, "SOUNDS", kFontLabel);
		// The second line: what the pressure moves; COMBINE on SON 2.
		if (c) {
			const char* press = c->hostOf(l, engine).pressureWhat();
			float pw = w - 40.f;
			if (son == 1) {
				char buf[48];
				int cb = c->combine();
				if (cb == canopee::CB_MORPH)
					std::snprintf(buf, sizeof(buf), "MORPH FROM S1%s", engine == c->sound.a[canopee::kUpper].engine ? "" : "  (XFADE)");
				else if (cb == canopee::CB_ONE)
					std::snprintf(buf, sizeof(buf), "%s", "OFF  \xC2\xB7  COMBINE ADDS IT");
				else
					std::snprintf(buf, sizeof(buf), "%s", canopee::kCombineNames[cb]);
				text(vg, x0 + w - 16.f, y0 + 66.f, buf, kFontLabel, ec, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
				pw = w - 52.f - width(vg, buf, kFontLabel);
			}
			textCut(vg, x0 + 20.f, y0 + 66.f, press, kFontSection, dim(), pw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		}
		else
			text(vg, x0 + 20.f, y0 + 66.f, son == 0 ? "pressure: per note" : "ENSEMBLE", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
		// The level.
		float level = c ? c->sound.layer[l].level / 1.5f : 0.66f;
		rrect(vg, x0 + 20.f, y0 + h - 10.f, w - 36.f, 3.f, 1.5f, nvgRGBA(0, 0, 0, 120));
		rrect(vg, x0 + 20.f, y0 + h - 10.f, (w - 36.f) * clamp(level, 0.f, 1.f), 3.f, 1.5f, alpha(ec, on ? 0.9f : 0.35f));
	}

	/// The scope at the foot, right (scissored in its well).
	void drawScope(NVGcontext* vg) {
		using namespace cernes;
		float sx = kScopeX, sy = G::kFootY + 2.f, sw = kScopeW, sh = kH - 8.f - sy;  // (2026-12-10) after GEN / MUT IN
		if (module) {
			int at = module->scopeAt_.load(std::memory_order_relaxed);
			nvgSave(vg);
			nvgIntersectScissor(vg, sx, sy, sw, sh);
			nvgBeginPath(vg);
			for (int i = 0; i < Canopee::kScope; i++) {
				float v = module->scope_[(at + i) % Canopee::kScope] / 8.f;
				v = v < -1.f ? -1.f : (v > 1.f ? 1.f : v);
				float x = sx + 3.f + (sw - 6.f) * i / (Canopee::kScope - 1), y = sy + sh / 2 - v * (sh / 2 - 4.f);
				if (i == 0)
					nvgMoveTo(vg, x, y);
				else
					nvgLineTo(vg, x, y);
			}
			nvgStrokeColor(vg, resin());
			nvgStrokeWidth(vg, 1.3f);
			nvgStroke(vg);
			nvgRestore(vg);
		}
		else {  // the module browser: a chord's wave
			nvgBeginPath(vg);
			for (int i = 0; i <= 120; i++) {
				float u = i / 120.f, ph = u * 6.2832f * 3.f;
				float v = 0.45f * std::sin(ph) + 0.25f * std::sin(ph * 1.5f + 0.7f) + 0.15f * std::sin(ph * 2.f + 1.9f);
				float x = sx + 3.f + (sw - 6.f) * u, y = sy + sh / 2.f - v * (sh / 2.f - 5.f);
				if (i == 0)
					nvgMoveTo(vg, x, y);
				else
					nvgLineTo(vg, x, y);
			}
			nvgStrokeColor(vg, resin());
			nvgStrokeWidth(vg, 1.3f);
			nvgStroke(vg);
		}
	}

	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
		widget::Widget::draw(args);  // CanopeeScope (the framebuffer is hidden)
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		canopee::Canopee* c = module ? &module->core() : nullptr;
		card(vg, G::kCard1X, 0);
		card(vg, G::kCard2X, 1);

		// The middle: the sound's name, the morph's ends, the scenes.
		const float mx = G::kMidX + G::kMidW / 2.f;
		char buf[96];
		if (c)
			std::snprintf(buf, sizeof(buf), "%s", c->sound.name);
		else
			std::snprintf(buf, sizeof(buf), "%s", "INIT");
		textCut(vg, mx, G::kCardY + 13.f, buf, kFontScreen + 1.f, ink(), G::kMidW - 20.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		bool morphs = c && c->combine() == canopee::CB_MORPH;
		int ea = c ? c->sound.a[canopee::kUpper].engine : canopee::E_JUNO;
		int eb = morphs ? c->sound.b[canopee::kUpper].engine : (c ? c->sonEngine(1) : canopee::E_PROPHET5);
		ea = clamp(ea, 0, canopee::E_COUNT - 1);
		eb = clamp(eb, 0, canopee::E_COUNT - 1);
		if (slider) {
			slider->a = rgbOf(canopee::kEngines[ea].rgb);
			slider->b = rgbOf(canopee::kEngines[eb].rgb);
		}
		const float half = G::kMorphW / 2.f;
		text(vg, mx - half - 10.f, G::kMorphY, "S1", kFontLabel, rgbOf(canopee::kEngines[ea].rgb), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		text(vg, mx + half + 10.f, G::kMorphY, "S2", kFontLabel, rgbOf(canopee::kEngines[eb].rgb, morphs || !c ? 1.f : 0.45f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		text(vg, mx, G::kMorphY - 15.f, morphs || !c ? "MORPH" : "MORPH  \xC2\xB7  IN COMBINE MORPH", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
		double t = system::getTime();
		const float sx0 = mx - (7 * G::kScenePitch + G::kSceneW + 10.f + 44.f) / 2.f;
		for (int b = 0; b < 8; b++) {  // (patterns32) the rack's page shown: "B3"
			const int i = session::buttonPattern(b);
			float x = sx0 + b * G::kScenePitch;
			bool used = c ? c->sceneUsed(i) : i < 3;
			bool playing = c ? c->scene == i : i == 0;
			bool next = c && c->sceneQueued == i && std::fmod(t, 0.5) < 0.25;
			std::snprintf(buf, sizeof(buf), "%s", session::sceneTag(i));
			key(vg, x, G::kSceneY, G::kSceneW, G::kSceneH, playing || next, playing ? resin() : resin(0.5f), buf, kFontLabel, !used);
		}
		key(vg, sx0 + 7 * G::kScenePitch + G::kSceneW + 10.f, G::kSceneY, 44.f, G::kSceneH, false, resin(), "INIT", kFontLabel);

		// The foot, right: the scope, the arpeggiator, the sequence, ENERGY.
		if (!scopeApart)
			drawScope(vg);
		const float lx = G::kLinesX;
		if (c) {
			std::snprintf(buf, sizeof(buf), "%s  \xC2\xB7  %s  \xC2\xB7  x%d", canopee::kArpModeNames[c->arp.mode], canopee::kRateNames[c->arp.rate], c->arp.octaves);
			light(vg, lx + 4.f, G::kFootY + 10.f, c->arp.on, resin());
			text(vg, lx + 14.f, G::kFootY + 10.5f, "ARP", kFontLabel, c->arp.on ? ink() : dim());
			textCut(vg, lx + 44.f, G::kFootY + 10.5f, buf, kFontSection, c->arp.on ? ink() : dim(), kW - cernes::kMargin - lx - 44.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
			std::snprintf(buf, sizeof(buf), "%d STEPS = %s  \xC2\xB7  %s%s", c->seq.length, core::barsWord(c->seq.length, c->rateClock.rate, c->seq.stepTicks()).t, canopee::kRateNames[c->seq.rate], c->seq.record ? "  \xC2\xB7  REC" : "");
			light(vg, lx + 4.f, G::kFootY + 28.f, c->seq.playing, resin());
			text(vg, lx + 14.f, G::kFootY + 28.5f, "SEQ", kFontLabel, c->seq.playing ? ink() : dim());
			textCut(vg, lx + 44.f, G::kFootY + 28.5f, buf, kFontSection, c->seq.playing ? ink() : dim(), kW - cernes::kMargin - lx - 44.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		}
		else {  // the module browser: what a sound playing shows
			light(vg, lx + 4.f, G::kFootY + 10.f, true, resin());
			text(vg, lx + 14.f, G::kFootY + 10.5f, "ARP", kFontLabel, ink());
			text(vg, lx + 44.f, G::kFootY + 10.5f, "UP  ·  1/16  ·  x2", kFontSection, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
			light(vg, lx + 4.f, G::kFootY + 28.f, false, resin());
			text(vg, lx + 14.f, G::kFootY + 28.5f, "SEQ", kFontLabel, dim());
			text(vg, lx + 44.f, G::kFootY + 28.5f, "16 STEPS = 1 bar  ·  1/16", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
		}
		// ENERGY: the strip and the rack's offset.
		float e = c ? c->energy() : 0.5f;
		float gy = G::kFootY + 46.f, gx = lx + 44.f, gw = kW - cernes::kMargin - gx;
		text(vg, lx, gy, "ENERGY", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		rrect(vg, gx, gy - 4.f, gw, 8.f, 4.f, nvgRGBA(0, 0, 0, 130));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, gx, gy - 4.f, std::max(8.f, gw * e), 8.f, 4.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, resin(0.35f), resin()));
		nvgFill(vg);
		vline(vg, gx + gw * 0.5f, gy - 6.f, gy + 6.f, ink(0.4f));
	}
};

/// (2026-11-20, perf GPU) CANOPEE's scope, over its display, in a framebuffer
/// of its own at 30 Hz at most, again only when the ring moved.
struct CanopeeScope : widget::Widget {
	CanopeeDisplay* d = nullptr;
	facade::FbCache cache{1.f / 30.f};
	void step() override {
		core::PaintSig g;
		if (d)
			d->addScope(g);
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		if (d)
			d->drawScope(args.vg);
	}
};

// --- the sequence on the panel (the mouse, 2026-10-26) ------------------------------------
// The 32 steps as the pads of Clip (four rows of eight, row 8 = steps 1-8), the
// row of Clip under them, SEQ, REC, Undo / Redo. Every click is a request
// (pushcanopee::PanelEdit) the audio thread takes with its entry of the Undo;
// everything drawn is what it published (Surface::seqShown, atomics).

/// A request of the panel to the audio thread.
inline void askSeq(Canopee* m, uint8_t op, int step = -1, int a = 0, int b = 0) {
	if (!m)
		return;
	pushcanopee::PanelEdit e;
	e.op = op;
	e.step = static_cast<int8_t>(step);
	e.a = static_cast<int16_t>(a);
	e.b = static_cast<int16_t>(b);
	m->surface_->panelEdits.push(e);
}
/// "C4", "D#5": a MIDI note.
inline std::string noteText(int n) {
	if (n < 0 || n > 127)
		return "--";
	return string::f("%s%d", theory::noteName(n % 12), n / 12 - 1);
}
/// The notes of a step: "C4 E4 G4", "tie", "--".
inline std::string stepNotesText(const pushcanopee::StepView& v) {
	if (v.count == 0)
		return v.tie ? "tie" : "--";
	std::string s;
	for (int k = 0; k < v.count; k++)
		if (v.note[k] >= 0)
			s += (s.empty() ? "" : " ") + noteText(v.note[k]);
	return s;
}

/// (souris) A chord in full, for the line over the steps: "Am7  A3 C4 E4 G4" (flats where the mood has them).
inline std::string stepChordText(const pushcanopee::StepView& v, bool flats) {
	if (v.count == 0)
		return stepNotesText(v);
	int note[canopee::Seq::kNotes], n = 0;
	for (int k = 0; k < v.count && k < canopee::Seq::kNotes; k++)
		if (v.note[k] >= 0)
			note[n++] = v.note[k];
	std::sort(note, note + n);
	char name[24];
	std::string s = core::nameChord(note, n, flats, name, sizeof(name)) ? std::string(name) + "  \xC2\xB7  " : std::string();
	for (int k = 0; k < n; k++)
		s += string::f(k ? " %s%d" : "%s%d", core::pitchName(note[k], flats), note[k] / 12 - 1);
	return s;
}

/// The panel's sequence (right of the editor): the 32 steps as the pads of
/// Clip, four rows of eight (row 8 = steps 1-8); the keys under them.
#ifdef PUSHRACK_APP
struct CanopeeSeq : widget::OpaqueWidget, appcore::StepMenu, appcore::Spots {
	bool spot(const char* word, math::Rect& out) override {
		const int i = numbered(word, "#step") - 1;
		return i >= 0 && i / 32 == shownPage() && place(this, math::Rect(cellPos(i), Vec(G::kSeqCellW, G::kSeqCellH)), out);
	}
	void appStepMenu(int st) override { stepCard(st, true); }
#else
struct CanopeeSeq : widget::OpaqueWidget {
#endif
	facade::FbCache cache{0.f};
	void step() override {
		core::PaintSig g;
		g.addInt(hover), g.addInt(copy.sign()), g.addInt(drag.sign()), g.addInt(holdHead), g.addInt(holdEnd());
		g.addInt(module ? module->surface_->c.rateClock.rate : 0), g.addInt(core::meter::ticksPerBar());
		if (module) {
			// (2026-11-20, perf GPU) not `serial`: it counts the publications (each
			// block of the audio thread), which painted the grid at every frame.
			const auto& sh = module->surface_->seqShown;
			g.addBytes(&sh, reinterpret_cast<const char*>(&sh.serial) - reinterpret_cast<const char*>(&sh));
			g.addBool(sh.serial.load(std::memory_order_relaxed) > 0);
			g.addInt(module->surface_->editor.lockStep.load(std::memory_order_relaxed));
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::OpaqueWidget::step();
	}
	Canopee* module = nullptr;
	int hover = -1;          // the step under the mouse
	facade::StepCopy copy;   // (28/12) Ctrl + drag; "Copy this step", then Ctrl + click

	// The grid (local): four rows of eight, the page of 32 the Push shows
	// (2026-11-19, MIX: 64 steps; PAGE < > turn it, as Left / Right on the Push).
	static float gridX() { return (G::kSeqW - 8 * G::kSeqCellW) / 2.f; }
	static Vec cellPos(int st) { return Vec(gridX() + (st % 8) * G::kSeqCellW, G::kSeqGridY + ((st % 32) / 8) * G::kSeqCellH); }
	int shownPage() const {
		return module ? clamp(module->surface_->seqShown.page.load(std::memory_order_relaxed), 0, canopee::Seq::kSteps / 32 - 1) : 0;
	}
	int stepAt(Vec p) const {
		if (p.x < gridX() || p.y < G::kSeqGridY)
			return -1;
		int col = static_cast<int>((p.x - gridX()) / G::kSeqCellW), row = static_cast<int>((p.y - G::kSeqGridY) / G::kSeqCellH);
		return col < 8 && row < 4 ? shownPage() * 32 + row * 8 + col : -1;
	}
	// The keys: PAGE < > (small), LEN - +, REST, TIE, OCT - +, then SEQ, REC, UNDO, REDO.
	static constexpr int kKeys = 12;
	static float keyW(int k) { return k < 2 ? 20.f : (G::kSeqW - 12.f - 11 * 3.f - 40.f) / 10.f; }
	static float keyX(int k) {
		float x = 6.f;
		for (int i = 0; i < k; i++)
			x += keyW(i) + 3.f;
		return x;
	}
	enum Hit { H_NONE, H_STEP, H_TOOL, H_PLAY, H_REC, H_UNDO, H_REDO, H_TITLE, H_LINE };
	// (corr3) More than one line (S2's own, S1's MELODY): their names in the place of the title, the one shown lit.
	static float lineX(int k) { return k == 0 ? 14.f : k == 1 ? 38.f : 96.f; }
	static float lineW(int k) { return k == 1 ? 54.f : 20.f; }
	int linesShown() const { return module ? module->surface_->seqShown.line.load(std::memory_order_relaxed) : 0; }
	Hit hitAt(Vec p, int& arg) const {
		arg = stepAt(p);
		if (arg >= 0)
			return H_STEP;
		if (p.y < G::kSeqGridY - 2.f) {
			for (int k = 0; k < 3; k++)
				if ((linesShown() >> (2 + k)) & 1 && p.x >= lineX(k) && p.x < lineX(k) + lineW(k)) {
					arg = k;
					return H_LINE;
				}
			return H_TITLE;
		}
		if (p.y >= G::kSeqKeysY && p.y < G::kSeqKeysY + G::kSeqKeyH)
			for (int k = 0; k < kKeys; k++)
				if (p.x >= keyX(k) && p.x < keyX(k) + keyW(k)) {
					arg = k;
					return k < push::kRowButtons ? H_TOOL : k == 8 ? H_PLAY : k == 9 ? H_REC : k == 10 ? H_UNDO : H_REDO;
				}
		return H_NONE;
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
		int arg;
		Hit h = module ? hitAt(e.pos, arg) : H_NONE;
		if (h == H_NONE) {
			OpaqueWidget::onButton(e);
			return;
		}
		if (e.action == GLFW_PRESS) {
			int mods = e.mods & RACK_MOD_MASK;
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
				if (h == H_STEP)
					stepCard(arg);
				else
					seqMenu();
			}
			else if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
				switch (h) {
					case H_STEP: {
						// (souris) Alt on a step with notes: dragged, its velocity (+ Shift: its probability); let go at once, the last step.
						const pushcanopee::StepView v = module->surface_->seqShown.view(arg);
						if (copy.press(mods, arg, e.pos, v.count > 0 || v.tie))
							break;
						if (v.count > 0 && drag.press(mods, arg, -1, v.vel, v.prob))
							break;
						if (!(mods & (GLFW_MOD_ALT | GLFW_MOD_SHIFT))) {
							// (28/12) As CHANT: an empty step is written at the press; a written one is erased when let go
							// there; dragged to another step, it lasts up to there.
							holdFrom = holdTo = arg;
							holdMoved = false;
							holdTap = v.count > 0 || v.tie;
							holdHead = holdTap ? headAt(arg) : arg;
							if (!holdTap)
								askSeq(module, pushcanopee::PO_TAP, arg);
							card.follow(arg);
							break;
						}
						// FORET's gestures: click = a note / erased, Shift = soft, Alt = the last step.
						askSeq(module, (mods & GLFW_MOD_ALT) ? pushcanopee::PO_LAST : (mods & GLFW_MOD_SHIFT) ? pushcanopee::PO_SOFT : pushcanopee::PO_TAP, arg);
						card.follow(arg);
						break;
					}
					case H_TOOL: askSeq(module, pushcanopee::PO_ROW, -1, arg, (mods & GLFW_MOD_SHIFT) ? 1 : 0); break;
					case H_PLAY: askSeq(module, pushcanopee::PO_PLAY); break;
					case H_REC: askSeq(module, pushcanopee::PO_RECORD); break;
					case H_UNDO: askSeq(module, pushcanopee::PO_UNDO, -1, 0); break;
					case H_REDO: askSeq(module, pushcanopee::PO_UNDO, -1, 1); break;
					case H_TITLE: seqMenu(); break;
					case H_LINE: askSeq(module, pushcanopee::PO_LINE, -1, arg); break;
					default: break;
				}
			}
		}
		e.consume(this);
	}
	facade::StepDrag drag;
	// (28/12) A step dragged to another: how long it lasts (its head, the step pressed, the one under the mouse).
	int holdHead = -1, holdFrom = -1, holdTo = -1;
	bool holdMoved = false, holdTap = false;
	pushcanopee::StepView viewOf(int st) const { return module->surface_->seqShown.view(st); }
	/// The step where what lasts through `st` starts; -1 = none (a rest).
	int headAt(int st) const {
		while (st > 0 && viewOf(st).count == 0 && viewOf(st).tie)
			st--;
		return viewOf(st).count > 0 ? st : -1;
	}
	/// Where it would end if let go now (the next written step stops it); -1 = nothing to change.
	int holdEnd() const {
		if (!module || holdFrom < 0 || !holdMoved || holdHead < 0 || holdTo == holdFrom || (holdFrom == holdHead && holdTo < holdHead))
			return -1;
		const int length = module->surface_->seqShown.length.load(std::memory_order_relaxed), end = holdHead < length ? length : canopee::Seq::kSteps;
		int k = holdHead;
		while (k < holdTo && k + 1 < end && (viewOf(k + 1).count == 0 || viewOf(k + 1).tie))
			k++;
		return k;
	}
	/// How many steps the notes of `st` last.
	int lasts(int st) const {
		const int length = module->surface_->seqShown.length.load(std::memory_order_relaxed), end = st < length ? length : canopee::Seq::kSteps;
		int n = 1;
		while (st + n < end && viewOf(st + n).tie)
			n++;
		return n;
	}
	void onDragHover(const DragHoverEvent& e) override {
		if (e.origin == this && holdFrom >= 0)
			if (const int st = stepAt(e.pos); st >= 0) {
				holdTo = st;
				holdMoved = holdMoved || st != holdFrom;
			}
		OpaqueWidget::onDragHover(e);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.move(e.mouseDelta.y))
			askSeq(module, drag.what == facade::StepDrag::VEL ? pushcanopee::PO_VEL : pushcanopee::PO_PROB, drag.step, drag.now, drag.seq());
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(e.mouseDelta.div(getAbsoluteZoom()), [this](Vec p) { return stepAt(p); });
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.release())
			askSeq(module, pushcanopee::PO_LAST, drag.step);
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && holdFrom >= 0) {
			if (const int to = holdEnd(); to >= 0)
				askSeq(module, pushcanopee::PO_HOLD_TO, holdHead, to);
			else if (!holdMoved && holdTap)
				askSeq(module, pushcanopee::PO_TAP, holdFrom);
			holdFrom = holdHead = -1;
		}
		int a, b;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			if (const facade::StepCopy::End end = copy.release(a, b))
				askSeq(module, end == facade::StepCopy::COPY ? pushcanopee::PO_COPY : (copy.mods & GLFW_MOD_SHIFT) ? pushcanopee::PO_SOFT : pushcanopee::PO_TAP, b,
				       end == facade::StepCopy::COPY ? a : 0);
		OpaqueWidget::onDragEnd(e);
	}
	/// The wheel over a step: its notes a degree of the mood (Shift: an octave),
	/// as the encoders of Clip.
	void onHoverScroll(const HoverScrollEvent& e) override {
		int st = module ? stepAt(e.pos) : -1;
		if (st < 0 || e.scrollDelta.y == 0.f) {
			OpaqueWidget::onHoverScroll(e);
			return;
		}
		const int notch = core::stepNotch(this, st, module->surface_->seqShown.view(st).count > 0, e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		bool shift = (APP->window->getMods() & RACK_MOD_MASK) & GLFW_MOD_SHIFT;
		askSeq(module, shift ? pushcanopee::PO_MOVE_OCT : pushcanopee::PO_MOVE, st, notch);
		e.consume(this);
	}

	/// (28/12) The card of a step (a right click): StepCard.hpp.
	facade::StepCardHolder card;
	void stepCard(int st, bool anywhere = false) {
		if (module)
			card.toggle(this, st, [this](int at, facade::StepCardSpec& c) { return stepCardOf(at, c); }, anywhere);
	}
	bool stepCardOf(int st, facade::StepCardSpec& c) {
		using namespace pushcanopee;
		::Canopee* m = module;
		if (!m || st < 0 || st >= canopee::Seq::kSteps)
			return false;
		const StepView v = m->surface_->seqShown.view(st);
		c.note = v.count > 0;
		c.title = string::f("STEP %d   %s", st + 1, stepNotesText(v).c_str());
		c.arrows("Notes", c.note ? stepNotesText(v) : "--", [=](int d) { askSeq(m, PO_MOVE, st, d); });
		c.arrows("Octave", "", [=](int d) { askSeq(m, PO_MOVE_OCT, st, d); });
		c.bar("Velocity", 1, 127, 100, v.vel, facade::stepNumber, [=](int x) { askSeq(m, PO_VEL, st, x); });
		c.bar("Probability", 0, 100, 100, v.prob, facade::stepPercent, [=](int x) { askSeq(m, PO_PROB, st, x); });
		const int head = headAt(st);
		c.bar("Length", 1, 32, 1, head < 0 ? 1 : lasts(head), [](int x) { return string::f(x > 1 ? "%d steps" : "%d step", x); },
		      [=](int x) { if (head >= 0) askSeq(m, PO_HOLD_TO, head, std::min(head + x, static_cast<int>(canopee::Seq::kSteps)) - 1); });
		c.bar("Gate", 0, 100, 0, v.gate, [](int x) { return x ? string::f("%d %%", x) : std::string("sequence's"); }, [=](int x) { askSeq(m, PO_LENGTH, st, x); });
		c.bar("Repeats", 1, canopee::Seq::kRatchMax, 1, v.ratch, facade::stepTimes, [=](int x) { askSeq(m, PO_RATCH, st, x); });
		c.bar("Timing", -12, 12, 0, v.micro, facade::stepMicro, [=](int x) { askSeq(m, PO_MICRO, st, x); });
		c.key("ACCENT", v.accent, [=]() { askSeq(m, PO_ACCENT, st); });
		c.key("SLIDE", v.slide, [=]() { askSeq(m, PO_SLIDE, st); });
		c.key("TIE", v.tie && v.count == 0, [=]() { askSeq(m, PO_TIE, st); });
		c.key("REST", v.count == 0 && !v.tie, [=]() { askSeq(m, PO_REST, st); });
		c.fx = [=](ui::Menu* menu) {
			core::EditorLink* link = &m->surface_->editor;
			const int mix = m->surface_->c.combine();
			for (int son = 0; son < canopee::kLayers; son++) {
				if (son == 1 && mix == canopee::CB_ONE)
					break;
				const std::string who = mix == canopee::CB_ONE ? "" : string::f(" (sound %d)", son + 1);
				facade::stepLevelMenu(menu, ("Echo on this step" + who).c_str(), link, st, editLayerRef(son, EL_FX + 2));
				facade::stepLevelMenu(menu, ("Reverb on this step" + who).c_str(), link, st, editLayerRef(son, EL_FX + 5));
				if (son == 0 || mix != canopee::CB_MORPH) {
					if (son == 1)
						menu->addChild(createMenuLabel("Sound 2:"));
					facade::stepInsertMenu(menu, link, &m->surface_->c.layer[son].ins, st, son);
				}
			}
			facade::stepOnlyMenu(menu, link, st);
		};
		c.more = [this, st]() { stepMenu(st); };
		return true;
	}
	/// "More": what holding a step on the Push reaches.
	void stepMenu(int st) {
		Canopee* m = module;
		using namespace pushcanopee;
		const SeqShown& sh = m->surface_->seqShown;
		const SeqShown* shp = &sh;
		StepView v = sh.view(st);
		int length = sh.length.load(std::memory_order_relaxed);
		int size = std::max(1, sh.scaleSize.load(std::memory_order_relaxed));
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Step %d: %s", st + 1, stepNotesText(v).c_str())));
		core::EditorLink* link = &m->surface_->editor;
		bool editing = link->lockStep.load() == st;
		menu->addChild(createMenuItem(editing ? "Settings of this step only: done" : "Settings of this step only", editing ? "" : "then turn a knob", [=]() { link->lockStep.store(editing ? -1 : st); }));
		menu->addChild(new ui::MenuSeparator);
		// The notes (a step held + keys, the encoder NOTE, the pen).
		std::string penText;
		for (int k = 0; k < canopee::Seq::kNotes; k++) {
			int n = sh.pen[k].load(std::memory_order_relaxed);
			if (n >= 0)
				penText += (penText.empty() ? "" : " ") + noteText(n);
		}
		menu->addChild(createMenuItem("Notes = the pen (the last played)", penText, [=]() { askSeq(m, PO_PEN, st); }));
		menu->addChild(createSubmenuItem("Notes = a chord of the mood", "", [=](ui::Menu* sub) {
			static const char* const kRowNames[4] = {"Triads", "Wide", "Sevenths", "Ninths"};
			for (int r = 0; r < 4; r++)
				sub->addChild(createSubmenuItem(kRowNames[r], "", [=](ui::Menu* deg) {
					for (int d = 0; d < size; d++) {  // (28/12) each by its name: "Cm7", its degree in small
						const theory::Chord ch = theory::buildChord(facade::moodNow(), facade::rootNow(), d, pushcanopee::kRowFlavors[r]);
						int note[canopee::Seq::kNotes], n = 0;
						for (int i = 0; i < ch.size && n < canopee::Seq::kNotes; i++)
							note[n++] = ch.pitches[i] + 60;
						std::sort(note, note + n);
						char name[24];
						const bool named = core::nameChord(note, n, facade::flatsNow(), name, sizeof(name));
						deg->addChild(createMenuItem(named ? std::string(name) : std::string(core::pitchName(ch.root, facade::flatsNow())), facade::degreeText(d),
						                             [=]() { askSeq(m, PO_CHORD, st, d, r); }));
					}
				}));
		}));
		menu->addChild(createSubmenuItem("Notes = one note", "", [=](ui::Menu* sub) {
			for (int o = 1; o <= 7; o++)
				sub->addChild(createSubmenuItem(string::f("Octave %d", o), "", [=](ui::Menu* oct) {
					for (int k = 0; k < 12; k++) {
						int n = (o + 1) * 12 + k;
						oct->addChild(createCheckMenuItem(noteText(n), "", [=]() { return v.count == 1 && v.note[0] == n; }, [=]() { askSeq(m, PO_NOTE, st, n); }));
					}
				}));
		}));
		menu->addChild(createMenuItem("Notes up a degree", "wheel", [=]() { askSeq(m, PO_MOVE, st, 1); }));
		menu->addChild(createMenuItem("Notes down a degree", "wheel", [=]() { askSeq(m, PO_MOVE, st, -1); }));
		menu->addChild(createMenuItem("Notes up an octave", "Shift + wheel", [=]() { askSeq(m, PO_MOVE_OCT, st, 1); }));
		menu->addChild(createMenuItem("Notes down an octave", "Shift + wheel", [=]() { askSeq(m, PO_MOVE_OCT, st, -1); }));
		menu->addChild(new MenuSeparator);
		// The attributes (the encoders with a step held, the row with a step held).
		menu->addChild(createSubmenuItem("Velocity", string::f("%d", v.vel), [=](ui::Menu* sub) {
			for (int x : {40, 60, 80, 100, 127})
				sub->addChild(createCheckMenuItem(string::f("%d", x), "", [=]() { return v.vel == x; }, [=]() { askSeq(m, PO_VEL, st, x); }));
		}));
		menu->addChild(createSubmenuItem("Gate (how much of its last step)", v.gate ? string::f("%d %%", v.gate) : "the sequence's", [=](ui::Menu* sub) {
			for (int x : {0, 10, 25, 50, 75, 100})
				sub->addChild(createCheckMenuItem(x ? string::f("%d %%", x) : "the sequence's Gate", "", [=]() { return v.gate == x; }, [=]() { askSeq(m, PO_LENGTH, st, x); }));
		}));
		menu->addChild(createSubmenuItem("Probability", string::f("%d %%", v.prob), [=](ui::Menu* sub) {
			for (int x : {100, 90, 75, 50, 25, 10})
				sub->addChild(createCheckMenuItem(string::f("%d %%", x), "", [=]() { return v.prob == x; }, [=]() { askSeq(m, PO_PROB, st, x); }));
		}));
		menu->addChild(createSubmenuItem("Condition", canopee::kCondNames[clamp(v.cond, 0, canopee::kConds - 1)], [=](ui::Menu* sub) {
			for (int x = 0; x < canopee::kConds; x++)
				sub->addChild(createCheckMenuItem(canopee::kCondNames[x], "", [=]() { return v.cond == x; }, [=]() { askSeq(m, PO_COND, st, x); }));
		}));
		menu->addChild(createSubmenuItem("Micro (early / late)", string::f("%+d/24", v.micro), [=](ui::Menu* sub) {
			for (int x : {-12, -6, -3, -1, 0, 1, 3, 6, 12})
				sub->addChild(createCheckMenuItem(string::f("%+d/24 of a step", x), "", [=]() { return v.micro == x; }, [=]() { askSeq(m, PO_MICRO, st, x); }));
		}));
		menu->addChild(createSubmenuItem("Ratchet", string::f("x%d", v.ratch), [=](ui::Menu* sub) {
			for (int x = 1; x <= canopee::Seq::kRatchMax; x++)
				sub->addChild(createCheckMenuItem(string::f("x%d", x), "", [=]() { return v.ratch == x; }, [=]() { askSeq(m, PO_RATCH, st, x); }));
		}));
		menu->addChild(createCheckMenuItem("Slide (legato into the next)", "", [=]() { return v.slide; }, [=]() { askSeq(m, PO_SLIDE, st); }));
		menu->addChild(createCheckMenuItem("Accent", "", [=]() { return v.accent; }, [=]() { askSeq(m, PO_ACCENT, st); }));
		menu->addChild(createCheckMenuItem("Tie (the step before goes on)", "", [=]() { return v.tie && v.count == 0; }, [=]() { askSeq(m, PO_TIE, st); }));
		menu->addChild(createCheckMenuItem("Rest", "", [=]() { return v.count == 0 && !v.tie; }, [=]() { askSeq(m, PO_REST, st); }));
		if (st + 1 < canopee::Seq::kSteps)
			menu->addChild(createSubmenuItem("Length: up to step...", "or drag it there", [=](ui::Menu* sub) {
				for (int k = st + 1; k < std::max(length, st + 2) && k < canopee::Seq::kSteps; k++)
					sub->addChild(createMenuItem(string::f("Step %d", k + 1), "", [=]() { askSeq(m, PO_TIE_TO, st, k); }));
			}));
		// Its locks (a step held + an encoder in a tab sets one on the Push).
		menu->addChild(createSubmenuItem("Locks", string::f("%d", v.locks), [=](ui::Menu* sub) {
			if (v.locks == 0) {
				sub->addChild(createMenuLabel("None: hold the step on the Push and turn a control"));
				return;
			}
			for (int k = 0; k < canopee::StepLocks::kMax; k++) {
				int id = shp->lockId[st][k].load(std::memory_order_relaxed);
				if (id < 0)
					continue;
				float value = shp->lockValue[st][k].load(std::memory_order_relaxed);
				char name[32], val[24];
				pushcanopee::Surface::lockName(id, name, sizeof(name), &m->surface_->c);
				m->surface_->lockText(id, value, val, sizeof(val));
				sub->addChild(createMenuItem(string::f("Remove %s", name), val, [=]() { askSeq(m, PO_UNLOCK, st, id); }));
			}
			sub->addChild(createMenuItem("Remove all", "", [=]() { askSeq(m, PO_UNLOCK, st, -1); }));
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Copy this step", facade::kCopyKeys, [=]() { copy.held = st, facade::sayCopied(st); }));
		const int from = copy.held;
		if (from >= 0 && from != st)
			menu->addChild(createMenuItem(string::f("Paste step %d here", from + 1), facade::kPasteKeys, [=]() { askSeq(m, PO_COPY, st, from); }));
		menu->addChild(createMenuItem("Clear (notes, settings, locks)", "Delete", [=]() { askSeq(m, PO_CLEAR, st); }));
		menu->addChild(createMenuItem("Last step here (length)", "Alt + click", [=]() { askSeq(m, PO_LAST, st); }));
		menu->addChild(createMenuItem("Cursor here (REST / TIE of the row)", "", [=]() { askSeq(m, PO_CURSOR, st); }));
	}
	/// Right click on the title or the buttons: the sequence's own settings (PAS 1/6).
	void seqMenu() {
		Canopee* m = module;
		using namespace pushcanopee;
		const SeqShown& sh = m->surface_->seqShown;
		int rate = sh.rate.load(std::memory_order_relaxed);
		int gate = static_cast<int>(std::lround(sh.gate.load(std::memory_order_relaxed) * 100.f));
		bool playing = sh.playing.load(std::memory_order_relaxed), record = sh.record.load(std::memory_order_relaxed);
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel("The sequence (Device > SEQ 1/6)"));
		menu->addChild(createCheckMenuItem("Plays (with Play)", "SEQ", [=]() { return playing; }, [=]() { askSeq(m, PO_PLAY); }));
		menu->addChild(createCheckMenuItem("Record (stopped: step record)", "REC", [=]() { return record; }, [=]() { askSeq(m, PO_RECORD); }));
		menu->addChild(createSubmenuItem("Step (rate)", canopee::kRateNames[clamp(rate, 0, canopee::kRates - 1)], [=](ui::Menu* sub) {
			for (int x = 0; x < canopee::kRates; x++)
				sub->addChild(createCheckMenuItem(canopee::kRateNames[x], "", [=]() { return rate == x; }, [=]() { askSeq(m, PO_RATE, -1, x); }));
		}));
		menu->addChild(createSubmenuItem("Gate", string::f("%d %%", gate), [=](ui::Menu* sub) {
			for (int x : {10, 25, 40, 50, 60, 75, 90, 100})
				sub->addChild(createCheckMenuItem(string::f("%d %%", x), "", [=]() { return gate == x; }, [=]() { askSeq(m, PO_GATE, -1, x); }));
		}));
		const auto bars = [=](int x) { return core::barsWord(x, m->surface_->c.rateClock.rate, canopee::kRateTicks[clamp(rate, 0, canopee::kRates - 1)]); };
		const int now = sh.length.load(std::memory_order_relaxed);
		menu->addChild(createSubmenuItem("Length", string::f("%d steps = %s", now, bars(now).t), [=](ui::Menu* sub) {
			for (int x : {4, 8, 12, 16, 24, 32, 48, 64, 96, 128})
				sub->addChild(createMenuItem(string::f("%d steps", x), bars(x).t, [=]() { askSeq(m, PO_LAST, x - 1); }));
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Undo", "", [=]() { askSeq(m, PO_UNDO, -1, 0); }));
		menu->addChild(createMenuItem("Redo", "", [=]() { askSeq(m, PO_UNDO, -1, 1); }));
	}

	/// The step whose notes are heard while step `at` plays (a tie, a rest: the last one with notes), -1 = none.
	int heardStep(int at, int length) const {
		for (int k = 0; module && at >= 0 && k < length; k++) {
			const int st = ((at - k) % length + length) % length;
			if (module->surface_->seqShown.view(st).count > 0)
				return st;
		}
		return -1;
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace pushcanopee;
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const SeqShown* sh = module ? &module->surface_->seqShown : nullptr;
		const std::memory_order r = std::memory_order_relaxed;
		bool live = sh && sh->serial.load(r) > 0;
		int length = live ? sh->length.load(r) : 16, at = live ? sh->at.load(r) : -1, cursor = live ? sh->cursor.load(r) : 0;
		int held = live ? sh->held.load(r) : -1;
		bool playing = live && sh->playing.load(r), record = live && sh->record.load(r);
		const NVGcolor hue = resin();
		// The first line: the title, then what the step under the mouse holds, or the sequence's state.
		const int lines = live ? linesShown() : 0;
		if (lines >> 2) {
			static const char* const kLines[3] = {"S1", "MELODY", "S2"};
			for (int k = 0; k < 3; k++)
				if ((lines >> (2 + k)) & 1)
					section(vg, lineX(k), 12.f, kLines[k], 0.f, (lines & 3) == k ? hue : dim());
		}
		else
			section(vg, 14.f, 12.f, "SEQUENCE");
		std::string info;
		const bool flats = live && sh->flats.load(r);
		const float infoX = G::kSeqW - 14.f - facade::kPatternButtonW - 8.f, infoW = infoX - (lines >> 2 ? 122.f : 98.f);  // the button PATTERN at its right
		if (live && hover >= 0) {
			StepView v = sh->view(hover);
			info = string::f("STEP %d  \xC2\xB7  %s", hover + 1, stepChordText(v, flats).c_str());
			if (v.count > 0) {
				info += string::f("  \xC2\xB7  VEL %d", v.vel);
				if (v.prob < 100)
					info += string::f("  \xC2\xB7  %d %%", v.prob);
				if (v.cond)
					info += string::f("  \xC2\xB7  %s", canopee::kCondNames[clamp(v.cond, 0, canopee::kConds - 1)]);
				if (v.ratch > 1)
					info += string::f("  \xC2\xB7  x%d", v.ratch);
			}
			if (v.locks)
				info += string::f("  \xC2\xB7  %d LOCK%s", v.locks, v.locks > 1 ? "S" : "");
			textCut(vg, infoX, 12.5f, info.c_str(), kFontLabel, hue, infoW, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		else if (int from = heardStep(at, length); from >= 0) {
			// It plays: the chord heard, in full.
			info = string::f("%d / %d  \xC2\xB7  %s", at + 1, length, stepChordText(sh->view(from), flats).c_str());
			textCut(vg, infoX, 12.5f, info.c_str(), kFontLabel, hue, infoW, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		else {
			info = live ? string::f("%s  \xC2\xB7  LEN %d = %s  \xC2\xB7  P%d  \xC2\xB7  %s  \xC2\xB7  GATE %d", playing ? "PLAYS" : "STOPPED", length,
			                        core::barsWord(length, module->surface_->c.rateClock.rate, canopee::kRateTicks[clamp(sh->rate.load(r), 0, canopee::kRates - 1)]).t, shownPage() + 1,
			                        canopee::kRateNames[clamp(sh->rate.load(r), 0, canopee::kRates - 1)],
			                        static_cast<int>(std::lround(sh->gate.load(r) * 100.f)))
			            : std::string("STOPPED  \xC2\xB7  LEN 16 = 1 bar  \xC2\xB7  P1  \xC2\xB7  1/16  \xC2\xB7  GATE 60");
			textCut(vg, infoX, 12.5f, info.c_str(), kFontSection, playing ? hue : dim(), infoW, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, true);
		}
		// The 32 steps of the page shown (64 in all): a note is a disc (its size the velocity) and its name.
		for (int st = shownPage() * 32; st < shownPage() * 32 + 32; st++) {
			Vec p = cellPos(st);
			float w = G::kSeqCellW - 4.f, h = G::kSeqCellH - 4.f;
			float x = p.x + 2.f, y = p.y + 2.f, cy = y + h / 2.f;
			StepView v = live ? sh->view(st) : StepView();
			if (!live && (st % 4 == 0) && st < 16) {  // the module browser: a few chords
				static const int kShow[4][3] = {{57, 60, 64}, {53, 57, 60}, {48, 52, 55}, {55, 59, 62}};
				v.count = 3;
				for (int k = 0; k < 3; k++)
					v.note[k] = kShow[st / 4][k];
				v.vel = 100 - st * 3;
			}
			bool in = st < length;
			rrect(vg, x, y, w, h, 4.f, ink(!in ? 0.015f : st % 4 == 0 ? 0.06f : 0.035f));
			// A tie: the note before goes on through it.
			if (v.count == 0 && v.tie)
				rrect(vg, x - 4.f, cy - 2.f, w + 4.f, 4.f, 2.f, alpha(hue, in ? 0.7f : 0.25f));
			float dx = x + 13.f;
			if (v.count > 0) {
				// (souris) Its velocity: the height of the bar at the left (white: an accent) and how full the
				// cell is; its probability: paler, its number in the corner; the chord's name, its notes under it.
				const float vel = static_cast<float>(v.vel) / 127.f;
				rrect(vg, x, y, w, h, 4.f, alpha(hue, (in ? 1.f : 0.35f) * facade::probFade(v.prob) * (0.08f + 0.3f * vel)));
				rrect(vg, x + 2.f, y + 2.f, 4.f, h - 4.f, 1.5f, rgb(kWell));
				const float bar = std::max(2.f, (h - 4.f) * vel);
				rrect(vg, x + 2.f, y + h - 2.f - bar, 4.f, bar, 1.5f, v.accent ? ink(in ? 1.f : 0.4f) : alpha(hue, in ? 1.f : 0.35f));
				const bool odd = v.cond != 0 || v.ratch > 1 || v.micro != 0;
				const float markY = v.prob < 100 ? y + 15.f : y + 5.f;  // under the number
				if (odd)
					disc(vg, x + w - (v.locks > 0 ? 11.f : 5.f), markY, 2.2f, ink(in ? 0.9f : 0.35f));
				if (in)
					facade::probMark(vg, x + w - 1.f, y + 6.f, v.prob);
				const float left = x + 9.f;
				const float room = w - 9.f - (v.prob < 100 ? facade::kProbMarkW + 2.f : odd && v.locks > 0 ? 14.f : odd || v.locks > 0 ? 8.f : 2.f);
				const float room2 = w - 9.f - (v.slide ? 9.f : 2.f);
				const NVGcolor word = in ? ink() : faint();
				const int kLeft = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE;
				char name[24], pitches[32];
				const int several = core::nameNotes(v.note, v.count, flats, pitches, sizeof(pitches));
				if (several > 1 && core::nameChord(v.note, v.count, flats, name, sizeof(name))) {
					facade::editor_detail::fit(vg, Vec(left, y + 8.5f), name, room, 12.f, core::kEditFontMin, word, kLeft);
					facade::editor_detail::fit(vg, Vec(left, y + 19.5f), pitches, room2, 8.5f, core::kEditFontMin, in ? dim() : faint(), kLeft);
				}
				else if (several > 1)  // no chord known: its notes alone
					facade::editor_detail::fit(vg, Vec(left, cy + 0.5f), pitches, std::min(room, room2), kFontLabel, core::kEditFontMin, word, kLeft);
				else {
					std::snprintf(name, sizeof(name), "%s%d", core::pitchName(v.lowest(), flats), v.lowest() / 12 - 1);
					facade::editor_detail::fit(vg, Vec(left, cy + 0.5f), name, room, 12.f, core::kEditFontMin, word, kLeft);
				}
				if (v.slide) {
					nvgBeginPath(vg);
					nvgMoveTo(vg, x + w - 7.f, y + h - 8.f);
					nvgLineTo(vg, x + w - 3.f, y + h - 5.f);
					nvgLineTo(vg, x + w - 7.f, y + h - 2.f);
					nvgStrokeColor(vg, ink(0.8f));
					nvgStrokeWidth(vg, 1.2f);
					nvgStroke(vg);
				}
			}
			else if (!v.tie)
				stepDisc(vg, dx, cy, 9.f, 0, 0.f, hue, st % 4 == 0, in);
			if (v.locks > 0)
				disc(vg, x + w - 5.f, v.count > 0 && v.prob < 100 ? y + 15.f : y + 5.f, 2.2f, rgb(0xF09A40));
			// The step playing, the one held on the Push, the cursor, the mouse, the locks edited.
			NVGcolor edge = nvgRGBA(0, 0, 0, 0);
			float thick = 1.f;
			if (st == at) {
				edge = ink(0.95f);
				thick = 1.6f;
			}
			else if (st == held)
				edge = rgb(0xF0C060);
			else if (st == cursor)
				edge = alpha(hue, 0.6f);
			else if (st == hover)
				edge = ink(0.35f);
			if (live && st == module->surface_->editor.lockStep.load(std::memory_order_relaxed)) {
				edge = rgb(kLock);
				thick = 1.6f;
			}
			if (edge.a > 0.f)
				rstroke(vg, x - 0.5f, y - 0.5f, w + 1.f, h + 1.f, 4.5f, edge, thick);
		}
		if (drag.on(drag.step) && drag.step / 32 == shownPage())
			facade::stepBubble(vg, drag, cellPos(drag.step).plus(Vec(G::kSeqCellW / 2.f, G::kSeqCellH / 2.f)), G::kSeqW, ink(), hue);
		copy.draw(vg, hue, [this](int st, math::Rect& r) {
			r = math::Rect(cellPos(st), Vec(G::kSeqCellW, G::kSeqCellH));
			return st / 32 == shownPage();
		});
		if (const int to = holdEnd(); to >= 0) {  // dragged longer or shorter: what it would last
			for (int k = holdHead; k <= to; k++)
				if (k / 32 == shownPage())
					rrect(vg, cellPos(k).x + 1.f, cellPos(k).y + 1.f, G::kSeqCellW - 2.f, G::kSeqCellH - 2.f, 4.f, alpha(hue, 0.3f));
			char word[16];
			std::snprintf(word, sizeof(word), to > holdHead ? "%d steps" : "%d step", to - holdHead + 1);
			if (to / 32 == shownPage())
				facade::wordBubble(vg, word, cellPos(to).plus(Vec(G::kSeqCellW / 2.f, G::kSeqCellH / 2.f)), G::kSeqW, ink(), hue, 56.f);
		}
		// The keys.
		bool canUndo = live && sh->canUndo.load(r), canRedo = live && sh->canRedo.load(r);
		static const char* const words[kKeys] = {nullptr, nullptr, "LEN \xE2\x88\x92", "LEN +", "REST", "TIE", "OCT \xE2\x88\x92", "OCT +", "SEQ", "REC", "UNDO", "REDO"};
		for (int k = 0; k < kKeys; k++) {
			bool lit = (k == 8 && playing) || (k == 9 && record);
			bool pageOff = (k == 0 && shownPage() == 0) || (k == 1 && shownPage() >= canopee::Seq::kSteps / 32 - 1);
			bool off = (k < 2 && pageOff) || (k == 10 && !canUndo) || (k == 11 && !canRedo);
			key(vg, keyX(k), G::kSeqKeysY, keyW(k), G::kSeqKeyH, lit, k == 9 ? rgb(kRec) : hue, words[k], kFontSection, off);
			if (k < 2) {  // PAGE < >: the page of 32 (64 steps), dark where there is none, as on the Push
				float cx = keyX(k) + keyW(k) / 2.f, cyy = G::kSeqKeysY + G::kSeqKeyH / 2.f, d = k == 0 ? -1.f : 1.f;
				nvgBeginPath(vg);
				nvgMoveTo(vg, cx + 3.5f * d, cyy);
				nvgLineTo(vg, cx - 2.5f * d, cyy - 4.f);
				nvgLineTo(vg, cx - 2.5f * d, cyy + 4.f);
				nvgClosePath(vg);
				nvgFillColor(vg, pageOff ? faint() : ink());
				nvgFill(vg);
			}
		}
	}
};

// --- the editor of the panel (facades/Editor.hpp, 2026-10-26) ----------------------------
/// The buttons of the Push on CANOPEE (pushcanopee::PanelAction): in the bar,
/// and in the tabs SOURCE, PAS and MACHINE.
enum CanopeeMenu { CM_USER = 1000, CM_LAYOUT, CM_VOICING, CM_FLAVOR, CM_ROLLRATE, CM_GENSTYLE, CM_MUTKIND, CM_RELOAD };
const facade::EditorButton kCanopeeButtons[] = {
	{"UNDO", "Undo (sixteen levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	// (accueil) GEN and MUTATE in sight, whatever the tab, as on the other machines.
	{"GEN", "New chords in the style set (SEQ tab: GEN IN = a style), with SOUND 2's line when it has one (Shift + New)", pushcanopee::PA_GEN, facade::EB_BUTTON, -1, -1, false},
	{"MUTATE", "A variation of the chords, at Mutate in the SEQ tab (New)", pushcanopee::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"S2>S1", "SOUND 2 copied onto SOUND 1 (Shift + In)", pushcanopee::PA_COPY_BA, facade::EB_BUTTON, -1, 0, false},
	{"S1>S2", "SOUND 1 copied onto SOUND 2 (Shift + Out)", pushcanopee::PA_COPY_AB, facade::EB_BUTTON, -1, 0, false},
	{"ARP", "The arpeggiator on / off (ARP)", pushcanopee::PA_ARP, facade::EB_TOGGLE, -1, 0, false},
	{"SEQ", "The sequence plays with Play, or not (SEQ)", pushcanopee::PA_SEQ, facade::EB_TOGGLE, -1, 0, false},
	{"SOUND", "The sound the Push edits (In / Out)", pushcanopee::PA_LAYER, facade::EB_BUTTON, -1, 0, false},
	{"SOLO", "The sound shown alone (Track, row 2); again = both", pushcanopee::PA_SOLO, facade::EB_TOGGLE, -1, 0, true},
	// (2026-11-05, the live batch) The mute of the sound shown, FILL, a scene as stored by hand.
	{"MUTE", "The sound shown muted / back (Track: row 1, or Shift + its row button)", pushcanopee::PA_MUTE, facade::EB_TOGGLE, -1, 0, true},
	{"FILL", "FILL on / off (Shift + Accent held, Note's 8th button held)", pushcanopee::PA_FILL, facade::EB_TOGGLE, -1, 0, false},
	{"RELOAD", "A scene as you stored it by hand, AUTO STORE dropped (Select + scene)", CM_RELOAD, facade::EB_MENU, -1, 0, false},
	{"OCT-", "Octave - (the keyboards of the pads)", pushcanopee::PA_OCT_DOWN, facade::EB_BUTTON, -1, 0, false},
	{"OCT+", "Octave +", pushcanopee::PA_OCT_UP, facade::EB_BUTTON, -1, 0, false},
	{"ROLL", "The roll (Repeat held)", pushcanopee::PA_ROLL, facade::EB_TOGGLE, -1, 0, false},
	{"USER", "Your bank: save, load (User)", CM_USER, facade::EB_MENU, -1, 0, false},
	// SOURCE: In / Out with Shift (2026-11-04: SON 1 / SON 2).
	{"S2>S1", "SOUND 2 copied onto SOUND 1 (Shift + In)", pushcanopee::PA_COPY_BA, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	{"S1>S2", "SOUND 1 copied onto SOUND 2 (Shift + Out)", pushcanopee::PA_COPY_AB, facade::EB_BUTTON, core::TAB_SOURCE, 0, false},
	// PAS: the roll and its rate (Repeat + a scene button).
	{"ROLL", "The roll (Repeat held)", pushcanopee::PA_ROLL, facade::EB_TOGGLE, core::TAB_PAS, 0, false},
	{"ROLL RT", "The rate of the roll (Repeat + a scene button)", CM_ROLLRATE, facade::EB_MENU, core::TAB_PAS, 0, false},
	// PAS: GEN and MUTATE (2026-11-03): the gestures of New.
	{"GEN", "GEN: new chords in the style set (Shift + New), with SOUND 2's line when it has one", pushcanopee::PA_GEN, facade::EB_BUTTON, core::TAB_PAS, -1, false},
	{"GEN IN", "GEN in a style (Shift + New + a pad of the bottom row)", CM_GENSTYLE, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"MUTATE", "MUTATE: a variation of the anchor, at Mutate (New)", pushcanopee::PA_MUTATE, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"MUT ONE", "One kind of MUTATE: chords, rhythm, voicing, fill (Shift + New + a pad of row 2)", CM_MUTKIND, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"ANCHOR", "Back to the anchor: the line as before the first MUTATE (Delete + New)", pushcanopee::PA_ANCHOR, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	// MACHINE: Note's row (how the pads play).
	{"LATCH", "LATCH (the row of Note)", pushcanopee::PA_LATCH, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
	{"LAYOUT", "LAYOUT: chords, keys, one finger (the row of Note)", CM_LAYOUT, facade::EB_MENU, core::TAB_MACHINE, 0, false},
	{"VOICING", "VOICING (the row of Note)", CM_VOICING, facade::EB_MENU, core::TAB_MACHINE, 0, false},
	{"FLAVOUR", "FLAVOUR of one finger (the row of Note)", CM_FLAVOR, facade::EB_MENU, core::TAB_MACHINE, 0, false},
	{"V.LEAD", "Voice leading (the row of Note)", pushcanopee::PA_LEAD, facade::EB_TOGGLE, core::TAB_MACHINE, 0, false},
};

/// The engine each layer edits, as the surface published it.
inline void canopeeEngines(const core::EditorLink* link, int* out) {
	for (int l = 0; l < canopee::kLayers; l++)  // (instruments) an entry of the list: its engine
		out[l] = link ? canopee::instrumentAt(static_cast<int>(std::lround(link->shown(pushcanopee::editLayerRef(l, pushcanopee::EL_ENGINE))))).engine : l;
}

facade::EditorConfig canopeeEditor(Canopee* module) {
	facade::EditorConfig cfg;
	pushcanopee::Surface* s = module ? module->surface_.get() : nullptr;
	core::EditorLink* link = s ? &s->editor : nullptr;
	const canopee::Canopee* cnp = s ? &s->c : nullptr;
	cfg.link = link;
#ifdef PUSHRACK_APP
	if (s)
		cfg.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	cfg.mod = s ? &s->c.mod : nullptr;
	cfg.mods = &pushcanopee::modTable();
	cfg.withLive(s ? &s->c.liveSet : nullptr, module);
	for (int l = 0; l < canopee::kLayers; l++)
		cfg.insOf[l] = s ? &s->c.layer[l].ins : nullptr;
	cfg.insLocks = [](int, int) { return 1 | 4; };  // (28/12) SLOT A, its switches too
	cfg.modulated = [s](int ref, float& v) { return s && s->editModulated(ref, v); };
	// UP in the canopy's green, LO in the arpeggiator's amber. (2026-11-19, CERNES)
	// the editor in the wood and the cream of the panel, magnified 1.5
	// (look::addEditor): one sub-page a row, its cells as wide as the room gives.
	cfg.element[0] = nvgRGB(0x7C, 0xF0, 0xB0);
	cfg.element[1] = nvgRGB(0xF0, 0xC0, 0x60);
	cfg.bg = cernes::rgb(cernes::kWell);
	cfg.plate = cernes::rgb(cernes::kKey);
	cfg.ink = cernes::ink();
	cfg.dim = cernes::dim();
	cfg.off = cernes::rgb(0x252A24);
	cfg.tabDim = cernes::rgb(0x4A4A3A);  // the tabs at rest: a key of wood; the one shown in the sound's colour
	cfg.liveInk = cernes::rgb(0xB8D08A);
	cfg.metrics.cellW = std::floor(((G::kEditorW - 10.f) / G::kEditorZoom - 14.f) / core::kEditCols);
	cfg.metrics.gapX = 16.f;
	// The engines' pages: rebuilt when an engine, its pages or the layer shown change.
	std::shared_ptr<core::TabSet> tabs = std::make_shared<core::TabSet>();
	cfg.key = [link, cnp]() {
		int eng[canopee::kLayers];
		canopeeEngines(link, eng);
		return pushcanopee::editorKey(cnp, eng, link ? link->panelElement.load(std::memory_order_relaxed) : 0);
	};
	cfg.build = [link, cnp, tabs](core::EditorTable& t) {
		int eng[canopee::kLayers];
		canopeeEngines(link, eng);
		pushcanopee::editorBuild(t, *tabs, cnp, eng, link ? link->panelElement.load(std::memory_order_relaxed) : 0);
	};
	// The words of the Push, from what the surface published.
	cfg.idle = [link](const core::EditCell& cell, char* why, size_t size) {
		const int el = cell.element;
		if (!link || el < 0 || el >= canopee::kLayers)
			return false;
		const int base = pushcanopee::editNativeRef(el, 0), p = cell.t.ref - base;
		if (p < 0 || p >= canopee::kMaxParams)
			return false;
		int eng[canopee::kLayers];
		canopeeEngines(link, eng);
		const char* reason = canopee::nativeIdle(eng[el], p, [&](int i) { return link->shown(base + i); });
		if (!reason)
			return false;
		std::snprintf(why, size, "%s", reason);
		return true;
	};
	cfg.format = [link, cnp](const core::EditCell& cell, float v, char* out, size_t size) {
		int eng[canopee::kLayers];
		canopeeEngines(link, eng);
		pushcanopee::Surface::editorText(cnp, eng, cell, v, out, size);
	};
	cfg.familyList = [](const core::EditCell& cell) {  // (instruments) SOURCE, Engine: the families of the encoder
		return !std::strcmp(cell.t.name, pushcanopee::kSourceLabels[2]) ? canopee::kInstruments.list() : core::families::List();
	};
	cfg.buttons = kCanopeeButtons;
	cfg.buttonCount = static_cast<int>(sizeof(kCanopeeButtons) / sizeof(kCanopeeButtons[0]));
	cfg.buttonLabel = [](int id, int state, char* out, size_t size) {
		switch (id) {
			case pushcanopee::PA_OCT_DOWN:
			case pushcanopee::PA_OCT_UP: std::snprintf(out, size, "OCT%s %+d", id == pushcanopee::PA_OCT_UP ? "+" : "-", state); return true;
			case pushcanopee::PA_LAYER: std::snprintf(out, size, "SOUND %d", state ? 2 : 1); return true;
			case pushcanopee::PA_SOLO: std::snprintf(out, size, "%s", state == 1 ? "SOLO S1" : state == 2 ? "SOLO S2" : "SOLO"); return true;
			default: return false;
		}
	};
	cfg.buttonMenu = [module, link](int id, ui::Menu* menu) {
		if (!link)
			return;
		auto choice = [&](int action, int n, std::function<std::string(int)> name) {
			for (int i = 0; i < n; i++)
				menu->addChild(createCheckMenuItem(name(i), "", [link, action, i]() { return link->actionState(action) == i; },
				                                   [link, action, i]() { link->act(action, i); }));
		};
		switch (id) {
			case CM_LAYOUT: choice(pushcanopee::PA_LAYOUT, pushcanopee::PL_COUNT, [](int i) { return std::string(pushcanopee::kLayoutNames[i]); }); break;
			case CM_VOICING: choice(pushcanopee::PA_VOICING, pushcanopee::V_COUNT, [](int i) { return std::string(pushcanopee::kVoicingNames[i]); }); break;
			case CM_FLAVOR:
				choice(pushcanopee::PA_FLAVOR, 8, [](int i) { return std::string(theory::flavorName(pushcanopee::kAllFlavors[i])); });
				break;
			case CM_ROLLRATE: choice(pushcanopee::PA_ROLL_RATE, push::kSceneButtons, [](int i) { return std::string(core::kRepeatRateNames[i]); }); break;
			case CM_GENSTYLE:
				for (int i = 0; i < canopee::GS_COUNT; i++)
					menu->addChild(createMenuItem(canopee::kGenStyleNames[i], "", [link, i]() { link->act(pushcanopee::PA_GEN, i); }));
				break;
			case CM_RELOAD:  // (2026-11-05)
				for (int i = 0; i < canopee::Canopee::kScenes; i++)
					menu->addChild(createMenuItem(string::f("Scene %s as stored by hand", session::sceneTag(i)), "Select + scene", [link, i]() { link->act(pushcanopee::PA_RELOAD, i); }));
				break;
			case CM_MUTKIND:
				for (int k = canopee::MUT_CHORDS; k < canopee::MUT_COUNT; k++)
					menu->addChild(createMenuItem(canopee::kMutKindNames[k], "", [link, k]() { link->act(pushcanopee::PA_MUTATE, k); }));
				break;
			case CM_USER:
				if (!module)
					break;
				menu->addChild(createMenuItem("Save the sound (USER nn)", "User", [link]() { link->act(pushcanopee::PA_USER_SAVE); }));
				if (module->userBank_.count() > 0)
					menu->addChild(new MenuSeparator);
				for (int i = 0; i < module->userBank_.count(); i++)
					menu->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
				break;
			default: break;
		}
	};
	return cfg;
}

}  // namespace

// --- the plate (once, in a framebuffer) -----------------------------------------------------------

/// The foot's jacks: V/OCT, GATE, VEL, MORPH (in); L, R, S1 L, S1 R, S2 L, S2 R (out).
inline float inX(int i) { return G::kInX + i * G::kJackPitch; }
inline float outX(int i) { return G::kOutX + i * G::kJackPitch; }
inline float modX(int i) { return G::kModX + i * G::kModPitch; }
inline float cvX(int o) { return G::kCvX + o * G::kJackPitch; }

inline void paintCanopee(NVGcontext* vg) {
	using namespace cernes;
	const Identity& id = canopeeId();
	plate(vg, kW, kH, id);
	const int look = canopeeLook();
	header(vg, kW, id, look == pushcanopee::VAR_POLLEN ? "a cloud of grains  \xC2\xB7  it eats the rack"
	                   : look == pushcanopee::VAR_SOURCE ? "the voice  \xC2\xB7  talk, choir, vocoder"
	                                                     : "two polysynths  \xC2\xB7  one morph");
	// The canopy: the two cards, the middle.
	well(vg, G::kCard1X, G::kCardY, G::kCardW, G::kCardH, 8.f);
	well(vg, G::kCard2X, G::kCardY, G::kCardW, G::kCardH, 8.f);
	zone(vg, G::kMidX, G::kCardY, G::kMidW, G::kCardH, 8.f, 0.03f);
	// The editor, the sequence.
	well(vg, G::kEditorX, G::kRow2Y, G::kEditorW, G::kRow2H, 8.f);
	well(vg, G::kSeqX, G::kRow2Y, G::kSeqW, G::kRow2H, 8.f);
	// The foot.
	static const char* const ins[4] = {"V/OCT", "GATE", "VEL", "MORPH"};
	static const char* const outs[6] = {"L", "R", "S1 L", "S1 R", "S2 L", "S2 R"};
	const float ly = G::kFootLabelY;
	for (int i = 0; i < 4; i++)
		text(vg, inX(i), ly, ins[i], kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	for (int i = 0; i < 6; i++)
		text(vg, outX(i), ly, outs[i], kFontLabel, i < 2 ? resin() : ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	vline(vg, (inX(3) + outX(0)) / 2.f, G::kFootY + 6.f, kH - 10.f, ink(0.08f));
	vline(vg, (outX(5) + modX(0)) / 2.f - 4.f, G::kFootY + 6.f, kH - 10.f, ink(0.08f));
	char n[16];
	for (int i = 0; i < 4; i++) {
		std::snprintf(n, sizeof(n), "MOD %d", i + 1);
		text(vg, modX(i) + G::kTrimDX / 2.f, ly, n, kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	vline(vg, (modX(3) + G::kTrimDX + cvX(0)) / 2.f, G::kFootY + 6.f, kH - 10.f, ink(0.08f));
	for (int o = 0; o < 2; o++) {
		std::snprintf(n, sizeof(n), "CV %d", o + 1);
		text(vg, cvX(o), ly, n, kFontLabel, resin(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	// (2026-12-10) GEN IN, MUTATE IN: the triggers of Shift + New and New.
	vline(vg, (cvX(1) + trigX(0)) / 2.f, G::kFootY + 6.f, kH - 10.f, ink(0.08f));
	text(vg, trigX(0), ly, "GEN", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, trigX(1), ly, "MUT", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	well(vg, kScopeX, G::kFootY + 2.f, kScopeW, kH - 8.f - (G::kFootY + 2.f), 6.f);
}

#ifdef PUSHRACK_APP
struct CanopeeWidget : ModuleWidget, appcore::Does {
	/// The phrases of SPEAK, for its page: `word` = "MY 3". "phrase": the sound edited says it; "words": they are typed.
	/// "mine": the eight as they are written, a list.
	bool appDo(const char* verb, const char* word, int, std::string& said) override {
		Canopee* m = dynamic_cast<Canopee*>(module);
		const size_t len = std::strlen(word);
		const int k = len ? word[len - 1] - '1' : -1;
		if (m && !std::strcmp(verb, "mine")) {
			said = "[";
			for (int i = 0; i < voix::kMine; i++)
				said += (i ? "," : "") + appcore::quoted(m->core().mine.text(i).c_str());
			said += "]";
			return true;
		}
		if (!m || k < 0 || k >= voix::kMine)
			return false;
		const std::string now = m->core().mine.text(k);
		if (!std::strcmp(verb, "phrase")) {
			if (now.empty())
				return said = string::f("MY %d has no words yet", k + 1), false;
			bool talks = false;
			for (int l = 0; l < canopee::kLayers; l++)
				talks = talks || m->core().hostOf(l, m->core().editedEngine(l)).phraseParam() >= 0;
			if (!talks)
				return said = "No sound that speaks here", false;
			m->askWords_.store(k);
			return said = string::f("It says MY %d", k + 1), true;
		}
		if (std::strcmp(verb, "words"))
			return false;
		appcore::typeWord(string::f("MY %d: what SPEAK says", k + 1), now, voix::kMineChars, false, [m, k](const std::string& t) -> std::string {
			writeWords(m, k, t, true);
			return "";
		});
		return true;
	}
#else
struct CanopeeWidget : ModuleWidget {
#endif
	bool roomMade = false;  // look::makeRoom, once
	const int look_;  // (v3 POLLEN / SOURCE) whose panel: pushcanopee::VAR_*
	/// The look of each machine's panel (built once each); the panel drawn now set.
	const look::Chrome& chrome() const {
		static look::Chrome c[pushcanopee::VAR_COUNT];
		static bool built[pushcanopee::VAR_COUNT] = {};
		int v = look_ < 0 || look_ >= pushcanopee::VAR_COUNT ? 0 : look_;
		canopeeLook() = v;
		if (!built[v]) {
			c[v] = look::chromeOf(canopeeId());
			built[v] = true;
		}
		return c[v];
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

	explicit CanopeeWidget(Canopee* module, int look = pushcanopee::VAR_CANOPEE) : look_(look) {
		setModule(module);
		box.size = Vec(kW, kH);  // first: the params are placed against it
		look::Scope scope(chrome());
		look::addPlate(this, [look](NVGcontext* vg) {
			canopeeLook() = look;
			paintCanopee(vg);
		});
		look::addTag(this, module, Vec(kW - cernes::kMargin - 220.f, 10.f), 220.f);
		// The inserts, one a sound: the effect named, a click = the menu (facades/InsertMenu.hpp).
		for (int l = 0; l < canopee::kLayers; l++) {
			facade::InsertLabel* il = facade::addInsert(this, module ? &module->core().layer[l].ins : nullptr, Vec(kW - 305.f - (1 - l) * 132.f, 18.f),
			                                            cernes::ink(), 124.f);
			il->prefix = l == 0 ? "S1 INSERT" : "S2 INSERT";
		}

		if (look == pushcanopee::VAR_SOURCE)  // (lot 21) between the tagline and the inserts
			addChild(new WordsBar(module, Vec(340.f, 6.f), Vec(408.f, 24.f)));

		// The mouse: each sound's engine (its name) and sound (SOUNDS), the scenes, INIT.
		for (int l = 0; l < canopee::kLayers; l++) {
			float x0 = l == 0 ? G::kCard1X : G::kCard2X;
			CanopeeClick* engine = new CanopeeClick;
			engine->box.pos = Vec(x0 + 14.f, G::kCardY + 28.f);
			engine->box.size = Vec(G::kCardW - 130.f, 28.f);
			engine->action = [=]() {
				if (!module)
					return;
				pick(module, l);
				ui::Menu* menu = createMenu();
				menu->addChild(createMenuLabel(string::f("%s: the engine", canopee::kSonNames[l])));
				facade::familyMenu(menu, canopee::kInstruments.list(), [=]() { return module->core().sonInstrument(l); },
				           [](int e) { return std::string(canopee::instrumentAt(e).name); }, [=](int e) { module->askEngine_.store(l * 1000 + e); });
			};
			addChild(engine);
			CanopeeClick* sound = new CanopeeClick;
			sound->box.pos = Vec(x0 + G::kCardW - 98.f, G::kCardY + 31.f);
			sound->box.size = Vec(82.f, 22.f);
			sound->word_ = "SOUNDS";
			sound->action = [=]() {
				if (module)
					soundMenu(module, l);
			};
			addChild(sound);
		}
		const float mx = G::kMidX + G::kMidW / 2.f;
		const float sx0 = mx - (7 * G::kScenePitch + G::kSceneW + 10.f + 44.f) / 2.f;
		// The eight scenes, the grammar of every machine (facades/Editor.hpp): a
		// click = the next bar, Shift + click = now, held half a second = the
		// Push's hold (core/SceneHold.hpp);
		// right click = go, now, store, copy, clear.
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(sx0, G::kSceneY), Vec(8 * G::kScenePitch, G::kSceneH), 0.f, G::kScenePitch);
		{
			CanopeeClick* init = new CanopeeClick;
			init->box.pos = Vec(sx0 + 7 * G::kScenePitch + G::kSceneW + 10.f, G::kSceneY);
			init->box.size = Vec(44.f, G::kSceneH);
			init->action = [=]() {
				if (module)
					module->askInit_.store(true);
			};
			addChild(init);
		}

		CanopeeDisplay* d = new CanopeeDisplay;
		d->module = module;
		d->box.size = box.size;
		addChild(d);
		{  // (perf GPU) its scope apart, over it
			CanopeeScope* sc = new CanopeeScope;
			sc->d = d;
			sc->box.size = d->box.size;
			d->addChild(sc);
			d->scopeApart = true;
		}
		for (int son = 0; son < canopee::kLayers; son++)  // (souris) the mute and the solo of each sound, beside its name
			facade::addMuteSolo(this, Vec((son == 0 ? G::kCard1X : G::kCard2X) + 96.f, G::kCardY + 7.f), Vec(38.f, 15.f), "sound", son + 1, [module, son]() -> int {
				const canopee::Canopee& c = module->core();
				const pushcanopee::Surface& s = *module->surface_;
				if (son == 1 && (c.combine() == canopee::CB_ONE || c.combine() == canopee::CB_MORPH))
					return facade::MuteSolo::MS_NONE;  // off, or in SOUND 1's layer
				const int l = c.sonLayer(son);
				const bool soloWaits = s.soloPend != pushcanopee::Surface::kNoSoloPend && (s.soloPend == l || (s.soloPend < 0 && c.solo == l));
				return (c.mute[l] ? facade::MuteSolo::MS_MUTED : 0) | (c.solo == l ? facade::MuteSolo::MS_SOLO : 0)
				       | (s.mutePend[l] >= 0 ? facade::MuteSolo::MS_MUTE_WAITS : 0) | (soloWaits ? facade::MuteSolo::MS_SOLO_WAITS : 0);
			}, [module, son](bool solo) { module->surface_->editor.act(solo ? pushcanopee::PA_SOLO : pushcanopee::PA_MUTE, son); });

		// The sequence.
		CanopeeSeq* seq = new CanopeeSeq;
		seq->module = module;
		seq->box.pos = Vec(G::kSeqX, G::kRow2Y);
		seq->box.size = Vec(G::kSeqW, G::kRow2H);
		addChild(seq);
		facade::addPatternButton(this, Vec(G::kSeqX + G::kSeqW - 14.f - facade::kPatternButtonW, G::kRow2Y + 5.f), cernes::ink(), resin());

		// The editor, magnified (its words at 12 px).
		look::addEditor(this, canopeeEditor(module), Vec(G::kEditorX + 5.f, G::kRow2Y + 5.f), Vec(G::kEditorW - 10.f, G::kRow2H - 10.f), G::kEditorZoom);

		MorphSlider* slider = createParamCentered<MorphSlider>(Vec(mx, G::kMorphY), module, Canopee::MORPH_PARAM);
		addParam(slider);
		d->slider = slider;
		const int ports[10] = {Canopee::VOCT_INPUT, Canopee::GATE_INPUT, Canopee::VEL_INPUT, Canopee::MORPH_INPUT,
		                       Canopee::LEFT_OUTPUT, Canopee::RIGHT_OUTPUT, Canopee::UPPER_L_OUTPUT, Canopee::UPPER_R_OUTPUT,
		                       Canopee::LOWER_L_OUTPUT, Canopee::LOWER_R_OUTPUT};
		for (int i = 0; i < 10; i++) {
			if (i < 4)
				look::addJack(this, Vec(inX(i), G::kFootJackY), ports[i], false);
			else
				look::addJack(this, Vec(outX(i - 4), G::kFootJackY), ports[i], true);
		}
		look::addJack(this, Vec(trigX(0), G::kFootJackY), Canopee::GEN_INPUT, false);  // (2026-12-10)
		look::addJack(this, Vec(trigX(1), G::kFootJackY), Canopee::MUTATE_INPUT, false);

		// The assignable jacks (core/ModIn.hpp): MOD IN 1-4 with their AMOUNT and target, CV OUT 1-2.
		core::ModIn* mod = module ? &module->core().mod : nullptr;
		const core::ModTable* table = module ? &pushcanopee::modTable() : nullptr;
		const canopee::Canopee* c = module ? &module->core() : nullptr;
		auto label = [&](int slot, Vec center, float w) {
			CanopeeModLabel* lb = new CanopeeModLabel;
			lb->mod = mod;
			lb->table = table;
			lb->cnp = c;
			lb->slot = slot;
			lb->ink = cernes::ink();
			lb->dimInk = cernes::faint();
			lb->box.size = Vec(w, 12.f);
			lb->box.pos = center.minus(lb->box.size.div(2.f));
			addChild(lb);
		};
		for (int i = 0; i < core::kModIns; i++) {
			CanopeeModJack* j = createInputCentered<CanopeeModJack>(Vec(modX(i), G::kFootJackY), module, Canopee::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->cnp = c;
			j->slot = i;
			addInput(j);
			label(i, Vec(modX(i) + G::kTrimDX / 2.f, G::kFootTargetY), G::kModPitch - 6.f);
			look::addKnob(this, Vec(modX(i) + G::kTrimDX, G::kFootJackY), Canopee::MODAMT_PARAM + i, cernes::kKnobTrim, resin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			CanopeeModJack* j = createOutputCentered<CanopeeModJack>(Vec(cvX(o), G::kFootJackY), module, Canopee::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->cnp = c;
			j->slot = core::kModIns + o;
			addOutput(j);
			label(core::kModIns + o, Vec(cvX(o), G::kFootTargetY), G::kJackPitch - 2.f);
		}
	}


	/// The mouse on SOUND 1 or SOUND 2: the editor of the panel shows that one.
	static void pick(Canopee* m, int l) { m->surface_->editor.panelElement.store(l, std::memory_order_relaxed); }
	/// The library by category, for layer `l` (a sound of CANOPEE: both layers).
	static void soundMenu(Canopee* m, int l) {
		pick(m, l);
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("%s: a sound of the library", canopee::kSonNames[l])));
		for (int cat = 0; cat < canopee::CAT_COUNT; cat++)
			menu->addChild(createSubmenuItem(canopee::kCategoryNames[cat], "", [=](ui::Menu* sub) {
				const canopee::Library& lib = m->core().library;
				for (int i = 0; i < lib.count; i++) {
					const canopee::LibraryItem& it = lib.item[i];
					if (it.category != cat)
						continue;
					char name[24];
					m->surface_->itemName(i, name, sizeof(name));
					const char* who = it.machine == canopee::kOwnMachine ? "CANOPEE" : m->core().infoOfSound(it.machine, it.index).name;
					sub->addChild(createMenuItem(string::f("%s · %s", who, name), "", [=]() {
						m->askFocus_.store(l);
						m->askSound_.store(i);
					}));
				}
			}));
	}

	static std::string readFile(const char* path) {
		std::ifstream f(std::filesystem::u8path(path), std::ios::binary);  // (corr 2212)
		std::stringstream ss;
		ss << f.rdbuf();
		return ss.str();
	}

	void appendContextMenu(ui::Menu* menu) override {
		Canopee* m = dynamic_cast<Canopee*>(module);
		if (!m)
			return;
		facade::appendMenu(menu, m, look_ == pushcanopee::VAR_POLLEN ? kPollenHelp : look_ == pushcanopee::VAR_SOURCE ? kSourceHelp : kCanopeeHelp);
		if (look_ != pushcanopee::VAR_SOURCE)
			facade::addFindSound(menu, m);
		// (v3 POLLEN) A WAV into the cloud of GRAINS (CANOPEE's GRAINS too).
		for (int l = 0; l < canopee::kLayers; l++)
			menu->addChild(createMenuItem(string::f("%s: load a WAV into GRAINS", canopee::kSonNames[l]), "", [=]() {
				osdialog_filters* filters = osdialog_filters_parse("WAV:wav,WAV");
				char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
				osdialog_filters_free(filters);
				if (!path)
					return;
				if (!m->grainsLoad(l, path))
					osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "This file is not a WAV that can be read.");
				std::free(path);
			}));

		menu->addChild(createSubmenuItem("The words of SPEAK, VOCODER, HARMO (Phrase MY 1-8)", "", [=](ui::Menu* sub) {  // (lot 21)
			for (int k = 0; k < voix::kMine; k++)
				sub->addChild(new WordsItem(m, k));
			sub->addChild(createMenuLabel("[T EH1 K N OW] = phonemes.  ~ = the vowel goes on, a note more (Mode SING)"));
		}));

		facade::addLiveMenu(menu, &m->core().liveSet, &pushcanopee::modTable(), m);
		// The editor: follow the tab and the layer the Push shows (saved with the patch).
		core::EditorLink* link = &m->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
#ifdef PUSHRACK_APP
		menu->addChild(createMenuItem("The two sounds change places", "", [link]() { link->act(pushcanopee::PA_SWAP); }));
#ifdef PUSHRACK_APP
		menu->addChild(createSubmenuItem("Your keys", "", [link](ui::Menu* sub) {  // (29/12) for the page
			sub->addChild(createCheckMenuItem("What you hold repeats", "", [link]() { return link->actionState(pushcanopee::PA_ROLL) == 1; }, [link]() { link->act(pushcanopee::PA_ROLL); }));
		}));
		menu->addChild(createSubmenuItem("Speed of the roll", "", [link](ui::Menu* sub) {
			for (int i = 0; i < push::kSceneButtons; i++)
				sub->addChild(createCheckMenuItem(core::kRepeatRateNames[i], "", [link, i]() { return link->actionState(pushcanopee::PA_ROLL_RATE) == i; }, [link, i]() { link->act(pushcanopee::PA_ROLL_RATE, i); }));
		}));
#endif
#endif
		for (int l = 0; l < canopee::kLayers; l++) {
			menu->addChild(createSubmenuItem(string::f("%s: to / from its instrument", canopee::kSonNames[l]), "", [=](ui::Menu* sub) {
				int engine = m->core().sonEngine(l);
				const char* slug = canopee::kEngines[engine].slug;
				const char* name = m->core().sonInfo(l).name;
				sub->addChild(createMenuLabel(string::f("%s : %s", canopee::kSonNames[l], name)));
				sub->addChild(createMenuItem(string::f("Copy for the %s (then Paste on its module)", name), "", [=]() {
					std::string text = m->exportText(l);
					glfwSetClipboardString(APP->window->win, text.c_str());
				}));
				sub->addChild(createMenuItem("Paste a sound copied from a hosted instrument", "", [=]() {
					const char* text = glfwGetClipboardString(APP->window->win);
					if (!text || !m->importText(l, text))
						osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "The clipboard holds no sound of an instrument CANOPÉE hosts (Copy, in the menu of its module).");
				}));
				sub->addChild(createMenuItem(string::f("Save a preset of the %s (.vcvm)...", name), "", [=]() {
					osdialog_filters* filters = osdialog_filters_parse("VCV preset:vcvm");
					char* path = osdialog_file(OSDIALOG_SAVE, asset::user("").c_str(), string::f("%s.vcvm", slug).c_str(), filters);
					osdialog_filters_free(filters);
					if (!path)
						return;
					std::string text = m->exportText(l);
					std::ofstream f(std::filesystem::u8path(path), std::ios::binary);  // (corr 2212)
					f << text;
					std::free(path);
				}));
				sub->addChild(createMenuItem("Load a preset of a hosted instrument (.vcvm)...", "", [=]() {
					osdialog_filters* filters = osdialog_filters_parse("VCV preset:vcvm");
					char* path = osdialog_file(OSDIALOG_OPEN, asset::user("").c_str(), NULL, filters);
					osdialog_filters_free(filters);
					if (!path)
						return;
					std::string text = readFile(path);
					std::free(path);
					if (!m->importText(l, text))
						osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "This file is not a preset of an instrument CANOPÉE hosts.");
				}));
			}));
		}
		menu->addChild(new ui::MenuSeparator);
		for (int l = 0; l < canopee::kLayers; l++) {
			menu->addChild(createSubmenuItem(string::f("%s: the engine", canopee::kSonNames[l]), m->core().sonInfo(l).name, [=](ui::Menu* sub) {
				facade::familyMenu(sub, canopee::kInstruments.list(), [=]() { return m->core().sonInstrument(l); },
				           [](int e) { return std::string(canopee::instrumentAt(e).name); }, [=](int e) { m->askEngine_.store(l * 1000 + e); });
			}));
			menu->addChild(createMenuItem(string::f("%s: a sound...", canopee::kSonNames[l]), "", [=]() { soundMenu(m, l); }));
		}
		menu->addChild(createSubmenuItem("Scenes (now)", "", [=](ui::Menu* sub) {
			for (int i = 0; i < canopee::Canopee::kScenes; i++)
				if (m->core().sceneUsed(i))
					sub->addChild(createMenuItem(string::f("Scene %s: %s", session::sceneTag(i), m->core().scenes[i].sound.name), "", [=]() { m->askScene_.store(i); }));
		}));
		menu->addChild(createMenuItem("Init (the starting sound, Undo to come back)", "", [=]() { m->askInit_.store(true); }));
		menu->addChild(createMenuLabel("Without the Push: V/OCT, GATE and VEL (polyphonic), MORPH (0-10 V)"));
	}

};

/// (v3 POLLEN / SOURCE) Their panels: CANOPEE's, in their own wood and words.
struct PollenWidget : CanopeeWidget {
	explicit PollenWidget(Canopee* module) : CanopeeWidget(module, pushcanopee::VAR_POLLEN) {}
};
struct SourceWidget : CanopeeWidget {
	explicit SourceWidget(Canopee* module) : CanopeeWidget(module, pushcanopee::VAR_SOURCE) {}
};
