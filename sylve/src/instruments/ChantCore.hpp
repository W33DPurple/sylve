#pragma once
// Push Chant without Rack: the melody machine, everything that decides what
// its outputs carry and what the Push shows. Pure C++17 (tests/test_chant.cpp);
// the module (Chant.cpp) copies its params in, hands it the events, the ticks
// and the samples, and copies what it says to the jacks, to the synths next
// door and to the panel.
//
// THE FOUR MODES, the same as on every machine (the unified charter, § 1):
//   Note   NOTE    the pads are a keyboard in the key (the layout of Keys:
//                  fourths in key, or chromatic), lit by the harmony guide:
//                  the notes of the chord of the moment brightest (its root
//                  gold, the others yellow), the scale in birdsong blue (the
//                  tonic brighter), outside the mood dim white and playable.
//                  The row above the pads: the eight phrase transforms (VARY,
//                  ANSWER, SEQ + (Shift: SEQ -), INVERT, RETRO, RHYTHM, THIN,
//                  FILL), on the next bar. Encoders: the eight most played.
//   Clip   STEP    the grammar of every machine (core/StepGrammar.hpp): rows
//                  8-5 = the 32 steps of the page (two pages: 64 steps), a step
//                  = the note that starts there; rows 4-1 = the keyboard (the
//                  pen, the note of the step held, step record). Row above the
//                  pads, no step held: PAGE <, PAGE >, LEN -, LEN + (Shift: a
//                  bar), REST, TIE, OCT -, OCT +; a step held: COND <, COND >,
//                  PROB <, PROB >, RATCH <, RATCH >, EARLY, LATE. Tap an empty
//                  step = a note (the pen, at the pad's velocity), a short tap
//                  on a note = erased, Shift + step = soft (40) or back to 100,
//                  a step held + a step further = the note lasts up to there,
//                  a step held + a key = its pitch, Accent with a step held =
//                  its accent (127), Fixed Length + step = the last step,
//                  Duplicate + a step + another = copied, Delete + step =
//                  cleared. No step held: the encoders are the notes of the
//                  eight steps of the cursor's row (Shift = an octave); a step
//                  held: NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE. Locks:
//                  Device, a step held + an encoder of a tab (eight a note;
//                  Delete too = that lock off). Record with the clock stopped
//                  = STEP RECORD ("STEP REC > step 5"). The colours of every
//                  machine (brightness = velocity, lighter = accent, the hue
//                  turned = locked, pulsing = a condition or a probability,
//                  half bright = the tail of a note, white = the playhead).
//                  A SPAN (2026-10-27): a step held + Shift + another step =
//                  the steps from one to the other (both white; a press that
//                  wrote a note on the first is taken back); while the first
//                  is held the row above the pads is the eight transforms of
//                  Note (Shift + SEQ + = SEQ -), on the notes that start in
//                  the span only: they are cut out as a phrase of their own
//                  (its length to the end of the last of them), transformed,
//                  put back; the rest does not move ("VARY STEPS 5-12: on
//                  the bar"). RETRO and INVERT mirror the span, SEQ repeats
//                  its first bar (or half) inside it, ANSWER answers its first
//                  half with its second (the length kept). One Undo.
//   Track  TRACK   the console of CHANT's three parts: column 1 the melody,
//                  2 the counter-melody, 3 the derived bass (to RACINE).
//                  Row 1 mute, row 2 solo, rows 3-8 the level. Encoders:
//                  Mel Lvl, Counter, Bass Lvl, Ctr Mode, Synth <, Synth >,
//                  Ctr Out, Bass (Shift: the octaves of the three parts).
//                  (LOT2211: the names of Clip <, Clip >, Ctr>Syn of before.)
//                  The row above the pads is that of Note (the transforms).
//   Device         the eight tabs of every machine (core/Tabs.hpp): SOURCE
//                  (1/2 the phrase: style, variation, seed, fit, the
//                  counter-melody; 2/2 the parts: melody level, the bass),
//                  FILTRE, AMPLI and FX dark (no sound of its own), MOD (the
//                  pressure: vibrato / brightness, the expression, bend,
//                  glide, the ornaments, the velocity curve), PAS (length,
//                  division, feel, rotate, follow, the ornament of the step),
//                  MACHINE (LOT2211: one page, where CHANT plays and MORPH,
//                  RATE, AUTO STORE; see kTabs), + = STYLE (on the pads, lot2012 chant3:
//                  the 26 styles where Shift + New has them, rows 1, 3, 4 and
//                  5 pads 1-2, no arrow; row 2 the kind of MUTATE; row 5 pads
//                  3-8 AGAIN, GEN, COUNTER, FIT, PRESS, ORNAMENT; row 6 the
//                  counter mode, row 7 the chain, row 8 pads 1-2 CONTINUE, KEEP).
//                  The pads stay those of the mode (the steps from Clip: hold
//                  one and turn = its lock), except on + STYLE.
//                  MOD 2/3 CV IN and 3/3 CV OUT: the assignable jacks
//                  (core/ModIn.hpp): MOD 1-4 add their CV to any setting of
//                  the tabs (played(): the knob does not move), CV OUT 1-2 give
//                  ROOT, PHRASE, BASS, DENS NOW, LFO, ENERGY, MORPH or a
//                  setting; row 8 = LEARN there, Delete + pad = cleared; '~'
//                  in front of a modulated value, MOD in the header.
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of NOTE (the eight most played) are CHANT's live page. Each stays
// what it was until it is given another setting: a finger on the encoder,
// Device, then turn any setting of any tab ("LIVE 3 > MACHINE:ENERGY"; its
// value does not move; Note = learn off); Delete + a finger on the encoder =
// back to its own. It turns as its tab turns it (Shift = fine), Undo takes it
// back; in the patch ("live", by key), not in the scenes nor the bank.
// Right-click the module > LIVE = the same; Push Core's console turns them.
// The first line of the display is the header of every machine:
// "CHANT  P1:SUNRISE  CLIP P1  /2 REC"; line 4 names the row above the pads.
// The scene buttons are the eight scenes, always: a scene = a phrase and the
// settings it plays with (style, counter-melody, transposition, Fit, energy,
// the parts...). Tap = on the next bar, hold 0.5 s = store what plays here
// (an empty scene or the one that plays),
// Shift = now, Delete = clear, Duplicate = copy. A recall is taken back by
// Undo (sixteen levels: phrases, settings, recalls; Shift + Undo = redo).
// A new CHANT (and Initialize) starts with its eight scenes empty (2026-10-27;
// scene 1 is the one edited, its empty phrase plays as soon as it has notes).
// The factory phrases are in Browse (the PHRASE menu of the panel): a load
// puts the phrase and its style in the scene that plays, one Undo
// ("PHRASE 1: SUNRISE"). A patch saved before keeps its scenes as saved.
// AUTO STORE (2026-10-27, as on RACINE; Device > MACHINE 1/2, encoder 8, on
// the panel's editor too): each scene remembers the state it was left in.
// Whatever changes the scene (a tap, Shift + tap, Push Session's launch and
// select, the panel's scene cells, Record held + a scene, the chain), the
// scene left first keeps what it played, exactly what holding its button
// stores (its settings and its RATE; its phrase is live already), then the
// new one is recalled as before: "SCENE 2 kept > SCENE 3 FOREST". A scene
// never stored keeps the settings that play when it arrives, and has its own
// from the moment it is left. The scene that plays launched again (Session):
// kept, its settings stay ("SCENE 2 kept > from the top"); a tap on it still
// stops / starts it. Layout, Rows, Clip <, Clip > and MORPH are stored but
// never recalled, as before. What waits for the bar is not kept: a transform,
// Continue, MUTATE or GEN pressed before a scene change on the same bar is
// dropped (it was never heard), the scene left keeps the phrase it played.
// Undo takes the recall and the keeping back in one step. Hold = store at
// once stays (an empty scene or the one that plays, never over another
// filled one: core/SceneHold.hpp). On for a new CHANT and after Initialize; a patch saved before
// it loads with AUTO STORE off, so it plays as it was saved ("autoStore" in
// the patch; Undo takes a switch back).
// NEW = MUTATE, SHIFT + NEW = GEN (2026-10-27, the rule of RACINE and FORET):
// MUTATE varies the phrase that plays (VARY, as strong as Variation, a new
// seed): "MUTATE 40%: on the bar", then "MUTATE 40% (Undo = back)". GEN
// writes a whole new phrase, two bars in the style (Device > SOURCE, + STYLE
// its pads) with a new seed, even over a full phrase: "GEN PSY LEAD: on the
// bar". Both on the next bar while the clock runs, at once when it is
// stopped, one Undo each; an empty phrase: both are GEN. The pad NEW of
// + STYLE row 5 is GEN (named so); the panel has MUTATE and GEN in its bar.
//
// THE LIVE BATCH (2026-11-05, src/core/README_charte.md "Live rules"):
//   - a tap on the scene that plays does nothing but say so ("S1 PLAYING
//     Shift=restart"); Shift + tap on it = from its start, now (its settings
//     as they are, no Undo). The stop is Session's "nothing" (a scene stopped
//     plays again on a tap). This replaces the stop / start of the tap, and
//     what AUTO STORE said above of the tap on the scene that plays.
//   - Select + scene = the scene as it was stored BY HAND (a hold, Duplicate +
//     it, a phrase of Browse or User loaded into it), what AUTO STORE kept
//     since dropped; one entry of Undo ("S3 RELOADED"); the scene that plays
//     at once, another as a tap (the bar; Shift = now). Nothing stored by
//     hand: "S3: nothing stored by hand". Instrument::reloadStoredScene too.
//   - a scene held + encoder 1 = its Next, encoder 2 = its Times (the chain,
//     shown on lines 2-3 while held); the hold is then no store, no recall.
//   - Shift + Accent held = FILL in every view: the phrase heard with passing
//     notes in its gaps (fill() at full strength), never written; let go =
//     back. The rack FILL of Session (onRackFill) the same. Accent alone and
//     the transform FILL of the row are as before.
//   - Note's encoders are heard at once: 2 = Glide, 3 = Vib Rate (Density and
//     Variation are on + STYLE); while a synth is twinned, 2-3 = its Cutoff
//     and Reso (the FILTRE controls named so; Undo sends them back).
//   - an empty scene says "EMPTY  New=GEN  Browse=PHRASE"; no synth next door
//     says "NO SYNTH: add one"; the strip shows "ENERGY 64" while touched.
//   - Browse: a page a style (SONG, PSY LEAD, RIFF, ARPEGGIO, AMBIENT,
//     CALL+RSP, HOOK), as RACINE's patches. (dekel melodie, 2026-11-17: RIFF,
//     CALL+RSP, HOOK, FREE are TECHNO, DEEP, LO-FI, DOWNTEMP, the same places.)
//
// THE PANEL (2026-10-26). Everything above that edits the steps, the phrase
// and the scenes can be asked with the mouse (facades/ChantFacade.hpp, the
// SEQUENCER column): a PanelEdit into Core::panelEdits, taken on the audio
// thread by panelEdit(), the same gesture as at the Push, with its Undo.
// THE EDITOR OF THE PANEL (core/Editor.hpp, 2026-10-26, as on RACINE): every
// setting the Push turns, with the mouse, in the EDITOR column of the panel.
// Its cells come from the same description as the jacks (describeControl ->
// editorBuild: the eight tabs, the names the Push writes, the settings of the
// phrase that are no param: Length, Division, Seed, Rotate, Follow, the
// ornament of the step; CV IN / CV OUT drawn by Core; the vibrato as a view).
// The panel asks (Core::editor, a core::EditorLink: a value, a lock of the
// step whose locks it edits, an amount, a button of PanelAction, Undo, a
// scene); takeEditorAsks() does it on the audio thread, each with its Undo (a
// drag = one entry). publishEditor() shows the values, the page the Push shows,
// the state of the buttons and the locks. The buttons: UNDO REDO LATCH MUTATE
// GEN x2 QUANT PHRASE USER (the bar), the mute / solo of the three parts
// (SOURCE: the pads of Track), the row 5 of + STYLE (GEN for its fourth pad)
// and its chain (+ STYLE). The sequencer of the panel: Ctrl + click a step,
// Ctrl + click another = a span; the TRANSFORMS then act on it.
//
// CLOCK. A phrase plays on Core's ticks (24 ppqn): step s of a phrase whose
// steps are T ticks starts on (s * T + micro + feel) after its pass started.
// The phrase loops on its own length (polymeter); a change of phrase, a
// transform and Continue take effect on the next bar line.
// RATE (core/Rate.hpp): CHANT plays its own time, Core's at one of the eight
// rates of its tempo (P_RATE: Double held + scene button, or Device > MACHINE).
// The phrases and the recorder count CHANT's ticks; a change of phrase, a
// transform and Continue still land on Core's bar, and a phrase stored by
// holding its scene button keeps the RATE it was stored with.
//
// LINKS. A synth next door gets the melody with its expression (NoteFrame:
// the pitch as it moves, bend, vibrato, glide and ornaments included, the
// real velocity, the pressure, a number a note: core::NoteKeys::feedExpressive
// keeps it whole); a poly one the counter-melody too, on its melody lane
// (Instrument::melodyLink: a Push Chords may play its chords there at the same
// time); a bass machine (RACINE) the derived bass
// (P_BASS_MODE: the root of the chord, or the melody simplified on the beats)
// instead of the melody. The harmony followed: a Push Chords or CANOPÉE's
// chords (core::HarmonyBus), CHANT's own notes left out of a synth it drives.
//
// Nothing here allocates; every computation is bounded by the 64 notes of a
// phrase and runs on the audio thread (save() and load() are for the patch,
// off the audio thread).
#include "../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING
#include "ChantPhrase.hpp"
#include "../core/StylePages.hpp"  // (v1 coherence) the rule of the pages of styles
#include "ChantWrite.hpp"  // (dekel melodie) GEN writes like a player
#include "ChantTune.hpp"  // (chant2) how GEN writes, the settings of + STYLE GEN and KEEP
#include "ChantFlow.hpp"  // (chant2) + STYLE FLOW: the melody that makes itself
#include "../core/Device.hpp"
#include "../core/Editor.hpp"
#include "../core/Bars.hpp"
#include "../core/Guide.hpp"
#include "../core/Live.hpp"
#include "../core/ModIn.hpp"
#include "../core/NoteLink.hpp"
#include "../core/RackXfade.hpp"  // (2026-11-05) wave 4: the rack crossfader
#include "../core/Shared.hpp"
#include "../core/Rate.hpp"
#include "../core/SceneChain.hpp"
#include "../core/SceneHold.hpp"
#include "../core/ScenePages.hpp"  // (patterns32) 32 scenes, the rack page on the buttons
#include "../core/PlayDir.hpp"  // (reanalyse 4, manques) DIRECTION
#include "../core/StepGrammar.hpp"
#include "../core/LockGlide.hpp"  // (lot 0812F, glisse) the locks that slide
#include "../core/Tabs.hpp"
#include "../core/Twin.hpp"
#include "../core/Undo.hpp"
#include "../core/DriftLeash.hpp"  // (2026-12-10) the leash of DRIFT
#include "../core/SpscQueue.hpp"
#include "../machines/Machine.hpp"  // (2026-11-12) the swing's law (machine::stepStarts)

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace chant {

// --- twinned with the synth it plays (core/Twin.hpp, 2026-11-03) -------------------------
/// The pages of the synth on CHANT's dark tabs FILTRE, AMPLI, FX: devPage =
/// DP_TWIN + tab * kTwinSubs + sub (outside the flat pages of kTabs).
/// (dekel melodie, 2026-11-17) One page a setting: twinned with a synth that
/// has the eight tabs (CANOPEE, RACINE), a tab of them opens the synth's own
/// page (Chant.cpp ownDevicePage, Push Core twinJumps); these pages stay for a
/// step held in Clip (its locks of the synth) and for the replicas.
constexpr int DP_TWIN = 64;
inline bool twinPage(int devPage) { return devPage >= DP_TWIN && devPage < DP_TWIN + core::kTwinTabs * core::kTwinSubs; }
/// A lock of a step on a control of the synth: id kTwinLock + its slot (core::twinSlot).
constexpr int kTwinLock = 1000;
inline bool twinLockId(int id) { return id >= kTwinLock && id < kTwinLock + core::kTwinCells; }
/// Its key in the patch: "twinF1_3" (tab F / A / X, sub-page 1-4, encoder 1-8).
inline const char* twinLockKey(int id) {
	static char keys[core::kTwinCells][12];
	static bool made = [] {
		for (int s = 0; s < core::kTwinCells; s++)
			std::snprintf(keys[s], sizeof(keys[s]), "twin%c%d_%d", "FAX"[core::twinSlotTab(s)], core::twinSlotSub(s) + 1, core::twinSlotEnc(s) + 1);
		return true;
	}();
	(void) made;
	return twinLockId(id) ? keys[id - kTwinLock] : nullptr;
}
inline int twinLockOfKey(const char* key) {
	char t = 0;
	int sub = 0, enc = 0;
	if (!key || std::strncmp(key, "twin", 4) != 0 || std::sscanf(key + 4, "%c%d_%d", &t, &sub, &enc) != 3)
		return -1;
	const char* tabs = "FAX";
	const char* at = std::strchr(tabs, t);
	if (!at || !t || sub < 1 || sub > core::kTwinSubs || enc < 1 || enc > push::kEncoders)
		return -1;
	return kTwinLock + core::twinSlot(static_cast<int>(at - tabs), sub - 1, enc - 1);
}

// --- the params (Rack params of the module, the same ids) -------------------------------

enum Param : int {
	P_OCTAVE, P_DENSITY, P_VARIATION, P_FEEL, P_LEGATO, P_COUNTER_MIX, P_EXPR_DEPTH, P_TRANSPOSE,
	P_FIT, P_LAYOUT, P_ROWS, P_STYLE, P_COUNTER_MODE, P_COUNTER_OCT, P_COUNTER_TO_SYNTH, P_PRESS_TO,
	P_VIB_RATE, P_BEND_RANGE, P_GLIDE, P_ORNAMENT, P_ORN_SPEED, P_VEL_CURVE, P_MORPH, P_ENERGY,
	P_CLIP_LEFT, P_CLIP_RIGHT,
	P_RATE,  // the clock of CHANT against Core's (core/Rate.hpp), added last
	// The parts (the console, 2026-10-25), added after RATE.
	P_MEL_LEVEL, P_BASS_MODE, P_BASS_LEVEL, P_BASS_OCT,
	// (lot 0612, answer) Ctr Mode ANSWER's settings (SOURCE 3/3 ANSWER,
	// ChantWrite.hpp AnswerSet): no Rack params (the MOD amounts keep their
	// Rack ids right after kRackParams), but settings as the others: in the
	// scenes, the Undo, AUTO STORE, the bank, the MOD jacks, by key in the
	// patch ("answer", and in the scenes' text only when not at the default).
	P_ANS_KIND, P_ANS_INTERVAL, P_ANS_DELAY, P_ANS_GAP, P_ANS_PROB,
	// (chant2) + STYLE 5/5 FLOW (ChantFlow.hpp), the same way.
	P_FLOW, P_FLOW_LOCK, P_FLOW_STEPS, P_FLOW_FILL, P_FLOW_SPREAD, P_FLOW_BIAS, P_FLOW_CHORD, P_FLOW_JUMP,
	kParams
};
/// The settings that are Rack params of the module (ids 0..kRackParams-1).
constexpr int kRackParams = P_ANS_KIND;
/// The positions of Style (the eight of before first, (v2 styles melo) then the eight more,
/// (v4 balayage) then the third page).
constexpr const char* kStyleSteps = "SONG|PSY LEAD|TECHNO|ARPEGGIO|AMBIENT|DEEP|LO-FI|DOWNTMPO|GOA|ACID|TEKNO|HRDTECHN|FULL-ON|DARKPSY|HI-TECH|PSYCHILL"
                                    "|TRIBE|HARDTEK|HARDCORE|FOREST"
                                    "|MENTAL|ACIDCORE"  // (lot 0812D mental)
                                    "|FREE"  // (lot 1212 styles)
                                    "|FUNK|JAZZ|CLASSIC"  // (corr melodie, M5)
                                    "|SWING"
                                    "|DNB|LATIN|AFRO|ORIENT";  // (lot2012 schant)
struct ParamSpec {
	float min, max, def;
	bool snap;
	const char* label;  // <= 8 characters, on the display
	const char* name;   // the Rack param's name
	uint8_t kind;       // core::DeviceKind
	const char* steps;  // DEV_SWITCH
};
constexpr ParamSpec kSpec[kParams] = {
	{-3.f, 3.f, 0.f, true, "Octave", "Octave", core::DEV_NUMBER, nullptr},
	{0.f, 1.f, 0.5f, false, "Density", "Density (Continue, Rhythm: how many notes)", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.4f, false, "Mutate", "Variation (how far Vary, Answer, Thin, Fill and Continue go)", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.f, false, "Feel", "Feel (the off-beat steps late, up to half a step)", core::DEV_PERCENT, nullptr},
	{0.1f, 1.f, 0.85f, false, "Legato", "Legato (how much of its length a note holds)", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.8f, false, "Counter", "Counter-melody level", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.5f, false, "Express", "Expression depth (pressure, vibrato)", core::DEV_PERCENT, nullptr},
	{-7.f, 7.f, 0.f, true, "Transp", "Transpose (degrees)", core::DEV_NUMBER, nullptr},
	{0.f, 2.f, 0.f, true, "Fit", "Fit to the chord", core::DEV_SWITCH, "OFF|STRONG|ALL"},
	{0.f, 1.f, 0.f, true, "Layout", "Keyboard layout", core::DEV_SWITCH, "IN KEY|CHROMA"},
	{1.f, 8.f, 3.f, true, "Rows", "Row offset (degrees)", core::DEV_NUMBER, nullptr},
	{0.f, static_cast<float>(kStyles - 1), 0.f, true, "Style", "Style", core::DEV_SWITCH, kStyleSteps},  // (v4 balayage) 0..19; (lot 0812D mental) 0..21
	{0.f, 6.f, 0.f, true, "Ctr Mode", "Counter-melody", core::DEV_SWITCH, "OFF|3RD UP|3RD DN|6TH UP|6TH DN|FREE|ANSWER"},
	{-1.f, 1.f, 0.f, true, "Ctr Oct", "Counter-melody octave", core::DEV_NUMBER, nullptr},
	{0.f, 1.f, 1.f, true, "Ctr Out", "Counter-melody to the poly synth next door", core::DEV_SWITCH, "OFF|ON"},
	{0.f, 1.f, 0.f, true, "Press", "Pressure moves", core::DEV_SWITCH, "VIBRATO|BRIGHT"},
	{2.f, 9.f, 5.5f, false, "VibRate", "Vibrato rate (Hz)", core::DEV_DIAL, nullptr},
	{1.f, 12.f, 2.f, true, "Bend", "Pitch bend range (semitones)", core::DEV_NUMBER, nullptr},
	{0.f, 0.5f, 0.06f, false, "Glide", "Glide of a tied note", core::DEV_DIAL, nullptr},
	{0.f, 3.f, 0.f, true, "Ornamnt", "Ornament (Shift + pad)", core::DEV_SWITCH, "GRACE|MORDENT|TRILL|SCOOP"},
	{0.f, 1.f, 0.5f, false, "OrnSpeed", "Ornament speed", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.7f, false, "VelCurve", "Velocity curve (0 = fixed)", core::DEV_PERCENT, nullptr},
	{0.f, 8.f, 0.f, true, "MORPH", "Morph time of a phrase change (bars)", core::DEV_NUMBER, nullptr},
	{0.f, 1.f, 0.7f, false, "Energy", "Energy (the touch strip: density and brightness)", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 1.f, true, "Synth <", "Plays the synth on the left", core::DEV_SWITCH, "OFF|ON"},
	{0.f, 1.f, 1.f, true, "Synth >", "Plays the synth on the right", core::DEV_SWITCH, "OFF|ON"},
	{0.f, 7.f, 4.f, true, "Rate", "Rate (the clock of CHANT against Core's)", core::DEV_SWITCH, core::kRateSteps},
	{0.f, 1.f, 1.f, false, "Mel Lvl", "Melody level (the velocity it sends)", core::DEV_PERCENT, nullptr},
	{0.f, 2.f, 1.f, true, "Bass", "Derived bass to a bass machine next door (RACINE): the root, or the line simplified", core::DEV_SWITCH,
	 "OFF|ROOT|LINE"},
	{0.f, 1.f, 0.9f, false, "BassLvl", "Derived bass level", core::DEV_PERCENT, nullptr},
	{-3.f, 1.f, -2.f, true, "Bass Oct", "Derived bass octave", core::DEV_NUMBER, nullptr},
	// (lot 0612, answer) no Rack params (kRackParams).
	{0.f, 2.f, 0.f, true, "Answer", "Counter ANSWER: what it plays (ECHO what was heard, PHRASE its own, TONIC home by step)",
	 core::DEV_SWITCH, kAnswerKindSteps},
	{0.f, static_cast<float>(kAnswerIntervals - 1), 1.f, true, "Intrval", "Counter ANSWER: the interval from the melody", core::DEV_SWITCH,
	 kAnswerIntervalSteps},
	{0.f, 2.f, 0.f, true, "Delay", "Counter ANSWER: how far back the echo goes", core::DEV_SWITCH, kAnswerDelaySteps},
	{0.f, 2.f, 1.f, true, "Silence", "Counter ANSWER: the shortest silence it answers", core::DEV_SWITCH, kAnswerGapSteps},
	{0.f, 1.f, 1.f, false, "Chance", "Counter ANSWER: the chance it answers a silence", core::DEV_PERCENT, nullptr},
	// (chant2) no Rack params either.
	{0.f, 2.f, 0.f, true, "Flow", "FLOW: a melody that makes itself (PHRASE: from the phrase written)", core::DEV_SWITCH, "OFF|ON|PHRASE"},
	{0.f, 1.f, 0.5f, false, "Lock", "FLOW: how much the loop stays (0 always new, 100 % frozen)", core::DEV_PERCENT, nullptr},
	{static_cast<float>(kFlowMin), static_cast<float>(kFlowMax), 16.f, true, "Steps", "FLOW: the length of the loop", core::DEV_NUMBER, nullptr},
	{0.f, 1.f, 0.5f, false, "Fill", "FLOW: how many notes (50 % = the style's figures)", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.5f, false, "Spread", "FLOW: how far the notes go", core::DEV_PERCENT, nullptr},
	{-1.f, 1.f, 0.f, false, "Bias", "FLOW: lower or higher", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.5f, false, "Chord", "FLOW: how much the notes of the chord draw it", core::DEV_PERCENT, nullptr},
	{0.f, 1.f, 0.25f, false, "Jump", "FLOW: by steps, or leaps up to the octave", core::DEV_PERCENT, nullptr},
};
/// The keys of the params in the patch text (the locks, the scenes): they stay.
constexpr const char* kParamKeys[kParams] = {
	"octave", "density", "variation", "feel", "legato", "counter", "express", "transpose",
	"fit", "layout", "rows", "style", "ctrmode", "ctroct", "ctrsyn", "press",
	"vibrate", "bend", "glide", "ornament", "ornspeed", "velcurve", "morph", "energy",
	"clipl", "clipr", "rate", "mellevel", "bass", "basslevel", "bassoct",
	"anskind", "ansint", "ansdelay", "ansgap", "ansprob",
	"flow", "flowlock", "flowsteps", "flowfill", "flowspread", "flowbias", "flowchord", "flowjump"};  // (lot 0612, answer)
/// (lot 0612, answer) A setting a patch of before did not have, at its default:
/// not written in the scenes' text (a patch of before saves to the same text).
inline bool unwritten(int id, float v) { return id >= kRackParams && id < kParams && v == kSpec[id].def; }
/// (lot 0812B, C6) ANSWER on a new CHANT: PHRASE (its own little phrase) in
/// the silences of half a beat. With the defaults of before (ECHO, a beat) it
/// answered nothing on 17 GEN styles of 20 (GEN's breaths last half a beat).
/// A patch of before keeps what it had (kSpec's defaults stay theirs: the
/// scenes' text leaves them out).
inline void newAnswer(float* p) {
	p[P_ANS_KIND] = 1.f;  // PHRASE
	p[P_ANS_GAP] = 0.f;   // 1/2 BEAT
}
/// (2026-11-17, SONS2 voix) The vowel a note sings: a lock of its own id
/// (no Rack param: the Rack params of the MOD amounts come right after
/// CHANT's settings), "vowel" in the patch, 0..1 over A E I O U M (as
/// core::VoiceBus carries it to the CHOIR of CANOPEE).
constexpr int kVowelLock = 900;
constexpr int kVowels = 6;
constexpr const char* kVowelSteps = "A|E|I|O|U|M";
// (lot 1512, verrous) Two pseudo locks over the vowel and the synth's controls:
// the note's ratchet (1..4) and velocity (1..127) on the passes of their
// condition, the note's own on the others ("RATCH x4 in 2:2"); the value is the
// byte / 255; "STEP_RATCH" / "STEP_VEL" in the patch.
constexpr int kLockRatch = 2000, kLockVel = 2001;
static_assert(kTwinLock + core::kTwinCells <= kLockRatch, "the pseudo locks over the synth's controls");
inline bool pseudoLock(int id) { return id == kLockRatch || id == kLockVel; }
inline int pseudoByte(float v) { return static_cast<int>(std::lround(v * 255.f)); }
inline int paramOfKey(const char* key) {
	if (std::strcmp(key, "vowel") == 0)
		return kVowelLock;
	if (std::strcmp(key, "STEP_RATCH") == 0)  // (lot 1512, verrous)
		return kLockRatch;
	if (std::strcmp(key, "STEP_VEL") == 0)
		return kLockVel;
	for (int i = 0; i < kParams; i++)
		if (std::strcmp(key, kParamKeys[i]) == 0)
			return i;
	return twinLockOfKey(key);  // (2026-11-03) a lock of a control of the synth played
}
/// The key of a lock in the patch, the bank: a setting's, or a control of the synth's.
inline const char* lockKey(int id) {
	return id >= 0 && id < kParams ? kParamKeys[id] : id == kVowelLock ? "vowel" : id == kLockRatch ? "STEP_RATCH" : id == kLockVel ? "STEP_VEL" : twinLockKey(id);
}
/// What a note may lock (what CHANT reads when a note starts or while it sounds;
/// 2026-11-03: and the controls of the synth it plays, kTwinLock + slot).
inline bool lockable(int id);
/// (lot 1512, verrous) The conditions of a note's locks after its locks, as
/// " ?<key>=<cond>" (only when set: a text of before reads always; an older
/// CHANT skips the key).
inline void writeLockConds(std::string& out, const Locks& l) {
	char buf[48];
	for (int k = 0; k < Locks::kMax; k++)
		if (l.id[k] >= 0 && l.cond[k])
			if (const char* key = lockKey(l.id[k])) {
				std::snprintf(buf, sizeof(buf), " ?%s=%d", key, static_cast<int>(l.cond[k]));
				out += buf;
			}
}
/// A note's locks as the patch writes them (its conditions too); returns where it stopped.
inline const char* readNoteLocks(const char* text, Locks& l) {
	constexpr int kCondRef = 1 << 20;
	return core::readLocks(
	    text,
	    [](const char* k) {
		    if (k[0] == '?') {
			    const int r = paramOfKey(k + 1);
			    return r >= 0 ? kCondRef + r : -1;
		    }
		    return paramOfKey(k);
	    },
	    [&](int id, float v) {
		    if (id >= kCondRef) {
			    const int i = l.find(id - kCondRef);
			    const int c = static_cast<int>(std::lround(v));
			    if (i >= 0)
				    l.cond[i] = static_cast<uint8_t>(c > 0 && c < C_COUNT ? c : 0);
			    return;
		    }
		    if (lockable(id))
			    l.set(id, v);
	    });
}
inline bool lockable(int id) {
	if (twinLockId(id) || id == kVowelLock || pseudoLock(id))  // (SONS2 voix) the vowel of the note; (lot 1512) RATCH / VEL
		return true;
	switch (id) {
		case P_OCTAVE: case P_LEGATO: case P_COUNTER_MIX: case P_EXPR_DEPTH: case P_TRANSPOSE: case P_FIT:
		case P_COUNTER_MODE: case P_COUNTER_OCT: case P_PRESS_TO: case P_VIB_RATE: case P_BEND_RANGE: case P_GLIDE:
		case P_ORN_SPEED: case P_VEL_CURVE: case P_MEL_LEVEL: case P_BASS_LEVEL: case P_BASS_OCT:
			return true;
		default: return false;
	}
}
/// What a scene does not bring back: the machine's own settings.
inline bool sceneGlobal(int id) {
	return id == P_LAYOUT || id == P_ROWS || id == P_CLIP_LEFT || id == P_CLIP_RIGHT || id == P_MORPH || id == P_RATE;
}
/// The first page of the encoders (Note): the LIVE page's own.
/// (2026-11-05, the live charter: "an encoder of Note is heard at once")
/// Density and Variation only served the next GEN / MUTATE: they are on
/// + STYLE (Device) only now; encoders 2-3 are Glide and Vib Rate, and while
/// a synth is twinned (core/Twin.hpp) its Cutoff and Reso (Core::twinLive).
constexpr int kPage1[push::kEncoders] = {P_OCTAVE, P_GLIDE, P_VIB_RATE, P_FEEL, P_LEGATO, P_COUNTER_MIX, P_EXPR_DEPTH, P_TRANSPOSE};
/// The console's encoders (Track); with Shift the first three are the octaves.
constexpr int kConsole[push::kEncoders] = {P_MEL_LEVEL, P_COUNTER_MIX, P_BASS_LEVEL, P_COUNTER_MODE, P_CLIP_LEFT, P_CLIP_RIGHT, P_COUNTER_TO_SYNTH, P_BASS_MODE};
constexpr int kConsoleShift[3] = {P_OCTAVE, P_COUNTER_OCT, P_BASS_OCT};
constexpr const char* kPartNames[3] = {"MELODY", "COUNTER", "BASS"};

/// Settings of the phrase that plays, which are no Rack params (Device pages).
constexpr int X_LENGTH = 512, X_DIV = 513, X_SEED = 514, X_ROTATE = 515, X_FOLLOW = 516, X_STEP_ORN = 517;
/// (2026-10-27) AUTO STORE, MACHINE 1/2 encoder 8: a scene left keeps what it
/// played (Core::autoStore; "autoStore" in the patch, not a Rack param).
constexpr int X_AUTOSTORE = 518;
/// (2026-11-03) COUNTER > (SOURCE 2/2 PARTS, encoder 5): the counter-melody
/// into the same synth as the melody (SAME, as before) or to the synth on the
/// other side (OTHER: the melody to the left, the counter to the right).
/// Core::ctrOther; "counterSide" in the patch.
constexpr int X_CTRSIDE = 519;
/// (2026-11-03) Mut Kind (+ STYLE, encoder 5): the kind of MUTATE that New
/// does (ChantPhrase.hpp, MutKind: ALL = as before). Core::mutKind; "mutKind".
constexpr int X_MUTKIND = 520;
/// (2026-11-04) PAS 2/3 CLIP: the old row of Clip as encoders, no saved
/// setting: PAGE (the page of steps shown), REST and TIE (step record: a
/// detent right = one written), OCT (the keyboard, octaveShift); LEN is
/// X_LENGTH (Shift: a bar, as Shift + LEN did).
constexpr int X_CLIPPAGE = 521, X_REST = 522, X_TIE = 523, X_OCT = 524;
/// (2026-11-04) PAS 4/4 CHAIN (core/SceneChain.hpp): the scene that follows
/// the scene that plays (Next, 0 = none, 1..8) and after how many passes of
/// its phrase (Times); Core::sceneChain, "sceneChain" in the patch.
constexpr int X_CHNEXT = 525, X_CHTIMES = 526;
/// (2026-11-12) MACHINE 2/2 LINK: TARGET, the instrument CHANT plays (0 = NEXT
/// DOOR, the synths on its left and right as before; n = the n-th PushRack
/// instrument of the rack that takes notes, World::targets), and FROM, whose
/// chords CHANT follows (HarmFrom). Core::target / Core::harmFrom; "target",
/// "harmFrom" in the patch.
constexpr int X_TARGET = 527, X_FROM = 528;
/// (ultime) LINK, encoder 4: Twin, the sound of a CANOPEE the twin tabs (and
/// their locks) turn: FOCUS (the one CANOPEE edits, as before), S1, S2
/// (core::TwinLink::layer). Core::twinLayer, "twinLayer" in the patch (absent = FOCUS).
constexpr int X_TWINLAYER = 529;
/// (r1) Keep (+ STYLE, encoder 3): what GEN and MUTATE leave of the phrase:
/// OFF (as before), RHYTHM (new notes on its rhythm), NOTES (its notes on a
/// new rhythm). The rule's KEEP on an encoder (row 8 stays the steps; CHANT's
/// three parts are one phrase, its counter and bass follow it). Core::keepPart;
/// "keepPart" in the patch (absent = OFF).
constexpr int X_KEEP = 530;
/// (2026-11-17, SONS2 voix) SOURCE 1/2 PHRASE, encoders 5-6: VOWEL, the vowel
/// the melody sings (A E I O U M, to the CHOIR of CANOPEE through
/// core::VoiceBus): a step held + encoder 5 = that note's vowel (a lock,
/// kVowelLock); no step held = the vowel of the notes without one
/// (Core::vowelBase, "vowel" in the patch, absent = A). SING (OFF, ON): GEN and
/// MUTATE give the notes their vowels, syllables of a song (singPhrase(); a
/// patch of before: OFF, GEN writes as it did). Core::sing, "sing".
constexpr int X_VOWEL = 531, X_SING = 532;
/// (2026-12-10) + STYLE 2/2 AUTO: the melody that changes by itself. Every
/// (OFF, 1, 2, 4, 8, 16 passes of the phrase: what END counts), Chance (0..1:
/// the dice at each of those), Mode (ANCHOR: each MUTATE from the anchor, as
/// New always did; DRIFT: each from the last one, Delete + New = home), Trig
/// (GEN IN / MUTATE IN: on the bar, or at once). Core::autoEvery, autoChance,
/// autoDrift, trigNow; "autoEvery", "autoChance", "autoMode", "trigMode" in
/// the patch (absent = OFF, 100 %, ANCHOR, BAR). The machine's, not a scene's.
constexpr int X_AUTOEVERY = 533, X_AUTOCHANCE = 534, X_AUTOMODE = 535, X_TRIGMODE = 536;
constexpr int kAutoEverySteps = 6;
constexpr int kAutoEveryPasses[kAutoEverySteps] = {0, 1, 2, 4, 8, 16};
constexpr const char* kAutoEveryText = "OFF|1|2|4|8|16";
/// (2026-12-10) + STYLE 2/2 AUTO, encoders 6-7: the LEASH of DRIFT
/// (core/DriftLeash.hpp, the same rule as CANOPEE's). Leash (OFF, 25 ... 80 %:
/// a MUTATE in DRIFT further from home than that is drawn again from home) and
/// Home (OFF, 4 ... 32: after that many DRIFTs, home exactly). Core::leash,
/// homeEvery (indexes); "driftLeash", "homeEvery" in the patch (absent = OFF).
constexpr int X_LEASH = 537, X_HOMEEVERY = 538;
/// (corr surface, B6 / T1) MASTER, MACHINE encoder 1: what CHANT sends, every
/// velocity times it (1 = as before; key "master", absent = 1).
constexpr int X_MASTER = 539;
/// (lot1512 liste) + STYLE 2/2 AUTO, encoder 8: CHAOS (ChantPhrase.hpp chaosHit), 0..100 %:
/// notes out of the motif, broken rhythms, octave jumps, as the phrase plays (nothing
/// written). Core::chaos, "chaos" in the patch (absent = 0: as before). The machine's.
constexpr int X_CHAOS = 540;
/// (chant2, 2026-12-25) + STYLE 3/5 GEN: the seven settings chosen before GEN (ChantTune.hpp, GenSet: 0 = normal), and
/// LIBERTE, the same as Shift + New held + encoder 8; 4/5 KEEP: what stays through GEN and MUTATE (RHYTHM and NOTES
/// are + STYLE 1's Keep), and the History of GEN and MUTATE. "genSet" and "genForm" in the patch (absent = normal).
constexpr int kGenHistory = 32;  // what History holds (not in the patch)
constexpr int X_GEN = 541, X_LIBERTY = X_GEN + kGenKnobs, X_KEEPRHYTHM = X_LIBERTY + 1, X_KEEPNOTES = X_KEEPRHYTHM + 1,
              X_GENKEEP = X_KEEPNOTES + 1, X_HISTORY = X_GENKEEP + kGenKeeps, X_CHANT2_END = X_HISTORY + 1;
/// How far phrase `now` is from `home`, 0..1 (core::leashDistance): a step
/// differs when the note that starts there (its degree and chroma) is not
/// home's, or one of the two has none; struck = a note starts there; past a
/// phrase's length nothing starts.
inline float phraseDistance(const Phrase& home, const Phrase& now) {
	auto lim = [](int l) { return l < 1 ? 1 : (l > kMaxSteps ? kMaxSteps : l); };
	const int hl = lim(home.length), nl = lim(now.length);
	const int steps = hl > nl ? hl : nl;
	constexpr int kNone = -100000;
	int a[kMaxSteps], b[kMaxSteps];
	for (int i = 0; i < kMaxSteps; i++)
		a[i] = b[i] = kNone;
	for (int i = 0; i < home.count && i < kMaxNotes; i++)
		if (home.n[i].start < hl)
			a[home.n[i].start] = home.n[i].degree * 256 + home.n[i].chroma;
	for (int i = 0; i < now.count && i < kMaxNotes; i++)
		if (now.n[i].start < nl)
			b[now.n[i].start] = now.n[i].degree * 256 + now.n[i].chroma;
	int differ = 0, struckHome = 0, struckNow = 0;
	for (int i = 0; i < steps; i++) {
		struckHome += a[i] != kNone;
		struckNow += b[i] != kNone;
		differ += a[i] != b[i];
	}
	return core::leashDistance(differ, steps, struckHome, struckNow);
}
enum KeepPart { KP_OFF, KP_RHYTHM, KP_NOTES, KP_COUNT };
constexpr const char* kKeepPartNames[KP_COUNT] = {"OFF", "RHYTHM", "NOTES"};
constexpr const char* kTwinLayerNames[3] = {"FOCUS", "S1", "S2"};
/// (ultime) Automation of the twin controls: lane id kAutoTwin + the slot
/// (core::twinSlot, 0..95), whatever synth is twinned when it plays.
constexpr int kAutoTwin = 20000;
/// FROM: FIRST = the publisher with the lowest module id (CHANT before
/// 2026-11-12: a patch saved before it); AUTO = RACINE's rule (a CANOPEE, else
/// a Push Chords, else the first; a new CHANT); CANOPEE, CHORDS = only that one.
enum HarmFrom { FROM_FIRST, FROM_AUTO, FROM_CANOPEE, FROM_CHORDS, FROM_COUNT };
constexpr const char* kHarmFromNames[FROM_COUNT] = {"FIRST", "AUTO", "CANOPEE", "CHORDS"};
/// The instruments TARGET can choose (the module fills it a few times a second).
constexpr int kTargetsMax = 16;
struct Targets {
	int count = 0;
	int64_t id[kTargetsMax] = {};
	char name[kTargetsMax][10] = {};
	bool bass[kTargetsMax] = {};  // (app) a bass machine
	bool mono[kTargetsMax] = {};  // (app) it plays one note at a time: one part of CHANT, not several
};

// --- Browse by style (2026-11-05, the live batch) --------------------------------------------
// The factory phrases as RACINE shows its patches: a page a style (SONG, PSY
// LEAD, RIFF, ARPEGGIO, AMBIENT, CALL+RSP, HOOK; FREE has none), each phrase
// at its place in its page, the rest of the page a gap. A place of the list
// is page * 8 + n; the factory index stays what the panel and the patch know.
constexpr int kBrowsePage = 8;
/// How many pages: up to the last style that has a phrase.
inline int browsePages() {
	int last = 0;
	for (int f = 0; f < kFactoryCount; f++)
		if (kFactory[f].style + 1 > last)
			last = kFactory[f].style + 1;
	return last;
}
/// The factory phrase at place `slot` of the list, -1 = a gap.
inline int factoryOfBrowse(int slot) {
	if (slot < 0)
		return -1;
	int st = slot / kBrowsePage, k = slot % kBrowsePage;
	for (int f = 0; f < kFactoryCount; f++)
		if (kFactory[f].style == st && k-- == 0)
			return f;
	return -1;
}
/// The place of factory phrase `f` in the list, -1 = none.
inline int browseOfFactory(int f) {
	if (f < 0 || f >= kFactoryCount)
		return -1;
	int k = 0;
	for (int i = 0; i < f; i++)
		if (kFactory[i].style == kFactory[f].style)
			k++;
	return k < kBrowsePage ? kFactory[f].style * kBrowsePage + k : -1;
}

// --- the eight tabs of Device (core/Tabs.hpp) ----------------------------------------------
// SOURCE 1/2 the phrase, 2/2 the parts; FILTRE, AMPLI, FX dark (CHANT has no
// sound); MOD 1/3 the pressure, 2/3 CV IN, 3/3 CV OUT (the assignable jacks,
// core/ModIn.hpp); PAS; MACHINE 1/2, 2/2 the keyboard and the synths; + STYLE.
// The pages are not saved: only the tests know their numbers.
// (2026-11-04) PAS 2/3 CLIP and 3/3 STEP: what left the row of Clip.
// (2026-11-04) PAS 4/4 CHAIN: the chain of the scenes, after STEP (the pages
// before it keep their numbers in PAS).
// (2026-11-12, phase finale) THE PAGES TIGHTENED: 12 pages with 9 holes (31
// settings for 96 places) became 11 (the audit's map, plus LINK, and the CLIP
// and STEP pages of PAS kept: the owner asked for them in Device on
// 2026-11-04 and RACINE has the same two). SOURCE 1/2 = what the phrase is
// (Octave, Transp, Fit, Follow; GEN / MUTATE's Style, Variatn, Density, Mut
// Kind stay on + STYLE alone: one tab a setting), 2/2 = the parts (their levels, the
// counter-melody, the bass, Ctr>Syn); MOD as it was; PAS 1/3 (Length,
// Division, Feel, Rotate, Legato, Step Orn, the chain's Next and Times), 2/3
// CLIP, 3/3 STEP as they were; MACHINE 1/2 (Energy, MORPH, Rate, AutoStor,
// the keyboard's Layout and Rows, Clip < and Clip >), 2/2 LINK (TARGET, FROM,
// COUNTER >: where the parts go, whose chords); + STYLE keeps its pads and
// its encoders. Gone: the separate CHAIN and KEYS pages. Every param is where
// a tab shows it: the MOD jacks, LIVE and the locks find them by key, never
// by page.
// (LOT2211, 2026-11-22) TEN PAGES, NO HOLE BUT ONE: MACHINE is one page again,
// and it is where CHANT plays: Plays, Synth < and Synth > (the two sides, "Clip
// <" / "Clip >" before: nothing to do with the Clip mode), Ctr Side, Twin, then
// MORPH, Rate, AutoStor (what is linked now, the melody's and the bass's synth
// and the chord, on the first line). SOURCE 1/2 PHRASE takes From (whose chords
// it follows, beside Fit and Follow) and Energy (the strip) in its two holes;
// the keyboard's Layout and Rows join OCT on PAS 2/3 CLIP. Clearer names:
// Synth <, Synth >, Ctr Out (Ctr>Syn), Ctr Side (COUNTER>), Mutate (Variatn),
// OrnSpeed, VelCurve. The keys stay (the jacks, LIVE, the locks).
// (lot 0612, answer) SOURCE 3/3 ANSWER: how Ctr Mode ANSWER answers, right
// after PARTS where Ctr Mode is (the pages after it moved by one; the tests
// name them).
// (2026-12-10) + STYLE 2/2 AUTO: auto-MUTATE and the trigger inputs (the last
// page: every page before it keeps its number).
constexpr core::TabSet kTabs = {{3, 0, 0, 0, 3, 3, 1, 5}, "STYLE"};
enum DevPage { DP_NONE, DP_PHRASE, DP_PARTS, DP_ANSWER, DP_MOD, DP_CVIN, DP_CVOUT, DP_PAS, DP_CLIP, DP_STEP, DP_MACHINE, DP_STYLE, DP_AUTO, DP_GEN, DP_KEEP, DP_FLOW, DP_COUNT };
/// (LOT2211) MACHINE is the LINK page of before too (the tests' name for it).
constexpr int DP_LINK = DP_MACHINE;
// (r1, M6) DP_CHAIN = 40 and DP_KEYS, the pages of before 2026-11-12 that devPage
// never took any more, are gone with the branches that tested them.
constexpr int kDevPages = DP_COUNT - 1;
// (2026-11-03) Tidied: each setting on one tab only (the Note page keeps the
// eight a player rides). Style, Variation (the MUTATE amount), Density (GEN's)
// and the Seed went to + STYLE, which repeated the Note page; Transp to PAS
// (as RACINE's), Octave to SOURCE (as RACINE's), Legato stays in MACHINE (as
// RACINE's), Density / Transp / Octave left MACHINE. The params are the same,
// only where they are shown changed (the MOD jacks and LIVE find them by key).
constexpr core::DevicePage kTabPages[kDevPages] = {
	// SOURCE 1/2: what the phrase is, and how GEN / MUTATE write it.
	{"PHRASE", {
		{P_OCTAVE, "Octave", core::DEV_NUMBER, nullptr}, {P_TRANSPOSE, "Transp", core::DEV_NUMBER, nullptr},
		{P_FIT, "Fit", core::DEV_SWITCH, "OFF|STRONG|ALL"}, {X_FOLLOW, "Follow", core::DEV_SWITCH, "OFF|ON"},
		// (GEN / MUTATE's Style, Variatn, Density, Mut Kind stay on + STYLE only:
		// each setting on one tab, the rule of 2026-11-03.)
		// (SONS2 voix) what the melody sings, and whether GEN writes it.
		// (LOT2211) 5 From (whose chords Fit and Follow listen to; MACHINE 2/2
		// LINK before), 6-7 the voice, 8 Energy (the strip; MACHINE 1/2 before).
		{X_FROM, "From", core::DEV_SWITCH, "FIRST|AUTO|CANOPEE|CHORDS"},
		{X_VOWEL, "Vowel", core::DEV_SWITCH, kVowelSteps}, {X_SING, "Sing", core::DEV_SWITCH, "OFF|ON"},
		{P_ENERGY, "Energy", core::DEV_PERCENT, nullptr}}},
	// SOURCE 2/2: the three parts.
	{"PARTS", {
		{P_MEL_LEVEL, "Mel Lvl", core::DEV_PERCENT, nullptr}, {P_COUNTER_MIX, "Counter", core::DEV_PERCENT, nullptr},
		{P_COUNTER_MODE, "Ctr Mode", core::DEV_SWITCH, "OFF|3RD UP|3RD DN|6TH UP|6TH DN|FREE|ANSWER"}, {P_COUNTER_OCT, "Ctr Oct", core::DEV_NUMBER, nullptr},
		{P_BASS_MODE, "Bass", core::DEV_SWITCH, "OFF|ROOT|LINE"}, {P_BASS_LEVEL, "BassLvl", core::DEV_PERCENT, nullptr},
		{P_BASS_OCT, "Bass Oct", core::DEV_NUMBER, nullptr}, {P_COUNTER_TO_SYNTH, "Ctr Out", core::DEV_SWITCH, "OFF|ON"}}},
	// (lot 0612, answer) SOURCE 3/3: Ctr Mode ANSWER (PARTS, encoder 3): what it
	// plays, the interval, the echo's delay, the shortest silence, the chance;
	// 6 where it goes (Ctr Side, MACHINE's, here too as Length is on + STYLE).
	{"ANSWER", {
		{P_ANS_KIND, "Answer", core::DEV_SWITCH, kAnswerKindSteps}, {P_ANS_INTERVAL, "Intrval", core::DEV_SWITCH, kAnswerIntervalSteps},
		{P_ANS_DELAY, "Delay", core::DEV_SWITCH, kAnswerDelaySteps}, {P_ANS_GAP, "Silence", core::DEV_SWITCH, kAnswerGapSteps},
		{P_ANS_PROB, "Chance", core::DEV_PERCENT, nullptr}, {X_CTRSIDE, "CtrSide", core::DEV_SWITCH, "SAME|OTHER"},
		core::kDeviceNone, core::kDeviceNone}},
	{"MOD", {
		{P_PRESS_TO, "Press", core::DEV_SWITCH, "VIBRATO|BRIGHT"}, {P_VIB_RATE, "VibRate", core::DEV_DIAL, nullptr},
		{P_EXPR_DEPTH, "Express", core::DEV_PERCENT, nullptr}, {P_BEND_RANGE, "Bend", core::DEV_NUMBER, nullptr},
		{P_GLIDE, "Glide", core::DEV_DIAL, nullptr}, {P_ORNAMENT, "Ornamnt", core::DEV_SWITCH, "GRACE|MORDENT|TRILL|SCOOP"},
		{P_ORN_SPEED, "OrnSpeed", core::DEV_PERCENT, nullptr}, {P_VEL_CURVE, "VelCurve", core::DEV_PERCENT, nullptr}}},
	// MOD 2/3 CV IN and 3/3 CV OUT: the jacks (core::ModIn), no setting of their own.
	{"CV IN", {core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone,
	           core::kDeviceNone, core::kDeviceNone}},
	{"CV OUT", {core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone,
	            core::kDeviceNone, core::kDeviceNone}},
	// PAS: the phrase in time, and what follows the scene (or hold a scene + tap another).
	{"SEQ", {
		{X_LENGTH, "Length", core::DEV_NUMBER, nullptr}, {X_DIV, "Divisn", core::DEV_SWITCH, "1/32|1/16|1/8T|1/8|1/4"},
		{P_FEEL, "Feel", core::DEV_PERCENT, nullptr}, {X_ROTATE, "Rotate", core::DEV_NUMBER, nullptr},
		{P_LEGATO, "Legato", core::DEV_PERCENT, nullptr}, {X_STEP_ORN, "StepOrn", core::DEV_SWITCH, "none|GRACE|MORDENT|TRILL|SCOOP"},
		{X_CHNEXT, "Next", core::DEV_SWITCH, "--|S1|S2|S3|S4|S5|S6|S7|S8"}, {X_CHTIMES, "Times", core::DEV_NUMBER, nullptr}}},
	// (2026-11-04) PAS 2/3 CLIP: the old row of Clip, PAGE LEN REST TIE OCT (kept: the
	// owner wants them in Device, and RACINE has the same two pages in PAS).
	{"CLIP", {
		{X_CLIPPAGE, "PAGE", core::DEV_NUMBER, nullptr}, {X_LENGTH, "LEN", core::DEV_NUMBER, nullptr},
		{X_REST, "REST", core::DEV_SWITCH, "st rec|rec >"}, {X_TIE, "TIE", core::DEV_SWITCH, "st rec|rec >"},
		// (LOT2211) 6-7 the keyboard's Layout and Rows, beside its OCT (MACHINE 1/2 before).
		{X_OCT, "OCT", core::DEV_NUMBER, nullptr}, {P_LAYOUT, "Layout", core::DEV_SWITCH, "IN KEY|CHROMA"},
		{P_ROWS, "Rows", core::DEV_NUMBER, nullptr}, core::kDeviceNone}},
	// PAS 3/3 STEP: a step held, its attributes (Core::renderPage draws them).
	{"STEP", {core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone,
	          core::kDeviceNone, core::kDeviceNone}},
	// (LOT2211) MACHINE, one page: where CHANT plays (Plays, the two sides, where
	// the counter-melody goes, the sound of a CANOPEE it turns), then the
	// scenes' MORPH, the clock, AUTO STORE. The first line says what is linked
	// now (the melody's synth, the bass's, the chord).
	{"MACHINE", {
		// (r2, jeu.md J14) "Plays" (where CHANT plays): "Target" is GEN's Target on every other machine.
		// (corr surface, B6 / T1) 1 Master; Plays, Synth <, Synth > one to the right; CtrSide
		// only on ANSWER (it was there too).
		{X_MASTER, core::words::kMaster, core::DEV_PERCENT, nullptr}, {X_TARGET, "Plays", core::DEV_NUMBER, nullptr},
		{P_CLIP_LEFT, "Synth <", core::DEV_SWITCH, "OFF|ON"}, {P_CLIP_RIGHT, "Synth >", core::DEV_SWITCH, "OFF|ON"},
		{X_TWINLAYER, "Twin", core::DEV_SWITCH, "FOCUS|S1|S2"}, {P_MORPH, "MORPH", core::DEV_NUMBER, nullptr},
		{P_RATE, "Rate", core::DEV_SWITCH, core::kRateSteps}, {X_AUTOSTORE, "AutoStor", core::DEV_SWITCH, "OFF|ON"}}},
	// + STYLE (2026-11-03): its own page, GEN and MUTATE: the style GEN writes in,
	// Variation (how far MUTATE and the transforms go), Density (how many notes
	// GEN and Continue write), the seed, the kind of MUTATE New does.
	{"STYLE", {
		// (ultime) The GEN page of every machine: 1 Style, 2 Density, 8 Mutate (the
		// param Variation, still kept in each scene); Seed and Mut Kind stay at 4-5.
		{P_STYLE, "Style", core::DEV_SWITCH, kStyleSteps}, {P_DENSITY, "Density", core::DEV_PERCENT, nullptr},
		{X_KEEP, "Keep", core::DEV_SWITCH, "OFF|RHYTHM|NOTES"}, {X_SEED, "Seed", core::DEV_NUMBER, nullptr},
		// (r2, jeu.md § 3.2) Encoders 6-7, dead before: what GEN writes the phrase
		// in, its Length and Division (PAS 1/3's own, the same settings).
		{X_MUTKIND, "Mut Kind", core::DEV_SWITCH, "ALL|NOTES|RHYTHM|ACCENTS|FILL|OCTAVES|ORNAMENT"}, {X_LENGTH, "Length", core::DEV_NUMBER, nullptr},
		{X_DIV, "Divisn", core::DEV_SWITCH, "1/32|1/16|1/8T|1/8|1/4"}, {P_VARIATION, "Mutate", core::DEV_PERCENT, nullptr}}},
	// (2026-12-10) + STYLE 2/2 AUTO: the phrase that changes by itself (Every
	// passes, at Chance), how MUTATE goes (ANCHOR / DRIFT), when GEN IN and
	// MUTATE IN land (BAR / NOW); 5 Mut Kind, as on page 1 (the same setting;
	// the dose, Mutate, is a Rack param: on page 1 only, one tab a param).
	{"AUTO", {
		{X_AUTOEVERY, "Every", core::DEV_SWITCH, kAutoEveryText}, {X_AUTOCHANCE, "Chance", core::DEV_PERCENT, nullptr},
		{X_AUTOMODE, "Mode", core::DEV_SWITCH, "ANCHOR|DRIFT"}, {X_TRIGMODE, "Trig", core::DEV_SWITCH, "BAR|NOW"},
		{X_MUTKIND, "Mut Kind", core::DEV_SWITCH, "ALL|NOTES|RHYTHM|ACCENTS|FILL|OCTAVES|ORNAMENT"},
		{X_LEASH, "Leash", core::DEV_SWITCH, core::kLeashText}, {X_HOMEEVERY, "Home", core::DEV_SWITCH, core::kHomeEveryText},  // (2026-12-10)
		{X_CHAOS, "Chaos", core::DEV_PERCENT, nullptr}}},  // (lot1512 liste)
	// (chant2) + STYLE 3/5 GEN, 4/5 KEEP: set, Shift + New, listen, set again (the pages stay open).
	{"GEN", {
		{X_GEN + GK_HOOK, "Hook", core::DEV_NUMBER, nullptr}, {X_GEN + GK_REPEAT, "Repeat", core::DEV_NUMBER, nullptr},
		{X_GEN + GK_MOTION, "Motion", core::DEV_NUMBER, nullptr}, {X_GEN + GK_RANGE, "Range", core::DEV_NUMBER, nullptr},
		{X_GEN + GK_SPACE, "Space", core::DEV_NUMBER, nullptr}, {X_GEN + GK_TENSION, "Tension", core::DEV_NUMBER, nullptr},
		{X_GEN + GK_GROOVE, "Groove", core::DEV_NUMBER, nullptr}, {X_LIBERTY, "Freedom", core::DEV_PERCENT, nullptr}}},
	{"KEEP", {
		{X_KEEPRHYTHM, "RHYTHM", core::DEV_SWITCH, "OFF|KEEP"}, {X_KEEPNOTES, "NOTES", core::DEV_SWITCH, "OFF|KEEP"},
		{X_GENKEEP + GKP_HOOK, "HOOK", core::DEV_SWITCH, "OFF|KEEP"}, {X_GENKEEP + GKP_FORM, "FORM", core::DEV_SWITCH, "OFF|KEEP"},
		{X_GENKEEP + GKP_ENDING, "ENDING", core::DEV_SWITCH, "OFF|KEEP"}, core::kDeviceNone, core::kDeviceNone,
		{X_HISTORY, "History", core::DEV_NUMBER, nullptr}}},
	// (chant2) + STYLE 5/5 FLOW: the melody that makes itself, note by note; the eight are settings (scenes, Undo, MOD, LIVE).
	{"FLOW", {
		{P_FLOW, "Flow", core::DEV_SWITCH, "OFF|ON|PHRASE"}, {P_FLOW_LOCK, "Lock", core::DEV_PERCENT, nullptr},
		{P_FLOW_STEPS, "Steps", core::DEV_NUMBER, nullptr}, {P_FLOW_FILL, "Fill", core::DEV_PERCENT, nullptr},
		{P_FLOW_SPREAD, "Spread", core::DEV_PERCENT, nullptr}, {P_FLOW_BIAS, "Bias", core::DEV_PERCENT, nullptr},
		{P_FLOW_CHORD, "Chord", core::DEV_PERCENT, nullptr}, {P_FLOW_JUMP, "Jump", core::DEV_PERCENT, nullptr}}},
};
static_assert(kDevPages == 15, "the flat pages of kTabs: SOURCE 3, MOD 3, SEQ 3, MACHINE 1, + 5");
namespace device {
/// The tab pages as a DeviceMap (page n = flat page n of kTabs), for the tests
/// of every machine's pages; CHANT draws them itself (Instrument::deviceTabs).
constexpr core::DeviceMap kMap = {kTabPages, kDevPages};
}  // namespace device

// --- the assignable jacks (core/ModIn.hpp) -------------------------------------------------
/// The CV OUT sources of CHANT's own, after LFO (the vibrato's), ENERGY and
/// MORPH (a phrase change gliding in): the root of the chord followed (V/oct,
/// C4 = 0 V), where the phrase is (0..10 V over a pass), the derived bass
/// (V/oct), the density of the phrase that plays (the steps that start a note).
enum CvNaturalId { CVN_ROOT, CVN_POS, CVN_BASS, CVN_DENS, CVN_FLOW, CVN_FLOWGATE, CVN_COUNT };
constexpr core::CvNatural kCvNaturals[CVN_COUNT] = {
	{"@ROOT", "ROOT", core::CV_PITCH},
	{"@POS", "PHRASE", core::CV_UNI},
	{"@BASS", "BASS", core::CV_PITCH},
	{"@DENS", "DENS NOW", core::CV_UNI},
	{"@FLOW", "FLOW", core::CV_UNI},          // (chant2) the draw of FLOW's last note, a gate at each one
	{"@FLOWGATE", "FLOWGATE", core::CV_UNI},
};
/// What a MOD jack can aim at: every setting the tabs show (the Rack params,
/// once each: + STYLE repeats the first page), by the key of the locks and the
/// scenes ("density"); the ref is the param id. The phrase's own settings of
/// the tabs (Length, Division, Seed, Rotate, Follow, the ornament of a step)
/// are the phrase, not settings it plays with: no target. Built once.
/// What encoder `enc` of flat page `page` turns, as a target of the jacks and
/// a cell of the editor of the panel: a Rack param (its key, its label, its id
/// as the ref); false = no param there (a setting of the phrase, or nothing).
inline bool describeControl(int page, int enc, int, core::ModTarget& m) {
	if (page < 1 || page > kDevPages || enc < 0 || enc >= push::kEncoders)
		return false;
	int id = kTabPages[page - 1].control[enc].param;
	if (id < 0 || id >= kParams)
		return false;
	const ParamSpec& s = kSpec[id];
	m.set(kParamKeys[id], "", s.label, id, s.min, s.max, s.snap);
	return true;
}
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1, describeControl);
		t.setNaturals(kCvNaturals, CVN_COUNT, true);
		return &t;
	}();
	return *table;
}

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") -------------------
/// A setting of the phrase that is no param (X_LENGTH...) as a cell of the
/// editor: its ref is its id (512..517), its range the one the Push turns.
inline bool describeExtra(int id, core::EditCell& c) {
	switch (id) {
		case X_LENGTH:
			c.t.set("X_LENGTH", "", "Length", id, 1.f, static_cast<float>(kMaxSteps), true);
			c.def = 16.f;
			c.turned = true;  // 64 positions: turned, not listed
			return true;
		case X_DIV:
			c.t.set("X_DIV", "", "Divisn", id, 0.f, static_cast<float>(kDivisions - 1), true);
			c.def = static_cast<float>(kDefaultDiv);
			return true;
		case X_SEED:
			// Ten thousand seeds: a sweep, not steps (the value is rounded).
			c.t.set("X_SEED", "", "Seed", id, 0.f, 9999.f, false);
			return true;
		case X_ROTATE:
			// A turn rotates by a step (the value always shows 0).
			c.t.set("X_ROTATE", "", "Rotate", id, -1.f, 1.f, true);
			c.def = 0.f;
			c.turned = true;
			return true;
		case X_FOLLOW:
			c.t.set("X_FOLLOW", "", "Follow", id, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		case X_STEP_ORN:
			c.t.set("X_STEP_ORN", "", "StepOrn", id, 0.f, static_cast<float>(OrnCount - 1), true);
			c.def = 0.f;
			return true;
		case X_VOWEL:  // (SONS2 voix)
			c.t.set("X_VOWEL", "", "Vowel", id, 0.f, static_cast<float>(kVowels - 1), true);
			c.def = 0.f;
			return true;
		case X_SING:
			c.t.set("X_SING", "", "Sing", id, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		case X_AUTOSTORE:
			// AUTO STORE (2026-10-27): the key RACINE gives it.
			c.t.set("SCENE_AUTOSTORE", "", "AutoStor", id, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		case X_CTRSIDE:
			c.t.set("X_CTRSIDE", "", "CtrSide", id, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		case X_MUTKIND:
			c.t.set("X_MUTKIND", "", "Mut Kind", id, 0.f, static_cast<float>(MutKinds - 1), true);
			c.def = 0.f;
			return true;
		case X_KEEP:  // (r1)
			c.t.set("X_KEEP", "", "Keep", id, 0.f, static_cast<float>(KP_COUNT - 1), true);
			c.def = 0.f;
			return true;
		// (2026-11-04) PAS 2/3 CLIP: PAGE, REST / TIE (a click = one, in step record), OCT.
		case X_CLIPPAGE:
			c.t.set("CLIP_PAGE", "", "PAGE", id, 1.f, static_cast<float>(core::pagesOf(kMaxSteps)), true);
			c.def = 1.f;
			return true;
		case X_REST:
		case X_TIE:
			c.t.set(id == X_REST ? "CLIP_REST" : "CLIP_TIE", "", id == X_REST ? "REST" : "TIE", id, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		case X_OCT:
			c.t.set("CLIP_OCT", "", "OCT", id, -3.f, 3.f, true);
			c.def = 0.f;
			return true;
		// (2026-11-04) PAS 4/4 CHAIN: Next (0 = none, 1..8; the app: 1..kSlots, a phrase it has), Times (passes).
		case X_CHNEXT:
#ifdef PUSHRACK_APP
			c.t.set("CHAIN_NEXT", "", "Next", id, 0.f, static_cast<float>(kSlots), true);
#else
			c.t.set("CHAIN_NEXT", "", "Next", id, 0.f, 8.f, true);
#endif
			c.def = 0.f;
			return true;
		case X_CHTIMES:
			c.t.set("CHAIN_TIMES", "", "Times", id, 1.f, static_cast<float>(core::kChainPassesMax), true);
			c.def = 1.f;
			return true;
		// (2026-11-12) LINK: TARGET (0 = next door, n = an instrument of the rack), FROM.
		case X_TARGET:
			c.t.set("LINK_TARGET", "", "Plays", id, 0.f, static_cast<float>(kTargetsMax), true);
			c.def = 0.f;
			c.help = "Which machine plays CHANT's notes: one alone, or the two beside it";
			return true;  // a list: the machines of the rack by name (facades/ChantFacade.hpp)
		case X_FROM:
			c.t.set("LINK_FROM", "", "From", id, 0.f, static_cast<float>(FROM_COUNT - 1), true);
			c.def = static_cast<float>(FROM_AUTO);
			return true;
		case X_TWINLAYER:  // (ultime)
			c.t.set("LINK_TWIN", "", "Twin", id, 0.f, 2.f, true);
			c.def = 0.f;
			return true;
		// (2026-12-10) + STYLE 2/2 AUTO.
		case X_AUTOEVERY:
			c.t.set("AUTO_EVERY", "", "Every", id, 0.f, static_cast<float>(kAutoEverySteps - 1), true);
			c.def = 0.f;
			return true;
		case X_AUTOCHANCE:
			c.t.set("AUTO_CHANCE", "", "Chance", id, 0.f, 1.f, false);
			c.def = 1.f;
			return true;
		case X_AUTOMODE:
			c.t.set("AUTO_MODE", "", "Mode", id, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		case X_TRIGMODE:
			c.t.set("AUTO_TRIG", "", "Trig", id, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		case X_LEASH:  // (2026-12-10) the leash of DRIFT
			c.t.set("DRIFT_LEASH", "", "Leash", id, 0.f, static_cast<float>(core::kLeashSteps - 1), true);
			c.def = 0.f;
			return true;
		case X_HOMEEVERY:
			c.t.set("HOME_EVERY", "", "Home", id, 0.f, static_cast<float>(core::kHomeEverySteps - 1), true);
			c.def = 0.f;
			return true;
		case X_MASTER:  // (corr surface, B6)
			c.t.set("MASTER", "", core::words::kMaster, id, 0.f, 1.f, false);
			c.def = 1.f;
			return true;
		case X_CHAOS:  // (lot1512 liste)
			c.t.set("CHAOS", "", "Chaos", id, 0.f, 1.f, false);
			c.def = 0.f;
			return true;
		// (chant2) + STYLE GEN and KEEP
		case X_LIBERTY:
			c.t.set("GEN_LIBERTY", "", "Freedom", id, 0.f, 1.f, false);
			c.def = 0.f;
			return true;
		case X_HISTORY:
			c.t.set("GEN_HISTORY", "", "History", id, 0.f, static_cast<float>(kGenHistory), true);
			c.def = 0.f;
			c.turned = true;
			return true;
		default:
			if (id >= X_GEN && id < X_GEN + kGenKnobs) {
				char key[16];
				std::snprintf(key, sizeof(key), "GEN_%s", kGenKnobNames[id - X_GEN]);
				c.t.set(key, "", kGenKnobNames[id - X_GEN], id, -100.f, 100.f, false);
				c.def = 0.f;
				return true;
			}
			if (id >= X_KEEPRHYTHM && id < X_HISTORY) {
				static const char* const kKeys[2 + kGenKeeps] = {"KEEP_RHYTHM", "KEEP_NOTES", "KEEP_HOOK", "KEEP_FORM", "KEEP_ENDING"};
				c.t.set(kKeys[id - X_KEEPRHYTHM], "", kKeys[id - X_KEEPRHYTHM] + 5, id, 0.f, 1.f, true);
				c.def = 0.f;
				return true;
			}
			return false;
	}
}
/// The cells of the editor: every page of the eight tabs, from the same
/// description as the jacks (describeControl), the settings of the phrase that
/// are no param (describeExtra), CV IN / CV OUT drawn by Core, the vibrato (MOD).
inline void editorBuild(core::EditorTable& t) {
	t.build(kTabs, 1, [](int page, int enc, int el, core::EditCell& c) {
		if (describeControl(page, enc, el, c.t)) {
			c.def = kSpec[c.t.ref].def;
			// (ultime) The name the Push writes on this page (+ STYLE: "Mutate" for Variation).
			std::snprintf(c.t.name, sizeof(c.t.name), "%s", kTabPages[page - 1].control[enc].name);
			return true;
		}
		if (page < 1 || page > kDevPages || enc < 0 || enc >= push::kEncoders)
			return false;
		if (!describeExtra(kTabPages[page - 1].control[enc].param, c))
			return false;
		// The name the Push writes on this page (PAS 2/3 CLIP: "LEN").
		std::snprintf(c.t.name, sizeof(c.t.name), "%s", kTabPages[page - 1].control[enc].name);
		return true;
	});
	t.setPage(DP_CVIN, core::EP_CVIN, "MOD:CV IN");
	t.setPage(DP_CVOUT, core::EP_CVOUT, "MOD:CV OUT");
	t.setPage(DP_STEP, core::EP_EMPTY, "SEQ:STEP");  // per step: the panel's own note editor
	t.addView(core::EV_LFO, DP_MOD, 0, "VIBRATO", P_VIB_RATE, -1, P_EXPR_DEPTH);
	t.linkMods(modTable());
}
/// The buttons of the panel's editor (core::EditorLink::act): what the Push
/// does on CHANT by a button or a pad, and no encoder turns. Their state is
/// published (EditorLink::action) for the panel to light them.
enum PanelAction {
	PA_LATCH,       // Latch: the notes held stay (Instrument::latchToggle)
	PA_NEW,         // New: MUTATE (2026-10-27; an empty phrase: GEN)
	PA_DOUBLE,      // Double
	PA_QUANTIZE,    // Quantize
	PA_PHRASE,      // Browse: factory phrase `arg` into the scene that plays
	PA_USER_SAVE,   // User: save (the module does it: Core::userSaveAsked)
	PA_MUTE_MEL,    // Track, row 1: mute the melody, the counter-melody, the bass
	PA_MUTE_CTR,
	PA_MUTE_BASS,
	PA_SOLO_MEL,    // Track, row 2: solo
	PA_SOLO_CTR,
	PA_SOLO_BASS,
	PA_CONTINUE,    // + STYLE, row 5: CONTINUE, KEEP, AGAIN, (NEW = PA_NEW), COUNTER, FIT, PRESS, ORNAMENT
	PA_KEEP,
	PA_AGAIN,
	PA_COUNTER,
	PA_FIT,
	PA_PRESS,
	PA_ORNAMENT,
	PA_CHAIN,       // + STYLE, row 7: phrase `arg` in / out of the chain
	PA_GEN,         // Shift + New, + STYLE row 5 pad 4: GEN, a whole new phrase in the style (2026-10-27)
	PA_ANCHOR,      // Delete + New: MUTATE back to the anchor (2026-11-03)
	PA_MUT_KIND,    // Shift + New + pad `arg` of row 2: a MUTATE of one kind (kMutPads)
	PA_GEN_STYLE,   // Shift + New + pad `arg` of the bottom row: GEN in style `arg`
	PA_PLAYS,       // (souris) who CHANT plays: PLAYS_BESIDE, PLAYS_NOBODY, or one machine alone (playsKey of its id)
	PA_PLAYS_ON,    // (souris) the machine `arg` (playsKey) next door or in the rack plays CHANT's notes too, when CHANT can
	PA_PLAYS_OFF,   // (souris) the machine `arg` plays them no more
	PA_PART_OFF,    // (app) + 0..2: the machine `arg` plays the melody, the counter-melody, the bass no more (Cast)
	PA_PART_ON = PA_PART_OFF + 3,  // + 0..2: it plays it
	PA_COUNT = PA_PART_ON + 3
};
/// (app) WHO PLAYS IT: the machines of the session CHANT writes its notes to, each with the parts it gets (1 the melody, 2 the
/// counter-melody, 4 the bass), instead of the two beside it or the one of TARGET. Those, chosen again, win: it is off then.
struct Cast {
	static constexpr int kMax = 12;
	static constexpr uint8_t kFresh = 255;  // `sides`, `target` not read yet (a patch just loaded)
	int64_t id[kMax] = {};
	int64_t target = -1;
	uint8_t what[kMax] = {};
	uint8_t sides = 0;  // Synth < and Synth > when it was made: 1 (left) + 2 (right)
	int8_t n = 0;
	bool on = false;
	int find(int64_t m) const {
		for (int i = 0; i < n; i++)
			if (id[i] == m)
				return i;
		return -1;
	}
	bool add(int64_t m, int w) {
		if (n >= kMax)
			return false;
		id[n] = m;
		what[n++] = static_cast<uint8_t>(w);
		return true;
	}
	void drop(int i) {
		for (int k = i + 1; k < n; k++) {
			id[k - 1] = id[k];
			what[k - 1] = what[k];
		}
		n--;
	}
	/// In words, what a machine that gets the parts `w` plays.
	static const char* words(int w) {
		static const char* const k[8] = {"", "the melody", "the counter-melody", "the melody and its counter-melody", "the bass line", "the melody and the bass line",
		                                 "the counter-melody and the bass line", "the melody, its counter-melody and the bass line"};
		return k[w & 7];
	}
};

/// (souris) A machine as the argument of a button: 31 bits of its id (the list may have
/// moved between the click and the audio thread, the machine has not).
constexpr int PLAYS_BESIDE = -1, PLAYS_NOBODY = -2;
inline int playsKey(int64_t id) { return static_cast<int>(id & 0x7FFFFFFF); }

// --- the palette -----------------------------------------------------------------------
// Dawn gold for the chord, birdsong blue for the scale, pink for the second voice.
using push::PushColor;
constexpr PushColor kChordRoot = PushColor::Amber;
constexpr PushColor kChordTone = PushColor::Yellow;
constexpr PushColor kTonic = PushColor::Sky;
constexpr PushColor kScale = PushColor::SkyDim;
constexpr PushColor kOutside = PushColor::DarkGrey;
constexpr PushColor kNow = PushColor::White;
constexpr PushColor kCounterHue = PushColor::Pink;
constexpr PushColor kStepHue = PushColor::Amber;  // the steps of Clip, CHANT's colour
constexpr PushColor kBassHue = PushColor::Lime;
constexpr PushColor kPartHue[3] = {PushColor::Amber, PushColor::Pink, PushColor::Lime};
inline PushColor guideColor(Role r) {
	switch (r) {
		case RoleChordRoot: return kChordRoot;
		case RoleChord: return kChordTone;
		case RoleTonic: return kTonic;
		case RoleScale: return kScale;
		default: return kOutside;
	}
}

enum Mode : uint8_t { ModePlay, ModeEdit, ModeConsole };
constexpr const char* kModeNames[3] = {"NOTE", "CLIP", "TRACK"};
// TNew is GEN (Shift + New, 2026-10-27: a whole new phrase in the style);
// TMutate, added last, is MUTATE (New: VARY as strong as Variation).
// TAnchor (2026-11-03): Delete + New, MUTATE back to the anchor.
enum Transform : uint8_t { TVary, TAnswer, TSeqUp, TInvert, TRetro, TRhythm, TThin, TFill, TSeqDown, TContinue, TAgain, TNew, TMutate, TAnchor, THistory, TCount };
constexpr const char* kTransformNames[TCount] = {"VARY", "ANSWER", "SEQ +", "INVERT", "RETRO", "RHYTHM", "THIN", "FILL", "SEQ -", "CONTINUE", "AGAIN", "GEN", "MUTATE", "ANCHOR", "HISTORY"};
/// The row 5 of + STYLE (its fourth pad was NEW, GEN since 2026-10-27).
constexpr const char* kStyleActions[8] = {"CONTINUE", "KEEP", "AGAIN", "GEN", "COUNTER", "FIT", "PRESS", "ORNAMENT"};
/// Rack transitions (the charter): what Core will tell every machine.
enum TransitionKind : int { TransNone, TransBuild, TransCut, TransBreakdown, TransFade };
/// The velocity of a soft step (Shift + step), as on every machine.
constexpr int kSoftVelocity = 40;
/// A step held this long is being looked at, not toggled.
constexpr double kStepHoldSeconds = 0.3;
/// A note turned on an encoder is heard this long while the clock is stopped.
constexpr float kPreviewSeconds = 0.25f;

// --- one voice, at the audio rate --------------------------------------------------------

struct Line {
	float target = 0.f, pitch = 0.f;  // semitones
	bool gate = false, want = false;
	float gap = 0.f;                  // seconds of gate low before it rises again
	float vel = 0.f;                  // 0..1
	float glide = 0.f;                // seconds, the glide of a tied note
	int orn = OrnNone;
	float ornT = 0.f, ornSpeed = 0.5f;
	int up = 2, down = -2;            // semitones to the neighbours in the scale
	uint16_t serial = 0;              // a number a note (core::NoteFrame::serial)
	bool slid = false;                // the note that sounds came tied (it glides)
	static constexpr float kRetrig = 0.002f;

	void on(int semis, float v, bool legato, float glideTime, int ornament, int upSemis, int downSemis, float speed) {
		target = static_cast<float>(semis);
		vel = v;
		bool tie = legato && (gate || want);
		glide = tie ? glideTime : 0.f;
		if (glide <= 0.f)
			pitch = target;
		if (gate && !tie) {
			gate = false;
			gap = kRetrig;
		}
		else if (!gate)
			gap = 0.f;
		want = true;
		orn = ornament;
		ornT = 0.f;
		up = upSemis;
		down = downSemis;
		ornSpeed = speed;
		serial = static_cast<uint16_t>(serial + 1 == 0 ? 1 : serial + 1);
		slid = tie;
	}
	void off() {
		want = false;
		gate = false;
		gap = 0.f;
	}
	void advance(float dt) {
		if (want && !gate) {
			gap -= dt;
			if (gap <= 0.f)
				gate = true;
		}
		if (glide > 0.f)
			pitch += (target - pitch) * (dt / glide < 1.f ? dt / glide : 1.f);
		else
			pitch = target;
		ornT += dt;
	}
	/// Where the ornament puts the note right now, in semitones.
	float ornament() const {
		float slow = 1.f - ornSpeed;
		switch (orn) {
			case OrnGrace: return ornT < 0.02f + 0.06f * slow ? static_cast<float>(down) : 0.f;
			case OrnMordent: {
				float t = 0.025f + 0.06f * slow;
				return ornT >= t && ornT < 2.f * t ? static_cast<float>(up) : 0.f;
			}
			case OrnTrill: {
				float t = 0.03f + 0.08f * slow;
				return static_cast<int>(ornT / t) % 2 == 1 ? static_cast<float>(up) : 0.f;
			}
			case OrnScoop: {
				float t = 0.05f + 0.2f * slow;
				return ornT < t ? static_cast<float>(down) * (1.f - ornT / t) : 0.f;
			}
			default: return 0.f;
		}
	}
};

/// What the module tells the core when it calls it.
struct World {
	Key key;
	Harmony harm;
	bool running = false;
	int64_t tick = 0;
	int fixedBars = 0;              // Fixed Length (PlayWrite)
	bool takeFree = false;          // (lot 1212, longueurs) Fixed Length + Record: a take ends on the press
	int sideVoices[2] = {0, 0};     // what the synth on the left / right takes (0 = none, 1 = mono)
	const char* sideName[2] = {nullptr, nullptr};
	int sideState[2] = {0, 0};      // core::NoteLink::State
	bool sideRefused[2] = {false, false};
	bool sideBass[2] = {false, false};  // a bass machine (it gets the derived bass)
	int64_t sideId[2] = {-1, -1};   // (souris) the module id of the synth on the left / right, -1 = none
	// (2026-11-03) The synth whose tabs FILTRE, AMPLI, FX CHANT shows (core/Twin.hpp):
	// what it publishes (a copy the module keeps), its module id; nullptr = none.
	const core::TwinMap* twin = nullptr;
	int64_t twinId = -1;
	int twinSide = -1;  // 0 left, 1 right
	// (2026-11-12) Core's swing (0..1, machine::Context::swing): the off-beat
	// sixteenths of CHANT's grid late as the other machines' (swingDelay()).
	float swing = 0.f;
	// (2026-11-12) LINK: a TARGET is chosen and is not in the rack now.
	bool targetGone = false;
};

/// (2026-11-12) How many ticks Core's swing puts an off-beat sixteenth late:
/// the law of every machine (machine::stepStarts), read from it so that CHANT
/// follows it whatever it becomes. 0 at swing 0 (a patch without swing plays
/// as before).
inline int swingDelay(float swing) {
	if (!(swing > 0.f))
		return 0;
	int64_t s16 = 0;
	for (int d = 0; d < machine::kTicksPerStep; d++)
		if (machine::stepStarts(machine::kTicksPerStep + d, swing, s16))
			return d;
	return 0;
}

/// An edit asked by the panel (the mouse, the UI thread): Core takes it on the
/// audio thread (Core::takePanelEdits), the Push's gesture, with its Undo. The
/// steps are those of the phrase that plays (Clip's).
enum PanelOp : uint8_t {
	PO_WRITE,      // click on an empty step: the pen's note (velocity 100)
	PO_ERASE,      // click on a note (let go there): erased
	PO_SOFT,       // Shift + click: a soft note (40), or back to 100
	PO_LAST,       // Alt + click: the last step (the length)
	PO_TIE_TO,     // a note dragged to a step further (step held + a step further): it lasts up to step `a`
	PO_PITCH,      // the wheel: `a` places in the keyboard's layout (b = 1: octaves); an empty step = the pen's note
	PO_NOTE,       // degree `a` of the key, alteration `b` (semitones)
	PO_VEL,        // velocity `a` (1..127)
	PO_ACCENT,     // accent on (127) / off (100), as Accent with a step held
	PO_PROB,       // probability `a` (0..100)
	PO_COND,       // condition `a` (Cond)
	PO_RATCH,      // ratchet `a` (1..4)
	PO_MICRO,      // micro-timing `a` twenty-fourths of a step (EARLY -, LATE +)
	PO_LENGTH,     // the note lasts `a` steps
	PO_SLIDE,      // slide on / off
	PO_ORN,        // the ornament of the step (Ornament, 0 = none)
	PO_CLEAR,      // Delete + step: the note there, or the one whose tail covers it
	PO_COPY,       // Duplicate + step `a` + this step: copied here
	PO_LOCK_SET,   // the lock of setting `a`, `b` thousandths of its range
	PO_LOCK_OFF,   // the lock of setting `a` off (-1: all of them)
	PO_PAGE,       // page `a` of Clip on the Push (the follow off)
	PO_ROW,        // the row of Clip, no step held: tool `a` (PAGE < > LEN - + REST TIE OCT - +), b = Shift; step >= 0: the cursor there first
	PO_TRANSFORM,  // the row of Note: transform `a` (Transform: VARY .. FILL, SEQ -), on the bar; step >= 0: on the notes that start in steps step..b only
	PO_ACTION,     // + STYLE row 5: CONTINUE, KEEP, AGAIN, GEN (`a` = 0..3)
	PO_QUANTIZE,   // Quantize
	PO_DOUBLE,     // Double
	PO_UNDO,       // Undo (`a` = 1: Shift + Undo, redo)
	PO_SCENE,      // scene `a`, `b` = SceneOp
	PO_CHAIN,      // + STYLE row 7: phrase `a` in / out of the chain
	PO_PHRASE,     // PAS: X_LENGTH, X_DIV, X_ROTATE or X_FOLLOW (`a`) to `b`
	PO_PEN,        // the pen: degree `a`, alteration `b`
	PO_GRID,       // Quantize held + scene button `a`: the grid of Quantize (a second press of the same: record free)
};
/// What a scene button does (PO_SCENE): tap, Shift + tap, held, Delete +, Duplicate +.
// (2026-11-04) SO_CHAIN: scene `a` chains to scene `step` (the same again: off; -1 none).
enum SceneOp : uint8_t { SO_NEXT, SO_NOW, SO_STORE, SO_CLEAR, SO_COPY, SO_CHAIN, SO_HOLD };  // SO_HOLD: not over another filled scene
struct PanelEdit {
	uint8_t op = PO_WRITE;
	int8_t step = -1;
	int16_t a = 0, b = 0;
};

#ifdef PUSHRACK_APP
/// (app) What its page draws over the phrase: on each step, the last time it went by, the chord followed (its notes, a bit each;
/// 0 = none), the second voice and the bass, FLOW's notes on its own steps. Semitones from C4, kSilent = nothing sounded.
struct AppHeard {
	static constexpr int16_t kSilent = -1000;
	uint16_t chord[kMaxSteps] = {};
	int8_t root[kMaxSteps] = {};
	int16_t ctr[kMaxSteps], bass[kMaxSteps], flow[kMaxSteps];
	uint8_t struck[kMaxSteps] = {};  // a new note there: 1 the second voice, 2 the bass
	int slot = -1, at = -1, flowAt = -1;
	int ctrSerial = -1, bassSerial = -1;
	AppHeard() {
		for (int s = 0; s < kMaxSteps; s++)
			ctr[s] = bass[s] = flow[s] = kSilent;
	}
};
#endif

/// What the panel draws (copied at each redraw, read by the UI thread).
struct View {
#ifdef PUSHRACK_APP
	AppHeard heard;
	int heardFrom = 0, flowSteps = 0;  // the pitch a step written on the tonic plays; FLOW's steps, 0 = off
#endif
	Phrase ph;
	int slot = 0, playStep = -1, mode = 0;
	// The sequencer of the panel (2026-10-26): the page of Clip on the Push,
	// its cursor, the step held there, the pen, each note's pitch (semitones,
	// C4 = 0, as it plays: transposition and octave, its locks too), the key.
	int page = 0, cursor = 0, heldStep = -1, gridIndex = 4, octaveShift = 0;
	bool follow = true, running = false, proposing = false, stepRec = false, chromatic = false;
	int pending = -1;  // the transform waiting for the bar (Transform), -1 = none
	Note pen;
	int penPitch = 0;
	int notePitch[kMaxNotes] = {};
	Key key;
	int transpose = 0, octave = 0;
	bool recQuant = false;
	char names[kSlots][10] = {};  // the scenes' names
	bool playing = false;
	int ctrDegree[kMaxSteps];  // the counter-melody heard on each step, in degrees (-128 = none)
	uint16_t chordMask = 0, scaleMask = 0;
	int rootPc = 0, keyRoot = 0;
	char chord[12] = {};
	char last[12] = {};
	uint32_t used = 0, chain = 0;  // (patterns32) the 32 scenes
	int queued = -1;
	float energy = 0.f;
	int melPitch = -1000, ctrPitch = -1000;
	View() {
		for (int& d : ctrDegree)
			d = -128;
	}
};

// (lot 0812D repliques) Which synths take the derived bass (BASS on), by the
// model's slug: 3 = RACINE (as before), 2 = the Taurus (a pedal bass), 1 = a
// mono replica that makes a bass (Minimoog, SH-101, Pro-One, Mono/Poly, Wasp,
// MS-20), 0 = the melody only.
inline int bassRankOfSlug(const std::string& slug) {
	if (slug == "Racine")
		return 3;
	if (slug == "Taurus")
		return 2;
	static const char* const kMono[] = {"Mini", "SH101", "ProOne", "MonoPoly", "Wasp", "MS20"};
	for (const char* s : kMono)
		if (slug == s)
			return 1;
	return 0;
}
/// The sides that take the bass, from their ranks (0 = none there). RACINE on
/// both: both, as before. Else, with two that could, only the higher takes it
/// (the other one plays the melody); two of the same rank: the right one (the
/// melody stays on the left, where it goes first).
inline void bassSides(const int rank[2], bool out[2]) {
	out[0] = rank[0] > 0;
	out[1] = rank[1] > 0;
	if (out[0] && out[1] && !(rank[0] == 3 && rank[1] == 3)) {
		if (rank[0] > rank[1])
			out[1] = false;
		else
			out[0] = false;
	}
}

// --- the instrument ----------------------------------------------------------------------

struct Core {
	float p[kParams];
	Phrase slot[kSlots];
	int cur = 0;
	bool playOn = true;
	int queued = -1;
	bool queuedNow = false;
	int64_t origin = 0;       // the tick a pass of the phrase that plays started on (or would have)
	int64_t lastTick = -1;
	// RATE: CHANT's own time (core/Rate.hpp).
	core::RateClock rateClock;
	int8_t slotRate[kSlots];  // (patterns32) -1 x 32 (the constructor); the RATE a phrase was stored with, -1 = none
	int64_t coreNow = 0;      // Core's tick (the transitions count Core's bars)
	float bpm = 120.f;        // Core's tempo (the module sets it)
	uint32_t seed = 0x2F6B1u;
	Mode mode = ModePlay;
	uint32_t chain = 0;       // bit n: phrase n is in the chain ((patterns32) 32 bits)
	// (2026-11-04) The chain of the scenes (core/SceneChain.hpp, RACINE's
	// gesture): scene held + another = the first chains to the second after its
	// passes (a pass = one round of its phrase, loopTicks()). The machine's (in
	// the patch, "sceneChain", and the Undo), not in the scenes nor the bank.
	// A scene that chains so plays its own way; the others follow `chain`.
	core::SceneChain<kSlots> sceneChain;
	World w;

	// The scenes: a phrase and the settings it plays with (scene = the whole
	// state of the machine). `sceneHas`: settings stored (a patch from before
	// keeps its notes only).
	bool sceneHas[kSlots] = {};
	float sceneP[kSlots][kParams];
	char slotName[kSlots][10] = {};
	// AUTO STORE (2026-10-27, as on RACINE): a scene left keeps what it played
	// (keepLeaving). On for a new CHANT; a patch saved before it loads with it
	// off ("autoStore" absent), so it plays as it was saved.
	bool autoStore = true;
	float master = 1.f;  // (corr surface, B6) X_MASTER: every velocity sent times it
	// MUTATE, anchored (2026-11-03): the anchor of each scene (the phrase before
	// its first MUTATE, or as GEN wrote it), and the mark of what MUTATE (or the
	// way back) wrote last: a phrase that is no longer that (the player wrote,
	// loaded, pasted, transformed) is its own new anchor at the next MUTATE.
	Phrase anchor[kSlots];
	bool anchorHas[kSlots] = {};
	uint32_t anchorMark[kSlots] = {};
	/// The scene `s` has an anchor that still stands for what plays there.
	bool anchorStands(int s) const { return s >= 0 && s < kSlots && anchorHas[s] && anchorMark[s] == phraseHash(baseOf(s)); }
	/// The kind of MUTATE New does (+ STYLE, Mut Kind; ALL = as before).
	int mutKind = MutAll;
	uint32_t mutLast[8] = {};  // (lot 25) what the last eight MUTATE wrote (phraseHash; not in the patch)
	int mutAt = 0;
	bool mutatedLately(const Phrase& p) const {
		const uint32_t h = phraseHash(p);
		for (uint32_t x : mutLast)
			if (x == h)
				return true;
		return false;
	}
	int keepPart = KP_OFF;  // (r1) + STYLE Keep
	// (chant2) + STYLE GEN and KEEP, the machine's: in the patch, like Keep not in the Undo nor the scenes.
	GenSet genSet;
	char genForm[5] = {};      // the letters of the last GEN (KEEP FORM)
	bool libertyTurned = false;  // LIBERTE turned on the GEN page: the Instrument takes it (askLiberty)
	TuneMemory lately;         // the openings of the last GENs: one drawn too near is drawn again
	/// What GEN and MUTATE wrote, one after the other (and the phrase of the hand they replaced), with the settings of
	/// that moment: History (KEEP, encoder 8). Not in the patch.
	struct GenTake {
		Phrase ph;
		GenSet set;
		char form[5];
		char label[24];
	};
	GenTake takes[kGenHistory];
	int takesAt = 0, takesHeld = 0, takeShown = -1;  // the next place, how many, the one shown (0 = the oldest)
	int xTake = -1;                                  // THistory: the one asked
	GenSet takeSet;                                  // its settings, while its phrase waits for the bar
	char takeForm[sizeof(genForm)] = {};
	GenTake& take(int i) { return takes[(takesAt - takesHeld + i + 2 * kGenHistory) % kGenHistory]; }
	void takeKeep(const Phrase& ph, const char* label) {
		GenTake& t = takes[takesAt];
		t.ph = ph;
		t.set = genSet;
		std::memcpy(t.form, genForm, sizeof(genForm));
		std::snprintf(t.label, sizeof(t.label), "%s", label);
		takesAt = (takesAt + 1) % kGenHistory;
		takesHeld = takesHeld < kGenHistory ? takesHeld + 1 : kGenHistory;
		takeShown = takesHeld - 1;
	}
	/// The phrase that plays, when History has not got it (played, corrected, loaded): nothing of the hand is lost.
	void takeHand(const Phrase& ph) {
		if (!ph.has())
			return;
		for (int i = 0; i < takesHeld; i++)
			if (take(i).ph == ph)
				return;
		takeKeep(ph, "BEFORE");
	}
	void turnHistory(int delta) {
		takeHand(base());
		if (!takesHeld) {
			sayf("HISTORY: empty (Shift + New = GEN)");
			return;
		}
		int at = (takeShown < 0 ? takesHeld - 1 : takeShown) + delta;
		at = at < 0 ? 0 : (at >= takesHeld ? takesHeld - 1 : at);
		if (at == takeShown && take(at).ph == base())
			return;
		takeShown = at;
		xTake = at;
		transform(THistory);
		xTake = -1;
	}
	bool genPageId(int id) const { return id >= X_GEN && id < X_CHANT2_END; }
	// (chant2) FLOW. The loops: each scene has its own, one of FLOW's and one drawn from its phrase.
	Flow flow;
	FlowLoop flowLoop[kSlots][2];
	uint32_t flowStamp = 0;  // one more at each GEN / MUTATE of a loop by the hand: their Undo brings the loop back
	int64_t flowGateOff = -1;
	int flowMode() const { return playedi(P_FLOW); }
	bool flows() const { return flowMode() != FLOW_OFF; }
	/// FLOW from the phrase written (its loop follows it), or on its own (PHRASE with no phrase too).
	bool flowOwn() const { return flowMode() == FLOW_ON || (flows() && !slot[cur].has()); }
	/// CHANT has something to play: a phrase, or FLOW.
	bool sounds() const { return slot[cur].has() || flows(); }
	FlowSet flowSet() const {
		FlowSet f;
		f.mode = flowMode();
		f.lock = played(P_FLOW_LOCK);
		f.steps = playedi(P_FLOW_STEPS);
		f.fill = played(P_FLOW_FILL);
		if (fillHeld || rackFill)  // FILL held: more notes
			f.fill = f.fill + 0.35f > 1.f ? 1.f : f.fill + 0.35f;
		f.spread = played(P_FLOW_SPREAD);
		f.bias = played(P_FLOW_BIAS);
		f.chord = played(P_FLOW_CHORD);
		f.jump = played(P_FLOW_JUMP);
		return f;
	}
	FlowLoop& flowNow() { return flowLoop[cur][flowOwn() ? 0 : 1]; }
	/// The step `n` of the clock comes: the loop goes on.
	void flowStep(int64_t n) {
		const bool own = flowOwn();
		FlowLoop& L = flowNow();
		const Phrase& ph = slot[cur];
		if (!L.seed)
			L.seed = hash(seed ^ 0xF10Au, static_cast<uint32_t>(cur * 2 + (own ? 0 : 1))) | 1u;
		const int64_t phase = own ? 0 : flowDiv(origin, ph.stepTicks());
		const FlowSet f = flowSet();
		flow.prepare(w.key, playedi(P_STYLE), L.seed, ph.div % kDivisions, genSet);
		const uint32_t mark = own ? 0 : phraseHash(ph);
		if (!L.has || L.mark != mark) {  // a new loop; PHRASE: the phrase has changed
			flow.lay(L, own ? nullptr : &ph, phase, n, f);
			L.mark = mark;
		}
		flow.next(L, own ? nullptr : &ph, phase, n, f, w.harm);
	}
	/// A tick of FLOW: its step, on the bars of the clock, and the one before when it is late (swing, Feel).
	template <typename K>
	void flowTick(int64_t t, K&& keepNote) {
		const int st = kDivTicks[slot[cur].div % kDivisions];
		const int64_t n = flowDiv(t, st);
		if (n != flow.at)
			flowStep(n);
		const Phrase& ph = flow.ph;
		const int L = ph.loopTicks(), steps = playedi(P_FLOW_STEPS);
		const int pos = flowMod(t, L);
		const int feel = static_cast<int>(std::lround(played(P_FEEL) * static_cast<float>(st) * 0.5f)), sw = swingDelay(w.swing);
		const bool e8 = w.swing > 0.f && core::swingEighths();
		for (int back = 1; back >= 0; back--) {
			const int64_t m = n - back;
			const int i = ph.find(flowMod(m, flow.ring()));
			if (i < 0)
				continue;
			const Note& x = ph.n[i];
			const int grid = x.start * st, r = x.ratch > 1 ? x.ratch : 1;
			int swung = sw > 0 && grid % (2 * machine::kTicksPerStep) == machine::kTicksPerStep ? sw : 0;
			if (e8)
				swung = grid % machine::kTicksPerStep == 0 ? core::swingTicks(grid / machine::kTicksPerStep, w.swing, true) : 0;
			const int late = swingMax && swung > 0 ? std::max(static_cast<int>(x.micro), swung) : x.micro + swung;
			for (int k = 0; k < r; k++) {
				if ((grid + late + (x.start % 2 == 1 ? feel : 0) + k * st / r) % L != pos || !keepNote(m))
					continue;
				if (k == 0)
					flowGateOff = t + (st > 1 ? st / 2 : 1);
				playNote(ph, i, flowDiv(m, steps), t, static_cast<uint32_t>(flowMod(m, steps) - i), true, k);
			}
		}
	}
	/// GEN and MUTATE while FLOW plays on its own: its loop, the phrase as it is (`sd` 0 = a seed of its own).
	void flowNew(bool gen, uint32_t sd = 0, float amount = -1.f) {
		keep(gen ? "GEN FLOW" : "MUTATE FLOW");
		FlowLoop& L = flowLoop[cur][0];
		flowStamp++;
		const uint32_t next = sd ? hash(sd, 0xF1u) | 1u : nextSeed(L.seed ? L.seed : seed);
		if (gen || !L.has) {
			L.seed = next;
			L.has = false;
			sayf("FLOW: a new loop, %s", style(playedi(P_STYLE)).name);
			return;
		}
		flow.prepare(w.key, playedi(P_STYLE), L.seed, slot[cur].div % kDivisions, genSet);
		flow.shake(L, next, amount < 0.f ? 0.15f + 0.6f * played(P_VARIATION) : amount);
		sayf("FLOW: MUTATE");
	}
	/// What FLOW just played, into the phrase (Shift + Record, when no hand played): Undo gives the phrase back.
	void flowKeep() {
		Phrase out;
		if (!flow.kept(out, playedi(P_FLOW_STEPS))) {
			sayf("FLOW: nothing played yet");
			return;
		}
		genFinishNow();
		keep("FLOW kept");
		takeHand(slot[cur]);  // History has the one it replaces
		dropPending();
		proposing = morphing = false;
		slot[cur] = out;
		slotName[cur][0] = 0;
		origin = 0;  // it plays in its place, on the bar
		takeKeep(out, "FLOW");
		sayf("FLOW KEPT in %s: %d steps", session::sceneTag(cur), static_cast<int>(out.length));
	}
	/// + STYLE GEN and KEEP, an encoder: 5 % a detent (Shift 1 %), a stop on normal; heard at the next GEN.
	void turnGenPage(int id, int delta) {
		if (id < X_LIBERTY) {
			GenSet to = genSet;
			to.turn(id - X_GEN, delta, shift);
			setGen(to, id);
		}
		else if (id == X_LIBERTY)
			turnLiberty(genLiberty + 0.01f * static_cast<float>(delta));
		else if (id == X_HISTORY)
			turnHistory(delta);
		else
			setGenPage(id, delta > 0 ? 1.f : 0.f);
	}
	/// One entry of Undo a turn; nothing when it is at its end already.
	void setGen(const GenSet& to, int id) {
		if (to == genSet)
			return;
		keepGesture(8000 + id, id < X_LIBERTY ? kGenKnobNames[id - X_GEN] : kGenKeepNames[id - X_GENKEEP]);
		genSet = to;
	}
	static constexpr const char* kLibertyTurn = "FREEDOM";
	void turnLiberty(float v) {
		v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		if (v == genLiberty)
			return;
		keepGesture(8000 + X_LIBERTY, kLibertyTurn);
		setLiberty(v);
	}
	void setLiberty(float v) {
		genLiberty = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		libertyTurned = true;
	}
	void setGenPage(int id, float v) {
		if (id < X_LIBERTY) {
			GenSet to = genSet;
			to.set(id - X_GEN, static_cast<int>(std::lround(v)));
			setGen(to, id);
		}
		else if (id == X_LIBERTY)
			turnLiberty(v);
		else if (id == X_HISTORY) {
			const int to = static_cast<int>(std::lround(v)) - 1;
			if (to >= 0)
				turnHistory(to - (takeShown < 0 ? takesHeld - 1 : takeShown));
		}
		else if (id >= X_GENKEEP) {
			const int part = id - X_GENKEEP;
			GenSet to = genSet;
			to.setKeep(part, v > 0.5f);
			setGen(to, id);
			static const char* const kSaid[kGenKeeps] = {"the hook stays, the rest is new", "the form of the last GEN stays", "the last quarter stays"};
			sayf("KEEP %s: %s", kGenKeepNames[part], genSet.keeps(part) ? kSaid[part] : "off");
		}
		else {  // RHYTHM, NOTES: + STYLE 1's Keep, one or the other
			const int part = id == X_KEEPRHYTHM ? KP_RHYTHM : KP_NOTES;
			setKeepPart(v > 0.5f ? part : (keepPart == part ? static_cast<int>(KP_OFF) : keepPart));
		}
	}
	bool genPageValue(int id, float& lo, float& hi, float& v) const {
		if (!genPageId(id))
			return false;
		lo = 0.f;
		hi = 1.f;
		if (id < X_LIBERTY) {
			lo = -100.f;
			hi = 100.f;
			v = genSet.k[id - X_GEN];
		}
		else if (id == X_LIBERTY)
			v = genLiberty;
		else if (id == X_HISTORY) {
			hi = static_cast<float>(kGenHistory);
			v = static_cast<float>(takesHeld ? takeShown + 1 : 0);
		}
		else if (id >= X_GENKEEP)
			v = genSet.keeps(id - X_GENKEEP) ? 1.f : 0.f;
		else
			v = keepPart == (id == X_KEEPRHYTHM ? KP_RHYTHM : KP_NOTES) ? 1.f : 0.f;
		return true;
	}
	/// As the display writes it: "normal", "short 40"; LIBERTE as every machine; History "3/12".
	void genPageText(int id, char* out, size_t n) const {
		if (id < X_LIBERTY)
			genKnobText(id - X_GEN, genSet.k[id - X_GEN], out, n);
		else if (id == X_LIBERTY) {
			const int hand = core::libertyPercent(genLiberty), said = core::libertyPercent(core::libertyDose(genLiberty, playedi(P_STYLE) == kStyleFree));
			if (said != hand)
				std::snprintf(out, n, "%d>%d%%", hand, said);
			else
				std::snprintf(out, n, "%d%%", hand);
		}
		else if (id == X_HISTORY) {
			if (takesHeld)
				std::snprintf(out, n, "%d/%d", takeShown + 1, takesHeld);
			else
				std::snprintf(out, n, "--");
		}
		else {
			float lo, hi, v = 0.f;
			genPageValue(id, lo, hi, v);
			std::snprintf(out, n, "%s", v > 0.5f ? "KEEP" : "OFF");
		}
	}
	int vowelBase = 0;      // (SONS2 voix) the vowel of the notes without one (A)
	bool sing = false;      // (SONS2 voix) GEN and MUTATE write the vowels
	// (2026-12-10) + STYLE 2/2 AUTO (X_AUTOEVERY..X_TRIGMODE): the machine's,
	// in the Undo and the patch, not in the scenes. autoEvery: an index of
	// kAutoEveryPasses (0 = OFF).
	int autoEvery = 0;
	float autoChance = 1.f;
	bool autoDrift = false;  // DRIFT: each MUTATE from the last one (the anchor stays home)
	bool trigNow = false;    // GEN IN / MUTATE IN at once (BAR: on Core's bar, as New)
	// (2026-12-10) The leash of DRIFT (X_LEASH, X_HOMEEVERY): indexes of
	// core::kLeashPercent and kHomeEvery, 0 = OFF; in the Undo and the patch.
	int leash = 0, homeEvery = 0;
	float chaos = 0.f;  // (lot1512 liste) CHAOS, 0..1 (X_CHAOS): in the Undo and the patch
	core::HomeCount homeCount;  // the DRIFTs since home (not saved)
	char leashNote[40] = {};    // what the last MUTATE's leash said ("" = nothing)
	char pendingNote[40] = {};  // the same, for the MUTATE that waits for the bar
	int autoPass = 0;        // passes counted towards Every (from the scene's start)
	int autoScene = -1;      // the scene they were counted for
	uint32_t autoDice = 0x6D2B79F5u;  // Chance's own dice (not GEN's seed): the same run, the same choices
	bool autoX = false;      // the next transform is an automatic one (a jack, Every)
	unsigned autoUndo = ~0u; // undo.serial after the entry of the last automatic run
	unsigned historyUndo = ~0u;  // (chant2) the same after the first detent of a turn of History
	/// COUNTER > OTHER (SOURCE 2/2): the counter-melody to the synth on the other side.
	bool ctrOther = false;
	// (2026-11-12) LINK. TARGET: the module id of the instrument CHANT plays
	// instead of its neighbours (-1 = NEXT DOOR, as before; its name kept to
	// say it while it is gone); `targets` the choice, filled by the module.
	// FROM: whose chords CHANT follows (HarmFrom; AUTO for a new CHANT, FIRST
	// for a patch saved before it). In the Undo and the patch.
	int64_t target = -1;
	char targetName[10] = {};
	int harmFrom = FROM_AUTO;
	Targets targets;
	Cast cast;      // (app) who plays which part, when chosen one by one; in the Undo and the patch
	Cast castSeen;  // the same as the sides and TARGET make it now (the module), where a first choice starts from
	/// (souris) Synth < and Synth > as they were before a machine chosen with the mouse switched
	/// them off: 1 (left) + 2 (right), 0 = nothing kept. The encoder of the Push, back on
	/// NEXT DOOR, finds them again. In the Undo and the patch.
	uint8_t sidesWere = 0;
	// (2026-11-05, the live batch) Each scene as it was stored BY HAND (a hold
	// of its button, Duplicate + it, a phrase of Browse or of User loaded into
	// it), apart from what AUTO STORE keeps when it is left: Select + its
	// button brings that copy back (reloadScene). In the Undo and the patch
	// ("B", "L", "Y", "W" tags; a patch from before: the scenes as saved).
	Phrase handSlot[kSlots];
	float handP[kSlots][kParams] = {};
	int8_t handRate[kSlots];  // (patterns32) -1 x 32 (the constructor)
	char handName[kSlots][10] = {};
	bool handHas[kSlots] = {};
	/// A reload waits for the bar: its entry of Undo is made already.
	bool reloadKept = false;
	// (2026-11-05) FILL held: Shift + Accent (any view) or the rack FILL of
	// Session (onRackFill). While held the phrase that plays is heard with
	// passing notes in its gaps (fill(), the transform FILL at full strength,
	// made when the hold starts, never written); let go = the phrase as it is.
	bool fillHeld = false, rackFill = false, fillMade = false;
	Phrase fillPh;
	uint32_t fillSeed = 0x7F11u;
	/// The phrase heard now: the FILL while one is held, else the scene's.
	const Phrase& heard() const { return fillMade ? fillPh : slot[cur]; }
	/// The FILL on or off, as the hand and the rack hold it.
	void fillUpdate() {
		bool on = fillHeld || rackFill;
		if (!on) {
			fillMade = false;
			return;
		}
		if (fillMade)
			return;
		fillSeed = fillSeed * 1664525u + 1013904223u;
		fillMade = fill(slot[cur], fillPh, w.key, fillSeed, 1.f) && fillPh.loopTicks() == slot[cur].loopTicks();
	}
	// The console: bit n = part n (melody, counter, bass) muted / soloed.
	uint8_t mute = 0, solo = 0;
	// (fix4) A mute / solo asked while the clock runs and a phrase plays lands
	// on the next bar, as FORET's, CANOPEE's and ROSEE's (the same gesture
	// again takes it back): bit n = part n turned over on the bar. `muteBar`:
	// a new CHANT (and Initialize); a patch of before ("muteBar" absent) keeps
	// them at once. Track's row is the three parts too (the charter § live 10):
	// Shift / Mute held + its button = mute, Solo held + it = solo.
	uint8_t muteAsk = 0, soloAsk = 0;
	bool muteBar = true;
	// (corr melodie, M4) beats 1 and 3 drawn to the chord heard, by style (beatPullOf); a patch
	// of before (key "beatPull" absent) plays as it did.
	bool beatPull = true;
	bool muteHeld = false, soloHeld = false;
	void partMute(int col, bool isSolo) {
		if (col < 0 || col >= 3)
			return;
		uint8_t bit = static_cast<uint8_t>(1u << col);
		uint8_t& ask = isSolo ? soloAsk : muteAsk;
		bool on = ((isSolo ? solo : mute) & bit) != 0;
		if (muteBar && w.running && playOn) {
			ask = static_cast<uint8_t>(ask ^ bit);
			bool waits = (ask & bit) != 0;
			if (isSolo)
				sayf("%s: %s", kPartNames[col], !waits ? "solo taken back" : on ? "solo off on the bar" : "SOLO on the bar");
			else
				sayf("%s: %s", kPartNames[col], !waits ? "mute taken back" : on ? "plays on the bar" : "MUTED on the bar");
			return;
		}
#ifdef PUSHRACK_APP
		keep(isSolo ? (on ? "solo off" : "solo") : on ? "unmute" : "mute");  // (29/12) an entry of its own
#endif
		ask = static_cast<uint8_t>(ask & ~bit);
		if (isSolo) {
			solo = static_cast<uint8_t>(solo ^ bit);
			sayf("%s: solo %s", kPartNames[col], (solo & bit) ? "on" : "off");
		}
		else {
			mute = static_cast<uint8_t>(mute ^ bit);
			sayf("%s: %s", kPartNames[col], (mute & bit) ? "muted" : "on");
		}
	}
	void landMutes() {
#ifdef PUSHRACK_APP
		if (muteAsk | soloAsk)
			keep("mutes on the bar");
#endif
		mute = static_cast<uint8_t>(mute ^ muteAsk);
		solo = static_cast<uint8_t>(solo ^ soloAsk);
		muteAsk = soloAsk = 0;
	}

	// A change waiting for the bar.
	struct Pending {
		bool on = false;
		int slot = 0;
		bool keep = true;     // keep an undo step when it lands
		bool autoRun = false; // (2026-12-10) automatic (a jack, Every): one entry for a run of them
		int what = TVary;
		Phrase ph;
	} pending;
	// (lot2012 retourB) The anchor of the scene a change waits in, as it was before the
	// change asked (GEN writes its anchor when asked, MUTATE its mark): back when what
	// waits goes unheard (Undo, Delete + New, a load, a scene left); what Undo keeps
	// when it lands. A phrase never heard is never an anchor.
	struct AnchorWas {
		bool on = false;
		int slot = 0;
		Phrase ph;
		bool has = false;
		uint32_t mark = 0;
	} anchorWas;
	void anchorWasPut() {
		if (!anchorWas.on)
			return;
		anchorWas.on = false;
		const int s = anchorWas.slot;
		anchor[s] = anchorWas.ph;
		anchorHas[s] = anchorWas.has;
		anchorMark[s] = anchorWas.mark;
	}
	/// What waits for the bar, dropped unheard (its anchor as before).
	void dropPending() {
		pending.on = false;
		anchorWasPut();
	}
	bool proposing = false;   // a proposal of Continue plays: KEEP, AGAIN or Undo
	Phrase source;            // what Continue continued
	int lastTransform = -1;
	bool lastLanded = false;

	// Undo, sixteen levels of the whole machine (core/Undo.hpp), Shift + Undo = redo.
	struct State {
		float p[kParams];
		Phrase slot[kSlots];
		int8_t slotRate[kSlots];
		bool sceneHas[kSlots];
		float sceneP[kSlots][kParams];
		char slotName[kSlots][10];
		uint32_t chain;  // (patterns32)
		uint8_t mute, solo;
		core::SceneChain<kSlots> sceneChain;  // (2026-11-04) the table (the counter is not taken back)
		int cur;
		int64_t origin;  // (corr3) where its passes started
		bool playOn;
		core::ModAssign mod;  // the assignable jacks (not in the scenes nor the bank)
		core::LiveAssign live;  // the LIVE page (core/Live.hpp): the same
		bool autoStore;  // AUTO STORE: Undo takes a switch back
		// (2026-11-03) The anchors of MUTATE, the two machine settings of the night.
		Phrase anchor[kSlots];
		bool anchorHas[kSlots];
		uint32_t anchorMark[kSlots];
		bool ctrOther;
		int8_t mutKind;
		int8_t autoEvery;  // (2026-12-10) + STYLE 2/2 AUTO
		float autoChance;
		bool autoDrift, trigNow;
		int8_t leash, homeEvery;  // (2026-12-10) the leash of DRIFT
		float chaos;  // (lot1512 liste)
		int64_t target;  // (2026-11-12) LINK
		char targetName[10];
		uint8_t sidesWere;  // (souris)
		Cast cast;  // (app)
		int harmFrom;
		int twinLayer;  // (ultime)
		int vowel;  // (jeu, 25/12) SOURCE: Vowel and Sing were not in it, their Undo took the gesture before
		bool sing;
		FlowLoop flow;  // (chant2) FLOW's loop of the scene that plays, back when a GEN or a MUTATE of it is undone
		uint32_t flowStamp;
		GenSet genSet;  // (chant2) + STYLE GEN and KEEP: a turn is a gesture as any other
		int8_t keepPart;
		float liberty;
		bool libertyOwn;  // LIBERTE belongs to the Instrument: only its own turn on GEN gives it back (as energy)
		bool energy;  // kept by a turn of Energy: its Undo gives Energy back (elsewhere it stays the hand's); capture() leaves it
		// (2026-11-05, live) The scenes as stored by hand (Select + scene).
		Phrase handSlot[kSlots];
		float handP[kSlots][kParams];
		int8_t handRate[kSlots];
		char handName[kSlots][10];
		bool handHas[kSlots];
		// A turn of a control of the synth CHANT plays (a twin tab): Undo sends
		// `before` back to it, Redo `after` (capture() leaves it off).
		struct TwinUndo {
			bool on = false;
			int64_t module = -1;
			int16_t slot = -1;
			float before = 0.f, after = 0.f;
		} twin;
	};
	core::UndoStack<State> undo;
	State scratch;            // the state now, while an Undo swaps it
	uint32_t bump = 0;        // a change that is no Undo entry (a proposal): PlayWrite's Undo follows
	uint32_t undoSerial() const { return undo.serial + bump; }

	// The hand.
	struct Held {
		int row, col, pitch, vel;
	};
	Held held[8];
	int nHeld = 0;
	bool shift = false, del = false, dup = false, accent = false, repeat = false, hold = false, select = false;
	bool fixedHeld = false, quantHeld = false, quantUsed = false, recHeld = false, recUsed = false;
	int rollRate = 4;         // core::kRepeatRateTicks: 1/16
	int octaveShift = 0;
	float pressure = 0.f, pressureSm = 0.f, bend = 0.f;
	bool stripTouched = false;
	bool stripCaught = false;  // (2026-11-12) the finger has reached ENERGY (soft takeover)
	float stripLast = -1.f;
	double stripLeft = -1.0;  // the time the strip was let go (it springs back)
	double energyShown = -10.0;  // (2026-11-05) the strip last moved ENERGY: shown a while
	// A cable (the V/OCT and GATE inputs): played as a key.
	bool cvGate = false;
	int cvPitch = 0;

	// What sounds.
	Line mel, ctr, bass;
	struct PhraseVoice {
		bool on = false;
		int pitch = 0;
		int64_t off = 0;
		bool slide = false;
	} pv;
	Counter counter;
	int melPitch = -1000, ctrPitch = -1000, bassPitch = -1000;
	int bassIdle = 0;          // ticks the bass has rung with no melody
	int ctrDegreeAt[kMaxSteps];
	Locks curLocks;            // the locks of the note of the phrase that sounds
	// (lot 0812F, glisse, G3 / G7) PRE: the last conditional note's result;
	// what the dice decided, note by note (FREEZE: Fixed Length + New).
	bool condPre = true;
	core::DiceMemo diceMemo;
	// (lot 0812F, glisse, G2) The note that sounds slides its locks (Note::glide)
	// to the next note's (glideNext) over the gap to it: glideNow = curLocks as
	// they slide (computed every kGlideEvery samples), read in its place.
	static constexpr int kGlideEvery = 16;
	core::GlideClock glide;    // in seconds
	core::TickSamples tickSec; // a tick of CHANT in seconds (measured)
	Locks glideNext, glideNow;
	int glideCount = 0;
	/// The locks that play now: those of the note, as they slide.
	const Locks& playLocks() const { return glide.on ? glideNow : curLocks; }
	float vibPhase = 0.f;
	float clockPulse = 0.f, endPulse = 0.f;
	float previewLeft = 0.f;
	int playStep = -1;

	// The recorder (Record): starts ON the first note, ends with the bar of the
	// last one, keeps its place against the bars.
	struct RecNote {
		int64_t on, off;
		int pitch, vel, orn;
	};
	struct Rec {
		bool armed = false, on = false, overdub = false;
		int slot = 0;
		int64_t origin = 0;
		RecNote n[kMaxNotes];
		int count = 0;
		int open = -1;
	} rec;
	int gridIndex = 4;        // Quantize: core::kRepeatRateTicks
	bool recQuant = false;
	// STEP RECORD (Record with the clock stopped, in Clip).
	bool stepRec = false, stepRecKept = false;
	core::RecTaps recTaps;  // (2026-11-04) STEP REC: Delete alone = rest, Duplicate alone = tie
	push::NotePlaces places;  // (clavier) the pads that hold a note of a MIDI keyboard

	// Clip (the steps).
	int page = 0;             // 32 steps a page
	bool follow = true;       // the page follows the playhead
	int cursor = 0;           // the step the encoders' row and step record are on
	int heldStep = -1;
	// A span (2026-10-27): the step held + Shift + another step = the steps
	// from one to the other; while the first is held the row above the pads is
	// the eight transforms, on the notes that start there. -1 = no span.
	int spanEnd = -1;
	bool spanOn() const { return heldStep >= 0 && spanEnd >= 0; }
	int spanLo() const { return heldStep < spanEnd ? heldStep : spanEnd; }
	int spanHi() const { return heldStep < spanEnd ? spanEnd : heldStep; }
	bool stepCreated = false, stepEdited = false;
	double heldAt = 0.0;
	int dupSource = -1;
	Note pen;                 // what a tapped step gets (degree, chroma, velocity)
	int selStep = -1;         // the note shown (the step held, or the last one touched)
	// The panel's mouse (the UI thread pushes, the audio thread takes: takePanelEdits()).
	SpscQueue<PanelEdit, 64> panelEdits;
	// The editor of the panel (core/Editor.hpp): what it asks, what it shows.
	core::EditorLink editor;
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument::userCapture)
	// Device.
	int devPage = DP_NONE;
	core::TabNav nav;
	struct SceneHold {
		bool down = false;
		double at = 0.0;
		bool stored = false;
		unsigned storeSerial = 0;  // (2026-11-04) the Undo's serial after its store (unstore()), 0 = it stored nothing
		bool turned = false;       // (2026-11-05) encoder 1 / 2 turned while held (its chain)
	} scene[kSlots];

	// The morph of a phrase change, and the rack transitions (the charter).
	Phrase from;
	int64_t fromOrigin = 0, morphStart = 0, morphEnd = 0;
	bool morphing = false;
	int transKind = TransNone;
	float transProg = 0.f;
	float transStep = 0.f;  // progress per tick (from its pace: Core's waiting bars)
	int pickupStep = -1;    // the last note of the BUILD's pickup played (0..3)
	float rackOffset = 0.f;

	double time = 0.0;
	char said[64] = {};
	bool news = false;

	// The assignable jacks (core/ModIn.hpp): what is assigned (mod.a, in the
	// patch and the Undo, not in the scenes nor the bank), the jacks now, the
	// learn gesture. The amounts are Rack params of the module (after the
	// settings). `modOff`: what the MOD jacks add to each setting now (the knob
	// does not move: played() is the setting as CHANT plays it).
	core::ModIn mod;
	core::CvFrame cvFrame;
	float modOff[kParams] = {};
	bool modOn = false;
	float phrasePos = 0.f;  // where the phrase that plays is, 0..1 over a pass (CV OUT)
	float morphProg = 0.f;  // a phrase change gliding in, 0..1 (CV OUT MORPH)

	Core() {
		for (int i = 0; i < kParams; i++)
			p[i] = kSpec[i].def;
		for (int& d : ctrDegreeAt)
			d = -128;
		for (int s = 0; s < kSlots; s++)  // (patterns32) the 32 (an initializer of eight left 24 at 0)
			slotRate[s] = handRate[s] = -1;
		blank();  // a new CHANT: eight empty scenes (2026-10-27; the factory phrases are in Browse)
		modTable();  // built here, not on the audio thread
		editor.showChains(true);  // (2026-11-04) its scenes chain (core/SceneChain.hpp)
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, 1 + kAppPhrases, kAppWords, AW_COUNT, kAppHeads, 3);
#endif
	}
	/// The eight factory phrases in the scenes, each with the settings of a new
	/// CHANT and its style. A new CHANT and Initialize no longer call it
	/// (2026-10-27: they start empty, the factory phrases are in Browse).
	void factoryScenes() {
		for (int s = 0; s < kSlots; s++) {
			if (s >= 8) {  // (patterns32) the factory fills A1-A8, as before; B-D empty
				slot[s] = Phrase();
				sceneHas[s] = false;
				slotName[s][0] = 0;
				slotRate[s] = -1;
				continue;
			}
			int f = kDefaultScenes[s];
			slot[s] = factoryPhrase(f);
			std::memcpy(sceneP[s], p, sizeof(p));
			for (int i = 0; i < kParams; i++)
				sceneP[s][i] = kSpec[i].def;
			sceneP[s][P_STYLE] = static_cast<float>(kFactory[f].style);
			sceneHas[s] = true;
			std::snprintf(slotName[s], sizeof(slotName[s]), "%s", kFactory[f].name);
			slotRate[s] = -1;
		}
		p[P_STYLE] = sceneP[0][P_STYLE];
		cur = 0;
	}
	/// Eight empty scenes: a new CHANT, Initialize (scene 1 is the one edited,
	/// its empty phrase plays: New or Shift + New writes one there).
	void blank() {
		pending.on = false;  // (lot2012 retourB) Initialize: nothing waits
		gw.on = false;
		anchorWas.on = false;
		genShape = false;  // (lot 0812B) GEN in the style's shape again
		for (int s = 0; s < kSlots; s++) {
			slot[s] = Phrase();
			sceneHas[s] = false;
			slotName[s][0] = 0;
			slotRate[s] = -1;
			anchorHas[s] = false;
			handHas[s] = false;
		}
		flowClear();
		undo.clear();
	}
	void flowClear() {
		flow.stop();
		for (auto& l : flowLoop)
			l[0] = l[1] = FlowLoop();
	}
	void copyFlow(int to, int from) {
		flowLoop[to][0] = flowLoop[from][0];
		flowLoop[to][1] = flowLoop[from][1];
	}
	/// The anchor of scene `from` goes with its phrase into scene `to` (a copy, a store).
	void copyAnchor(int to, int from) {
		anchor[to] = anchor[from];
		anchorHas[to] = anchorHas[from];
		anchorMark[to] = anchorMark[from];
	}

	// --- small things ---------------------------------------------------------------------
	int pi(int id) const { return static_cast<int>(std::lround(p[id])); }
	void sayf(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(said, sizeof(said), fmt, ap);
		va_end(ap);
		news = true;
	}
	Phrase& now() { return slot[cur]; }
	const Phrase& now() const { return slot[cur]; }
	float energy() const {
		float e = played(P_ENERGY) + rackOffset;
		if (transKind == TransBuild)
			e += 0.5f * transProg;
		else if (transKind == TransBreakdown)
			e -= 0.5f * transProg;
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	/// `v` (setting `id` as it is, or its lock) with what the MOD jacks add,
	/// kept in the setting's range; `v` itself when no jack moves it.
	float withMod(int id, float v) const {
		if (!modOn || modOff[id] == 0.f)
			return v;
		const ParamSpec& s = kSpec[id];
		v += modOff[id];
		return v < s.min ? s.min : (v > s.max ? s.max : v);
	}
	/// A setting as CHANT plays it: the knob, plus the MOD jacks.
	float played(int id) const { return withMod(id, p[id]); }
	int playedi(int id) const { return static_cast<int>(std::lround(played(id))); }
	float storeLock(int id, float v) const { return core::stepStore(glideBase(id), v, glideJumps(id)); }
	float lockValue(int id, float norm) const {
		return lockAtBase(id, norm, p[id]);
	}
	static float lockAtBase(int id, float norm, float base) {
		const auto& d = kSpec[id];
		if (d.max > d.min) norm = core::stepPlay((base - d.min) / (d.max - d.min), norm);
		const ParamSpec& s = kSpec[id];
		float v = s.min + norm * (s.max - s.min);
		return s.snap ? std::round(v) : v;
	}
	/// A setting as a note plays it: its lock, else the setting.
	float lockedOf(const Note& n, int id) const {
		int i = n.locks.find(id);
		return i >= 0 ? lockValue(id, n.locks.value[i]) : p[id];
	}
	/// The same as the note plays it: the MOD jacks added.
	float lockedPlay(const Note& n, int id) const { return withMod(id, lockedOf(n, id)); }
	int lockedInt(const Note& n, int id) const { return static_cast<int>(std::lround(lockedPlay(n, id))); }
	/// A setting as it sounds now: the lock of the note of the phrase that
	/// sounds, else the setting; the MOD jacks added.
	float eff(int id) const {
		const Locks& L = playLocks();  // (lot 0812F) as they slide
		int i = L.find(id);
		return withMod(id, i >= 0 ? lockValue(id, L.value[i]) : p[id]);
	}
	int effi(int id) const { return static_cast<int>(std::lround(eff(id))); }
	int counterMode() const { return effi(P_COUNTER_MODE); }
	int octave() const { return playedi(P_OCTAVE); }
	/// The pitch of a note of a phrase as it plays (its locks of transposition and octave too).
	int notePitch(const Note& n) const {
		int oct = lockedInt(n, P_OCTAVE);
		return foldPitch(w.key.pitch(n.degree + lockedInt(n, P_TRANSPOSE), n.chroma) + 12 * oct, pitchHi(oct));
	}
	/// (crash test, 17/11) A note kept in the music: Octave +3 and Transp +7
	/// sent the phrase to C8-E9 (4-10 kHz), -3 / -7 to C0. What goes past C1 or
	/// C7 (C4 = 0) comes back an octave at a time; inside, untouched.
	static constexpr int kPitchLo = -36, kPitchHi = 36;
	/// (FIX2) Octave +3 folded to the same notes as +2 (C7 the top of both): the
	/// last notch did nothing. At +3 the top goes up to C8 (the +4 V of voltsKept).
	static int pitchHi(int oct) { return oct >= 3 ? kPitchHi + 12 : kPitchHi; }
	static int foldPitch(int p, int hi = kPitchHi) {
		while (p > hi)
			p -= 12;
		while (p < kPitchLo)
			p += 12;
		return p;
	}
	/// The volts that leave, bend and vibrato on top: C0..C8 at most (the bend
	/// at 12 with the strip up reached +6.3 V, 21 kHz).
	static float voltsKept(float v) { return v < -4.f ? -4.f : (v > 4.f ? 4.f : v); }
	/// The pitch of a pad of the keyboard (rows from the bottom).
	int padPitch(int row, int col) const {
		int oct = octave() + octaveShift;
		if (playedi(P_LAYOUT) == 1)
			return foldPitch(w.key.root + 12 * (oct - 1) + col + row * 5, pitchHi(oct));
		return foldPitch(theory::degreePitch(*w.key.scale, w.key.root, col + row * playedi(P_ROWS), oct - 1), pitchHi(oct));
	}
	bool paged() const { return devPage > DP_NONE; }
	bool styleView() const { return devPage == DP_STYLE; }
	/// The pads as the mode has them (Device does not change them, + STYLE does).
	bool stepView() const { return mode == ModeEdit && !styleView(); }
	bool keyboardRow(int row) const {
		if (styleView())
			return row <= 3;
		if (mode == ModeEdit)
			return row < push::kPadRows - core::kStepRows;
		return mode == ModePlay;
	}
	bool partOn(int part) const { return !((mute >> part) & 1u) && (solo == 0 || ((solo >> part) & 1u)); }

	// --- undo ------------------------------------------------------------------------------
	void capture(State& s) const {
		std::memcpy(s.p, p, sizeof(p));
		for (int i = 0; i < kSlots; i++)
			s.slot[i] = slot[i];
		std::memcpy(s.slotRate, slotRate, sizeof(slotRate));
		std::memcpy(s.sceneHas, sceneHas, sizeof(sceneHas));
		std::memcpy(s.sceneP, sceneP, sizeof(sceneP));
		std::memcpy(s.slotName, slotName, sizeof(slotName));
		s.chain = chain;
		s.sceneChain.copyFrom(sceneChain);
		s.mute = mute;
		s.solo = solo;
		s.cur = cur;
		s.origin = origin;
		s.playOn = playOn;
		s.flow = flowLoop[cur][0];
		s.flowStamp = flowStamp;
		s.genSet = genSet;
		s.keepPart = static_cast<int8_t>(keepPart);
		s.liberty = genLiberty;
		s.mod = mod.a;
		s.live = liveSet.a;
		s.autoStore = autoStore;
		for (int i = 0; i < kSlots; i++)
			s.anchor[i] = anchor[i];
		std::memcpy(s.anchorHas, anchorHas, sizeof(anchorHas));
		std::memcpy(s.anchorMark, anchorMark, sizeof(anchorMark));
		if (anchorWas.on) {  // (lot2012 retourB) the anchor of before what waits
			s.anchor[anchorWas.slot] = anchorWas.ph;
			s.anchorHas[anchorWas.slot] = anchorWas.has;
			s.anchorMark[anchorWas.slot] = anchorWas.mark;
		}
		s.ctrOther = ctrOther;
		s.mutKind = static_cast<int8_t>(mutKind);
		s.autoEvery = static_cast<int8_t>(autoEvery);
		s.autoChance = autoChance;
		s.autoDrift = autoDrift;
		s.trigNow = trigNow;
		s.leash = static_cast<int8_t>(leash);  // (2026-12-10)
		s.homeEvery = static_cast<int8_t>(homeEvery);
		s.chaos = chaos;  // (lot1512 liste)
		s.target = target;
		std::memcpy(s.targetName, targetName, sizeof(targetName));
		s.sidesWere = sidesWere;
		s.cast = cast;
		s.harmFrom = harmFrom;
		s.twinLayer = twinLayer;
		s.vowel = vowelBase;
		s.sing = sing;
		for (int i = 0; i < kSlots; i++)
			s.handSlot[i] = handSlot[i];
		std::memcpy(s.handP, handP, sizeof(handP));
		std::memcpy(s.handRate, handRate, sizeof(handRate));
		std::memcpy(s.handName, handName, sizeof(handName));
		std::memcpy(s.handHas, handHas, sizeof(handHas));
		s.twin = State::TwinUndo();
	}
	void apply(const State& s) {
		float energyNow = p[P_ENERGY];  // the strip stays the hand's
		std::memcpy(p, s.p, sizeof(p));
		if (!s.energy)
			p[P_ENERGY] = energyNow;
		vowelBase = s.vowel;
		sing = s.sing;
		if (s.cur != cur || s.slot[s.cur].offset != slot[cur].offset)
			origin = s.origin;  // (corr3) another scene, or a take's own start: the passes where they were
		for (int i = 0; i < kSlots; i++) {
			slot[i] = s.slot[i];
			slot[i].fit();
		}
		std::memcpy(slotRate, s.slotRate, sizeof(slotRate));
		std::memcpy(sceneHas, s.sceneHas, sizeof(sceneHas));
		std::memcpy(sceneP, s.sceneP, sizeof(sceneP));
		std::memcpy(slotName, s.slotName, sizeof(slotName));
		chain = s.chain;
		sceneChain.copyFrom(s.sceneChain);
		mute = s.mute;
		solo = s.solo;
		muteAsk = soloAsk = 0;
		if (s.cur != cur) {
			releasePhrase();
			cur = s.cur;
			counter.reset();
		}
		playOn = s.playOn;
		if (s.flowStamp != flowStamp) {
			flowLoop[s.cur][0] = s.flow;
			flowStamp = s.flowStamp;
		}
		genSet = s.genSet;
		keepPart = s.keepPart;
		if (s.libertyOwn)
			setLiberty(s.liberty);
		mod.a = s.mod;
		liveSet.a = s.live;
		autoStore = s.autoStore;
		for (int i = 0; i < kSlots; i++)
			anchor[i] = s.anchor[i];
		std::memcpy(anchorHas, s.anchorHas, sizeof(anchorHas));
		std::memcpy(anchorMark, s.anchorMark, sizeof(anchorMark));
		ctrOther = s.ctrOther;
		mutKind = s.mutKind;
		autoEvery = s.autoEvery;  // (2026-12-10)
		autoChance = s.autoChance;
		autoDrift = s.autoDrift;
		trigNow = s.trigNow;
		leash = s.leash;  // (2026-12-10)
		homeEvery = s.homeEvery;
		chaos = s.chaos;  // (lot1512 liste)
		target = s.target;  // (2026-11-12) LINK
		std::memcpy(targetName, s.targetName, sizeof(targetName));
		sidesWere = s.sidesWere;
		cast = s.cast;
		harmFrom = s.harmFrom;
		twinLayer = s.twinLayer;
		for (int i = 0; i < kSlots; i++)
			handSlot[i] = s.handSlot[i];
		std::memcpy(handP, s.handP, sizeof(handP));
		std::memcpy(handRate, s.handRate, sizeof(handRate));
		std::memcpy(handName, s.handName, sizeof(handName));
		std::memcpy(handHas, s.handHas, sizeof(handHas));
		fillMade = false;  // (2026-11-05) a FILL held is made again from what plays now
		fillUpdate();
	}
	/// Before a gesture that changes the machine: one entry of the sixteen.
	void keep(const char* what) {
		if (State* s = undo.keep("%s", what)) {
			s->energy = s->libertyOwn = false;
			capture(*s);
		}
	}
	void keep(int s, const char* what) {
		(void) s;
		keep(what);
	}
	/// Before a turn of an encoder: one entry for the whole gesture.
	void keepGesture(int id, const char* what) {
		if (State* s = undo.keepGesture(id, "%s", what)) {
			s->energy = !std::strcmp(what, kSpec[P_ENERGY].label);
			s->libertyOwn = !std::strcmp(what, kLibertyTurn);
			capture(*s);
		}
	}
	/// (corrmod, M18) INIT (Delete held + Browse), as on the machines that had it: how it
	/// plays, as new (legato, glide, bend, vibrato, ornaments, velocity curve, expression),
	/// its links on them gone; the phrases, the style, the levels, the octaves stay. The
	/// synth has its own INIT.
	static bool initParam(int id) {
		switch (id) {
			case P_LEGATO: case P_EXPR_DEPTH: case P_PRESS_TO: case P_VIB_RATE: case P_BEND_RANGE:
			case P_GLIDE: case P_ORNAMENT: case P_ORN_SPEED: case P_VEL_CURVE: return true;
			default: return false;
		}
	}
	void startAgain() {
		keep("Start again");
		releasePhrase();
		gw.on = false;
		dropPending();
		slot[cur] = Phrase();
		slotName[cur][0] = 0;
		slotRate[cur] = -1;
		sceneHas[cur] = handHas[cur] = anchorHas[cur] = false;
		for (int i = 0; i < kParams; i++) p[i] = kSpec[i].def;
		queued = -1;
		playOn = true;
	}
	void soundInit() {
		keep("INIT");
		for (int i = 0; i < kParams; i++)
			if (initParam(i))
				p[i] = kSpec[i].def;
		const int left = mod.initModsOf(modTable(), [](const core::ModTarget& m) { return initParam(m.ref); });
		char msg[48];
		core::ModIn::initText(msg, sizeof(msg), "playing", left);
		sayf("%s", msg);
	}
	void undoPress(bool back) {
		// (r4, live) Undo while a GEN / MUTATE waits for the bar: that one goes, nothing
		// else (it used to take back the gesture before it, then land anyway).
		if (back && (pending.on || gw.on)) {
			gw.on = false;
			dropPending();  // (lot2012 retourB) its anchor too
			sayf("WAITING CANCELLED");
			return;
		}
		char msg[64];
		// A turn of a control of the synth (a twin tab): the entry keeps it, and
		// the state that replaces it keeps it too, so that Redo finds it.
		const auto* e = back ? (undo.count > 0 ? &undo.entry[(undo.first + undo.count - 1) % decltype(undo)::kLevels] : nullptr)
		                     : (undo.redoable > 0 ? &undo.entry[(undo.first + undo.count) % decltype(undo)::kLevels] : nullptr);
		State::TwinUndo tw = e ? e->state.twin : State::TwinUndo();
		capture(scratch);
		scratch.twin = tw;
		scratch.energy = e && e->state.energy;
		scratch.libertyOwn = e && e->state.libertyOwn;
		bool ok = back ? undo.undo(scratch, msg, sizeof(msg)) : undo.redo(scratch, msg, sizeof(msg));
		if (ok) {
			apply(scratch);
			pending.on = false;
			gw.on = false;
			anchorWas.on = false;  // (lot2012 retourB) the anchors are the state's
			proposing = false;
			queued = -1;
			reloadKept = false;
			if (tw.on && tw.module == w.twinId)
				twinSend(tw.slot, back ? tw.before : tw.after);
		}
		sayf("%s", msg);
	}

	// --- phrases and scenes ---------------------------------------------------------------------
	/// The settings of scene `s` into the machine (not its global ones).
	void applyScene(int s) {
		if (s < 0 || s >= kSlots || !sceneHas[s])
			return;
		for (int i = 0; i < kParams; i++)
			if (!sceneGlobal(i))
				p[i] = sceneP[s][i];
		counter.reset();
		if (counterMode() == CtrOff)
			ctr.off();
	}
	/// What plays now into scene `s` (its phrase, its settings, its RATE).
	void storeScene(int s, int fromSlot) {
		if (s != fromSlot) {
			slot[s] = slot[fromSlot];
			copyAnchor(s, fromSlot);
			copyFlow(s, fromSlot);
		}
		std::memcpy(sceneP[s], p, sizeof(p));
		sceneHas[s] = true;
		if (s != fromSlot)
			std::memcpy(slotName[s], slotName[fromSlot], sizeof(slotName[s]));
		slotRate[s] = static_cast<int8_t>(pi(P_RATE));
	}
	/// (2026-11-05) Scene `s` as it is now becomes its copy stored by hand.
	void storeHand(int s) {
		if (s < 0 || s >= kSlots)
			return;
		handSlot[s] = slot[s];
		std::memcpy(handP[s], sceneHas[s] ? sceneP[s] : p, sizeof(handP[s]));
		handRate[s] = slotRate[s];
		std::memcpy(handName[s], slotName[s], sizeof(handName[s]));
		handHas[s] = true;
	}
	/// (2026-11-05) The copy stored by hand of scene `s` is the scene as it is.
	bool handIsScene(int s) const {
		return handHas[s] && slot[s] == handSlot[s] && slotRate[s] == handRate[s] && std::strcmp(slotName[s], handName[s]) == 0
		       && (!sceneHas[s] || std::memcmp(sceneP[s], handP[s], sizeof(handP[s])) == 0);
	}
	/// (corr3) The phrase that plays was replaced (GEN, a paste, a reload); `raw`, `loop` = the offset and the loop of
	/// the one before. Another offset (a take keeps where its first note fell): its passes from the bar, then its own.
	void offsetFrom(int raw, int loop) {
		const Phrase& ph = slot[cur];
		if (ph.offset == raw)
			return;
		const int L = ph.loopTicks();
		int64_t base = origin - (loop > 0 ? raw % loop : 0);
		if (!core::meter::isBarLine(base))
			base = core::meter::barStart(origin);
		origin = base + (L > 0 ? ph.offset % L : 0);
	}
	/// (2026-11-05) Select + scene button (and Instrument::reloadStoredScene):
	/// scene `s` as it was stored by hand, what AUTO STORE kept since dropped;
	/// one entry of Undo ("S3 RELOADED"). The scene that plays: at once, from
	/// where it is; another: as a tap would (the next bar, Shift = now).
	/// False: nothing stored there by hand (nothing done).
	bool reloadScene(int s, bool now = false) {
		if (s < 0 || s >= kSlots)
			return false;
		if (!handHas[s]) {
			sayf("%s: nothing stored by hand", session::sceneTag(s));
			return false;
		}
		keep("scene reloaded");
		const int offWas = slot[s].offset, loopWas = slot[s].loopTicks();
		slot[s] = handSlot[s];
		slot[s].fit();
		if (s == cur)
			offsetFrom(offWas, loopWas);
		std::memcpy(sceneP[s], handP[s], sizeof(sceneP[s]));
		sceneHas[s] = true;
		slotRate[s] = handRate[s];
		std::memcpy(slotName[s], handName[s], sizeof(slotName[s]));
		if (pending.on && pending.slot == s)
			dropPending();  // (lot2012 retourB)
		if (s == cur) {
			proposing = false;
			releasePhrase();
			applyScene(s);
			if (slotRate[s] >= 0)
				p[P_RATE] = static_cast<float>(slotRate[s]);
			fillMade = false;
			fillUpdate();
			sayf("%s RELOADED", session::sceneTag(s));
			return true;
		}
		if (!w.running) {
			switchTo(s, 0, false, false);  // in the reload's entry
			sayf("%s RELOADED", session::sceneTag(s));
			return true;
		}
		now = now || !playOn || !sounds();  // (corr3) on the next sixteenth (machineTick)
		queued = s;
		queuedNow = now;
		reloadKept = true;
		sayf("%s RELOADED: %s", session::sceneTag(s), now ? "now" : "next bar");
		return true;
	}
	/// (2026-11-05) Shift + tap on the scene that plays: from its start, now
	/// (its settings as they are: nothing recalled, no entry of Undo).
	void restartNow() {
		origin = w.running ? (w.tick / 6 + 1) * 6 : 0;  // (corr3) the next sixteenth, as RACINE
		releasePhrase();
		counter.reset();
		morphing = false;
		sceneChain.start(cur);
		sayf("%s from the top", session::sceneTag(cur));
	}
	/// The phrase `s` plays from `t` (a bar line, or now), with its settings.
	/// `recall`: a recall by the hand or Session (Undo takes it back); the chain
	/// is not.
	/// AUTO STORE on: the scene left first keeps what it played (keepLeaving),
	/// in the same entry of Undo as the recall; `leftKept`: launchOnBar did
	/// both already (before it put the new scene's RATE in).
	void switchTo(int s, int64_t t, bool fromStart = false, bool recall = true, bool leftKept = false) {
		core::tempLeave();  // (corrjeu) TEMP
		// (corr3) Record goes with the scene heard: a take ends in the scene it was played on, an overdub goes on
		// in the new one, a Record that waits stays on an empty one only (a take would write over its phrase).
		bool recOff = false;
		if (s != rec.slot && rec.on && !rec.overdub)
			recFinish(w.tick);
		else if (s != rec.slot && rec.on) {
			rec.open = -1;
			rec.slot = s;
		}
		else if (s != rec.slot && rec.armed) {
			if (s >= 0 && s < kSlots && !slot[s].has())
				rec.slot = s;
			else {
				rec.armed = false;
				recOff = true;
			}
		}
		if (xfActive()) {  // launched with the crossfader between the two
			if (s != cur)
				rackXfadeEnd(core::XF_DROP);
			xfPattern = -1;
		}
		if (!leftKept && xfTaken && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			xfTaken = false;  // an edit since: what plays is the scene's own
		int left = cur;
		diceMemo.clear();  // (lot 0812F) the dice of another phrase
		if (recall && !leftKept && !reloadKept)
			keep("scene recalled");
		reloadKept = false;  // (2026-11-05) a reload's entry covers it
		if (autoStore && !leftKept)
			keepLeaving();
		xfTaken = false;  // (2026-11-05) wave 4: the crossfader's TAKE is used (or AUTO STORE is off)
		if (s >= 0 && s < kSlots && slotRate[s] >= 0)
			p[P_RATE] = static_cast<float>(slotRate[s]);  // its RATE (running: from Core's next bar)
		float bars = played(P_MORPH);
		if (bars > 0.f && w.running && playOn && sounds() && s != cur) {
			const bool flowed = flows() && flow.at != Flow::kNever;  // (chant2) what it played last fades
			from = flowed ? flow.ph : slot[cur];
			fromOrigin = flowed ? 0 : origin;
			morphStart = t;
			morphEnd = t + static_cast<int64_t>(bars * core::meter::ticksPerBar());
			morphing = true;
		}
		else
			morphing = false;
		if (pending.on && pending.slot != s)
			dropPending();  // (lot2012 retourB)
		proposing = false;
		releasePhrase();
		cur = s;
		flow.stop();
		sceneChain.start(s);  // (2026-11-04) its passes counted from here
		applyScene(s);
		const Phrase& ph = slot[s];
		origin = t + (fromStart ? 0 : (ph.loopTicks() > 0 ? ph.offset % ph.loopTicks() : 0));
		playOn = true;
		queued = -1;
		queuedNow = false;
		counter.reset();
		fillMade = false;  // (2026-11-05) a FILL held: made again from the new scene
		fillUpdate();
		if (recOff)
			sayf("SCENE %s, RECORD: off", session::sceneTag(s));
		else if (!autoStore)
			sayf("SCENE %s%s%s", session::sceneTag(s), ph.has() ? " " : ": empty", ph.has() ? slotName[s] : "");
		else if (left == s)
			sayf("SCENE %s kept > from the top", session::sceneTag(s));
		else
			sayf("SCENE %s kept > SCENE %s%s%.9s",  // (lot 0812C) at most 34: tags 2, " " + 9 or ": empty"
			      session::sceneTag(left), session::sceneTag(s), ph.has() ? " " : ": empty", ph.has() ? slotName[s] : "");
	}
	/// AUTO STORE: what plays, into the scene that plays (the scene being
	/// left), exactly as holding its button stores it (storeScene: its settings
	/// and its RATE; the phrase is there already, live in slot[]), without an
	/// entry of Undo of its own: the recall's covers both. CHANT's settings do
	/// not glide (MORPH morphs the notes): what plays is what the knobs say.
	void keepLeaving() {
		// (2026-11-05) wave 4: the rack crossfader took the scene that comes:
		// the scene left keeps the settings it played before the hand slid them.
		bool xfKept = xfTaken && xfTakenFrom == cur;
		xfTaken = false;
		if (cur >= 0 && cur < kSlots)
			storeScene(cur, cur);
		for (int i = 0; xfKept && cur >= 0 && cur < kSlots && i < kParams; i++)
			if (!sceneGlobal(i))
				sceneP[cur][i] = xfFrom[i];
	}
	/// AUTO STORE on or off (Device > MACHINE 1/2, encoder 8; the panel's
	/// editor): one entry of Undo a change.
	void setAutoStore(bool on) {
		if (on == autoStore)
			return;
		keep(on ? "AUTO STORE on" : "AUTO STORE off");
		autoStore = on;
		sayf("%s", on ? "AUTO STORE: on" : "AUTO STORE: off (hold = store)");
	}
	/// AUTO STORE as the patch says it: 1 on, 0 off, -1 absent = a patch saved
	/// before it, off, so that its scenes play as they were saved.
	void patchAutoStore(int saved) { autoStore = saved > 0; }
	/// A press of a scene button, or the Session page (its own rule: the next bar).
	/// (2026-11-05, the live charter) A tap on the scene that plays does
	/// nothing but say so ("S3 PLAYING  Shift=restart"); Shift + tap = from its
	/// start, now (restartNow). A scene stopped (Session's "nothing") plays
	/// again on a tap of its button, as before. The stop is Session's.
	void choose(int s, bool now, bool toggle) {
		if (s < 0 || s >= kSlots)
			return;
		reloadKept = false;  // a reload waiting: this press is the hand's own
		if (toggle && s == cur && queued < 0) {
			if (playOn && sounds()) {
				if (now)
					restartNow();
				else
					sayf("%s PLAYING  Shift=restart", session::sceneTag(s));
				return;
			}
			if (!playOn) {
				playOn = true;
				sceneChain.start(cur);  // (2026-11-04) its passes counted again
				sayf("SCENE %s: plays", session::sceneTag(s));
				return;
			}
		}
		if (!w.running || now || !playOn || !sounds()) {
			if (w.running) {  // (corr3) on the next sixteenth (machineTick), nothing playing too
				queued = s;
				queuedNow = true;
			}
			else
				switchTo(s, 0);
			return;
		}
		// (fix4) Said as it is: the scene that plays tapped while another waits
		// = it stays (it said "next bar"); an empty one = silence on the bar.
		if (s == cur) {
			if (queued >= 0)
				sayf("%s STAYS (%s cancelled)", session::sceneTag(s), session::sceneTag(queued));
			queued = -1;
			return;
		}
		queued = s;
		if (slot[s].has())
			sayf("SCENE %s: next bar", session::sceneTag(s));
		else
			sayf("%s EMPTY: silence on bar (%s=stay)", session::sceneTag(s), session::sceneTag(cur));
	}
	void stop() {
		playOn = false;
		queued = -1;
		releasePhrase();
	}
	void releasePhrase() {
		if (pv.on && nHeld == 0) {
			mel.off();
			ctr.off();
		}
		if (ansOff >= 0 && nHeld == 0) {  // an answer, played while the melody is silent
			ctr.off();
			ansOff = -1;
		}
		if (nHeld == 0)
			bass.off();
		pv.on = false;
		curLocks.clear();
		glide.stop();  // (lot 0812F)
	}

	// --- transforms ------------------------------------------------------------------------------
	/// What a transform of the row (or Continue) starts from: what is waiting
	/// for the bar, else the phrase that plays.
	const Phrase& base() const { return baseOf(cur); }
	const Phrase& baseOf(int s) const { return pending.on && pending.slot == s ? pending.ph : slot[s]; }
	// What the next transform is asked with (2026-11-03): a typed MUTATE (Shift
	// + New + a pad of row 2), GEN in a style (Shift + New + a pad of the bottom
	// row), the rack's GEN / MUTATE (rackGen, rackMutate: its seed, amount and
	// label). -1 / 0 / "" = the machine's own. transform() forgets them.
	int xKind = -1, xStyle = -1;
	float xAmount = -1.f;
	uint32_t xSeed = 0;
	char xLabel[24] = {};
	char pendingLabel[24] = {};  // what waits, as the display names it
	int mutKindNow() const { return xKind >= 0 && xKind < MutKinds ? xKind : (mutKind >= 0 && mutKind < MutKinds ? mutKind : MutAll); }
	int genStyleNow() const { return xStyle >= 0 && xStyle < kStyles ? xStyle : playedi(P_STYLE); }
	/// (dekel melodie, 2026-11-17) The chords CHANT heard, a beat of Core at a
	/// time (onTick): GEN writes over the progression they repeat.
	HarmonyMemory hmem;
	/// (lot 0812B, C3) The last chord published, kept while somebody publishes:
	/// CANOPEE's short stabs between the beats are heard (RACINE keeps it so).
	Harmony heardLast;
	bool heardKept = false;
	const Harmony& harmKept() const { return heardKept ? heardLast : w.harm; }
	/// GEN's phrase in style `st` (ChantWrite.hpp): over the chords heard when
	/// they repeat (at NORMAL rate, from the beat the phrase's passes start on),
	/// else the chord of the moment, else the style's progression in the key.
	/// (lot 0812B, C6) Length or Divisn turned by hand (+ STYLE, PAS 1/3): GEN
	/// writes the phrase in them, for the style they were set on (another
	/// style: its own shape again). Not saved: a patch loads with GEN as before.
	bool genShape = false;
	int genShapeStyle = -1;
	/// (chant2) `was`: the phrase KEEP reads; `form`: the letters written (four and a 0).
	/// (lot 25) `fresh`: a seed nobody asked for, the rhythms of the last GENs passed over.
	bool genPhrase(Phrase& out, int st, uint32_t sd, float amount, float density, const Phrase* was = nullptr, char* form = nullptr, bool fresh = false) const {
		const Phrase kept = was ? *was : Phrase();  // `out` may be what `was` points to
		const bool ok = genTune(out, w.key, harmKept(), genAsk(st, sd, amount, density, &kept, fresh), form);
		if (ok)
			genAfter(out, st, sd, kept);
		return ok;
	}
	/// (lot 25) A seed given back by hand on Session (core/SeedLaw.hpp; Chant.cpp sets it for that call): GEN draws as
	/// it did before the lot, the phrase that seed gave.
	bool genSeedBack = false;
	TuneAsk genAsk(int st, uint32_t sd, float amount, float density, const Phrase* was, bool fresh = false) const {
		const bool shaped = genShape && st == genShapeStyle;
		const Phrase& ph = slot[cur];
		TuneAsk a;
		a.st = st;
		a.seed = sd;
		a.variation = amount;
		a.density = density;
		a.mem = playedi(P_RATE) == 4 ? &hmem : nullptr;
		a.beat0 = origin >= 0 ? origin / core::kPPQN : -((-origin + core::kPPQN - 1) / core::kPPQN);
		a.div = shaped ? ph.div : -1;  // (lot 0812B) the shape asked
		a.lenSteps = shaped ? ph.length : 0;
		a.set = genSet;
		a.was = was;
		std::memcpy(a.form, genForm, sizeof(a.form));
		a.law = lawNow() ? 1 : 0;
		if (fresh)
			std::memcpy(a.avoid, lately.rhythm, sizeof(a.avoid));
		return a;
	}
	bool lawNow() const { return gw.on || gw.ready ? !gw.back : !genSeedBack; }  // the GEN being written keeps its own
	void genAfter(Phrase& out, int st, uint32_t sd, const Phrase& kept) const {
		// (lot 1212 styles) LIBERTE (Shift + New held + encoder 8), at least 50 % on FREE
		libertyPhrase(out, core::libertyDose(genLiberty, st == kStyleFree), sd);
		if (lawNow())  // (lot 25) notes that do not come at every pass, rolls
			livingPhrase(out, core::libertyDose(genLiberty, st == kStyleFree), st, sd);
		if (genInstr)  // (lot2012 chant3) JAZZ, FUNK, LO-FI: the sax, the trumpet or the vibraphone's phrase
			instrumentPhrase(out, w.key, genInstrument(st, sd));
		resolveChroma(out, w.key);  // (lot2012 schant) a chromatic note LIBERTE or a breath left alone: in the scale
		keepParts(kept, out);  // what KEEP keeps, note for note, whatever LIBERTE did
	}
	/// (chant2) GEN over several blocks: the module sets genSpread, then calls genStep() every 32 samples (a draft each,
	/// about 15 ms in all, 40 at most); the phrase waits for the bar (or lands) once written. The bar, or another
	/// gesture first: the best of those written (eight at least). genSpread off (the benches): at once.
	struct GenWork {
		TuneJob job;
		Phrase was, out;
		bool on = false, ready = false, land = false, own = false, autoX = false;
		bool back = false;  // (lot 25) genSeedBack when it was asked
		int into = -1, slot = 0, st = 0, again = 0;
		uint32_t sd = 1;
		float amount = 0.f, density = 0.5f;
		char label[24] = {}, form[5] = {};
	};
	GenWork gw;
	bool genSpread = false;
	/// `into`: a scene that does not play (rackGenInto), -1 the one that plays.
	void genBegin(int into) {
		gw.back = genSeedBack;
		gw.on = true;
		gw.land = false;
		gw.into = into;
		gw.slot = cur;
		gw.again = 0;
		gw.was = into >= 0 ? slot[into] : base();
		gw.job.begin(w.key, harmKept(), genAsk(gw.st, gw.sd, gw.amount, gw.density, &gw.was, gw.own));
	}
	void genStep() {
		if (gw.on && !gw.job.step())
			genDone(false);
	}
	void genFinishNow() {
		if (!gw.on)
			return;
		while (gw.job.drafts < 8 && gw.job.step()) {
		}
		genDone(true);
	}
	void genDone(bool now) {
		const bool ok = gw.job.end(gw.out, gw.form);
		if (ok)
			genAfter(gw.out, gw.st, gw.sd, gw.was);
		// A seed not asked for: an opening too near one of the last GENs is drawn again.
		if (ok && !now && gw.own && gw.again < 2 && lately.near(gw.out)) {
			gw.again++;
			gw.sd = nextSeed(gw.sd);
			gw.job.begin(w.key, harmKept(), genAsk(gw.st, gw.sd, gw.amount, gw.density, &gw.was, gw.own));
			return;
		}
		gw.on = false;
		if (!ok)
			return;
		if (gw.into >= 0) {
			if (gw.into != playing()) {
				std::memcpy(genForm, gw.form, sizeof(genForm));
				genInto(gw.into, gw.st, gw.sd, gw.out);
			}
			return;
		}
		if (gw.slot != cur)
			return;  // another scene plays: a change asked for the one left goes with it
		// The gesture goes on where it was, its words back (and those of the one that comes, when it ends this one)
		const int kindWas = xKind, styleWas = xStyle;
		const float amountWas = xAmount;
		const uint32_t seedWas = xSeed;
		const bool autoWas = autoX;
		char labelWas[24];
		std::snprintf(labelWas, sizeof(labelWas), "%s", xLabel);
		xStyle = gw.st;
		xAmount = gw.amount;
		xSeed = gw.sd;
		autoX = gw.autoX;
		std::snprintf(xLabel, sizeof(xLabel), "%s", gw.label);
		std::memcpy(genForm, gw.form, sizeof(genForm));
		gw.ready = true;
		transform(TNew);
		gw.ready = false;
		if (gw.land)
			land();
		xKind = kindWas;
		xStyle = styleWas;
		xAmount = amountWas;
		xSeed = seedWas;
		autoX = autoWas;
		std::snprintf(xLabel, sizeof(xLabel), "%s", labelWas);
	}
	/// (chant2) KEEP HOOK, ENDING: the first and the last quarter of `was` in `out` as they were.
	void keepParts(const Phrase& was, Phrase& out) const {
		if (!was.has() || was.length != out.length || was.div != out.div)
			return;
		const int sec = write::shapeSteps(was.length) / 4;
		if (genSet.keeps(GKP_HOOK))
			tune::putBack(was, 0, sec, out);
		if (genSet.keeps(GKP_ENDING))
			tune::putBack(was, 3 * sec, kMaxSteps, out);
	}
	/// (lot2012 chant3) "genInstr": GEN draws the instrument it writes for in JAZZ, FUNK and
	/// LO-FI (ChantWrite.hpp, genInstrument). A new CHANT; absent: GEN as before, to the note.
	bool genInstr = false;
	int lastInstr = GI_NONE;  // the instrument of the last GEN (its name on the display)
	int lastSub = 0;          // (lot2012 schant) the sub-genre the last GEN drew (its name on the display)
	/// (lot2012 canopee2) How many GEN drew an instrument (not saved): the NoteLink passes
	/// it with lastInstr (NoteFrame::instrGen), a guest takes that sound when it changes.
	uint16_t instrGen = 0;
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet), 0 = the style exact
	float amountNow() const { return xAmount >= 0.f ? (xAmount > 1.f ? 1.f : xAmount) : played(P_VARIATION); }
	/// What the display calls transform `t`: its name, "MUTATE 40%", "MUTATE
	/// NOTES 40%", "GEN SONG".
	void transformLabel(int t, char* out, size_t size) const {
		if (t == TMutate && mutKindNow() == MutAll)
			std::snprintf(out, size, "MUTATE %d%%", static_cast<int>(std::lround(amountNow() * 100.f)));
		else if (t == TMutate)
			std::snprintf(out, size, "MUTATE %s %d%%", kMutKindNames[mutKindNow()], static_cast<int>(std::lround(amountNow() * 100.f)));
		else if (t == TNew) {
			// (lot2012 chant3) "GEN JAZZ SAX"; (lot2012 schant) the sub-genre drawn: "GEN JAZZ BOSSA SAX"
			const char* sub = recipeName(genStyleNow(), lastSub);
			const char* ins = lastInstr > GI_NONE && lastInstr < GenInstrs ? kGenInstrNames[lastInstr] : "";
			std::snprintf(out, size, "GEN %s%s%s%s%s", style(genStyleNow()).name, sub[0] ? " " : "", sub, ins[0] ? " " : "", ins);
		}
		else if (t == TAnchor)
			std::snprintf(out, size, "MUTATE: back to the anchor");
		else if (t == THistory && xTake >= 0 && xTake < takesHeld)
			std::snprintf(out, size, "%d/%d %.22s", xTake + 1, takesHeld, takes[(takesAt - takesHeld + xTake + 2 * kGenHistory) % kGenHistory].label);
		else
			std::snprintf(out, size, "%s", t >= 0 && t < TCount ? kTransformNames[t] : "");
	}
	/// A transform of the row (VARY .. FILL, SEQ -), Continue, AGAIN, GEN
	/// (TNew) or MUTATE, on the next bar (at once, the clock stopped). `lo` ..
	/// `hi` >= 0 (steps held, 2026-10-27): a transform of the row acts on the
	/// notes that start in those steps only (ChantPhrase.hpp, spanCut); the
	/// rest of the phrase does not move. -1: the whole phrase, as ever.
	void transform(int t, int lo = -1, int hi = -1) {
		if (!gw.ready)
			genFinishNow();  // (chant2) a GEN still being written: it ends first
		if (t == TNew && genSpread && !gw.ready) {
			gw.own = !xSeed && !genSet.keeps(GKP_HOOK);
			gw.sd = xSeed ? xSeed : nextSeed(seed);
			gw.st = genStyleNow();
			gw.amount = amountNow();
			gw.density = played(P_DENSITY);
			gw.autoX = autoX;
			std::snprintf(gw.label, sizeof(gw.label), "%s", xLabel);
			clearX();
			genBegin(-1);
			return;
		}
		// (lot2012 retourB) Delete + New: what waits in this scene (a GEN, a MUTATE never
		// heard) goes first, its anchor as before; the anchor is what was heard.
		bool dropped = false;
		if (t == TAnchor && pending.on && pending.slot == cur && pending.what != TAnchor) {  // (History keeps what waited)
			dropPending();
			dropped = true;
		}
		const Phrase& whole = base();
		// The anchor before this change, kept while the change waits (anchorWas).
		const bool keepWas = !(anchorWas.on && anchorWas.slot == cur);
		Phrase aWasPh;
		bool aWasHas = false;
		uint32_t aWasMark = 0;
		if (keepWas) {
			aWasPh = anchor[cur];
			aWasHas = anchorHas[cur];
			aWasMark = anchorMark[cur];
		}
		bool span = lo >= 0 && t <= TSeqDown;
		if (span && hi < 0)
			hi = lo;  // one step
		else if (span && hi < lo) {
			int x = lo;
			lo = hi;
			hi = x;
		}
		Phrase cut, done;
		int spanLen = 0;
		if (span) {
			spanLen = spanLength(whole, lo, hi);
			if (spanLen <= 0) {
				sayf("%.10s STEPS %d-%d: past the end", kTransformNames[t], lo + 1, hi + 1);
				clearX();
				return;
			}
			spanCut(whole, lo, hi, cut);
		}
		const Phrase& in = span ? cut : whole;
		Phrase out;
		bool ok = false;
		float amount = amountNow();
		seed = xSeed ? xSeed : nextSeed(seed);
		const Style& st = style(genStyleNow());
		bool keepIt = true;
		// MUTATE, anchored (2026-11-03): the anchor of the scene, taken now when
		// the phrase is no longer what MUTATE wrote last (or there is none).
		bool anchorTaken = false;
		bool homeExact = false;  // (2026-12-10) Home every: home exactly
		leashNote[0] = 0;
		switch (t) {
			case TVary: ok = vary(in, out, w.key, w.harm, seed, amount); break;
			case TMutate: {
				if (!anchorStands(cur)) {
					anchor[cur] = whole;
					anchorTaken = true;
					homeCount.reset();  // (2026-12-10) a new home: Home every counts again
				}
				auto mut = [&](const Phrase& from, Phrase& o, uint32_t sd, float am) {
					return mutate(from, o, keptKind(mutKindNow()), w.key, w.harm, st, sd, am);  // (r1) Keep
				};
				// (2026-12-10) Home every: after that many DRIFTs, home exactly.
				const int every = core::homeEveryOf(homeEvery);
				// (lot1512 liste) DRIFT as on CANOPEE: New by hand stays a variation of the
				// anchor; only auto-MUTATE and MUTATE IN drift (handAnchor, a new CHANT;
				// absent in a patch of before: New by hand follows DRIFT, as it did).
				const bool autoDrift = this->autoDrift && (autoX || !handAnchor);
				if (autoDrift && homeCount.due(every)) {
					out = anchor[cur];
					ok = true;
					homeExact = true;
					homeCount.reset();
					core::homeEverySay(leashNote, sizeof(leashNote), every);
					break;
				}
				// (2026-12-10) DRIFT: from the phrase as it is (the last MUTATE), the
				// anchor kept as home (Delete + New); ANCHOR: from the anchor, as ever.
				ok = mut(autoDrift ? whole : anchor[cur], out, seed, amount);
				// (lot 25) One of the last eight again (LO-FI: 7 phrases in 40 New, TECHNO 10): drawn again, stronger
				// from the fifth try. A seed asked for stays what it is.
				if (!xSeed)
					for (int again = 1; again <= 8 && ok && mutatedLately(out); again++) {
						Phrase o;
						const uint32_t sd = nextSeed(hash(seed, 0x25A0u + static_cast<uint32_t>(again)));
						const float am = amount + (again > 4 ? 0.15f * static_cast<float>(again - 4) : 0.f);
						if (mut(autoDrift ? whole : anchor[cur], o, sd, am > 1.f ? 1.f : am)) {
							out = o;
							seed = sd;
						}
					}
				// (2026-12-10) The leash: a DRIFT further from home than it is not
				// kept; variations of home instead (the first within it; home when none).
				const float lim = core::leashOf(leash);
				if (ok && autoDrift && lim > 0.f) {
					const float d = phraseDistance(anchor[cur], out);
					if (d > lim + 1e-4f) {
						bool within = false;
						for (int k = 0; k < core::kLeashTries && !within; k++) {
							Phrase o;
							if (mut(anchor[cur], o, core::leashSeed(seed, k), amount * core::leashDose(k)) && phraseDistance(anchor[cur], o) <= lim + 1e-4f) {
								out = o;
								within = true;
							}
						}
						if (!within)
							out = anchor[cur];
						core::leashSay(leashNote, sizeof(leashNote), d);
					}
				}
				if (ok) {
					mutLast[mutAt] = phraseHash(out);
					mutAt = (mutAt + 1) % 8;
				}
				if (ok && autoDrift)
					homeCount.step();
				if (ok)
					keepParts(whole, out);  // (chant2) KEEP HOOK, ENDING
				break;
			}
			case TAnchor:
				if (!anchorStands(cur)) {
					clearX();
					sayf("%s", dropped ? "WAITING CANCELLED (no anchor)" : "MUTATE: no anchor yet (MUTATE 1st)");
					return;
				}
				if (anchor[cur] == whole) {
					clearX();
					sayf("%s", dropped ? "WAITING CANCELLED: at the anchor" : "MUTATE: at the anchor already");
					return;
				}
				out = anchor[cur];
				ok = true;
				break;
			case TAnswer: ok = answer(in, out, w.key, w.harm, seed, amount, !span); break;
			case TSeqUp: ok = sequence(in, out, 1); break;
			case TSeqDown: ok = sequence(in, out, -1); break;
			case TInvert: ok = invert(in, out); break;
			case TRetro: ok = retrograde(in, out); break;
			case TRhythm: ok = rhythm(in, out, st, seed); break;
			case TThin: ok = thin(in, out, w.key, w.harm, seed, amount); break;
			case TFill: ok = fill(in, out, w.key, seed, amount); break;
			case TContinue:
				source = proposing ? source : in;
				ok = continuePhrase(source, out, w.key, w.harm, st, seed, amount, played(P_DENSITY));
				keepIt = !proposing;
				proposing = ok;
				break;
			case TAgain:
				if (!proposing) {
					sayf("AGAIN: press CONTINUE first");
					clearX();
					return;
				}
				ok = continuePhrase(source, out, w.key, w.harm, st, seed, amount, played(P_DENSITY));
				keepIt = false;
				break;
			case TNew:
				// (dekel melodie, 2026-11-17) the writer (ChantWrite.hpp): the chords
				// heard (hmem), a motif, a form, a contour, a cadence.
				if (gw.ready) {  // (chant2) written over the last blocks
					out = gw.out;
					ok = true;
				}
				else
					ok = genPhrase(out, genStyleNow(), seed, amount, played(P_DENSITY), &whole, genForm, !xSeed && !genSet.keeps(GKP_HOOK));
				// (chant2) A seed not asked for: an opening too near one of the last GENs is drawn again.
				if (!gw.ready && !xSeed && !genSet.keeps(GKP_HOOK))
					for (int again = 0; ok && again < 2 && lately.near(out); again++) {
						seed = nextSeed(seed);
						ok = genPhrase(out, genStyleNow(), seed, amount, played(P_DENSITY), &whole, genForm, true);
					}
				if (ok)
					lately.keep(out);
				lastInstr = genInstr ? genInstrument(genStyleNow(), seed) : static_cast<int>(GI_NONE);  // (lot2012 chant3)
				lastSub = recipeOf(genStyleNow(), seed);  // (lot2012 schant)
				if (ok && lastInstr > GI_NONE && lastInstr < GenInstrs)
					instrGen = static_cast<uint16_t>(instrGen == 0xFFFFu ? 1u : instrGen + 1u);  // (lot2012 canopee2) the guest's cue
				if (ok)
					keepMerge(keepPart, whole, out);  // (r1) Keep
				break;
			case THistory:  // (chant2) one of what GEN and MUTATE wrote, with the settings of that moment
				if (xTake >= 0 && xTake < takesHeld) {
					out = take(xTake).ph;
					takeSet = take(xTake).set;  // with the phrase, when it lands
					std::memcpy(takeForm, take(xTake).form, sizeof(takeForm));
					ok = true;
				}
				break;
			default: break;
		}
		char label[32];
		transformLabel(t, label, sizeof(label));
		if (!ok) {
			if (anchorTaken)
				anchorHas[cur] = false;  // nothing written: no anchor kept for it
			if (span)
				sayf("%s %d-%d: nothing to do", label, lo + 1, hi + 1);
			else
				sayf("%s: nothing to do here", label);
			clearX();
			return;
		}
		// (crash test, 17/11) A transform that leaves the phrase as it is (SEQ +
		// pressed again, THIN at its last notes, FILL full) says so instead of
		// taking an Undo step for nothing.
		if (!span && out == whole && t != TContinue && t != TAgain && t != TNew && t != THistory) {
			if (anchorTaken)
				anchorHas[cur] = false;
			sayf("%s: nothing to do here", label);
			clearX();
			return;
		}
		if (span) {
			spanPaste(whole, lo, hi, out, spanLen, done);
			out = done;
		}
		// (SONS2 voix) SING: GEN gives every note its vowel, MUTATE those without.
		if (sing && (t == TNew || (t == TMutate && !homeExact)))
			singPhrase(out, seed ^ phraseHash(out), t == TNew);  // (FIX2) the phrase's own notes in the seed too
		// (lot2012 retourB) What waited in another scene goes (one change waits): its
		// anchor back; this scene's anchor of before kept until the change lands.
		if (anchorWas.on && anchorWas.slot != cur)
			anchorWasPut();
		if (keepWas && !anchorWas.on) {
			anchorWas.on = true;
			anchorWas.slot = cur;
			anchorWas.ph = aWasPh;
			anchorWas.has = aWasHas;
			anchorWas.mark = aWasMark;
		}
		// The anchor: MUTATE and the way back keep it (the mark of what they
		// wrote); GEN writes a new one; any other transform lets the phrase be
		// its own anchor at the next MUTATE (its mark no longer matches).
		if (t == TMutate || t == TAnchor) {
			anchorHas[cur] = true;
			anchorMark[cur] = phraseHash(out);
		}
		else if (t == TNew || t == THistory) {
			anchor[cur] = out;
			anchorHas[cur] = true;
			anchorMark[cur] = phraseHash(out);
		}
		if (t == TAnchor || t == TNew || t == THistory)
			homeCount.reset();  // (2026-12-10) home, or a new one: Home every counts again
		if ((t == TNew || t == TMutate) && !autoX) {  // (chant2) History: the hand's phrase first when it is not there
			takeHand(whole);
			takeKeep(out, label);
		}
		// Several presses before the bar: one undo step for what waits.
		// (2026-12-10) Automatic only while nothing of the hand waits with it.
		bool autoRun = autoX && !(pending.on && pending.slot == cur && !pending.autoRun);
		if (pending.on && pending.slot == cur)
			keepIt = keepIt || pending.keep;
		pending.autoRun = autoRun;
		pending.on = true;
		pendSerial++;  // (lot2012 retourD) asked now (Chant.cpp's rack relays read it)
		pending.slot = cur;
		pending.keep = keepIt;
		pending.what = t;
		pending.ph = out;
		std::snprintf(pendingLabel, sizeof(pendingLabel), "%s", t == TAnchor ? "ANCHOR" : label);
		std::snprintf(pendingNote, sizeof(pendingNote), "%s", t == TMutate ? leashNote : "");  // (2026-12-10)
		std::snprintf(pendingUndo, sizeof(pendingUndo), "%s", xLabel[0] ? xLabel : pendingLabel);
		lastTransform = t;
		lastLanded = false;
		pendingLo = span ? lo : -1;
		pendingHi = span ? hi : -1;
		clearX();
		// (r1) The rule of every machine: on the bar while CHANT plays (the clock
		// running, PLAY on, a phrase in the slot); at once otherwise (it waited
		// for the bar whenever the clock ran, CHANT silent or not).
		if (!chantPlays())
			land();
		else if (span)
			sayf("%s STEPS %d-%d: on the bar", label, lo + 1, hi + 1);
		else if (t == TAnchor)
			sayf("BACK TO THE ANCHOR: on the bar");
		else if (pendingNote[0])
			sayf("%s", pendingNote);  // (2026-12-10) the leash pulled, or home again
		else
			sayf("%s: on the bar", label);
	}
	bool chantPlays() const { return w.running && playOn && sounds(); }
	uint32_t pendSerial = 0;  // (lot2012 retourD) one more at each change asked for the bar
	char pendingUndo[24] = {};  // the name of its entry of Undo (the rack's label, else the display's)
	void clearX() {
		autoX = false;
		xKind = xStyle = -1;
		xAmount = -1.f;
		xSeed = 0;
		xLabel[0] = 0;
	}
	int pendingLo = -1, pendingHi = -1;  // the span of the transform that waits (-1: the whole phrase)
	void land() {
		if (!pending.on)
			return;
		pending.on = false;
		const char* label = pendingLabel[0] ? pendingLabel : kTransformNames[pending.what < TCount ? pending.what : 0];
		// (2026-12-10) A run of automatic changes (GEN IN, MUTATE IN, Every) with
		// nothing else kept between them: one entry, the state before the run
		// (Undo = back to before it; the hand's sixteen are not flooded).
		if (pending.keep && pending.autoRun && undo.count > 0 && undo.serial == autoUndo)
			bump++;
		// (chant2) History turned on, nothing else kept between: one entry, the phrase before the turn.
		else if (pending.keep && pending.what == THistory && undo.count > 0 && undo.serial == historyUndo)
			bump++;
		else if (pending.keep) {
			keep(pendingUndo[0] ? pendingUndo : label);
			autoUndo = pending.autoRun ? undo.serial : ~0u;
			historyUndo = pending.what == THistory ? undo.serial : ~0u;
		}
		else
			bump++;
		anchorWas.on = false;  // (lot2012 retourB) heard now: its anchor stands
		const int offWas = slot[cur].offset, loopWas = slot[cur].loopTicks();
		slot[pending.slot] = pending.ph;
		offsetFrom(offWas, loopWas);  // (corr3) GEN after a take: on the bar again
		if (pending.what == THistory) {
			genSet = takeSet;
			std::memcpy(genForm, takeForm, sizeof(genForm));
		}
		lastLanded = true;
		if (pendingLo >= 0)
			sayf("%s STEPS %d-%d (Undo = back)", label, pendingLo + 1, pendingHi + 1);
		else if (pending.what == TAnchor)
			sayf("BACK TO THE ANCHOR (Undo = back)");
		else if (pending.what == TMutate && pendingNote[0])
			sayf("%s", pendingNote);  // (2026-12-10) the leash pulled, or home again
		else if (pending.what == TNew || pending.what == TMutate || pending.what == THistory)
			sayf("%s (Undo = back)", label);
		else
			sayf("%s%s", label, proposing ? ": KEEP, AGAIN or UNDO" : "");
	}
	// --- GEN and MUTATE for the rack (2026-11-03) -------------------------------------
	// A second wave will GEN / MUTATE the whole rack from the Session page: these
	// are CHANT's, plain functions of the core, on the audio thread, nothing
	// allocated; on the next bar while the clock runs (at once when stopped),
	// one entry of Undo named `label`. `seed` 0 = CHANT draws its own (the same
	// seed = the same phrase); `style` / `kind` -1 = CHANT's own (+ STYLE);
	// `amount` < 0 = Variation. MUTATE is anchored as New's; an empty phrase is
	// GEN'd instead.
	void rackGen(uint32_t sd, int st, float amount, const char* label) {
		if (flowOwn()) {  // (chant2)
			flowNew(true, sd ? sd : 1u);
			return;
		}
		xSeed = sd;
		xStyle = st;
		xAmount = amount;
		std::snprintf(xLabel, sizeof(xLabel), "%s", label ? label : "");
		transform(TNew);
	}
	/// (lot 0812C, genrack) The rack's GEN into scene `s` that does not play
	/// (Session, the scene held): GEN's phrase of style `st` (-1 its own) at
	/// the rack's seed written into that scene at once (its new anchor), never
	/// launched; one entry of Undo. False: `s` plays (the caller GENs what plays).
	bool rackGenInto(int s, uint32_t sd, int st, float amount) {
		if (s < 0 || s >= kSlots || s == playing())
			return false;
		const int sty = st >= 0 && st < kStyles ? st : playedi(P_STYLE);
		seed = sd ? sd : nextSeed(seed);
		const float am = amount >= 0.f ? (amount > 1.f ? 1.f : amount) : played(P_VARIATION);
		if (genSpread) {
			genFinishNow();
			gw.own = false;
			gw.sd = seed;
			gw.st = sty;
			gw.amount = am;
			gw.density = played(P_DENSITY);
			genBegin(s);
			return true;
		}
		Phrase out;
		if (!genPhrase(out, sty, seed, am, played(P_DENSITY), &slot[s], genForm)) {
			sayf("GEN %s: nothing to write", session::sceneTag(s));
			return true;
		}
		genInto(s, sty, seed, out);
		return true;
	}
	void genInto(int s, int sty, uint32_t seed, Phrase& out) {
		if (sing)
			singPhrase(out, seed ^ phraseHash(out), true);
		char what[24];
		std::snprintf(what, sizeof(what), "rack GEN %s", session::sceneTag(s));
		keep(what);
		slot[s] = out;
		anchor[s] = out;
		anchorHas[s] = true;
		anchorMark[s] = phraseHash(out);
		sayf("GEN %s > %s (not played)", style(sty).name, session::sceneTag(s));
	}
	void rackMutate(uint32_t sd, int kind, float amount, const char* label) {
		if (flowOwn()) {  // (corr3) as rackGen: the phrase under FLOW stays
			flowNew(false, sd, amount);
			return;
		}
		xSeed = sd;
		xKind = kind;
		xAmount = amount;
		std::snprintf(xLabel, sizeof(xLabel), "%s", label ? label : "");
		transform(now().has() || base().has() ? static_cast<int>(TMutate) : static_cast<int>(TNew));
	}

	// --- the recorder --------------------------------------------------------------------------
	void recToggle() {
		if (stepView() && !w.running) {
			// STEP RECORD: each key writes the cursor's step and goes on.
			stepRec = !stepRec;
			stepRecKept = false;
			if (!stepRec)
				sayf("STEP REC: off");
			return;
		}
		if (rec.on) {
			recFinish(w.tick);
			return;
		}
		if (rec.armed) {
			rec.armed = false;
			sayf("RECORD: off");
			return;
		}
		if (!w.running) {
			sayf("RECORD: Play first (Clip=step rec)");
			return;
		}
		rec.slot = cur;
		rec.count = 0;
		rec.open = -1;
		if (slot[cur].has() && playOn) {
			keep("overdub");
			rec.on = rec.overdub = true;
			sayf("RECORD: overdub phrase %s", session::sceneTag(cur));
		}
		else {
			rec.armed = true;
			rec.overdub = false;
			if (w.fixedBars > 0)
				sayf("RECORD: play, %d bar%s", w.fixedBars, w.fixedBars > 1 ? "s" : "");
			else
				sayf("RECORD: play, Record = end");
		}
	}
	int gridTicks() const { return core::kRepeatRateTicks[gridIndex & 7]; }
	// --- (reanalyse 4, manques) CAPTURE: Shift + Record ------------------------------------------
	// The notes played with Record off, the clock running, in a ring; Shift +
	// Record makes the phrase of them as Record would have: from the first note
	// after a bar of silence or more (the newest not older than two bars).
	static constexpr int kCapNotes = 128;
	RecNote capNotes[kCapNotes];
	int capHead = 0, capCount = 0;
	const RecNote& capAt(int i) const { return capNotes[(capHead - capCount + i + kCapNotes) % kCapNotes]; }
	void capNoteOn(int pitch, int vel, int orn) {
		capNotes[capHead] = {w.tick, -1, pitch, vel, orn};
		capHead = (capHead + 1) % kCapNotes;
		if (capCount < kCapNotes)
			capCount++;
	}
	void capNoteOff(int pitch) {
		for (int i = capCount - 1; i >= 0; i--) {
			RecNote& n = capNotes[(capHead - capCount + i + kCapNotes) % kCapNotes];
			if (n.pitch == pitch && n.off < 0) {
				n.off = w.tick;
				return;
			}
		}
	}
	void capture() {
		// (chant2) FLOW plays and no hand did lately: what it just played
		if (flows() && !(w.running && capCount > 0 && w.tick - capAt(capCount - 1).on <= 2 * core::kTicksPerWhole)) {
			flowKeep();
			return;
		}
		if (!w.running) {
			sayf("CAPTURE: play, then Shift+Rec");
			return;
		}
		int start = -1;
		if (capCount > 0 && w.tick - capAt(capCount - 1).on <= 2 * core::kTicksPerWhole) {
			start = capCount - 1;
			for (int i = capCount - 2; i >= 0; i--) {
				if (capAt(i + 1).on - capAt(i).on >= core::kTicksPerWhole)
					break;
				start = i;
			}
		}
		if (start < 0) {
			sayf("CAPTURE: nothing played lately");
			return;
		}
		rec.slot = cur;
		rec.overdub = false;
		rec.armed = false;
		rec.on = true;
		rec.origin = capAt(start).on;
		rec.count = 0;
		rec.open = -1;
		for (int i = start; i < capCount && rec.count < kMaxNotes; i++)
			rec.n[rec.count++] = capAt(i);
		capCount = 0;
		releasePhrase();
		recFinish(w.tick);  // says "RECORD: phrase n, b bars"
	}
	void recNoteOn(int pitch, int vel, int orn) {

		int64_t t = w.tick;
		if (rec.armed && !rec.on) {
			// The first note IS the start of the phrase (on the grid when Quantize records).
			int g = gridTicks();
			rec.origin = recQuant ? ((t + g / 2) / g) * g : t;
			rec.armed = false;
			rec.on = true;
			rec.overdub = false;
			rec.count = 0;
			rec.open = -1;
			releasePhrase();
		}
		if (!rec.on)
			return;
		if (rec.overdub) {
			Phrase& ph = slot[rec.slot];
			int L = ph.loopTicks();
			int64_t rel = theory::floorMod(static_cast<int>((t - origin) % L), L);
			if (recQuant)
				rel = ((rel + gridTicks() / 2) / gridTicks()) * gridTicks() % L;
			int st = ph.stepTicks();
			int step = static_cast<int>((rel + st / 2) / st) % ph.length;
			Note n;
			n.start = static_cast<uint8_t>(step);
			n.len = 1;
			int d, c;
			w.key.fromPitch(pitch - 12 * octave(), d, c);
			n.degree = static_cast<int8_t>(d - playedi(P_TRANSPOSE));
			n.chroma = static_cast<int8_t>(c);
			n.vel = static_cast<uint8_t>(vel);
			n.orn = static_cast<uint8_t>(orn);
			ph.put(n);
			ph.fit();
			rec.open = step;
			return;
		}
		if (rec.open >= 0 && rec.n[rec.open].off < 0)
			rec.n[rec.open].off = t;
		if (rec.count >= kMaxNotes)
			return;
		rec.n[rec.count] = {t, -1, pitch, vel, orn};
		rec.open = rec.count++;
	}
	void recNoteOff(int pitch) {
		if (!rec.on || rec.open < 0)
			return;
		if (rec.overdub) {
			Phrase& ph = slot[rec.slot];
			int i = ph.find(rec.open);
			if (i >= 0) {
				int st = ph.stepTicks();
				int L = ph.loopTicks();
				int64_t rel = theory::floorMod(static_cast<int>((w.tick - origin) % L), L);
				int end = static_cast<int>((rel + st / 2) / st);
				int len = end - ph.n[i].start;
				if (len < 1)
					len += ph.length;
				ph.n[i].len = static_cast<uint8_t>(len < 1 ? 1 : (len > kMaxSteps ? kMaxSteps : len));
				ph.fit();
			}
			rec.open = -1;
			return;
		}
		if (rec.n[rec.open].pitch == pitch && rec.n[rec.open].off < 0) {
			rec.n[rec.open].off = w.tick;
			rec.open = -1;
		}
	}
	/// The length of the phrase being recorded if it ends at `t`, in bars:
	/// Fixed Length, else the whole bars up to the last note struck.
	int recBars(int64_t t) const {
		if (w.fixedBars > 0)
			return w.fixedBars > 16 ? 16 : w.fixedBars;
		int64_t last = -1;
		for (int i = 0; i < rec.count; i++)
			last = rec.n[i].on - rec.origin > last ? rec.n[i].on - rec.origin : last;
		if (last < 0)
			last = t - rec.origin - 1;
		int bars = static_cast<int>(last / core::meter::ticksPerBar()) + 1;
		bool openNote = rec.open >= 0 && rec.n[rec.open].off < 0;
		int heldBars = static_cast<int>((t - rec.origin + core::meter::ticksPerBar() / 2) / core::meter::ticksPerBar());
		if (openNote && heldBars > bars)
			bars = heldBars;
		return bars < 1 ? 1 : (bars > 16 ? 16 : bars);
	}
	void recFinish(int64_t t) {
		if (rec.overdub) {
			rec.on = rec.overdub = false;
			rec.open = -1;
			sayf("RECORD: phrase %s overdubbed", session::sceneTag(rec.slot));
			return;
		}
		rec.on = false;
		if (rec.count == 0) {
			sayf("RECORD: nothing played");
			return;
		}
		keep("recording");  // the phrase is written only now: one entry, none for an empty take
		int bars = recBars(t);
		int total = bars * core::meter::ticksPerBar();
		// (lot 1212, longueurs) FREE takes (Fixed Length + Record): the phrase ends
		// where Record went off, on the nearest step (Fixed Length still wins).
		const bool free = w.takeFree && w.fixedBars <= 0 && t > rec.origin;
		if (free)
			total = static_cast<int>(std::min<int64_t>(t - rec.origin, 16 * core::meter::ticksPerBar()));
		Phrase ph;
		int div = slot[rec.slot].div;
		static const int kCoarser[kDivisions] = {1, 3, 3, 4, 4};
		while (total / kDivTicks[div] > kMaxSteps && div != 4)
			div = kCoarser[div];
		ph.div = static_cast<uint8_t>(div);
		int st = ph.stepTicks();
		if (free) {
			int steps = (total + st / 2) / st;
			total = (steps < 1 ? 1 : (steps > kMaxSteps ? kMaxSteps : steps)) * st;
		}
		ph.length = static_cast<uint8_t>(total / st > kMaxSteps ? kMaxSteps : total / st);
		ph.offset = static_cast<int16_t>(rec.origin % ph.loopTicks());
		for (int i = 0; i < rec.count; i++) {
			const RecNote& r = rec.n[i];
			int64_t rel = r.on - rec.origin;
			if (recQuant)
				rel = ((rel + gridTicks() / 2) / gridTicks()) * gridTicks();
			if (rel < 0 || rel >= total)
				continue;
			int step = static_cast<int>((rel + st / 2) / st);
			if (step >= ph.length)
				step = ph.length - 1;
			int micro = static_cast<int>(rel - static_cast<int64_t>(step) * st);
			int64_t off = r.off >= 0 ? r.off : t;
			int len = static_cast<int>((off - r.on + st / 2) / st);
			Note n;
			n.start = static_cast<uint8_t>(step);
			n.len = static_cast<uint8_t>(len < 1 ? 1 : (len > kMaxSteps ? kMaxSteps : len));
			n.micro = static_cast<int8_t>(recQuant && gridTicks() >= st ? 0 : micro);
			int d, c;
			w.key.fromPitch(r.pitch - 12 * octave(), d, c);
			n.degree = static_cast<int8_t>(d - playedi(P_TRANSPOSE));
			n.chroma = static_cast<int8_t>(c);
			n.vel = static_cast<uint8_t>(r.vel < 1 ? 1 : (r.vel > 127 ? 127 : r.vel));
			n.orn = static_cast<uint8_t>(r.orn);
			ph.put(n);
		}
		ph.fit();
		slot[rec.slot] = ph;
		slotName[rec.slot][0] = 0;
		cur = rec.slot;
		origin = rec.origin;  // it plays in its place: its first note started its first pass
		playOn = true;
		queued = -1;
		dropPending();  // (lot2012 retourB)
		proposing = false;
		if (free)
			sayf("RECORD: phrase %s, %d steps", session::sceneTag(rec.slot), static_cast<int>(ph.length));
		else
			sayf("RECORD: phrase %s, %d bar%s", session::sceneTag(rec.slot), bars, bars > 1 ? "s" : "");
	}
	void quantize() {
		Phrase& ph = slot[cur];
		if (!ph.has()) {
			sayf("QUANTIZE: no phrase here");
			return;
		}
		keep("quantize");
		// (corr3) A take starts where its first note fell: that too, on the grid of the bar.
		const int gt = gridTicks(), bar = core::meter::ticksPerBar(), L = ph.loopTicks();
		const auto snap = [&](int rel) { return std::min((rel + gt / 2) / gt * gt, bar); };
		if (L > 0 && ph.offset % L != 0) {
			const int64_t b0 = core::meter::barStart(origin);
			if (origin >= b0)
				origin = b0 + snap(static_cast<int>(origin - b0));
			const int off = ph.offset % L;
			ph.offset = static_cast<int16_t>((off / bar * bar + snap(off % bar)) % L);
		}
		int g = gridTicks() / ph.stepTicks();
		if (g < 1)
			g = 1;
		for (int i = 0; i < ph.count; i++) {
			ph.n[i].micro = 0;
			int s = ((ph.n[i].start + g / 2) / g) * g;
			ph.n[i].start = static_cast<uint8_t>(s >= ph.length ? ph.length - 1 : s);
		}
		ph.fit();
		sayf("QUANTIZE: phrase %.6s to %.6s", session::sceneTag(cur), core::kRepeatRateNames[gridIndex & 7]);
	}
	void doublePhrase() {
		Phrase& ph = slot[cur];
		if (!ph.has() || 2 * ph.length > kMaxSteps || 2 * ph.count > kMaxNotes) {
			sayf(ph.has() ? "DOUBLE: the phrase is too long" : "DOUBLE: no phrase here");
			return;
		}
		keep("double");
		int c = ph.count;
		for (int i = 0; i < c; i++) {
			ph.n[c + i] = ph.n[i];
			ph.n[c + i].start = static_cast<uint8_t>(ph.n[i].start + ph.length);
		}
		ph.count = static_cast<uint8_t>(2 * c);
		ph.length = static_cast<uint8_t>(2 * ph.length);
		ph.fit();
		sayf("DOUBLE: phrase %s, %d steps", session::sceneTag(cur), ph.length);
	}

	// --- notes out ---------------------------------------------------------------------------------
	float velocity(int raw) const {
		float v = static_cast<float>(raw) / 127.f;
		float curve = eff(P_VEL_CURVE);
		v = 0.8f + (v - 0.8f) * curve;
		return v < 0.05f ? 0.05f : (v > 1.f ? 1.f : v);
	}
	void melodyOn(int pitch, float vel, bool legato, int orn, bool strong, int lenSteps, int step) {
		int d, c;
		w.key.fromPitch(pitch, d, c);
		int upS = w.key.pitch(d + 1) - w.key.pitch(d), downS = w.key.pitch(d - 1) - w.key.pitch(d);
		mel.on(pitch, vel, legato, eff(P_GLIDE), orn, upS, downS, eff(P_ORN_SPEED));
		melPitch = pitch;
		int cm = counterMode();
		if (cm == CtrAnswer && ansOff >= 0) {
			ctr.off();  // (dekel melodie) the melody is back: the answer stops
			ansOff = -1;
		}
		if (cm != CtrOff && Counter::plays(cm, strong, lenSteps)) {
			int cp = counter.pitchFor(pitch, strong, w.key, w.harm, cm, seed) + 12 * effi(P_COUNTER_OCT);
			ctr.on(cp, vel * eff(P_COUNTER_MIX), legato, eff(P_GLIDE), OrnNone, 2, -2, 0.5f);
			ctrPitch = cp;
			if (step >= 0 && step < kMaxSteps) {
				int cd, cc;
				w.key.fromPitch(cp - 12 * octave(), cd, cc);
				ctrDegreeAt[step] = cd;
			}
		}
		else if (cm == CtrOff)
			ctr.off();
		bassFor(pitch, vel, strong, step);
	}
	void melodyOff() {
		mel.off();
		ctr.off();
	}
	/// (dekel melodie, 2026-11-17) Ctr Mode ANSWER: on step `s` of the phrase
	/// that plays, in a silence of the melody, the note it echoes (answerNote).
	/// (lot 0612, answer) As SOURCE 3/3 ANSWER sets it; `pass`: the pass of the
	/// phrase (the dice of Chance).
	int64_t ansOff = -1;
	AnswerSet answerSet(uint32_t pass) const {
		AnswerSet a;
		a.kind = playedi(P_ANS_KIND);
		a.interval = playedi(P_ANS_INTERVAL);
		a.delay = playedi(P_ANS_DELAY);
		a.gap = playedi(P_ANS_GAP);
		a.prob = played(P_ANS_PROB);
		a.seed = seed;
		a.pass = pass;
		return a;
	}
	void answerAt(const Phrase& ph, int s, int64_t t, int st, uint32_t pass = 0) {
		if (counterMode() != CtrAnswer || nHeld > 0 || s < 0)
			return;
		const AnswerSet as = answerSet(pass);
		// (lot 0812F gensons) a dense phrase (no silence as long as Silence): it
		// answers on the next bar, over the melody (answerDenseNote); the others as before
		const bool dense = answerDense(ph, as);
		if (mel.want && !dense)
			return;
		int d = 0, l = 1, v = 100;
		if (!(dense ? answerDenseNote(ph, s, as, w.key, w.harm, d, l, v) : answerNote(ph, s, as, w.key, w.harm, d, l, v)))
			return;
		Note n;
		n.degree = static_cast<int8_t>(d);
		int pitch = notePitch(n) + 12 * effi(P_COUNTER_OCT);
		ctr.on(pitch, velocity(v) * eff(P_COUNTER_MIX), false, eff(P_GLIDE), OrnNone, 2, -2, 0.5f);
		ctrPitch = pitch;
		ansOff = t + static_cast<int64_t>(l) * st - 1;
		if (s < kMaxSteps)
			ctrDegreeAt[s] = d + 7 * effi(P_COUNTER_OCT);
	}
	/// The derived bass (P_BASS_MODE), from a note of the melody. ROOT: the root
	/// of the chord (the tonic without one), struck on the half bars, when the
	/// root changes or when it is silent. LINE: the melody on the beats, a note
	/// of the chord, in the bass's octave.
	void bassFor(int pitch, float vel, bool strong, int step) {
		int mode = playedi(P_BASS_MODE);
		if (mode == 0)
			return;
		int oct = effi(P_BASS_OCT);
		int target;
		if (mode == 1) {
			target = theory::floorMod(w.harm.rootPc(w.key), 12) + 12 * oct;
			int half = slot[cur].barSteps() / 2 > 0 ? slot[cur].barSteps() / 2 : 8;
			bool due = !bass.want || target != bassPitch || (strong && (step < 0 || step % half == 0));
			if (!due)
				return;
		}
		else {
			if (!strong && bass.want)
				return;
			int pp = pitch;
			if (!w.harm.isStable(w.key, pp))
				for (int d = 1; d <= 6; d++) {
					if (w.harm.isStable(w.key, pp - d)) {
						pp -= d;
						break;
					}
					if (w.harm.isStable(w.key, pp + d)) {
						pp += d;
						break;
					}
				}
			target = theory::floorMod(pp, 12) + 12 * oct;
		}
		bass.on(target, vel * eff(P_BASS_LEVEL), false, 0.f, OrnNone, 2, -2, 0.5f);
		bassPitch = target;
		bassIdle = 0;
	}
	/// A hand note (a pad of the keyboard, or the cable: row -1).
	void handOn(int row, int col, int value) { keyPlayed(row, col, padPitch(row, col), value); }
	/// A key of the hand, a pad's or a MIDI keyboard's: the pen has its note, the next step written gets it.
	void keyPlayed(int row, int col, int pitch, int value) {
		penFrom(pitch, value);
		handOnPitch(row, col, pitch, value);
	}
	void handOnPitch(int row, int col, int pitch, int value) {
		int vel = accent ? 127 : value;
		bool legato = nHeld > 0;
		if (nHeld < 8)
			held[nHeld++] = {row, col, pitch, vel};
		int orn = shift ? 1 + playedi(P_ORNAMENT) : OrnNone;
		curLocks.clear();  // the hand plays the settings as they are
		glide.stop();      // (lot 0812F)
		melodyOn(pitch, velocity(vel), legato, orn, true, 4, -1);
		pressure = 0.f;
		if (rec.on || rec.armed)
			recNoteOn(pitch, vel, orn);
		else if (w.running)
			capNoteOn(pitch, vel, orn);  // (reanalyse 4) for CAPTURE
	}
	void handOff(int row, int col) {
		int at = -1;
		for (int i = 0; i < nHeld; i++)
			if (held[i].row == row && held[i].col == col)
				at = i;
		if (at < 0)
			return;
		int pitch = held[at].pitch;
		for (int i = at; i < nHeld - 1; i++)
			held[i] = held[i + 1];
		nHeld--;
		if (rec.on)
			recNoteOff(pitch);
		else
			capNoteOff(pitch);  // (reanalyse 4) for CAPTURE
		if (hold)
			return;
		if (nHeld > 0) {
			const Held& h = held[nHeld - 1];
			melodyOn(h.pitch, velocity(h.vel), true, OrnNone, false, 1, -1);
		}
		else {
			melodyOff();
			if (!w.running)
				bass.off();
		}
	}
	/// (lot36) PANIC of the window: LATCH off, no note held in the machines that play it; the phrase goes on.
	void hush() {
		releaseHand();
		releasePhrase();
		ansOff = -1;
	}
	void releaseHand() {
		nHeld = 0;
		hold = false;
		melodyOff();
		bass.off();
	}
	/// The V/OCT and GATE inputs, every sample: a gate that rises is a key, a
	/// new semitone under the gate a key played legato, the gate down lets go.
	void cvIn(bool gate, float volts, float vel = 0.8f) {
		int pitch = static_cast<int>(std::lround(volts * 12.f));
		if (gate && (!cvGate || pitch != cvPitch)) {
			if (cvGate)
				handOff(-1, 0);
			cvPitch = pitch;
			cvGate = true;
			if (stepRec && stepView())
				stepRecWrite(pitch, static_cast<int>(vel * 127.f));
			handOnPitch(-1, 0, pitch, static_cast<int>(vel * 127.f));
		}
		else if (!gate && cvGate) {
			cvGate = false;
			handOff(-1, 0);
		}
	}

	// --- (lot 1512, verrous) a condition by lock ----------------------------------------------
	/// What the conditions of each note's locks decided at its first strike (a
	/// bit a place: the locks off), its ratchet then (0: none decided yet), and
	/// for FREEZE the locks with a condition decided on the last pass and those
	/// that played; `lockNote`: the note as its locks play.
	uint8_t lockOffAt[kMaxNotes] = {}, ratchAt[kMaxNotes] = {}, lockSeenAt[kMaxNotes] = {}, lockPlayedAt[kMaxNotes] = {};
	Note lockNote;
	static bool locksDecide(const Locks& l) { return l.anyCond() || l.has(kLockRatch) || l.has(kLockVel); }
	/// The locks of `l` whose condition fails on pass `pass` (FILL, PRE given).
	static uint8_t locksOff(const Locks& l, int64_t pass, bool fill, bool pre) {
		uint8_t off = 0;
		for (int k = 0; k < Locks::kMax; k++)
			if (l.id[k] >= 0 && l.cond[k] && !condition(l.cond[k], pass, fill, pre))
				off = static_cast<uint8_t>(off | (1u << k));
		return off;
	}
	/// `n` as its locks play with `off`: the locks off taken out, RATCH / VEL that
	/// play in the note's own place (and out of the list: they are no setting).
	static void noteAsPlayed(const Note& n, uint8_t off, Note& out) {
		out = n;
		for (int k = 0; k < Locks::kMax; k++) {
			const int id = n.locks.id[k];
			if (id < 0)
				continue;
			if (pseudoLock(id)) {
				if (!((off >> k) & 1u)) {
					const int b = pseudoByte(n.locks.value[k]);
					if (id == kLockRatch)
						out.ratch = static_cast<uint8_t>(b < 1 ? 1 : (b > kMaxRatchet ? kMaxRatchet : b));
					else
						out.vel = static_cast<uint8_t>(b < 1 ? 1 : (b > 127 ? 127 : b));
				}
				out.locks.id[k] = -1;
			}
			else if ((off >> k) & 1u)
				out.locks.id[k] = -1;
		}
	}
	/// The strikes of note `i` (a RATCH lock: as its first strike decided).
	int ratchOf(const Note& n, int i) const {
		const int base = n.ratch > 1 ? n.ratch : 1;
		return i >= 0 && i < kMaxNotes && ratchAt[i] && n.locks.has(kLockRatch) ? ratchAt[i] : base;
	}

	// --- (lot2012 chant, A) Density live ------------------------------------------------------
	// The Density knob heard at once on the phrase that plays, nothing written:
	// under 50 % the weak notes (off the strong beats, soft) are left out first
	// (0 %: the strongest quarter), over it repeats and passing notes in the scale
	// come into the gaps, the strongest places first (100 %: every step). 50 %
	// = the phrase as written. The same value plays the same notes (no dice per
	// pass). (lot2012 chant2) The neutral is 50 % for every phrase, generated
	// or not: a GEN at 20 % gives a sparse phrase the knob left at 20 % thins
	// further. `densLive` false (a patch of before whose Density was not 50 %, a
	// Core alone): the knob serves the next GEN only, as before, until the
	// player turns it (densTouch: encoder, panel's editor, device page, the knob).
	bool densLive = false;
	Note densNote;  // the note of the gap being played
	float liveDensity(const Phrase&) const {
		if (!densLive)
			return 0.5f;
		float d = played(P_DENSITY);
		d = d < 0.f ? 0.f : (d > 1.f ? 1.f : d);
		return std::fabs(d - 0.5f) < 0.01f ? 0.5f : d;
	}
	void densTouch(int id) {
		if (id == P_DENSITY)
			densLive = true;
	}
	/// (lot2012 mesure) The weight of the step in the rack's meter (meterWeight).
	static int metricOf(int step, int stepTicks) { return meterWeight(step * stepTicks); }
	static float noteStrength(const Phrase& ph, int i) {
		const Note& n = ph.n[i];
		return static_cast<float>(metricOf(n.start, ph.stepTicks())) + 2.f * static_cast<float>(n.vel) / 127.f + 0.01f * hash01(0xD3A5u, n.start);
	}
	/// Under 50 %: whether note `i` of `ph` still plays.
	static bool densKeeps(const Phrase& ph, int i, float d) {
		if (d >= 0.5f || i < 0 || i >= ph.count)
			return true;
		const float keep = 0.25f + 0.75f * d * 2.f;
		int want = static_cast<int>(std::ceil(static_cast<float>(ph.count) * keep - 1e-3f));
		want = want < 1 ? 1 : want;
		const float me = noteStrength(ph, i);
		int rank = 0;
		for (int j = 0; j < ph.count && rank < want; j++) {
			const float o = noteStrength(ph, j);
			if (o > me || (o == me && j < i))
				rank++;
		}
		return rank < want;
	}
	static float gapStrength(const Phrase& ph, int s) {
		return static_cast<float>(metricOf(s, ph.stepTicks())) + (ph.covering(s) < 0 ? 5.f : 0.f) + 0.01f * hash01(0xD3A7u, static_cast<uint32_t>(s));
	}
	/// Over 50 %: the note that comes into step `s` of `ph` (a step where no note
	/// starts), false = none. A repeat of the note held there or before, or a step
	/// of the scale towards the next note; softer, one step long.
	static bool densExtra(const Phrase& ph, int s, float d, Note& out) {
		if (d <= 0.5f || ph.count < 1 || s < 0 || s >= ph.length || ph.find(s) >= 0)
			return false;
		int gaps = 0, rank = 0;
		const float me = gapStrength(ph, s);
		for (int g = 0; g < ph.length; g++) {
			if (g == s || ph.find(g) >= 0)
				continue;
			gaps++;
			const float o = gapStrength(ph, g);
			if (o > me || (o == me && g < s))
				rank++;
		}
		gaps++;
		const int want = static_cast<int>(std::floor(static_cast<float>(gaps) * (d - 0.5f) * 2.f + 1e-3f));
		if (rank >= want)
			return false;
		int prev = -1, next = -1;
		for (int j = 0; j < ph.count; j++) {
			if (ph.n[j].start < s)
				prev = j;
			else if (next < 0)
				next = j;
		}
		if (prev < 0)
			prev = ph.count - 1;  // the phrase goes round
		if (next < 0)
			next = 0;
		const int held = ph.covering(s);
		const Note& p = ph.n[held >= 0 ? held : prev];
		const Note& q = ph.n[next];
		out = Note();
		out.start = static_cast<uint8_t>(s);
		out.len = 1;
		out.degree = p.degree;
		out.chroma = p.chroma;
		if (held < 0 && (q.degree != p.degree || q.chroma != p.chroma) && hash01(0xD3A9u, static_cast<uint32_t>(s)) >= 0.4f) {
			out.degree = static_cast<int8_t>(p.degree + (q.degree > p.degree ? 1 : q.degree < p.degree ? -1 : (s & 1 ? 1 : -1)));
			out.chroma = 0;
		}
		const int v = static_cast<int>(std::lround(static_cast<float>(p.vel) * 0.75f));
		out.vel = static_cast<uint8_t>(v < 1 ? 1 : v);
		out.locks = p.locks;  // its octave, its transposition... (their conditions not read)
		for (int k = 0; k < Locks::kMax; k++)
			out.locks.cond[k] = 0;
		return true;
	}

	/// One note of a phrase starts now (`strike` > 0: a ratchet of its step).
	/// (lot2012 chant, A) `given`: a note of the live Density, not in the phrase (`i` -1).
	void playNote(const Phrase& ph, int i, int64_t pass, int64_t t, uint32_t salt, bool counterOk = true, int strike = 0, const Note* given = nullptr) {
		const Note* np = given ? given : &ph.n[i];
		if (!given && i >= 0 && i < kMaxNotes && locksDecide(np->locks)) {  // (lot 1512, verrous)
			if (strike == 0) {  // PRE: the die of the note before (this one's own not yet)
				const uint8_t off = locksOff(np->locks, pass, fillHeld || rackFill, condPre);
				lockOffAt[i] = off;
				noteAsPlayed(*np, off, lockNote);
				ratchAt[i] = static_cast<uint8_t>(lockNote.ratch > 1 ? lockNote.ratch : 1);
				if (counterOk && !fillMade && &ph == &slot[cur]) {
					uint8_t seen = 0;
					for (int k = 0; k < Locks::kMax; k++)
						seen = static_cast<uint8_t>(seen | (np->locks.id[k] >= 0 && np->locks.cond[k] ? 1u << k : 0u));
					lockSeenAt[i] = seen;
					lockPlayedAt[i] = static_cast<uint8_t>(seen & ~off);
				}
			}
			else
				noteAsPlayed(*np, lockOffAt[i], lockNote);
			np = &lockNote;
		}
		const Note& n = *np;
		uint32_t key = static_cast<uint32_t>(pass) * 64u + static_cast<uint32_t>(i) + salt;
		const bool probOk = !(n.prob < 100 && hash01(seed ^ 0xC4A7u, key) * 100.f >= static_cast<float>(n.prob));
		if (n.cond != C_ALWAYS) {  // (lot 0812F, glisse) FILL, PRE too; the dice noted (FREEZE)
			const bool ok = condition(n.cond, pass, fillHeld || rackFill, condPre);
			if (strike == 0 && counterOk) {
				if (!condReadsPre(n.cond))
					condPre = ok;
				if (condIsDice(n.cond) && !fillMade && &ph == &slot[cur])
					diceMemo.note(pass, i, ok && probOk);
			}
			if (!ok)
				return;
		}
		else if (n.prob < 100 && strike == 0 && counterOk && !given && !fillMade && &ph == &slot[cur])
			diceMemo.note(pass, i, probOk);  // (corrjeu) BAKE: PROB is dice too
		if (!probOk)
			return;
		// Energy: low, the notes off the beat drop out first.
		float e = energy();
		bool beat = ph.onBeat(n.start);  // (lot 0812, A14) the beats of the phrase's division
		if (!beat && e < 0.7f && hash01(0xE1u, key) > e / 0.7f)
			return;
		if (beat && meterWeight(n.start * ph.stepTicks()) < 3 && e < 0.2f && hash01(0xE2u, key) > e / 0.2f)
			return;
		int pitch = notePitch(n);
		int fit = lockedInt(n, P_FIT);
		if (w.harm.hasChord() && (fit == 2 || (fit == 1 && beat)) && !w.harm.isStable(w.key, pitch)) {
			for (int d = 1; d <= 6; d++) {
				if (w.harm.isStable(w.key, pitch - d) && w.key.inScale(pitch - d)) {
					pitch -= d;
					break;
				}
				if (w.harm.isStable(w.key, pitch + d) && w.key.inScale(pitch + d)) {
					pitch += d;
					break;
				}
			}
		}
		// (corr melodie, M4) Fit OFF: the note on beat 1 or 3 drawn to the chord, by style. (FLOW has its Chord.)
		if (beatPull && &ph != &flow.ph && fit == 0 && n.chroma == 0 && w.harm.hasChord() && meterWeight(n.start * ph.stepTicks()) >= 3 && !w.harm.isStable(w.key, pitch)
		    && hash01(seed ^ 0xB1A7u, key) < beatPullOf(pi(P_STYLE))) {
			for (int d = 1; d <= 6; d++) {
				if (w.harm.isStable(w.key, pitch - d) && w.key.inScale(pitch - d)) {
					pitch -= d;
					break;
				}
				if (w.harm.isStable(w.key, pitch + d) && w.key.inScale(pitch + d)) {
					pitch += d;
					break;
				}
			}
		}
		// (lot1512 liste) CHAOS: out of the motif, broken, an octave away (nothing written).
		const ChaosHit chaosNow = chaosHit(chaos, seed, key);
		if (chaosNow.drop)
			return;
		if (chaosNow.degrees != 0) {
			int left = chaosNow.degrees < 0 ? -chaosNow.degrees : chaosNow.degrees;
			const int dir = chaosNow.degrees < 0 ? -1 : 1;
			for (int g = 0; g < 48 && left > 0; g++) {
				pitch += dir;
				if (w.key.inScale(pitch))
					left--;
			}
		}
		pitch += 12 * chaosNow.octave;
		if (chaos > 0.f)  // (corr3) C1..C7 as every note (0 = C4), no longer all of them up over C5
			pitch = foldPitch(pitch, pitchHi(lockedInt(n, P_OCTAVE)));
		if (nHeld == 0) {
			curLocks = n.locks;  // the locks of this note play while it sounds
			if (strike == 0) {
				if (given)
					glide.stop();  // (lot2012 chant, A) a note of the Density: no slide of its own
				else
					glideStart(ph, i);  // (lot 0812F, glisse) its locks slide, or not
				if (glide.on && locksDecide(glideNext)) {  // (lot 1512, verrous) the next note's as their conditions leave them
					Note nx, gx;
					nx.locks = glideNext;
					noteAsPlayed(nx, locksOff(glideNext, pass, fillHeld || rackFill, condPre), gx);
					glideNext = gx.locks;
					glideFill();
				}
			}
		}
		float vel = velocity(n.vel) * (0.6f + 0.5f * e);
		vel = vel > 1.f ? 1.f : vel;
		int st = ph.stepTicks();
		float legato = lockedPlay(n, P_LEGATO);
		if (transKind == TransBreakdown)
			legato = legato + 0.5f * transProg > 1.f ? 1.f : legato + 0.5f * transProg;
		int r = n.ratch > 1 ? n.ratch : 1;
		int gateTicks;
		if (r > 1 && strike < r - 1)
			gateTicks = st / r / 2 > 0 ? st / r / 2 : 1;  // a ratchet: short strikes, the last one holds
		else {
			int left = n.len * st - (r > 1 ? strike * st / r : 0);
			gateTicks = n.slide ? left + 1 : static_cast<int>(std::lround(static_cast<float>(left) * legato));
		}
		if (chaosNow.gate < 0)  // (lot1512 liste) CHAOS: cut short, or held over
			gateTicks = gateTicks / 3;
		else if (chaosNow.gate > 0)
			gateTicks = gateTicks * 2;
		if (gateTicks < 1)
			gateTicks = 1;
		bool tie = strike == 0 && pv.on && pv.slide;
		pv.on = true;
		pv.pitch = pitch;
		pv.off = t + gateTicks;
		pv.slide = n.slide != 0 && (r == 1 || strike == r - 1);
		if (nHeld > 0)
			return;  // the hand wins
		int orn = strike == 0 ? static_cast<int>(n.orn) : static_cast<int>(OrnNone);
		if (counterOk)
			melodyOn(pitch, vel, tie, orn, beat && strike == 0, n.len, n.start);
		else
			mel.on(pitch, vel, tie, eff(P_GLIDE), orn, 2, -2, eff(P_ORN_SPEED));
	}

	/// (reanalyse 4, manques) DIRECTION of the phrase (core/PlayDir.hpp), set by
	/// the module (Instrument "pushDir"): its steps read in another order, each
	/// step's notes as written inside it.
	int playDir = 0;
	/// The tick of the phrase read at tick `pos` of pass `pass` (FORWARD: pos).
	int dirPos(int pos, int64_t pass, int L, int st) const {
		if (playDir == 0 || st <= 0 || L % st != 0)
			return pos;
		int n = L / st;
		return core::playDirIndex(playDir, pass * n + pos / st, n, 0xC4u) * st + pos % st;
	}
	/// The notes of `ph` (a pass started at `org`) that start on tick `t`.
	/// `keep(i, pass)`: whether that note plays (the morph). Returns the pass.
	template <typename K>
	int64_t schedule(const Phrase& ph, int64_t org, int64_t t, uint32_t salt, K&& keepNote) {
		int L = ph.loopTicks();
		if (L <= 0 || !ph.has())
			return 0;
		int64_t rel = t - org;
		int64_t pass = rel >= 0 ? rel / L : -((-rel + L - 1) / L);
		int pos = static_cast<int>(rel - pass * L);
		int st = ph.stepTicks();
		pos = dirPos(pos, pass, L, st);  // (reanalyse 4) DIRECTION
		int feel = static_cast<int>(std::lround(played(P_FEEL) * static_cast<float>(st) * 0.5f));
		// (2026-11-12) Core's swing on the off-beat sixteenths of the grid (a
		// note whose step falls on one), as the other machines play it.
		const int sw = swingDelay(w.swing);
		const bool e8 = w.swing > 0.f && core::swingEighths();  // (corr genres, E14) Core's swing in eighths
		const float dens = liveDensity(ph);  // (lot2012 chant, A)
		for (int i = 0; i < ph.count; i++) {
			const Note& n = ph.n[i];
			int r = ratchOf(n, i);  // (lot 1512, verrous) a RATCH lock
			int grid = n.start * st;
			int swung = sw > 0 && grid % (2 * machine::kTicksPerStep) == machine::kTicksPerStep ? sw : 0;
			if (e8)  // (corr genres) the "and" of the beat (eighths' phrases too) by Core's law
				swung = grid % machine::kTicksPerStep == 0 ? core::swingTicks(grid / machine::kTicksPerStep, w.swing, true) : 0;
			for (int k = 0; k < r; k++) {
				// (corr2 melodie, M14) the larger of the written late and Core's, not both
				const int late = swingMax && swung > 0 ? std::max(static_cast<int>(n.micro), swung) : n.micro + swung;
				int at = grid + late + (n.start % 2 == 1 ? feel : 0) + k * st / r;
				int64_t notePass = pass;
				if (at < 0) {
					at += L;
					notePass++;
				}
				else if (at >= L) {
					at -= L;
					notePass--;
				}
				if (at == pos && keepNote(i, notePass) && (dens >= 0.5f || densKeeps(ph, i, dens)))  // (lot2012 chant, A)
					playNote(ph, i, notePass, t, salt, true, k);
			}
		}
		// (lot2012 chant, A) Density over 50 %: the notes that come into the gaps,
		// on the grid as the phrase's (Core's swing, Feel).
		if (dens > 0.5f) {
			const int Ls = ph.length;
			for (int s = 0; s < Ls; s++) {
				int grid = s * st;
				int swung = sw > 0 && grid % (2 * machine::kTicksPerStep) == machine::kTicksPerStep ? sw : 0;
				if (e8)
					swung = grid % machine::kTicksPerStep == 0 ? core::swingTicks(grid / machine::kTicksPerStep, w.swing, true) : 0;
				int at = grid + swung + (s % 2 == 1 ? feel : 0);
				int64_t notePass = pass;
				if (at >= L) {
					at -= L;
					notePass--;
				}
				if (at != pos || !densExtra(ph, s, dens, densNote) || !keepNote(kMaxNotes + s, notePass))
					continue;
				playNote(ph, -1, notePass, t, salt + 0x4000u + static_cast<uint32_t>(s) * 131u, true, 0, &densNote);
			}
		}
		return pass;
	}

	// --- clock --------------------------------------------------------------------------------------
	/// The phrase counted from the start of Core's clock, on its bars.
	void originAsWritten() { origin = slot[cur].loopTicks() > 0 ? slot[cur].offset % slot[cur].loopTicks() : 0; }
	void onTransportReset() {
		rateClock.stop();
		capCount = 0;  // CAPTURE: the ticks begin again at 0
		sceneChain.start(cur);  // (2026-11-04) the passes of the chain from 0
		autoPass = 0;           // (2026-12-10) Every's too
		originAsWritten();
		lastTick = -1;
		morphing = false;
		counter.reset();
		releasePhrase();
		phrasePos = morphProg = 0.f;
		flow.stop();
	}
	void onStop() {
		rateClock.stop();
		sceneChain.start(cur);
		autoPass = 0;  // (2026-12-10)
		if (rec.on)
			recFinish(lastTick + 1);
		rec.armed = false;
		releasePhrase();
		morphing = false;
		phrasePos = morphProg = 0.f;
	}
	/// A tick of Core: what waits for Core's bar (a transform, Continue, a change
	/// of phrase: there CHANT's clock starts a bar of its own), then CHANT's own
	/// time (its RATE turns Core's ticks into its own: machineTick()).
	void onTick(int64_t c, const World& world) {
		w = world;
		coreNow = c;
		if (w.harm.hasChord()) {  // (lot 0812B, C3) the last chord published, kept
			heardLast = w.harm;
			heardKept = true;
		}
		else if (!w.harm.fromChords)
			heardKept = false;  // nobody publishes any more
		if (c % core::kPPQN == 0 && w.running)
			hmem.hear(c / core::kPPQN, harmKept());  // (dekel melodie) the chords heard, a beat at a time
		bool bar = core::meter::isBarLine(c);
		// AUTO STORE: a scene change on this bar, the scene left keeps what it
		// played, not what waits (a transform, Continue, MUTATE, GEN never heard).
		if (bar && autoStore && queued >= 0 && !queuedNow && queued != pending.slot)
			dropPending();  // (lot2012 retourB)
		if (bar) {
			genFinishNow();  // (chant2) asked just before the bar: on it
			land();
		}
		if (bar)
			barTick = c;  // (2026-12-10) GEN IN / MUTATE IN just after it land on it
		if (bar && (muteAsk | soloAsk))
			landMutes();  // (fix4) the mutes asked for the bar
		if (queued >= 0 && bar && !queuedNow)
			launchOnBar(queued, c);
		rateClock.ask(playedi(P_RATE), w.running);
		rateClock.onCoreTick(c, [&](int64_t t) { machineTick(t); });
	}
	/// Phrase `s` from the bar line `c` of Core (its own wait, or Session's
	/// EVERYBODY ON THE BAR), with its RATE.
	void launchOnBar(int s, int64_t c) {
		core::tempLeave();  // (corrjeu) TEMP
		if (s < 0 || s >= kSlots)
			return;
		if (xfActive()) {  // launched with the crossfader between the two
			if (s != cur)
				rackXfadeEnd(core::XF_DROP);
			xfPattern = -1;
		}
		if (xfTaken && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			xfTaken = false;  // an edit since: what plays is the scene's own
		coreNow = c;
		if (s != rec.slot && rec.on && !rec.overdub)
			recFinish(w.tick);  // (corr3) the take ends in its scene, before that scene is kept
		// AUTO STORE: the scene left keeps what it played (its RATE too) before
		// the new scene's RATE comes in; one entry of Undo with the recall.
		bool leftKept = autoStore;
		if (reloadKept && s != queued)
			reloadKept = false;  // (2026-11-05) Session launched another: its own entry
		if (!reloadKept)
			keep("scene recalled");  // (corr3) AUTO STORE off too: Undo brings the old RATE back
		if (leftKept)
			keepLeaving();
		if (slotRate[s] >= 0)
			p[P_RATE] = static_cast<float>(slotRate[s]);
		rateClock.ask(playedi(P_RATE), w.running);
		int64_t t = rateClock.realign(c, [&](int64_t v) { machineTick(v); });
		w.tick = t;
		switchTo(s, t, false, false, leftKept);
	}
	/// The tick of CHANT's own time last played (Core's at NORMAL): where a key
	/// played now goes.
	int64_t machineNow(int64_t coreTick) const { return w.running && rateClock.now() >= 0 ? rateClock.now() : coreTick; }
	/// Every sample (the module): CHANT's ticks that fall between two of Core's.
	void sampleClock(bool running, float sampleRate) {
		if (running)
			rateClock.onSample(sampleRate, bpm, [&](int64_t t) { machineTick(t); });
		else {
			rateClock.stop();
			rateClock.ask(playedi(P_RATE), false);
			if (muteAsk | soloAsk)
				landMutes();  // (fix4) the clock stopped: what waited for the bar, at once
			if (pending.on)
				land();  // (lot2012 retourB) Stop: what waited lands now, as on GRAINE and FORET (Undo = back)
		}
	}
	/// The rate that plays (a new one waits for Core's bar).
	int rate() const { return rateClock.rate; }
	/// A tick of CHANT's own time.
	void machineTick(int64_t t) {
		tickSec.tick();  // (lot 0812F, glisse) how long a tick lasts
		w.tick = t;
		lastTick = t;
		if (queued >= 0 && queuedNow && t % 6 == 0)  // (corr3) on the sixteenth, in time with the others
			switchTo(queued, t, true, !reloadKept);
		if (rec.on && !rec.overdub && w.fixedBars > 0 && t - rec.origin >= core::meter::bars(recBars(t)))
			recFinish(t);
		// The roll: the note the hand holds, struck again.
		if (repeat && nHeld > 0) {
			int rate = core::kRepeatRateTicks[rollRate & 7];
			if (t % rate == 0) {
				const Held& h = held[nHeld - 1];
				melodyOn(h.pitch, velocity(h.vel), false, OrnNone, t % 24 == 0, 1, -1);
			}
		}
		if (pv.on && t >= pv.off) {
			pv.on = false;
			if (nHeld == 0) {
				melodyOff();
				curLocks.clear();
				glide.stop();  // (lot 0812F)
			}
		}
		// (dekel melodie) The counter-melody's ANSWER ends.
		if (ansOff >= 0 && t >= ansOff) {
			ansOff = -1;
			if (!mel.want)
				ctr.off();
		}
		// The derived bass rings over the gaps of the melody, a beat at most.
		if (bass.want && !mel.want && nHeld == 0) {
			if (++bassIdle >= core::kPPQN)
				bass.off();
		}
		Phrase& ph = slot[cur];
		bool silent = !playOn || !sounds() || (rec.on && !rec.overdub);
		// The ticks of Core left to the landing downbeat, from the pace of the
		// progress (0 while it is not known yet: the first tick of a
		// transition). transition() is called once a tick of Core, so this
		// counts Core's time whatever CHANT's RATE.
		int left = transStep > 0.f && transProg < 1.f ? static_cast<int>(std::lround((1.f - transProg) / transStep)) : 0;
		bool lastBeat = left >= 1 && left <= core::kPPQN;
		// CUT: the last beat before the landing downbeat is a hole (one, whatever the length).
		bool cut = transKind == TransCut && lastBeat;
		// BUILD: that beat is a pickup, stepping up into the next phrase.
		bool pickup = transKind == TransBuild && lastBeat;
		if (!pickup)
			pickupStep = -1;
		if (cut) {
			if (pv.on && nHeld == 0) {
				pv.on = false;
				melodyOff();
				bass.off();
			}
			silent = true;
		}
		if (pickup && !silent) {
			silent = true;
			int phase = core::kPPQN - left;  // 0..23 over the last beat, in Core's ticks
			// Four notes, one a sixteenth of Core: each once, at any RATE (CHANT's
			// ticks may come twice in a tick of Core, or skip some).
			int k = phase / 6;  // 0..3: three, two, one step below, then the note under it
			if (k > pickupStep && k < 4 && nHeld == 0) {
				pickupStep = k;
				const Phrase& next = slot[queued >= 0 ? queued : cur];
				int target = next.has() ? next.n[0].degree : 7;
				Note n;
				n.degree = static_cast<int8_t>(target - 3 + k);
				int pitch = notePitch(n);
				pv.on = true;
				pv.pitch = pitch;
				pv.off = t + 5;
				pv.slide = false;
				melodyOn(pitch, 0.6f + 0.1f * static_cast<float>(k), false, OrnNone, k == 0, 1, -1);
			}
		}
		playStep = -1;
		if (silent)
			phrasePos = morphProg = 0.f;
		if (!silent) {
			float x = morphing ? static_cast<float>(t - morphStart) / static_cast<float>(morphEnd - morphStart) : 1.f;
			if (morphing && t >= morphEnd)
				morphing = false;
			morphProg = morphing ? (x < 0.f ? 0.f : (x > 1.f ? 1.f : x)) : 0.f;
			// FADE: the phrase waiting for the downbeat comes in, note by note.
			bool fade = transKind == TransFade && queued >= 0 && slot[queued].has() && queued != cur;
			float fx = fade ? transProg : 0.f;
			int L = ph.loopTicks();
			int64_t rel = t - origin;
			int64_t passNow = rel >= 0 ? rel / L : -((-rel + L - 1) / L);
			int pos = static_cast<int>(rel - passNow * L);
			core::lapIs(L);  // (corrjeu) LAST
			lapPos = pos;
			if (rel > 0 && pos == 0) {
				endPulse = 0.001f;
				// (2026-11-04) The chain of the scenes: after its passes, the scene
				// it chains to, from this boundary, as the row-7 chain goes (no
				// entry of Undo; AUTO STORE keeps the scene left). A scene asked
				// by the hand, waiting, wins; an empty scene is not gone to. A
				// scene that chains so does not follow the row-7 chain.
				if (sceneChain.playing != cur)
					sceneChain.start(cur);  // the scene that plays, whatever brought it (a patch, the Undo)
				int via = sceneChain.passEnded();
				if (via >= 0 && queued < 0 && slot[via].has()) {
					switchTo(via, t, true, false);
					return onTickPlay(t, x, fx);
				}
				// The chain: the next phrase in it, at the end of a pass.
				if (chain && !sceneChain.chained(cur)) {
					int nextSlot = -1;
					for (int k = 1; k <= kSlots && nextSlot < 0; k++) {
						int s = (cur + k) % kSlots;
						if (((chain >> s) & 1) && slot[s].has())
							nextSlot = s;
					}
					if (nextSlot >= 0 && nextSlot != cur) {
						switchTo(nextSlot, t, true, false);
						return onTickPlay(t, x, fx);
					}
				}
				// (2026-12-10) + STYLE 2/2 AUTO: Every counts this pass; its MUTATE
				// lands here, the phrase heard from its first step.
				autoPassEnd();
			}
			onTickPlay(t, x, fx);
		}
		else if (rec.on && !rec.overdub)
			playStep = -1;
	}
	int lapPos = 0;
	/// (corrjeu) LAST: the ticks of CHANT's time left before a chain brings another scene, 0 = none.
	int64_t chainLeft() const {
		const int L = slot[cur].loopTicks();
		if (L <= 0)
			return 0;
		if (sceneChain.chained(cur)) {
			const int passes = sceneChain.playing == cur ? sceneChain.passesLeft() : 0;
			return passes > 0 && slot[sceneChain.goesTo()].has() ? static_cast<int64_t>(passes) * L - lapPos : 0;
		}
		for (int k = 0; k < kSlots; k++)
			if (((chain >> k) & 1) && k != cur && slot[k].has())
				return L - lapPos;
		return 0;
	}
	void onTickPlay(int64_t t, float x, float fx) {
		const Phrase& ph = heard();  // (2026-11-05) the FILL while one is held
		bool fade = fx > 0.f;
		const bool flowing = flows();
		if (flowing)  // (chant2) instead of the phrase
			flowTick(t, [&](int64_t n) {
				const float hx = hash01(0x3D1u, static_cast<uint32_t>(n));
				return (!morphing || hx < x) && (!fade || hx >= fx);
			});
		else
			flow.stop();
		if (!flowing)
			schedule(ph, origin, t, 0u, [&](int i, int64_t pass) {
			float hx = hash01(0x3D1u, static_cast<uint32_t>(pass) * 64u + static_cast<uint32_t>(i));
			return (!morphing || hx < x) && (!fade || hx >= fx);
		});
		if (morphing)
			schedule(from, fromOrigin, t, 0x1000u, [&](int i, int64_t pass) {
				return hash01(0x3D1u, static_cast<uint32_t>(pass) * 64u + static_cast<uint32_t>(i) + 0x1000u) >= x;
			});
		if (fade) {
			const Phrase& q = slot[queued];
			int64_t qo = q.loopTicks() > 0 ? q.offset % q.loopTicks() : 0;
			schedule(q, qo, t, 0x2000u, [&](int i, int64_t pass) {
				return hash01(0x3D1u, static_cast<uint32_t>(pass) * 64u + static_cast<uint32_t>(i) + 0x2000u) < fx;
			});
		}
		int L = ph.loopTicks();
		int64_t rel = t - origin;
		int pos = static_cast<int>(((rel % L) + L) % L);
		int st = ph.stepTicks();
		playStep = dirPos(pos, rel >= 0 ? rel / L : 0, L, st) / st;  // (reanalyse 4) DIRECTION

		phrasePos = L > 0 ? static_cast<float>(pos) / static_cast<float>(L) : 0.f;
		if (flowing) {
			const int fst = flow.ph.stepTicks(), steps = playedi(P_FLOW_STEPS);
			phrasePos = static_cast<float>(flowMod(t, steps * fst)) / static_cast<float>(steps * fst);
			if (flowMod(t, fst) == 0) {
				clockPulse = 0.001f;
				answerAt(flow.ph, flowMod(flow.at, flow.ring()), t, fst, static_cast<uint32_t>(flowDiv(flow.at, flow.ring())));
			}
		}
		else if (pos % st == 0) {
			clockPulse = 0.001f;
			answerAt(ph, playStep, t, st, static_cast<uint32_t>(rel >= 0 && L > 0 ? rel / L : 0));  // (dekel melodie) the counter-melody in the silences
		}
#ifdef PUSHRACK_APP
		appHear(t, flowing);
#endif
		if (follow && mode == ModeEdit && heldStep < 0 && playStep >= 0)
			page = core::stepPage(playStep);
	}

#ifdef PUSHRACK_APP
	AppHeard appHeard;
	/// (app) At each tick of its time, after the notes: what sounds on the step that plays, for its page.
	void appHear(int64_t t, bool flowing) {
		AppHeard& a = appHeard;
		if (a.slot != cur) {
			a = AppHeard();
			a.slot = cur;
		}
		const auto put = [](int16_t& x, bool first, bool on, int pitch) {
			if (on)
				x = static_cast<int16_t>(pitch);
			else if (first)
				x = AppHeard::kSilent;
		};
		if (playStep >= 0 && playStep < kMaxSteps) {
			const int s = playStep;
			const bool first = a.at != s;
			a.at = s;
			const Harmony& h = harmKept();
			a.chord[s] = h.hasChord() ? h.f.mask : 0;
			a.root[s] = static_cast<int8_t>(h.hasChord() ? h.f.rootPc : 0);
			if (first)
				a.struck[s] = 0;
			if (ctr.want && ctr.serial != a.ctrSerial)
				a.struck[s] |= 1;
			if (bass.want && bass.serial != a.bassSerial)
				a.struck[s] |= 2;
			a.ctrSerial = ctr.serial;
			a.bassSerial = bass.serial;
			put(a.ctr[s], first, ctr.want, ctrPitch);
			put(a.bass[s], first, bass.want, bassPitch);
		}
		if (flowing) {
			const int st = kDivTicks[slot[cur].div % kDivisions], n = playedi(P_FLOW_STEPS);
			const int i = n > 0 ? static_cast<int>(flowMod(flowDiv(t, st), n)) : -1;
			if (i >= 0 && i < kMaxSteps) {
				put(a.flow[i], a.flowAt != i, mel.want, melPitch);
				a.flowAt = i;
			}
		}
	}
#endif

	// --- (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp) ------------------------------
	// Session, Shift + the strip: the hand slides CHANT's settings from what
	// they were when the hand came (xfFrom) to those of its scene in rack
	// scene B, the ones a recall brings (applyScene: not LAYOUT, ROWS, CLIP <
	// >, MORPH, RATE): Glide, Vib Rate, the ornaments' speed, the velocity
	// curve, Legato, Feel, the counter-melody's and the bass's levels, ENERGY
	// glide; the switches (octave, transpose, style, the counter-melody's
	// mode...) change at half way. The phrase comes with the scene when it is
	// taken (MORPH morphs the notes, as a tap). The synth CHANT plays (the
	// twin) is not in CHANT's scenes: it follows only if it crossfades itself
	// (CANOPEE, RACINE).
	float xfFrom[kParams] = {};  // the settings when the hand came
	int xfPattern = -1;          // the scene it goes to, -1 = not crossfading
	float xfX = 0.f;
	bool xfTaken = false;        // TAKE, DROP: the scene left keeps xfFrom (AUTO STORE)
	int xfTakenFrom = -1;
	int64_t xfDropAt = -1;       // DROP: the serial of Undo then, -1 = TAKE
	bool xfActive() const { return xfPattern >= 0; }
	/// Audio thread: the hand at `x` between what played (0) and scene `s`'s settings (1).
	void rackXfade(int s, float x) {
		if (s < 0 || s >= kSlots || !sceneHas[s]) {
			if (xfActive())
				rackXfade(xfPattern, 0.f);  // B asks nothing of CHANT: back where it was
			return;
		}
		if (!xfActive())
			std::memcpy(xfFrom, p, sizeof(p));
		xfPattern = s;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		xfX = x;
		int ctrWas = counterMode();
		for (int i = 0; i < kParams; i++) {
			if (sceneGlobal(i))
				continue;
			float a = xfFrom[i], b = sceneP[s][i];
			p[i] = kSpec[i].snap ? (x >= 0.5f ? b : a) : (x <= 0.f ? a : (x >= 1.f ? b : a + (b - a) * x));
		}
		if (counterMode() != ctrWas) {  // as a recall does
			counter.reset();
			if (counterMode() == CtrOff)
				ctr.off();
		}
	}
	/// Audio thread: it ends, core::XF_TAKE (the scene comes, as a tap: its
	/// settings stay, the scene left will keep xfFrom), XF_BACK (what played
	/// back) or XF_DROP (as it is).
	void rackXfadeEnd(int how) {
		if (!xfActive())
			return;
		if (how == core::XF_BACK)
			rackXfade(xfPattern, 0.f);
		else if (how == core::XF_TAKE) {
			rackXfade(xfPattern, 1.f);
			xfTaken = cur != xfPattern;  // already there: nothing to keep
			xfTakenFrom = cur;
			xfDropAt = -1;
		}
		else {  // DROP: what is heard stays, the scene left keeps what played before the slide
			xfTaken = cur != xfPattern;
			xfTakenFrom = cur;
			xfDropAt = static_cast<int64_t>(undo.serial);
		}
		xfPattern = -1;
	}

	// --- the rack transitions (the charter) --------------------------------------------------------
	/// kind: 0 none, 1 BUILD, 2 CUT, 3 BREAKDOWN, 4 FADE; progress 0..1 over the
	/// waiting bars, once per tick. Nothing stays once kind is 0 again.
	void transition(int kind, float progress) {
		int k = kind >= TransNone && kind <= TransFade ? kind : TransNone;
		float pr = k == TransNone ? 0.f : (progress < 0.f ? 0.f : (progress > 1.f ? 1.f : progress));
		if (k != transKind)
			transStep = 0.f;
		else if (pr > transProg)
			transStep = pr - transProg;
		transKind = k;
		transProg = pr;
	}
	/// The rack energy from Session: added to the strip's, -1..+1.
	void rackEnergy(float offset) { rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }

	// --- the audio rate --------------------------------------------------------------------------
	void advance(float dt) {
		time += dt;
		mel.advance(dt);
		ctr.advance(dt);
		bass.advance(dt);
		undo.advance(dt);
		tickSec.sample(dt);  // (lot 0812F, glisse) the locks that slide
		if (glide.on) {
			glide.advance(dt);
			if (++glideCount >= kGlideEvery) {
				glideCount = 0;
				glideFill();
			}
		}
		twinLocks();  // the locks of the note that sounds, on the synth's controls
		pressureSm += (pressure - pressureSm) * (dt * 30.f < 1.f ? dt * 30.f : 1.f);
		vibPhase += dt * eff(P_VIB_RATE);
		if (vibPhase >= 1.f)
			vibPhase -= 1.f;
		if (clockPulse > 0.f)
			clockPulse -= dt;
		if (endPulse > 0.f)
			endPulse -= dt;
		if (previewLeft > 0.f) {
			previewLeft -= dt;
			if (previewLeft <= 0.f && nHeld == 0 && !pv.on) {
				melodyOff();
				if (!w.running)
					bass.off();  // (bassIdle counts with the clock)
			}
		}
		// A scene button held (core::kSceneStoreSeconds): what plays is stored
		// there (not over another filled scene).
		for (int s = 0; s < kSlots; s++)
			if (scene[s].down && !scene[s].stored && time - scene[s].at >= core::kSceneStoreSeconds) {
				scene[s].stored = true;
				scene[s].storeSerial = holdHere(s) ? undo.serial : 0u;
			}
	}
	/// Volts of the melody: the note, its ornament, the bend, the vibrato.
	float vibrato() const {
		if (pressureSm == 0.f || effi(P_PRESS_TO) != 0)  // (corr3) no pressure: nothing, and no sine
			return 0.f;
		return std::sin(vibPhase * 6.2831853f) * pressureSm * eff(P_EXPR_DEPTH) * 0.7f;
	}
	float bendSemis() const { return bend * eff(P_BEND_RANGE); }
	/// (2026-11-17, SONS3 jeu) A note in Core's tuning over the key's root (12-TET: as it is).
	float tuned(float semis) const { return core::tuning::semis(semis, theory::floorMod(w.key.root, 12)); }
	// (fusion) the tuning of SONS3 jeu inside the +-4 V guard of the crash test.
	// (lot1512 sounddesign) + the pitch envelope of MOD:PITCH (0 at rest: the volts of before, to the bit)
	float melVolts() const {
		const float pe = mod.penvSemisNow();
		if (pe == 0.f)
			return voltsKept((tuned(mel.pitch + mel.ornament()) + bendSemis() + vibrato()) / 12.f);
		return voltsKept((tuned(mel.pitch + mel.ornament()) + bendSemis() + vibrato() + pe) / 12.f);
	}
	float ctrVolts() const {
		const float pe = mod.penvSemisNow();
		if (pe == 0.f)
			return voltsKept((tuned(ctr.pitch) + bendSemis() + vibrato()) / 12.f);
		return voltsKept((tuned(ctr.pitch) + bendSemis() + vibrato() + pe) / 12.f);
	}
	// (FIX2) the bass in the same +-4 V guard (a Scala file of period 100/1 sent it to -19 V).
	float bassVolts() const { return voltsKept(tuned(bass.pitch) / 12.f); }
	float pressOut() const { return pressureSm; }
	/// Brightness, 0..1: the energy, and the pressure when it is set to brightness.
	float exprOut() const {
		float e = energy();
		if (effi(P_PRESS_TO) == 1)
			e = e * 0.6f + pressureSm * eff(P_EXPR_DEPTH);
		return e > 1.f ? 1.f : e;
	}
	bool counterLive() const { return counterMode() != CtrOff; }
	/// The melody's gate and velocity as they leave (the console: mute, solo, level).
	/// (crash test, 17/11) Mel Lvl at 0 is a silence: a synth that does not
	/// read the velocity (a Minimoog, most monos) played on at full.
	bool melGate() const { return mel.gate && partOn(0) && eff(P_MEL_LEVEL) > kLevelSilent; }
	static constexpr float kLevelSilent = 0.02f;
	bool ctrGate() const { return counterLive() && ctr.gate && partOn(1); }
	/// (crash test, 17/11) CHANT -2 dB in the rack (rapport sortie): its notes
	/// leave 2 dB softer (the velocity the synth next door, or CANOPEE, plays).
	static constexpr float kChantTrim = 0.7943282f;
	float melVel() const { return mel.vel * eff(P_MEL_LEVEL) * kChantTrim * master; }  // (corr surface) * Master (1 = as before)
	float ctrVel() const { return ctr.vel * kChantTrim * master; }
	/// What a synth next door gets: a mono one the melody; a poly one the
	/// melody and, on the second voice, the counter-melody; a bass machine
	/// (`bassSide`, P_BASS_MODE on) the derived bass. The expression goes with
	/// it: the pitch as it moves, the real velocity, the pressure, a number a
	/// note and the glide of a tied one (core::NoteKeys::feedExpressive).
	/// (2026-11-03) `noCounter`: COUNTER > OTHER, the counter-melody goes to the
	/// synth on the other side (counterFrame), not on this one's second voice.
	void frame(int voices, core::NoteFrame& f, bool bassSide = false, bool noCounter = false) const {
		f = core::NoteFrame();
		if (voices <= 0)
			return;
		if (noCounter && !(bassSide && playedi(P_BASS_MODE) != 0))
			voices = 1;
		if (bassSide && playedi(P_BASS_MODE) != 0) {
			f.channels = 1;
			f.pitch[0] = bassVolts();
			f.gate[0] = bass.gate && partOn(2) ? 10.f : 0.f;
			f.vel[0] = bass.vel * master;
			f.serial[0] = bass.serial;
			return;
		}
		f.channels = voices >= 2 ? 2 : 1;
		f.pitch[0] = melVolts();
		f.gate[0] = melGate() ? 10.f : 0.f;
		f.vel[0] = melVel();
		f.press[0] = pressureSm;
		f.slide[0] = mel.slid ? 1 : 0;
		f.serial[0] = mel.serial;
		if (f.channels > 1) {
			bool on = playedi(P_COUNTER_TO_SYNTH) == 1;
			f.pitch[1] = ctrVolts();
			f.gate[1] = on && ctrGate() ? 10.f : 0.f;
			f.vel[1] = ctrVel();
			f.press[1] = pressureSm;
			f.slide[1] = ctr.slid ? 1 : 0;
			f.serial[1] = ctr.serial;
		}
	}
	/// COUNTER > OTHER: what the synth on the other side gets, the counter-melody
	/// as its lead (one voice, its expression as the melody's).
	void counterFrame(int voices, core::NoteFrame& f) const {
		f = core::NoteFrame();
		if (voices <= 0)
			return;
		f.channels = 1;
		f.pitch[0] = ctrVolts();
		f.gate[0] = ctrGate() ? 10.f : 0.f;
		f.vel[0] = ctrVel();
		f.press[0] = pressureSm;
		f.slide[0] = ctr.slid ? 1 : 0;
		f.serial[0] = ctr.serial;
	}
	/// (app) The parts `what` (Cast) as a synth of `voices` voices gets them, a channel each; a mono one the first of them.
	/// `still`: for a machine that reads the pitch as the note starts (ROSEE, GRAINE): the note itself, not the grace
	/// note, the glide or the vibrato it starts with.
	void castFrame(int voices, int what, core::NoteFrame& f, bool still = false) const {
		f = core::NoteFrame();
		const auto at = [this, still](const Line& l, float volts, float bend) { return still ? voltsKept((tuned(l.target) + bend) / 12.f) : volts; };
		const int most = voices < core::kLinkVoices ? voices : core::kLinkVoices;
		const auto add = [&f, most](float volts, bool gate, float vel, float press, bool slid, uint16_t serial) {
			if (f.channels >= most)
				return;
			const int c = f.channels++;
			f.pitch[c] = volts;
			f.gate[c] = gate ? 10.f : 0.f;
			f.vel[c] = vel;
			f.press[c] = press;
			f.slide[c] = slid ? 1 : 0;
			f.serial[c] = serial;
		};
		if (what & 1)
			add(at(mel, melVolts(), bendSemis()), melGate(), melVel(), pressureSm, mel.slid, static_cast<uint16_t>(mel.serial));
		if (what & 2)
			add(at(ctr, ctrVolts(), bendSemis()), ctrGate(), ctrVel(), pressureSm, ctr.slid, static_cast<uint16_t>(ctr.serial));
		if (what & 4)
			add(at(bass, bassVolts(), 0.f), bass.gate && partOn(2), bass.vel * master, 0.f, false, static_cast<uint16_t>(bass.serial));
	}
	/// Where the parts go, with a synth on each side (`has`, `bass`: a bass
	/// machine that takes the derived bass): the side the melody goes to, the
	/// side the counter-melody goes to on its own (-1 = none: on the melody's
	/// synth, as before). COUNTER > OTHER needs two synths that take a melody:
	/// the melody to the left, the counter-melody to the right.
	void routes(const bool has[2], const bool bass[2], int& melSide, int& ctrSide) const {
		bool takes[2] = {has[0] && !(bass[0] && playedi(P_BASS_MODE) != 0), has[1] && !(bass[1] && playedi(P_BASS_MODE) != 0)};
		melSide = takes[0] ? 0 : (takes[1] ? 1 : (has[0] ? 0 : (has[1] ? 1 : -1)));
		ctrSide = ctrOther && takes[0] && takes[1] ? 1 : -1;
	}
	/// The pitch classes CHANT sounds now (left out of the harmony of a synth it drives).
	uint16_t ownMask() const {
		uint16_t m = 0;
		if (mel.want)
			m = static_cast<uint16_t>(m | (1u << theory::floorMod(static_cast<int>(std::lround(mel.target)), 12)));
		if (ctr.want && counterLive())
			m = static_cast<uint16_t>(m | (1u << theory::floorMod(static_cast<int>(std::lround(ctr.target)), 12)));
		if (bass.want)
			m = static_cast<uint16_t>(m | (1u << theory::floorMod(static_cast<int>(std::lround(bass.target)), 12)));
		return m;
	}
	/// The harmony followed, from what the bus says (core::HarmonyBus: a Push
	/// Chords, CANOPÉE's chords). `fromDriven`: the publisher is a synth CHANT
	/// plays, whose chord holds CHANT's own notes too: those are left out.
	static Harmony followed(bool live, const core::HarmonyFrame& f, bool fromDriven, uint16_t own) {
		Harmony h;
		h.fromChords = live;
		h.f = f;
		if (live && fromDriven) {
			h.f.mask = static_cast<uint16_t>(h.f.mask & ~own & 0xFFF);
			if (!((h.f.mask >> h.f.rootPc) & 1u))
				for (int k = 1; k < 12; k++)
					if ((h.f.mask >> ((h.f.rootPc + k) % 12)) & 1u) {
						h.f.rootPc = (h.f.rootPc + k) % 12;
						break;
					}
			h.f.chord = h.f.mask != 0;
		}
		return h;
	}

	// --- the encoders --------------------------------------------------------------------------
	void nudge(int id, int delta) {
		const ParamSpec& s = kSpec[id];
		float v = p[id];
		if (s.snap)
			v = std::round(v) + (delta > 0 ? 1.f : -1.f);
		else
			v += (s.max - s.min) * 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f);
		p[id] = v < s.min ? s.min : (v > s.max ? s.max : v);
		densTouch(id);  // (lot2012 chant2)
		if (id == P_COUNTER_MODE) {
			counter.reset();
			if (pi(id) == CtrOff)
				ctr.off();
		}
	}
	/// What encoder `e` turns now: a Rack param (automation follows it), -1 for
	/// a note, a lock, an attribute or a setting that is no param.
	/// (lot 0612, answer) ANSWER's settings are no Rack params: no lane (the
	/// MOD and LIVE learn take them still: settingTurned).
	int autoTarget(int e) const {
		int id = settingTurned(e);
		return id >= kRackParams && id < kParams ? -1 : id;
	}
	/// What encoder `e` turns now: a setting (kParams), a lane of the synth
	/// twinned, -1 for a note, a lock, an attribute or a setting of the phrase.
	int settingTurned(int e) const {
		if (e < 0 || e >= push::kEncoders)
			return -1;
		if (twinPage(devPage)) {
			// (ultime) a control of the synth (twinned): a lane of its own (Chant.cpp writes it to the synth).
			int sl = twinSlotOf(e);
			if (sl < 0 || !twinOn() || !w.twin->cell[sl].on || (stepView() && heldStep >= 0))
				return -1;
			return kAutoTwin + sl;
		}
		if (paged()) {
			int id = kTabPages[devPage - 1].control[e].param;
			if (id < 0 || id >= kParams)
				return -1;
			return stepView() && heldStep >= 0 ? -1 : id;
		}
		if (mode == ModeEdit)
			return -1;
		if (mode == ModeConsole)
			return shift && e < 3 ? kConsoleShift[e] : kConsole[e];
		if (twinLive(e) >= 0)
			return -1;  // (2026-11-05) the synth's Cutoff / Reso: no lane of CHANT's
		return liveParam(e);
	}

	// --- the LIVE page (core/Live.hpp): the eight encoders of NOTE ---------------------------
	core::Live liveSet;
	bool livePage() const { return !paged() && mode == ModePlay; }
	/// The setting LIVE encoder `i` turns: the one it was given, or its own.
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : i < core::kLiveSlots ? kPage1[i] : -1;  // page 2: nothing of its own
	}
	/// The control of its tab that turns setting `id` (the page of its target).
	const core::DeviceControl* liveControl(int i) const {
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		if (!m || m->page < 1 || m->page > kDevPages)
			return nullptr;
		for (const core::DeviceControl& c : kTabPages[m->page - 1].control)
			if (c.param == m->ref)
				return &c;
		return nullptr;
	}
	/// An encoder of NOTE (or of Push Core's console): its setting, as its tab
	/// turns it (`fine`: Shift), with the Undo.
	void liveEncoder(int i, int delta, bool fine) {
		if (i < 0 || i >= core::kLiveAll)
			return;
		bool was = shift;
		shift = fine;
		if (const core::DeviceControl* c = liveControl(i)) {
			Knobs k(this);
			// (2026-11-12) A turn against the end of the travel moves nothing: no entry of Undo.
			float v = k.deviceGet(c->param);
			if ((delta > 0 && v >= k.deviceMax(c->param)) || (delta < 0 && v <= k.deviceMin(c->param))) {
				shift = was;
				return;
			}
			keepGesture(3000 + c->param, kSpec[c->param].label);
			core::deviceNudge(*c, k, delta, shift);
			if (c->param == P_COUNTER_MODE) {
				counter.reset();
				if (pi(P_COUNTER_MODE) == CtrOff)
					ctr.off();
			}
		}
		else if (twinLive(i) >= 0)
			twinTurn(twinLive(i), delta);  // (2026-11-05) the synth's Cutoff / Reso
		else if (!liveSet.assigned(i) && i < core::kLiveSlots) {
			keepGesture(6000 + i, kSpec[kPage1[i]].label);
			nudge(kPage1[i], delta);
		}
		shift = was;
	}
	/// (2026-11-05) LIVE encoders 2 and 3 left to their own while a synth is
	/// twinned: its Cutoff and its Reso (the controls of its FILTRE tab named
	/// so; else the first two of that tab). The slot (core::twinSlot), -1 = none.
	int twinLive(int i) const {
		if ((i != 1 && i != 2) || liveSet.assigned(i) || !twinOn() || w.twin->subs[0] == 0)
			return -1;
		static const char* const kWords[2][5] = {{"cut", "freq", "fc", "vcf", nullptr}, {"res", "emph", "q", "peak", nullptr}};
		int want = i - 1;
		for (int sub = 0; sub < w.twin->subs[0] && sub < core::kTwinSubs; sub++)
			for (int e = 0; e < push::kEncoders; e++) {
				const core::TwinCell& cell = w.twin->at(0, sub, e);
				if (!cell.on)
					continue;
				char low[12];
				size_t n = 0;
				for (; cell.name[n] && n + 1 < sizeof(low); n++)
					low[n] = static_cast<char>(cell.name[n] >= 'A' && cell.name[n] <= 'Z' ? cell.name[n] - 'A' + 'a' : cell.name[n]);
				low[n] = 0;
				for (int k = 0; kWords[want][k]; k++)
					if (want == 1 && k == 2 ? std::strcmp(low, "q") == 0 : std::strncmp(low, kWords[want][k], std::strlen(kWords[want][k])) == 0)
						return core::twinSlot(0, sub, e);
			}
		const core::TwinCell& first = w.twin->at(0, 0, want);
		return first.on ? core::twinSlot(0, 0, want) : -1;
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int tl = twinLive(i);
		if (tl >= 0) {  // (2026-11-05) the synth's Cutoff / Reso
			std::snprintf(name, ns, "%s", w.twin->cell[tl].name);
			if (vs)
				std::snprintf(value, vs, "%.8s", w.twin->cell[tl].value);
			return liveSet.target(i);
		}
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else
			std::snprintf(name, ns, "%s", id >= 0 ? kSpec[id].label : core::Live::page2(i) ? "--" : "");
		if (id >= 0)
			valueText(id, value, vs);
		else if (vs)
			value[0] = 0;
		return liveSet.target(i);
	}
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage());
		if (!down || !livePage() || !del)
			return;
		char msg[48];
		if (liveSet.assigned(i)) {
			keep("LIVE back");
			liveSet.reset(i);
		}
		liveSet.assignedText(i, modTable(), kSpec[kPage1[i]].label, msg, sizeof(msg));
		sayf("%s", msg);
	}
	void liveDevice(int q) {
		char msg[48];
		if (q == 0xFF && livePage() && liveSet.touched) {
			int s = liveSet.arm();
			if (liveSet.learning >= 0)
				liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			sayf("%s", msg);
		}
		else if (q == 0 && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			sayf("%s", msg);
		}
	}
	/// Learning: setting `id` (autoTarget) of a tab takes the place.
	bool liveLearn(int id) {
		if (!liveSet.learnWants(modTable(), id))
			return false;
		char msg[48];
		keep("LIVE");
		liveSet.learnTurn(modTable(), id);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		sayf("%s", msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keep("LIVE");
		liveSet.applyAsk(s, index, modTable());
		char msg[48];
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? kSpec[kPage1[s]].label : "", msg, sizeof(msg));
		sayf("%s", msg);
	}
	// The Device pages' settings that are no Rack params.
	bool extra(int id, float& lo, float& hi, float& v) const {
		const Phrase& ph = slot[cur];
		switch (id) {
			case X_LENGTH: lo = 1.f; hi = static_cast<float>(kMaxSteps); v = ph.length; return true;
			case X_DIV: lo = 0.f; hi = 4.f; v = ph.div; return true;
			case X_SEED: lo = 0.f; hi = 9999.f; v = static_cast<float>(seed % 10000u); return true;
			case X_ROTATE: lo = -1.f; hi = 1.f; v = 0.f; return true;
			case X_FOLLOW: lo = 0.f; hi = 1.f; v = follow ? 1.f : 0.f; return true;
			case X_AUTOSTORE: lo = 0.f; hi = 1.f; v = autoStore ? 1.f : 0.f; return true;
			case X_CTRSIDE: lo = 0.f; hi = 1.f; v = ctrOther ? 1.f : 0.f; return true;
			case X_MUTKIND: lo = 0.f; hi = static_cast<float>(MutKinds - 1); v = static_cast<float>(mutKind); return true;
			case X_KEEP: lo = 0.f; hi = static_cast<float>(KP_COUNT - 1); v = static_cast<float>(keepPart); return true;
			case X_CLIPPAGE: lo = 1.f; hi = static_cast<float>(pagesOf()); v = static_cast<float>(page + 1); return true;
			case X_REST:
			case X_TIE: lo = 0.f; hi = 1.f; v = stepRec ? 1.f : 0.f; return true;
			case X_OCT: lo = -3.f; hi = 3.f; v = static_cast<float>(octaveShift); return true;
			case X_CHNEXT: lo = 0.f; hi = static_cast<float>(kSlots); v = static_cast<float>(sceneChain.next(cur) + 1); return true;
			case X_CHTIMES: lo = 1.f; hi = static_cast<float>(core::kChainPassesMax); v = static_cast<float>(sceneChain.times(cur)); return true;
			case X_TARGET: lo = 0.f; hi = static_cast<float>(targets.count); v = static_cast<float>(targetIndex() + 1); return true;
			case X_FROM: lo = 0.f; hi = static_cast<float>(FROM_COUNT - 1); v = static_cast<float>(harmFrom); return true;
			case X_TWINLAYER: lo = 0.f; hi = 2.f; v = static_cast<float>(twinLayer); return true;
			case X_STEP_ORN: {
				lo = 0.f;
				hi = static_cast<float>(OrnCount - 1);
				int i = ph.find(heldStep >= 0 ? heldStep : cursor);
				v = i >= 0 ? ph.n[i].orn : 0.f;
				return true;
			}
			case X_VOWEL: {  // (SONS2 voix) the step held: its vowel; else the base
				lo = 0.f;
				hi = static_cast<float>(kVowels - 1);
				v = static_cast<float>(vowelBase);
				int i = heldStep >= 0 ? ph.find(heldStep) : -1;
				if (i >= 0) {
					int k = ph.n[i].locks.find(kVowelLock);
					if (k >= 0)
						v = std::round(ph.n[i].locks.value[k] * (kVowels - 1));
				}
				return true;
			}
			case X_SING: lo = 0.f; hi = 1.f; v = sing ? 1.f : 0.f; return true;
			case X_AUTOEVERY: lo = 0.f; hi = static_cast<float>(kAutoEverySteps - 1); v = static_cast<float>(autoEvery); return true;
			case X_AUTOCHANCE: lo = 0.f; hi = 1.f; v = autoChance; return true;
			case X_AUTOMODE: lo = 0.f; hi = 1.f; v = autoDrift ? 1.f : 0.f; return true;
			case X_TRIGMODE: lo = 0.f; hi = 1.f; v = trigNow ? 1.f : 0.f; return true;
			case X_LEASH: lo = 0.f; hi = static_cast<float>(core::kLeashSteps - 1); v = static_cast<float>(leash); return true;  // (2026-12-10)
			case X_HOMEEVERY: lo = 0.f; hi = static_cast<float>(core::kHomeEverySteps - 1); v = static_cast<float>(homeEvery); return true;
			case X_MASTER: lo = 0.f; hi = 1.f; v = master; return true;
			case X_CHAOS: lo = 0.f; hi = 1.f; v = chaos; return true;  // (lot1512 liste)
			default: return genPageValue(id, lo, hi, v);  // (chant2)
		}
	}
	/// The length or the division set by hand: GEN writes in it now (lot 0812B, C6).
	void shapeByHand() {
		genShape = true;
		genShapeStyle = genStyleNow();
	}
	void extraSet(int id, float v) {
		if (id == X_MASTER) {
			master = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			return;
		}
		Phrase& ph = slot[cur];
		int n = static_cast<int>(std::lround(v));
		if (id == X_LENGTH && n != ph.length) {
			keepGesture(300, "length");
			ph.length = static_cast<uint8_t>(n < 1 ? 1 : (n > kMaxSteps ? kMaxSteps : n));
			ph.fit();
			shapeByHand();
		}
		else if (id == X_DIV && n != ph.div) {
			keepGesture(301, "division");
			ph.div = static_cast<uint8_t>(n < 0 ? 0 : (n > 4 ? 4 : n));
			ph.fit();
			shapeByHand();
		}
		else if (id == X_SEED)
			seed = static_cast<uint32_t>(n > 0 ? n : 10000);  // the seed shown is the one set (seed % 10000)
		else if (id == X_ROTATE && n != 0)
			rotate(n > 0 ? 1 : -1);
		else if (id == X_FOLLOW)
			follow = n > 0;
		else if (id == X_AUTOSTORE)
			setAutoStore(n > 0);
		else if (id == X_CTRSIDE)
			setCtrOther(n > 0);
		else if (id == X_MUTKIND)
			setMutKind(n);
		else if (id == X_KEEP)
			setKeepPart(n);
		else if (id == X_CLIPPAGE || id == X_OCT || id == X_REST || id == X_TIE)
			clipSet(id, n);
		else if (id == X_CHNEXT || id == X_CHTIMES)
			chainSet(id, n, 303);
		else if (id == X_TARGET)
			setTarget(n);
		else if (id == X_FROM)
			setHarmFrom(n);
		else if (id == X_TWINLAYER)
			setTwinLayer(n);
		else if (id == X_VOWEL)
			setVowel(n, 304);
		else if (id == X_SING)
			setSing(n > 0);
		else if (id == X_AUTOEVERY)  // (2026-12-10) + STYLE 2/2 AUTO
			setAutoEvery(n);
		else if (id == X_AUTOCHANCE)
			setAutoChance(v);
		else if (id == X_AUTOMODE)
			setAutoDrift(n > 0);
		else if (id == X_TRIGMODE)
			setTrigNow(n > 0);
		else if (id == X_LEASH)  // (2026-12-10) the leash of DRIFT
			setLeash(n);
		else if (id == X_HOMEEVERY)
			setHomeEvery(n);
		else if (id == X_CHAOS)  // (lot1512 liste)
			setChaos(v);
		else if (genPageId(id))  // (chant2)
			setGenPage(id, v);
		else if (id == X_STEP_ORN) {
			int at = heldStep >= 0 ? heldStep : cursor;
			int i = ph.find(at);
			if (i < 0) {
				sayf("STEP %d: no note here", at + 1);
				return;
			}
			keepGesture(302, "ornament of a step");
			ph.n[i].orn = static_cast<uint8_t>(n < 0 ? 0 : (n >= OrnCount ? OrnCount - 1 : n));
			stepEdited = true;
			sayf("STEP %d ORNAMENT: %s", at + 1, kOrnamentNames[ph.n[i].orn]);
		}
	}
	// --- the chain of the scenes (2026-11-04, core/SceneChain.hpp) -----------------------------
	/// "CHAIN S1 x3 > S2", "CHAIN S1: no chain".
	void chainSay(int s) {
		char t[40];
		sceneChain.text(s, false, t, sizeof(t));
		sayf("CHAIN %s", t);
	}
	/// PAS 4/4 CHAIN: Next (0 none, 1..8) or Times of the scene that plays, one
	/// entry of Undo a gesture (`gesture`: the encoder's, or the panel's).
	void chainSet(int id, int n, int gesture) { chainSetOf(cur, id, n, gesture); }
	/// (2026-11-05) The same for scene `s` (a scene held + encoder 1 / 2).
	void chainSetOf(int s, int id, int n, int gesture) {
		if (s < 0 || s >= kSlots)
			return;
		int next = sceneChain.next(s), times = sceneChain.times(s);
		if (id == X_CHNEXT)
			next = n - 1;
		else
			times = n;
		core::SceneChain<kSlots> after = sceneChain;
		if (!after.set(s, next, times, core::kChainPassesMax))
			return;
		keepGesture(gesture, "chain");
		sceneChain.copyFrom(after);
		chainSay(s);
	}
	/// (2026-11-05, the live charter) The scene button held, -1 = none.
	int sceneHeldNow() const {
		for (int s = 0; s < kSlots; s++)
			if (scene[s].down)
				return s;
		return -1;
	}
	/// A scene held + encoder 1 = its Next, encoder 2 = its Times (the other
	/// encoders do nothing meanwhile). The hold is then no store: one that
	/// stored already is taken back, and the release recalls nothing.
	void sceneHeldEncoder(int s, int e, int delta) {
		SceneHold& h = scene[s];
		if (h.stored && !h.turned)
			unstore(s);
		h.stored = true;  // no store at 0.5 s, no recall when let go
		h.turned = true;
		if (e == 0)
			chainSetOf(s, X_CHNEXT, sceneChain.next(s) + 1 + (delta > 0 ? 1 : -1), 3101);
		else if (e == 1)
			chainSetOf(s, X_CHTIMES, sceneChain.times(s) + (delta > 0 ? 1 : -1), 3102);
	}
	/// A scene held + another scene (or the panel): `from` chains to `to`, the
	/// same pair again = off; `to` < 0 = no chain. One entry of Undo.
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kSlots)
			return;
		if (to < 0 && !sceneChain.chained(from)) {
			chainSay(from);
			return;
		}
		char what[24];
		std::snprintf(what, sizeof(what), "chain of scene %s", session::sceneTag(from));
		keep(what);
		if (to < 0)
			sceneChain.unlink(from);
		else
			sceneChain.toggle(from, to);
		chainSay(from);
	}
	/// (2026-11-04) PAS 2/3 CLIP set to `n` (the panel): PAGE 1.., OCT, REST /
	/// TIE n > 0 = one written in step record.
	void clipSet(int id, int n) {
		if (id == X_CLIPPAGE) {
			int to = n - 1 < 0 ? 0 : (n - 1 >= pagesOf() ? pagesOf() - 1 : n - 1);
			if (to != page) {
				page = to;
				follow = false;
				cursor = page * core::kStepsPerPage + cursor % core::kStepsPerPage;
			}
		}
		else if (id == X_OCT) {
			octaveShift = n > 3 ? 3 : (n < -3 ? -3 : n);
			sayf("OCTAVE: %+d", octaveShift);
		}
		else if (n > 0 && stepRec)
			stepRow(id == X_REST ? core::ROW_REST : core::ROW_TIE);
		else if (n > 0)
			sayf("%s: only in step record", id == X_REST ? "REST" : "TIE");
	}
	/// (2026-11-04) An encoder of PAS 2/3 CLIP: what the old row did, a detent
	/// a press (LEN: Shift = a bar; REST / TIE: in step record, one a detent).
	void clipEncoder(int id, int delta) {
		if (delta == 0)
			return;
		bool up = delta > 0;
		switch (id) {
			case X_CLIPPAGE: stepRow(up ? core::ROW_PAGE_NEXT : core::ROW_PAGE_BACK); break;
			case X_LENGTH: stepRow(up ? core::ROW_LEN_UP : core::ROW_LEN_DOWN); break;
			case X_OCT: stepRow(up ? core::ROW_OCT_UP : core::ROW_OCT_DOWN); break;
			case X_REST:
			case X_TIE:
				if (!stepRec) {
					sayf("%s: only in step record", id == X_REST ? "REST" : "TIE");
					break;
				}
				for (int k = 0; up && k < delta && k < kMaxSteps; k++)
					stepRow(id == X_REST ? core::ROW_REST : core::ROW_TIE);
				break;
			default: break;
		}
	}
	// --- (2026-11-12) LINK: TARGET and FROM -------------------------------------------------------
	/// The place of the target in `targets`, -1 = NEXT DOOR or not in the rack now.
	int targetIndex() const {
		for (int i = 0; i < targets.count; i++)
			if (targets.id[i] == target)
				return i;
		return -1;
	}
	/// TARGET (LINK, encoder 1; the panel): 0 = NEXT DOOR, n = the n-th
	/// instrument of `targets`. One entry of Undo a change.
	void setTarget(int n) {
		n = n < 0 ? 0 : (n > targets.count ? targets.count : n);
		int64_t to = n == 0 ? -1 : targets.id[n - 1];
		if (to == target)
			return;
		keepGesture(305, "TARGET");
		target = to;
		if (to < 0) {
			sidesBack();
			targetName[0] = 0;
			sayf("TARGET: NEXT DOOR (beside CHANT)");
		}
		else {
			std::snprintf(targetName, sizeof(targetName), "%s", targets.name[n - 1]);
			sayf("TARGET: %s (in the rack)", targetName);
		}
	}
	/// (souris) Back next door at the Push: the two sides as before the mouse chose a machine,
	/// unless a hand has switched one on since.
	void sidesBack() {
		if (sidesWere && pi(P_CLIP_LEFT) == 0 && pi(P_CLIP_RIGHT) == 0) {
			p[P_CLIP_LEFT] = (sidesWere & 1) ? 1.f : 0.f;
			p[P_CLIP_RIGHT] = (sidesWere & 2) ? 1.f : 0.f;
		}
		sidesWere = 0;
	}
	/// (souris) Plays, with the mouse: `to` = the id of a machine of `targets`, which plays ALONE
	/// (Synth < and Synth > off), PLAYS_BESIDE = the two beside CHANT (both on), PLAYS_NOBODY.
	/// One entry of Undo (`gesture` >= 0: one a turn of the wheel).
	void playOnly(int64_t to, int gesture = -1) {
		int at = -1;
		for (int i = 0; i < targets.count; i++)
			if (targets.id[i] == to)
				at = i;
		if (to >= 0 && at < 0) {
			sayf("PLAYS: that machine is gone");
			return;
		}
		const float side = to == PLAYS_BESIDE ? 1.f : 0.f;
		const int64_t t = to >= 0 ? to : -1;
		if (t == target && p[P_CLIP_LEFT] == side && p[P_CLIP_RIGHT] == side && !cast.on)
			return;
		gesture >= 0 ? keepGesture(gesture, "Plays") : keep("Plays");
		cast.on = false;
		const int on = (pi(P_CLIP_LEFT) ? 1 : 0) | (pi(P_CLIP_RIGHT) ? 2 : 0);
		if (to < 0)
			sidesWere = 0;
		else if (on)
			sidesWere = static_cast<uint8_t>(on);
		target = t;
		p[P_CLIP_LEFT] = p[P_CLIP_RIGHT] = side;
		std::snprintf(targetName, sizeof(targetName), "%s", at >= 0 ? targets.name[at] : "");
		if (at >= 0)
			sayf("PLAYS: %s alone", targetName);
		else
			sayf(to == PLAYS_BESIDE ? "PLAYS: the machines beside CHANT" : "PLAYS: nobody");
	}
	/// (souris) The id of the machine a button of the panel names (playsKey), -1 = gone.
	int64_t playsId(int key) const {
		for (int i = 0; i < targets.count; i++)
			if (playsKey(targets.id[i]) == key)
				return targets.id[i];
		return -1;
	}
	/// CHANT writes notes to a machine now (the one chosen, or one next door whose side is on).
	bool playsSome() const {
		if (cast.on)
			return cast.n > 0;
		return (target >= 0 && !w.targetGone) || (w.sideId[0] >= 0 && pi(P_CLIP_LEFT)) || (w.sideId[1] >= 0 && pi(P_CLIP_RIGHT));
	}
	/// (souris) A box of the list "PLAYS" ticked or not: the side of the machine when it is next
	/// door; else the machine chosen, when CHANT plays nobody yet (two sides and one machine
	/// chosen are all it writes to: any other one follows it, LINKS > NOTES).
	void playsTick(int key, bool on) {
		const int64_t id = playsId(key);
		if (id < 0) {
			sayf("PLAYS: that machine is gone");
			return;
		}
		if (cast.on) {  // (app) chosen one by one: this one too, with what its kind plays, or no more
			const int at = cast.find(id);
			if ((at >= 0) == on)
				return;
			if (on && cast.n >= Cast::kMax) {
				sayf("PLAYS: %d machines at most", Cast::kMax);
				return;
			}
			keep("Plays");
			if (on)
				cast.add(id, isBass(id) && pi(P_BASS_MODE) != 0 ? 4 : (pi(P_COUNTER_TO_SYNTH) == 1 ? 3 : 1));
			else
				cast.drop(at);
			return;
		}
		if (target < 0)
			for (int s = 0; s < 2; s++)
				if (w.sideId[s] == id) {
					const int side = s ? P_CLIP_RIGHT : P_CLIP_LEFT;
					if ((pi(side) != 0) == on)
						return;
					keep("Plays");
					p[side] = on ? 1.f : 0.f;
					sayf(on ? "PLAYS: the synth on the %s too" : "PLAYS: no more the synth on the %s", s ? "right" : "left");
					return;
				}
		if (on ? !playsSome() : target == id)
			playOnly(on ? id : PLAYS_NOBODY);
	}
	bool isBass(int64_t id) const {
		for (int i = 0; i < targets.count; i++)
			if (targets.id[i] == id)
				return targets.bass[i];
		return false;
	}
	bool isMono(int64_t id) const {
		for (int i = 0; i < targets.count; i++)
			if (targets.id[i] == id)
				return targets.mono[i];
		return false;
	}
	/// Synth < and Synth >, 1 (left) + 2 (right).
	uint8_t sidesOn() const { return static_cast<uint8_t>((pi(P_CLIP_LEFT) ? 1 : 0) | (pi(P_CLIP_RIGHT) ? 2 : 0)); }
	/// (app) WHO PLAYS IT: the machine `key` (playsKey) gets the part `part` (0 the melody, 1 the counter-melody, 2 the bass)
	/// or no more. The first choice starts from what plays now.
	void partTo(int part, int key, bool on) {
		const int64_t id = playsId(key);
		if (id < 0) {
			sayf("PLAYS: that machine is gone");
			return;
		}
		Cast c = cast.on ? cast : castSeen;
		int at = c.find(id);
		const int bit = 1 << part;
		if ((at >= 0 && (c.what[at] & bit) != 0) == on)
			return;
		if (at < 0) {
			if (!c.add(id, 0)) {
				sayf("PLAYS: %d machines at most", Cast::kMax);
				return;
			}
			at = c.n - 1;
		}
		c.what[at] = static_cast<uint8_t>(on && isMono(id) ? bit : c.what[at] ^ bit);  // one voice: this part instead of the other
		if (!c.what[at])
			c.drop(at);
		keep("Plays");
		c.on = true;
		c.target = target;
		c.sides = sidesOn();
		cast = c;
	}
	/// (ultime) Twin (LINK, encoder 4; the panel): the sound of a CANOPEE the twin
	/// tabs turn (0 FOCUS, 1 S1, 2 S2); the module tells its TwinLink.
	int twinLayer = 0;
	void setTwinLayer(int n) {
		n = n < 0 ? 0 : (n > 2 ? 2 : n);
		if (n == twinLayer)
			return;
		keepGesture(307, "Twin");
		twinLayer = n;
		static const char* const kWhy[3] = {"FOCUS (the sound CANOPEE edits)", "S1 (CANOPEE's SOUND 1)", "S2 (CANOPEE's SOUND 2)"};
		sayf("TWIN: %s", kWhy[n]);
	}
	/// FROM (LINK, encoder 2; the panel): whose chords CHANT follows.
	void setHarmFrom(int n) {
		n = n < 0 ? 0 : (n >= FROM_COUNT ? FROM_COUNT - 1 : n);
		if (n == harmFrom)
			return;
		keepGesture(306, "FROM");
		harmFrom = n;
		static const char* const kWhy[FROM_COUNT] = {"FIRST (the first publisher placed)", "AUTO (CANOPEE, else a Chords)",
			"CANOPEE (only)", "CHORDS (only)"};
		sayf("CHORDS FROM: %s", kWhy[n]);
	}
	/// COUNTER > SAME / OTHER (SOURCE 2/2): one entry of Undo a change.
	void setCtrOther(bool on) {
		if (on == ctrOther)
			return;
		keep("COUNTER >");
		ctrOther = on;
		sayf("COUNTER > %s", on ? "the synth on the other side" : "the same synth as the melody");
	}
	/// (r1) + STYLE Keep: what GEN and MUTATE leave of the phrase.
	void setKeepPart(int k) {
		k = k < 0 ? 0 : (k >= KP_COUNT ? KP_COUNT - 1 : k);
		if (k == keepPart)
			return;
		keepGesture(8000 + X_KEEP, "KEEP");
		keepPart = k;
		sayf(k == KP_OFF ? "KEEP: nothing (GEN writes all)" : k == KP_RHYTHM ? "KEEP RHYTHM: new notes on it" : "KEEP NOTES: on a new rhythm");
	}
	/// (r1) The kind MUTATE does under Keep: RHYTHM kept = the notes, the octaves,
	/// the ornaments only (ALL: NOTES); NOTES kept = the rhythm, the accents,
	/// the fill (ALL: RHYTHM).
	int keptKind(int k) const {
		if (keepPart == KP_RHYTHM && (k == MutAll || k == MutRhythm || k == MutAccents || k == MutFill))
			return MutNotes;
		if (keepPart == KP_NOTES && (k == MutAll || k == MutNotes || k == MutOctaves))
			return MutRhythm;
		return k;
	}
	/// (r1) GEN under Keep: `out` (what GEN wrote) and `was` (the phrase before)
	/// made one: RHYTHM = `was`'s notes in time with `out`'s degrees in turn;
	/// NOTES = `out`'s notes in time with `was`'s degrees in turn.
	/// (chant2) Quarter by quarter: what comes back in the form comes back here too.
	static void keepMerge(int keep, const Phrase& was, Phrase& out) {
		if (keep == KP_OFF || !was.has() || !out.has())
			return;
		out = tune::merged(keep == KP_RHYTHM ? was : out, keep == KP_RHYTHM ? out : was);
	}
	/// The kind of MUTATE New does (+ STYLE, Mut Kind): one entry of Undo a change.
	void setMutKind(int k) {
		k = k < 0 ? 0 : (k >= MutKinds ? MutKinds - 1 : k);
		if (k == mutKind)
			return;
		keepGesture(304, "MUTATE kind");
		mutKind = k;
		sayf("NEW = MUTATE %s", kMutKindNames[k]);
	}
	/// The whole phrase a step later (`d` = +1) or earlier, round.
	void rotate(int d, bool keepIt = true) {
		Phrase& ph = slot[cur];
		if (!ph.has())
			return;
		if (keepIt)
			keepGesture(303, "rotate");
		for (int i = 0; i < ph.count; i++)
			ph.n[i].start = static_cast<uint8_t>(theory::floorMod(ph.n[i].start + d, ph.length));
		ph.fit();
		sayf("ROTATE: %s", d > 0 ? "a step later" : "a step earlier");
	}
	// The pages as core::deviceDraw / deviceNudge read them.
	// --- (2026-11-17, SONS2 voix) the vowels the melody sings ---------------------------------
	/// VOWEL turned: the step held gets its vowel (a lock), else the base one.
	void setVowel(int n, int gesture) {
		n = n < 0 ? 0 : (n >= kVowels ? kVowels - 1 : n);
		Phrase& ph = slot[cur];
		int i = heldStep >= 0 ? ph.find(heldStep) : -1;
		if (heldStep >= 0 && i < 0) {
			sayf("STEP %d: no note here", heldStep + 1);
			return;
		}
		char name[4];
		core::deviceStepName(kVowelSteps, n, name, sizeof(name));
		if (i >= 0) {
			keepGesture(gesture, "vowel of a step");
			if (!ph.n[i].locks.set(kVowelLock, static_cast<float>(n) / (kVowels - 1)))
				sayf("LOCKS: eight on this note already");
			else
				sayf("STEP %d SINGS %s", heldStep + 1, name);
			stepEdited = true;
			return;
		}
		if (n == vowelBase)
			return;
		keepGesture(gesture, "vowel");
		vowelBase = n;
		sayf("VOWEL: %.7s (notes without one)", name);
	}
	void setSing(bool on) {
		if (on == sing)
			return;
		keep("sing");
		sing = on;
		sayf("SING: %s", on ? "GEN and MUTATE write the vowels" : "OFF");
	}
	/// The vowel the melody sings now, 0..1 (the note that plays: its lock,
	/// else the base vowel; the hand: the base vowel).
	float sungVowel() const {
		const Locks& L = playLocks();  // (lot 0812F) as they slide
		int i = L.find(kVowelLock);
		return i >= 0 ? L.value[i] : static_cast<float>(vowelBase) / (kVowels - 1);
	}
	/// SING: the vowels of a phrase written by GEN (all its notes) or MUTATE
	/// (the notes without one), syllables of a song: a word of two or three
	/// vowels drawn for the phrase, walked note after note; a long note opens
	/// (A, O), a short one closes (I, E), the last of the phrase sometimes hums
	/// (M) or rounds (U).
	static void singPhrase(Phrase& ph, uint32_t sd, bool all) {
		static const uint8_t kWords[8][3] = {{0, 3, 0}, {0, 1, 2}, {3, 4, 0}, {1, 0, 1}, {2, 0, 3}, {0, 0, 4}, {3, 0, 1}, {4, 3, 0}};
		// (FIX2) The seed mixed first (and the caller adds the phrase's hash): GEN's
		// seeds were few and close together and the xorshift's first draws followed
		// them, so the last note always rounded (U) and never hummed (M 0 in 1 230
		// notes, E and I never at the end).
		uint32_t h = sd ^ 0x5A17C0DEu;
		h ^= h >> 16;
		h *= 0x7FEB352Du;
		h ^= h >> 15;
		h *= 0x846CA68Bu;
		h ^= h >> 16;
		Rng r(h);
		const uint8_t* word = kWords[r.below(8)];
		int len = 2 + r.below(2);
		int at = 0;
		for (int i = 0; i < ph.count; i++) {
			Note& n = ph.n[i];
			if (!all && n.locks.has(kVowelLock))
				continue;
			int v = word[at % len];
			at++;
			if (n.len >= 4 && (v == 2 || v == 1) && r.below(2) == 0)
				v = r.below(2) ? 0 : 3;  // a long note opens
			else if (n.len <= 1 && (v == 0 || v == 3) && r.below(3) == 0)
				v = r.below(2) ? 2 : 1;  // a short one closes
			if (i == ph.count - 1 && r.below(5) < 2)
				v = r.below(2) ? 5 : 4;  // the end hums or rounds
			n.locks.set(kVowelLock, static_cast<float>(v) / (kVowels - 1));
		}
	}

	struct Knobs : core::DeviceParams {
		Core* c;
		explicit Knobs(const Core* core) : c(const_cast<Core*>(core)) {}
		float deviceMin(int id) const override {
			float lo, hi, v;
			return c->extra(id, lo, hi, v) ? lo : kSpec[id].min;
		}
		float deviceMax(int id) const override {
			float lo, hi, v;
			return c->extra(id, lo, hi, v) ? hi : kSpec[id].max;
		}
		float deviceGet(int id) const override {
			float lo, hi, v;
			return c->extra(id, lo, hi, v) ? v : c->p[id];
		}
		void deviceSet(int id, float value) override {
			float lo, hi, v;
			if (c->extra(id, lo, hi, v))
				c->extraSet(id, value);
			else {
				c->p[id] = value;
				c->densTouch(id);  // (lot2012 chant2)
			}
		}
	};

	// --- Device: the eight tabs ---------------------------------------------------------------
	/// Core's Device button (Instrument::ownDevicePage): 0 = the modes, a flat
	/// page of kTabs, or Instrument's asks: 0xFF Device (the next sub-page of
	/// the tab shown, or the tab shown last), 0xFE Shift + Device, 0xFD Add Effect.
	/// `q`: a flat page of the tabs as they are now (tabsNow(): kTabs, with the
	/// synth's FILTRE, AMPLI, FX when CHANT plays one; without one, the flat
	/// pages of kTabs, as before).
	void devicePage(int q) {
		liveDevice(q);
		core::TabSet ts = tabsNow();
		nav.shown = shownFlat(ts);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(ts, q == 0xFE);
		else if (q == 0xFD) {
			// Add Effect = the FX tab: the synth's (twinned); CHANT has none of its own: it says so.
			if (!ts.active(core::TAB_FX)) {
				sayf("FX: the synth's (none linked)");
				return;
			}
			q = ts.page(core::TAB_FX, nav.sub[core::TAB_FX]);
		}
		q = q < 0 ? 0 : (q > ts.total() ? ts.total() : q);
		int page = fromFlat(ts, q);
		if (page == devPage)
			return;
		bool wasStyle = styleView();
		nav.show(ts, q);
		devPage = page;
		twinTurnSlot = -1;
		if (wasStyle != styleView()) {
			if (nHeld > 0 && !hold)
				releaseHand();
			heldStep = -1;
		}
	}
	void tabPress(int tab) {
		core::TabSet ts = tabsNow();
		nav.shown = shownFlat(ts);
		if (nav.press(ts, tab))
			devicePage(nav.shown);
		else if (core::twinOfTab(tab) >= 0)
			// (2026-11-12) Dark without a synth: what lights it.
			sayf("%.6s: the synth's (MACHINE)", core::kTabNames[tab]);
		else
			sayf("%.7s: none (CHANT has no sound)", core::kTabNames[tab]);
	}

	// --- twinned: the synth's FILTRE, AMPLI, FX on CHANT's tabs (core/Twin.hpp) -------------
	// (2026-11-03) While CHANT plays a synth (World::twin: what it publishes),
	// its dark tabs FILTRE, AMPLI and FX are that synth's (its own tab pages for
	// RACINE and CANOPEE, its Device pages that fit for a replica): turned from
	// here (the synth takes the ask on its own thread), shown "> CANOPEE" in the
	// header; a step held + an encoder = a lock of the step on that control
	// (played with the note, given back after it); Undo takes a turn back.
	bool twinOn() const { return w.twin && w.twin->total() > 0; }
	/// The tabs as the Push shows them now.
	core::TabSet tabsNow() const {
		core::TabSet t = kTabs;
		if (twinOn())
			for (int k = 0; k < core::kTwinTabs; k++)
				t.pages[core::kTwinTab[k]] = w.twin->subs[k];
		return t;
	}
	static int twinTabOf(int page) { return (page - DP_TWIN) / core::kTwinSubs; }
	static int twinSubOf(int page) { return (page - DP_TWIN) % core::kTwinSubs; }
	/// devPage as a flat page of `ts` (0 = none).
	int shownFlat(const core::TabSet& ts) const {
		if (devPage <= DP_NONE)
			return 0;
		if (twinPage(devPage))
			return ts.page(core::kTwinTab[twinTabOf(devPage)], twinSubOf(devPage));
		int t = kTabs.tabOf(devPage);
		return t < 0 ? 0 : ts.page(t, kTabs.subOf(devPage));
	}
	/// Flat page `q` of `ts` as a devPage.
	int fromFlat(const core::TabSet& ts, int q) const {
		int t = ts.tabOf(q);
		if (t < 0)
			return DP_NONE;
		int k = core::twinOfTab(t);
		if (k >= 0)
			return twinOn() ? DP_TWIN + k * core::kTwinSubs + ts.subOf(q) : DP_NONE;
		return kTabs.page(t, ts.subOf(q));
	}
	/// The slot (core::twinSlot) of encoder `e` on the twin page shown, -1 = none.
	int twinSlotOf(int e) const {
		if (!twinPage(devPage) || e < 0 || e >= push::kEncoders)
			return -1;
		return core::twinSlot(twinTabOf(devPage), twinSubOf(devPage), e);
	}
	/// The synth went (or has fewer pages): its page closes.
	void twinCheck() {
		if (!twinPage(devPage))
			return;
		if (!twinOn() || twinSubOf(devPage) >= w.twin->subs[twinTabOf(devPage)]) {
			devPage = DP_NONE;
			nav.shown = 0;
			twinTurnSlot = -1;
		}
	}
	// What CHANT asks of the synth (the module sends it after each call).
	core::TwinAsk twinOut[64];
	int twinOutN = 0;
	void twinSend(int slot, float norm) {
		if (slot < 0 || slot >= core::kTwinCells)
			return;
		for (int i = 0; i < twinOutN; i++)
			if (twinOut[i].slot == slot) {
				twinOut[i].norm = norm;  // the last one wins
				return;
			}
		if (twinOutN < 64) {
			twinOut[twinOutN].slot = static_cast<int16_t>(slot);
			twinOut[twinOutN].norm = norm;
			twinOutN++;
		}
	}
	// A turn: its value goes on from what was sent last (the synth shows it a
	// little later), the same gesture.
	int twinTurnSlot = -1;
	float twinTurnValue = 0.f;
	void twinEncoder(int e, int delta) {
		int sl = twinSlotOf(e);
		if (sl < 0 || !twinOn())
			return;
		const core::TwinCell& cell = w.twin->cell[sl];
		if (!cell.on)
			return;
		Note* held = stepView() && heldStep >= 0 ? heldNote() : nullptr;
		int lockId = kTwinLock + sl;
		if (held) {
			// A lock of the step on that control of the synth.
			stepEdited = true;
			if (del) {
				if (held->locks.has(lockId)) {
					keep("lock off");
					held->locks.remove(lockId);
					sayf("STEP %d: %s unlocked", heldStep + 1, cell.name);
				}
				return;
			}
			keepGesture(2100 + e, "lock of a step");
			float now = core::stepPlay(glideBase(lockId), held->locks.get(lockId, cell.norm));
			float v = core::twinNudge(now, cell.positions, delta, shift);
			if (!held->locks.set(lockId, storeLock(lockId, v)))
				sayf("LOCKS: eight on this note already");
			return;
		}
		twinTurn(sl, delta);
	}
	/// A turn of control `sl` of the synth (its tab, or a LIVE encoder of
	/// Note, 2026-11-05): one entry of Undo a gesture, Undo sends it back.
	void twinTurn(int sl, int delta) {
		if (sl < 0 || sl >= core::kTwinCells || !twinOn())
			return;
		const core::TwinCell& cell = w.twin->cell[sl];
		if (!cell.on)
			return;
		int gesture = 8000 + sl;
		bool going = undo.gesture == gesture && undo.count > 0 && twinTurnSlot == sl;
		float before = going ? twinTurnValue : cell.norm;
		float v = core::twinNudge(before, cell.positions, delta, shift);
		if (State* s = undo.keepGesture(gesture, "%s %s", w.twin->machine, cell.name)) {
			s->energy = s->libertyOwn = false;
			capture(*s);
			s->twin.on = true;
			s->twin.module = w.twinId;
			s->twin.slot = static_cast<int16_t>(sl);
			s->twin.before = before;
			s->twin.after = v;
		}
		else if (undo.count > 0) {
			State::TwinUndo& tw = undo.entry[(undo.first + undo.count - 1) % decltype(undo)::kLevels].state.twin;
			if (tw.on && tw.slot == sl)
				tw.after = v;
		}
		twinTurnSlot = sl;
		twinTurnValue = v;
		twinSend(sl, v);
		for (int i = 0; i < twinHeldN; i++)
			if (twinHeld[i].slot == sl)
				twinHeld[i].base = v;  // a lock plays it now: the hand's value comes back after
	}
	// --- (lot 0812F, glisse, G7) FREEZE ---------------------------------------------------------------
	/// Fixed Length + New: what the dice (PROB, A:B, PRE) decided on the last pass of
	/// the phrase that plays written in its notes: a note that played plays
	/// always, one that did not is gone. FILL and FIRST are the player's. One
	/// entry of Undo. Returns the notes written.
	int freezeDice() {
		Phrase& ph = slot[cur < 0 || cur >= kSlots ? 0 : cur];
		int n = 0;
		for (int i = 0; i < ph.count; i++) {
			bool plays = false;
			if (noteIsDice(ph.n[i].cond, ph.n[i].prob) && diceMemo.result(i, plays))
				n++;
			else if (freezeLocks(ph, i, false))  // (lot 1512, verrous) a lock's dice
				n++;
		}
		if (n == 0 || fillMade) {
			sayf("%s", w.running ? "BAKE: no dice on this pass" : "BAKE: play it a pass first");
			return 0;
		}
		keep("dice frozen");
		for (int i = ph.count - 1; i >= 0; i--) {
			freezeLocks(ph, i, true);
			bool plays = false;
			if (!noteIsDice(ph.n[i].cond, ph.n[i].prob) || !diceMemo.result(i, plays))
				continue;
			ph.n[i].cond = C_ALWAYS;
			ph.n[i].prob = 100;
			if (!plays)
				ph.remove(i);
		}
		diceMemo.clear();
		std::memset(lockSeenAt, 0, sizeof(lockSeenAt));  // (lot 1512, verrous)
		sayf("BAKE: %d steps written", n);
		return n;
	}
	/// (lot 1512, verrous) The locks of note `i` whose condition is dice (A:B,
	/// PRE): played on the last pass = always, not = gone (a RATCH / VEL lock that
	/// played becomes the note's own). `write` false: only whether there is one.
	bool freezeLocks(Phrase& ph, int i, bool write) {
		if (i < 0 || i >= kMaxNotes || !lockSeenAt[i])
			return false;
		Note& n = ph.n[i];
		bool any = false;
		for (int k = 0; k < Locks::kMax; k++) {
			const int id = n.locks.id[k];
			if (!((lockSeenAt[i] >> k) & 1u) || id < 0 || !condIsDice(n.locks.cond[k]))
				continue;
			any = true;
			if (!write)
				continue;
			const bool played = (lockPlayedAt[i] >> k) & 1u;
			if (played && !pseudoLock(id)) {
				n.locks.cond[k] = 0;
				continue;
			}
			if (played) {
				const int b = pseudoByte(n.locks.value[k]);
				if (id == kLockRatch)
					n.ratch = static_cast<uint8_t>(b < 1 ? 1 : (b > kMaxRatchet ? kMaxRatchet : b));
				else
					n.vel = static_cast<uint8_t>(b < 1 ? 1 : (b > 127 ? 127 : b));
			}
			n.locks.remove(id);
		}
		return any;
	}

	// --- (lot 0812F, glisse, G2) the locks that slide ---------------------------------------------
	/// Note `i` of `ph` starts (its first strike): when it slides its locks
	/// (Note::glide), they go to the next note's over the gap to it.
	void glideStart(const Phrase& ph, int i) {
		glide.stop();
		const Note& n = ph.n[i];
		if (!n.glide || ph.count < 1)
			return;
		const Note& nx = ph.n[i + 1 < ph.count ? i + 1 : 0];
		int gap = static_cast<int>(nx.start) - static_cast<int>(n.start);
		if (gap <= 0)
			gap += ph.length;
		double tickS = tickSec.last > 0.0 ? tickSec.last : 60.0 / ((bpm > 1.f ? bpm : 120.f) * 24.0);
		glide.start(tickS * gap * ph.stepTicks());
		glideNext = nx.locks;
		glideCount = 0;
		glideFill();
	}
	/// The control's own value 0..1 of lock `id` (where a lock slides to or
	/// from when the other note has none).
	float glideBase(int id) const {
		if (id >= 0 && id < kParams) {
			const ParamSpec& s = kSpec[id];
			return s.max > s.min ? (p[id] - s.min) / (s.max - s.min) : 0.f;
		}
		if (id == kVowelLock)
			return static_cast<float>(vowelBase) / (kVowels - 1);
		if (twinLockId(id)) {
			int sl = id - kTwinLock;
			for (int i = 0; i < twinHeldN; i++)
				if (twinHeld[i].slot == sl)
					return twinHeld[i].base;
			return twinOn() ? w.twin->cell[sl].norm : 0.f;
		}
		return 0.f;
	}
	/// A lock that jumps: a setting of steps, a switch of the synth.
	bool glideJumps(int id) const {
		if (id >= 0 && id < kParams)
			return kSpec[id].snap;
		if (twinLockId(id))
			return !twinOn() || w.twin->cell[id - kTwinLock].positions > 0;
		return false;
	}
	void glideFill() {
		glideNow.clear();
		core::glideLocks(curLocks, glideNext, glide.phase(), [this](int id) { return glideBase(id); }, [this](int id) { return glideJumps(id); },
		                 [this](int id, float v) { glideNow.set(id, v); });
	}

	// The locks of the note that sounds on the synth's controls: put on when
	// it starts, given back (the value from before) when it ends or the next
	// note has not that lock. Every sample (advance()), nothing allocated.
	struct TwinHeld {
		int16_t slot;
		float base, value;
	};
	TwinHeld twinHeld[Locks::kMax] = {};
	int twinHeldN = 0;
	int64_t twinHeldOn = -1;  // the synth the locks were put on
	void twinLocks() {
		bool can = twinOn();
		// Given back: what the note that sounds no longer locks (or the synth changed).
		for (int i = 0; i < twinHeldN;) {
			int id = kTwinLock + twinHeld[i].slot;
			if (can && twinHeldOn == w.twinId && playLocks().has(id)) {
				i++;
				continue;
			}
			if (can && twinHeldOn == w.twinId)
				twinSend(twinHeld[i].slot, twinHeld[i].base);
			twinHeld[i] = twinHeld[--twinHeldN];
		}
		if (!can)
			return;
		twinHeldOn = w.twinId;
		const Locks& L = playLocks();  // (lot 0812F) as they slide
		for (int k = 0; k < Locks::kMax; k++) {
			int id = L.id[k];
			if (!twinLockId(id))
				continue;
			int sl = id - kTwinLock;
			float v = core::stepPlay(glideBase(id), L.value[k]);
			int at = -1;
			for (int i = 0; i < twinHeldN; i++)
				if (twinHeld[i].slot == sl)
					at = i;
			if (at < 0 && twinHeldN < Locks::kMax && w.twin->cell[sl].on) {
				twinHeld[twinHeldN].slot = static_cast<int16_t>(sl);
				twinHeld[twinHeldN].base = w.twin->cell[sl].norm;
				twinHeld[twinHeldN].value = v;
				twinHeldN++;
				twinSend(sl, v);
			}
			else if (at >= 0 && twinHeld[at].value != v) {
				twinHeld[at].value = v;
				twinSend(sl, v);
			}
		}
	}
	/// The locks given back now, to the synth they were put on (the module
	/// sends them before it lets that synth go).
	void twinRelease() {
		for (int i = 0; i < twinHeldN; i++)
			twinSend(twinHeld[i].slot, twinHeld[i].base);
		twinHeldN = 0;
	}
	/// A twin page on lines 2-3: the synth's names and values (a lock marked '*').
	void renderTwinPage(core::Canvas& c) const {
		const Note* held = stepView() && heldStep >= 0 ? noteAt(heldStep) : nullptr;
		char buf[24];
		for (int e = 0; e < push::kEncoders; e++) {
			int sl = twinSlotOf(e);
			const core::TwinCell* cell = sl >= 0 && twinOn() ? &w.twin->cell[sl] : nullptr;
			if (!cell || !cell->on) {
				c.setColumn(1, e, "");
				c.setColumn(2, e, "");
				continue;
			}
			bool locked = held && held->locks.has(kTwinLock + sl);
			std::snprintf(buf, sizeof(buf), "%s%s", cell->name, locked ? "*" : "");
			buf[push::kDisplayColumnWidth] = 0;
			c.setColumn(1, e, buf);
			if (locked) {
				const float stored = held->locks.get(kTwinLock + sl, 0.f);
				float v = core::stepPlay(glideBase(kTwinLock + sl), stored);
				if (cell->positions > 1)
					std::snprintf(buf, sizeof(buf), "%d/%d", static_cast<int>(std::lround(v * static_cast<float>(cell->positions - 1))) + 1, cell->positions);
				else
					std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(v * 100.f)));
				core::offsetColumn(buf, sizeof(buf), stored);
			}
			else
				std::snprintf(buf, sizeof(buf), "%.8s", cell->value);
			c.setColumn(2, e, buf);
		}
	}
	// --- (lot 1512, verrous) the gesture: a step held + Fixed Length + an encoder ---------------
	/// The lock encoder `e` reaches with the step held (-1: none).
	int encoderLock(int e) const {
		if (!paged() || devPage == DP_STEP)
			return e == core::SA_VEL ? kLockVel : e == core::SA_RATCH ? kLockRatch : -1;
		if (twinPage(devPage)) {
			const int sl = twinSlotOf(e);
			return sl >= 0 ? kTwinLock + sl : -1;
		}
		if (cvPage())
			return -1;
		const core::DeviceControl& c = kTabPages[devPage - 1].control[e];
		if (c.param == X_VOWEL)
			return kVowelLock;
		return c.param >= 0 && c.param < kParams && lockable(c.param) ? c.param : -1;
	}
	/// The name of lock `id` in eight characters.
	static void lockShort(int id, char* buf, size_t size) {
		const char* k = id >= 0 && id < kParams ? kSpec[id].label : id == kVowelLock ? "Vowel" : id == kLockRatch ? "RATCH" : id == kLockVel ? "VEL" : twinLockId(id) ? "Synth" : "?";
		std::snprintf(buf, size, "%.8s", k);
	}
	/// Fixed Length held + the step held + the encoder of a locked setting: the
	/// condition of its lock (the list of COND). No lock of it: nothing.
	void lockCondTurn(int id, int delta) {
		Note* n = heldNote();
		if (!n)
			return;
		char nm[16];
		lockShort(id, nm, sizeof(nm));
		const int l = id >= 0 ? n->locks.find(id) : -1;
		if (l < 0) {
			sayf("%.8s: no lock (turn first)", id >= 0 ? nm : "here");
			return;
		}
		stepEdited = true;
		keepGesture(990, "condition of a lock");
		const int to = n->locks.cond[l] + (delta > 0 ? 1 : -1);
		n->locks.cond[l] = static_cast<uint8_t>(to < 0 ? 0 : (to >= C_COUNT ? C_COUNT - 1 : to));
		sayf("STEP %d %.8s: %s", heldStep + 1, nm, n->locks.cond[l] ? kCondNames[n->locks.cond[l]] : "always");
	}
	/// Fixed Length held + the step held + VEL / RATCH: the note's velocity /
	/// ratchet as a lock with a condition (out of always: the note's own moves into
	/// the lock, the note back to 100 / x1; back to always: the note's own again).
	void attrCondTurn(int attr, int delta) {
		if (attr != core::SA_VEL && attr != core::SA_RATCH) {
			sayf("FixLen+enc: VEL RATCH, a lock");
			return;
		}
		Note* n = heldNote();
		if (!n)
			return;
		const bool ratch = attr == core::SA_RATCH;
		const int id = ratch ? kLockRatch : kLockVel;
		int l = n->locks.find(id);
		const int now = l >= 0 ? n->locks.cond[l] : 0;
		int to = now + (delta > 0 ? 1 : -1);
		to = to < 0 ? 0 : (to >= C_COUNT ? C_COUNT - 1 : to);
		if (to == now)
			return;
		stepEdited = true;
		keepGesture(990, "condition of a lock");
		if (to == 0) {
			const int b = pseudoByte(n->locks.value[l]);
			if (ratch)
				n->ratch = static_cast<uint8_t>(b < 1 ? 1 : (b > kMaxRatchet ? kMaxRatchet : b));
			else
				n->vel = static_cast<uint8_t>(b < 1 ? 1 : (b > 127 ? 127 : b));
			n->locks.remove(id);
		}
		else {
			if (l < 0) {
				if (!n->locks.set(id, static_cast<float>(ratch ? n->ratch : n->vel) / 255.f)) {
					sayf("LOCKS: eight on this note already");
					return;
				}
				l = n->locks.find(id);
				if (ratch)
					n->ratch = 1;
				else
					n->vel = 100;
			}
			n->locks.cond[l] = static_cast<uint8_t>(to);
		}
		char t[16];
		pseudoText(*n, id, t, sizeof(t));
		sayf("STEP %d %s: %s", heldStep + 1, ratch ? "RATCH" : "VEL", t[0] ? t : "always");
	}
	/// A pseudo lock as the display says it: "x4 2:2", "v127 4:4" ("" = none).
	static void pseudoText(const Note& n, int id, char* out, size_t size) {
		const int l = n.locks.find(id);
		if (l < 0) {
			out[0] = 0;
			return;
		}
		std::snprintf(out, size, "%s%d %s", id == kLockRatch ? "x" : "v", pseudoByte(n.locks.value[l]), kCondNames[n.locks.cond[l] < C_COUNT ? n.locks.cond[l] : 0]);
	}
	/// Line 4 with the step held: under an encoder whose lock has a condition,
	/// that condition ("1:2"; RATCH / VEL: "x4 2:2"); Fixed Length held: every
	/// lock's ("-" = always), the encoders then turn them.
	void condBottom(core::Canvas& c) const {
		if (!stepView() || heldStep < 0)
			return;
		const Note* n = noteAt(heldStep);
		if (!n || (!n->locks.anyCond() && !fixedHeld))
			return;
		for (int e = 0; e < push::kEncoders; e++) {
			const int id = encoderLock(e);
			const int l = id >= 0 ? n->locks.find(id) : -1;
			if (l < 0 || (!n->locks.cond[l] && !fixedHeld))
				continue;
			char t[16];
			if (pseudoLock(id))
				pseudoText(*n, id, t, sizeof(t));
			else
				std::snprintf(t, sizeof(t), "%s", n->locks.cond[l] ? kCondNames[n->locks.cond[l] < C_COUNT ? n->locks.cond[l] : 0] : "-");
			t[push::kDisplayColumnWidth] = 0;
			c.setBottomColumn(e, t);
		}
	}

	/// An encoder of a tab: its setting, or with a step held (Clip) its lock;
	/// Delete + a step held + an encoder = that lock off.
	void pageEncoder(int e, int delta) {
		if (fixedHeld && stepView() && heldStep >= 0 && devPage != DP_STEP && !cvPage()) {  // (lot 1512, verrous)
			lockCondTurn(encoderLock(e), delta);
			return;
		}
		if (twinPage(devPage)) {
			twinEncoder(e, delta);
			return;
		}
		if (devPage == DP_STEP) {
			// (2026-11-04) PAS 3/3 STEP: a step held, its attributes (not locks).
			if (stepView() && heldStep >= 0)
				stepEncoder(e, delta);
			else
				sayf("STEP: hold a step (Clip)");
			return;
		}
		const core::DeviceControl& c = kTabPages[devPage - 1].control[e];
		if (c.param < 0)
			return;
		// (LOT2211) Layout and Rows on CLIP are settings as anywhere (below);
		// the rest of CLIP is its row of tools.
		if (devPage == DP_CLIP && c.param >= kParams) {
			clipEncoder(c.param, delta);
			return;
		}
		Knobs k(this);
		Note* held = stepView() && heldStep >= 0 ? heldNote() : nullptr;
		if (held && del && c.param == X_VOWEL) {  // (SONS2 voix) Delete: the note's vowel off
			if (held->locks.has(kVowelLock)) {
				keep("lock off");
				held->locks.remove(kVowelLock);
				sayf("STEP %d: vowel unlocked", heldStep + 1);
			}
			return;
		}
		if (held && c.param < kParams) {
			stepEdited = true;
			if (del) {
				if (held->locks.has(c.param)) {
					keep("lock off");
					held->locks.remove(c.param);
					sayf("STEP %d: %s unlocked", heldStep + 1, kSpec[c.param].label);
				}
				return;
			}
			if (!lockable(c.param)) {
				sayf("%s: not a setting of a note", kSpec[c.param].label);
				return;
			}
			keepGesture(2000 + e, "lock of a step");
			const ParamSpec& s = kSpec[c.param];
			float now = lockedOf(*held, c.param);
			float v;
			if (s.snap)
				v = std::round(now) + (delta > 0 ? 1.f : -1.f);
			else
				v = now + (s.max - s.min) * 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f);
			v = v < s.min ? s.min : (v > s.max ? s.max : v);
			if (!held->locks.set(c.param, storeLock(c.param, (v - s.min) / (s.max - s.min))))
				sayf("LOCKS: eight on this note already");
			return;
		}
		if (genPageId(c.param)) {  // (chant2) + STYLE GEN and KEEP
			turnGenPage(c.param, delta);
			return;
		}
		if (c.param < kParams)
			keepGesture(1000 + devPage * 8 + e, kSpec[c.param].label);
		if (c.param == P_FLOW_STEPS)  // (chant2) a step a detent, Shift = four
			k.deviceSet(c.param, std::min<float>(kFlowMax, std::max<float>(kFlowMin, p[P_FLOW_STEPS] + static_cast<float>(delta * (shift ? 4 : 1)))));
		else
			core::deviceNudge(c, k, delta, shift);
		// (lot 0612, answer) heard only while Ctr Mode is ANSWER: it says so.
		if (c.param > P_FLOW && c.param <= P_FLOW_JUMP && !flows())
			sayf("%s: heard with Flow ON or PHRASE", kSpec[c.param].label);
		else if (c.param == P_FLOW)
			sayf("%s", pi(P_FLOW) == FLOW_OFF ? "FLOW OFF: the phrase as written" : pi(P_FLOW) == FLOW_ON ? "FLOW ON: it makes itself" : "FLOW PHRASE: the phrase drifts");
		if (c.param >= P_ANS_KIND && c.param <= P_ANS_PROB && counterMode() != CtrAnswer)
			sayf("%s: heard in Ctr Mode ANSWER", kSpec[c.param].label);
		if (c.param == P_COUNTER_MODE) {
			counter.reset();
			if (pi(P_COUNTER_MODE) == CtrOff)
				ctr.off();
		}
	}

	// --- the assignable jacks: MOD 2/3 CV IN, 3/3 CV OUT (core/ModIn.hpp) ----------------------
	bool cvPage() const { return devPage == DP_CVIN || devPage == DP_CVOUT; }
	/// Every sample, before the clock and the voices: the MOD jacks (volts,
	/// cabled) onto the settings as CHANT plays them (played(), eff()), the
	/// knobs untouched. No allocation, no string: the targets are indices.
	void modulate(const float* volts, const bool* wired, const bool* outWired) {
		const core::ModTable& t = modTable();
		mod.setJacks(volts, wired, outWired);
		if (modOn)
			std::memset(modOff, 0, sizeof(modOff));
		const bool was = modOn;
		modOn = mod.any();
		// (2026-11-05) The routes of MOD: CHANT's LFO is the vibrato's (Vib Rate).
		mod.lfoNow = std::sin(vibPhase * 6.2831853f);
		if (modOn || was || mod.seenTable != &t) {  // (corr3) nothing aimed: once is enough
			float shown[kParams];
			std::memcpy(shown, p, sizeof(shown));
			mod.apply(t, shown);  // what the display shows with '~'
		}
		if (!modOn)
			return;
		for (int s = 0; s < core::kModIns; s++)
			if (mod.active(s) && t.valid(mod.a.target[s])) {
				int id = t.t[mod.a.target[s]].ref;
				if (id >= 0 && id < kParams)
					modOff[id] += mod.offset(s, t);
			}
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r) && t.valid(mod.a.route[r].target)) {
				int id = t.t[mod.a.route[r].target].ref;
				if (id >= 0 && id < kParams)
					modOff[id] += mod.routeOffset(r, t, mod.a.route[r].source == core::MSRC_PRESS ? mod.pressNow : mod.lfoNow);
			}
	}
	/// Every sample, after the voices: the two CV OUT, the sources chosen.
	void cvOuts(float* out) {
		bool any = false;
		for (int k = 0; k < core::kCvOuts; k++)
			any = any || mod.a.source[k] != core::CVS_OFF;
		if (!any) {  // (corr3) both OFF: 0 V, nothing to prepare
			for (int k = 0; k < core::kCvOuts; k++)
				out[k] = mod.outVolts[k] = 0.f;
			return;
		}
		const core::ModTable& t = modTable();
		const Phrase& ph = now();
		cvFrame.lfo = std::sin(vibPhase * 6.2831853f);  // the vibrato's LFO, at Vib Rate
		cvFrame.energy = energy();
		cvFrame.morph = morphProg;
		cvFrame.natural[CVN_ROOT] = static_cast<float>(theory::floorMod(w.harm.rootPc(w.key), 12)) / 12.f;
		cvFrame.natural[CVN_POS] = phrasePos;
		cvFrame.natural[CVN_BASS] = bassVolts();
		float dens = ph.has() && ph.length > 0 ? static_cast<float>(ph.count) / static_cast<float>(ph.length) : 0.f;
		cvFrame.natural[CVN_DENS] = dens > 1.f ? 1.f : dens;
		cvFrame.natural[CVN_FLOW] = flows() ? flow.volts : 0.f;
		cvFrame.natural[CVN_FLOWGATE] = flowGate() ? 1.f : 0.f;
		for (int k = 0; k < core::kCvOuts; k++)
			out[k] = mod.outVolts[k] = mod.cvVolts(k, t, cvFrame, [&](int id) { return eff(id); });
	}
	bool flowGate() const { return w.running && flow.at != Flow::kNever && lastTick < flowGateOff && lastTick >= flowGateOff - 24; }
	/// An entry of Undo before the target of MOD n (slot 0..3) or the source of
	/// CV OUT n (4..5) changes.
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (mod.gestureKeep())
				keep("MOD routes");
			return;
		}
		keep(slot < core::kModIns ? "MOD target" : "CV OUT source");
	}
	/// The encoders of CV IN (1-4 the targets, 5-8 the amounts) and of CV OUT
	/// (1-2 the sources).
	void modEncoder(int i, int delta) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (devPage == DP_CVIN) {
			if (i < core::kModIns) {
				keepGesture(7000 + i, "MOD target");
				// (v10) Not the settings a voltage has no sense on (v8).
				mod.turnTarget(i, delta, t, shift, [&](int k) {
					const int ref = t.t[k].ref;
					return ref != P_LAYOUT && ref != P_ROWS && ref != P_CLIP_LEFT && ref != P_CLIP_RIGHT && ref != P_STYLE && ref != P_MORPH;
				});
				mod.assignedText(i, t, msg, sizeof(msg));
				sayf("%s", msg);
			}
			else {
				keepGesture(7010 + i, "MOD amount");
				mod.turnAmount(i - core::kModIns, delta, shift);
			}
			return;
		}
		if (i < core::kCvOuts) {
			keepGesture(7020 + i, "CV OUT source");
			mod.turnSource(i, delta, t, shift);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			sayf("%s", msg);
		}
	}
	/// Row 8 on CV IN / CV OUT: LEARN (again = off), Delete + pad = cleared.
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, devPage == DP_CVOUT);
		if (slot < 0)
			return;
		char msg[48], n[8];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (del) {
			keepModSlot(slot);
			mod.clear(slot);
			sayf("%s: cleared (Undo)", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		sayf("%s", msg);
	}
	/// A LEARN pad tapped: the encoder turned turns setting `id` (autoTarget):
	/// it becomes the target, its value does not move. True = taken.
	bool modLearnTurn(int id) {
		const core::ModTable& t = modTable();
		if (mod.learning < 0 || !mod.learnWants(t, id))
			return false;
		char msg[48];
		keepModSlot(mod.learning);
		mod.learnTurn(t, id);
		mod.assignedText(mod.lastLearned, t, msg, sizeof(msg));
		sayf("%s", msg);
		return true;
	}
	/// The right-click menu of a jack (UI thread, core::ModIn::askSet), taken
	/// here on the audio thread, with its entry of Undo.
	void takeModAsk() {
		takeLiveAsk();
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		keepModSlot(slot);
		mod.applyAsk(slot, index, modTable());
	}

	// --- Clip: the steps -------------------------------------------------------------------------
	Note* noteAt(int step) {
		int i = step >= 0 ? now().find(step) : -1;
		return i >= 0 ? &now().n[i] : nullptr;
	}
	const Note* noteAt(int step) const {
		int i = step >= 0 ? now().find(step) : -1;
		return i >= 0 ? &now().n[i] : nullptr;
	}
	Note* heldNote() { return noteAt(heldStep); }
	Note* selected() { return noteAt(selStep); }
	int pagesOf() const { return core::pagesOf(kMaxSteps); }
	int noteRow() const { return (cursor % core::kStepsPerPage) / push::kPadCols; }
	int noteStep(int i) const { return core::kStepsPerPage * page + push::kPadCols * noteRow() + i; }
	static core::StepLimits stepLimits() {
		core::StepLimits l;
		l.condCount = C_COUNT;
		l.microMax = 12;
		l.ratchMax = kMaxRatchet;
		l.lockSlide = true;  // (lot 0812F, glisse) SLIDE: off / ON / LOCK / ON+LOCK
		return l;
	}
	static core::StepAttrs attrsOf(const Note& n) {
		core::StepAttrs a;
		a.note = n.degree;
		a.vel = n.vel;
		a.length = n.len;
		a.prob = n.prob;
		a.cond = n.cond;
		a.micro = n.micro;
		a.ratch = n.ratch;
		a.slide = n.slide;
		a.glide = n.glide;  // (lot 0812F)
		return a;
	}
	static void attrsInto(const core::StepAttrs& a, Note& n) {
		n.vel = static_cast<uint8_t>(a.vel < 1 ? 1 : (a.vel > 127 ? 127 : a.vel));
		n.prob = static_cast<uint8_t>(a.prob < 0 ? 0 : (a.prob > 100 ? 100 : a.prob));
		n.cond = static_cast<uint8_t>(a.cond < 0 ? 0 : (a.cond >= C_COUNT ? C_COUNT - 1 : a.cond));
		n.ratch = static_cast<uint8_t>(a.ratch < 1 ? 1 : (a.ratch > kMaxRatchet ? kMaxRatchet : a.ratch));
		n.slide = a.slide ? 1 : 0;
		n.glide = a.glide ? 1 : 0;  // (lot 0812F)
	}
	/// The micro-timing of a note in twenty-fourths of a step (the display of every machine).
	int micro24(const Note& n) const {
		int st = now().stepTicks();
		return st > 0 ? static_cast<int>(std::lround(24.f * n.micro / static_cast<float>(st))) : 0;
	}
	void microBy(Note& n, int d) {
		int half = now().stepTicks() / 2;
		int v = n.micro + d;
		n.micro = static_cast<int8_t>(v < -half ? -half : (v > half ? half : v));
	}
	/// A note's pitch one place up or down in the keyboard's layout (a degree
	/// in key, a semitone chromatic), or an octave.
	void pitchBy(Note& n, int d, bool octaveStep) {
		if (octaveStep) {
			n.degree = static_cast<int8_t>(n.degree + 7 * d);
			return;
		}
		if (pi(P_LAYOUT) == 1) {
			int pt = w.key.pitch(n.degree, n.chroma) + d;
			int deg, c;
			w.key.fromPitch(pt, deg, c);
			n.degree = static_cast<int8_t>(deg);
			n.chroma = static_cast<int8_t>(c);
		}
		else {
			n.degree = static_cast<int8_t>(n.degree + d);
			n.chroma = 0;
		}
	}
	/// The pen from a key: the degree of the key's pitch, written without the transposition.
	void penFrom(int pitch, int vel) {
		int d, c;
		w.key.fromPitch(pitch - 12 * octave(), d, c);
		pen.degree = static_cast<int8_t>(d - playedi(P_TRANSPOSE));
		pen.chroma = static_cast<int8_t>(c);
		pen.vel = static_cast<uint8_t>(vel < 1 ? 1 : (vel > 100 ? 100 : vel));
	}
	/// A note heard for a moment (the clock stopped): a step written or turned.
	void preview(const Note& n) {
		if (w.running || nHeld > 0)
			return;
		curLocks.clear();
		melodyOn(notePitch(n), velocity(n.vel), false, OrnNone, true, 1, -1);
		previewLeft = kPreviewSeconds;
	}
	/// Writes the note `n` (its start set) into the phrase edited.
	void writeNote(const Note& n) {
		Phrase& ph = now();
		ph.put(n);
		ph.fit();
	}
	void stepPadDown(int row, int col, int vel) {
		Phrase& ph = now();
		int st = core::stepAt(row, col, page);
		if (st < 0 || st >= kMaxSteps)
			return;
		if (del) {
			int i = ph.find(st) >= 0 ? ph.find(st) : ph.covering(st);
			if (i >= 0) {
				keep("step cleared");
				ph.remove(i);
			}
			cursor = st;
			return;
		}
		if (fixedHeld) {
			keep("length");
			if (ph.length != st + 1)
				shapeByHand();
			ph.length = static_cast<uint8_t>(st + 1);
			ph.fit();
			if (cursor > st)
				cursor = st;
			sayf("LAST STEP: %d = %s", st + 1, core::barsWord(st + 1, rateClock.rate, ph.stepTicks()).t);
			return;
		}
		if (dup) {
			if (dupSource < 0) {
				dupSource = st;
				sayf("COPY STEP %d: tap where it goes", st + 1);
			}
			else if (st != dupSource) {
				const Note* src = noteAt(dupSource);
				if (src && st < ph.length) {
					keep("step copied");
					Note n = *src;
					n.start = static_cast<uint8_t>(st);
					writeNote(n);
					sayf("STEP %d COPIED TO %d", dupSource + 1, st + 1);
				}
			}
			cursor = st;
			return;
		}
		if (heldStep >= 0 && shift && st != heldStep) {
			// A step held + Shift + another step: a span (2026-10-27). The
			// row above the pads is the transforms while the first is held.
			// A note the press of the first wrote is taken back (hold an
			// empty step to start a span: it stays empty).
			if (stepCreated && !stepEdited) {
				capture(scratch);
				if (undo.undo(scratch))
					apply(scratch);
				stepCreated = false;
			}
			spanEnd = st;
			stepEdited = true;  // the first step is not erased when let go
			sayf("STEPS %d-%d: row = transforms", spanLo() + 1, spanHi() + 1);
			return;
		}
		if (heldStep >= 0) {
			// A step held + a step further: the note lasts up to there (TIE).
			Note* n = heldNote();
			if (n && st > heldStep) {
				keep("tie");
				n->len = static_cast<uint8_t>(st - heldStep + 1);
				ph.fit();
				stepEdited = true;
				sayf("STEP %d TIED TO %d", heldStep + 1, st + 1);
			}
			return;
		}
		if (st >= ph.length) {
			sayf("STEP %d: past the end (Fixed Len)", st + 1);
			return;
		}
		if (shift) {
			// Shift + step: a soft note (velocity 40), or back to 100.
			keep("velocity of a step");
			Note* n = noteAt(st);
			if (!n) {
				Note fresh = pen;
				fresh.start = static_cast<uint8_t>(st);
				fresh.len = 1;
				fresh.vel = kSoftVelocity;
				fresh.locks.clear();
				writeNote(fresh);
				n = noteAt(st);
			}
			else
				n->vel = static_cast<uint8_t>(n->vel == kSoftVelocity ? 100 : kSoftVelocity);
			cursor = selStep = st;
			if (n)
				sayf("STEP %d VEL %d", st + 1, n->vel);
			return;
		}
		heldStep = cursor = selStep = st;
		heldAt = time;
		stepEdited = false;
		stepCreated = noteAt(st) == nullptr;
		if (stepCreated) {
			keep("step written");
			Note n;
			n.start = static_cast<uint8_t>(st);
			n.len = 1;
			n.degree = pen.degree;
			n.chroma = pen.chroma;
			n.vel = static_cast<uint8_t>(vel >= 100 ? 100 : (vel < 1 ? 1 : vel));
			writeNote(n);
			if (const Note* w2 = noteAt(st))
				preview(*w2);
		}
	}
	void stepPadUp(int row, int col) {
		int st = core::stepAt(row, col, page);
		if (st != heldStep || st < 0)
			return;
		if (!stepCreated && !stepEdited && time - heldAt < kStepHoldSeconds) {
			Phrase& ph = now();
			int i = ph.find(st);
			if (i >= 0) {
				keep("step erased");
				ph.remove(i);
			}
		}
		heldStep = -1;
		spanEnd = -1;
		stepCreated = stepEdited = false;
	}
	/// A key of the keyboard (rows 4-1) in Clip: the pen, the note of the step
	/// held, or step record.
	void stepKey(int pitch, int vel) {
		penFrom(pitch, vel);
		if (heldStep >= 0) {
			Note* n = heldNote();
			if (n) {
				keep("note of a step");
				n->degree = pen.degree;
				n->chroma = pen.chroma;
				stepEdited = true;
			}
		}
		else if (stepRec)
			stepRecWrite(pitch, vel);
	}
	/// STEP RECORD: the note into the cursor's step, and the cursor on.
	void stepRecWrite(int pitch, int vel) {
		Phrase& ph = now();
		if (!stepRecKept) {
			keep("step record");
			stepRecKept = true;
		}
		penFrom(pitch, vel);
		int st = cursor < ph.length ? cursor : 0;
		Note n;
		n.start = static_cast<uint8_t>(st);
		n.len = 1;
		n.degree = pen.degree;
		n.chroma = pen.chroma;
		n.vel = static_cast<uint8_t>(accent ? 127 : pen.vel);
		writeNote(n);
		cursor = (st + 1) % ph.length;
		page = core::stepPage(cursor);
		follow = false;
	}
	/// The row in Clip with no step held: PAGE <, PAGE >, LEN -, LEN +, REST, TIE, OCT -, OCT +.
	void stepRow(int i) {
		Phrase& ph = now();
		switch (i) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT:
				page = page + (i == core::ROW_PAGE_NEXT ? 1 : -1);
				page = page < 0 ? 0 : (page >= pagesOf() ? pagesOf() - 1 : page);
				follow = false;
				cursor = page * core::kStepsPerPage + cursor % core::kStepsPerPage;
				sayf("PAGE %d: steps %d-%d", page + 1, page * core::kStepsPerPage + 1, (page + 1) * core::kStepsPerPage);
				break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				int n = shift ? ph.barSteps() : 1;
				int len = ph.length + (i == core::ROW_LEN_UP ? n : -n);
				len = len < 1 ? 1 : (len > kMaxSteps ? kMaxSteps : len);
				keepGesture(310, "length");
				if (len != ph.length)
					shapeByHand();
				ph.length = static_cast<uint8_t>(len);
				ph.fit();
				sayf("LENGTH: %d = %s", len, core::barsWord(len, rateClock.rate, ph.stepTicks()).t);
				break;
			}
			case core::ROW_REST: {
				int st = cursor < ph.length ? cursor : 0;
				if (stepRec) {
					if (!stepRecKept) {
						keep("step record");
						stepRecKept = true;
					}
					int k = ph.find(st);
					if (k >= 0)
						ph.remove(k);
					cursor = (st + 1) % ph.length;
					page = core::stepPage(cursor);
					break;
				}
				int k = ph.find(st);
				if (k >= 0) {
					keep("rest");
					ph.remove(k);
				}
				sayf("STEP %d: rest", st + 1);
				break;
			}
			case core::ROW_TIE: {
				int st = cursor < ph.length ? cursor : 0;
				// The note before the cursor lasts over it.
				int k = -1;
				for (int j = 0; j < ph.count; j++)
					if (ph.n[j].start < st)
						k = j;
				if (stepRec && !stepRecKept) {
					keep("step record");
					stepRecKept = true;
				}
				else if (!stepRec && k >= 0)
					keep("tie");
				if (k >= 0) {
					int f = ph.find(st);
					if (f >= 0)
						ph.remove(f);
					k = -1;
					for (int j = 0; j < ph.count; j++)
						if (ph.n[j].start < st)
							k = j;
					if (k >= 0)
						ph.n[k].len = static_cast<uint8_t>(st - ph.n[k].start + 1);
					ph.fit();
				}
				if (stepRec) {
					cursor = (st + 1) % ph.length;
					page = core::stepPage(cursor);
				}
				else
					sayf("STEP %d: tied", st + 1);
				break;
			}
			default:
				octaveShift += i == core::ROW_OCT_UP ? 1 : -1;
				octaveShift = octaveShift > 3 ? 3 : (octaveShift < -3 ? -3 : octaveShift);
				sayf("OCTAVE: %+d", octaveShift);
				break;
		}
	}
	/// The row with a step held: COND <, COND >, PROB <, PROB >, RATCH <, RATCH >, EARLY, LATE.
	void heldRow(int i) {
		Note* n = heldNote();
		if (!n)
			return;
		keep("step settings");
		stepEdited = true;
		if (i == core::ROW_EARLY || i == core::ROW_LATE) {
			microBy(*n, i == core::ROW_LATE ? 1 : -1);
			sayf("STEP %d MICRO: %+d/24", heldStep + 1, micro24(*n));
			return;
		}
		core::StepAttrs a = attrsOf(*n);
		if (!core::heldTool(i, a, stepLimits()))
			return;
		attrsInto(a, *n);
		static const int kAttrOf[8] = {core::SA_COND, core::SA_COND, core::SA_PROB, core::SA_PROB, core::SA_RATCH, core::SA_RATCH, core::SA_MICRO, core::SA_MICRO};
		char v[16];
		core::attrText(kAttrOf[i & 7], a, stepLimits(), "", kCondNames, v, sizeof(v));
		sayf("STEP %d %s: %s", heldStep + 1, core::kAttrNames[kAttrOf[i & 7]], v);
	}
	/// The encoders in Clip: a step held = its attributes; else the notes of
	/// the eight steps of the cursor's row.
	void stepEncoder(int e, int delta) {
		int d = delta > 0 ? 1 : -1;
		if (heldStep >= 0 && fixedHeld) {  // (lot 1512, verrous) Fixed Length held: VEL / RATCH as a lock with a condition
			attrCondTurn(e, delta);
			return;
		}
		if (heldStep >= 0) {
			Note* n = heldNote();
			if (!n)
				return;
			keepGesture(3000 + e, "step settings");
			stepEdited = true;
			Phrase& ph = now();
			switch (e) {
				case core::SA_NOTE: pitchBy(*n, d, shift); break;
				case core::SA_LENGTH: {
					int len = n->len + d;
					n->len = static_cast<uint8_t>(len < 1 ? 1 : (len > kMaxSteps ? kMaxSteps : len));
					break;
				}
				case core::SA_MICRO: microBy(*n, d); break;
				default: {
					core::StepAttrs a = attrsOf(*n);
					if (core::attrTurn(e, delta, shift, a, stepLimits()))
						attrsInto(a, *n);
					break;
				}
			}
			ph.fit();
			return;
		}
		int st = noteStep(e);
		if (st < 0 || st >= kMaxSteps)
			return;
		Phrase& ph = now();
		if (st >= ph.length) {
			sayf("STEP %d: past the end", st + 1);
			return;
		}
		keepGesture(4000 + e, "notes of the steps");
		Note* n = noteAt(st);
		if (!n) {
			Note fresh;
			fresh.start = static_cast<uint8_t>(st);
			fresh.len = 1;
			fresh.degree = pen.degree;
			fresh.chroma = pen.chroma;
			fresh.vel = pen.vel;
			writeNote(fresh);
			n = noteAt(st);
		}
		else
			pitchBy(*n, d, shift);
		if (!n)
			return;
		pen.degree = n->degree;
		pen.chroma = n->chroma;
		cursor = selStep = st;
		preview(*n);
	}

	// --- the panel's sequencer (the mouse, facades/ChantFacade.hpp) ------------------------------
	/// Audio thread: the edits the panel asked for, in order (the module sets
	/// `w` first). Each is the Push's gesture, with its entry of the Undo.
	void takePanelEdits() {
		PanelEdit e;
		while (panelEdits.pop(e))
			panelEdit(e);
	}
	/// A note of the pen on step `st` (the tap of an empty step), nullptr past the end.
	Note* penNote(int st, int vel) {
		Phrase& ph = now();
		if (st >= ph.length) {
			sayf("STEP %d: past the end (Alt+click)", st + 1);
			return nullptr;
		}
		Note x;
		x.start = static_cast<uint8_t>(st);
		x.len = 1;
		x.degree = pen.degree;
		x.chroma = pen.chroma;
		x.vel = static_cast<uint8_t>(vel < 1 ? 1 : (vel > 127 ? 127 : vel));
		writeNote(x);
		return noteAt(st);
	}
	void panelEdit(const PanelEdit& e) {
		Phrase& ph = now();
		int st = e.step;
		bool onStep = e.op <= PO_COPY || e.op == PO_LOCK_SET || e.op == PO_LOCK_OFF;
		if (onStep && (st < 0 || st >= kMaxSteps))
			return;
		Note* n = onStep ? noteAt(st) : nullptr;
		auto clampi = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		switch (e.op) {
			case PO_WRITE:
				if (n || st >= ph.length) {
					if (!n)
						penNote(st, 100);  // says why not
					break;
				}
				keep("step written");
				if (Note* x = penNote(st, 100))
					preview(*x);
				break;
			case PO_ERASE:
				if (n) {
					keep("step erased");
					ph.remove(ph.find(st));
				}
				break;
			case PO_SOFT:
				if (!n && st >= ph.length) {
					penNote(st, kSoftVelocity);
					break;
				}
				keep("velocity of a step");
				if (!n)
					n = penNote(st, kSoftVelocity);
				else
					n->vel = static_cast<uint8_t>(n->vel == kSoftVelocity ? 100 : kSoftVelocity);
				if (n)
					sayf("STEP %d VEL %d", st + 1, n->vel);
				break;
			case PO_LAST:
				keep("length");
				if (ph.length != st + 1)
					shapeByHand();
				ph.length = static_cast<uint8_t>(st + 1);
				ph.fit();
				sayf("LAST STEP: %d = %s", st + 1, core::barsWord(st + 1, rateClock.rate, ph.stepTicks()).t);
				break;
			case PO_TIE_TO:
				if (n && e.a > st && e.a < kMaxSteps) {
					keep("tie");
					n->len = static_cast<uint8_t>(e.a - st + 1);
					ph.fit();
					sayf("STEP %d TIED TO %d", st + 1, e.a + 1);
				}
				break;
			case PO_PITCH: {
				if (!n && st >= ph.length) {
					penNote(st, pen.vel);
					break;
				}
				// The wheel: one entry a gesture (a second without a turn ends it).
				keepGesture(4100 + st, "note of a step");
				if (!n)
					n = penNote(st, pen.vel);
				else
					for (int k = 0; k < (e.a < 0 ? -e.a : e.a); k++)
						pitchBy(*n, e.a > 0 ? 1 : -1, e.b != 0);
				if (!n)
					break;
				pen.degree = n->degree;
				pen.chroma = n->chroma;
				preview(*n);
				break;
			}
			case PO_NOTE:
				if (!n && st >= ph.length) {
					penNote(st, pen.vel);
					break;
				}
				keep("note of a step");
				if (!n)
					n = penNote(st, 100);
				if (!n)
					break;
				n->degree = static_cast<int8_t>(clampi(e.a, -28, 35));
				n->chroma = static_cast<int8_t>(clampi(e.b, -2, 2));
				pen.degree = n->degree;
				pen.chroma = n->chroma;
				preview(*n);
				break;
			case PO_VEL:
				if (n) {
					if (e.b != 2)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
						keepGesture(30000 + st * 128 + e.op, "velocity of a step");  // (28/12) a bar dragged: one entry
					n->vel = static_cast<uint8_t>(clampi(e.a, 1, 127));
				}
				break;
			case PO_ACCENT:
				if (n) {
					keep("accent of a step");
					n->vel = static_cast<uint8_t>(n->vel >= 127 ? 100 : 127);
					sayf("STEP %d ACCENT: %s", st + 1, n->vel >= 127 ? "on" : "off");
				}
				break;
			case PO_PROB:
			case PO_COND:
			case PO_RATCH:
			case PO_MICRO:
			case PO_LENGTH:
			case PO_SLIDE:
			case PO_ORN:
				if (!n)
					break;
				if (e.op != PO_PROB || e.b != 2)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
					keepGesture(30000 + st * 128 + e.op, e.op == PO_ORN ? "ornament of a step" : "step settings");
				if (e.op == PO_PROB)
					n->prob = static_cast<uint8_t>(clampi(e.a, 0, 100));
				else if (e.op == PO_COND)
					n->cond = static_cast<uint8_t>(clampi(e.a, 0, C_COUNT - 1));
				else if (e.op == PO_RATCH)
					n->ratch = static_cast<uint8_t>(clampi(e.a, 1, kMaxRatchet));
				else if (e.op == PO_MICRO) {
					int half = ph.stepTicks() / 2;
					n->micro = static_cast<int8_t>(clampi(static_cast<int>(std::lround(e.a * ph.stepTicks() / 24.f)), -half, half));
				}
				else if (e.op == PO_LENGTH)
					n->len = static_cast<uint8_t>(clampi(e.a, 1, kMaxSteps));
				else if (e.op == PO_SLIDE)
					n->slide = n->slide ? 0 : 1;
				else
					n->orn = static_cast<uint8_t>(clampi(e.a, 0, OrnCount - 1));
				ph.fit();
				break;
			case PO_CLEAR: {
				int i = ph.find(st) >= 0 ? ph.find(st) : ph.covering(st);
				if (i >= 0) {
					keep("step cleared");
					ph.remove(i);
				}
				break;
			}
			case PO_COPY: {
				const Note* src = noteAt(e.a);
				if (src && st != e.a && st < ph.length) {
					keep("step copied");
					Note x = *src;
					x.start = static_cast<uint8_t>(st);
					writeNote(x);
					sayf("STEP %d COPIED TO %d", e.a + 1, st + 1);
				}
				break;
			}
			case PO_LOCK_SET:
				if (!n || e.a < 0 || e.a >= kParams)
					break;
				if (!lockable(e.a)) {
					sayf("%s: not a setting of a note", kSpec[e.a].label);
					break;
				}
				keep("lock of a step");
				if (!n->locks.set(e.a, storeLock(e.a, clampi(e.b, 0, 1000) / 1000.f)))
					sayf("LOCKS: eight on this note already");
				break;
			case PO_LOCK_OFF:
				if (!n)
					break;
				if (e.a < 0 && n->locks.count() > 0) {
					keep("locks off");
					n->locks.clear();
				}
				else if (e.a >= 0 && n->locks.has(e.a)) {
					keep("lock off");
					n->locks.remove(e.a);
					sayf("STEP %d: %s unlocked", st + 1, kSpec[e.a].label);
				}
				break;
			case PO_PAGE:
				page = clampi(e.a, 0, pagesOf() - 1);
				follow = false;
				cursor = page * core::kStepsPerPage + cursor % core::kStepsPerPage;
				break;
			case PO_ROW: {
				if (st >= 0 && st < kMaxSteps)
					cursor = st;
				bool sh = shift;
				shift = e.b != 0;
				stepRow(clampi(e.a, 0, push::kRowButtons - 1));
				shift = sh;
				break;
			}
			case PO_TRANSFORM:
				// step >= 0: the span step..b selected with the mouse (Ctrl + click).
				if (e.a >= 0 && e.a <= TSeqDown)
					transform(e.a, e.step >= 0 ? e.step : -1, e.step >= 0 ? e.b : -1);
				break;
			case PO_ACTION:
				if (e.a >= 0 && e.a <= 3)
					styleAction(e.a);
				break;
			case PO_QUANTIZE: quantize(); break;
			case PO_DOUBLE: doublePhrase(); break;
			case PO_UNDO: undoPress(e.a == 0); break;
			case PO_SCENE: {
				int s = e.a;
				if (s < 0 || s >= kSlots)
					break;
				switch (e.b) {
					case SO_NEXT: choose(s, false, true); break;
					case SO_NOW: choose(s, true, true); break;
					case SO_STORE: storeHere(s); break;
				case SO_HOLD: holdHere(s); break;
					case SO_CLEAR: clearScene(s); break;
					case SO_COPY: copyScene(s); break;
					case SO_CHAIN: chainScenes(s, e.step < 0 || e.step >= kSlots ? -1 : e.step); break;  // (2026-11-04)
					default: break;
				}
				break;
			}
			case PO_CHAIN:
				if (e.a >= 0 && e.a < kSlots)
					chainToggle(e.a);
				break;
			case PO_PHRASE:
				if (e.a == X_ROTATE) {
					if (e.b != 0)
						rotate(e.b > 0 ? 1 : -1);
				}
				else if (e.a == X_LENGTH || e.a == X_DIV || e.a == X_FOLLOW)
					extraSet(e.a, static_cast<float>(e.b));
				break;
			case PO_GRID:
				if (e.a < 0 || e.a > 7)
					break;
				if (gridIndex == e.a && recQuant)
					recQuant = false;
				else {
					gridIndex = e.a;
					recQuant = true;
				}
				sayf("QUANTIZE: grid %.5s, record %.5s", core::kRepeatRateNames[gridIndex], recQuant ? "too" : "free");
				break;
			case PO_PEN:
				pen.degree = static_cast<int8_t>(clampi(e.a, -28, 35));
				pen.chroma = static_cast<int8_t>(clampi(e.b, -2, 2));
				break;
			default: break;
		}
		if (onStep) {
			cursor = st;
			if (noteAt(st))
				selStep = st;
		}
	}

	// --- the editor of the panel (core/Editor.hpp) ------------------------------------------------
	/// Latch (Instrument::latchToggle, the panel's LATCH): the notes held stay.
	void toggleHold() {
		hold = !hold;
		if (!hold && nHeld == 0)
			melodyOff();
	}
#ifdef PUSHRACK_APP
	// --- (app) its steps on its page (core/AppSteps.hpp) ------------------------------------------
	// Line A: the phrase edited, its notes on the step they start on, "t" on those they last over. P0..P7: the eight
	// phrases of its page of scenes, to look at.
	enum AppWord { AW_ON, AW_TIE, AW_NOTE, AW_VEL, AW_PROB, AW_RATCH, AW_ACCENT, AW_SLIDE, AW_MICRO, AW_COND, AW_ORN, AW_VOWEL, AW_CHROMA, AW_GLIDE, AW_LOCKS, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"t", 1.f}, {"s", 1.f}, {"v", 1.f}, {"p", 1.f}, {"r", 1.f}, {"a", 1.f}, {"sl", 1.f}, {"mi", 1.f},
	    {"c", 1.f}, {"o", 1.f}, {"w", 1.f}, {"al", 1.f}, {"gl", 1.f}, {"lk", 1.f}};
	static constexpr int kAppPhrases = 8;
	static constexpr const char* kAppLines[1 + kAppPhrases] = {"A", "P0", "P1", "P2", "P3", "P4", "P5", "P6", "P7"};
	static constexpr const char* kAppHeads[3] = {"seq", "mu", "so"};  // the last two: the parts muted, alone, a bit each (as the bar will leave them)
	Phrase appWas;  // the phrase before the gesture appWasOf
	int appWasOf = -1, appTurn = 0;
	/// The page lists RACINE's conditions; kCondNames has FILL, PRE and LAST at the end.
	static int condToPage(int c) { return c < C_FIRST ? c : c < C_RATIO58 ? c + 2 : c < C_FILL ? c + 4 : c <= C_NOTFILL ? c - C_FILL + 10 : c <= C_NOTPRE ? c - C_PRE + 14 : 42; }
	static int condOfPage(int p) {
		for (int c = 0; c < C_COUNT; c++)
			if (condToPage(c) == p)
				return c;
		return C_ALWAYS;
	}
	/// One word of one step, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e) {
		const int st = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (e.element != 0 || st < 0 || st >= kMaxSteps)
			return;
		Phrase& ph = slot[cur];
		if (appWasOf != e.gesture)
			appWasOf = e.gesture, appWas = ph;
		keepGesture(e.gesture, "steps");
		const auto lim = [](int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); };
		const int at = ph.find(st);
		// Nothing starts here, and the note that went on stops before.
		const auto rest = [&] {
			if (at >= 0)
				ph.remove(at);
			if (const int k = ph.covering(st); k >= 0)
				ph.n[k].len = static_cast<uint8_t>(st - ph.n[k].start);
		};
		// The note that sounds just before goes on over this step.
		const auto tie = [&] {
			if (at >= 0)
				ph.remove(at);
			const int k = st > 0 ? ph.covering(st - 1) : -1;
			if (k >= 0 && ph.n[k].start + ph.n[k].len <= st)
				ph.n[k].len = static_cast<uint8_t>(st - ph.n[k].start + 1);
			ph.fit();
		};
		switch (e.a) {
			case appcore::kStepClear: rest(); return;
			case appcore::kStepCopy: {
				if (v < 0 || v >= kMaxSteps)
					return;
				if (const int k = appWas.find(v); k >= 0) {
					Note x = appWas.n[k];
					x.start = static_cast<uint8_t>(st);
					writeNote(x);
				}
				else if (appWas.covering(v) >= 0)
					tie();
				else
					rest();
				return;
			}
			case appcore::kStepEnd:
				if (ph.length != st + 1)
					shapeByHand();
				ph.length = static_cast<uint8_t>(st + 1);
				ph.fit();
				cursor = cursor > st ? st : cursor;
				return;
			case AW_ON:
				if (!v)
					ph.remove(at);
				else if (at < 0)
					penNote(st, 100);  // past the end: it says so
				return;
			case AW_TIE:
				if (v)
					tie();
				else if (at < 0)
					rest();
				return;
			default: break;
		}
		if (at < 0)
			return;
		Note& n = ph.n[at];
		switch (e.a) {
			case AW_NOTE: {  // semitones over the root
				int d = 0, c = 0;
				w.key.fromPitch(w.key.root + v, d, c);
				n.degree = pen.degree = static_cast<int8_t>(lim(d, -28, 35));
				n.chroma = pen.chroma = static_cast<int8_t>(lim(c, -2, 2));
				break;
			}
			case AW_CHROMA: {  // the same pitch, said as so many semitones out of the key
				const int pitch = w.key.pitch(n.degree, n.chroma);
				for (int d = n.degree - 3; d <= n.degree + 3; d++)
					if (v >= -2 && v <= 2 && w.key.pitch(d) + v == pitch) {
						n.degree = pen.degree = static_cast<int8_t>(d);
						n.chroma = pen.chroma = static_cast<int8_t>(v);
						break;
					}
				break;
			}
			case AW_VEL: n.vel = static_cast<uint8_t>(lim(v, 1, 127)); break;
			case AW_ACCENT:
				if ((n.vel >= 127) != (v != 0))
					n.vel = v ? 127 : 100;
				break;
			case AW_PROB: n.prob = static_cast<uint8_t>(lim(v, 0, 100)); break;
			case AW_RATCH: n.ratch = static_cast<uint8_t>(lim(v, 1, kMaxRatchet)); break;
			case AW_SLIDE: n.slide = v != 0; break;
			case AW_MICRO:  // twenty-fourths of a step
				n.micro = static_cast<int8_t>(std::lround(lim(v, -12, 12) * ph.stepTicks() / 24.f));
				ph.fit();
				break;
			case AW_COND: n.cond = static_cast<uint8_t>(condOfPage(v)); break;
			case AW_ORN: n.orn = static_cast<uint8_t>(lim(v, 0, OrnCount - 1)); break;
			case AW_VOWEL:
				if (v < 0)
					n.locks.remove(kVowelLock);
				else if (!n.locks.set(kVowelLock, static_cast<float>(lim(v, 0, kVowels - 1)) / (kVowels - 1)))
					sayf("LOCKS: eight on this note already");
				break;
			case AW_GLIDE: n.glide = v != 0; break;
			default: break;
		}
	}
	void appHead(int what, int arg) {  // -1: the other way
		if (what == 1 || what == 2) {
			partMute(arg, what == 2);
			return;
		}
		if (what != 0 || (arg >= 0 && (arg != 0) == playOn))
			return;
		if (playOn)
			stop();
		else
			choose(cur, false, true);
	}
	/// With the editor's values, while a page is up: the phrase edited each time, one of the eight others in turn.
	void publishSteps() {
		appcore::StepsBoard& b = editor.steps;
		if (++appTurn % 4 || !b.asked())
			return;
		for (int line : {0, 1 + appTurn / 4 % kAppPhrases}) {
			const int s = line ? cur - cur % kAppPhrases + line - 1 : cur;
			const Phrase& ph = slot[s];
			const Note none{};
			const Note* on[kMaxSteps] = {};
			bool tail[kMaxSteps] = {};
			for (int i = 0; i < ph.count; i++) {
				const Note& n = ph.n[i];
				if (n.start < kMaxSteps)
					on[n.start] = &n;
				for (int k = n.start + 1; k < n.start + n.len && k < kMaxSteps; k++)
					tail[k] = true;
			}
			for (int i = 0; i < kMaxSteps; i++) {
				const Note& n = on[i] ? *on[i] : none;
				const auto put = [&](int word, int v) { b.put(line, i, word, v); };
				const int vowel = n.locks.find(kVowelLock);
				put(AW_ON, on[i] != nullptr), put(AW_TIE, !on[i] && tail[i]), put(AW_NOTE, on[i] ? w.key.pitch(n.degree, n.chroma) - w.key.root : 0);
				put(AW_VEL, n.vel), put(AW_PROB, n.prob), put(AW_RATCH, n.ratch), put(AW_ACCENT, n.vel >= 127), put(AW_SLIDE, n.slide != 0);
				put(AW_MICRO, static_cast<int>(std::lround(24.f * n.micro / static_cast<float>(ph.stepTicks())))), put(AW_COND, condToPage(n.cond)), put(AW_ORN, n.orn);
				put(AW_VOWEL, vowel >= 0 ? static_cast<int>(std::lround(n.locks.value[vowel] * (kVowels - 1))) : appcore::kNoWord);
				put(AW_CHROMA, n.chroma), put(AW_GLIDE, n.glide != 0), put(AW_LOCKS, n.locks.count() - (vowel >= 0));
			}
			b.lineIs(line, ph.length, s == cur && w.running && playOn ? playStep : -1, 60 + w.key.root);
			b.lineSays(line, slotName[s], false, false);
		}
		const int last = 60 + w.key.pitch(pen.degree, pen.chroma);
		if (last >= 0 && last < 128)
			b.penIs(&last, 1);
		b.headIs(0, playOn);
		b.headIs(1, mute ^ muteAsk);
		b.headIs(2, solo ^ soloAsk);
		b.shown();
	}
#endif
	/// Audio thread: what the panel's editor asked, in order, each with its
	/// Undo (a drag of the mouse = one entry, as a gesture of an encoder).
	void takeEditorAsks() {
		core::EditAsk e;
		while (editor.take(e))
			editorAsk(e);
	}
	void editorAsk(const core::EditAsk& e) {
		auto clampi = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
			case core::EA_HEAD: appHead(e.a, e.b); break;
#endif
			case core::EA_SET: {
				int id = e.a;
				float v = e.v;
				if (id >= 0 && id < kParams) {
					const ParamSpec& s = kSpec[id];
					keepGesture(e.gesture, s.label);
					v = std::isfinite(v) ? v : s.def;
					v = v < s.min ? s.min : (v > s.max ? s.max : v);
					p[id] = s.snap ? std::round(v) : v;
					densTouch(id);  // (lot2012 chant2)
					if (id == P_COUNTER_MODE) {
						counter.reset();
						if (pi(id) == CtrOff)
							ctr.off();
					}
					break;
				}
				if (!std::isfinite(v))
					break;
				Phrase& ph = slot[cur];
				int n = static_cast<int>(std::lround(v));
				switch (id) {
					case X_LENGTH:
						if (n != ph.length) {
							keepGesture(e.gesture, "length");
							ph.length = static_cast<uint8_t>(clampi(n, 1, kMaxSteps));
							ph.fit();
							shapeByHand();
						}
						break;
					case X_DIV:
						if (n != ph.div) {
							keepGesture(e.gesture, "division");
							ph.div = static_cast<uint8_t>(clampi(n, 0, kDivisions - 1));
							ph.fit();
							shapeByHand();
						}
						break;
					case X_SEED: {
						int sd = clampi(n, 0, 9999);
						seed = static_cast<uint32_t>(sd > 0 ? sd : 10000);  // shown as seed % 10000
						break;
					}
					case X_ROTATE:
						if (n != 0 && ph.has()) {
							keepGesture(e.gesture, "rotate");
							rotate(n > 0 ? 1 : -1, false);
						}
						break;
					case X_FOLLOW: follow = n > 0; break;
					case X_AUTOSTORE: setAutoStore(v >= 0.5f); break;
					case X_CTRSIDE: setCtrOther(v >= 0.5f); break;
					case X_MUTKIND: setMutKind(n); break;
					case X_KEEP: setKeepPart(n); break;  // (r1)
					case X_CLIPPAGE:
					case X_REST:
					case X_TIE:
					case X_OCT: clipSet(id, n); break;
					case X_CHNEXT:
					case X_CHTIMES: chainSet(id, n, e.gesture); break;
					case X_TARGET:  // (souris) with the mouse: that machine alone
						n = clampi(n, 0, targets.count);
						playOnly(n ? targets.id[n - 1] : PLAYS_BESIDE, e.gesture);
						break;
					case X_FROM: setHarmFrom(n); break;
					case X_TWINLAYER: setTwinLayer(n); break;  // (ultime)
					case X_VOWEL: setVowel(n, e.gesture); break;  // (SONS2 voix)
					case X_SING: setSing(n > 0); break;
					case X_AUTOEVERY: setAutoEvery(n); break;  // (2026-12-10)
					case X_AUTOCHANCE: setAutoChance(v, e.gesture); break;
					case X_AUTOMODE: setAutoDrift(v >= 0.5f); break;
					case X_TRIGMODE: setTrigNow(v >= 0.5f); break;
					case X_LEASH: setLeash(n); break;  // (2026-12-10)
					case X_HOMEEVERY: setHomeEvery(n); break;
					case X_CHAOS: setChaos(v, e.gesture); break;  // (lot1512 liste)
					default:
						if (genPageId(id))  // (chant2)
							setGenPage(id, v);
						break;
					case X_MASTER: master = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); break;
					case X_STEP_ORN: {
						int at = heldStep >= 0 ? heldStep : cursor;
						int i = ph.find(at);
						if (i < 0) {
							sayf("STEP %d: no note here", at + 1);
							break;
						}
						keepGesture(e.gesture, "ornament of a step");
						ph.n[i].orn = static_cast<uint8_t>(clampi(n, 0, OrnCount - 1));
						break;
					}
				}
				break;
			}
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: {
				int id = e.a;
				Note* n = e.b >= 0 && e.b < kMaxSteps ? noteAt(e.b) : nullptr;
				if (!n || id < 0 || id >= kParams)
					break;
				if (e.op == core::EA_UNLOCK) {
					if (n->locks.has(id)) {
						keep("lock off");
						n->locks.remove(id);
						sayf("STEP %d: %s unlocked", e.b + 1, kSpec[id].label);
					}
					break;
				}
				if (!lockable(id)) {
					sayf("%s: not a setting of a note", kSpec[id].label);
					break;
				}
				const ParamSpec& s = kSpec[id];
				float v = e.v < s.min ? s.min : (e.v > s.max ? s.max : e.v);
				if (s.snap)
					v = std::round(v);
				keepGesture(e.gesture, "lock of a step");
				if (!n->locks.set(id, storeLock(id, (v - s.min) / (s.max - s.min))))
					sayf("LOCKS: eight on this note already");
				break;
			}
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				keepGesture(e.gesture, "MOD amount");
				mod.a.amount[e.a] = e.v < -1.f ? -1.f : (e.v > 1.f ? 1.f : e.v);
				break;
			case core::EA_UNDO: undoPress(e.a == 0); break;
			case core::EA_SCENE: {
				int s = clampi(e.b, 0, kSlots - 1);
				switch (e.a) {
					case core::SC_GO: choose(s, false, true); break;
					case core::SC_NOW: choose(s, true, true); break;
					case core::SC_STORE: storeHere(s); break;
					case core::SC_HOLD: holdHere(s); break;
					case core::SC_CLEAR: clearScene(s); break;
					case core::SC_COPY: copyScene(s); break;
					case core::SC_CHAIN: {  // (2026-11-04) a set (the menu may be older than the chain)
						int to = e.element < 0 || e.element >= kSlots ? -1 : e.element;
						if (to < 0 || sceneChain.next(s) != to)
							chainScenes(s, to);
						break;
					}
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			default: break;  // no insert, no step of its own to lock outside the phrase
		}
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): STEP RECORD (the Push: Record, stopped, in Clip).
	enum MoreSet { MS_STEPREC };
	void appMore(appcore::MoreList& o) const { o.toggle("STEP_REC", "Keys Write The Steps", MS_STEPREC, false, [this] { return stepRec; }); }
	void appMoreSet(int k, float v) {
		if (k != MS_STEPREC || stepRec == (v > 0.5f))
			return;
		if (!stepRec && w.running)
			return sayf("STEP REC: stop first");
		if (mode != ModeEdit)
			setMode(ModeEdit);  // its Clip mode: the only one where the keys write steps
		stepRec = !stepRec;
		stepRecKept = false;
		sayf("STEP REC: %s", stepRec ? "on" : "off");
	}
#endif
	/// A button of the panel's editor (PanelAction): what the Push's button or
	/// pad does, by the same functions.
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		switch (a) {
			case PA_LATCH: toggleHold(); break;
			case PA_NEW: newPress(false); break;  // MUTATE (2026-10-27)
			case PA_GEN: newPress(true); break;
			case PA_ANCHOR: anchorPress(); break;
			case PA_MUT_KIND: mutateKind(arg); break;
			case PA_GEN_STYLE: genStyle(arg); break;
			case PA_DOUBLE: doublePhrase(); break;
			case PA_QUANTIZE: quantize(); break;
			case PA_PHRASE:
				if (arg >= 0 && arg < kFactoryCount)
					browseLoad(arg);
				break;
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_MUTE_MEL:
			case PA_MUTE_CTR:
			case PA_MUTE_BASS: consolePad(0, a - PA_MUTE_MEL); break;
			case PA_SOLO_MEL:
			case PA_SOLO_CTR:
			case PA_SOLO_BASS: consolePad(1, a - PA_SOLO_MEL); break;
			case PA_CONTINUE: styleAction(0); break;
			case PA_KEEP: styleAction(1); break;
			case PA_AGAIN: styleAction(2); break;
			case PA_COUNTER: styleAction(4); break;
			case PA_FIT: styleAction(5); break;
			case PA_PRESS: styleAction(6); break;
			case PA_ORNAMENT: styleAction(7); break;
			case PA_CHAIN:
				if (arg >= 0 && arg < kSlots)
					chainToggle(arg);
				break;
			case PA_PLAYS:  // (souris)
				if (arg < 0)
					playOnly(arg == PLAYS_NOBODY ? PLAYS_NOBODY : PLAYS_BESIDE);
				else if (playsId(arg) >= 0)
					playOnly(playsId(arg));
				break;
			case PA_PLAYS_ON:
			case PA_PLAYS_OFF: playsTick(arg, a == PA_PLAYS_ON); break;
			case PA_PART_OFF:
			case PA_PART_OFF + 1:
			case PA_PART_OFF + 2: partTo(a - PA_PART_OFF, arg, false); break;
			case PA_PART_ON:
			case PA_PART_ON + 1:
			case PA_PART_ON + 2: partTo(a - PA_PART_ON, arg, true); break;
			default: break;
		}
	}
	/// What the panel's editor shows: every value by its ref, the page the Push
	/// shows (the option "follow the Push"), the state of the buttons, the locks
	/// of the note on the step the panel edits. Nothing allocated.
	void publishEditor() {
		for (int id = 0; id < kParams; id++)
			editor.show(id, p[id]);
		static constexpr int kX[29] = {X_CHAOS, X_MASTER, X_LENGTH, X_DIV, X_SEED, X_ROTATE, X_FOLLOW, X_STEP_ORN, X_AUTOSTORE, X_CTRSIDE, X_MUTKIND,
		                               X_CLIPPAGE, X_REST, X_TIE, X_OCT, X_CHNEXT, X_CHTIMES, X_TARGET, X_FROM, X_TWINLAYER, X_KEEP,
		                               X_VOWEL, X_SING, X_AUTOEVERY, X_AUTOCHANCE, X_AUTOMODE, X_TRIGMODE, X_LEASH, X_HOMEEVERY};
		for (int x : kX) {
			float lo, hi, v;
			if (extra(x, lo, hi, v))
				editor.show(x, v);
		}
		for (int x = X_GEN; x < X_CHANT2_END; x++) {  // (chant2)
			float lo, hi, v;
			if (genPageValue(x, lo, hi, v))
				editor.show(x, v);
		}
		editor.pushPage.store(twinPage(devPage) ? DP_NONE : devPage, std::memory_order_relaxed);  // a twin page: the synth's own panel
		editor.pushElement.store(0, std::memory_order_relaxed);
		editor.showAction(PA_LATCH, hold ? 1 : 0);
		editor.showAction(PA_PHRASE, loadedFactory);
		for (int k = 0; k < 3; k++) {
			editor.showAction(PA_MUTE_MEL + k, (mute >> k) & 1u ? 0 : 1);  // lit = heard
			editor.showAction(PA_SOLO_MEL + k, (solo >> k) & 1u);
		}
		editor.showAction(PA_CONTINUE, pending.on && pending.what == TContinue);
		editor.showAction(PA_KEEP, proposing);
		editor.showAction(PA_COUNTER, counterLive());
		editor.showAction(PA_FIT, pi(P_FIT));
		editor.showAction(PA_PRESS, pi(P_PRESS_TO));
		editor.showAction(PA_ORNAMENT, pi(P_ORNAMENT));
		editor.showAction(PA_CHAIN, chain);
		for (int s = 0; s < kSlots; s++)
			editor.showChain(s, sceneChain.next(s));  // (2026-11-04) the panel's "Chain to..."
		int st = editor.lockPass(0, -1);
		const Note* n = st >= 0 && st < kMaxSteps ? noteAt(st) : nullptr;
		if (n) {
			int used = 0;
			for (int k = 0; k < Locks::kMax; k++)
				if (n->locks.id[k] >= 0 && n->locks.id[k] < kParams)
					editor.showLock(used++, n->locks.id[k], lockValue(n->locks.id[k], n->locks.value[k]), n->locks.value[k]);
			editor.showLocksEnd(st, used);
		}
		else
			editor.showLocksEnd(st, 0);
		// (28/12) Those of the note that sounds, as they slide.
		const Locks& heard = playLocks();
		int used = 0;
		editor.lockPass(1, -1);
		for (int k = 0; k < Locks::kMax && w.running && playOn; k++)
			if (heard.id[k] >= 0 && heard.id[k] < kParams)
				editor.showLock(used++, heard.id[k], lockValue(heard.id[k], heard.value[k]));
		editor.showLocksEnd(-1, used);
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}
	/// Setting `ref` of the editor at value `v`, as the Push writes it (a
	/// param, or a setting of the phrase): usable off the audio thread.
	static void editValueText(int ref, float v, char* buf, size_t size) {
		int n = static_cast<int>(std::lround(v));
		if (ref >= 0 && ref < kParams) {
			valueOf(ref, v, buf, size);
			return;
		}
		switch (ref) {
			case X_LENGTH: std::snprintf(buf, size, "%d st", n); break;
			case X_DIV: std::snprintf(buf, size, "%s", kDivNames[n < 0 ? 0 : (n >= kDivisions ? kDivisions - 1 : n)]); break;
			case X_SEED: std::snprintf(buf, size, "%04d", n); break;
			case X_ROTATE: std::snprintf(buf, size, "%s", n < 0 ? "< earlier" : n > 0 ? "later >" : "< turn >"); break;
			case X_FOLLOW: std::snprintf(buf, size, "%s", n > 0 ? "ON" : "OFF"); break;
			case X_AUTOSTORE: std::snprintf(buf, size, "%s", n > 0 ? "ON" : "OFF"); break;
			case X_CTRSIDE: std::snprintf(buf, size, "%s", n > 0 ? "OTHER" : "SAME"); break;
			case X_MUTKIND: std::snprintf(buf, size, "%s", kMutKindNames[n < 0 ? 0 : (n >= MutKinds ? MutKinds - 1 : n)]); break;
			case X_KEEP: std::snprintf(buf, size, "%s", kKeepPartNames[n < 0 ? 0 : (n >= KP_COUNT ? KP_COUNT - 1 : n)]); break;
			case X_STEP_ORN: std::snprintf(buf, size, "%s", kOrnamentNames[n < 0 ? 0 : (n >= OrnCount ? OrnCount - 1 : n)]); break;
			case X_VOWEL: core::deviceStepName(kVowelSteps, n < 0 ? 0 : (n >= kVowels ? kVowels - 1 : n), buf, size); break;
			case X_SING: std::snprintf(buf, size, "%s", n > 0 ? "ON" : "OFF"); break;
			case X_CLIPPAGE: std::snprintf(buf, size, "%d", n); break;
			case X_REST:
			case X_TIE: std::snprintf(buf, size, "%s", n > 0 ? "rec >" : "st rec"); break;
			case X_OCT: std::snprintf(buf, size, "%+d", n); break;
			case X_CHNEXT: n > 0 && n <= kSlots ? std::snprintf(buf, size, "%s", session::sceneTag(n - 1)) : std::snprintf(buf, size, "--"); break;
			case X_CHTIMES: std::snprintf(buf, size, "x%d", n); break;
			case X_TARGET: n > 0 ? std::snprintf(buf, size, "#%d", n) : std::snprintf(buf, size, "NEXTDOOR"); break;
			case X_FROM: std::snprintf(buf, size, "%s", kHarmFromNames[n < 0 ? 0 : (n >= FROM_COUNT ? FROM_COUNT - 1 : n)]); break;
			case X_TWINLAYER: std::snprintf(buf, size, "%s", kTwinLayerNames[n < 0 ? 0 : (n > 2 ? 2 : n)]); break;
			case X_AUTOEVERY: core::deviceStepName(kAutoEveryText, n < 0 ? 0 : (n >= kAutoEverySteps ? kAutoEverySteps - 1 : n), buf, size); break;
			case X_AUTOCHANCE: std::snprintf(buf, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
			case X_AUTOMODE: std::snprintf(buf, size, "%s", n > 0 ? "DRIFT" : "ANCHOR"); break;
			case X_TRIGMODE: std::snprintf(buf, size, "%s", n > 0 ? "NOW" : "BAR"); break;
			case X_LEASH: std::snprintf(buf, size, "%s", core::kLeashNames[core::leashIndex(n)]); break;  // (2026-12-10)
			case X_HOMEEVERY: std::snprintf(buf, size, "%s", core::kHomeEveryNames[core::homeEveryIndex(n)]); break;
			case X_MASTER: core::fmtValue(core::FMT_PCT, v, buf, size); break;
			case X_CHAOS: core::fmtValue(core::FMT_PCT, v, buf, size); break;  // (lot1512 liste)
			case X_LIBERTY: core::fmtValue(core::FMT_PCT, v, buf, size); break;  // (chant2)
			case X_HISTORY: n > 0 ? std::snprintf(buf, size, "%d", n) : std::snprintf(buf, size, "--"); break;
			default:
				if (ref >= X_GEN && ref < X_LIBERTY) {
					genKnobText(ref - X_GEN, n, buf, size);
					break;
				}
				if (ref >= X_KEEPRHYTHM && ref < X_HISTORY) {
					std::snprintf(buf, size, "%s", n > 0 ? "KEEP" : "OFF");
					break;
				}
				if (size)
					buf[0] = 0;
				break;
		}
	}

	// --- the console (Track) ---------------------------------------------------------------------
	void consolePad(int row, int col) {
		if (col >= 3)
			return;
		if (row >= 2 && (muteHeld || soloHeld))  // (corrjeu, 24/12) a button held is no level
			row = muteHeld ? 0 : 1;
		else if (row >= 2 && (del || dup)) {
			sayf("TRACK: level kept (%s held)", del ? "Delete" : "Duplicate");
			return;
		}
		if (row == 0)
			partMute(col, false);  // (fix4) on the bar with muteBar
		else if (row == 1)
			partMute(col, true);
		else {
			static const int kLevel[3] = {P_MEL_LEVEL, P_COUNTER_MIX, P_BASS_LEVEL};
			keep("level");
			p[kLevel[col]] = static_cast<float>(row - 1) / 6.f;
			sayf("%s LEVEL: %d%%", kPartNames[col], static_cast<int>(std::lround(p[kLevel[col]] * 100.f)));
		}
	}
	/// (fix4, the charter § live 10, as CANOPEE's and ROSEE's Track) Track's row:
	/// buttons 1-3 = MELODY, COUNTER, BASS. Shift + it or Mute held + it = muted
	/// / back, Solo held + it = soloed; alone = what it is and how (the row was
	/// the transforms: Mute held + button 1 played VARY on the bar).
	void consoleRow(int i) {
		if (i < 0 || i >= 3) {
			sayf("ROW: 1-3 parts, transforms in Note");
			return;
		}
		if (soloHeld)
			partMute(i, true);
		else if (shift || muteHeld)
			partMute(i, false);
		else
			sayf("%.10s %.10s (Shift=mute)", kPartNames[i],
			     (mute >> i) & 1u ? "muted" : (solo >> i) & 1u ? "solo" : "on");
	}
	void consoleEncoder(int e, int delta) {
		int id = shift && e < 3 ? kConsoleShift[e] : kConsole[e];
		keepGesture(5000 + e + (shift && e < 3 ? 8 : 0), kSpec[id].label);
		nudge(id, delta);
	}

	// --- + STYLE (its pads) ----------------------------------------------------------------------
	void chainToggle(int ps) {
		keep("chain");
		chain = chain ^ (1u << ps);
		sayf("CHAIN: phrase %s %s", session::sceneTag(ps), (chain >> ps) & 1 ? "in" : "out");
	}
	/// (lot2012 chant3) + STYLE's pads: the 26 styles at once, where Shift + New has them
	/// (rows 1, 3, 4, 5 on its first page: one map), no arrow, no page. Row 2 = the kind
	/// of MUTATE (Shift + New's row 2; here it chooses Mut Kind, no MUTATE); row 5 pads
	/// 3-8 keep AGAIN..ORNAMENT, its pads 1-2 (CONTINUE, KEEP) went to row 8 pads 1-2.
	void stylePad(int row, int col) {
		const int st = styleViewAt(row, col);
		if (st >= 0) {
			keep("style");
			p[P_STYLE] = static_cast<float>(st);
			sayf("STYLE: %s (%s)", style(st).name, kStyleFamilyName[styleFamily(st)]);
		}
		else if (row == 1) {
			if (col < MutKinds)
				setMutKind(mutRowAll ? kMutPadsAll[col] : kMutPads[col]);
		}
		else if (row == 7) {
			if (col < 2)
				styleAction(col);  // CONTINUE, KEEP (row 5 pads 1-2 before)
		}
		else if (row == 6)
			chainToggle(session::buttonPattern(col));  // (patterns32) the phrase of the rack's page shown
		else if (row == 5) {
			keep("counter-melody");
			if (col < CtrModes) {
				p[P_COUNTER_MODE] = static_cast<float>(col);
				counter.reset();
				if (col == CtrOff)
					ctr.off();
				sayf("COUNTER: %s", kCounterNames[col]);
			}
			else if (col == 6) {
				p[P_COUNTER_TO_SYNTH] = pi(P_COUNTER_TO_SYNTH) ? 0.f : 1.f;
				sayf("COUNTER TO THE SYNTH: %s", pi(P_COUNTER_TO_SYNTH) ? "on" : "off");
			}
			else {
				int o = pi(P_COUNTER_OCT) + 1;
				p[P_COUNTER_OCT] = static_cast<float>(o > 1 ? -1 : o);
				sayf("COUNTER OCTAVE: %+d", pi(P_COUNTER_OCT));
			}
		}
		else if (row == 4)
			styleAction(col);
	}
	int lastCounter = Ctr3Down;
	void styleAction(int i) {
		switch (i) {
			case 0: transform(TContinue); break;
			case 1:
				if (proposing) {
					proposing = false;
					sayf("KEEP: the proposal stays");
				}
				else
					sayf("KEEP: nothing proposed");
				break;
			case 2: transform(TAgain); break;
			case 3: newPress(true); break;  // GEN (2026-10-27; it was NEW)
			case 4:
				keep("counter-melody");
				if (counterMode() != CtrOff) {
					lastCounter = counterMode();
					p[P_COUNTER_MODE] = 0.f;
					ctr.off();
				}
				else
					p[P_COUNTER_MODE] = static_cast<float>(lastCounter);
				counter.reset();
				sayf("COUNTER: %s", kCounterNames[counterMode()]);
				break;
			case 5:
				keep("fit");
				p[P_FIT] = static_cast<float>((pi(P_FIT) + 1) % 3);
				sayf("FIT: %s", pi(P_FIT) == 0 ? "off" : pi(P_FIT) == 1 ? "strong beats" : "every note");
				break;
			case 6:
				keep("pressure");
				p[P_PRESS_TO] = pi(P_PRESS_TO) ? 0.f : 1.f;
				sayf("PRESSURE: %s", pi(P_PRESS_TO) ? "brightness" : "vibrato");
				break;
			default: {
				keep("ornament");
				int o = pi(P_ORNAMENT) + 1;
				p[P_ORNAMENT] = static_cast<float>(o > 3 ? 0 : o);
				sayf("ORNAMENT: %.10s (Shift + pad)", kOrnamentNames[1 + pi(P_ORNAMENT)]);
				break;
			}
		}
	}
	/// New = MUTATE, Shift + New = GEN (2026-10-27, the rule of RACINE and
	/// FORET). MUTATE: the phrase that plays varied (VARY, as strong as
	/// Variation, a new seed). GEN: a whole new phrase, two bars in the style
	/// (the division of the style), a new seed, even over a full phrase. Both
	/// on the next bar while the clock runs, at once when it is stopped; one
	/// entry of Undo. An empty phrase: both are GEN (nothing to mutate).
	void newPress(bool gen = false) {
		if (flowOwn()) {  // (chant2) what plays is FLOW: its loop, not the phrase under it
			flowNew(gen);
			return;
		}
		if (!gen)
			genFinishNow();  // (chant2) what it varies
		if (gen || !now().has())
			transform(TNew);
		else
			transform(TMutate);
	}
	// (2026-11-03, the grammar of the four machines) Shift + New held: let go =
	// GEN; a pad of the bottom row first = GEN in that style (the eight styles,
	// left to right), at once; a pad of row 2 = a MUTATE of one kind only
	// (kMutPads: NOTES, RHYTHM, ACCENTS, FILL, OCTAVES, ORNAMENT, ALL).
	// Delete + New = MUTATE back to the anchor. One Undo each.
	bool newHeld = false, genArmed = false;
	void anchorPress() { transform(TAnchor); }

	// --- (2026-12-10) GEN IN, MUTATE IN and Every (+ STYLE 2/2 AUTO) ----------------------
	/// A rising edge on GEN IN (`gen`: Shift + New, GEN in the style with a new
	/// seed) or MUTATE IN (New: a MUTATE of Mut Kind, from the anchor or, DRIFT,
	/// from the last one; an empty phrase: GEN). Trig BAR: on Core's bar (at
	/// once while CHANT is silent), as the buttons; NOW: at once. A run of
	/// them keeps one entry of Undo (land()).
	void trigIn(bool gen) {
		autoX = true;
		std::snprintf(xLabel, sizeof(xLabel), "%s", gen ? "GEN IN" : "MUTATE IN");
		newPress(gen);
		// BAR: a trigger within the bar's first tick of Core (END of a CHANT, a
		// clock on the bar: a sample after it) lands on that bar, not a bar late.
		if (trigNow || (w.running && barTick >= 0 && coreNow == barTick)) {
			if (gw.on)
				gw.land = true;  // (chant2) once written
			else
				land();
		}
	}
	int64_t barTick = -1;  // Core's last bar line (onTick)
	int autoEveryPasses() const { return kAutoEveryPasses[autoEvery < 0 ? 0 : (autoEvery >= kAutoEverySteps ? kAutoEverySteps - 1 : autoEvery)]; }
	/// Chance's dice (xorshift32, its own state): true at `autoChance`.
	bool autoRoll() {
		autoDice ^= autoDice << 13;
		autoDice ^= autoDice >> 17;
		autoDice ^= autoDice << 5;
		if (autoChance >= 1.f)
			return true;
		if (autoChance <= 0.f)
			return false;
		return static_cast<float>(autoDice >> 8) * (1.f / 16777216.f) < autoChance;
	}
	/// The end of a pass of the phrase that plays (what END triggers on): after
	/// Every passes, at Chance, a MUTATE as New's (Mut Kind, Variation, the
	/// Mode), landed at once (here the phrase starts again).
	void autoPassEnd() {
		const int every = autoEveryPasses();
		if (every <= 0 || !slot[cur].has() || flowOwn())  // (chant2) FLOW plays: the phrase under it stays
			return;
		if (autoScene != cur) {
			autoScene = cur;
			autoPass = 0;
		}
		if (++autoPass < every)
			return;
		autoPass = 0;
		if (!autoRoll())
			return;
		autoX = true;
		std::snprintf(xLabel, sizeof(xLabel), "%s", "auto MUTATE");
		transform(TMutate);
		land();
	}
	/// + STYLE 2/2 AUTO's settings (the encoders, the panel): one entry of Undo a gesture.
	void setAutoEvery(int n) {
		n = n < 0 ? 0 : (n >= kAutoEverySteps ? kAutoEverySteps - 1 : n);
		if (n == autoEvery)
			return;
		keepGesture(308, "AUTO Every");
		autoEvery = n;
		autoPass = 0;
		const int ps = kAutoEveryPasses[n];
		if (ps == 0)
			sayf("AUTO MUTATE: off");
		else if (ps == 1)
			sayf("AUTO MUTATE: every pass");
		else
			sayf("AUTO MUTATE: every %d passes", ps);
	}
	void setAutoChance(float v, int gesture = 309) {
		v = std::isfinite(v) ? (v < 0.f ? 0.f : (v > 1.f ? 1.f : v)) : 1.f;
		if (v == autoChance)
			return;
		keepGesture(gesture, "AUTO Chance");
		autoChance = v;
		sayf("AUTO MUTATE CHANCE: %d%%", static_cast<int>(std::lround(v * 100.f)));
	}
	void setAutoDrift(bool on) {
		if (on == autoDrift)
			return;
		keepGesture(310, "MUTATE Mode");
		autoDrift = on;
		sayf("%s", on ? (handAnchor ? "AUTO DRIFT  New by hand=anchor" : "MUTATE: DRIFT (from the last one)") : "MUTATE: ANCHOR (never drifts)");
	}
	void setTrigNow(bool on) {
		if (on == trigNow)
			return;
		keepGesture(311, "Trig");
		trigNow = on;
		sayf("%s", on ? "GEN/MUTATE IN: at once" : "GEN/MUTATE IN: on the bar");
	}
	/// (2026-12-10) The leash of DRIFT (+ STYLE 2/2 AUTO, encoders 6-7).
	void setLeash(int n) {
		n = core::leashIndex(n);
		if (n == leash)
			return;
		keepGesture(312, "Leash");
		leash = n;
		if (n > 0)
			sayf("LEASH %d%%: DRIFT stays near home", core::kLeashPercent[n]);
		else
			sayf("LEASH OFF: DRIFT goes anywhere");
	}
	/// (lot1512 liste) CHAOS (+ STYLE 2/2 AUTO, encoder 8): one entry of Undo a gesture.
	void setChaos(float v, int gesture = 314) {
		v = std::isfinite(v) ? (v < 0.f ? 0.f : (v > 1.f ? 1.f : v)) : 0.f;
		if (v == chaos)
			return;
		keepGesture(gesture, "Chaos");
		chaos = v;
		if (v > 0.f)
			sayf("CHAOS %d%%: out of the motif", static_cast<int>(std::lround(v * 100.f)));
		else
			sayf("CHAOS OFF: the phrase as written");
	}
	void setHomeEvery(int n) {
		n = core::homeEveryIndex(n);
		if (n == homeEvery)
			return;
		keepGesture(313, "Home every");
		homeEvery = n;
		if (n > 0)
			sayf("HOME every %d DRIFTs, exactly", core::kHomeEvery[n]);
		else
			sayf("HOME every: OFF");
	}
	/// (2026-12-10) How far the phrase that plays is from its home, 0..100 %
	/// (the leash's distance); 0 when it is its own home (no MUTATE since).
	int homeDistance() const { return anchorStands(cur) ? core::leashPercent(phraseDistance(anchor[cur], baseOf(cur))) : 0; }
	/// (2026-12-10) The patch's keys of the leash through `put(key, value)`
	/// (Chant.cpp: jansson; the tests their own), read back through
	/// `num(key, default)`: absent = OFF, a patch of before as it was.
	template <typename Put>
	void leashToJson(Put put) const {
		put("driftLeash", static_cast<double>(core::kLeashPercent[core::leashIndex(leash)]));  // 40 = 40 %
		put("homeEvery", static_cast<double>(core::homeEveryOf(homeEvery)));                // 8 = 8 DRIFTs
	}
	template <typename Num>
	void leashFromJson(Num num) {
		leash = core::leashFromPercent(num("driftLeash", 0.0));
		homeEvery = core::homeEveryFromCount(num("homeEvery", 0.0));
		homeCount.reset();
	}
	void mutateKind(int kind) {
		if (kind < 0 || kind >= MutKinds)
			return;
		if (flowOwn()) {  // (corr3) the phrase under FLOW stays
			flowNew(false);
			return;
		}
		xKind = kind;
		transform(now().has() ? static_cast<int>(TMutate) : static_cast<int>(TNew));
	}
	void genStyle(int st) {
		if (st < 0 || st >= kStyles)
			return;
		xStyle = st;
		// (r2, jeu.md J9) The style stays chosen (the rule: + row 1 = GEN in style
		// n, the style kept), as FORET's: the next GEN writes in it too. A patch
		// of before ("styleKept" absent): the knob's style stays, as it did.
		if (flowOwn()) {
			xStyle = -1;
			flowNew(true);
			p[P_STYLE] = static_cast<float>(st);
			sayf("FLOW: a new loop, %s", style(st).name);
			return;
		}
		if (styleKept)
			p[P_STYLE] = static_cast<float>(st);
		transform(TNew);
	}
	/// (lot1512 liste) The style under pad (row, col) while Shift + New is held: row 1 the
	/// page shown, row 3 the page after (lot 1212 styles), rows 4 and 5 the two after that:
	/// the 26 styles in view at once, no arrow to turn (the arrows still turn a page).
	/// -1 = no style there.
	int newStyleAt(int row, int col) const { return styleGridAt(row, col, stylePager.page); }
	/// (lot2012 schant) + STYLE's pads: Shift + New's map, but row 5 pads 3-8 stay AGAIN..ORNAMENT:
	/// the styles after the 26 (SWING) go to row 8 from pad 3 (Shift + New: row 5 pad 3).
	static int styleViewAt(int row, int col) {
		if (row == 4 && col >= 2)
			return -1;
		if (row == 7)
			return col >= 2 && 26 + col - 2 < kStyles ? 26 + col - 2 : -1;
		return styleGridAt(row, col, 0);
	}
	/// (lot2012 chant3) The map of styles on the pads, from page `page`: row 1, then rows
	/// 3, 4, 5 (row 2 is the kinds of MUTATE). Shift + New (its page) and + STYLE (page 1:
	/// the 26 at once) share it. -1 = no style there.
	static int styleGridAt(int row, int col, int page) {
		const int k = row == 0 ? 0 : (row >= 2 && row <= 4 ? row - 1 : -1);
		const int s = (page + k) * core::kStylesPerPage + col;
		return k >= 0 && col >= 0 && col < core::kStylesPerPage && s < kStyles ? s : -1;
	}
	/// (lot2012 chant3) The families of the styles, one colour each on the pads (+ STYLE
	/// and Shift + New): the order of the styles stays (a patch keeps its number).
	enum StyleFamily { SF_CHILL, SF_PSY, SF_TECHNO, SF_ACID, SF_JAZZ, SF_WORLD, StyleFamilies };
	static constexpr const char* kStyleFamilyName[StyleFamilies] = {"chill", "psy", "techno", "acid", "jazz", "world"};
	static int styleFamily(int st) {
		static constexpr uint8_t kFam[kStyles] = {
		    SF_CHILL,  SF_PSY,    SF_TECHNO, SF_PSY,    SF_CHILL, SF_CHILL, SF_CHILL, SF_CHILL,  // SONG..DOWNTMPO
		    SF_PSY,    SF_ACID,   SF_TECHNO, SF_TECHNO, SF_PSY,   SF_PSY,   SF_PSY,   SF_CHILL,  // GOA..PSYCHILL
		    SF_TECHNO, SF_TECHNO, SF_TECHNO, SF_PSY,    SF_ACID,  SF_ACID,  SF_JAZZ,  SF_JAZZ,   // TRIBE..FUNK
		    SF_JAZZ,   SF_JAZZ,   SF_JAZZ,   SF_TECHNO, SF_WORLD, SF_WORLD, SF_WORLD};                                                      // JAZZ, CLASSIC, SWING, DNB, LATIN, AFRO, ORIENT
		return st >= 0 && st < kStyles ? kFam[st] : SF_CHILL;
	}
	static PushColor styleFamilyHue(int st) {
		static constexpr PushColor kHue[StyleFamilies] = {PushColor::Sky, PushColor::Green, PushColor::Red, PushColor::Yellow, PushColor::Orchid, PushColor::Amber};
		return kHue[styleFamily(st)];
	}
	/// A style's pad: the one GEN writes in white, the others their family's colour, dim.
	PushColor stylePadColor(int st) const { return st == pi(P_STYLE) ? PushColor::White : push::dim(styleFamilyHue(st)); }
	/// A pad while Shift + New is held: true = taken (rows 1, 3, 4, 5 a style, row 2 a kind).
	bool newPad(int row, int col) {
		const bool rowUp = row >= 2 && newStyleAt(row, col) >= 0;  // (lot 1212 styles) row 3; (lot1512 liste) 4, 5
		if (!newHeld || (row > 1 && !rowUp))
			return false;
		genArmed = false;
		if (row == 0 || rowUp) {
			int st = newStyleAt(row, col);  // (v2 styles melo) the page shown
			if (st >= 0)
				genStyle(st);
		}
		else if (col < MutKinds)
			mutateKind(mutRowAll ? kMutPadsAll[col] : kMutPads[col]);
		return true;
	}
	/// (ultime) Row 2 with ALL on pad 1, as every machine (a new CHANT; "mutRowAll"
	/// absent in a patch of before: kMutPads, ALL last).
	static constexpr int kMutPadsAll[MutKinds] = {MutAll, MutNotes, MutRhythm, MutAccents, MutFill, MutOctaves, MutOrnaments};
	bool mutRowAll = false;
	/// (corr2 melodie, M14, contract 3) A note a style wrote late (its micro, the swing of the
	/// style) on a step Core's swing moves too: the larger of the two, never their sum (JAZZ's
	/// "and" came at 0.75 of the beat over RACINE's 0.667). A new CHANT ("swingMax"); absent:
	/// the sum, as before.
	bool swingMax = false;
	/// (lot1512 liste) "handAnchor": New by hand = a variation of the anchor even in DRIFT
	/// (CANOPEE's rule); DRIFT is auto-MUTATE's and MUTATE IN's. A new CHANT; absent: false.
	bool handAnchor = false;
	bool styleKept = false;  // (r2, J9) "styleKept": + row 1 leaves its style chosen (a new CHANT)
	core::StylePager stylePager;  // (v2 styles melo) Shift + New + arrows: the page of styles of row 1

	// --- the Push --------------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const World& world) {
		using T = push::PushEvent::Type;
		using B = push::Button;
		w = world;
		twinCheck();
		// (2026-11-04) STEP REC: Delete alone = a rest, Duplicate alone = a tie.
		int tap = recTaps.onEvent(e);
		if (tap >= 0 && stepRec && mode == ModeEdit)
			stepRow(tap);
		switch (e.type) {
			case T::PadDown:
			case T::PadUp: {
				bool down = e.type == T::PadDown;
				if (places.mine(e)) {  // (clavier) a MIDI keyboard: its own note, whatever the pads show
					if (down)
						keyPlayed(e.row, e.col, foldPitch(e.note - 60, pitchHi(3)), e.value);
					else
						handOff(e.row, e.col);
					break;
				}
				// Shift + New held: the bottom row = GEN in a style, row 2 = a kind of MUTATE.
				if (down && newPad(e.row, e.col))
					break;
				// CV IN / CV OUT: row 8 is LEARN (a pad let go there still goes
				// to the view: nothing hangs).
				if (down && cvPage() && e.row == core::kModPadRow) {
					modPadDown(e.col);
					break;
				}
				// (lot2012 chant3) + STYLE takes every pad (the 26 styles on rows 1-5); a
				// key held from before the page opened is still let go below.
				if (styleView() && (down || e.row >= 4)) {
					if (down)
						stylePad(e.row, e.col);
					break;
				}
				if (stepView() && e.row >= push::kPadRows - core::kStepRows) {
					if (down)
						stepPadDown(e.row, e.col, e.value);
					else
						stepPadUp(e.row, e.col);
					break;
				}
				if (mode == ModeConsole && !styleView()) {
					if (down)
						consolePad(e.row, e.col);
					break;
				}
				if (!keyboardRow(e.row))
					break;
				if (down) {
					if (stepView())
						stepKey(padPitch(e.row, e.col), e.value);
					handOn(e.row, e.col, e.value);
				}
				else
					handOff(e.row, e.col);
				break;
			}
			case T::PadPressure:
				if (nHeld > 0 && held[nHeld - 1].row == e.row && held[nHeld - 1].col == e.col)
					pressure = static_cast<float>(e.value) / 127.f;
				break;
			case T::ChannelPressure:
				if (nHeld > 0)
					pressure = static_cast<float>(e.value) / 127.f;
				break;
			case T::Strip:
				if (shift)
					bend = (e.strip - 0.5f) * 2.f;
				else if (stripTouched || stripLeft < 0.0 || time - stripLeft > 0.1) {
					float v = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
					// (2026-11-12) A finger put down is caught, not jumped to (as
					// RACINE's strip): ENERGY follows once the finger reaches it.
					if (stripTouched && !stripCaught) {
						float now = p[P_ENERGY];
						bool crossed = stripLast >= 0.f && (stripLast - now) * (v - now) <= 0.f;
						stripCaught = std::fabs(v - now) <= 0.03f || crossed;
						stripLast = v;
					}
					if (!stripTouched || stripCaught)
						p[P_ENERGY] = v;
					energyShown = time;  // (2026-11-05) its value on the display while the finger is on
				}
				break;
			case T::StripTouch:
				stripTouched = e.down;
				stripCaught = false;  // (2026-11-12) caught again at each touch
				stripLast = -1.f;
				if (!e.down) {
					stripLeft = time;
					bend = 0.f;  // it springs back
				}
				break;
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				// (2026-11-05) A scene held: encoder 1 = Next, 2 = Times of its chain.
				if (sceneHeldNow() >= 0) {
					sceneHeldEncoder(sceneHeldNow(), i, e.delta);
					break;
				}
				if (cvPage()) {
					modEncoder(i, e.delta);
					break;
				}
				// A LEARN pad tapped (CV IN / CV OUT): the first setting turned,
				// in any tab or mode, is the target; its value does not move.
				if (mod.learning >= 0 && modLearnTurn(settingTurned(i)))
					break;
				// A finger on a LIVE encoder + Device: the setting turned takes its place.
				if (liveSet.learning >= 0 && paged() && liveLearn(settingTurned(i)))
					break;
				if (paged())
					pageEncoder(i, e.delta);
				else if (mode == ModeEdit)
					stepEncoder(i, e.delta);
				else if (mode == ModeConsole)
					consoleEncoder(i, e.delta);
				else
					liveEncoder(i, e.delta, shift);
				break;
			}
			case T::EncoderTouch:
				if (!e.down)
					undo.endGesture(-1);
				liveTouch(static_cast<int>(e.encoder), e.down);
				break;
			case T::LowerButton:
				if (!e.down)
					break;
				if (paged())
					tabPress(e.index);
				else if (mode == ModeEdit) {
					// (2026-11-04) Clip: the tabs, a step held or not (a span held
					// keeps its transforms). PAGE = the arrows, LEN = PAS 1 and
					// Fixed Length + step, a step's settings = the encoders, REST =
					// Delete + step, TIE = a step held + a step further, OCT = the
					// Octave buttons; STEP REC: Delete alone = a rest, Duplicate
					// alone = a tie (stepRow / heldRow stay for the panel).
					if (spanOn())  // a span: the transforms on its notes (Shift + SEQ + = SEQ -)
						transform(e.index == 2 && shift ? static_cast<int>(TSeqDown) : static_cast<int>(e.index), spanLo(), spanHi());
					else
						tabPress(e.index);
				}
				else if (mode == ModeConsole)
					consoleRow(e.index);  // (fix4) Track: the three parts (it was the transforms)
				else
					transform(e.index == 2 && shift ? static_cast<int>(TSeqDown) : static_cast<int>(e.index));
				break;
			case T::SceneButton: sceneButton(e.index, e.down); break;
			case T::Button:
				switch (e.button) {
					case B::Shift: shift = e.down; if (!e.down) bend = 0.f; break;
					case B::Select: select = e.down; break;
					case B::Mute: muteHeld = e.down; break;  // (fix4) + Track's row: a part muted
					case B::Solo: soloHeld = e.down; break;  // + Track's row: soloed
					case B::Delete: del = e.down; break;
					case B::Duplicate:
						dup = e.down;
						dupSource = -1;
						break;
					case B::FixedLength: fixedHeld = e.down; break;
					// (2026-11-04) Clip: the arrows = PAGE < > (Shift: the first / the last).
					case B::Left:
					case B::Right:
						if (e.down && newHeld) {
							// (v1 coherence) Shift + New held: the pages of styles, as every machine
							// ((v2 styles melo) two pages now).
							genArmed = false;
							stylePager.turn(e.button == B::Right ? 1 : -1, kStyles);
							char m[40];
							stylePager.say(m, sizeof(m), kStyles, [](int s) { return style(s).name; });
							sayf("%s", m);
							break;
						}
						if (e.down && mode == ModeEdit && !styleView()) {
							int to = core::arrowPage(e.button, shift, page, pagesOf());
							if (to >= 0 && to != page) {
								page = to;
								follow = false;
								cursor = page * core::kStepsPerPage + cursor % core::kStepsPerPage;
								sayf("PAGE %d: steps %d-%d", page + 1, page * core::kStepsPerPage + 1, (page + 1) * core::kStepsPerPage);
							}
						}
						break;
					case B::Repeat: repeat = e.down; break;
					case B::Note: if (e.down) { devicePage(0); setMode(ModePlay); } break;
					case B::Clip: if (e.down) { devicePage(0); setMode(ModeEdit); } break;
					case B::Track: if (e.down) { devicePage(0); setMode(ModeConsole); } break;
					case B::Accent:
						// (2026-11-05) Shift + Accent held = FILL, in every view (let go = back).
						if (!e.down) {
							if (fillHeld) {
								fillHeld = false;
								fillUpdate();
								sayf("FILL: off");
							}
							break;
						}
						if (shift && !(stepView() && heldStep >= 0)) {
							fillHeld = true;
							fillUpdate();
							sayf("%s", fillMade ? "FILL (held)" : "FILL: nothing to fill");
							break;
						}
						if (stepView() && heldStep >= 0) {
							if (Note* n = heldNote()) {
								keep("accent of a step");
								n->vel = static_cast<uint8_t>(n->vel >= 127 ? 100 : 127);
								stepEdited = true;
								sayf("STEP %d ACCENT: %s", heldStep + 1, n->vel >= 127 ? "on" : "off");
							}
						}
						else {
							accent = !accent;
							sayf("ACCENT: %s", accent ? "on" : "off");
						}
						break;
					case B::OctaveUp:
					case B::OctaveDown:
						if (e.down) {
							int s = e.button == B::OctaveUp ? 1 : -1;
							octaveShift = octaveShift + s > 3 ? 3 : (octaveShift + s < -3 ? -3 : octaveShift + s);
							sayf("OCTAVE: %+d", octaveShift);
						}
						break;
					case B::Undo: if (e.down) undoPress(!shift); break;
					case B::New:
						// New = MUTATE; Delete + New = back to the anchor; Shift + New =
						// GEN on release (a pad of row 1 / 2 first: a style / a kind).
						if (e.down && del)
							anchorPress();
						else if (e.down && fixedHeld && !shift)
							freezeDice();  // (lot 0812F, glisse, G7) Fixed Length + New = FREEZE
						else if (e.down && shift) {
							newHeld = genArmed = true;
							stylePager.reset();  // (v2 styles melo) each press starts on page 1
							sayf("GEN: r1/3/4/5=style r2=kind E8=LIB");  // (lot2012 chant) rows 4 and 5 are styles too
						}
						else if (e.down)
							newPress(false);
						else if (newHeld) {
							newHeld = false;
							if (genArmed)
								newPress(true);
							genArmed = false;
						}
						break;
					case B::Record:
						if (e.down && shift && !rec.on && !rec.armed) {  // (reanalyse 4, manques) Shift + Record = CAPTURE
							capture();
							recHeld = true;
							recUsed = true;  // its release does nothing more
							break;
						}
						if (e.down) {
							recHeld = true;
							recUsed = false;
							if (rec.on || rec.armed) {
								recToggle();
								recUsed = true;
							}
						}
						else {
							recHeld = false;
							if (!recUsed)
								recToggle();
						}
						break;
					case B::Quantize:
						if (e.down) {
							quantHeld = true;
							quantUsed = false;
						}
						else {
							quantHeld = false;
							if (!quantUsed)
								quantize();
						}
						break;
					case B::Double: if (e.down && !shift) doublePhrase(); break;
					default: break;
				}
				break;
			default: break;
		}
	}
	void setMode(Mode m) {
		if (m != mode) {
			heldStep = -1;
			spanEnd = -1;
			if (nHeld > 0 && !hold)
				releaseHand();
		}
		if (m != ModeEdit)
			stepRec = false;
		mode = m;
		sayf("CHANT: %s", kModeNames[m]);
	}
	/// Delete + scene button: its phrase and settings cleared.
	void clearScene(int s) {
		if (!slot[s].has() && !sceneHas[s]) {
			sayf("SCENE %s: empty", session::sceneTag(s));
			return;
		}
		// (corr3) What waited for the bar to land in it (a GEN, a MUTATE) goes too.
		if (gw.on && (gw.into >= 0 ? gw.into : gw.slot) == s)
			gw.on = false;
		if (pending.on && pending.slot == s)
			dropPending();
		keep("scene cleared");
		Phrase empty;
		empty.div = slot[s].div;
		empty.length = slot[s].length;
		const int offWas = slot[s].offset, loopWas = slot[s].loopTicks();
		slot[s] = empty;
		if (s == cur)
			offsetFrom(offWas, loopWas);
		slotRate[s] = -1;
		sceneHas[s] = false;
		slotName[s][0] = 0;
		anchorHas[s] = false;
		handHas[s] = false;  // (2026-11-05) nothing stored by hand any more
		sceneChain.unlink(s);  // (2026-11-04) it chains to nothing any more
		if (s == cur)
			releasePhrase();
		sayf("SCENE %s: cleared", session::sceneTag(s));
	}
	/// Session copies the stored phrase, including its own settings and anchor.
	/// Never borrow the playing voice's knobs for a different source scene.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kSlots || to < 0 || to >= kSlots || from == to || !slot[from].has())
			return;
		if (pending.on && pending.slot == to)
			dropPending();
		keep("scene copied");
		slot[to] = slot[from];
		copyAnchor(to, from);
		copyFlow(to, from);
		slotRate[to] = slotRate[from];
		sceneHas[to] = sceneHas[from];
		std::memcpy(sceneP[to], sceneP[from], sizeof(sceneP[to]));
		std::memcpy(slotName[to], slotName[from], sizeof(slotName[to]));
		sceneChain.link[to] = sceneChain.link[from];
		if (sceneHas[to])
			storeHand(to);
		else {
			// A notes-only source has no settings to store. Preserve any
			// explicit reload point without capturing the playing controls.
			handHas[to] = handHas[from];
			if (handHas[to]) {
				handSlot[to] = handSlot[from];
				handRate[to] = handRate[from];
				std::memcpy(handP[to], handP[from], sizeof(handP[to]));
				std::memcpy(handName[to], handName[from], sizeof(handName[to]));
			}
		}
		sayf("SCENE %s: copy of %s", session::sceneTag(to), session::sceneTag(from));
	}
	/// Duplicate + scene button: the scene that plays copied there.
	void copyScene(int s) {
		if (s == cur)
			return;
		keep("scene copied");
		slot[s] = slot[cur];
		copyAnchor(s, cur);
		copyFlow(s, cur);
		slotRate[s] = slotRate[cur];
		std::memcpy(sceneP[s], p, sizeof(p));  // the settings heard now, not the stored ones
		sceneHas[s] = true;
		std::memcpy(slotName[s], slotName[cur], sizeof(slotName[s]));
		sceneChain.link[s] = sceneChain.link[cur];  // (2026-11-04) with its chain, as RACINE's pattern
		storeHand(s);  // (2026-11-05) a copy is a store by hand
		sayf("SCENE %s: copy of %s", session::sceneTag(s), session::sceneTag(cur));
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `s` holds something: notes (all
	/// of them, whatever the length), settings or a RATE stored, a copy stored
	/// by hand, a chain that starts there. Edited = the scene that plays (`cur`).
	bool sceneFilled(int s) const { return slot[s].has() || sceneHas[s] || slotRate[s] >= 0 || handHas[s] || sceneChain.chained(s); }
	bool holdStores(int s) const { return core::sceneHoldStores(s == cur, sceneFilled(s)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then). True = stored.
	bool holdHere(int s) {
		if (!holdStores(s)) {
			sayf("%s", core::SceneFullText(s).text);
			return false;
		}
		storeHere(s);
		return true;
	}
	/// What plays is stored in scene `s`.
	void storeHere(int s) {
		// (v6) the entry names the scene: an Undo that takes the store back says
		// which scene it emptied ("UNDO 3/16 : scene A4 stored"; Shift + Undo redoes it)
		char what[24];
		std::snprintf(what, sizeof(what), "scene %s stored", session::sceneTag(s));
		keep(what);
		storeScene(s, cur);
		storeHand(s);  // (2026-11-05) Select + scene brings this back
		if (s != cur)
			sayf("SCENE %s: stored from %s", session::sceneTag(s), session::sceneTag(cur));
		else
			sayf("SCENE %s: stored", session::sceneTag(s));
	}
	/// (2026-11-04) The store a hold made, taken back (the hold was the start of
	/// the chain gesture): scene `s` as the last entry of Undo kept it, and the
	/// entry forgotten. Nothing when another gesture came since.
	void unstore(int s) {
		if (undo.serial != scene[s].storeSerial || !undo.canUndo())
			return;
		capture(scratch);
		if (!undo.undo(scratch))
			return;
		// scratch now holds the state before the store: scene `s` only comes back.
		slot[s] = scratch.slot[s];
		slot[s].fit();
		slotRate[s] = scratch.slotRate[s];
		sceneHas[s] = scratch.sceneHas[s];
		std::memcpy(sceneP[s], scratch.sceneP[s], sizeof(sceneP[s]));
		std::memcpy(slotName[s], scratch.slotName[s], sizeof(slotName[s]));
		anchor[s] = scratch.anchor[s];
		anchorHas[s] = scratch.anchorHas[s];
		anchorMark[s] = scratch.anchorMark[s];
		handSlot[s] = scratch.handSlot[s];  // (2026-11-05) its copy stored by hand too
		std::memcpy(handP[s], scratch.handP[s], sizeof(handP[s]));
		handRate[s] = scratch.handRate[s];
		std::memcpy(handName[s], scratch.handName[s], sizeof(handName[s]));
		handHas[s] = scratch.handHas[s];
	}
	/// (patterns32) Button `b` = scene b of the rack's page shown (B3 on page B).
	void sceneButton(int b, bool down) {
		if (b < 0 || b >= push::kSceneButtons)
			return;
		int s = session::buttonPattern(b);
		if (!down)
			for (int j = 0; j < kSlots; j++)
				if (scene[j].down && session::rowOfScene(j) == b)
					s = j;  // the scene it was pressed on (the page may have moved)
		SceneHold& h = scene[s];
		if (down) {
			if (repeat) {
				rollRate = b;
				sayf("ROLL: %s", core::kRepeatRateNames[b]);
				h.down = false;
				return;
			}
			if (quantHeld) {
				quantUsed = true;
				if (gridIndex == b && recQuant)
					recQuant = false;
				else {
					gridIndex = b;
					recQuant = true;
				}
				sayf("QUANTIZE: grid %.5s, record %.5s", core::kRepeatRateNames[b], recQuant ? "too" : "free");
				return;
			}
			if (recHeld) {
				recUsed = true;
				rec.armed = rec.on = rec.overdub = false;
				reloadKept = queuedNow = false;
				queued = -1;
				if (s != cur || !playOn)
					switchTo(s, w.running ? w.tick : 0, true);  // now: what is recorded goes there
				recToggle();
				return;
			}
			// (2026-11-05) Select + scene: the scene as stored by hand.
			if (select) {
				reloadScene(s, shift);
				h.down = false;
				return;
			}
			if (del) {
				clearScene(s);
				return;
			}
			if (dup) {
				copyScene(s);
				return;
			}
			// (2026-11-04) A scene held + this one: the held one chains to this
			// one; neither recalls on its release. Held long enough to have been
			// stored already: that store is taken back first, its entry of Undo
			// with it (when it is still the last one).
			for (int j = 0; j < kSlots; j++)
				if (j != s && scene[j].down) {
					scene[j].down = false;
					if (scene[j].stored)
						unstore(j);
					chainScenes(j, s);
					return;
				}
			h.down = true;
			h.at = time;
			h.stored = false;
			h.turned = false;
			return;
		}
		if (!h.down)
			return;
		h.down = false;
		if (h.stored)
			return;
		// (crash test, 17/11) Shift + an empty scene (at once) while a phrase
		// plays: a second press within 2 s goes there (silence); one press alone
		// only says so (a slip of the finger in a set no longer cuts the melody
		// dead). Without Shift it waits for the bar as before (to write there).
		// (v6, final reanalysis) a tap without Shift too: it cut the melody at the
		// next bar (a slip in a set); to write into an empty scene, press it twice.
		if (!slot[s].has() && s != cur && playOn && slot[cur].has() && w.running) {
			if (emptyArmed != s || time - emptyArmedAt > kEmptyConfirm) {
				emptyArmed = s;
				emptyArmedAt = time;
				sayf("SCENE %s: empty, press again to go", session::sceneTag(s));
				return;
			}
		}
		emptyArmed = -1;
		choose(s, shift, true);
	}
	int emptyArmed = -1;
	double emptyArmedAt = 0.0;
	static constexpr double kEmptyConfirm = 2.0;
	void onFocusLost() {
		shift = del = dup = repeat = select = fixedHeld = quantHeld = recHeld = false;
		muteHeld = soloHeld = false;  // (fix4)
		newHeld = genArmed = false;
		if (fillHeld) {  // (2026-11-05) a FILL held by the hand ends with the focus
			fillHeld = false;
			fillUpdate();
		}
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		heldStep = -1;
		spanEnd = -1;
		for (SceneHold& h : scene)
			h.down = false;
		bend = 0.f;
		pressure = 0.f;
		if (!hold)
			releaseHand();
		nHeld = 0;
	}

	// --- Browse, the bank ------------------------------------------------------------------------
	int loadedFactory = -1;
	void browseLoad(int i) {
		if (i < 0 || i >= kFactoryCount)
			return;
		keep("phrase loaded");
		slot[cur] = factoryPhrase(i);
		p[P_STYLE] = static_cast<float>(kFactory[i].style);
		std::memcpy(sceneP[cur], p, sizeof(p));
		sceneHas[cur] = true;
		std::snprintf(slotName[cur], sizeof(slotName[cur]), "%s", kFactory[i].name);
		loadedFactory = i;
		dropPending();  // (lot2012 retourB)
		proposing = false;
		storeHand(cur);  // (2026-11-05) a load is a store by hand (Select + scene)
		fillMade = false;
		fillUpdate();
		if (w.running)
			origin = core::meter::barStart(w.tick);
		sayf("PHRASE %s: %s", session::sceneTag(cur), kFactory[i].name);
	}
	/// A phrase of the bank (User): its notes and its settings, into the scene
	/// that plays (Undo takes it back).
	struct UserPhrase {
		Phrase ph;
		float p[kParams];
		char name[10];
	};
	UserPhrase userSnap, userIn;
	void userCapture() {
		userSnap.ph = slot[cur];
		std::memcpy(userSnap.p, p, sizeof(p));
		std::memcpy(userSnap.name, slotName[cur], sizeof(userSnap.name));
	}
	void userApply(const char* name) {
		keep("phrase loaded");
		const int offWas = slot[cur].offset, loopWas = slot[cur].loopTicks();
		slot[cur] = userIn.ph;
		slot[cur].fit();
		offsetFrom(offWas, loopWas);
		for (int i = 0; i < kParams; i++)
			if (!sceneGlobal(i))
				p[i] = userIn.p[i];
		std::memcpy(sceneP[cur], p, sizeof(p));
		sceneHas[cur] = true;
		std::snprintf(slotName[cur], sizeof(slotName[cur]), "%s", name ? name : "");
		dropPending();  // (lot2012 retourB)
		proposing = false;
		counter.reset();
		storeHand(cur);  // (2026-11-05) a load is a store by hand (Select + scene)
		fillMade = false;
		fillUpdate();
		sayf("PHRASE %s: %s", session::sceneTag(cur), name ? name : "loaded");
	}

	// --- Session -------------------------------------------------------------------------------
	/// (patterns32) How many scenes the text lists phrase by phrase: the eight
	/// of before always, more only up to the last that holds something.
	int savedScenes() const {
		int n = push::kSceneButtons;
		for (int s = n; s < kSlots; s++)
			if (slot[s].has() || sceneHas[s] || slotName[s][0] || anchorHas[s] || handHas[s] || slotRate[s] >= 0 || s == cur
			    || ((chain >> s) & 1u) || sceneChain.chained(s))
				n = s + 1;
		return n;
	}
	uint32_t usedMask() const {
		uint32_t m = 0;
		for (int s = 0; s < kSlots; s++)
			m |= slot[s].has() ? 1u << s : 0u;
		return m;
	}
	int playing() const { return playOn && sounds() ? cur : -1; }

	// --- the display ---------------------------------------------------------------------------
	void chordName(char* out, size_t size) const {
		if (w.harm.hasChord() && w.harm.f.degree >= 0) {
			char deg[8];
			theory::degreeName(*w.key.scale, w.harm.f.degree, deg, sizeof(deg));
			std::snprintf(out, size, "%s %s", deg, theory::flavorName(static_cast<theory::ChordFlavor>(w.harm.f.flavor & 15)));
		}
		else if (w.harm.hasChord())
			std::snprintf(out, size, "%s", theory::noteName(w.harm.f.rootPc));
		else
			std::snprintf(out, size, "%s %s", theory::noteName(w.key.root), w.key.scale->name);
	}
	void pitchName(int pt, char* out, size_t size) const { std::snprintf(out, size, "%s%d", theory::noteName(pt), 4 + theory::floorDiv(pt, 12)); }
	/// Where we are, for the header: NOTE, CLIP P1, TRACK, or the tab.
	void where(char* out, size_t size) const {
		if (cvPage())
			std::snprintf(out, size, "MOD:%s", kTabPages[devPage - 1].name);
		else if (devPage == DP_CLIP || devPage == DP_STEP)  // (2026-11-04)
			std::snprintf(out, size, "SEQ:%s", devPage == DP_CLIP ? core::kClipPageName : core::kStepPageName);
		else if (paged()) {
			core::TabSet ts = tabsNow();
			ts.title(shownFlat(ts), out, size);
		}
		else if (mode == ModeEdit)
			std::snprintf(out, size, "CLIP P%d", page + 1);
		else
			std::snprintf(out, size, "%s", kModeNames[mode]);
	}
	/// The first line, the header of every machine: "CHANT  A1:SUNRISE  CLIP P1  /2 REC".
	void header(core::Canvas& c) const {
		char edited[16], at[20], badges[24];
		if (twinPage(devPage) && twinOn())
			std::snprintf(edited, sizeof(edited), "> %.8s", w.twin->machine);  // whose controls (twinned)
		else if (slotName[cur][0])
			std::snprintf(edited, sizeof(edited), "%s:%.8s", session::sceneTag(cur), slotName[cur]);
		else
			std::snprintf(edited, sizeof(edited), "%s", session::sceneTag(cur));
		where(at, sizeof(at));
		const char* rb = core::kRateBadge[core::clampRate(rateClock.rate)];
		bool recOn = rec.on || rec.armed;
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s", rb, rb[0] && recOn ? " " : "", recOn ? "REC" : "", hold && (rb[0] || recOn) ? " " : "",
		              hold ? "LATCH" : "");
		core::modBadge(mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		core::header(c, "CHANT", edited, at, badges);
	}
	void render(core::Canvas& c, const World& world) {
		w = world;
		twinCheck();
		using push::ButtonColor;
		using push::Led;
		const Phrase& ph = now();
		// Pads.
		for (int row = 0; row < 8; row++)
			for (int col = 0; col < 8; col++)
				c.setPad(row, col, PushColor::Off);
		if (styleView())
			renderStyle(c);
		else if (mode == ModeEdit)
			renderSteps(c);
		else if (mode == ModeConsole)
			renderConsole(c);
		else
			keyboardPads(c, push::kPadRows);
		if (newHeld) {
			// (v6) Shift + New held: row 1 = the styles of the page shown (the one
			// chosen white), row 2 = the kinds of MUTATE (ALL white), as CANOPEE.
			core::pageArrows(c, stylePager.page, core::StylePager::pages(kStyles));
			for (int col = 0; col < 8; col++) {
				c.setPad(0, col, PushColor::Off);
				int k = col < MutKinds ? (mutRowAll ? kMutPadsAll[col] : kMutPads[col]) : -1;
				c.setPad(1, col, k == MutAll ? PushColor::White : (k >= 0 ? PushColor::Orange : PushColor::Off));
			}
			// (lot 1212 styles) row 3, (lot1512 liste) rows 4 and 5: the pages after; (lot2012
			// chant3) each style in its family's colour, as + STYLE shows them (one map)
			renderStyleGrid(c, stylePager.page);
		}
		if (cvPage())
			mod.drawPads(c, devPage == DP_CVOUT, kStepHue);
		// The row above the pads, and line 4 that names it.
		if (paged()) {
			core::TabSet ts = tabsNow();
			core::drawTabs(c, ts, shownFlat(ts), ButtonColor::Amber);
			core::tabsLine(c, ts, shownFlat(ts));
		}
		else if (mode == ModeEdit && spanOn()) {
			// A span held (2026-10-27): the eight transforms, on its notes.
			for (int i = 0; i < 8; i++)
				c.setLower(i, ButtonColor::Yellow, Led::Full);
			const char* names[8];
			for (int i = 0; i < 8; i++)
				names[i] = kTransformNames[i];
			if (shift)
				names[2] = kTransformNames[TSeqDown];
			core::rowLine(c, names);
		}
		else if (mode == ModeEdit) {
			// (2026-11-04) The tabs, none shown, a step held or not.
			core::TabSet ts = tabsNow();
			core::drawTabs(c, ts, 0, ButtonColor::Amber);
			core::tabsLine(c, ts, 0);
		}
		else if (mode == ModeConsole) {
			// (fix4) Track: the three parts (green = heard, red = muted, yellow =
			// soloed; blinking = waits for the bar), the five others dark.
			const char* names[8] = {kPartNames[0], kPartNames[1], kPartNames[2], "", "", "", "", ""};
			for (int i = 0; i < 8; i++) {
				if (i >= 3) {
					c.setLower(i, ButtonColor::Off, Led::Off);
					continue;
				}
				bool m = (mute >> i) & 1u, so = (solo >> i) & 1u, waits = ((muteAsk | soloAsk) >> i) & 1u;
				c.setLower(i, m ? ButtonColor::Red : so ? ButtonColor::Yellow : ButtonColor::Green, waits ? Led::Blink : Led::Full);
			}
			core::rowLine(c, names);
		}
		else {
			// Note: the eight transforms.
			for (int i = 0; i < 8; i++) {
				bool waits = pending.on && pending.what == (i == 2 && shift ? static_cast<int>(TSeqDown) : i);
				bool last = lastTransform == i && !pending.on;
				c.setLower(i, waits ? ButtonColor::Yellow : last ? ButtonColor::Green : ButtonColor::Amber, waits ? Led::Blink : last ? Led::Full : Led::Dim);
			}
			const char* names[8];
			for (int i = 0; i < 8; i++)
				names[i] = kTransformNames[i];
			if (shift)
				names[2] = kTransformNames[TSeqDown];
			core::rowLine(c, names);
		}
		if (mode == ModeEdit && !styleView())
			core::pageArrows(c, page, pagesOf());  // PAGE < > (2026-11-04)
		// The scene buttons: the eight scenes of the rack's page shown (or the roll rates while Repeat is held).
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32)
			if (repeat)
				c.setScene(b, b == rollRate ? ButtonColor::Green : ButtonColor::Amber, b == rollRate ? Led::Full : Led::Dim);
			else if ((rec.on || rec.armed) && s == rec.slot)
				c.setScene(b, ButtonColor::Red, rec.on ? Led::Full : Led::Blink);
			else if (s == queued)
				c.setScene(b, ButtonColor::Green, Led::Blink);
			// (2026-11-04) The scene the one that plays chains to: yellow, blinking
			// (the one asked by the hand blinks green).
			else if (queued < 0 && playing() == cur && s != cur && s == sceneChain.next(cur))
				c.setScene(b, ButtonColor::Yellow, Led::Blink);
			else if (s == cur)
				c.setScene(b, playing() == s ? ButtonColor::Green : ButtonColor::Yellow, playing() == s ? Led::Full : Led::Dim);
			else
				c.setScene(b, (chain >> s) & 1 ? ButtonColor::Yellow : slot[s].has() ? ButtonColor::Amber : ButtonColor::Off,
				           slot[s].has() ? Led::Dim : Led::Off);
		}
		c.setButton(push::Button::Clip, mode == ModeEdit ? Led::Full : Led::Dim);
		c.setButton(push::Button::Track, mode == ModeConsole ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveUp, octaveShift > 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveDown, octaveShift < 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::Accent, accent || fillMade || (stepView() && heldStep >= 0 && noteAt(heldStep) && noteAt(heldStep)->vel >= 127) ? Led::Full : Led::Dim);
		c.setButton(push::Button::Repeat, repeat ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, del ? Led::Full : Led::Dim);
		c.setButton(push::Button::Duplicate, dup ? Led::Full : Led::Dim);
		// New: blinks while a MUTATE or a GEN waits for the bar (as on FORET).
		c.setButton(push::Button::New, pending.on && (pending.what == TMutate || pending.what == TNew) ? Led::Blink : Led::Dim);
		c.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		c.setButton(push::Button::Shift, shift ? Led::Full : Led::Dim);
		c.setButton(push::Button::Record, rec.on || stepRec ? Led::Full : rec.armed ? Led::Blink : Led::Dim);
		c.setButton(push::Button::Quantize, quantHeld || recQuant ? Led::Full : Led::Dim);
		c.setButton(push::Button::Double, ph.has() && 2 * ph.length <= kMaxSteps ? Led::Dim : Led::Off);

		// Display: the header, then 8 columns of 8 characters over the encoders.
		header(c);
		char buf[48];
		char chord[16];
		chordName(chord, sizeof(chord));
		if (melPitch > -1000 && (mel.gate || mel.want)) {
			char rn[12], nn[8];
			roleName(w.key, w.harm, melPitch, rn, sizeof(rn));
			pitchName(melPitch, nn, sizeof(nn));
			std::snprintf(buf, sizeof(buf), "%.7s %s=%s", chord, nn, rn);
		}
		else
			std::snprintf(buf, sizeof(buf), "%s", chord);
		c.setBlock(0, 2, buf);
		if (stepRec && stepView())
			core::stepRecText(buf, sizeof(buf), cursor);
		else if (rec.on && !rec.overdub)
			std::snprintf(buf, sizeof(buf), "REC %d, stop=%d bar", static_cast<int>((lastTick - rec.origin) / core::meter::ticksPerBar()) + 1, recBars(lastTick + 1));
		else if (rec.on)
			std::snprintf(buf, sizeof(buf), "OVERDUB %s", session::sceneTag(rec.slot));
		else if (rec.armed)
			std::snprintf(buf, sizeof(buf), "REC: play a note");
		else if (pending.on) {
			std::snprintf(buf, sizeof(buf), "%s > bar", pendingLabel);
		}
		else if (proposing)
			std::snprintf(buf, sizeof(buf), "PROPOSAL: keep?");
		else if (morphing)
			std::snprintf(buf, sizeof(buf), "MORPH %d%%", static_cast<int>(100 * (lastTick - morphStart) / (morphEnd - morphStart > 0 ? morphEnd - morphStart : 1)));
		else if (queued >= 0)
			std::snprintf(buf, sizeof(buf), "SCENE %s next bar", session::sceneTag(queued));
		else if (stepView() && spanOn())
			std::snprintf(buf, sizeof(buf), "STEPS %d-%d", spanLo() + 1, spanHi() + 1);
		else if (stepView() && heldStep >= 0) {
			const Note* n = noteAt(heldStep);
			std::snprintf(buf, sizeof(buf), "step %d%s", heldStep + 1, n && n->locks.count() ? " locked" : "");
		}
		else if (playStep >= 0)
			std::snprintf(buf, sizeof(buf), "step %d/%d", playStep + 1, ph.length);
		else if (lastTransform >= 0)
			std::snprintf(buf, sizeof(buf), "last %s", kTransformNames[lastTransform]);
		else
			std::snprintf(buf, sizeof(buf), "%d st %s", ph.length, kDivNames[ph.div % kDivisions]);
		c.setBlock(0, 3, buf);
		// (2026-11-05, the live batch) What the right half says first: an empty
		// scene says how to fill it; no synth next door says so; a FILL held;
		// the strip's ENERGY while the finger is on it.
		bool busy = stepRec || rec.on || rec.armed || pending.on || proposing || queued >= 0;
		bool synth = w.sideVoices[0] > 0 || w.sideVoices[1] > 0;
		if (stripTouched && !shift && time - energyShown < 1.0) {
			std::snprintf(buf, sizeof(buf), stripTouched && !stripCaught ? "slide to ENRG %d" : "ENERGY %d",
			              static_cast<int>(std::lround(100.f * energy())));
			c.setBlock(0, 3, buf);
		}
		else if (fillMade)
			c.setBlock(0, 3, rackFill && !fillHeld ? "FILL (rack)" : "FILL (held)");
		else if (!busy && !ph.has() && !flows()) {
			c.setBlock(0, 2, "EMPTY  New=GEN");
			c.setBlock(0, 3, "Browse=PHRASE");
		}
		else if (!busy && !synth) {
			// (2026-11-12) What to do: a synth beside CHANT (or the TARGET chosen
			// in MACHINE 2/2 LINK), else its CV jacks carry the parts.
			// (One block: the block before it says the chord and the note.)
			if (target >= 0 && w.targetGone) {
				std::snprintf(buf, sizeof(buf), "%.6s GONE>LINK", targetName[0] ? targetName : "TARGET");
				c.setBlock(0, 3, buf);
			}
			else
				c.setBlock(0, 3, "NOSYNTH:add/MACH");
		}
		// (2026-12-10) + STYLE 2/2 AUTO: where the drift is (the leash's distance).
		if (devPage == DP_AUTO && !busy && ph.has() && !fillMade) {
			std::snprintf(buf, sizeof(buf), "%d%% from home", homeDistance());
			c.setBlock(0, 3, buf);
		}
		// (chant2) FLOW plays, not the phrase: said on every page.
		if (!busy && flows() && playOn && !(stripTouched && !shift)) {
			if (devPage == DP_FLOW && flow.at != Flow::kNever)
				std::snprintf(buf, sizeof(buf), "%d/%d %d notes", flow.step + 1, playedi(P_FLOW_STEPS), flow.sounding);
			else
				std::snprintf(buf, sizeof(buf), "FLOW lock %d", static_cast<int>(std::lround(100.f * played(P_FLOW_LOCK))));
			c.setBlock(0, 3, buf);
		}
		// A LEARN pad tapped: said until a setting is turned (or the pad again).
		if (mod.learning >= 0) {
			char t[40];
			mod.learnText(t, sizeof(t));
			c.setBlock(0, 2, t);
			c.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
		}
		core::liveLearnLine(liveSet, c);  // a LIVE encoder learning: the same
		// (02/12) New held: the names of the styles of the page over row 1, as every machine.
		if (newHeld) {
			core::showStylePage(c, stylePager, kStyles, [](int s) { return style(s).name; });
			// (lot1512 liste) row 4 named on line 1; row 5 (two styles at most: 26 = 3 x 8 + 2)
			// on line 2 after the head, which names the four rows.
			if (newStyleAt(3, 0) >= 0) {
				c.setLine(0, "");
				for (int col = 0; col < 8; col++) {
					const int st = newStyleAt(3, col);
					c.setColumn(0, col, st < 0 ? "" : style(st).name);
				}
				std::snprintf(buf, sizeof(buf), "GEN %d/%d: rows 1 3 4 5", stylePager.page + 1, core::StylePager::pages(kStyles));
				c.setBlock(1, 0, buf);
				for (int col = 4; col < 8; col++) {
					const int st = newStyleAt(4, col - 4);
					c.setColumn(1, col, st < 0 ? "" : style(st).name);
				}
			}
			return;
		}
		// (2026-11-05) A scene held: encoders 1-2 are its chain, said here.
		int hs = sceneHeldNow();
		if (hs >= 0) {
			char t[16];
			for (int e = 0; e < push::kEncoders; e++) {
				c.setColumn(1, e, "");
				c.setColumn(2, e, "");
			}
			c.setColumn(1, 0, "Next");
			if (sceneChain.chained(hs))
				std::snprintf(t, sizeof(t), "%s", session::sceneTag(sceneChain.next(hs)));
			else
				std::snprintf(t, sizeof(t), "--");
			c.setColumn(2, 0, t);
			c.setColumn(1, 1, "Times");
			std::snprintf(t, sizeof(t), "x%d", sceneChain.times(hs));
			c.setColumn(2, 1, t);
			std::snprintf(t, sizeof(t), "%s HELD", session::sceneTag(hs));
			c.setColumn(1, 2, t);
			c.setColumn(2, 2, "chain");
			return;
		}
		if (paged()) {
			renderPage(c);
			condBottom(c);  // (lot 1512, verrous) the conditions of the held step's locks, on line 4
			return;
		}
		if (mode == ModeEdit) {
			renderStepEncoders(c);
			condBottom(c);
			return;
		}
		if (mode == ModeConsole) {
			for (int e = 0; e < 8; e++) {
				int id = shift && e < 3 ? kConsoleShift[e] : kConsole[e];
				static const char* kShiftNames[3] = {"Mel Oct", "Ctr Oct", "Bass Oct"};
				c.setColumn(1, e, shift && e < 3 ? kShiftNames[e] : kSpec[id].label);
				valueText(id, buf, sizeof(buf));
				c.setColumn(2, e, buf);
			}
			return;
		}
		for (int e = 0; e < 8; e++) {
			char name[24];
			liveColumn(e, name, sizeof(name), buf, sizeof(buf));
			c.setColumn(1, e, name);
			c.setColumn(2, e, buf);
		}
	}
	/// A tab: the eight controls on lines 2-3, a lock marked '*' while a step is held.
	void renderPage(core::Canvas& c) const {
		if (twinPage(devPage)) {
			renderTwinPage(c);
			return;
		}
		if (devPage == DP_CVIN) {
			mod.drawInPage(c, modTable());
			return;
		}
		if (devPage == DP_CVOUT) {
			mod.drawOutPage(c, modTable());
			return;
		}
		if (devPage == DP_STEP) {
			// (2026-11-04) PAS 3/3 STEP: the attributes of the step held, as in Clip.
			if (stepView() && heldStep >= 0)
				renderStepEncoders(c);
			else {
				for (int e = 0; e < push::kEncoders; e++) {
					c.setColumn(1, e, core::kAttrNames[e]);
					c.setColumn(2, e, "--");
				}
				c.setBlock(0, 2, "hold a step");
			}
			return;
		}
		const core::DevicePage& pg = kTabPages[devPage - 1];
		const Note* held = stepView() && heldStep >= 0 ? noteAt(heldStep) : nullptr;
		Knobs k(this);
		char buf[24];
		for (int e = 0; e < push::kEncoders; e++) {
			const core::DeviceControl& ctl = pg.control[e];
			if (ctl.param < 0) {
				c.setColumn(1, e, "");
				c.setColumn(2, e, "");
				continue;
			}
			bool locked = held && ctl.param < kParams && held->locks.has(ctl.param);
			std::snprintf(buf, sizeof(buf), "%s%s", locked ? ctl.name : core::deviceName(ctl, k), locked ? "*" : "");  // (familles)
			buf[push::kDisplayColumnWidth] = 0;
			c.setColumn(1, e, buf);
			if (locked) {
				float v = lockedOf(*held, ctl.param);
				struct One : core::DeviceParams {
					float v, lo, hi;
					float deviceMin(int) const override { return lo; }
					float deviceMax(int) const override { return hi; }
					float deviceGet(int) const override { return v; }
					void deviceSet(int, float) override {}
				} one;
				one.v = v;
				one.lo = kSpec[ctl.param].min;
				one.hi = kSpec[ctl.param].max;
				core::deviceValue(ctl, one, buf, push::kDisplayColumnWidth + 1);
				core::offsetColumn(buf, sizeof(buf), held->locks.get(ctl.param, 0.f));
			}
			// A cabled MOD jack moves it: its value as it plays, '~' in front.
			else if (ctl.param >= kParams || !moddedValue(ctl.param, buf, sizeof(buf)))
				core::deviceValue(ctl, k, buf, push::kDisplayColumnWidth + 1);
			// (LOT2211) Vib Rate in hertz, Glide in milliseconds (a percentage
			// of the travel said nothing); a modulated one keeps its '~'.
			if ((ctl.param == P_VIB_RATE || ctl.param == P_GLIDE || ctl.param == P_FLOW_BIAS) && buf[0] != '~') {
				float v = locked ? lockedOf(*held, ctl.param) : k.deviceGet(ctl.param);
				valueOf(ctl.param, v, buf, sizeof(buf));  // (corr surface) one formatter for NOTE and MOD
			}
			if (genPageId(ctl.param)) {  // (chant2)
				genPageText(ctl.param, buf, sizeof(buf));
				buf[push::kDisplayColumnWidth] = 0;
			}
			c.setColumn(2, e, buf);
		}
		if (devPage == DP_PAS && mod.learning < 0 && liveSet.learning < 0) {
			// (2026-11-12) PAS 1/3: what follows the scene that plays.
			char t[40];
			sceneChain.text(cur, false, t, sizeof(t));
			c.setBlock(0, 2, t);
			c.setBlock(0, 3, "scene+scene=chain");
		}
		if (devPage == DP_LINK) {
			// (2026-11-12) LINK: the target by name, then what is linked now.
			if (target < 0)
				std::snprintf(buf, sizeof(buf), "NEXTDOOR");
			else
				std::snprintf(buf, sizeof(buf), "%s%.7s", w.targetGone ? "?" : "", targetName[0] ? targetName : "?");
			c.setColumn(2, 1, buf);
			// (LOT2211) What is linked now on the first line (its encoders
			// 5-7 said it on LINK; they are Twin, MORPH, Rate on MACHINE now):
			// "plays CANOPEE" / "bass>RACINE Am7".
			if (mod.learning < 0 && liveSet.learning < 0) {
				int ms = -1;
				for (int s = 0; s < 2 && ms < 0; s++)
					if (w.sideVoices[s] > 0 && !(w.sideBass[s] && playedi(P_BASS_MODE) != 0))
						ms = s;
				char t[40];
				std::snprintf(t, sizeof(t), "plays %.8s", ms >= 0 && w.sideName[ms] ? w.sideName[ms] : "CV only");
				c.setBlock(0, 2, t);
				int bs = w.sideBass[0] && w.sideVoices[0] > 0 ? 0 : (w.sideBass[1] && w.sideVoices[1] > 0 ? 1 : -1);
				char chord[24];
				chordName(chord, sizeof(chord));
				chord[5] = 0;
				std::snprintf(t, sizeof(t), "bass>%.6s %s", bs >= 0 && playedi(P_BASS_MODE) != 0 && w.sideName[bs] ? w.sideName[bs] : "--",
				              chord[0] ? chord : "--");
				c.setBlock(0, 3, t);
			}
		}
	}
	void renderStepEncoders(core::Canvas& c) const {
		char buf[24];
		if (heldStep >= 0) {
			const Note* n = noteAt(heldStep);
			if (!n) {
				for (int e = 0; e < 8; e++) {
					c.setColumn(1, e, core::kAttrNames[e]);
					c.setColumn(2, e, "--");
				}
				return;
			}
			char nn[8];
			pitchName(notePitch(*n), nn, sizeof(nn));
			core::drawAttrs(c, attrsOf(*n), stepLimits(), nn, kCondNames);
			std::snprintf(buf, sizeof(buf), "%d st", n->len);
			c.setColumn(2, core::SA_LENGTH, buf);
			std::snprintf(buf, sizeof(buf), "%+d/24", micro24(*n));
			c.setColumn(2, core::SA_MICRO, buf);
			return;
		}
		for (int e = 0; e < 8; e++) {
			int st = noteStep(e);
			const Note* n = noteAt(st);
			std::snprintf(buf, sizeof(buf), "%d%s%s", st + 1, n && n->vel >= 127 ? "a" : "", n && n->slide ? "s" : "");
			c.setColumn(1, e, buf);
			if (st >= now().length)
				std::snprintf(buf, sizeof(buf), "..");
			else if (n)
				pitchName(notePitch(*n), buf, sizeof(buf));
			else if (now().covering(st) >= 0)
				std::snprintf(buf, sizeof(buf), "tie");
			else
				std::snprintf(buf, sizeof(buf), "--");
			c.setColumn(2, e, buf);
		}
	}
	/// A setting a cabled MOD jack moves: its value as it plays, '~' in front
	/// (core/ModIn.hpp). False = no jack moves it.
	bool moddedValue(int id, char* buf, size_t size) const {
		float v;
		if (!mod.modulated(modTable(), id, v))
			return false;
		char t[24];
		valueOf(id, v, t, sizeof(t));
		std::snprintf(buf, size, "~%s", t);
		if (size > static_cast<size_t>(push::kDisplayColumnWidth))
			buf[push::kDisplayColumnWidth] = 0;
		return true;
	}
	void valueText(int id, char* buf, size_t size) const {
		if (!moddedValue(id, buf, size))
			valueOf(id, p[id], buf, size);
	}
	/// Setting `id` at value `v`, as the display writes it.
	static void valueOf(int id, float v, char* buf, size_t size) {
		const ParamSpec& s = kSpec[id];
		int vi = static_cast<int>(std::lround(v));
		// (corr surface, B4) the NOTE page as the MOD page: Vib Rate in hertz, Glide in ms
		if (id == P_VIB_RATE) {
			core::fmtValue(core::FMT_HZ, v, buf, size);
			return;
		}
		if (id == P_GLIDE) {
			if (v < 0.0005f)
				std::snprintf(buf, size, "off");
			else
				core::fmtValue(core::FMT_S, v, buf, size);
			return;
		}
		if (id == P_FLOW_BIAS) {  // (chant2) both ways of the middle
			std::snprintf(buf, size, "%+d%%", static_cast<int>(std::lround(v * 100.f)));
			return;
		}
		if (id == P_FLOW_STEPS) {
			std::snprintf(buf, size, "%d", vi);
			return;
		}
		if (s.kind == core::DEV_PERCENT)
			std::snprintf(buf, size, "%d%%", static_cast<int>(std::lround((v - s.min) / (s.max - s.min) * 100.f)));
		else if (s.kind == core::DEV_NUMBER)
			std::snprintf(buf, size, "%+d", vi);
		else if (s.kind == core::DEV_SWITCH) {
			if (!core::deviceStepName(s.steps, vi - static_cast<int>(s.min), buf, size))
				std::snprintf(buf, size, "%d", vi);
		}
		else  // (corr surface, B4 / T9) a percent of the travel (was "0.06")
			core::fmtValue(core::FMT_PCT, s.max > s.min ? (v - s.min) / (s.max - s.min) : 0.f, buf, size);
	}
	/// The keyboard on the `rows` bottom rows, lit by the harmony guide.
	void keyboardPads(core::Canvas& c, int rows) const {
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < 8; col++)
				c.setPad(row, col, keyColor(row, col));
	}
	PushColor keyColor(int row, int col) const {
		int pt = padPitch(row, col);
		for (int i = 0; i < nHeld; i++)
			if (held[i].row == row && held[i].col == col)
				return kNow;
		if ((mel.gate || mel.want) && pt == melPitch)
			return kNow;
		if ((ctr.gate || ctr.want) && pt == ctrPitch)
			return kCounterHue;
		return guideColor(role(w.key, w.harm, pt));
	}
	/// The look of step `st` of the phrase edited (core::stepColor).
	core::StepLook stepLook(int st) const {
		const Phrase& ph = now();
		core::StepLook l;
		l.inLength = st < ph.length;
		const Note* n = noteAt(st);
		l.note = n != nullptr;
		if (n) {
			l.vel = n->vel;
			l.accent = n->vel >= 127;
			l.locked = n->locks.count() > 0;
			l.unsure = n->prob < 100 || n->cond != C_ALWAYS || n->locks.anyCond();  // (lot 1512, verrous) a lock's condition pulses too
		}
		else {
			int i = ph.covering(st);
			l.legato = i >= 0;
		}
		l.playhead = (playOn && playStep == st && w.running) || st == heldStep || (spanOn() && st == spanEnd);
		l.beat = ph.onBeat(st);  // (lot 0812, A14)
		return l;
	}
	void renderSteps(core::Canvas& c) const {
		for (int i = 0; i < core::kStepsPerPage; i++) {
			int st = core::kStepsPerPage * page + i;
			push::PadState ps = core::stepColor(stepLook(st), kStepHue);
			if (st == cursor && ps.color == PushColor::Off && st < now().length)
				ps.color = PushColor::Grey;
			c.setPad(core::stepRow(st), core::stepCol(st), ps.color, ps.anim, ps.color2);
		}
		keyboardPads(c, push::kPadRows - core::kStepRows);
	}
	void renderConsole(core::Canvas& c) const {
		static const int kLevel[3] = {P_MEL_LEVEL, P_COUNTER_MIX, P_BASS_LEVEL};
		bool live[3] = {mel.gate, ctr.gate && counterLive(), bass.gate};
		for (int part = 0; part < 3; part++) {
			c.setPad(0, part, (mute >> part) & 1u ? PushColor::Red : PushColor::RedDark);
			c.setPad(1, part, (solo >> part) & 1u ? PushColor::Sky : PushColor::SkyDark);
			int lvl = static_cast<int>(std::lround(p[kLevel[part]] * 6.f));
			bool on = partOn(part) && (part != 2 || pi(P_BASS_MODE) != 0) && (part != 1 || counterLive());
			for (int r = 2; r < 8; r++) {
				bool lit = r - 1 <= lvl;
				PushColor hue = kPartHue[part];
				c.setPad(r, part, !lit ? PushColor::Off : !on ? PushColor::DarkGrey : live[part] && r - 1 == lvl ? kNow : r - 1 == lvl ? hue : push::dim(hue));
			}
		}
	}
	void renderStyle(core::Canvas& c) const {
		for (int col = 0; col < 8; col++) {
			// (lot2012 chant3) row 8: CONTINUE and KEEP (row 5 pads 1-2 before), as row 5 lights them
			c.setPad(7, col, col == 0 ? (pending.on && pending.what == TContinue ? PushColor::Green : PushColor::GreenDark)
			                 : col == 1 ? (proposing ? PushColor::Green : PushColor::DarkGrey) : PushColor::Off);
			const int ps = session::buttonPattern(col);  // (corr3) the page of scenes shown, as the pad acts
			c.setPad(6, col, (chain >> ps) & 1 ? kTonic : slot[ps].has() ? PushColor::SkyDark : PushColor::Off);
			PushColor ctrPad;
			if (col < CtrModes)
				ctrPad = col == counterMode() ? kCounterHue : PushColor::PinkDark;
			else if (col == 6)
				ctrPad = pi(P_COUNTER_TO_SYNTH) ? kCounterHue : PushColor::PinkDark;
			else
				ctrPad = pi(P_COUNTER_OCT) != 0 ? kCounterHue : PushColor::PinkDim;
			c.setPad(5, col, ctrPad);
			bool on = (col == 0 && pending.on && pending.what == TContinue) || (col == 1 && proposing) || (col == 4 && counterLive())
			          || (col == 5 && pi(P_FIT) != 0) || (col == 6 && pi(P_PRESS_TO) != 0);
			bool off = (col == 1 || col == 2) && !proposing;
			c.setPad(4, col, off ? PushColor::DarkGrey : on ? PushColor::Green : PushColor::GreenDark);
		}
		for (int row = 0; row < 8; row++)  // (lot2012 schant) + STYLE's map (styleViewAt): SWING on row 8 pad 3
			for (int col = 0; col < 8; col++) {
				const int st = styleViewAt(row, col);
				if (st >= 0)
					c.setPad(row, col, stylePadColor(st));
			}
		for (int col = 0; col < 8; col++) {  // (lot2012 chant3) row 2: the kind of MUTATE New does (Mut Kind) white
			const int k = col < MutKinds ? (mutRowAll ? kMutPadsAll[col] : kMutPads[col]) : -1;
			c.setPad(1, col, k < 0 ? PushColor::Off : k == mutKind ? PushColor::White : PushColor::Orange);
		}
	}
	/// (lot2012 chant3) The styles on rows 1, 3, 4, 5 from page `page` (styleGridAt), each in its
	/// family's colour, the current one white; a pad with no style is left as drawn.
	void renderStyleGrid(core::Canvas& c, int page) const {
		for (int row = 0; row <= 4; row++)
			for (int col = 0; col < 8; col++) {
				const int st = styleGridAt(row, col, page);
				if (st >= 0)
					c.setPad(row, col, stylePadColor(st));
			}
	}

	/// The names of the buttons (Select / Shift held: core/Guide.hpp), counted
	/// from the bottom (row 1 = the bottom row of pads).
	void legend(core::Legend& l, bool shiftLayer) const {
		char name[9];
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			std::snprintf(name, sizeof(name), "SCENE %s", session::sceneTag(s));
			const char* v = s == queued ? "next" : s == playing() ? "plays" : slot[s].has() ? "used" : "empty";
			if (repeat)
				l.setScene(b, core::kRepeatRateNames[b], b == rollRate ? "roll" : "");
			else if (sceneChain.chained(s))  // (2026-11-04) where it chains: "plays>B2"
				l.setSceneF(b, name, "%s>%s", v, session::sceneTag(sceneChain.next(s)));
			else
				l.setScene(b, name, v);
		}
		if (shiftLayer) {
			if (((mode != ModeEdit && mode != ModeConsole) || (mode == ModeEdit && spanOn())) && !paged())
				l.setLower(2, "SEQ -", "down");  // (fix4) not in Track: its row is the parts
			else if (mode == ModeConsole && !paged())
				for (int i = 0; i < 3; i++)
					l.setLower(i, kPartNames[i], "mute");
			l.setHint("SHIFT + pad = ornament (%s)  + strip = bend  + scene = now", kOrnamentNames[1 + pi(P_ORNAMENT)]);
			l.setHint2("SHIFT + Undo = redo  + New = GEN (+ pad row 1 style, row 2 kind)");
			return;
		}
		if (paged()) {
			core::TabSet ts = tabsNow();
			for (int t = 0; t < core::TAB_COUNT; t++)
				l.setLower(t, ts.active(t) ? (t == core::TAB_PLUS ? "+STYLE" : core::kTabNames[t]) : "");
			if (twinPage(devPage) && twinOn())
				l.setHint("%s's controls: turn = its knob  step held + encoder = a lock", w.twin->machine);
			else if (styleView())
				l.setHint("rows 1 3 4 5 the 26 styles  row 2 mut kind  row 5 AGAIN GEN..  row 6 counter  row 7 chain  row 8 CONT KEEP SWING..ORIENT");
			else if (devPage == DP_CVIN)
				l.setHint("%s", core::kModInHint);
			else if (devPage == DP_CVOUT)
				l.setHint("%s", core::kCvOutHint);
			else if (devPage == DP_GEN)  // (chant2)
				l.setHint("GEN: set, then Shift + New  5 %% a detent (Shift 1 %%)  8 FREEDOM  Device = KEEP");
			else if (devPage == DP_KEEP)
				l.setHint("KEEP: what stays through GEN and MUTATE  8 History: turn = the GENs of before");
			else if (devPage == DP_FLOW)
				l.setHint("FLOW: Lock 0 = always new, 100 = frozen  Shift + New = a new loop  Shift + Rec = KEEP IT");
			else if (devPage == DP_CLIP)
				l.setHint("CLIP: PAGE LEN REST TIE (step rec)  keyboard: OCT Layout Rows");
			else if (devPage == DP_STEP)
				l.setHint("STEP: hold a step + enc = NOTE VEL LENGTH PROB COND MICRO..");
			else
				l.setHint("Device = next page  step held + encoder = its lock (Delete = off)");
		}
		else if (mode == ModeEdit) {
			if (spanOn())
				for (int i = 0; i < 8; i++)
					l.setLower(i, kTransformNames[i], "span");
			else {  // (2026-11-04) the tabs
				core::TabSet ts = tabsNow();
				for (int t = 0; t < core::TAB_COUNT; t++)
					l.setLower(t, ts.active(t) ? (t == core::TAB_PLUS ? "+STYLE" : core::kTabNames[t]) : "");
			}
			l.setHint("%s", spanOn() ? "STEPS held: the row = the transforms on their notes (Undo = back)" : "steps 8-5 keys 4-1  step+key = pitch  +step = tie  +Shift+step=span");
		}
		else if (mode == ModeConsole) {  // (fix4) Track's row: the three parts
			for (int i = 0; i < 3; i++)
				l.setLower(i, kPartNames[i], (mute >> i) & 1u ? "muted" : (solo >> i) & 1u ? "solo" : "");
			l.setHint("col 1 melody 2 counter 3 bass: row 1 mute, row 2 solo, 3-8 level");
		}
		else {
			for (int i = 0; i < 8; i++)
				l.setLower(i, kTransformNames[i], lastTransform == i ? "last" : "");
			l.setHint("strip = ENERGY  Repeat = roll  Clip = steps  Track = parts");
		}
		l.setHint2("Double held + scene button = RATE (now %s)", core::kRateNames[core::clampRate(rateClock.rate)]);
	}

	/// What the panel shows.
	void view(View& v) const {
		v.ph = now();
		v.slot = cur;
		v.playStep = playStep;
		v.mode = mode;
		v.playing = playing() >= 0;
		for (int s = 0; s < kMaxSteps; s++)
			v.ctrDegree[s] = counterLive() ? ctrDegreeAt[s] : -128;
		v.chordMask = w.harm.hasChord() ? w.harm.f.mask : 0;
		v.rootPc = w.harm.rootPc(w.key);
		v.keyRoot = w.key.root;
		uint16_t sm = 0;
		for (int i = 0; i < w.key.scale->size; i++)
			sm = static_cast<uint16_t>(sm | (1u << theory::floorMod(w.key.root + w.key.scale->semis[i], 12)));
		v.scaleMask = sm;
		chordName(v.chord, sizeof(v.chord));
		std::snprintf(v.last, sizeof(v.last), "%s", lastTransform >= 0 ? kTransformNames[lastTransform] : "");
		v.used = usedMask();
		v.chain = chain;
		v.queued = queued;
		v.energy = energy();
		v.melPitch = mel.gate ? melPitch : -1000;
		v.ctrPitch = ctr.gate ? ctrPitch : -1000;
		// The sequencer of the panel.
		v.page = page;
		v.cursor = cursor;
		v.heldStep = stepView() ? heldStep : -1;
		v.gridIndex = gridIndex;
		v.octaveShift = octaveShift;
		v.follow = follow;
		v.running = w.running;
		v.proposing = proposing;
		v.stepRec = stepRec;
		v.chromatic = pi(P_LAYOUT) == 1;
		v.pending = pending.on ? pending.what : -1;
		v.pen = pen;
		v.penPitch = notePitch(pen);
		for (int i = 0; i < v.ph.count; i++)
			v.notePitch[i] = notePitch(v.ph.n[i]);
		v.key = w.key;
		v.transpose = playedi(P_TRANSPOSE);
		v.octave = octave();
		v.recQuant = recQuant;
		std::memcpy(v.names, slotName, sizeof(v.names));
#ifdef PUSHRACK_APP
		v.heard = appHeard;
		v.heardFrom = w.key.pitch(playedi(P_TRANSPOSE)) + 12 * octave();
		v.flowSteps = flows() ? playedi(P_FLOW_STEPS) : 0;
#endif
	}

	// --- the patch -------------------------------------------------------------------------------
	// One line of text: "chant2 C<cur> O<on> H<chain> S<seed> M<mode> Q<grid>,<recq>",
	// " R<rate0>,...,<rate7>", " U<mute>,<solo>", then a group per phrase,
	// " P<slot>,<length>,<div>,<offset>:" and 22 hexadecimal digits per note
	// (chant1: 18), " K<slot>,<note>:key=v key=v;" the locks of a note,
	// " Z<slot>:key=v ...;" the settings of a scene, " N<slot>:<name>;" its name.
	// Not for the audio thread.
	void save(std::string& out) const {
		char buf[96];
		std::snprintf(buf, sizeof(buf), "chant2 C%d O%d H%d S%u M%d Q%d,%d", cur, playOn ? 1 : 0, static_cast<int>(chain), static_cast<unsigned>(seed), mode, gridIndex,
		              recQuant ? 1 : 0);
		out = buf;
		// The RATE each phrase was stored with: " R<r0>,...,<r7>" (-1 = none).
		out += " R";
		const int saved = savedScenes();  // (patterns32) the eight of before, more only as far as one holds something
		for (int s = 0; s < saved; s++) {
			std::snprintf(buf, sizeof(buf), "%s%d", s ? "," : "", slotRate[s]);
			out += buf;
		}
		std::snprintf(buf, sizeof(buf), " U%d,%d", mute, solo);
		out += buf;
		auto keyOf = [](int id) { return lockKey(id); };  // CHANT's settings, the synth's controls (2026-11-03)
		for (int s = 0; s < saved; s++) {
			const Phrase& ph = slot[s];
			std::snprintf(buf, sizeof(buf), " P%d,", s);
			out += buf;
			phraseText(ph, out);
			for (int i = 0; i < ph.count; i++) {
				const Locks& l = ph.n[i].locks;
				if (l.count() == 0)
					continue;
				std::snprintf(buf, sizeof(buf), " K%d,%d:", s, i);
				out += buf;
				int ids[Locks::kMax];
				for (int k = 0; k < Locks::kMax; k++)
					ids[k] = l.id[k];
				core::writeLocks(out, ids, l.value, Locks::kMax, keyOf);
				writeLockConds(out, l);  // (lot 1512, verrous)
				out += ";";
			}
			if (sceneHas[s]) {
				std::snprintf(buf, sizeof(buf), " Z%d:", s);
				out += buf;
				int ids[kParams];
				float norm[kParams];
				for (int k = 0; k < kParams; k++) {
					ids[k] = unwritten(k, sceneP[s][k]) ? -1 : k;  // (lot 0612) ANSWER's at their defaults: not written
					norm[k] = sceneP[s][k];  // the value itself (not 0..1): a scene is the settings
				}
				core::writeLocks(out, ids, norm, kParams, keyOf);
				out += ";";
			}
			if (slotName[s][0]) {
				std::snprintf(buf, sizeof(buf), " N%d:%s;", s, slotName[s]);
				out += buf;
			}
			// (2026-11-03) The anchor of MUTATE: " A<slot>,<mark>,<phrase>", its
			// locks " J<slot>,<note>:key=v;" (absent = none: the next MUTATE takes it).
			if (anchorHas[s]) {
				const Phrase& an = anchor[s];
				std::snprintf(buf, sizeof(buf), " A%d,%u,", s, static_cast<unsigned>(anchorMark[s]));
				out += buf;
				phraseText(an, out);
				for (int i = 0; i < an.count; i++) {
					const Locks& l = an.n[i].locks;
					if (l.count() == 0)
						continue;
					std::snprintf(buf, sizeof(buf), " J%d,%d:", s, i);
					out += buf;
					int ids[Locks::kMax];
					for (int k = 0; k < Locks::kMax; k++)
						ids[k] = l.id[k];
					core::writeLocks(out, ids, l.value, Locks::kMax, keyOf);
					writeLockConds(out, l);  // (lot 1512, verrous)
					out += ";";
				}
			}
		}
		// (2026-11-05) The scenes as stored by hand (Select + scene). A copy
		// that is the scene itself is not written (a patch saved before loads
		// and saves to the same text): " V<mask>" names the scenes that hold
		// something and have no copy, then each copy that differs:
		// " B<s>,<phrase>", its locks " L<s>,<note>:key=v;", its settings
		// " Y<s>:key=v;", its RATE and name " W<s>,<rate>:<name>;".
		unsigned none = 0;
		for (int s = 0; s < kSlots; s++)
			if (!handHas[s] && (slot[s].has() || sceneHas[s]))
				none |= 1u << s;
		if (none) {
			std::snprintf(buf, sizeof(buf), " V%u", none);
			out += buf;
		}
		for (int s = 0; s < kSlots; s++) {
			if (!handHas[s] || handIsScene(s))
				continue;
			const Phrase& hp = handSlot[s];
			std::snprintf(buf, sizeof(buf), " B%d,", s);
			out += buf;
			phraseText(hp, out);
			for (int i = 0; i < hp.count; i++) {
				const Locks& l = hp.n[i].locks;
				if (l.count() == 0)
					continue;
				std::snprintf(buf, sizeof(buf), " L%d,%d:", s, i);
				out += buf;
				int ids[Locks::kMax];
				for (int k = 0; k < Locks::kMax; k++)
					ids[k] = l.id[k];
				core::writeLocks(out, ids, l.value, Locks::kMax, keyOf);
				writeLockConds(out, l);  // (lot 1512, verrous)
				out += ";";
			}
			std::snprintf(buf, sizeof(buf), " Y%d:", s);
			out += buf;
			int ids[kParams];
			float vals[kParams];
			for (int k = 0; k < kParams; k++) {
				ids[k] = unwritten(k, handP[s][k]) ? -1 : k;  // (lot 0612)
				vals[k] = handP[s][k];
			}
			core::writeLocks(out, ids, vals, kParams, keyOf);
			out += ";";
			std::snprintf(buf, sizeof(buf), " W%d,%d:%s;", s, handRate[s], handName[s]);
			out += buf;
		}
	}
	bool load(const char* text) {
		int version = 0;
		if (text && std::strncmp(text, "chant1 ", 7) == 0)
			version = 1;
		else if (text && std::strncmp(text, "chant2 ", 7) == 0)
			version = 2;
		if (!version)
			return false;
		int c = 0, o = 1, h = 0, m = 0, g = 4, q = 0;
		unsigned sd = 1;
		if (std::sscanf(text + 7, "C%d O%d H%d S%u M%d Q%d,%d", &c, &o, &h, &sd, &m, &g, &q) != 7)
			return false;
		for (int s = 0; s < kSlots; s++) {
			slot[s] = Phrase();
			sceneHas[s] = false;  // a patch from before: the scenes are their notes only
			slotName[s][0] = 0;
			anchorHas[s] = false;  // a patch from before the anchors: taken at the first MUTATE
			handHas[s] = false;
		}
		pending.on = false;  // (corr 2212) what waited or morphed was the patch's of before
		gw.on = false;
		queued = -1;
		morphing = false;
		unsigned handNone = 0;  // (2026-11-05) " V<mask>": scenes with no copy stored by hand
		bool handRead[kSlots] = {};
		cur = c >= 0 && c < kSlots ? c : 0;
		playOn = o != 0;
		chain = static_cast<uint32_t>(h);  // (patterns32) 32 bits (an old patch: 8)
		seed = sd ? sd : 1u;
		mode = m >= 0 && m <= 2 ? static_cast<Mode>(m) : ModePlay;
		gridIndex = g & 7;
		recQuant = q != 0;
		mute = solo = 0;
		for (int8_t& r : slotRate)
			r = -1;  // a patch from before RATE: no phrase changes it
		for (const char* pp = std::strchr(text, ' '); pp; pp = std::strchr(pp, ' ')) {
			pp++;
			if (*pp == 'R' && (pp[1] == '-' || (pp[1] >= '0' && pp[1] <= '9'))) {
				const char* d = pp + 1;
				for (int s = 0; s < kSlots && *d && *d != ' '; s++) {
					const char* at = d;
					long r = std::strtol(d, const_cast<char**>(&d), 10);
					if (d == at)
						break;
					slotRate[s] = static_cast<int8_t>(r < -1 ? -1 : (r >= core::kRates ? core::kRates - 1 : r));
					if (*d == ',')
						d++;
				}
				continue;
			}
			if (*pp == 'D' || *pp == 'E') {  // (lot2012 chant, A) the Density a phrase was written at:
				continue;  // (lot2012 chant2) read past and ignored, the live Density's neutral is 50 % always
			}
			if (*pp == 'U') {
				int mu = 0, so = 0;
				if (std::sscanf(pp, "U%d,%d", &mu, &so) == 2) {
					mute = static_cast<uint8_t>(mu & 7);
					solo = static_cast<uint8_t>(so & 7);
				}
				continue;
			}
			if (*pp == 'K') {
				int s = 0, i = 0, used = 0;
				if (std::sscanf(pp, "K%d,%d:%n", &s, &i, &used) == 2 && used > 0 && s >= 0 && s < kSlots && i >= 0 && i < slot[s].count) {
					Locks& l = slot[s].n[i].locks;
					l.clear();
					readNoteLocks(pp + used, l);  // (lot 1512, verrous) the conditions too
				}
				continue;
			}
			if (*pp == 'Z') {
				int s = 0, used = 0;
				if (std::sscanf(pp, "Z%d:%n", &s, &used) == 1 && used > 0 && s >= 0 && s < kSlots) {
					for (int k = 0; k < kParams; k++)
						sceneP[s][k] = kSpec[k].def;
					core::readLocks(pp + used, [](const char* k) { return paramOfKey(k); }, [&](int id, float v) {
						sceneP[s][id] = v < kSpec[id].min ? kSpec[id].min : (v > kSpec[id].max ? kSpec[id].max : v);
					});
					sceneHas[s] = true;
				}
				continue;
			}
			if (*pp == 'A') {
				int s = 0, used = 0;
				unsigned mk = 0;
				if (std::sscanf(pp, "A%d,%u,%n", &s, &mk, &used) == 2 && used > 0 && s >= 0 && s < kSlots && readPhrase(pp + used, anchor[s])) {
					anchorHas[s] = true;
					anchorMark[s] = mk;
				}
				continue;
			}
			if (*pp == 'J') {
				int s = 0, i = 0, used = 0;
				if (std::sscanf(pp, "J%d,%d:%n", &s, &i, &used) == 2 && used > 0 && s >= 0 && s < kSlots && i >= 0 && i < anchor[s].count) {
					Locks& l = anchor[s].n[i].locks;
					l.clear();
					readNoteLocks(pp + used, l);  // (lot 1512, verrous) the conditions too
				}
				continue;
			}
			// (2026-11-05) The scenes as stored by hand.
			if (pp[0] == 'V') {
				unsigned mk = 0;
				int used = 0;
				if (std::sscanf(pp, "V%u%n", &mk, &used) == 1 && (pp[used] == ' ' || pp[used] == 0))
					handNone = mk;  // (corr3) the 32 scenes (a patch of before wrote eight bits)
				continue;
			}
			if (*pp == 'B') {
				int s = 0, used = 0;
				if (std::sscanf(pp, "B%d,%n", &s, &used) == 1 && used > 0 && s >= 0 && s < kSlots && readPhrase(pp + used, handSlot[s])) {
					handHas[s] = true;
					handRead[s] = true;
					for (int k = 0; k < kParams; k++)
						handP[s][k] = kSpec[k].def;
					handRate[s] = -1;
					handName[s][0] = 0;
				}
				continue;
			}
			if (*pp == 'L') {
				int s = 0, i = 0, used = 0;
				if (std::sscanf(pp, "L%d,%d:%n", &s, &i, &used) == 2 && used > 0 && s >= 0 && s < kSlots && i >= 0 && i < handSlot[s].count) {
					Locks& l = handSlot[s].n[i].locks;
					l.clear();
					readNoteLocks(pp + used, l);  // (lot 1512, verrous) the conditions too
				}
				continue;
			}
			if (*pp == 'Y') {
				int s = 0, used = 0;
				if (std::sscanf(pp, "Y%d:%n", &s, &used) == 1 && used > 0 && s >= 0 && s < kSlots && handHas[s])
					core::readLocks(pp + used, [](const char* k) { return paramOfKey(k); }, [&](int id, float v) {
						if (id >= 0 && id < kParams)
							handP[s][id] = v < kSpec[id].min ? kSpec[id].min : (v > kSpec[id].max ? kSpec[id].max : v);
					});
				continue;
			}
			if (*pp == 'W') {
				int s = 0, r = -1, used = 0;
				if (std::sscanf(pp, "W%d,%d:%n", &s, &r, &used) == 2 && used > 0 && s >= 0 && s < kSlots && handHas[s]) {
					handRate[s] = static_cast<int8_t>(r < -1 ? -1 : (r >= core::kRates ? core::kRates - 1 : r));
					const char* nm = pp + used;
					size_t n = 0;
					while (nm[n] && nm[n] != ';' && n + 1 < sizeof(handName[s])) {
						handName[s][n] = nm[n];
						n++;
					}
					handName[s][n] = 0;
					pp = nm + std::strcspn(nm, ";");  // a name has spaces: "GOA RIFF" is no list of rates
				}
				continue;
			}
			if (*pp == 'N') {
				int s = 0, used = 0;
				if (std::sscanf(pp, "N%d:%n", &s, &used) == 1 && used > 0 && s >= 0 && s < kSlots) {
					const char* nm = pp + used;
					size_t n = 0;
					while (nm[n] && nm[n] != ';' && n + 1 < sizeof(slotName[s])) {
						slotName[s][n] = nm[n];
						n++;
					}
					slotName[s][n] = 0;
					pp = nm + std::strcspn(nm, ";");
				}
				continue;
			}
			if (*pp != 'P')
				continue;
			int s = 0, used = 0;
			if (std::sscanf(pp, "P%d,%n", &s, &used) != 1 || used == 0 || s < 0 || s >= kSlots)
				continue;
			readPhrase(pp + used, slot[s], version == 1 ? kNoteBytesV1 : kNoteBytes);
		}
		// (2026-11-05) A scene that holds something is its own copy stored by
		// hand, unless the text gave another or said it has none (a patch from
		// before: each scene as it was saved).
		for (int s = 0; s < kSlots; s++)
			if (!handRead[s] && !((handNone >> s) & 1u) && (slot[s].has() || sceneHas[s]))
				storeHand(s);
		pending.on = proposing = false;
		anchorWas.on = false;  // (lot2012 retour) the anchor kept for what waited was the old patch's
		reloadKept = false;
		fillMade = false;
		undo.clear();
		rec = Rec();
		return true;
	}
};

}  // namespace chant
