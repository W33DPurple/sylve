#pragma once
// ROSÉE — eight living West Coast voices, seen and played on the Push pads.
// Pure C++17, no Rack header: tests/test_rosee.cpp drives it with the host
// compiler; src/instruments/Rosee.cpp is the Rack module around it.
//
//   Sculptor.hpp  the sound of a voice (the 259, the 292, the 281, Plonk, and
//                 the drop, noise and grains written here)
//   Brains.hpp    Steps, Uncertainty, Rain, Fireflies
//   Space.hpp     the echo (Mimeophon) and the reverb (Lexicon 224)
//   Climates.hpp  the sound starting points and the eight factory climates
//   Params.hpp    the table of the controls (the Rack params of the module)
//
// The Push: the unified charter of the machines (25/10/2026), the same
// gestures as RACINE, the pilot. ROSÉE is a machine of eight voices:
//   Note   PLAY   pads: column = voice, its brain alive on it; tap = strike now
//                 (row = pitch, hit = velocity); pressure = expression, where
//                 MOD sends it (BUSY = the brain plays more, as always; or the
//                 timbre, the decay, the body, the drop, a send; or nothing);
//                 Shift + pad = the voice frozen on its last bar, until Shift +
//                 pad again (pedal 1: every voice while the foot is down).
//   Clip   STEPS  the grammar of every machine (core/StepGrammar.hpp) on the
//                 Steps brain of the voice selected: rows 8-5 = its 32 stages
//                 (row 8 = stages 1-8), rows 4-1 = a keyboard in the mood
//                 (Keys' layout). Row above the pads, no stage held: PAGE < >
//                 (dark: one page), LEN -, LEN +, REST, TIE, OCT -, OCT +; a
//                 stage held: PROB < >, RATCH < > (COND, EARLY, LATE dark: ROSEE
//                 has none). Tap an empty stage = a note (the pen, at the pad's
//                 velocity), a short tap on a note = erased, Shift + stage =
//                 vel. 40 / 100, Accent with a stage held = its accent, Fixed
//                 Length + stage = the last one, Duplicate + stage + stage =
//                 copied, a stage held + a stage further = tied up to there,
//                 Delete + stage = cleared. Encoders, no stage held: the notes of
//                 the eight stages of the cursor's row (Shift = an octave); a
//                 stage held: NOTE VEL LENGTH (its units) PROB COND(--) MICRO(--)
//                 RATCH SLIDE (the pitch moves, no new strike). Device + a stage
//                 held + an encoder = a lock of that control on the stage (eight
//                 a stage; Delete too = off). Record, clock stopped = STEP REC.
//                 A voice that plays Rain, Uncertainty or Fireflies: the display
//                 says so, the first edit makes it Steps, Record catches what
//                 it played in the last bar into its stages.
//   Track  MIX    eight columns = the voices: row 1 mute, row 2 solo, rows 3-8
//                 the level (a fader); encoders = the levels, Shift = the pans.
//   Device SOUND  the eight tabs (core/Tabs.hpp) of the voice selected: SOURCE
//                 (1/4 the brain and its controls, 2/4 the oscillator, 3/4 the
//                 body, 4/4 the air), FILTRE (the low pass gate), AMPLI, FX (the
//                 sends and the duck, the echo, the reverb), MOD (pressure,
//                 velocity, day and night), PAS (the Steps of the voice), MACHINE
//                 (master, MORPH, ENERGY, RATE, Grid of all, Catch, Link), + =
//                 CLIMAT (the climates, the sounds, the brain on the pads).
//   row above the pads (Note, Track): the voice selected (the encoders and the
//                 tabs follow); Shift + = mute; Mute / Solo held + = mute / solo;
//                 Delete + = its sequence cleared; Duplicate + = the selected
//                 voice copied there. In / Out = the voice before / after.
//   encoders (Note) the voice's eight main controls; Shift + encoders = one
//                 control across the eight voices (the last one touched).
//   scene buttons  the eight climates (the whole state of the machine): tap =
//                 on the next bar, then a glide of MORPH bars; Shift + = now;
//                 hold = store (an empty scene or the one that plays, never
//                 over another filled one: core/SceneHold.hpp); Delete + =
//                 cleared; Duplicate + = the playing
//                 climate copied there; Record held + = catch 1..32 bars;
//                 Repeat held + = the rate of the roll. Undo takes a recall back.
//   touch strip    ENERGY = the weather: dew, drizzle, rain, downpour, storm.
//   Record         Catch: the last bars of everything, looped on the bars;
//                 again = release; Shift + = the caught bar written into each
//                 voice's Steps; Delete + = forget it.
//   User           the climate as it plays, into the bank (Browse > User).
//   Undo           sixteen levels (a climate recalled, a stage, a gesture of an
//                 encoder...), Shift + Undo = redo.
//   Links          Link (MACHINE): one voice or all eight to the synth next
//                 door, no cable (core/NoteLink.hpp: velocity, pressure, a tie
//                 kept). The TRIG jack (channel n = voice n) strikes a voice,
//                 the ENERGY jack adds to the weather; Duck (FX) reads FORET's
//                 kick on the side-chain bus.
//   Jacks MOD 1-4  (core/ModIn.hpp, the same on the seven machines) a CV added
//                 to the control chosen, without moving it: any control of the
//                 tabs, of a voice ("3:DECAY") or of the voice chosen ("*:DECAY",
//                 it follows the selection), or of the machine; each with its
//                 amount knob (-100 ... +100 %, +5 V at 100 % = the whole travel).
//                 CV OUT 1-2: ENERGY (the weather), MORPH (a climate gliding,
//                 0 V at rest), the GATE, PITCH, VEL and DENSITY of the voice
//                 chosen, DAY, or any control as it plays. Device > MOD has
//                 three sub-pages: 1/3 the pressure and the day (as before), 2/3
//                 CV IN (encoders 1-4 the targets, 5-8 the amounts), 3/3 CV OUT
//                 (encoders 1-2 the sources, 3-4 their volts); on both the pads
//                 of row 8 are LEARN (lit = cabled, blinking = learning): tap,
//                 then turn any control in any tab (its value does not move);
//                 again = off; Delete + pad = cleared. A modulated control shows
//                 its value as it plays with '~', the header says MOD. Saved
//                 with the patch ("modIn", "cvOut"), not in the climates nor in
//                 the bank; Undo takes a change of target back.
//   RATE           (core/Rate.hpp) ROSEE's own time against Core's: Double
//                 held + scene button, or MACHINE next to MORPH. The brains,
//                 their 1/16 lines and the roll follow it; a climate still
//                 arrives on Core's bar and keeps the RATE it was stored with.
// THE LIVE BATCH (2026-11-05, src/core/README_charte.md "Live rules"):
//   - a new ROSEE (and Initialize) is EMPTY: its eight scenes empty, its brains
//     silent, the display "EMPTY  Browse=CLIMATE"; Browse brings a factory
//     climate into its scene and plays it. A patch saved before loads as it
//     played (the factory climates it did not store are still slot[]).
//   - a tap on the climate that plays = nothing but the display ("S1 PLAYING
//     Shift=restart"; a climate waiting is called off); Shift + tap on it =
//     from its start (the brains' first stage, the chain counted again).
//   - AUTO STORE (MACHINE encoder 8, on for a new ROSEE, off for a patch of
//     before): a climate left keeps what it played (not while silent, nor
//     halfway in a glide). Select + scene = the climate as stored BY HAND (a
//     hold, Duplicate + it, a factory climate of Browse), one entry of Undo.
//   - a scene held + encoder 1 / 2 = its Next / Times (bars), on lines 2-3.
//   - Shift + Accent held = FILL (the weather and the density of every voice
//     up while held); the rack FILL (onRackFill) the same.
//   - a voice button held (Note, Track) + scene 1-4 = its brain (Steps,
//     Uncertainty, Rain, Fireflies; the scene buttons show them meanwhile).
//   - Clip on a voice of another brain: the first stage tapped asks ("RAIN >
//     STEPS? tap again"), the second makes it Steps.
//   - Note's encoder 7 is Echo (Grid is in PAS and + CLIMAT).
//   - Browse: after the factory climates, from a page of their own, Plonk's
//     presets (racine/plonk/Presets.hpp) as the BODY of the voice selected.
// THE INSERT (core/Insert.hpp, 2026-10-25): one effect of the house on the
// sound of the machine. Device > FX 4/5 INSERT (encoder 1 = the effect, 2 =
// MIX, 3 = POSITION, 4-8 = its main settings) and 5/5 INSERT 2 (all of them);
// Add Effect opens INSERT when an effect is chosen. PRE (the default): on the
// dry voices (5 V for 1 of the machine's units); the echo and the reverb take
// the voices as they are, in parallel. POST: at the output. Each climate
// keeps its insert (it comes half way through the glide), the bank too; the
// voice outputs stay dry. None = the sound of before, sample for sample.
// SEPARATE OUTPUTS (2026-10-27), as FORET: a voice whose VOICE output is
// cabled (Ctx::voiceOut) leaves the mix entirely: not in L/R nor in what Push
// Core hears, nor in the echo and the reverb sends. Its jack still carries it
// dry, as before; its meter, gate, pitch and CV keep working.
// THE PANEL (2026-10-26): the sequencer with the mouse, as RACINE and FORET.
// Under the lanes, the 32 stages of the Steps of the voice selected (a click
// on a lane = that voice): click = a note (the pen's) / erased, Shift + click
// = soft (40) / 100, Alt + click = the last stage, wheel = its note a degree
// (Shift: an octave), right click = the menu of the stage (note, octave,
// velocity, accent, probability, ratchet, length, slide, tie, rest, tie on
// to, copy to, MOD, locks). At the right of the lanes the row of Clip, NEW,
// DOUBLE, UNDO, REDO and the PEN; right click on a lane = its brain, re-roll,
// double, clear, copy, catch its last bar, mute, solo. Each click is a
// PanelEdit (a queue) done on the audio thread by panelEdit(), the Push's
// gesture with its entry of Undo; the panel reads View::stage.
//
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of Note (the voice selected) are ROSÉE's live page. Each stays
// what it was until it is given another control: a finger on the encoder,
// Device, then turn any control of any tab ("LIVE 3 > SPACE:REVERB"; its
// value does not move; Note = learn off); Delete + a finger on the encoder =
// back to its own. It turns as its tab turns it ("*" follows the voice
// selected), Undo takes it back; Shift + encoders stays the console of the
// eight voices. In the patch ("live", by key), not in the climates nor the
// bank. Right-click the module > LIVE = the same; Push Core's console turns them.
//
// THE EDITOR OF THE PANEL (core/Editor.hpp, 2026-10-26, RACINE the pilot):
// everything the Push sets, with the mouse on the panel. Its cells come from
// the same description as the jacks (describeSlot -> describeControl ->
// editorBuild): every page of the eight tabs for each voice (the elements
// 1-8; SOURCE 1/4 shows the six controls of the brain the voice has, rebuilt
// when a brain changes), the machine's controls, the MOD of the stage under
// the cursor (PAS), the insert and CV IN / CV OUT drawn by Core, the view of
// the gate's function (FILTRE). The panel asks (core::EditorLink: a value, a
// lock of the stage whose locks it edits, the insert, an amount, a button of
// PanelAction: NEW, NEW ALL, DOUBLE, CLEAR, COPY, MUTE, SOLO, FREEZE, PEDAL,
// ACCENT, CATCH, EXPORT, FORGET, a sound, a factory climate, SELECT, SAVE;
// Undo, a scene); takeEditorAsks() does it on the audio thread with the same
// functions as the Push, each with its Undo (a drag = one entry);
// publishEditor() shows the values, the page and the voice the Push shows
// (the panel can follow), the buttons lit, the locks. The voice the panel
// shows is its own: it never moves the Push (SELECT does, on purpose).
//
// THE V/OCT JACK (2026-10-26, next to TRIG): channel n = the pitch of voice n
// at each of its strikes, whoever strikes it (its brain, TRIG, a pad of the
// Push); a mono cable = voice 1 (as TRIG), a channel absent = that voice keeps
// its brain's note. Taken at the strike, held (the voices have no glide).
// The right click menu of the module: "V/OCT: replaces the note" (the
// default: the jack's pitch, 0 V = C4, the brain's note, OCTAVE and TUNE left
// aside; the brain still decides when, how hard, how long) or "V/OCT:
// transposes" (added to the brain's note, 1 V = an octave: to follow a bass
// or a chord). Saved in the patch ("vOctMode"). A voice that follows it: its
// name on line 4 ends with '~' ("drop~ St"), the header says VOCT (VOCT+
// transposing) for the voice edited, its lane on the panel is marked V/OCT.
// No cable: the sound of before, to the sample (setVOct(0)).
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "../../core/RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY
#include "../../core/SepFade.hpp"  // (v1 coherence) an own jack fades in / out of the mix
#include "../../core/Doze.hpp"  // (r4 perf)
#include "../../core/MeloFold.hpp"  // (lot2012 rosee2) the FOLD of the voices
#include "PushShape.hpp"
#include "../../core/ShapeCells.hpp"  // (29/12) the envelopes, the drive and the fold a voice had not
#include "../onde/OndeSend.hpp"  // (lot2012 rosee2) the sounds ATELIER sends
#include "../../core/LockGlide.hpp"  // (lot 0812F, glisse) the locks that slide
#include "../../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING
#include "../../core/NoteMod.hpp"  // (parnote)
#include "../../core/Device.hpp"
#include "../../core/Dyn.hpp"
#include "../../core/Editor.hpp"
#include "../../core/Guide.hpp"
#include "../../core/StylePages.hpp"  // (v2 styles melo) Shift + New + arrows = the pages of styles
#include "../../core/InsertMod.hpp"  // (ultime v2_b) the insert's main settings as MOD targets
#include "../../core/Live.hpp"
#include "../../core/LiveCore.hpp"  // (r2, J5) the mutes asked for the bar (PendingMix)
#include "../../core/ModIn.hpp"
#include "../../core/SharedFxPage.hpp"  // (dekel vue) the names of REVERB/ECHO/DUCK
#include "../../core/NoteLink.hpp"
#include "../../core/ChordFollow.hpp"  // (lot2012 rosee4) CHORD FOLLOW: CANOPEE's chord
#include "../../core/RackXfade.hpp"  // (2026-11-05) wave 4: the rack crossfader
#include "../../core/Rate.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 climates, the rack page on the buttons
#include "../../core/SpscQueue.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/MeterGen.hpp"  // (lot2012 mesure2b) the rack's meter
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#ifdef PUSHRACK_APP
#include "../../core/AppInsert.hpp"
#endif
#include "../Machine.hpp"
#include "Brains.hpp"
#include "Climates.hpp"
#include "Gen.hpp"  // (ULTIME) GEN and MUTATE
#include "Params.hpp"
#include "Sculptor.hpp"
#include "Whole.hpp"
#include "RoseeSent.hpp"  // (lot2012 rosee5) the table ATELIER sends a voice
#include "LyraSource.hpp"  // (LOT0312) LYRA
#include "Space.hpp"
#include "../LevelMatch.hpp"  // (r2, son.md S3) the loudness of a climate GEN made
#include "../racine/plonk/Presets.hpp"  // (2026-11-05) Plonk's presets: sounds of a voice in Browse

#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushrosee {

using namespace rosee;
using push::PushColor;
using push::ButtonColor;
using push::Led;

constexpr int kBlock = 16;               // the control rate: every 16 samples
constexpr float kStepHoldSeconds = 0.3f; // a step held this long is looked at, not toggled
constexpr int kSoftVelocity = 40;        // Shift + step: a soft note (the charter)
constexpr float kStoreSeconds = core::kSceneStoreSeconds;  // a scene button held this long stores
constexpr float kFrameSeconds = 0.05f;   // the pads are redrawn 20 times a second
constexpr int kHistory = 1024;           // strikes remembered per voice (32 bars of 1/16 are 512)
constexpr int kLoopMax = 1024;
constexpr int kPending = 8;

/// What the module tells the surface at each call.
struct Ctx {
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;
	bool running = false;
	bool shift = false;
	float swing = 0.f;
	float bpm = 120.f;
	bool hasCore = true;  // false: no Push Core, ROSÉE keeps its own clock at Core's last tempo
	float sidechain = 0.f;  // the side-chain bus (core/Sidechain.hpp), 0..1: Duck in FX
	float energyCv = 0.f;   // the ENERGY jack, -1..+1 (10 V = +1), added to the weather
	// The assignable jacks (core/ModIn.hpp): MOD 1-4 in volts, which are
	// cabled, and which CV OUT are.
	float mod[core::kModIns] = {};
	bool modWired[core::kModIns] = {};
	bool cvOutWired[core::kCvOuts] = {};
	// (2026-10-27) Which VOICE outputs are cabled: such a voice leaves the
	// mix (L/R, what Core hears, the echo and the reverb); all false = today.
	bool voiceOut[kVoices] = {};
	// (v1-rosee) EXT: the sounds from elsewhere a voice whose source is EXT may
	// take (Params.hpp ExtFrom, AUTO resolved by the surface), volts, mono; which
	// of them came this sample (false: no machine there, the display says so).
	// The module fills only those the surface asks for (Surface::extWant).
	float ext[EF_COUNT] = {};
	bool extOk[EF_COUNT] = {};
	bool extWired = false;  // the EXT jack is cabled (AUTO takes it)
	// (lot2012 rosee4) The chord heard on the harmony bus (CANOPEE, a Push
	// Chords: core/ChordFollow.hpp, FROM = AUTO), for CHORD FOLLOW; off = none.
	core::ChordNow chord;
};

enum Page { PAGE_NOTE, PAGE_CLIP, PAGE_TRACK };
/// (2026-10-26) What the V/OCT jack does to a voice it reaches (saved by
/// value in the patch: added at the end, never moved).
enum VOctMode { VO_REPLACE, VO_TRANSPOSE, VO_COUNT };

/// A strike as it was heard (for a freeze, a catch, the CV outputs).
struct Played {
	int64_t at = 0;  // sample
	int degree = 0;
	Event e;
};

/// A loop of strikes: what played in the last `len` samples, turned so that it starts on a
/// bar line (`at` of its strikes: samples from there), read by a head of its own: at the
/// tempo it was taken at (`bpm`) one sample a sample, back at 0 with the transport.
struct Loop {
	Played ev[kLoopMax];
	int n = 0;
	int64_t len = 1;
	double pos = 0.0, by = 1.0;
	float bpm = 0.f;  // 0: not known yet (a patch)
	int next = 0;
	bool on = false;
	void clear() {
		n = 0;
		on = false;
	}
};

struct Pending {
	bool used = false;
	bool atLine = false;  // on the next 1/16 of Core (Grid 100 %)
	int64_t at = 0;       // sample (not atLine)
	int degree = 0;
	Event e;
};

/// (FINAL) The Surface's own settings of the final batch (no Rack param; in
/// the Undo and the patch, " X"; a patch from before loads with the value
/// that plays as it played, a new ROSEE with the better one):
///   WRITTEN  (per voice, PAS 2/4 CLIP encoder 6) Steps AS WRITTEN: the
///            weather and the density no longer thin the written stages.
///            New: ON; a patch of before: OFF.
///   GRIDRATE (PAS 2/4 CLIP encoder 7) at Grid 100 % the voice's Rate is a
///            division of Core's clock (1/2 .. 1/32, triplets; the middle of
///            the knob = 1/16, as before). New: ON; a patch of before: OFF
///            (Rate is ignored at Grid 100 %, as it was).
///   FX CUT   (FX 6/6 DUCK encoder 7) a high-pass on the sends to the echo
///            and the reverb, off .. 480 Hz. New: 120 Hz; before: off.
///   LINK TO  (MOD 1/3 encoder 7) which synth next door Link plays: BOTH
///            (as before), LEFT, RIGHT.
///   RACK NRG (MOD 1/3 encoder 8) what Session's ENERGY does: OFF, or the
///            weather (ENERGY, as before). New: OFF (the charter); before: ENERGY.
///   CHORDS   (lot2012 rosee4; MACHINE SETUP encoder 1) CHORD FOLLOW: the notes
///            the voices play move onto the nearest note of the chord CANOPEE
///            (or a Push Chords) plays: OFF (as before, the default), STRONG
///            (the notes on a beat), ALL (every note). No chord heard: as before.
///            Saved as " D" (absent: OFF).
enum FinSet { FS_WRITTEN, FS_GRIDRATE, FS_FXCUT, FS_LINKSIDE, FS_RACKNRG, FS_CHORDS, FS_COUNT };
enum ChordFol { CHF_OFF, CHF_STRONG, CHF_ALL, CHF_COUNT };
constexpr const char* kChordFolNames[CHF_COUNT] = {"OFF", "STRONG", "ALL"};
constexpr int kFinSlot = 4700;
constexpr bool isFinSlot(int slot) { return slot >= kFinSlot && slot < kFinSlot + FS_COUNT; }
enum LinkSide { LS_BOTH, LS_LEFT, LS_RIGHT, LS_COUNT };
constexpr const char* kFinNames[FS_COUNT] = {"Written", "GridRate", "FX Cut", "Link to", "RackNrg", "Chords"};
constexpr const char* kFinKeys[FS_COUNT] = {"WRITTEN", "GRIDRATE", "FXCUT", "LINKSIDE", "RACKNRG", "CHORDFOLLOW"};
constexpr const char* kLinkSideNames[LS_COUNT] = {"BOTH", "LEFT", "RIGHT"};
/// The positions of each (0 = a knob, 0..1).
constexpr int kFinSteps[FS_COUNT] = {2, 2, 0, LS_COUNT, 2, CHF_COUNT};
/// FX CUT: 0 = off, else 30 Hz .. 480 Hz.
inline float fxCutHz(float x) { return x <= 0.005f ? 0.f : 30.f * std::exp2(4.f * (x > 1.f ? 1.f : x)); }
/// GRIDRATE: a division of Core's clock in ticks (24 a beat), from the Rate knob
/// (0..1): 1/2, 1/4, 1/4T, 1/8, 1/8T, 1/16 (the middle, 0.44..0.56), 1/16T, 1/32.
constexpr int kGridDivs = 8;
constexpr int kGridDivTicks[kGridDivs] = {48, 24, 16, 12, 8, 6, 4, 3};
constexpr const char* kGridDivNames[kGridDivs] = {"1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
inline int gridDivOf(float rate) {
	static const float kUpTo[kGridDivs] = {0.06f, 0.16f, 0.26f, 0.36f, 0.44f, 0.56f, 0.72f, 2.f};
	for (int i = 0; i < kGridDivs; i++)
		if (rate < kUpTo[i])
			return i;
	return kGridDivs - 1;
}
/// What the settings hold (the Undo copies it; the patch writes it).
struct Fin {
	bool written[kVoices] = {};
	bool gridRate = false;
	float fxCut = 0.f;
	int linkSide = LS_BOTH;
	int rackNrg = 1;
	int chordFollow = CHF_OFF;  // (lot2012 rosee4) CHORD FOLLOW (ChordFol)
	bool velVol = false;        // (lot 30) the force of a strike sets its level too (Sculptor::hit)
	/// What a patch of before plays.
	static Fin before() { return Fin(); }
	/// A new ROSEE.
	static Fin fresh() {
		Fin f;
		for (bool& w : f.written)
			w = true;
		f.gridRate = true;
		f.fxCut = 0.5f;  // 120 Hz
		f.velVol = true;
		f.rackNrg = 1;  // (lot 0812B) a new ROSEE follows the rack ENERGY as the others (was 0, OFF; a patch keeps its own)
		return f;
	}
};
/// The music state: every control, the sequences, the seeds, the sounds the
/// voices came from, the catch.
struct State {
	float knob[kParamCount];
	Sequence seq[kVoices];
	uint32_t seed[kVoices];
	int8_t sound[kVoices];
	float soundDb[kVoices] = {};  // (lot 0812B) the level of the starting point the hand gave (soundTrimDb), 0 = none
	bool caught = false;
	int8_t src[kVoices] = {};  // (ULTIME) the source of each voice (OscSource; 0 = the 259, as before)
	float trim = 1.f;          // (r2, son.md S3) the trim of what plays (the climate's), 1 = none
	uint32_t drawn = 0;        // (corrjeu, S14) Climate::drawn of what plays
	VoiceX vx[kVoices];        // (r2, P1) the sources' own settings and the filter of each voice
};
// (ULTIME, 2026-11-13) The settings of the chantier ultime.
/// (dekel vue) One layout: EXPERT (the 21 pages of before, at their places,
/// + SON, LFO, GEN, SETUP at the end of their tabs). SIMPLE is gone: the
/// patch's " U" still holds its number (read, not kept; written 0 = EXPERT).
/// What New does: the re-roll of before (a patch of before) or the grammar (MUTATE, a new ROSEE).
enum NewMode { NM_REROLL, NM_MUTATE, NM_COUNT };
constexpr const char* kNewModeNames[NM_COUNT] = {"RE-ROLL", "MUTATE"};
/// The settings of the chantier ultime (the Undo copies them; the patch's " U").
struct Ult {
	int newMode = NM_REROLL;
	gen::Knobs gen;
	int target = gen::GT_NOTES;
	float mutate = 0.3f;
	uint8_t keep = 0;  // KEEP: the voices GEN leaves alone
	// (ultime v2_b) EXPERT's PAS: GEN second (a new ROSEE, the patch's " W") or
	// last (a patch of before, " W" absent).
	bool genSecond = false;
	static Ult before() { return Ult(); }
	static Ult fresh() {
		Ult u;
		u.newMode = NM_MUTATE;
		u.genSecond = true;
		u.gen.draw = true;  // (r1) GEN of SOUND draws the timbre too
		return u;
	}
};
/// What Undo keeps (sixteen levels, core::UndoStack): the state, the controls
/// added with the charter, the eight scenes and what plays.
/// (patterns32, 2026-11-22) 32 climates, one per rack scene (A1-D8,
/// core/ScenePages.hpp); a patch of before = A1-A8, B-D empty.
constexpr int kClimates = 32;
struct Kept {
	State st;
	float ext[E_COUNT];
	float spx[SX_COUNT];  // (2026-11-05, son)
	Climate slot[kClimates];  // (patterns32) the 32 climates (one per rack scene)
	bool user[kClimates], cleared[kClimates];
	int8_t climateRate[kClimates];
	int routeLfo;  // (jeu, 25/12) the LFO of the routes of MOD (ModLfo::pack())
	int climate;
	int rateKnob;
	core::ModAssign mod;  // the targets of the jacks (Undo takes a change back)
	core::InsertState ins;  // the insert (the climates keep theirs in slot[])
	core::InsertState vins[kVoices];  // (v1-rosee) the voices' inserts (not in the climates)
	core::LiveAssign live;  // the LIVE page (core/Live.hpp): the same as the jacks
	core::SceneChain<kClimates> chain;  // (2026-11-04) the chain of the climates (its table)
	// (2026-11-05, the live batch) The climates as stored by hand, AUTO STORE.
	Climate hand[kClimates];
	bool handHas[kClimates];
	int8_t handRate[kClimates];
	bool autoStore;
	uint8_t muted = 0, solo = 0;  // (29/12) Sylve: a mute, a solo is an entry of its own (bit v = voice v)
	// (2026-11-05, sound batch) SEND A / SEND B of each voice, the Duck's detail.
	struct CoreFx {
		float sendA[kVoices] = {}, sendB[kVoices] = {};
		float sendC[kVoices] = {}, sendD[kVoices] = {};  // (v1 coherence) to Core's buses C and D (FX SENDS A-D)
		float duckSource = 0.f;  // the kick of the side-chain bus (the only one here)
		float duckAttack = 0.f;  // 0..1: 1 .. 50 ms (1 ms: the instant dip of before clicked)
		float duckHold = 0.f;    // 0..1: 0 .. 500 ms
		float duckCurve = 0.f;   // 0..1
	} coreFx;
	Fin fin;  // (FINAL) the final batch's settings
	Ult ult;  // (ULTIME) GEN's settings, KEEP, the gesture of New
	uint32_t anchors = 0;  // the GEN whose voices are the anchors of MUTATE (anchorsNow)
	bool empty = false;  // silent with no climate: a new ROSEE
};

/// What the panel draws, published 30 times a second (Rosee.cpp, the façade).
struct View {
	struct V {
		int brain = 0, sound = 0;
		bool muted = false, frozen = false, selected = false;
		bool solo = false;  // (2026-10-26) the panel's voice menu
		bool muteWaits = false, soloWaits = false;  // (souris) asked, on the bar line (facades/MuteSolo.hpp)
		uint8_t vOct = 0;   // (2026-10-26) it follows the V/OCT jack: 1 = its pitch, 2 = transposed by it
		float activity = 0.f, meter = 0.f;
		float scope[48] = {};
		float flash[8] = {};  // a strike on each row, 1 = now
		// Steps
		int len = 8, pos = -1;
		uint8_t on[kStagesMax] = {}, degree[kStagesMax] = {};
		// Uncertainty
		uint16_t bits = 0;
		int nbits = 8;
		// Rain
		float dropY[RainBrain::kDrops] = {};
		bool dropOn[RainBrain::kDrops] = {};
		uint8_t leaves = 0;  // bit = row
		int splashRow = -1;
		float splashAge = 9.f;
		// Fireflies
		int flyRow[FireflyBrain::kFlies] = {};
		float flyGlow[FireflyBrain::kFlies] = {};
		int flies = 3;
		// (lot14) Its last strike: how loud it still rings (0..1, 48 dB), where it landed (left
		// -1..1 right, 0 near..1 far), its row, its note (semitones from C4); its Level, its Pan.
		float ring = 0.f, place = 0.f, away = 0.f, level = 0.f, pan = 0.f;
		int row = 0, semis = 0;
		bool struck = false;
	} v[kVoices];
	float weather = 0.3f, day = 0.5f, sync = 0.f, morph = -1.f;
	bool dayOn = false, caught = false, running = false;
	int climate = -1, pending = -1, page = PAGE_NOTE;
	uint32_t used = 0;  // the scenes that hold a climate
	char climateName[16] = {};
	char word[12] = {};
	// (2026-10-26) The Steps of the voice selected, whole, for the step grid of
	// the panel (RoseeFacade.hpp, RoseeSteps): each stage as the Push holds it,
	// the note it plays (semitones from C4), where the Push is (the cursor, the
	// stage held, the pen, STEP REC).
	struct StageView {
		int8_t degree = 0, mod = 0;
		uint8_t dur = 1, prob = 100, ratchet = 1, vel = 90;
		bool on = false, strike = true, tie = false;
		int8_t lockId[kStageLocks] = {-1, -1, -1, -1, -1, -1, -1, -1};
		uint16_t lockVal[kStageLocks] = {};
		float lockPlayed[kStageLocks] = {};
		uint8_t lockCond[kStageLocks] = {};  // (lot 1512, verrous)
		int16_t semis = 0;
	} stage[kStagesMax];
	int sel = 0, selBrain = 0, selLen = 8, selPos = -1, cursor = 0, held = -1, pen = 0, penSemis = 0, scaleSize = 7, keyOctave = 0;
	int degreeSemi[theory::kMaxScaleSize] = {};  // (28/12) the notes of the first octave of the voice selected, from C4 (the menu of a stage)
	bool stepRec = false, undoable = false, redoable = false;
	char selName[12] = {};
};

/// (2026-10-26) An edit of the sequencer asked from the panel (the UI thread,
/// RoseeFacade.hpp): the surface takes it on the audio thread
/// (Surface::takePanelEdits) and does what the same gesture does on the Push,
/// on the Steps of voice `voice` (selected first), each with its Undo.
enum PanelOp : uint8_t {
	PO_SELECT,      // the voice (a click on its lane)
	PO_TAP,         // a click on a stage: empty = the pen's note, a note = erased
	PO_SOFT,        // Shift + click: velocity 40 / back to 100 (Shift + stage)
	PO_LAST,        // Alt + click: the last stage (Fixed Length + stage)
	PO_DEGREE,      // the wheel: the note `a` degrees further
	PO_OCTAVE,      // Shift + wheel: `a` octaves further
	PO_NOTE,        // degree `a` (octaves included, -24..36)
	PO_VEL,         // velocity `a`
	PO_ACCENT,      // 127 / back to 100 (Accent + stage held)
	PO_PROB,        // `a` percent
	PO_RATCH,       // `a` strikes (1..4)
	PO_LENGTH,      // `a` units (1..16)
	PO_SLIDE,       // the pitch moves, no new strike / a strike again
	PO_TIE,         // the stage a tie of the one before
	PO_REST,        // a rest
	PO_CLEAR,       // the stage back to empty (Delete + stage)
	PO_TIE_TO,      // tied on from the stage up to stage `a` (a stage held + a stage further)
	PO_COPY,        // copied to stage `a` (Duplicate + stage + stage)
	PO_MOD,         // its timbre offset `a` (-64..63, PAS encoder 8)
	PO_LOCK,        // a lock of control `a` (VoiceParam) at `b` / 1000 of its travel
	PO_LOCK_OFF,    // the lock of control `a` off, -1 = every lock
	PO_TOOL,        // a button of the row above the pads in Clip (kStepRowNames), shift
	PO_PEN,         // the pen `a` degrees further (shift: octaves), heard
	PO_HEAR,        // the pen heard
	PO_UNDO,        // `a` = 1: redo
	PO_BRAIN,       // the brain `a` of the voice
	PO_REROLL,      // New (shift: every voice)
	PO_DOUBLE,      // Double: the stages twice
	PO_CLEAR_VOICE, // its sequence cleared (Delete + its button)
	PO_COPY_VOICE,  // the voice selected copied onto `voice` (Duplicate + its button)
	PO_CATCH_VOICE, // what it played in the last bar into its stages (Record in Clip)
	PO_EXPORT,      // the caught bars into every voice's Steps (Duplicate + Record; reanalyse 4)
	PO_MUTE,
	PO_SOLO,
};
struct PanelEdit {
	uint8_t op = PO_TAP;
	int8_t voice = 0, stage = -1;
	bool shift = false;
	int16_t a = 0, b = 0;
};

inline const char* weatherWord(float w) {
	return w < 0.15f ? "dew" : w < 0.35f ? "drizzle" : w < 0.6f ? "rain" : w < 0.85f ? "downpour" : "storm";
}

// --- the eight tabs of Device (the unified charter, core/Tabs.hpp) --------------------
// Numbered flat: SOURCE has four sub-pages (the brain, the oscillator, the
// body, the air), FX three (the sends and the duck, the echo, the reverb);
// "+" is CLIMAT (the climates, the sounds and the brains on the pads). They
// follow the voice selected (the row above the pads in Note and Track, In /
// Out everywhere).
// MOD has three: the pressure and the day, then CV IN and CV OUT (the
// assignable jacks, core/ModIn.hpp). FX has two more, INSERT and INSERT 2
// (core/Insert.hpp). The pages are not saved.
// (2026-11-05, sound batch) FX 6/6 DUCK: the Duck in detail (DP_DUCK), and
// FX 1/3 encoders 7-8 the voice's SEND A / SEND B to Push Core's shared
// reverb / echo (core/SharedFx.hpp).
enum DevPage { DP_NONE, DP_CERVEAU, DP_OSC, DP_BODY, DP_AIR, DP_FILTRE, DP_AMPENV, DP_AMPLI, DP_AMPMOD, DP_FX, DP_ECHO, DP_VERB, DP_INSERT, DP_INSERT2, DP_DUCK, DP_MOD, DP_CVIN, DP_CVOUT, DP_PAS, DP_PASCLIP, DP_PASSTEP, DP_PASCHAIN, DP_MACHINE, DP_CLIMAT, DP_COUNT };
constexpr int kDevPages = DP_COUNT - 1;
// (lot 7) AMP opens on the envelope of the voice (the gate's function, on FILTER too), then its MIX, then the
// other envelopes: the drop (its pitch), the noise, the body (on BODY and AIR too). The same settings.
// (2026-11-04) PAS 2/3 CLIP and 3/3 STEP: what left the row of Clip, on the
// encoders (core/StepGrammar.hpp kClipPageName, kStepPageName).
// (2026-11-04) PAS 4/4 CHAIN: the chain of the climates (core/SceneChain.hpp),
// after STEP: Next, Times (bars).
constexpr core::TabSet kTabs = {{4, 1, 3, 6, 3, 4, 1, 1}, "CLIMATE"};
constexpr const char* kPageNames[DP_COUNT] = {"", "BRAIN", "OSC", "BODY", "AIR", "FILTER", "AMP ENV", "MIX", "DROP+NOISE ENV", "FX", "OWN ECHO", "OWN VERB", "INSERT", "INSERT 2", "DUCK", "MOD", "CV IN", "CV OUT", "SEQ", "CLIP", "STEP", "CHAIN", "MACHINE", "CLIMATE"};
/// What a slot of a page is: a control of the voice selected (0..VP_COUNT-1),
/// kG + a global control, RATE, kE + a control added with the charter, the
/// MOD of the stage under the cursor (Steps), or the n-th control of the
/// brain the voice has (the first page of SOURCE follows its brain).
constexpr int kG = 1000, kRateSlot = 2000, kE = 3000, kStepMod = 4000, kBrainSlot = 5000;
/// (2026-11-05) AUTO STORE (MACHINE, encoder 8): the Surface's own, no Rack param.
constexpr int kAutoSlot = 4500;
/// (2026-11-05) The voice's SEND A / SEND B (FX 1/3, 7-8) and the Duck's
/// SOURCE, ATTACK, HOLD, CURVE (FX 6/6 DUCK): the Surface's own (coreFx), no Rack param.
constexpr int kSendASlot = 4510, kSendBSlot = 4511, kDuckSlot = 4520;  // + 0 SOURCE, 1 ATTACK, 2 HOLD, 3 CURVE
/// (v1 coherence) The voice's SEND C / SEND D (FX SENDS A-D): Core's buses C and D.
constexpr int kSendCSlot = 4512, kSendDSlot = 4513;
constexpr bool coreFxSlot(int s) { return s == kSendASlot || s == kSendBSlot || s == kSendCSlot || s == kSendDSlot || (s >= kDuckSlot && s < kDuckSlot + 4); }
constexpr const char* kDuckSlotNames[4] = {"DuckSrc", "Attack", "Hold", "Curve"};
/// (ULTIME) The voice's SOURCE (OscSource, AMPLI encoder 7 and SOURCE SON) and
/// the insert's MIX (FX 6/6 DUCK encoder 8): the Surface's own, no Rack param;
/// with SEND A / B, the Duck's detail and the space's settings, now targets
/// of the MOD jacks (virtual ids below) and, for the voice's, locks of a stage.
constexpr int kSourceSlot = 4530, kInsDoseSlot = 4531;
/// (2026-11-05, son) The space's settings (Params.hpp SpaceExtra): this + SX_*.
constexpr int kSpxSlot = 4600;
constexpr bool isSpxSlot(int slot) { return slot >= kSpxSlot && slot < kSpxSlot + SX_COUNT; }
/// (2026-11-05) The eight encoders of Note (the LIVE page's own): the main
/// controls of the voice, Echo in Grid's place (Grid, a setting, is in PAS and
/// + CLIMAT: "an encoder of Note is heard at once").
constexpr int kNoteParams[push::kEncoders] = {V_DENSITY, V_OCTAVE, V_TIMBRE, V_DECAY, V_BODY, V_DROP, V_ECHO, V_SPACE};
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// SOURCE 1/4 CERVEAU: the brain, how much it plays, and its own six.
	{V_BRAIN, V_DENSITY, kBrainSlot + 0, kBrainSlot + 1, kBrainSlot + 2, kBrainSlot + 3, kBrainSlot + 4, kBrainSlot + 5},
	// SOURCE 2/4 OSC: the complex oscillator (the 259).
	{V_OCTAVE, V_TUNE, V_OSC, V_RATIO, V_INDEX, V_MODDEST, V_MODSHAPE, V_SYMMETRY},
	// SOURCE 3/4 BODY: the physical resonator (Plonk).
	{V_BTYPE, V_BDECAY, V_BPOS, V_BTONE, V_BINHARM, V_BHARD, V_BNOISE, V_BTUNE},
	// SOURCE 4/4 AIR: the drop, the noise, the grains.
	{V_RISE, V_DSIZE, V_NOISE, V_NTONE, V_NDECAY, V_GRAINS, V_GRATE, V_GSIZE},
	// FILTRE: the low pass gate (the 292) is ROSEE's filter; the wavefolder's timbre and order.
	{V_LPG, V_DECAY, V_STRIKE, V_ATTACK, V_HOLD, V_TAILS, V_TIMBRE, V_ORDER},
	// (lot 7) AMPLI 1/3 AMP ENV: the envelope of the voice, its level.
	{V_ATTACK, V_DECAY, V_HOLD, V_TAILS, V_LPG, V_STRIKE, V_LEVEL, V_VELO},
	// AMPLI: level, pan, velocity, drive, the levels of the body and the drop.
	{V_LEVEL, V_PAN, V_VELO, V_DRIVE, V_BODY, V_DROP, kSourceSlot, -1},  // (ULTIME) + the source
	// (lot 7) AMPLI 3/3: the drop, how far and how long its pitch falls; the noise, the body, how long they last.
	{V_DROP, V_RISE, V_DSIZE, V_NOISE, V_NDECAY, V_BODY, V_BDECAY, -1},
	// FX 1/3: the sends, the duck (the side-chain bus), the returns.
	{V_ECHO, V_SPACE, kE + E_DUCK, kE + E_DUCKREL, kG + G_ECHO_LEVEL, kG + G_VERB_LEVEL, kSendASlot, kSendBSlot},
	// FX 2/3 ECHO (Mimeophon). (2026-11-05, son) Its PING PONG in the place of
	// the return (Echo Lvl stays on FX 1/3 with the amounts), SYNC where it
	// was, its HOLD on encoder 8.
	{kG + G_ECHO_ZONE, kG + G_ECHO_RATE, kG + G_ECHO_REPEATS, kG + G_ECHO_COLOR, kG + G_ECHO_HALO, kSpxSlot + SX_PING, kG + G_ECHO_SYNC,
	 kSpxSlot + SX_HOLD},
	// FX 3/3 VERB (Lexicon 224). (2026-11-05, son) + the bass time against the
	// mid time, and the echo into the reverb.
	{kG + G_VERB_PROGRAM, kG + G_VERB_DECAY, kG + G_VERB_PREDELAY, kG + G_VERB_TONE, kG + G_VERB_DIFF, kG + G_VERB_LEVEL, kSpxSlot + SX_VBASS,
	 kSpxSlot + SX_ECHOVERB},
	// FX 4/6 INSERT and 5/6 INSERT 2: the insert (core::Insert), no control of the table.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// FX 6/6 DUCK (2026-11-05): SOURCE, DEPTH (Duck), ATTACK, HOLD, RELEASE (DuckRel), CURVE.
	// (FINAL) + FX CUT: the low cut of the sends to the echo and the reverb.
	{kDuckSlot + 0, kE + E_DUCK, kDuckSlot + 1, kDuckSlot + 2, kE + E_DUCKREL, kDuckSlot + 3, kFinSlot + FS_FXCUT, kInsDoseSlot},  // (ULTIME) + the insert's MIX
	// MOD: where the pressure and the velocity go, day and night (the slow drift).
	// (FINAL) + LINK TO (which neighbour), RACK NRG (what Session's ENERGY does).
	{kE + E_PRESSTO, kE + E_PRESSAMT, kE + E_VELTO, kG + G_DAY, kG + G_DAYLEN, kG + G_DAYDEPTH, kFinSlot + FS_LINKSIDE, kFinSlot + FS_RACKNRG},
	// MOD 2/3 CV IN and 3/3 CV OUT: the jacks (core::ModIn), no control of their own.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// PAS: the Steps of the voice (length, rate, direction, gate, transposition, spread), its Grid, the MOD of a stage.
	{V_SLEN, V_SRATE, V_SDIR, V_SGATE, V_STRANS, V_SSPREAD, V_GRID, kStepMod},
	// PAS 2/3 CLIP and 3/3 STEP (2026-11-04): the Surface's own (clipTurn,
	// attrTurn), no control of the table.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// PAS 4/4 CHAIN (2026-11-04): the Surface's own (chainTurn): Next, Times.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// MACHINE: the master, the scene MORPH, ENERGY, RATE, Grid of all, Catch, the notes next door.
	{kG + G_MASTER, kG + G_MORPH, kG + G_WEATHER, kRateSlot, kG + G_GRID, kG + G_CATCH, kE + E_LINK, kAutoSlot},
	// + CLIMAT: the eight a player rides most, over the climates, the sounds and the brains on the pads.
	{V_DENSITY, V_OCTAVE, V_TIMBRE, V_DECAY, V_BODY, V_DROP, V_GRID, V_SPACE},
};
/// The six controls of each brain (the first page of SOURCE), -1 = none.
constexpr int kBrainParams[B_COUNT][6] = {
	{V_SLEN, V_SRATE, V_SDIR, V_SGATE, V_STRANS, V_SSPREAD},
	{V_UMUTATE, V_UBITS, V_USRC, V_URANGE, V_UFLUCT, V_URATE},
	{V_RRATE, V_RGRAV, V_RBOUNCE, V_RLEAVES, V_RSPLASH, V_RSPREAD},
	{V_FRATE, V_FCOUPLE, V_FDETUNE, V_FCOUNT, V_FSTARTLE, -1},
	{V_USRC, V_UBITS, V_URANGE, V_UMUTATE, V_URATE, -1},  // (lot 2512, machines) CELLS, PARROT (brainDef())
	{V_USRC, V_UBITS, V_STRANS, V_FCOUNT, V_SSPREAD, V_URATE},
};
/// The Rack id of RATE (after the table), and how it reads.
constexpr int kRateId = kParamCount;
constexpr ParamDef kRateDef = {"RATE", "RATE", 0.f, core::kRates - 1.f, static_cast<float>(core::RATE_NORMAL), K_SWITCH, core::kRateSteps};
constexpr ParamDef kStepModDef = {"StepMod", "The timbre offset of the stage under the cursor", -64.f, 63.f, 0.f, K_NUMBER, nullptr};
/// The row above the pads in Clip (core/StepGrammar.hpp): PAGE <, PAGE >,
/// LEN -, LEN +, REST, TIE, OCT -, OCT +.
constexpr const char* kStepRowNames[push::kRowButtons] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "REST", "TIE", "OCT -", "OCT +"};
/// PAS 2/3 CLIP (2026-11-04): that row on the encoders, the Push's since the
/// row of Clip is the tabs: PAGE (one page of 32 stages), LEN, REST, TIE
/// (step record), OCT.
constexpr const char* kClipLabels[push::kEncoders] = {"PAGE", "LEN", "REST", "TIE", "OCT", "Written", "GridRate", ""};  // (FINAL) 6-7
/// Where the pressure goes, in words (the legend).
constexpr const char* kPressNames[PT_COUNT] = {"busier", "timbre", "decay", "body", "drop", "space", "echo", "nothing"};

/// (ULTIME, 2026-11-13) The pages beyond the 21 of kTabs (kTabs stays the
/// table of the jacks and of the panel's editor: nothing leaves it). The
/// layouts below (EXPERT, of before and new) are lists of pages, those of kTabs and these.
// (ultime v2_b) + SEND/DUCK: the page of every machine (the charter § 4), last of FX.
// (dekel vue) VOIX, RETOURS, JEU, PAS were SIMPLE's own pages: no layout shows them now.
// (v1-rosee) + V INSERT, V INSERT 2: the insert of the voice selected (one each), after INSERT 2.
// (v1 coherence) + SENDS A-D: the voice's four sends to Core's buses, just before REVERB/ECHO/DUCK.
enum XPage { DPX_FIRST = 30, DPX_SON = DPX_FIRST, DPX_VOIX, DPX_RETOURS, DPX_JEU, DPX_PASS, DPX_GEN, DPX_MACH, DPX_SETUP, DPX_LFO, DPX_SENDDUCK, DPX_SONX,
             DPX_VINS, DPX_VINS2, DPX_SENDS, DPX_FILT, DPX_DEW, DPX_ENVDRV, DPX_FOLD, DPX_VOLUME, DPX_END };
constexpr bool isXPage(int p) { return p >= DPX_FIRST && p < DPX_END; }
constexpr const char* kXPageNames[DPX_END - DPX_FIRST] = {"SOUND", "VOICE", "RETURNS", "PLAY", "SEQ", "GEN", "MACHINE", "SETUP", "LFO", "REVERB/ECHO/DUCK", "SOUND+", "V INSERT", "V INSERT 2", "SENDS A-D", "FILTER", "KINDS+PLACE", "ENV+DRV", "FOLD", "VOLUME"};  // (dekel vue) once SEND/DUCK
/// The slots of the layouts' own settings (no Rack param, the Surface's).
constexpr int kLfoSlot = 4540;  // + core::ModLfo::K_RATE / K_SHAPE / K_SYNC
constexpr int kNewModeSlot = 4551;  // (dekel vue) 4550 was the View (SIMPLE / EXPERT)
constexpr int kGenSlot = 4560;  // + GenEnc
/// (r2, P1) SOURCE SON+ (EXPERT): the slots of its encoders 2-8.
constexpr int kVxSlot = 4570;  // + VoiceExtra
constexpr int kShapeSlot = 4800;
constexpr int shapeSlot(int i) { return kShapeSlot + shapeX(i) - VX_COUNT; }
constexpr bool isVxSlot(int s) {
	return (s >= kVxSlot && s < kVxSlot + VX_COUNT) || (s >= kShapeSlot && s < kShapeSlot + kShapeCount);
}
enum GenEnc { GE_STYLE, GE_DENSITY, GE_GRID, GE_SOURCES, GE_SPACE, GE_VOICES, GE_TARGET, GE_MUTATE, GE_COUNT };
constexpr const char* kGenEncNames[GE_COUNT] = {"Style", "Density", "Grid", "Sources", "Space", "Voices", "Target", "Mutate"};
constexpr bool isUltSlot(int s) { return s >= kSourceSlot && s < kSpxSlot; }
constexpr int kXPageSlots[DPX_END - DPX_FIRST][push::kEncoders] = {
	// SOURCE SON: the source and what shapes it (the same OSC controls turn every source).
	{kSourceSlot, V_OCTAVE, V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY, V_ORDER, V_OSC},
	// AMPLI VOIX: the voice's level, pan, velocity, drive, its two sends to ROSEE's
	// echo and reverb and (r2, jeu.md J12) their returns, which RETOURS held:
	// Send A / B of Core stay on SEND/DUCK (they were here twice).
	{V_LEVEL, V_PAN, V_VELO, V_DRIVE, V_ECHO, V_SPACE, kG + G_ECHO_LEVEL, kG + G_VERB_LEVEL},
	// FX RETOURS: the returns and the Duck (the page SEND/DUCK of the charter).
	{kG + G_ECHO_LEVEL, kG + G_VERB_LEVEL, kDuckSlot + 0, kE + E_DUCK, kDuckSlot + 1, kDuckSlot + 2, kE + E_DUCKREL, kDuckSlot + 3},
	// MOD JEU: the pressure, the velocity, the LFO of the routes, the notes next door.
	{kE + E_PRESSTO, kE + E_PRESSAMT, kE + E_VELTO, kLfoSlot + 0, kLfoSlot + 1, kLfoSlot + 2, kE + E_LINK, kFinSlot + FS_LINKSIDE},
	// PAS: the Steps of the voice, AS WRITTEN, the MOD of a stage.
	{V_SLEN, V_SRATE, V_SDIR, V_SGATE, V_STRANS, V_SSPREAD, kFinSlot + FS_WRITTEN, kStepMod},
	// PAS GEN: the common page (releve_jeu.md A.3).
	{kGenSlot + 0, kGenSlot + 1, kGenSlot + 2, kGenSlot + 3, kGenSlot + 4, kGenSlot + 5, kGenSlot + 6, kGenSlot + 7},
	// MACHINE: master, MORPH, ENERGY, RATE, Grid of all, GRIDRATE, AUTO STORE, RACK NRG.
	{kG + G_MASTER, kG + G_MORPH, kG + G_WEATHER, kRateSlot, kG + G_GRID, kFinSlot + FS_GRIDRATE, kAutoSlot, kFinSlot + FS_RACKNRG},
	// MACHINE SETUP: (dekel vue: 1 was the layout) the gesture of New, day and night, Catch, FX CUT, the insert's MIX.
	// (lot2012 rosee4) + 1 CHORD FOLLOW (the encoder was free).
	{kFinSlot + FS_CHORDS, kNewModeSlot, kG + G_DAY, kG + G_DAYLEN, kG + G_DAYDEPTH, kG + G_CATCH, kFinSlot + FS_FXCUT, kInsDoseSlot},
	// MOD LFO (EXPERT): the LFO of the routes.
	{kLfoSlot + 0, kLfoSlot + 1, kLfoSlot + 2, -1, -1, -1, -1, -1},
	// (ultime v2_b) FX SEND/DUCK: the common page (Send A, Send B of the voice
	// selected, Duck Src, Depth, Attack, Hold, Release, Curve), the same settings
	// as AMPLI VOIX / FX 1/3 and RETOURS / DUCK show (their keys unchanged).
	{kSendASlot, kSendBSlot, kDuckSlot + 0, kE + E_DUCK, kDuckSlot + 1, kDuckSlot + 2, kE + E_DUCKREL, kDuckSlot + 3},
	// (r2, P1) SOURCE SON+ (EXPERT): the source, its own four (named after what
	// they do in it), the voice's filter: type, cutoff, resonance.
	{kSourceSlot, kVxSlot + VX_OWN0, kVxSlot + VX_OWN1, kVxSlot + VX_OWN2, kVxSlot + VX_OWN3, kVxSlot + VX_FILT, kVxSlot + VX_CUT, kVxSlot + VX_RES},
	// (v1-rosee) FX V INSERT and V INSERT 2: the voice's insert (core::Insert), no control of the table.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (v1 coherence) FX SENDS A-D: the selected voice's four sends (A, B as on SEND/DUCK; C, D).
	// (lot2012 rosee2) + 5-7 the voice's FOLD, SYMM, F.ENV (core/MeloFold.hpp), as on CANOPEE's FX SENDS.
	{kSendASlot, kSendBSlot, kSendCSlot, kSendDSlot, kVxSlot + VX_FOLD, kVxSlot + VX_FSYM, kVxSlot + VX_FENV, -1},
	// (corrjeu, M3) FILTRE 2/2: the voice's filter whole (the same settings as SON+ 6-8 and Shift + 6), its fold.
	{kVxSlot + VX_MODEL, kVxSlot + VX_FILT, kVxSlot + VX_CUT, kVxSlot + VX_RES, kVxSlot + VX_FOLD, kVxSlot + VX_FSYM, kVxSlot + VX_FENV, -1},
	// (lot14) SOURCE 7/7: the kind of drop, of gate, of body; where each strike lands; how much they differ.
	{kVxSlot + VX_DEW + DS_DROP, kVxSlot + VX_DEW + DS_GATE, kVxSlot + VX_DEW + DS_AMT, kVxSlot + VX_DEW + DS_BODY,
	 kVxSlot + VX_DEW + DS_WIDTH, kVxSlot + VX_DEW + DS_SCATTER, kVxSlot + VX_DEW + DS_DISTANCE, kVxSlot + VX_DEW + DS_VARY},
	{shapeSlot(core::shape::SH_FAMT), shapeSlot(core::shape::SH_FATK), shapeSlot(core::shape::SH_FDEC), shapeSlot(core::shape::SH_FSUS),
	 shapeSlot(core::shape::SH_FREL), shapeSlot(core::shape::SH_DRIVE), shapeSlot(core::shape::SH_DTYPE), shapeSlot(core::shape::SH_DPLACE)},
	{kVxSlot + VX_FOLD, kVxSlot + VX_FSYM, kVxSlot + VX_FENV, shapeSlot(core::shape::SH_FVEL), shapeSlot(core::shape::SH_FTYPE), shapeSlot(core::shape::SH_FPLACE), -1, -1},
	{shapeSlot(core::shape::SH_ATK), shapeSlot(core::shape::SH_DEC), shapeSlot(core::shape::SH_SUS), shapeSlot(core::shape::SH_REL), -1, -1, -1, -1},
};
static_assert(kVxSlot + VX_COUNT <= kSpxSlot, "the slots of the extra settings");
// (ultime v2_b) SEND/DUCK last of FX: 7 FX pages (one more at the end of the
// tab, nothing before it moves). EXPERT of a new ROSEE (Ult::genSecond): GEN
// second in PAS, as the rule of every machine; a patch of before: GEN last.
// (r2, P1) SOURCE 6/6 SON+ in both EXPERTs (the sources' own settings, the filter): one page more.
// (v1-rosee) FX + V INSERT, V INSERT 2 after INSERT 2; (v1 coherence) FX SENDS A-D before SEND/DUCK (still the last).
// (lot14) SOURCE + 7/7 KINDS+PLACE, its last.
constexpr core::TabSet kTabsExpert = {{7, 4, 4, 10, 4, 5, 2, 1}, "CLIMATE"};
constexpr int kExpertPages[37] = {DP_CERVEAU, DP_OSC, DP_BODY, DP_AIR, DPX_SON, DPX_SONX, DPX_DEW, DP_FILTRE, DPX_FILT, DPX_ENVDRV, DPX_FOLD, DP_AMPENV, DP_AMPLI, DP_AMPMOD, DPX_VOLUME, DP_FX, DP_ECHO, DP_VERB, DP_INSERT, DP_INSERT2, DPX_VINS, DPX_VINS2, DP_DUCK, DPX_SENDS, DPX_SENDDUCK,
                                  DP_MOD, DP_CVIN, DP_CVOUT, DPX_LFO, DP_PAS, DP_PASCLIP, DP_PASSTEP, DP_PASCHAIN, DPX_GEN, DP_MACHINE, DPX_SETUP, DP_CLIMAT};
// (r1, jeu.md § 2.1 n. 5) EXPERT of a new ROSEE: FX 1-6, no DUCK page: SEND/DUCK
// shows the same Duck, and DUCK's FX CUT and InsMIX are on MACHINE SETUP (7, 8).
constexpr core::TabSet kTabsExpertGen2 = {{7, 4, 4, 9, 4, 5, 2, 1}, "CLIMATE"};
constexpr int kExpertPagesGen2[36] = {DP_CERVEAU, DP_OSC, DP_BODY, DP_AIR, DPX_SON, DPX_SONX, DPX_DEW, DP_FILTRE, DPX_FILT, DPX_ENVDRV, DPX_FOLD, DP_AMPENV, DP_AMPLI, DP_AMPMOD, DPX_VOLUME, DP_FX, DP_ECHO, DP_VERB, DP_INSERT, DP_INSERT2, DPX_VINS, DPX_VINS2, DPX_SENDS, DPX_SENDDUCK,
                                      DP_MOD, DP_CVIN, DP_CVOUT, DPX_LFO, DP_PAS, DPX_GEN, DP_PASCLIP, DP_PASSTEP, DP_PASCHAIN, DP_MACHINE, DPX_SETUP, DP_CLIMAT};
static_assert(sizeof(kExpertPages) / sizeof(int) == 7 + 4 + 4 + 10 + 4 + 5 + 2 + 1 && DP_COUNT <= DPX_FIRST, "the layout and its tabs");

// --- the assignable jacks (core/ModIn.hpp) -------------------------------------------
/// Stable keys of the global controls and of those added with the charter
/// (saved in the patch as the targets of the jacks: never renamed).
constexpr const char* kGlobalKeys[G_COUNT] = {
	"WEATHER", "GRIDALL", "MORPH", "CATCH", "DAY", "DAYLEN", "DAYDEPTH", "MASTER",
	"ECHOZONE", "ECHORATE", "ECHOREP", "ECHOCOLOR", "ECHOHALO", "ECHOLEVEL", "ECHOSYNC",
	"VERBPROG", "VERBDECAY", "VERBPRE", "VERBTONE", "VERBDIFF", "VERBLEVEL",
};
constexpr const char* kExtKeys[E_COUNT] = {"PRESSTO", "PRESSAMT", "VELTO", "DUCK", "DUCKREL", "LINK"};
/// (2026-11-05, son) The keys of the space's settings (the editor's cells).
constexpr const char* kSpxKeys[SX_COUNT] = {"ECHOHOLD", "ECHOPING", "VERBBASS", "ECHOTOVERB"};
/// The values the jacks act on: every Rack id of the controls (the table,
/// RATE, the charter's), as they play (ModIn::apply).
constexpr int kLiveCount = kParamCount + 1 + E_COUNT;
/// The ref of a target "the voice chosen" (prefix "*"): this + its control;
/// resolved to the voice selected at each block.
constexpr int kStarRef = 20000;
/// The amounts of MOD 1-4: Rack params after the charter's controls.
constexpr int kModAmtId = kLiveCount;
/// (2026-11-05, son) The space's settings: Rack params after the MOD amounts.
constexpr int spxId(int x) { return kModAmtId + core::kModIns + x; }
constexpr bool isSpxId(int id) { return id >= spxId(0) && id < spxId(SX_COUNT); }
/// (ULTIME) The controls the jacks reach that are no Rack param: each voice's
/// SOURCE, SEND A, SEND B, then the Duck's ATTACK, HOLD, CURVE and the
/// insert's MIX. Ids of their own, after every Rack id and every ref of the
/// editor (kEditRefs), never saved by number (the jacks save keys).
enum VirtCtl { VI_SOURCE0, VI_SENDA0 = VI_SOURCE0 + kVoices, VI_SENDB0 = VI_SENDA0 + kVoices, VI_DUCKATK = VI_SENDB0 + kVoices, VI_DUCKHOLD, VI_DUCKCURVE,
               VI_INSDOSE, VI_COUNT };
constexpr int kVirtId = 900;
constexpr bool isVirtId(int id) { return id >= kVirtId && id < kVirtId + VI_COUNT; }
/// The virtual id of lock-extra `x` (LockExtra) of voice `v`.
constexpr int virtOfVoice(int v, int x) { return kVirtId + (x == LX_SOURCE ? VI_SOURCE0 : x == LX_SENDA ? VI_SENDA0 : VI_SENDB0) + v; }
/// The values the jacks act on, by index: the Rack ids, the virtual ones.
constexpr int kLiveAll = kVirtId + VI_COUNT;
/// (ultime v2_b) The main settings of the insert (core/InsertMod.hpp): ids of
/// their own after the virtual ones, kInsRef + the place of the common table;
/// keys "INS_FILTER_1" (the machine's: one insert). MOD targets and LIVE; no
/// lock (a lock of a stage belongs to a voice, the insert is the machine's).
constexpr int kInsRef = kLiveAll;
constexpr int kLiveAllIns = kInsRef + core::kInsertModCount;
constexpr bool isInsId(int id) { return id >= kInsRef && id < kLiveAllIns; }
/// (r2, P1) The voice's extra settings (VoiceExtra: the source's own four, the
/// filter) as ids of their own after the insert's: MOD targets ("3_OWN1",
/// "3_CUT"), lanes of automation, never saved by number but in the lanes.
constexpr int kVxRef = kLiveAllIns;
// (lot14) An automation lane saves its id: the settings of Dew.hpp come after those of
// the eight voices, so that no id of before moves.
constexpr int kVxDewRef = kVxRef + kVoices * VX_DEW;
constexpr int kLiveAllX = kVxDewRef + kVoices * DS_COUNT;
/// (lot14) SEND C, then SEND D of each voice, after every other ref.
constexpr int kEditSendC = kLiveAllX, kEditSendsEnd = kEditSendC + 2 * kVoices;
static_assert(kEditSendsEnd <= core::kEditValuesMax, "(ULTIME) the virtual ids after the editor's refs, (lot14) a voice's own settings after them");
/// (app) The eight settings of GEN, then the three of the LFO of the links: the panel of Sylve has their pages.
constexpr int kEditGen = kEditSendsEnd, kEditLfo = kEditGen + GE_COUNT, kEditMore = kEditLfo + core::ModLfo::kKnobs;
static_assert(kEditMore <= core::kEditValuesMax, "GEN and the LFO after the sends");
/// (29/12) VoiceX::shape of each voice (core/SoundShape.hpp), after every other ref: shared by the Push, automation and the panel.
constexpr int kEditShape = kEditMore, kEditShapeEnd = kEditShape + core::shape::refsOf(kVoices);
static_assert(kEditShapeEnd <= core::kEditValuesMax, "the shape of the voices after GEN and the LFO");
constexpr bool isShapeRef(int ref) { return ref >= kEditShape && ref < kEditShapeEnd; }
constexpr int kBankEnd = kEditShapeEnd + kVoices * 11;
constexpr int fxRef(int v, int j) { return kBankEnd + v * 60 + j; }
static_assert(fxRef(kVoices,0) <= core::kEditValuesMax, "Room for the six slots");
constexpr bool bankRef(int id) { return id >= kEditShapeEnd && id < kBankEnd; }
constexpr int vxId(int v, int x) {
	if (x >= VX_BANK) return kEditShapeEnd + v * 11 + x - VX_BANK;
	if (x >= VX_COUNT)
		return core::shape::refOf(kEditShape, v, kShapeOf[x - VX_COUNT]);
	return x < VX_DEW ? kVxRef + v * VX_DEW + x : kVxDewRef + v * DS_COUNT + x - VX_DEW;
}
constexpr bool isVxId(int id) {
	if (bankRef(id)) return true;
	if (isShapeRef(id))
		return shapeX((id - kEditShape) % core::shape::SH_COUNT) >= 0;
	return id >= kVxRef && id < kLiveAllX;
}
constexpr int vxVoiceOf(int id) {
	if (bankRef(id)) return (id-kEditShapeEnd)/11;
	if (isShapeRef(id))
		return (id - kEditShape) / core::shape::SH_COUNT;
	return id < kVxDewRef ? (id - kVxRef) / VX_DEW : (id - kVxDewRef) / DS_COUNT;
}
constexpr int vxOf(int id) {
	if (bankRef(id)) return VX_BANK+(id-kEditShapeEnd)%11;
	if (isShapeRef(id))
		return shapeX((id - kEditShape) % core::shape::SH_COUNT);
	return id < kVxDewRef ? (id - kVxRef) % VX_DEW : VX_DEW + (id - kVxDewRef) % DS_COUNT;
}

/// The definition of an insert id (the name "FIL.CUTOFF", its range).
inline const ParamDef& insDef(int id) {
	struct Defs {
		ParamDef d[core::kInsertModCount];
		char name[core::kInsertModCount][12];
		Defs() {
			for (int n = 0; n < core::kInsertModCount; n++) {
				int fx, k;
				float lo = 0.f, hi = 1.f;
				bool st = false;
				name[n][0] = 0;
				if (core::insertModAt(n, fx, k)) {
					core::insertModName(fx, k, name[n], sizeof(name[n]));
					core::insertModRange(fx, k, lo, hi, st);
				}
				d[n] = ParamDef{name[n], "A main setting of the insert", lo, hi, lo, static_cast<uint8_t>(st ? K_NUMBER : K_PERCENT), nullptr};
			}
		}
	};
	static const Defs defs;
	int n = id - kInsRef;
	return defs.d[n < 0 ? 0 : (n >= core::kInsertModCount ? core::kInsertModCount - 1 : n)];
}
constexpr ParamDef kVirtDefs[4] = {
	{"DuckAtk", "Duck: attack", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"DuckHold", "Duck: hold", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"DuckCrv", "Duck: curve", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"InsMIX", "The insert's MIX", 0.f, 1.f, 1.f, K_PERCENT, nullptr},
};
/// The definition of a virtual id.
inline const ParamDef& virtDef(int id) {
	int i = id - kVirtId;
	if (i < VI_SENDA0)
		return kLockExtra[LX_SOURCE];
	if (i < VI_SENDB0)
		return kLockExtra[LX_SENDA];
	if (i < VI_DUCKATK)
		return kLockExtra[LX_SENDB];
	return kVirtDefs[i - VI_DUCKATK < 4 ? i - VI_DUCKATK : 3];
}
/// The CV OUT sources of ROSEE's own (after OFF, LFO, ENERGY, MORPH; ROSEE has
/// no LFO: the source is skipped).
enum CvNaturalId { CVN_GATE, CVN_PITCH, CVN_VEL, CVN_DENSITY, CVN_DAY, CVN_COUNT };
constexpr core::CvNatural kCvNaturals[CVN_COUNT] = {
	{"@GATE", "GATE", core::CV_GATE},        // the voice chosen
	{"@PITCH", "PITCH", core::CV_PITCH},     // its last note, 1 V/oct
	{"@VEL", "VEL", core::CV_UNI},           // the velocity of its last strike
	{"@DENSITY", "DENSITY", core::CV_UNI},   // how much its brain plays now (weather, hand)
	{"@DAY", "DAY", core::CV_UNI},           // day and night
};

/// The control slot `slot` of a page names (kPageSlots: a control of a voice,
/// kG / kE + one of the machine, RATE), for voice `el` (0..7, or -1 = the
/// voice chosen, "*"), as the jacks and the editor of the panel name it: the
/// key saved in the patch, the prefix, the name, the ref (the Rack id; "*":
/// kStarRef + the control). A control of the machine only when `machine` (the
/// ModTable lists it once). False: no control there (kStepMod, a brain slot
/// not resolved, -1).
inline bool describeSlot(int slot, int el, core::ModTarget& m, bool machine) {
	// (ULTIME) The voice's SOURCE, SEND A, SEND B: "3_SOURCE", "*_SENDA" (the
	// keys of the editor's cells); the Duck's ATTACK, HOLD, CURVE and the
	// insert's MIX: the machine's. Virtual ids (VirtCtl), "*" = kStarRef +
	// VP_COUNT + LockExtra.
	if (slot == kSourceSlot || slot == kSendASlot || slot == kSendBSlot) {
		int x = slot == kSourceSlot ? LX_SOURCE : slot == kSendASlot ? LX_SENDA : LX_SENDB;
		char key[24], pre[4];
		if (el < 0)
			std::snprintf(pre, sizeof(pre), "*");
		else
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
		std::snprintf(key, sizeof(key), "%s_%s", pre, kLockExtraKeys[x]);
		const ParamDef& d = kLockExtra[x];
		m.set(key, pre, d.name, el < 0 ? kStarRef + VP_COUNT + x : virtOfVoice(el, x), d.min, d.max, stepped(d));
		return true;
	}
	if (slot == kInsDoseSlot || (slot > kDuckSlot && slot < kDuckSlot + 4)) {
		if (!machine)
			return false;
		static const char* kKeys[4] = {"DUCKATK", "DUCKHOLD", "DUCKCURVE", "INSDOSE"};
		int i = slot == kInsDoseSlot ? 3 : slot - kDuckSlot - 1;
		m.set(kKeys[i], "", kVirtDefs[i].name, kVirtId + VI_DUCKATK + i, 0.f, 1.f, false);
		return true;
	}
	if (slot < 0 || slot == kStepMod || slot == kAutoSlot || coreFxSlot(slot) || isFinSlot(slot) || slot >= kBrainSlot || isUltSlot(slot))
		return false;
	char key[24], pre[4];
	if (slot < kG) {
		const ParamDef& d = kVoiceParams[slot];
		char name[12];
		if (slot >= V_SLEN && slot < V_LEVEL) {
			int b = slot < V_UMUTATE ? B_STEPS : slot < V_RRATE ? B_UNCERT : slot < V_FRATE ? B_RAIN : B_FIREFLY;
			std::snprintf(name, sizeof(name), "%s %s", kBrainCodes[b], d.name);
		}
		else
			std::snprintf(name, sizeof(name), "%s", d.name);
		if (el < 0)
			std::snprintf(pre, sizeof(pre), "*");
		else
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
		std::snprintf(key, sizeof(key), "%s_%s", pre, kVoiceKeys[slot]);
		m.set(key, pre, name, el < 0 ? kStarRef + slot : vp(el, slot), d.min, d.max, stepped(d));
		return true;
	}
	if (!machine)
		return false;
	if (isSpxSlot(slot)) {  // (2026-11-05, son)
		const ParamDef& d = kSpaceParams[slot - kSpxSlot];
		m.set(kSpxKeys[slot - kSpxSlot], "", d.name, spxId(slot - kSpxSlot), d.min, d.max, stepped(d));
		return true;
	}
	if (slot == kRateSlot)
		m.set("RATE", "", "RATE", kRateId, 0.f, core::kRates - 1.f, true);
	else if (slot >= kE) {
		const ParamDef& d = kExtParams[slot - kE];
		m.set(kExtKeys[slot - kE], "", d.name, extId(slot - kE), d.min, d.max, stepped(d));
	}
	else {
		const ParamDef& d = kGlobalParams[slot - kG];
		m.set(kGlobalKeys[slot - kG], "", d.name, gp(slot - kG), d.min, d.max, stepped(d));
	}
	return true;
}
/// The slot encoder `enc` of page `page` turns when the voice has brain
/// `brain` (the first page of SOURCE follows the brain), -1 = none.
inline int pageSlotOf(int page, int enc, int brain) {
	if (page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
		return -1;
	int slot = kPageSlots[page][enc];
	if (slot >= kBrainSlot)
		return kBrainParams[brain < 0 ? 0 : (brain >= B_COUNT ? B_COUNT - 1 : brain)][(slot - kBrainSlot) % 6];
	return slot;
}
/// What encoder `enc` of page `page` turns for voice `voice` whose brain is
/// `brain`, as a target of the jacks and a cell of the editor of the panel
/// (the same key, prefix and ref as the ModTable's). False = nothing there,
/// or the MOD of a stage (kStepMod: the editor's own ref).
inline bool describeControl(int page, int enc, int voice, int brain, core::ModTarget& m) {
	const int slot = pageSlotOf(page, enc, brain);
	if (!describeSlot(slot, voice, m, true))
		return false;
	if (brain >= B_CELLS && slot >= V_SLEN && slot < V_LEVEL)  // (lot 2512, machines) the brain's own words
		std::snprintf(m.name, sizeof(m.name), "%s %s", kBrainCodes[brain < B_COUNT ? brain : B_COUNT - 1], brainDef(brain, slot).name);
	return true;
}

/// What a MOD jack can aim at: every control the tabs show, for the voice
/// chosen ("*"), for each voice ("1".."8"), and the machine's; the first page
/// of SOURCE shows the six controls of the brain a voice has: the table lists
/// the four brains' (their names after the brain: "Un Rate").
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1, [](int, int, int, core::ModTarget&) { return false; });  // the tabs, then each control below
		for (int pg = 1; pg <= kTabs.total(); pg++) {
			int tab = kTabs.tabOf(pg);
			int list[48], n = 0;
			for (int e = 0; e < push::kEncoders; e++) {
				int slot = kPageSlots[pg][e];
				if (slot >= kBrainSlot) {
					if (slot != kBrainSlot)
						continue;
					for (int b = 0; b < B_CELLS; b++)  // (CELLS, PARROT: controls of these)
						for (int i = 0; i < 6; i++)
							if (kBrainParams[b][i] >= 0)
								list[n++] = kBrainParams[b][i];
				}
				else if (slot >= 0 && slot != kStepMod)  // (ULTIME) the space's settings too
					list[n++] = slot;
			}
			for (int el = -1; el < kVoices; el++)
				for (int i = 0; i < n; i++) {
					core::ModTarget m;
					if (describeSlot(list[i], el, m, el == -1))  // the machine's once
						t.add(m, tab, pg);
				}
		}
		core::insertModAdd(t, "", "", kInsRef, core::TAB_FX, DP_INSERT);  // (ultime v2_b) after all of the above
		// (r2, P1) Each voice's sources' own settings and filter ("3_OWN1", "3_CUT"), after them.
		for (int v = 0; v < kVoices; v++)
			for (int x = 0; x < VX_COUNT; x++) {
				core::ModTarget m;
				char key[16], pre[4];
				std::snprintf(pre, sizeof(pre), "%d", v + 1);
				std::snprintf(key, sizeof(key), "%s_%s", pre, kVxKeys[x]);
				const ParamDef& d = kVxDefs[x];
				m.set(key, pre, d.name, vxId(v, x), d.min, d.max, stepped(d));
				if (x == VX_MODEL) {  // (corrfiltres) a jack of before keeps its span
					m.wideMax = m.max;
					m.max = core::kOwnFiltersOld - 1.f;
				}
				t.add(m, core::TAB_SOURCE, DP_OSC);
			}
		pushshape::addTargets(t, kEditShape, kVoices, kShapeOf, kShapeCount, DP_FILTRE, DP_AMPENV);
		// Appended targets for XL Learn, LIVE, automation and the modulation matrix.
		for (int v = 0; v < kVoices; ++v)
			for (int j = 1; j < 11; ++j) {
				core::ModTarget m;
				char key[16], pre[4];
				std::snprintf(pre,sizeof(pre),"%d",v+1);
				std::snprintf(key,sizeof(key),"%s_%s",pre,bankKeys[j]);
				m.set(key,pre,bankDefs[j].name,vxId(v,VX_BANK+j),0.f,1.f,false);
				t.add(m,core::TAB_SOURCE,DP_OSC);
			}
		t.setNaturals(kCvNaturals, CVN_COUNT, false);
		return &t;
	}();
	return *table;
}

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") ---------------
/// The definition of any Rack id of the controls: the table, RATE, the
/// charter's (Surface::defOf is this).
inline const ParamDef& refDef(int id) {
	if (id == kRateId)
		return kRateDef;
	if (id >= extId(0) && id < extId(E_COUNT))
		return kExtParams[id - extId(0)];
	if (isSpxId(id))
		return kSpaceParams[id - spxId(0)];
	if (isVirtId(id))
		return virtDef(id);  // (ULTIME)
	if (isVxId(id))
		return vxDef(vxOf(id));  // (lot14)
	return paramDef(id);
}
/// (lot14) GateAmt says what it does in the gate of the voice (dew::GateModel).
constexpr const char* gateAmtName(int gate) { return gate == dew::GM_GLOW ? "Memory" : gate == dew::GM_BONGO ? "Ring" : kVxDefs[VX_DEW + DS_AMT].name; }
constexpr bool gateHasAmt(int gate) { return gate == dew::GM_GLOW || gate == dew::GM_BONGO; }
/// (lot14) The pages of the panel's editor: those of kTabs and, for the mouse too, the
/// Push's pages of a voice's own settings (SOURCE SON+, KINDS+PLACE, FILTER 2/2, FX SENDS A-D).
#ifdef PUSHRACK_APP  // Sylve: with the insert of each voice, the LFO of the links and GEN, which only the Push had
constexpr core::TabSet kTabsPanel = {{6, 2, 3, 9, 4, 5, 1, 1}, "CLIMATE"};
constexpr int kPanelPages[] = {DP_CERVEAU, DP_OSC, DP_BODY, DP_AIR, DPX_SONX, DPX_DEW, DP_FILTRE, DPX_FILT, DP_AMPENV, DP_AMPLI, DP_AMPMOD, DP_FX, DP_ECHO, DP_VERB, DP_INSERT,
                               DP_INSERT2, DPX_VINS, DPX_VINS2, DPX_SENDS, DP_DUCK, DP_MOD, DP_CVIN, DP_CVOUT, DPX_LFO, DP_PAS, DP_PASCLIP, DP_PASSTEP, DP_PASCHAIN, DPX_GEN,
                               DP_MACHINE, DP_CLIMAT};
constexpr int kPanelCount = static_cast<int>(sizeof(kPanelPages) / sizeof(int));
static_assert(kPanelCount == 6 + 2 + 3 + 9 + 4 + 5 + 1 + 1, "the pages of the panel and its tabs");
#else
constexpr core::TabSet kTabsPanel = {{6, 2, 3, 7, 3, 4, 1, 1}, "CLIMATE"};
constexpr int kPanelPages[] = {DP_CERVEAU, DP_OSC, DP_BODY, DP_AIR, DPX_SONX, DPX_DEW, DP_FILTRE, DPX_FILT, DP_AMPENV, DP_AMPLI, DP_AMPMOD, DP_FX, DP_ECHO, DP_VERB, DP_INSERT,
                               DP_INSERT2, DPX_SENDS, DP_DUCK, DP_MOD, DP_CVIN, DP_CVOUT, DP_PAS, DP_PASCLIP, DP_PASSTEP, DP_PASCHAIN, DP_MACHINE, DP_CLIMAT};
constexpr int kPanelCount = static_cast<int>(sizeof(kPanelPages) / sizeof(int));
static_assert(kPanelCount == 6 + 2 + 3 + 7 + 3 + 4 + 1 + 1, "the pages of the panel and its tabs");
#endif
/// The flat page of the panel where page `p` is, 0 = none.
constexpr int panelFlat(int p) {
	for (int i = 0; i < kPanelCount; i++)
		if (kPanelPages[i] == p)
			return i + 1;
	return 0;
}
/// The insert of a voice is on this flat page of the panel (the machine's on the others).
constexpr bool panelVoiceInsert(int flat) { return flat > 0 && (flat == panelFlat(DPX_VINS) || flat == panelFlat(DPX_VINS2)); }
/// The setting of a voice (VoiceExtra) at encoder `enc` of such a page, -1 = none. SON+
/// repeats the filter of FILTER 2/2 on the Push: the panel puts the mode and the glide there.
constexpr int panelVx(int page, int enc) {
	if (page == DPX_SONX)
		return enc >= 1 && enc <= 4 ? VX_OWN0 + enc - 1 : enc == 5 ? static_cast<int>(VX_VMODE) : enc == 6 ? static_cast<int>(VX_GLIDE) : -1;
	if (page != DPX_FILT && page != DPX_DEW)
		return -1;
	const int slot = kXPageSlots[page - DPX_FIRST][enc];
	return slot >= kVxSlot && slot < kVxSlot + VX_COUNT ? slot - kVxSlot : -1;
}
/// The refs of the editor: the Rack ids of the controls (the table, RATE, the
/// charter's: their ids), then the MOD of the stage under the cursor of each
/// voice (PAS encoder 8; no Rack param).
constexpr int kEditStepMod = spxId(SX_COUNT);  // (2026-11-05, son) after the space's settings
/// (2026-11-04) PAS 4/4 CHAIN: Next (0 none, 1..8) and Times (bars) of the
/// climate that plays, after the MODs of the stages (no Rack param).
constexpr int kEditChainNext = kEditStepMod + kVoices, kEditChainTimes = kEditChainNext + 1;
/// (2026-11-05) MACHINE encoder 8: AUTO STORE (no Rack param).
constexpr int kEditAutoStore = kEditChainTimes + 1;
/// (2026-11-05) SEND A, SEND B of each voice, then the Duck's ATTACK, HOLD, CURVE (no Rack param).
constexpr int kEditSendA = kEditAutoStore + 1, kEditSendB = kEditSendA + kVoices, kEditDuck = kEditSendB + kVoices;
/// (FINAL) The final batch's settings (FinSet; WRITTEN: one a voice).
constexpr int kEditFin = kEditDuck + 4, kEditWritten = kEditFin + FS_COUNT;
/// (ULTIME) The source of each voice (AMPLI encoder 7), the insert's MIX (FX 6/6 DUCK encoder 8).
constexpr int kEditSource = kEditWritten + kVoices, kEditInsDose = kEditSource + kVoices;
constexpr int kEditRefs = kEditInsDose + 1;
static_assert(kEditRefs <= core::kEditValuesMax, "the refs of the editor fit");
static_assert(kEditRefs <= kVirtId, "virtual ids after the editor's refs");
inline void editMoreText(int ref, float v, char* out, size_t size) {
	const int i = static_cast<int>(std::lround(v)), g = ref - kEditGen, l = ref - kEditLfo;
	if (l == core::ModLfo::K_RATE)
		std::snprintf(out, size, "%s", core::ModLfo::kRateNames[clampi(i, 0, core::ModLfo::kRates - 1)]);
	else if (l == core::ModLfo::K_SHAPE)
		std::snprintf(out, size, "%s", core::ModLfo::kShapeNames[clampi(i, 0, core::ModLfo::kShapes - 1)]);
	else if (l == core::ModLfo::K_SYNC)
		std::snprintf(out, size, "%s", i ? "ON" : "OFF");
	else if (g == GE_STYLE)
		std::snprintf(out, size, "%s", gen::kStyleNames[clampi(i, 0, gen::ST_COUNT - 1)]);
	else if (g == GE_TARGET)
		std::snprintf(out, size, "%s", gen::kTargetNames[clampi(i, 0, gen::GT_COUNT - 1)]);
	else if (g == GE_VOICES)
		std::snprintf(out, size, "%d", i);
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
}
/// The cells of the editor: every page of the eight tabs for each voice (the
/// elements "1".."8"), from the same description as the jacks
/// (describeControl), the names as the Push writes them; SOURCE 1/4 shows the
/// six controls of the brain each voice has (`brains`: the panel rebuilds
/// when one changes, facade::EditorConfig::key); the MOD of the stage under
/// the cursor (PAS); the insert and the two pages of the jacks drawn by Core's
/// pieces; the view of the gate's function (FILTRE: attack, decay).
inline void editorBuild(core::EditorTable& t, const int* brains = nullptr, const int* sources = nullptr, const int* gates = nullptr, const core::EditorLink* link = nullptr, int received = 0) {
	t.build(kTabsPanel, kVoices, [&](int flat, int enc, int v, core::EditCell& c) {
		int brain = brains ? brains[v] : B_STEPS;
		int page = kPanelPages[flat - 1];
		if (page == DPX_SONX && enc == 0) {  // (lot14) the source, as on MIX: its own settings follow it
			page = DP_AMPLI;
			enc = 6;
		}
		const int x = panelVx(page, enc);
		if (x >= 0) {  // (lot14)
			const ParamDef& d = kVxDefs[x];
			const char* name = d.name;
			if (x < VX_FILT)
				name = kOwnMap[clampi(sources ? sources[v] : OS_259, 0, OS_COUNT - 1)].name[x - VX_OWN0];
			else if (x == VX_DEW + DS_AMT && gates)
				name = gateAmtName(gates[v]);
			if (!name[0])
				return false;  // this source has no such setting of its own
			char key[16], pre[4];
			std::snprintf(pre, sizeof(pre), "%d", v + 1);
			std::snprintf(key, sizeof(key), "%s_%s", pre, kVxKeys[x]);
			c.t.set(key, pre, name, vxId(v, x), d.min, d.max, stepped(d));
			c.def = d.def;
			return true;
		}
		if (page == DPX_SENDS && enc < 4) {  // (lot14) the four sends of the voice (A and B: the same cells as on FX)
			static const char* const kKeys[4] = {"SENDA", "SENDB", "SENDC", "SENDD"};
			const char* const names[4] = {core::kSendReverbLabel, core::kSendEchoLabel, core::words::kGrains, core::words::kShimmer};
			char key[16], pre[4];
			std::snprintf(pre, sizeof(pre), "%d", v + 1);
			std::snprintf(key, sizeof(key), "%s_%s", pre, kKeys[enc]);
			c.t.set(key, pre, names[enc], enc < 2 ? (enc ? kEditSendB : kEditSendA) + v : kEditSendC + (enc - 2) * kVoices + v, 0.f, 1.f, false);
			c.def = 0.f;
			return true;
		}
		if (page == DPX_GEN) {
			static const char* const kKeys[GE_COUNT] = {"GEN_STYLE", "GEN_DENSITY", "GEN_GRID", "GEN_SOURCES", "GEN_SPACE", "GEN_VOICES", "GEN_TARGET", "GEN_MUTATE"};
			const gen::Knobs rest;
			const float def[GE_COUNT] = {static_cast<float>(rest.style), rest.density, rest.grid, rest.sources, rest.space, static_cast<float>(rest.voices), 0.f, 0.3f};
			const bool turns = enc == GE_STYLE || enc == GE_VOICES || enc == GE_TARGET;
			c.t.set(kKeys[enc], "", kGenEncNames[enc], kEditGen + enc, enc == GE_VOICES ? 1.f : 0.f,
			        enc == GE_STYLE ? gen::ST_COUNT - 1.f : enc == GE_VOICES ? static_cast<float>(kVoices) : enc == GE_TARGET ? gen::GT_COUNT - 1.f : 1.f, turns);
			c.def = def[enc];
			return true;
		}
		if (page == DPX_LFO) {
			static const char* const kKeys[core::ModLfo::kKnobs] = {"LFO_RATE", "LFO_SHAPE", "LFO_SYNC"};
			if (enc >= core::ModLfo::kKnobs)
				return false;
			c.t.set(kKeys[enc], "", core::ModLfo::kKnobLabels[enc], kEditLfo + enc, 0.f,
			        enc == core::ModLfo::K_RATE ? core::ModLfo::kRates - 1.f : enc == core::ModLfo::K_SHAPE ? core::ModLfo::kShapes - 1.f : 1.f, true);
			c.def = enc == core::ModLfo::K_RATE ? static_cast<float>(core::ModLfo::kRateBar) : 0.f;
			return true;
		}
		if (page >= DP_COUNT)
			return false;
		// (2026-11-04) PAS 2/3 CLIP: LEN is the Length of the Steps (PAS 1/3,
		// encoder 1), the rest is the Push's own.
		if (page == DP_PASCLIP && (enc == 5 || enc == 6)) {  // (FINAL) WRITTEN (the voice's), GRIDRATE
			if (enc == 5) {
				char key[16], pre[4];
				std::snprintf(pre, sizeof(pre), "%d", v + 1);
				std::snprintf(key, sizeof(key), "%s_WRITTEN", pre);
				c.t.set(key, pre, kFinNames[FS_WRITTEN], kEditWritten + v, 0.f, 1.f, true);
			}
			else
				c.t.set(kFinKeys[FS_GRIDRATE], "", kFinNames[FS_GRIDRATE], kEditFin + FS_GRIDRATE, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		}
		if (isFinSlot(pageSlotOf(page, enc, brain))) {  // (FINAL) FX CUT, LINK TO, RACK NRG (the machine's)
			int f = pageSlotOf(page, enc, brain) - kFinSlot;
			int n = kFinSteps[f];
			c.t.set(kFinKeys[f], "", kFinNames[f], kEditFin + f, 0.f, n > 0 ? n - 1.f : 1.f, n > 0);
			c.def = f == FS_FXCUT ? 0.5f : 0.f;
			return true;
		}
		if (page == DP_PASCLIP) {
			if (enc != 1 || !describeControl(DP_PAS, 0, v, brain, c.t))
				return false;
			const ParamDef& d = refDef(c.t.ref);
			c.def = d.def;
			std::snprintf(c.t.name, sizeof(c.t.name), "%s", kClipLabels[1]);
			c.turned = true;
			return true;
		}
		// (2026-11-04) PAS 4/4 CHAIN: Next, Times (the machine's: the same on every voice).
		if (page == DP_PASCHAIN) {
			if (enc == 0) {
				c.t.set("CHAIN_NEXT", "", "Next", kEditChainNext, 0.f, static_cast<float>(kClimates), true);
				c.def = 0.f;
				return true;
			}
			if (enc == 1) {
				c.t.set("CHAIN_TIMES", "", "Times", kEditChainTimes, 1.f, static_cast<float>(core::kChainBarsMax), true);
				c.def = 1.f;
				c.turned = true;  // 64 positions: turned, not listed
				return true;
			}
			return false;
		}
		{  // (2026-11-05) SEND A / SEND B of the voice, the Duck's detail (the machine's)
			int s = pageSlotOf(page, enc, brain);
			if (s == kSendASlot || s == kSendBSlot) {
				char key[16], pre[4];
				std::snprintf(pre, sizeof(pre), "%d", v + 1);
				std::snprintf(key, sizeof(key), "%s_SEND%c", pre, s == kSendASlot ? 'A' : 'B');
				c.t.set(key, pre, s == kSendASlot ? core::kSendReverbLabel : core::kSendEchoLabel, (s == kSendASlot ? kEditSendA : kEditSendB) + v, 0.f, 1.f, false);
				c.def = 0.f;
				return true;
			}
			if (s >= kDuckSlot && s < kDuckSlot + 4) {
				static const char* kKeys[4] = {"DUCKSRC", "DUCKATK", "DUCKHOLD", "DUCKCURVE"};
				c.t.set(kKeys[s - kDuckSlot], "", kDuckSlotNames[s - kDuckSlot], kEditDuck + s - kDuckSlot, 0.f, 1.f, false);
				c.def = 0.f;
				if (s == kDuckSlot)
					c.kind = core::EK_TEXT;  // SOURCE: one here (the kick), shown only
				return true;
			}
		}
		if (pageSlotOf(page, enc, brain) == kSourceSlot) {  // (ULTIME) the source of the voice
			char key[16], pre[4];
			std::snprintf(pre, sizeof(pre), "%d", v + 1);
			std::snprintf(key, sizeof(key), "%s_SOURCE", pre);
			c.t.set(key, pre, "Source", kEditSource + v, 0.f, OS_COUNT - 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (pageSlotOf(page, enc, brain) == kInsDoseSlot) {  // (ULTIME) the insert's MIX (the machine's)
			c.t.set("INSDOSE", "", "InsMIX", kEditInsDose, 0.f, 1.f, false);
			c.def = 1.f;
			return true;
		}
		if (pageSlotOf(page, enc, brain) == kAutoSlot) {  // (2026-11-05) the machine's: the same on every voice
			c.t.set("SCENE_AUTOSTORE", "", "AutoStor", kEditAutoStore, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		}
		if (pageSlotOf(page, enc, brain) == kStepMod) {
			char key[16], pre[4];
			std::snprintf(pre, sizeof(pre), "%d", v + 1);
			std::snprintf(key, sizeof(key), "%s_STEPMOD", pre);
			c.t.set(key, pre, "Mod st", kEditStepMod + v, -64.f, 63.f, true);
			c.def = 0.f;
			c.turned = true;  // 128 positions: turned, not listed
			return true;
		}
		if (!describeControl(page, enc, v, brain, c.t))
			return false;
		const ParamDef& d = refDef(c.t.ref);
		c.def = c.t.ref == kRateId ? static_cast<float>(core::RATE_NORMAL) : d.def;
		std::snprintf(c.t.name, sizeof(c.t.name), "%s", c.t.ref >= 0 && c.t.ref < kGlobalBase ? brainDef(brain, c.t.ref % VP_COUNT).name : d.name);
		// On LYRA the three source controls are continuous, even on the two switch cells.
		if (sources && sources[v] == OS_LYRA && c.t.ref >= 0 && c.t.ref < kGlobalBase) {
			const int fx = lyraFxOf(c.t.ref % VP_COUNT);
			if (fx >= 0) {
				static const char* const names[] = {"Delay", "Dist", "Hyper"};
				std::snprintf(c.t.name, sizeof(c.t.name), "%s", names[fx]);
				c.t.stepped = false;
				c.t.max = 1.f;
				c.def = 0.f;
			}
		}
		if (d.kind == K_NUMBER && d.max - d.min > 8.f)
			c.turned = true;  // a length, a tuning: turned, not listed
		return true;
	});
	for (int v = 0; v < kVoices; v++) {
		char n[4];
		std::snprintf(n, sizeof(n), "%d", v + 1);
		t.setElement(v, n);
	}
	t.setPage(panelFlat(DP_INSERT), core::EP_INSERT, "FX:INSERT");
	t.setPage(panelFlat(DP_INSERT2), core::EP_INSERT2, "FX:INSERT 2");
#ifdef PUSHRACK_APP
	t.setPage(panelFlat(DPX_VINS), core::EP_INSERT, "FX:V INSERT");
	t.setPage(panelFlat(DPX_VINS2), core::EP_INSERT2, "FX:V INSERT 2");
	t.setPage(panelFlat(DPX_LFO), core::EP_CELLS, "MOD:LFO");
	t.setPage(panelFlat(DPX_GEN), core::EP_CELLS, "SEQ:GEN");
#endif
	t.setPage(panelFlat(DP_CVIN), core::EP_CVIN, "MOD:CV IN");
	t.setPage(panelFlat(DP_CVOUT), core::EP_CVOUT, "MOD:CV OUT");
	t.setPage(panelFlat(DP_PASCLIP), core::EP_CELLS, "SEQ:CLIP");
	t.setPage(panelFlat(DP_PASSTEP), core::EP_EMPTY, "SEQ:STEP");  // the stage held, on the Push
	t.setPage(panelFlat(DP_PASCHAIN), core::EP_CELLS, "SEQ:CHAIN");
	for (int v = 0; v < kVoices; v++)
		for (int page : {static_cast<int>(DP_FILTRE), static_cast<int>(DP_AMPENV)})
			t.addView(core::EV_ADSR, panelFlat(page), v, "GATE FUNCTION", vp(v, V_ATTACK), vp(v, V_DECAY), -1, -1);
	t.setPage(panelFlat(DP_AMPENV), core::EP_CELLS, "AMP:AMP ENV");  // (lot 7)
	t.setPage(panelFlat(DP_AMPLI), core::EP_CELLS, "AMP:MIX");
	t.setPage(panelFlat(DP_AMPMOD), core::EP_CELLS, "AMP:DROP+NOISE ENV");
	t.setPage(panelFlat(DPX_SONX), core::EP_CELLS, "SOURCE:ITS OWN");  // (lot14)
	t.setPage(panelFlat(DPX_SENDS), core::EP_CELLS, "FX:ITS SENDS");
	t.setPage(panelFlat(DPX_DEW), core::EP_CELLS, "SOURCE:KINDS+PLACE");
	t.setPage(panelFlat(DPX_FILT), core::EP_CELLS, "FILTER:ITS MODEL");
	for (int v = 0; v < kVoices; v++) {  // (29/12)
		char pre[4];
		std::snprintf(pre, sizeof(pre), "%d", v + 1);
		auto add = [&](const char* suffix, const char* name, int ref, float max, bool step, float def) {
			if (t.count >= core::kEditCellsMax) return;
			core::EditCell cell;
			char key[24];
			std::snprintf(key,sizeof(key),"%s_%s",pre,suffix);
			cell.t.set(key,pre,name,ref,0.f,max,step);
			cell.t.page = cell.page = panelFlat(ref >= kBankEnd ? DP_FX : DPX_SONX);
			cell.t.tab = ref >= kBankEnd ? core::TAB_FX : core::TAB_SOURCE;
			cell.element = v;
			cell.def = def;
			if (step) cell.kind = core::EK_LIST;
			t.c[t.count++] = cell;
		};
		for (int j = 0; j < 11; ++j)
			add(bankKeys[j],bankDefs[j].name,vxId(v,VX_BANK+j),j ? 1.f : RECEIVED + received - 1.f,!j,0.f);
		for (int i = 0; i < 6; ++i) {
			const int ref = fxRef(v,i*10);
			const int pos = link ? clampi(static_cast<int>(link->shown(ref)),0,core::IFX_COUNT-1) : 0;
			const auto& spec = core::insertSpec(core::insertWalk().order[pos]);
			char key[16];
			std::snprintf(key,sizeof(key),"FXFAM%d",i+1);
			add(key,"Effect",ref,core::IFX_COUNT-1,true,0.f);
			std::snprintf(key,sizeof(key),"FXMIX%d",i+1);
			add(key,"Mix",ref+1,1.f,false,1.f);
			for (int j = 0; j < 8; ++j) {
				const auto& d = spec.p[j];
				std::snprintf(key,sizeof(key),"FX%dP%d",i+1,j+1);
				add(key,j < spec.count ? d.name : "-",ref+2+j,d.steps > 1 ? d.steps-1.f : 1.f,d.steps > 0,d.def);
			}
		}
		core::shape::addCells(t, panelFlat(DPX_FILT), v, pre, kEditShape, kShapeOf, kShapeCount);
	}
	t.linkMods(modTable());
}

/// The buttons of the panel's editor (core::EditorLink::act): what the Push
/// does by a button on ROSEE and no encoder turns. `arg` = the voice shown
/// on the panel (its own: the Push's selection does not move). Their state is
/// published (EditorLink::action; a bit a voice for MUTE, SOLO, FREEZE).
enum PanelAction {
	PA_NEW,         // New: the voice re-rolled (its seed)
	PA_NEW_ALL,     // Shift + New: every voice
	PA_DOUBLE,      // Double: the stages of the voice twice
	PA_CLEAR_VOICE, // Delete + its button: its sequence cleared
	PA_COPY_VOICE,  // Duplicate + a button: voice `arg & 15` copied onto voice `arg >> 4`
	PA_MUTE,        // Shift + its button (Track: row 1)
	PA_SOLO,        // Solo + its button (Track: row 2)
	PA_FREEZE,      // Shift + a pad of its column: frozen on its last bar, until again
	PA_PEDAL,       // pedal 1: every voice frozen (the latch of Core)
	PA_ACCENT,      // Accent: every strike of the pads at full velocity
	PA_CATCH,       // Record: catch the last bars / release them
	PA_EXPORT,      // Duplicate + Record (reanalyse 4): the caught bars into every voice's Steps
	PA_FORGET,      // Delete + Record: the catch forgotten
	PA_SOUND,       // + CLIMAT rows 7-6: sound `arg >> 4` into voice `arg & 15`
	PA_FACTORY,     // Browse: factory climate `arg` back into its scene, played
	PA_SELECT,      // the row above the pads: voice `arg` selected (the Push edits it)
	PA_USER_SAVE,   // User: save (the module does it: Surface::userSaveAsked)
	PA_COUNT
};

struct Surface {
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	// --- the controls -------------------------------------------------------------
	State st;
	bool dirty = false;  // the surface moved controls: the module writes them back
	float* knob = st.knob;

	// --- the voices -----------------------------------------------------------------
	Voice voice[kVoices];
	LyraBank lyra;  // (LOT0312) the Lyra-8 the voices that play LYRA share
	struct Run {
		StepsBrain steps;
		UncertBrain unc;
		RainBrain rain;
		FireflyBrain fly;
		CellsBrain cells;    // (lot 2512, machines)
		ParrotBrain parrot;
		Rng rng;
		int brain = -1;  // the brain its state was made for
		float activity = 0.f, pressure = 0.f;
		bool muted = false, solo = false;
		float muteGain = 1.f, level = 0.7f, pan = 0.f, echo = 0.f, space = 0.f;
		int held = 0;                 // pads held on its column
		int heldRow = -1;
		uint8_t padRows = 0;          // (uifin) which rows of its column: a release counts only for a pad held
		bool frozen = false;          // frozen now (Shift + pad, or pedal 1)
		bool latched = false;         // Shift + pad froze it: until Shift + pad again
		uint16_t serial = 0;          // its strikes, numbered (the notes next door)
		bool tied = false;            // the strike now goes on from the one before (a tie)
		int lastDegree = 0, lastRow = 0;  // what it struck last (a TRIG strikes it again)
		bool trigHigh = false;        // the TRIG jack's channel was high
		Loop freeze;
		Pending pend[kPending];
		Played hist[kHistory];
		int histHead = 0, histCount = 0;
		bool parked = false;
		float transportGain = 1.f;
		float gateLeft = 0.f, pitch = 0.f, vel = 0.f;
		int64_t behindTill = -1;  // (lot6) the end of a strike the mute of Core kept silent (play())
		bool gateRetrig = false;  // a strike while the gate was high: one sample low first
		float flash[8] = {};
		float meter = 0.f;
		float scope[48] = {};
		int scopePos = 0, scopeDiv = 0;
		Loop caught;
		float gLevel = 0.7f, gMute = 1.f, gEcho = 0.f, gSpace = 0.f;
		float panL = 0.707f, panR = 0.707f, gL = 0.707f, gR = 0.707f;  // equal power, set at the control rate
		// (ULTIME) SEND A / B held by a lock of the stage struck (until the next
		// strike), and what the block plays (-1: coreFx's own, as before).
		float lockSendA = -1.f, lockSendB = -1.f;
	Stage heard;           // (28/12) the stage struck last, for the panel's knobs: its locks hold until the next strike
	uint8_t heardOff = 0;  // ... those whose condition failed
	bool heardOn = false;
	float lockIns[LI_COUNT] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};  // (r2, D9) 0..1, -1 = none
		std::array<float, kVxTotal - VX_FILT> lockVx = [] {
			std::array<float, kVxTotal - VX_FILT> values{};
			values.fill(-1.f);  // no lock until the first strike
			return values;
		}();
		float foldAmt = 0.f, foldSym = 0.f, foldEnv = 0.f;  // (lot2012 rosee2) the voice's FOLD as it plays this block
		// (lot 0812F, glisse, G2) A stage that slides (Stage::glide): the filter's
		// cutoff and resonance, SEND A / B, from its locks to the next stage's
		// (-1: the voice's own value) over the stage (control()).
		core::GlideClock glide;  // in samples
		int glideStage = -1;
		float gFromVx[3] = {-1.f, -1.f, -1.f}, gToVx[3] = {-1.f, -1.f, -1.f};
		float gFromSend[2] = {-1.f, -1.f}, gToSend[2] = {-1.f, -1.f};
		float sendAUse = -1.f, sendBUse = -1.f;
		int extPlace = EF_AUTO;  // (v1-rosee) EXT: where the newest strike takes its sound (ExtFrom)
	} run[kVoices];
	/// (v1-rosee) The places of EXT the voices take (bit = ExtFrom place, AUTO
	/// resolved): the module reads only these (the voice bus, the slots, the jack).
	uint32_t extWant = 0;
	/// EXT: the place AUTO stands for now (the jack when cabled, else CANOPEE).
	int extResolve(int place) const { return place == EF_AUTO ? (ctx.extWired ? EF_IN : EF_CANOPEE) : place; }
	/// EXT: the name of place `p` ("CANOPEE", "SLOT 3", or the name of the
	/// instrument of that slot when the module gave it: slotName).
	char slotName[16][9] = {};
	void extFromName(int p, char* out, size_t size) const {
		if (p == EF_SPORE) {  // (v2-spore)
			std::snprintf(out, size, "SPORE");
			return;
		}
		if (p >= EF_SLOT1 && p < EF_COUNT) {
			const char* n = slotName[p - EF_SLOT1];
			if (n[0])
				std::snprintf(out, size, "%d:%s", p - EF_SLOT1 + 1, n);
			else
				std::snprintf(out, size, "SLOT %d", p - EF_SLOT1 + 1);
			return;
		}
		std::snprintf(out, size, "%s", kExtFromNames[p >= 0 && p < EF_SLOT1 ? p : 0]);
	}
	/// EXT: the From of voice `v` as the hand set it (its own setting; -1 = AUTO).
	int extFromHand(int v) const {
		float o = st.vx[clampi(v, 0, kVoices - 1)].own[OS_EXT][0];
		return extFromOf(o);
	}
	Space space;

	// --- the climates ------------------------------------------------------------------
	Climate slot[kClimates];  // (patterns32) A1-D8
	bool user[kClimates] = {};
	bool cleared[kClimates] = {};  // Delete + scene: an empty scene (Browse brings a factory climate back)
	// RATE (core/Rate.hpp): ROSEE's own time. The brains, their 1/16 lines, the
	// strikes waiting for a line and the roll count it; a climate still arrives
	// on Core's bar (its MORPH in Core's bars), the echo keeps Core's beat.
	core::RateClock rateClock;
	int rateKnob = core::RATE_NORMAL;      // what the RATE control asks for (the module's RATE param)
	int8_t climateRate[kClimates];  // (patterns32) -1 x 32 (the constructor); the RATE a climate was stored with, -1 = none
	int climate = 0;       // the one that plays (or was last called)
	int pending = -1;      // waiting for the bar
	// (2026-11-04) The chain of the climates (core/SceneChain.hpp, RACINE's
	// gesture): a scene held + another = the first chains to the second after
	// Times bars (a pass is a bar on ROSEE: its voices have lengths of their
	// own and a climate lands on Core's bar line). In the patch ("sceneChain")
	// and the Undo, not in the climates. `chainFrom`: Core's tick the climate
	// that plays came at (a bar line after it ends a pass); `coreNow`: Core's
	// last tick.
	core::SceneChain<kClimates> chain;  // (patterns32)
	int64_t chainFrom = 0, coreNow = 0;
	// (2026-11-02) A scene of Session says "nothing": the brains stop (the
	// voices ring out, the echo and the reverb too; a hand still strikes). Not saved.
	bool resting = false;
	bool wakeOnBar = false;  // an empty climate asked while silent: back as it was on Core's next bar
	// (2026-11-05, the live batch) AUTO STORE, as on the other machines: a
	// climate left keeps what it played (keepLeaving). On for a new ROSEE; a
	// patch saved before it loads with it off (" A 1" in the text). MACHINE
	// encoder 8, the panel's editor; Undo takes a switch back.
	bool autoStore = true;
	// (2026-11-05, sound batch) Each voice's SEND A / SEND B to Push Core's
	// shared reverb / echo, the Duck in detail (FX 6/6: E_DUCK its depth,
	// E_DUCKREL its release, as before). In the Undo and the patch (" F"),
	// not in a climate. What it sends this sample, in volts (shareSends).
	Kept::CoreFx coreFx;
	// (FINAL) The final batch's settings (FinSet): a new ROSEE the better
	// ones; factoryStart() (the start of before) and load() of a patch without
	// " X": those of before.
	Fin fin = Fin::fresh();
	float finValue(int f) const {
		switch (f) {
			case FS_WRITTEN: return fin.written[selected] ? 1.f : 0.f;
			case FS_GRIDRATE: return fin.gridRate ? 1.f : 0.f;
			case FS_FXCUT: return fin.fxCut;
			case FS_LINKSIDE: return static_cast<float>(fin.linkSide);
			case FS_RACKNRG: return static_cast<float>(fin.rackNrg);
			case FS_CHORDS: return static_cast<float>(fin.chordFollow);
			default: return 0.f;
		}
	}
	/// Setting `f` to `v` (WRITTEN: of voice `voice`, -1 = the one selected).
	void finSet(int f, float v, int voice = -1) {
		int n = kFinSteps[f];
		int i = n > 0 ? clampi(static_cast<int>(std::lround(v)), 0, n - 1) : 0;
		switch (f) {
			case FS_WRITTEN: fin.written[voice < 0 ? selected : clampi(voice, 0, kVoices - 1)] = i != 0; break;
			case FS_GRIDRATE: fin.gridRate = i != 0; break;
			case FS_FXCUT: fin.fxCut = clampf(v, 0.f, 1.f); break;
			case FS_LINKSIDE: fin.linkSide = i; break;
			case FS_RACKNRG: fin.rackNrg = i; break;
			case FS_CHORDS: fin.chordFollow = i; break;
			default: break;
		}
	}
	/// An encoder on a setting: a position a detent (FX CUT: 2 % of its way), one entry of Undo a gesture.
	void finTurn(int f, int delta) {
		keepGesture(780 + f, kFinNames[f]);
		float v = finValue(f);
		if (kFinSteps[f] > 0)
			finSet(f, v + (delta > 0 ? 1.f : -1.f));
		else
			finSet(f, v + 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f));
		char t[16];
		finText(f, finValue(f), t, sizeof(t));
		if (f == FS_WRITTEN)
			guide.say("V%d STEPS %s", selected + 1, fin.written[selected] ? "AS WRITTEN" : "LIVE (density)");
		else
			guide.say("%s: %s", kFinNames[f], t);
	}
	static void finText(int f, float v, char* out, size_t size) {
		int i = static_cast<int>(std::lround(v));
		switch (f) {
			case FS_WRITTEN:
			case FS_GRIDRATE: std::snprintf(out, size, "%s", i ? "ON" : "OFF"); break;
			case FS_FXCUT: {
				float hz = fxCutHz(v);
				if (hz <= 0.f)
					std::snprintf(out, size, "off");
				else
					std::snprintf(out, size, "%dHz", static_cast<int>(std::lround(hz)));
				break;
			}
			case FS_LINKSIDE: std::snprintf(out, size, "%s", kLinkSideNames[clampi(i, 0, LS_COUNT - 1)]); break;
			case FS_RACKNRG: std::snprintf(out, size, "%s", i ? "ENERGY" : "OFF"); break;
			case FS_CHORDS: std::snprintf(out, size, "%s", kChordFolNames[clampi(i, 0, CHF_COUNT - 1)]); break;
			default: std::snprintf(out, size, "--"); break;
		}
	}
	/// GRIDRATE: Core's ticks a unit of voice `v`'s brain lasts (6 = a 1/16, as
	/// before; only at Grid 100 %, a clocked brain, the setting on).
	int gridTicks(int v) const {
		if (!fin.gridRate || !locked(v))
			return 6;
		int b = brainOf(v);
		if (b == B_STEPS)
			return kGridDivTicks[gridDivOf(lk(v)[V_SRATE])];
		if (b == B_UNCERT || b == B_CELLS || b == B_PARROT)
			return kGridDivTicks[gridDivOf(lk(v)[V_URATE])];
		return 6;
	}
	core::dyn::Duck duckDyn;
	float coreAL = 0.f, coreAR = 0.f, coreBL = 0.f, coreBR = 0.f;
	float coreCL = 0.f, coreCR = 0.f, coreDL = 0.f, coreDR = 0.f;  // (v1 coherence) buses C, D
	float duckDown = 1.f;  // the gain of the Duck after its attack
	static float duckAttackMs(float x) { return 1.f + 49.f * x * x; }
	static float duckHoldMs(float x) { return 500.f * x * x; }
	static float duckReleaseMs(float x) { return 20.f * core::fast::pow(40.f, clampf(x, 0.f, 1.f)); }  // (r4 perf)
	float duckRelFor = -1.f, duckRelMs = 20.f;  // the release last worked out (process)
	// Each climate as it was stored BY HAND (a hold of its button, Duplicate +
	// it, a factory climate of Browse brought into it), apart from what AUTO
	// STORE keeps: Select + its button brings that copy back (reloadScene). In
	// the Undo and the patch; a patch from before: the climates as saved.
	Climate hand[kClimates];
	bool handHas[kClimates] = {};
	int8_t handRate[kClimates];  // (patterns32) -1 x 32 (the constructor)
	bool reloadPending = false;  // a reload waits for the bar: its entry of Undo is made
	// FILL held (Shift + Accent, every view) or the rack FILL (Session): the
	// weather and the density of every voice pushed up while held, back after.
	bool fillHeld = false, rackFillOn = false;
	bool fillOn() const { return fillHeld || rackFillOn; }
	// A voice button held (Note, Track) + scene button 1-4 = its brain.
	int voiceHeld = -1;
	// Clip on a voice that is not Steps: the first stage tapped asks, the
	// second makes it Steps (the brain is not lost by surprise). -1 = none asked.
	int stepsAsk = -1;
	bool sceneTurned[kClimates] = {};  // (patterns32) by climate; a scene held + encoder 1 / 2 (its chain): no store, no recall
	struct Morph {
		bool on = false;
		double t = 0.0, dur = 1.0;
		bool switched = false;
		int target = -1;
		Climate from, to;
		float wrote[kParamCount] = {};  // the controls as the glide left them: another value is the hand's
	} morph;

	// --- the Push ---------------------------------------------------------------------------
	int selected = 0;
	int page = PAGE_NOTE;
	int devPage = DP_NONE;  // the tab shown (0 = none): the pads stay those of `page`
	core::TabNav nav;
	int consoleParam = V_DENSITY;
	float ext[E_COUNT];     // the controls added with the charter (Rack params after RATE)
	float spx[SX_COUNT];    // (2026-11-05, son) the space's settings (Rack params after the MOD amounts)
	bool deleteHeld = false, duplicateHeld = false, muteHeld = false, soloHeld = false, repeatHeld = false;
	core::RecTaps recTaps;  // (2026-11-04) STEP REC: Delete alone = rest, Duplicate alone = tie
	push::NotePlaces places;  // (clavier) the pads that hold a note of a MIDI keyboard
	bool fixedHeld = false;
	bool recordHeld = false, recordUsed = false, accent = false;
	int rollRate = 4;  // index of core::kRepeatRateTicks: 1/16
	float sceneHeld[kClimates];  // (patterns32) by climate, -1 x 32 (the constructor)
	bool sceneUsed[kClimates] = {};
	unsigned storeSerial[kClimates] = {};  // (2026-11-04) the Undo's serial after a hold stored (unstore()), 0 = the hold stored nothing
	uint16_t touched = 0;
	int touchParam = -1;         // what the pads show as bars, -1 = nothing
	float touchLinger = 0.f;
	bool stripTouched = false;
	float stripRest;
	bool shift = false;
	// CLIP page: the grammar of the steps (core/StepGrammar.hpp) on the Steps of
	// the voice selected.
	int cursor = 0;            // the stage under the cursor (REST, TIE, the notes on the encoders)
	int stepHeld = -1;         // the stage held, -1 = none
	float stepHeldFor = 0.f;
	bool stepEdited = false;   // the stage held was changed (its release does not erase it)
	bool stepCreated = false;  // the stage held was written by its press
	int dupSource = -1;        // Duplicate + a stage: the one copied
	int keyOctave = 0;         // the keyboard of rows 4-1, octaves
	int pen = 0;               // the degree a tapped stage gets (the last key, the last note turned)
	bool stepRec = false;      // Record with the clock stopped, in Clip: STEP REC
	bool recKept = false;
	core::Guide guide;
	core::UndoStack<Kept, 16> undo;  // (lot 1512, verrous) the conditions of the locks took Kept past 1 MB (10 levels): 16 as before
	Kept scratch;
	// The assignable jacks (core/ModIn.hpp): what is assigned (mod.a, in the
	// Undo, not in the climates nor the bank), the volts at the jacks, the
	// learn gesture. The controls as they play (`live`, Rack ids) are written
	// at each block while a cabled jack has a target; the rest of the time the
	// engine reads the controls themselves (exactly the sound of before).
	core::ModIn mod;
	core::CvFrame cvFrame;
	float live[kBankEnd] = {};  // (ULTIME) + the virtual ids (VirtCtl) and the space's settings; (v2_b) + the insert's
	// (ultime v2_b) The places of the insert's table a jack plays this block (-1 = none).
	int insModPlace[core::kModIns + core::kModRoutes] = {};
	int insModCount = 0;
	bool liveOn = false;
	float densityShown = 0.f;  // the density of the voice chosen (CV OUT DENSITY)
	bool cvPage() const { return devPage == DP_CVIN || devPage == DP_CVOUT; }
	// The insert (core/Insert.hpp): an effect of the house on the sound of the
	// machine, PRE (on the dry voices; the echo and the reverb take the voices
	// as they are, in parallel) or POST (at the output). Each climate keeps its own.
	core::Insert ins;
	// (v1-rosee) The insert of each voice (FX V INSERT, V INSERT 2: the voice
	// selected's): the same house insert, on the voice before its level, its pan
	// and its sends (its VOICE output takes it too). Mono in; a stereo effect
	// makes the voice stereo and its pan a balance. One place (no PRE / POST).
	// None chosen (every patch of before): the voice as it was, to the sample,
	// nothing run. The player's, as the jacks: in the Undo and the patch
	// ("voiceInserts"), not in a climate (eight inserts in each of 64 climates
	// and sixteen levels of Undo weigh too much); the machine's insert (INSERT)
	// stays the climates'.
	core::Insert vins[kVoices];
	int voiceSlot[kVoices] = {6,6,6,6,6,6,6,6}; // slots 1..6 followed by A and B
	void takeLastInsert(int v, int f) {
		if (!f) return;
		for (int i = 0; i < 6; ++i) {
			float& first = st.vx[v].bank[CHAIN+10*i];
			if (first == f) first = 0.f;
		}
	}
	bool vinsPage() const { return devPage == DPX_VINS || devPage == DPX_VINS2; }
	int insSub() const { return devPage == DP_INSERT2 || devPage == DPX_VINS2 ? 1 : 0; }
	core::Insert& insShown() { return vinsPage() ? vins[selected] : ins; }
	const core::Insert& insShown() const { return vinsPage() ? vins[selected] : ins; }
	core::Doze spaceDoze;  // (r4 perf) the space asleep in silence (core/Doze.hpp)
	// (units of the machine: 1 = 5 V; the floor stays tiny: 2e-5 = -134 dBFS)
	bool ranBefore = false;  // (fusion) the clock ran at the last sample: Stop = its fall
	// (FIX2) The Stop's flush inside a 5 ms dip of the insert's path: LIMIT emptied
	// at once jumped 2.50 V (x8 the usual), AMP 1.35 V, LP 101 1.13 V.
	float stopDip = 1.f;
	int stopDipPhase = 0;  // 0 none, 1 going down (the flush at the bottom), 2 coming back
	bool insPage() const { return devPage == DP_INSERT || devPage == DP_INSERT2 || vinsPage(); }
	// (2026-10-26) The V/OCT jack (Rosee.cpp, next to TRIG): channel n = the
	// pitch of voice n at each of its strikes, whoever strikes it (its brain,
	// TRIG, a pad); a mono cable = voice 1, as TRIG; a channel absent = that
	// voice keeps its brain's note. Taken at the strike (a sample and hold: the
	// voices have no glide; a slide or a tie takes it again). VO_REPLACE: the
	// jack's pitch instead of the brain's note (0 V = C4, OCTAVE and TUNE of the
	// voice left aside); VO_TRANSPOSE: added to the brain's note (1 V = an
	// octave). The mode is the module's (its right click menu), saved in the
	// patch ("vOctMode"), not in the climates nor in Undo. No cable (0
	// channels): nothing changes, to the sample.
	int vOctChannels = 0;
	float vOct[kVoices] = {};
	int vOctMode = VO_REPLACE;
	bool vOctFollows(int v) const { return v >= 0 && v < vOctChannels; }
	/// The jack read by the module at each sample: `channels` (0 = no cable).
	void setVOct(int channels, const float* volts) {
		vOctChannels = clampi(channels, 0, kVoices);
		for (int v = 0; v < vOctChannels; v++)
			vOct[v] = volts[v];
	}
	/// The pitch voice v strikes (semitones from C4) when it follows the jack.
	float vOctSemis(int v, float brainSemis) const {
		float s = 12.f * vOct[v] + (vOctMode == VO_TRANSPOSE ? brainSemis : 0.f);
		return clampf(s, -60.f, 67.f);  // MIDI 0..127
	}

	// --- time ----------------------------------------------------------------------------------
	float rate = 48000.f;
	core::shape::Dirt vdirt[kVoices];     // (lot2012 rosee2) the FOLD of each voice (core/MeloFold.hpp); (29/12) and its drive, each before or after its filter
	core::shape::Envs venv[kVoices];      // (29/12) the envelope of its filter and the one over its volume
	core::shape::Set vshape[kVoices];     // (29/12) what they play this block
	// (lot2012 rosee2) The voice's full scale for the fold, in its units (1 = 5 V): 0.5. ROSEE's
	// voices peak at 0.5 to 1.7 in the factory climates, a lone OPEN strike at 0.1: at 1 (CANOPEE's
	// 5 V) a quiet voice never reached the folds and FOLD only raised it (the level rider's 0.25).
	float foldScale = 0.5f;
	core::SepFade sepFade[kVoices];  // (v1 coherence) a voice's own jack: out of the mix over 4 ms
	int64_t now = 0;
	int blockPos = 0;
	int64_t lastTick = 0, tickSample = 0;
	int64_t coreAt = 0;    // the sample of Core's last tick (coreNow)
	int64_t lineNow = -1;  // the last 1/16 line of ROSEE's own time
	bool hadTick = false;
	double tickAcc = 0.0;
	int64_t ownTick = 0;
	Ctx ctx;
	float weatherS = 0.3f, day = 0.5f;
	b281::Generator dayGen;
	float frameLeft = 0.f, viewLeft = 0.f;
	push::PadState frame[push::kPadCount];
	int padChanges = 0;  // pads that changed at the frames since the counter was read (tests)
	float dcL = 0.f, dcR = 0.f, dcInL = 0.f, dcInR = 0.f;
	float syncR = 0.f;
	uint32_t strikes = 0;  // every strike heard, for the tests

	View views[2];
	std::atomic<int> viewFront{0};
	// (2026-10-26) The panel's edits of the sequencer (UI thread pushes, the
	// audio thread takes: takePanelEdits()).
	SpscQueue<PanelEdit, 64> panelEdits;
	// (2026-10-26) The editor of the panel (core/Editor.hpp): what it asks
	// (takeEditorAsks), what it shows (publishEditor, from publish()).
	core::EditorLink editor;
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument's bank)

	Surface() {
		for (int i = 0; i < kClimates; i++) {  // (patterns32) the 32 (an initializer of eight left 24 at 0)
			climateRate[i] = handRate[i] = -1;
			sceneHeld[i] = -1.f;
			cleared[i] = i >= 8;  // B-D: empty
		}
		for (int i = 0; i < 8; i++)
			factoryClimate(i, slot[i], r2.dewWarm);  // (lot0712) a new ROSEE: Morning dew at 0.3
		stripRest = push::stripValue(8192);
		for (int i = 0; i < kParamCount; i++)
			st.knob[i] = paramDef(i).def;
		for (int e = 0; e < E_COUNT; e++)
			ext[e] = kExtParams[e].def;
		for (int x = 0; x < SX_COUNT; x++)
			spx[x] = kSpaceParams[x].def;
		// (2026-11-05, the owner: "every machine starts empty") A new ROSEE (and
		// Initialize) plays nothing: its eight scenes empty (the factory climates
		// are in Browse; slot[] keeps them for a patch saved before, which loads
		// them as it played), its brains silent, the display says how to fill it.
		for (bool& c : cleared)
			c = true;
		// (30/12) Its stages too: every one was on, and struck by the eight voices once it woke.
		for (Sequence& q : st.seq)
			for (Stage& x : q.st)
				x.on = false;
		for (int v = 0; v < kVoices; v++) {
			st.seed[v] = v + 1;
			st.sound[v] = -1;
			vk(v)[V_GRID] = 1.f;
		}
		resting = true;
		climate = 0;
		plonk::factoryPresets();  // built here, not on the audio thread (Browse)
		weatherS = g(G_WEATHER);
		modTable();  // built here, not on the audio thread
		racine::warmTables();  // (lot 0812C live, D5) RACINE's bodies' tables (its sources), not on the audio thread
		editor.showChains(true);  // (2026-11-04) its scenes chain (core/SceneChain.hpp)
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, kVoices, kAppWords, AW_COUNT);
		editor.steps.element = true;  // a line = a voice
		editor.steps.lockKey = [](int v, int i) { return kAppKey * (v + 1) + i; };
#endif
		nav.lastTab = core::TAB_PLUS;  // (ULTIME) a new ROSEE: the first Device opens + CLIMAT
		setSampleRate(48000.f);
		for (auto& p : frame)
			p = push::PadState();
	}

	/// (2026-11-05) Where a slot of SEND A / B (the selected voice) or of the Duck lives; null: SOURCE (one here).
	float* coreFxSlotPtr(int slot) {
		if (slot == kSendASlot)
			return &coreFx.sendA[selected];
		if (slot == kSendBSlot)
			return &coreFx.sendB[selected];
		if (slot == kSendCSlot)  // (v1 coherence)
			return &coreFx.sendC[selected];
		if (slot == kSendDSlot)
			return &coreFx.sendD[selected];
		if (slot == kDuckSlot + 1)
			return &coreFx.duckAttack;
		if (slot == kDuckSlot + 2)
			return &coreFx.duckHold;
		if (slot == kDuckSlot + 3)
			return &coreFx.duckCurve;
		return nullptr;
	}
	float* coreFxRef(int ref) {
		if (ref >= kEditSendA && ref < kEditSendA + kVoices)
			return &coreFx.sendA[ref - kEditSendA];
		if (ref >= kEditSendB && ref < kEditSendB + kVoices)
			return &coreFx.sendB[ref - kEditSendB];
		float* d[4] = {&coreFx.duckSource, &coreFx.duckAttack, &coreFx.duckHold, &coreFx.duckCurve};
		return d[clampi(ref - kEditDuck, 0, 3)];
	}
	void coreFxColumn(int slot, char* out, size_t size) const {
		Surface* self = const_cast<Surface*>(this);
		if (slot == kDuckSlot) {
			std::snprintf(out, size, "KICK");
			return;
		}
		float v = *self->coreFxSlotPtr(slot);
		if (slot == kDuckSlot + 1)
			std::snprintf(out, size, "%.1fms", static_cast<double>(duckAttackMs(v)));
		else if (slot == kDuckSlot + 2)
			std::snprintf(out, size, "%.0fms", static_cast<double>(duckHoldMs(v)));
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
	}
	void setSampleRate(float sr) {
		if (sr == rate && space.sampleRate == sr)
			return;
		rate = sr;
		for (Voice& v : voice)
			v.setSampleRate(sr);
		space.setSampleRate(sr);
		lyra.setSampleRate(sr);  // (LOT0312)
		ins.setSampleRate(sr);
		for (core::Insert& vi : vins)  // (v1-rosee)
			vi.setSampleRate(sr);
		duckDyn.setSampleRate(sr);
		genMatch.setRate(sr);  // (r2)
		genCheck.setRate(sr);  // (v10, pass 2)
		liveKl.setRate(sr);  // (r4)
		liveKr.setRate(sr);
		liveK = 1.0 / (2.0 * (sr > 1000.f ? sr : 48000.f));
	}

	// =====================================================================================
	// Controls
	// =====================================================================================
	float* vk(int v) { return st.knob + v * VP_COUNT; }
	const float* vk(int v) const { return st.knob + v * VP_COUNT; }
	float g(int p) const { return st.knob[gp(p)]; }
	/// The controls as they play: the knobs, and over them the MOD jacks
	/// (core/ModIn.hpp) while one is cabled and has a target.
	const float* lk(int v) const { return (liveOn ? live : st.knob) + v * VP_COUNT; }
	float lg(int p) const { return liveOn ? live[gp(p)] : st.knob[gp(p)]; }
	float lx(int e) const { return liveOn ? live[extId(e)] : ext[e]; }
	int lxi(int e) const { return static_cast<int>(std::lround(lx(e))); }
	int lrate() const { return liveOn ? clampi(static_cast<int>(std::lround(live[kRateId])), 0, core::kRates - 1) : rateKnob; }
	int vi(int v, int p) const { return static_cast<int>(std::lround(lk(v)[p])); }
	int brainOf(int v) const { return clampi(vi(v, V_BRAIN), 0, B_COUNT - 1); }
	void set(int id, float value) {
		const ParamDef& d = paramDef(id);
		value = clampf(value, d.min, d.max);
		if (stepped(d))
			value = std::round(value);
		if (st.knob[id] != value) {
			st.knob[id] = value;
			dirty = true;
			checkStop();  // (v10, pass 2) the hand's own level is not taken back
		}
	}
	/// The encoder law of the house: 2 % of the travel per step (a tenth with
	/// `fine`); a stepped control one position per turn event. Any id the
	/// module knows: a control of the table, RATE, one added with the charter.
	/// (v10) The setting heard for a voice's control: the source's own one when it
	/// is set (a GEN sets them: it plays in the place of the voice's control, so
	/// Timbre, ModRat, Mod Indx and Symmtry were dead on Note, SOURCE and FILTRE
	/// after a GEN and alive on SOURCE SON+, v8), else the control itself.
	int heardId(int id) const {
		if (id < 0 || id >= kGlobalBase)
			return id;
		int v = id / VP_COUNT, p = id % VP_COUNT, src = clampi(st.src[v], 0, OS_COUNT - 1);
		for (int j = src == OS_EXT ? 1 : 0; j < 4; j++)
			if (kOwnMap[src].param[j] == p && st.vx[v].own[src][j] >= 0.f)
				return vxId(v, VX_OWN0 + j);
		return id;
	}
	void nudge(int id, int delta, bool fine = false) {
		id = heardId(id);  // (v10)
		const ParamDef& d = defOf(id);
		float v = valueOf(id);
		if (stepped(d))
			setId(id, core::families::stepsValue(d.kind == K_SWITCH ? d.steps : nullptr, d.min, d.max, v, delta, fine));  // (familles)
		else
			setId(id, v + (d.max - d.min) * 0.02f * delta * (fine ? 0.1f : 1.f));
	}
	/// The definition, the value and the setting of any Rack id of the module:
	/// the table (0..kParamCount-1), RATE (kRateId), the extra controls (extId).
	static bool isExt(int id) { return id >= extId(0) && id < extId(E_COUNT); }
	static const ParamDef& defOf(int id) {
		if (id == kRateId)
			return kRateDef;
		if (isExt(id))
			return kExtParams[id - extId(0)];
		if (isSpxId(id))
			return kSpaceParams[id - spxId(0)];
		if (isVirtId(id))
			return virtDef(id);  // (ULTIME)
		if (isInsId(id))
			return insDef(id);  // (ultime v2_b)
		if (isVxId(id))
			return vxDef(vxOf(id));  // (r2, P1)
		return paramDef(id);
	}
	/// (ultime v2_b) An insert id: its effect and setting (false: an empty place).
	static bool insAt(int id, int& fx, int& k) { return isInsId(id) && core::insertModAt(id - kInsRef, fx, k); }
	/// (ULTIME) Where a virtual id lives (VirtCtl); the source: null (an int8).
	float* virtPtr(int id) {
		int i = id - kVirtId;
		if (i >= VI_SENDA0 && i < VI_SENDB0)
			return &coreFx.sendA[i - VI_SENDA0];
		if (i >= VI_SENDB0 && i < VI_DUCKATK)
			return &coreFx.sendB[i - VI_SENDB0];
		if (i == VI_DUCKATK)
			return &coreFx.duckAttack;
		if (i == VI_DUCKHOLD)
			return &coreFx.duckHold;
		if (i == VI_DUCKCURVE)
			return &coreFx.duckCurve;
		if (i == VI_INSDOSE)
			return &ins.s.mix;
		return nullptr;
	}
	float virtValue(int id) const {
		int i = id - kVirtId;
		if (i >= VI_SOURCE0 && i < VI_SENDA0)
			return static_cast<float>(st.src[i - VI_SOURCE0]);
		float* p = const_cast<Surface*>(this)->virtPtr(id);
		return p ? *p : 0.f;
	}
	float valueOf(int id) const {
		if (isVirtId(id))
			return virtValue(id);  // (ULTIME)
		if (isVxId(id))
			return vxValue(vxVoiceOf(id), vxOf(id));  // (r2, P1)
		{
			int fx, k;
			if (insAt(id, fx, k))
				return ins.s.p[fx][k];  // (ultime v2_b)
		}
		if (id == kRateId)
			return static_cast<float>(rateKnob);
		if (isExt(id))
			return ext[id - extId(0)];
		if (isSpxId(id))
			return spx[id - spxId(0)];
		return id >= 0 && id < kParamCount ? st.knob[id] : 0.f;
	}
	// --- (r1, modulation.md n. 2) Automation beyond the Rack params: the source
	// of a voice, its SEND A / B, the insert's main settings (and the other
	// virtual controls) have lanes of their own, kAutoVirt + their id (saved
	// by id with the lanes: ids that never move, after every Rack param).
	static constexpr int kAutoVirt = 60000;
	static int autoLaneOf(int id) { return isVirtId(id) || isInsId(id) || isVxId(id) ? kAutoVirt + id : -1; }
	static bool autoOwn(int lane) { return lane >= kAutoVirt && (isVirtId(lane - kAutoVirt) || isInsId(lane - kAutoVirt) || isVxId(lane - kAutoVirt)); }
	/// A lane's value, 0..1 of the control's travel.
	float autoGet(int lane) const {
		int id = lane - kAutoVirt;
		const ParamDef& d = defOf(id);
		return d.max > d.min ? clampf((valueOf(id) - d.min) / (d.max - d.min), 0.f, 1.f) : 0.f;
	}
	void autoSet(int lane, float u) {
		int id = lane - kAutoVirt;
		const ParamDef& d = defOf(id);
		setId(id, d.min + (d.max - d.min) * clampf(u, 0.f, 1.f));
		dirty = true;
	}
	/// (r2, bugs.md B2) A lane's default, 0..1 (a double tap gives it back), < 0 = none.
	static float autoDefaultOf(int lane) {
		if (!autoOwn(lane))
			return -1.f;
		int id = lane - kAutoVirt;
		int fx, k;
		if (insAt(id, fx, k)) {  // the insert's own default (insDef has none: its low end)
			const ParamDef& d = defOf(id);
			float def = core::insertSpec(fx).p[k].def;
			return d.max > d.min ? clampf((def - d.min) / (d.max - d.min), 0.f, 1.f) : -1.f;
		}
		const ParamDef& d = defOf(id);
		return d.max > d.min ? clampf((d.def - d.min) / (d.max - d.min), 0.f, 1.f) : -1.f;
	}
	/// (r2, bugs.md B2) A lane's name: "V3 Source", "V3 Send A", "FIL.CUTOFF" (not "PARAM").
	static void autoNameOf(int lane, char* out, size_t size) {
		if (!autoOwn(lane)) {
			std::snprintf(out, size, "%s", "PARAM");
			return;
		}
		int id = lane - kAutoVirt, i = id - kVirtId;
		const ParamDef& d = defOf(id);
		if (isVirtId(id) && i < VI_DUCKATK)
			std::snprintf(out, size, "V%d %s", i % kVoices + 1, d.name);
		else if (isVxId(id))
			std::snprintf(out, size, "V%d %s", vxVoiceOf(id) + 1, d.name);
		else
			std::snprintf(out, size, "%s", d.name);
	}
	/// The same for the lanes as they play: a source's own setting that plays in the place of a
	/// control goes back where that control starts.
	float autoDefaultNow(int lane) const {
		const int id = lane - kAutoVirt;
		if (autoOwn(lane) && isVxId(id)) {
			const int v = clampi(vxVoiceOf(id), 0, kVoices - 1), j = vxOf(id) - VX_OWN0;
			const int src = clampi(st.src[v], 0, OS_COUNT - 1);
			if (j >= 0 && j < 4 && kOwnMap[src].param[j] >= 0 && !(src == OS_EXT && j == 0))
				return clampf(kVoiceParams[kOwnMap[src].param[j]].def, 0.f, 1.f);
		}
		return autoDefaultOf(lane);
	}
	void setId(int id, float value) {
		if (id >= 0 && id < kParamCount) {
			set(id, value);
			return;
		}
		const ParamDef& d = defOf(id);
		value = clampf(value, d.min, d.max);
		if (stepped(d))
			value = std::round(value);
		int ifx, ik;
		if (isVxId(id)) {  // (r2, P1)
			vxSet(vxVoiceOf(id), vxOf(id), value);
			return;
		}
		if (id == kRateId)
			rateKnob = clampi(static_cast<int>(value), 0, core::kRates - 1);
		else if (insAt(id, ifx, ik))  // (ultime v2_b) a main setting of the insert (LIVE)
			ins.s.p[ifx][ik] = core::InsertState::clampSetting(value, core::insertSpec(ifx).p[ik].steps);
		else if (isVirtId(id)) {  // (ULTIME)
			int i = id - kVirtId;
			if (i >= VI_SOURCE0 && i < VI_SENDA0)
				st.src[i - VI_SOURCE0] = static_cast<int8_t>(clampi(static_cast<int>(value), 0, OS_COUNT - 1));
			else if (float* p = virtPtr(id))
				*p = value;
		}
		else if (isExt(id)) {
			dirty |= ext[id - extId(0)] != value;  // (corrjeu) a Rack param too: the module writes it (else the panel's took it back)
			ext[id - extId(0)] = value;
		}
		else if (isSpxId(id)) {
			dirty |= spx[id - spxId(0)] != value;
			spx[id - spxId(0)] = value;
		}
	}
	/// (2026-11-05, son) The space's settings as the engine takes them.
	SpaceExtras spaceExtras() const {
		SpaceExtras x;
		// (v10) HOLD holds while the clock runs: Stop lets the echo die away (v8:
		// a hold left on rang at -41 dB 60 s after Stop); Play holds again.
		x.hold = lspx(SX_HOLD) > 0.5f && clockRuns();
		x.ping = lspx(SX_PING) > 0.5f;
		x.bassRatio = lspx(SX_VBASS);
		x.echoToVerb = lspx(SX_ECHOVERB);
		return x;
	}
	/// (ULTIME) The space's settings, a voice's source, the Duck's detail as
	/// they play (a MOD jack over them; none: the controls themselves).
	float lspx(int x) const { return liveOn ? live[spxId(x)] : spx[x]; }
	float lvirt(int i) const { return liveOn ? live[kVirtId + i] : virtValue(kVirtId + i); }
	int extI(int e) const { return static_cast<int>(std::lround(ext[e])); }

	/// The name of a voice: the starting point it came from.
	void voiceName(int v, char* out, size_t size) const {
		if (st.vx[v].bank[MAIN] > 0) {
			int i = mainRow(v);
			std::snprintf(out,size,"%s",i >= RECEIVED && i-RECEIVED < whole.count.load() ? whole.bank[i-RECEIVED].name : rowName(i));
			return;
		}
		int s = st.sound[v];
		if (s >= 0 && s < S_COUNT)
			std::snprintf(out, size, "%s", kSoundNames[s]);
		else
			std::snprintf(out, size, "voice%d", v + 1);
	}

	// =====================================================================================
	// Climates
	// =====================================================================================
	void capture(Climate& c) const {
		if (&c != &slot[climate]) std::snprintf(c.name, sizeof(c.name), "%s", slot[climate].name);
		for (int v = 0; v < kVoices; v++) {
			std::memcpy(c.v[v], vk(v), sizeof(float) * VP_COUNT);
			c.seq[v] = st.seq[v];
			c.seed[v] = st.seed[v];
			c.sound[v] = st.sound[v];
			c.soundDb[v] = st.soundDb[v];  // (lot 0812B)
			c.src[v] = st.src[v];  // (ULTIME)
		}
		for (int i = 0; i < G_COUNT; i++)
			c.g[i] = g(i);
		c.ins = ins.s;
		c.trim = st.trim;  // (r2)
		c.drawn = st.drawn;
		for (int v = 0; v < kVoices; v++)
			c.vx[v] = st.vx[v];  // (r2, P1)
	}
	/// The step locks on the insert: of the last strike of each voice, not of a climate that left.
	void insLocksOff() {
		for (Run& r : run) {
			r.heardOn = false;
			for (float& x : r.lockIns)
				x = -1.f;
		}
	}
	/// Takes a climate at once (`all`: the controls that are not the
	/// climate's too, for a new module).
	void apply(const Climate& c, bool all = false) {
		insLocksOff();
		for (int v = 0; v < kVoices; v++) {
			std::memcpy(vk(v), c.v[v], sizeof(float) * VP_COUNT);
			if (!(st.seq[v].st[0].dur == c.seq[v].st[0].dur && std::memcmp(&st.seq[v], &c.seq[v], sizeof(Sequence)) == 0)) {
				st.seq[v] = c.seq[v];
				run[v].steps.forgetDice();
			}
			if (st.seed[v] != c.seed[v]) {
				st.seed[v] = c.seed[v];
				run[v].brain = -1;  // its brain starts again from the seed
			}
			st.sound[v] = c.sound[v];
			st.soundDb[v] = c.soundDb[v];  // (lot 0812B)
			st.src[v] = c.src[v];  // (ULTIME)
		}
		for (int i = 0; i < G_COUNT; i++)
			if (all || inClimate(i))
				st.knob[gp(i)] = c.g[i];
		ins.s = c.ins;
		st.trim = c.trim;  // (r2) the climate's trim (heard gliding: trimNow)
		st.drawn = c.drawn;
		levelStop();
		for (int v = 0; v < kVoices; v++)
			st.vx[v] = c.vx[v];  // (r2, P1)
		brainsNow();
		dirty = true;
	}
	/// Under a MOD jack the brains read `live`, written at the next block only: what says
	/// which brain steps, and how, is there at once (a climate that lands on a bar line).
	void brainsNow() {
		if (!liveOn)
			return;
		for (int v = 0; v < kVoices; v++)
			for (int p : {V_BRAIN, V_GRID, V_SLEN})
				live[v * VP_COUNT + p] = vk(v)[p];
	}
	double barSamples() const {
		float bpm = ctx.bpm > 1.f ? ctx.bpm : 120.f;
		// (lot2012 mesure2b) a bar of the rack's meter (4 beats in 4/4, as before; 3 in 3/4)
		return static_cast<double>(core::meter::ticksPerBar()) / core::kPPQN * 60.0 / bpm * rate;
	}
	/// Goes to climate `i` now: the glide of MORPH bars starts. `kept`: an
	/// entry of Undo (a recall by the hand, Session, the panel; the chain's
	/// own changes are none, as on RACINE and CHANT).
	/// (FINAL) `jump`: at once, no glide (Browse, a factory climate, the first
	/// climate of an empty ROSEE: the glide had nothing to come from, and the
	/// sequences switched only half way through it: two silent bars).
	void goClimate(int i, bool kept = true, bool jump = false) {
		core::tempLeave();  // (corrjeu) TEMP
		if (i < 0 || i >= kClimates)
			return;
		if (cleared[i]) {
			guide.say(holdStores(i) ? "SCENE %s: empty (hold=store)" : "SCENE %s: empty", session::sceneTag(i));
			return;
		}
		if (xfActive()) {  // launched with the crossfader between the two
			if (i != climate)
				rackXfadeEnd(core::XF_DROP);
			xfPattern = -1;
		}
		if (xfTaken && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			xfTaken = false;
		if (kept && !reloadPending)
			keepF("climate %s recalled", session::sceneTag(i));
		reloadPending = false;
		energyRef();  // (crash test) the level along ENERGY: measured again for this climate
		forgetAnchors();  // (ULTIME) another climate: its own anchors
		ultWait.op = 0;
		int left = climate;
		bool kept2 = autoStore && keepLeaving();  // (2026-11-05) AUTO STORE: the climate left keeps what it played
		xfTaken = false;  // (2026-11-05) wave 4: the crossfader's TAKE is used (or AUTO STORE is off)
		chain.start(i);  // (2026-11-04) its bars counted from here
		chainFrom = coreNow;
		pending = -1;
		wake();  // a climate ends a silence
		if (climateRate[i] >= 0)
			rateKnob = climateRate[i];  // its RATE (running: from Core's next bar)
		capture(morph.from);
		morph.to = slot[i];
		morph.target = i;
		climate = i;
		double bars = std::round(g(G_MORPH));
		morph.dur = bars * barSamples();
		morph.t = 0.0;
		morph.switched = false;
		morph.on = !jump && morph.dur > 0.0;
		std::memcpy(morph.wrote, st.knob, sizeof(morph.wrote));
		levelStop();  // (corrjeu, S14) the measure was of the climate left
		if (!morph.on) {
			apply(morph.to);
			firstHeard(0.5f * st.trim);
		}
		if (kept2 && left != i)
			guide.say("SC %s kept > SC %s %.8s", session::sceneTag(left), session::sceneTag(i), slot[i].name);
		else
			guide.say("SCENE %s %s", session::sceneTag(i), slot[i].name);
	}
	/// (2026-11-05) The old start of a new ROSEE (before the live batch): the
	/// eight factory climates in the scenes, the first one playing, AUTO STORE
	/// off. The tests written before start from it (oldStart()).
	static Surface* oldStart() {
		Surface* s = new Surface;
		s->factoryStart();
		return s;
	}
	void factoryStart() {
		autoStore = false;
		for (int i = 8; i < kClimates; i++) {  // (patterns32) B-D empty
			slot[i] = Climate();
			cleared[i] = true;
			user[i] = false;
			climateRate[i] = -1;
		}
		for (int i = 0; i < 8; i++) {
			factoryClimate(i, slot[i]);
			cleared[i] = false;
			user[i] = false;
			storeHand(i);  // as a patch of before loads: each climate its own copy
		}
		apply(slot[0], true);
		climate = 0;
		resting = false;
		weatherS = g(G_WEATHER);
		fin = Fin::before();                     // (FINAL) the settings of before
		st.knob[gp(G_MASTER)] = kMasterBefore;  // (FINAL) and its Master
		ultBefore();                             // (ULTIME) EXPERT, New = re-roll, the 259
		r2 = R2::before();                       // (r2)
	}
	/// AUTO STORE: what plays into the climate that plays (the one being left),
	/// as a hold of its button stores it (its RATE too), within the entry of
	/// Undo of the recall. Not while silent, nor an empty scene, nor halfway in
	/// a glide (it never settled). True = kept.
	bool skipLeave = false;  // factoryBack into the climate that plays: nothing kept over it
	bool keepLeaving() {
		if (skipLeave || resting || climate < 0 || climate >= kClimates || cleared[climate] || morph.on)
			return false;
		capture(slot[climate]);
		// (2026-11-05) wave 4: the rack crossfader took the climate that comes:
		// the one left keeps what it played before the hand slid it.
		if (xfTaken && xfTakenFrom == climate) {
			char name[sizeof(slot[climate].name)];
			std::memcpy(name, slot[climate].name, sizeof(name));
			slot[climate] = xfFrom;
			std::memcpy(slot[climate].name, name, sizeof(name));
		}
		climateRate[climate] = static_cast<int8_t>(rateKnob);
		user[climate] = true;  // in the patch from now on
		return true;
	}
	/// AUTO STORE on or off (MACHINE encoder 8, the panel's editor): one entry of Undo.
	void setAutoStore(bool on) {
		if (on == autoStore)
			return;
		keep(on ? "AUTO STORE on" : "AUTO STORE off");
		autoStore = on;
		guide.say("%s", on ? "AUTO STORE: on" : "AUTO STORE: off (hold = store)");
	}
	/// Scene `i` as it is now becomes its copy stored by hand.
	void storeHand(int i) {
		if (i < 0 || i >= kClimates)
			return;
		hand[i] = slot[i];
		handRate[i] = climateRate[i];
		handHas[i] = true;
	}
	/// (2026-11-05) Select + scene button (and Instrument::reloadStoredScene):
	/// climate `i` as it was stored by hand, what AUTO STORE kept since
	/// dropped; one entry of Undo ("S3 RELOADED"). The climate that plays: at
	/// once; another: as a tap would (the next bar, Shift = now). False:
	/// nothing stored there by hand (nothing done).
	bool reloadScene(int i, bool now = false) {
		if (i < 0 || i >= kClimates)
			return false;
		if (!handHas[i]) {
			guide.say("%s: nothing stored by hand", session::sceneTag(i));
			return false;
		}
		keepF("scene %s reloaded", session::sceneTag(i));
		slot[i] = hand[i];
		climateRate[i] = handRate[i];
		cleared[i] = false;
		user[i] = true;
		if (i == climate && !resting) {
			morph.on = false;
			pending = -1;
			reloadPending = false;
			forgetAnchors();
			ultWait.op = 0;
			apply(slot[i]);
			if (climateRate[i] >= 0)
				rateKnob = climateRate[i];
			guide.say("%s RELOADED", session::sceneTag(i));
			return true;
		}
		if (clockRuns() && !now) {
			pending = i;
			reloadPending = true;
			guide.say("%s RELOADED: next bar", session::sceneTag(i));
			return true;
		}
		reloadPending = true;  // the recall below is in the reload's entry
		goClimate(i);
		guide.say("%s RELOADED", session::sceneTag(i));
		return true;
	}
	/// (2026-11-05) Shift + tap on the climate that plays: from its start, now
	/// (its brains from their first stage, its chain counted again; nothing
	/// recalled, no entry of Undo).
	void restartNow() {
		for (Run& r : run) {
			r.steps.reset();
			r.cells.pos = -1;
			r.parrot.reset();
		}
		chain.start(climate);
		chainFrom = coreNow;
		pending = -1;
		reloadPending = false;
		guide.say("%s from the top", session::sceneTag(climate));
	}
	/// (2026-11-05, the live charter) A tap of a scene button (the panel's
	/// cells too): the climate that plays = nothing but the display (a scene
	/// waiting is called off), Shift = from its start; another = as before.
	void sceneTap(int i, bool now) {
		if (i < 0 || i >= kClimates)
			return;
		if (i == climate && !resting && !cleared[i]) {
			if (now)
				restartNow();
			else if (pending >= 0) {
				pending = -1;
				reloadPending = false;
				guide.say("%s stays", session::sceneTag(i));
			}
			else
				guide.say("%s PLAYING  Shift=restart", session::sceneTag(i));
			return;
		}
		if (now)
			goClimate(i);
		else
			askClimate(i);
	}
	// --- silent (2026-11-02) ----------------------------------------------------------
	void rest() {
		for (auto& lane : whole.lane) lane.cancel();
		wakeOnBar = false;
		if (resting)
			return;
		resting = true;
		pending = -1;
		reloadPending = false;
		insLocksOff();
		for (Run& r : run)
			for (Pending& p : r.pend)
				p.used = false;  // what was scheduled is not to strike
		guide.say("ROSEE: silent (a scene = again)");
	}
	/// Out of the silence: the Steps brains from their first stage (on the bar
	/// line, when it comes on the bar).
	void wake() {
		wakeOnBar = false;
		if (!resting)
			return;
		resting = false;
		for (Run& r : run)
			r.steps.reset();
	}
	/// (30/12) SEQ ON of the page, or the first stage written on a ROSEE that never held a scene: it
	/// plays what is under the hands, from the bar. A climate had to be chosen first (SEQ fell back to
	/// OFF), and the scene as it was stored came back over the stages written since.
	void playAgain() {
		if (!resting)
			return;
		if (usedClimates() == 0) {
			const int i = clampi(climate, 0, kClimates - 1);
			capture(slot[i]);
			std::snprintf(slot[i].name, sizeof(slot[i].name), "MINE");
			climateRate[i] = static_cast<int8_t>(rateKnob);
			user[i] = true;
			cleared[i] = false;
			climate = i;
			storeHand(i);
		}
		if (clockRuns())
			wakeOnBar = true;
		else
			wake();
	}
	/// Session's pattern `i`: the scene button's rule; silent, an empty
	/// climate still ends the silence (as it was).
	void sessionClimate(int i) {
		if (i < 0 || i >= kClimates)
			return;
		if (!resting || !cleared[i]) {
			askClimate(i);
			return;
		}
		if (usedClimates() == 0)
			return;  // (FINAL) an empty ROSEE: an empty scene wakes nothing (it stays EMPTY and says so)
		if (clockRuns())
			wakeOnBar = true;
		else
			wake();
	}
	/// The scene button's own rule: on the next bar while the clock runs.
	void askClimate(int i) {
		if (i < 0 || i >= kClimates)
			return;
		if (cleared[i]) {
			guide.say(holdStores(i) ? "SCENE %s: empty (hold=store)" : "SCENE %s: empty", session::sceneTag(i));
			return;
		}
		reloadPending = false;  // (2026-11-05) the hand's own press
		if (clockRuns()) {
			pending = i;
			guide.say("SCENE %s %s: next bar", session::sceneTag(i), slot[i].name);
		}
		else
			goClimate(i);
	}
	/// The switches of a glide (the sequences, the seeds, the sounds, the stepped controls):
	/// while the clock runs on the bar line nearest to its middle (onTick()), else half way.
	/// What the hand changed since the glide began (a stage, a sound, a source...) stays.
	void morphSwitch() {
		insLocksOff();
		morphHands();
		morph.switched = true;
		auto differ = [](const auto& a, const auto& b) { return std::memcmp(&a, &b, sizeof(a)) != 0; };
		for (int v = 0; v < kVoices; v++) {
			for (int i = 0; i < kStagesMax; i++)
				if (differ(st.seq[v].st[i], morph.from.seq[v].st[i]))
					morph.to.seq[v].st[i] = st.seq[v].st[i];
			if (st.seed[v] != morph.from.seed[v])
				morph.to.seed[v] = st.seed[v];
			if (st.src[v] != morph.from.src[v])
				morph.to.src[v] = st.src[v];
			if (st.sound[v] != morph.from.sound[v]) {
				morph.to.sound[v] = st.sound[v];
				morph.to.soundDb[v] = st.soundDb[v];
			}
			constexpr int kX = static_cast<int>(sizeof(VoiceX) / sizeof(float));  // (all floats)
			float x[kX], from[kX], to[kX];
			std::memcpy(x, &st.vx[v], sizeof(x));
			std::memcpy(from, &morph.from.vx[v], sizeof(from));
			std::memcpy(to, &morph.to.vx[v], sizeof(to));
			for (int i = 0; i < kX; i++)
				if (x[i] != from[i])
					to[i] = x[i];
			std::memcpy(&morph.to.vx[v], to, sizeof(to));
		}
		if (!(ins.s == morph.from.ins))
			morph.to.ins = ins.s;
		for (int v = 0; v < kVoices; v++) {
			for (int p = 0; p < VP_COUNT; p++)
				if (stepped(kVoiceParams[p]))
					vk(v)[p] = morph.wrote[v * VP_COUNT + p] = morph.to.v[v][p];
			st.seq[v] = morph.to.seq[v];
			run[v].steps.forgetDice();
			if (st.seed[v] != morph.to.seed[v]) {
				st.seed[v] = morph.to.seed[v];
				run[v].brain = -1;
			}
			st.sound[v] = morph.to.sound[v];
			st.soundDb[v] = morph.to.soundDb[v];  // (lot 0812B)
			st.src[v] = morph.to.src[v];  // (ULTIME) half way, as the sound
		}
		st.trim = morph.to.trim;  // (r2) half way too (heard gliding over 150 ms)
		st.drawn = morph.to.drawn;
		for (int v = 0; v < kVoices; v++)
			st.vx[v] = morph.to.vx[v];  // (r2, P1) half way, as the sources
		ins.s = morph.to.ins;  // the climate's insert, half way (a change fades over 5 ms)
		brainsNow();
	}
	/// A control that is not as the glide left it: the hand has it (an encoder, the strip, the
	/// panel, an automation, a sound loaded), the glide keeps it there.
	void morphHands() {
		for (int id = 0; id < kParamCount; id++)
			if (st.knob[id] != morph.wrote[id]) {
				morph.wrote[id] = st.knob[id];
				if (id < kGlobalBase)
					morph.from.v[id / VP_COUNT][id % VP_COUNT] = morph.to.v[id / VP_COUNT][id % VP_COUNT] = st.knob[id];
				else
					morph.from.g[id - kGlobalBase] = morph.to.g[id - kGlobalBase] = st.knob[id];
			}
	}
	/// Voice `v` written whole while a climate glides in (a MUTATE, a voice copied, a loop into
	/// its stages): it stays as it is.
	void morphVoice(int v) {
		if (!morph.on || morph.switched)
			return;
		for (Climate* c : {&morph.from, &morph.to}) {
			c->seq[v] = st.seq[v];
			c->seed[v] = st.seed[v];
			c->sound[v] = st.sound[v];
			c->soundDb[v] = st.soundDb[v];
			c->src[v] = st.src[v];
			c->vx[v] = st.vx[v];
		}
	}
	void morphStep(double samples) {
		if (!morph.on)
			return;
		morphHands();
		morph.t += samples / morph.dur;
		double t = morph.t >= 1.0 ? 1.0 : morph.t;
		if (!morph.switched && (t >= 1.0 || (t >= 0.5 && !clockRuns())))
			morphSwitch();
		float s = static_cast<float>(t * t * (3.0 - 2.0 * t));
		for (int v = 0; v < kVoices; v++)
			for (int p = 0; p < VP_COUNT; p++) {
				const ParamDef& d = kVoiceParams[p];
				float a = morph.from.v[v][p], b = morph.to.v[v][p];
				vk(v)[p] = morph.wrote[v * VP_COUNT + p] = stepped(d) ? (morph.switched ? b : a) : a + (b - a) * s;
			}
		for (int i = 0; i < G_COUNT; i++) {
			if (!inClimate(i))
				continue;
			const ParamDef& d = kGlobalParams[i];
			float a = morph.from.g[i], b = morph.to.g[i];
			st.knob[gp(i)] = morph.wrote[gp(i)] = stepped(d) ? (morph.switched ? b : a) : a + (b - a) * s;
		}
		dirty = true;
		if (morph.t >= 1.0) {
			morph.on = false;
			firstHeard(st.trim);
		}
	}
	// --- (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp) ----------------
	// Session, Shift + the strip: the hand slides ROSEE from what it played
	// when the hand came (xfFrom) to the climate of rack scene B, as the glide
	// of MORPH bars does, the hand being the time: every voice's controls and
	// the climate's global ones (the weather, the grid, the space) glide, the
	// switches at half way; at half way too, as in the glide: each voice's
	// sequence, seed (its brain starts again) and starting point, the insert.
	// RATE and MORPH stay the player's (they come with the climate when taken).
	Climate xfFrom;        // what played when the hand came
	int xfPattern = -1;    // the climate it goes to, -1 = not crossfading
	float xfX = 0.f;
	bool xfHalf = false;   // the sequences, seeds, insert on B's side
	bool xfTaken = false;  // TAKE: the climate left keeps xfFrom (AUTO STORE)
	int xfTakenFrom = -1;
	int64_t xfDropAt = -1;  // DROP: undo.serial then (an edit since: what plays is the climate's), -1 = TAKE
	bool xfActive() const { return xfPattern >= 0; }
	static float xfMix(float a, float b, float t) { return t <= 0.f ? a : (t >= 1.f ? b : a + (b - a) * t); }
	/// The sequences, the seeds, the starting points and the insert of `c`.
	void xfSwitch(const Climate& c) {
		insLocksOff();
		for (int v = 0; v < kVoices; v++) {
			st.seq[v] = c.seq[v];
			run[v].steps.forgetDice();
			if (st.seed[v] != c.seed[v]) {
				st.seed[v] = c.seed[v];
				run[v].brain = -1;
			}
			st.sound[v] = c.sound[v];
			st.soundDb[v] = c.soundDb[v];  // (lot 0812B)
			st.src[v] = c.src[v];  // (ULTIME)
			st.vx[v] = c.vx[v];    // its filter, FOLD, VOICES, the sources' own settings
		}
		levelStop();  // a match still listening would write the trim over it
		st.trim = c.trim;
		st.drawn = c.drawn;
		ins.s = c.ins;  // a change of effect fades over 5 ms
	}
	/// Audio thread: the hand at `x` between what played (0) and climate `p` (1).
	void rackXfade(int p, float x) {
		if (p < 0 || p >= kClimates || cleared[p]) {
			if (xfActive())
				rackXfade(xfPattern, 0.f);  // B asks nothing of ROSEE: back where it was
			return;
		}
		morph.on = false;  // the hand has the controls (a glide on its way stops where it is)
		if (!xfActive()) {
			capture(xfFrom);
			xfHalf = false;
		}
		xfPattern = p;
		x = clampf(x, 0.f, 1.f);
		xfX = x;
		const Climate& A = xfFrom;
		const Climate& B = slot[p];
		bool half = x >= 0.5f;
		for (int v = 0; v < kVoices; v++)
			for (int k = 0; k < VP_COUNT; k++)
				vk(v)[k] = stepped(kVoiceParams[k]) ? (half ? B.v[v][k] : A.v[v][k]) : xfMix(A.v[v][k], B.v[v][k], x);
		for (int i = 0; i < G_COUNT; i++)
			if (inClimate(i))
				st.knob[gp(i)] = stepped(kGlobalParams[i]) ? (half ? B.g[i] : A.g[i]) : xfMix(A.g[i], B.g[i], x);
		if (half != xfHalf) {
			xfHalf = half;
			xfSwitch(half ? B : A);
		}
		dirty = true;
	}
	/// Audio thread: it ends, core::XF_TAKE (the climate comes, as a tap: its
	/// sound stays, the one left will keep xfFrom), XF_BACK (what played back)
	/// or XF_DROP (as it is).
	void rackXfadeEnd(int how) {
		if (!xfActive())
			return;
		if (how == core::XF_BACK)
			rackXfade(xfPattern, 0.f);
		else if (how == core::XF_TAKE) {
			rackXfade(xfPattern, 1.f);
			xfTaken = climate != xfPattern;  // already there: nothing to keep
			xfTakenFrom = climate;
			xfDropAt = -1;
		}
		else {  // DROP: what is heard stays, the climate left keeps what played before the slide
			xfTaken = climate != xfPattern;
			xfTakenFrom = climate;
			xfDropAt = static_cast<int64_t>(undo.serial);
		}
		xfPattern = -1;
	}
	/// Delete + scene: cleared, as on every machine (the factory climates stay in Browse).
	void clearScene(int i) {
		if (i < 0 || i >= kClimates)
			return;
		keepF("scene %s cleared", session::sceneTag(i));
		cleared[i] = true;
		user[i] = false;
		climateRate[i] = -1;
		handHas[i] = false;  // (2026-11-05) nothing stored by hand any more
		chain.unlink(i);  // (2026-11-04) it chains to nothing any more
		if (pending == i) {
			pending = -1;
			reloadPending = false;
		}
		guide.say("SCENE %s: cleared", session::sceneTag(i));
	}
	/// (lot36) Scene `i` = the sounds that play, every voice on STEPS and without a note.
	void blankScene(int i) {
		if (i < 0 || i >= kClimates)
			return;
		keepF("scene %s: new", session::sceneTag(i));
		Climate& c = slot[i];
		if (morph.on && climate >= 0 && climate < kClimates && !cleared[climate])
			c = slot[climate];
		else
			capture(c);
		for (int v = 0; v < kVoices; v++) {
			c.v[v][V_BRAIN] = static_cast<float>(B_STEPS);
			c.v[v][V_GRID] = 1.f;
			c.v[v][V_SLEN] = 1.f;  // one rest of 16 steps: what the grid writes for nothing
			for (Stage& x : c.seq[v].st)
				x = Stage();
			c.seq[v].st[0].on = false;
			c.seq[v].st[0].dur = 16;
		}
		user[i] = true;
		cleared[i] = false;
		climateRate[i] = static_cast<int8_t>(rateKnob);
		chain.unlink(i);
		storeHand(i);
	}
	/// Duplicate + scene: the climate that plays copied there.
	void copyScene(int i) {
		if (i < 0 || i >= kClimates || climate < 0 || climate >= kClimates)
			return;
		if (resting && cleared[climate]) {
			guide.say("ROSEE: nothing plays to copy");
			return;
		}
		if ((i == climate && !cleared[i]) || resting || morph.on) {  // as it is stored: silent, or on its way there
			copyClimate(climate, i);
			return;
		}
		keepF("scene copied to %d", i + 1);
		capture(slot[i]);
		user[i] = true;
		cleared[i] = false;
		climateRate[i] = static_cast<int8_t>(rateKnob);
		chain.link[i] = chain.link[climate];
		storeHand(i);  // a copy is a store by hand
		guide.say("SCENE %s copied to %s", session::sceneTag(climate), session::sceneTag(i));
	}
	void copySceneFrom(int from, int i) {
		if (from < 0 || from >= kClimates || i < 0 || i >= kClimates || from == i || cleared[from])
			return;
		copyClimate(from, i);
	}
	void copyClimate(int from, int i) {
		keepF("scene copied to %d", i + 1);
		slot[i] = slot[from];
		user[i] = true;
		cleared[i] = false;
		climateRate[i] = climateRate[from];
		chain.link[i] = chain.link[from];
		storeHand(i);  // (2026-11-05) a copy is a store by hand
		guide.say("SCENE %s copied to %s", session::sceneTag(from), session::sceneTag(i));
	}
	// --- the chain of the climates (2026-11-04, core/SceneChain.hpp) -------------------
	/// "CHAIN S1 8 bars > S2", "CHAIN S1: no chain".
	void chainSay(int s) {
		char t[40];
		chain.text(s, true, t, sizeof(t));
		guide.say("CHAIN %s", t);
	}
	/// A scene held + another (or the panel): `from` chains to `to`, the same
	/// pair again = off; `to` < 0 = no chain. One entry of Undo.
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kClimates)
			return;
		if (to < 0 && !chain.chained(from)) {
			chainSay(from);
			return;
		}
		keepF("chain of scene %s", session::sceneTag(from));
		if (to < 0)
			chain.unlink(from);
		else
			chain.toggle(from, to);
		chainSay(from);
	}
	/// Scene button `i` down while another is held: the held one chains to it,
	/// and neither recalls (a hold that stored already: that store taken back).
	bool chainHeld(int i) {
		for (int j = 0; j < kClimates; j++)
			if (j != i && sceneHeld[j] >= 0.f) {
				if (sceneUsed[j])
					unstore(j);
				sceneHeld[j] = -1.f;
				sceneUsed[j] = true;
				chainScenes(j, i);
				return true;
			}
		return false;
	}
	/// The store of a hold that was the start of the chain gesture, taken back
	/// with its entry of Undo (when it is still the last one).
	void unstore(int i) {
		if (undo.serial != storeSerial[i] || !undo.canUndo())
			return;
		captureKept(scratch);
		if (!undo.undo(scratch))
			return;
		// scratch: the state before the store; scene `i` and what plays come back.
		slot[i] = scratch.slot[i];
		user[i] = scratch.user[i];
		cleared[i] = scratch.cleared[i];
		climateRate[i] = scratch.climateRate[i];
		climate = scratch.climate;
		hand[i] = scratch.hand[i];  // (2026-11-05) its copy stored by hand too
		handHas[i] = scratch.handHas[i];
		handRate[i] = scratch.handRate[i];
		levelSpread();
	}
	/// PAS 4/4 CHAIN: encoder 1 Next, encoder 2 Times (bars) of the climate that
	/// plays; one entry of Undo a gesture.
	void chainTurn(int enc, int delta) {
		if (delta == 0 || (enc != 0 && enc != 1))
			return;
		int step = delta > 0 ? 1 : -1;
		if (enc == 0)
			chainSet(0, chain.next(climate) + 1 + step, 800);
		else
			chainSet(1, chain.times(climate) + delta, 801);  // a bar a detent (faster turned faster)
	}
	/// Next (`what` 0: 0 none, 1..8) or Times (1: bars) of the climate that plays.
	void chainSet(int what, int n, int gesture) { chainSetOf(climate, what, n, gesture); }
	/// (2026-11-05) The same for climate `s` (a scene held + encoder 1 / 2).
	void chainSetOf(int s, int what, int n, int gesture) {
		if (s < 0 || s >= kClimates)
			return;
		int next = chain.next(s), times = chain.times(s);
		if (what == 0)
			next = clampi(n, 0, kClimates) - 1;
		else
			times = n;
		core::SceneChain<kClimates> after = chain;
		if (!after.set(s, next, times, core::kChainBarsMax))
			return;
		keepGesture(gesture, "chain");
		chain.copyFrom(after);
		chainSay(s);
	}
	/// (2026-11-05, the live charter) The scene button held, -1 = none.
	int sceneHeldNow() const {
		for (int i = 0; i < kClimates; i++)
			if (sceneHeld[i] >= 0.f)
				return i;
		return -1;
	}
	/// A scene held + encoder 1 = its Next, encoder 2 = its Times (bars); the
	/// others do nothing meanwhile. The hold is then no store (one made is
	/// taken back) and its release recalls nothing.
	void sceneHeldEncoder(int s, int e, int delta) {
		if (sceneUsed[s] && !sceneTurned[s])
			unstore(s);
		sceneUsed[s] = true;
		sceneTurned[s] = true;
		int step = delta > 0 ? 1 : -1;
		if (e == 0)
			chainSetOf(s, 0, chain.next(s) + 1 + step, 802);
		else if (e == 1)
			chainSetOf(s, 1, chain.times(s) + delta, 803);
	}
	/// The words of the editor's CHAIN cells ("S2", "--", "8 bars").
	static bool chainEditText(int ref, float v, char* out, size_t size) {
		int n = static_cast<int>(std::lround(v));
		if (ref >= kEditSendA && ref < kEditDuck + 4) {  // (2026-11-05) SEND A / B, the Duck's detail
			if (ref == kEditDuck)
				std::snprintf(out, size, "KICK");
			else if (ref == kEditDuck + 1)
				std::snprintf(out, size, "%.1fms", static_cast<double>(duckAttackMs(v)));
			else if (ref == kEditDuck + 2)
				std::snprintf(out, size, "%.0fms", static_cast<double>(duckHoldMs(v)));
			else
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			return true;
		}
		if (ref >= kEditSource && ref < kEditRefs) {  // (ULTIME) a source, the insert's MIX
			if (ref == kEditInsDose)
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			else
				std::snprintf(out, size, "%s", kSourceNames[clampi(n, 0, OS_COUNT - 1)]);
			return true;
		}
		if (ref >= kEditFin && ref < kEditRefs) {  // (FINAL)
			finText(ref >= kEditWritten ? FS_WRITTEN : ref - kEditFin, v, out, size);
			return true;
		}
		if (ref == kEditChainNext) {
			if (n > 0 && n <= kClimates)
				std::snprintf(out, size, "%s", session::sceneTag(n - 1));  // (patterns32) "B3"
			else
				std::snprintf(out, size, "--");
			return true;
		}
		if (ref == kEditChainTimes) {
			std::snprintf(out, size, "%d bar%s", n, n == 1 ? "" : "s");
			return true;
		}
		return false;
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `i` holds a climate (a factory
	/// one counts), a copy stored by hand, or a chain starts there. Edited =
	/// the climate that plays (`climate`).
	bool sceneFilled(int i) const { return !cleared[i] || handHas[i] || chain.chained(i); }
	bool holdStores(int i) const { return core::sceneHoldStores(i == climate, sceneFilled(i)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then). True = stored.
	bool holdScene(int i) {
		if (!holdStores(i)) {
			guide.say("%s", core::SceneFullText(i, !cleared[climate]).text);  // Duplicate copies the climate that plays
			return false;
		}
		store(i);
		return true;
	}
	void store(int i) {
		keepF("scene %s stored", session::sceneTag(i));
		capture(slot[i]);
		climateRate[i] = static_cast<int8_t>(rateKnob);  // stored with the RATE that plays
		// (fix4) Named after what plays (capture: the climate's name), a `*` for
		// "stored by hand"; it used to take the factory climate of its place
		// (a GEN stored in scene 5 read "Greenhou", the `*` cut off at 8).
		char base[sizeof(slot[i].name)];
		std::snprintf(base, sizeof(base), "%s", slot[i].name);
		size_t n = std::strlen(base);
		while (n > 0 && (base[n - 1] == '*' || base[n - 1] == ' '))
			base[--n] = 0;
		if (n == 0)
			std::snprintf(base, sizeof(base), "%s", climateRecipe(i).name);
		std::snprintf(slot[i].name, sizeof(slot[i].name), "%.7s*", base);
		user[i] = true;
		cleared[i] = false;
		climate = i;
		storeHand(i);  // (2026-11-05) Select + scene brings this back
		guide.say("SCENE %s stored", session::sceneTag(i));
	}

	// =====================================================================================
	// Time
	// =====================================================================================
	bool clockRuns() const { return ctx.running || !ctx.hasCore; }
	/// ROSEE's own tempo: Core's at its RATE.
	float machineBpm() const { return (ctx.bpm > 1.f ? ctx.bpm : 120.f) * static_cast<float>(core::rateSpeed(rateClock.rate)); }
	/// Ticks of ROSEE's own time a sample, and of Core's (its own clock without Core).
	float ticksPerSample() const { return machineBpm() * 24.f / 60.f / rate; }
	float coreTicksPerSample() const { return (ctx.bpm > 1.f ? ctx.bpm : 120.f) * 24.f / 60.f / rate; }
	float sixteenthSeconds() const { return 15.f / machineBpm(); }
	int swingTicks() const { return static_cast<int>(ctx.swing * machine::kHalfStep); }
	/// Samples from `at` to the next 1/16 line of Core (swing included).
	double samplesToNextLine(int64_t at) const {
		double tps = ticksPerSample();
		double pos = static_cast<double>(lastTick) + static_cast<double>(at - tickSample) * tps;
		int64_t n = static_cast<int64_t>(std::floor(pos / machine::kTicksPerStep));
		for (int k = 0; k < 3; k++) {
			int64_t line = n + k;
			double lt = static_cast<double>(line * machine::kTicksPerStep + core::swingTicks(line, ctx.swing));  // (corr genres) Core's law, eighths too
			if (lt > pos + 1e-9)
				return (lt - pos) / tps;
		}
		return machine::kTicksPerStep / tps;
	}
	/// The Grid of a voice: its own, pulled to 100 % by the Grid of all.
	float gridOf(int v) const {
		float a = clampf(lk(v)[V_GRID], 0.f, 1.f), b = clampf(lg(G_GRID), 0.f, 1.f);
		return a + b * (1.f - a);
	}
	/// Seconds of a unit of the voice's brain: its free unit, a 1/16 of Core
	/// at Grid 100 %, everything in between.
	float unitSeconds(int v) const {
		int b = brainOf(v);
		float freeUnit = 0.125f;
		if (b == B_STEPS)
			freeUnit = 1.f / (0.5f * std::exp2(clampf(lk(v)[V_SRATE], 0.f, 1.f) * 5.f));
		else if (b == B_UNCERT || b == B_CELLS || b == B_PARROT)
			freeUnit = 1.f / (0.5f * std::exp2(clampf(lk(v)[V_URATE], 0.f, 1.f) * 5.f));
		float gr = gridOf(v);
		float onGrid = sixteenthSeconds() * static_cast<float>(gridTicks(v)) / 6.f;  // (FINAL) GRIDRATE: its division
		return freeUnit + (onGrid - freeUnit) * gr;
	}
	static bool clocked(int brain) { return brain == B_STEPS || brain == B_UNCERT || brain == B_CELLS || brain == B_PARROT; }
	bool locked(int v) const { return gridOf(v) >= 0.999f; }

	/// The effective weather: the strip, and the day.
	float weather() const {
		float w = weatherS + energyS + trWeatherS + cvEnergyS;
		if (lg(G_DAY) > 0.5f)
			w += clampf(lg(G_DAYDEPTH), 0.f, 1.f) * (day - 0.5f) * 0.4f;
		return clampf(w, 0.f, 1.f);
	}

	void onTransportReset() {
		rateClock.stop();
		chain.start(climate);  // (2026-11-04) the bars of the chain from Core's first
		chainFrom = coreNow = 0;
		coreAt = now;
		lineNow = -1;
		insLocksOff();
		for (Run& r : run) {
			r.caught.pos = r.freeze.pos = 0.0;  // the loops from their bar line, as the other machines
			r.caught.next = r.freeze.next = 0;
			r.steps.reset();
			r.cells.pos = -1;
			r.parrot.reset();
			for (Pending& p : r.pend)
				p.used = false;
		}
		hadTick = false;
	}

	/// One 24 ppqn tick of Core's clock: Core's grid (the echo's beat, a climate
	/// waiting for the bar), then ROSEE's own time (machineTick()).
	void onTick(int64_t tick, const Ctx& c) {
		ctx = c;
		if (tick % core::kPPQN == 0)
			space.beat();
		if (core::meter::isBarLine(tick) && wakeOnBar)
			wake();  // out of a silence, as it was (2026-11-02)
		coreNow = tick;
		coreAt = now;
		if (morph.on && !morph.switched && core::meter::isBarLine(tick) && morph.t + 0.4 * barSamples() / morph.dur > 0.5)
			morphSwitch();  // the bar nearest to the middle of the glide
		if (core::meter::isBarLine(tick) && ultWait.op)
			ultLand();  // (ULTIME) a GEN / MUTATE waiting for the bar
		if (core::meter::isBarLine(tick) && mutesWait())
			landMutes();  // (r2, J5) the mutes asked for the bar
		if (core::meter::isBarLine(tick) && pending >= 0)
			goClimateOnBar(pending, tick, !reloadPending);
		else if (core::meter::isBarLine(tick))
			chainBar(tick);  // (2026-11-04) the chain of the climates (a hand waiting wins)
		rateClock.ask(lrate(), clockRuns());
		rateClock.onCoreTick(tick, [&](int64_t t) { machineTick(t); });
	}
	/// Climate `i` on the bar line `tick` of Core (its own wait, or Session's
	/// EVERYBODY ON THE BAR), with its RATE: ROSEE's clock starts a bar there.
	void goClimateOnBar(int i, int64_t tick, bool kept = true) {
		if (i < 0 || i >= kClimates)
			return;
		if (cleared[i] && usedClimates() == 0)
			return;  // (FINAL) an empty ROSEE: nothing to wake, nothing to say
		if (cleared[i])
			wake();  // an empty climate on the bar: out of a silence, as it was
		if (climateRate[i] >= 0)
			rateKnob = climateRate[i];
		rateClock.ask(rateKnob, clockRuns());
		rateClock.realign(tick, [&](int64_t t) { machineTick(t); });
		goClimate(i, kept);
	}
	/// (2026-11-04) A bar line of Core with nothing waiting: one pass more of
	/// the climate that plays; after its Times, the climate it chains to, on
	/// this bar, as a tap would bring it (its RATE, its MORPH). Not while
	/// silent, nor to an empty scene.
	void chainBar(int64_t tick) {
		if (!clockRuns() || resting)
			return;
		if (chain.playing != climate) {  // a patch, the Undo: counted from here
			chain.start(climate);
			chainFrom = tick;
		}
		if (tick <= chainFrom)
			return;
		int n = chain.passEnded();
		if (n >= 0 && n != climate && !cleared[n])
			goClimateOnBar(n, tick, false);
	}
	/// The rate that plays (a new one waits for Core's bar).
	int rateNow() const { return rateClock.rate; }
	/// One 24 ppqn tick of ROSEE's own time (Core's at NORMAL).
	void machineTick(int64_t tick) {
		const Ctx& c = ctx;
		lastTick = tick;
		tickSample = now;
		hadTick = true;
		// Repeat held: the pads held strike again at the roll rate.
		if (repeatHeld && page == PAGE_NOTE && tick % core::kRepeatRateTicks[rollRate] == 0)
			for (int v = 0; v < kVoices; v++)
				if (run[v].held > 0 && run[v].heldRow >= 0)
					tapStrike(v, run[v].heldRow, accent ? 1.f : 0.8f);
		int64_t sixteenth;
		if (machine::stepStarts(tick, c.swing, sixteenth)) {
			lineNow = sixteenth;
			onLine();
		}
		// (FINAL) GRIDRATE: a voice locked on another division than the 1/16
		// steps on its own ticks (straight: the swing is the 1/16's).
		for (int v = 0; v < kVoices; v++) {
			int div = gridTicks(v);
			if (div == 6 || tick % div != 0 || !clocked(brainOf(v)))
				continue;
			gridStep(v);
		}
	}

	/// A clocked brain on its line. Frozen, under CATCH or in a CUT of the rack it goes on
	/// unheard: it comes back on the bar, where the other machines are.
	void gridStep(int v) {
		const bool heard = brainRuns(v);
		if (!heard && (!clockRuns() || resting))
			return;
		BrainOut out;
		BrainIn in = brainIn(v);
		if (heard) {
			clockedStep(v, in, out);
			schedule(v, out, true);
			return;
		}
		StepsBrain& s = run[v].steps;  // the loop that plays keeps the locks of its stages
		uint8_t off[kStagesMax];
		std::memcpy(off, s.lockOff, sizeof(off));
		clockedStep(v, in, out);
		std::memcpy(s.lockOff, off, sizeof(off));
	}
	/// One unit of a clocked brain, on its line.
	void clockedStep(int v, const BrainIn& in, BrainOut& out) {
		ensureBrain(v);  // a climate or a GEN landed on this very line: its first stage now, not a line later
		Run& r = run[v];
		switch (brainOf(v)) {
			case B_STEPS: r.steps.advance(1.f, st.seq[v], in, r.rng, out); break;
			case B_CELLS: r.cells.advance(1.f, in, r.rng, out); break;
			case B_PARROT: r.parrot.advance(1.f, now, in, r.rng, out); break;
			default: r.unc.advance(1.f, in, r.rng, out); break;
		}
	}
	/// (lot 2512, machines) Voice `v` struck: the parrots that listen to it hear it.
	void parrotsHear(int v, int degree, float vel) {
		for (int w = 0; w < kVoices; w++) {
			if (w == v || brainOf(w) != B_PARROT || !brainRuns(w))
				continue;
			const int to = ParrotBrain::listens(lk(w));
			if (to == 0 ? v == (w + kVoices - 1) % kVoices : to == 1 ? v == (w + 1) % kVoices : to == 2 ? brainOf(v) != B_PARROT : handStrike)
				run[w].parrot.hear(degree, vel, now, brainIn(w), run[w].rng);
		}
	}
	bool handStrike = false;  // the strike under way is a pad's

	/// A 1/16 line of Core: the strikes waiting for it, and the clocked brains
	/// locked on it.
	void onLine() {
		for (int v = 0; v < kVoices; v++) {
			Run& r = run[v];
			// The strongest strike waiting for this line plays; one per line.
			int best = -1;
			for (int i = 0; i < kPending; i++)
				if (r.pend[i].used && r.pend[i].atLine) {
					if (best < 0 || r.pend[i].e.vel > r.pend[best].e.vel)
						best = i;
				}
			if (best >= 0) {
				Pending p = r.pend[best];
				for (Pending& q : r.pend)
					if (q.used && q.atLine)
						q.used = false;
				play(v, p.degree, p.e);
			}
			if (!clocked(brainOf(v)) || !locked(v) || gridTicks(v) != 6)  // (FINAL) another division: machineTick
				continue;
			gridStep(v);
		}
	}

	bool brainRuns(int v) const {
		const Run& r = run[v];
		return clockRuns() && !r.frozen && !r.freeze.on && !st.caught && !trCut && !resting;
	}
	BrainIn brainIn(int v) const {
		BrainIn in;
		in.k = lk(v);
		float w = weather();
		in.weather = w;
		in.activity = busyOf(v);
		in.density = clampf(lk(v)[V_DENSITY] + 0.7f * (w - 0.35f) + 0.8f * in.activity + trDensityS, 0.f, 1.f);
		in.written = fin.written[v];  // (FINAL) Steps AS WRITTEN
		in.fill = fillOn();           // (lot 0812D, verrous) the FILL conditions
		return in;
	}
	/// The hand on the voice's pads, as far as it makes the brain busier
	/// (pressure to BUSY, MOD), 0..1.
	float busyOf(int v) const {
		return lxi(E_PRESSTO) == PT_BUSY ? run[v].activity * clampf(lx(E_PRESSAMT), 0.f, 1.f) : 0.f;
	}

	/// What a brain handed back, into the queue: `onGrid` the hits are on a
	/// line already (a clocked brain locked on Core).
	void schedule(int v, const BrainOut& out, bool onGrid) {
		float unit = unitSeconds(v);
		float gr = gridOf(v);
		for (int i = 0; i < out.n; i++) {
			const BrainOut::Hit& h = out.hit[i];
			Event e;
			e.vel = h.vel;
			e.dur = std::max(0.004f, h.dur * unit);
			e.row = static_cast<int8_t>(h.row);
			e.timbre = h.timbre;
			e.grains = h.grains;
			e.strike = h.strike;
			e.stage = static_cast<int8_t>(h.stage);
			e.tie = h.tie;
			e.tied = h.tied * unit;
			if (h.delay <= 0.f && onGrid) {
				brainPlay(v, h.degree, e);
				continue;
			}
			Pending p;
			p.used = true;
			p.degree = h.degree;
			p.e = e;
			if (h.delay > 0.f) {
				// A ratchet: inside its stage, in time, not on the grid.
				p.at = now + static_cast<int64_t>(std::lround(h.delay * unit * rate));
			}
			else if (gr >= 0.999f) {
				p.atLine = true;
			}
			else {
				double d = gr > 0.f && hadTick ? gr * samplesToNextLine(now) : 0.0;
				p.at = now + static_cast<int64_t>(std::lround(d));
				if (d < 1.0) {
					brainPlay(v, h.degree, e);
					continue;
				}
			}
			push(v, p);
		}
	}
	void push(int v, const Pending& p) {
		Run& r = run[v];
		int slotI = -1;
		for (int i = 0; i < kPending && slotI < 0; i++)
			if (!r.pend[i].used)
				slotI = i;
		if (slotI < 0) {
			slotI = 0;  // the oldest goes
			for (int i = 1; i < kPending; i++)
				if (r.pend[i].at < r.pend[slotI].at)
					slotI = i;
		}
		r.pend[slotI] = p;
	}

	// --- (lot 0812F, glisse, G7) FREEZE --------------------------------------------------------
	/// Fixed Length + New: what the dice (the probabilities, A:B, PRE) of the
	/// voices on Steps decided on their last pass written in their stages: a
	/// stage that played plays always (100 %, no condition), one that did not is
	/// off. FILL and 1ST stay. One entry of Undo. Returns the stages written.
	int freezeDice() {
		int n = 0;
		for (int pass = 0; pass < 2; pass++) {
			for (int v = 0; v < kVoices; v++) {
				if (brainOf(v) != B_STEPS)
					continue;
				for (int i = 0; i < kStagesMax; i++) {
					Stage& x = st.seq[v].st[i];
					if (freezeLocks(v, x, i, pass == 1) && pass == 0)  // (lot 1512, verrous) a lock's dice
						n++;
					bool plays = false;
					if (!x.on || (x.prob >= 100 && !core::trigCondIsDice(x.cond)) || (x.cond != core::TC_NONE && !core::trigCondIsDice(x.cond))
					    || !run[v].steps.dice.result(i, plays))
						continue;
					if (pass == 0) {
						n++;
						continue;
					}
					x.on = plays;
					x.prob = 100;
					x.cond = core::TC_NONE;
				}
			}
			if (pass == 0) {
				if (n == 0) {
					guide.say("%s", clockRuns() ? "BAKE: no dice on this pass" : "BAKE: play it a pass first");
					return 0;
				}
				keep("dice frozen");
			}
		}
		for (int v = 0; v < kVoices; v++) {
			run[v].steps.dice.clear();
			std::memset(run[v].steps.lockSeen, 0, sizeof(run[v].steps.lockSeen));  // (lot 1512, verrous)
		}
		guide.say("BAKE: %d steps written", n);
		return n;
	}
	/// (lot 1512, verrous) The locks of stage `i` of voice `v` whose condition is
	/// dice (A:B, PRE): played on the last pass = always, not = gone (a RATCH / VEL
	/// lock that played becomes the stage's own). `write` false: only whether there is one.
	bool freezeLocks(int v, Stage& x, int i, bool write) {
		const StepsBrain& b = run[v].steps;
		if (!b.lockSeen[i])
			return false;
		bool any = false;
		for (int k = 0; k < kStageLocks; k++) {
			const int id = x.lockId[k];
			if (!((b.lockSeen[i] >> k) & 1u) || id < 0 || !core::trigCondIsDice(x.lockCond[k]))
				continue;
			any = true;
			if (!write)
				continue;
			const bool played = (b.lockPlayed[i] >> k) & 1u;
			if (played && !pseudoLock(id)) {
				x.lockCond[k] = 0;
				continue;
			}
			if (played) {
				if (id == kLockRatch)
					x.ratchet = static_cast<uint8_t>(clampi(x.lockVal[k], 1, 4));
				else
					x.vel = static_cast<uint8_t>(clampi(x.lockVal[k], 1, 127));
			}
			x.removeLock(id);
		}
		return any;
	}

	// --- (lot 0812F, glisse, G2) the locks that slide ---------------------------------------
	/// The locks of stage `x` that play over time: SEND A / B (`xs`, their
	/// unit), the filter (`xv`, 0..1); -1 = none.
	float stageBase(int v, int p) const {
		if (isInsLock(p)) return insLockNow(p);
		if (p < VP_COUNT) return norm(vp(v, p));
		const ParamDef& d = lockDef(p);
		const float x = isVxLock(p) ? vxValue(v, lockX(p)) : virtValue(virtOfVoice(v, p - VP_COUNT));
		return (x - d.min) / std::max(1e-6f, d.max - d.min);
	}
	float stageStore(int v, int p, float u) const {
		if (isInsLock(p)) {
			const int k = p - kLockInsBase - LI_SET0;
			const auto& spec = core::insertSpec(ins.s.fx);
			if (k >= 0 && (k >= spec.count || spec.p[k].steps)) return lockStore(p, u);
		}
		else if (stepped(lockDef(p)) || lockByIndex(p)) return lockStore(p, u);
		return core::stepStore(stageBase(v, p), u);
	}
	float stagePlay(int v, int p, uint16_t q, bool liveBase = false) const {
		if (q <= 255) return lockU(p, static_cast<uint8_t>(q));
		float base = stageBase(v, p);
		if (liveBase && !isInsLock(p)) {
			const auto& d = lockDef(p);
			const int id = p < VP_COUNT ? vp(v, p) : isVxLock(p) ? vxId(v, lockX(p)) : virtOfVoice(v, p - VP_COUNT);
			if (d.max > d.min) base = (liveValue(id) - d.min) / (d.max - d.min);
		}
		return core::stepPlay(base, core::unpackStep(q));
	}
	void stageGlideLocks(int v, const Stage& x, float* xs, float* xv, uint8_t off = 0) const {
		for (int k = 0; k < LX_COUNT; k++)
			xs[k] = -1.f;
		for (int k = 0; k < kVxTotal; k++)
			xv[k] = -1.f;
		for (int i = 0; i < kStageLocks; i++)
			if ((off >> i) & 1u)  // (lot 1512, verrous) a lock whose condition fails there
				continue;
			else if (x.lockId[i] >= VP_COUNT && x.lockId[i] < kLockIds) {
				const ParamDef& d = lockDef(x.lockId[i]);
				float val = d.min + (d.max - d.min) * stagePlay(v, x.lockId[i], x.lockVal[i], true);
				xs[x.lockId[i] - VP_COUNT] = stepped(d) ? std::round(val) : val;
			}
			else if (isVxLock(x.lockId[i]))
				xv[lockX(x.lockId[i])] = stagePlay(v, x.lockId[i], x.lockVal[i], true);
	}
	/// Voice `v` struck from stage `stage` (its locks `xs`, `xv` just taken):
	/// when the stage slides, its locks go to the next stage's over its
	/// length. A ratchet of the same stage goes on with the slide.
	void glideOnStrike(int v, int stage, const float* xs, const float* xv) {
		Run& r = run[v];
		if (r.glide.on && r.glideStage == stage && r.glide.age < 0.9 * r.glide.len)
			return;  // a ratchet's next hit
		r.glide.stop();
		r.glideStage = -1;
		if (stage < 0 || stage >= kStagesMax || brainOf(v) != B_STEPS || !st.seq[v].st[stage].glide)
			return;
		int nx = r.steps.peekNext(lk(v));
		if (nx < 0 || nx >= kStagesMax)
			return;
		const Stage& next = st.seq[v].st[nx];
		const uint8_t off = next.locksOff(r.steps.pass + (nx == 0 ? 1 : 0), fillOn(), r.steps.pre);
		// Keep travel until the control block. Both ends follow the same live knob.
		auto endpoint = [](const Stage& x, int id, uint8_t mask, float fallback) {
			const int i = x.lockOf(id);
			if (i < 0 || ((mask >> i) & 1u)) return -1.f;
			return x.lockVal[i] > 255 ? core::unpackStep(x.lockVal[i]) : fallback;
		};
		float ys[LX_COUNT], yv[kVxTotal];
		stageGlideLocks(v, next, ys, yv, off);
		for (int n = 0; n < 2; ++n) {
			const int k = n ? LX_SENDB : LX_SENDA;
			r.gFromSend[n] = endpoint(r.heard, VP_COUNT + k, r.heardOff, xs[k]);
			r.gToSend[n] = endpoint(next, VP_COUNT + k, off, ys[k]);
		}
		for (int f = 0; f < 3; f++) {
			const int id = vxLockId(VX_FILT + f);
			r.gFromVx[f] = endpoint(r.heard, id, r.heardOff, xv[VX_FILT + f]);
			r.gToVx[f] = endpoint(next, id, off, yv[VX_FILT + f]);
		}
		double samplesPerTick = static_cast<double>(rate) * 60.0 / (static_cast<double>(machineBpm()) * 24.0);
		r.glide.start(samplesPerTick * gridTicks(v) * st.seq[v].st[stage].dur);
		r.glideStage = stage;
	}
	/// Each block: the locks of a stage that slides, where they are now. The
	/// filter's type (a switch) never slides.
	// Keep the struck stage (and its condition mask) while the knobs move.
	void refreshStageOffsets(int v) {
		Run& r = run[v];
		if (!r.heardOn) return;
		for (int i = 0; i < kStageLocks; ++i) {
			const int id = r.heard.lockId[i];
			const auto q = r.heard.lockVal[i];
			if (id < VP_COUNT || q <= 255 || ((r.heardOff >> i) & 1u)) continue;
			if (isVxLock(id)) {
				const int x = lockX(id);
				if (x >= VX_FILT && !(r.glideStage >= 0 && (x == VX_FILT + 1 || x == VX_FILT + 2)))
					r.lockVx[x - VX_FILT] = stagePlay(v, id, q, true);
			}
			else if (isInsLock(id)) {
				const int k = id - kLockInsBase;
				if (r.lockIns[k] >= 0.f) r.lockIns[k] = stagePlay(v, id, q, true);
			}
			else if (r.glideStage < 0 && id == VP_COUNT + LX_SENDA) r.lockSendA = stagePlay(v, id, q, true);
			else if (r.glideStage < 0 && id == VP_COUNT + LX_SENDB) r.lockSendB = stagePlay(v, id, q, true);
		}
	}
	void glideControl(int v) {
		Run& r = run[v];
		if (!r.glide.on)
			return;
		r.glide.advance(kBlock);
		const float ph = r.glide.phase();
		auto slide = [ph](float from, float to, float base) {
			if (from < 0.f && to < 0.f)
				return -1.f;
			if (to < 0.f && ph >= 1.f)
				return -1.f;  // at the end: the voice's own value again
			return core::lockSlideAt(from >= 0.f ? core::stepPlay(base, from) : base, to >= 0.f ? core::stepPlay(base, to) : base, ph);
		};
		for (int f = 1; f < 3; f++) {
			const ParamDef& d = kVxDefs[VX_FILT + f];
			float base = d.max > d.min ? (liveValue(vxId(v, VX_FILT + f)) - d.min) / (d.max - d.min) : 0.f;
			r.lockVx[f] = slide(r.gFromVx[f], r.gToVx[f], clampf(base, 0.f, 1.f));
		}
		float baseA = liveOn && live[kVirtId + VI_SENDA0 + v] != coreFx.sendA[v] ? clampf(live[kVirtId + VI_SENDA0 + v], 0.f, 1.f) : coreFx.sendA[v];
		float baseB = liveOn && live[kVirtId + VI_SENDB0 + v] != coreFx.sendB[v] ? clampf(live[kVirtId + VI_SENDB0 + v], 0.f, 1.f) : coreFx.sendB[v];
		r.lockSendA = slide(r.gFromSend[0], r.gToSend[0], baseA);
		r.lockSendB = slide(r.gFromSend[1], r.gToSend[1], baseB);
	}

	/// A strike heard: the voice, the CV outputs, the memory, the pads. A
	/// strike of Steps carries its stage: the locks of that stage play it.
	// (corr2 melodie, M1) Core's musical mute (Instrument::notesOff, set by the
	// module): no strike and no tie meanwhile; a voice's gate up ends, its release plays.
	bool notesOff = false;
	void play(int v, int degree, Event e, bool remember = true) {
		if (run[v].parked && (e.tie || !e.strike)) {
			e.tie = false;
			e.strike = true;
		}
		if (!e.strike && !e.tie && (notesOff || !voice[v].canLegato()))
			e.strike = true;  // SLIDE with nothing that rings: struck, not lost
		{  // (lot6) a strike lost to the mute, then its ties: the first tie heard is the strike
			int64_t& till = run[v].behindTill;
			const bool goesOn = e.tie && now <= till;
			if (notesOff && (e.strike || e.tie)) {
				if (goesOn || !e.tie)
					till = now + static_cast<int64_t>((std::max(0.002f, e.tie ? e.dur : e.dur / clampf(lk(v)[V_SGATE], 0.02f, 1.f)) + 0.005f) * rate);  // its whole stage
				return;
			}
			if (e.strike || e.tie)
				till = -1;
			if (goesOn) {
				e.tie = false;
				e.strike = true;
			}
		}
		// (crash test, 17/11) At most kMaxStrikesPerSec strikes a second from a
		// free brain (RAIN, FIREFLY: RAIN with everything at 1 struck 622 a second, 90 % of a core;
		// the hand, the clip, Steps and Uncertainty untouched):
		// a strike closer than that to the one before is let go (its rain is
		// already a blur at that rate; it is not remembered by CATCH either).
		if (brainStrike && e.strike && !e.tie && !clocked(brainOf(v))) {
			if (lastStrikeAt[v] >= 0 && now - lastStrikeAt[v] < static_cast<int64_t>(rate / kMaxStrikesPerSec))
				return;
			lastStrikeAt[v] = now;
		}
		if (e.strike && !e.tie)
		{
			noteStrike(v, degree, e.vel);  // (parnote)
			parrotsHear(v, degree, e.vel);
		}
		Run& r = run[v];
		const float* k = lk(v);
		// The controls this strike plays with: the voice's, and over them the
		// locks of its stage (the charter's p-locks), the pressure and the
		// velocity where MOD sends them.
		float k2[VP_COUNT];
		std::memcpy(k2, k, sizeof(k2));
		// (ULTIME) The source (the voice's, a MOD jack, a lock) and the SEND A / B
		// a lock holds until the voice's next strike.
		float xs[LX_COUNT] = {-1.f, -1.f, -1.f};
		float xi[LI_COUNT];
		for (float& f : xi)
			f = -1.f;
		float xv[kVxTotal];  // (r2, P1) the stage's locks of the voice's extra settings, 0..1 of their travel
		for (float& f : xv)
			f = -1.f;
		if (e.stage >= 0 && e.stage < kStagesMax) {
			const Stage& x = st.seq[v].st[e.stage];
			const uint8_t off = r.steps.lockOff[e.stage];  // (lot 1512, verrous) the locks whose condition failed: the voice's
			for (int i = 0; i < kStageLocks; i++)
				if ((off >> i) & 1u)
					continue;
				else if (x.lockId[i] >= 0 && x.lockId[i] < VP_COUNT) {
					const ParamDef& d = kVoiceParams[x.lockId[i]];
					float val = d.min + (d.max - d.min) * stagePlay(v, x.lockId[i], x.lockVal[i], true);
					k2[x.lockId[i]] = stepped(d) ? std::round(val) : val;
				}
				else if (x.lockId[i] >= VP_COUNT && x.lockId[i] < kLockIds) {
					const ParamDef& d = lockDef(x.lockId[i]);
					float val = d.min + (d.max - d.min) * stagePlay(v, x.lockId[i], x.lockVal[i], true);  // (r1, M4)
					xs[x.lockId[i] - VP_COUNT] = stepped(d) ? std::round(val) : val;
				}
				else if (isInsLock(x.lockId[i]))  // (r2, D9) the insert's, 0..1
					xi[x.lockId[i] - kLockInsBase] = stagePlay(v, x.lockId[i], x.lockVal[i], true);
				else if (isVxLock(x.lockId[i]))  // (r2, P1)
					xv[lockX(x.lockId[i])] = stagePlay(v, x.lockId[i], x.lockVal[i], true);
		}
		if (e.strike && !e.tie) {
			r.lockSendA = xs[LX_SENDA];
			r.lockSendB = xs[LX_SENDB];
			r.heardOn = e.stage >= 0 && e.stage < kStagesMax;
			if (r.heardOn) {
				r.heard = st.seq[v].st[e.stage];
				r.heardOff = r.steps.lockOff[e.stage];
			}
			for (int k = 0; k < LI_COUNT; k++)
				r.lockIns[k] = xi[k];
			int src = xs[LX_SOURCE] >= 0.f ? static_cast<int>(xs[LX_SOURCE]) : static_cast<int>(std::lround(lvirt(VI_SOURCE0 + v)));
			if (xv[VX_BANK] >= 0.f) {
				const int choice = static_cast<int>(std::lround(xv[VX_BANK]*bankDefs[0].max));
				if (choice < STRUCK) src = choice;
			}
			voice[v].source = clampi(src, 0, OS_COUNT - 1);
			// (r2, P1) The filter a lock holds until the next strike (-1: the voice's).
			for (int f = VX_FILT; f < kVxTotal; f++)
				r.lockVx[f - VX_FILT] = xv[f];
			glideOnStrike(v, e.stage, xs, xv);  // (lot 0812F, glisse) its locks slide, or not
		}
		// (r2, P1) The source's own settings in the place of the voice's controls
		// (a lock, a jack, the own value); none set: the voice's, as before.
		{
			int src = clampi(voice[v].source, 0, OS_COUNT - 1);
			const VoiceX& w = st.vx[v];
			auto lockedHere = [&](int p) {  // the stage locks this control: the lock plays, not the own setting
				if (e.stage < 0 || e.stage >= kStagesMax)
					return false;
				const int i = st.seq[v].st[e.stage].lockOf(p);
				return i >= 0 && !((r.steps.lockOff[e.stage] >> i) & 1u);
			};
			for (int j = 0; j < 4; j++) {
				int p = kOwnMap[src].param[j];
				if (p < 0)
					continue;
				int id = vxId(v, VX_OWN0 + j);
				if (xv[VX_OWN0 + j] >= 0.f)
					k2[p] = xv[VX_OWN0 + j];
				else if (vxModded(id))
					k2[p] = clampf(live[id], 0.f, 1.f);
				else if (w.own[src][j] >= 0.f && !lockedHere(p))
					k2[p] = liveOn ? clampf(w.own[src][j] + (k[p] - vk(v)[p]), 0.f, 1.f) : w.own[src][j];  // a jack or a route on the control moves it as much
			}
			// (lot 0412) LYRA's Delay, Dist, Hyper (the machine's: LyraSource.hpp).
			if (src == OS_LYRA)
				for (int k = 0; k < LF_COUNT; k++)
					voice[v].lyraFx[k] = w.lyra[k] > 0.f ? w.lyra[k] : 0.f;
			// (v1-rosee) EXT: where it takes its sound (From: a lock, a jack, the own
			// value; none: AUTO), kept until the next strike.
			if (src == OS_EXT && e.strike && !e.tie) {
				int id = vxId(v, VX_OWN0);
				float f = xv[VX_OWN0] >= 0.f ? xv[VX_OWN0] : vxModded(id) ? clampf(live[id], 0.f, 1.f) : w.own[OS_EXT][0];
				r.extPlace = extFromOf(f);
			}
		}
		int octave = clampi(static_cast<int>(std::lround(k2[V_OCTAVE])), -4, 4);
		int tune = clampi(static_cast<int>(std::lround(k2[V_TUNE])), -7, 7);
		{
			int p = theory::degreePitch(*ctx.scale, ctx.root, degree + tune, octave);
			if (chordFollows())  // (lot2012 rosee4) CHORD FOLLOW: onto the chord heard
				p = core::chordSnap(p, ctx.chord.mask);
			if (e.note >= 0)
				p = e.note - 60;  // (clavier)
			e.semis = static_cast<float>(p);
		}
		e.semis = core::tuning::semis(e.semis, theory::floorMod(ctx.root, 12));  // (2026-11-17, SONS3 jeu) Core's tuning
		if (followPitchOn_)  // (lot1512, suite) FOLLOW: the pitch of the line followed
			e.semis = followPitch_;
		if (vOctFollows(v))
			e.semis = vOctSemis(v, e.semis);  // the V/OCT jack (2026-10-26)
		float w = weather();
		float hit = e.vel;  // the strike's own velocity, before the weather
		e.vel = clampf(e.vel * (0.55f + 0.6f * w), 0.f, 1.f);
		if (remember) {
			Played& h = r.hist[r.histHead];
			h.at = now;
			h.degree = degree;
			h.e = e;
			h.e.vel = hit;  // before the weather: a loop goes through it again as it plays
			r.histHead = (r.histHead + 1) % kHistory;
			r.histCount = r.histCount < kHistory ? r.histCount + 1 : kHistory;
		}
		r.pitch = e.semis / 12.f;
		r.lastDegree = degree;
		r.lastRow = clampi(e.row, 0, 7);
		if (e.tie) {
			// A tie: the note before goes on over this stage, the gate stays up.
			r.gateLeft = std::max(r.gateLeft, 0.f) + std::max(0.002f, e.dur);
			r.tied = true;
			return;
		}
		// (lot2012 rosee2) VOICES: POLY (its Tails, as before), MONO (one strike),
		// LEGATO (one strike; a note over the gate of the last one that still rings
		// moves its pitch: no new strike, its gate goes on).
		int vmode = VM_POLY;
		{
			const ParamDef& d = kVxDefs[VX_VMODE];
			const float lv = xv[VX_VMODE];
			vmode = clampi(static_cast<int>(std::lround(lv >= 0.f ? d.min + (d.max - d.min) * lv : liveValue(vxId(v, VX_VMODE)))), 0, VM_COUNT - 1);
		}
		voice[v].mono = vmode != VM_POLY;
		{  // (lot2012 rosee3) GLIDE (ms): a lock of the stage, a jack, the voice's own
			const ParamDef& d = kVxDefs[VX_GLIDE];
			const float lv = xv[VX_GLIDE];
			voice[v].glideMs = vmode == VM_POLY ? 0.f : clampf(lv >= 0.f ? d.min + (d.max - d.min) * lv : liveValue(vxId(v, VX_GLIDE)), 0.f, d.max);
		}
		if (!e.strike) {  // SLIDE: the note that rings moves to this one (over Glide), its gate goes on
			r.gateLeft = std::max(r.gateLeft, 0.f) + std::max(0.002f, e.dur);
			voice[v].legato(k2, e);
			return;
		}
		const bool legato = vmode == VM_LEGATO && r.gateLeft > 0.f && voice[v].canLegato();
		// A new strike retriggers the gate: if it was still high, one sample
		// low first, so that what it plays hears a new note.
		r.parked = false;
		r.gateRetrig = legato ? false : r.gateLeft > 0.f;
		r.gateLeft = std::max(0.002f, e.dur);
		r.vel = e.vel;
		r.tied = false;
		r.serial = static_cast<uint16_t>(r.serial == 0xFFFFu ? 1u : r.serial + 1u);
		r.flash[clampi(e.row, 0, 7)] = 1.f;
		float timbreDay = lg(G_DAY) > 0.5f ? clampf(lg(G_DAYDEPTH), 0.f, 1.f) * (day - 0.5f) * 0.25f : 0.f;
		// The pressure where MOD sends it (BUSY is the brain's: brainIn()).
		float press = clampf(r.activity, 0.f, 1.f) * clampf(lx(E_PRESSAMT), 0.f, 1.f);
		switch (lxi(E_PRESSTO)) {
			case PT_TIMBRE: k2[V_TIMBRE] = clampf(k2[V_TIMBRE] + 0.6f * press, 0.f, 1.f); break;
			case PT_DECAY: k2[V_DECAY] = clampf(k2[V_DECAY] + 0.6f * press, 0.f, 1.f); break;
			case PT_BODY: k2[V_BODY] = clampf(k2[V_BODY] + 0.7f * press, 0.f, 1.f); break;
			case PT_DROP: k2[V_DROP] = clampf(k2[V_DROP] + 0.7f * press, 0.f, 1.f); break;
			default: break;
		}
		// The velocity: always the level of the strike, and the timbre or the decay too.
		switch (lxi(E_VELTO)) {
			case VT_TIMBRE: k2[V_TIMBRE] = clampf(k2[V_TIMBRE] + 0.5f * (hit - 0.6f), 0.f, 1.f); break;
			case VT_DECAY: k2[V_DECAY] = clampf(k2[V_DECAY] + 0.5f * (hit - 0.6f), 0.f, 1.f); break;
			default: break;
		}
		// A bigger drop in a storm.
		k2[V_DSIZE] = clampf(k2[V_DSIZE] + (w - 0.35f) * 0.5f, 0.f, 1.f);
		if (legato && !st.vx[v].bank[AMOUNT] && xv[VX_BANK] < 0.f) {
			voice[v].legato(k2, e, timbreDay);  // (lot2012 rosee2)
			return;
		}
		dewNow(v);  // (lot14) the kinds and the place of this strike
		voice[v].hit = fin.velVol ? hit : -1.f;  // (lot 30)
		shapeNow(v);  // locks apply before the attack, even between control blocks
		venv[v].strike(vshape[v], true, rate, voice[v].active());  // (29/12)
		vdirt[v].vel = clampf(hit, 0.f, 1.f);
		voice[v].neutralDecay = startingDecay(st.sound[v]);
		voice[v].neutralHold = st.sound[v] == S_TEXTURE ? 0.8f : 0.5f;
		int row = xv[VX_BANK] < 0.f ? -1 : static_cast<int>(std::lround(xv[VX_BANK]*bankDefs[0].max));
		if (row >= 0 && row < RECEIVED + whole.count.load()) {
			soloRow(row,k2);
			if (row >= STRUCK && row < WATER) voice[v].dewSet.body = row - STRUCK;
			if (row >= WATER && row <= RISE) voice[v].dewSet.drop = row == RISE ? 0 : row - WATER;
		}
		if ((row >= 0 || st.vx[v].bank[MAIN]) && !k2[V_GRAINS]) e.grains = 0.f;
		// A stage can change decks between two control blocks.
		if (wholeVoice(v,whole.count.load()))
			whole.lane[v].hit(clampi(static_cast<int>(std::lround(60.f + e.semis)), 0, 127), clampi(static_cast<int>(std::lround(hit * 127)), 1, 127));
		voice[v].strike(k2, e, timbreDay);
		strikes++;
	}
	void shapeNow(int v) {
		const Run& r = run[v];
		core::shape::Set& s = vshape[v];
		s = st.vx[v].shape;
		for (int x = VX_COUNT; x < VX_BANK; ++x) {
			const float u = r.lockVx[x - VX_FILT];
			const int i = kShapeOf[x - VX_COUNT];
			if (u >= 0.f) {
				const auto& d = core::shape::kDefs[i];
				s.v[i] = core::shape::clampCtl(i, d.min + (d.max - d.min) * u);
			}
			else if (liveOn)
				s.v[i] = live[vxId(v, x)];
		}
		s.v[core::shape::SH_FOLD] = r.foldAmt;
		s.v[core::shape::SH_FSYM] = r.foldSym;
		s.v[core::shape::SH_FLEVEL] = r.foldEnv;
		if (r.foldAmt <= 0.f)
			s.v[core::shape::SH_FVEL] = 0.f;  // the strength of a strike adds to a fold that is there
	}
	/// (lot14) What voice `v` asks of Dew.hpp now: a lock of its last strike, a jack or a
	/// route, its own.
	void dewNow(int v) {
		const Run& r = run[v];
		dew::Set& d = voice[v].dewSet;
		auto at = [&](int i) {
			const ParamDef& p = kVxDefs[VX_DEW + i];
			const float lock = r.lockVx[VX_DEW + i - VX_FILT];
			return clampf(lock >= 0.f ? p.min + (p.max - p.min) * lock : liveValue(vxId(v, VX_DEW + i)), p.min, p.max);
		};
		d.drop = static_cast<int>(std::lround(at(DS_DROP)));
		d.gate = static_cast<int>(std::lround(at(DS_GATE)));
		d.gateAmt = at(DS_AMT);
		d.body = static_cast<int>(std::lround(at(DS_BODY)));
		d.width = at(DS_WIDTH);
		d.scatter = at(DS_SCATTER);
		d.distance = at(DS_DISTANCE);
		d.vary = at(DS_VARY);
	}

	/// (lot2012 rosee4) CHORD FOLLOW: does the note struck now go onto the chord?
	/// ALL: always; STRONG: on a beat of Core (within a 1/48 of it); a chord heard.
	bool chordFollows() const {
		if (fin.chordFollow <= CHF_OFF || !ctx.chord.on || !(ctx.chord.mask & 0xFFF))
			return false;
		if (fin.chordFollow >= CHF_ALL)
			return true;
		int64_t ph = coreNow % core::kPPQN;
		if (ph < 0)
			ph += core::kPPQN;
		return ph <= 2 || ph >= core::kPPQN - 2;
	}
	static constexpr float kMaxStrikesPerSec = 40.f;
	bool brainStrike = false;
	void brainPlay(int v, int degree, const Event& e) {
		brainStrike = true;
		play(v, degree, e);
		brainStrike = false;
	}
	int64_t lastStrikeAt[kVoices] = {-1, -1, -1, -1, -1, -1, -1, -1};
	/// (v3 LIANE) A strike given by a LIANE (core/LianeBus.hpp): voice `v` on
	/// `degree` of the key, at `vel`, now (its column shows it as a pad would).
	void lianeStrike(int v, int degree, float vel) {
		if (v < 0 || v >= kVoices)
			return;
		Event e;
		e.vel = clampf(vel, 0.05f, 1.f);
		e.dur = 0.15f;
		e.row = static_cast<int8_t>(clampi(degree < 0 ? 0 : degree % 8, 0, 7));
		play(v, degree, e);
	}
	/// (lot1512 sounddesign, suite) FOLLOW: voice `v` struck on the pitch of the
	/// line followed (`semis` from C4, its own octave and tune left aside), held
	/// until followRelease().
	bool followPitchOn_ = false;
	float followPitch_ = 0.f;
	void followStrike(int v, float semis, float vel) {
		if (v < 0 || v >= kVoices)
			return;
		Event e;
		e.vel = clampf(vel > 0.f ? vel : 0.8f, 0.05f, 1.f);
		e.dur = 8.f;
		e.row = 0;
		followPitchOn_ = true;
		followPitch_ = semis;
		play(v, 0, e);
		followPitchOn_ = false;
	}
	// --- (lot2012 rosee3) CHANT's GEN asks for an instrument -----------------------
	// ROSEE following CHANT (FOLLOW, LineBus): CHANT's GEN draws a sax, a trumpet or
	// a vibraphone (NoteFrame::instr, instrGen); the voice that plays the line (its
	// channel: V1 for CHANT's one) takes an approaching sound of its own: DRONES
	// (REED) blown hard for the sax (its MELODICA reed) and the trumpet (BAGPIPE),
	// BIA in METAL (struck, sines) for the vibraphone. Once per GEN of CHANT (a new
	// number), an entry of Undo, a short message; never on a voice KEPT (KEEP: GEN
	// leaves it). Not saved: the first number seen is taken as known (a patch of
	// before, a line without instrument: instrGen 0, nothing moves).
	uint16_t chantInstrSeen = 0;
	bool chantInstrKnown = false;
	void chantInstr(const core::NoteFrame& f) {
		if (f.channels <= 0) {  // not followed (FOLLOW off, waiting)
			chantInstrKnown = false;
			return;
		}
		if (!chantInstrKnown) {
			chantInstrKnown = true;
			chantInstrSeen = f.instrGen;
			return;
		}
		if (f.instrGen == chantInstrSeen)
			return;
		chantInstrSeen = f.instrGen;
		for (int c = 0; c < f.channels && c < kVoices; c++)
			takeChantInstr(c, f.instr);
	}
	/// Voice `v` takes instrument `in` (1 sax, 2 trumpet, 3 vibraphone). False: not taken.
	bool takeChantInstr(int v, int in) {
		static const char* const kName[4] = {"", "SAX", "TRUMPET", "VIBES"};
		if (in < 1 || in > 3 || v < 0 || v >= kVoices)
			return false;
		if ((ult.keep >> v) & 1u) {
			guide.say("CHANT %s: V%d KEPT", kName[in], v + 1);
			return false;
		}
		keep(in == 3 ? "CHANT: vibraphone" : in == 1 ? "CHANT: sax" : "CHANT: trumpet");
		VoiceX& w = st.vx[v];
		w.bank[MAIN] = w.bank[AMOUNT] = 0.f;
		if (in == 3) {
			st.src[v] = static_cast<int8_t>(OS_BIA);
			w.own[OS_BIA][0] = 0.3f;   // Harm: a few partials
			w.own[OS_BIA][1] = 1.f;    // Morph: sines (a bar, not a square)
			w.own[OS_BIA][2] = 0.f;    // Fold: none
			w.own[OS_BIA][3] = 0.85f;  // Mode: METAL
		}
		else {
			// REED's Ratio: seven reeds (ReedSource::modelOf): 1 MELODICA, 3 BAGPIPE.
			st.src[v] = static_cast<int8_t>(OS_REED);
			w.own[OS_REED][0] = in == 1 ? 0.7f : 0.95f;   // Blow: hard, harder for the brass
			w.own[OS_REED][1] = in == 1 ? 0.21f : 0.5f;   // Reed: MELODICA (sax), BAGPIPE (trumpet)
			w.own[OS_REED][2] = 0.f;                       // Musette: one reed, in tune
			w.own[OS_REED][3] = 1.f;                       // Drone: none
		}
		dirty = true;
		guide.say("CHANT > %s on V%d", kName[in], v + 1);
		return true;
	}
	void followRelease(int v) {
		if (v >= 0 && v < kVoices && run[v].gateLeft > 0.002f)
			run[v].gateLeft = 0.002f;
	}
	/// A pad: strike now, the row is the pitch.
	void tapStrike(int v, int row, float vel) {
		Event e;
		e.vel = vel;
		e.dur = 0.15f;
		e.row = static_cast<int8_t>(row);
		handStrike = true;
		play(v, row, e);
		handStrike = false;
	}

	/// (clavier) A key of a MIDI keyboard: its own note on the voice chosen (its Octave and Tune
	/// left out). CATCH and the TRIG inputs, which count in degrees, keep the nearest one.
	void noteStruck(int note, float vel) {
		const int v = selected, size = scaleSize();
		const int tune = clampi(static_cast<int>(std::lround(vk(v)[V_TUNE])), -7, 7), octave = clampi(static_cast<int>(std::lround(vk(v)[V_OCTAVE])), -4, 4);
		const int degree = theory::pitchToDegree(*ctx.scale, ctx.root, note - 60) - tune - octave * size;
		pen = clampi(degree, -24, 36);  // the next stage clicked or tapped gets the note just played
		Event e;
		e.vel = vel;
		e.dur = 0.15f;
		e.row = static_cast<int8_t>(clampi(degree, 0, 7));
		e.note = static_cast<int8_t>(note);
		handStrike = true;
		play(v, degree, e);
		handStrike = false;
	}

	// =====================================================================================
	// Freeze and Catch
	// =====================================================================================
	/// The strikes of a voice in the last `len` samples, into `l`.
	void take(int v, int64_t len, Loop& l) {
		Run& r = run[v];
		l.clear();
		l.len = len > 0 ? len : 1;
		l.bpm = ctx.bpm > 1.f ? ctx.bpm : 120.f;
		l.by = 1.0;
		// `place`: from the bar line before the first strike it may hold, that is where `now` is in it.
		int64_t place = 0;
		if (clockRuns())
			place = static_cast<int64_t>(std::llround(static_cast<double>(core::meter::tickInBar(coreNow)) * barSamples() / core::meter::ticksPerBar())) + (now - coreAt);
		place = place > 0 ? place % l.len : 0;
		const int64_t slack = static_cast<int64_t>(0.003f * rate);  // a strike a hair before the line is on it
		for (int pass = 0; pass < 2; pass++)  // first those past the end of the loop's last bar line
			for (int i = r.histCount; i >= 1; i--) {
				const Played& p = r.hist[(r.histHead - i + kHistory * 2) % kHistory];
				if (p.at < now - l.len || p.at >= now || l.n >= kLoopMax)
					continue;
				const int64_t at = p.at - (now - l.len) + place;
				if ((at + slack >= l.len) != (pass == 0))
					continue;
				l.ev[l.n] = p;
				l.ev[l.n++].at = pass == 0 ? std::max<int64_t>(0, at - l.len) : at;
			}
		l.pos = static_cast<double>(place);
		l.next = 0;
		while (l.next < l.n && l.ev[l.next].at < place)
			l.next++;
		l.on = true;
	}
	void freeze(int v, bool on) {
		Run& r = run[v];
		if (on == r.freeze.on)
			return;
		if (on) {
			take(v, static_cast<int64_t>(std::llround(barSamples())), r.freeze);
			for (Pending& p : r.pend)
				p.used = false;
		}
		else
			r.freeze.on = false;
		r.frozen = on;
	}
	int catchBars() const {
		int i = clampi(static_cast<int>(std::lround(g(G_CATCH))), 0, 2);
		return 1 << i;
	}
	void catchNow(int bars) {
		int64_t len = static_cast<int64_t>(std::llround(barSamples() * bars));
		// (FINAL) Nothing struck in those bars: no catch (it would loop a
		// silence that only Record again ends); the display says so.
		bool any = false;
		for (int v = 0; v < kVoices && !any; v++) {
			const Run& r = run[v];
			for (int i = 1; i <= r.histCount && !any; i++)
				any = r.hist[(r.histHead - i + kHistory * 2) % kHistory].at >= now - len;
		}
		if (!any) {
			guide.say("CATCH: empty last %d bar%s", bars, bars > 1 ? "s" : "");
			return;
		}
		keep("catch");
		for (int v = 0; v < kVoices; v++) {
			take(v, len, run[v].caught);
			for (Pending& p : run[v].pend)
				p.used = false;
		}
		st.caught = true;
		guide.say("CATCH: %d bar%s looped", bars, bars > 1 ? "s" : "");
	}
	void release() {
		keep("catch released");
		st.caught = false;
		guide.say("CATCH: released");
	}
	/// Loop `l` of voice `v` (its first bar) written into its stages on the
	/// grid of sixteenths; the voice plays Steps, locked on Core.
	void writeLoopToSteps(int v, const Loop& l) {
		// (lot2012 mesure2b) the sixteenths of a bar of the meter (16 in 4/4, 12 in 3/4, 24 in 12/8)
		const int spb = core::meter::stepsPerBar() < kStagesMax ? core::meter::stepsPerBar() : kStagesMax;
		double q = barSamples() * l.by / static_cast<double>(core::meter::stepsPerBar());  // (at the loop's own tempo)
		Sequence s;
		for (Stage& x : s.st) {
			x = Stage();
			x.on = false;
		}
		for (int i = 0; i < l.n; i++) {
			int stage = static_cast<int>(std::floor(static_cast<double>(l.ev[i].at) / q + 0.1));
			if (stage < 0 || stage >= spb || s.st[stage].on)
				continue;
			s.st[stage].on = true;
			s.st[stage].degree = static_cast<int8_t>(clampi(l.ev[i].degree, -60, 60));
			s.st[stage].vel = static_cast<uint8_t>(clampi(static_cast<int>(l.ev[i].e.vel * 127.f), 1, 127));
		}
		st.seq[v] = s;
		vk(v)[V_BRAIN] = B_STEPS;
		vk(v)[V_SLEN] = static_cast<float>(spb);
		vk(v)[V_SDIR] = DIR_FWD;
		vk(v)[V_GRID] = 1.f;
		vk(v)[V_DENSITY] = 0.5f;
		vk(v)[V_STRANS] = vk(v)[V_SSPREAD] = 0.f;  // the degrees are as they were heard
		vk(v)[V_SRATE] = 0.5f;                     // 1/16
		run[v].brain = -1;
		brainsNow();
		if (clockRuns() && lineNow >= 0) {  // at its place in the bar, not from its first stage
			ensureBrain(v);
			StepsBrain& b = run[v].steps;
			b.started = true;
			b.pos = static_cast<int>(lineNow % spb);
			b.inStage = 0.f;
		}
		morphVoice(v);
		dirty = true;
	}
	/// Duplicate + Record (reanalyse 4; Shift + Record before): the first bar of the caught loop written into Steps.
	void exportCatch() {
		if (!st.caught) {
			guide.say("CATCH: nothing caught to write");
			return;
		}
		keep("catch written to Steps");
		for (int v = 0; v < kVoices; v++)
			if (run[v].caught.n > 0)
				writeLoopToSteps(v, run[v].caught);
		st.caught = false;
		dirty = true;
		guide.say("CATCH: written into Steps");
	}
	/// Record in Clip, on a voice that plays another brain: what it played in
	/// the last bar becomes its stages (it plays Steps from now on).
	void catchVoice(int v) {
		take(v, static_cast<int64_t>(std::llround(barSamples())), scratchLoop);
		scratchLoop.on = false;
		if (scratchLoop.n == 0) {
			guide.say("CATCH: voice %d silent last bar", v + 1);
			return;
		}
		keepF("voice %d caught into its stages", v + 1);
		writeLoopToSteps(v, scratchLoop);
		guide.say("CATCH: voice %d > 16 stages STEPS", v + 1);
	}
	/// One sample of a loop.
	void loopStep(int v, Loop& l, bool heard) {
		if (!l.on || l.n == 0)
			return;
		const double to = l.pos + l.by;
		while (l.next < l.n && static_cast<double>(l.ev[l.next].at) < to) {
			const Played& p = l.ev[l.next++];
			if (heard)
				play(v, p.degree, p.e, true);
		}
		l.pos = to;
		if (l.pos >= static_cast<double>(l.len)) {
			l.pos -= static_cast<double>(l.len);
			l.next = 0;
		}
	}
	/// At each block: the loops of a voice at the tempo that plays.
	void loopTempo(Loop& l) {
		const float bpm = ctx.bpm > 1.f ? ctx.bpm : 120.f;
		if (!(l.bpm > 0.f))
			l.bpm = bpm;
		l.by = static_cast<double>(bpm) / static_cast<double>(l.bpm);
	}

	// =====================================================================================
	// The control rate
	// =====================================================================================
	void ensureBrain(int v) {
		Run& r = run[v];
		int b = brainOf(v);
		if (r.brain == b)
			return;
		r.brain = b;
		r.rng.seed(st.seed[v] * 2654435761u + 0x51ED27u);
		r.steps.reset();
		r.unc.reset(r.rng);
		r.rain.reset(r.rng);
		r.fly.reset(r.rng);
		if (b == B_CELLS)  // (the dice of the four others stay where they were)
			r.cells.reset(r.rng);
		r.parrot.reset();
	}

	/// (v10, v8 perf point 1) THE LOAD GOVERNOR. Every control at its top took
	/// 117 % of a core (hôte -O2): eight voices of four or five strikes each,
	/// every strike with its grains and its drop ringing for seconds; ROSEE
	/// alone cracked the rack. When what plays passes kLoadHigh (strikes counted
	/// with their grains and drops, the bodies: Voice::load) the Tails are held
	/// to none (each voice keeps its newest strike, the others fade out in 3 ms);
	/// they come back once the load has stayed under kLoadLow for 2 s. A GEN of
	/// the 19 climates never reaches kLoadHigh (tests/test_v10_melodie.cpp): the
	/// patches as they play are untouched.
	static constexpr float kLoadHigh = 60.f, kLoadLow = 30.f;
	bool govOn = false;
	float govCalm = 0.f;          // seconds the load has stayed under kLoadLow
	float loadNow = 0.f;          // the last load measured (the tests, the tools)
	double govSeconds = 0.0;      // how long it has held the Tails (the tests)
	void governor(float bs) {
		float l = 0.f;
		for (int v = 0; v < kVoices; v++)
			l += voice[v].load();
		loadNow = l;
		if (!govOn && l > kLoadHigh) {
			govOn = true;
			govCalm = 0.f;
			for (int v = 0; v < kVoices; v++)
				voice[v].capTails(0);
		}
		else if (govOn) {
			govSeconds += bs;
			govCalm = l < kLoadLow ? govCalm + bs : 0.f;
			if (govCalm >= 2.f) {
				govOn = false;
				for (int v = 0; v < kVoices; v++)
					voice[v].tailCap = 3;
			}
		}
	}
	void control() {
		float bs = static_cast<float>(kBlock) / rate;
		ondeInbox();  // (lot2012 rosee2) a sound sent by ATELIER (one atomic load when nothing came)
		sentControl();  // (lot2012 rosee5) the tables it sent, into the voices' ONDE
		governor(bs);  // (v10)
		morphStep(kBlock);
		modControl();
		wholeControl();
		transitionControl(bs);
		undo.advance(bs);
		follow(cvEnergyS, clampf(ctx.energyCv, -1.f, 1.f), clampf(bs / 0.02f, 0.f, 1.f));
		if (stepHeld >= 0)
			stepHeldFor += bs;
		// The weather follows the strip in 50 ms.
		weatherS += (clampf(lg(G_WEATHER), 0.f, 1.f) - weatherS) * clampf(bs / 0.05f, 0.f, 1.f);
		// Day and night: one generator of the 281 cycling over the day.
		if (lg(G_DAY) > 0.5f) {
			float half = 30.f * std::exp2(clampf(lg(G_DAYLEN), 0.f, 1.f) * 4.9f);  // 1 .. 30 minutes a day
			dayGen.step(false, false, true, half, half, bs);
			day = static_cast<float>(dayGen.out) * 0.1f;
		}
		else
			day += (0.5f - day) * clampf(bs, 0.f, 1.f);
		float verbScale = lg(G_DAY) > 0.5f ? 1.f + clampf(lg(G_DAYDEPTH), 0.f, 1.f) * (0.5f - day) * 0.6f : 1.f;
		space.set((liveOn ? live : st.knob) + kGlobalBase, verbScale, spaceExtras());
		space.setLowCut(fxCutHz(fin.fxCut));  // (FINAL) FX CUT
		// (FIX2) The weather's lift stays under the top of the knob (Space::repeatsTop):
		// at storm it added 0.13 past the folded top, the loop went over unity (1.04)
		// and the echo rang for ever after Stop (-17 dB at +110 s, the reverb fed by it).
		space.frame.repeats = std::min(clampf(space.frame.repeats + (weather() - 0.35f) * 0.2f, 0.f, 0.95f), Space::repeatsTop(space.frame.color));
		if (space.emptying())
			space.frame.repeats = 0.f;  // PANIC: nothing written again in the memory being emptied

		// The swarm: every fly of every Firefly voice.
		double re = 0.0, im = 0.0;
		int nf = 0;
		for (int v = 0; v < kVoices; v++) {
			if (brainOf(v) != B_FIREFLY)
				continue;
			int n = FireflyBrain::count(lk(v));
			for (int i = 0; i < n; i++) {
				double th = run[v].fly.fly[i].theta;
				re += std::cos(2.0 * 3.141592653589793 * th);
				im += std::sin(2.0 * 3.141592653589793 * th);
				nf++;
			}
		}
		float mre = nf ? static_cast<float>(re / nf) : 0.f, mim = nf ? static_cast<float>(im / nf) : 0.f;
		syncR = std::sqrt(mre * mre + mim * mim);

		// (v1-rosee) EXT: the places the voices take (the one each strikes with,
		// and the one the hand set for its next strike): the module reads them.
		{
			uint32_t want = 0;
			for (int v = 0; v < kVoices; v++) {
				bool now = voice[v].srcNow == OS_EXT && voice[v].active();
				bool next = static_cast<int>(std::lround(lvirt(VI_SOURCE0 + v))) == OS_EXT;
				if (now)
					want |= 1u << extResolve(run[v].extPlace);
				if (next)
					want |= 1u << extResolve(extFromHand(v));
			}
			extWant = want;
		}
		bool solo = false;
		for (const Run& r : run)
			solo = solo || r.solo;
		for (int v = 0; v < kVoices; v++) {
			Run& r = run[v];
			ensureBrain(v);
			if (st.caught && clockRuns())
				loopTempo(r.caught);
			if (r.freeze.on)
				loopTempo(r.freeze);
			voice[v].follow(lk(v));
			const float mainLock = r.lockVx[VX_BANK-VX_FILT];
			if (mainLock >= 0.f) {
				const int row = static_cast<int>(std::lround(bankDefs[0].max * mainLock));
				voice[v].bodyLevel = row >= STRUCK && row < WATER ? .85f : 0.f;
			}
			refreshStageOffsets(v);
			glideControl(v);  // (lot 0812F, glisse) the locks of a stage that slides
			{  // (r2, P1) the voice's filter: a lock of the last strike, a jack, the voice's own
				float fx[4];
				for (int f = 0; f < 4; f++) {  // (lot2012 filtres3) + MODEL
					const ParamDef& d = kVxDefs[VX_FILT + f];
					fx[f] = r.lockVx[f] >= 0.f ? d.min + (d.max - d.min) * r.lockVx[f] : liveValue(vxId(v, VX_FILT + f));
				}
				voice[v].filterSet(static_cast<int>(std::lround(fx[0])), fx[1], fx[2], static_cast<int>(std::lround(fx[3])));
			}
			{  // (lot2012 rosee2) the voice's FOLD, SYMM, F.ENV: a lock of the last strike, a jack, the voice's own
				float fo[3];
				for (int f = 0; f < 3; f++) {
					const int x = VX_FOLD + f;
					const ParamDef& d = kVxDefs[x];
					const float lv = r.lockVx[x - VX_FILT];
					fo[f] = lv >= 0.f ? d.min + (d.max - d.min) * lv : liveValue(vxId(v, x));
				}
				r.foldAmt = clampf(fo[0], 0.f, 1.f);
				r.foldSym = clampf(fo[1], -1.f, 1.f);
				r.foldEnv = clampf(fo[2], -1.f, 1.f);
			}
			{  // (29/12) its envelopes, its drive; the fold as just read
				core::shape::Set& s = vshape[v];
				shapeNow(v);
				vdirt[v].hits = false;  // its fold is of before
				voice[v].dirt = &vdirt[v];
				voice[v].shape = &s;
				voice[v].dirtScale = foldScale;
				venv[v].set(s, true, rate, kBlock);
				if (r.gateLeft <= 0.f)
					venv[v].release();
				if (venv[v].filtOn)
					voice[v].fCut = clampf(voice[v].fCut + venv[v].octaves(s, kBlock) / 9.2f, 0.f, 1.f);
			}
			// The hand: up in 50 ms, back down in two seconds (pressure to OFF: nothing).
			float target = r.held > 0 && lxi(E_PRESSTO) != PT_OFF ? r.pressure : 0.f;
			float k = target > r.activity ? bs / 0.05f : bs / 2.f;
			r.activity += (target - r.activity) * clampf(k, 0.f, 1.f);
			for (float& f : r.flash)
				f = f > 0.f ? f - bs / 0.2f : 0.f;
			bool audible = !r.muted && (!solo || r.solo);
			r.muteGain = audible ? 1.f : 0.f;
			r.level = clampf(lk(v)[V_LEVEL], 0.f, 1.f);
			if (st.soundDb[v] != 0.f)  // (lot 0812B) the level of the starting point the hand gave
				r.level *= std::pow(10.f, st.soundDb[v] / 20.f);
			r.pan = clampf(lk(v)[V_PAN], -1.f, 1.f);
			r.panL = std::cos((r.pan + 1.f) * 0.25f * kPi);
			r.panR = std::sin((r.pan + 1.f) * 0.25f * kPi);
			dewNow(v);  // (lot14)
			voice[v].dewBlock(r.pan, bs);
			r.echo = clampf(lk(v)[V_ECHO], 0.f, 1.f);
			// (ULTIME) SEND A / B: a lock of the stage struck, a MOD jack; else -1 (coreFx itself).
			r.sendAUse = r.lockSendA >= 0.f ? r.lockSendA : (liveOn && live[kVirtId + VI_SENDA0 + v] != coreFx.sendA[v] ? clampf(live[kVirtId + VI_SENDA0 + v], 0.f, 1.f) : -1.f);
			r.sendBUse = r.lockSendB >= 0.f ? r.lockSendB : (liveOn && live[kVirtId + VI_SENDB0 + v] != coreFx.sendB[v] ? clampf(live[kVirtId + VI_SENDB0 + v], 0.f, 1.f) : -1.f);
			r.space = clampf(lk(v)[V_SPACE], 0.f, 1.f) * (0.7f + 0.6f * weather()) * verbScale * (1.f + trSpaceS);
			r.echo *= 1.f + 0.6f * trSpaceS;
			// The pressure to a send (MOD).
			if (lxi(E_PRESSTO) == PT_SPACE)
				r.space += 0.8f * clampf(r.activity, 0.f, 1.f) * clampf(lx(E_PRESSAMT), 0.f, 1.f);
			else if (lxi(E_PRESSTO) == PT_ECHO)
				r.echo += 0.8f * clampf(r.activity, 0.f, 1.f) * clampf(lx(E_PRESSAMT), 0.f, 1.f);
			// Waiting strikes whose time has come.
			for (Pending& p : r.pend)
				if (p.used && !p.atLine && p.at <= now + kBlock) {
					p.used = false;
					brainPlay(v, p.degree, p.e);
				}
			// The brain.
			if (!brainRuns(v))
				continue;
			int b = brainOf(v);
			BrainIn in = brainIn(v);
			if (v == selected)
				densityShown = in.density;
			BrainOut out;
			float unit = unitSeconds(v);
			float du = bs / unit;
			switch (b) {
				case B_STEPS:
					if (!locked(v))
						r.steps.advance(du, st.seq[v], in, r.rng, out);
					break;
				case B_UNCERT:
					r.unc.flow(bs, lk(v), r.rng);
					if (!locked(v))
						r.unc.advance(du, in, r.rng, out);
					break;
				case B_RAIN:
					r.rain.advance(du, bs, in, r.rng, out);
					break;
				case B_CELLS:
					if (!locked(v))
						r.cells.advance(du, in, r.rng, out);
					break;
				case B_PARROT:
					if (!locked(v))
						r.parrot.advance(du, now, in, r.rng, out);
					break;
				default: {
					float coupling = clampf(lk(v)[V_FCOUPLE] + 0.5f * busyOf(v) + 0.5f * (in.weather - 0.35f), 0.f, 1.f);
					r.fly.advance(du, mre, mim, coupling, bs, in, r.rng, out);
					break;
				}
			}
			schedule(v, out, false);
		}
		// Scene buttons held: a store.
		for (int i = 0; i < kClimates; i++)
			if (sceneHeld[i] >= 0.f) {
				sceneHeld[i] += bs;
				if (sceneHeld[i] >= kStoreSeconds && !sceneUsed[i]) {
					sceneUsed[i] = true;
					storeSerial[i] = holdScene(i) ? undo.serial : 0u;
				}
			}
		if (touchLinger > 0.f) {
			touchLinger -= bs;
			if (touchLinger <= 0.f && touched == 0)
				touchParam = -1;
		}
		guide.advance(bs);
		frameLeft -= bs;
		if (frameLeft <= 0.f) {
			frameLeft += kFrameSeconds;
			if (frameLeft < 0.f)
				frameLeft = kFrameSeconds;
			drawFrame();
		}
		viewLeft -= bs;
		if (viewLeft <= 0.f) {
			viewLeft = 1.f / 30.f;
			publish();
		}
	}

	// =====================================================================================
	// Audio
	// =====================================================================================
	struct Out {
		float left = 0.f, right = 0.f;
		float voice[kVoices] = {};
		float gate[kVoices] = {}, pitch[kVoices] = {}, vel[kVoices] = {};
		float cvOut[core::kCvOuts] = {};  // the two CV OUT, the sources chosen
	};

	bool engineFrozen = false;  // (freeze, 22/11) set by the module at each sample
	Out process(const Ctx& c) {
		ctx = c;
		Out out;
		if (mutesWait() && !clockRuns())
			landMutes();  // (r2, J5) the clock stopped: what waited for the bar lands now
		if (ultWait.op && !clockRuns())
			ultLand();  // (lot2012 retourC) Stop: a GEN / MUTATE waiting lands now, as FORET and BRUME (not at the next Play)
		// (fusion: fix-core) Stop: the insert's tail goes (core::Insert::flush()).
		{
			bool runs = clockRuns();
			if (ranBefore && !runs) {
				for (auto& lane : whole.lane) lane.cancel();
				for (Run& r : run) {
					r.parked = true;
					r.gateLeft = 0.f;
					for (auto& p : r.pend) p.used = false;
				}
				bool voiceIns = false;  // (v1-rosee) a voice's insert sounding: the same dip, the same flush
				for (const core::Insert& vi : vins)
					voiceIns = voiceIns || vi.s.on();
				if (ins.s.on() || voiceIns)
					stopDipPhase = 1;
				else
					ins.flush(true);
				if (!voiceIns)
					for (core::Insert& vi : vins)
						if (vi.sounding())
							vi.flush(true);
			}
			ranBefore = runs;
			if (stopDipPhase == 1) {
				stopDip -= 1.f / (0.005f * rate);
				if (stopDip <= 0.f) {
					stopDip = 0.f;
					ins.flush(true);
					for (core::Insert& vi : vins)  // (v1-rosee)
						if (vi.sounding())
							vi.flush(true);
					stopDipPhase = 2;
				}
			}
			else if (stopDipPhase == 2) {
				stopDip += 1.f / (0.005f * rate);
				if (stopDip >= 1.f) {
					stopDip = 1.f;
					stopDipPhase = 0;
				}
			}
		}
		// The MOD jacks (onto the controls at each block: modControl()).
		mod.setJacks(c.mod, c.modWired, c.cvOutWired);
		// No Push Core: ROSÉE keeps a clock of its own.
		if (clockRuns())
			rateClock.onSample(rate, ctx.bpm > 1.f ? ctx.bpm : 120.f, [&](int64_t t) { machineTick(t); });
		else {
			rateClock.stop();
			rateClock.ask(rateKnob, false);
		}
		if (!c.hasCore) {
			tickAcc += coreTicksPerSample();
			while (tickAcc >= 1.0) {
				tickAcc -= 1.0;
				onTick(ownTick++, c);
			}
		}
		if (++blockPos >= kBlock) {
			blockPos = 0;
			control();
		}
		bool runs = clockRuns();
		float dryL = 0.f, dryR = 0.f, eL = 0.f, eR = 0.f, rL = 0.f, rR = 0.f;
		float cAL = 0.f, cAR = 0.f, cBL = 0.f, cBR = 0.f;  // (2026-11-05) to Core's shared FX
		float cCL = 0.f, cCR = 0.f, cDL = 0.f, cDR = 0.f;  // (v1 coherence) buses C, D
		float dt = 1.f / rate;
		// A CUT of the rack: the dry voices out in 5 ms on its last beat.
		if (trCut || cutGain < 1.f) {
			float target = trCut ? 0.f : 1.f;
			cutGain += (target - cutGain) * (1.f / (0.005f * rate));
			if (std::fabs(target - cutGain) < 1e-4f)
				cutGain = target;
		}
		if (!engineFrozen)
			lyra.step(voice, kVoices);  // (LOT0312) LYRA: the Lyra-8's voices, crossed by pairs, before the voices
		for (int v = 0; v < kVoices; v++) {
			Run& r = run[v];
			if (runs) {  // silent: a loop caught or frozen goes on unheard, in its place
				if (st.caught)
					loopStep(v, r.caught, !resting);
				if (r.freeze.on)
					loopStep(v, r.freeze, !resting && !st.caught);
			}
			if (voice[v].srcNow == OS_EXT) {  // (v1-rosee) the sound from elsewhere, this sample
				int pl = extResolve(r.extPlace);
				voice[v].extIn = pl >= 0 && pl < EF_COUNT ? c.ext[pl] : 0.f;
			}
			voice[v].src.penvOct = mod.penvSemisNow() / 12.f;  // (lot1512 sounddesign) MOD:PITCH (0 at rest)
			float y = engineFrozen ? 0.f : voice[v].process();  // (freeze, 22/11) FROZEN: the tape plays
			// (lot14) Its two sides, when its strikes stand apart (else yL = yR = y, one sound).
			bool wide = !engineFrozen && voice[v].wide;
			float yL = wide ? voice[v].outL : y, yR = wide ? voice[v].outR : y;
			if (!engineFrozen && whole.lane[v].play(yL,yR,r.gateLeft > 0.f,c.sidechain)) wide = true;
			// (lot2012 rosee2) the voice's FOLD, (29/12) its drive (nothing set: not run), then the envelope over it all.
			vdirt[v].after(yL, yR, vshape[v], rate, foldScale);
			if (venv[v].vol.on) {
				const float g = venv[v].volume();
				yL *= g;
				yR *= g;
			}
			r.transportGain = r.parked ? std::fmax(0.f, r.transportGain - dt * 50.f) : std::fmin(1.f, r.transportGain + dt * 50.f);
			yL *= r.transportGain;
			yR *= r.transportGain;
			y = wide ? 0.5f * (yL + yR) : yL;
			if (!wide)
				yR = yL;
			// The levels move smoothly: a mute, a turn, a morph never click.
			r.meter = std::fabs(y) > r.meter ? std::fabs(y) : r.meter * 0.9995f;
			if (++r.scopeDiv >= 16) {
				r.scopeDiv = 0;
				r.scope[r.scopePos] = y;
				r.scopePos = (r.scopePos + 1) % 48;
			}
			gainSmooth(r);
			// (v1-rosee) The voice's insert, before its level (a mute, the level, the
			// pan do not move what a drive hears), in volts. None: nothing run.
			core::Insert& vi = vins[v];
			if (vi.sounding()) {
				float il, ir;
				if (wide) {  // (lot14)
					il = 5.f * yL;
					ir = 5.f * yR;
					vi.pre(il, ir);
				}
				else
					vi.preMono(engineFrozen ? 0.f : 5.f * y, il, ir);
				vi.post(il, ir);
				if (stopDipPhase) {
					il *= stopDip;
					ir *= stopDip;
				}
				float g = r.gLevel * r.gMute * cutGain * 0.2f;
				float aL = std::isfinite(il) ? il * g : 0.f, aR = std::isfinite(ir) ? ir * g : 0.f;
				float pl = r.gL, pr = r.gR;  // a stereo voice: the pan's law on each side, a balance
				if (!c.voiceOut[v]) {
					if (wide) {  // (lot14) a far strike: more of it in the reverb
						rL += voice[v].roomL * r.transportGain * 5.f * g * pl;
						rR += voice[v].roomR * r.transportGain * 5.f * g * pr;
					}
					dryL += aL * pl;
					dryR += aR * pr;
					eL += aL * pl * r.gEcho;
					eR += aR * pr * r.gEcho;
					rL += aL * pl * r.gSpace;
					rR += aR * pr * r.gSpace;
					float sa = r.sendAUse >= 0.f ? r.sendAUse : coreFx.sendA[v];
					float sb = r.sendBUse >= 0.f ? r.sendBUse : coreFx.sendB[v];
					cAL += aL * pl * sa;
					cAR += aR * pr * sa;
					cBL += aL * pl * sb;
					cBR += aR * pr * sb;
					cCL += aL * pl * coreFx.sendC[v];
					cCR += aR * pr * coreFx.sendC[v];
					cDL += aL * pl * coreFx.sendD[v];
					cDR += aR * pr * coreFx.sendD[v];
				}
				out.voice[v] = 5.f * 0.5f * (aL + aR);  // its own output is mono: the two sides summed
			}
			else {
			float a = y * r.gLevel * r.gMute * cutGain;
			float pl = r.gL, pr = r.gR;
			if (wide) {  // (lot14) two sides
				const float g = r.gLevel * r.gMute * cutGain;
				const float sepG = g * sepFade[v].step(c.voiceOut[v], rate);
				if (sepG > 0.f) {
					const float aL = yL * sepG * pl, aR = yR * sepG * pr;
					dryL += aL;
					dryR += aR;
					eL += aL * r.gEcho;
					eR += aR * r.gEcho;
					rL += aL * r.gSpace + voice[v].roomL * r.transportGain * sepG * pl;
					rR += aR * r.gSpace + voice[v].roomR * r.transportGain * sepG * pr;
					const float sa = r.sendAUse >= 0.f ? r.sendAUse : coreFx.sendA[v];
					const float sb = r.sendBUse >= 0.f ? r.sendBUse : coreFx.sendB[v];
					cAL += aL * sa;
					cAR += aR * sa;
					cBL += aL * sb;
					cBR += aR * sb;
					cCL += aL * coreFx.sendC[v];
					cCR += aR * coreFx.sendC[v];
					cDL += aL * coreFx.sendD[v];
					cDR += aR * coreFx.sendD[v];
				}
			}
			else {
			// A voice whose own output is cabled leaves the mix and the sends.
			// (v1 coherence) over 4 ms (its own jack keeps all of it).
			const float sepW = sepFade[v].step(c.voiceOut[v], rate);
			if (sepW > 0.f && a != 0.f) {  // silent mono voice: keep the fade ticking, skip the mix and sends
				const float aOwn = a;
				a *= sepW;
				dryL += a * pl;
				dryR += a * pr;
				eL += a * pl * r.gEcho;
				eR += a * pr * r.gEcho;
				rL += a * pl * r.gSpace;
				rR += a * pr * r.gSpace;
				float sa = r.sendAUse >= 0.f ? r.sendAUse : coreFx.sendA[v];  // (ULTIME) a lock, a jack
				float sb = r.sendBUse >= 0.f ? r.sendBUse : coreFx.sendB[v];
				cAL += a * pl * sa;
				cAR += a * pr * sa;
				cBL += a * pl * sb;
				cBR += a * pr * sb;
				cCL += a * pl * coreFx.sendC[v];  // (v1 coherence)
				cCR += a * pr * coreFx.sendC[v];
				cDL += a * pl * coreFx.sendD[v];
				cDR += a * pr * coreFx.sendD[v];
				a = aOwn;  // its own jack: all of it
			}
			}
			out.voice[v] = 5.f * a;
			}
			bool gate = r.gateLeft > 0.f;
			if (r.gateRetrig) {
				r.gateRetrig = false;
				gate = false;
			}
			else if (gate)
				r.gateLeft -= dt;
			out.gate[v] = gate && r.gMute > 0.5f ? 10.f : 0.f;
			out.pitch[v] = r.pitch;
			out.vel[v] = 10.f * r.vel;
		}
		{  // (lot1512 sounddesign) the eight voices as the parts the followers hear
			static const char* const kParts[kVoices] = {"VOICE 1", "VOICE 2", "VOICE 3", "VOICE 4", "VOICE 5", "VOICE 6", "VOICE 7", "VOICE 8"};
			mod.src.partCount = kVoices;
			mod.src.partNames = kParts;
			for (int v = 0; v < kVoices; v++)
				mod.src.part[v] = out.voice[v];
		}
		// (freeze, 22/11) FROZEN (core/MachineFreeze.hpp): no voice, no insert, no
		// space, no master computed; the module plays its tape (the CV OUT too).
		if (engineFrozen) {
			coreAL = coreAR = coreBL = coreBR = 0.f;
			coreCL = coreCR = coreDL = coreDR = 0.f;
			guideTime(dt);
			now++;
			return out;
		}
		// The insert, PRE: on the dry voices (units of the machine: 1 = 5 V).
		// (ULTIME) Its MIX under a MOD jack: the value as it plays, for this
		// sample only (the insert's own setting is left as the hand set it).
		float insHand = ins.s.mix;
		bool insModded = liveOn && live[kVirtId + VI_INSDOSE] != insHand;
		if (insModded)
			ins.s.mix = clampf(live[kVirtId + VI_INSDOSE], 0.f, 1.f);
		// (ultime v2_b) Its main settings under a jack: played this sample (Insert::play).
		for (int i = 0; i < insModCount; i++) {
			int fx, k;
			if (core::insertModAt(insModPlace[i], fx, k))
				ins.play(fx, k, live[kInsRef + insModPlace[i]]);
		}
		// (r2, D9) The locks of the insert the voices' last strikes hold (the last voice wins).
		if (ins.s.on())
			for (int v = 0; v < kVoices; v++) {
				const Run& rv = run[v];
				if (rv.lockIns[LI_MIX] >= 0.f) {
					insModded = true;
					ins.s.mix = clampf(rv.lockIns[LI_MIX], 0.f, 1.f);
				}
				const core::InsertSpec& sp = core::insertSpec(ins.s.fx);
				for (int k = 0; k < sp.count && k < LI_COUNT - LI_SET0; k++)
					if (rv.lockIns[LI_SET0 + k] >= 0.f) {
						float u = rv.lockIns[LI_SET0 + k];
						int n = sp.p[k].steps;
						ins.play(ins.s.fx, k, n > 1 ? std::round(u * static_cast<float>(n - 1)) : u);
					}
			}
		const bool insPre = ins.preActive();
		ins.preScaled(dryL, dryR, 5.f);
		if (stopDipPhase && insPre) {  // (FIX2) the Stop's dip, the insert's path only
			dryL *= stopDip;
			dryR *= stopDip;
		}
		float oeL = 0.f, oeR = 0.f, orL = 0.f, orR = 0.f;
		// (2026-11-19, r4 perf) The echo and the reverb asleep after 1 s of silence
		// in and out (core/Doze.hpp; a probe every 0.1 s: an echo held rings on).
		// (v10) What comes in under -114 dBFS is silence too: the last 1e-9 V of the
		// strikes kept the space awake (10 to 17 % of a core) long after Stop.
		constexpr float kQuietIn = 4e-6f;  // units of 5 V
		if (spaceDoze.run(std::fmax(std::fmax(std::fabs(eL), std::fabs(eR)), std::fmax(std::fabs(rL), std::fabs(rR))) > kQuietIn, dt)) {
			space.process(eL, eR, rL, rR, lg(G_ECHO_SYNC) > 0.5f && ctx.running, oeL, oeR, orL, orR);
			spaceDoze.heard(std::fmax(std::fmax(std::fabs(oeL), std::fabs(oeR)), std::fmax(std::fabs(orL), std::fabs(orR))), dt);
		}
		float l = dryL + oeL * lg(G_ECHO_LEVEL) + orL * lg(G_VERB_LEVEL);
		float rr = dryR + oeR * lg(G_ECHO_LEVEL) + orR * lg(G_VERB_LEVEL);
		// DC out (10 Hz), the master, a soft ceiling at 10 V.
		float dc = 2.f * kPi * 10.f / rate;
		dcL += (l - dcL) * dc;
		dcR += (rr - dcR) * dc;
		// (r2, son.md S3) A climate GEN made: its loudness measured as it plays
		// (before the master: the hand's knob is not compensated), then its own.
		if (genMatch.active || checkSeen > 0.f)
			levelHand();
		if (genMatch.active) {
			const float ref = 5.f * kGenMasterRef;
			bool done = genMatch.feed(ref * (l - dcL), ref * (rr - dcR));
			st.trim = genMatch.want;
			if (done) {
				levelDone();
				checkStart();
			}
		}
		else if (checkSeen > 0.f)
			checkStep((l - dcL) * 5.f * kGenMasterRef, (rr - dcR) * 5.f * kGenMasterRef, dt);
		{  // (r4) what is heard, K-weighted over two seconds (the units of genMatch)
			const float ref = 5.f * kGenMasterRef * trimNow;
			float a = liveKl.process(0.1f * ref * (l - dcL)), b = liveKr.process(0.1f * ref * (rr - dcR));
			liveE += (static_cast<double>(a) * a + static_cast<double>(b) * b - liveE) * liveK;
		}
		levelmatch::glide(trimNow, st.trim, rate);
		if (learnLeft > 0.f)
			learnCrest(5.f * kGenMasterRef * trimNow * std::fmax(std::fabs(l - dcL), std::fabs(rr - dcR)), dt);
		energyLevel((l - dcL) * trimNow, (rr - dcR) * trimNow, dt);
		float gm = trimNow != 1.f ? gMaster * trimNow : gMaster;
		if (nrgGain != 1.f)
			gm *= nrgGain;
		{  // (v10) DOUBLE and QUAD: more strikes a bar, the level held (kRateDb)
			const float want = rateGainOf(rateClock.rate);
			if (rateGain != want) {
				rateGain += (want - rateGain) * (20.f / rate);  // 50 ms
				if (std::fabs(rateGain - want) < 1e-4f)
					rateGain = want;
			}
			if (rateGain != 1.f)
				gm *= rateGain;
		}
		l = (l - dcL) * gm;
		rr = (rr - dcR) * gm;
		// Duck (FX): the side-chain bus lowers everything; at 0 it is exactly 1.
		// (2026-11-05) core::dyn::Duck: Duck its depth, DuckRel its release (the
		// law of before), attack (1 ms at least: no click), hold, curve on FX 6/6.
		// The attack is the speed of the gain going down (the envelope itself
		// follows the kick at once, as before, then holds and releases).
		core::dyn::DuckSet ds;
		ds.depth = clampf(lx(E_DUCK), 0.f, 1.f);
		ds.attackMs = 0.f;
		ds.holdMs = duckHoldMs(liveOn ? clampf(live[kVirtId + VI_DUCKHOLD], 0.f, 1.f) : coreFx.duckHold);  // (ULTIME) a jack over it
		const float duckRel = lx(E_DUCKREL);
		if (duckRel != duckRelFor) {
			duckRelFor = duckRel;
			duckRelMs = duckReleaseMs(duckRel);
		}
		ds.releaseMs = duckRelMs;
		ds.curve = liveOn ? clampf(live[kVirtId + VI_DUCKCURVE], 0.f, 1.f) : coreFx.duckCurve;
		float dw = duckDyn.process(ds, clampf(ctx.sidechain, 0.f, 1.f));
		if (dw < duckDown)
			duckDown += (1.f - std::exp(-1000.f / (duckAttackMs(liveOn ? clampf(live[kVirtId + VI_DUCKATK], 0.f, 1.f) : coreFx.duckAttack) * rate))) * (dw - duckDown);
		else
			duckDown = dw;
		float dg = duckDown;
		duckEnv = 1.f - dg;
		if (dg != 1.f) {
			l *= dg;
			rr *= dg;
		}
		{
			float g = 5.f * dg * gm;  // volts, as the voices leave (units: 1 = 5 V); (r2) the trim too
			coreAL = cAL * g;
			coreAR = cAR * g;
			coreBL = cBL * g;
			coreBR = cBR * g;
			coreCL = cCL * g;
			coreCR = cCR * g;
			coreDL = cDL * g;
			coreDR = cDR * g;
		}
		gMaster += (masterLaw(lg(G_MASTER)) * kTrim - gMaster) * 0.001f;
		out.left = 5.f * soft(l);
		out.right = 5.f * soft(rr);
		// The insert, POST: at the very end (it also moves its fades).
		ins.post(out.left, out.right);
		if (stopDipPhase && !insPre) {  // (FIX2) the Stop's dip, POST: the output
			out.left *= stopDip;
			out.right *= stopDip;
		}
		if (insModded)
			ins.s.mix = insHand;
		// CV OUT 1-2: the sources chosen.
		cvFrame.lfo = 0.f;
		cvFrame.energy = weather();
		cvFrame.morph = morph.on ? static_cast<float>(morph.t < 1.0 ? morph.t : 1.0) : 0.f;
		cvFrame.natural[CVN_GATE] = out.gate[selected] > 5.f ? 1.f : 0.f;
		cvFrame.natural[CVN_PITCH] = out.pitch[selected];
		cvFrame.natural[CVN_VEL] = run[selected].vel;
		cvFrame.natural[CVN_DENSITY] = densityShown;
		cvFrame.natural[CVN_DAY] = day;
		for (int k = 0; k < core::kCvOuts; k++)
			out.cvOut[k] = mod.outVolts[k] = mod.outWired[k] || mod.a.source[k] != core::CVS_OFF
			                                     ? mod.cvVolts(k, modTable(), cvFrame, [&](int ref) { return liveValue(modRef(ref)); })
			                                     : 0.f;
		guideTime(dt);
		now++;
		return out;
	}
	/// The master at 100 %: the eight voices together near the house's 5 V.
	/// (FIX2) x1.778 (+5 dB, was 0.7): ROSEE still did not cut through the rack
	/// (climates -26.1 LUFS median, 10 dB under FORET; the mix without it -0.1 dB).
	/// Every climate, the hand's, the patches of before; a GEN is matched at this
	/// master (kGenMasterRef) so a new GEN stays where it was, and the GEN trims a
	/// patch of before carries come down by as much (loadR2, version < 5).
	static constexpr float kTrim = 0.7f * 1.7783f;
	static constexpr float kTrimLift = 0.5623f;  // -5 dB: a GEN trim of before, under the new master
	// (r2, son.md S3) What a climate GEN made is matched to: the factory's median
	// (-17.1 LUFS) at the Master of a new ROSEE (0.84 x kTrim).
	// (crash test, 17/11) -24.5 (was -17): a GEN came out 8 to 16 dB over the
	// factory climates; both now sit at the median of the climates + 5 dB.
	// (réanalyse 3) -19.5 (was -24.5): FIX2 took the climates +5 dB and left GEN
	// where it was, so a GEN came out 6.7 dB under the climates (64 GEN: median
	// -27.0 dB RMS against -20.3 for the eleven climates, tools/reana_melodie_rosee.cpp
	// gen); the GEN of a patch of before keep their trims (saved), as they were.
	static constexpr float kGenLufs = -19.5f;
	static constexpr float kGenBefore = 0.4217f;  // -7.5 dB: a trim GEN measured at -17
	/// (crash test, 17/11) A patch of before: a factory climate (by its name)
	/// with no trim gets the factory's level (climateTrim), as a new one does.
	bool trimsCurrent = false;  // the patch read carries the trims of now (" Z 4"): nothing to bring
	void retrofitTrims() {
		if (trimsCurrent)
			return;
		for (int i = 0; i < kClimates; i++) {
			if (slot[i].trim == 1.f) {
				int f = factoryNamed(slot[i].name);
				if (f >= 0)
					slot[i].trim = climateTrim(f);
			}
			if (hand[i].trim == 1.f) {
				int f = factoryNamed(hand[i].name);
				if (f >= 0)
					hand[i].trim = climateTrim(f);
			}
		}
		if (st.trim == 1.f && climate >= 0 && climate < 8 && factoryNamed(slot[climate].name) >= 0) {
			st.trim = slot[climate].trim;  // heard gliding there (trimNow), as a new module does
		}
	}
	static constexpr float kGenMasterRef = 0.84f * kTrim;
	/// (v10) How far the match may lift the trim at each 100 ms block (LevelMatch::riseDb).
	static constexpr float kMatchRiseDb = 2.f;
	static constexpr float kFirstGenTrim = 0.45f;  // (v6) the trim a first GEN starts from (was 0.85)
	/// (v10) The trim a first GEN of each climate starts from: the median of the
	/// trims its GEN end on (7 seeds, tools/v10_rosee_trims.cpp), 6 dB under (the
	/// match comes down at once, climbs 2 dB a block: kMatchRiseDb; one seed to
	/// the next the trim moves 3 to 10 times, so a start at the median came in
	/// 6 dB loud on FOREST's first seed).
	static float firstGenTrim(int style) {
		//                                 MINIMAL AMBIENT DUB   TECHNO PSY   FOREST GLITCH BELLS
		// (pass 2) 12 draws, the voices of GEN all heard (gen::hearVoice)
		// (corr melodie, M10 M11) DUB (an octave up) and the hard climates (CLIP mixed at 15 %, their
		// registers) end higher: their medians again, 7 seeds of tools/v10_rosee_trims.cpp (MENTAL
		// ACIDCORE: test_lot0812f_gensons_mental). Before: DUB 1.045, TEKNO 0.472, HARD 0.466, DARKPSY
		// 0.574, TRIBE 0.444, HARDTEK 0.487, HARDCORE 0.413, MENTAL 0.599, ACIDCORE 0.497.
		static const float kMedian[gen::ST_COUNT] = {0.913f, 1.172f, 1.360f, 0.765f, 1.027f, 1.223f, 1.674f, 1.900f,
		                                             // TEKNO HARD  GOA    FULL-ON DARKPSY HI-TECH PSYCHILL DOWNTMPO
		                                             0.596f, 1.038f, 0.849f, 0.780f, 0.748f, 1.207f, 1.057f, 1.137f,
		                                             // TRIBE HARDTEK HARDCORE
		                                             0.560f, 0.508f, 0.759f,
		                                             // (lot 0812F gensons) MENTAL ACIDCORE (5 seeds at 190 BPM: test_lot0812f_gensons_mental)
		                                             0.946f, 1.045f,
		                                             // (lot 1212 styles) FREE: the median of the others until measured (tests/test_lot1212_styles_free.cpp)
		                                             1.0f};
		// BELLS, HI-TECH (short strikes with air between: nothing piles up, few blocks to climb on): 2 dB under.
		return (style == gen::ST_BELLS || style == gen::ST_HITECH ? 0.8f : 0.5f) * kMedian[clampi(style, 0, gen::ST_COUNT - 1)];
	}
	levelmatch::Matcher genMatch;
	/// (r4, live) THE LEVEL KEPT BY MUTATE: a MUTATE (a voice, the rack's, back
	/// to the anchors) is measured as a GEN is (genMatch), the target being the
	/// loudness heard just before it instead of a new ROSEE's: the climate stays
	/// where the liver had it (MUTATE moved it 3 dB over a set:
	/// tests/test_r4_rack_level.cpp).
	levelmatch::KWeight liveKl, liveKr;
	double liveE = 0.0, liveK = 1.0 / 96000.0;
	void mutateKeepLevel(float before) {
		st.drawn = ++drawnLast;
		// (lot 30) The GEN or the MUTATE before it still finds its level (no LEVEL turned since: levelHand()):
		// this one goes there too, not where the climate happened to be on its way (AMBIENT: 8 dB under for good).
		if (genMatch.active || checkSeen > 0.f)
			before = genMatch.target;
		if (before > levelmatch::Matcher::kSilentLufs) {
			levelStop();
			genMatch.start(before, st.trim);
			genMatch.ceiling = 7.5f;
			genMatch.riseDb = kMatchRiseDb;  // (v10)
			genMatch.earlyRoom = 1.f;        // (pass 2) a GEN before left its own
			genMatch.peakSkip = 0.f;         // (lot2012 niveaux3) a MUTATE as before
		}
	}
	float trimNow = 1.f;
	/// Starts the measure of what plays (a GEN of a new ROSEE: r2.genLevel), from `from`.
	void levelStart(float from) {
		// (crash test, 17/11) Every GEN is measured, an old patch's too (r2.genLevel
		// stays in the patch, no longer asked).
		st.trim = from;
		st.drawn = ++drawnLast;
		levelStop();
		learnLeft = kLearnSeconds;
		checkAsk = true;
		genMatch.start(kGenLufs, from);
		genMatch.riseDb = kMatchRiseDb;  // (v10) up by 2 dB a block at most (the first GEN of AMBIENT at 10 V)
		genMatch.earlyRoom = 1.5f;       // (v10) and room for crests not heard yet, the first second ((pass 2) 2 before learnCrest)
		genMatch.ceiling = 7.5f;  // volts at a new ROSEE's Master (the soft ceiling is at 10); (réanalyse 3) 7.5 (was 7; at 8.5, 14 GEN in 64 crested over 8 V)
		genMatch.peakSkip = kPeakSkip;  // (lot2012 niveaux3)
	}
	/// (lot2012 niveaux3) A lone crest 2 dB over the others is left out of the ceiling (LevelMatch
	/// peakSkip): at its next strike it reaches 9.4 V, under kLearnCrest.
	static constexpr float kPeakSkip = 0.8f;
	/// (v10, pass 2) WHAT TWO SECONDS DO NOT HEAR. Draw 1 of every climate stayed under
	/// 9 V; over 8 draws FOREST's first bar passed it 741 times, BELLS 34, DUB 16: the
	/// loud strike comes after the match has lifted the quiet ones. And AMBIENT landed
	/// from -21.8 to -12.5 LUFS. So after a GEN (the trim only, never the hand's Master):
	///  - for kLearnSeconds a crest over kLearnCrest (8.9 V once through the soft
	///    ceiling) takes the trim down at once, and it stays there;
	///  - when the match ends, ten more seconds of sound are measured, then the trim
	///    glides to what they ask, 1.5 dB a second (9 dB down or 6 up at most, under the
	///    match's ceiling); (lot2012 niveaux3) 1.5 dB over 8 s, 1.5 dB at most. A control turned, a scene, a MUTATE: it stops.
	/// A patch read, a scene recalled: none of it.
	static constexpr float kLearnSeconds = 16.f, kLearnCrest = 9.5f;
	static constexpr int kCheckEvery = 5;  // 20 blocks, one each half second
	static constexpr float kCheckDown = 0.841f, kCheckUp = 1.189f;  // (lot2012 niveaux3) +-1.5 dB
	static constexpr float kCheckRate = 0.0216f;  // (lot2012 niveaux3) ln(10^(0.1875/20)): 0.19 dB a second
	levelmatch::Matcher genCheck;
	bool checkAsk = false;
	float learnLeft = 0.f;
	float checkSeen = 0.f;  // the trim as the check knows it (0: no check): another one = stop
	float checkTo = 0.f;    // the trim it glides to (0: it still listens)
	void checkStop() {
		genCheck.stop();
		checkSeen = checkTo = 0.f;
		checkAsk = false;
	}
	/// A GEN drawn into a scene that did not play (genInto) is heard for the first
	/// time: its level is measured then, from `from`, as the first GEN's.
	uint32_t asideDrawn[kClimates] = {};
	void firstHeard(float from) {
		const uint32_t d = st.drawn;
		if (!d || climate < 0 || climate >= kClimates || d != asideDrawn[climate])
			return;
		asideDrawn[climate] = 0;
		levelStart(from);
		for (Climate* c : {&slot[climate], &hand[climate]})
			if (c->drawn == d)
				c->drawn = st.drawn;
	}
	void levelStop() {
		genMatch.stop();
		checkStop();
		learnLeft = 0.f;
		handAt[0] = -1.f;
	}
	/// (corrlis) A voice's LEVEL turned while the match listens (it hears them: its trim worked
	/// against the hand): the trim stays where it is.
	float handAt[kVoices] = {-1.f};  // the LEVELs as the match began, [0] < 0: not read yet
	void levelHand() {
		if (handAt[0] < 0.f) {
			for (int v = 0; v < kVoices; v++)
				handAt[v] = vk(v)[V_LEVEL];
			return;
		}
		for (int v = 0; v < kVoices; v++)
			if (vk(v)[V_LEVEL] != handAt[v]) {
				levelDone();
				levelStop();
				return;
			}
	}
	/// (corrlis) What a GEN still measures when the patch is saved goes on once read (after load()).
	template <typename A>
	void levelKeep(A& a) {
		genMatch.keep(a);
		genCheck.keep(a);
		a(checkAsk), a(learnLeft), a(checkSeen), a(checkTo);
		for (int k = 0; k < 2; k++)
			for (int i = 0; i < kClimates; i++) {
				auto& c = k ? hand[i] : slot[i];
				bool of = c.drawn == st.drawn;
				a(of);
				if (A::reads)
					c.drawn = of ? 1 : 0;
			}
	}
	std::string levelSave() {
		core::KeepOut o;
		if (genMatch.active || checkSeen > 0.f || learnLeft > 0.f)
			levelKeep(o);
		return o.text;
	}
	void levelLoad(const char* text) {
		core::KeepIn in(text);
		levelKeep(in);
		handAt[0] = -1.f;
		st.drawn = drawnLast = 1;
		drawnDone = 0;
		if (!in.whole() || (checkSeen > 0.f && !core::keptValue(st.trim, checkSeen)))
			levelStop();
	}
	void checkStart() {
		if (!checkAsk)
			return;
		checkAsk = false;
		genCheck.start(kGenLufs, st.trim);
		genCheck.every = kCheckEvery;
		genCheck.ceiling = 7.5f;
		genCheck.peakSkip = kPeakSkip;  // (lot2012 niveaux3)
		checkSeen = st.trim;
		checkTo = 0.f;
	}
	void checkStep(float l, float r, float dt) {
		if (st.trim != checkSeen) {
			checkStop();
			return;
		}
		if (genCheck.active) {
			if (!genCheck.feed(l, r))
				return;
			if (genCheck.blocks < 8) {  // too little sound to say anything
				checkStop();
				return;
			}
			// (lot2012 niveaux3) +-1.5 dB at most (was -9 / +6): heard 12 s into a GEN, its 2.8 dB
			// in 2 s was a jump of the climate by itself.
			checkTo = clampf(genCheck.want, kCheckDown * st.trim, kCheckUp * st.trim);
			if (std::fabs(checkTo / st.trim - 1.f) < 0.06f)  // half a dB
				checkStop();
			return;
		}
		const float step = 1.f + kCheckRate * dt;  // (lot2012 niveaux3) 1.5 dB over 8 s (was 1.5 dB a second)
		st.trim = checkTo > st.trim ? std::min(checkTo, st.trim * step) : std::max(checkTo, st.trim / step);
		checkSeen = st.trim;
		if (st.trim == checkTo) {
			levelDone();
			checkStop();
		}
	}
	void learnCrest(float pk, float dt) {
		learnLeft -= dt;
		if (!(pk > kLearnCrest))
			return;
		trimNow *= kLearnCrest / pk;
		if (trimNow < st.trim) {
			st.trim = trimNow;
			if (genMatch.active)
				genMatch.want = trimNow;
			else
				levelDone();
			if (checkSeen > 0.f) {
				checkSeen = trimNow;
				if (checkTo > trimNow)
					checkStop();
			}
		}
	}
	/// The measure is over: the trim goes to every climate that holds this GEN. (corrjeu, S14)
	/// A scene that still holds the sound of before keeps its own; the hand that stores what
	/// plays later takes st.trim with it.
	uint32_t drawnLast = 0;  // the draws of this machine
	uint32_t drawnDone = 0;  // the last one measured, and its trim: what Undo brings back of it has it
	float drawnTrim = 1.f;
	void levelDone() {
		drawnDone = st.drawn;
		drawnTrim = st.trim;
		levelSpread();
	}
	void levelSpread() {
		if (!drawnDone)
			return;
		if (st.drawn == drawnDone)
			st.trim = drawnTrim;
		for (int i = 0; i < kClimates; i++) {
			if (slot[i].drawn == drawnDone)
				slot[i].trim = drawnTrim;
			if (hand[i].drawn == drawnDone)
				hand[i].trim = drawnTrim;
		}
	}
	/// (v10) RATE on QUAD lifted the climate by 6.3 LU (8.02 V) from NORMAL: -4 dB
	/// there, -1.5 dB on DOUBLE, -0.5 dB on TRIPLET; NORMAL and slower as before.
	static float rateGainOf(int r) { return r == core::RATE_QUAD ? 0.631f : r == core::RATE_DOUBLE ? 0.841f : r == core::RATE_TRIPLET ? 0.944f : 1.f; }
	float rateGain = 1.f;
	float gMaster = 0.8f * kTrim;  // (FIX2) was 0.56 (0.8 x the kTrim of before)
	/// (crash test, 17/11) The Master knob as heard: as before up to 0.84 (a new
	/// ROSEE), then the rest of its travel up to 1.0 (+1.5 dB) instead of 1.5
	/// (+5 dB): with everything at the top 75 to 85 % of the samples sat in
	/// the soft ceiling. The knob and the patch keep their values.
	static float masterLaw(float m) {
		m = clampf(m, 0.f, 1.5f);
		return m <= 0.84f ? m : 0.84f + (m - 0.84f) * (0.16f / 0.66f);
	}
	// (crash test, 17/11) The level along ENERGY: the weather took a climate up
	// by +6 to +16 dB (Cave +10 at storm, FILL +14 at once) where a musician
	// wants 0 to +3. The loudness at the weather the climate came in with
	// (wRef, measured while the weather stays there) is the reference; above
	// it the level may grow by kNrgRiseDb at storm, no more: a slow leveler
	// (0.3 s down, 1.5 s back), the strikes, their density and their colour
	// untouched. Below the reference, nothing (drizzle stays quieter).
	static constexpr float kNrgRiseDb = 3.f;
	float wRef = -1.f;      // the weather the reference is measured at (-1: none yet)
	float refMs = 0.f;      // its mean square (pre-master volts / 5)
	float curMs = 0.f;      // what plays now, followed
	float refT = 0.f;       // seconds of it measured (2 s at least before it acts)
	float nrgGain = 1.f;
	void energyRef() {
		wRef = -1.f;
		refMs = 0.f;
		refT = 0.f;
	}
	void energyLevel(float l, float r, float dt) {
		float ms = 0.5f * (l * l + r * r);
		if (!std::isfinite(ms))
			ms = 0.f;
		float w = weather();
		if (wRef < 0.f)
			wRef = std::max(w, 0.3f);
		// (FIX2) Before its reference is made (2 s), the reference follows the
		// weather up: wRef was caught on the first sample, while the weather still
		// glided from 0, so a climate that comes in above 0.35 (Tin roof 0.6,
		// Night swamp 0.4, Tropical 0.5, Bamboo 0.45) never measured one and was
		// never held (Night swamp +7.2 dB pushed in play).
		if (refT < 2.f && w > wRef + 0.05f) {
			wRef = w;
			refMs = 0.f;
			refT = 0.f;
		}
		curMs += (ms - curMs) * std::min(1.f, dt / (ms > curMs ? 0.3f : 1.f));
		float want = 1.f;
		if (w <= wRef + 0.05f) {
			refMs += (ms - refMs) * std::min(1.f, dt / std::min(3.f, refT + dt));  // a mean first, then a 3 s follower
			refT += dt;
			if (w < wRef - 0.1f)
				wRef = std::max(w, 0.3f);  // the hand brought it lower: the new floor
		}
		else if (refT > 2.f && refMs > 1e-9f && curMs > 1e-9f) {
			float t = (w - wRef) / std::max(0.05f, 1.f - wRef);
			float allowed = refMs * std::pow(10.f, 0.1f * kNrgRiseDb * clampf(t, 0.f, 1.f));
			if (curMs > allowed)
				want = std::sqrt(allowed / curMs);
		}
		nrgGain += (want - nrgGain) * std::min(1.f, dt / (want < nrgGain ? 0.05f : 1.5f));
		if (std::fabs(nrgGain - 1.f) < 1e-5f && want == 1.f)
			nrgGain = 1.f;
	}
	float duckEnv = 0.f;  // Duck: how far the side chain pulls down now
	static float soft(float x) {
		float a = std::fabs(x);
		if (a <= 1.2f)
			return x;
		float y = 1.2f + 0.8f * std::tanh((a - 1.2f) / 0.8f);
		return x < 0.f ? -y : y;
	}
	void guideTime(float) {}

	// --- the assignable jacks (core/ModIn.hpp) ------------------------------------------
	/// A ref of the table as a Rack id: "the voice chosen" resolved.
	int modRef(int ref) const {
		if (ref >= kStarRef + VP_COUNT && ref < kStarRef + kLockIds)  // (ULTIME) "*" source, sends
			return virtOfVoice(selected, ref - kStarRef - VP_COUNT);
		return ref >= kStarRef ? vp(selected, clampi(ref - kStarRef, 0, VP_COUNT - 1)) : ref;
	}
	/// A control as it plays (a Rack id, a virtual id).
	float liveValue(int id) const {
		return liveOn && id >= 0 && id < kBankEnd && (!isInsId(id) || insModded(id)) && (!isVxId(id) || vxModded(id)) ? live[id] : valueOf(id);
	}
	/// (r2, P1) An extra setting a jack or a route plays this block.
	bool vxModded(int id) const {
		if (!liveOn)
			return false;
		for (int s = 0; s < core::kModIns; s++)
			if (mod.appliedRef[s] == id)
				return true;
		for (int k = 0; k < core::kModRoutes; k++)
			if (mod.routeRef[k] == id)
				return true;
		return false;
	}
	bool insModded(int id) const {
		for (int i = 0; i < insModCount; i++)
			if (insModPlace[i] == id - kInsRef)
				return true;
		return false;
	}
	// --- (parnote) the sources PER NOTE: a voice is a note, its strikes start its own --------
	core::NoteVoices noteVoices;
	struct NoteRoute {
		int ref = -1, voice = 0, target = 0;
		float base = 0.f;  // the setting before any of them
	} noteRoute[core::kModRoutes];
	uint32_t noteMask = 0;  // the sources read (0: nothing computed)
	/// The voice whose setting `ref` is (a Rack id), -1 = the machine's.
	static int noteVoiceOf(int ref) {
		return ref >= 0 && ref < kGlobalBase ? ref / VP_COUNT : (isVxId(ref) ? vxVoiceOf(ref) : -1);
	}
	/// `source` does something on `ref`: 0 no, 1 followed as the note goes, 2 taken by the
	/// strike (its velocity, key, pressure, draw; an envelope or an LFO is at its start then).
	static int noteKind(int ref, int source) {
		if (!core::noteSource(source) || noteVoiceOf(ref) < 0)
			return 0;
		if (isVxId(ref)) {
			const int x = vxOf(ref);
			if (x >= VX_COUNT)
				return 1;
			if (x >= VX_DEW && x != VX_DEW + DS_WIDTH)  // (lot14) taken by the strike
				return source != core::MSRC_NENV && source != core::MSRC_NLFO ? 2 : 0;
			return x == VX_DEW + DS_WIDTH || x == VX_CUT || x == VX_RES || x == VX_FOLD || x == VX_FSYM || x == VX_FENV ? 1 : 0;
		}
		const int p = ref % VP_COUNT;
		if (p == V_BODY || p == V_SPACE || p == V_LEVEL || p == V_PAN || p == V_ECHO)
			return 1;
		const bool struck = p == V_OCTAVE || p == V_TIMBRE || p == V_DECAY || p == V_DROP || (p >= V_OSC && p <= V_GSIZE);
		return struck && source != core::MSRC_NENV && source != core::MSRC_NLFO ? 2 : 0;
	}
	bool noteTakes(int ref, int source) const { return noteKind(modRef(ref), source) > 0; }
	void noteControl(const core::ModTable& t) {
		noteMask = 0;
		for (int k = 0; k < core::kModRoutes; k++) {
			NoteRoute& n = noteRoute[k];
			n.ref = -1;
			if (mod.routeRef[k] < 0 || noteKind(mod.routeRef[k], mod.a.route[k].source) == 0)
				continue;
			n.ref = mod.routeRef[k];
			n.voice = noteVoiceOf(n.ref);
			n.target = mod.a.route[k].target;
			n.base = live[n.ref];
			noteMask |= 1u << (mod.a.route[k].source - core::MSRC_NENV);
		}
		for (int v = 0; v < kVoices; v++) {
			if (run[v].gateLeft <= 0.f)
				noteVoices.off(v);
			noteVoices.pressVoice(v, run[v].activity);
		}
		if (!noteMask)
			return;
		noteVoices.set = &mod.src.note1;
		noteVoices.tick(static_cast<float>(kBlock) / rate, ctx.bpm, noteMask);
		for (int s = 0; s < core::kNoteSources; s++)
			if ((noteMask >> s) & 1u)
				mod.src.now[core::MSRC_NENV + s] = noteVoices.out[s][noteVoices.newest];
		noteWrite(t, -1);
	}
	/// The settings of voice `only` (-1: all) as its note moves them.
	void noteWrite(const core::ModTable& t, int only) {
		for (int pass = 0; pass < 3; pass++)
			for (int k = 0; k < core::kModRoutes; k++) {
				const NoteRoute& n = noteRoute[k];
				if (n.ref < 0 || (only >= 0 && n.voice != only) || !t.valid(n.target))
					continue;
				const core::ModTarget& m = t.t[n.target];
				if (pass == 0)
					live[n.ref] = n.base;
				else if (pass == 1) {
					const core::ModRoute& r = mod.a.route[k];
					if (!core::noteSource(r.source))
						continue;
					float x = noteKind(n.ref, r.source) == 2 ? noteVoices.target(n.voice, r.source) : noteVoices.value(n.voice, r.source);
					if (r.curve != core::RC_LIN)
						x = core::routeCurved(x, r.curve);
					live[n.ref] += x * clampf(r.amount, -1.f, 1.f) * (m.max - m.min);
				}
				else {
					live[n.ref] = clampf(live[n.ref], m.min, m.max > n.base ? m.max : n.base);
					if (m.stepped)
						live[n.ref] = std::round(live[n.ref]);
					mod.routeModded[k] = live[n.ref];
				}
			}
	}
	/// Voice `v` is about to be struck: what it takes at the strike is this note's.
	void noteStrike(int v, int degree, float vel) {
		if (!liveOn)
			return;
		const float* k = lk(v);
		const int octave = clampi(static_cast<int>(std::lround(k[V_OCTAVE])), -4, 4), tune = clampi(static_cast<int>(std::lround(k[V_TUNE])), -7, 7);
		noteVoices.set = &mod.src.note1;
		noteVoices.start(v, vel, 60 + theory::degreePitch(*ctx.scale, ctx.root, degree + tune, octave), true);
		if (noteMask)
			noteWrite(modTable(), v);
	}
	/// At each block: the controls as they play, the MOD jacks over them
	/// (their knobs do not move). Nothing cabled with a target: the engine
	/// reads the knobs, the sound of before.
	void modControl() {
		liveOn = mod.any();
		// (2026-11-05) The routes of MOD: ROSEE has no LFO, they take a sine of
		// one bar at the tempo (core::ModLfo).
		mod.lfoNow = routeLfo.advance(static_cast<float>(kBlock) / rate, ctx.bpm);
		insModCount = 0;  // (ultime v2_b)
		if (!liveOn) {
			for (int s = 0; s < core::kModIns; s++)
				mod.appliedRef[s] = -1;
			for (int r = 0; r < core::kModRoutes; r++)
				mod.routeRef[r] = -1;
			return;
		}
		std::memcpy(live, st.knob, sizeof(float) * kParamCount);
		live[kRateId] = static_cast<float>(rateKnob);
		for (int e = 0; e < E_COUNT; e++)
			live[extId(e)] = ext[e];
		for (int x = 0; x < SX_COUNT; x++)  // (ULTIME) the space's settings, the virtual ones
			live[spxId(x)] = spx[x];
		for (int i = 0; i < VI_COUNT; i++)
			live[kVirtId + i] = virtValue(kVirtId + i);
		for (int n = 0; n < core::kInsertModCount; n++)  // (ultime v2_b) the insert's main settings
			live[kInsRef + n] = core::insertModValue(ins.s, n);
		for (int v = 0; v < kVoices; v++)  // (r2, P1) the voices' extra settings
			for (int x = 0; x < kVxTotal; x++)
				live[vxId(v, x)] = vxValue(v, x);
		const core::ModTable& t = modTable();
		mod.apply(t, live, [&](int ref) { return modRef(ref); });
		noteControl(t);  // (parnote)
		// (ultime v2_b) The places of the insert a jack or a route plays this block.
		auto insTake = [&](int r) {
			if (isInsId(r) && insModCount < static_cast<int>(sizeof(insModPlace) / sizeof(int)) && !insModded(r))
				insModPlace[insModCount++] = r - kInsRef;
		};
		for (int s = 0; s < core::kModIns; s++)
			insTake(mod.appliedRef[s]);
		for (int k = 0; k < core::kModRoutes; k++)
			insTake(mod.routeRef[k]);
		// A switch or a number plays whole positions.
		for (int s = 0; s < core::kModIns; s++) {
			int r = mod.appliedRef[s];
			if (r >= 0 && t.valid(mod.a.target[s]) && t.t[mod.a.target[s]].stepped) {
				live[r] = std::round(live[r]);
				mod.modded[s] = live[r];
			}
		}
		for (int k = 0; k < core::kModRoutes; k++) {
			int r = mod.routeRef[k];
			if (r >= 0 && t.valid(mod.a.route[k].target) && t.t[mod.a.route[k].target].stepped) {
				live[r] = std::round(live[r]);
				mod.routeModded[k] = live[r];
			}
		}
	}
	core::ModLfo routeLfo;  // (2026-11-05) the routes' LFO
	/// An entry of Undo before the target of MOD n (slot 0..3) or the source
	/// of CV OUT n (4..5).
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (mod.gestureKeep())
				keepF("MOD routes%.0d", 0);
			return;
		}
		if (slot < core::kModIns)
			keepF("MOD %d target", slot + 1);
		else
			keepF("CV OUT %d source", slot - core::kModIns + 1);
	}
	/// The encoders of MOD 2/3 CV IN (1-4 targets, 5-8 amounts) and 3/3 CV OUT
	/// (1-2 sources; 3-4 show the volts).
	/// (v10) A target the CV IN encoders stop on: not an insert's setting while its
	/// effect is not chosen, not a setting of a brain the voice does not play.
	bool modReachable(const core::ModTarget& m) const {
		char pre[8];
		if (core::insertTargetOf(m.key, pre, sizeof(pre)))
			return !core::insertTargetIdle(m.key, ins.s);
		const int id = modRef(m.ref);
		if (id < 0 || id >= kGlobalBase)
			return true;
		const int p = id % VP_COUNT, b = p >= V_SLEN && p <= V_SSPREAD ? B_STEPS : p >= V_UMUTATE && p <= V_URATE ? B_UNCERT
		            : p >= V_RRATE && p <= V_RSPREAD ? B_RAIN : p >= V_FRATE && p <= V_FSTARTLE ? B_FIREFLY : -1;
		const int own = brainOf(id / VP_COUNT);
		if (b >= 0 && own >= B_CELLS) {  // (lot 2512, machines)
			for (int q : kBrainParams[own])
				if (q == p)
					return true;
			return false;
		}
		return b < 0 || b == own;
	}
	void modEncoder(int i, int delta) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (devPage == DP_CVIN) {
			if (i < core::kModIns) {
				keepGesture(500 + i, "MOD target");
				mod.turnTarget(i, delta, t, shift, [&](int k) { return modReachable(t.t[k]); });  // (v10)
				mod.assignedText(i, t, msg, sizeof(msg));
				guide.say("%s", msg);
			}
			else if (!mod.gesture()) {  // (corrmod) MOD held: an amount takes no link and does not move
				keepGesture(510 + i, "MOD amount");
				mod.turnAmount(i - core::kModIns, delta, shift);
				dirty = true;  // the amounts are Rack params: the module writes them
			}
			return;
		}
		if (i < core::kCvOuts) {
			keepGesture(520 + i, "CV OUT source");
			mod.turnSource(i, delta, t, shift);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			guide.say("%s", msg);
		}
	}
	/// Row 8 on CV IN / CV OUT: LEARN (again = off), Delete + pad = cleared.
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, devPage == DP_CVOUT);
		if (slot < 0)
			return;
		char n[8], msg[48];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			keepModSlot(slot);
			mod.clear(slot);
			guide.say("%s: cleared", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		guide.say("%s", msg);
	}
	/// Learning: the control encoder `i` turns (any page, any tab) becomes the
	/// target; its value does not move. True when the turn was taken.
	bool modLearnTurn(int i) {
		if (mod.learning < 0 || cvPage())
			return false;
		int id = encoderParam(i);
		const core::ModTable& t = modTable();
		if (mod.gesture() && id >= 0 && t.findRef(modRef(id)) >= 0)  // (2026-11-05) the gesture: that voice's
			id = modRef(id);
		if (id < 0 || !mod.learnWants(t, id))
			return false;
		keepModSlot(mod.learning);
		mod.learnTurn(t, id);
		char msg[48];
		mod.assignedText(mod.lastLearned, t, msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	/// The right-click menu of a jack (UI thread, core::ModIn::askSet), taken
	/// here on the audio thread with its entry of Undo.
	void takeModAsk() {
		takeInsertAsk();
		takeLiveAsk();
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		keepModSlot(slot);
		mod.applyAsk(slot, index, modTable());
	}
	/// The insert's menu on the panel (UI thread, core::Insert::askEffect),
	/// taken here on the audio thread, with its entry of Undo.
	void takeInsertAsk() {
		int f;
		for (int v = 0; v < kVoices; v++)  // (v1-rosee) the voices' inserts, from the module's menu
			if (vins[v].takeAsk(f) && (f != vins[v].s.fx || vins[v].diced())) {
				keep("voice insert");
				vins[v].s.fx = static_cast<uint8_t>(f);
				vins[v].diceNow();
				char msg[48];
				vins[v].sayText(msg, sizeof(msg));
				guide.say("V%d %s", v + 1, msg);
			}
		if (!ins.takeAsk(f) || (f == ins.s.fx && !ins.diced()))
			return;
		keep("insert");
		const int old = ins.s.fx;
		ins.s.fx = static_cast<uint8_t>(f);
		ins.diceNow();
		if (old != ins.s.fx)
			clearAppInsert();
		char msg[48];
		ins.sayText(msg, sizeof(msg));
		guide.say("%s", msg);
	}
	/// An encoder of FX 4/5 INSERT or 5/5 INSERT 2.
	// --- (r2, P1) the sources' own settings and the filter of a voice (SOURCE SON+) ---------
	/// Extra setting `x` of voice `v` as it is: an own setting of the voice's
	/// source (or, following, the voice's control it takes the place of), the
	/// filter's type, cutoff, resonance.
	/// (lot2012 filtres3) The extra setting a SON+ encoder turns: Shift held on
	/// Filter (encoder 6) = the filter's MODEL (Shift on a switch was nothing).
	int vxOfSlot(int slot) const {
		if (slot >= kShapeSlot)
			return VX_COUNT + slot - kShapeSlot;
		int x = slot - kVxSlot;
		return x == VX_FILT && (shift || guide.select) ? VX_MODEL : x;  // (familles) Select + Filter = the MODEL too, a family at a time
	}
	float vxValue(int v, int x) const {
		v = clampi(v, 0, kVoices - 1);
		const VoiceX& w = st.vx[v];
		if (x >= VX_COUNT)
			return x >= VX_BANK ? (x == VX_BANK ? mainRow(v) : w.bank[AMOUNT + x - VX_BANK - 1]) : w.shape.v[kShapeOf[x - VX_COUNT]];
		if (x == VX_FILT)
			return w.filt;
		if (x == VX_CUT)
			return w.cut;
		if (x == VX_RES)
			return w.res;
		if (x == VX_MODEL)
			return w.model;  // (lot2012 filtres3)
		if (x == VX_VMODE)
			return w.vmode;  // (lot2012 rosee2)
		if (x == VX_FOLD)
			return w.fold;
		if (x == VX_FSYM)
			return w.fsym;
		if (x == VX_FENV)
			return w.fenv;
		if (x == VX_GLIDE)
			return w.glide;  // (lot2012 rosee3)
		if (x >= VX_DEW)
			return w.dew[clampi(x - VX_DEW, 0, DS_COUNT - 1)];  // (lot14)
		int src = clampi(st.src[v], 0, OS_COUNT - 1), j = clampi(x - VX_OWN0, 0, 3);
		float o = w.own[src][j];
		if (o >= 0.f)
			return o;
		if (src == OS_EXT && j == 0)
			return 0.f;  // (v1-rosee) EXT's From, following: AUTO (not the voice's Ratio)
		int p = kOwnMap[src].param[j];
		return p >= 0 ? clampf(vk(v)[p], 0.f, 1.f) : 0.f;
	}
	void vxSet(int v, int x, float value) {
		if (x >= VX_BANK) {
			if (x == VX_BANK) choose(v, static_cast<int>(std::lround(value)), true);
			else st.vx[v].bank[AMOUNT+x-VX_BANK-1] = clampf(value,0.f,1.f);
			return;
		}
		if (x >= VX_COUNT) {
			shapeSet(v, kShapeOf[x - VX_COUNT], value);
			return;
		}
		v = clampi(v, 0, kVoices - 1);
		VoiceX& w = st.vx[v];
		const ParamDef& d = kVxDefs[clampi(x, 0, VX_COUNT - 1)];
		value = clampf(value, d.min, d.max);
		if (stepped(d))
			value = std::round(value);
		if (x == VX_FILT)
			w.filt = value;
		else if (x == VX_CUT)
			w.cut = value;
		else if (x == VX_RES)
			w.res = value;
		else if (x == VX_MODEL)
			w.model = value;  // (lot2012 filtres3)
		else if (x == VX_VMODE)
			w.vmode = value;  // (lot2012 rosee2)
		else if (x == VX_FOLD)
			w.fold = value;
		else if (x == VX_FSYM)
			w.fsym = value;
		else if (x == VX_FENV)
			w.fenv = value;
		else if (x == VX_GLIDE)
			w.glide = value;  // (lot2012 rosee3)
		else if (x >= VX_DEW)
			w.dew[clampi(x - VX_DEW, 0, DS_COUNT - 1)] = value;  // (lot14)
		else {
			int src = clampi(st.src[v], 0, OS_COUNT - 1), j = clampi(x - VX_OWN0, 0, 3);
			if (kOwnMap[src].param[j] >= 0)
				w.own[src][j] = value;
		}
		dirty = true;
	}
	/// (29/12) Setting `i` (core::shape::Ctl) of voice `v`. What the hand just turned is heard: the filter's
	/// envelope opens a filter that was OFF (LP), a type of fold or of drive at 0 gets an amount.
	void shapeSet(int v, int i, float value) {
		v = clampi(v, 0, kVoices - 1);
		if (i < 0 || i >= core::shape::SH_COUNT)
			return;
		VoiceX& w = st.vx[v];
		value = core::shape::clampCtl(i, value);
		if (w.shape.v[i] == value)
			return;
		w.shape.v[i] = value;
		if (i <= core::shape::SH_FREL) {
			w.shape.wake(i, true);
			if (w.shape.v[core::shape::SH_FAMT] != 0.f && w.filt == static_cast<float>(VF_OFF) && w.model == 0.f) {
				w.filt = static_cast<float>(VF_LP);
				if (w.shape.v[core::shape::SH_FAMT] > 0.f && w.cut > 0.45f)
					w.cut = 0.45f;  // room above for the envelope
			}
		}
		else if (i == core::shape::SH_FTYPE || i == core::shape::SH_FVEL) {
			if (w.fold <= 0.f)
				w.fold = i == core::shape::SH_FVEL ? 0.1f : 0.35f;
		}
		else
			w.shape.wake(i, true);
		dirty = true;
	}
	// --- (lot2012 rosee2) ATELIER's SEND -------------------------------------------
	/// A sound posted on onde::SendBus for ROSEE (or ALL), polled at each block on the
	/// audio thread (a seqlock: nothing waits, nothing allocated), as RACINE / SPORE.
	Whole whole;
	int mainRow(int v) const {
		const VoiceX& w = st.vx[v];
		if (w.bank[MAIN] > 0) return static_cast<int>(w.bank[MAIN])-1;
		const float* a = vk(v);
		int best = V_OSC;
		for (int k : {V_BODY,V_DROP,V_NOISE,V_GRAINS}) if (a[k] > a[best]) best = k;
		if (best == V_BODY) return STRUCK + static_cast<int>(w.dew[DS_BODY]);
		if (best == V_DROP) return WATER + static_cast<int>(w.dew[DS_DROP]);
		return best == V_NOISE ? BURST : best == V_GRAINS ? CLOUD : st.src[v];
	}
	static const char* rowName(int i) {
		return i < 0 ? "-" : i < STRUCK ? kSourceNames[i] : i < WATER ? dew::kBodyNames[i-STRUCK] :
		       i < RISE ? dew::kDropNames[i-WATER] : i == RISE ? "RISE" : i == BURST ? "NOISE" : i == CLOUD ? "GRAINS" : "ATELIER";
	}
	static void soloRow(int i, float* a) {
		for (int k : {V_OSC,V_BODY,V_DROP,V_NOISE,V_GRAINS}) a[k] = 0.f;
		if (i < STRUCK) a[V_OSC] = i == OS_EXT ? 1.f : .8f;
		else if (i < WATER) a[V_BODY] = .85f;
		else if (i <= RISE) {
			a[V_DROP] = .9f;
			a[V_RISE] = i == RISE ? 1.f : .3f;
		}
		else if (i == BURST) a[V_NOISE] = .7f;
		else if (i == CLOUD) a[V_GRAINS] = .9f;
	}
	void removeDuplicate(int v, int fx) {
		if (!fx) return;
		auto& old = vins[v].s;
		if (old.fx == fx) old.fx = core::IFX_NONE;
		if (old.fx2 == fx) old.fx2 = core::IFX_NONE;
	}
	void choose(int v, int i, bool preview) {
		if (i < 0 || i >= RECEIVED + whole.count.load()) return;
		float* a = vk(v);
		VoiceX& w = st.vx[v];
		float* b = w.bank;
		b[MAIN] = i+1;
		b[AMOUNT] = 0.f;
		soloRow(i,a);
		if (i < STRUCK) st.src[v] = static_cast<int8_t>(i);
		else if (i < WATER) w.dew[DS_BODY] = i-STRUCK;
		else if (i <= RISE) w.dew[DS_DROP] = i == RISE ? 0 : i-WATER;
		else if (i >= RECEIVED) {
			const auto& s = whole.bank[i-RECEIVED].s;
			b[BANK] = 1+i-RECEIVED;
			b[AMOUNT] = 1.f;
			Whole::unpack(b,s);
			for (const auto& f : s.fx.slot) removeDuplicate(v,f.fx);
			voiceSlot[v] = 0;
			a[V_ECHO] = a[V_SPACE] = 0.f;
		}
		st.soundDb[v] = 0.f;
		anchorHas[v] = false;
		if (a[V_LEVEL] <= .001f) a[V_LEVEL] = .7f;
		if (a[V_STRIKE] <= .001f) a[V_STRIKE] = .8f;
		for (auto& s : voice[v].slot) if (s.active && !s.fading) s.fadeOut(rate);
		dirty = true;
		if (preview && ctx.scale) {
			const bool wasLive = liveOn;
			liveOn = false;
			Event previewNote;
			previewNote.vel = .85f;
			previewNote.dur = .20f;
			handStrike = true;
			play(v,0,previewNote,false);
			handStrike = false;
			liveOn = wasLive;
		}
	}
	void wholeControl() {
		if (whole.failed.exchange(false)) guide.say("ATELIER: load failed");
		if (whole.full.exchange(false)) guide.say("ATELIER: bank full (16)");
		const int n = whole.count.load();
		while (whole.read < n && whole.place[whole.read] == Whole::imported) ++whole.read;
		if (whole.read < n) {
			const int j = whole.read++, at = whole.place[j];
			const int v = at >= 0 && at < kVoices ? at : selected;
			keep("ATELIER");
			choose(v,RECEIVED+j,true);
			core::SendTickets::get().landed(whole.ticket[j],v);
			guide.say("V%d %.16s", v+1, whole.bank[j].name);
		}
		for (int v = 0; v < kVoices; ++v) wholeVoice(v,n);
	}
	bool wholeVoice(int v, int n) {
		auto& l = whole.lane[v];
		float b[BANK_CTLS];
		std::memcpy(b,st.vx[v].bank,sizeof(b));
		const float* lock = &run[v].lockVx[VX_BANK-VX_FILT];
		if (lock[0] >= 0.f) {
			int i = static_cast<int>(std::lround(bankDefs[0].max*lock[0])) - RECEIVED;
			b[AMOUNT] = i >= 0 && i < n ? 1.f : 0.f;
			if (b[AMOUNT] && b[BANK] != i+1) {
				b[BANK] = i+1;
				Whole::unpack(b,whole.bank[i].s);
			}
		}
		for (int j = 1; j < 11; ++j)
			if (lock[j] >= 0.f) b[AMOUNT+j-1] = lock[j];
			else if (liveOn && vxModded(vxId(v,VX_BANK+j))) b[AMOUNT+j-1] = live[vxId(v,VX_BANK+j)];
		const int k = static_cast<int>(b[BANK])-1;
		const bool active = k >= 0 && k < n && b[AMOUNT] > 0.f;
		l.block(b,active ? &whole.bank[k] : nullptr,rate,machineBpm());
		return active;
	}
	uint32_t ondeSeen = onde::SendBus::get().now();
	int64_t sendId = -1;  // (1.7) the module's id: a sound sent to this machine alone, into the voice named
	bool ondeInbox() {
		float p[onde::P_COUNT];
		int at = core::kSendOpen;
		uint32_t ticket = 0;
		char n[onde::SendBus::kName];
		if (whole.running()) return false; // ALL also posts the complete parcel
		if (!onde::SendBus::get().take(ondeSeen, sendId, onde::SEND_ROSEE, p, at, ticket, n, &sentIn))
			return false;
		const int v = at >= 0 && at < kVoices ? at : clampi(selected, 0, kVoices - 1);
		ondeReceive(p, n, &sentIn, v);
		core::SendTickets::get().landed(ticket, v);
		return true;
	}
	// --- (lot2012 rosee5) the table ATELIER sent each voice (RoseeSent.hpp) ----------------------
	onde::SentTables sentIn;  // what the last sound read carried (USER 1-8's files, DRAWN)
	SentPool sentPool;        // the files and drawings the voices play (the patch's "roseeSent")
	SentHost<kVoices> sentHost;
	float sentAsked[kVoices][kSentF] = {};  // VoiceX::sent as posted last
	int sentPlays[kVoices] = {};            // its type as posted (a key the pool lacks: none)
	uint32_t sentSerial[kVoices] = {};
	bool sentRecheck = true;  // the pool changed (a patch): every voice asks again
	/// Once a block: what each voice asks, posted when it changed; what came, into its ONDE.
	void sentControl() {
		for (int v = 0; v < kVoices; v++) {
			const float* x = st.vx[v].sent;
			if (!sentRecheck && std::memcmp(x, sentAsked[v], sizeof(sentAsked[v])) == 0)
				continue;
			std::memcpy(sentAsked[v], x, sizeof(sentAsked[v]));
			int type = sentTypeOf(x);
			SentWant w;
			w.serial = ++sentSerial[v];
			if (type == SENT_USER || type == SENT_DRAWN) {
				const SentPool::Item* it = sentPool.find(sentKeyOf(x), type);
				if (!it)
					type = SENT_NONE;
				else if (type == SENT_USER)
					std::memcpy(w.path, it->path, sizeof(w.path));
				else
					w.drawn = it->drawn;
			}
			for (int k = 0; k < 4; k++)
				w.gen[k] = x[2 + k];
			w.type = static_cast<uint8_t>(type);
			sentPlays[v] = type;
			sentHost.post(v, w);
		}
		sentRecheck = false;
		sentHost.tick([this](const neurotable::Table* t) {
			for (int v = 0; v < kVoices; v++)
				if (voice[v].src.ondeOsc.sentBase == t->base())
					return true;
			return false;
		});
		for (int v = 0; v < kVoices; v++)
			sentHost.give(v, sentPlays[v], sentSerial[v], static_cast<int>(sentKeyOf(st.vx[v].sent)), voice[v].src.ondeOsc);
	}
	/// The name of voice `v`'s table sent, for the screen ("" none): the file's, SENT.
	void sentName(int v, char* out, size_t n) const {
		out[0] = 0;
		const float* x = st.vx[clampi(v, 0, kVoices - 1)].sent;
		const int type = sentTypeOf(x);
		if (type == SENT_USER) {
			if (const SentPool::Item* it = sentPool.find(sentKeyOf(x), type))
				sentStem(it->path, out, n);
		}
		else if (type == SENT_BANK) {
			const int b = static_cast<int>(sentKeyOf(x)) - onde::kTables;
			if (b >= 0 && b < onde::kTablesMore)
				std::snprintf(out, n, "%s", kSentBankNames[b]);
		}
		else if (type == SENT_DRAWN || type == SENT_GEN)
			std::snprintf(out, n, "SENT");
	}
	/// The table of ATELIER's OSC 1 (`tb`, its Table switch) into voice `v`'s reference:
	/// a USER file, DRAWN, GEN 1-2, a table of the bank past ROSEE's sixteen; any other
	/// (the sixteen of before, an empty USER slot, no drawing): none, as before.
	void sentTake(int v, const float* p, int tb, const onde::SentTables* tables) {
		float r[kSentF] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
		uint32_t keep[kVoices];
		for (int i = 0; i < kVoices; i++)
			keep[i] = sentTypeOf(st.vx[i].sent) == SENT_USER || sentTypeOf(st.vx[i].sent) == SENT_DRAWN ? sentKeyOf(st.vx[i].sent) : 0u;
		if (tb >= onde::kTables && tb < onde::kTableMoreAt) {
			const char* path = tables ? tables->path[tb - onde::kTables] : "";
			if (path[0]) {
				r[0] = static_cast<float>(SENT_USER);
				r[1] = static_cast<float>(sentPool.add(SENT_USER, path, nullptr, keep, kVoices));
			}
		}
		else if (tb >= onde::kTableMoreAt && tb < onde::kTableGenAt) {
			r[0] = static_cast<float>(SENT_BANK);
			r[1] = static_cast<float>(onde::bankTableOf(tb));
		}
		else if (tb >= onde::kTableGenAt && tb < onde::kTableDrawnAt) {
			const int b = onde::P_GENT + 4 * (tb - onde::kTableGenAt);
			r[0] = static_cast<float>(SENT_GEN);
			for (int k = 0; k < 4; k++)
				r[2 + k] = p[b + k];
		}
		else if (tb == onde::kTableDrawnAt && tables && tables->drawnOn) {
			r[0] = static_cast<float>(SENT_DRAWN);
			r[1] = static_cast<float>(sentPool.add(SENT_DRAWN, nullptr, &tables->drawn, keep, kVoices));
		}
		std::memcpy(st.vx[v].sent, r, sizeof(r));
	}
	/// The sound into the voice selected, reduced to what ROSEE's ONDE holds (one
	/// oscillator, onde::Single): its source turned to ONDE, and from ATELIER's OSC 1
	/// its table (a table of the sixteen of before; any other: ANALOG), its position,
	/// its fold and symmetry as the ONDE source's own four; its unison's detune on
	/// Order (one voice: Order 0). Its filters, envelopes, LFOs, links, effects and
	/// OSC 2 / 3 are not taken: the gate, body, air and space of the voice stay
	/// ROSEE's. One entry of Undo; held as a sound set by the hand (patch, climates).
	/// (lot2012 rosee5) `tables` (nullptr: none): what the sound plays of USER 1-8 and DRAWN.
	/// A USER file, DRAWN, GEN 1-2 or a table of the bank past the sixteen: the voice plays
	/// that table (VoiceX::sent; its Table stays as before: ANALOG), shown in Table's place.
	/// (1.7) `at`: the voice, whichever is selected (-1: the one selected).
	void ondeReceive(const float* p, const char* name, const onde::SentTables* tables = nullptr, int at = -1) {
		const int v = clampi(at >= 0 ? at : selected, 0, kVoices - 1);
		keep("ONDE from ATELIER");
		st.vx[v].bank[MAIN] = st.vx[v].bank[AMOUNT] = 0.f;
		st.src[v] = static_cast<int8_t>(OS_ONDE);
		VoiceX& w = st.vx[v];
		const float* o1 = p + onde::P_OSC;  // OSC 1 (onde::OscP)
		int bt = onde::bankTableOf(static_cast<int>(std::lround(o1[onde::OP_TABLE])));
		if (bt < 0 || bt >= onde::kTables)
			bt = 0;
		w.own[OS_ONDE][0] = clampf(o1[onde::OP_POS], 0.f, 1.f);                             // Position (Timbre)
		w.own[OS_ONDE][1] = (static_cast<float>(bt) + 0.5f) / static_cast<float>(onde::kTables);  // Table (Ratio)
		w.own[OS_ONDE][2] = clampf(p[onde::foldP(0, 0)], 0.f, 1.f);                          // Fold (Mod Indx)
		w.own[OS_ONDE][3] = clampf(0.5f * (p[onde::foldP(0, 1)] + 1.f), 0.f, 1.f);           // Symmetry (0.5 = symmetric)
		vk(v)[V_ORDER] = std::lround(o1[onde::OP_UNISON]) > 1 ? 0.5f + 0.5f * clampf(o1[onde::OP_DETUNE], 0.f, 1.f) : 0.f;
		sentTake(v, p, static_cast<int>(std::lround(o1[onde::OP_TABLE])), tables);  // (lot2012 rosee5)
		dirty = true;
		char tn[12];
		sentName(v, tn, sizeof(tn));
		if (tn[0])
			guide.say("V%d ONDE: %.15s from ATELIER (%s)", v + 1, name, tn);
		else
			guide.say("V%d ONDE: %.15s from ATELIER", v + 1, name);
	}
	/// The name of extra setting `x` for voice `v` (an own one: its name in the voice's source).
	const char* vxName(int v, int x) const {
		if (x == VX_DEW + DS_AMT) {  // (lot14) named after what it does in the gate of the voice
			const int g = static_cast<int>(std::lround(st.vx[clampi(v, 0, kVoices - 1)].dew[DS_GATE]));
			return gateAmtName(g);
		}
		if (x >= VX_FILT)
			return vxDef(x).name;
		const char* n = kOwnMap[clampi(st.src[clampi(v, 0, kVoices - 1)], 0, OS_COUNT - 1)].name[clampi(x - VX_OWN0, 0, 3)];
		return n[0] ? n : "";
	}
	/// (lot 0412) LYRA's Delay, Dist, Hyper of the voice selected (SOURCE SON, OSC: on
	/// ModRatio, ModDest, ModShape): 2 % a detent (0.2 % with Shift); under 0 = off.
	void lyraFxTurn(int k, int delta, bool fine) {
		int v = selected;
		k = clampi(k, 0, LF_COUNT - 1);
		keepGesture(345 + k, "LYRA");
		float& o = st.vx[v].lyra[k];
		float val = (o < 0.f ? 0.f : o) + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		o = val <= 0.f ? -1.f : clampf(val, 0.f, 1.f);
		dirty = true;
		static const char* const kName[LF_COUNT] = {"DELAY", "DIST", "HYPER"};
		if (o < 0.f)
			guide.say("V%d LYRA %s: off", v + 1, kName[k]);
		else
			guide.say("V%d LYRA %s: %d%%", v + 1, kName[k], static_cast<int>(std::lround(o * 100.f)));
	}
	/// SOURCE SON+, encoder of extra setting `x`: the voice selected's (its source's own
	/// one starts from the voice's control), or with a stage held its lock on that stage.
	void vxTurn(int x, int delta, bool fine) {
		int v = selected;
		if (x == VX_GLIDE)
			fine = false;  // (lot2012 rosee3) Shift is what reaches GLIDE: 10 ms a detent
		bool own = x < VX_FILT;
		if (own && kOwnMap[clampi(st.src[v], 0, OS_COUNT - 1)].param[x - VX_OWN0] < 0) {
			guide.say("V%d %s: no own %d", v + 1, kSourceNames[clampi(st.src[v], 0, OS_COUNT - 1)], x - VX_OWN0 + 1);
			return;
		}
		if (page == PAGE_CLIP && stepHeld >= 0) {
			int p = vxLockId(x);
			Stage& s = seqSel().st[stepHeld];
			stepEdited = true;
			if (deleteHeld) {
				if ((lockByIndex(p) ? s.sourceLock() : s.lockOf(p)) >= 0) {
					keepF("lock off stage %d", stepHeld + 1);
					s.removeLock(p);
					guide.say("STAGE %d: %s unlocked", stepHeld + 1, vxName(v, x));
				}
				return;
			}
			keepGesture((x < VX_DEW ? 320 : 900) + x, "lock of a stage");
			lockTurn(stepHeld, p, delta, fine);
			toSteps();
			return;
		}
		keepGesture((x < VX_DEW ? 330 : 930) + x, x >= VX_COUNT ? vxDef(x).name : x < VX_DEW ? "SOUND+" : "KINDS+PLACE");
		const ParamDef& d = vxDef(x);
		if (x == VX_DEW + DS_BODY || x == VX_DEW + DS_DROP) {
			const auto row = core::families::stepsValue(d.steps,d.min,d.max,vxValue(v,x),delta,fine);
			choose(v,(x == VX_DEW + DS_BODY ? STRUCK : WATER)+static_cast<int>(row),true);
			return;
		}
		if (x == VX_OWN0 + 1 && st.src[v] == OS_ONDE && sentTypeOf(st.vx[v].sent) != SENT_NONE) {
			// (lot2012 rosee5) ONDE's Table turned: the table ATELIER sent goes, the sixteen again
			// (from where its Table stood: ANALOG after a SEND).
			std::memset(st.vx[v].sent, 0, sizeof(st.vx[v].sent));
			dirty = true;
		}
		float now = vxValue(v, x);
		if (x == VX_OWN0 && st.src[v] == OS_EXT) {  // (v1-rosee) EXT's From: one place a detent
			int pl = extFromStep(extFromOf(now), delta);  // (v2-spore) ... VOX, SPORE, SLOT 1 ...
			vxSet(v, x, extFromValue(pl));
			char n[12];
			extFromName(pl, n, sizeof(n));
			if (pl == EF_AUTO) {
				char r[12];
				extFromName(extResolve(EF_AUTO), r, sizeof(r));
				guide.say("V%d EXT FROM: AUTO (%s)", v + 1, r);
			}
			else
				guide.say("V%d EXT FROM: %s", v + 1, n);
			return;
		}
		if (stepped(d)) {
			vxSet(v, x, core::families::stepsValue(d.kind == K_SWITCH ? d.steps : nullptr, d.min, d.max, now, delta, fine));  // (familles)
			if (x == VX_MODEL)  // (lot2012 filtres3)
				guide.say("V%d FILTER %s", v + 1, core::ownFilterModel(vxValue(v, x)) == 0 ? "ORIG" : core::ownFilterName(core::ownFilterModel(vxValue(v, x))));
			if (x == VX_VMODE) {  // (lot2012 rosee2)
				static const char* const kVm[VM_COUNT] = {"POLY", "MONO", "LEGATO"};
				guide.say("V%d VOICES %s", v + 1, kVm[clampi(static_cast<int>(std::lround(vxValue(v, x))), 0, VM_COUNT - 1)]);
			}
			if (x >= VX_DEW && x < VX_COUNT)
				dewSay(v, x - VX_DEW);  // (lot14)
		}
		else {
			vxSet(v, x, now + (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f));
			if (x == VX_GLIDE)  // (lot2012 rosee3)
				guide.say("V%d GLIDE %dms%s", v + 1, static_cast<int>(std::lround(vxValue(v, x))),
				          static_cast<int>(std::lround(vxValue(v, VX_VMODE))) == VM_POLY ? " (POLY: off)" : "");
			if (x == VX_DEW + DS_AMT && !gateHasAmt(static_cast<int>(std::lround(st.vx[v].dew[DS_GATE]))))
				guide.say("GateAmt: for GLOW and BONGO");  // (lot14)
		}
	}
	/// (lot14) A kind just chosen: its name, and what it still needs to be heard.
	void dewSay(int v, int i) {
		const int k = static_cast<int>(std::lround(st.vx[v].dew[i]));
		if (i == DS_DROP)
			guide.say("V%d DROP %s%s", v + 1, dew::kDropNames[clampi(k, 0, dew::DM_COUNT - 1)], vk(v)[V_DROP] > 0.f ? "" : " (Drop is at 0)");
		else if (i == DS_GATE)
			guide.say("V%d GATE %s", v + 1, dew::kGateNames[clampi(k, 0, dew::GM_COUNT - 1)]);
		else if (i == DS_BODY)
			guide.say("V%d BODY %s%s", v + 1, dew::kBodyNames[clampi(k, 0, dew::BM_COUNT - 1)], vk(v)[V_BODY] > 0.f ? "" : " (Body is at 0)");
	}
	/// (28/12) The insert from the panel while one stage is edited: its MIX and settings are the locks of the
	/// Push's stage held (insertEncoder); they moved on every stage. The effect chosen from there, when there was
	/// none or the same: heard on this stage only (MIX 0, locked at 100 here).
	void insertStageAsk(const core::EditAsk& e) {
		const int s = e.b, v = clampi(e.element, 0, kVoices - 1), slot = core::editInsSlot(e.a);
		if (s < 0 || s >= kStagesMax || core::editInsSecond(e.a) || !std::isfinite(e.v))
			return;
		Stage& x = st.seq[v].st[s];
		const bool off = e.op == core::EA_UNLOCK;
		if (slot == -3) {
			const int fx = static_cast<int>(std::lround(e.v));
			if (off || fx <= core::IFX_NONE || fx >= core::IFX_COUNT)
				return;
			const bool here = ins.s.fx == core::IFX_NONE || ins.s.fx == fx;
			keepGesture(e.gesture, "insert of a stage");
			if (here && !x.setLock(kLockInsBase + LI_MIX, core::stepStore(0.f, 1.f))) {
				guide.say("LOCKS: eight on this stage already");
				return;
			}
			if (ins.s.fx != fx)
				clearAppInsert();
			ins.s.fx = static_cast<uint8_t>(fx);
			if (here)
				ins.s.mix = 0.f;
			toStepsOf(v);
			guide.say(here ? "STAGE %d: %s, on it only" : "STAGE %d: %s, on every one", s + 1, core::insertSpec(fx).name);
			return;
		}
		if (slot != -2 && (slot < 0 || slot >= LI_COUNT - LI_SET0 || ins.s.fx == core::IFX_NONE || slot >= core::insertSpec(ins.s.fx).count))
			return;
		const int p = kLockInsBase + (slot == -2 ? static_cast<int>(LI_MIX) : LI_SET0 + slot);
		if (off) {
			if (x.lockOf(p) < 0)
				return;
			keepF("lock off stage %d", s + 1);
			x.removeLock(p);
			guide.say("STAGE %d: %s unlocked", s + 1, lockDef(p).name);
			return;
		}
		const int steps = slot >= 0 ? core::insertSpec(ins.s.fx).p[slot].steps : 0;
		keepGesture(e.gesture, "lock of a stage");
		if (!x.setLock(p, stageStore(selected, p, clampf(steps > 1 ? e.v / static_cast<float>(steps - 1) : e.v, 0.f, 1.f))))
			guide.say("LOCKS: eight on this stage already");
		toStepsOf(v);
	}
	/// (r2, D9) An insert lock's starting point: the insert as the hand set it, 0..1.
	float insLockNow(int p) const {
		int k = p - kLockInsBase;
		if (k == LI_MIX)
			return clampf(ins.s.mix, 0.f, 1.f);
		const core::InsertSpec& sp = core::insertSpec(ins.s.fx);
		int set = k - LI_SET0;
		if (set < 0 || set >= sp.count)
			return 0.f;
		int n = sp.p[set].steps;
		float v = ins.s.value(set);
		return n > 1 ? clampf(v / static_cast<float>(n - 1), 0.f, 1.f) : clampf(v, 0.f, 1.f);
	}
	void insertEncoder(int i, int delta, bool fine) {
		if (vinsPage()) {  // (v1-rosee) the voice selected's insert: one place, no lock
			int sub = insSub();
			core::Insert& vi = vins[selected];
			int& slot = voiceSlot[selected];
			if (!sub && i == 2 && (!fine || slot < 6)) {
				slot = clampi(slot + (delta > 0 ? 1 : -1),0,7);
				vi.s.edit = slot == 7;
				return;
			}
			if (slot < 6) {
				float* b = st.vx[selected].bank;
				float* x = b+CHAIN+10*slot;
				core::InsertState s;
				Whole::readFx(x,s);
				if (!core::insertTurn(s,sub,i,delta,fine,false,false)) return;
				keepGesture(1500+slot*16+sub*8+i,"Voice FX");
				if (x[0] != s.fx) {
					removeDuplicate(selected,s.fx);
					if (!x[0]) s.mix = .5f;
					if (!b[WET]) b[WET] = 1.f;
				}
				Whole::writeFx(x,s);
				return;
			}
			if (core::insertSlotOf(vi.s, sub, i, false) == core::kInsertNothing)
				return;
			keepGesture(740 + 8 * sub + i, "voice insert");
			uint8_t was = vi.s.fx;
			core::insertTurn(vi.s, sub, i, delta, fine, false, false);  // no step locks there: Shift + encoder 3 = B's BAND
			if (!sub && !i) takeLastInsert(selected,vi.s.edit ? vi.s.fx2 : vi.s.fx);
			if (fine && sub == 0 && i == 2 && vi.s.edit) {
				char say[40];
				core::insertSlotText(vi.s, say, sizeof(say));
				guide.say("V%d %s", selected + 1, say);
			}
			if (vi.s.fx != was) {
				char msg[48];
				vi.sayText(msg, sizeof(msg));
				guide.say("V%d %s", selected + 1, msg);
			}
			return;
		}
		int sub = devPage == DP_INSERT2 ? 1 : 0;
		if (!ins.turns(sub, i))
			return;
		// (r2, D9) A stage held (Clip): the insert's MIX and settings are locks of that stage.
		if (page == PAGE_CLIP && stepHeld >= 0 && ins.s.on()) {
			int slot = ins.slotOf(sub, i);
			int p = slot == -2 ? kLockInsBase + LI_MIX : slot >= 0 && slot < LI_COUNT - LI_SET0 ? kLockInsBase + LI_SET0 + slot : -1;
			if (p >= 0) {
				Stage& x = seqSel().st[stepHeld];
				stepEdited = true;
				if (deleteHeld) {
					if (x.lockOf(p) >= 0) {
						keepF("lock off stage %d", stepHeld + 1);
						x.removeLock(p);
						guide.say("STAGE %d: %s unlocked", stepHeld + 1, lockDef(p).name);
					}
					return;
				}
				keepGesture(300 + i, "lock of a stage");
				lockTurn(stepHeld, p, delta, fine);
				toSteps();
				return;
			}
		}
		keepGesture(700 + 8 * sub + i, ins.nameOf(sub, i));
		uint8_t was = ins.s.fx;
		ins.turn(sub, i, delta, fine);
		if (ins.s.fx != was) {
			char msg[48];
			ins.sayText(msg, sizeof(msg));
			guide.say("%s", msg);
		}
	}

	// The smoothed mix of a voice (per sample, 10 ms).
	void gainSmooth(Run& r) {
		float k = 1.f / (0.01f * rate);
		r.gLevel += (r.level - r.gLevel) * k;
		r.gMute += (r.muteGain - r.gMute) * (k * 2.f);
		r.gL += (r.panL - r.gL) * k;
		r.gR += (r.panR - r.gR) * k;
		r.gEcho += (r.echo - r.gEcho) * k;
		r.gSpace += (r.space - r.gSpace) * k;
	}

	// =====================================================================================
	// Rack transitions and rack energy (the addendum to the charter)
	// =====================================================================================
	// What ROSÉE plays in a transition of the rack:
	//   BUILD      the weather turns to storm (more drops, bigger, more echo)
	//              and every brain gets busier, more and more to the downbeat;
	//   CUT        the last beat before the downbeat: the brains stop and the
	//              dry voices drop out in 5 ms; only the space rings on;
	//   BREAKDOWN  everything opens and thins: the weather calms to dew, the
	//              brains play less, the sends to the space open wide;
	//   FADE       nothing of its own: the scene's MORPH does it.
	// With kind 0 and no rack energy every offset is exactly 0: ROSÉE is what
	// it is without this code.
	int trKind = 0;
	float trProgress = 0.f;
	int trTicks = 0;
	float energyOffset = 0.f;
	float trWeather = 0.f, trDensity = 0.f, trSpace = 0.f;
	bool trCut = false;
	float energyS = 0.f, trWeatherS = 0.f, trDensityS = 0.f, trSpaceS = 0.f;
	static constexpr float kFillWeather = 0.45f, kFillDensity = 0.35f;  // (2026-11-05) FILL held
	float cvEnergyS = 0.f;  // the ENERGY jack, followed in 20 ms
	float cutGain = 1.f;

	void transition(int kind, float progress) {
		progress = clampf(progress, 0.f, 1.f);
		if (kind != trKind) {
			trKind = kind;
			trTicks = 0;
		}
		trProgress = progress;
		trTicks++;
		trWeather = trDensity = trSpace = 0.f;
		trCut = false;
		switch (kind) {
			case 1:
				trWeather = 0.65f * progress * progress;
				trDensity = 0.35f * progress;
				break;
			case 2: {
				// The ticks left, from those gone by and how far along it is.
				float left = progress > 0.f ? static_cast<float>(trTicks) * (1.f - progress) / progress : 1e9f;
				trCut = progress < 1.f && left <= static_cast<float>(core::kPPQN);
				break;
			}
			case 3:
				trWeather = -0.45f * progress;
				trDensity = -0.45f * progress;
				trSpace = 1.5f * progress;
				break;
			default:
				break;
		}
	}
	void rackEnergy(float offset) { energyOffset = clampf(offset, -1.f, 1.f); }

	static void follow(float& s, float target, float k) {
		s += (target - s) * k;
		if (std::fabs(target - s) < 1e-5f)
			s = target;
	}
	void transitionControl(float bs) {
		float k = clampf(bs / 0.05f, 0.f, 1.f);
		// (2026-11-05) FILL held (Shift + Accent, the rack FILL): the weather
		// and the density of every voice up while held, in 50 ms, back after.
		follow(energyS, (core::reachMode(fin.rackNrg, 0, 1) ? energyOffset : 0.f) + (fillOn() ? kFillWeather : 0.f), k);  // (lot 0812B) the rack's ALL  // (FINAL) RACK NRG OFF: the rack's ENERGY leaves ROSEE
		follow(trWeatherS, trWeather, k);
		follow(trDensityS, trDensity + (fillOn() ? kFillDensity : 0.f), k);
		follow(trSpaceS, trSpace, k);
	}

	// =====================================================================================
	// The Push: events
	// =====================================================================================
	static constexpr int kCatchBars[8] = {1, 2, 3, 4, 6, 8, 16, 32};
	bool pedalFreeze = false;
	Loop scratchLoop;  // a voice caught into its stages (Record in Clip)

#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a climate's sound (capture(Climate&)) -
	Climate allKept, allLive;
	core::AllMark allMark;
	void allTake() {
		allMark.still = 4e-4f;  // a setting under a modulation comes back 0.0003 beside; the finest turn is 0.002
		capture(allKept);
	}
	const Climate& allNow() {
		capture(allLive);
		return allLive;
	}
	int allScene() const { return climate; }
	void allCapture(Kept& k) const { captureKept(k); }
	float* allAt(int id) {
		return id < 0 || id >= kParamCount ? nullptr : id >= kGlobalBase ? &allKept.g[id - kGlobalBase] : &allKept.v[id / VP_COUNT][id % VP_COUNT];
	}
	template <class F>
	void allEach(F f) {
		for (int i = 0; i < kClimates; i++)
			if (!cleared[i]) {
				f(slot[i]);
				user[i] = true;  // in the patch from now on
			}
		if (morph.on && climate >= 0 && climate < kClimates && !cleared[climate])
			morph.to = slot[climate];  // MORPH on its way: it ends on the scene as it is now, not as it was
	}
	/// Not what writes the notes: density, grid, brain and its settings, ENERGY.
	template <class M>
	static void allVisit(M& m) {
		auto one = [](auto& q, const ParamDef& d, auto at) { q.set(at, d.min, d.max, d.kind == K_SWITCH); };
		for (int v = 0; v < kVoices; v++) {
			for (int p = 0; p < VP_COUNT; p++)
				if (p != V_DENSITY && p != V_GRID && p != V_BRAIN && !(p >= V_SLEN && p <= V_FSTARTLE))
					one(m, kVoiceParams[p], [v, p](auto& s) -> auto& { return s.v[v][p]; });
			m.family([v](auto& s) -> auto& { return s.src[v]; }, [&](auto& q) {
				const int src = clampi(q.now.src[v], 0, OS_COUNT - 1);
				for (int j = 0; j < 4; j++)
					q.follow([=](auto& s) -> auto& { return s.vx[v].own[src][j]; }, [=](const Climate& s) {
						const float o = s.vx[v].own[src][j];
						const int p = kOwnMap[src].param[j];
						return o >= 0.f ? o : (p < 0 || (src == OS_EXT && j == 0) ? 0.f : clampf(s.v[v][p], 0.f, 1.f));
					}, 0.f, 1.f);
				if (src == OS_LYRA)
					for (int k = 0; k < LF_COUNT; k++)
						q.set([v, k](auto& s) -> auto& { return s.vx[v].lyra[k]; }, -1.f, 1.f, true);
				if (src == OS_ONDE)
					for (int k = 0; k < 6; k++)
						q.set([v, k](auto& s) -> auto& { return s.vx[v].sent[k]; }, 0.f, 0.f, true);
			});
			for (int j = 0; j < BANK_CTLS; j++)
				m.set([v, j](auto& s) -> auto& { return s.vx[v].bank[j]; }, 0.f, 1.f, j < AMOUNT || j >= CHAIN);
			one(m, kVxDefs[VX_FILT], [v](auto& s) -> auto& { return s.vx[v].filt; });
			one(m, kVxDefs[VX_CUT], [v](auto& s) -> auto& { return s.vx[v].cut; });
			one(m, kVxDefs[VX_RES], [v](auto& s) -> auto& { return s.vx[v].res; });
			one(m, kVxDefs[VX_MODEL], [v](auto& s) -> auto& { return s.vx[v].model; });
			one(m, kVxDefs[VX_VMODE], [v](auto& s) -> auto& { return s.vx[v].vmode; });
			one(m, kVxDefs[VX_FOLD], [v](auto& s) -> auto& { return s.vx[v].fold; });
			one(m, kVxDefs[VX_FSYM], [v](auto& s) -> auto& { return s.vx[v].fsym; });
			one(m, kVxDefs[VX_FENV], [v](auto& s) -> auto& { return s.vx[v].fenv; });
			one(m, kVxDefs[VX_GLIDE], [v](auto& s) -> auto& { return s.vx[v].glide; });
			for (int i = 0; i < DS_COUNT; i++)  // (lot14)
				one(m, kVxDefs[VX_DEW + i], [v, i](auto& s) -> auto& { return s.vx[v].dew[i]; });
			for (int i : kShapeOf)  // (29/12)
				m.set([v, i](auto& s) -> auto& { return s.vx[v].shape.v[i]; }, core::shape::kDefs[i].min, core::shape::kDefs[i].max, core::shape::isSwitch(i));
			m.set([v](auto& s) -> auto& { return s.sound[v]; }, 0.f, 0.f, true);
			m.set([v](auto& s) -> auto& { return s.soundDb[v]; }, 0.f, 0.f, true);
		}
		for (int g = G_ECHO_ZONE; g <= G_VERB_LEVEL; g++)
			one(m, kGlobalParams[g], [g](auto& s) -> auto& { return s.g[g]; });
		core::allInsert(m, [](auto& s) -> auto& { return s.ins; });
	}
#endif
	// --- Undo: sixteen levels, Shift + Undo = redo (core::UndoStack) ------------------------
	void captureKept(Kept& k) const {
		k.routeLfo = routeLfo.pack();
		k.st = st;
		std::memcpy(k.ext, ext, sizeof(ext));
		std::memcpy(k.spx, spx, sizeof(spx));
		for (int i = 0; i < kClimates; i++) {
			k.slot[i] = slot[i];
			k.user[i] = user[i];
			k.cleared[i] = cleared[i];
			k.climateRate[i] = climateRate[i];
		}
		k.climate = climate;
		k.rateKnob = rateKnob;
		k.mod = mod.a;
		k.ins = ins.s;
		for (int v = 0; v < kVoices; v++)  // (v1-rosee)
			k.vins[v] = vins[v].s;
		k.live = liveSet.a;
		k.chain.copyFrom(chain);
		for (int i = 0; i < kClimates; i++) {
			k.hand[i] = hand[i];
			k.handHas[i] = handHas[i];
			k.handRate[i] = handRate[i];
		}
		k.autoStore = autoStore;
		k.muted = k.solo = 0;
		for (int v = 0; v < kVoices; v++)
			k.muted = static_cast<uint8_t>(k.muted | (run[v].muted ? 1u << v : 0u)), k.solo = static_cast<uint8_t>(k.solo | (run[v].solo ? 1u << v : 0u));
		k.coreFx = coreFx;  // (2026-11-05)
		k.fin = fin;  // (FINAL)
		k.ult = ult;  // (ULTIME)
		k.anchors = anchorsNow;
		k.empty = resting && usedClimates() == 0;
	}
	void applyKept(const Kept& k) {
		const bool empty = resting && usedClimates() == 0;
		if (k.routeLfo != routeLfo.pack())
			routeLfo.unpack(k.routeLfo);
		if (k.st.drawn != st.drawn)
			levelStop();  // (corrjeu, S14) another sound than the one being measured
		// A voice whose seed or brain comes back starts its brain again.
		for (int v = 0; v < kVoices; v++)
			if (k.st.seed[v] != st.seed[v] || std::lround(k.st.knob[vp(v, V_BRAIN)]) != std::lround(st.knob[vp(v, V_BRAIN)]))
				run[v].brain = -1;
		st = k.st;
		std::memcpy(ext, k.ext, sizeof(ext));
		std::memcpy(spx, k.spx, sizeof(spx));
		for (int i = 0; i < kClimates; i++) {
			slot[i] = k.slot[i];
			user[i] = k.user[i];
			cleared[i] = k.cleared[i];
			climateRate[i] = k.climateRate[i];
		}
		climate = k.climate;
		rateKnob = k.rateKnob;
		mod.a = k.mod;
		ins.s = k.ins;
		for (int v = 0; v < kVoices; v++)  // (v1-rosee)
			vins[v].s = k.vins[v];
		liveSet.a = k.live;
		chain.copyFrom(k.chain);
		for (int i = 0; i < kClimates; i++) {
			hand[i] = k.hand[i];
			handHas[i] = k.handHas[i];
			handRate[i] = k.handRate[i];
		}
		autoStore = k.autoStore;
#ifdef PUSHRACK_APP
		for (int v = 0; v < kVoices; v++)
			run[v].muted = (k.muted >> v) & 1u, run[v].solo = (k.solo >> v) & 1u;
		mutesAsked.clear();
#endif
		coreFx = k.coreFx;  // (2026-11-05)
		fin = k.fin;  // (FINAL)
		ult = k.ult;
		if (k.anchors != anchorsNow) {  // a GEN taken back is no longer what New varies
			forgetAnchors();
			anchorsNow = k.anchors;
		}
		ultWait.op = 0;
		morph.on = false;
		pending = -1;
		reloadPending = false;
		levelSpread();  // (corrjeu, S14) kept while it was still measured: the trim found since
		if (k.empty)
			rest();  // before the first GEN: the silence again
		else if (empty)
			wake();
		dirty = true;
	}
	/// Before a gesture that changes the machine: one entry of the sixteen.
	void keep(const char* what) {
		if (Kept* k = undo.keep("%s", what))
			captureKept(*k);
	}
	void keepF(const char* fmt, int n) {
		if (Kept* k = undo.keep(fmt, n))
			captureKept(*k);
	}
	void keepF(const char* fmt, const char* s) {  // (patterns32) "scene B3 cleared"
		if (Kept* k = undo.keep(fmt, s))
			captureKept(*k);
	}
	/// Before a turn of an encoder: one entry for the whole gesture.
	void keepGesture(int id, const char* what) {
		if (Kept* k = undo.keepGesture(id, "%s", what))
			captureKept(*k);
	}
	/// Undo, or with Shift Redo: "UNDO 3/16 : climate 2 recalled".
	void undoPress(bool redo = false) {
		// (r4, live) Undo while a GEN / MUTATE waits for the bar: that one goes, nothing
		// else (it used to take back the gesture before it, then land anyway).
		if (!redo && ultWait.op) {
			ultWait.op = 0;
			guide.say("WAITING CANCELLED");
			return;
		}
		char msg[64];
		captureKept(scratch);
		bool ok = redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg));
		if (ok)
			applyKept(scratch);
		guide.say("%s", msg);
	}

	void select(int v) {
		selected = clampi(v, 0, kVoices - 1);
		stepsAsk = -1;  // (2026-11-05) the Clip ask is the voice's
		char name[12];
		voiceName(selected, name, sizeof(name));
		guide.say("VOICE %d %s %s", selected + 1, name, kBrainNames[brainOf(selected)]);
	}
	void setBrain(int v, int b) {
		if (brainOf(v) == b)
			return;
		keep("brain");
		vk(v)[V_BRAIN] = static_cast<float>(b);
		dirty = true;
		stepsAsk = -1;
		guide.say("VOICE %d > %s", v + 1, kBrainNames[b]);
	}
	void loadSoundInto(int v, int s) {
		if (s < 0 || s >= S_COUNT)
			return;
		keep("sound");
		loadSound(s, vk(v));
		soundAlone(v);
		st.sound[v] = static_cast<int8_t>(s);
		st.soundDb[v] = soundTrimDb(s);  // (lot 0812B) at the level of the others
		dirty = true;
		guide.say("VOICE %d: %s", v + 1, kSoundNames[s]);
	}
	/// A starting point given to voice `v`: the own settings of the sources and the filter a GEN
	/// left do not play over it, and New varies it (not the sound of the GEN before).
	void soundAlone(int v) {
		VoiceX& x = st.vx[v];
		for (int src = 0; src < OS_COUNT; src++)
			for (int j = src == OS_EXT ? 1 : 0; j < 4; j++)  // EXT keeps where it listens
				x.own[src][j] = -1.f;
		x.filt = x.model = 0.f;
		for (int i : {DS_DROP, DS_GATE, DS_AMT, DS_BODY, DS_VARY})  // (lot14) as it was made; its place stays
			x.dew[i] = kVxDefs[VX_DEW + i].def;
		x.bank[MAIN] = x.bank[AMOUNT] = 0.f;
		x.shape.rest();  // (29/12)
		anchorHas[v] = false;
	}
	/// (ergo) A lock INIT leaves on a stage: its note, its level, its brain.
	static bool initKeepsLock(int id) {
		return id == V_OCTAVE || id == V_TUNE || (id >= 0 && id < VP_COUNT && !isSoundParam(id) && id != V_SPACE && id != V_ECHO && id != V_PAN);
	}
	/// (ergo) INIT (Delete + Browse): the voice selected keeps its SOURCE, its brain, its notes
	/// and its level; the oscillator alone through the gate: no fold, FM, body, drop, noise,
	/// grains, filter, insert, send, route. The locks that colour its stages go. One Undo.
#ifdef PUSHRACK_APP
	void startAgain() {
		ultWait.op = 0;
		keep("Start again");
		levelStop();  // the empty climate does not belong to the previous GEN
		for (auto& lane : whole.lane) lane.cancel();
		const float master = g(G_MASTER);
		st = State();
		for (int i = 0; i < kParamCount; i++) knob[i] = paramDef(i).def;
		knob[gp(G_MASTER)] = master;
		for (int i = 0; i < E_COUNT; i++) ext[i] = kExtParams[i].def;
		for (int i = 0; i < SX_COUNT; i++) spx[i] = kSpaceParams[i].def;
		for (int v = 0; v < kVoices; v++) {
			for (Stage& x : st.seq[v].st) x.on = false;
			vk(v)[V_GRID] = 1.f;
			vk(v)[V_BRAIN] = static_cast<float>(B_STEPS);
			run[v].muted = run[v].solo = false;
			run[v].frozen = run[v].freeze.on = run[v].latched = false;
			run[v].caught.clear();
			for (Pending& p : run[v].pend) p.used = false;
			st.sound[v] = -1;
			run[v].brain = -1;
			run[v].steps.reset();
			vins[v].s.clear();
		}
		insLocksOff();
		ins.s.clear();
		coreFx = {};
		morph.on = reloadPending = false;
		pending = -1;
		wake();
		mutesAsked.clear();
		trimNow = 1.f;
		energyRef();
		capture(slot[climate]);
		std::snprintf(slot[climate].name, sizeof(slot[climate].name), "MINE");
		climateRate[climate] = static_cast<int8_t>(rateKnob);
		user[climate] = true;
		cleared[climate] = false;
		storeHand(climate);
		dirty = true;
	}
#endif
	void soundInit() {
		const int v = selected;
		keepF("voice %d INIT", v + 1);
		// The measurement of the original GEN must never learn from INIT
		// and then write that result back into the sound restored by Undo.
		levelStop();
		float* k = vk(v);
		for (int p = 0; p < VP_COUNT; p++)
			if (isSoundParam(p) && p != V_OCTAVE && p != V_TUNE)
				k[p] = kVoiceParams[p].def;
		k[V_TIMBRE] = k[V_INDEX] = k[V_SPACE] = k[V_ECHO] = k[V_PAN] = 0.f;
		if (k[V_LEVEL] <= 0.1f)
			k[V_LEVEL] = kVoiceParams[V_LEVEL].def;
		const VoiceX was = st.vx[v];
		st.vx[v] = VoiceX();
		st.vx[v].own[OS_EXT][0] = was.own[OS_EXT][0];  // where EXT listens
		std::memcpy(st.vx[v].sent, was.sent, sizeof(was.sent));  // the table ATELIER sent
		st.sound[v] = -1;
		st.soundDb[v] = 0.f;
		vins[v].s.clear();
		coreFx.sendA[v] = coreFx.sendB[v] = coreFx.sendC[v] = coreFx.sendD[v] = 0.f;
		for (Stage& x : st.seq[v].st) {
			x.mod = 0;
			for (int i = 0; i < kStageLocks; i++)
				if (x.lockId[i] >= 0 && !initKeepsLock(x.lockId[i])) {
					x.lockId[i] = -1;
					x.lockCond[i] = 0;
				}
		}
		dirty = true;
		char pre[4];
		std::snprintf(pre, sizeof(pre), "%d", v + 1);
		if (const int left = mod.initMods(modTable(), pre, true))
			guide.say("INIT VOICE %d  %d MOD still on", v + 1, left);
		else
			guide.say("INIT VOICE %d: %s bare", v + 1, kSourceNames[clampi(st.src[v], 0, OS_COUNT - 1)]);
	}
	void clearVoice(int v) {
		keep("sequence cleared");
		for (Stage& x : st.seq[v].st) {
			x.on = false;
			x.tie = false;
			x.clearLocks();
		}
		run[v].brain = -1;
		guide.say("VOICE %d: cleared", v + 1);
	}
	void copyVoice(int from, int to) {
		if (from == to)
			return;
		keep("voice copied over");
		std::memcpy(vk(to), vk(from), sizeof(float) * VP_COUNT);
		st.seq[to] = st.seq[from];
		st.seed[to] = st.seed[from] + 1u;
		st.sound[to] = st.sound[from];
		st.soundDb[to] = st.soundDb[from];  // (lot 0812B)
		st.src[to] = st.src[from];  // (ULTIME)
		st.vx[to] = st.vx[from];    // the rest of its sound: its filter, its source's own settings, its insert, its sends
		vins[to].s = vins[from].s;
		coreFx.sendA[to] = coreFx.sendA[from];
		coreFx.sendB[to] = coreFx.sendB[from];
		coreFx.sendC[to] = coreFx.sendC[from];
		coreFx.sendD[to] = coreFx.sendD[from];
		anchorHas[to] = false;
		morphVoice(to);
		run[to].brain = -1;
		dirty = true;
		guide.say("VOICE %d copied to %d", from + 1, to + 1);
	}
	void reroll(int v) {
		st.seed[v] = st.seed[v] * 1103515245u + 12345u + static_cast<uint32_t>(v);
		if (brainOf(v) == B_STEPS)
			writeSequence(st.seq[v], st.seed[v], vk(v)[V_DENSITY]);
		run[v].brain = -1;
	}
	/// The Note button: back to the play page (the Device pages close).
	/// (uifin) The pads show something else: the voices held are let go with the view (the
	/// frozen ones stay frozen).
	void pageTo(int p) {
		if (p != page)
			for (Run& r : run) {
				r.held = 0;
				r.heldRow = -1;
				r.padRows = 0;
				r.pressure = 0.f;
			}
		page = p;
	}
	void notePage() {
		stepsAsk = -1;
		pageTo(PAGE_NOTE);
		devicePage(DP_NONE);
		stepHeld = -1;
	}

	// --- Device: the eight tabs (core/Tabs.hpp) ---------------------------------------------
	/// Core's Device button (Instrument::ownDevicePage): 0 = the pages close, a
	/// flat page of kTabs, or Instrument's asks: 0xFF Device (the next sub-page
	/// of the tab shown, or the tab shown last), 0xFE Shift + Device, 0xFD Add
	/// Effect (the FX tab).
	/// (ULTIME) `q` is a page (DevPage, XPage), whatever the layout; Core's
	/// flat pages come through devicePageFromCore(). A page the layout does
	/// not have (the other layout's, asked by a test or a patch's panel): shown,
	/// its tab lit.
	void devicePage(int q) {
		liveDevice(q);
		const core::TabSet& T = tabs();
		if (q == 0xFF || q == 0xFE)
			q = logicalOf(nav.next(T, q == 0xFE));
		else if (q == 0xFD)  // Add Effect: INSERT when an effect is chosen, else FX
			q = core::insertAddEffect(ins, logicalOf(T.page(core::TAB_FX, nav.sub[core::TAB_FX])), DP_INSERT);
		if (!(q > DP_NONE && q < DP_COUNT) && !isXPage(q))
			q = DP_NONE;
		int f = flatOf(q);
		if (q != DP_NONE && !f)
			f = T.page(tabOfPage(q), 0);
		nav.show(T, f);
		devPage = q;
		if (q == DP_PASCLIP || q == DP_PASSTEP)
			guide.say("SEQ %s", q == DP_PASCLIP ? core::kClipPageName : core::kStepPageName);
		else if (q == DP_PASCHAIN)
			chainSay(climate);
	}
	/// A button of the row above the pads while a page is up: that tab.
	void tabPress(int tab) {
		if (nav.press(tabs(), tab))
			devicePage(logicalOf(nav.shown));
	}
	/// The Rack id a slot of a page turns for the voice selected, -1 = none (or
	/// the MOD of a stage: kStepMod, no Rack param).
	int slotId(int slot) const {
		if (isVxSlot(slot))
			return vxId(selected, vxOfSlot(slot));  // (lot2012 filtres3) Shift + Filter: the MODEL  // (r2, P1) the voice selected's (a lane, a MOD LEARN)
		if (slot < 0 || slot == kStepMod || slot == kAutoSlot || coreFxSlot(slot) || isFinSlot(slot) || isUltSlot(slot))  // (2026-11-05) the sends, the Duck's detail; (FINAL) the final settings; (ULTIME) the source, the insert's MIX: no param
			return -1;
		if (slot >= kBrainSlot) {
			int p = kBrainParams[brainOf(selected)][clampi(slot - kBrainSlot, 0, 5)];
			return p < 0 ? -1 : vp(selected, p);
		}
		if (isSpxSlot(slot))
			return spxId(slot - kSpxSlot);
		if (slot >= kE)
			return extId(slot - kE);
		if (slot == kRateSlot)
			return kRateId;
		if (slot >= kG)
			return gp(slot - kG);
		return vp(selected, slot);
	}
	int pageSlot(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (isXPage(devPage))
			return kXPageSlots[devPage - DPX_FIRST][enc];  // (ULTIME)
		const bool gate = devPage == DP_FILTRE || devPage == DP_AMPENV;  // (lot 7) the same envelope on both
		if (gate && shift && kPageSlots[devPage][enc] == V_TAILS)
			return kVxSlot + VX_VMODE;  // (lot2012 rosee2) Shift + Tails = VOICES (POLY / MONO / LEGATO)
		if (gate && shift && kPageSlots[devPage][enc] == V_HOLD)
			return kVxSlot + VX_GLIDE;  // (lot2012 rosee3) Shift + Hold = GLIDE (MONO / LEGATO), beside VOICES
		if (gate && shift && kPageSlots[devPage][enc] == V_LPG)
			return kVxSlot + VX_DEW + DS_GATE;  // (lot14) Shift + LPG = the kind of gate
		if (devPage == DP_BODY && kPageSlots[devPage][enc] == V_BTYPE && (shift || std::lround(st.vx[selected].dew[DS_BODY]) != dew::BM_PLONK))
			return kVxSlot + VX_DEW + DS_BODY;  // (lot14) Shift + BodyType = the kind of body, and what shows while it is not Plonk's
		return devPage > DP_NONE && devPage < DP_COUNT ? kPageSlots[devPage][enc] : -1;
	}

	// =====================================================================================
	// (ULTIME, 2026-11-13) The layouts, the grammar of GEN / MUTATE, the KEEP
	// =====================================================================================
	Ult ult = Ult::fresh();
	/// (r2) The settings of reiteration 2 (the patch's " Z", absent = R2::before()).
	struct R2 {
		bool muteBar = false;  // (J5) mutes and solos on the bar
		bool genLevel = false;  // (son.md S3) GEN measures the loudness of the climate it makes
		bool dewWarm = false;  // (lot0712) Morning dew at ENERGY 0.3, not 0.15 (Climates.hpp factoryWeather)
		static R2 before() { return R2(); }
		static R2 fresh() {
			R2 r;
			r.muteBar = true;
			r.genLevel = true;
			r.dewWarm = true;
			return r;
		}
	} r2 = R2::fresh();
	const core::TabSet& tabs() const { return ult.genSecond ? kTabsExpertGen2 : kTabsExpert; }
	const int* layoutPages() const { return ult.genSecond ? kExpertPagesGen2 : kExpertPages; }
	/// The page of the layout shown at flat page `f` (1..), 0 = none.
	int logicalOf(int f) const {
		int n = tabs().total();
		return f >= 1 && f <= n ? layoutPages()[f - 1] : DP_NONE;
	}
	/// The flat page of the layout where page `p` is, 0 = not in this layout.
	int flatOf(int p) const {
		int n = tabs().total();
		for (int i = 0; i < n; i++)
			if (layoutPages()[i] == p)
				return i + 1;
		return 0;
	}
	/// What Core shows of the page up (the layout's flat page; a page of the
	/// other layout shown by a test or the panel: the tab it is in).
	int devicePageFlat() const { return devPage == DP_NONE ? 0 : (flatOf(devPage) ? flatOf(devPage) : nav.shown); }
	/// Core's Device: a flat page of the layout, or its asks (0xFD..0xFF).
	void devicePageFromCore(int q) { devicePage(q == 0 || q >= 0xFD ? q : logicalOf(q)); }
	/// (ultime v2_b) Add Effect on FX SEND/DUCK: the insert of Core's channel ROSEE
	/// is heard on (Shift: INSERT 2); the module hands channelInsertAsk to Core
	/// (Instrument::askChannelInsert). The page is new: no gesture of before there.
	int channelInsertAsk = 0;
	bool addEffectCore(bool sh) {
		if (devPage != DPX_SENDDUCK)
			return false;
		channelInsertAsk = sh ? 2 : 1;
		guide.say("INSERT%s of Core Vol=back", sh ? " 2" : "");
		return true;
	}
	/// The tab of a page of kTabs or of XPage.
	static int tabOfPage(int p) {
		if (!isXPage(p))
			return kTabs.tabOf(p);
		switch (p) {
			case DPX_SON:
			case DPX_DEW:  // (lot14)
			case DPX_SONX: return core::TAB_SOURCE;  // (r2)
			case DPX_ENVDRV:
			case DPX_FOLD:
			case DPX_FILT: return core::TAB_FILTRE;  // (corrjeu)
			case DPX_VOLUME:
			case DPX_VOIX: return core::TAB_AMPLI;
			case DPX_RETOURS:
			case DPX_VINS:  // (v1-rosee)
			case DPX_VINS2:
			case DPX_SENDS:  // (v1 coherence)
			case DPX_SENDDUCK: return core::TAB_FX;  // (ultime v2_b)
			case DPX_JEU:
			case DPX_LFO: return core::TAB_MOD;
			case DPX_PASS:
			case DPX_GEN: return core::TAB_PAS;
			default: return core::TAB_MACHINE;
		}
	}
	/// The page the panel's editor shows for a page of the Push (it follows it): one of kPanelPages.
	static int editorPageOf(int p) {
		if (panelFlat(p))
			return p;
		switch (p) {
			case DPX_ENVDRV:
			case DPX_VOLUME:
			case DPX_FOLD: return DPX_FILT;  // the panel keeps all shape cells here
			case DPX_SON: return DP_OSC;  // (r2)
			case DPX_VOIX: return DP_AMPLI;
			case DPX_RETOURS: return DP_FX;
			case DPX_SENDDUCK: return DP_DUCK;  // (ultime v2_b)
			case DPX_VINS: return DP_INSERT;  // (v1-rosee) the panel has the machine's insert only
			case DPX_VINS2: return DP_INSERT2;
			case DPX_JEU:
			case DPX_LFO: return DP_MOD;
			case DPX_PASS:
			case DPX_GEN: return DP_PAS;
			case DPX_MACH:
			case DPX_SETUP: return DP_MACHINE;
			default: return p;
		}
	}

	// --- the anchors of MUTATE, a GEN waiting for the bar --------------------------------
	gen::VoiceState anchor[kVoices];
	bool anchorHas[kVoices] = {};
	uint32_t anchorsNow = 0, anchorsMade = 0;  // the GEN they come from (Undo: another one = forgotten)
	uint32_t ultSerial = 1;  // a new seed at each press
	struct UltWait {
		int op = 0;  // 0 nothing, 1 MUTATE (voice), 2 GEN (the climate), 3 MUTATE of the voices in `many` (r1, the rack)
		int voice = 0;
		gen::VoiceState v;
		uint8_t many = 0;
		gen::VoiceState vs[kVoices];
		Climate c;
		char say[48] = {};
	} ultWait;
	Climate genBase;          // what GEN started from (the retouch: the same seed, other knobs)
	uint32_t genSeed = 0;
	bool genValid = false;    // a GEN to retouch (until the climate changes)
	int genTarget = gen::GT_ALL;  // what it wrote (Target turned since: that)
	bool newHeld = false, newShift = false, newUsed = false;
	core::StylePager stylePager;  // (v2 styles melo) Shift + New + arrows: the page of styles of row 1
	bool ultPending() const { return ultWait.op != 0; }

	gen::VoiceState voiceState(int v) const {
		gen::VoiceState s;
		std::memcpy(s.k, vk(v), sizeof(s.k));
		s.seq = st.seq[v];
		s.seed = st.seed[v];
		s.src = st.src[v];
		s.sound = st.sound[v];
		s.soundDb = st.soundDb[v];  // (lot 0812B)
		s.fmodel = st.vx[v].model;  // (corrfiltres, M1)
		s.fcut = st.vx[v].cut;
		s.fres = st.vx[v].res;
		for (int j = 0; j < 4; j++)
			s.own[j] = st.vx[v].own[clampi(s.src, 0, OS_COUNT - 1)][j];
		std::memcpy(s.dew, st.vx[v].dew, sizeof(s.dew));  // (lot14)
		s.shape = st.vx[v].shape;  // (29/12)
		std::memcpy(s.bank,st.vx[v].bank,sizeof(s.bank));
		return s;
	}
	void setVoiceState(int v, const gen::VoiceState& s) {
		bool brain = std::lround(s.k[V_BRAIN]) != std::lround(vk(v)[V_BRAIN]);
		std::memcpy(vk(v), s.k, sizeof(s.k));
		st.seq[v] = s.seq;
		if (st.seed[v] != s.seed || brain)
			run[v].brain = -1;
		st.seed[v] = s.seed;
		st.src[v] = s.src;
		st.sound[v] = s.sound;
		st.soundDb[v] = s.soundDb;  // (lot 0812B)
		st.vx[v].model = s.fmodel;  // (corrfiltres, M1)
		st.vx[v].cut = s.fcut;
		st.vx[v].res = s.fres;
		for (int j = 0; j < 4; j++)
			st.vx[v].own[clampi(s.src, 0, OS_COUNT - 1)][j] = s.own[j];
		std::memcpy(st.vx[v].dew, s.dew, sizeof(s.dew));  // (lot14)
		st.vx[v].shape = s.shape;  // (29/12)
		std::memcpy(st.vx[v].bank,s.bank,sizeof(s.bank));
		morphVoice(v);
		dirty = true;
	}
	void forgetAnchors() {
		for (bool& a : anchorHas)
			a = false;
		genValid = false;
	}
	/// The thing touched plays and the clock runs: on the next bar.
	bool waitsForBar(int v) const { return clockRuns() && !resting && (v < 0 || (!run[v].muted && lk(v)[V_LEVEL] > 0.001f)); }
	void ultLand(bool kept = true) {
		if (!ultWait.op)
			return;
		if (kept)
			keep(ultWait.op == 2 ? "GEN" : "MUTATE");
		float heard = levelmatch::lufsOf(liveE);  // (r4)
		auto mixed = [this](int v, gen::VoiceState& s) {  // MUTATE leaves the mix where the hand has it now
			for (int p : {V_LEVEL, V_PAN, V_ECHO, V_SPACE})
				s.k[p] = vk(v)[p];
			for (int i : {DS_WIDTH, DS_SCATTER, DS_DISTANCE})  // (lot14)
				s.dew[i] = st.vx[v].dew[i];
			setVoiceState(v, s);
		};
		if (ultWait.op == 1) {
			mixed(ultWait.voice, ultWait.v);
			mutateKeepLevel(heard);
		}
		else if (ultWait.op == 3) {
			for (int v = 0; v < kVoices; v++)
				if ((ultWait.many >> v) & 1u)
					mixed(v, ultWait.vs[v]);
			mutateKeepLevel(heard);
		}
		else {
			float was = st.trim;
			morph.on = false;  // a climate still gliding in would write itself over it
			apply(ultWait.c);
			anchorsFrom(ultWait.c);  // (r2, J4) what GEN made: the anchors of MUTATE, once it lands
			levelStart(was);         // (r2, S3) its loudness, from the trim it had
		}
		guide.say("%s", ultWait.say);
		ultWait.op = 0;
	}
	/// What GEN made, the anchors of MUTATE (the voices not KEPT).
	void anchorsFrom(const Climate& a) {
		genValid = true;
		anchorsNow = ++anchorsMade;
		for (int v = 0; v < kVoices; v++)
			if (!((ult.keep >> v) & 1u)) {
				for (int p = 0; p < VP_COUNT; p++)
					anchor[v].k[p] = a.v[v][p];
				anchor[v].seq = a.seq[v];
				anchor[v].seed = a.seed[v];
				anchor[v].src = a.src[v];
				anchor[v].sound = a.sound[v];
				anchor[v].soundDb = a.soundDb[v];  // (lot 0812B)
				anchor[v].shape = a.vx[v].shape;
				std::memcpy(anchor[v].bank,a.vx[v].bank,sizeof(anchor[v].bank));
				anchor[v].fmodel = a.vx[v].model;  // (corrfiltres, M1)
				anchor[v].fcut = a.vx[v].cut;
				anchor[v].fres = a.vx[v].res;
				for (int j = 0; j < 4; j++)
					anchor[v].own[j] = a.vx[v].own[clampi(a.src[v], 0, OS_COUNT - 1)][j];
				std::memcpy(anchor[v].dew, a.vx[v].dew, sizeof(anchor[v].dew));  // (lot14)
				anchorHas[v] = true;
			}
	}
	/// New (the grammar): MUTATE of the voice selected around its anchor.
	void mutatePress(int kind = gen::MK_ALL) {
		int v = selected;
		if ((ult.keep >> v) & 1u) {
			guide.say("V%d KEPT: SEQ GEN row 8 frees it", v + 1);
			return;
		}
		if (kind == gen::MK_NOTES && brainOf(v) == B_FIREFLY) {
			guide.say("V%d FIREFLY: no notes to vary", v + 1);
			return;
		}
		if (ultWait.op == 2) {
			guide.say("GEN waits for the bar (Undo=cancel)");
			return;
		}
		if (!anchorHas[v]) {
			anchor[v] = voiceState(v);
			anchorHas[v] = true;
		}
		if (ultWait.op == 1 && ultWait.voice != v) {  // another voice waits for the bar: both land
			ultWait.vs[ultWait.voice] = ultWait.v;
			ultWait.many = static_cast<uint8_t>(1u << ultWait.voice);
			ultWait.op = 3;
		}
		const bool joins = ultWait.op == 3;
		if (joins)
			ultWait.many = static_cast<uint8_t>(ultWait.many | (1u << v));
		else {
			ultWait.op = 1;
			ultWait.voice = v;
		}
		gen::VoiceState& out = joins ? ultWait.vs[v] : ultWait.v;
		gen::mutate(out, anchor[v], kind == gen::MK_SEED ? 1.f : ult.mutate, kind, ultSerial++ * 7919u + static_cast<uint32_t>(v));
		gen::mutateFilter(out, ult.mutate, kind, ultSerial * 7919u + static_cast<uint32_t>(v), ult.gen.style);  // (corrfiltres, M1)
		gen::mutateDew(out, ult.mutate, kind, ultSerial * 7919u + static_cast<uint32_t>(v));  // (lot14)
		std::snprintf(ultWait.say, sizeof(ultWait.say), "MUTATE %s %d%%  Del+New=back", gen::kKindNames[kind], static_cast<int>(std::lround(ult.mutate * 100.f)));
		if (kind == gen::MK_SEED)
			std::snprintf(ultWait.say, sizeof(ultWait.say), "MUTATE SEED: V%d re-rolled  Del+New=back", v + 1);
		if (joins || waitsForBar(v))
			guide.say("%s ... on the bar", kind == gen::MK_SEED ? "SEED" : "MUTATE");
		else
			ultLand();
	}
	/// (r1, D6) MUTATE of the rack (Session, a scene held + New): every voice not
	/// KEPT around its anchor (New of the hand: the voice selected), on the bar
	/// while ROSEE plays. One entry of Undo when it lands. Voices at level 0 and
	/// muted ones are varied too (they come back varied).
	void mutateAll(int kind = gen::MK_ALL) {
		uint8_t m = 0;
		for (int v = 0; v < kVoices; v++) {
			if ((ult.keep >> v) & 1u)
				continue;
			if (!anchorHas[v]) {
				anchor[v] = voiceState(v);
				anchorHas[v] = true;
			}
			gen::mutate(ultWait.vs[v], anchor[v], kind == gen::MK_SEED ? 1.f : ult.mutate, kind, ultSerial++ * 7919u + static_cast<uint32_t>(v));
			gen::mutateFilter(ultWait.vs[v], ult.mutate, kind, ultSerial * 7919u + static_cast<uint32_t>(v), ult.gen.style);  // (corrfiltres, M1)
			gen::mutateDew(ultWait.vs[v], ult.mutate, kind, ultSerial * 7919u + static_cast<uint32_t>(v));  // (lot14)
			m |= static_cast<uint8_t>(1u << v);
		}
		if (!m) {
			guide.say("MUTATE: all KEPT (SEQ GEN row 8)");
			return;
		}
		ultWait.op = 3;
		ultWait.many = m;
		std::snprintf(ultWait.say, sizeof(ultWait.say), "MUTATE %s %d%%  Del+New=back", gen::kKindNames[kind], static_cast<int>(std::lround(ult.mutate * 100.f)));
		if (waitsForBar(-1))
			guide.say("MUTATE ... on the bar");
		else
			ultLand();
	}
	/// (r1, D6) Back to the anchors of every voice not KEPT (the rack's Delete + New).
	void anchorAll() {
		ultWait.op = 0;
		bool any = false;
		for (int v = 0; v < kVoices; v++)
			any = any || (anchorHas[v] && !((ult.keep >> v) & 1u));
		if (!any) {
			guide.say("ROSEE: no anchor (New first)");
			return;
		}
		keep("anchor");
		float heard = levelmatch::lufsOf(liveE);  // (r4)
		for (int v = 0; v < kVoices; v++)
			if (anchorHas[v] && !((ult.keep >> v) & 1u))
				setVoiceState(v, anchor[v]);
		mutateKeepLevel(heard);
		guide.say("ROSEE: every voice to its anchor");
	}
	/// Delete + New: the voice selected back to its anchor (one entry of Undo).
	void anchorBack() {
		int v = selected;
		ultWait.op = 0;
		if (!anchorHas[v]) {
			guide.say("V%d: no anchor (New first)", v + 1);
			return;
		}
		keep("anchor");
		float heard = levelmatch::lufsOf(liveE);  // (r4)
		setVoiceState(v, anchor[v]);
		mutateKeepLevel(heard);
		guide.say("V%d: back to its anchor", v + 1);
	}
	/// Shift + New: GEN of a climate in the style chosen (a new seed). An empty
	/// ROSEE: into its first scene, played at once.
	void genPress(int target = -1) {
		genSeed = ultSerial++ * 104729u + 7u;
		genRun(target < 0 ? ult.target : target, true);
	}
	/// (lot 0812C, charter Ultime § 1) GEN in style `st`: another style than the
	/// one chosen draws the sound too when GEN's TARGET is NOTES (sources,
	/// timbres, echo, room, the CLIP of the hard ones: AMBIENT turned HARDCORE
	/// kept its bells and its hall); the same style again, the TARGET as it is.
	/// The voices KEEP holds stay; the ENERGY stays (genRun).
	void genInStyle(int st) {
		st = clampi(st, 0, gen::ST_COUNT - 1);
		const bool other = st != ult.gen.style;
		ult.gen.style = st;
		genPress(other && ult.target == gen::GT_NOTES ? gen::GT_ALL : -1);
	}
	void genRun(int target, bool fresh) {
		bool empty = resting && usedClimates() == 0;
		if (fresh || !genValid)
			capture(genBase);
		if (empty)
			for (int v = 0; v < kVoices; v++)
				genBase.v[v][V_LEVEL] = kVoiceParams[V_LEVEL].def;
		Climate c = genBase;
		int tg = empty ? gen::GT_ALL : target;
		if (fresh || empty)
			genTarget = tg;
		else  // a retouch: a voice KEPT since stays as it plays, not as it was before the GEN
			for (int v = 0; v < kVoices; v++)
				if ((ult.keep >> v) & 1u) {
					std::memcpy(c.v[v], vk(v), sizeof(float) * VP_COUNT);
					c.seq[v] = st.seq[v];
					c.seed[v] = st.seed[v];
					c.sound[v] = st.sound[v];
					c.soundDb[v] = st.soundDb[v];
					c.src[v] = st.src[v];
					c.vx[v] = st.vx[v];
				}
		const float energy = g(G_WEATHER);  // the one of now: a retouch starts from the climate of the GEN
		gen::generateHeard(c, genSeed, ult.gen, ult.keep, tg);
		gen::libertyClimate(c, genSeed, ult.keep, tg, core::libertyDose(genLiberty, ult.gen.style == gen::ST_FREE));  // (lot 1212 styles) LIBERTE (FREE: 50 % at least)
		// With received sounds available, GEN can draw one on a sounding,
		// unlocked voice. A separate seed leaves the pattern draw unchanged.
		const int received = whole.count.load();
		if (received && tg != gen::GT_NOTES && ult.gen.draw) {
			Rng pick;
			pick.seed(genSeed ^ 0x726f7365u);
			if (pick.chance(ult.gen.sources)) {
				const int start = pick.below(kVoices);
				for (int j = 0; j < kVoices; ++j) {
					const int v = (start+j)%kVoices;
					if (((ult.keep>>v)&1u) || c.v[v][V_LEVEL] <= .001f) continue;
					const int i = pick.below(received);
					float* b = c.vx[v].bank;
					b[MAIN] = RECEIVED+i+1;
					b[BANK] = i+1;
					b[AMOUNT] = 1.f;
					Whole::unpack(b,whole.bank[i].s);
					soloRow(RECEIVED+i,c.v[v]);
					c.v[v][V_SPACE] = c.v[v][V_ECHO] = c.soundDb[v] = 0.f;
					break;
				}
			}
		}
		// (lot 0812C) a ROSEE that plays keeps its ENERGY (the touch strip, G_WEATHER):
		// GEN wrote the style's weather over it, the build-up turned by hand was lost.
		if (!empty)
			c.g[G_WEATHER] = energy;
		const char* style = gen::kStyleNames[clampi(ult.gen.style, 0, gen::ST_COUNT - 1)];
		genValid = true;
		if (empty) {
			int s = 0;
			keep("GEN");
			std::snprintf(c.name, sizeof(c.name), "GEN %s", style);
			slot[s] = c;
			user[s] = true;
			cleared[s] = false;
			climateRate[s] = -1;
			storeHand(s);
			goClimate(s, false, true);
			anchorsFrom(c);  // after goClimate (which forgets the anchors)
			// (r2, S3) the first GEN measured -25.6 LUFS: from +6 dB; (crash test) 7.5 dB lower target.
			// (v6, final reanalysis) from 0.45 (was 0.85, -5.5 dB): AMBIENT's long reverbs
			// came in 12 dB over and crested at 10 V for the first bar before the match
			// took them; now the first 400 ms are a little low and the match lifts them.
			// (v10) from the trim this climate's GEN usually ends on, 6 dB under
			// (firstGenTrim): from 0.45 for all, BELLS came in 8 dB low and AMBIENT,
			// FOREST, DUB, DOWNTMPO at 10 V (the match jumped up on a quiet start).
			levelStart(firstGenTrim(ult.gen.style));
			slot[s].drawn = hand[s].drawn = st.drawn;  // (corrjeu, S14) the scene holds it
			guide.say("GEN %s > SCENE 1", style);
			return;
		}
		std::snprintf(c.name, sizeof(c.name), "%s", slot[climate].name);
		// (r2, J4) The anchors are written when the GEN lands (ultLand), not
		// now: Delete + New before the bar takes the GEN back and finds the
		// anchors of before.
		ultWait.op = 2;
		ultWait.c = c;
		std::snprintf(ultWait.say, sizeof(ultWait.say), "GEN %s > %s", style, gen::kTargetNames[clampi(tg, 0, gen::GT_COUNT - 1)]);
		if (fresh && waitsForBar(-1))
			guide.say("GEN %s ... on the bar", style);
		else
			ultLand(fresh);
	}
	/// (lot 0812F, scenes) The rack's GEN into climate `i` that does not play
	/// (Session, a scene held + Shift + New): its climate drawn again in style
	/// `st` (-1 the one chosen; it stays chosen, as Shift + New + a pad) from
	/// what that scene holds (an empty scene: from what plays), with the
	/// rack's seed and target (-1: GEN's TARGET), the voices KEPT as that
	/// scene has them, its ENERGY kept; written at once (stored by hand),
	/// never played; one entry of Undo. What plays is not touched (nor its
	/// anchors). False: `i` plays (the caller GENs what plays).
	bool genInto(int i, uint32_t seed, int st, int target) {
		if (i < 0 || i >= kClimates || (!resting && i == climate))
			return false;
		if (st >= 0 && st < gen::ST_COUNT)
			ult.gen.style = st;
		keepF("rack GEN > scene %s", session::sceneTag(i));
		const bool empty = cleared[i];
		Climate c;
		if (empty)
			capture(c);  // an empty scene: from what plays, as Duplicate + scene
		else
			c = slot[i];
		const int tg = empty && usedClimates() == 0 ? gen::GT_ALL : (target >= 0 && target < gen::GT_COUNT ? target : ult.target);
		const float energy = c.g[G_WEATHER];
		const uint32_t sdL = (seed ? seed : ultSerial++) * 104729u + 7u;  // (lot 1212 styles) the seed, for LIBERTE too
		gen::generateHeard(c, sdL, ult.gen, ult.keep, tg);
		gen::libertyClimate(c, sdL, ult.keep, tg, core::libertyDose(genLiberty, ult.gen.style == gen::ST_FREE));  // (lot 1212 styles) LIBERTE (FREE: 50 % at least)
		c.g[G_WEATHER] = energy;  // its ENERGY, as a GEN of what plays keeps it
		std::snprintf(c.name, sizeof(c.name), "GEN %s", gen::kStyleNames[clampi(ult.gen.style, 0, gen::ST_COUNT - 1)]);
		c.drawn = 0;  // another sound than the one it was drawn from
		asideDrawn[i] = 0;
		if (tg != gen::GT_NOTES) {  // other sounds: the level its style ends on, measured when it is heard
			c.trim = firstGenTrim(ult.gen.style) * (ult.gen.style == gen::ST_BELLS || ult.gen.style == gen::ST_HITECH ? 1.25f : 2.f);
			c.drawn = asideDrawn[i] = ++drawnLast;
		}
		slot[i] = c;
		user[i] = true;
		cleared[i] = false;
		if (empty)
			climateRate[i] = -1;
		storeHand(i);  // a GEN stores by hand
		guide.say("GEN %.8s > %s (not played)", gen::kStyleNames[clampi(ult.gen.style, 0, gen::ST_COUNT - 1)], session::sceneTag(i));
		return true;
	}
	/// Shift + New held + a pad of row 1 (GEN in style n) or row 2 (MUTATE of a kind).
	bool newPad(int row, int col) {
		const bool row3 = row == 2 && stylePager.styleAtRow3(col, gen::ST_COUNT) >= 0;  // (lot 1212 styles) row 3: the page after
		if (!(newHeld && newShift) || (row > 1 && !row3))
			return false;
		newUsed = true;
		if (row == 0 || row3) {
			int st = row3 ? stylePager.styleAtRow3(col, gen::ST_COUNT) : stylePager.styleAt(col, gen::ST_COUNT);  // (v2 styles melo) the page shown
			if (st >= 0)
				genInStyle(st);  // (lot 0812C) another style: the sound too
		}
		else if (col < gen::MK_COUNT)
			mutatePress(col);
		return true;
	}
	/// The New button (press and release).
	void newButton(bool down, bool sh) {
		if (ult.newMode == NM_REROLL) {  // a patch of before: New = re-roll, Shift + New = every voice
			if (down)
				newPress(sh);
			return;
		}
		if (down) {
			newHeld = true;
			newShift = sh;
			newUsed = false;
			stylePager.reset();  // (v2 styles melo) each press starts on page 1
			if (deleteHeld) {
				newUsed = true;
				anchorBack();
			}
			else if (!sh) {
				newUsed = true;
				mutatePress(gen::MK_ALL);
			}
			else
				guide.say("GEN: r1/r3=style r2=kind E8=LIB");
			return;
		}
		if (newHeld && newShift && !newUsed)
			genPress();
		newHeld = newShift = newUsed = false;
	}
	/// A setting of PAS GEN turned (a GEN to retouch: written again, the same seed).
	void genTurn(int i, int delta) {
		keepGesture(795 + i, kGenEncNames[i]);
		int d = delta > 0 ? 1 : -1;
		float f = 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f);
		gen::Knobs& k = ult.gen;
		switch (i) {
			case GE_STYLE: k.style = core::families::styleTurn(gen::kStyleNames, clampi(k.style, 0, gen::ST_COUNT - 1), delta, shift); break;  // (familles)
			case GE_DENSITY: k.density = clampf(k.density + f, 0.f, 1.f); break;
			case GE_GRID: k.grid = clampf(k.grid + f, 0.f, 1.f); break;
			case GE_SOURCES: k.sources = clampf(k.sources + f, 0.f, 1.f); break;
			case GE_SPACE: k.space = clampf(k.space + f, 0.f, 1.f); break;
			case GE_VOICES: k.voices = clampi(k.voices + d, 1, kVoices); break;
			case GE_TARGET: genTarget = ult.target = clampi(ult.target + d, 0, gen::GT_COUNT - 1); break;
			default: ult.mutate = clampf(ult.mutate + f, 0.f, 1.f); break;
		}
		if (genValid && i < GE_TARGET && !ultPending())
			genRun(genTarget, false);  // the retouch: at once, same seed
	}
	/// The same from the panel: setting `i` at `v`.
	void genWrite(int i, float v) {
		gen::Knobs& k = ult.gen;
		const float f = clampf(v, 0.f, 1.f);
		const int n = static_cast<int>(std::lround(v));
		switch (i) {
			case GE_STYLE: k.style = clampi(n, 0, gen::ST_COUNT - 1); break;
			case GE_DENSITY: k.density = f; break;
			case GE_GRID: k.grid = f; break;
			case GE_SOURCES: k.sources = f; break;
			case GE_SPACE: k.space = f; break;
			case GE_VOICES: k.voices = clampi(n, 1, kVoices); break;
			case GE_TARGET: genTarget = ult.target = clampi(n, 0, gen::GT_COUNT - 1); break;
			default: ult.mutate = f; break;
		}
		if (genValid && i < GE_TARGET && !ultPending())
			genRun(genTarget, false);
	}
	float genValue(int i) const {
		const gen::Knobs& k = ult.gen;
		const float v[GE_COUNT] = {static_cast<float>(k.style), k.density, k.grid, k.sources, k.space, static_cast<float>(k.voices), static_cast<float>(ult.target), ult.mutate};
		return v[i];
	}
	void genText(int i, char* out, size_t size) const {
		const gen::Knobs& k = ult.gen;
		switch (i) {
			case GE_STYLE: std::snprintf(out, size, "%s", gen::kStyleNames[clampi(k.style, 0, gen::ST_COUNT - 1)]); break;
			case GE_DENSITY: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(k.density * 100.f))); break;
			case GE_GRID: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(k.grid * 100.f))); break;
			case GE_SOURCES: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(k.sources * 100.f))); break;
			case GE_SPACE: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(k.space * 100.f))); break;
			case GE_VOICES: std::snprintf(out, size, "%d", k.voices); break;
			case GE_TARGET: std::snprintf(out, size, "%s", gen::kTargetNames[clampi(ult.target, 0, gen::GT_COUNT - 1)]); break;
			default: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(ult.mutate * 100.f))); break;
		}
	}
	/// The column of a slot of the layouts' own (LFO, NEW, GEN): name and value.
	void ultColumn(int slot, char* name, char* value, size_t size) const {
		if (slot >= kLfoSlot && slot < kLfoSlot + 3) {
			std::snprintf(name, size, "LFO%.4s", core::ModLfo::knobLabel(slot - kLfoSlot));
			routeLfo.knobText(slot - kLfoSlot, value, size);
		}
		else if (slot == kNewModeSlot) {
			std::snprintf(name, size, "New");
			std::snprintf(value, size, "%s", kNewModeNames[ult.newMode]);
		}
		else if (slot >= kGenSlot && slot < kGenSlot + GE_COUNT) {
			std::snprintf(name, size, "%s", slot - kGenSlot == GE_STYLE ? core::families::styleFamily(gen::kStyleNames[clampi(ult.gen.style, 0, gen::ST_COUNT - 1)]) : kGenEncNames[slot - kGenSlot]);
			genText(slot - kGenSlot, value, size);
		}
		else {
			name[0] = 0;
			value[0] = 0;
		}
	}
	/// A turn on one of them. True: it was one.
	bool ultTurn(int slot, int i, int delta) {
		if (slot >= kLfoSlot && slot < kLfoSlot + 3) {
			keepGesture(805 + slot - kLfoSlot, "route LFO");
			routeLfo.turn(slot - kLfoSlot, delta);
			char t[16];
			routeLfo.knobText(slot - kLfoSlot, t, sizeof(t));
			guide.say("LFO %s: %s", core::ModLfo::knobLabel(slot - kLfoSlot), t);
			return true;
		}
		if (slot == kNewModeSlot) {
			keep("New");
			ult.newMode = delta > 0 ? NM_MUTATE : NM_REROLL;
			guide.say("NEW = %s", ult.newMode == NM_MUTATE ? "MUTATE  Shift+New = GEN" : "RE-ROLL (as before)");
			return true;
		}
		if (slot >= kGenSlot && slot < kGenSlot + GE_COUNT) {
			genTurn(slot - kGenSlot, delta);
			(void) i;
			return true;
		}
		return false;
	}
	/// + CLIMAT row 5, columns 7-8: ? SON (a sound and a source drawn for the
	/// voice) and ? CLIMAT (GEN of the whole climate in the style chosen).
	void diceSound(int v) {
		keep("? SOUND");
		Rng r;
		r.seed(ultSerial++ * 2654435761u + static_cast<uint32_t>(v));
		const int received = whole.count.load();
		if (received && r.chance(.25f * clampf(ult.gen.sources,0.f,1.f))) {
			int i = r.below(received);
			choose(v,RECEIVED+i,true);
			guide.say("?SOUND V%d %.16s",v+1,whole.bank[i].name);
			return;
		}
		int s = r.below(S_COUNT);
		loadSound(s, vk(v));
		soundAlone(v);
		st.sound[v] = static_cast<int8_t>(s);
		st.soundDb[v] = soundTrimDb(s);  // (lot 0812B) at the level of the others
		// (v1-rosee) never EXT: silent without a sound from elsewhere; (lot 0312) CHAOS and (croise) LYRA after it
		int drawn = 1 + r.below(OS_COUNT - 2);
		drawn = drawn >= OS_EXT ? drawn + 1 : drawn;
		st.src[v] = static_cast<int8_t>(r.chance(clampf(ult.gen.sources, 0.f, 1.f)) ? drawn : OS_259);
		gen::genDew(st.vx[v], vk(v), ultSerial * 40503u + static_cast<uint32_t>(v), gen::DewPalette(ultSerial * 69069u), false);  // (lot14)
		dirty = true;
		guide.say("?SOUND V%d %.12s/%.12s", v + 1, kSoundNames[s], kSourceNames[st.src[v]]);
	}
	/// The patch: " U 1 <layout: 0, dekel vue> <new> <style> <density> <grid> <sources> <space>
	/// <voices> <target> <mutate> <keep> <src x8> <slot mask> <8 each> <hand mask> <8 each>".
	void saveUltime(std::string& out) const {
		char b[64];
		const gen::Knobs& k = ult.gen;
		std::snprintf(b, sizeof(b), " U 1 0 %d %d %.4f %.4f %.4f %.4f %d %d %.4f %u", ult.newMode, k.style, static_cast<double>(k.density),
		              static_cast<double>(k.grid), static_cast<double>(k.sources), static_cast<double>(k.space), k.voices, ult.target,
		              static_cast<double>(ult.mutate), static_cast<unsigned>(ult.keep));
		out += b;
		auto put8 = [&](const int8_t* s) {
			for (int v = 0; v < kVoices; v++) {
				std::snprintf(b, sizeof(b), " %d", s[v]);
				out += b;
			}
		};
		put8(st.src);
		unsigned ms = 0, mh = 0;
		for (int i = 0; i < kClimates; i++)
			for (int v = 0; v < kVoices; v++) {
				ms |= slot[i].src[v] ? 1u << i : 0u;
				mh |= handHas[i] && hand[i].src[v] ? 1u << i : 0u;
			}
		std::snprintf(b, sizeof(b), " %u", ms);
		out += b;
		for (int i = 0; i < kClimates; i++)
			if ((ms >> i) & 1u)
				put8(slot[i].src);
		std::snprintf(b, sizeof(b), " %u", mh);
		out += b;
		for (int i = 0; i < kClimates; i++)
			if ((mh >> i) & 1u)
				put8(hand[i].src);
	}
	template <class R>
	void loadUltime(R& r) {
		int ver = static_cast<int>(r.i());
		if (ver < 1)
			return;
		r.i();  // the layout (SIMPLE / EXPERT; dekel vue: every ROSEE is EXPERT)
		ult.newMode = clampi(static_cast<int>(r.i()), 0, NM_COUNT - 1);
		gen::Knobs& k = ult.gen;
		k.style = clampi(static_cast<int>(r.i()), 0, gen::ST_COUNT - 1);
		k.density = clampf(r.f(), 0.f, 1.f);
		k.grid = clampf(r.f(), 0.f, 1.f);
		k.sources = clampf(r.f(), 0.f, 1.f);
		k.space = clampf(r.f(), 0.f, 1.f);
		k.voices = clampi(static_cast<int>(r.i()), 1, kVoices);
		ult.target = clampi(static_cast<int>(r.i()), 0, gen::GT_COUNT - 1);
		ult.mutate = clampf(r.f(), 0.f, 1.f);
		ult.keep = static_cast<uint8_t>(r.ll() & 0xFF);
		auto get8 = [&](int8_t* s) {
			for (int v = 0; v < kVoices; v++)
				s[v] = static_cast<int8_t>(clampi(static_cast<int>(r.i()), 0, OS_COUNT - 1));
		};
		get8(st.src);
		unsigned ms = static_cast<unsigned>(r.ll());
		for (int i = 0; i < kClimates; i++)
			if ((ms >> i) & 1u)
				get8(slot[i].src);
		unsigned mh = static_cast<unsigned>(r.ll());
		for (int i = 0; i < kClimates; i++)
			if ((mh >> i) & 1u)
				get8(hand[i].src);
		nav = core::TabNav();
	}
	/// A patch of before (no " U"), the old start: the gesture, the sources of before.
	void ultBefore() {
		ult = Ult::before();
		for (int8_t& s : st.src)
			s = OS_259;
		for (Climate& c : slot)
			for (int8_t& s : c.src)
				s = OS_259;
		for (Climate& c : hand)
			for (int8_t& s : c.src)
				s = OS_259;
		nav = core::TabNav();
		forgetAnchors();
		ultWait.op = 0;
	}


	// --- Clip: the grammar of the steps on the Steps of the voice selected --------------------
	Sequence& seqSel() { return st.seq[selected]; }
	const Sequence& seqSel() const { return st.seq[selected]; }
	int stepLen() const { return StepsBrain::length(vk(selected)); }
	int scaleSize() const { return ctx.scale && ctx.scale->size > 0 ? ctx.scale->size : 7; }
	/// An edit of the stages of a voice that plays another brain makes it Steps
	/// (the display said so on the way in): the edit is heard.
	void toSteps() {
		toStepsOf(selected);
		if (usedClimates() == 0)  // (30/12) written on the Push: as on the page
			playAgain();
	}
	void toStepsOf(int v) {
		if (brainOf(v) == B_STEPS)
			return;
		int was = brainOf(v);
		vk(v)[V_BRAIN] = static_cast<float>(B_STEPS);
		run[v].brain = -1;
		dirty = true;
		guide.say("V%d: STEPS (was %s)", v + 1, kBrainNames[was]);
	}
	/// The keyboard of rows 4-1 (the layout of Keys: a pad right = the next
	/// degree, a row up = three degrees higher), in the octave of OCT - / +.
	int keyDegree(int row, int col) const { return col + 3 * row + scaleSize() * keyOctave; }
	/// A note heard for a moment: the voice strikes it (the keyboard, a note turned).
	void audition(int degree, int vel) {
		Event e;
		e.vel = clampf(vel / 127.f, 0.05f, 1.f);
		e.dur = 0.15f;
		e.row = static_cast<int8_t>(rowOf(degree));
		play(selected, degree + clampi(static_cast<int>(std::lround(vk(selected)[V_STRANS])), -7, 7), e);
	}
	static core::StepLimits stepLimits() {
		core::StepLimits l;
		l.condCount = core::kTrigConds;  // (lot 0812D, verrous, G3) FORET's list
		l.microMax = 0;
		l.ratchMax = 4;
		// ROSEE's stages have no micro-timing (shown "--"); (lot 0812D) a condition now.
		l.has = static_cast<uint8_t>(0xFFu & ~(1u << core::SA_MICRO));
		l.lockSlide = true;  // (lot 0812F, glisse) SLIDE: off / ON (no strike) / LOCK / ON+LOCK
		return l;
	}
	static core::StepAttrs attrsOf(const Stage& x) {
		core::StepAttrs a;
		a.note = x.degree;
		a.vel = x.vel;
		a.length = x.dur;
		a.prob = x.prob;
		a.ratch = x.ratchet;
		a.slide = x.strike ? 0 : 1;
		a.cond = x.cond;  // (lot 0812D)
		a.glide = x.glide ? 1 : 0;  // (lot 0812F)
		return a;
	}
	static void attrsInto(const core::StepAttrs& a, Stage& x) {
		x.vel = static_cast<uint8_t>(clampi(a.vel, 1, 127));
		x.prob = static_cast<uint8_t>(clampi(a.prob, 0, 100));
		x.ratchet = static_cast<uint8_t>(clampi(a.ratch, 1, 4));
		x.strike = a.slide == 0;
		x.cond = static_cast<uint8_t>(clampi(a.cond, 0, core::kTrigConds - 1));  // (lot 0812D)
		x.glide = a.glide != 0;  // (lot 0812F)
	}
	/// Record with the clock stopped, in Clip: each key writes the cursor's stage.
	bool stepRecording() const { return stepRec && !ctx.running && page == PAGE_CLIP; }
	void stepRecordWrite(const Stage& n) {
		int len = stepLen();
		int s = clampi(cursor, 0, len - 1);
		if (!recKept) {
			keep("step record");
			recKept = true;
		}
		seqSel().st[s] = n;
		cursor = (s + 1) % len;
		toSteps();
	}
	/// The row with no stage held: PAGE <, PAGE > (one page: 32 stages), LEN -,
	/// LEN +, REST, TIE, OCT -, OCT +.
	void stepRow(int i) {
		switch (i) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT: guide.say("PAGE 1/1: 32 stages of voice %d", selected + 1); break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				int n = shift ? 8 : 1;
				int len = clampi(stepLen() + (i == core::ROW_LEN_UP ? n : -n), 1, kStagesMax);
				keepF("length %d", len);
				set(vp(selected, V_SLEN), static_cast<float>(len));
				toSteps();
				guide.say("LENGTH: %d stages", len);
				break;
			}
			case core::ROW_REST:
			case core::ROW_TIE: {
				Stage n;
				if (i == core::ROW_REST)
					n.on = false;
				else {
					int before = clampi(cursor - 1, 0, kStagesMax - 1);
					n.degree = seqSel().st[before].degree;
					n.vel = seqSel().st[before].vel;
					n.strike = false;
					n.tie = true;
				}
				if (stepRecording()) {
					stepRecordWrite(n);
					break;
				}
				int s = clampi(cursor, 0, kStagesMax - 1);
				keepF(i == core::ROW_REST ? "stage %d to a rest" : "stage %d to a tie", s + 1);
				seqSel().st[s] = n;
				toSteps();
				guide.say(i == core::ROW_REST ? "STAGE %d: rest" : "STAGE %d: tie", s + 1);
				break;
			}
			default:
				keyOctave = clampi(keyOctave + (i == core::ROW_OCT_UP ? 1 : -1), -3, 3);
				guide.say("OCTAVE: %+d", keyOctave);
				break;
		}
	}
	/// The row with a stage held: COND <, COND > (none here), PROB <, PROB >,
	/// RATCH <, RATCH >, EARLY, LATE (no micro-timing here).
	void heldRow(int i) {
		if (i == core::ROW_COND_BACK || i == core::ROW_COND_NEXT) {
			guide.say("COND: none here (PROB does it)");
			return;
		}
		if (i == core::ROW_EARLY || i == core::ROW_LATE) {
			guide.say("MICRO: none here (voice's Grid)");
			return;
		}
		Stage& x = seqSel().st[stepHeld];
		keepF("stage %d settings", stepHeld + 1);
		core::StepAttrs a = attrsOf(x);
		if (core::heldTool(i, a, stepLimits()))
			attrsInto(a, x);
		stepEdited = true;
		toSteps();
		guide.say("STAGE %d: prob %d%%  x%d", stepHeld + 1, x.prob, x.ratchet);
	}
	/// A pad of Clip: rows 8-5 the 32 stages, rows 4-1 the keyboard.
	void stepPadDown(int row, int col, int vel) {
		Sequence& q = seqSel();
		if (row >= push::kPadRows - core::kStepRows) {
			int s = core::stepAt(row, col, 0);
			if (s < 0 || s >= kStagesMax)
				return;
			// (2026-11-05) A voice that plays another brain: the first stage
			// tapped asks, the second makes it Steps (Record = its last bar).
			if (brainOf(selected) != B_STEPS && stepsAsk != selected) {
				stepsAsk = selected;
				guide.say("%.13s: tap=STEPS Rec=catch", kBrainNames[brainOf(selected)]);
				return;
			}
			Stage& x = q.st[s];
			if (deleteHeld) {
				keepF("stage %d cleared", s + 1);
				x = Stage();
				x.on = false;
				cursor = s;
				toSteps();
				return;
			}
			if (fixedHeld) {
				keepF("length %d", s + 1);
				set(vp(selected, V_SLEN), static_cast<float>(s + 1));
				toSteps();
				guide.say("LAST STAGE: %d", s + 1);
				return;
			}
			if (duplicateHeld) {
				// Duplicate + the stage copied + the stage it goes to.
				if (dupSource < 0) {
					dupSource = s;
					guide.say("COPY STAGE %d: tap where it goes", s + 1);
				}
				else if (s != dupSource) {
					keepF("stage %d copied", dupSource + 1);
					x = q.st[dupSource];
					toSteps();
					guide.say("STAGE %d COPIED TO %d", dupSource + 1, s + 1);
				}
				cursor = s;
				return;
			}
			if (stepHeld >= 0) {
				// A stage held + a stage further: the note goes on up to there (ties).
				if (s > stepHeld) {
					keepF("tie to stage %d", s + 1);
					const Stage& from = q.st[stepHeld];
					for (int k = stepHeld + 1; k <= s && k < kStagesMax; k++) {
						Stage t;
						t.degree = from.degree;
						t.vel = from.vel;
						t.strike = false;
						t.tie = true;
						q.st[k] = t;
					}
					stepEdited = true;
					toSteps();
					guide.say("STAGE %d TIED TO %d", stepHeld + 1, s + 1);
				}
				return;
			}
			if (shift) {
				// Shift + stage: a soft note (velocity 40), or back to 100.
				keepF("velocity of stage %d", s + 1);
				if (!x.on || x.tie) {
					x = Stage();
					x.degree = static_cast<int8_t>(clampi(pen, -24, 36));
					x.vel = static_cast<uint8_t>(kSoftVelocity);
				}
				else
					x.vel = static_cast<uint8_t>(x.vel == kSoftVelocity ? 100 : kSoftVelocity);
				cursor = s;
				toSteps();
				guide.say("STAGE %d VEL %d", s + 1, x.vel);
				return;
			}
			stepHeld = cursor = s;
			stepHeldFor = 0.f;
			stepEdited = false;
			stepCreated = !x.on || x.tie;
			if (stepCreated) {
				keepF("stage %d written", s + 1);
				Stage n;
				n.degree = static_cast<int8_t>(clampi(pen, -24, 36));
				n.vel = static_cast<uint8_t>(clampi(vel, 1, 100));
				n.dur = x.dur;
				x = n;
				toSteps();
			}
			return;
		}
		// Rows 4-1: the keyboard (the pen, the stage held, step record), heard.
		int d = keyDegree(row, col);
		pen = d;
		if (stepHeld >= 0) {
			keepF("note of stage %d", stepHeld + 1);
			Stage& x = q.st[stepHeld];
			x.degree = static_cast<int8_t>(clampi(d, -24, 36));
			x.on = true;
			x.tie = false;
			stepEdited = true;
			toSteps();
		}
		else if (stepRecording()) {
			Stage n;
			n.degree = static_cast<int8_t>(clampi(d, -24, 36));
			n.vel = static_cast<uint8_t>(clampi(vel, 1, 127));
			stepRecordWrite(n);
		}
		audition(d, vel);
	}
	void stepPadUp(int row, int col) {
		if (row < push::kPadRows - core::kStepRows)
			return;
		int s = core::stepAt(row, col, 0);
		if (s < 0 || s != stepHeld)
			return;
		// A short tap on a full stage: erased (the charter).
		if (!stepEdited && !stepCreated && stepHeldFor < kStepHoldSeconds) {
			keepF("stage %d erased", s + 1);
			seqSel().st[s].on = false;
			seqSel().st[s].tie = false;
			toSteps();
		}
		stepHeld = -1;
	}
	/// The stages on the encoders (Clip, no stage held): the eight of the
	/// cursor's row, one degree a turn, Shift = an octave.
	int noteStage(int i) const { return (clampi(cursor, 0, kStagesMax - 1) / push::kPadCols) * push::kPadCols + i; }
	void noteTurn(int i, int delta) {
		int s = noteStage(i);
		keepGesture(100 + i, "notes of the stages");
		Stage& x = seqSel().st[s];
		int d = delta > 0 ? 1 : -1;
		if (!x.on || x.tie) {
			// A rest (or a tie) becomes the note of the pen.
			Stage n;
			n.degree = static_cast<int8_t>(clampi(pen, -24, 36));
			n.dur = x.dur;
			x = n;
		}
		else
			x.degree = static_cast<int8_t>(clampi(x.degree + d * (shift ? scaleSize() : 1), -24, 36));
		pen = x.degree;
		cursor = s;
		toSteps();
		if (!ctx.running)
			audition(x.degree, x.vel);
	}
	/// The attributes of the stage held: NOTE VEL LENGTH PROB COND MICRO RATCH
	/// SLIDE (LENGTH = its duration in units of the brain, 1 to 16; SLIDE = the
	/// pitch moves with no new strike; COND and MICRO: "--").
	void attrTurn(int i, int delta) {
		if (fixedHeld) {  // (lot 1512, verrous) Fixed Length held: VEL / RATCH as a lock with a condition
			attrCondTurn(i, delta);
			return;
		}
		Stage& x = seqSel().st[stepHeld];
		keepGesture(400 + i, "stage settings");
		stepEdited = true;
		int d = delta > 0 ? 1 : -1;
		if (i == core::SA_NOTE) {
			x.degree = static_cast<int8_t>(clampi(x.degree + d * (shift ? scaleSize() : 1), -24, 36));
			x.on = true;
			x.tie = false;
			pen = x.degree;
		}
		else if (i == core::SA_LENGTH)
			x.dur = static_cast<uint8_t>(clampi(x.dur + d, 1, 16));
		else {
			core::StepAttrs a = attrsOf(x);
			if (core::attrTurn(i, delta, shift, a, stepLimits()))
				attrsInto(a, x);
		}
		toSteps();
	}
	/// PAS 2/3 CLIP (2026-11-04): the old row of Clip on the encoders. PAGE =
	/// PAGE < > (one page), LEN = LEN - + (Shift: 8 a detent), REST / TIE = a
	/// rest / a tie a detent right in step record, OCT = OCT - +.
	void clipTurn(int i, int delta) {
		int n = clampi(delta < 0 ? -delta : delta, 0, 8);
		bool up = delta > 0;
		switch (i) {
			case 0: stepRow(up ? core::ROW_PAGE_NEXT : core::ROW_PAGE_BACK); break;
			case 1: {
				int len = clampi(stepLen() + delta * (shift ? 8 : 1), 1, kStagesMax);
				if (len == stepLen())
					break;
				keepGesture(700 + i, "length of the stages");
				set(vp(selected, V_SLEN), static_cast<float>(len));
				toSteps();
				guide.say("LENGTH: %d stages", len);
				break;
			}
			case 2:
			case 3:
				if (!stepRecording()) {
					guide.say(i == 2 ? "REST: only in step record" : "TIE: only in step record");
					break;
				}
				if (up)
					for (int k = 0; k < n; k++)
						stepRow(i == 2 ? core::ROW_REST : core::ROW_TIE);
				break;
			case 4:
				for (int k = 0; k < n; k++)
					stepRow(up ? core::ROW_OCT_UP : core::ROW_OCT_DOWN);
				break;
			case 5: finTurn(FS_WRITTEN, delta); break;  // (FINAL) Steps AS WRITTEN, the voice's
			case 6: finTurn(FS_GRIDRATE, delta); break;  // (FINAL) Rate = a division at Grid 100 %
			default: break;
		}
	}
	// --- (lot 1512, verrous) a condition by lock ------------------------------------------
	/// The name of lock `p` (a control of the voice, SEND, SOURCE, RATCH, VEL).
	static const char* lockName(int p) { return p == kLockRatch ? "RATCH" : p == kLockVel ? "VEL" : lockDef(p).name; }
	/// Fixed Length held + the stage held + the encoder of a locked control: the
	/// condition of its lock (the list of COND). No lock of it: nothing.
	void lockCondTurn(int s, int p, int delta) {
		Stage& x = seqSel().st[s];
		const int l = x.lockOf(p);
		if (l < 0) {
			guide.say("%.8s: no lock (turn first)", lockName(p));
			return;
		}
		stepEdited = true;
		keepGesture(990, "condition of a lock");
		x.lockCond[l] = static_cast<uint8_t>(clampi(x.lockCond[l] + (delta > 0 ? 1 : -1), 0, core::kTrigConds - 1));
		guide.say("STAGE %d %.8s: %s", s + 1, lockName(p), x.lockCond[l] ? core::trigCondName(x.lockCond[l]) : "always");
	}
	/// Fixed Length held + the stage held + VEL / RATCH: the stage's velocity /
	/// ratchet as a lock with a condition (out of always: the stage's own moves into
	/// the lock, the stage back to 90 / x1; back to always: the stage's own again).
	void attrCondTurn(int attr, int delta) {
		if (attr != core::SA_VEL && attr != core::SA_RATCH) {
			guide.say("FixLen+enc: VEL RATCH, a lock");
			return;
		}
		Stage& x = seqSel().st[stepHeld];
		const bool ratch = attr == core::SA_RATCH;
		const int id = ratch ? kLockRatch : kLockVel;
		int l = x.lockOf(id);
		const int now = l >= 0 ? x.lockCond[l] : 0;
		const int to = clampi(now + (delta > 0 ? 1 : -1), 0, core::kTrigConds - 1);
		if (to == now)
			return;
		stepEdited = true;
		keepGesture(990, "condition of a lock");
		if (to == 0) {
			if (ratch)
				x.ratchet = static_cast<uint8_t>(clampi(x.lockVal[l], 1, 4));
			else
				x.vel = static_cast<uint8_t>(clampi(x.lockVal[l], 1, 127));
			x.removeLock(id);
		}
		else {
			if (l < 0) {
				if (!x.setLock(id, 0.f)) {
					guide.say("LOCKS: eight on this stage already");
					return;
				}
				l = x.lockOf(id);
				x.lockVal[l] = ratch ? x.ratchet : x.vel;
				if (ratch)
					x.ratchet = 1;
				else
					x.vel = 90;
			}
			x.lockCond[l] = static_cast<uint8_t>(to);
		}
		char t[16];
		pseudoText(x, id, t, sizeof(t));
		guide.say("STAGE %d %s: %s", stepHeld + 1, ratch ? "RATCH" : "VEL", t[0] ? t : "always");
	}
	/// A pseudo lock as the display says it: "x4 2:2", "v127 4:4" ("" = none).
	static void pseudoText(const Stage& x, int id, char* out, size_t size) {
		const int l = x.lockOf(id);
		if (l < 0) {
			out[0] = 0;
			return;
		}
		std::snprintf(out, size, "%s%d %s", id == kLockRatch ? "x" : "v", static_cast<int>(x.lockVal[l]), core::trigCondName(x.lockCond[l]));
	}
	/// The lock encoder `e` reaches with the stage held (-1: none).
	int encoderLock(int e) const {
		if (devPage == DP_NONE || devPage == DP_PASSTEP)
			return e == core::SA_VEL ? kLockVel : e == core::SA_RATCH ? kLockRatch : -1;
		if (cvPage() || insPage() || devPage == DP_PASCLIP || devPage == DP_PASCHAIN)
			return -1;
		const int slot = pageSlot(e);
		if (isVxSlot(slot))
			return kLockVxBase + vxOfSlot(slot);  // (lot2012 filtres3) Shift + Filter: the MODEL's lock
		if (slot == kSourceSlot) return vxLockId(VX_BANK);
		if (slot == kSendASlot || slot == kSendBSlot)
			return VP_COUNT + (slot == kSourceSlot ? LX_SOURCE : slot == kSendASlot ? LX_SENDA : LX_SENDB);
		const int id = slotId(slot);
		return id >= 0 && id < kGlobalBase ? id % VP_COUNT : -1;
	}
	/// Line 4 with the stage held (Clip): under an encoder whose lock has a
	/// condition, that condition ("1:2"; RATCH / VEL: "x4 2:2"); Fixed Length
	/// held: every lock's ("-" = always), the encoders then turn them.
	void condBottom(core::Canvas& cv) const {
		if (page != PAGE_CLIP || stepHeld < 0)
			return;
		const Stage& x = seqSel().st[stepHeld];
		if (!x.lockConditional() && !fixedHeld)
			return;
		for (int e = 0; e < push::kEncoders; e++) {
			const int id = encoderLock(e);
			const int l = lockByIndex(id) ? x.sourceLock() : id >= 0 ? x.lockOf(id) : -1;
			if (l < 0 || (!x.lockCond[l] && !fixedHeld))
				continue;
			char t[16];
			if (pseudoLock(id))
				pseudoText(x, id, t, sizeof(t));
			else
				std::snprintf(t, sizeof(t), "%s", core::trigCondName(x.lockCond[l]));
			t[push::kDisplayColumnWidth] = 0;
			cv.setBottomColumn(e, t);
		}
	}
	/// A lock of control `p` of the voice (VoiceParam) on stage `s`, turned from where it is.
	void lockTurn(int s, int p, int delta, bool fine) {
		if (lockByIndex(p)) seqSel().st[s].migrateSource();
		if (fixedHeld) {  // (lot 1512, verrous) Fixed Length held: the condition of its lock
			lockCondTurn(s, p, delta);
			return;
		}
		Stage& x = seqSel().st[s];
		const ParamDef& d = lockDef(p);  // (ULTIME) + the source, SEND A / B
		int l = x.lockOf(p);
		float now = l >= 0         ? stagePlay(selected, p, x.lockVal[l])
		            : p < VP_COUNT ? norm(vp(selected, p))
		            : isVxLock(p)  ? (vxValue(selected, lockX(p)) - d.min) / std::max(1e-6f, d.max - d.min)  // (r2, P1)
		            : isInsLock(p) ? insLockNow(p)  // (r2, D9) the insert as it is
		                           : (virtValue(virtOfVoice(selected, p - VP_COUNT)) - d.min) / std::max(1e-6f, d.max - d.min);
		if (p == vxLockId(VX_BANK)) {
			int row = clampi(static_cast<int>(std::lround(now*d.max))+delta,0,RECEIVED+whole.count.load()-1);
			if (!x.editLock(p,row/255.f)) guide.say("LOCKS: eight on this stage already");
			return;
		}
		if (d.kind == K_SWITCH && (p == VP_COUNT + LX_SOURCE || (isVxLock(p) && lockX(p) == VX_MODEL))) {  // (familles) the long lists
			const float at = d.min + (d.max - d.min) * now;
			const float to = p == VP_COUNT + LX_SOURCE ? static_cast<float>(core::families::turn(kSourceTable.list(), clampi(static_cast<int>(std::lround(at)), 0, OS_COUNT - 1), delta, fine))
			                                           : core::families::stepsValue(d.steps, d.min, d.max, at, delta, fine);
			if (!x.editLock(p, lockStore(p, (to - d.min) / (d.max - d.min))))
				guide.say("LOCKS: eight on this stage already");
			return;
		}
		float stepN = stepped(d) ? 1.f / std::max(1.f, d.max - d.min) : 0.02f * (fine ? 0.1f : 1.f);
		float v = clampf(now + (delta > 0 ? stepN : -stepN) * (stepped(d) ? 1.f : static_cast<float>(std::abs(delta))), 0.f, 1.f);
		if (!x.editLock(p, stageStore(selected, p, v)))  // (r1, M4) SOURCE: its index
			guide.say("LOCKS: eight on this stage already");
	}
	/// An encoder of a Device page: its control, or with a stage held (the
	/// pads of Clip) its lock on that stage; Delete too = that lock off.
	void deviceTurn(int i, int delta) {
		// (2026-11-04) PAS 2/3 CLIP: the old row of Clip; PAS 3/3 STEP: the
		// attributes of the stage held, as in Clip (not locks).
		if (devPage == DP_PASCLIP) {
			clipTurn(i, delta);
			return;
		}
		if (devPage == DP_PASCHAIN) {  // (2026-11-04)
			chainTurn(i, delta);
			return;
		}
		if (devPage == DP_PASSTEP) {
			if (page == PAGE_CLIP && stepHeld >= 0)
				attrTurn(i, delta);
			else
				guide.say("SEQ STEP: hold a stage (Clip)");
			return;
		}
		if (cvPage()) {
			modEncoder(i, delta);
			return;
		}
		if (insPage()) {
			insertEncoder(i, delta, shift);
			return;
		}
		int slot = pageSlot(i);
		if ((devPage == DPX_SON || devPage == DP_OSC) && slot == V_RATIO && st.src[selected] == OS_EXT && !(page == PAGE_CLIP && stepHeld >= 0)) {
			vxTurn(VX_OWN0, delta, shift);  // (v1-rosee) EXT's ModRatio is its From (it has no ratio)
			return;
		}
		if ((devPage == DPX_SON || devPage == DP_OSC) && st.src[selected] == OS_LYRA && lyraFxOf(slot) >= 0 && !(page == PAGE_CLIP && stepHeld >= 0)) {
			lyraFxTurn(lyraFxOf(slot), delta, shift);  // (lot 0412) LYRA's Delay, Dist, Hyper
			return;
		}
		if (isVxSlot(slot)) {  // (r2, P1) SOURCE SON+
			// (lot2012 filtres3) Shift + Filter = its MODEL; (familles) Select + Filter = its next family
			vxTurn(vxOfSlot(slot), delta, slot == kVxSlot + VX_FILT ? guide.select : shift);
			return;
		}
		if (ultTurn(slot, i, delta))  // (ULTIME) LFO, VIEW, NEW, GEN
			return;
		if (slot == kAutoSlot) {  // (2026-11-05) MACHINE encoder 8
			setAutoStore(delta > 0);
			return;
		}
		if (isFinSlot(slot)) {  // (FINAL)
			finTurn(slot - kFinSlot, delta);
			return;
		}
		// (ULTIME) A stage held (Clip): the source, SEND A / B of the voice are locks too.
		if (page == PAGE_CLIP && stepHeld >= 0 && (slot == kSourceSlot || slot == kSendASlot || slot == kSendBSlot)) {
			int p = slot == kSourceSlot ? vxLockId(VX_BANK) : VP_COUNT + (slot == kSendASlot ? LX_SENDA : LX_SENDB);
			Stage& x = seqSel().st[stepHeld];
			stepEdited = true;
			if (deleteHeld) {
				if ((lockByIndex(p) ? x.sourceLock() : x.lockOf(p)) >= 0) {
					keepF("lock off stage %d", stepHeld + 1);
					x.removeLock(p);
					guide.say("STAGE %d: %s unlocked", stepHeld + 1, lockDef(p).name);
				}
				return;
			}
			keepGesture(200 + i, "lock of a stage");
			lockTurn(stepHeld, p, delta, shift);
			toSteps();
			return;
		}
		if (slot == kSourceSlot) {  // (ULTIME) the source of the voice
			keepGesture(790, "source");
			int next = clampi(mainRow(selected) + delta, 0, RECEIVED + whole.count.load()-1);
			if (shift) {
				int at = mainRow(selected);
				const int groups[] = {0,STRUCK,WATER,BURST,CLOUD,RECEIVED};
				next = at;
				for (int g : groups)
					if (g < RECEIVED + whole.count.load()) {
						if (delta > 0 && g > at) { next = g; break; }
						if (delta < 0 && g < at) next = g;
					}
			}
			if (guide.select) {
				for (int v = 0; v < kVoices; ++v) choose(v,next,v == selected);
			}
			else choose(selected,next,true);
			guide.say("V%d %s",selected+1,next < RECEIVED ? rowName(next) : whole.bank[next-RECEIVED].name);
			return;
		}
		if (slot == kInsDoseSlot) { // the machine mix
			keepGesture(791, "MIX");
			ins.s.mix = clampf(ins.s.mix + 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f), 0.f, 1.f);
			return;
		}
		if (coreFxSlot(slot)) {  // (2026-11-05) SEND A / B of the voice, the Duck's detail
			if (float* p = coreFxSlotPtr(slot)) {
				keepGesture(700 + (slot - kSendASlot), slot < kDuckSlot ? "send to Core" : "duck");
				*p = clampf(*p + 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f), 0.f, 1.f);
			}
			return;
		}
		if (slot == kStepMod) {
			int s = stepHeld >= 0 ? stepHeld : clampi(cursor, 0, kStagesMax - 1);
			keepGesture(600, "MOD of a stage");
			Stage& x = seqSel().st[s];
			x.mod = static_cast<int8_t>(clampi(x.mod + (delta > 0 ? 4 : -4), -64, 63));
			if (stepHeld >= 0)
				stepEdited = true;
			toSteps();
			return;
		}
		int id = slotId(slot);
		if (id < 0)
			return;
		if (page == PAGE_CLIP && stepHeld >= 0) {
			if (id >= kGlobalBase) {
				guide.say("%s: no lock here", defOf(id).name);
				return;
			}
			int p = id % VP_COUNT;
			Stage& x = seqSel().st[stepHeld];
			stepEdited = true;
			if (deleteHeld) {
				if (x.lockOf(p) >= 0) {
					keepF("lock off stage %d", stepHeld + 1);
					x.removeLock(p);
					guide.say("STAGE %d: %s unlocked", stepHeld + 1, kVoiceParams[p].name);
				}
				return;
			}
			keepGesture(200 + i, "lock of a stage");
			lockTurn(stepHeld, p, delta, shift);
			toSteps();
			return;
		}
		keepGesture(1000 + id, shownDef(id).name);
		nudge(id, delta, shift);
	}

	// --- the panel: the sequencer with the mouse (RoseeFacade.hpp, 2026-10-26) -------------------
	/// Audio thread: the edits the panel asked for, in order; `before` runs once
	/// before the first (the module reads its params then, as before a Push event).
	template <typename F>
	int takePanelEdits(F before) {
		PanelEdit e;
		int n = 0;
		while (panelEdits.pop(e)) {
			if (n++ == 0)
				before();
			panelEdit(e);
		}
		return n;
	}
	int takePanelEdits() {
		return takePanelEdits([] {});
	}

	// --- the editor of the panel (core/Editor.hpp) ------------------------------------------
	/// Audio thread: what the panel's editor asked, in order, each with its Undo
	/// (a drag of the mouse = one entry, as a gesture of an encoder); `before`
	/// runs once before the first (the module reads its params then).
	template <typename F>
	int takeEditorAsks(F before) {
		core::EditAsk e;
		int n = 0;
		while (editor.take(e)) {
			if (n++ == 0)
				before();
			editorAsk(e);
		}
		return n;
	}
	int takeEditorAsks() {
		return takeEditorAsks([] {});
	}
	// Main locks belong to the old effect. Keep MIX and unrelated locks.
	static void clearAppMain(Stage& x) {
		for (int k = LI_SET0; k < LI_COUNT; k++)
			x.removeLock(kLockInsBase + k);
	}
	void clearAppInsert() {
		for (auto& voice : st.seq)
			for (Stage& x : voice.st)
				clearAppMain(x);
		for (Run& r : run)
			for (int k = LI_SET0; k < LI_COUNT; k++)
				r.lockIns[k] = -1.f;
	}
#ifdef PUSHRACK_APP
	// --- (app) the stages of its page (core/AppSteps.hpp): a line a voice ---------------------
	enum AppWord { AW_ON, AW_TIE, AW_NOTE, AW_VEL, AW_PROB, AW_RATCH, AW_ACCENT, AW_SLIDE, AW_DUR, AW_TIMBRE, AW_COND, AW_GLIDE, AW_INS, AW_FX, AW_MIX, AW_LOCKS, AW_Q1, AW_Q2, AW_Q3, AW_Q4, AW_Q5, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"t", 1.f}, {"s", 1.f}, {"v", 1.f}, {"p", 1.f}, {"r", 1.f}, {"a", 1.f}, {"sl", 1.f}, {"du", 1.f}, {"ti", 1.f},
	    {"c", 1.f}, {"gl", 1.f}, {"ins", 1.f}, {"ef", 1.f}, {"mix", 0.01f}, {"lk", 1.f},
	    {"q1", 1.f}, {"q2", 1.f}, {"q3", 1.f}, {"q4", 1.f}, {"q5", 1.f}};
	static constexpr const char* kAppLines[8] = {"T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7"};
	static_assert(kVoices <= 8, "a line a voice");
	static constexpr int kAppKey = 128;  // EditorLink::lockStep from the page: the voice + 1, the stage
	Sequence appWas[kVoices];            // the stages before the gesture appWasOf
	int appWasOf = -1;
	/// One word of one stage, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e) {
		const int v = e.element, s = e.b, n = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (v < 0 || v >= kVoices || s < 0 || s >= kStagesMax)
			return;
		if (e.a == appcore::kLineMute || e.a == appcore::kLineSolo) {
			const bool solo = e.a == appcore::kLineSolo;
			if ((solo ? run[v].solo : run[v].muted) != (n != 0))
				muteVoice(v, solo);
			return;
		}
		if (appWasOf != e.gesture) {
			appWasOf = e.gesture;
			for (int i = 0; i < kVoices; i++)
				appWas[i] = st.seq[i];
		}
		keepGesture(e.gesture, "steps");
		Stage& x = st.seq[v].st[s];
		constexpr int kDose = kLockInsBase + LI_MIX;
		// The insert on this stage only: its MIX is 0 on the others, locked here.
		const auto effect = [&](int family, int nth) {
			if (family <= 0) {
				clearAppMain(x);
				x.removeLock(kDose);
				return;
			}
			const int want = appcore::insertNth(family, nth);
			if (want == core::IFX_NONE)
				return;
			if (x.lockOf(kDose) < 0) {
				if (!x.setLock(kDose, core::stepStore(ins.s.fx == core::IFX_NONE ? 0.f : ins.s.mix, 1.f))) {
					guide.say("LOCKS: eight on this stage already");
					return;
				}
				if (ins.s.fx == core::IFX_NONE)
					ins.s.mix = 0.f;
			}
			if (ins.s.fx != want)
				clearAppInsert();
			ins.s.fx = static_cast<uint8_t>(want);
		};
		// 0 follows the effect, 1..1001 holds a normalized value (including zero).
		if (e.a >= AW_Q1 && e.a < AW_COUNT) {
			const int m = e.a - AW_Q1, fx = ins.s.fx;
			const int slot = core::insertSpec(fx).main[m];
			if (slot < 0 || n < 0 || n > 1001)
				return;
			const int key = kLockInsBase + LI_SET0 + slot;
			if (!n)
				x.removeLock(key);
			else if (x.lockOf(kDose) >= 0) {
				const float u = static_cast<float>(n - 1) * 0.001f;
				if (!x.setLock(key, stageStore(selected, key, u)))
					guide.say("LOCKS: eight on this stage already");
			}
			return;
		}
		switch (e.a) {
			case appcore::kStepClear:
				x = Stage();
				x.on = false;
				x.vel = 100;
				break;
			case appcore::kStepCopy:
				if (n >= 0 && n < kVoices * 128 && n % 128 < kStagesMax)
					x = appWas[n / 128].st[n % 128];
				break;
			case appcore::kStepEnd: set(vp(v, V_SLEN), static_cast<float>(s + 1)); break;
			case AW_ON:
				if (n && (!x.on || x.tie))
					x.on = x.strike = true, x.tie = false;
				else if (!n && !x.tie)
					x.on = false;
				break;
			case AW_TIE:  // as PO_TIE
				if (n && !x.tie) {
					const Stage& before = st.seq[v].st[clampi(s - 1, 0, kStagesMax - 1)];
					Stage t;
					t.degree = before.degree;
					t.vel = before.vel;
					t.strike = false;
					t.tie = true;
					x = t;
				}
				else if (!n && x.tie)
					x.on = x.tie = false;
				break;
			case AW_NOTE:  // semitones over the root
				x.degree = static_cast<int8_t>(clampi(theory::pitchToDegree(*ctx.scale, 0, n), -24, 36));
				pen = x.degree;
				break;
			case AW_VEL: x.vel = static_cast<uint8_t>(clampi(n, 1, 127)); break;
			case AW_PROB: x.prob = static_cast<uint8_t>(clampi(n, 0, 100)); break;
			case AW_RATCH: x.ratchet = static_cast<uint8_t>(clampi(n, 1, 4)); break;
			case AW_ACCENT:  // as PO_ACCENT
				if ((x.vel >= 120) != (n != 0))
					x.vel = n ? 127 : 100;
				break;
			case AW_SLIDE: x.strike = !n; break;
			case AW_DUR: x.dur = static_cast<uint8_t>(clampi(n, 1, 16)); break;
			case AW_TIMBRE: x.mod = static_cast<int8_t>(clampi(n, -64, 63)); break;
			case AW_COND: x.cond = static_cast<uint8_t>(clampi(appcore::condOfPage(n), 0, core::kTrigConds - 1)); break;
			case AW_GLIDE: x.glide = n != 0; break;
			case AW_INS: effect(n, core::insertSpec(ins.s.fx).family == n ? appcore::insertPlace(ins.s.fx) : 0); break;
			case AW_FX: effect(x.lockOf(kDose) < 0 || ins.s.fx == core::IFX_NONE ? 0 : static_cast<int>(core::insertSpec(ins.s.fx).family), n); break;
			case AW_MIX:
				if (x.lockOf(kDose) >= 0)
					x.setLock(kDose, stageStore(selected, kDose, clampf(0.01f * static_cast<float>(n), 0.f, 1.f)));
				break;
			default: break;
		}
		if (x.on && usedClimates() == 0)  // (30/12) nothing else to choose first
			playAgain();
	}
	/// With the editor's values, while a page is up.
	void publishSteps() {
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		constexpr int kDose = kLockInsBase + LI_MIX;
		const int family = ins.s.fx == core::IFX_NONE ? 0 : static_cast<int>(core::insertSpec(ins.s.fx).family), nth = family ? appcore::insertPlace(ins.s.fx) : 0;
		const auto low = [&](int v) { return 60 + theory::floorMod(ctx.root, 12) + 12 * clampi(static_cast<int>(std::lround(vk(v)[V_OCTAVE])), -4, 4); };
		for (int v = 0; v < kVoices; v++) {
			for (int i = 0; i < kStagesMax; i++) {
				const Stage& x = st.seq[v].st[i];
				const auto put = [&](int w, int n) { b.put(v, i, w, n); };
				const int dose = x.lockOf(kDose);
				const bool fx = family && dose >= 0;
				put(AW_ON, x.on && !x.tie), put(AW_TIE, x.on && x.tie), put(AW_NOTE, theory::degreeToSemitone(*ctx.scale, x.degree)), put(AW_VEL, x.vel), put(AW_PROB, x.prob);
				put(AW_RATCH, x.ratchet), put(AW_ACCENT, x.vel >= 120), put(AW_SLIDE, !x.strike && !x.tie), put(AW_DUR, x.dur), put(AW_TIMBRE, x.mod);
				put(AW_COND, appcore::condToPage(x.cond)), put(AW_GLIDE, x.glide), put(AW_INS, fx ? family : 0), put(AW_FX, fx ? nth : 0);
				put(AW_MIX, fx ? static_cast<int>(std::lround(100.f * stagePlay(selected, kDose, x.lockVal[dose]))) : 50), put(AW_LOCKS, x.lockCount());
				for (int m = 0; m < core::kInsertMain; m++) {
					const int slot = core::insertSpec(ins.s.fx).main[m];
					const int pos = slot < 0 ? -1 : x.lockOf(kLockInsBase + LI_SET0 + slot);
					put(AW_Q1 + m, pos < 0 ? 0 : 1 + static_cast<int>(std::lround(1000.f * stagePlay(selected, kLockInsBase + LI_SET0 + slot, x.lockVal[pos]))));
				}
			}
			char name[24];
			voiceName(v, name, sizeof(name));
			b.lineIs(v, StepsBrain::length(vk(v)), brainOf(v) == B_STEPS && run[v].steps.started && clockRuns() ? run[v].steps.pos : -1, low(v));
			b.lineSays(v, name, run[v].muted, run[v].solo);
		}
		const int last = low(selected) + theory::degreeToSemitone(*ctx.scale, pen);
		if (last >= 0 && last < 128)
			b.penIs(&last, 1);
		b.shown();
	}
#endif
	/// The stage the MOD cell of voice `v` shows: the cursor's (the Push's PAS
	/// encoder 8 turns the stage held, or the cursor's).
	int stepModStage() const { return clampi(cursor, 0, kStagesMax - 1); }
	void editorAsk(const core::EditAsk& e) {
#ifdef PUSHRACK_APP
		if ((e.op == core::EA_LOCK || e.op == core::EA_UNLOCK) && e.b >= kAppKey) {  // a stage of the page: `a` says its voice
			core::EditAsk q = e;
			q.element = e.b / kAppKey - 1;
			q.b = e.b % kAppKey;
			editorAsk(q);
			return;
		}
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
#endif
			case core::EA_SET: {
				int ref = e.a;
				if (ref >= kBankEnd && ref < fxRef(kVoices,0)) {
					const int v = (ref-kBankEnd)/60, j = (ref-kBankEnd)%60, k = j%10;
					float* x = st.vx[v].bank+CHAIN+j-k;
					if (!std::isfinite(e.v)) break;
					keepGesture(e.gesture,"Effect");
					if (k == 0) {
						const int f = core::insertWalk().order[clampi(static_cast<int>(std::lround(e.v)),0,core::IFX_COUNT-1)];
						if (x[0] == f) break;
						if (!x[0]) x[1] = .5f;
						x[0] = f;
						removeDuplicate(v,f);
						if (st.vx[v].bank[WET] == 0.f) st.vx[v].bank[WET] = 1.f;
						for (int a = 0; a < 8; ++a) x[2+a] = core::insertSpec(f).p[a].def;
					}
					else x[k] = core::InsertState::clampSetting(e.v,k == 1 ? 0 : core::insertSpec(clampi(static_cast<int>(x[0]),0,core::IFX_COUNT-1)).p[k-2].steps);
					break;
				}
				if (ref == kEditAutoStore) {  // (2026-11-05)
					setAutoStore(std::isfinite(e.v) && e.v > 0.5f);
					break;
				}
				if (ref >= kEditSource && ref < kEditRefs) {  // (ULTIME) a source, the insert's MIX
					keepGesture(e.gesture, ref == kEditInsDose ? "MIX" : "source");
					setId(ref == kEditInsDose ? kVirtId + VI_INSDOSE : kVirtId + VI_SOURCE0 + ref - kEditSource, std::isfinite(e.v) ? e.v : 0.f);
					break;
				}
				if (ref >= kEditFin && ref < kEditRefs) {  // (FINAL)
					int f = ref >= kEditWritten ? FS_WRITTEN : ref - kEditFin;
					keepGesture(e.gesture, kFinNames[f]);
					finSet(f, std::isfinite(e.v) ? e.v : 0.f, ref >= kEditWritten ? ref - kEditWritten : -1);
					break;
				}
				if (ref >= kEditSendA && ref < kEditDuck + 4) {  // (2026-11-05) SEND A / B, the Duck's detail
					keepGesture(e.gesture, "a send / the duck");
					*coreFxRef(ref) = clampf(std::isfinite(e.v) ? e.v : 0.f, 0.f, 1.f);
					break;
				}
				if (ref >= kEditSendC && ref < kEditSendsEnd) {  // (lot14)
					keepGesture(e.gesture, "a send / the duck");
					(ref < kEditSendC + kVoices ? coreFx.sendC : coreFx.sendD)[(ref - kEditSendC) % kVoices] = clampf(std::isfinite(e.v) ? e.v : 0.f, 0.f, 1.f);
					break;
				}
				if (ref >= kEditGen && ref < kEditMore) {
					const float x = std::isfinite(e.v) ? e.v : 0.f;
					keepGesture(e.gesture, ref < kEditLfo ? kGenEncNames[ref - kEditGen] : "route LFO");
					if (ref < kEditLfo)
						genWrite(ref - kEditGen, x);
					else if (ref - kEditLfo == core::ModLfo::K_RATE)
						routeLfo.rate = clampi(static_cast<int>(std::lround(x)), 0, core::ModLfo::kRates - 1);
					else if (ref - kEditLfo == core::ModLfo::K_SHAPE)
						routeLfo.shape = clampi(static_cast<int>(std::lround(x)), 0, core::ModLfo::kShapes - 1);
					else
						routeLfo.sync = x > 0.5f;
					break;
				}
				if (isShapeRef(ref)) {  // (29/12)
					const int i = (ref - kEditShape) % core::shape::SH_COUNT;
					keepGesture(e.gesture, core::shape::kDefs[i].name);
					shapeSet((ref - kEditShape) / core::shape::SH_COUNT, i, e.v);
					break;
				}
				if (ref == kEditChainNext || ref == kEditChainTimes) {  // (2026-11-04)
					chainSet(ref == kEditChainNext ? 0 : 1, static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)), e.gesture);
					break;
				}
				if (ref >= kEditStepMod && ref < kEditStepMod + kVoices) {
					int v = ref - kEditStepMod;
					keepGesture(e.gesture, "MOD of a stage");
					Stage& x = st.seq[v].st[stepModStage()];
					x.mod = static_cast<int8_t>(clampi(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)), -64, 63));
					toStepsOf(v);
					break;
				}
				if (ref < 0 || (ref >= kModAmtId && !isSpxId(ref) && !isVirtId(ref) && !isVxId(ref)))  // (ULTIME) the source, the insert's MIX; (lot14) a voice's own
					break;
				const ParamDef& d = refDef(ref);
				keepGesture(e.gesture, d.name);
				const float value = std::isfinite(e.v) ? e.v : d.def;
				// Follow the same source overrides as the hardware encoders.
				if (ref < kGlobalBase) {
					const int v = ref / VP_COUNT, p = ref % VP_COUNT;
					const int fx = lyraFxOf(p);
					if (st.src[v] == OS_LYRA && fx >= 0) {
						st.vx[v].lyra[fx] = value <= 0.f ? -1.f : clampf(value, 0.f, 1.f);
						dirty = true;
						break;
					}
					if (st.src[v] == OS_EXT && p == V_RATIO)
						ref = vxId(v, VX_OWN0);
					else
						ref = heardId(ref);
				}
				setId(ref, value);
				dirty = true;  // the module writes the params back (RATE, the charter's too)
				break;
			}
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: {
				int s = e.b, ref = e.a;
				if (core::isEditInsLock(ref)) {
					insertStageAsk(e);
					break;
				}
				// (ULTIME) The source and SEND A / B of a voice lock too (LockExtra).
				int xv = -1, xp = -1;
				if (ref >= kEditSendC && ref < kEditSendsEnd) {  // (lot14)
					guide.say("%s: no lock here", ref < kEditSendC + kVoices ? "SEND C" : "SEND D");
					break;
				}
				if (ref >= kEditGen && ref < kEditMore) {
					guide.say("the same on every step");
					break;
				}
				if (ref >= kEditSource && ref < kEditSource + kVoices) {
					xv = ref - kEditSource;
					xp = vxLockId(VX_BANK);
				}
				else if (ref >= kEditSendA && ref < kEditSendA + kVoices) {
					xv = ref - kEditSendA;
					xp = VP_COUNT + LX_SENDA;
				}
				else if (ref >= kEditSendB && ref < kEditSendB + kVoices) {
					xv = ref - kEditSendB;
					xp = VP_COUNT + LX_SENDB;
				}
				else if (isVxId(ref)) {  // (lot14)
					xv = vxVoiceOf(ref);
					xp = vxLockId(vxOf(ref));
				}
				if (xv < 0 && (s < 0 || s >= kStagesMax || ref < 0 || ref >= kParamCount))
					break;
				if (s < 0 || s >= kStagesMax)
					break;
				if (xv < 0 && ref >= kGlobalBase) {
					guide.say("%s: no lock here", refDef(ref).name);
					break;
				}
				int v = xv >= 0 ? xv : ref / VP_COUNT, p = xv >= 0 ? xp : ref % VP_COUNT;
				Stage& x = st.seq[v].st[s];
				if (e.op == core::EA_UNLOCK) {
					if ((lockByIndex(p) ? x.sourceLock() : x.lockOf(p)) < 0)
						break;
					keepF("lock off stage %d", s + 1);
					x.removeLock(p);
					guide.say("STAGE %d: %s unlocked", s + 1, lockDef(p).name);
					break;
				}
				const ParamDef& d = lockDef(p);
				keepGesture(e.gesture, "lock of a stage");
				float u = clampf(e.v, d.min, d.max);
				if (stepped(d))
					u = std::round(u);
				if (!x.editLock(p, stageStore(v, p, d.max > d.min ? (u - d.min) / (d.max - d.min) : 0.f)))  // (r1, M4)
					guide.say("LOCKS: eight on this stage already");
				toStepsOf(v);
				break;
			}
			case core::EA_INSERT: {
				// `b` = the page of the panel: V INSERT is the insert of voice `element` (one place), any other the machine's.
				const bool own = panelVoiceInsert(e.b);
				core::Insert& ins = own ? vins[clampi(e.element, 0, kVoices - 1)] : this->ins;
				uint8_t was = ins.s.fx;
				core::InsertState next = ins.s;
				if ((own && e.a == -1) || !core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				if (!own && next.fx != ins.s.fx)
					clearAppInsert();
				ins.s = next;
				if (own && e.a == -3) takeLastInsert(clampi(e.element,0,kVoices-1),next.edit ? next.fx2 : next.fx);
				if (ins.s.fx != was) {
					char msg[48];
					ins.sayText(msg, sizeof(msg));
					guide.say("%s", msg);
				}
				break;
			}
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				keepGesture(e.gesture, "MOD amount");
				mod.a.amount[e.a] = clampf(e.v, -1.f, 1.f);
				dirty = true;  // the amounts are Rack params: the module writes them
				break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				int i = clampi(e.b, 0, kClimates - 1);
				switch (e.a) {
					case core::SC_GO: sceneTap(i, false); break;  // (2026-11-05) the rule of the tap
					case core::SC_NOW: sceneTap(i, true); break;
					case core::SC_STORE: store(i); break;
					case core::SC_HOLD: holdScene(i); break;
					case core::SC_CLEAR: clearScene(i); break;
					case core::SC_COPY: copyScene(i); break;
					case core::SC_CHAIN: {  // (2026-11-04) a set (the menu may be older than the chain)
						int to = e.element < 0 || e.element >= kClimates ? -1 : e.element;
						if (to < 0 || chain.next(i) != to)
							chainScenes(i, to);
						break;
					}
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			default: break;
		}
	}
	/// A button of the panel's editor (PanelAction): what the Push button does,
	/// on the voice `arg` the panel shows.
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the catch, CHORD FOLLOW, the voices GEN keeps
	/// and the ones frozen, what MUTATE changes.
	enum MoreSet { MS_CHORDS, MS_MUTATE, MS_KEEP = 10 };
	void appMore(appcore::MoreList& o) const {
		o.kinds(appcore::kMoreAct + MS_MUTATE, gen::MK_COUNT, gen::kKindNames);
		o.list("CHORDS", "Follow Chords", MS_CHORDS, CHF_COUNT, kChordFolNames, CHF_OFF, [this] { return fin.chordFollow; });
		o.flip("CATCHNOW", "Catch And Loop", PA_CATCH);
		o.button("WRITECATCH", "Write It In The Steps", PA_EXPORT);
		o.button("FORGET", "Forget It", PA_FORGET);
		o.flip("FREEZEALL", "Freeze All", PA_PEDAL);
		for (o.element = 0; o.element < kVoices; o.element++) {
			const int v = o.element;
			o.flipOf("FREEZE", "Freeze Its Bar", PA_FREEZE);
			o.toggle(o.of("KEEPVOICE"), "Keep This Voice", MS_KEEP + v, false, [this, v] { return ((ult.keep >> v) & 1u) != 0; });
		}
		o.element = 0;
	}
	void appMoreSet(int k, float v) {
		if (k == MS_MUTATE)
			mutateAll(clampi(static_cast<int>(std::lround(v)), 0, gen::MK_COUNT - 1));
		else if (k == MS_CHORDS) {
			keepGesture(780 + FS_CHORDS, kFinNames[FS_CHORDS]);
			finSet(FS_CHORDS, v);
		}
		else if (k >= MS_KEEP && k < MS_KEEP + kVoices) {
			keep("KEEP");
			const uint8_t bit = static_cast<uint8_t>(1u << (k - MS_KEEP));
			ult.keep = static_cast<uint8_t>(v > 0.5f ? ult.keep | bit : ult.keep & ~bit);
		}
	}
#endif
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		int v = clampi(arg & 15, 0, kVoices - 1);
		switch (a) {
			case PA_NEW: newVoice(v); break;
			case PA_NEW_ALL: newVoice(-1); break;
			case PA_DOUBLE: doubleVoice(v); break;
			case PA_CLEAR_VOICE: clearVoice(v); break;
			case PA_COPY_VOICE: copyVoice(v, clampi(arg >> 4, 0, kVoices - 1)); break;
			case PA_MUTE: muteVoice(v, false); break;
			case PA_SOLO: muteVoice(v, true); break;
			case PA_FREEZE: {
				Run& r = run[v];
				r.latched = !r.latched;
				freeze(v, r.latched || pedalFreeze);
				guide.say(r.latched ? "VOICE %d FROZEN" : "VOICE %d FREE", v + 1);
				break;
			}
			case PA_PEDAL: pedal(!pedalFreeze); break;
			case PA_ACCENT: accent = !accent; break;
			case PA_CATCH:
				if (st.caught)
					release();
				else
					catchNow(catchBars());
				break;
			case PA_EXPORT:
				if (st.caught)
					exportCatch();
				break;
			case PA_FORGET:
				st.caught = false;
				for (Run& r : run)
					r.caught.clear();
				guide.say("CATCH: forgotten");
				break;
			case PA_SOUND: loadSoundInto(v, arg >> 4); break;
			case PA_FACTORY: factoryBack(clampi(arg & 255, 0, kFactoryClimates - 1), (arg >> 8) - 1); break;  // (FINAL) + the minimal three
			case PA_SELECT: select(v); break;
			case PA_USER_SAVE: userSaveAsked = true; break;
			default: break;
		}
	}
	/// What the panel's editor shows: every value by its ref, what the Push
	/// shows (the option "follow the Push"), the state of the buttons, the
	/// locks of the stage the panel edits (of the voice selected: the step
	/// grid's). Nothing allocated.
	void publishEditor() {
		for (int id = 0; id < kParamCount; id++) {
			float shown = st.knob[id];
			if (id < kGlobalBase && id % VP_COUNT <= V_ORDER) {
				const int v = id / VP_COUNT, p = id % VP_COUNT;
				const int fx = lyraFxOf(p);
				if (st.src[v] == OS_LYRA && fx >= 0)
					shown = clampf(st.vx[v].lyra[fx], 0.f, 1.f);
				else if (st.src[v] == OS_EXT && p == V_RATIO)
					shown = vxValue(v, VX_OWN0);
				else {
					const int heard = heardId(id);
					if (heard != id)
						shown = vxValue(v, vxOf(heard));
				}
			}
			editor.show(id, shown);
		}
		editor.show(kRateId, static_cast<float>(rateKnob));
		for (int x = 0; x < E_COUNT; x++)
			editor.show(extId(x), ext[x]);
		for (int x = 0; x < SX_COUNT; x++)
			editor.show(spxId(x), spx[x]);
		for (int v = 0; v < kVoices; v++)
			editor.show(kEditStepMod + v, st.seq[v].st[stepModStage()].mod);
		// (2026-11-04) The chain: PAS 4/4 CHAIN, and the panel's "Chain to...".
		editor.show(kEditChainNext, static_cast<float>(chain.next(climate) + 1));
		editor.show(kEditChainTimes, static_cast<float>(chain.times(climate)));
		editor.show(kEditAutoStore, autoStore ? 1.f : 0.f);  // (2026-11-05)
		for (int f = 0; f < FS_COUNT; f++)  // (FINAL)
			editor.show(kEditFin + f, const_cast<Surface*>(this)->finValue(f));
		for (int v = 0; v < kVoices; v++)
			editor.show(kEditWritten + v, fin.written[v] ? 1.f : 0.f);
		for (int ref = kEditSendA; ref < kEditDuck + 4; ref++)  // (2026-11-05)
			editor.show(ref, *const_cast<Surface*>(this)->coreFxRef(ref));
		for (int v = 0; v < kVoices; v++)  // (ULTIME) the sources, the insert's MIX
			editor.show(kEditSource + v, static_cast<float>(st.src[v]));
		for (int v = 0; v < kVoices; v++) {  // (lot14)
			for (int x = 0; x < VX_COUNT; x++)
				editor.show(vxId(v, x), vxValue(v, x));
			for (int i : kShapeOf)  // (29/12)
				editor.show(core::shape::refOf(kEditShape, v, i), st.vx[v].shape.v[i]);
			for (int j = 0; j < 11; ++j) editor.show(vxId(v,VX_BANK+j),vxValue(v,VX_BANK+j));
			for (int j = 0; j < 60; ++j) {
				const float f = st.vx[v].bank[CHAIN+j];
				editor.show(fxRef(v,j),j%10 ? f : core::insertWalk().at[clampi(static_cast<int>(f),0,core::IFX_COUNT-1)]);
			}
			editor.show(kEditSendC + v, coreFx.sendC[v]);
			editor.show(kEditSendC + kVoices + v, coreFx.sendD[v]);
		}
		for (int i = 0; i < GE_COUNT; i++)
			editor.show(kEditGen + i, genValue(i));
		editor.show(kEditLfo + core::ModLfo::K_RATE, static_cast<float>(routeLfo.rate));
		editor.show(kEditLfo + core::ModLfo::K_SHAPE, static_cast<float>(routeLfo.shape));
		editor.show(kEditLfo + core::ModLfo::K_SYNC, routeLfo.sync ? 1.f : 0.f);
		editor.show(kEditInsDose, ins.s.mix);
		for (int s = 0; s < kClimates; s++)
			editor.showChain(s, chain.next(s));
		editor.pushPage.store(panelFlat(editorPageOf(devPage)), std::memory_order_relaxed);  // (ULTIME) a page of the layouts: its page of kTabs
		editor.pushElement.store(selected, std::memory_order_relaxed);
		int muted = 0, solo = 0, frozen = 0;
		for (int v = 0; v < kVoices; v++) {
			muted |= run[v].muted ? 1 << v : 0;
			solo |= run[v].solo ? 1 << v : 0;
			frozen |= run[v].latched ? 1 << v : 0;
		}
		editor.showAction(PA_MUTE, muted);
		editor.showAction(PA_SOLO, solo);
		editor.showAction(PA_FREEZE, frozen);
		editor.showAction(PA_PEDAL, pedalFreeze);
		editor.showAction(PA_ACCENT, accent);
		editor.showAction(PA_CATCH, st.caught);
		editor.showAction(PA_SELECT, selected);
		editor.showAction(PA_FACTORY, climate);
		for (int pass = 0; pass < 2; pass++) {  // (28/12) then the locks the voice sounds with now
			const Run& on = run[selected];
			int s = editor.lockPass(pass, on.heardOn && clockRuns() ? 0 : -1), lv = selected;
#ifdef PUSHRACK_APP
			const int shownAs = s;
			if (!pass && s >= kAppKey)  // a stage of the page
				lv = clampi(s / kAppKey - 1, 0, kVoices - 1), s %= kAppKey;
#else
			const int& shownAs = s;
#endif
			if (s < 0 || s >= kStagesMax) {
				editor.showLocksEnd(-1, 0);
				continue;
			}
			const Stage& x = pass ? on.heard : st.seq[lv].st[s];
			int n = 0;
			for (int k = 0; k < kStageLocks; k++) {
				const int at = k;
				if (pass && ((on.heardOff >> k) & 1u))
					continue;
				int p = x.lockId[k];
				if (p == VP_COUNT + LX_SOURCE) {
					if (x.sourceLock() != k) continue;
					p = vxLockId(VX_BANK);
				}
				if (isInsLock(p)) {  // (28/12) the insert's
					const int k = p - kLockInsBase, slot = k == LI_MIX ? -2 : k - LI_SET0;
					const int steps = slot >= 0 ? core::insertSpec(ins.s.fx).p[slot].steps : 0;
					const float u = stagePlay(lv, p, x.lockVal[at]);
					editor.showLock(n++, core::editInsLock(0, false, slot), steps > 1 ? std::round(u * static_cast<float>(steps - 1)) : u, core::unpackStep(x.lockVal[at]));
					continue;
				}
				if (p < 0 || (p >= kLockIds && !isVxLock(p)))
					continue;
				const ParamDef& d = lockDef(p);
				// (ULTIME) the locks beyond the table under the refs of their cells
				int ref = isVxLock(p) ? vxId(lv, lockX(p)) : p < VP_COUNT ? vp(lv, p) : p == VP_COUNT + LX_SOURCE ? kEditSource + lv
				                                          : (p == VP_COUNT + LX_SENDA ? kEditSendA : kEditSendB) + lv;
				editor.showLock(n++, ref, d.min + (d.max - d.min) * stagePlay(lv, p, x.lockVal[k]), core::unpackStep(x.lockVal[k]));
			}
			editor.showLocksEnd(shownAs, n);
		}
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}
	/// The stage a click writes: the pen's note.
	Stage penStage(int vel, int dur) const {
		Stage n;
		n.degree = static_cast<int8_t>(clampi(pen, -24, 36));
		n.vel = static_cast<uint8_t>(clampi(vel, 1, 127));
		n.dur = static_cast<uint8_t>(clampi(dur, 1, 16));
		return n;
	}
	/// One edit: what the same gesture does on the Push, with its entry of Undo.
	/// The stages edited are those of voice `e.voice`, selected first (the panel
	/// shows the voice selected, as the Push's Clip does).
	void panelEdit(const PanelEdit& e) {
		int v = clampi(e.voice, 0, kVoices - 1);
		switch (e.op) {
			case PO_SELECT: select(v); return;
			case PO_UNDO: undoPress(e.a != 0); return;
			case PO_MUTE: muteVoice(v, false); return;  // (fix4) the Push's: on the bar as Track's pads
			case PO_SOLO: muteVoice(v, true); return;
			case PO_BRAIN: setBrain(v, clampi(e.a, 0, B_COUNT - 1)); return;
			case PO_REROLL:
				if (!e.shift && v != selected)
					select(v);
				newPress(e.shift);
				return;
			case PO_CLEAR_VOICE: clearVoice(v); return;
			case PO_COPY_VOICE: copyVoice(selected, v); return;
			case PO_CATCH_VOICE: catchVoice(v); return;
			case PO_EXPORT: exportCatch(); return;
			default: break;
		}
		if (v != selected)
			select(v);
		bool was = shift;
		shift = e.shift;
		switch (e.op) {
			case PO_TOOL: stepRow(clampi(e.a, 0, push::kRowButtons - 1)); break;
			case PO_DOUBLE: doublePress(); break;
			case PO_PEN:
			case PO_HEAR: {
				if (e.op == PO_PEN)
					pen = clampi(pen + e.a * (shift ? scaleSize() : 1), -24, 36);
				char nn[8];
				degreeName(selected, pen, nn, sizeof(nn));
				guide.say("PEN: %s (a click writes it)", nn);
				audition(pen, 100);
				break;
			}
			default: stageEdit(e); break;
		}
		shift = was;
	}
	/// A stage edited from the panel (PanelOp PO_TAP ... PO_LOCK_OFF).
	void stageEdit(const PanelEdit& e) {
		int s = e.stage;
		if (s < 0 || s >= kStagesMax)
			return;
		Sequence& q = seqSel();
		Stage& x = q.st[s];
		bool note = x.on && !x.tie;
		// Holding an empty stage on the Push writes it first: an attribute given
		// to a rest (or a tie) makes it the pen's note.
		auto ensureNote = [&]() {
			if (!x.on || x.tie)
				x = penStage(100, x.dur);
		};
		int to = s;  // where the cursor goes
		switch (e.op) {
			case PO_TAP:
				if (!note) {
					keepF("stage %d written", s + 1);
					x = penStage(100, x.dur);
				}
				else {
					keepF("stage %d erased", s + 1);
					x.on = false;
					x.tie = false;
				}
				break;
			case PO_SOFT:
				keepF("velocity of stage %d", s + 1);
				if (!note)
					x = penStage(kSoftVelocity, 1);
				else
					x.vel = static_cast<uint8_t>(x.vel == kSoftVelocity ? 100 : kSoftVelocity);
				guide.say("STAGE %d VEL %d", s + 1, x.vel);
				break;
			case PO_LAST:
				keepF("length %d", s + 1);
				set(vp(selected, V_SLEN), static_cast<float>(s + 1));
				guide.say("LAST STAGE: %d", s + 1);
				break;
			case PO_DEGREE:
			case PO_OCTAVE:
				// The wheel: one entry a gesture (a second without a turn ends it).
				keepGesture(700 + s, "note of a stage");
				if (!note)
					x = penStage(100, x.dur);
				else
					x.degree = static_cast<int8_t>(clampi(x.degree + e.a * (e.op == PO_OCTAVE ? scaleSize() : 1), -24, 36));
				pen = x.degree;
				if (!ctx.running)
					audition(x.degree, x.vel);
				break;
			case PO_NOTE:
				keepF("note of stage %d", s + 1);
				ensureNote();
				x.degree = static_cast<int8_t>(clampi(e.a, -24, 36));
				pen = x.degree;
				if (!ctx.running)
					audition(x.degree, x.vel);
				break;
			case PO_VEL:
			case PO_ACCENT:
			case PO_PROB:
			case PO_RATCH:
			case PO_LENGTH:
			case PO_SLIDE:
				if (e.b != 2)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
					keepGesture(30000 + s * 128 + e.op, "settings of a stage");  // (28/12) a bar dragged: one entry
				ensureNote();
				if (e.op == PO_VEL)
					x.vel = static_cast<uint8_t>(clampi(e.a, 1, 127));
				else if (e.op == PO_ACCENT)
					x.vel = static_cast<uint8_t>(x.vel >= 120 ? 100 : 127);
				else if (e.op == PO_PROB)
					x.prob = static_cast<uint8_t>(clampi(e.a, 0, 100));
				else if (e.op == PO_RATCH)
					x.ratchet = static_cast<uint8_t>(clampi(e.a, 1, 4));
				else if (e.op == PO_LENGTH)
					x.dur = static_cast<uint8_t>(clampi(e.a, 1, 16));
				else
					x.strike = !x.strike;
				guide.say("STAGE %d v%d p%d%% x%d %du%.6s", s + 1, x.vel, x.prob, x.ratchet, x.dur, x.strike ? "" : " SLIDE");
				break;
			case PO_TIE: {
				keepF("stage %d to a tie", s + 1);
				const Stage& before = q.st[clampi(s - 1, 0, kStagesMax - 1)];
				Stage n;
				n.degree = before.degree;
				n.vel = before.vel;
				n.strike = false;
				n.tie = true;
				x = n;
				guide.say("STAGE %d: tie", s + 1);
				break;
			}
			case PO_REST:
				keepF("stage %d to a rest", s + 1);
				x = Stage();
				x.on = false;
				guide.say("STAGE %d: rest", s + 1);
				break;
			case PO_CLEAR:
				keepF("stage %d cleared", s + 1);
				x = Stage();
				x.on = false;
				break;
			case PO_TIE_TO: {
				int t = clampi(e.a, 0, kStagesMax - 1);
				if (t <= s)
					return;
				keepF("tie to stage %d", t + 1);
				ensureNote();
				for (int k = s + 1; k <= t; k++) {
					Stage n;
					n.degree = x.degree;
					n.vel = x.vel;
					n.strike = false;
					n.tie = true;
					q.st[k] = n;
				}
				guide.say("STAGE %d TIED TO %d", s + 1, t + 1);
				break;
			}
			case PO_COPY: {
				int t = clampi(e.a, 0, kStagesMax - 1);
				if (t == s)
					return;
				keepF("stage %d copied", s + 1);
				q.st[t] = x;
				guide.say("STAGE %d COPIED TO %d", s + 1, t + 1);
				to = t;
				break;
			}
			case PO_MOD:
				keepF("MOD of stage %d", s + 1);
				x.mod = static_cast<int8_t>(clampi(e.a, -64, 63));
				break;
			case PO_LOCK: {
				int p = e.a;
				if (p < 0 || p >= VP_COUNT)
					return;
				keepF("lock of stage %d", s + 1);
				ensureNote();
				if (!x.setLock(p, stageStore(selected, p, clampf(e.b / 1000.f, 0.f, 1.f))))
					guide.say("LOCKS: eight on this stage already");
				else
					guide.say("STAGE %d: %s locked", s + 1, kVoiceParams[p].name);
				break;
			}
			case PO_LOCK_OFF:
				if (e.a < 0) {
					if (!x.hasLocks())
						return;
					keepF("locks off stage %d", s + 1);
					x.clearLocks();
				}
				else {
					if ((lockByIndex(e.a) ? x.sourceLock() : x.lockOf(e.a)) < 0)
						return;
					keepF("lock off stage %d", s + 1);
					if (pseudoLock(e.a)) {  // (lot 1512, verrous) RATCH / VEL: the stage's own again
						const int l = x.lockOf(e.a);
						if (e.a == kLockRatch)
							x.ratchet = static_cast<uint8_t>(clampi(x.lockVal[l], 1, 4));
						else
							x.vel = static_cast<uint8_t>(clampi(x.lockVal[l], 1, 127));
					}
					x.removeLock(e.a);
				}
				guide.say("STAGE %d: unlocked", s + 1);
				break;
			default: return;
		}
		cursor = to;
		toSteps();
	}

	// --- (r2, jeu.md J5) the mutes and solos of the voices on the bar ---------------------------
	/// A mute (or solo) of voice `v` turned over. With r2.muteBar (a new ROSEE;
	/// " Z" absent = at once, as before) while ROSEE plays and the clock runs,
	/// it waits for the next bar, as FORET's and Core's (the same gesture again
	/// takes it back).
	livecore::PendingMix mutesAsked;
	bool mutesWait() const { return mutesAsked.any(); }
	void muteVoice(int v, bool isSolo) {
		v = clampi(v, 0, kVoices - 1);
		bool now = isSolo ? run[v].solo : run[v].muted;
		if (r2.muteBar && clockRuns() && !resting) {
			bool waits = mutesAsked.ask(v, isSolo, !now);
			if (isSolo)
				guide.say("VOICE %d %s", v + 1, !waits ? "solo taken back" : now ? "solo off on the bar" : "SOLO on the bar");
			else
				guide.say("VOICE %d %s", v + 1, !waits ? "mute taken back" : now ? "plays on the bar" : "MUTED on the bar");
			return;
		}
#ifdef PUSHRACK_APP
		keep(isSolo ? (now ? "solo off" : "solo") : now ? "unmute" : "mute");
#endif
		(isSolo ? mutesAsked.solo[v] : mutesAsked.mute[v]) = -1;
		if (isSolo) {
			run[v].solo = !run[v].solo;
			guide.say("VOICE %d SOLO %s", v + 1, run[v].solo ? "on" : "off");
		}
		else {
			run[v].muted = !run[v].muted;
			guide.say("VOICE %d %s", v + 1, run[v].muted ? "MUTED" : "on");
		}
	}
	void landMutes() {
#ifdef PUSHRACK_APP
		if (mutesAsked.any())
			keep("mutes on the bar");
#endif
		mutesAsked.land([this](int i, bool isSolo, bool value) {
			if (i < 0 || i >= kVoices)
				return;
			if (isSolo)
				run[i].solo = value;
			else
				run[i].muted = value;
		});
	}

	// --- Track: the console of the eight voices ------------------------------------------------
	/// Rows: 1 (the bottom) mute, 2 solo, 3 to 8 the level as a fader (row 3 =
	/// a sixth... row 8 = full; the lowest lit again = silent).
	void trackPad(int row, int col) {
		// (corrjeu, 24/12) A button held is no level: Mute / Solo = that voice.
		if (row >= 2 && (muteHeld || soloHeld))
			row = muteHeld ? 0 : 1;
		else if (row >= 2 && (deleteHeld || duplicateHeld)) {
			guide.say("TRACK: level kept (%s held)", deleteHeld ? "Delete" : "Duplicate");
			return;
		}
		if (row == 0)
			muteVoice(col, false);
		else if (row == 1)
			muteVoice(col, true);
		else {
			float lv = (row - 1) / 6.f;
			if (row == 2 && std::fabs(vk(col)[V_LEVEL] - lv) < 1e-4f)
				lv = 0.f;
			keepF("level of voice %d", col + 1);
			set(vp(col, V_LEVEL), lv);
		}
	}
	/// The "+" CLIMAT pads: row 8 the eight climates, rows 7-6 the nine sounds
	/// of the voice, row 5 its brain (four pads), rows 4-1 a keyboard to hear.
	void climatPad(int row, int col, int vel) {
		if (row == 7)
			askClimate(session::buttonPattern(col));  // the rack's page shown, as the scene buttons
		else if (row == 6 || (row == 5 && col == 0))
			loadSoundInto(selected, row == 6 ? col : 8);
		else if (row == 4 && col < B_COUNT)
			setBrain(selected, col);
		else if (row == 4 && col == 6)  // (ULTIME) ? SON
			diceSound(selected);
		else if (row == 4 && col == 7)  // (ULTIME) ? CLIMAT
			genPress(gen::GT_ALL);
		else if (row < 4)
			audition(keyDegree(row, col), vel);
	}

	/// The Rack id an encoder turns on the page shown, -1 = none (a lock, a
	/// stage, a note: automation follows this).
	int encoderParam(int e) const {
		if (e < 0 || e >= push::kEncoders)
			return -1;
		if (devPage == DP_CVIN)
			return e >= core::kModIns ? kModAmtId + e - core::kModIns : -1;  // the amounts, Rack params
		if (insPage() && !vinsPage()) {  // (ultime v2_b) a main setting of the effect chosen: a MOD target, LIVE (no lane, no lock)
			int slot = core::insertSlotOf(ins.s, devPage == DP_INSERT2 ? 1 : 0, e);
			int n = slot >= 0 ? core::insertModPlace(ins.s.fx, slot) : -1;
			return n >= 0 && !(page == PAGE_CLIP && stepHeld >= 0) ? kInsRef + n : -1;
		}
		if (devPage > DP_NONE) {
			const int slot = pageSlot(e);
			// (corrmod) an own setting the voice's source does not have (a blank column): nothing there
			if (slot >= kVxSlot + VX_OWN0 && slot <= kVxSlot + VX_OWN3 && !vxName(selected, slot - kVxSlot)[0])
				return -1;
			return page == PAGE_CLIP && stepHeld >= 0 ? -1 : slotId(slot);
		}
		if (page == PAGE_CLIP)
			return -1;
		if (page == PAGE_TRACK)
			return vp(e, shift ? V_PAN : V_LEVEL);
		if (shift)
			return vp(e, consoleParam);
		return liveParam(e);
	}

	// --- the LIVE page (core/Live.hpp): the eight encoders of Note ----------------------------
	core::Live liveSet;
	bool livePage() const { return page == PAGE_NOTE && devPage == DP_NONE; }
	/// The Rack id LIVE encoder `i` turns: the one it was given ("*" = the
	/// voice selected), or its own (the control `i` of the voice selected).
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		if (!m && i < 8 && mainRow(selected) >= RECEIVED) return vxId(selected,VX_BANK+2+i);
		// (réanalyse 3) Timbre is the 259's wavefolder: on a voice without
		// oscillator (a drop, Morning dew's voice 1) it did nothing at all (100 %
		// of its travel dead, tools/reana_melodie_rosee.cpp curves). There the
		// encoder turns what colours that voice: its body's tone, else its drop's
		// size, else its noise's colour (the display names it).
		if (!m && i == 2 && vk(selected)[V_OSC] <= 0.f && vk(selected)[V_NOISE] + vk(selected)[V_DROP] + vk(selected)[V_BODY] > 0.f)
			return vp(selected, vk(selected)[V_BODY] > 0.f ? V_BTONE : vk(selected)[V_DROP] > 0.f ? V_DSIZE : V_NTONE);
		return m ? modRef(m->ref) : i < core::kLiveSlots ? vp(selected, kNoteParams[i]) : -1;  // page 2: nothing of its own
	}
	/// Push Core's console: LIVE encoder `i`, as Note turns it.
	void liveEncoder(int i, int delta, bool fine) {
		if (i >= 0 && i < 8 && mainRow(selected) >= RECEIVED && !liveSet.assigned(i)) {
			keepGesture(1300+i,"Atelier macro");
			float& a = st.vx[selected].bank[MAC+i];
			a = clampf(a + delta*(fine ? .002f : .02f),0.f,1.f);
			return;
		}
		int id = liveParam(i);
		if (id < 0)
			return;
		keepGesture(1000 + id, shownDef(id).name);
		nudge(id, delta, fine);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		if (i >= 0 && i < 8 && mainRow(selected) >= RECEIVED && !liveSet.assigned(i)) {
			std::snprintf(name,ns,"Sound M%d",i+1);
			std::snprintf(value,vs,"%.0f%%",100.*st.vx[selected].bank[MAC+i]);
			return liveSet.target(i);
		}
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else
			std::snprintf(name, ns, "%s", id >= 0 ? paramDef(id).name : core::Live::page2(i) ? "--" : "");
		char v[16] = "";
		if (id >= 0)
			cellText(id, v);
		std::snprintf(value, vs, "%s", v);
		return liveSet.target(i);
	}
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage());
		if (!down || !livePage() || !deleteHeld)
			return;
		char msg[48];
		if (liveSet.assigned(i)) {
			keep("LIVE back");
			liveSet.reset(i);
		}
		liveSet.assignedText(i, modTable(), paramDef(vp(selected, kNoteParams[i])).name, msg, sizeof(msg));
		guide.say("%s", msg);
	}
	void liveDevice(int q) {
		char msg[48];
		if (q == 0xFF && livePage() && liveSet.touched) {
			int s = liveSet.arm();
			if (liveSet.learning >= 0)
				liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			guide.say("%s", msg);
		}
		else if (q == DP_NONE && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			guide.say("%s", msg);
		}
	}
	/// Learning: the control of a tab (its Rack id) takes the place.
	bool liveLearn(int id) {
		if (id < 0 || !liveSet.learnWants(modTable(), id))
			return false;
		char msg[48];
		keep("LIVE");
		liveSet.learnTurn(modTable(), id);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keep("LIVE");
		liveSet.applyAsk(s, index, modTable());
		char msg[48];
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? paramDef(vp(selected, kNoteParams[s])).name : "", msg, sizeof(msg));
		guide.say("%s", msg);
	}

	void onEvent(const push::PushEvent& e, const Ctx& c) {
		using T = push::PushEvent::Type;
		ctx = c;
		shift = c.shift;
		guide.onEvent(e, c.shift);
		// (2026-11-04) STEP REC: Delete alone = a rest, Duplicate alone = a tie.
		int tap = recTaps.onEvent(e);
		if (tap >= 0 && stepRecording())
			stepRow(tap);
		switch (e.type) {
			case T::PadDown: {
				if (places.mine(e)) {
					noteStruck(e.note, accent ? 1.f : e.value / 127.f);
					break;
				}
				int v = e.col;
				if (newPad(e.row, e.col))  // (ULTIME) Shift + New held + row 1 / 2
					break;
				if (devPage == DPX_GEN && e.row == 7) {  // (ULTIME) PAS GEN row 8: KEEP
					keep("KEEP");
					ult.keep = static_cast<uint8_t>(ult.keep ^ (1u << e.col));
					guide.say("V%d %s", e.col + 1, (ult.keep >> e.col) & 1u ? "KEPT: GEN leaves it" : "free: GEN writes it");
					break;
				}
				if (cvPage() && e.row == core::kModPadRow) {
					modPadDown(e.col);
					break;
				}
				if (devPage == DP_CLIMAT) {
					climatPad(e.row, e.col, e.value);
					break;
				}
				if (page == PAGE_CLIP) {
					stepPadDown(e.row, e.col, e.value);
					break;
				}
				if (page == PAGE_TRACK) {
					trackPad(e.row, e.col);
					break;
				}
				Run& r = run[v];
				if (c.shift) {
					// Shift + pad: the voice frozen on its last bar, until Shift + pad again.
					r.latched = !r.latched;
					freeze(v, r.latched || pedalFreeze);
					guide.say(r.latched ? "VOICE %d FROZEN (Shift+pad = free)" : "VOICE %d FREE", v + 1);
					break;
				}
				if (!((r.padRows >> e.row) & 1u))
					r.held++;
				r.padRows = static_cast<uint8_t>(r.padRows | (1u << e.row));
				r.heldRow = e.row;
				r.pressure = 0.f;
				tapStrike(v, e.row, accent ? 1.f : e.value / 127.f);
				if (brainOf(v) == B_FIREFLY)
					r.fly.startle(clampf(vk(v)[V_FSTARTLE], 0.f, 1.f), r.rng);
				break;
			}
			case T::PadUp: {
				if (places.mine(e))
					break;  // a strike: nothing to let go
				Run& r = run[e.col];
				if ((r.padRows >> e.row) & 1u) {  // (uifin) held in Note: let go, whatever page is up now
					r.padRows = static_cast<uint8_t>(r.padRows & ~(1u << e.row));
					if (r.held > 0 && --r.held == 0) {
						r.pressure = 0.f;
						r.heldRow = -1;
					}
					break;
				}
				if (devPage == DP_CLIMAT || (cvPage() && e.row == core::kModPadRow))
					break;
				if ((newHeld && newShift && e.row <= 1) || (devPage == DPX_GEN && e.row == 7))  // (ULTIME)
					break;
				if (page == PAGE_CLIP)
					stepPadUp(e.row, e.col);
				break;
			}
			case T::PadPressure:
				if (page == PAGE_NOTE && devPage != DP_CLIMAT && run[e.col].held > 0)
					run[e.col].pressure = e.value / 127.f;
				break;
			case T::ChannelPressure:
				// Channel pressure (the mode the Push is in): the columns touched.
				if (page == PAGE_NOTE)
					for (Run& r : run)
						if (r.held > 0)
							r.pressure = e.value / 127.f;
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
				// A LEARN pad tapped (CV IN / CV OUT): the first control turned, in
				// any tab, is the target (its value does not move).
				if (modLearnTurn(i))
					break;
				// A finger on a LIVE encoder + Device: the control turned takes its place.
				if (liveSet.learning >= 0 && devPage > DP_NONE && !cvPage() && liveLearn(encoderParam(i)))
					break;
				if (devPage > DP_NONE) {
					deviceTurn(i, e.delta);
					break;
				}
				if (page == PAGE_CLIP) {
					if (stepHeld >= 0)
						attrTurn(i, e.delta);
					else
						noteTurn(i, e.delta);
					break;
				}
				if (page == PAGE_NOTE && devPage == DP_NONE && !shift && mainRow(selected) >= RECEIVED) {
					liveEncoder(i,e.delta,false);
					break;
				}
				int id = encoderParam(i);
				if (id >= 0) {
					keepGesture(1000 + id, shownDef(id).name);
					nudge(id, e.delta);
				}
				if (page == PAGE_NOTE && !shift && !liveSet.assigned(i))
					consoleParam = kNoteParams[i];
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				liveTouch(i, e.down && !shift);
				uint16_t bit = static_cast<uint16_t>(1u << i);
				touched = e.down ? (touched | bit) : (touched & static_cast<uint16_t>(~bit));
				if (e.down) {
					if (page == PAGE_NOTE && devPage == DP_NONE && !shift && !liveSet.assigned(i))
						consoleParam = kNoteParams[i];
					int id = page == PAGE_NOTE && devPage == DP_NONE ? encoderParam(i) : -1;
					touchParam = id >= 0 && id < kGlobalBase ? id % VP_COUNT : -1;
					touchLinger = 0.f;
				}
				else {
					// The hand leaves the encoder: its next turn is another entry of Undo.
					undo.endGesture(-1);
					if (touched == 0)
						touchLinger = 0.5f;
				}
				break;
			}
			case T::LowerButton: {
				if (!e.down) {
					if (voiceHeld == e.index)
						voiceHeld = -1;  // (2026-11-05)
					break;
				}
				int v = e.index;
				// (2026-11-04) Clip too, a stage held or not: the tabs. LEN = PAS 1
				// and Fixed Length + stage, PROB / RATCH = the encoders of a stage
				// held, REST = Delete + stage, TIE = a stage held + a stage further,
				// OCT = the Octave buttons; STEP REC: Delete alone = a rest,
				// Duplicate alone = a tie.
				if (devPage > DP_NONE || page == PAGE_CLIP) {
					tabPress(v);
					guide.flash = core::Guide::Flash::None;  // the tabs say it, unhidden
					break;
				}
				// (fix4) The mutes of the row as Track's pads: said, and on the bar
				// with r2.muteBar (they were at once and silent, Track's on the bar).
				if (c.shift || muteHeld)
					muteVoice(v, false);
				else if (soloHeld)
					muteVoice(v, true);
				else if (deleteHeld)
					clearVoice(v);
				else if (duplicateHeld)
					copyVoice(selected, v);
				else {
					select(v);
					voiceHeld = v;  // (2026-11-05) held + scene 1-4 = its brain
				}
				break;
			}
			case T::SceneButton: {
				// (patterns32) Button b = climate b of the rack's page shown (B3
				// on page B); the brains, the roll rates, the catch: the button.
				const int b = e.index & 7;
				int i = session::buttonPattern(b);
				if (!e.down)
					for (int j = 0; j < kClimates; j++)
						if (sceneHeld[j] >= 0.f && session::rowOfScene(j) == b)
							i = j;  // the climate it was pressed on (the page may have moved)
				if (!e.down) {
					if (sceneHeld[i] >= 0.f && !sceneUsed[i])
						sceneTap(i, false);  // (2026-11-05) the scene that plays: nothing (the display says it)
					sceneHeld[i] = -1.f;
					break;
				}
				// (2026-11-05) A voice button held + scene 1-4: its brain (Steps,
				// Uncertainty, Rain, Fireflies); 5-8 do nothing then.
				if (voiceHeld >= 0 && devPage == DP_NONE && page != PAGE_CLIP) {
					if (b < B_COUNT)
						setBrain(voiceHeld, b);
					else
						guide.say("VOICE %d: scenes 1-6 = its brain", voiceHeld + 1);
					break;
				}
				if (repeatHeld) {
					rollRate = b;
					guide.say("ROLL: %s", core::kRepeatRateNames[b]);
				}
				else if (recordHeld) {
					recordUsed = true;
					catchNow(kCatchBars[b]);
				}
				else if (guide.select)
					reloadScene(i, c.shift);  // (2026-11-05) Select + scene: as stored by hand
				else if (deleteHeld)
					clearScene(i);
				else if (duplicateHeld)
					copyScene(i);
				else if (chainHeld(i))  // (lot 0812, A9) before Shift: held + Shift + another = the "?" chain (Instrument)
					break;
				else if (c.shift)
					sceneTap(i, true);  // (2026-11-05) the one that plays: from its start
				else {
					sceneHeld[i] = 0.f;
					sceneUsed[i] = false;
					sceneTurned[i] = false;
				}
				break;
			}
			case T::StripTouch:
				stripTouched = e.down;
				break;
			case T::Strip:
				if (stripTouched && std::fabs(e.strip - stripRest) > 1e-4f) {
					set(gp(G_WEATHER), e.strip);
					guide.say("ENERGY %s %d%%  %s", weatherWord(e.strip), static_cast<int>(e.strip * 100.f + 0.5f), slot[climate].name);
				}
				break;
			case T::Button:
				button(e.button, e.down, c.shift);
				break;
			default:
				break;
		}
	}

	void button(push::Button b, bool down, bool sh) {
		using B = push::Button;
		// (v2 styles melo) Shift + New held + Left / Right: the page of styles (core/StylePages.hpp).
		if ((b == B::Left || b == B::Right) && newHeld && newShift) {
			if (down) {
				newUsed = true;
				stylePager.turn(b == B::Right ? 1 : -1, gen::ST_COUNT);
				char m[40];
				stylePager.say(m, sizeof(m), gen::ST_COUNT, [](int s) { return gen::kStyleNames[s]; });
				guide.say("%s", m);
			}
			return;
		}
		switch (b) {
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate:
				duplicateHeld = down;
				dupSource = -1;
				break;
			case B::FixedLength: fixedHeld = down; break;
			case B::Mute: muteHeld = down; break;
			case B::Solo: soloHeld = down; break;
			case B::Repeat: repeatHeld = down; break;
			case B::Record:
				if (down) {
					recordHeld = true;
					recordUsed = false;
					if (deleteHeld) {
						recordUsed = true;
						st.caught = false;
						for (Run& r : run)
							r.caught.clear();
						guide.say("CATCH: forgotten");
					}
				}
				else {
					recordHeld = false;
					if (recordUsed)
						break;
					if (page == PAGE_CLIP && !ctx.running) {
						// STEP RECORD: each key writes the cursor's stage and moves on.
						stepRec = !stepRec;
						recKept = false;
						if (!stepRec)
							guide.say("STEP REC: off");
					}
					else if (duplicateHeld)
						exportCatch();  // (reanalyse 4, manques) Duplicate + Record (Shift + Record before)
					else if (sh)
						catchNow(catchBars());  // (reanalyse 4, manques) Shift + Record = CAPTURE, as on every machine: the Catch
					else if (page == PAGE_CLIP && brainOf(selected) != B_STEPS)
						catchVoice(selected);

					else if (st.caught)
						release();
					else
						catchNow(catchBars());
				}
				break;
			default:
				break;
		}
		// (2026-11-05, the live charter) Shift + Accent held = FILL, in every
		// view; let go = back.
		if (b == B::Accent && !down && fillHeld) {
			fillHeld = false;
			guide.say("FILL: off");
			return;
		}
		if (b == B::Accent && down && sh && !(page == PAGE_CLIP && stepHeld >= 0)) {
			fillHeld = true;
			guide.say("FILL (held)");
			return;
		}
		if (b == B::New && !down)
			newButton(false, sh);  // (ULTIME) Shift + New released = GEN
		if (!down)
			return;
		switch (b) {
			case B::Undo: undoPress(sh); break;
			case B::In:
			case B::Out:
				// The voice before / after (the machines of eight voices).
				select(selected + (b == B::Out ? 1 : -1));
				break;
			case B::Note: notePage(); break;
			case B::New:
				if (fixedHeld && !sh && !deleteHeld) {
					freezeDice();  // (lot 0812F, glisse, G7) Fixed Length + New = FREEZE
					break;
				}
				newButton(true, sh);  // (ULTIME) the grammar (a patch of before: the re-roll)
				break;
			case B::Double: doublePress(); break;
			case B::Quantize: quantizePress(sh); break;  // (réanalyse 3) was dark and did nothing
			case B::OctaveUp:
			case B::OctaveDown: {
				int d = b == B::OctaveUp ? 1 : -1;
				// (lot1512 surface) "a button, a family": Octave = the keyboard on
				// every page (Clip's rows 4-1), Shift + Octave = the voice's octave
				// (Octave alone did it outside Clip before).
				if (!sh) {
					keyOctave = clampi(keyOctave + d, -3, 3);
					guide.say("KEYS OCTAVE: %+d", keyOctave);
				}
				else {
					keepGesture(1000 + vp(selected, V_OCTAVE), "Octave");
					set(vp(selected, V_OCTAVE), vk(selected)[V_OCTAVE] + d);
					guide.say("VOICE %d OCTAVE: %+d", selected + 1, static_cast<int>(std::lround(vk(selected)[V_OCTAVE])));
				}
				break;
			}
			case B::Accent:
				if (page == PAGE_CLIP && stepHeld >= 0) {
					// A stage held: its accent (full velocity, or back to 100).
					keepF("accent of stage %d", stepHeld + 1);
					Stage& x = seqSel().st[stepHeld];
					x.vel = static_cast<uint8_t>(x.vel >= 120 ? 100 : 127);
					stepEdited = true;
					guide.say("STAGE %d ACCENT: %s", stepHeld + 1, x.vel >= 120 ? "on" : "off");
				}
				else {
					accent = !accent;
					guide.say("ACCENT: %s", accent ? "on" : "off");  // (fix4) said, as CHANT's
				}
				break;
			case B::Clip:
				devicePage(DP_NONE);
				pageTo(PAGE_CLIP);
				stepHeld = -1;
				stepsAsk = -1;
				if (brainOf(selected) != B_STEPS)
					guide.say("V%d %.15s: tap 2x = STEPS", selected + 1, kBrainNames[brainOf(selected)]);
				else
					guide.say("CLIP: the stages of voice %d", selected + 1);
				break;
			case B::Track:
				devicePage(DP_NONE);
				pageTo(PAGE_TRACK);
				stepHeld = -1;
				guide.say("TRACK: row1 mute 2 solo 3-8 level");
				break;
			default:
				break;
		}
	}

	/// New: the voice selected re-rolled (its seed), Shift = every voice.
	void newPress(bool all) { newVoice(all ? -1 : selected); }
	/// New on voice `v` (-1 = every voice: Shift + New).
	void newVoice(int v) {
		bool all = v < 0;
		keep("re-roll");
		if (all)
			for (int i = 0; i < kVoices; i++)
				reroll(i);
		else
			reroll(clampi(v, 0, kVoices - 1));
		guide.say("NEW: %s re-rolled", all ? "every voice" : "the voice");
	}
	/// Double: the stages of the voice selected twice (its length doubled).
	void doublePress() { doubleVoice(selected); }
	/// (2026-11-19, réanalyse 3) Quantize, dark and dead until now (the guide:
	/// "Quantize ne fait rien"), does what it does on FORET (the micro-timing
	/// to the grid): the selected voice's GRID to 100 % (locked on Core's
	/// 1/16); again = the Grid it had. Shift = the eight voices. One Undo. Not
	/// saved (the Grid is: what it had is forgotten with the patch).
	float quantWas[kVoices] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};
	void quantizePress(bool all) {
		int from = all ? 0 : selected, to = all ? kVoices - 1 : selected;
		bool back = true;
		for (int v = from; v <= to; v++)
			back = back && vk(v)[V_GRID] >= 0.999f && quantWas[v] >= 0.f;
		keep(all ? "quantize all" : "quantize");
		for (int v = from; v <= to; v++) {
			if (back) {
				set(vp(v, V_GRID), quantWas[v]);
				quantWas[v] = -1.f;
			}
			else if (vk(v)[V_GRID] < 0.999f) {
				quantWas[v] = vk(v)[V_GRID];
				set(vp(v, V_GRID), 1.f);
			}
		}
		dirty = true;
		if (all)
			guide.say(back ? "QUANTIZE ALL: Grids back" : "QUANTIZE ALL: on the grid");
		else
			guide.say(back ? "QUANTIZE V%d: its Grid back" : "QUANTIZE V%d: on the grid", selected + 1);
	}
	void doubleVoice(int v) {
		v = clampi(v, 0, kVoices - 1);
		int len = StepsBrain::length(vk(v));
		if (2 * len > kStagesMax) {
			guide.say("DOUBLE: %d stages at most", kStagesMax);
			return;
		}
		keep("double");
		for (int i = 0; i < len; i++)
			st.seq[v].st[len + i] = st.seq[v].st[i];
		set(vp(v, V_SLEN), static_cast<float>(len * 2));
		guide.say("DOUBLE: %d stages", len * 2);
	}

	/// Pedal 1: every voice frozen while the foot is down.
	void pedal(bool on) {
		pedalFreeze = on;
		for (int v = 0; v < kVoices; v++)
			freeze(v, on || run[v].latched);
	}

	/// (lot36) PANIC of the window: the voices frozen set free, nothing held nor waiting; the brains play on.
	void hush() {
		for (auto& lane : whole.lane) lane.cancel();
		pedalFreeze = false;
		for (int v = 0; v < kVoices; v++) {
			Run& r = run[v];
			r.held = 0;
			r.padRows = 0;
			r.pressure = 0.f;
			r.latched = false;
			r.gateLeft = 0.f;
			freeze(v, false);
			for (Pending& p : r.pend)
				p.used = false;
		}
		space.cutTails();
	}
	/// The Push went to another instrument.
	void releaseAll() {
		for (int v = 0; v < kVoices; v++) {
			run[v].held = 0;
			run[v].padRows = 0;
			run[v].pressure = 0.f;
			freeze(v, pedalFreeze || run[v].latched);
		}
		deleteHeld = duplicateHeld = muteHeld = soloHeld = repeatHeld = recordHeld = fixedHeld = false;
		newHeld = newShift = newUsed = false;  // (uifin) its release comes after: no GEN of the machine left
		voiceHeld = -1;      // (2026-11-05)
		fillHeld = false;    // a FILL held by the hand ends with the focus
		for (float& h : sceneHeld)
			h = -1.f;
		stepHeld = -1;
		dupSource = -1;
		touched = 0;
		touchParam = -1;
		stripTouched = false;
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		guide.release();
	}

	/// A trigger on the TRIG jack (channel n = voice n): the voice strikes
	/// what it struck last, at `vel`.
	void trigger(int v, float vel) {
		if (v < 0 || v >= kVoices)
			return;
		Event e;
		e.vel = clampf(vel, 0.05f, 1.f);
		e.dur = 0.15f;
		e.row = static_cast<int8_t>(run[v].lastRow);
		play(v, run[v].lastDegree, e);
	}
	/// What the synth next door plays (core/NoteLink.hpp, Link in MACHINE): one
	/// voice on channel 1, or the eight on eight channels (at most `voices`).
	/// Each strike is a new note (numbered), a tie or a slide keeps it; the
	/// pressure of the hand goes with it.
	/// (lot1512 sounddesign) FOLLOW: every voice, whatever LINK says.
	bool followFrame(core::NoteFrame& f) const {
		f = core::NoteFrame();
		f.channels = std::min(kVoices, core::kLinkVoices);
		for (int c = 0; c < f.channels; c++) {
			const Run& r = run[c];
			const bool gate = r.gateLeft > 0.f && !r.gateRetrig && !r.muted;
			f.pitch[c] = r.pitch;
			f.gate[c] = gate ? 10.f : 0.f;
			f.vel[c] = r.vel;
			f.press[c] = clampf(r.activity, 0.f, 1.f);
			f.serial[c] = r.serial;
			f.slide[c] = r.tied ? 1 : 0;
		}
		return true;
	}
	bool linkFrame(core::NoteFrame& f, int voices) const {
		int link = lxi(E_LINK);
		f = core::NoteFrame();
		if (link <= LK_OFF || voices <= 0)
			return false;
		int first = link == LK_ALL ? 0 : link - LK_V1;
		int n = link == LK_ALL ? std::min(voices, kVoices) : 1;
		f.channels = n;
		for (int c = 0; c < n; c++) {
			const Run& r = run[first + c];
			bool gate = r.gateLeft > 0.f && !r.gateRetrig && !r.muted;
			f.pitch[c] = r.pitch;
			f.gate[c] = gate ? 10.f : 0.f;
			f.vel[c] = r.vel;
			f.press[c] = clampf(r.activity, 0.f, 1.f);
			f.serial[c] = r.serial;
			f.slide[c] = r.tied ? 1 : 0;
		}
		return true;
	}

	// =====================================================================================
	// The Push: what it shows
	// =====================================================================================
	static PushColor hueOf(int v) { return static_cast<PushColor>(kVoiceHue[v]); }

	static void formatValue(const ParamDef& d, float v, char* out, size_t size) {
		float norm = d.max > d.min ? (v - d.min) / (d.max - d.min) : 0.f;
		switch (d.kind) {
			case K_PERCENT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(norm * 100.f))); break;
			case K_NUMBER: std::snprintf(out, size, d.min < 0.f ? "%+d" : "%d", static_cast<int>(std::lround(v))); break;
			case K_BIPOLAR: core::fmtValue(core::FMT_BIP, 2.f * norm - 1.f, out, size); break;  // (corr surface, B4 / T9) percent (was "+0.0")
			case K_SWITCH:
				if (!core::deviceStepName(d.steps, static_cast<int>(std::lround(v - d.min)), out, size))
					std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
				break;
			default: core::fmtValue(core::FMT_PCT, norm, out, size); break;  // (corr surface, B4 / T9) percent (was 0.0-10.0)
		}
		if (size > static_cast<size_t>(push::kDisplayColumnWidth))
			out[push::kDisplayColumnWidth] = 0;
	}
	void valueText(int id, char* out, size_t size) const { formatValue(defOf(id), valueOf(id), out, size); }
	/// Seven characters of bar: '#' up to the value ((v6) eight touched the next
	/// column: "####....####...." could not be read; now a space always parts them).
	static void bar(float norm, char* out) {
		int n = static_cast<int>(std::lround(clampf(norm, 0.f, 1.f) * 7.f));
		for (int i = 0; i < 7; i++)
			out[i] = i < n ? '#' : '.';
		out[7] = 0;
	}
	float norm(int id) const {
		const ParamDef& d = defOf(id);
		return d.max > d.min ? (valueOf(id) - d.min) / (d.max - d.min) : 0.f;
	}

	/// The pads of the NOTE page for voice `v` (column v).
	void noteColumn(int v, push::PadState* col) const {
		const Run& r = run[v];
		PushColor hue = hueOf(v);
		for (int row = 0; row < 8; row++)
			col[row] = push::PadState();
		auto setc = [&](int row, PushColor c) {
			if (row >= 0 && row < 8)
				col[row].color = c;
		};
		switch (brainOf(v)) {
			case B_STEPS: {
				int len = StepsBrain::length(vk(v));
				int pos = r.steps.pos;
				int half = len > 8 && pos >= 8 ? 1 : 0;
				for (int row = 0; row < 8; row++) {
					int s = half * 8 + (7 - row);
					if (s >= len)
						continue;
					const Stage& x = st.seq[v].st[s];
					if (s == pos && r.steps.started)
						setc(row, PushColor::White);
					else if (x.on)
						setc(row, x.prob >= 100 ? hue : push::dim(hue));
					else
						setc(row, push::dark(hue));
				}
				break;
			}
			case B_UNCERT: {
				int n = UncertBrain::bits(vk(v));
				for (int i = 0; i < 8 && i < n; i++)
					setc(7 - i, (r.unc.reg >> i) & 1u ? hue : push::dark(hue));
				break;
			}
			case B_RAIN: {
				for (int row = 0; row < 8; row++)
					if (r.rain.isLeaf(row, vk(v)))
						setc(row, push::dark(hue));
				for (const RainBrain::DropP& d : r.rain.drop)
					if (d.alive)
						setc(clampi(static_cast<int>(std::lround(d.y)), 0, 7), push::light(hue));
				if (r.rain.splashRow >= 0 && r.rain.splashAge < 0.3f) {
					setc(r.rain.splashRow, r.rain.splashAge < 0.1f ? PushColor::White : hue);
					if (r.rain.splashAge < 0.2f) {
						setc(r.rain.splashRow + 1, push::dim(hue));
						if (r.rain.splashRow > 0 && !r.rain.isLeaf(r.rain.splashRow - 1, vk(v)))
							setc(r.rain.splashRow - 1, push::dim(hue));
					}
				}
				break;
			}
			case B_CELLS: {  // (lot 2512, machines) the eight cells under way, the one read in white
				const int w = CellsBrain::width(vk(v)), at = r.cells.pos < 0 ? 0 : r.cells.pos, from = at & ~7;
				for (int i = 0; i < 8 && from + i < w; i++)
					setc(7 - i, from + i == at && r.cells.pos >= 0 ? PushColor::White : (r.cells.line >> (from + i)) & 1u ? hue : push::dark(hue));
				break;
			}
			case B_PARROT: {  // what it is about to say
				const uint8_t b = r.parrot.rows();
				for (int row = 0; row < 8; row++)
					setc(row, (b >> row) & 1u ? hue : row == 0 ? push::dark(hue) : PushColor::Off);
				break;
			}
			default: {
				int n = FireflyBrain::count(vk(v));
				for (int i = 0; i < n; i++) {
					const FireflyBrain::Fly& f = r.fly.fly[i];
					// Brighter when the swarm is in sync.
					PushColor idle = syncR > 0.7f ? push::dim(hue) : push::dark(hue);
					setc(f.row, f.glow > 0.6f ? PushColor::White : f.glow > 0.3f ? push::light(hue) : f.glow > 0.1f ? hue : idle);
				}
				break;
			}
		}
		for (int row = 0; row < 8; row++)
			if (r.flash[row] > 0.6f)
				col[row].color = PushColor::White;
		if (r.freeze.on || st.caught)
			for (int row = 0; row < 8; row++)
				if (col[row].color == PushColor::Off)
					col[row].color = PushColor::DarkGrey;
		if (r.muted)
			for (int row = 0; row < 8; row++)
				col[row].color = col[row].color == PushColor::Off ? PushColor::Off : PushColor::RedDark;
	}

	void drawFrame() {
		push::PadState next[push::kPadCount];
		for (auto& p : next)
			p = push::PadState();
		if (devPage == DP_CLIMAT) {
			// "+" CLIMAT: the climates, the sounds of the voice, its brain, a keyboard.
			PushColor hue = hueOf(selected);
			for (int c = 0; c < 8; c++) {
				const int i = session::buttonPattern(c);
				next[7 * 8 + c].color = i == pending ? PushColor::White : i == climate ? PushColor::Green : cleared[i] ? PushColor::Off : PushColor::DarkGrey;
				next[6 * 8 + c].color = c == st.sound[selected] ? push::light(hue) : push::dark(hue);
			}
			next[5 * 8 + 0].color = st.sound[selected] == S_TEXTURE ? push::light(hue) : push::dark(hue);
			for (int b = 0; b < B_COUNT; b++)
				next[4 * 8 + b].color = b == brainOf(selected) ? PushColor::White : PushColor::Grey;
			next[4 * 8 + 6].color = PushColor::Amber;  // (ULTIME) ? SON
			next[4 * 8 + 7].color = PushColor::Orange;  // (ULTIME) ? CLIMAT
			for (int row = 0; row < 4; row++)
				for (int c = 0; c < 8; c++) {
					int d = theory::floorMod(keyDegree(row, c), scaleSize());
					next[row * 8 + c].color = d == 0 ? hue : theory::isThirdOrFifth(ctx.scale ? *ctx.scale : theory::mood(0), d) ? push::dim(hue) : PushColor::DarkGrey;
				}
		}
		else if (page == PAGE_CLIP) {
			// The 32 stages of the voice (core::stepColor), the keyboard under them.
			int v = selected;
			PushColor hue = hueOf(v);
			int len = stepLen();
			bool steps = brainOf(v) == B_STEPS;
			int pos = steps && run[v].steps.started ? run[v].steps.pos : -1;
			const Sequence& q = st.seq[v];
			for (int s = 0; s < kStagesMax; s++) {
				const Stage& x = q.st[s];
				core::StepLook l;
				l.inLength = s < len;
				l.note = x.on && !x.tie;
				l.vel = x.vel;
				l.accent = x.vel >= 120;
				l.locked = x.hasLocks();
				l.unsure = x.on && !x.tie && (x.prob < 100 || x.lockConditional());  // (lot 1512, verrous) a lock's condition pulses
				l.legato = x.on && (x.tie || !x.strike);
				l.playhead = s == pos || s == stepHeld;
				l.beat = core::metergen::stepIsBeat(s, len);  // (lot2012 mesure2b) the meter's beats
				if (stepHeld < 0 && s / 8 == cursor / 8 && ((guide.touched >> (s % 8)) & 1u))
					l.playhead = true;  // a touched encoder: its stage
				push::PadState ps = core::stepColor(l, hue);
				if (s == cursor && ps.color == PushColor::Off && l.inLength)
					ps.color = PushColor::Grey;
				next[core::stepRow(s) * 8 + core::stepCol(s)] = ps;
			}
			int heldDegree = stepHeld >= 0 ? q.st[stepHeld].degree : pen;
			for (int row = 0; row < 4; row++)
				for (int c = 0; c < 8; c++) {
					int k = keyDegree(row, c);
					int d = theory::floorMod(k, scaleSize());
					next[row * 8 + c].color = k == heldDegree ? PushColor::White : d == 0 ? hue : theory::isThirdOrFifth(ctx.scale ? *ctx.scale : theory::mood(0), d) ? push::dim(hue) : PushColor::DarkGrey;
				}
		}
		else if (page == PAGE_TRACK) {
			// The console: row 1 mute, row 2 solo, rows 3-8 the level.
			for (int v = 0; v < kVoices; v++) {
				PushColor hue = hueOf(v);
				// (fix4) A mute / solo waiting for the bar blinks (on Core's sixteenths).
				bool blinkOff = (coreNow / 6) % 2 == 1;
				next[0 * 8 + v].color = mutesAsked.waiting(v, false) && blinkOff ? PushColor::Off : run[v].muted ? PushColor::Red : PushColor::RedDark;
				next[1 * 8 + v].color = mutesAsked.waiting(v, true) && blinkOff ? PushColor::Off : run[v].solo ? PushColor::Yellow : PushColor::DarkGrey;
				float lv = clampf(vk(v)[V_LEVEL], 0.f, 1.f);
				for (int row = 2; row < 8; row++)
					next[row * 8 + v].color = lv >= (row - 1) / 6.f - 0.02f ? (v == selected ? push::light(hue) : hue) : PushColor::Off;
			}
		}
		else {
			push::PadState col[8];
			for (int v = 0; v < kVoices; v++) {
				noteColumn(v, col);
				for (int row = 0; row < 8; row++)
					next[row * 8 + v] = col[row];
			}
			// A finger on an encoder: what it turns, as a bar on every column.
			if (touchParam >= 0) {
				for (int v = 0; v < kVoices; v++) {
					float n = norm(vp(v, touchParam));
					int lit = static_cast<int>(std::lround(n * 8.f));
					for (int row = 0; row < 8; row++)
						next[row * 8 + v].color = row < lit ? (v == selected ? push::light(hueOf(v)) : hueOf(v)) : PushColor::Off;
				}
			}
		}
		// (ULTIME) PAS GEN: row 8 = KEEP (lit = kept); Shift + New held: row 1
		// the styles (the one chosen white), row 2 the kinds of MUTATE.
		if (devPage == DPX_GEN)
			for (int v = 0; v < kVoices; v++)
				next[7 * 8 + v].color = (ult.keep >> v) & 1u ? PushColor::White : push::dark(hueOf(v));
		if (newHeld && newShift) {
			for (int c = 0; c < 8; c++) {
				int st = stylePager.styleAt(c, gen::ST_COUNT);  // (v2 styles melo) the page shown
				next[c].color = st < 0 ? PushColor::Off : st == ult.gen.style ? PushColor::White : stylePager.page ? PushColor::Lime : PushColor::Green;
				next[8 + c].color = c < gen::MK_COUNT ? (c == 0 ? PushColor::White : PushColor::Amber) : PushColor::Off;
				const int s3 = stylePager.styleAtRow3(c, gen::ST_COUNT);  // (lot 1212 styles) row 3: the page after
				if (s3 >= 0)
					next[16 + c].color = s3 == ult.gen.style ? PushColor::White : PushColor::Lime;
			}
		}
		for (int i = 0; i < push::kPadCount; i++)
			if (next[i] != frame[i]) {
				frame[i] = next[i];
				padChanges++;
			}
	}

	/// The pitch a degree plays on voice `v`, semitones from C4 (its octave and tune).
	int degreeSemis(int v, int degree) const {
		int octave = clampi(static_cast<int>(std::lround(vk(v)[V_OCTAVE])), -4, 4);
		int tune = clampi(static_cast<int>(std::lround(vk(v)[V_TUNE])), -7, 7);
		return theory::degreePitch(*ctx.scale, ctx.root, degree + tune, octave);
	}
	/// The note a degree plays on voice `v` ("C4", "F#3").
	void degreeName(int v, int degree, char* out, size_t size) const {
		int octave = clampi(static_cast<int>(std::lround(vk(v)[V_OCTAVE])), -4, 4);
		int tune = clampi(static_cast<int>(std::lround(vk(v)[V_TUNE])), -7, 7);
		int semis = theory::degreePitch(*ctx.scale, ctx.root, degree + tune, octave);
		std::snprintf(out, size, "%s%d", theory::noteName(semis), 4 + theory::floorDiv(semis, 12));
	}
	/// Where we are, for the header: NOTE, CLIP, TRACK, or the tab.
	void where(char* out, size_t size) const {
		if (cvPage())
			std::snprintf(out, size, "MOD:%s", kPageNames[devPage]);  // the jacks' pages say what they are
		else if (vinsPage())  // (v1-rosee)
			std::snprintf(out, size, "FX:V%d INSERT%s", selected + 1, insSub() ? " 2" : "");
		else if (insPage())
			core::Insert::title(devPage == DP_INSERT2 ? 1 : 0, out, size);
		else if (devPage == DPX_SENDDUCK)
			std::snprintf(out, size, "FX:%s", core::kSendDuckPageName);  // (ultime v2_b) its name, as on every machine
		else if (devPage == DPX_SENDS)
			std::snprintf(out, size, "FX:%s", core::kSendsPageName);  // (v1 coherence)
		else if (devPage == DP_AMPENV || devPage == DP_AMPLI || devPage == DP_AMPMOD)  // (lot 7) which envelope
			std::snprintf(out, size, "AMP:%s", kPageNames[devPage]);
		else if (devPage > DP_NONE)
			tabs().title(devicePageFlat(), out, size);  // (ULTIME) the layout's
		else
			std::snprintf(out, size, "%s", page == PAGE_CLIP ? "CLIP" : page == PAGE_TRACK ? "TRACK" : "NOTE");
	}
	/// The first line, the same on every machine (core::header):
	/// "ROSEE  3:bell  CLIP  /2 CATCH".
	void header(core::Canvas& cv) const {
		char edited[16], w[20], badges[32];
		char name[12];
		voiceName(selected, name, sizeof(name));
		std::snprintf(edited, sizeof(edited), "%d:%s", selected + 1, name);
		where(w, sizeof(w));
		const char* rateBadge = core::kRateBadge[core::clampRate(rateClock.rate)];
		bool frozen = run[selected].freeze.on;
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s", rateBadge, rateBadge[0] && (st.caught || frozen || stepRec) ? " " : "",
		              st.caught ? "CATCH" : "", frozen ? (st.caught ? " FRZ" : "FRZ") : "", stepRec ? (st.caught || frozen ? " REC" : "REC") : "");
		core::modBadge(mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		if (vOctFollows(selected)) {
			// (2026-10-26) The voice edited follows the V/OCT jack: its pitch, or transposed.
			size_t n = std::strlen(badges);
			std::snprintf(badges + n, sizeof(badges) - n, "%s%s", n ? " " : "", vOctMode == VO_TRANSPOSE ? "VOCT+" : "VOCT");
		}
		core::header(cv, "ROSEE", edited, w, badges);
	}
	/// (FINAL) Why ROSEE plays nothing now, with the gesture that brings it back
	/// (block 4 of line 1, before MORPH, FILL...; EMPTY has both blocks). In
	/// order: silent after a scene "nothing" or the common stop; Core's clock
	/// stopped (no brain runs; a pad still strikes); every voice muted, at
	/// level 0, or out on its own VOICE jack; the Master at 0; a catch of an
	/// empty bar; the weather at 0 (the brains play little, softly). False:
	/// it plays (or it is EMPTY, said apart).
	bool silentWhy(char* out, size_t size) const {
		if (resting && usedClimates() == 0)
			return false;  // EMPTY  Browse=CLIMATE (both blocks, below)
		if (resting) {
			std::snprintf(out, size, "SILENT scene=play");
			return true;
		}
		if (!clockRuns()) {
			std::snprintf(out, size, "STOPPED Play=go");
			return true;
		}
		bool solo = false;
		for (const Run& r : run)
			solo = solo || r.solo;
		bool anyOn = false, anyLevel = false, anyMix = false;
		for (int v = 0; v < kVoices; v++) {
			const Run& r = run[v];
			bool on = !r.muted && (!solo || r.solo);
			anyOn = anyOn || on;
			anyLevel = anyLevel || (on && lk(v)[V_LEVEL] > 0.001f);
			anyMix = anyMix || (on && lk(v)[V_LEVEL] > 0.001f && !ctx.voiceOut[v]);
		}
		if (!anyOn) {
			std::snprintf(out, size, solo ? "SOLO all muted" : "MUTED Shift+row");
			return true;
		}
		if (!anyLevel) {
			std::snprintf(out, size, "LEVELS 0: Track");
			return true;
		}
		if (!anyMix) {
			std::snprintf(out, size, "OUT: VOICE jacks");
			return true;
		}
		if (lg(G_MASTER) < 0.005f) {
			std::snprintf(out, size, "MASTER 0:MACHINE");
			return true;
		}
		if (st.caught) {
			bool any = false;
			for (const Run& r : run)
				any = any || r.caught.n > 0;
			if (!any) {
				std::snprintf(out, size, "CATCH empty: Rec");
				return true;
			}
		}
		if (weather() < 0.02f) {
			std::snprintf(out, size, "ENERGY 0: strip");
			return true;
		}
		return false;
	}
	/// (lot 2512, machines) Control `id` as the brain of its voice names it.
	const ParamDef& shownDef(int id) const {
		if (id >= 0 && id < kGlobalBase)
			return brainDef(brainOf(id / VP_COUNT), id % VP_COUNT);
		return defOf(id);
	}
	/// A control in the eight characters under its name: a value, or a bar.
	void cellText(int id, char* out) const {
		if (isShapeRef(id)) {
			pushshape::value((id - kEditShape) % core::shape::SH_COUNT, liveValue(id), out, 9);
			return;
		}
		id = heardId(id);  // (v10) the value that plays
		// (FINAL) GRIDRATE: at Grid 100 % a Rate reads as its division of Core's clock.
		if (id >= 0 && id < kGlobalBase && fin.gridRate && locked(id / VP_COUNT) && (id % VP_COUNT == V_SRATE || id % VP_COUNT == V_URATE)) {
			std::snprintf(out, 9, "%s", kGridDivNames[gridDivOf(st.knob[id])]);
			return;
		}
		const ParamDef& d = shownDef(id);
		float played;
		{
			int ifx, ik;
			if (insAt(id, ifx, ik)) {  // (ultime v2_b) a main setting of the insert, in its own words
				bool m = mod.modulated(modTable(), id, played);
				char t[16];
				core::insertValueText(ifx, ik, m ? played : valueOf(id), t, sizeof(t));
				std::snprintf(out, 9, m ? "~%s" : "%s", t);
				return;
			}
		}
		if (mod.modulated(modTable(), id, played)) {
			// A cabled MOD jack moves it: the value as it plays, '~' in front.
			char v[16];
			formatValue(d, played, v, sizeof(v));
			std::snprintf(out, 9, "~%s", v);
			return;
		}
		// (v1-rosee) The echo's ZONE and RATE in time: the zone's longest repeat,
		// the repeat the rate gives (on Core's beat: the Mimeophon's ratio).
		if (id == gp(G_ECHO_ZONE) || id == gp(G_ECHO_RATE)) {
			int z = clampi(static_cast<int>(std::lround(st.knob[gp(G_ECHO_ZONE)])), 0, mimeo::kZones - 1);
			double t = id == gp(G_ECHO_ZONE) ? mimeo::zoneMaxSeconds(z) : mimeo::rateSeconds(z, clampf(st.knob[gp(G_ECHO_RATE)], 0.f, 1.f));
			if (id == gp(G_ECHO_RATE) && st.knob[gp(G_ECHO_SYNC)] > 0.5f) {
				static const char* const kRatio[mimeo::kRatios] = {"x2", "x7/4", "x5/3", "x3/2", "x4/3", "x5/4", "1/1", "/5/4", "/4/3", "/3/2", "/5/3", "/7/4", "/2"};
				std::snprintf(out, 9, "%s", kRatio[mimeo::tempoRatioIndex(clampf(st.knob[gp(G_ECHO_RATE)], 0.f, 1.f))]);
				return;
			}
			char tt[8];
			if (t < 1.0)
				std::snprintf(tt, sizeof(tt), "%.0fms", t * 1000.0);
			else
				std::snprintf(tt, sizeof(tt), "%.1fs", t);
			if (id == gp(G_ECHO_ZONE))
				std::snprintf(out, 9, "%d<%s", z, tt);
			else
				std::snprintf(out, 9, "%s", tt);
			return;
		}
		if (id == slotId(kE + E_DUCKREL)) {  // (corr surface, B4) the duck's release in ms, as every SEND/DUCK page
			core::fmtValue(core::FMT_MS, duckReleaseMs(valueOf(id)), out, 9);
			return;
		}
		if (d.kind == K_SWITCH || d.kind == K_NUMBER || d.kind == K_BIPOLAR || isExt(id) || isSpxId(id) || id == kRateId)
			valueText(id, out, 9);
		else  // (corr surface, B4 / T9) a percent, as every machine (was a bar "####...")
			core::fmtValue(core::FMT_PCT, norm(id), out, 9);
	}
	/// A Device page: the controls of the voice selected (a lock marked '*'
	/// with its value while a stage is held in Clip).
	void renderPage(core::Canvas& cv) const {
		if (devPage == DP_CVIN) {
			mod.drawInPage(cv, modTable());
			return;
		}
		if (devPage == DP_CVOUT) {
			mod.drawOutPage(cv, modTable());
			return;
		}
		if (vinsPage()) {  // (v1-rosee) the voice's insert: the machine's layout, encoder 3 names the voice (one place)
			const int slot = voiceSlot[selected];
			if (slot < 6) {
				core::InsertState s;
				Whole::readFx(st.vx[selected].bank+CHAIN+10*slot,s);
				core::insertDraw(cv,s,insSub(),false);
			}
			else {
				core::insertDraw(cv, vins[selected].s, insSub(), false);
				vins[selected].markShown();
			}  // finger on encoder 1 + New = its DICE
			if (insSub() == 0) {
				char who[12];
				std::snprintf(who, sizeof(who), "V%d FX %c",selected+1,slot < 6 ? '1'+slot : slot == 6 ? 'A' : 'B');
				cv.setColumn(1, 2, "SLOT");
				cv.setColumn(2, 2, who);
			}
			return;
		}
		if (insPage()) {
			ins.draw(cv, devPage == DP_INSERT2 ? 1 : 0);
			return;
		}
		char buf[24];
		const Stage* held = page == PAGE_CLIP && stepHeld >= 0 ? &seqSel().st[stepHeld] : nullptr;
		// (2026-11-04) PAS 2/3 CLIP: the old row; PAS 3/3 STEP: the stage held.
		if (devPage == DP_PASCLIP) {
			for (int e = 0; e < push::kEncoders; e++) {
				buf[0] = 0;
				switch (e) {
					case 0: std::snprintf(buf, sizeof(buf), "1/1"); break;
					case 1: std::snprintf(buf, sizeof(buf), "%d", stepLen()); break;
					case 2:
					case 3: std::snprintf(buf, sizeof(buf), "%s", stepRecording() ? "rec" : "--"); break;
					case 4: std::snprintf(buf, sizeof(buf), "%+d", keyOctave); break;
					case 5: finText(FS_WRITTEN, finValue(FS_WRITTEN), buf, sizeof(buf)); break;  // (FINAL)
					case 6: finText(FS_GRIDRATE, finValue(FS_GRIDRATE), buf, sizeof(buf)); break;
					default: break;
				}
				cv.setColumn(1, e, kClipLabels[e]);
				cv.setColumn(2, e, buf);
			}
			return;
		}
		if (devPage == DP_PASCHAIN) {
			// (2026-11-04) PAS 4/4 CHAIN: what follows the climate that plays.
			for (int e = 0; e < push::kEncoders; e++) {
				buf[0] = 0;
				if (e == 0)
					chainEditText(kEditChainNext, static_cast<float>(chain.next(climate) + 1), buf, sizeof(buf));
				else if (e == 1)
					chainEditText(kEditChainTimes, static_cast<float>(chain.times(climate)), buf, sizeof(buf));
				cv.setColumn(1, e, e == 0 ? "Next" : e == 1 ? "Times" : "");
				cv.setColumn(2, e, buf);
			}
			char t[40];
			chain.text(climate, true, t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, "scene+scene=chain");
			return;
		}
		if (devPage == DP_PASSTEP) {
			if (held) {
				char nn[8] = "tie";
				if (!held->tie)
					degreeName(selected, held->degree, nn, sizeof(nn));
				core::drawAttrs(cv, attrsOf(*held), stepLimits(), held->on ? nn : "--", core::kTrigCondNames);
				std::snprintf(buf, sizeof(buf), "%du", held->dur);
				cv.setColumn(2, core::SA_LENGTH, buf);
				cv.setColumn(2, core::SA_SLIDE, held->strike ? "off" : "ON");
			}
			else
				for (int e = 0; e < push::kEncoders; e++) {
					cv.setColumn(1, e, core::kAttrNames[e]);
					cv.setColumn(2, e, "--");
				}
			return;
		}
		for (int e = 0; e < push::kEncoders; e++) {
			int slot = pageSlot(e);
			if ((slot >= kLfoSlot && slot < kLfoSlot + 3) || slot == kNewModeSlot || (slot >= kGenSlot && slot < kGenSlot + GE_COUNT)) {
				char nm[16], val[16];
				ultColumn(slot, nm, val, sizeof(nm));  // (ULTIME)
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (slot == kAutoSlot) {  // (2026-11-05)
				cv.setColumn(1, e, "AutoStor");
				cv.setColumn(2, e, autoStore ? "ON" : "OFF");
				continue;
			}
			if (isFinSlot(slot)) {  // (FINAL)
				finText(slot - kFinSlot, finValue(slot - kFinSlot), buf, sizeof(buf));
				cv.setColumn(1, e, kFinNames[slot - kFinSlot]);
				cv.setColumn(2, e, buf);
				continue;
			}
			if (isVxSlot(slot)) {  // (r2, P1) SOURCE SON+: the source's own settings (their names in it), the filter
				int x = vxOfSlot(slot), lp = vxLockId(x);  // (lot2012 filtres3) Shift: the MODEL
				int l = held ? held->lockOf(lp) : -1;
				const char* nm = devPage == DPX_FOLD && x == VX_FENV ? "FoldEnv" : vxName(selected, x);
				if (!nm[0]) {
					cv.setColumn(1, e, "");
					cv.setColumn(2, e, "");
					continue;
				}
				const ParamDef& d = vxDef(x);
				float val = l >= 0 ? d.min + (d.max - d.min) * stagePlay(selected, lp, held->lockVal[l]) : vxValue(selected, x);
				std::snprintf(buf, sizeof(buf), "%s%s", x == VX_MODEL ? core::families::columnName(d.steps, val, nm) : nm, l >= 0 ? "*" : "");
				cv.setColumn(1, e, buf);
				bool follows = x < VX_FILT && l < 0 && st.vx[selected].own[clampi(st.src[selected], 0, OS_COUNT - 1)][x] < 0.f;
				char t[16];
				if (x >= VX_COUNT)
					pushshape::value(kShapeOf[x - VX_COUNT], val, t, sizeof(t));
				else if (devPage == DPX_FOLD && x >= VX_FOLD && x <= VX_FENV)
					pushshape::value(pushshape::fold[x - VX_FOLD], val, t, sizeof(t));
				else
					formatValue(d, val, t, sizeof(t));
				if (x == VX_OWN0 && st.src[selected] == OS_EXT)  // (v1-rosee) EXT's From: the place
					extFromName(follows ? EF_AUTO : extFromOf(val), t, sizeof(t));
				if (x == VX_OWN0 + 1 && st.src[selected] == OS_ONDE && l < 0) {  // (lot2012 rosee5) the table ATELIER sent: its name
					char sn[12];
					sentName(selected, sn, sizeof(sn));
					if (sn[0]) {
						std::snprintf(t, sizeof(t), "%.8s", sn);
						follows = false;
					}
				}
				if (x == VX_FILT) {  // (lot2012 filtres3) a MODEL plays in the filter's place: its name
					int lm = held ? held->lockOf(kLockVxBase + VX_MODEL) : -1;
					const ParamDef& dm = kVxDefs[VX_MODEL];
					float m = lm >= 0 ? dm.min + (dm.max - dm.min) * lockU(kLockVxBase + VX_MODEL, held->lockVal[lm]) : vxValue(selected, VX_MODEL);
					int mi = core::ownFilterModel(m);
					if (mi != 0)
						std::snprintf(t, sizeof(t), "%s", core::ownFilterName(mi));
				}
				if (x == VX_DEW + DS_AMT && !gateHasAmt(static_cast<int>(std::lround(vxValue(selected, VX_DEW + DS_GATE)))))  // (lot14) the 292, VCA: not heard
					std::snprintf(t, sizeof(t), "(%d%%)", static_cast<int>(std::lround(100.f * val)));
				if (x == VX_GLIDE)  // (lot2012 rosee3) in ms; POLY: not heard
					std::snprintf(t, sizeof(t), static_cast<int>(std::lround(vxValue(selected, VX_VMODE))) == VM_POLY ? "(%dms)" : "%dms", static_cast<int>(std::lround(val)));
				if (l >= 0) core::offsetColumn(t, sizeof(t), core::unpackStep(held->lockVal[l]));
				std::snprintf(buf, sizeof(buf), "%s%s", follows ? "=" : "", t);  // "=": follows the voice's control
				cv.setColumn(2, e, buf);
				continue;
			}
			if (slot == kSourceSlot || slot == kSendASlot || slot == kSendBSlot || slot == kInsDoseSlot) {  // (ULTIME)
				if (slot == kSourceSlot) {
					const int at = held ? held->sourceLock() : -1;
					const int i = at < 0 ? mainRow(selected) : held->lockVal[at];
					cv.setColumn(1,e,at < 0 ? "SOURCE" : "SOURCE*");
					cv.setColumn(2,e,i < RECEIVED ? rowName(i) : i-RECEIVED < whole.count.load() ? whole.bank[i-RECEIVED].name : "--");
					continue;
				}
				int lp = slot == kInsDoseSlot ? -1 : VP_COUNT + (slot == kSourceSlot ? LX_SOURCE : slot == kSendASlot ? LX_SENDA : LX_SENDB);
				int l = held && lp >= 0 ? held->lockOf(lp) : -1;
				int vid = slot == kInsDoseSlot ? kVirtId + VI_INSDOSE : virtOfVoice(selected, lp - VP_COUNT);
				const ParamDef& d = virtDef(vid);
				float val = l >= 0 ? d.min + (d.max - d.min) * stagePlay(selected, lp, held->lockVal[l]) : virtValue(vid);
				std::snprintf(buf, sizeof(buf), "%s%s", slot == kInsDoseSlot ? "InsMIX" : slot == kSourceSlot ? kSourceTable.list().name(static_cast<int>(std::lround(val))) : d.name, l >= 0 ? "*" : "");
				cv.setColumn(1, e, buf);
				float played;
				if (l < 0 && mod.modulated(modTable(), vid, played)) {
					char t[16];
					formatValue(d, played, t, sizeof(t));
					std::snprintf(buf, sizeof(buf), "~%s", t);
				}
				else
					formatValue(d, val, buf, sizeof(buf));
				if (l >= 0) core::offsetColumn(buf, sizeof(buf), core::unpackStep(held->lockVal[l]));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (coreFxSlot(slot)) {  // (2026-11-05)
				coreFxColumn(slot, buf, sizeof(buf));
				cv.setColumn(1, e, slot == kSendASlot ? core::kSendReverbLabel : slot == kSendBSlot ? core::kSendEchoLabel : slot == kSendCSlot ? core::words::kGrains : slot == kSendDSlot ? core::words::kShimmer : kDuckSlotNames[slot - kDuckSlot]);
				cv.setColumn(2, e, buf);
				continue;
			}
			if (slot == kStepMod) {
				int s = stepHeld >= 0 ? stepHeld : clampi(cursor, 0, kStagesMax - 1);
				std::snprintf(buf, sizeof(buf), "Mod st%d", s + 1);
				cv.setColumn(1, e, buf);
				std::snprintf(buf, sizeof(buf), "%+d", seqSel().st[s].mod);
				cv.setColumn(2, e, buf);
				continue;
			}
			int id = slotId(slot);
			if (id < 0) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			int p = id < kGlobalBase ? id % VP_COUNT : -1;
			int l = held && p >= 0 ? held->lockOf(p) : -1;
			// (v1-rosee) SOURCE SON and OSC: the OSC controls named after what they
			// do in the voice's source ("--" where it does not hear them); EXT's
			// ModRatio is its From.
			if ((devPage == DP_FILTRE || devPage == DP_AMPENV) && p == V_HOLD && static_cast<int>(std::lround(vk(selected)[V_LPG])) != LPG_OPEN) {
				cv.setColumn(1, e, "(Hold)");  // (v1-rosee) Hold is OPEN's: BLOP and PLUCK do not hear it
				cv.setColumn(2, e, "--");
				continue;
			}
			if ((devPage == DP_FILTRE || devPage == DP_AMPENV) && p == V_TAILS && static_cast<int>(std::lround(vxValue(selected, VX_VMODE))) != VM_POLY) {
				cv.setColumn(1, e, "(Tails)");  // (lot2012 rosee2) MONO / LEGATO: one strike, Tails not heard
				cv.setColumn(2, e, static_cast<int>(std::lround(vxValue(selected, VX_VMODE))) == VM_MONO ? "MONO" : "LEGATO");
				continue;
			}
			if ((devPage == DPX_SON || devPage == DP_OSC || (devPage == DP_FILTRE && (p == V_TIMBRE || p == V_ORDER))) && p >= 0) {
				int src = clampi(st.src[selected], 0, OS_COUNT - 1);
				const char* sn = srcCtlName(src, p);
				if (src == OS_EXT && p == V_RATIO) {
					char t[12];
					float o = st.vx[selected].own[OS_EXT][0];
					extFromName(extFromOf(o), t, sizeof(t));
					cv.setColumn(1, e, "From");
					std::snprintf(buf, sizeof(buf), "%s%s", o < 0.f ? "=" : "", t);
					cv.setColumn(2, e, buf);
					continue;
				}
				if (src == OS_LYRA && lyraFxOf(p) >= 0 && devPage != DP_FILTRE) {  // (lot 0412) Delay, Dist, Hyper
					float o = st.vx[selected].lyra[lyraFxOf(p)];
					cv.setColumn(1, e, sn);
					if (o < 0.f)
						std::snprintf(buf, sizeof(buf), "off");
					else
						std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(o * 100.f)));
					cv.setColumn(2, e, buf);
					continue;
				}
				if (sn && !sn[0]) {
					std::snprintf(buf, sizeof(buf), "(%s)", defOf(id).name);
					buf[push::kDisplayColumnWidth] = 0;
					cv.setColumn(1, e, buf);
					cv.setColumn(2, e, "--");
					continue;
				}
				if (sn) {
					std::snprintf(buf, sizeof(buf), "%s%s", sn, l >= 0 ? "*" : "");
					buf[push::kDisplayColumnWidth] = 0;
					cv.setColumn(1, e, buf);
					if (l >= 0) {
						const ParamDef& d = kVoiceParams[p];
						formatValue(d, d.min + (d.max - d.min) * stagePlay(selected, p, held->lockVal[l]), buf, sizeof(buf));
						core::offsetColumn(buf, sizeof(buf), core::unpackStep(held->lockVal[l]));
					}
					else
						cellText(id, buf);
					cv.setColumn(2, e, buf);
					continue;
				}
			}
			std::snprintf(buf, sizeof(buf), "%s%s", shownDef(id).name, l >= 0 ? "*" : "");
			buf[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, e, buf);
			if (l >= 0) {
				const ParamDef& d = kVoiceParams[p];
				float v = d.min + (d.max - d.min) * stagePlay(selected, p, held->lockVal[l]);
				formatValue(d, v, buf, sizeof(buf));
				core::offsetColumn(buf, sizeof(buf), core::unpackStep(held->lockVal[l]));
			}
			else
				cellText(id, buf);
			cv.setColumn(2, e, buf);
		}
		if (devPage == DPX_SENDDUCK) {  // (ultime v2_b) the common words of the page
			cv.setColumn(1, 3, core::words::kDuck);
			cv.setColumn(1, 6, core::words::kDuckRel);
		}
	}

	void render(core::Canvas& cv) const {
		for (int row = 0; row < 8; row++)
			for (int c = 0; c < 8; c++) {
				const push::PadState& p = frame[row * 8 + c];
				cv.setPad(row, c, p.color, p.anim, p.color2);
			}
		// CV IN / CV OUT: row 8 = the LEARN pads under their encoders.
		if (cvPage())
			mod.drawPads(cv, devPage == DP_CVOUT, hueOf(selected));
		bool solo = false;
		for (const Run& r : run)
			solo = solo || r.solo;
		// The row above the pads: the tabs (Device), the tools of the steps
		// (Clip), the eight voices (Note, Track). Line 4 of the display names it.
		char buf[24], name[12];
		if (devPage > DP_NONE || page == PAGE_CLIP) {
			// The tabs; in Clip with no page up too (2026-11-04: none shown, all
			// dim), a stage held or not. One page of 32 stages: no arrows.
			core::drawTabs(cv, tabs(), devicePageFlat(), ButtonColor::Green, ButtonColor::Yellow);  // (ULTIME) the layout's
			core::tabsLine(cv, tabs(), devicePageFlat());
		}
		else {
			for (int v = 0; v < kVoices; v++) {
				const Run& r = run[v];
				ButtonColor bc = r.muted || (solo && !r.solo) ? ButtonColor::Red
				               : v == selected ? ButtonColor::Green
				               : r.freeze.on ? ButtonColor::Yellow : ButtonColor::Amber;
				cv.setLower(v, bc, v == selected || r.muted || r.freeze.on ? Led::Full : Led::Dim);
				// Line 4: the eight voices and their brains ("mu" muted, "**" frozen).
				voiceName(v, name, sizeof(name));
				name[5] = 0;
				if (vOctFollows(v)) {
					// It follows the V/OCT jack (2026-10-26): "drop~", the '~' of a cable.
					size_t at = std::min<size_t>(std::strlen(name), 4);
					name[at] = '~';
					name[at + 1] = 0;
				}
				if (v == selected)
					for (char* q = name; *q; q++)
						*q = static_cast<char>(*q >= 'a' && *q <= 'z' ? *q - 32 : *q);
				std::snprintf(buf, sizeof(buf), "%s %s", name, r.muted ? "mu" : r.freeze.on ? "**" : kBrainCodes[brainOf(v)]);
				cv.setBottomColumn(v, buf);
			}
		}
		for (int b = 0; b < 8; b++) {
			if (repeatHeld) {
				cv.setScene(b, b == rollRate ? ButtonColor::Green : ButtonColor::Amber, b == rollRate ? Led::Full : Led::Dim);
				continue;
			}
			// (2026-11-05) A voice button held: scenes 1-4 = the four brains, its own lit.
			if (voiceHeld >= 0 && devPage == DP_NONE && page != PAGE_CLIP) {
				if (b < B_COUNT)
					cv.setScene(b, b == brainOf(voiceHeld) ? ButtonColor::Green : ButtonColor::Amber, b == brainOf(voiceHeld) ? Led::Full : Led::Dim);
				else
					cv.setScene(b, ButtonColor::Off, Led::Off);
				continue;
			}
			const int i = session::buttonPattern(b);  // (patterns32) the rack's page shown
			if (i == pending)
				cv.setScene(b, ButtonColor::Green, Led::Blink);  // waiting for the bar
			// (2026-11-04) The climate the one that plays chains to: yellow, blinking.
			else if (pending < 0 && i != climate && i == chain.next(climate) && !resting)
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else if (i == climate)
				cv.setScene(b, morph.on ? ButtonColor::Yellow : ButtonColor::Green, Led::Full);
			else if (cleared[i])
				cv.setScene(b, ButtonColor::Off, Led::Off);
			else
				cv.setScene(b, user[i] ? ButtonColor::Amber : ButtonColor::Yellow, Led::Dim);
		}
		using B = push::Button;
		cv.setButton(B::Record, st.caught || stepRec ? Led::Full : Led::Dim);
		cv.setButton(B::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(B::Clip, page == PAGE_CLIP ? Led::Full : Led::Dim);
		cv.setButton(B::Track, page == PAGE_TRACK ? Led::Full : Led::Dim);
		cv.setButton(B::New, ultPending() ? Led::Blink : Led::Dim);  // (ULTIME) blinks while it waits; (r2, D13) a patch of before too
		cv.setButton(B::Delete, deleteHeld ? Led::Full : Led::Dim);
		cv.setButton(B::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(B::Accent, accent || fillOn() || (page == PAGE_CLIP && stepHeld >= 0 && seqSel().st[stepHeld].vel >= 120) ? Led::Full : Led::Dim);
		cv.setButton(B::Repeat, repeatHeld ? Led::Full : Led::Dim);
		cv.setButton(B::Double, 2 * stepLen() <= kStagesMax ? Led::Dim : Led::Off);
		cv.setButton(B::Quantize, vk(selected)[V_GRID] >= 0.999f ? Led::Full : Led::Dim);  // (réanalyse 3) lit: on the grid
		cv.setButton(B::OctaveUp, Led::Dim);
		cv.setButton(B::OctaveDown, Led::Dim);
		// In / Out: the voice before / after.
		cv.setButton(B::In, selected > 0 ? Led::Dim : Led::Off);
		cv.setButton(B::Out, selected < kVoices - 1 ? Led::Dim : Led::Off);
		machine::drawHeld(cv, B::Shift, shift);

		// Line 1: the header; its right half the climate and the weather.
		header(cv);
		std::snprintf(buf, sizeof(buf), "%s %s", session::sceneTag(climate), cleared[climate] ? "empty" : slot[climate].name);
		cv.setBlock(0, 2, buf);
		if (mod.learning >= 0)
			mod.learnText(buf, sizeof(buf));  // a LEARN pad tapped: said until a control is turned
		else if (liveSet.learning >= 0)
			liveSet.learnText(buf, sizeof(buf));  // a LIVE encoder learning: the same
		else if (stepRecording())
			core::stepRecText(buf, sizeof(buf), clampi(cursor, 0, stepLen() - 1));
		else if (silentWhy(buf, sizeof(buf)))
			;  // (FINAL) why it is silent, and the gesture, before anything else
		else if (morph.on)
			std::snprintf(buf, sizeof(buf), "MORPH %d%%", static_cast<int>(morph.t * 100.0));
		else if (page == PAGE_CLIP && brainOf(selected) != B_STEPS)
			std::snprintf(buf, sizeof(buf), "%s: edit=STEPS", kBrainNames[brainOf(selected)]);
		else if (fillOn())  // (2026-11-05)
			std::snprintf(buf, sizeof(buf), "FILL %s", fillHeld ? "(held)" : "(rack)");
		else if (voiceHeld >= 0 && devPage == DP_NONE && page != PAGE_CLIP)
			std::snprintf(buf, sizeof(buf), "V%d scn1-6=brain", voiceHeld + 1);
		else if (resting)
			std::snprintf(buf, sizeof(buf), "silent");
		else
			std::snprintf(buf, sizeof(buf), "%s %d%%", weatherWord(weather()), static_cast<int>(weather() * 100.f + 0.5f));
		cv.setBlock(0, 3, buf);
		// (2026-11-05, the owner: "every machine starts empty") An empty ROSEE says how to fill it.
		if (resting && usedClimates() == 0 && mod.learning < 0 && liveSet.learning < 0) {
			cv.setBlock(0, 2, "EMPTY");
			// (r2, J1) GEN first (the owner generates rather than browses); a patch of before: Browse.
			cv.setBlock(0, 3, ult.newMode == NM_MUTATE ? "Shift+New=GEN" : "Browse=CLIMATE");
		}

		// Lines 2-3: the eight encoders.
		bool console = shift && guide.encoderBusy() && page == PAGE_NOTE && devPage == DP_NONE;
		int hs = sceneHeldNow();
		if (hs >= 0) {
			// (2026-11-05) A scene held: encoders 1-2 are its chain.
			for (int e = 0; e < push::kEncoders; e++) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
			}
			cv.setColumn(1, 0, "Next");
			chainEditText(kEditChainNext, static_cast<float>(chain.next(hs) + 1), buf, sizeof(buf));
			cv.setColumn(2, 0, buf);
			cv.setColumn(1, 1, "Times");
			chainEditText(kEditChainTimes, static_cast<float>(chain.times(hs)), buf, sizeof(buf));
			cv.setColumn(2, 1, buf);
			std::snprintf(buf, sizeof(buf), "%s HELD", session::sceneTag(hs));
			cv.setColumn(1, 2, buf);
			cv.setColumn(2, 2, "chain");
		}
		else if (devPage > DP_NONE)
			renderPage(cv);
		else if (console) {
			// Shift + encoders: one control of the eight voices.
			for (int v = 0; v < kVoices; v++) {
				std::snprintf(name, sizeof(name), "%d %.6s", v + 1, kVoiceParams[consoleParam].name);
				cv.setColumn(1, v, name);
				valueText(vp(v, consoleParam), buf, 9);
				cv.setColumn(2, v, buf);
			}
		}
		else if (page == PAGE_CLIP && stepHeld >= 0) {
			// The attributes of the stage held (core/StepGrammar.hpp).
			const Stage& x = seqSel().st[stepHeld];
			char nn[8] = "tie";
			if (!x.tie)
				degreeName(selected, x.degree, nn, sizeof(nn));
			core::drawAttrs(cv, attrsOf(x), stepLimits(), x.on ? nn : "--", core::kTrigCondNames);
			std::snprintf(buf, sizeof(buf), "%du", x.dur);
			cv.setColumn(2, core::SA_LENGTH, buf);
			cv.setColumn(2, core::SA_SLIDE, x.strike ? "off" : "ON");
		}
		else if (page == PAGE_CLIP) {
			// The notes of the eight stages of the cursor's row: their number
			// over their note ("--" a rest, "tie", ".." past the length).
			for (int i = 0; i < 8; i++) {
				int s = noteStage(i);
				const Stage& x = seqSel().st[s];
				bool t = (guide.touched >> i & 1u) != 0;
				std::snprintf(buf, sizeof(buf), t ? "[%d]" : s == cursor ? ">%d" : "%d", s + 1);
				cv.setColumn(1, i, buf);
				if (s >= stepLen())
					std::snprintf(buf, sizeof(buf), "..");
				else if (!x.on)
					std::snprintf(buf, sizeof(buf), "--");
				else if (x.tie)
					std::snprintf(buf, sizeof(buf), "tie");
				else
					degreeName(selected, x.degree, buf, sizeof(buf));
				cv.setColumn(2, i, buf);
			}
		}
		else if (page == PAGE_TRACK) {
			for (int v = 0; v < kVoices; v++) {
				voiceName(v, name, sizeof(name));
				cv.setColumn(1, v, run[v].muted ? "muted" : run[v].solo ? "solo" : name);
				if (shift)
					valueText(vp(v, V_PAN), buf, 9);
				else  // (corr surface) the level in percent, as the other pages
					core::fmtValue(core::FMT_PCT, norm(vp(v, V_LEVEL)), buf, 9);
				cv.setColumn(2, v, buf);
			}
		}
		else {
			for (int i = 0; i < 8; i++) {
				liveColumn(i, name, sizeof(name), buf, 9);
				cv.setColumn(1, i, name);
				cv.setColumn(2, i, buf);
			}
		}
		condBottom(cv);  // (lot 1512, verrous) the conditions of the held stage's locks, on line 4
		guide.apply(cv, shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		// (02/12) New held: the arrows taken (Core forwards them only then) and the names of the page over row 1
		if (newHeld && newShift)
			core::showStylePage(cv, stylePager, gen::ST_COUNT, [](int s) { return gen::kStyleNames[s]; });
	}

	/// The names of the buttons (Select, Shift: core/Guide.hpp). The rows of
	/// pads are counted from the bottom (row 1 = the bottom row).
	void legend(core::Legend& l, bool shiftLayer) const {
		char name[12];
		if ((devPage > DP_NONE || page == PAGE_CLIP) && !shiftLayer) {  // Clip too (2026-11-04): the tabs
			for (int t = 0; t < core::TAB_COUNT; t++)
				l.setLower(t, t == core::TAB_PLUS ? "+CLIMATE" : core::kTabNames[t], devPage > DP_NONE && tabOfPage(devPage) == t ? "here" : "");
		}
		else {
			for (int v = 0; v < kVoices; v++) {
				if (shiftLayer) {
					std::snprintf(name, sizeof(name), "MUTE %d", v + 1);
					l.setLower(v, name, run[v].muted ? "on" : "off");
				}
				else {
					voiceName(v, name, sizeof(name));
					if (vOctFollows(v))  // (2026-10-26) its pitch from the V/OCT jack
						l.setLowerF(v, name, "%s VOCT", kBrainCodes[brainOf(v)]);
					else
						l.setLower(v, name, kBrainCodes[brainOf(v)]);
				}
			}
		}
		for (int b = 0; b < 8; b++) {
			const int i = session::buttonPattern(b);  // (patterns32) the rack's page shown
			char sn[9];
			std::snprintf(sn, sizeof(sn), "%s", repeatHeld ? "ROLL" : cleared[i] ? session::sceneTag(i) : slot[i].name);
			const char* what = repeatHeld ? core::kRepeatRateNames[b] : i == pending ? "next" : i == climate ? "plays" : cleared[i] ? "empty" : user[i] ? "stored" : "";
			if (!repeatHeld && chain.chained(i))  // (2026-11-04) where it chains: "plays>B2"
				l.setSceneF(b, sn, "%.5s>%s", what, session::sceneTag(chain.next(i)));
			else
				l.setScene(b, sn, what);
		}
		if (shiftLayer) {
			if (page == PAGE_CLIP)
				l.setHint("SHIFT + stage = soft note (vel 40)  + enc = octave  + Undo = redo");
			else
				l.setHint("SHIFT: pad = freeze the voice  enc = %s of the 8  scene = now", kVoiceParams[consoleParam].name);
			l.setHint2("SHIFT + Record = CATCH  + New = %s  + Undo = redo", ult.newMode == NM_REROLL ? "all" : "GEN");
		}
		else if (devPage == DP_CVIN)
			l.setHint("%s", core::kModInHint);
		else if (devPage == DP_CVOUT)
			l.setHint("%s", core::kCvOutHint);
		else if (vinsPage())  // (v1-rosee)
			l.setHint("%s", insSub() == 1 ? core::kInsert2Hint : "V INSERT: 1 effect (Sh: family) 2 mix 3 A/B (Sh: B's band) 4-8 settings");
		else if (insPage())
			l.setHint("%s", devPage == DP_INSERT2 ? core::kInsert2Hint : core::kInsertHint);
		else if (devPage == DP_PASCLIP)  // (2026-11-04) the row of Clip, on the encoders
			l.setHint("SEQ CLIP: PAGE LEN REST TIE OCT  (REST/TIE: step record)");
		else if (devPage == DP_PASSTEP)
			l.setHint("SEQ STEP: hold a stage: NOTE VEL LENGTH PROB COND RATCH SLIDE");
		else if (devPage == DP_PASCHAIN)
			l.setHint("CHAIN: Next  Times (bars)   hold scene + scene = chain");
		else if (devPage > DP_NONE && page == PAGE_CLIP)
			l.setHint("hold a stage + encoder = its lock  Delete too = unlock  Note = back");
		else if (devPage == DP_CLIMAT)
			l.setHint("row 8 climates  rows 7-6 sounds  row 5 brain  rows 4-1 keys");
		else if (page == PAGE_CLIP)
			l.setHint("rows 8-5 stages  rows 4-1 keys  hold: enc = NOTE..SLIDE, Accent");
		else if (page == PAGE_TRACK)
			l.setHint("row 1 mute  row 2 solo  rows 3-8 level  enc = level, Shift = pan");
		else
			l.setHint("tap = strike  press = %s  Shift+pad = freeze  strip = ENERGY", kPressNames[clampi(extI(E_PRESSTO), 0, PT_COUNT - 1)]);
		if (!shiftLayer)
			l.setHint2("In/Out voice  Clip steps  Track mix  User=save  Double+scene RATE");
	}

	void publish() {
		ins.publish();
		for (core::Insert& vi : vins)  // (v1-rosee) their names for the module's menu
			vi.publish();
		int back = 1 - viewFront.load(std::memory_order_relaxed);
		View& w = views[back];
		for (int v = 0; v < kVoices; v++) {
			View::V& o = w.v[v];
			const Run& r = run[v];
			o.brain = brainOf(v);
			o.sound = st.sound[v];
			o.muted = r.muted;
			o.solo = r.solo;
			o.muteWaits = mutesAsked.waiting(v, false);
			o.soloWaits = mutesAsked.waiting(v, true);
			o.vOct = static_cast<uint8_t>(vOctFollows(v) ? 1 + (vOctMode == VO_TRANSPOSE) : 0);
			o.frozen = r.freeze.on || st.caught;
			o.selected = v == selected;
			o.activity = r.activity;
			o.meter = r.meter;
			for (int i = 0; i < 48; i++)
				o.scope[i] = r.scope[(r.scopePos + i) % 48];
			for (int i = 0; i < 8; i++)
				o.flash[i] = r.flash[i];
			o.len = StepsBrain::length(vk(v));
			o.pos = r.steps.started ? r.steps.pos : -1;
			for (int s = 0; s < kStagesMax; s++) {
				o.on[s] = st.seq[v].st[s].on;
				o.degree[s] = static_cast<uint8_t>(clampi(st.seq[v].st[s].degree, 0, 7));
			}
			o.bits = brainOf(v) == B_CELLS ? r.cells.line : brainOf(v) == B_PARROT ? r.parrot.rows() : r.unc.reg;
			o.nbits = UncertBrain::bits(vk(v));
			o.leaves = 0;
			for (int row = 0; row < 8; row++)
				if (r.rain.isLeaf(row, vk(v)))
					o.leaves = static_cast<uint8_t>(o.leaves | (1u << row));
			for (int i = 0; i < RainBrain::kDrops; i++) {
				o.dropY[i] = r.rain.drop[i].y;
				o.dropOn[i] = r.rain.drop[i].alive;
			}
			o.splashRow = r.rain.splashRow;
			o.splashAge = r.rain.splashAge;
			o.flies = FireflyBrain::count(vk(v));
			for (int i = 0; i < FireflyBrain::kFlies; i++) {
				o.flyRow[i] = r.fly.fly[i].row;
				o.flyGlow[i] = r.fly.fly[i].glow;
			}
			// (lot14) On a grid of 1/64: a voice that has died away draws the same picture, nothing painted again.
			auto grid = [](float x) { return std::round(64.f * x) / 64.f; };
			o.ring = r.meter > 0.004f ? grid(clampf(1.f + std::log10(r.meter) / 2.4f, 0.f, 1.f)) : 0.f;
			o.level = vk(v)[V_LEVEL];
			o.pan = vk(v)[V_PAN];
			o.place = grid(clampf(r.pan + voice[v].strikePlace, -1.f, 1.f));
			o.away = grid(voice[v].strikeFar);
			o.row = r.lastRow;
			o.semis = static_cast<int>(std::lround(12.f * r.pitch));
			o.struck = r.serial != 0;
		}
		w.weather = weather();
		w.day = day;
		w.dayOn = g(G_DAY) > 0.5f;
		w.sync = syncR;
		w.morph = morph.on ? static_cast<float>(morph.t) : -1.f;
		w.caught = st.caught;
		w.running = clockRuns();
		w.climate = climate;
		w.used = usedClimates();
		w.pending = pending;
		w.page = page;
		// The Steps of the voice selected, whole (the step grid of the panel).
		{
			int v = selected;
			const Sequence& q = st.seq[v];
			for (int s = 0; s < kStagesMax; s++) {
				const Stage& x = q.st[s];
				View::StageView& o = w.stage[s];
				o.degree = x.degree;
				o.mod = x.mod;
				o.dur = x.dur;
				o.prob = x.prob;
				o.ratchet = x.ratchet;
				o.vel = x.vel;
				o.on = x.on;
				o.strike = x.strike;
				o.tie = x.tie;
				std::memcpy(o.lockId, x.lockId, sizeof(o.lockId));
				std::memcpy(o.lockVal, x.lockVal, sizeof(o.lockVal));
				for (int j = 0; j < kStageLocks; ++j)
					if (x.lockId[j] >= 0 && x.lockId[j] < kLockIds) o.lockPlayed[j] = stagePlay(v, x.lockId[j], x.lockVal[j]);
				std::memcpy(o.lockCond, x.lockCond, sizeof(o.lockCond));  // (lot 1512, verrous)
				o.semis = static_cast<int16_t>(degreeSemis(v, x.degree));
			}
			w.sel = v;
			w.selBrain = brainOf(v);
			w.selLen = StepsBrain::length(vk(v));
			w.selPos = w.selBrain == B_STEPS && run[v].steps.started ? run[v].steps.pos : -1;
			w.cursor = cursor;
			w.held = page == PAGE_CLIP ? stepHeld : -1;
			w.pen = pen;
			w.penSemis = degreeSemis(v, pen);
			w.scaleSize = scaleSize();
			for (int d = 0; d < theory::kMaxScaleSize; d++)
				w.degreeSemi[d] = degreeSemis(v, d);
			w.keyOctave = keyOctave;
			w.stepRec = stepRec;
			w.undoable = undo.canUndo();
			w.redoable = undo.canRedo();
			voiceName(v, w.selName, sizeof(w.selName));
		}
		std::snprintf(w.climateName, sizeof(w.climateName), "%s", slot[climate].name);
		std::snprintf(w.word, sizeof(w.word), "%s", weatherWord(w.weather));
		viewFront.store(back, std::memory_order_release);
		mod.publish();  // what the panel's jacks show
		liveSet.publish();
		publishEditor();  // what the panel's editor shows
	}
	const View& view() const { return views[viewFront.load(std::memory_order_acquire)]; }

	// --- Browse: the climates, then the sound starting points of the voice ----------------
	/// The eight scenes, the starting points of a voice, then the eight factory
	/// climates (one brings its scene back, a cleared one too, and plays it).
	/// (2026-11-05) Then, from the next page on (kPlonkFirst), Plonk's presets
	/// (racine/plonk/Presets.hpp) as the BODY of the voice selected: the
	/// sounds of the resonator, none invented (the places between are gaps).
	/// (FINAL) What one looks for first: pages 1-2 the factory climates (F1-F8,
	/// then F9-F11 the minimal ones), page 3 the eight scenes (C1-C8), pages 4-5
	/// the sounds of the voice (S1-S9), then Plonk's presets. The places between
	/// are gaps. Browse opens on the scene that plays, or (an empty or silent
	/// ROSEE) on F1. The positions are Browse's only: nothing saves them.
	static constexpr int kFactoryFirst = 0;
	static constexpr int kScenesFirst = 16;
	static constexpr int kSoundsFirst = 24;
	static constexpr int kPlonkFirst = 40;
	static int plonkCount() { return static_cast<int>(plonk::factoryPresets().size()); }
	static int browseCount() { return kPlonkFirst + plonkCount(); }
	/// (ULTIME) ? DICE: the last place of the page of the minimal climates (a
	/// factory climate drawn) and of the page of S9 (a sound drawn); nothing moves.
	static constexpr int kDiceClimate = kScenesFirst - 1, kDiceSound = kPlonkFirst - 1;
	static bool browseGap(int i) {
		if (i == kDiceClimate || i == kDiceSound)
			return false;
		return (i >= kFactoryFirst + kFactoryClimates && i < kScenesFirst) || (i >= kSoundsFirst + S_COUNT && i < kPlonkFirst);
	}
	void browseItem(int i, char* id, size_t idSize, char* name, size_t nameSize) const {
		if (i >= kPlonkFirst) {
			std::snprintf(id, idSize, "P%d", i - kPlonkFirst + 1);
			std::snprintf(name, nameSize, "%s", i - kPlonkFirst < plonkCount() ? plonk::factoryPresets()[i - kPlonkFirst].name : "");
			return;
		}
		if (i == kDiceClimate || i == kDiceSound) {  // (ULTIME)
			std::snprintf(id, idSize, "?");
			std::snprintf(name, nameSize, "%s", i == kDiceClimate ? "DICE climate" : "DICE sound");
			return;
		}
		if (browseGap(i)) {
			std::snprintf(id, idSize, "-");
			if (nameSize)
				name[0] = 0;
			return;
		}
		if (i >= kScenesFirst && i < kScenesFirst + 8) {
			int c = session::buttonPattern(i - kScenesFirst);  // (patterns32) the rack's page shown
			std::snprintf(id, idSize, "%s", session::sceneTag(c));
			std::snprintf(name, nameSize, "%s", cleared[c] ? "empty" : slot[c].name);
		}
		else if (i < kFactoryFirst + kFactoryClimates) {
			std::snprintf(id, idSize, "F%d", i - kFactoryFirst + 1);
			std::snprintf(name, nameSize, "%s", climateRecipe(i - kFactoryFirst).name);
		}
		else {
			std::snprintf(id, idSize, "S%d", i - kSoundsFirst + 1);
			std::snprintf(name, nameSize, "%s", kSoundNames[clampi(i - kSoundsFirst, 0, S_COUNT - 1)]);
		}
	}
	void browseLoad(int i) {
		if (i == kDiceClimate || i == kDiceSound) {  // (ULTIME) ? DICE: drawn in the page
			Rng r;
			r.seed(ultSerial++ * 2654435761u + 99u);
			if (i == kDiceClimate) {
				int k = r.below(kFactoryClimates);
				factoryBack(k);
				climateGenStyle(k);  // (v9 gen browse)
			}
			else
				loadSoundInto(selected, r.below(S_COUNT));
			return;
		}
		if (i >= kPlonkFirst) {
			loadPlonkInto(selected, i - kPlonkFirst);
			return;
		}
		if (browseGap(i))
			return;
		if (i >= kScenesFirst && i < kScenesFirst + 8)
			goClimate(session::buttonPattern(i - kScenesFirst), true, true);  // (FINAL) at once: Browse plays what it loads
		else if (i < kFactoryFirst + kFactoryClimates) {
			factoryBack(i - kFactoryFirst);
			climateGenStyle(i - kFactoryFirst);  // (v9 gen browse)
		}
		else
			loadSoundInto(selected, i - kSoundsFirst);
	}
	/// (v9 gen browse, 2026-11-23) A factory climate loaded from Browse sets
	/// GEN's style (PAS, Style) to the nearest of its own, said once: the
	/// three minimal ones MINIMAL, the forest ones FOREST, the others by their
	/// air. The next Shift + New and MUTATE write in it. Undo takes it back
	/// with the climate (the style is in Undo).
	static constexpr int kClimateStyle[kFactoryClimates] = {
		gen::ST_AMBIENT,   // Morning dew
		gen::ST_DUB,       // Cave: the echoes
		gen::ST_GLITCH,    // Tin roof: the rain on metal
		gen::ST_DARKPSY,   // Night swamp
		gen::ST_PSYCHILL,  // Greenhouse
		gen::ST_FOREST,    // Tropical
		gen::ST_FOREST,    // Under canopy
		gen::ST_BELLS,     // Bamboo: the hollow knocks
		gen::ST_MINIMAL,   // Min dots
		gen::ST_MINIMAL,   // Min wood
		gen::ST_MINIMAL,   // Min glass
	};
	void climateGenStyle(int k) {
		if (k < 0 || k >= kFactoryClimates)
			return;
		ult.gen.style = kClimateStyle[k];
		guide.say("GEN style: %s", gen::kStyleNames[clampi(ult.gen.style, 0, gen::ST_COUNT - 1)]);
	}
	/// (FINAL) The page names: what each holds.
	void browsePageName(int page, char* out, size_t size) const {
		int i = page * 8;
		if (i >= kPlonkFirst)
			std::snprintf(out, size, "Plonk > voice %d", selected + 1);
		else if (i >= kSoundsFirst)
			std::snprintf(out, size, "sounds of voice %d", selected + 1);
		else if (i >= kScenesFirst)
			std::snprintf(out, size, "scenes %c1-%c8", session::pageLetter(session::shownPage()), session::pageLetter(session::shownPage()));
		else if (i >= kMinimalFirst)
			std::snprintf(out, size, "factory: minimal");
		else
			std::snprintf(out, size, "factory climates");
	}
	int browseCurrent() const { return resting || cleared[climate] || session::patternButton(climate) < 0 ? -1 : kScenesFirst + session::patternButton(climate); }
	/// (2026-11-05) Plonk's preset `k` as the body of voice `v`: the voice
	/// starts from PLUCK (a short strike that lets the body ring), its BODY
	/// controls from the preset (the object, decay, position, tone, inharmony,
	/// stiffness, noise), the body well up. One entry of Undo.
	void loadPlonkInto(int v, int k) {
		if (v < 0 || v >= kVoices || k < 0 || k >= plonkCount())
			return;
		const plonk::PresetDef& pr = plonk::factoryPresets()[k];
		keep("sound");
		float* kv = vk(v);
		loadSound(S_PLUCK, kv);
		soundAlone(v);
		float p[plonk::P_COUNT];
		plonk::defaultParams(p);
		for (const plonk::PresetValue& x : pr.values)
			if (x.id >= 0 && x.id < plonk::P_COUNT)
				p[x.id] = x.value;
		static const int kOfType[plonk::NUM_TYPES] = {BODY_STRING, BODY_GLASS, BODY_WOOD, BODY_SKIN, BODY_WATER, BODY_METAL};
		int t = clampi(static_cast<int>(std::lround(p[plonk::P_R_TYPE])), 0, plonk::NUM_TYPES - 1);
		const BodyRecipe& r = kBodies[kOfType[t]];
		kv[V_BTYPE] = static_cast<float>(kOfType[t]);
		kv[V_BDECAY] = clampf(p[plonk::P_R_DECAY] / 127.f, 0.f, 1.f);
		kv[V_BPOS] = clampf(p[plonk::P_R_POSITION] / 127.f, 0.f, 1.f);
		kv[V_BTONE] = clampf(0.5f + (p[plonk::P_R_TONE] - r.tone) / 80.f, 0.f, 1.f);
		kv[V_BINHARM] = clampf(0.5f + (p[plonk::P_R_INHARM] - r.inharm) / 96.f, 0.f, 1.f);
		kv[V_BHARD] = clampf(p[plonk::P_STIFFNESS] / 127.f, 0.f, 1.f);
		kv[V_BNOISE] = clampf(p[plonk::P_MIX] / 127.f, 0.f, 1.f);
		kv[V_BODY] = 0.8f;
		st.sound[v] = static_cast<int8_t>(S_PLUCK);
		st.soundDb[v] = 0.f;  // (lot 0812B) a body of its own, not the starting point
		dirty = true;
		guide.say("VOICE %d: %.14s (Plonk)", v + 1, pr.name);
	}
	/// Factory climate k into scene k again, and played.
	/// (FINAL) The minimal ones (F9-F11) have no scene of their own: the first
	/// empty scene, else the one that plays.
	/// (app) `into`: into that scene (the help asks for an empty one), -1 = its own.
	void factoryBack(int k, int into = -1) {
		k = clampi(k, 0, kFactoryClimates - 1);
		int s = into >= 0 && into < kClimates ? into : k;
		if (k >= 8 && into < 0) {
			s = -1;
			for (int i = 0; i < 8 && s < 0; i++)
				if (cleared[i])
					s = i;
			if (s < 0)
				s = climate;
		}
		// (fix4) The entry of Undo before the scene is overwritten: Undo brings
		// back what the scene held (a climate stored by hand there was lost: the
		// entry was kept by goClimate, after the factory climate was written).
		keepF("climate F%d loaded", k + 1);
		if (autoStore && s == climate)
			skipLeave = true;  // (2026-11-05) the climate brought in is not overwritten by what played
		factoryClimate(k, slot[s], r2.dewWarm);  // (lot0712) Morning dew at 0.3 on a new ROSEE
		user[s] = k >= 8 || s != k;  // (FINAL) not the factory climate of its scene: saved in the patch
		cleared[s] = false;
		climateRate[s] = -1;  // a factory climate keeps the RATE that plays
		storeHand(s);  // (2026-11-05) Browse into a scene is a store by hand
		goClimate(s, false, true);  // (FINAL) at once, no MORPH: it plays from the first bar (its Undo kept above)
		skipLeave = false;
	}
	/// The scenes that hold a climate (Session).
	uint32_t usedClimates() const {
		uint32_t m = 0;
		for (int i = 0; i < kClimates; i++)
			if (!cleared[i])
				m |= 1u << i;
		return m;
	}

	// =====================================================================================
	// The patch: what the params do not hold, as one line of text (the UI
	// thread; Rosee.cpp keeps it in the patch as "rosee"). The params, saved by
	// Rack, are every control.
	// =====================================================================================
	/// A sequence as text (version 2): the 32 stages, nine numbers each, then
	/// the locks by the key of their control ("5:TIMBRE=0.50196").
	static void putSeq(std::string& out, const Sequence& s) {
		char b[64];
		int locks = 0;
		for (const Stage& x : s.st) {
			std::snprintf(b, sizeof(b), " %d %d %d %d %d %d %d %d %d", x.degree, x.dur, x.prob, x.ratchet, x.vel, x.mod, x.on ? 1 : 0, x.strike ? 1 : 0,
			              x.tie ? 1 : 0);
			out += b;
			locks += x.lockCount();
		}
		std::snprintf(b, sizeof(b), " %d", locks);
		out += b;
		for (int i = 0; i < kStagesMax; i++)
			for (int k = 0; k < kStageLocks; k++) {
				const Stage& x = s.st[i];
				if (pseudoLock(x.lockId[k])) {  // (lot 1512, verrous) RATCH / VEL: their byte / 255 (an older ROSEE skips the key)
					std::snprintf(b, sizeof(b), " %d:%s=%.5f", i, x.lockId[k] == kLockRatch ? "STEPRATCH" : "STEPVEL", static_cast<double>(Stage::lockValue(x.lockVal[k])));
					out += b;
					continue;
				}
				if (x.lockId[k] < 0 || x.lockId[k] >= kLockIdsR2)  // (ULTIME) + SOURCE, SENDA, SENDB; (r2) + the insert's, the voice's extra settings
					continue;
				std::snprintf(b, sizeof(b), " %d:%s=%.5f", i, lockKey(x.lockId[k]), static_cast<double>(Stage::lockValue(x.lockVal[k])));
				out += b;
			}
	}
	struct Reader {
		const char* p;
		bool ok = true;
		long i() {
			char* e = nullptr;
			long v = std::strtol(p, &e, 10);
			ok = ok && e != p;
			p = e;
			return v;
		}
		long long ll() {
			char* e = nullptr;
			long long v = std::strtoll(p, &e, 10);
			ok = ok && e != p;
			p = e;
			return v;
		}
		float f() {
			char* e = nullptr;
			float v = std::strtof(p, &e);
			ok = ok && e != p;
			p = e;
			return v;
		}
		void word(char* out, size_t size) {
			while (*p == ' ')
				p++;
			size_t n = 0;
			while (*p && *p != ' ') {
				if (n + 1 < size)
					out[n++] = *p == '_' ? ' ' : *p;
				p++;
			}
			out[n] = 0;
		}
	};
	/// Version 1 (before 2026-10-25): sixteen stages of eight numbers, no
	/// tie, no lock; the stages after them are rests.
	static void getSeq(Reader& r, Sequence& s, int version) {
		int n = version >= 2 ? kStagesMax : 16;
		for (int i = 0; i < kStagesMax; i++) {
			Stage& x = s.st[i];
			x = Stage();
			if (i >= n) {
				x.on = false;
				continue;
			}
			x.degree = static_cast<int8_t>(clampi(static_cast<int>(r.i()), -60, 60));
			x.dur = static_cast<uint8_t>(clampi(static_cast<int>(r.i()), 1, 16));
			x.prob = static_cast<uint8_t>(clampi(static_cast<int>(r.i()), 0, 100));
			x.ratchet = static_cast<uint8_t>(clampi(static_cast<int>(r.i()), 1, 4));
			x.vel = static_cast<uint8_t>(clampi(static_cast<int>(r.i()), 1, 127));
			x.mod = static_cast<int8_t>(clampi(static_cast<int>(r.i()), -64, 63));
			x.on = r.i() != 0;
			x.strike = r.i() != 0;
			if (version >= 2)
				x.tie = r.i() != 0;
		}
		if (version < 2)
			return;
		int locks = static_cast<int>(r.i());
		for (int k = 0; k < locks && r.ok; k++) {
			char w[48];
			r.word(w, sizeof(w));
			char* colon = std::strchr(w, ':');
			char* eq = colon ? std::strchr(colon, '=') : nullptr;
			if (!colon || !eq)
				continue;
			*colon = 0;
			*eq = 0;
			int stage = std::atoi(w);
			int id = !std::strcmp(colon + 1, "STEPRATCH") ? kLockRatch : !std::strcmp(colon + 1, "STEPVEL") ? kLockVel  // (lot 1512, verrous)
			         : lockKeyOf(colon + 1);  // an unknown key (a later version) is skipped; (ULTIME) + SOURCE, SENDA, SENDB
			if (stage >= 0 && stage < kStagesMax && id >= 0)
				s.st[stage].setLock(id, static_cast<float>(std::atof(eq + 1)));
		}
	}

	/// A climate as text: its name, the global controls it holds, then each
	/// voice (its controls, its seed, its sound, its sequence).
	static void putClimate(std::string& out, const Climate& c) {
		char b[64];
		char name[16];
		std::snprintf(name, sizeof(name), "%s", c.name[0] ? c.name : "-");
		for (char* q = name; *q; q++)
			if (*q == ' ')
				*q = '_';
		out += ' ';
		out += name;
		for (float x : c.g) {
			std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(x));
			out += b;
		}
		for (int v = 0; v < kVoices; v++) {
			for (float x : c.v[v]) {
				std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(x));
				out += b;
			}
			std::snprintf(b, sizeof(b), " %u %d", c.seed[v], c.sound[v]);
			out += b;
			putSeq(out, c.seq[v]);
		}
	}
	static void getClimate(Reader& r, Climate& c, int version) {
		r.word(c.name, sizeof(c.name));
		for (float& x : c.g)
			x = r.f();
		for (int v = 0; v < kVoices; v++) {
			for (float& x : c.v[v])
				x = r.f();
			c.seed[v] = static_cast<uint32_t>(r.ll());
			c.sound[v] = static_cast<int8_t>(clampi(static_cast<int>(r.i()), -1, S_COUNT - 1));
			getSeq(r, c.seq[v], version);
		}
	}
	/// A climate of the bank (User): "ROSEEC <version> <climate>".
	static std::string climateText(const Climate& c) {
		char b[32];
		std::snprintf(b, sizeof(b), "ROSEEC %d", kSaveVersion);
		std::string out = b;
		putClimate(out, c);
		// (ULTIME) its sources, after what an older ROSEE reads (absent: the 259).
		bool any = false;
		for (int8_t s : c.src)
			any = any || s != 0;
		if (any) {
			out += " U";
			for (int8_t s : c.src) {
				std::snprintf(b, sizeof(b), " %d", s);
				out += b;
			}
		}
		// (lot2012 restes2) " W": each voice's extra settings (VoiceExtra: own four,
		// filter, MODEL, VOICES, FOLD, SYMM, F.ENV, putVx), written only when one is
		// set; absent (a bank entry of before) = the plain voices, as before.
		bool vx = false;
		for (const VoiceX& w : c.vx)
			vx = vx || !w.plain();
		if (vx) {
			out += " W";
			putVx(out, c.vx);
		}
		putMore(out, c);
		return out;
	}
	/// What putClimate(), " U" and " W" leave out: " E <n> <voice>:<stage>:<what>:<value> ..."
	/// (what: the place of a lock, its condition; -1 the stage's condition; -2 its locks
	/// slide), " O <8 dB>" (soundDb), " Z <trim>". Each absent: none.
	static void putMore(std::string& out, const Climate& c) {
		std::string items;
		int n = 0;
		char b[48];
		auto put = [&](int v, int i, int what, int value) {
			std::snprintf(b, sizeof(b), " %d:%d:%d:%d", v, i, what, value);
			items += b;
			n++;
		};
		for (int v = 0; v < kVoices; v++)
			for (int i = 0; i < kStagesMax; i++) {
				const Stage& x = c.seq[v].st[i];
				if (x.cond != 0 && x.cond < core::kTrigConds)
					put(v, i, -1, x.cond);
				if (x.glide)
					put(v, i, -2, 1);
				int place = 0;
				for (int k = 0; k < kStageLocks; k++) {
					if (x.lockId[k] < 0 || (x.lockId[k] >= kLockIdsR2 && !pseudoLock(x.lockId[k])))
						continue;  // not written (putSeq)
					if (x.lockCond[k] && x.lockCond[k] < core::kTrigConds)
						put(v, i, place, x.lockCond[k]);
					place++;
				}
			}
		if (n) {
			std::snprintf(b, sizeof(b), " E %d", n);
			out += b;
			out += items;
		}
		bool db = false;
		for (float d : c.soundDb)
			db = db || d != 0.f;
		if (db) {
			out += " O";
			for (float d : c.soundDb) {
				std::snprintf(b, sizeof(b), " %.4g", static_cast<double>(d));
				out += b;
			}
		}
		if (c.trim != 1.f) {
			std::snprintf(b, sizeof(b), " Z %.5f", static_cast<double>(c.trim));
			out += b;
		}
	}
	/// One tag of putMore(). False: not one.
	static bool getMore(Reader& r, char tag, Climate& c) {
		if (tag == 'E') {
			const int n = static_cast<int>(r.i());
			for (int k = 0; k < n && r.ok; k++) {
				char w[40];
				r.word(w, sizeof(w));
				if (!w[0])
					break;
				int v = 0, i = 0, what = 0, value = 0;
				if (std::sscanf(w, "%d:%d:%d:%d", &v, &i, &what, &value) != 4 || v < 0 || v >= kVoices || i < 0 || i >= kStagesMax || value <= 0
				    || value >= core::kTrigConds)
					continue;
				Stage& x = c.seq[v].st[i];
				if (what == -1)
					x.cond = static_cast<uint8_t>(value);
				else if (what == -2)
					x.glide = true;
				else
					for (int q = 0, at = 0; q < kStageLocks; q++) {
						if (x.lockId[q] < 0)
							continue;
						if (at++ == what) {
							x.lockCond[q] = static_cast<uint8_t>(value);
							break;
						}
					}
			}
			return true;
		}
		if (tag == 'O') {
			for (float& d : c.soundDb) {
				const float x = r.f();
				d = r.ok && std::isfinite(x) ? x : 0.f;
			}
			return true;
		}
		if (tag == 'Z') {
			const float t = r.f();
			c.trim = r.ok && std::isfinite(t) ? clampf(t, levelmatch::Matcher::kGainMin, levelmatch::Matcher::kGainMax) : 1.f;
			return true;
		}
		return false;
	}
	static bool climateFromText(const char* text, Climate& c) {
		if (!text || std::strncmp(text, "ROSEEC ", 7) != 0)
			return false;
		Reader r{text + 7};
		int version = static_cast<int>(r.i());
		if (version < 1)
			return false;
		Climate in;
		getClimate(r, in, version);
		if (!r.ok)
			return false;
		char tag[4];
		for (r.word(tag, sizeof(tag)); r.ok && tag[0]; r.word(tag, sizeof(tag))) {
			if (tag[0] == 'U') {  // (ULTIME) its sources
				for (int8_t& s : in.src)
					s = static_cast<int8_t>(clampi(static_cast<int>(r.i()), 0, OS_COUNT - 1));
			}
			else if (tag[0] == 'W') {  // (lot2012 restes2) the voices' extra settings
				VoiceX w[kVoices];
				getVx(r, w);
				if (r.ok)
					for (int v = 0; v < kVoices; v++)
						in.vx[v] = w[v];
			}
			else if (!getMore(r, tag[0], in))
				break;  // a later ROSEE's
		}
		c = in;
		return true;
	}

	// --- the bank (User, core/UserBank.hpp): the climate as it plays ----------------
	Climate userSnap, userIn;
	/// Audio thread, User pressed: the climate as it plays now, into userSnap.
	void userCapture() {
		capture(userSnap);
		std::snprintf(userSnap.name, sizeof(userSnap.name), "%s", slot[climate].name);
	}
	/// Audio thread: a climate of the bank (userIn) plays now; Undo takes it back.
	void userApply() {
		keep("user climate loaded");
		morph.on = false;
		pending = -1;
		wake();  // an empty or a silent ROSEE plays it
		forgetAnchors();
		ultWait.op = 0;
		apply(userIn);
		guide.say("%s: hold empty = keep", userIn.name);
	}

	static constexpr int kSaveVersion = 2;  // 2 (2026-10-25): 32 stages, ties, locks; 1: 16 stages
	void save(std::string& out) const {
		char b[96];
		std::snprintf(b, sizeof(b), "ROSEE %d %d %d", kSaveVersion, selected, climate);
		out = b;
		for (int v = 0; v < kVoices; v++) {
			std::snprintf(b, sizeof(b), " V %u %d %d", st.seed[v], st.sound[v], run[v].muted ? 1 : 0);
			out += b;
			putSeq(out, st.seq[v]);
		}
		// (patterns32) " K <n>": the lists below hold n climates (absent: 8, a
		// patch of before); written only when B-D hold something.
		const int saved = savedClimates();
		if (saved > 8) {
			std::snprintf(b, sizeof(b), " K %d", saved);
			out += b;
		}
		for (int i = 0; i < saved; i++) {
			if (!user[i])
				continue;
			std::snprintf(b, sizeof(b), " C %d", i);
			out += b;
			putClimate(out, slot[i]);
		}
		// The cleared scenes, last (an older ROSEE stops reading at a tag it does not know).
		uint32_t emptyMask = (saved >= 32 ? 0xFFFFFFFFu : ((1u << saved) - 1u)) & ~usedClimates();
		bool emptyTag = emptyMask != 0;
		if (st.caught)
			for (int v = 0; v < kVoices; v++) {
				const Loop& l = run[v].caught;
				std::snprintf(b, sizeof(b), " L %d %lld %d", v, static_cast<long long>(l.len), l.n);
				out += b;
				for (int i = 0; i < l.n; i++) {
					const Played& p = l.ev[i];
					std::snprintf(b, sizeof(b), " %lld %d %.5g %.5g %d %.4g %.4g %d", static_cast<long long>(p.at), p.degree,
					              static_cast<double>(p.e.vel), static_cast<double>(p.e.dur), p.e.row, static_cast<double>(p.e.timbre),
					              static_cast<double>(p.e.grains), p.e.strike ? 1 : 0);
					out += b;
				}
			}
		// The RATE each climate was stored with (-1 = none), after what an older
		// ROSEE reads (it stops at a tag it does not know).
		out += " R";
		for (int i = 0; i < saved; i++) {
			std::snprintf(b, sizeof(b), " %d", climateRate[i]);
			out += b;
		}
		if (emptyTag) {
			std::snprintf(b, sizeof(b), " E %u", static_cast<unsigned>(emptyMask));
			out += b;
		}
		// (2026-11-05, the live batch) After what an older ROSEE reads: AUTO
		// STORE on (" A 1"; absent = off, a patch from before), the scenes that
		// hold a climate and no copy stored by hand (" N <mask>"), each copy
		// stored by hand that is not the climate itself (" H <i> <rate>
		// <climate>"), and an empty machine (" S": all scenes empty, silent).
		if (autoStore)
			out += " A 1";
		{  // (2026-11-05) SEND A x8, SEND B x8, the Duck's source, attack, hold, curve (" F"); absent: none, the duck of before
			const Kept::CoreFx d;
			if (std::memcmp(&d, &coreFx, sizeof(d)) != 0) {
				out += " F";
				auto put = [&](float v) {
					std::snprintf(b, sizeof(b), " %.5f", static_cast<double>(v));
					out += b;
				};
				for (float v : coreFx.sendA)
					put(v);
				for (float v : coreFx.sendB)
					put(v);
				for (float v : {coreFx.duckSource, coreFx.duckAttack, coreFx.duckHold, coreFx.duckCurve})
					put(v);
			}
			bool cd = false;  // (v1 coherence) SEND C x8, SEND D x8 (" G"); absent: nothing sent
			for (int v = 0; v < kVoices; v++)
				cd = cd || coreFx.sendC[v] != 0.f || coreFx.sendD[v] != 0.f;
			if (cd) {
				out += " G";
				for (float v : coreFx.sendC) {
					std::snprintf(b, sizeof(b), " %.5f", static_cast<double>(v));
					out += b;
				}
				for (float v : coreFx.sendD) {
					std::snprintf(b, sizeof(b), " %.5f", static_cast<double>(v));
					out += b;
				}
			}
		}
		uint32_t noHand = 0;
		std::string mine, theirs;
		auto more = [](const Climate& c) {  // what is written after " H": the filters, FOLD, the conditions, the slides, the levels
			std::string s;
			putVx(s, c.vx);
			putMore(s, c);
			return s;
		};
		for (int i = 0; i < saved; i++) {
			if (cleared[i])
				continue;
			if (!handHas[i]) {
				noHand |= 1u << i;
				continue;
			}
			mine.clear();
			theirs.clear();
			putClimate(mine, hand[i]);
			putClimate(theirs, slot[i]);
			// (r1, M3) The sources too (" U" writes them, but without " H" the
			// load would copy the climate's over them with storeHand).
			if (mine == theirs && handRate[i] == climateRate[i] && std::memcmp(hand[i].src, slot[i].src, sizeof(hand[i].src)) == 0
			    && more(hand[i]) == more(slot[i]))
				continue;
			std::snprintf(b, sizeof(b), " H %d %d", i, handRate[i]);
			out += b;
			out += mine;
		}
		if (noHand) {
			std::snprintf(b, sizeof(b), " N %u", static_cast<unsigned>(noHand));
			out += b;
		}
		if (resting && usedClimates() == 0)
			out += " S";
		// (FINAL) The final batch's settings, last (an older ROSEE stops at it):
		// " X <version 1> <written mask> <gridRate> <fxCut> <linkSide> <rackNrg>".
		{
			unsigned w = 0;
			for (int v = 0; v < kVoices; v++)
				w |= fin.written[v] ? 1u << v : 0u;
			std::snprintf(b, sizeof(b), " X 1 %u %d %.5f %d %d", w, fin.gridRate ? 1 : 0, static_cast<double>(fin.fxCut), fin.linkSide, fin.rackNrg);
			out += b;
		}
		saveUltime(out);  // (ULTIME) " U", after " X"
		// (ultime v2_b) " W <version 1> <GEN second in EXPERT>", last (an older ROSEE stops at it).
		out += ult.genSecond ? " W 1 1" : " W 1 0";
		// (r1) " Y <version 1> <GEN draws the timbre>", last (an older ROSEE stops at it).
		out += ult.gen.draw ? " Y 1 1" : " Y 1 0";
		saveR2(out);  // (r2) " Z", last (an older ROSEE stops at it)
		// (lot 0812B) " O <8 dB>": the level of the starting point the hand gave each
		// voice (State::soundDb); absent = none (a patch of before).
		bool anyDb = false;
		for (float d : st.soundDb)
			anyDb = anyDb || d != 0.f;
		if (anyDb) {
			out += " O";
			char num[24];
			for (float d : st.soundDb) {
				std::snprintf(num, sizeof(num), " %.4g", static_cast<double>(d));
				out += num;
			}
		}
		saveConds(out);  // (lot 0812D, verrous) " Q", last
		saveGlides(out);  // (lot 0812F, glisse) " J", last
		saveLockConds(out);  // (lot 1512, verrous) " T", last
		// (lot2012 rosee4) " D <version 1> <CHORD FOLLOW>", last; absent (OFF): not written.
		if (fin.chordFollow != CHF_OFF) {
			std::snprintf(b, sizeof(b), " D 1 %d", fin.chordFollow);
			out += b;
		}
		saveSoundDb(out);  // " B", last
		if (fin.velVol)  // (lot 30) " M <version 1> <the force sets the level>", last; absent: a patch of before
			out += " M 1 1";
	}
	/// " B <n> <where>:<voice>:<dB> ...": " O" of the climates (where 0..31) and of
	/// the hand's copies (100 + i). Absent: none (a patch of before).
	void saveSoundDb(std::string& out) const {
		std::string items;
		int n = 0;
		char b[40];
		auto put = [&](int where, const float* db) {
			for (int v = 0; v < kVoices; v++)
				if (db[v] != 0.f) {
					std::snprintf(b, sizeof(b), " %d:%d:%.4g", where, v, static_cast<double>(db[v]));
					items += b;
					n++;
				}
		};
		for (int i = 0; i < kClimates; i++) {
			put(i, slot[i].soundDb);
			put(100 + i, hand[i].soundDb);
		}
		if (!n)
			return;
		std::snprintf(b, sizeof(b), " B %d", n);
		out += b;
		out += items;
	}
	void loadSoundDb(Reader& r) {
		int n = static_cast<int>(r.i());
		for (int k = 0; k < n && r.ok; k++) {
			char w[40];
			r.word(w, sizeof(w));
			int where = 0, v = 0;
			float db = 0.f;
			if (std::sscanf(w, "%d:%d:%f", &where, &v, &db) != 3 || v < 0 || v >= kVoices || !std::isfinite(db))
				continue;
			float* to = where >= 0 && where < kClimates ? slot[where].soundDb : where >= 100 && where < 100 + kClimates ? hand[where - 100].soundDb : nullptr;
			if (to)
				to[v] = clampf(db, -30.f, 30.f);
		}
	}
	/// (lot 0812F, glisse, G2) " J <n> <where>:<voice>:<stage> ...": the stages
	/// whose locks slide, as " Q" (where -1 = what plays, 0..31 the climates,
	/// 100 + i the hand's copies). Absent: none (a patch of before).
	void saveGlides(std::string& out) const {
		std::string items;
		int n = 0;
		char b[32];
		auto put = [&](int where, const Sequence* seqs) {
			for (int v = 0; v < kVoices; v++)
				for (int i = 0; i < kStagesMax; i++)
					if (seqs[v].st[i].glide) {
						std::snprintf(b, sizeof(b), " %d:%d:%d", where, v, i);
						items += b;
						n++;
					}
		};
		put(-1, st.seq);
		for (int i = 0; i < kClimates; i++) {
			put(i, slot[i].seq);
			put(100 + i, hand[i].seq);
		}
		if (!n)
			return;
		std::snprintf(b, sizeof(b), " J %d", n);
		out += b;
		out += items;
	}
	void loadGlides(Reader& r) {
		int n = static_cast<int>(r.i());
		for (int k = 0; k < n && r.ok; k++) {
			char w[32];
			r.word(w, sizeof(w));
			int where = 0, v = 0, i = 0;
			if (std::sscanf(w, "%d:%d:%d", &where, &v, &i) != 3 || v < 0 || v >= kVoices || i < 0 || i >= kStagesMax)
				continue;
			Sequence* seqs = where == -1 ? st.seq : where >= 0 && where < kClimates ? slot[where].seq : where >= 100 && where < 100 + kClimates ? hand[where - 100].seq : nullptr;
			if (seqs)
				seqs[v].st[i].glide = true;
		}
	}
	/// (lot 0812D, verrous, G3) " Q <n> <where>:<voice>:<stage>:<condition> ...":
	/// the stages with a condition, of what plays (where -1), of the climates
	/// (0..31) and of the hand's copies (100 + i). Absent: none (a patch of before).
	void saveConds(std::string& out) const {
		std::string items;
		int n = 0;
		char b[32];
		auto put = [&](int where, const Sequence* seqs) {
			for (int v = 0; v < kVoices; v++)
				for (int i = 0; i < kStagesMax; i++)
					if (seqs[v].st[i].cond != 0 && seqs[v].st[i].cond < core::kTrigConds) {
						std::snprintf(b, sizeof(b), " %d:%d:%d:%d", where, v, i, seqs[v].st[i].cond);
						items += b;
						n++;
					}
		};
		put(-1, st.seq);
		for (int i = 0; i < kClimates; i++) {
			put(i, slot[i].seq);
			put(100 + i, hand[i].seq);
		}
		if (!n)
			return;
		std::snprintf(b, sizeof(b), " Q %d", n);
		out += b;
		out += items;
	}
	/// (lot 1512, verrous) " T <n> <where>:<voice>:<stage>:<lock place>:<condition> ...":
	/// the locks with a condition, as " Q" (where -1, 0..31, 100 + i). The place is
	/// the lock's among the stage's (a patch writes them in that order and reads
	/// them back in it). Absent: none (a patch of before).
	void saveLockConds(std::string& out) const {
		std::string items;
		int n = 0;
		char b[40];
		auto put = [&](int where, const Sequence* seqs) {
			for (int v = 0; v < kVoices; v++)
				for (int i = 0; i < kStagesMax; i++) {
					const Stage& x = seqs[v].st[i];
					int place = 0;
					for (int k = 0; k < kStageLocks; k++) {
						if (x.lockId[k] < 0 || (x.lockId[k] >= kLockIdsR2 && !pseudoLock(x.lockId[k])))
							continue;  // not written (putSeq)
						if (x.lockCond[k] && x.lockCond[k] < core::kTrigConds) {
							std::snprintf(b, sizeof(b), " %d:%d:%d:%d:%d", where, v, i, place, x.lockCond[k]);
							items += b;
							n++;
						}
						place++;
					}
				}
		};
		put(-1, st.seq);
		for (int i = 0; i < kClimates; i++) {
			put(i, slot[i].seq);
			put(100 + i, hand[i].seq);
		}
		if (!n)
			return;
		std::snprintf(b, sizeof(b), " T %d", n);
		out += b;
		out += items;
	}
	void loadLockConds(Reader& r) {
		int n = static_cast<int>(r.i());
		for (int k = 0; k < n && r.ok; k++) {
			char w[40];
			r.word(w, sizeof(w));
			int where = 0, v = 0, i = 0, place = 0, c = 0;
			if (std::sscanf(w, "%d:%d:%d:%d:%d", &where, &v, &i, &place, &c) != 5 || v < 0 || v >= kVoices || i < 0 || i >= kStagesMax || c <= 0
			    || c >= core::kTrigConds)
				continue;
			Sequence* seqs = where == -1 ? st.seq : where >= 0 && where < kClimates ? slot[where].seq : where >= 100 && where < 100 + kClimates ? hand[where - 100].seq : nullptr;
			if (!seqs)
				continue;
			Stage& x = seqs[v].st[i];
			for (int q = 0, at = 0; q < kStageLocks; q++) {
				if (x.lockId[q] < 0)
					continue;
				if (at++ == place) {
					x.lockCond[q] = static_cast<uint8_t>(c);
					break;
				}
			}
		}
	}
	void loadConds(Reader& r) {
		int n = static_cast<int>(r.i());
		for (int k = 0; k < n && r.ok; k++) {
			char w[32];
			r.word(w, sizeof(w));
			int where = 0, v = 0, i = 0, c = 0;
			if (std::sscanf(w, "%d:%d:%d:%d", &where, &v, &i, &c) != 4 || v < 0 || v >= kVoices || i < 0 || i >= kStagesMax || c < 0 || c >= core::kTrigConds)
				continue;
			Sequence* seqs = where == -1 ? st.seq : where >= 0 && where < kClimates ? slot[where].seq : where >= 100 && where < 100 + kClimates ? hand[where - 100].seq : nullptr;
			if (seqs)
				seqs[v].st[i].cond = static_cast<uint8_t>(c);
		}
	}
	/// (r2) " Z <version 2> <mutes on the bar> <GEN measures its level> <the trim
	/// of what plays> <the trims of the eight climates> <of the hand's copies>".
	void saveR2(std::string& out) const {
		char b[64];
		std::snprintf(b, sizeof(b), " Z 6 %d %d %.5f", r2.muteBar ? 1 : 0, r2.genLevel ? 1 : 0, static_cast<double>(st.trim));
		out += b;
		const int saved = savedClimates();  // (patterns32) as " K" said
		for (int i = 0; i < saved; i++) {
			std::snprintf(b, sizeof(b), " %.5f", static_cast<double>(slot[i].trim));
			out += b;
		}
		for (int i = 0; i < saved; i++) {
			std::snprintf(b, sizeof(b), " %.5f", static_cast<double>(hand[i].trim));
			out += b;
		}
		// (r2, P1) version 3: the voices' extra settings, of what plays, of the climates, of the hand's copies.
		putVx(out, st.vx);
		for (int i = 0; i < saved; i++)
			putVx(out, slot[i].vx);
		for (int i = 0; i < saved; i++)
			putVx(out, hand[i].vx);
		out += r2.dewWarm ? " 1" : " 0";  // (lot0712) version 6: Morning dew's ENERGY (1 = 0.3, a new ROSEE)
	}
	/// Eight voices: "<filter> <cutoff> <resonance> <n own settings> (<source> <k> <value>) x n".
	static void putVx(std::string& out, const VoiceX* x) {
		char b[64];
		for (int v = 0; v < kVoices; v++) {
			int n = 0;
			for (int s = 0; s < OS_COUNT; s++)
				for (int j = 0; j < 4; j++)
					n += x[v].own[s][j] >= 0.f;
			for (float f : x[v].lyra)  // (lot 0412)
				n += f >= 0.f;
			for (float f : x[v].bank) n += f != 0.f;
			n += x[v].model != 0.f;  // (lot2012 filtres3)
			n += (x[v].vmode != 0.f) + (x[v].fold != 0.f) + (x[v].fsym != 0.f) + (x[v].fenv != 0.f) + (x[v].glide != 0.f);  // (lot2012 rosee2; rosee3 + GLIDE)
			n += x[v].sent[0] != 0.f ? 6 : 0;  // (lot2012 rosee5) the table ATELIER sent
			for (int k = 0; k < DS_COUNT; k++)  // (lot14)
				n += x[v].dew[k] != kVxDefs[VX_DEW + k].def;
			for (int k = 0; k < core::shape::SH_COUNT; k++)  // (29/12)
				n += x[v].shape.v[k] != core::shape::kDefs[k].def;
			std::snprintf(b, sizeof(b), " %d %.5f %.5f %d", static_cast<int>(x[v].filt), static_cast<double>(x[v].cut), static_cast<double>(x[v].res), n);
			out += b;
			for (int s = 0; s < OS_COUNT; s++)
				for (int j = 0; j < 4; j++)
					if (x[v].own[s][j] >= 0.f) {
						std::snprintf(b, sizeof(b), " %d %d %.5f", s, j, static_cast<double>(x[v].own[s][j]));
						out += b;
					}
			// (lot 0412) LYRA's Delay, Dist, Hyper: source OS_LYRA, k 4..6 (skipped by a reader of before).
			for (int k = 0; k < LF_COUNT; k++)
				if (x[v].lyra[k] >= 0.f) {
					std::snprintf(b, sizeof(b), " %d %d %.5f", static_cast<int>(OS_LYRA), 4 + k, static_cast<double>(x[v].lyra[k]));
					out += b;
				}
			// (lot2012 filtres3) The filter's MODEL: source -1, k 0 (skipped by a reader of before; absent = ORIG).
			if (x[v].model != 0.f) {
				std::snprintf(b, sizeof(b), " -1 0 %d", static_cast<int>(x[v].model));
				out += b;
			}
			// (lot2012 rosee2) VOICES, FOLD, SYMM, F.ENV: source -1, k 1..4 (absent = 0: POLY, no fold).
			const float more[5] = {x[v].vmode, x[v].fold, x[v].fsym, x[v].fenv, x[v].glide};  // (lot2012 rosee3) + GLIDE: k 5
			for (int k = 0; k < 5; k++)
				if (more[k] != 0.f) {
					std::snprintf(b, sizeof(b), " -1 %d %.5f", k + 1, static_cast<double>(more[k]));
					out += b;
				}
			// (lot2012 rosee5) The table ATELIER sent: source -1, k 6..11, to the float (absent = none).
			if (x[v].sent[0] != 0.f)
				for (int k = 0; k < 6; k++) {
					std::snprintf(b, sizeof(b), " -1 %d %.9g", 6 + k, static_cast<double>(x[v].sent[k]));
					out += b;
				}
			// (lot14) The settings of Dew.hpp: source -1, k 12..19 (skipped by a reader of before; absent = at rest).
			for (int k = 0; k < DS_COUNT; k++)
				if (x[v].dew[k] != kVxDefs[VX_DEW + k].def) {
					std::snprintf(b, sizeof(b), " -1 %d %.5f", 12 + k, static_cast<double>(x[v].dew[k]));
					out += b;
				}
			for (int j = 0; j < BANK_CTLS; ++j)
				if (x[v].bank[j] != 0.f) {
					std::snprintf(b, sizeof(b), " -3 %d %.9g", j, static_cast<double>(x[v].bank[j]));
					out += b;
				}
			// (29/12) Its shape: source -2, k = shape::Ctl, whose order never changes (skipped by a reader of before; absent = at rest).
			for (int k = 0; k < core::shape::SH_COUNT; k++)
				if (x[v].shape.v[k] != core::shape::kDefs[k].def) {
					std::snprintf(b, sizeof(b), " -2 %d %.5f", k, static_cast<double>(x[v].shape.v[k]));
					out += b;
				}
		}
	}
	static void getVx(Reader& r, VoiceX* x) {
		for (int v = 0; v < kVoices && r.ok; v++) {
			VoiceX w;
			w.filt = static_cast<float>(clampi(static_cast<int>(r.i()), 0, VF_COUNT - 1));
			w.cut = clampf(r.f(), 0.f, 1.f);
			w.res = clampf(r.f(), 0.f, 1.f);
			int n = clampi(static_cast<int>(r.i()), 0, OS_COUNT * 4 + LF_COUNT + 12 + DS_COUNT + 64 + BANK_CTLS);  // (29/12) + its shape  // (lot14)  // (lot2012 rosee5) + the table sent (6)  // (lot2012 rosee3) + GLIDE (lot2012 rosee2) + VOICES, FOLD, SYMM, F.ENV  // (lot 0412) + LYRA's three (lot2012 filtres3) + MODEL
			for (int k = 0; k < n && r.ok; k++) {
				int s = static_cast<int>(r.i()), j = static_cast<int>(r.i());
				float val = r.f();
				if (s >= 0 && s < OS_COUNT && j >= 0 && j < 4 && std::isfinite(val))
					w.own[s][j] = clampf(val, 0.f, 1.f);
				else if (s == OS_LYRA && j >= 4 && j < 4 + LF_COUNT && std::isfinite(val))  // (lot 0412)
					w.lyra[j - 4] = clampf(val, 0.f, 1.f);
				else if (s == -3 && j >= 0 && j < BANK_CTLS && std::isfinite(val))
					w.bank[j] = clampf(val, 0.f, j == MAIN ? RECEIVED + kReceived : j == BANK ? kReceived : j < CHAIN ? 1.f : 65535.f);
				else if (s == -2) {  // (29/12)
					if (j >= 0 && j < core::shape::SH_COUNT)
						w.shape.v[j] = core::shape::clampCtl(j, val);
				}
				else if (s == -1 && j == 0)  // (lot2012 filtres3) the filter's MODEL
					w.model = static_cast<float>(core::ownFilterModel(val));
				else if (s == -1 && j == 5 && std::isfinite(val))  // (lot2012 rosee3) GLIDE
					w.glide = clampf(val, 0.f, kVxDefs[VX_GLIDE].max);
				else if (s == -1 && j >= 6 && j < 12 && std::isfinite(val))  // (lot2012 rosee5) the table sent
					w.sent[j - 6] = val;
				else if (s == -1 && j >= 12 && j < 12 + DS_COUNT && std::isfinite(val)) {  // (lot14)
					const ParamDef& d = kVxDefs[VX_DEW + j - 12];
					w.dew[j - 12] = clampf(stepped(d) ? std::round(val) : val, d.min, d.max);
				}
				else if (s == -1 && j >= 1 && j <= 4 && std::isfinite(val)) {  // (lot2012 rosee2)
					if (j == 1)
						w.vmode = static_cast<float>(clampi(static_cast<int>(std::lround(val)), 0, VM_COUNT - 1));
					else if (j == 2)
						w.fold = clampf(val, 0.f, 1.f);
					else if (j == 3)
						w.fsym = clampf(val, -1.f, 1.f);
					else
						w.fenv = clampf(val, -1.f, 1.f);
				}
			}
			x[v] = w;
		}
	}
	void loadR2(Reader& r) {
		int ver = static_cast<int>(r.i());
		if (ver >= 1)
			r2.muteBar = r.i() != 0;
		if (ver >= 2) {
			auto trim = [&] {
				float t = r.f();
				return std::isfinite(t) ? clampf(t, levelmatch::Matcher::kGainMin, levelmatch::Matcher::kGainMax) : 1.f;
			};
			r2.genLevel = r.i() != 0;
			st.trim = trim();
			for (int i = 0; i < loadCount; i++)  // (patterns32) as " K" said (8: a patch of before)
				slot[i].trim = trim();
			for (int i = 0; i < loadCount; i++)
				hand[i].trim = trim();
			trimsCurrent = ver >= 4;
			// (crash test, 17/11) Version 4: GEN matches a lower target (kGenLufs);
			// the trims GEN measured before come down by as much.
			if (ver < 4) {
				auto down = [](float& t) {
					if (t != 1.f)
						t = clampf(t * kGenBefore, levelmatch::Matcher::kGainMin, levelmatch::Matcher::kGainMax);
				};
				down(st.trim);
				for (int i = 0; i < loadCount; i++) {
					down(slot[i].trim);
					down(hand[i].trim);
				}
			}
			// (FIX2) Version 5: the master +5 dB (kTrim). A trim GEN measured
			// (neither 1 nor a factory climate's) comes down by as much: the GEN
			// stays where it was, the climates come up.
			if (ver < 5) {
				auto genDown = [&](float& t, const char* name) {
					int f = factoryNamed(name);
					if (t == 1.f || (f >= 0 && std::fabs(t - climateTrim(f)) < 1e-3f))
						return;
					t = clampf(t * kTrimLift, levelmatch::Matcher::kGainMin, levelmatch::Matcher::kGainMax);
				};
				bool stGen = st.trim != 1.f && std::fabs(st.trim - slot[climate].trim) > 1e-3f;
				float stWas = st.trim;
				for (int i = 0; i < loadCount; i++) {
					float was = slot[i].trim;
					genDown(slot[i].trim, slot[i].name);
					if (i == climate && !stGen && std::fabs(stWas - was) < 1e-3f)
						st.trim = slot[i].trim;
					genDown(hand[i].trim, hand[i].name);
				}
				if (stGen)
					st.trim = clampf(st.trim * kTrimLift, levelmatch::Matcher::kGainMin, levelmatch::Matcher::kGainMax);
			}
			trimNow = st.trim;
		}
		if (ver >= 3) {  // (r2, P1)
			getVx(r, st.vx);
			for (int i = 0; i < loadCount; i++)
				getVx(r, slot[i].vx);
			for (int i = 0; i < loadCount; i++)
				getVx(r, hand[i].vx);
		}
		if (ver >= 6)  // (lot0712) absent: 0.15, as before
			r2.dewWarm = r.i() != 0;
	}
	/// False when the text is not ROSÉE's: nothing is changed then.
	bool load(const char* text) {
		if (!text || std::strncmp(text, "ROSEE ", 6) != 0)
			return false;
		// (corr flux F3, analyse finale G37) a patch or a set put in place: the Undo of
		// before does not reach into it (an Undo just after a recall gave the old set back).
		undo.clear();
		Reader r{text + 6};
		int version = static_cast<int>(r.i());
		if (version < 1)
			return false;
		selected = clampi(static_cast<int>(r.i()), 0, kVoices - 1);
		climate = clampi(static_cast<int>(r.i()), 0, kClimates - 1);
		bool caught = false;
		loadVoice = 0;
		loadCount = 8;  // (patterns32) " K" says more
		for (int i = 0; i < kClimates; i++) {
			cleared[i] = i >= 8;  // (patterns32) B-D empty unless the text holds them
			user[i] = false;
			if (i >= 8)
				slot[i] = Climate();
			else  // (corr 2212) A1-A8 not in the text = the factory's (a set recalled kept the ones of before)
				factoryClimate(i, slot[i], r2.dewWarm);
		}
		ultWait.op = 0;  // (corr 2212) nothing of the patch before waits, glides or is retouched
		morph.on = false;
		pending = -1;
		genValid = false;
		// (2026-11-05) A patch from before: AUTO STORE off, playing as it was
		// saved (not silent), each climate its own copy stored by hand.
		autoStore = false;
		resting = false;
		fin = Fin::before();  // (FINAL) a patch without " X": the settings of before
		ultBefore();  // (ULTIME) a patch without " U": the layout, the gesture, the sources of before
		r2 = R2::before();  // (r2) a patch without " Z": the gestures of before
		mutesAsked.clear();
		energyRef();  // (an2212 robot) the level held along ENERGY: measured again on this climate (6 to 12 dB under for good after a solo)
		curMs = 0.f;
		coreFx = Kept::CoreFx();  // (an2212 robot) no " F" / " G" = nothing sent: the sends of the set before stayed
		for (int v = 0; v < kVoices; v++) {  // (an2212 robot) neither the solos, the freezes nor the loops caught of before
			run[v].solo = run[v].latched = false;  // (a voice soloed kept the others of the set recalled silent)
			freeze(v, false);
			run[v].frozen = false;
			run[v].caught.clear();
		}
		st.trim = trimNow = 1.f;  // (r2) no trim (" Z" brings them)
		st.drawn = drawnDone = 0;
		trimsCurrent = false;
		levelStop();
		for (int i = 0; i < kClimates; i++)
			slot[i].trim = hand[i].trim = 1.f;
		for (int v = 0; v < kVoices; v++) {  // (r2, P1) none of the voices' extra settings
			st.vx[v] = VoiceX();
			for (int i = 0; i < kClimates; i++)
				slot[i].vx[v] = hand[i].vx[v] = VoiceX();
		}
		uint32_t noHand = 0;
		bool handRead[kClimates] = {};
		for (bool& h : handHas)
			h = false;
		for (int8_t& x : climateRate)
			x = -1;  // a patch from before RATE: no climate changes it
		while (r.ok) {
			char tag[4];
			r.word(tag, sizeof(tag));
			if (!tag[0])
				break;
			if (tag[0] == 'V') {
				// The voices, in order.
				int v = loadVoice;
				if (v >= kVoices)
					return false;
				st.seed[v] = static_cast<uint32_t>(r.ll());
				st.sound[v] = static_cast<int8_t>(clampi(static_cast<int>(r.i()), -1, S_COUNT - 1));
				st.soundDb[v] = 0.f;  // (lot 0812B) " O" after, if any
				run[v].muted = r.i() != 0;
				getSeq(r, st.seq[v], version);
				run[v].brain = -1;
				loadVoice++;
			}
			else if (tag[0] == 'K')  // (patterns32) the lists hold n climates
				loadCount = clampi(static_cast<int>(r.i()), 8, kClimates);
			else if (tag[0] == 'R') {
				for (int i = 0; i < loadCount; i++)
					climateRate[i] = static_cast<int8_t>(clampi(static_cast<int>(r.i()), -1, core::kRates - 1));
			}
			else if (tag[0] == 'C') {
				int i = clampi(static_cast<int>(r.i()), 0, kClimates - 1);
				getClimate(r, slot[i], version);
				user[i] = true;
				if (i >= 8)
					cleared[i] = false;  // (patterns32) a climate of B-D (" E" after says if it is empty)
			}
			else if (tag[0] == 'L') {
				int v = clampi(static_cast<int>(r.i()), 0, kVoices - 1);
				Loop& l = run[v].caught;
				l.clear();
				l.len = std::max<long long>(1, r.ll());
				l.pos = 0.0;
				l.bpm = 0.f;
				int n = static_cast<int>(r.i());
				for (int i = 0; i < n && r.ok; i++) {
					Played p;
					p.at = r.ll();
					p.degree = static_cast<int>(r.i());
					p.e.vel = r.f();
					p.e.dur = r.f();
					p.e.row = static_cast<int8_t>(r.i());
					p.e.timbre = r.f();
					p.e.grains = r.f();
					p.e.strike = r.i() != 0;
					if (l.n < kLoopMax)
						l.ev[l.n++] = p;
				}
				l.next = 0;
				l.on = true;
				caught = true;
			}
			else if (tag[0] == 'E') {
				uint32_t m = static_cast<uint32_t>(r.ll());
				for (int i = 0; i < loadCount; i++)
					cleared[i] = ((m >> i) & 1u) != 0;
			}
			else if (tag[0] == 'A')
				autoStore = r.i() != 0;
			else if (tag[0] == 'F') {  // (2026-11-05)
				for (float& v : coreFx.sendA)
					v = clampf(r.f(), 0.f, 1.f);
				for (float& v : coreFx.sendB)
					v = clampf(r.f(), 0.f, 1.f);
				coreFx.duckSource = 0.f;
				r.f();
				coreFx.duckAttack = clampf(r.f(), 0.f, 1.f);
				coreFx.duckHold = clampf(r.f(), 0.f, 1.f);
				coreFx.duckCurve = clampf(r.f(), 0.f, 1.f);
			}
			else if (tag[0] == 'G') {  // (v1 coherence) SEND C x8, SEND D x8
				for (float& v : coreFx.sendC)
					v = clampf(r.f(), 0.f, 1.f);
				for (float& v : coreFx.sendD)
					v = clampf(r.f(), 0.f, 1.f);
			}
			else if (tag[0] == 'N')
				noHand = static_cast<uint32_t>(r.ll());
			else if (tag[0] == 'H') {
				int i = clampi(static_cast<int>(r.i()), 0, kClimates - 1);
				handRate[i] = static_cast<int8_t>(clampi(static_cast<int>(r.i()), -1, core::kRates - 1));
				hand[i] = slot[i];  // its insert (the climate's: the patch keeps that one)
				getClimate(r, hand[i], version);
				handHas[i] = handRead[i] = true;
			}
			else if (tag[0] == 'S')
				resting = true;
			else if (tag[0] == 'Q')  // (lot 0812D, verrous) the conditions of the stages
				loadConds(r);
			else if (tag[0] == 'J')  // (lot 0812F, glisse) the stages whose locks slide
				loadGlides(r);
			else if (tag[0] == 'T')  // (lot 1512, verrous) the conditions of the locks
				loadLockConds(r);
			else if (tag[0] == 'D') {  // (lot2012 rosee4) CHORD FOLLOW
				if (r.i() >= 1)
					fin.chordFollow = clampi(static_cast<int>(r.i()), 0, CHF_COUNT - 1);
			}
			else if (tag[0] == 'B')
				loadSoundDb(r);
			else if (tag[0] == 'M') {  // (lot 30)
				if (r.i() >= 1)
					fin.velVol = r.i() != 0;
			}
			else if (tag[0] == 'O') {  // (lot 0812B) the level of the starting points the hand gave
				for (float& d : st.soundDb)
					d = clampf(r.f(), -30.f, 30.f);
			}
			else if (tag[0] == 'U')  // (ULTIME)
				loadUltime(r);
			else if (tag[0] == 'W') {  // (ultime v2_b) absent: GEN last in EXPERT's PAS
				if (r.i() >= 1)
					ult.genSecond = r.i() != 0;
				nav = core::TabNav();
			}
			else if (tag[0] == 'Y') {  // (r1) absent: GEN recombines the factory's sounds only
				if (r.i() >= 1)
					ult.gen.draw = r.i() != 0;
			}
			else if (tag[0] == 'Z')  // (r2) absent: R2::before()
				loadR2(r);
			else if (tag[0] == 'X') {  // (FINAL)
				int ver = static_cast<int>(r.i());
				if (ver >= 1) {
					unsigned w = static_cast<unsigned>(r.ll());
					for (int v = 0; v < kVoices; v++)
						fin.written[v] = ((w >> v) & 1u) != 0;
					fin.gridRate = r.i() != 0;
					fin.fxCut = clampf(r.f(), 0.f, 1.f);
					fin.linkSide = clampi(static_cast<int>(r.i()), 0, LS_COUNT - 1);
					fin.rackNrg = clampi(static_cast<int>(r.i()), 0, 1);
				}
			}
			else
				break;
		}
		// (lot0712) Morning dew in scene 1 is not in the text (a factory climate):
		// its ENERGY as the patch had it (0.15 for a patch of before).
		if (!user[0] && std::strncmp(slot[0].name, climateRecipe(0).name, 15) == 0)
			slot[0].g[G_WEATHER] = factoryWeather(0, r2.dewWarm);
		retrofitTrims();
		for (int i = 8; i < kClimates; i++)  // (patterns32) B-D: what the text holds, else empty
			if (!user[i])
				cleared[i] = true;
		for (int i = 0; i < kClimates; i++)
			if (!handRead[i] && !cleared[i] && !((noHand >> i) & 1u))
				storeHand(i);
		loadVoice = 0;
		// In 1.7 an untouched voice saved sound zero (DROP) with the
		// blank panel and no preset trim. Its neutral decay is 40%, not
		// DROP's 20%. Resolve once so moving Decay still acts continuously.
		for (int v = 0; v < kVoices; ++v) {
			const float* p = vk(v);
			if (st.sound[v] == S_DROP && st.soundDb[v] == 0.f &&
			    p[V_DECAY] == kVoiceParams[V_DECAY].def && p[V_GRAINS] == kVoiceParams[V_GRAINS].def &&
			    p[V_RISE] == kVoiceParams[V_RISE].def)
				st.sound[v] = -1;
		}
		st.caught = caught;
		reloadPending = false;
		return true;
	}
	int loadVoice = 0;
	int loadCount = 8;  // (patterns32) the climates in the lists of the text being read (" K")
	/// (patterns32) How many climates the text lists: the eight of before
	/// always, more only up to the last of B-D that holds something.
	int savedClimates() const {
		int n = 8;
		for (int i = 8; i < kClimates; i++)
			if (user[i] || !cleared[i] || handHas[i] || climateRate[i] >= 0 || chain.chained(i) || i == climate)
				n = i + 1;
		return n;
	}
};

// --- the Rack params of the module ------------------------------------------------------
// The table (Params.hpp), then RATE (core/Rate.hpp), then the controls added
// with the charter (ExtParam), in that order, never moved. The Device pages
// are the surface's own (the eight tabs above, kTabs / kPageSlots).
namespace device {

constexpr int kRateParam = kParamCount;
// Then the amounts of MOD 1-4 (core/ModIn.hpp), added at the end.
constexpr int kRackParams = kParamCount + 1 + E_COUNT + core::kModIns + SX_COUNT;  // (2026-11-05, son) + the space's settings
static_assert(extId(E_COUNT - 1) == kModAmtId - 1, "the extra controls come after RATE, the amounts after them");

}  // namespace device

}  // namespace pushrosee
