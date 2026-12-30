#pragma once
// Push SPORE: an original bass machine, designed for the Push first. Pure
// C++17, no Rack header: tests/test_racine.cpp drives it with the host
// compiler.
//
// The sound is Engine.hpp (two bands, two sounds, the morph, an LFO a sound)
// over Bodies.hpp (nineteen families, each the engine of a replica through a
// thin adapter); the lines are Sequencer.hpp, Lines.hpp; the factory patches
// Patches.hpp.
//
// THE SOUND EDITED, A or B: In = A, Out = B (the two buttons under Device and
// Browse; lit = the one edited, dim = the other). Shift + In = B copied into
// A, Shift + Out = A copied into B (Undo takes it back). The display always
// names it: "A:REESE KEYS", "B:FM FILTER". Everything that turns a control of
// a sound (the encoders of the views, the Device pages, the SOUND pads)
// turns the sound edited; the touch strip stays the morph A -> B: A<>B, the
// dose of the two sounds (2026-10-26: once named ENERGY; the header says it,
// "A70 B30", when B is in; the panel's morph bar sets it with the mouse).
// In short: In / Out = edit A / B; the strip = the dose A<>B.
//
// Four views, on the buttons Core leaves to the instrument (the common
// charter of the original machines):
//   Note = KEYS the 64 pads are a keyboard in the mood, laid out like Keys (one
//               pad right = the next note, one row up = three notes higher),
//               bottom left = the root in octave 1. One note at a time, by the
//               priority chosen (last, lowest, highest); a key pressed over
//               another one slides (LEGATO), as on a 303. Hard = accent,
//               pressure = what PRESS TO says (the filter at first).
//               Row above the pads: LATCH, PRIO, LEGATO, ROLL, FIGURE, SEQ,
//               TRANSP, PRESS.
//   Clip = STEP the grammar of every machine (the unified charter, § 3;
//               core/StepGrammar.hpp): rows 8-5 = the 32 steps of the page
//               (row 8 = steps 1-8, read like a text; two pages for 64), rows
//               4-1 = a keyboard in the mood laid out as KEYS (the note of the
//               pen, of the step held, of step record). Row above the pads,
//               no step held: PAGE <, PAGE >, LEN -, LEN + (Shift: 16), REST,
//               TIE, OCT -, OCT +; a step held: COND <, COND >, PROB <,
//               PROB >, RATCH <, RATCH >, EARLY, LATE. Tap an empty step = a
//               note (the pen, at the pad's velocity), a short tap on a note =
//               erased, Shift + step = a soft note (velocity 40) or back to
//               100, Fixed Length + step = the last step, Duplicate + a step +
//               another = copied, Delete + step = cleared, a step held + a step
//               further = the note tied up to there, Accent with a step held =
//               its accent. (lot 1512) A step held, then Fixed Length + the
//               encoder of a locked setting = that lock's condition (COND's
//               list; VEL / RATCH: the step's own as a lock with a condition);
//               line 4 says it under the encoder. No step held: the eight encoders are the notes of
//               the eight steps of the cursor's row, one degree of the mood a
//               turn, Shift = an octave (a rest becomes the note of the pen;
//               clock stopped, the note is heard). A step held: the encoders
//               are its attributes NOTE VEL LENGTH PROB COND MICRO RATCH
//               SLIDE. Locks: Device, a step held + an encoder of a tab
//               (eight a step; Delete too = that lock off). Record with the
//               clock stopped = STEP RECORD: each key writes the cursor's step
//               and goes to the next, REST and TIE too ("STEP REC > step 5").
//               The colours of every machine: brightness = velocity, lighter =
//               accent, the hue turned = locked, pulsing = a condition, half
//               bright = tied or slid into, white = the playhead.
//   Track = PATTERNS left half: a keyboard that transposes the line that
//               plays; right half: the 24 typical lines (rows 8-3) and the 8
//               scenes (rows 2-1). Row: STOP, COPY (the line into the scene's
//               pattern, to edit it in STEP), T-LATCH, SYNC (bar / beat), SEQ.
//   Device = the eight tabs of every machine (core/Tabs.hpp), drawn by SPORE
//               (Instrument::ownDevicePages, deviceTabs): SOURCE (1/2 the
//               body, 2/2 the SUB), FILTRE, AMPLI, FX (echo, glue, the duck:
//               SC IN or the side-chain bus), MOD (the LFO, the pressure), PAS
//               (length, gate, roll, transposition, mutate, follow, fill;
//               2/2 GEN, the bass line generator), MACHINE (volume, A<>B,
//               the scene MORPH, RATE, priority, legato, AUTO STORE), + = SOUND. The row above the pads is the tabs (lit =
//               the one shown), line 4 names them, the header names the tab
//               ("FILTRE", "SOURCE 2/2"); Device again = the next sub-page of
//               the tab, Add Effect = FX. In / Out changes the sound under the
//               same tab. The pads stay those of the view (the steps from
//               STEP: hold one and turn = its lock), except on "+" SOUND: rows
//               8-7 the sixteen families of the sound edited (the other
//               sound's dim in its own colour), row 6 its filter (six pads),
//               FAM INIT and PH RESET, row 5 the morph in eight places, rows
//               4-1 a keyboard to hear. Shift held (2026-11-02): rows 8-7
//               the second page of the families (CZ PD, WEST, X-MOD), row 6
//               the eight other filters (JUPITER PROPHET POLYSIX ODYSSEY
//               LOPASS G FORMANT HP 24 BANDPASS), lit as the first page.
// The first line of the display is the header of every machine:
// "SPORE  A:REESE  CLIP P1  /2 REC"; line 4 names the row above the pads.
// The scene buttons are the eight scenes, always: scene n = pattern n with
// the two sounds stored there. Tap = there on the next bar (the sounds glide
// over MORPH bars, the first page of Device); Shift + tap = now; hold = store
// what plays (an empty scene or the pattern edited, never over another
// filled one: core/SceneHold.hpp); Delete / Duplicate + scene = clear /
// copy. They are the column
// of SPORE in Push Session. While Repeat is held: the rate of the roll.
// AUTO STORE (2026-10-27, as on Elektron machines; Device > MACHINE, encoder
// 7, on the panel's editor too): each scene remembers the state it was left
// in. Whatever changes the scene (a tap, Shift + tap, Push Session, the
// panel, a transition), the scene left first keeps what it played (the two
// sounds and the controls, the insert, GEN's settings; its pattern is live
// already), then the new one is recalled as before: "SCENE 2 kept > SCENE
// 3". A scene never stored keeps the sound that plays when it arrives, and
// has its own from the moment it is left. The scene that plays tapped again:
// kept, its pattern from its first step, its sound as it is ("SCENE 2 kept >
// from the top"). Left while it glides in (MORPH bars): it keeps where it was
// going, with what the hand turned since the glide's last tick. A, B dose
// (A<>B), VOLUME and MORPH are stored but never recalled, as before. Undo
// takes the recall and the keeping back in one step. Hold = store at once
// stays. On for a new SPORE; a patch saved before it loads with AUTO STORE
// off, so it plays as it was saved ("autoStore" in the patch; Undo takes a
// switch back).
// The touch strip is A<>B, the morph A -> B (it stays where it is left);
// Shift + strip = (v2-spore) DIVE / RISE: down to two octaves under, up to an
// octave over, springing back (RACINE's two semitones were a bass's bend).
// (lot0312) THEREMIN in A or B: the strip is the pitch hand (bottom = the
// pad's note, top = RANGE octaves over it, continuous; it stays where it is
// left, a pad pressed without the strip starts from its note again), the
// pads' pressure the volume hand (HAND: how much), SNAP draws the pitch to
// Core's scale (LIBRE .. CALE); Shift + strip is then A<>B.
// Everywhere else: the encoders are the eight FILTER controls of the sound
// edited: Cutoff, Reso, Env Amt, Decay, Accent, Drive, Sub Lvl, Glide; the touch
// strip is the morph A -> B and stays where it is left; Repeat held = the roll
// (scene buttons = its rate; let go with Shift down: it stays); Accent =
// every note accented; Octave = the keyboard; Record = the keys written into
// the pattern that plays; Fixed Length + step = the last step; Double = the
// pattern twice; Quantize = the micro-timing of the pattern back on the grid;
// New = MUTATE (anchored: Delete + New = back, below); Shift + New = GEN (below); Browse = the 56 factory patches, seven pages by style (a load puts the patch's line
// in the pattern edited, and says so: Undo takes it back); User = save the
// two sounds and the pattern edited in the bank (Browse, User = that page);
// Undo = sixteen levels (a scene recalled, a patch loaded, a step written,
// a gesture of an encoder...), Shift + Undo = redo.
// RATE (core/Rate.hpp): SPORE plays its own time, Core's at one of eight
// rates (1/4 TIME ... NORMAL ... QUAD): Double held + scene button, or the
// OUTPUT page of Device, encoder 2, next to MORPH. The sequencer, the lines
// and the roll follow it; a scene still lands on Core's bar (its sounds glide
// over MORPH bars of Core) and brings the RATE it was stored with. Off NORMAL
// the badge is at the end of the first block ("A:REESE KEYS /2").
// THE ASSIGNABLE JACKS (core/ModIn.hpp, SPORE the pilot of the seven
// machines): four MOD inputs, each with its amount knob (-100 % ... +100 %,
// +50 % by default), add their CV to any control of the eight tabs, of sound A
// or of sound B ("A:CUTOFF", "B:LFODEPTH", "VOLUME"), without moving it: +5 V
// at +100 % = the whole travel, the sum kept in the control's range. Two CV
// OUT give what is chosen: LFO (A's and B's as the morph mixes them), ENERGY,
// MORPH (the progress of a scene gliding in, 0 V at rest), FILT ENV, AMP ENV,
// PITCH (1 V/oct), GATE, ACCENT, or any control as it plays. Device > MOD has
// three sub-pages: 1/3 the LFO and the pressure, 2/3 CV IN (encoders 1-4 = the
// target of MOD 1-4 in the order of the tabs, 5-8 = their amounts), 3/3 CV OUT
// (encoders 1-2 = the source of CV OUT 1-2, 3-4 = their volts). On CV IN and
// CV OUT the pads of row 8 under the encoders are LEARN (lit = cabled,
// blinking = learning): tap, then turn any control in any tab (its value does
// not move) = the target ("MOD 1 > FILTRE:A:CUTOFF"); tap again = off; Delete
// + pad = cleared. A modulated control shows its value as it plays, '~' in
// front; the header gets MOD. Right-click a jack on the panel = the same
// choice, tab -> control. Saved with the patch ("modIn", "cvOut", by key),
// Undo takes a change of target back; the scenes and the bank of the machine
// never touch it.
// THE STEPS ON THE PANEL (2026-10-25): the grid of 64 steps of the Rack panel
// is the pattern edited, and it can be edited with the mouse, by the grammar
// of the steps: a click on an empty step = the note of the pen, on a note (or
// a tie) = erased; Shift + click = a soft note (velocity 40) or back to 100,
// as Shift + step (2026-10-26, the grammar of FORET and CANOPEE); Alt + click
// = the last step (the length); the wheel =
// its note a degree (Shift: an octave); right click = a menu (the note in the
// mood and its octave, accent, slide, tie, rest, velocity, probability,
// condition, ratchet, the last step here, the page on the Push). The panel
// only asks (PanelEdit, a queue); the surface edits on the audio thread
// (takePanelEdits), each edit an entry of the Undo.
// THE PITCH SHOWS (as on CANOPEE): in Clip the steps take the colour of their
// register (kHueLow red under the octave of the root, kHueA amber in it,
// kHueHigh yellow above; brightness = velocity, the hue turned = a lock, as
// everywhere); the keyboard (rows 4-1, and the 64 pads of Note) lights in
// cyan (kHueLive) the note the sequencer plays, live, and the note of the
// step held lighter; the display names the notes of the eight steps of the
// cursor's row and the note that plays (">C2"). The panel's grid names the
// note of each step, in the colour of its register, and the note that plays.
// THE INSERT (core/Insert.hpp, 2026-10-25): one effect of the house on
// SPORE's sound, the replicas' own engines (ModFX: Vibe, Memory Delay;
// Classic FX: Dimension 320, Phase 90, Delay 2; DriveFX: Screamer 808, Rat,
// LowPass 101; Space Echo 201). Device > FX has three sub-pages: 1/3 the echo,
// the glue and the duck, 2/3 INSERT (encoder 1 = the effect, family after
// family, 2 = MIX, 3 = POSITION, 4-8 = its five main settings), 3/3 INSERT 2
// (all its settings). Add Effect opens INSERT when an effect is chosen. PRE
// (the default): on the mono mix after the glue, before the echo (the echo
// takes what the insert changed; a mono effect runs once); POST: at the
// output. SUB OUT and BODY OUT stay dry. The insert is sound: in the Undo,
// each scene, the bank ("insert", "sceneInserts" in the patch); a factory
// patch leaves it. None (the default, every patch of before) = SPORE's sound
// sample for sample. On the panel: its name in the title band, a click = the
// menu family -> effect.
// SUB OUT AND BODY OUT TAKEN OUT (2026-10-27, as FORET's tracks): a cable in
// SUB or BODY takes that band out of the mix (In::subWired / bodyWired ->
// spore::In::subOut / bodyOut): OUT L/R, what Push Core hears without a
// cable, the glue, the inserts and the echo (and so SEND) keep the other band
// only; the jack carries what it always did. No cable there: as before.
// THE EDITOR OF THE PANEL (core/Editor.hpp, 2026-10-26, SPORE the pilot of
// the seven machines): everything the Push sets, with the mouse on the panel.
// Its cells come from the same description as the jacks (describeControl ->
// editorBuild: every page of the eight tabs, A and B, the names the Push
// writes, Length / Follow / Fill of PAS, the insert and CV IN / CV OUT drawn
// by Core, the views: the filter and its envelope, the amp envelope, the
// LFO). The panel asks (core::EditorLink: a value, a lock of the step whose
// locks it edits, the insert, an amount, a button of PanelAction, Undo, a
// scene); takeEditorAsks() does it on the audio thread, each with its Undo (a
// drag = one entry: keepGesture with the panel's gesture, ended by EA_END);
// publishEditor() shows the values, the page and the sound the Push shows
// (the panel can follow), the state of the buttons and the locks. The panel's
// tab and sound are its own: it never moves the Push.
//
// GEN, THE BASS LINE GENERATOR (Generator.hpp, 2026-10-26): Shift + New, let
// go = a whole new line in the pattern edited (its length kept), by the
// settings of PAS 2/2 GEN: STYLE (ROLLING, ACID, OFFBEAT, DUB, FUNK, TECHNO,
// REESE, TRAP), DENSITY, ACCENTS, SLIDES, RANGE (degrees above the root),
// SWING, KICK (AUTO / AVOID / WITH: around the kick FORET publishes,
// core::KickPattern, else four to the floor; the display says "KICK FORET
// AVOID" or "KICK 4/4 WITH"), and MUTATE (the machine's Mutate: how much New
// changes). Shift + New + a pad of the bottom row = that style, at once (the
// display names it). Each draw has a new seed; turning a setting re-shapes
// the line GEN drew last with the same seed (when it is the pattern edited;
// else it only sets the setting). Always in Core's mood, from its root; one
// entry of Undo a draw, one a gesture of an encoder. The settings are in the
// patch ("gen", "sceneGens"), the Undo, each scene, the bank. New alone stays
// MUTATE. On the panel: GEN in the bar, GEN and STYLE in PAS.
// The second draw (2026-11-02, Generator.hpp): phrases (the idea, played
// again, answered by a turnaround), a figure per style by the seed, pitches
// weighed as a bass plays them (root, fifth, octave, third), the root moving
// along the phrase in some styles, approach notes, slides into another pitch,
// no accent on the kick unless WITH; DUO, B's line: an answer to A's.
// MUTATE ANCHORED (2026-11-03, Mutate.hpp): New = a variation of the line's
// anchor (the line before the first MUTATE, or as GEN, a patch, the hand last
// wrote it), never of the variation before, at the distance of Mutate, in the
// style of the line (GEN's, else guessed), the phrase kept (the first bar
// little, the answer and the end most), the kick as GEN; Delete + New = back
// to the anchor, bit for bit; Shift + New + a pad of row 2 = NOTES, RHYTHM,
// ACC/SLIDE, FILL (the last bar), OCTAVES. The anchors of A's and B's lines in
// the Undo and the patch ("mutateAnchors"). mutateWith() and genWith(): the
// machine's MUTATE and GEN for the rack (Session).
// THE INSERT'S DOSE AS A TARGET (2026-11-03): MIX of FX 2/3 INSERT is a target
// of the MOD jacks and of CV OUT (jackTable(): modTable() then "INS_DOSE"), of
// LIVE (a finger + Device, then MIX), and a step's lock (a step held + MIX).
// DUO, CHAIN, ENV (2026-11-02), Device > PAS 3/4 and 4/4:
//   DUO (PAS 4/4 CHAIN, encoder 1, a setting of the pattern edited): sound B
//   plays a line of its own (the second bank, bankB; it starts as a copy of
//   A's), each sound its notes, at the same time; the strip is then the
//   balance of the two lines (the middle = both in full; turned on with the
//   strip at an end, it goes to the middle). In / Out choose the line STEP
//   edits as they choose the sound ("CLIP B P1"); the keys play the line of
//   the sound edited; GEN on B's line answers A's. Off = one line, as before.
//   CHAIN (encoders 2-3, or hold a scene + tap another): the pattern that
//   follows this one after its passes (1 x3 > 2, 2 x1 > 1 = A-A-A-B); the
//   scene stays, only the patterns follow each other; the legend of the scene
//   buttons shows it ("play>P2"). Encoder 4: the length of B's line.
//   ENV (PAS 3/4): the encoders are the envelope of the eight steps of the
//   cursor's row (-100 shorter and tighter ... +100 longer and more open, 0 =
//   the sound's; Shift = fine, Delete + encoder = 0); a tap on a step there
//   moves the cursor only; a step held = its ENV on any encoder. On the
//   panel: the step's menu, Envelope. All in the patch (version 4 of the
//   patterns: ENV a step, DUO and the chain after the steps; "patternsB"), in
//   each scene (its pattern), the bank (User) and the Undo.
// A STEP HELD (the rule of FORET, 2026-10-26): in Clip, a step held + the
// encoders = its attributes (NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE),
// "st5 held: ATTRS" on the display; with Device open, a step held + an
// encoder of a tab = its lock, "st5 held: LOCKS". (Note is KEYS on SPORE: no
// step there to hold.)
//
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of KEYS (and of PATTERNS, the same eight) are SPORE's live page.
// Each stays what it was (Cutoff ... Glide of the sound edited) until it is
// given another control: a finger on the encoder, Device, then turn any
// control of any tab ("LIVE 3: TURN A CONTROL" -> "LIVE 3 > FILTRE:A:RESO";
// its value does not move; Note = learn off); Delete + a finger on the
// encoder = back to its own. Such an encoder turns its control as the tab
// does (Shift = fine, the Undo), its name and value take the place of the
// old ones. In the patch ("live", by key) and the Undo, not in the scenes nor
// the bank. Right-click the module > LIVE = the same choice. Push Core's
// console turns them too (Volume: hold SPORE's button).
//
// THE LIVE BATCH (2026-11-05, core/README_charte.md "Live rules"):
//   - A new SPORE (the module, Initialize) starts EMPTY (startEmpty): no
//     patch, no line, no scene; the display says "EMPTY Brws=PATCH /
//     Shift+New=GEN". A patch saved before loads as it was (dataFromJson
//     reads it on startLegacy, the PsyRoll start of before). A Surface is
//     still made with PsyRoll (the tests).
//   - The scene that plays tapped = nothing ("S2 PLAYING  Shift=restart"; a
//     scene waiting for the bar is called off); Shift + tap = from the top,
//     now (AUTO STORE keeps it first, as before). Before: tap = kept + from
//     the top.
//   - The scenes as stored by hand (handKnob...): a scene held, Duplicate +
//     scene; AUTO STORE never writes them. Select + scene = that scene as
//     stored by hand (its sounds, insert, GEN's settings), then there as a
//     tap (Shift = now; the scene that plays: at once), one entry of Undo:
//     "S3 RELOADED". reloadStoredScene() for Session (Select + a rack scene).
//     In the patch ("handScenes", "handInserts", "handGens").
//   - A scene held + encoder 1 = NEXT, encoder 2 = TIMES of its pattern's
//     chain; the display says so while it is held; let go = nothing else.
//   - FILL held: Shift + Accent (every view), the row's FILL, the rack FILL
//     (onRackFill): the FILL conditions true and the last bar of the line
//     that plays a fill (MUTATE FILL in a copy of the bank: fillUpdate).
//   - The row of Note: LATCH, FILL (held), SEQ, TRANSP, DUO, ANCHOR, LEGATO,
//     ROLL, lit when on.
//   - The strip touched says "STRIP = A<>B"; RACK NRG (MACHINE, encoder 8:
//     OFF / ENERGY / A<>B) decides what the rack ENERGY of Session does:
//     OFF for a new SPORE, A<>B for a patch of before (as it was).
//   - Shift + Browse = the factory patches' sound only, the line written
//     stays ("SOUND PsyRoll: line kept").
#include "../../core/Quantum.hpp"
#include "../../core/ArpEngine.hpp"  // (lot2012 arp)
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../Machine.hpp"
#include "../LevelMatch.hpp"  // (2026-11-18, fix2) GEN SOUND matched as it plays
#include "../GenStages.hpp"  // (lot1512 ondebasse) law 3: GEN draws ETAGES in its styles
#include "../../core/Device.hpp"
#include "../../core/GenFilter.hpp"  // (corrfiltres) the filter GEN and MUTATE draw
#include "../onde/Lists.hpp"  // (familles) its long lists
#include "../onde/OndeSend.hpp"  // (lot2012 atelier2) the sounds ATELIER sends
#include "../../core/RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY
#include "../../core/StylePages.hpp"  // (v1 coherence) Shift + New + arrows = the pages of styles
#include "../../core/Editor.hpp"
#include "../../core/Bars.hpp"
#include "../../core/Guide.hpp"
#include "../../core/InsertMod.hpp"  // (2026-11-13, ultime v2_a) the insert's main settings as targets
#ifdef PUSHRACK_APP
#include "../../core/AppInsert.hpp"
#include "../onde/OndeMore.hpp"
#include "../racine/XpanderMore.hpp"
#endif
#include "../../core/Live.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/MachineFreeze.hpp"  // (lot0212) FREEZE: the loop's length
#include "../../core/SharedFxPage.hpp"  // (dekel vue) the names of REVERB/ECHO/DUCK
#include "../../core/ModSpan.hpp"  // (r1, G1) FAMILY / VOICE: the span of before for the jacks
#include "../../core/SpscQueue.hpp"
#include "../../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../../core/Sidechain.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 scenes, the rack page on the buttons
#include "../../core/RecTake.hpp"  // (2026-11-22) RECORD into an empty pattern: its length to the bar
#include "../../core/MeterGen.hpp"  // (lot2012 mesure2b) GEN in the rack's meter
#include "../../core/GenFresh.hpp"  // (lot 24) how long a new line is, the rhythms just drawn
#include "../../core/RackXfade.hpp"  // (2026-11-05) wave 3: the rack crossfader
#include "../../core/Twin.hpp"       // (2026-11-13, ultime v2_a) the twin tabs' cells
#include "Engine.hpp"
#include "Generator.hpp"
#include "GenSound.hpp"  // (r1) GEN of a real sound
#include "../racine/GenFmx.hpp"  // (lot 0812F gensons) GEN draws RATIO, F.FM, P.ENV
#include "Mutate.hpp"
#include "Patches.hpp"
#include "../../core/Doze.hpp"  // (r4 perf) the engine asleep in silence

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>

namespace pushspore {

using machine::Context;
using namespace spore;

/// (lot 0812G enquetes) What SPORE keeps of the F.FM GEN SOUND draws (GenFmx.hpp): half.
constexpr float kGenFfmScale = 0.5f;
// (lot 0812F gensons) GenFmx.hpp writes a sound's fm / fmx by these slots.
static_assert(FS_FROM == racine::genfmx::kFrom && FS_AMT == racine::genfmx::kAmt && FS_TONE == racine::genfmx::kTone, "GenFmx: FM slots");
static_assert(FX_RATIO == racine::genfmx::kRatio && FX_FFM == racine::genfmx::kFfm && FX_PENV == racine::genfmx::kPenv && FX_PTIME == racine::genfmx::kPtime,
              "GenFmx: fmx slots");

enum Mode { MODE_KEYS, MODE_STEP, MODE_PATTERNS, MODE_SOUND, MODE_COUNT };
constexpr const char* kModeNames[MODE_COUNT] = {"KEYS", "STEP", "PATTERNS", "SOUND"};

/// The first page of the encoders (v2-spore): the cry, the dirt, the space:
/// SCREAM, METAL, FEEDBACK, RATE (CRY RATE, the machine's), DRIVE (DIRT), TYPE
/// (DIRT TYPE), DIVE, SPACE (the machine's). A local control of the sound
/// edited, or kMachineEnc + a param of the machine.
constexpr int kMachineEnc = 1000;
constexpr int kEncoderParam[push::kEncoders] = {S_SCREAM, S_METAL, S_FEEDBACK, kMachineEnc + M_CRYRATE, S_DIRT, S_DIRTTYPE, S_DIVE, kMachineEnc + M_SPACE};

// (2026-11-05, live batch, charter § live 6) The row of Note = the switches
// flipped during a song, lit when on (they are in Device too): LATCH, FILL
// (held), SEQ, TRANSP, DUO, ANCHOR (back to the anchor; lit on a variation),
// LEGATO, ROLL. (2026-11-03: LATCH, ROLL, SEQ, TRANSP only; PRIO, FIGURE and
// PRESS stay in Device.)
enum KeysLower { KL_LATCH, KL_FILL, KL_SEQ, KL_TRANSP, KL_DUO, KL_ANCHOR, KL_LEGATO, KL_ROLL };
enum PatternsLower { PL_STOP, PL_COPY, PL_TLATCH, PL_SYNC, PL_SEQ };
constexpr const char* kKeysLowerNames[8] = {"LATCH", "FILL", "SEQ", "TRANSP", "DUO", "ANCHOR", "LEGATO", "ROLL"};
/// (2026-11-05) RACK NRG (MACHINE, encoder 8): what the rack ENERGY of
/// Session does to SPORE. OFF (a new SPORE): nothing; ENERGY: a macro of
/// its own (the filters open, the drive and the envelope rise; down: the
/// other way); A<>B: it pushes the dose of A and B, as before (a patch saved
/// before the setting).
enum RackNrg { RN_OFF, RN_ENERGY, RN_MORPH, RN_COUNT };
constexpr const char* kRackNrgNames[RN_COUNT] = {"OFF", "ENERGY", "A<>B"};
constexpr const char* kRackNrgKey = "RACK_NRG";
constexpr const char* kPatternsLowerNames[8] = {"STOP", "COPY", "T-LATCH", "SYNC", "SEQ", "", "", ""};
/// The row above the pads in Clip (STEP), the grammar of every machine
/// (core/StepGrammar.hpp): no step held PAGE <, PAGE >, LEN -, LEN +, REST,
/// TIE, OCT -, OCT +; a step held COND <, COND >, PROB <, PROB >, RATCH <,
/// RATCH >, EARLY, LATE.
constexpr const char* kStepLowerNames[8] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "REST", "TIE", "OCT -", "OCT +"};
/// (2026-11-04) PAS 5/6 CLIP: that row as encoders (Surface::clipTurn).
enum ClipEnc { CE_PAGE, CE_LEN, CE_REST, CE_TIE, CE_OCT, CE_COUNT };
constexpr const char* kClipEncNames[CE_COUNT] = {"PAGE", "LEN", "REST", "TIE", "OCT"};

// The Device pages: the eight tabs of the unified charter (core/Tabs.hpp),
// numbered flat. SOURCE has two sub-pages (the body, then the SUB); "+" is
// SOUND, the families on the pads. While one is up the row above the pads is
// the tabs and line 4 of the display names them.
// MOD has three: the LFO, then CV IN and CV OUT (the assignable jacks,
// core/ModIn.hpp). FX has three: the echo, the glue and the duck, then INSERT
// and INSERT 2 (core/Insert.hpp). The pages are not saved: only the tests
// know their numbers.
// (2026-11-02) PAS has four: PAS, GEN, ENV (the envelope of each step: the
// encoders are the eight steps of the cursor's row) and CHAIN (DUO, the
// pattern that follows and after how many passes, the length of B's line).
// (2026-11-13, ultime) SOURCE 3/4 SUB+ (the SUB's shape, drop, drive, pitch,
// click and own envelope: spore::Son::sub) and FX 5/5 SEND/DUCK (the same page
// on every machine: SEND A, SEND B, SOURCE, DEPTH, ATTACK, HOLD, RELEASE,
// CURVE; the settings of FX 1 and DYN shown again, their keys unmoved).
// (v2-spore) SOURCE 2/5 CRI (the cry: Cry.hpp) and AMPLI 2/2 SALETE (the dirt, the space).
// (corr rythme, C13) FILTRE 2/2 FOLD after FILTRE (the pages are not saved by number).
/// (lot1512 ondebasse) The laws of GEN's draws (Surface::drawLaw).
constexpr int kDrawLaw1 = 1, kDrawLaw2 = 2, kDrawLaw3 = 3, kDrawLaw4 = 4, kDrawLaw5 = 5, kDrawLaw6 = 6, kDrawLaw7 = 7, kDrawLaw8 = 8, kDrawLaw9 = 9, kDrawLaw10 = 10, kDrawLaw11 = 11, kDrawLaw12 = 12, kDrawLawPro = kDrawLaw12, kDrawLawLast = kDrawLaw12;  // (lot 24) 12, PRO: VEL>VOL on a fresh sound, a new line of 2 or 4 bars, no rhythm of the last four again, no basse lost on small speakers  // (1.3) 11: racine/GenBoard.hpp  // (moteurs 5) 10: racine/GenPuces.hpp; (moteurs 4) 9: racine/GenVintage.hpp; (circuits) 8: moteurs/GenCircuits.hpp; (moteurs 3) 7: natives7; (lot 2412 basses) 5: GenBasses.hpp; (moteurs 2) 6: moteurs/GenOscillos.hpp  // (lot1512 ondebasse) 3: ETAGES; (lot 2412 moteurs) 4: GenMoteurs.hpp
/// (2026-12-25, moteurs 5) The families of genpuces::Engine, in its order.
constexpr int kPuceFamily[] = {F_BUZZER, F_FMDAC, F_RASP, F_CHAIN, F_ONEBIT, F_GENDY}, kPuceCount = 6;
enum DevPage { DP_NONE, DP_SOURCE, DP_CRY, DP_SUB, DP_SUBPLUS, DP_LAYER, DP_FM, DP_TABLE, DP_MATRIX, DP_XMOD, DP_FILTRE, DP_FOLD, DP_AMPLI, DP_AMPFILT, DP_AMPPITCH, DP_AMPMOD, DP_DIRT, DP_FX, DP_INSERT, DP_INSERT2, DP_DYN, DP_SENDDUCK, DP_MOD, DP_CVIN, DP_CVOUT, DP_LFOPLUS, DP_PAS, DP_GEN, DP_ENV, DP_CHAIN, DP_CLIP, DP_STEP, DP_ARP, DP_MACHINE, DP_SOUND, DP_COUNT };  // (lot2012 arp) PAS 7/7 ARP
constexpr int kDevPages = DP_COUNT - 1;
// (lot 7) AMP: the envelope of the volume, then behind it every other envelope of the sound edited, the
// settings of the other pages themselves (which stay where they were): FILTER ENV (FILTER's), PITCH+SUB ENV
// (FM's P.ENV, SUB+'s), MOD ENV (the family's own: NATIVE's envelopes, XPANDER's five, ONDE's ENV 3 and 4).
// (2026-11-12) MOD 4/4 LFO+: the LFO's fade, phase, invert, one cycle, second destination.
// (2026-12-02, lot fm_wt) SOURCE 6/7 FM: the body's FM by another machine (Son.hpp FmSlot);
// 7/7 TABLE: the player's wavetables in NEURO.
// (2026-12-04, lot 0412 rares2) SOURCE 8/8 MATRIX: the Xpander's matrix of the sound (Son::xpm, XPANDER only).
// (lot1512 ondebasse) With the family ONDE, SOURCE 8/8 is its pages (Son::ond), as RACINE's 7/7.
constexpr core::TabSet kTabs = {{9, 2, 5, 5, 4, 7, 1, 1}, "SOUND"};  // (lot2012 arp) PAS 7/7 ARP
constexpr const char* kPageNames[DP_COUNT] = {"", "SOURCE", "CRY", "SUB", "SUB+", "NATIVE", "FM", "TABLE", "MATRIX", "X-MOD", "FILTER", "FOLD", "AMP", "FILTER ENV", "PITCH+SUB ENV", "MOD ENV", "DIRT", "FX", "INSERT", "INSERT 2", "DYN", "REVERB/ECHO/DUCK", "MOD", "CV IN", "CV OUT", "LFO+", "SEQ", "GEN", "ENV", "CHAIN", "CLIP", "STEP", "ARP", "MACHINE", "SOUND"};
/// What each encoder of a page turns: a control of the sound edited (its local
/// index, 0..37), kMachine + an id of the machine, kExtra + a setting that is
/// no Rack param (the pattern's length...), or -1.
constexpr int kMachine = 1000;
constexpr int kExtra = 2000;
// (2026-10-26) then the settings of GEN, PAS 2/2 (Generator.hpp): not Rack
// params (their ids would have to come after the MOD amounts), kept in the
// surface, the Undo, the scenes, the bank and the patch ("gen").
// (2026-10-27) then AUTO STORE, MACHINE encoder 7: a scene left keeps what
// it played (Surface::autoStore; "autoStore" in the patch, not a Rack param:
// its id would have to come after the MOD amounts).
// (2026-11-02) then PAS 4/4 CHAIN, settings of the pattern edited (Pattern:
// dual, chainNext, chainTimes; B's length), saved with the patterns.
enum Extra { X_LENGTH, X_FOLLOW, X_FILL, X_GSTYLE, X_GDENSITY, X_GACCENTS, X_GSLIDES, X_GRANGE, X_GSWING, X_GKICK, X_AUTOSTORE,
	X_DUO, X_NEXT, X_TIMES, X_BLEN, X_COUNT };
constexpr const char* kExtraNames[X_COUNT] = {"Length", "Follow", "Fill", "Style", "Density", "Accents", "Slides", "Range", "Swing", "Kick", "AutoStor",
	"DUO", "Next", "Times", "B Len"};
/// A setting of GEN.
constexpr bool isGen(int x) { return x >= X_GSTYLE && x <= X_GKICK; }
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// SOURCE 1/2: the body, what it is.
	{S_FAMILY, S_TONE1, S_TONE2, S_OCTAVE, S_TUNE, S_SNAP, S_PHASE, S_GLIDE},
	// (v2-spore) SOURCE 2/5 CRI: the cry chosen, what pushes it, the cries of their own, the rate.
	{S_CRY, S_SCREAM, S_FEEDBACK, S_METAL, S_DIVE, kMachine + M_CRYRATE, S_PRESS, kMachine + M_PRESSTO},
	// SOURCE 2/2: the SUB, the crossover, the levels of the two bands.
	{S_SUBWAVE, S_SUBOCT, S_SUBGLIDE, S_SUBLVL, S_XOVER, S_BODYLVL, S_LEVEL, -1},
	// (2026-11-13) SOURCE 3/4 SUB+: spore::Son::sub of the sound edited, no param.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (2026-11-13) SOURCE 4/4 LAYER: LAYER (MORPH / STACK), SUB KEY (NOTE / ROOT), no param.
	// (r2) Named NATIVE now: encoders 1-6 the family's NATIVE settings (Natives.hpp,
	// spore::Son::nat), 7 LAYER, 8 SUB KEY; the enum keeps its name (DP_LAYER).
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (2026-12-02, lot fm_wt) SOURCE FM: spore::Son::fm of the sound edited, no param.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// SOURCE TABLE: spore::Son::table, the file and CYCLE of its slot.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (lot 0412 rares2) SOURCE MATRIX: spore::Son::xpm of the sound edited, no param.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (lot2012 basses) SOURCE X-MOD: spore::Son::fmx's X-MOD slots of the sound edited, no param.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{S_FILTER, S_CUTOFF, S_RESO, S_ENVAMT, S_DECAY, S_KEYTRK, S_FATTACK, S_FSUSTAIN},
	// (corr rythme, C13) FILTRE 2/2 FOLD: spore::Son::fmx's FOLD slots of the sound edited, no param.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{S_ATTACK, S_ADECAY, S_SUSTAIN, S_RELEASE, S_VELACC, S_ACCENT, S_DRIVE, S_DRVPOS},
	// (lot 7) AMP FILTER ENV: FILTER's envelope; PITCH+SUB ENV and MOD ENV: no slot here (ampPitchRef, Surface::ampNat).
	{S_FATTACK, S_DECAY, S_FSUSTAIN, S_ENVAMT, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (v2-spore) AMPLI 2/2 SALETE: the second drive, the crush, the space. (corr2 surface,
	// S15 / B7) its echo (OwnEcho, EchoTim, EchoFbk) on FX 1/5 alone (it was on both).
	{S_DIRT, S_DIRTTYPE, kMachine + M_CRUSH, kMachine + M_SPACE, -1, -1, -1, S_DRIVE},
	// FX: the echo, the glue. (corr2 surface, S15 / B7) the duck (Duck, DuckRel) and the
	// sends (REVERB, ECHO) live on FX 5/5 SEND/DUCK alone (they were on both pages).
	{kMachine + M_ECHOSEND, kMachine + M_ECHOTIME, kMachine + M_ECHOFB, kMachine + M_GLUE, -1, -1, -1, -1},
	// FX 2/4 INSERT and 3/4 INSERT 2: the insert (core::Insert), no control of the 94.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (2026-11-05) FX 4/4 DYN: the glue and the duck in detail (Son.hpp), no slot here.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (2026-11-13) FX 5/5 SEND/DUCK: Son.hpp's settings again (sendDuckSlot), no slot here.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// MOD: the LFO of the sound, and where the pressure goes (never hidden).
	{S_LFORATE, S_LFOSYNC, S_LFOWAVE, S_LFODEST, S_LFODEPTH, S_LFORETRIG, S_PRESS, kMachine + M_PRESSTO},
	// MOD 2/3 CV IN and 3/3 CV OUT: the jacks (core::ModIn), no control of their own.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (2026-11-12) MOD 4/4 LFO+: spore::Son's LFO+ of the sound edited, no param.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// PAS: the pattern edited and how it plays.
	// (2026-11-13, ultime) encoder 6: GEN's KICK (it was Mutate, which stays on GEN 8).
	{kExtra + X_LENGTH, kMachine + M_GATE, kMachine + M_ROLL, kMachine + M_ROLLFIG, kMachine + M_TRANSP, kExtra + X_GKICK,
	 kExtra + X_FOLLOW, kExtra + X_FILL},
	// PAS 2/2 GEN: the bass line generator (Shift + New), and how much New changes.
	// (2026-11-13) the page of every machine: 1 Style, 2 Density, 7 TARGET
	// (kGenTargetEnc, no slot here), 8 Mutate.
	{kExtra + X_GSTYLE, kExtra + X_GDENSITY, kExtra + X_GACCENTS, kExtra + X_GSLIDES, kExtra + X_GRANGE, kExtra + X_GSWING,
	 -1, kMachine + M_MUTATE},
	// PAS 3/4 ENV: the envelope of the eight steps of the cursor's row (Surface::envTurn).
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// PAS 4/4 CHAIN: DUO (B its own line), the pattern that follows, after how
	// many passes, the length of B's line.
	{kExtra + X_DUO, kExtra + X_NEXT, kExtra + X_TIMES, kExtra + X_BLEN, -1, -1, -1, -1},
	// (2026-11-04) PAS 5/6 CLIP: the old row of Clip, an encoder each: PAGE,
	// LEN, REST, TIE, OCT (Surface::clipTurn; LEN is the Length of PAS 1).
	{-1, kExtra + X_LENGTH, -1, -1, -1, -1, -1, -1},
	// PAS 6/6 STEP: a step held, its attributes (NOTE VEL LENGTH PROB COND
	// MICRO RATCH SLIDE), as the encoders of Clip (the old held row).
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (lot2012 arp) PAS 7/7 ARP: the arpeggiator of the keys (Surface::arpTurn), no slot here.
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// MACHINE: the volume, ENERGY (the strip), the scene MORPH, RATE, the keys,
	// AUTO STORE (a scene left keeps what it played).
	{kMachine + M_VOLUME, kMachine + M_MORPH, kMachine + M_SCENEMORPH, kMachine + M_RATE, kMachine + M_PRIORITY, kMachine + M_LEGATO,
	 kExtra + X_AUTOSTORE, -1},
	// + SOUND: the filter and the drive, SCREAM (v2-spore: in place of Sub Lvl), the glide.
	{S_CUTOFF, S_RESO, S_ENVAMT, S_DECAY, S_ACCENT, S_DRIVE, S_SCREAM, S_GLIDE},
};
/// The Rack param encoder `enc` of page `page` turns when `sound` is edited, -1 = none.
constexpr int pageParam(int page, int enc, int sound) {
	return page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders ? -1
	       : kPageSlots[page][enc] < 0 || kPageSlots[page][enc] >= kExtra       ? -1
	       : kPageSlots[page][enc] >= kMachine                                  ? kPageSlots[page][enc] - kMachine
	                                                                            : soundId(sound, kPageSlots[page][enc]);
}
/// The setting (Extra) encoder `enc` of page `page` turns, -1 = none.
constexpr int extraOf(int page, int enc) {
	return page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders || kPageSlots[page][enc] < kExtra ? -1
	                                                                                                                 : kPageSlots[page][enc] - kExtra;
}
// The pads of the SOUND view (row 0 = bottom).
// (2026-11-16) Rows 8-7 are no longer the families (they are SOURCE's encoder
// 1 and Browse): row 8 = WOBBLE held (kRowWobble), row 7 = the gestures of the
// sound held (kRowGesture). The two names of before stay for the rows.
constexpr int kRowFamilies = 7, kRowFamilies2 = 6, kRowFilter = 5, kRowMorph = 4, kSoundKeyRows = 4;
constexpr int kRowWobble = kRowFamilies, kRowGesture = kRowFamilies2;
/// WOBBLE: the eight rates of row 8, in ticks of the clock, and their names.
constexpr int kWobbleTicks[push::kPadCols] = {2 * core::kPPQN, core::kPPQN, 2 * core::kPPQN / 3, core::kPPQN / 2,
	core::kPPQN / 3, core::kPPQN / 4, core::kPPQN / 6, core::kPPQN / 8};
constexpr const char* kWobbleNames[push::kPadCols] = {"1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
/// The gestures of row 7, held (Shift + pad = it stays).
enum SoundGesture { SG_SUB, SG_BODY, SG_OPEN, SG_CLOSE, SG_DRIVE, SG_OCT, SG_GLIDE, SG_ECHO, SG_COUNT };
constexpr const char* kSoundGestureNames[SG_COUNT] = {"SUB ONLY", "BODY ONLY", "OPEN", "CLOSE", "DRIVE", "OCT +", "GLIDE", "ECHO"};
/// A gesture of the sound comes and goes over this long (no click).
constexpr float kGestureSeconds = 0.012f;
// (2026-11-16) The right half of Track (columns 5-8; row 0 = bottom): the 24
// typical lines left the pads (the panel's menu still launches them). Rows
// 8-7 the styles of GEN (kGenStylePads: FREE first, Shift = the eight after;
// tap = a new line, Duplicate + pad = MUTATE toward the style), row 6 ENERGY
// (ROOT LIGHT FULL BUSY), row 5 the loops held (1/4 1/8 1/16 1/32), row 4
// HALF DOUBLE REVERSE HOLES (held, Shift = it stays), row 3 four variations
// of the pattern kept; rows 2-1 the eight patterns, as before.
constexpr int kTrackRowStyle = 7, kTrackRowStyle2 = 6, kTrackRowEnergy = 5, kTrackRowLoop = 4, kTrackRowXform = 3, kTrackRowVar = 2;
constexpr int kTrackCols = 4, kVarSlots = 4;
enum Xform { XF_HALF, XF_DOUBLE, XF_REVERSE, XF_HOLES, XF_COUNT };
constexpr const char* kXformNames[XF_COUNT] = {"HALF", "DOUBLE", "REVERSE", "HOLES"};
constexpr const char* kEnergyNames[4] = {"ROOT", "LIGHT", "FULL", "BUSY"};
constexpr const char* kLoopNames[4] = {"1/4", "1/8", "1/16", "1/32"};
constexpr uint8_t kLoopSteps[4] = {4, 2, 1, 1};
/// The pad colours of the sixteen styles (push::PushColor), by family.
constexpr uint8_t kStyleHue[GS_COUNT] = {kHueRoll, kHueAcid, kHueGroove, kHueDeep, kHueGroove, kHueRoll, kHueDeep, kHueDeep,
	21 /* Green */, kHueRoll, kHueRoll, kHueAcid, kHueGroove, kHueGroove, kHueBreak, kHueBreak,
	kHueRoll, kHueRoll, kHueGroove, kHueBreak, kHueDeep, kHueAcid, kHueGroove, kHueBreak,
	kHueGroove, kHueGroove, kHueBreak, kHueAcid, kHueBreak, kHueBreak, kHueBreak, kHueDeep,  // (SONS4) the fourth page
	kHueBreak, kHueDeep, kHueBreak, kHueRoll, kHueAcid, kHueDeep, kHueDeep, kHueGroove,  // (reana3) the fifth
	kHueRoll, kHueRoll, kHueRoll, kHueAcid, kHueBreak, kHueBreak, kHueAcid, kHueDeep,  // (v2-spore) the lead styles
	kHueRoll, kHueRoll, kHueGroove, kHueAcid, kHueBreak, kHueDeep, kHueDeep, kHueGroove,
	kHueAcid, kHueAcid,  // (lot 0812D mental)
	kHueRoll, kHueGroove, kHueGroove, kHueDeep, kHueDeep, kHueGroove};  // (corr 2212) TRANCE HOUSE FUNK JAZZ CLASSIC SWING: their pads were dark
enum SoundPad { SP_FAMINIT = 6, SP_PHASE = 7 };
static_assert(SP_FAMINIT == kFiltersPerPage, "the six first filters, then FAM INIT and PH RESET");
// (v2-spore) The families past the second page of pads (SPORE's own: CMOS ...) and the
// filters past the fourteenth (BELGRAD, SCREAM, SYNTHI) are on the encoders (SOURCE 1, FILTRE 1) and GEN.
static_assert(FT_BANDPASS < kFiltersPerPage + 8, "two pages of pads; the filters past them (BELGRAD ..) by the encoder only");

// Pads of the STEP view (row 0 = bottom): rows 8-5 the 32 steps of the page
// (core::stepAt), rows 4-1 a keyboard in the mood, laid out as KEYS.
constexpr int kStepKeyRows = 4;
/// (v2-spore) Note: the top row is the cry's gestures (Cry.hpp), rows 1-7 the keyboard.
constexpr int kGestureRowKeys = push::kPadRows - 1;
constexpr push::PushColor kGestureHue[SPG_COUNT] = {push::PushColor::Red, push::PushColor::Blue, push::PushColor::Amber, push::PushColor::Yellow,
                                                    push::PushColor::Orange, push::PushColor::Cyan, push::PushColor::Sky, push::PushColor::Magenta};
/// The velocity of a soft step (Shift + step), and of a step back to plain.
constexpr int kSoftVelocity = 40;

// The warm palette. A amber, B deep red, the slides yellow, the playhead white.
// The sound edited is in its colour wherever it shows (the keyboard, the SOUND
// pads); CANOPEE uses the same two for its A and B.
constexpr push::PushColor kHueA = push::PushColor::Amber;
constexpr push::PushColor kHueB = push::PushColor::Red;
constexpr push::PushColor kHueSlide = push::PushColor::Yellow;
/// The register of a step in Clip: under the octave of the root, in it, above.
constexpr push::PushColor kHueLow = push::PushColor::Red;
constexpr push::PushColor kHueHigh = push::PushColor::Yellow;
/// The note the sequencer plays, live, on the keyboards.
constexpr push::PushColor kHueLive = push::PushColor::Cyan;

/// A step held this long is being looked at, not toggled. TODO(verify).
constexpr float kHoldSeconds = 0.3f;
/// A key hit this hard is an accent (as on the 303). TODO(verify).
constexpr int kAccentVelocity = 100;
constexpr int kMaxOctave = 2;
constexpr int kScope = 256;
// 4 (2026-11-02): an ENV a step, then DUO and the chain after the steps; 3: a
// velocity a step; 2: eight locks a step (1: four).
constexpr int kPatternVersion = 4;
constexpr int kStepChars = 2 * (11 + 2 * kLocks);  // hexadecimal, see packPattern()
constexpr int kMetaChars = 2 * 3;                  // DUO, the next pattern, its passes
constexpr int kStepCharsV3 = 2 * (10 + 2 * kLocks);
constexpr int kStepCharsV2 = 2 * (9 + 2 * kLocks);
constexpr int kStepCharsV1 = 2 * (9 + 2 * 4);
/// A note turned on an encoder is heard this long while the clock is stopped.
constexpr float kPreviewSeconds = 0.25f;

struct In {
	float voct = 0.f, gate = 0.f, accent = 0.f;
	bool gatePatched = false;
	float sidechain = 0.f;
	bool sidechainPatched = false;
	float sidechainBus = 0.f;  // 0..1: the side-chain bus (core/Sidechain.hpp), heard while SC IN is empty
	core::ChordNow chord;      // (2026-11-05) wave 3: the chord heard on the harmony bus (core/ChordFollow.hpp)
	float bpm = 120.f;
	// The assignable jacks (core/ModIn.hpp): MOD 1-4 in volts, which are
	// cabled, and which CV OUT are.
	float mod[core::kModIns] = {};
	bool modWired[core::kModIns] = {};
	bool cvOutWired[core::kCvOuts] = {};
	int64_t frame = 0;  // Rack's frame: the age of FORET's kick pattern (core::KickPattern)
	// The SUB / BODY jacks cabled: that band leaves the mix (spore::In::subOut).
	bool subWired = false, bodyWired = false;
	// (corr2 rythme, R1) Core's musical mute (Instrument::notesOff): the
	// sequencer starts no note meanwhile; the note playing ends as it would.
	bool notesOff = false;
};

struct Out {
	float left = 0.f, right = 0.f, sub = 0.f, body = 0.f, send = 0.f;
	float cv = 0.f, gate = 0.f;  // what plays
	// (2026-11-12) OUTPUT SAFE: the SUB's share of left and right (SEND A / B
	// leave it out); 0 when RAW.
	float subMix = 0.f;
	float cvOut[core::kCvOuts] = {};  // the two CV OUT, the sources chosen
};

// --- the assignable jacks (core/ModIn.hpp) -------------------------------------------
/// The CV OUT sources of SPORE's own, after LFO, ENERGY and MORPH.
enum CvNaturalId { CVN_FENV, CVN_AENV, CVN_PITCH, CVN_GATE, CVN_ACCENT, CVN_COUNT };
constexpr core::CvNatural kCvNaturals[CVN_COUNT] = {
	{"@FENV", "FILT ENV", core::CV_UNI},
	{"@AENV", "AMP ENV", core::CV_UNI},
	{"@PITCH", "PITCH", core::CV_PITCH},
	{"@GATE", "GATE", core::CV_GATE},
	{"@ACCENT", "ACCENT", core::CV_GATE},
};
/// What encoder `enc` of page `page` turns when sound `sound` is edited, as a
/// target of the jacks and a cell of the editor of the panel: the key is the
/// control's in Params.hpp, the ref its param id; false = no param there.
inline bool describeControl(int page, int enc, int sound, core::ModTarget& m) {
	int id = pageParam(page, enc, sound);
	if (id < 0)
		return false;
	const Spec& s = spec(id);
	int snd = soundOfId(id);
	m.set(s.key, snd < 0 ? "" : (snd ? "B" : "A"), s.name, id, s.min, s.max, stepped(id));
	return true;
}
/// What a MOD jack can aim at: every control the tabs show, of sound A then of
/// sound B on each page ("A:CUTOFF", "B:CUTOFF"), the machine's once. Built once.
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 2, describeControl);
		// (corrfiltres) FILTER grew: a jack, a route of before keep their span.
		core::modGrown(t, [](int id) { return id == soundId(0, S_FILTER) || id == soundId(1, S_FILTER); }, kFiltersOld);
		core::modGrown(t, [](int id) { return id == soundId(0, S_FAMILY) || id == soundId(1, S_FAMILY); }, kFamiliesOld);  // (lot 2412 moteurs)
		t.setNaturals(kCvNaturals, CVN_COUNT, true);
		return &t;
	}();
	return *table;
}

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") ---------------
/// The refs of the editor: the 94 params (their ids), then the settings of PAS
/// that are no param (Length, Follow, Fill).
constexpr int kEditExtra = kParamCount;
constexpr int kEditRefs = kEditExtra + X_COUNT;
// (2026-11-03) THE INSERT'S DOSE AS A TARGET: the dose (MIX) of SPORE's
// insert (core/Insert.hpp) is a target of the MOD jacks and of CV OUT, of a
// LIVE encoder and of a step's lock, as a control of FX 2/3 INSERT (encoder 2,
// MIX): no Rack param, its ref after the editor's (kDoseRef), its key
// "INS_DOSE". The controls as they play carry it at that index (kPlayed
// values), the insert plays it for the sample; nothing aims at it = the dose
// as it is set, as before.
constexpr int kDoseRef = kEditRefs;
constexpr int kPlayed = kDoseRef + 1;
static_assert(kDoseRef < 127, "a step's lock keeps the dose's id in a byte");
constexpr const char* kDoseKey = "INS_DOSE";
/// (2026-11-04) The cells of PAS 5/6 CLIP on the panel (no param, not saved):
/// PAGE, REST, TIE, OCT after the dose (LEN is X_LENGTH's cell).
constexpr int kClipRef = kPlayed;
constexpr const char* kClipKeys[CE_COUNT] = {"CLIP_PAGE", "X_LENGTH", "CLIP_REST", "CLIP_TIE", "CLIP_OCT"};
/// (2026-11-05) The cell of RACK NRG (MACHINE, encoder 8) on the panel: after
/// the cells of CLIP (no param; not an Extra, so that the refs of before stay
/// where they were). Saved as "rackNrg" in the patch.
constexpr int kRackNrgRef = kClipRef + CE_COUNT;
constexpr int kRackNrgEnc = 7;
/// (lot1512 ondebasse) MACHINE encoder 6, VOICES: MONO, LEGATO, POLY (as RACINE's).
constexpr int kVoicesEnc = 5;
constexpr const char* kVoicesNames[3] = {"MONO", "LEGATO", "POLY"};
/// (2026-11-05, sound batch) The settings of spore::Son (Son.hpp: SEND A / B
/// on FX 1/4 encoders 7-8, the detail of FX 4/4 DYN) on the panel: after RACK
/// NRG (no param; the refs of before stay where they were). Saved as "son".
constexpr int kSonRef = kRackNrgRef + 1;
// (2026-11-05) wave 3: chord follow. PAS 4/4 CHAIN, encoder 5 CHORDS (OFF /
// ROOT / TONES) and 6 FROM (AUTO / CANOPEE / CHORDS): no param, after the
// cells of Son (the refs of before stay); saved as "chordFollow".
constexpr int kChordFollowEnc = 4;
constexpr int kChordSrcEnc = 5;
constexpr int kChordFollowRef = kSonRef + SN_COUNT;
constexpr int kChordSrcRef = kChordFollowRef + 1;
constexpr const char* kChordFollowKey = "CHORD_FOLLOW";
constexpr const char* kChordSrcKey = "CHORD_FROM";
constexpr int kSendEnc = 6;  // FX 1/4: SEND A on encoder 7, SEND B on 8
/// (2026-11-12) OUTPUT (SOURCE 2/2 SUB, encoder 8): SAFE = the SUB stays mono
/// through the insert (PRE and POST: the insert takes the body only) and out
/// of SEND A / B, and the output guard (spore::OutGuard) holds the peaks
/// under 10 V; RAW = as before (the whole mix into the insert and the sends,
/// nothing at the output). SAFE for a new SPORE (startEmpty); a patch saved
/// before it loads RAW ("outSafe" absent), so it sounds as it was saved. No
/// param: its cell after FROM (the refs of before stay); in the Undo and the
/// patch, not in the scenes (the machine's output, not a sound).
constexpr int kOutSafeEnc = 7;
constexpr int kOutSafeRef = kChordSrcRef + 1;
constexpr const char* kOutSafeKey = "OUT_SAFE";
constexpr const char* kOutSafeNames[2] = {"RAW", "SAFE"};
/// (2026-11-12) MOD 4/4 LFO+ (spore::Son::lfo, LfoPlusSlot on encoders 1-6):
/// FADE, PHASE, INVERT, ONE, DEST 2, DEPTH 2 of the sound edited. Their cells
/// after OUTPUT's, A's then B's (the refs of before stay).
constexpr int kLfoPlusRef = kOutSafeRef + 1;
constexpr int lfoPlusRef(int snd, int slot) { return kLfoPlusRef + (snd & 1) * LP_COUNT + slot; }
/// (2026-11-13, ultime) SOURCE 3/3 SUB+ (spore::Son::sub, SubXSlot on
/// encoders 1-8) of the sound edited: their cells after LFO+'s, A's then B's.
constexpr int kSubXRef = kLfoPlusRef + 2 * LP_COUNT;
constexpr int subXRef(int snd, int slot) { return kSubXRef + (snd & 1) * SX_COUNT + slot; }
/// (2026-11-13) LAYER (MORPH / STACK) and SUB KEY (NOTE / ROOT), SOURCE 4/4
/// LAYER encoders 1-2 (MACHINE has no free encoder: 8 is RACK NRG; CHAIN's 7
/// shows the chord heard): spore::Son's, in the Undo, the scenes, the bank,
/// the patch; their cells after SUB+'s.
constexpr int kLayerEnc = 6, kSubKeyEnc = 7;  // (r2) SOURCE 4/4 NATIVE: encoders 7-8 (1-6 the natives)
constexpr int kLayerRef = kSubXRef + 2 * SX_COUNT;
constexpr int kSubKeyRef = kLayerRef + 1;
constexpr const char* kLayerKey = "LAYER";
/// (2026-11-13) GEN's TARGET (GenSettings::target), PAS 2/6 GEN encoder 7: its cell after SUB KEY's.
constexpr int kGenTargetEnc = 6;
constexpr int kGenTargetRef = kSubKeyRef + 1;
constexpr const char* kGenTargetKey = "GEN_TARGET";
constexpr const char* kSubKeyKey = "SUB_KEY";

// --- (2026-11-13, ultime) THE SETTINGS OF SON THAT PLAY AS CONTROLS -------------------------
// SEND A / B, the LFO+ of A and B and the SUB+ of A and B are, as the params
// are, targets of the MOD jacks and of CV OUT, of LIVE, and a step's locks
// (a step held + their encoder). Index i (0..kXCount-1): 0-1 the sends, then
// LFO+ of A, of B, then SUB+ of A, of B. Their ref is their cell's (the refs of
// before stay); as they play (a lock, a jack) they are the values eff[ref]
// that the surface writes into Surface::played (a copy of `son`) for the
// engine and the sends. A step's lock of one has the id -2 - i (Lock::param is
// a byte: the params and the dose keep 0..127; the hex of the patterns does
// not carry it, the locks by key do: "SON_SENDA=0.5").
constexpr int kXCount = 2 + 2 * LP_COUNT + 2 * SX_COUNT;
constexpr int kXLfo = 2, kXSub = kXLfo + 2 * LP_COUNT;
constexpr int xRef(int i) {
	return i < kXLfo ? kSonRef + SN_SENDA + i : i < kXSub ? kLfoPlusRef + (i - kXLfo) : kSubXRef + (i - kXSub);
}
constexpr int xIndex(int ref) {
	return ref == kSonRef + SN_SENDA || ref == kSonRef + SN_SENDB ? ref - kSonRef - SN_SENDA
	       : ref >= kLfoPlusRef && ref < kLfoPlusRef + 2 * LP_COUNT ? kXLfo + ref - kLfoPlusRef
	       : ref >= kSubXRef && ref < kSubXRef + 2 * SX_COUNT       ? kXSub + ref - kSubXRef
	                                                                : -1;
}
constexpr int xLockId(int i) { return -2 - i; }
constexpr int xOfLock(int id) { return id <= -2 && id >= -1 - kXCount ? -2 - id : -1; }
/// The values the surface plays: every ref up to the end of SUB+.
constexpr int kPlayedX = kSubXRef + 2 * SX_COUNT;
static_assert(kXCount <= 126, "an X lock's id is a negative byte");
// --- (2026-11-13, ultime v2_a) THE INSERT'S MAIN SETTINGS AS CONTROLS -----------------------
// The five of encoders 4-8 of FX 2/5 INSERT, of every effect (core/InsertMod.hpp:
// keys "INS_<effect>_<n>"), are targets of the MOD jacks, of CV OUT and of LIVE,
// their refs after every cell (kInsRefBase + the table's place). A step's lock
// of one is a lock of an encoder (4-8) of INSERT, whatever the effect chosen:
// id -2 - kXCount - m (m = 0..4, Lock::param is a byte: 140 places would not
// fit), saved by key "INS_MAIN4".."INS_MAIN8", its value 0..1 over the range of
// the setting the effect chosen has there (as FORET's track inserts: ins4..ins8).
// Nothing aimed, nothing locked: the insert as it is set, to the sample.
constexpr int kInsRefBase = kGenTargetRef + 1;
constexpr int kInsRefEnd = kInsRefBase + core::kInsertModCount;
// --- (r2) THE NATIVE SETTINGS, LAYER AND SUB KEY AS CONTROLS ("Y") ----------------------
// SOURCE 4/4 NATIVE: encoders 1-6 the NATIVE settings of the family of the sound
// edited (Natives.hpp; spore::Son::nat, offsets), 7 LAYER, 8 SUB KEY. Index y:
// 0 LAYER, 1 SUB KEY, then the six natives of A, then of B. The natives are
// targets of the jacks and the routes ("A_NAT1".., their offset -1..1, refs after
// the insert's), all three a step's lock (id -2 - kXCount - kInsertMain - y,
// saved by key: "LAYER", "SUB_KEY", "A_NAT1"..) and lanes of automation.
constexpr int kNatRef = kInsRefEnd;
constexpr int natRef(int snd, int k) { return kNatRef + (snd & 1) * kNatMax + k; }
// (2026-12-02, lot fm_wt) then, after the natives, the FM of A and of B
// (FmSlot: FROM, AMT, TONE): the same Y settings. Their refs come after every
// other one (kFmRef, after CHAIN's), their locks' ids after the natives' (a
// negative byte, saved by key: "A_FM_AMT"), their lanes of automation too. No
// Extra: the insert's dose keeps its number in the patches. FROM is a lock
// (its index), neither a target nor a lane: what sweeps it would play every
// machine on the way.
constexpr int kYFm = 2 + 2 * kNatMax;
// Then TABLE SRC of A and of B (NEURO's table): a lock (its index), as FROM.
constexpr int kYTable = kYFm + 2 * FS_COUNT;
// (lot 0812D modfm) Then RATIO, NORM, F.FM, P.ENV, P.TIME, FAST of A and of B
// (Son::fmx): SOURCE:FM encoders 4-8, LFO+ encoder 7. Locks (RATIO, NORM,
// FAST by their index), the three dials targets of the jacks, of LIVE and
// lanes; their refs after the table's, their locks' ids after it too.
constexpr int kYFmx = kYTable + 2;
// (corr rythme, C13) Then the five FOLD slots of Son::fmx (FX_FOLD ..) of A and of B,
// after every Y of before: the automation lanes (kAutoX + kXCount + y) and the
// locks' ids of before keep their numbers. yFmx() finds either block.
constexpr int kFmxY = FX_FOLD;  // the fmx slots of before, a block a sound
constexpr int kYFold = kYFmx + 2 * kFmxY;
// (lot2012 basses) Then X-MOD's three slots of Son::fmx (FX_XMODE ..) of A and of B, after
// FOLD's: the locks' ids of before keep their numbers; their automation lanes come
// after ONDE's (yLane), so that every lane of before keeps its number too.
constexpr int kYXm = kYFold + 2 * kFoldSlots;
// (lot 24) Then VEL>VOL of A and of B, after X-MOD's: the locks' ids and the lanes of before keep their numbers.
constexpr int kYVv = kYXm + 2 * kXmSlots;
// (29/12) Then a whole voice taken apart (ENVELOPE, FILTER, KEY) and the TYPE of the fold of A and of B, after VEL>VOL's:
// switches, so locks only (no lane, no target); the locks' ids and the lanes of before keep their numbers.
constexpr int kYOw = kYVv + 2;
constexpr int kYCount = kYOw + 2 * kOwSlots;
constexpr int kFmRef = kNatRef + 2 * kNatMax + core::kInsertMain + 3;
constexpr int yRef(int y) {
	return y == 0 ? kLayerRef : y == 1 ? kSubKeyRef : y < kYFm ? kNatRef + (y - 2) : kFmRef + (y - kYFm);
}
constexpr int yIndex(int ref) {
	return ref == kLayerRef ? 0 : ref == kSubKeyRef ? 1 : ref >= kNatRef && ref < kNatRef + 2 * kNatMax ? 2 + ref - kNatRef
	       : ref >= kFmRef && ref < kFmRef + (kYCount - kYFm)                                        ? kYFm + ref - kFmRef
	                                                                                                  : -1;
}
constexpr int yFm(int snd, int slot) { return kYFm + (snd & 1) * FS_COUNT + slot; }
constexpr bool yIsNat(int y) { return y >= 2 && y < kYFm; }
constexpr bool yIsFm(int y) { return y >= kYFm && y < kYFm + 2 * FS_COUNT; }
constexpr bool yIsTable(int y) { return y >= kYTable && y < kYFmx; }
constexpr bool yIsFmx(int y) { return y >= kYFmx && y < kYCount; }
constexpr int yFmx(int snd, int slot) {
	return slot >= FX_OWNE ? kYOw + (snd & 1) * kOwSlots + (slot - FX_OWNE) : slot == FX_VVOL ? kYVv + (snd & 1) : slot < kFmxY ? kYFmx + (snd & 1) * kFmxY + slot : slot < FX_XMODE ? kYFold + (snd & 1) * kFoldSlots + (slot - kFmxY) : kYXm + (snd & 1) * kXmSlots + (slot - FX_XMODE);
}
constexpr int yFmxSlot(int y) { return y >= kYOw ? FX_OWNE + (y - kYOw) % kOwSlots : y >= kYVv ? FX_VVOL : y >= kYXm ? FX_XMODE + (y - kYXm) % kXmSlots : y >= kYFold ? kFmxY + (y - kYFold) % kFoldSlots : (y - kYFmx) % kFmxY; }
/// (lot 0812D modfm) LFO+ encoder 7: FAST.
constexpr int kLfoFastEnc = 6;
/// (29/12) FILTRE 2/2 FOLD: the five of FOLD, then its TYPE, and what a whole voice keeps of its own: ENVELOPE, FILTER. -1: none.
constexpr int kFoldPageSlots = kFoldSlots + 3;
constexpr int foldPageSlot(int enc) { return enc < 0 || enc >= kFoldPageSlots ? -1 : enc < kFoldSlots ? FX_FOLD + enc : enc == kFoldSlots ? FX_FTYPE : enc == kFoldSlots + 1 ? FX_OWNE : FX_OWNF; }
/// (lot 24) AMP FILTER ENV encoder 5: VEL>VOL, next to the page of Vel>Acc (its eight encoders are taken).
constexpr int kVelVolEnc = 4;
/// SOURCE:FM encoder of an fmx slot (RATIO .. P.TIME on 4-8).
constexpr int kFmxEnc0 = FS_COUNT;
constexpr int yFmSlot(int y) { return (y - kYFm) % FS_COUNT; }
/// The sound (0 A, 1 B) of a native or an FM setting.
constexpr int ySound(int y) { return y >= kYOw ? (y - kYOw) / kOwSlots : y >= kYVv ? y - kYVv : y >= kYXm ? (y - kYXm) / kXmSlots : y >= kYFold ? (y - kYFold) / kFoldSlots : y >= kYFmx ? (y - kYFmx) / kFmxY : y >= kYTable ? y - kYTable : y >= kYFm ? (y - kYFm) / FS_COUNT : (y - 2) / kNatMax; }
/// FROM on the panel: the list without the machine itself.
constexpr int kFmFromCells = core::FMF_COUNT - 1;
constexpr int fmFromToCell(int from) { return from > kFmSelf ? from - 1 : from; }
constexpr int fmFromOfCell(int cell) { return cell >= kFmSelf ? cell + 1 : cell; }
constexpr int yNat(int snd, int k) { return 2 + (snd & 1) * kNatMax + k; }
constexpr int kPlayedAll = kFmRef + (kYCount - kYFm);
// (lot1512 ondebasse) ONDE's settings as targets of the jacks (CV IN, the routes) and lanes
// of automation: those its links reach (onde::destOf > 0), of A then of B, as values over
// their range. Refs after kPlayedAll (eff[] has room for them, filled only for the ones a
// jack or a route aims at), keys "A_OND_O1Pos".., after every target of before.
constexpr int kOndeTargetMax = 80;
constexpr int kOndeRef = kPlayedAll;
constexpr int kPlayedOnde = kOndeRef + 2 * kOndeTargetMax;
struct OndeTargets {
	int n = 0;
	int p[kOndeTargetMax] = {};
	char key[2][kOndeTargetMax][24] = {};
};
inline const OndeTargets& ondeTargets() {
	static const OndeTargets t = [] {
		OndeTargets o;
		for (int p = 0; p < onde::P_COUNT && o.n < kOndeTargetMax; p++)
			if (onde::destOf(p) > 0) {
				const char* nm = onde::dests()[onde::destOf(p)].name;
				for (int s = 0; s < 2; s++) {
					char* k = o.key[s][o.n];
					int w = std::snprintf(k, 24, "%c_OND_", s ? 'B' : 'A');
					for (const char* q = nm; *q && w < 23; q++)
						if (*q != ' ')
							k[w++] = *q;
					k[w] = 0;
				}
				o.p[o.n++] = p;
			}
		return o;
	}();
	return t;
}
constexpr int ondeRef(int s, int j) { return kOndeRef + (s & 1) * kOndeTargetMax + j; }
inline int ondeTargetOf(int p) {
	const OndeTargets& t = ondeTargets();
	for (int j = 0; j < t.n; j++)
		if (t.p[j] == p)
			return j;
	return -1;
}
constexpr int insLockId(int m) { return -2 - kXCount - m; }
constexpr int insOfLock(int id) { return id <= -2 - kXCount && id > -2 - kXCount - core::kInsertMain ? -2 - kXCount - id : -1; }
constexpr int yLockId(int y) { return -2 - kXCount - core::kInsertMain - y; }
constexpr int yOfLock(int id) {
	return id <= -2 - kXCount - core::kInsertMain && id > -2 - kXCount - core::kInsertMain - kYCount ? -2 - kXCount - core::kInsertMain - id : -1;
}
static_assert(kXCount + core::kInsertMain + kYCount <= 126, "a Y lock's id is a negative byte");
// (lot 1512, verrous) -128 and -127 are the pseudo locks RATCH and VEL (Sequencer.hpp).
static_assert(yLockId(kYCount - 1) > spore::kLockVel, "the Y locks stop above the pseudo locks RATCH and VEL");
static_assert(yLockId(kYCount - 1) > Step::kLockOnde, "(lot1512 ondebasse) the Y locks stop above ONDE's lock id");
static_assert(yLockId(kYCount - 1) > spore::kLockBend, "(lot2012 bend) and above the bend lock's id");
/// The pseudo refs the locks by key use for them (not in the table).
constexpr int kInsLockRef = kNatRef + 2 * kNatMax;
constexpr const char* kInsLockKeys[core::kInsertMain] = {"INS_MAIN4", "INS_MAIN5", "INS_MAIN6", "INS_MAIN7", "INS_MAIN8"};
static_assert(kXCount + core::kInsertMain <= 126, "an insert lock's id is a negative byte");
constexpr bool insRef(int ref) { return ref >= kInsRefBase && ref < kInsRefEnd; }
// --- (2026-11-23, lot v1 drives) THE TYPE OF THE DRIVE -------------------------------------
// AMPLI encoder 8 (Drv Pos until then, no free encoder near DRIVE): the drive's
// TYPE (core/Drive.hpp, spore::Son::drvType) and its place, on one encoder:
// SOFT>F, F>SOFT, HARD>F, F>HARD ... (">F": before the filter, Drv Pos PRE;
// "F>": after it, POST): one detent the place, two the type. Drv Pos stays the
// Rack param it was (a jack, LIVE, a step's lock reach it as before: with a
// step held the encoder is Drv Pos's lock). Its cell on the panel: after
// every other ref, one for A, one for B.
constexpr int kDrvTypeEnc = 7;
constexpr int kDrvTypeRef = kInsLockRef + core::kInsertMain;
constexpr int kDrvTypePlaces = 2 * core::drive::kTypes;
/// (2026-12-01) CHAIN (Surface::chainScene), PAS CHAIN encoder 8: NOTES / SCENE.
/// No Extra: its ref comes after every other one (a step's lock keeps the
/// dose's id, after the Extras, in the patches). Saved as "chainScene".
constexpr int kChainSonEnc = 7;
constexpr int kChainSonRef = kDrvTypeRef + 2;
static_assert(kFmRef == kChainSonRef + 1, "the FM's refs come after every other one");
constexpr const char* kChainSonKey = "SCENE_CHAIN";
constexpr const char* kChainSonNames[2] = {"NOTES", "SCENE"};
/// "HARD>F" / "F>HARD" (8 characters at most: the long names cut to five).
inline void drvTypeText(int v, char* out, size_t size) {
	static const char* const kShort[core::drive::kTypes] = {"SOFT", "HARD", "RECT", "DIGI", "SHAPE", "FUZZ", "FOLD", "TUBE", "STACK"};
	v = clampi(v, 0, kDrvTypePlaces - 1);
	if (v & 1)
		std::snprintf(out, size, "F>%s", kShort[v / 2]);
	else
		std::snprintf(out, size, "%s>F", kShort[v / 2]);
}
constexpr const char* kYKeys[kYCount] = {"LAYER", "SUB_KEY", "A_NAT1", "A_NAT2", "A_NAT3", "A_NAT4", "A_NAT5", "A_NAT6",
                                         "B_NAT1", "B_NAT2", "B_NAT3", "B_NAT4", "B_NAT5", "B_NAT6",
                                         "A_FM_FROM", "A_FM_AMT", "A_FM_TONE", "B_FM_FROM", "B_FM_AMT", "B_FM_TONE",
                                         "A_TABLE_SRC", "B_TABLE_SRC",
                                         "A_FM_RATIO", "A_FM_NORM", "A_FFM", "A_PENV", "A_PTIME", "A_LFO_FAST",
                                         "B_FM_RATIO", "B_FM_NORM", "B_FFM", "B_PENV", "B_PTIME", "B_LFO_FAST",
                                         "A_FOLD", "A_FOLD_SYM", "A_FOLD_POS", "A_FOLD_ENV", "A_FOLD_VEL",
                                         "B_FOLD", "B_FOLD_SYM", "B_FOLD_POS", "B_FOLD_ENV", "B_FOLD_VEL",
                                         "A_XMOD", "A_XMOD_AMT", "A_XMOD_RATIO", "B_XMOD", "B_XMOD_AMT", "B_XMOD_RATIO",
                                         "A_VEL_VOL", "B_VEL_VOL",
                                         "A_ENV_FULL", "A_FLT_LIST", "A_KEY_ON", "A_FOLD_TYPE", "B_ENV_FULL", "B_FLT_LIST", "B_KEY_ON", "B_FOLD_TYPE"};  // (lot2012 basses)
static_assert(kFmxY == 6 && kFoldSlots == 5, "kYKeys: six fmx of before a sound, then five FOLD a sound");
static_assert(FX_COUNT == 19 && kOwSlots == 4 && kXmSlots == 3, "kYKeys names nineteen fmx a sound (corr rythme, C13: the five of FOLD; lot2012 basses: the three of X-MOD; lot 24: VEL>VOL; 29/12: the four of a voice taken apart)");
static_assert(kNatMax == 6, "kYKeys names six natives a sound");
/// What X setting `i` is: its key (saved: the jacks, the locks), element, name, range.
struct XInfo {
	const char* key;
	const char* prefix;
	const char* name;
	float lo, hi;
	bool stepped;
	int tab, page;
};
inline XInfo xInfo(int i) {
	static const char* const kLfoKeys[2][LP_COUNT] = {{"A_LFO_FADE", "A_LFO_PHASE", "A_LFO_INVERT", "A_LFO_ONE", "A_LFO_DEST2", "A_LFO_DEPTH2"},
	                                                  {"B_LFO_FADE", "B_LFO_PHASE", "B_LFO_INVERT", "B_LFO_ONE", "B_LFO_DEST2", "B_LFO_DEPTH2"}};
	static const char* const kSubKeys[2][SX_COUNT] = {
	    {"A_SUB_SHAPE", "A_SUB_DROP", "A_SUB_DRIVE", "A_SUB_PITCH", "A_SUB_PTIME", "A_SUB_CLICK", "A_SUB_ATK", "A_SUB_DEC"},
	    {"B_SUB_SHAPE", "B_SUB_DROP", "B_SUB_DRIVE", "B_SUB_PITCH", "B_SUB_PTIME", "B_SUB_CLICK", "B_SUB_ATK", "B_SUB_DEC"}};
	if (i >= 0 && i < kXLfo)
		return {kSonKeys[SN_SENDA + i], "", kSonNames[SN_SENDA + i], 0.f, 1.f, false, core::TAB_FX, DP_FX};
	if (i >= kXLfo && i < kXSub) {
		int s = (i - kXLfo) / LP_COUNT, k = (i - kXLfo) % LP_COUNT;
		return {kLfoKeys[s][k], s ? "B" : "A", kLfoPlusNames[k], kLfoPlusMin[k], kLfoPlusMax[k], kLfoPlusStepped[k], core::TAB_MOD, DP_LFOPLUS};
	}
	if (i >= kXSub && i < kXCount) {
		int s = (i - kXSub) / SX_COUNT, k = (i - kXSub) % SX_COUNT;
		return {kSubKeys[s][k], s ? "B" : "A", kSubXNames[k], kSubXMin[k], kSubXMax[k], kSubXStepped[k], core::TAB_SOURCE, DP_SUBPLUS};
	}
	return {"", "", "", 0.f, 1.f, false, core::TAB_SOURCE, DP_SOURCE};
}
/// Its value in `s`.
inline float xValue(const Son& s, int i) {
	if (i >= 0 && i < kXLfo)
		return i ? s.sendB : s.sendA;
	if (i >= kXLfo && i < kXSub)
		return s.lfoPlus((i - kXLfo) / LP_COUNT, (i - kXLfo) % LP_COUNT);
	if (i >= kXSub && i < kXCount)
		return s.subX((i - kXSub) / SX_COUNT, (i - kXSub) % SX_COUNT);
	return 0.f;
}
/// Set as it plays (clamped, a switch rounded): no Undo, no text.
inline void xPlay(Son& s, int i, float v) {
	XInfo x = xInfo(i);
	v = clampf(std::isfinite(v) ? v : 0.f, x.lo, x.hi);
	if (x.stepped)
		v = static_cast<float>(std::lround(v));
	if (i >= 0 && i < kXLfo)
		(i ? s.sendB : s.sendA) = v;
	else if (i >= kXLfo && i < kXSub)
		s.lfo[(i - kXLfo) / LP_COUNT][(i - kXLfo) % LP_COUNT] = v;
	else if (i >= kXSub && i < kXCount)
		s.sub[(i - kXSub) / SX_COUNT][(i - kXSub) % SX_COUNT] = v;
}
/// One detent of the hand (Shift: finer). True when it moved.
inline bool xTurn(Son& s, int i, int delta, bool fine, float glueKnob) {
	if (i >= 0 && i < kXLfo)
		return sonTurn(s, SN_SENDA + i, delta, fine, glueKnob);
	if (i >= kXLfo && i < kXSub)
		return lfoPlusTurn(s, (i - kXLfo) / LP_COUNT, (i - kXLfo) % LP_COUNT, delta, fine);
	if (i >= kXSub && i < kXCount)
		return subXTurn(s, (i - kXSub) / SX_COUNT, (i - kXSub) % SX_COUNT, delta, fine);
	return false;
}
/// As the display writes it.
inline void xText(int i, float v, char* out, size_t size) {
	if (i >= 0 && i < kXLfo)
		sonText(SN_SENDA + i, v, out, size);
	else if (i >= kXLfo && i < kXSub)
		lfoPlusText((i - kXLfo) % LP_COUNT, v, out, size);
	else if (i >= kXSub && i < kXCount)
		subXText((i - kXSub) % SX_COUNT, v, out, size);
	else if (size)
		out[0] = 0;
}
/// (r1, M4) The lists whose lock is the index itself (byte = index), not a
/// share of the range: SUB SHAPE and LFO DEST 2 of A and B. A shape or a
/// destination added at the end of its list will not move the locks saved
/// (FAMILY's trap). No patch held them before (they came on 13/11).
inline bool xLockByIndex(int i) {
	if (i >= kXLfo && i < kXSub)
		return (i - kXLfo) % LP_COUNT == LP_DEST2;
	if (i >= kXSub && i < kXCount)
		return (i - kXSub) % SX_COUNT == SX_SHAPE;
	return false;
}
/// A step's lock of an X setting, on its range.
inline float xLockValue(int i, const Lock& l, float base = 0.f) {
	XInfo x = xInfo(i);
	if (xLockByIndex(i))
		return clampf(static_cast<float>(l.value), x.lo, x.hi);
	return x.lo + (x.hi - x.lo) * core::stepPlay(x.hi > x.lo ? (base - x.lo) / (x.hi - x.lo) : 0.f, core::unpackStep(l.value));
}
/// What Step::setLock() takes for value `v` of X setting `i` (0..1: byte / 255).
inline float xLockNorm(int i, float v) {
	XInfo x = xInfo(i);
	if (xLockByIndex(i))
		return clampf(std::round(v), 0.f, 255.f) / 255.f;
	return x.hi > x.lo ? (v - x.lo) / (x.hi - x.lo) : 0.f;
}
/// (r2) Y setting `y` as `s` holds it: LAYER, SUB KEY (an index), a native's offset.
inline float yValue(const Son& s, int y) {
	if (y == 0)
		return s.layer;
	if (y == 1)
		return s.subKey;
	if (yIsFm(y))
		return s.fm[ySound(y)][yFmSlot(y)];
	if (yIsTable(y))
		return static_cast<float>(s.tableSrc(ySound(y)));
	if (yIsFmx(y))
		return s.fmx[ySound(y)][yFmxSlot(y)];
	int i = clampi(y - 2, 0, 2 * kNatMax - 1);
	return s.nat[i / kNatMax][i % kNatMax];
}
/// Set as it plays (clamped, a switch rounded): no Undo, no text.
inline void yPlay(Son& s, int y, float v) {
	if (!std::isfinite(v))
		v = 0.f;
	if (y == 0)
		s.layer = static_cast<float>(clampi(static_cast<int>(std::lround(v)), 0, kLayerModes - 1));  // (lot1512 ondebasse) ETAGES
	else if (y == 1)
		s.subKey = static_cast<float>(clampi(static_cast<int>(std::lround(v)), 0, SK_COUNT - 1));
	else if (yIsFm(y))
		fmSet(s, ySound(y), yFmSlot(y), v);
	else if (yIsTable(y))
		s.table[ySound(y)] = v >= 0.5f && v < kTableSrcs - 0.5f ? static_cast<float>(std::lround(v)) : 0.f;
	else if (yIsFmx(y))
		fmxSet(s, ySound(y), yFmxSlot(y), v);
	else if (yIsNat(y))
		s.nat[(y - 2) / kNatMax][(y - 2) % kNatMax] = clampf(v, -1.f, 1.f);
}
/// A step's lock: LAYER / SUB KEY by their index, a native's offset over 0..254 (127 = 0, exactly).
/// (fm_wt) FM: FROM by its index (a machine added after them moves nothing), AMT and TONE over 0..255.
inline float yLockNorm(int y, float v) {
	if (yIsFm(y) && yFmSlot(y) != FS_FROM)
		return clampf(v, 0.f, 1.f);
	// (lot 0812D modfm) F.FM, P.TIME over 0..255, P.ENV over 0..254 (127 = 0, exactly); the switches by their index.
	if (yIsFmx(y) && !kFmxStepped[yFmxSlot(y)])
		return kFmxMin[yFmxSlot(y)] < 0.f ? std::round((clampf(v, -1.f, 1.f) + 1.f) * 127.f) / 255.f : clampf(v, 0.f, 1.f);
	if (y < 2 || y >= kYFm)
		return clampf(std::round(v), 0.f, 255.f) / 255.f;
	return std::round((clampf(v, -1.f, 1.f) + 1.f) * 127.f) / 255.f;
}
inline float yLow(int y) {
		return yIsNat(y) || (yIsFmx(y) && kFmxMin[yFmxSlot(y)] < 0.f) ? -1.f : 0.f;
	}
inline float yLockValue(int y, const Lock& l, float base = 0.f) {
	if (l.value > 255) {
		const float lo = yLow(y);
		return lo + (1.f - lo) * core::stepPlay((base - lo) / (1.f - lo), core::unpackStep(l.value));
	}
	if (yIsFm(y) && yFmSlot(y) != FS_FROM)
		return l.value / 255.f;
	if (yIsFmx(y) && !kFmxStepped[yFmxSlot(y)])
		return kFmxMin[yFmxSlot(y)] < 0.f ? clampf(static_cast<float>(l.value) / 127.f - 1.f, -1.f, 1.f) : l.value / 255.f;
	if (yIsFmx(y))
		return clampf(static_cast<float>(l.value), kFmxMin[yFmxSlot(y)], kFmxMax[yFmxSlot(y)]);
	if (y < 2 || y >= kYFm)
		return static_cast<float>(l.value);
	return clampf(static_cast<float>(l.value) / 127.f - 1.f, -1.f, 1.f);
}
/// What the jacks and LIVE aim at: modTable() (the same indices), then the
/// dose, then (2026-11-13) the X settings (SEND A / B, LFO+, SUB+).
inline const core::ModTable& jackTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t = modTable();
		core::ModTarget m;
		m.set(kDoseKey, "", "Dose", kDoseRef, 0.f, 1.f, false);
		t.add(m, core::TAB_FX, DP_INSERT);
		for (int i = 0; i < kXCount; i++) {
			XInfo x = xInfo(i);
			m.set(x.key, x.prefix, x.name, xRef(i), x.lo, x.hi, x.stepped);
			t.add(m, x.tab, x.page);
		}
		// (2026-11-13, ultime v2_a) then the insert's main settings, every effect.
		core::insertModAdd(t, "", "", kInsRefBase, core::TAB_FX, DP_INSERT);
		// (r1) then LAYER (MORPH / STACK) and SUB KEY (NOTE / ROOT), SOURCE 4/4.
		m.set(kLayerKey, "", "Layer", kLayerRef, 0.f, static_cast<float>(LY_COUNT - 1), true);
		t.add(m, core::TAB_SOURCE, DP_LAYER);
		m.set(kSubKeyKey, "", "Sub Key", kSubKeyRef, 0.f, static_cast<float>(SK_COUNT - 1), true);
		t.add(m, core::TAB_SOURCE, DP_LAYER);
		// (r2) then the six NATIVE settings of A and of B (their offsets, -1..1).
		static const char* const kNatNames[kNatMax] = {"Nat 1", "Nat 2", "Nat 3", "Nat 4", "Nat 5", "Nat 6"};
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < kNatMax; k++) {
				m.set(kYKeys[yNat(s, k)], s ? "B" : "A", kNatNames[k], natRef(s, k), -1.f, 1.f, false);
				t.add(m, core::TAB_SOURCE, DP_LAYER);
			}
		// (fm_wt) then the amount and the tone of the FM of A and of B.
		for (int s = 0; s < 2; s++)
			for (int k = FS_AMT; k < FS_COUNT; k++) {
				m.set(kYKeys[yFm(s, k)], s ? "B" : "A", kFmNames[k], yRef(yFm(s, k)), 0.f, 1.f, false);
				t.add(m, core::TAB_SOURCE, DP_FM);
			}
		// (lot 0812D modfm) then F.FM, P.ENV, P.TIME of A and of B.
		for (int s = 0; s < 2; s++)
			for (int k = FX_FFM; k <= FX_PTIME; k++) {
				m.set(kYKeys[yFmx(s, k)], s ? "B" : "A", kFmxNames[k], yRef(yFmx(s, k)), kFmxMin[k], kFmxMax[k], false);
				t.add(m, core::TAB_SOURCE, DP_FM);
			}
		// (corr rythme, C13) then FOLD, SYMM, F.ENV, F.VEL of A and of B (PLACE: a switch, a lock only).
		for (int s = 0; s < 2; s++)
			for (int k = FX_FOLD; k < FX_XMODE; k++) {
				if (kFmxStepped[k])
					continue;
				m.set(kYKeys[yFmx(s, k)], s ? "B" : "A", kFmxNames[k], yRef(yFmx(s, k)), kFmxMin[k], kFmxMax[k], false);
				t.add(m, core::TAB_FILTRE, DP_FOLD);
			}
		{  // (lot1512 ondebasse) then ONDE's settings its links reach, of A and of B
			const OndeTargets& ot = ondeTargets();
			for (int s = 0; s < 2; s++)
				for (int j = 0; j < ot.n; j++) {
					const onde::ParamDef& d = onde::params()[ot.p[j]];
					m.set(ot.key[s][j], s ? "B" : "A", onde::dests()[onde::destOf(ot.p[j])].name, ondeRef(s, j), d.lo, d.hi, d.stepped);
					t.add(m, core::TAB_SOURCE, DP_MATRIX);
				}
		}
		// (lot2012 basses) then X-MOD's AMOUNT and RATIO of A and of B (MODE: a switch, a lock only).
		for (int s = 0; s < 2; s++)
			for (int k = FX_XAMT; k < FX_XMODE + kXmSlots; k++) {
				m.set(kYKeys[yFmx(s, k)], s ? "B" : "A", kFmxNames[k], yRef(yFmx(s, k)), kFmxMin[k], kFmxMax[k], false);
				t.add(m, core::TAB_SOURCE, DP_XMOD);
			}
		for (int s = 0; s < 2; s++) {  // (lot 24) then VEL>VOL of A and of B
			m.set(kYKeys[yFmx(s, FX_VVOL)], s ? "B" : "A", kFmxNames[FX_VVOL], yRef(yFmx(s, FX_VVOL)), 0.f, 1.f, false);
			t.add(m, core::TAB_AMPLI, DP_AMPFILT);
		}
		return &t;
	}();
	return *table;
}
/// (lot 7) AMP PITCH+SUB ENV: the pitch of the body at a new note (FM's P.ENV, P.TIME), the drop of the
/// SUB and its own envelope (SUB+): each encoder's page and encoder there.
constexpr int kAmpPitchSlots = 6;
constexpr int kAmpPitchFrom[kAmpPitchSlots][2] = {{DP_FM, kFmxEnc0 + FX_PENV}, {DP_FM, kFmxEnc0 + FX_PTIME}, {DP_SUBPLUS, SX_PITCH},
	{DP_SUBPLUS, SX_PTIME}, {DP_SUBPLUS, SX_ATK}, {DP_SUBPLUS, SX_DEC}};
/// Its ref for sound `sound`, an X (xIndex) or a Y (yIndex) setting; -1 = none.
inline int ampPitchRef(int sound, int enc) {
	if (enc < 0 || enc >= kAmpPitchSlots)
		return -1;
	const int* from = kAmpPitchFrom[enc];
	return from[0] == DP_FM ? yRef(yFmx(sound, from[1] - kFmxEnc0)) : subXRef(sound, from[1]);
}
/// (lot 7) The NATIVE setting of `family` encoder `enc` of AMP MOD ENV turns: its envelopes in order; -1 = none.
inline int natEnvAt(int family, int enc) {
	static const char* const kWords[] = {"Slow", "Rise", "Fall", "Curve", "Acc Dec", "Car Rel", "P.Env", "Decay", "Mod Dec", "Env 2", "Trapez"};
	for (int k = 0; k < natCount(family); k++) {
		const char* name = natInfo(family, k).name;
		bool env = std::strncmp(name, "Env>", 4) == 0;
		for (const char* w : kWords)
			env = env || std::strcmp(name, w) == 0;
		// After the attack; the Sweep of BENJOLIN and BLIPPOO is an oscillator's, with no end.
		env = env || ((family == F_DEVIL || family == F_ONEBIT) && std::strcmp(name, "Sweep") == 0);
		if (env && enc-- == 0)
			return k;
	}
	return -1;
}
/// The setting of Son.hpp (SonSlot) encoder `enc` of page `page` shows: FX 1/4
/// encoders 7-8 (SEND A / B), FX 4/4 DYN (by SHOW), (2026-11-13) FX 5/5
/// SEND/DUCK; -1 = none.
inline int sonSlotOf(int page, int enc, int dynShow) {
	(void) kSendEnc;  // (corr2 surface, S15) the sends: FX 5/5 SEND/DUCK only
	return page == DP_DYN                 ? dynSlot(dynShow, enc)
	       : page == DP_SENDDUCK            ? sendDuckSlot(enc)
	                                        : -1;
}
constexpr const char* kExtraKeys[X_COUNT] = {"X_LENGTH", "X_FOLLOW", "X_FILL", "GEN_STYLE", "GEN_DENSITY", "GEN_ACCENTS", "GEN_SLIDES",
	"GEN_RANGE", "GEN_SWING", "GEN_KICK", "SCENE_AUTOSTORE", "PAT_DUO", "PAT_NEXT", "PAT_TIMES", "PAT_BLEN"};
/// The range of an extra (the editor's cell, the encoder) and its default.
/// Next: 0 = none, 1..8 = the pattern.
constexpr float extraMin(int x) { return x == X_LENGTH || x == X_TIMES || x == X_BLEN ? 1.f : 0.f; }
constexpr float extraMax(int x) {
	return x == X_LENGTH || x == X_BLEN ? static_cast<float>(kSteps) : x == X_GSTYLE ? static_cast<float>(GS_COUNT - 1) : x == X_GRANGE ? static_cast<float>(kGenRangeMax)
	       : x == X_GKICK ? static_cast<float>(GK_COUNT - 1) : isGen(x) ? 100.f : x == X_NEXT ? static_cast<float>(kUserPatterns)
	       : x == X_TIMES ? static_cast<float>(kChainTimesMax) : 1.f;
}
constexpr float extraDefault(int x) {
	return x == X_LENGTH || x == X_BLEN ? 16.f : x == X_FOLLOW ? 1.f : x == X_GDENSITY ? 50.f : x == X_GACCENTS ? 35.f : x == X_GSLIDES ? 25.f : x == X_GRANGE ? 4.f
	       : x == X_AUTOSTORE || x == X_TIMES ? 1.f : 0.f;
}
/// A setting of PAS that is no param, as the Push and the panel write it:
/// "16", "on", "ROLLING", "50%", "+4 deg", "AVOID".
inline void extraText(int x, float v, char* out, size_t size) {
	int n = static_cast<int>(std::lround(v));
	if (x == X_LENGTH || x == X_BLEN)
		std::snprintf(out, size, "%d", n);
	else if (x == X_NEXT)
		std::snprintf(out, size, "%s", n > 0 ? session::sceneTag(n - 1) : "none");  // (patterns32) "B3"
	else if (x == X_TIMES)
		std::snprintf(out, size, "x%d", n);
	else if (x == X_GSTYLE)
		std::snprintf(out, size, "%s", kGenStyleNames[clampi(n, 0, GS_COUNT - 1)]);
	else if (x == X_GKICK)
		std::snprintf(out, size, "%s", kGenKickNames[clampi(n, 0, GK_COUNT - 1)]);
	else if (x == X_GRANGE)
		std::snprintf(out, size, n ? "+%d deg" : "root", n);
	else if (isGen(x))
		std::snprintf(out, size, "%d%%", n);
	else
		std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off");
}
/// The name of encoder `enc` of page `page` as the Push writes it: TONE 1 /
/// TONE 2 are what they are on `family`, the LFO's short names.
inline const char* slotName(int page, int enc, int family) {
	static const char* const kLfoLabels[kLfoParams] = {core::words::kLfoRate, "Sync", "Wave", "Dest", "Depth", "Retrig"};
	if (page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
		return "";
	int slot = kPageSlots[page][enc];
	if (slot < 0)
		return "";
	if (slot >= kExtra)
		return kExtraNames[slot - kExtra];
	if (slot >= kMachine)
		return spec(slot - kMachine).name;
	if (slot == S_TONE1)
		return kTone1Names[clampi(family, 0, F_COUNT - 1)];
	if (slot == S_TONE2)
		return kTone2Names[clampi(family, 0, F_COUNT - 1)];
	if (slot >= S_CRY)
		return spec(soundId(0, slot)).name;  // (v2-spore) the CRY and the DIRT
	if (slot >= S_LFORATE)
		return kLfoLabels[slot - S_LFORATE];
	return spec(slot).name;
}
/// The cells of the editor: every page of the eight tabs, sound A then B, from
/// the same description as the jacks (describeControl), the names as the Push
/// writes them (`famA`, `famB`: the families, for TONE 1 / TONE 2), the
/// settings of PAS that are no param, the insert and the two pages of the
/// jacks drawn by Core's pieces, and the views: the amp envelope (AMPLI), the
/// filter and its envelope (FILTRE), the LFO (MOD).
inline void editorBuild(core::EditorTable& t, int famA = F_CMOS, int famB = F_CMOS, int dynShow = SHOW_GLUE) {
	const int fam[2] = {famA, famB};
	t.build(kTabs, 2, [&](int page, int enc, int sound, core::EditCell& c) {
		if (page == DP_AMPPITCH) {  // (lot 7) the cells of FM and SUB+
			if (enc >= kAmpPitchSlots)
				return false;
			const int* from = kAmpPitchFrom[enc];
			page = from[0];
			enc = from[1];
		}
		else if (page == DP_AMPMOD) {  // the cells of NATIVE
			enc = natEnvAt(fam[sound & 1], enc);
			if (enc < 0)
				return false;
			page = DP_LAYER;
		}
		if (page == DP_AMPLI && enc == kDrvTypeEnc) {  // (2026-11-23, v1 drives) the drive's TYPE and place
			// its key is Drv Pos's (the jacks' target it stands for on the panel: the
			// modulation ring of Drv Pos is drawn there), its ref the cell's own
			c.t.set(spec(soundId(sound & 1, S_DRVPOS)).key, sound ? "B" : "A", "Drv Type", kDrvTypeRef + (sound & 1), 0.f, kDrvTypePlaces - 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (describeControl(page, enc, sound, c.t)) {
			c.def = spec(c.t.ref).def;
			std::snprintf(c.t.name, sizeof(c.t.name), "%s", slotName(page, enc, fam[sound & 1]));
			return true;
		}
		if (page == DP_CLIP && enc < CE_COUNT && enc != CE_LEN) {
			// PAGE 1..2, REST / TIE a button (a click = one, in step record), OCT.
			float lo = enc == CE_PAGE ? 1.f : enc == CE_OCT ? static_cast<float>(-kMaxOctave) : 0.f;
			float hi = enc == CE_PAGE ? static_cast<float>(core::pagesOf(kSteps)) : enc == CE_OCT ? static_cast<float>(kMaxOctave) : 1.f;
			c.t.set(kClipKeys[enc], "", kClipEncNames[enc], kClipRef + enc, lo, hi, true);
			c.def = enc == CE_PAGE ? 1.f : 0.f;
			return true;
		}
		// (2026-11-05) SEND A / B (FX 1/4), the detail of the glue and the duck
		// (FX 4/4 DYN, as SHOW shows it: the panel is rebuilt when it changes).
		int sn = sonSlotOf(page, enc, dynShow);
		if (sn == SN_DDEPTH || sn == SN_DRELEASE) {
			int id = sn == SN_DDEPTH ? M_SCDEPTH : M_SCREL;
			const Spec& sp = spec(id);
			c.t.set(sp.key, "", sn == SN_DDEPTH ? "Duck" : "DuckRel", id, sp.min, sp.max, false);
			c.def = sp.def;
			return true;
		}
		if (sn >= 0 && sn < SN_COUNT) {
			c.t.set(kSonKeys[sn], "", kSonNames[sn], kSonRef + sn, kSonMin[sn], kSonMax[sn], kSonStepped[sn]);
			Son d;
			c.def = sn == SN_SHOW ? 0.f : sonValue(d, sn, spec(M_GLUE).def, 0);
			return true;
		}
		if (page == DP_CHAIN && (enc == kChordFollowEnc || enc == kChordSrcEnc)) {
			// (2026-11-05) wave 3: chord follow, CHORDS and FROM.
			bool f = enc == kChordFollowEnc;
			c.t.set(f ? kChordFollowKey : kChordSrcKey, "", f ? "Chords" : "From", f ? kChordFollowRef : kChordSrcRef, 0.f,
			        static_cast<float>((f ? static_cast<int>(core::CF_COUNT) : static_cast<int>(core::CS_COUNT)) - 1), true);
			c.def = 0.f;
			return true;
		}
		if (page == DP_CHAIN && enc == kChainSonEnc) {  // (2026-12-01)
			c.t.set(kChainSonKey, "", "Chain", kChainSonRef, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (page == DP_MACHINE && enc == kRackNrgEnc) {
			// (2026-11-05) RACK NRG: OFF, ENERGY, A<>B.
			c.t.set(kRackNrgKey, "", "Rack NRG", kRackNrgRef, 0.f, static_cast<float>(RN_COUNT - 1), true);
			c.def = static_cast<float>(RN_OFF);
			return true;
		}
		if (page == DP_SUB && enc == kOutSafeEnc) {
			// (2026-11-12) OUTPUT: RAW, SAFE.
			c.t.set(kOutSafeKey, "", "Output", kOutSafeRef, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		}
		if (page == DP_LFOPLUS && enc < LP_COUNT) {
			// (2026-11-12) LFO+ of sound A / B.
			c.t.set(kLfoPlusKeys[enc], sound ? "B" : "A", kLfoPlusNames[enc], lfoPlusRef(sound, enc), kLfoPlusMin[enc], kLfoPlusMax[enc],
			        kLfoPlusStepped[enc]);
			c.def = 0.f;
			return true;
		}
		if (page == DP_SUBPLUS && enc < SX_COUNT) {
			// (2026-11-13) SUB+ of sound A / B.
			c.t.set(kSubXKeys[enc], sound ? "B" : "A", kSubXNames[enc], subXRef(sound, enc), kSubXMin[enc], kSubXMax[enc], kSubXStepped[enc]);
			c.def = kSubXDef[enc];
			if (!kSubXStepped[enc])
				c.turned = true;
			return true;
		}
		if (page == DP_GEN && enc == kGenTargetEnc) {
			// (2026-11-13) GEN's TARGET: NOTES, SOUND, ALL.
			c.t.set(kGenTargetKey, "", "Target", kGenTargetRef, 0.f, static_cast<float>(GT_COUNT - 1), true);
			c.def = 0.f;
			return true;
		}
		if (page == DP_LAYER && enc < natCount(fam[sound & 1]) && enc < kNatMax) {
			// (r2) the NATIVE settings of the family (their offset: 0 = the family's own). (1.5) The knob's travel is
			// what the setting reaches: before, up to half of it did nothing. A list grown (natSpan) has its new ones under the first.
			const NativeInfo& n = natInfo(fam[sound & 1], enc);
			const float first = natOffset(fam[sound & 1], enc, n.lo), last = natOffset(fam[sound & 1], enc, n.old > 0 ? n.lo + natSpan(n) : n.hi);
			c.t.set(kYKeys[yNat(sound, enc)], sound ? "B" : "A", n.name, natRef(sound, enc), n.old > 0 ? natOffset(fam[sound & 1], enc, n.hi) : first, last, false);
			c.def = 0.f;
			c.turned = true;
			return true;
		}
		if (page == DP_FM && enc < FS_COUNT) {
			// (fm_wt) FM by another machine, of sound A / B.
			const bool from = enc == FS_FROM;
			c.t.set(kYKeys[yFm(sound, enc)], sound ? "B" : "A", kFmNames[enc], yRef(yFm(sound, enc)), 0.f, from ? kFmFromCells - 1.f : 1.f, from);
			c.def = kFmDef[enc];
			return true;
		}
		if ((page == DP_FM && enc >= kFmxEnc0 && enc < kFmxEnc0 + FX_FAST) || (page == DP_LFOPLUS && enc == kLfoFastEnc)) {
			// (lot 0812D modfm) RATIO .. P.TIME, FAST of sound A / B.
			const int k = page == DP_LFOPLUS ? static_cast<int>(FX_FAST) : enc - kFmxEnc0;
			c.t.set(kYKeys[yFmx(sound, k)], sound ? "B" : "A", kFmxNames[k], yRef(yFmx(sound, k)), kFmxMin[k], kFmxMax[k], kFmxStepped[k]);
			c.def = kFmxDef[k];
			if (!kFmxStepped[k])
				c.turned = true;
			return true;
		}
		if (page == DP_AMPFILT && enc == kVelVolEnc) {  // (lot 24) VEL>VOL of sound A / B
			c.t.set(kYKeys[yFmx(sound, FX_VVOL)], sound ? "B" : "A", kFmxNames[FX_VVOL], yRef(yFmx(sound, FX_VVOL)), 0.f, 1.f, false);
			c.def = kFmxDef[FX_VVOL];
			c.turned = true;
			return true;
		}
		if (page == DP_XMOD && enc < kXmSlots) {
			// (lot2012 basses) X-MOD: MODE, AMOUNT, RATIO of sound A / B.
			const int k = FX_XMODE + enc;
			c.t.set(kYKeys[yFmx(sound, k)], sound ? "B" : "A", kFmxNames[k], yRef(yFmx(sound, k)), kFmxMin[k], kFmxMax[k], kFmxStepped[k]);
			c.def = kFmxDef[k];
			if (!kFmxStepped[k])
				c.turned = true;
			return true;
		}
		if (page == DP_FOLD && enc < kFoldPageSlots) {
			// (corr rythme, C13) FOLD, SYMM, PLACE, F.ENV, F.VEL of sound A / B.
			const int k = foldPageSlot(enc);
			c.t.set(kYKeys[yFmx(sound, k)], sound ? "B" : "A", kFmxNames[k], yRef(yFmx(sound, k)), kFmxMin[k], kFmxMax[k], kFmxStepped[k]);
			c.def = kFmxDef[k];
			if (!kFmxStepped[k])
				c.turned = true;
			return true;
		}
		if (page == DP_TABLE && enc == 0) {
			// (fm_wt) TABLE SRC of sound A / B (the files: the module's menu, a drop).
			c.t.set(kYKeys[kYTable + (sound & 1)], sound ? "B" : "A", "TableSrc", yRef(kYTable + (sound & 1)), 0.f, kTableSrcs - 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (page == DP_LAYER && (enc == kLayerEnc || enc == kSubKeyEnc)) {
			// (2026-11-13) LAYER: MORPH, STACK; SUB KEY: NOTE, ROOT.
			bool ly = enc == kLayerEnc;
			c.t.set(ly ? kLayerKey : kSubKeyKey, "", ly ? "Layer" : "Sub Key", ly ? kLayerRef : kSubKeyRef, 0.f, ly ? kLayerModes - 1.f : 1.f, true);
			c.def = 0.f;
			return true;
		}
		int x = extraOf(page, enc);
		if (x < 0)
			return false;
		c.t.set(kExtraKeys[x], "", kExtraNames[x], kEditExtra + x, extraMin(x), extraMax(x), true);
		c.def = extraDefault(x);
		if (x == X_LENGTH || x == X_BLEN || x == X_TIMES || (isGen(x) && x != X_GSTYLE && x != X_GKICK))
			c.turned = true;  // a length, a percentage: turned, not listed
		return true;
	});
	t.setElement(0, "A");
	t.setElement(1, "B");
	t.setPage(DP_FM, core::EP_CELLS, "SOURCE:FM");
	for (int p = DP_AMPFILT; p <= DP_AMPMOD; p++) {  // (lot 7)
		char title[24];
		std::snprintf(title, sizeof(title), "AMP:%s", kPageNames[p]);
		t.setPage(p, core::EP_CELLS, title);
	}
	t.setPage(DP_TABLE, core::EP_CELLS, "SOURCE:TABLE");
	t.setPage(DP_INSERT, core::EP_INSERT, "FX:INSERT");
	t.setPage(DP_INSERT2, core::EP_INSERT2, "FX:INSERT 2");
	t.setPage(DP_SENDDUCK, core::EP_CELLS, "FX:REVERB/ECHO/DUCK");  // (dekel vue) once SEND/DUCK
	t.setPage(DP_CVIN, core::EP_CVIN, "MOD:CV IN");
	t.setPage(DP_CVOUT, core::EP_CVOUT, "MOD:CV OUT");
	t.setPage(DP_GEN, core::EP_CELLS, "SEQ:GEN");
	t.setPage(DP_ENV, core::EP_EMPTY, "SEQ:ENV");  // per step: the step's menu on the panel
	t.setPage(DP_CHAIN, core::EP_CELLS, "SEQ:CHAIN");
	t.setPage(DP_CLIP, core::EP_CELLS, "SEQ:CLIP");
	t.setPage(DP_STEP, core::EP_EMPTY, "SEQ:STEP");
	t.setPage(DP_ARP, core::EP_EMPTY, "SEQ:ARP");  // (lot2012 arp) the Push's alone  // per step: the step's menu on the panel
	for (int s = 0; s < 2; s++) {
		t.addView(core::EV_FILTER, DP_FILTRE, s, "FILTER", soundId(s, S_CUTOFF), soundId(s, S_RESO), soundId(s, S_ENVAMT), soundId(s, S_FILTER));
		t.addView(core::EV_ADSR, DP_FILTRE, s, "FILTER ENV", soundId(s, S_FATTACK), soundId(s, S_DECAY), soundId(s, S_FSUSTAIN), -1);
		t.addView(core::EV_ADSR, DP_AMPFILT, s, "FILTER ENV", soundId(s, S_FATTACK), soundId(s, S_DECAY), soundId(s, S_FSUSTAIN), -1);
		t.addView(core::EV_ADSR, DP_AMPLI, s, "AMP ENV", soundId(s, S_ATTACK), soundId(s, S_ADECAY), soundId(s, S_SUSTAIN), soundId(s, S_RELEASE));
		t.addView(core::EV_LFO, DP_MOD, s, "LFO", soundId(s, S_LFORATE), soundId(s, S_LFOWAVE), soundId(s, S_LFODEPTH));
	}
	t.linkMods(modTable());
}

/// Why the setting `ref` of the panel moves nothing on the sound it belongs to, or nullptr: what each family reads
/// (Bodies.hpp, process). `v(ref)`: what a setting has now. The volume of a 303 is its own; Decay, Sustain and Release
/// shape its SUB all the same: they do nothing only when the SUB is at 0.
template <class V>
inline const char* deafWhy(int ref, V v) {
	const int y = yIndex(ref), snd = ref >= 0 && ref < kParamCount ? soundOfId(ref) : yIsFm(y) || yIsFmx(y) || yIsTable(y) ? ySound(y) : -1;
	if (snd < 0 || snd > 1)
		return nullptr;
	const int f = clampi(static_cast<int>(std::lround(v(soundId(snd, S_FAMILY)))), 0, F_COUNT - 1);
	if (yIsTable(y))
		return f == F_NEURO ? nullptr : "only NEURO reads a wavetable";
	if (yIsFm(y))
		return fmFamily(f) ? nullptr : "this sound takes no FM";
	if (yIsFmx(y)) {
		const int k = yFmxSlot(y);
		if ((k == FX_RATIO || k == FX_NORM) && !fmFamily(f))
			return "this sound takes no FM";
		if (fmxIsXm(k) && !xmodFamily(f))
			return "this sound takes no X-MOD";
		if (k == FX_OWNE)
			return ownEnvelope(f) ? nullptr : "this sound always has its two whole envelopes";
		if (k == FX_OWNF)
			return wholeVoice(f) ? nullptr : "this sound always goes through the filter of the list";
		if (k == FX_FFM) {
			const bool own = wholeVoice(f) && v(yRef(yFmx(snd, FX_OWNF))) < 0.5f;
			const int ft = clampi(static_cast<int>(std::lround(v(soundId(snd, S_FILTER)))), 0, FT_COUNT - 1);
			if (own ? f != F_ACID && f != F_DEVIL && f != F_BOARD : ft != FT_DIODE && ft != FT_LADDER)
				return "only the filters 303 and LADDER take it";
		}
		return nullptr;
	}
	return nullptr;  // (29/12) the filter, the envelopes: a voice that did not read one opens to it as it is turned (voiceOpens)
}

/// The buttons of the panel's editor (core::EditorLink::act): what the Push
/// does by a button on SPORE and no encoder turns. Their state is published
/// (EditorLink::action) for the panel to light them.
enum PanelAction {
	PA_COPY_BA,    // Shift + In: B copied into A
	PA_COPY_AB,    // Shift + Out: A copied into B
	PA_MUTATE,     // New
	PA_DICE,       // Shift + New: another seed
	PA_DOUBLE,     // Double
	PA_QUANTIZE,   // Quantize
	PA_LATCH,      // KEYS: LATCH
	PA_ROLL,       // KEYS: ROLL (Repeat held)
	PA_SEQ,        // KEYS / PATTERNS: SEQ
	PA_ACCENT,     // Accent: every note accented
	PA_OCT_DOWN,   // Octave - (the pen, the keyboards)
	PA_OCT_UP,     // Octave +
	PA_FAMINIT,    // SOUND: FAM INIT of sound `arg`
	PA_LINE,       // PATTERNS: line `arg`
	PA_LINE_STOP,  // PATTERNS: STOP
	PA_LINE_COPY,  // PATTERNS: COPY
	PA_TLATCH,     // PATTERNS: T-LATCH
	PA_SYNC,       // PATTERNS: SYNC (bar / beat)
	PA_PATCH,      // Browse: factory patch `arg`
	PA_USER_SAVE,  // User: save (the module does it: Surface::userSaveAsked)
	// (2026-10-26) GEN, the bass line generator (Generator.hpp)
	PA_GEN,        // Shift + New: a new line by the GEN settings (state: 1 = FORET's kick is seen)
	PA_GEN_STYLE,  // Shift + New + a pad of the bottom row: style `arg`, and a new line (state: the style)
	// (2026-11-03) MUTATE anchored (Mutate.hpp)
	PA_ANCHOR,       // Delete + New: back to the anchor (state: 1 = a variation plays, its anchor kept)
	PA_MUTATE_KIND,  // Shift + New + a pad of row 2: a mutation of kind `arg` (MutKind; state: the style MUTATE hears)
	PA_SWAP_AB,      // (app) A and B change places
	PA_COUNT
};

/// What the panel draws, published by the audio thread (atomics only).
struct Shown {
	std::atomic<int> mode{0}, edit{0}, famA{F_CMOS}, famB{F_CMOS}, filterA{FT_MS20}, filterB{FT_MS20};
	std::atomic<int> step{-1}, length{16}, pattern{0}, line{-1}, page{0}, sound{-1}, transpose{0};
	std::atomic<float> morph{0.f}, subLevel{0.f}, bodyLevel{0.f}, duck{1.f};
	std::atomic<int> dynShow{0};  // (2026-11-05) FX 4/4 DYN: GLUE or DUCK (the panel rebuilds on it)
	std::atomic<int> lfoFast{0};  // (lot 0812F, insertb) LFO+ FAST: bit 0 A, bit 1 B (the panel's Rate in FAST); (29/12) FILTER of the list: bits 2, 3 (shownBits)
	std::atomic<uint32_t> steps[kSteps];
	std::atomic<float> scope[kScope], scopeSc[kScope];
	std::atomic<int> scopePos{0};
	std::atomic<int> scene{0}, pendingScene{-1};
	std::atomic<uint32_t> scenesUsed{1};
	std::atomic<float> energy{0.f}, glide{0.f};
	std::atomic<bool> scWired{false}, latch{false}, roll{false}, seqOn{true}, gate{false};
	// For the menu of a step on the panel: vel | prob << 7 | cond << 14 |
	// ratchet << 19 | (octave + 2) << 22; the size of the mood.
	std::atomic<uint32_t> stepMore[kSteps];
	std::atomic<int> scaleSize{7};
	// The pitch of each step in semitones from C4 (its name on the panel), its
	// register (0 low, 1 mid, 2 high); the note the sequencer plays (-1000 none).
	std::atomic<int> stepSemi[kSteps];
	std::atomic<int> stepRegister[kSteps];
	std::atomic<int> playSemi{-1000};
	// (2026-11-02) the ENV of each step (its menu); DUO, the pattern edited's
	// chain and the line shown (0 A, 1 B's own).
	std::atomic<int> stepEnv[kSteps];
	std::atomic<int> stepTime[kSteps];  // (28/12) the card of a step: gate | (micro + 12) << 8
	std::atomic<bool> duo{false};
	std::atomic<int> lane{0}, chainNext{-1}, chainTimes{1};
	Shown() {
		for (auto& s : stepEnv)
			s.store(0, std::memory_order_relaxed);
		for (auto& s : stepTime)
			s.store(12 << 8, std::memory_order_relaxed);
		for (auto& s : steps)
			s.store(0, std::memory_order_relaxed);
		for (auto& s : stepMore)
			s.store(100u | (100u << 7) | (1u << 19) | (2u << 22), std::memory_order_relaxed);
		for (int i = 0; i < kSteps; i++) {
			stepSemi[i].store(0, std::memory_order_relaxed);
			stepRegister[i].store(1, std::memory_order_relaxed);
		}
		for (int i = 0; i < kScope; i++) {
			scope[i].store(0.f, std::memory_order_relaxed);
			scopeSc[i].store(0.f, std::memory_order_relaxed);
		}
	}
};

/// An edit of a step asked from the panel (the UI thread): the surface takes
/// it on the audio thread (Surface::takePanelEdits), with its Undo.
enum PanelOp : uint8_t {
	PO_TAP,       // empty = the pen's note, a note / a tie = erased
	PO_LAST,      // the last step here (the length)
	PO_DEGREE,    // the note `a` degrees further (the wheel)
	PO_OCTAVE,    // `a` octaves further (Shift + wheel)
	PO_NOTE,      // degree `a` of the mood, octave `b`
	PO_ACCENT,    // on / off
	PO_SLIDE,     // on / off
	PO_TIE,       // a tie
	PO_REST,      // a rest
	PO_VEL,       // velocity `a` (1..127)
	PO_PROB,      // probability `a` (0..100)
	PO_COND,      // condition `a` (Cond)
	PO_RATCH,     // ratchet `a` (1..4)
	PO_PAGE,      // the page `a` of the STEP view on the Push
	// (2026-10-26, the editor of the panel: the rest of the step's grammar)
	PO_GATE,      // its length `a` (0..100 % of the step)
	PO_MICRO,     // its micro-timing `a` (-12..12: EARLY / LATE)
	PO_COPY,      // step `a` copied here (Duplicate + a step + another)
	PO_CLEAR,     // cleared, its locks too (Delete + step)
	PO_TIE_FROM,  // tied from the note before it up to here (a step held + a step further)
	PO_SOFT,      // Shift + click: a soft note (velocity 40), or back to 100 (Shift + step)
	PO_ENV,       // (2026-11-02) its ENV `a` (-100..100, PAS 3/4 ENV at the Push)
};
struct PanelEdit {
	uint8_t op = PO_TAP;
	int8_t step = 0;
	int16_t a = 0, b = 0;
};

/// A note one source wants.
struct Wish {
	bool active = false;
	float pitch = -2.f;
	float vel = 0.8f;
	bool accented = false;
	bool slide = false;
	bool trigger = false;
	uint32_t serial = 0;  // of the sequencer's note
};

struct Surface {
	float knob[kParamCount];
	spore::Engine engine;
	Pattern bank[kUserPatterns + 1];
	Player player;
	Shown shown;
	core::Guide guide;
	// DUO (2026-11-02): B's own line. A pattern whose `dual` is on plays the
	// pattern of the same number here on sound B (playerB follows player:
	// the same pattern, the same pass, its own length), its own notes
	// (seqNoteB), its own locks; the strip is then the balance of the two
	// lines. In / Out edit A's or B's line in STEP, as they edit the sound.
	Pattern bankB[kUserPatterns + 1];
	Player playerB;
	static constexpr int kLaneB = kUserPatterns + 1;  // genTarget of a line of B: its pattern + kLaneB

	// The view: KEYS on Note, STEP on Clip, PATTERNS on Track. Device does not
	// change the pads (the charter): they stay those of the view, except on the
	// "+" tab, SOUND, the families (devPage, 1..kDevPages, the flat pages of
	// kTabs; nav remembers the sub-page of each tab).
	int mode = MODE_KEYS;
	int devPage = DP_NONE;
	core::TabNav nav;
	bool paged() const { return devPage > DP_NONE; }
	core::RecTaps recTaps;  // (2026-11-04) STEP REC: Delete alone = rest, Duplicate alone = tie
	int view() const { return devPage == DP_SOUND ? static_cast<int>(MODE_SOUND) : mode; }

	// The eight scenes, on the scene buttons: scene n is pattern n and, once
	// stored, the two sounds and the controls of the machine.
	float sceneKnob[kUserPatterns][kParamCount];
	bool sceneSound[kUserPatterns] = {};
	int scene = 0;               // the scene that plays
	int pendingScene = -1;       // waits for the bar
	bool pendingNow = false;
	// (patterns32) by scene (A1-D8): a button is the scene of the rack's page shown.
	float scenePress[kUserPatterns] = {};  // seconds each scene button has been held, -1 = up
	bool sceneDownFlag[kUserPatterns] = {};
	// The glide of a scene change (MORPH, in bars).
	float glideFrom[kParamCount], glideTo[kParamCount];
	int glideTotal = 0, glideLeft = 0;
	// (lot2012 scene) A scene's sound landing at once, the clock running: the note that
	// sounds ends its release in the sound it began with (the rule of Core's musical
	// mute, core/MuteHold.hpp), the scene's sound is heard from its first note. `knob`
	// holds the scene's sound at once (the page, the patch, Undo, AUTO STORE); only the
	// voice reads `holdKnob` until the first note, 50 ms of silence, a bar, or the hand.
	bool soundHold = false;
	float holdKnob[kParamCount] = {};
	int holdQuiet = 0, holdTicks = 0;
	const float* soundKnob() const { return soundHold ? holdKnob : knob; }
	// (relecture) The settings kept beside the knobs (NATIVE, SUB+, LFO+, ONDE, the TYPE of DRIVE, LAYER,
	// the sends) as the knobs: held with holdKnob, gliding over MORPH. `son` is where they go.
	Son holdSon, glideSon, sonGlide;  // held; the scene left; the two mixed at the last tick of the glide
	Son xfSon;                        // with the rack crossfader: what played before the hand slid it (xf.from)
	const Son& sonPlays() const { return soundHold ? holdSon : glideLeft > 0 && glideTotal > 0 ? sonGlide : son; }
	/// `out` = `a` (its knobs `ka`) to `b` (`kb`) at `t`: a dial glides, a choice turns at half way as
	/// FAMILY does, and with it the NATIVE settings of a sound whose FAMILY changes.
	static void sonMix(const Son& a, const float* ka, const Son& b, const float* kb, float t, Son& out) {
		out = t >= 0.5f ? b : a;
		if (t <= 0.f || t >= 1.f)
			return;
		auto mix = [t](float u, float v) { return u + (v - u) * t; };
		for (int i = 0; i < kXCount; i++)
			if (xValue(a, i) != xValue(b, i) && !xInfo(i).stepped)
				xPlay(out, i, mix(xValue(a, i), xValue(b, i)));
		out.sendC = mix(a.sendC, b.sendC);
		out.sendD = mix(a.sendD, b.sendD);
		out.trimDb = mix(a.trimDb, b.trimDb);
		for (int y = 2; y < kYCount; y++) {
			if (yValue(a, y) == yValue(b, y))
				continue;
			bool dial = yIsFm(y) ? yFmSlot(y) != FS_FROM : yIsFmx(y) ? !kFmxStepped[yFmxSlot(y)] : false;
			if (yIsNat(y)) {
				const int fam = soundId(ySound(y), S_FAMILY), f = static_cast<int>(std::lround(kb[fam]));
				dial = ka[fam] == kb[fam] && !natInfo(f, (y - 2) % kNatMax).stepped;
			}
			if (dial)
				yPlay(out, y, mix(yValue(a, y), yValue(b, y)));
		}
	}
	// (2026-11-05) wave 3: the rack crossfader (Session, Shift + the strip;
	// core/RackXfade.hpp): from what played to a scene's sound, by hand.
	core::XfadeBlend<kParamCount> xf;
	// AUTO STORE (2026-10-27, as on Elektron machines): a scene left keeps what
	// it played (keepLeaving). On for a new SPORE; a patch saved before it
	// loads with it off ("autoStore" absent), so it plays as it was saved.
	bool autoStore = true;
	// (2026-12-01) CHAIN (PAS 4/6 CHAIN, encoder 8): what a chained pattern
	// brings. NOTES (as ever, a patch of before): the sound stays. SCENE: the
	// sound of its scene too, as FORET's chain (chainArrived). "chainScene".
	bool chainScene = false;
	// (2312 chaine) The sound scene `arrScene` came in with: left as it came, AUTO STORE writes
	// nothing (a scene without a sound stays without one, whatever the chain that goes through it).
	int arrScene = -1;       // -1: not known, AUTO STORE keeps what plays
	float arrKnob[kParamCount] = {};
	core::InsertState arrIns;
	GenSettings arrGen;
	arp::ArpSettings arrArp;
	Son arrSon;
	int chainWait = -1;      // the scene the chain brought under the rack crossfader: it lands when the hand lets go
	bool chainRate = false;  // the chain brought another RATE inside a bar: it lands on the next one
	// (2026-11-05, live batch) THE SCENES AS STORED BY HAND: a scene button held
	// (and Duplicate + scene) stores here too; AUTO STORE never does. Select +
	// scene (and Session's Select + a rack scene: reloadStoredScene) brings the
	// scene back as it was stored by hand, dropping what AUTO STORE kept since.
	// In the Undo and the patch ("handScenes"...; a patch of before: the
	// scenes as they were saved).
	float handKnob[kUserPatterns][kParamCount];
	bool handSound[kUserPatterns] = {};
	core::InsertState handIns[kUserPatterns];
	GenSettings handGen[kUserPatterns];
	// (2026-11-05, sound batch) The sends to Core's shared effects and the
	// detail of the glue and the duck (Son.hpp): sound, as the insert (the
	// Undo, each scene and its hand copy, the bank, the patch "son").
	Son son;
	Son sceneSon[kUserPatterns];
	Son handSon[kUserPatterns];
	// (2026-11-13, ultime) `son` as it plays this sample: SEND A / B, LFO+ and
	// SUB+ with a step's lock and the MOD jacks on them (the engine and the
	// module's sends read it; `son` is what the hand set).
	Son played;
	// (corr rythme, C18) What `played` was made of (process()): `son`, and the
	// values of the refs it reads (X, LAYER, SUB KEY, the natives, the Y from the FM on).
	static constexpr int kPlayedRefs = kXCount + 2 + 2 * kNatMax + (kYCount - kYFm);
	static constexpr int playedRef(int k) {
		return k < kXCount ? xRef(k) : k == kXCount ? kLayerRef : k == kXCount + 1 ? kSubKeyRef
		       : k < kXCount + 2 + 2 * kNatMax ? natRef((k - kXCount - 2) / kNatMax, (k - kXCount - 2) % kNatMax)
		                                       : yRef(kYFm + k - kXCount - 2 - 2 * kNatMax);
	}
	// (corr rythme, C18, second pass) Those refs are four runs of cells (the sends; LFO+, SUB+,
	// LAYER, SUB KEY; the natives; the Y from the FM on): compared and kept a run at a time
	// (memcmp, memcpy), not ref by ref: the check by ref cost more at rest than `played` made
	// again (perf idle racine 1.32 % against 1.22 % before the lot; no check at all 1.00 %).
	// Bits compared: a -0 against a 0 only makes `played` again, the same.
	struct PlayedRun {
		int ref, n;
	};
	static constexpr PlayedRun kPlayedRuns[4] = {{xRef(0), 2},
	                                             {kLfoPlusRef, 2 * LP_COUNT + 2 * SX_COUNT + 2},
	                                             {kNatRef, 2 * kNatMax},
	                                             {kFmRef, kYCount - kYFm}};
	static_assert(xRef(1) == xRef(0) + 1 && xRef(kXLfo) == kLfoPlusRef && kSubXRef == kLfoPlusRef + 2 * LP_COUNT && kLayerRef == kSubXRef + 2 * SX_COUNT &&
	                  kSubKeyRef == kLayerRef + 1 && yRef(kYFm) == kFmRef && yRef(kYCount - 1) == kFmRef + kYCount - kYFm - 1,
	              "the refs of `played` in four runs");
	static_assert(2 + (2 * LP_COUNT + 2 * SX_COUNT + 2) + 2 * kNatMax + (kYCount - kYFm) == kPlayedRefs, "every ref of `played` in a run");
	bool playedEffSame(const float* eff) const {
		int at = 0;
		for (const PlayedRun& r : kPlayedRuns) {
			if (std::memcmp(eff + r.ref, playedEff + at, sizeof(float) * static_cast<size_t>(r.n)) != 0)
				return false;
			at += r.n;
		}
		return true;
	}
	void playedEffKeep(const float* eff) {
		int at = 0;
		for (const PlayedRun& r : kPlayedRuns) {
			std::memcpy(playedEff + at, eff + r.ref, sizeof(float) * static_cast<size_t>(r.n));
			at += r.n;
		}
	}
	Son playedFrom;
	float playedEff[kPlayedRefs] = {};
	bool playedFresh = false;
	int dynShow = SHOW_GLUE;  // FX 4/4 DYN: what the encoders show (not saved)
	// (2026-11-05) RACK NRG (MACHINE, encoder 8): what the rack ENERGY does
	// (RackNrg). ENERGY for a new SPORE (OFF before 2026-11-17) (startEmpty); a patch saved before it,
	// and a Surface as it is made (the start of before): A<>B, as it was.
	int rackNrg = RN_MORPH;
	// (2026-11-05) wave 3: chord follow (core/ChordFollow.hpp; PAS 4/4 CHAIN,
	// encoders 5-6): what the line does with the chord heard, from whom. OFF
	// (an old patch, a new SPORE). In the Undo and the patch, not in the scenes.
	int chordFollow = core::CF_OFF;
	/// (lot 0812B, C3) Core's scale, set by the module (readPanel): GEN writes in
	/// seven notes and puts them on its notes. nullptr (a test): as before.
	const theory::Scale* scaleNow = nullptr;
	int chordSrc = core::CS_AUTO;
	core::ChordNow chordHeard;
	// (2026-11-12) OUTPUT (SOURCE 2/2, encoder 8, kOutSafeEnc): SAFE = the SUB
	// mono through the insert and out of the sends, the output guard on. false
	// (RAW) for a patch saved before it and a Surface as it is made; true for a
	// new SPORE (startEmpty). In the Undo and the patch ("outSafe").
	bool outSafe = false;
	/// (lot 0812I kickbasse) SUB at 0 = the body whole (lot 0812B). false: as
	/// before it (the crossover's 60 Hz high-pass on the body, ACID alone
	/// whole): a patch saved before ("subWhole" absent), so that its SUB 0
	/// sounds as it was made (+6 to +9 dB under 80 Hz otherwise: Motif,
	/// Motif1). A Surface as it is made and a new machine (startEmpty): true.
	/// In the patch, not in the Undo nor the scenes (not the hand's).
	bool subWhole = true;
	spore::OutGuard guard;
	/// (2026-11-18, fix2) GEN SOUND (and ALL) matched to the loudness SPORE
	/// had before, as it plays (as FORET's GenLevel, CANOPEE's DRAW): the fit
	/// of genLevelSet() leaves 8.8 LU between draws (PRO-ONE the quietest);
	/// the output is followed all the time (K weighting, 100 ms blocks, the
	/// silent ones left out), the Level of A and B glide over the first 2 s
	/// of sound of a draw. A Level turned by the hand stops it. Not saved.
	struct GenMatch {
		levelmatch::KWeight kl, kr;
		double sum = 0.0, loud = 0.0;  // the K power of L + R heard (0 = nothing yet)
		int n = 0, len = 4800, heard = 0;  // heard: blocks with sound in `loud` (2 s at least to match to it)
		levelmatch::Matcher m;
		float base[2] = {}, wrote[2] = {};
		float baseTrim = 1.f, wroteTrimDb = 0.f;  // (v10) Son::trimDb, what a Level of 1 cannot lift
		// (v10, pass 2) The trim alone comes down while the sound plays kOverLu over what
		// it was matched to (Cutoff opened after a closed filter was lifted): by the
		// excess, 1 to 8 dB each 100 ms, never up, never the Levels. Only a trim this
		// match wrote, the Levels as it left them, Volume allowed for: a patch or a
		// scene read keeps its trim.
		static constexpr float kOverLu = 5.f;
		double recent = 0.0;      // the K power of the last half second or so
		float landedAt = 0.f;     // LUFS it was matched to (0 = not yet: nothing comes down)
		float landedVol = 0.8f;   // Master's Volume then
		bool on = false;
		bool downOnly = false;  // (corr2 rythme, R6) set by foldLevelBack, cleared by start()
		float sr = 0.f;
		void setRate(float rate) {
			if (rate == sr || rate <= 0.f)
				return;
			sr = rate;
			len = static_cast<int>(rate * 0.1f);
			kl.setRate(rate);
			kr.setRate(rate);
			m.setRate(rate);
		}
		/// (v10) `land` < 0 (a GEN): where it lands at most, in LUFS, and with
		/// nothing heard before; `trimDb` = Son::trimDb.
		void start(const float* knob, float trimDb, float land = 0.f) {
			// Turned again while it measures (a few clicks of Filter): the same target.
			const bool again = on;
			on = false;
			downOnly = false;
			const bool known = again || (loud > 0.0 && heard >= 20);
			if (!known && land >= 0.f)
				return;
			for (int snd = 0; snd < 2; snd++)
				base[snd] = wrote[snd] = knob[snd * spore::kSoundParams + spore::S_LEVEL];
			wroteTrimDb = trimDb;
			baseTrim = std::pow(10.f, trimDb / 20.f);
			m.ceiling = 0.f;  // the guard holds the crests (8.5 V in SAFE)
			float target = again ? m.target : known ? levelmatch::lufsOf(loud) : land;
			if (land < 0.f && target > land)
				target = land;
			m.start(target, 1.f);
			on = true;
			landedAt = 0.f;
		}
		bool levelTurned(const float* knob) const {
			for (int snd = 0; snd < 2; snd++)
				if (std::fabs(knob[snd * spore::kSoundParams + spore::S_LEVEL] - wrote[snd]) > 1e-4f)
					return true;
			return false;
		}
		template <typename A>
		void keep(A& a) {  // (corrlis)
			a(on), a(base), a(wrote), a(baseTrim), a(wroteTrimDb);
			a(downOnly);
			m.keep(a);
		}
		/// One sample of the output (volts) before the guard; true: a Level changed.
		bool feed(float l, float r, float* knob, float& trimDb) {
			float a = kl.process(0.1f * l), b = kr.process(0.1f * r);
			sum += static_cast<double>(a) * a + static_cast<double>(b) * b;
			if (++n >= len) {
				double blk = sum / n;
				sum = 0.0;
				n = 0;
				recent = recent * 0.75 + blk * 0.25;
				if (!on && trimDb > 0.f && landedAt < 0.f && trimDb == wroteTrimDb && !levelTurned(knob)) {
					const float vol = 20.f * std::log10(std::max(knob[spore::M_VOLUME], 0.05f) / landedVol);
					const float over = levelmatch::lufsOf(recent) - landedAt - vol;
					if (over > kOverLu) {
						const float down = std::min(trimDb, spore::clampf(over, 1.f, 8.f));
						wroteTrimDb = trimDb -= down;
						recent *= std::pow(10.0, -0.1 * down);  // what is heard from now on
					}
				}
				if (!on && levelmatch::lufsOf(blk) > -60.f) {
					loud = loud <= 0.0 ? blk : loud * 0.9 + blk * 0.1;
					heard++;
				}
			}
			if (!on)
				return false;
			if (levelTurned(knob)) {
				on = false;  // the hand
				m.stop();
				return false;
			}
			if (trimDb != wroteTrimDb) {  // (v10) an Undo, a scene: another sound
				on = false;
				m.stop();
				return false;
			}
			float g = m.want, in = g > 1e-6f ? 1.f / g : 1.f;
			bool done = m.feed(l * in, r * in);
			float ng = spore::clampf(m.want, 0.1f, 12.f);
			if (downOnly)  // (corr2 rythme, R6) after a FOLD moved by MUTATE: only down (a fold is not linear: up, it climbed MUTATE after MUTATE)
				ng = std::min(ng, 1.f);
			bool changed = false;
			if (ng != g || done) {
				// (v10) The Levels first (the louder up to 1), the rest by the trim, 24 dB at most.
				float top = std::max(base[0], base[1]) * baseTrim * ng;
				float t = spore::clampf(top, 1.f, 15.8f);
				if (baseTrim == 1.f && ng <= 1.f)
					t = 1.f;
				for (int snd = 0; snd < 2; snd++)
					wrote[snd] = knob[snd * spore::kSoundParams + spore::S_LEVEL] = spore::clampf(base[snd] * baseTrim * ng / t, 0.f, 1.f);
				wroteTrimDb = trimDb = t > 1.0001f ? spore::clampf(20.f * std::log10(t), 0.f, spore::Son::kTrimMaxDb) : 0.f;
				m.want = ng;
				changed = true;
			}
			if (done || !m.active) {
				on = false;
				loud = std::pow(10.0, (m.target + 0.691) / 10.0);  // (v10) what plays now is known: a turn right after a GEN is matched too
				heard = std::max(heard, 20);
				landedAt = m.target;
				landedVol = std::max(knob[spore::M_VOLUME], 0.05f);
			}
			return changed;
		}
	};
	GenMatch genMatch;
	/// (corrlis) A match still running when the patch is saved goes on once read (after the params
	/// and the sounds). A Level that is not where the match left it: the hand's, nothing moves.
	std::string levelSave() {
		core::KeepOut o;
		if (genMatch.on)
			genMatch.keep(o);
		return o.text;
	}
	void levelLoad(const char* text) {
		core::KeepIn in(text);
		genMatch.keep(in);
		bool ok = in.whole() && genMatch.m.active && core::keptValue(son.trimDb, genMatch.wroteTrimDb, 2e-3f);
		for (int snd = 0; snd < 2; snd++)
			ok = ok && core::keptValue(knob[snd * spore::kSoundParams + spore::S_LEVEL], genMatch.wrote[snd]);
		if (!ok) {
			genMatch.on = false;
			genMatch.m.stop();
		}
	}
	static constexpr float kGenLandLufs = -18.f;  // (v10) the others' GEN: -19 (CANOPEE, ROSEE, SOURCE); a lead 1 dB over
	float dcL = 0.f, dcR = 0.f;  // (2026-11-17) the output's DC blocker
	spore::SubAlign subAlignPost;  // the SUB waiting for the insert POST
	// (2026-11-05) FILL held: Shift + Accent, the FILL button of Note's row,
	// the rack FILL (Session: Accent held, onRackFill). While it is on, the
	// FILL conditions are true and the line plays a fill in its last bar (the
	// MUTATE of kind FILL of the pattern that plays, in a copy of the bank:
	// nothing written, nothing in the Undo); let go = the line as it is.
	bool fillHand = false, fillRow = false, fillRack = false, accentFill = false;
	bool fillSwapped = false;
	Pattern fillBank[kUserPatterns + 1];
	uint32_t fillSeed = 0x5EED;
	// (2026-11-05) A scene held + encoder 1 / 2 = NEXT / TIMES of its chain:
	// the scene then neither recalls nor stores when it is let go.
	bool sceneTurned[kUserPatterns] = {};  // (patterns32) by scene
	// Shift + Browse (2026-11-05): the factory patches load their sound only,
	// the line written stays (the module sets it when the list opens).
	bool browseSoundOnly = false;
	// Shift + strip: the pitch bend, two semitones each way; it springs back.
	bool bendTouch = false;
	float bend = 0.f;
	// (lot2012 bend) A step held + the strip (no Shift, no THEREMIN): that step's bend lock,
	// the value the finger's place; the BEND page (encoders 1-4) then stays while the step
	// is held. New locks take the range / shape / time set last.
	bool bendLockTouch = false;
	int bendPageStep = -1;
	int bendRangeLast = spore::kBendRangeMin, bendShapeLast = spore::BS_FIXED, bendTimeLast = 5;
	// (lot0312) THEREMIN: the strip touched as the pitch hand, where it is (0..1).
	bool thereTouch = false;
	float thereStrip = 0.f;
	core::feel::Params feel;  // (2026-11-17, SONS3 jeu) HUMAN, set by the module at each tick
	static constexpr float kSceneHoldSeconds = core::kSceneStoreSeconds;  // the same on every machine

	// A rack transition (the addendum to the charter), and the rack energy.
	int transKind = 0;
	float transProgress = 0.f;
	float transPerTick = 0.f;  // how fast the progress moves, measured between two calls
	float rackOffset = 0.f;
	float cutGain = 1.f;       // CUT: the silence of the last beat, ramped
	int edit = 0;           // the sound the encoders edit: 0 = A, 1 = B
	int keyOctave = 0;
	bool accentLatch = false;
	bool deleteHeld = false, dupHeld = false, fixedHeld = false;
	bool shiftHeldNow = false;

	// The keys.
	struct Key {
		bool down = false;
		float pitch = 0.f, vel = 0.f;
		int degree = 0;
		uint32_t order = 0;
	} key[push::kPadCount];
	push::NotePlaces places;  // (clavier) the pads that hold a note of a MIDI keyboard
	/// (clavier) What a key writes in a step: a pad its degree in the octave of the keys;
	/// a key of a MIDI keyboard also what is left to its note, -1..2 semitones.
	struct KeyAt {
		int degree, octave, semi;
	};
	uint32_t orderCounter = 0;
	int sounding = -1;      // the pad that has the voice
	bool latch = false, kept = false;  // kept: the latch holds the note
	bool transposeMode = false;
	Wish keysNote, seqNote, cableNote;
	// (lot2012 arp) The arpeggiator of the keys (core/ArpEngine.hpp, CANOPEE's
	// engine), PAS 7/7 ARP: on, it takes the keys held and plays keysNote.
	arp::Arp arpK;
	arp::FreeClock arpFree;  // clock stopped: its own, at Core's tempo
	float arpPitchOf[128] = {};
	bool arpPitchSet[128] = {};
	uint32_t arpDice = 1;
	arp::ArpSettings sceneArp[kUserPatterns], handArp[kUserPatterns];  // in each scene (absent: off)
	Wish seqNoteB;             // DUO: the note of B's line
	Wish previewNote;          // a note turned on an encoder, heard while the clock is stopped
	float previewLeft = 0.f;
	float pressure = 0.f;

	// The roll.
	bool roll = false, repeatHeld = false;
	bool rollGate = false;
	int rollSince = 0;

	// The sequencer.
	bool seqOn = true;
	int selected = 0;        // the pattern the STEP view edits (kLineSlot: the line)
	int lastUser = 0;        // the user pattern to go back to after a line
	int page = 0;
	bool follow = true;
	bool fill = false;
	int heldStep = -1, cursor = 0;
	int dupSource = -1;      // Duplicate held: the step tapped first, copied onto the next one
	bool stepCreated = false, stepEdited = false;
	float heldTime = 0.f;
	Step pen;                // what a tapped step gets
	uint32_t mutateSeed = 1;
	// MUTATE anchored (2026-11-03, Mutate.hpp): the anchor of each line (A's
	// patterns, B's own: [lane][pattern]) and its mark: the hash of what
	// MUTATE wrote last there and of the anchor it varied (0 = none). The line
	// still what MUTATE wrote = the next MUTATE varies the anchor again; else
	// the player (a step, GEN, a patch...) wrote it: it is the new anchor. In
	// the Undo and the patch ("mutateAnchors").
	struct MutMark {
		uint64_t result = 0, anchor = 0;
	};
	Pattern anchorLine[2][kUserPatterns + 1];
	MutMark mutMark[2][kUserPatterns + 1];
	int line = -1;           // the factory line in kLineSlot, -1 = none
	int pendingLine = -1;    // waits for the bar (or the beat)
	bool syncBeat = false;
	bool transposeLatch = true;
	int transposePad = -1;  // ... the last one pressed
	bool transposeHeld = false;  // a pad of Track's columns 1-4 is held
	int sound = -1;          // the factory patch loaded last
	// p-locks: the step whose locks play (and its ENV); DUO: B's step too.
	int lockPattern = -1, lockStep = -1;
	int lockPatternB = -1, lockStepB = -1;
	// (lot 0812D, verrous, G2) How far the step whose locks play has gone and
	// how long it lasts (samples), lane A then B: its locks slide over it.
	double lockAge[2] = {0.0, 0.0}, lockLen[2] = {0.0, 0.0};
	// (lot 1512, verrous) The locks of the step that plays (lane A, B) whose
	// condition failed on its pass, and those of the step after it (the slide).
	uint8_t lockOff[2] = {0, 0}, lockNextOff[2] = {0, 0};
	// GEN, the bass line generator (Generator.hpp): its settings (PAS 2/2), the
	// seed of the line drawn last (a setting turned re-shapes it), the pattern
	// it wrote (-1 = none: a setting turned then only changes the setting),
	// Shift + New held (a pad of the bottom row = the style), FORET's kick.
	GenSettings gen;
	GenSettings sceneGen[kUserPatterns];
	uint32_t genSeed = 0x6E6E;
	int genTarget = -1;
	bool newHeld = false, genArmed = false;
	core::StylePager newStyles;  // (v1 coherence) Shift + New held: the page of styles of row 1
	int64_t frameNow = 0;
	bool kickForet = false;  // core::KickPattern read lately (the display: KICK FORET / 4/4)
	int kickCheck = 0;

	// Record.
	bool record = false, recKept = false;
	// (2026-11-22) RECORD into an empty pattern, the clock running
	// (core/RecTake.hpp): a take over four bars, its length set when Record
	// goes off (the bars played: 1, 2 or 4). Not saved.
	bool takeArmed = false, take = false, takeWrapped = false, takeB = false;
	int takePattern = -1, takeFirst = -1, takeLast = -1, takeLenBefore = 16;
	bool takeFree = false;  // (lot 1212, longueurs) Fixed Length + Record (PlayWrite's, the module copies it in)
	int recNoteStep = -1;
	// (lot 2012, record) A key recorded early (late in the step before) into the
	// next step: the sequencer does not strike it again on that very pass.
	int recSkipStep = -1;
	bool recSkipB = false;  // (relecture) written into B's line (DUO)
	int64_t recSkipSixteenth = -1;
	int64_t recOnPos = -1;  // (lot 2012, record) where the key recorded was pressed, in ticks of the line (its gate)
	int ticksInStep = 0;
	// (reanalyse 4, manques) CAPTURE (Shift + Record): the keys played with
	// Record off, the clock running, kept with the step they fell on; Shift +
	// Record writes the last pass of the pattern (its length, up to now).
	struct CapKey {
		int64_t tick;  // SPORE's own time
		int8_t step, degree, octave, semi;
		bool accent, b;
		bool more;    // (relecture) VOICES POLY: struck while another key was held
		float pitch;  // its pitch, for the chord of the step
	};
	static constexpr int kCapKeys = 256;
	CapKey capKeys[kCapKeys];
	int capHead = 0, capCount = 0;

	// Time.
	core::RateClock rateClock;  // SPORE's own time: Core's at its RATE (core/Rate.hpp)
	int samplesSinceTick = 0;
	float samplesPerTick = 0.f;
	bool tickTimed = false;  // a tick came since Play: the next one can be timed from it
	bool wasRunning = false;
	int stopAgain = 0;  // (fix2) samples before Stop again is judged (onTransportReset)
	/// (lot 0812F finitions) Core's PANIC: what Stop again empties, at once.
	void panic() {
		polyAllOff();
		engine.flushAll();
		ins.flush();
	}
	int64_t lastTick = -1;
	float sr = 48000.f, dt = 1.f / 48000.f;
	bool stripTouched = false;
	float bpmSeen = 120.f;  // Core's tempo, for the length of a tick before one was measured
	int scopeDecim = 0;
	modeld::Schmitt cableGate;
	bool cableWas = false;
	int owner = 0, ownerWas = 0;  // 0 none, 1 keys, 2 sequencer, 3 cable, 4 a note turned (preview)
	Play lastPlay;
	int ownerB = 0, ownerWasB = 0;  // DUO: who has B's voice (the same numbers)
	Play lastPlayB;

	// Sixteen levels of undo, and redo (core/Undo.hpp): the whole machine, its
	// sounds, its patterns and its scenes, before each gesture.
	struct State {
		float knob[kParamCount];
		Pattern bank[kUserPatterns + 1];
		Pattern bankB[kUserPatterns + 1];  // DUO: B's lines
		float sceneKnob[kUserPatterns][kParamCount];
		bool sceneSound[kUserPatterns];
		int sound, scene, selected, lastUser;
		core::ModAssign mod;  // the targets of the jacks (Undo takes a change back)
		core::InsertState ins;
		core::InsertState sceneIns[kUserPatterns];
		core::LiveAssign live;  // the LIVE page (core/Live.hpp): Undo takes a change back
		GenSettings gen;        // GEN (Generator.hpp): its settings, now and in each scene
		GenSettings sceneGen[kUserPatterns];
		uint32_t genSeed;
		bool polyVoices;  // (corr 2212) VOICES: POLY is not a knob
		arp::ArpSettings arpNow, sceneArp[kUserPatterns], handArp[kUserPatterns];  // (lot2012 arp)
		int genTarget;
		bool autoStore;  // AUTO STORE: Undo takes a switch back
		bool chainScene;
		bool arrBare;  // (2312 chaine) the scene that plays has no sound of its own and was not touched
		int playing;   // the pattern that plays (CHAIN = SCENE: not always the one edited)
		Pattern anchorLine[2][kUserPatterns + 1];  // MUTATE's anchors and marks (2026-11-03)
		MutMark mutMark[2][kUserPatterns + 1];
		// (2026-11-05) the scenes as stored by hand, and RACK NRG.
		float handKnob[kUserPatterns][kParamCount];
		bool handSound[kUserPatterns];
		core::InsertState handIns[kUserPatterns];
		GenSettings handGen[kUserPatterns];
		int rackNrg;
		uint8_t genKeep;  // (r2)
		Son son, sceneSon[kUserPatterns], handSon[kUserPatterns];  // (2026-11-05)
		int chordFollow, chordSrc;  // (2026-11-05) wave 3: chord follow
		bool outSafe;               // (2026-11-12) OUTPUT
		int genPatch;               // (v9 gen browse) the factory sound Browse set GEN's style from
		onde::SentTables ondeSent;  // (lot2012 atelier4) ATELIER's tables (USER 1-8, DRAWN)
	};
	core::UndoStack<State> undo;
	State scratch;  // the state now, while an Undo swaps it (too big for the stack)

	// The machine's own bank (User, core/UserBank.hpp): the two sounds and the
	// pattern edited. `userSnap` is taken when User is pressed (the UI thread
	// writes it), `userIn` is filled by the UI thread from a file.
	struct UserSound {
		float knob[kParamCount];
		Pattern pattern;
		Pattern patternB;  // DUO: B's line (empty in a sound saved before it)
		core::InsertState ins;
		GenSettings gen;
		bool hasGen = false;  // a sound saved before GEN: the settings stay as they are
		Son son;              // (2026-11-05) sends, glue and duck in detail
		bool hasSon = false;  // a sound saved before: SPORE's stay as they are
		int voices = -1;      // VOICES: 1 POLY, 0 not, -1 = a sound saved before: stays
		onde::SentTables ondeSent;  // ATELIER's tables this sound plays (none: those of the machine stay)
	};
	UserSound userSnap, userIn;

	// The assignable jacks (core/ModIn.hpp): what is assigned (mod.a, in the
	// patch and the Undo, not in the scenes nor the bank), the jacks now, the
	// learn gesture. The amounts are Rack params of the module (after the 94).
	core::ModIn mod;
	core::CvFrame cvFrame;
	// The LIVE page (core/Live.hpp): what each encoder of KEYS / PATTERNS was
	// given (liveSet.a, in the patch and the Undo), the LEARN gesture.
	core::Live liveSet;
	/// The eight encoders are the LIVE page: no tab up, not STEP.
	bool livePage() const { return !paged() && view() != MODE_STEP; }
	// The steps clicked on the panel (the UI thread pushes, the audio thread
	// takes: takePanelEdits()).
	SpscQueue<PanelEdit, 64> panelEdits;
	bool cvPage() const { return devPage == DP_CVIN || devPage == DP_CVOUT; }
	// The insert (core/Insert.hpp): an effect of the house on SPORE's sound,
	// PRE (before the echo, in Engine) or POST (at the output). Its state is
	// sound: in the Undo, in each scene, in the bank.
	core::Insert ins;
	// (2026-11-19, r4 perf) The engine asleep after 1 s of silence with no
	// note (core/Doze.hpp): SPORE stopped cost 14 to 40 % of a core.
	core::Doze doze;
	int outQuiet = 0, restCount = 0;  // (v10) samples of silence out; the rest's one in 16
	float dcA = 0.f, dcSr = 0.f;  // (r4 perf) the DC blocker's coefficient, worked out when the rate changes
	core::InsertState sceneIns[kUserPatterns];
	bool insPage() const { return devPage == DP_INSERT || devPage == DP_INSERT2; }
	// The editor of the panel (core/Editor.hpp): what the panel asks (a value,
	// a lock, the insert, an amount, a button, a scene), what it shows.
	core::EditorLink editor;
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument's bank)

	Surface() {
		engine.insert = &ins;
		engine.shelf = &tables;  // (fm_wt)
		engine.ondeSent = &ondeSent;  // (lot2012 atelier4)
		engine.son = &played;  // (2026-11-13) `son` as it plays (locks, jacks)
		defaults(knob);
		pen.kind = ST_NOTE;
		for (Pattern& p : bank)
			p.clear();
		for (Pattern& p : bankB)
			p.clear();
		factory();
		linePattern(0);
		loadPatch(defaultPatch(), false);
		for (int i = 0; i < kUserPatterns; i++)
			std::memcpy(sceneKnob[i], knob, sizeof(knob));
		sceneSound[0] = true;
		handFromScenes();  // (2026-11-05) scene 1 stored by hand too
		// (2026-11-04) The panel's scenes offer "Chain to..." (core/SceneChain.hpp).
		editor.showChains(true);
		for (float& t : scenePress)
			t = -1.f;
		player.bank = bank;
		playerB.bank = bankB;
		player.perf = playerB.perf = &perf;  // (2026-11-16) the gestures of the line
		playerB.chains = false;  // B follows A's pattern (syncB), never its own chain
		setSampleRate(48000.f);
		modTable();  // built here, not on the audio thread
		jackTable();
		spore::warmTables();  // (lot 0812C live, D5) the bodies' tables, not after a GEN on the audio thread
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, 2, kAppWords, AW_COUNT, kAppHeads, 2);
		editor.steps.element = true;  // A and B are its elements
		editor.steps.lockKey = [](int line, int step) { return line * kSteps + step; };
#endif
	}

	/// (2026-11-05) The scenes as stored by hand = the scenes as they are (a
	/// start; a patch saved before the hand copies).
	void handFromScenes() {
		for (int i = 0; i < kUserPatterns; i++) {
			handSound[i] = sceneSound[i];
			std::memcpy(handKnob[i], sceneKnob[i], sizeof(handKnob[i]));
			handIns[i] = sceneIns[i];
			handGen[i] = sceneGen[i];
			handArp[i] = sceneArp[i];  // (lot2012 arp)
			handSon[i] = sceneSon[i];
		}
	}
	/// (2026-11-05, live batch, charter § live 9) A new SPORE (the module's
	/// constructor, Initialize): EMPTY. No patch, no line in any pattern, no
	/// scene stored, every control at its init value; AUTO STORE on, RACK NRG
	/// OFF. The keys play the init sound; the display says what to do
	/// (machineEmpty). No Undo (a start). (A Surface is still made with the
	/// factory patch PsyRoll in scene 1, the start of a patch of before:
	/// startLegacy.)
	void startEmpty() {
		defaults(knob);
		for (Pattern& p : bank)
			p.clear();
		for (Pattern& p : bankB)
			p.clear();
		for (int i = 0; i < kUserPatterns; i++) {
			std::memcpy(sceneKnob[i], knob, sizeof(knob));
			sceneSound[i] = false;
			sceneIns[i].clear();
			sceneGen[i] = GenSettings();
			sceneArp[i] = arp::ArpSettings();  // (lot2012 arp)
			sceneSon[i] = Son();
			ondeFresh(sceneSon[i]);  // (lot2012 basses) ONDE on its pure shapes
			for (int s = 0; s < 2; s++)
				sceneSon[i].fmx[s][FX_VVOL] = velFreshOf(familyOf(s));  // (lot 24)
		}
		handFromScenes();
		for (int l = 0; l < 2; l++)
			for (int p = 0; p <= kUserPatterns; p++) {
				anchorLine[l][p].clear();
				mutMark[l][p] = MutMark();
			}
		sound = -1;
		line = pendingLine = -1;
		selected = lastUser = scene = 0;
		pendingScene = -1;
		player.playing = 0;
		player.queued = -1;
		genTarget = -1;
		gen = GenSettings();
		gen.style = GS_L_RIFF;
		genPatch = -1;  // (v9 gen browse)  // (v2-spore) a new SPORE draws a riff of no genre until a style is chosen
		gen.range = 7;          // a lead: an octave of the mood
		gen.target = GT_ALL;    // (v6) a new SPORE draws the sound of the style too (NOTES left every lead on the CMOS of the start); a patch reads its own
		perfReset();
		for (uint8_t& u : varUsed)
			u = 0;
		ins.s.clear();
		son = Son();
		ondeFresh(son);
		for (int s = 0; s < 2; s++)
			son.fmx[s][FX_VVOL] = velFreshOf(familyOf(s));  // (lot 24)
		autoStore = true;
		rackNrg = RN_ENERGY;  // (2026-11-17, crash test) the rack ENERGY reaches a new SPORE (was OFF)
		genKeep = 0;  // (r2)
		chordFollow = core::CF_STYLE;  // (lot 0812B, C3) a new machine follows the chords as its style wants (was OFF)
		chordSrc = core::CS_AUTO;
		subWhole = true;  // (lot 0812I kickbasse)
		outSafe = true;  // (2026-11-12) OUTPUT SAFE for a new SPORE
		browseSoundFirst = true;  // (2026-11-13) Browse loads the sound only, Shift = with its line
	}
	/// What a Surface is made with (the factory patch PsyRoll, its line in
	/// pattern 1, scene 1 stored): the start of a patch saved before
	/// 2026-11-05, on which the module's dataFromJson reads its fields, so that
	/// it loads as it was saved whatever it lacks. RACK NRG A<>B (as before).
	void startLegacy() {
		// (corr flux F3, analyse finale G37) a patch or a set put in place: the Undo of
		// before does not reach into it (an Undo just after a recall gave the old set back).
		undo.clear();
		dropWaiting();  // (corr 2212) nor what waited for its bar
		for (Pattern& p : bank)
			p.clear();
		for (Pattern& p : bankB)
			p.clear();
		selected = lastUser = scene = 0;
		line = pendingLine = -1;
		loadPatch(defaultPatch(), false);
		for (int i = 0; i < kUserPatterns; i++) {
			std::memcpy(sceneKnob[i], knob, sizeof(knob));
			sceneSound[i] = i == 0;
		}
		handFromScenes();
		perfReset();  // (2026-11-16)
		for (uint8_t& u : varUsed)
			u = 0;
		rackNrg = RN_MORPH;
		genKeep = 0;  // (r2)
		chordFollow = core::CF_OFF;  // (2026-11-05) wave 3: chord follow
		chordSrc = core::CS_AUTO;
		outSafe = false;  // (2026-11-12) a patch of before: RAW, as it was
		browseSoundFirst = false;  // (2026-11-13) Browse as before: the patch and its line
	}
	// --- (2026-11-13, ultime) BROWSE: ? DICE, the sound first ---------------------------
	/// A new SPORE: a name of Browse loads its sound only (the line comes from
	/// GEN), Shift held at the load = with its line. A patch saved before
	/// ("browseSound" absent): as before (the patch and its line; Shift + Browse
	/// = the sound only).
	bool browseSoundFirst = false;
	bool browseShiftNow = false;  // Shift as the module last saw it in Browse
	uint32_t diceSeed = 0xD1CE5u;
	/// After the factory's patches, one row of DICE: entry k draws a patch of
	/// page k of the factory (the positions of the patches stay).
	static int browseItems() { return factory().count + kFactoryPages; }
	static bool browseIsDice(int index) { return index >= factory().count && index < browseItems(); }
	/// The patch DICE entry `index` draws (a new one each time).
	int diceDraw(int index) {
		int page = clampi(index - factory().count, 0, kFactoryPages - 1);
		int first = page * 8, last = std::min(first + 8, factory().count);
		diceSeed = hash32(diceSeed + 0x9E3779B9u);
		if (last <= first)
			return 0;
		return first + static_cast<int>(diceSeed % static_cast<uint32_t>(last - first));
	}
	/// Browse loads `index` (a patch or a DICE): with its line or its sound only.
	void browseLoadAt(int index, bool soundOnlyOpened) {
		bool withLine = browseSoundFirst ? browseShiftNow : !soundOnlyOpened;
		int i = browseIsDice(index) ? diceDraw(index) : index;
		loadPatch(i, true, withLine);
		browseStyleFrom(i, browseIsDice(index));  // (v9 gen browse)
		if (browseIsDice(index))
			guide.say("DICE > %.8s  GEN %.8s", factory().p[i].name, kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]);  // 29 at most, as RACINE
	}
	/// (v9 gen browse, as RACINE) The factory sound Browse set GEN's style from
	/// (-1 = none, a patch of before): while GEN's style is still its own, GEN
	/// SOUND draws on its two families. Saved ("genPatch"), in Undo.
	int genPatch = -1;
	/// A factory sound chosen by the hand (Browse, the panel, the menu): GEN's
	/// Style becomes the one it belongs to (Patches.hpp patchGenStyle: every
	/// lead of SPORE has its own), said once. `quiet`: the DICE says it.
	void browseStyleFrom(int i, bool quiet = false) {
		if (i < 0 || i >= factory().count) {
			genPatch = -1;
			return;
		}
		int st = clampi(patchGenStyle(factory().p[i]), 0, GS_COUNT - 1);
		gen.style = static_cast<uint8_t>(st);
		genPatch = i;
		if (quiet)
			return;
		if (guide.saying() && !std::strncmp(guide.text, "PATTERN", 7))  // the line replaced: still said
			guide.say("REPLACED: Undo GEN style: %.8s", kGenStyleNames[st]);
		else
			guide.say("GEN style: %.8s", kGenStyleNames[st]);
	}
	/// A factory sound by the hand outside Browse (the panel, the menu): as Browse loads it.
	/// (relecture) As Browse too: the sound alone on a machine of now, its line with Shift or into
	/// an empty pattern (`ask`: the patch, kPickLine added when Shift was held on the click).
	static constexpr int kPickLine = 1 << 12;
	void pickPatch(int ask) {
		const int i = ask < 0 ? -1 : ask & (kPickLine - 1);
		if (i < 0 || i >= factory().count)
			return;
		loadPatch(i, true, !browseSoundFirst || (ask & kPickLine) || bank[selected == kLineSlot ? lastUser : selected].empty());
		browseStyleFrom(i);
	}
	/// The sound GEN SOUND draws on: the one Browse chose while GEN's style is its own; -1 = none.
	int genSoundPatch() const {
		return genPatch >= 0 && genPatch < factory().count && patchGenStyle(factory().p[genPatch]) == gen.style ? genPatch : -1;
	}
	/// Nothing to play: no line in any pattern, no factory line (the display
	/// says what to do, charter § live 8).
	bool machineEmpty() const {
		if (line >= 0 || pendingLine >= 0)
			return false;
		for (int p = 0; p < kUserPatterns; p++)
			if (!bank[p].empty())
				return false;
		return true;
	}
	/// RACK NRG (MACHINE, encoder 8; the panel): one entry of Undo a change.
	void setRackNrg(int v, int gesture = -1) {
		v = clampi(v, 0, RN_COUNT - 1);
		if (v == rackNrg)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "RACK NRG");
		else
			keep("RACK NRG");
		rackNrg = v;
		guide.say("RACK NRG: %s", v == RN_OFF ? "OFF (the rack ENERGY leaves SPORE)" : v == RN_ENERGY ? "ENERGY (filter, drive)" : "A<>B (the dose)");
	}

	/// (2026-11-05) wave 3: chord follow. CHORDS (OFF / ROOT / TONES) and FROM
	/// (AUTO / CANOPEE / CHORDS), PAS 4/4 encoders 5-6 and the panel; one entry
	/// of Undo a change (a turn: one a gesture).
	void setChordFollow(int v, int gesture = -1) {
		v = clampi(v, 0, core::CF_COUNT - 1);
		if (v == chordFollow)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "CHORDS");
		else
			keep("CHORDS");
		chordFollow = v;
		char ch[12];
		core::chordName(chordHeard, ch, sizeof(ch));
		if (v == core::CF_STYLE)  // (lot 0812B) PEDAL / ROOT / TONES by GEN's style
			guide.say("CHORDS STYLE: %.5s now %s", core::kChordFollowNames[followMode()], ch);
		else if (v == core::CF_PEDAL)
			guide.say("PEDAL: root held, now %s", ch);
		else
		guide.say("CHORDS: %s%s%s", v == core::CF_OFF ? "OFF (the line as written)" : v == core::CF_ROOT ? "ROOT (the line moves to the chord's root)" : "TONES (the chord's notes)",
		          v == core::CF_OFF ? "" : "  now ", v == core::CF_OFF ? "" : ch);
	}
	/// (lot 0812B, C3) The way the line follows the chords now: CHORDS, STYLE
	/// read as GEN's style wants it (genChordMode).
	int followMode() const { return chordFollow == core::CF_STYLE ? genChordMode(gen.style) : chordFollow; }
	void setChordSrc(int v, int gesture = -1) {
		v = clampi(v, 0, core::CS_COUNT - 1);
		if (v == chordSrc)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "CHORDS FROM");
		else
			keep("CHORDS FROM");
		chordSrc = v;
		guide.say("CHORDS FROM: %s", v == core::CS_AUTO ? "AUTO (CANOPEE, else a Chords)" : core::kChordSourceNames[v]);
	}
	/// (2026-11-12) OUTPUT (SOURCE 2/2 encoder 8; the panel): one entry of Undo a change.
	/// (2026-11-23, v1 drives) AMPLI encoder 8: the drive's TYPE and place of
	/// sound `snd` as one value (type * 2 + Drv Pos), and set so (one entry of
	/// Undo a gesture; Drv Pos is the sound's Rack param, the type its Son's).
	int drvPlace(int snd) const {
		snd &= 1;
		return 2 * son.driveType(snd) + (knob[soundId(snd, S_DRVPOS)] >= 0.5f ? 1 : 0);
	}
	void setDrvPlace(int snd, int v, int gesture = -1) {
		snd &= 1;
		v = clampi(v, 0, kDrvTypePlaces - 1);
		if (v == drvPlace(snd))
			return;
		if (gesture >= 0)
			keepGesture(gesture, "drive type");
		else
			keep("drive type");
		son.drvType[snd] = static_cast<float>(v / 2);
		knob[soundId(snd, S_DRVPOS)] = static_cast<float>(v & 1);
		char t[16];
		drvTypeText(v, t, sizeof(t));
		// (lot 0812, A7) SOFT on a whole voice goes after it at both places (Bodies.hpp)
		if (v / 2 == core::drive::DT_SOFT && spore::Body::wholeVoice4(familyOf(snd)) && ownFilter(snd))
			guide.say("%s DRIVE SOFT: after filter", snd ? "B" : "A");
		else
			guide.say("%s DRIVE %s", snd ? "B" : "A", t);
	}
	void setOutSafe(bool v, int gesture = -1) {
		if (v == outSafe)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "OUTPUT");
		else
			keep("OUTPUT");
		outSafe = v;
		guide.say("OUTPUT: %s", v ? "SAFE (SUB mono, peaks held at 10V)" : "RAW (SUB in insert+sends, peaks held)");
	}
	/// (2026-11-13) LAYER (SOURCE 4/4 encoder 1; the panel): MORPH or STACK.
	/// (lot1512 ondebasse) ETAGES' mute / solo: Shift + LAYER (SOURCE NATIVE encoder 7) in
	/// ETAGES. 0 ALL, 1-3 SOLO SUB / BASSE / MID, 4-6 MUTE SUB / BASSE / MID (a solo of
	/// one = the two others muted). The player's, not the sound's: saved in the patch
	/// ("stageFocus", absent = ALL), no Undo (as a mute). Each stage glides in 10 ms.
	static constexpr int kStageFocusCount = 7;
	int stageFocus = 0;
	uint8_t stageMuteBits() const { return stageFocus >= 4 && stageFocus < kStageFocusCount ? static_cast<uint8_t>(1 << (stageFocus - 4)) : 0; }
	uint8_t stageSoloBits() const { return stageFocus >= 1 && stageFocus <= 3 ? static_cast<uint8_t>(1 << (stageFocus - 1)) : 0; }
	static const char* stageFocusName(int v) {
		static const char* const kNames[kStageFocusCount] = {"ALL", "SOLO SUB", "SOLO BASSE", "SOLO MID", "MUTE SUB", "MUTE BASSE", "MUTE MID"};
		return kNames[clampi(v, 0, kStageFocusCount - 1)];
	}
	void setStageFocus(int v) {
		v = clampi(v, 0, kStageFocusCount - 1);
		if (v == stageFocus)
			return;
		stageFocus = v;
		guide.say("STAGES: %s", stageFocusName(v));
	}
	void setLayer(int v, int gesture = -1) {
		v = clampi(v, 0, kLayerModes - 1);  // (lot1512 ondebasse) MORPH, STACK, ETAGES
		if (static_cast<float>(v) == son.layer)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "LAYER");
		else
			keep("LAYER");
		son.layer = static_cast<float>(v);
		guide.say("LAYER: %s", v == LY_STAGES ? "STAGES (SUB / A / B above)" : v == LY_STACK ? "STACK (A+B at once, A<>B = balance)" : "MORPH (A<>B a morph)");
	}
	/// (2026-11-13) SUB KEY (SOURCE 4/4 encoder 2; the panel): NOTE or ROOT.
	void setSubKey(int v, int gesture = -1) {
		v = clampi(v, 0, SK_COUNT - 1);
		if (static_cast<float>(v) == son.subKey)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "SUB KEY");
		else
			keep("SUB KEY");
		son.subKey = static_cast<float>(v);
		guide.say("SUB KEY: %s", v == SK_ROOT ? "ROOT (the SUB on Core's root)" : "NOTE (the SUB on the note)");
	}
	/// (2026-11-13) GEN's TARGET (PAS 2/6 GEN encoder 7; the panel).
	void setGenTarget(int v, int gesture = -1) {
		v = clampi(v, 0, GT_COUNT - 1);
		if (v == gen.target)
			return;
		if (gesture >= 0)
			keepGesture(gesture, "GEN TARGET");
		else
			keep("GEN TARGET");
		gen.target = static_cast<uint8_t>(v);
		guide.say("GEN TARGET: %s", v == GT_SOUND ? "SOUND (a sound of the style)" : v == GT_ALL ? "ALL (sound + line)" : "NOTES (a line)");
	}

	// --- (2026-11-13, ultime) GEN / MUTATE ON THE BAR -----------------------------------
	// The rule of every machine: a GEN or a MUTATE of the hand lands on Core's
	// next bar when the line edited is the one that plays and the clock runs;
	// otherwise at once. New's LED blinks while one waits; the display says
	// "... on the bar". The rack's (genWith, mutateWith) stay at once.
	int pendAct = 0;  // 0 nothing, 1 GEN, 2 MUTATE
	int pendEdit = 0;  // the sound (DUO: the line) edited when it was asked
	int pendStyle = -1, pendKind = MK_ALL;
	int pendInto = -1;  // 5 = the rack's GEN into this pattern (rackGenInto; 6 while it lands)
	uint32_t pendSeed = 0;
	bool editedPlays(const Context& c) const { return c.running && seqOn && player.playing == selected; }
	void genOrWait(int style, const Context& c) {
		if (!editedPlays(c)) {
			genNew(style);
			return;
		}
		pendAct = 1;
		pendEdit = edit;
		pendStyle = style;
		guide.say("GEN %s > on the bar", kGenStyleNames[style >= 0 ? clampi(style, 0, GS_COUNT - 1) : gen.style]);
	}
	void mutateOrWait(int kind, const Context& c) {
		if (!editedPlays(c)) {
			mutateKind(kind);
			return;
		}
		pendAct = 2;
		pendEdit = edit;
		pendKind = kind;
		guide.say("MUTATE %.9s %d%% next bar", kMutKindNames[clampi(kind, 0, MK_COUNT - 1)], static_cast<int>(std::lround(knob[M_MUTATE] * 100.f)));
	}
	/// (2026-11-13, ultime v2_a) Delete + New (the hand, the rack's anchor): what
	/// waited for the bar goes, then the line back to its anchor.
	bool anchorHand() {
		pendAct = 0;
		seedAsk = 0;
		targetAsk = -1;  // (lot 0812F, scenes)
		return anchorBack();
	}
	/// (v2_a) The rack's GEN and MUTATE (Session, a scene held + New): what Shift
	/// + New and New do here, on the bar when the line edited plays, GEN's TARGET.
	/// (r2) With the rack's seed (0 = none: the hand's dice) and style (-1 =
	/// GEN's): the same seed gives the same line and the same sound on every
	/// SPORE of the rack. It waits with the GEN (seedAsk, taken by genNew).
	void rackGenHand(const Context& c, uint32_t seed = 0, int style = -1, int target = -1) {
		seedAsk = seed;
		targetAsk = target >= 0 && target < GT_COUNT ? target : -1;  // (lot 0812F, scenes) the target of the rack
		genOrWait(style >= 0 && style < GS_COUNT ? style : -1, c);
	}
	void rackMutateHand(const Context& c, uint32_t seed = 0, int kind = -1) {
		if (seed)
			mutateSeed = seed;
		mutateOrWait(kind >= 0 && kind < MK_COUNT ? kind : MK_ALL, c);
	}
	uint32_t seedAsk = 0;  // (r2) the rack's seed for the next genNew (0 = the hand's)
	bool kickScene = false;  // (lot 0812F, scenes) rackGenInto: kickRead reads the kick of the scene held
	int targetAsk = -1;      // (lot 0812F, scenes) the rack's target for the next genNew (-1: GEN's TARGET)
	/// (lot 0812C, genrack) The rack's GEN into scene `p` that does not play
	/// (Session, the scene held): line A of pattern p written at once, in
	/// style `style` (-1 its own; it stays chosen, as Shift + New + a pad), the
	/// rack's seed; the notes only (the sound is the one that plays: its SC
	/// Depth stays), never launched; one entry of Undo. The line edited stays
	/// the one edited. False: p plays (the caller GENs what plays).
	bool rackGenInto(int p, uint32_t seed, int style) {
		if (p < 0 || p >= kUserPatterns || (seqOn && line < 0 && p == scene && pendAct != 6))
			return false;
		if (wasRunning && seqOn && line < 0 && p == player.playing && pendAct != 6) {
			// (relecture) CHAIN on NOTES: the chain plays it, the scene is another: on the bar, as what plays
			pendAct = 5;
			pendEdit = edit;
			pendInto = p;
			pendSeed = seed;
			pendStyle = style;
			guide.say("GEN %s > on the bar", session::sceneTag(p));
			return true;
		}
		if (!keptLine())
			keepPattern(p, "rack GEN: a new line");  // before the style: Undo gives it back too
		if (style >= 0 && style < GS_COUNT)
			gen.style = static_cast<uint8_t>(style);
		if (keptLine()) {
			say("GEN: line kept (SEQ:GEN row 8)");
			return true;
		}
		const uint32_t seedWas = genSeed;
		genSeed = seed ? seed : (soundSeed = hash32((soundSeed ^ genSeed) + 0x9E3779B9u));
		const int selWas = selected, editWas = edit, keyWas = genTarget;
		const float duckWas = knob[M_SCDEPTH];
		selected = p;
		edit = 0;
		kickScene = true;  // (lot 0812F, scenes) the kick of that scene, when FORET gives it
		genWrite();
		kickScene = false;
		knob[M_SCDEPTH] = duckWas;
		selected = selWas;
		edit = editWas;
		genTarget = keyWas;
		if (keyWas != p)
			genSeed = seedWas;  // (relecture) the line GEN wrote last keeps its dice
		if (pendAct == 6)
			guide.say("GEN %.8s > %s", kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], session::sceneTag(p));
		else
			guide.say("GEN %.8s > %s (not played)", kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], session::sceneTag(p));
		return true;
	}
	// --- (2026-11-16) THE GESTURES OF THE PADS -------------------------------------------
	// Track: how the line that plays is read (Sequencer.hpp Perform; nothing
	// written, not saved), and four variations a pattern kept on the pads
	// (A's line and B's; in the patch, "variations"; not in the Undo).
	Perform perf;
	// (second lot) The page of the style pads: the arrows < > in Track (three
	// pages of eight); Shift held = the page after, for a tap.
	int stylePage = 0;
	int stylePageNow(bool shift) const { return (stylePage + (shift ? 1 : 0)) % kGenStylePages; }
	int stylePadStyle(int row, int k, bool shift) const {
		int i = 8 * stylePageNow(shift) + (row == kTrackRowStyle ? 0 : kTrackCols) + k;
		return i < GS_COUNT ? kGenStylePads[i] : -1;  // (lot 0812D mental) the last page has two: the rest dark
	}
	bool xfHeld[XF_COUNT] = {}, xfLatch[XF_COUNT] = {};
	int loopHeld = -1;
	Pattern varLine[2][kUserPatterns][kVarSlots];
	uint8_t varUsed[kUserPatterns] = {};
	int pendVar = -1, pendVarPattern = 0;
	// +SOUND: WOBBLE (row 8) and the gestures of the sound (row 7), held; the
	// pressure is the depth. Applied to the controls as they play (process),
	// never written: let go = the sound as it was.
	int wobHeld = -1, wobLatch = -1, wobRate = 3;
	float wobPress = 0.f, wobAmt = 0.f;
	double wobFree = 0.0;  // the clock stopped: its own ticks
	bool sgHeld[SG_COUNT] = {}, sgLatch[SG_COUNT] = {};
	float sgPress[SG_COUNT] = {}, sgAmt[SG_COUNT] = {};
	bool glideGateWas[2] = {};
	bool xfOn(int k) const { return xfHeld[k] || xfLatch[k]; }
	bool sgOn(int k) const { return sgHeld[k] || sgLatch[k]; }
	bool wobOn() const { return wobHeld >= 0 || wobLatch >= 0; }
	void perfApply() {
		perf.speed = static_cast<uint8_t>(xfOn(XF_DOUBLE) ? 2 : xfOn(XF_HALF) ? 1 : 0);
		perf.reverse = xfOn(XF_REVERSE);
		perf.holes = xfOn(XF_HOLES);
	}
	void perfReset() {
		perf = Perform();
		loopHeld = -1;
		for (int k = 0; k < XF_COUNT; k++)
			xfHeld[k] = xfLatch[k] = false;
		wobHeld = wobLatch = -1;
		for (int k = 0; k < SG_COUNT; k++)
			sgHeld[k] = sgLatch[k] = false;
	}
	/// What the gestures of the line are, for the display ("" = none).
	void perfText(char* out, size_t size) const {
		out[0] = 0;
		size_t n = 0;
		auto add = [&](const char* t) {
			if (n < size)
				n += static_cast<size_t>(std::snprintf(out + n, size - n, n ? " %s" : "%s", t));
		};
		if (perf.loop) {
			char t[12];
			std::snprintf(t, sizeof(t), "LOOP %s", kLoopNames[clampi(loopHeld, 0, 3)]);
			add(t);
		}
		for (int k = 0; k < XF_COUNT; k++)
			if (xfOn(k))
				add(kXformNames[k]);
		if (perf.energy != 2)
			add(kEnergyNames[clampi(perf.energy, 0, 3)]);
	}
	/// The same for the sound.
	void soundGestureText(char* out, size_t size) const {
		out[0] = 0;
		size_t n = 0;
		auto add = [&](const char* t) {
			if (n < size)
				n += static_cast<size_t>(std::snprintf(out + n, size - n, n ? " %s" : "%s", t));
		};
		if (wobOn()) {
			char t[16];
			std::snprintf(t, sizeof(t), "WOB %s", kWobbleNames[clampi(wobRate, 0, push::kPadCols - 1)]);
			add(t);
		}
		for (int k = 0; k < SG_COUNT; k++)
			if (sgOn(k))
				add(kSoundGestureNames[k]);
	}
	// -- Track
	void trackPadDown(int row, int k, const Context& c) {
		if (k < 0 || k >= kTrackCols)
			return;
		switch (row) {
			case kTrackRowStyle:
			case kTrackRowStyle2: {
				int style = stylePadStyle(row, k, c.shift);
				if (style < 0)  // (lot 0812D mental) a dark pad of the last page
					break;
				if (dupHeld)
					mutateStyleHand(style, c);
				else {
					seedAsk = 0;
					genOrWait(style, c);
				}
				break;
			}
			case kTrackRowEnergy:
				perf.energy = static_cast<uint8_t>(k);
				guide.say("ENERGY: %s%s", kEnergyNames[k], k == 2 ? " (the line as written)" : "  (nothing written)");
				break;
			case kTrackRowLoop: {
				const int n = kLoopSteps[k];
				int64_t pos = player.sixteenthNow >= player.passStart ? player.sixteenthNow - player.passStart : 0;
				perf.loopStart = static_cast<int>((pos / n) * n);
				perf.loop = static_cast<uint8_t>(n);
				perf.loopRatchet = static_cast<uint8_t>(k == 3 ? 2 : 1);
				loopHeld = k;
				guide.say("LOOP %s while held", kLoopNames[k]);
				break;
			}
			case kTrackRowXform:
				if (c.shift)
					xfLatch[k] = !xfLatch[k];
				else if (xfLatch[k])
					xfLatch[k] = false;
				else
					xfHeld[k] = true;
				perfApply();
				guide.say("%s: %s", kXformNames[k], xfLatch[k] ? "stays (tap = off)" : xfHeld[k] ? "while held  Shift = stays" : "off");
				break;
			case kTrackRowVar: varPad(k, c); break;
			default: break;
		}
	}
	/// Track left with a pad held: what it did while held ends, what was latched stays.
	void trackLetGo() {
		if (loopHeld >= 0) {
			perf.loop = 0;
			loopHeld = -1;
		}
		for (bool& h : xfHeld)
			h = false;
		perfApply();
		if (transposeHeld && !transposeLatch)
			knob[M_TRANSP] = 0.f;
		transposeHeld = false;
	}
	void trackPadUp(int row, int k) {
		if (k < 0 || k >= kTrackCols)
			return;
		if (row == kTrackRowLoop && loopHeld == k) {
			perf.loop = 0;
			loopHeld = -1;
		}
		else if (row == kTrackRowXform && xfHeld[k]) {
			xfHeld[k] = false;
			perfApply();
		}
	}
	/// Duplicate + a style pad: MUTATE toward that style (on the bar when the line plays).
	void mutateStyleHand(int style, const Context& c) {
		style = clampi(style, 0, GS_COUNT - 1);
		if (keptLine()) {
			say("MUTATE: line kept (SEQ:GEN row 8)");
			return;
		}
		if (editedPlays(c)) {
			pendAct = 3;
			pendEdit = edit;
			pendStyle = style;
			guide.say("MUTATE > %.8s next bar", kGenStyleNames[style]);
			return;
		}
		mutateWith(MK_ALL, mutateSeed, style, knob[M_MUTATE], nullptr);
		mutateSeed++;
	}
	bool varIs(int p, int k) const {
		return ((varUsed[p] >> k) & 1u) && lineHash(varLine[0][p][k]) == lineHash(bank[p])
		       && (!bank[p].dual || lineHash(varLine[1][p][k]) == lineHash(bankB[p]));
	}
	/// A pad of row 3 of Track: variation `k` of the pattern edited. Empty (or
	/// Shift): the line as it is kept there; else back to it (on the bar when
	/// the pattern plays); Delete + pad = emptied.
	void varPad(int k, const Context& c) {
		const int p = chainPattern();
		const bool used = (varUsed[p] >> k) & 1u;
		if (deleteHeld) {
			varUsed[p] = static_cast<uint8_t>(varUsed[p] & ~(1u << k));
			guide.say("VAR %d of %s: emptied", k + 1, session::sceneTag(p));
			return;
		}
		if (!used || c.shift) {
			if (bank[p].empty()) {
				say("VAR: no line (Shift+New = GEN)");
				return;
			}
			varLine[0][p][k] = bank[p];
			varLine[1][p][k] = bankB[p];
			varUsed[p] = static_cast<uint8_t>(varUsed[p] | (1u << k));
			guide.say("VAR %d of %s kept (tap=back)", k + 1, session::sceneTag(p));
			return;
		}
		if (varIs(p, k)) {
			guide.say("VAR %d plays  Shift+pad = keep here", k + 1);
			return;
		}
		if (c.running && seqOn && player.playing == p) {
			pendAct = 4;
			pendVar = k;
			pendVarPattern = p;
			guide.say("VAR %d > on the bar", k + 1);
			return;
		}
		varRecall(p, k);
	}
	void varRecall(int p, int k) {
		if (p < 0 || p >= kUserPatterns || k < 0 || k >= kVarSlots || !((varUsed[p] >> k) & 1u))
			return;
		keepPattern(p, "variation %d", k + 1);
		Pattern a = varLine[0][p][k];
		a.metaFrom(bank[p]);  // DUO and the chain stay the pattern's
		bank[p] = a;
		if (bank[p].dual) {
			Pattern b = varLine[1][p][k];
			b.metaFrom(bankB[p]);
			bankB[p] = b;
		}
		if (genTarget == p || genTarget == p + kLaneB)
			genTarget = -1;
		guide.say("VAR %d > PATTERN %s (Undo)", k + 1, session::sceneTag(p));
	}
	// -- +SOUND
	void wobDown(int col, int vel, bool shift) {
		if (shift) {
			wobLatch = wobLatch == col ? -1 : col;
			wobRate = col;
			guide.say(wobLatch >= 0 ? "WOBBLE %s stays (tap = off)" : "WOBBLE: off", kWobbleNames[col]);
			return;
		}
		if (wobLatch == col) {
			wobLatch = -1;
			say("WOBBLE: off");
			return;
		}
		wobLatch = -1;
		wobHeld = col;
		wobRate = col;
		wobPress = clampf(vel / 127.f, 0.f, 1.f) * 0.5f;
		guide.say("WOB %.6s press=depth Shift=stay", kWobbleNames[col]);
	}
	void wobUp(int col) {
		if (wobHeld == col)
			wobHeld = -1;
	}
	void gestureDown(int k, int vel, bool shift) {
		if (k < 0 || k >= SG_COUNT)
			return;
		if (shift)
			sgLatch[k] = !sgLatch[k];
		else if (sgLatch[k])
			sgLatch[k] = false;
		else {
			sgHeld[k] = true;
			sgPress[k] = clampf(vel / 127.f, 0.f, 1.f) * 0.5f;
		}
		guide.say("%s: %s", kSoundGestureNames[k], sgLatch[k] ? "stays (tap = off)" : sgHeld[k] ? "while held  Shift = stays" : "off");
	}
	void gestureUp(int k) {
		if (k >= 0 && k < SG_COUNT)
			sgHeld[k] = false;
	}
	// --- (v2-spore) THE CRY'S GESTURES, the top row of Note (Cry.hpp SporeGesture) ----------
	// Held = on, let go = back; Shift + pad = it stays (tap again = off), as the
	// gestures of the sound. The engine ramps each over 12 ms.
	uint8_t sporeHeld = 0, sporeLatch = 0;
	uint8_t sporeMouse = 0;  // (app) held on its page
	uint8_t sporeGestures() const { return static_cast<uint8_t>(sporeHeld | sporeLatch | sporeMouse); }
	void sporeGestureDown(int k, bool shift) {
		if (k < 0 || k >= SPG_COUNT)
			return;
		uint8_t bit = static_cast<uint8_t>(1u << k);
		if (shift)
			sporeLatch ^= bit;
		else if (sporeLatch & bit)
			sporeLatch &= static_cast<uint8_t>(~bit);
		else
			sporeHeld |= bit;
		guide.say("%s: %s", kSporeGestureNames[k], (sporeLatch & bit) ? "stays (tap = off)" : (sporeHeld & bit) ? "while held  Shift = stays" : "off");
	}
	void sporeGestureUp(int k) {
		if (k >= 0 && k < SPG_COUNT)
			sporeHeld &= static_cast<uint8_t>(~(1u << k));
	}
	/// The gestures of the sound onto the controls as they play (`eff`), once a
	/// sample. Nothing held nor left on: not a value moves.
	void gesturesPlay(float* eff, const Context& c) {
		if (view() != MODE_SOUND) {  // the page left: what was held is let go
			wobHeld = -1;
			for (bool& h : sgHeld)
				h = false;
		}
		const float step = dt / kGestureSeconds;
		auto slew = [step](float& v, float to) { v = to > v ? std::min(to, v + step) : std::max(to, v - step); };
		slew(wobAmt, wobHeld >= 0 ? 0.45f + 0.55f * wobPress : wobLatch >= 0 ? 0.7f : 0.f);
		bool any = wobAmt > 0.f;
		for (int k = 0; k < SG_COUNT; k++) {
			bool sw = k == SG_SUB || k == SG_BODY || k == SG_OCT || k == SG_GLIDE;
			slew(sgAmt[k], sgHeld[k] ? (sw ? 1.f : 0.5f + 0.5f * sgPress[k]) : sgLatch[k] ? (sw ? 1.f : 0.8f) : 0.f);
			any = any || sgAmt[k] > 0.f;
		}
		if (!c.running)
			wobFree += static_cast<double>(dt) * bpmSeen / 60.0 * core::kPPQN;
		if (!any)
			return;
		auto move = [eff](int id, float to01, float amt) {
			const Spec& sp = spec(id);
			eff[id] += (sp.min + (sp.max - sp.min) * to01 - eff[id]) * clampf(amt, 0.f, 1.f);
		};
		float wob = 0.f;
		if (wobAmt > 0.f) {
			double ticks = wobFree;
			if (c.running && lastTick >= 0) {
				float spt = samplesPerTick > 0.f ? samplesPerTick : sr * 60.f / (bpmSeen * core::kPPQN);
				ticks = static_cast<double>(lastTick) + std::min(1.0, static_cast<double>(samplesSinceTick) / static_cast<double>(spt));
			}
			double period = kWobbleTicks[clampi(wobRate, 0, push::kPadCols - 1)];
			double ph = std::fmod(ticks, period) / period;
			wob = 0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(ph));
		}
		for (int snd = 0; snd < 2; snd++) {
			if (sgAmt[SG_SUB] > 0.f)
				move(soundId(snd, S_BODYLVL), 0.f, sgAmt[SG_SUB]);
			if (sgAmt[SG_BODY] > 0.f)
				move(soundId(snd, S_SUBLVL), 0.f, sgAmt[SG_BODY]);
			if (sgAmt[SG_OPEN] > 0.f)
				move(soundId(snd, S_CUTOFF), 1.f, sgAmt[SG_OPEN]);
			if (sgAmt[SG_CLOSE] > 0.f)
				move(soundId(snd, S_CUTOFF), 0.1f, sgAmt[SG_CLOSE]);
			if (sgAmt[SG_DRIVE] > 0.f)
				move(soundId(snd, S_DRIVE), 1.f, 0.85f * sgAmt[SG_DRIVE]);
			if (sgAmt[SG_OCT] > 0.5f) {
				int id = soundId(snd, S_OCTAVE);
				eff[id] = std::min(spec(id).max, eff[id] + 1.f);
			}
			if (sgAmt[SG_GLIDE] > 0.5f) {
				int id = soundId(snd, S_GLIDE);
				const Spec& sp = spec(id);
				eff[id] = std::max(eff[id], sp.min + 0.6f * (sp.max - sp.min));
			}
			if (wobAmt > 0.f)  // from the cutoff as set to a full sweep, by the depth
				move(soundId(snd, S_CUTOFF), 0.08f + 0.85f * wob, wobAmt);
		}
		if (sgAmt[SG_ECHO] > 0.f)
			move(M_ECHOSEND, 0.85f, sgAmt[SG_ECHO]);
	}
	/// (relecture) The dice of a sound drawn alone: genSeed stays the one of the line, that a turn
	/// of a GEN setting draws again (genSet).
	uint32_t soundSeed = 0x50D5EEDu;
	/// New / Shift + New on +SOUND: the dice of the sound only (the line stays).
	void soundDiceNew() {
		if (keptSound(0) && keptSound(1)) {
			say("GEN: snds kept (SEQ:GEN row 8)");
			return;
		}
		keep("GEN: a new sound");
		soundSeed = hash32((soundSeed ^ genSeed) + 0x9E3779B9u);
		KeptSounds kept;
		keptTake(kept);
		genSound(soundSeed);
		keptPut(kept);
		keptLevel(kept);
		guide.say("SOUND %.8s>%.6s/%.6s Undo", kGenStyleNames[gen.style], kFamilyShort[familyOf(0)], kFamilyShort[familyOf(1)]);
	}
	void soundDiceMutate() {
		if (keptSound(0) && keptSound(1)) {
			say("MUTATE: snd kept (SEQ:GEN row 8)");
			return;
		}
		keep("sound mutated");
		KeptSounds kept;
		keptTake(kept);
		soundMutate(hash32(mutateSeed ^ 0x50D5u), knob[M_MUTATE]);
		filterMutate(hash32(mutateSeed ^ 0x46494Cu), knob[M_MUTATE]);  // (corrfiltres, M1)
		keptPut(kept);
		foldLevelBack();  // (corr2 rythme, R6)
		mutateSeed++;
		guide.say("MUTATE SOUND %d%%  Undo=back", static_cast<int>(std::lround(knob[M_MUTATE] * 100.f)));
	}
	/// (lot 0812C, gestes, E7) The KEEP pads on row 8: PAS 2/6 GEN up, but not
	/// over Note's gestures (Clip, Track and the sound views keep them).
	bool keepPadsShown() const { return paged() && devPage == DP_GEN && view() != MODE_KEYS; }
	// (r2) KEEP (the charter: row 8 of the page GEN, an element a pad): pad 1
	// SOUND A, 2 SOUND B, 3 the LINE. Kept = GEN and MUTATE leave it as it is.
	// In the Undo and the patch ("genKeep", absent = nothing kept), not in the scenes.
	enum GenKeepBit { GK_SOUNDA = 1, GK_SOUNDB = 2, GK_LINE = 4 };
	static constexpr int kKeepPads = 3;
	uint8_t genKeep = 0;
	bool keptSound(int snd) const { return (genKeep >> (snd & 1)) & 1u; }
	bool keptLine() const { return (genKeep & GK_LINE) != 0; }
	void genKeepToggle(int col) {
		if (col < 0 || col >= kKeepPads)
			return;
		keep("KEEP");
		genKeep = static_cast<uint8_t>(genKeep ^ (1u << col));
		static const char* const kNames[kKeepPads] = {"SOUND A", "SOUND B", "LINE"};
		guide.say("KEEP %.1s%.1s%.1s (%.7s %.4s)", keptSound(0) ? "A" : ".", keptSound(1) ? "B" : ".", keptLine() ? "L" : ".", kNames[col],
		          (genKeep >> col) & 1u ? "kept" : "new");
	}
	/// The controls of the sounds kept, put back after a GEN or a MUTATE drew them.
	struct KeptSounds {
		float k[2][kSoundControls];
		float nat[2][kNatMax];
		float sub[2][SX_COUNT];
		float lfo[2][LP_COUNT];
		float fm[2][FS_COUNT];
		float fmx[2][FX_COUNT];  // (lot 0812D modfm)
		float table[2];
		float xpm[2][racine::xpm::kCodes];  // (lot 0412 rares2)
		float ond[2][onde::P_COUNT];
		float drvType[2];
		float trimDb;
	};
	void keptTake(KeptSounds& t) const {
		for (int s = 0; s < 2; s++) {
			for (int l = 0; l < kSoundControls; l++)
				t.k[s][l] = knob[soundId(s, l)];
			std::memcpy(t.nat[s], son.nat[s], sizeof(t.nat[s]));
			std::memcpy(t.sub[s], son.sub[s], sizeof(t.sub[s]));
			std::memcpy(t.lfo[s], son.lfo[s], sizeof(t.lfo[s]));
			std::memcpy(t.fm[s], son.fm[s], sizeof(t.fm[s]));
			std::memcpy(t.fmx[s], son.fmx[s], sizeof(t.fmx[s]));
			t.table[s] = son.table[s];
			std::memcpy(t.xpm[s], son.xpm[s], sizeof(t.xpm[s]));
			std::memcpy(t.ond[s], son.ond[s], sizeof(t.ond[s]));
			t.drvType[s] = son.drvType[s];
		}
		t.trimDb = son.trimDb;
	}
	void keptPut(const KeptSounds& t) {
		for (int s = 0; s < 2; s++) {
			if (!keptSound(s))
				continue;
			for (int l = 0; l < kSoundControls; l++)
				knob[soundId(s, l)] = t.k[s][l];
			std::memcpy(son.nat[s], t.nat[s], sizeof(t.nat[s]));
			std::memcpy(son.sub[s], t.sub[s], sizeof(t.sub[s]));
			std::memcpy(son.lfo[s], t.lfo[s], sizeof(t.lfo[s]));
			std::memcpy(son.fm[s], t.fm[s], sizeof(t.fm[s]));
			std::memcpy(son.fmx[s], t.fmx[s], sizeof(t.fmx[s]));
			son.table[s] = t.table[s];
			std::memcpy(son.xpm[s], t.xpm[s], sizeof(t.xpm[s]));
			std::memcpy(son.ond[s], t.ond[s], sizeof(t.ond[s]));
			son.drvType[s] = t.drvType[s];
		}
	}
	/// After genSound and keptPut: the machine's trim is the kept sound's too, it stays, the new
	/// sound's Level makes up for it, and the match (it turns both Levels) does not run.
	void keptLevel(const KeptSounds& t) {
		if (!keptSound(0) && !keptSound(1))
			return;
		genMatch.on = false;
		genMatch.m.stop();
		genMatch.landedAt = 0.f;
		const float g = std::pow(10.f, t.trimDb / 20.f);
		for (int s = 0; s < 2; s++)
			if (!keptSound(s)) {
				float& level = knob[s * spore::kSoundParams + spore::S_LEVEL];
				level = clampf(level / g, 0.f, 1.f);
			}
		son.trimDb = t.trimDb;
	}
	/// (corr 2212) A patch, a set or Initialize: what waited for the bar (GEN, MUTATE, a
	/// scene) and the MORPH under way belong to the state of before.
	void dropWaiting() {
		landAnchor = true;  // (trous)
		pendAct = 0;
		seedAsk = 0;
		targetAsk = -1;
		glideLeft = glideTotal = 0;
		pendingScene = -1;
		arrScene = chainWait = -1;  // (2312 chaine)
		chainRate = false;
		player.queued = -1;
		// (an2212 robot) nor the level still matched to the sound of before (a GEN: some seconds)
		genMatch.on = false;
		genMatch.loud = 0.0;
		genMatch.heard = 0;
		genMatch.landedAt = 0.f;
		// (an2212 robot) nor the keys: the note LATCH or the arpeggio held, or the one of a finger still
		// down (as setMode: the pads may mean something else now, its release was then not heard), had
		// nothing to let it go, and the keys play over the sequence (a drone, no line, even after Stop).
		keysDrop();
	}
	/// Every key let go, whatever holds it: a finger, LATCH, the arpeggio.
	void keysDrop() {
		if (arpK.on) {
			ArpSink sk = arpSink();
			arpK.stop(sk);
			arpK.clear();
		}
		polyAllOff();
		for (Key& k : key)
			k.down = false;
		kept = false;
		keysNote.active = false;
		sounding = -1;
		pressure = 0.f;
	}
	/// (lot36) PANIC of the window: the keys, LATCH off, the tails; the line plays on.
	void hush() {
		latch = arpK.latch = false;
		keysDrop();
		panic();
	}
	/// What waited, now (the bar, or the clock stopped).
	void pendLand() {
		int act = pendAct;
		pendAct = 0;
		const int editWas = edit;
		if (act != 4)
			edit = pendEdit;
		if (act == 1)
			genNew(pendStyle);
		else if (act == 2)
			mutateKind(pendKind);
		else if (act == 3) {  // (2026-11-16) MUTATE toward a style
			mutateWith(MK_ALL, mutateSeed, pendStyle, knob[M_MUTATE], nullptr);
			mutateSeed++;
		}
		else if (act == 4)  // (2026-11-16) a variation kept
			varRecall(pendVarPattern, pendVar);
		else if (act == 5) {  // (relecture) the rack's GEN into the pattern the chain plays
			pendAct = 6;
			rackGenInto(pendInto, pendSeed, pendStyle);
			pendAct = 0;
		}
		edit = editWas;
	}

	// --- (2026-11-13, ultime) GEN's TARGET SOUND -----------------------------------------
	/// A light MUTATE of the two sounds: each dial moves at most `amount` x 15 %
	/// of its travel from where it is (the families, filters and switches stay;
	/// the levels stay). One entry of Undo is the caller's.
	/// (corr2 rythme, R6, E20) The last soundMutate() moved a FOLD: the MUTATE's caller
	/// matches the level to the one heard before (GenMatch), as a FILTER turned does.
	/// HARDTEK came 8.8 LU up on a MUTATE (FOLD POST drawn, no match).
	bool foldMutated = false;
	void foldLevelBack() {
		// (lot1512 niveaux, R6) Every MUTATE of the sound comes back to where the GEN (or the
		// last match) landed, up or down, while nothing else has set the level since (the
		// hand's Levels, an Undo or a scene's trim; Master's Volume allowed for): DARKPSY and
		// AMBIENT went 5-6 LU down over 4 MUTATE (a softer MUTATE never matched).
		const float landed = genMatch.landedAt;
		if (landed < 0.f && !genMatch.on && !genMatch.levelTurned(knob) && son.trimDb == genMatch.wroteTrimDb) {
			const float vol = 20.f * std::log10(std::max(knob[M_VOLUME], 0.05f) / genMatch.landedVol);
			genMatch.start(knob, son.trimDb);
			if (genMatch.on) {
				genMatch.m.target = landed + vol;
				genMatch.m.doneBlocks = levelmatch::Matcher::kBlocksMax;  // 4 s heard (AMBIENT's slow notes: 2 s came out 1.6 LU over)
			}
			foldMutated = false;
			return;
		}
		if (foldMutated) {
			const float gen = genMatch.landedAt;  // where the GEN (or the last match) landed, 0 = none
			genMatch.start(knob, son.trimDb);
			genMatch.downOnly = true;  // HRDTECHN climbed +5 LU over 4 MUTATE when it could go up
			// and never under that level: DARKPSY was pulled 1.8 dB down while it already played 3 LU under its GEN
			if (genMatch.on && gen < 0.f && genMatch.m.target < gen)
				genMatch.m.target = gen;
		}
		foldMutated = false;
	}
	void soundMutate(uint32_t seed, float amount) {
		foldMutated = false;
		static const int kMoved[] = {S_CUTOFF, S_RESO, S_ENVAMT, S_DECAY, S_ACCENT, S_DRIVE, S_TONE1, S_TONE2, S_ADECAY, S_SUSTAIN, S_RELEASE, S_FSUSTAIN};
		uint32_t h = seed ? seed : 0x51A7u;
		float a = 0.15f * clampf(amount, 0.f, 1.f);
		for (int snd = 0; snd < 2; snd++)
			for (int id : kMoved) {
				h = hash32(h + 0x9E3779B9u);
				float r = static_cast<float>(h & 0xFFFF) / 32767.5f - 1.f;  // -1..1
				float& v = knob[soundParam(snd, id)];
				const Spec& sp = spec(soundParam(snd, id));
				const float was = v;
				v = clampf(v + r * a * (sp.max - sp.min), sp.min, sp.max);
				if (id == S_TONE2 && tone2Tunes(familyOf(snd)))  // (lot 2412 accord) the 303's Tuning: where the hand put it
					v = was;
				if (id == S_RESO && !ownFilter(snd))  // (corrfiltres) SYNTHI, SCREAM, a comb: under its own whistle
					v = core::genfilter::drawnReso(stepOfFilter(static_cast<int>(std::lround(knob[soundParam(snd, S_FILTER)]))), was, v);
			}
		// (r2) the NATIVE dials of the two families, the same way (after the controls: their dice stay).
		for (int snd = 0; snd < 2; snd++)
			for (int k = 0; k < kNatMax; k++) {
				h = hash32(h + 0x9E3779B9u);
				float r = static_cast<float>(h & 0xFFFF) / 32767.5f - 1.f;
				son.nat[snd][k] = natMutated(familyOf(snd), k, son.nat[snd][k], r, amount);
			}
		for (int snd = 0; snd < 2; snd++)  // (lot 0412 rares2) XPANDER: its matrix nudged (a hash of its own: the dice above stay)
			if (familyOf(snd) == F_XPANDER) {
				float c[racine::xpm::kCodes];
				son.xpmCodes(snd, c);
				racine::xpm::mutate(c, hash32(h ^ (0x58504Du + static_cast<uint32_t>(snd))), amount, racine::xpm::CH_LEAD);
				son.xpmSet(snd, c);
			}
		for (int snd = 0; snd < 2; snd++)  // (lot1512 ondebasse) ONDE: its sound nudged (a hash of its own: the dice above stay)
			if (familyOf(snd) == F_ONDE)
				onde::bass::mutate(son.ond[snd], hash32(seed ^ (0x4F4E444Du + static_cast<uint32_t>(snd))), amount);
		// (v2-spore) the cry and the dirt too (after the natives: their dice stay): SCREAM,
		// FEEDBACK, METAL, DIRT, DIVE moved as the controls are (DIVE only where it is on).
		static const int kCryMoved[] = {S_SCREAM, S_FEEDBACK, S_METAL, S_DIRT, S_DIVE};
		for (int snd = 0; snd < 2; snd++)
			for (int l : kCryMoved) {
				h = hash32(h + 0x9E3779B9u);
				float r = static_cast<float>(h & 0xFFFF) / 32767.5f - 1.f;
				float& v = knob[soundId(snd, l)];
				if (l == S_DIVE && v <= 0.f)
					continue;
				v = clampf(v + r * a, 0.f, 1.f);
			}
		// (lot 0812F gensons) RATIO's FM Amt, F.FM, P.ENV / P.TIME nudged where they are on
		// (GenFmx.hpp; a hash of their own: the dice above stay, a sound without them as before)
		for (int snd = 0; snd < 2; snd++)
			racine::genfmx::mutate(hash32(seed ^ (0x464D5855u + static_cast<uint32_t>(snd))), amount, son.fm[snd], son.fmx[snd]);
		for (int snd = 0; snd < 2; snd++)  // (lot2012 basses) X-MOD's amount nudged where it is on
			racine::xmod::mutate(hash32(seed ^ (0x584D4D00u + static_cast<uint32_t>(snd))), amount, son.fmx[snd][FX_XMODE], son.fmx[snd][FX_XAMT]);
		{  // (corr rythme, C13) FOLD nudged, or drawn now and then, in its styles (a hash of its own: the dice above stay)
			// (corr2 rythme, R6, E20) its dice by style too: the same FOLD POST 0.364 came in every style
			SoundDice fd(hash32(seed ^ 0x464F4C4Du ^ (static_cast<uint32_t>(gen.style) * 0x9E3779B1u)));
			const bool style = genFoldStyle(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]);
			for (int snd = 0; snd < 2; snd++)
				if (style || familyOf(snd) == F_NEURO) {
					const float was[3] = {son.fmx[snd][FX_FOLD], son.fmx[snd][FX_FSYM], son.fmx[snd][FX_FPOST]};
					genFoldMutate(son.fmx[snd], amount, [&fd] { return fd.next(); });
					if (was[0] != son.fmx[snd][FX_FOLD] || was[1] != son.fmx[snd][FX_FSYM] || was[2] != son.fmx[snd][FX_FPOST])
						foldMutated = true;
				}
		}
		// (corr rythme, C10, T19) GEN and MUTATE no longer end a note in 3-4 ms
		// (ROLLING, WASP drew a Release of 0.007-0.03: up to 210 cuts a minute,
		// a tick on a 50-100 Hz bass): the Release at least kGenReleaseFloor,
		// ACID (the 303 as the hardware) left as it is. The hand still goes under.
		for (int snd = 0; snd < 2; snd++)
			if (familyOf(snd) != F_ACID && familyOf(snd) != F_BOARD) {
				float& rel = knob[soundId(snd, S_RELEASE)];
				rel = std::max(rel, kGenReleaseFloor);
			}
	}
	/// (corr rythme, C10) minimoog::contourTau(0.065) = 4 ms: 90 % to 10 % in 9 ms.
	static constexpr float kGenReleaseFloor = 0.065f;
	/// The factory sound GEN's TARGET SOUND draws: one of the style's (patchGenStyle), by the seed.
	int soundOfStyle(int style, uint32_t seed) const {
		const Factory& f = factory();
		int n = 0;
		for (int i = 0; i < f.count; i++)
			n += patchGenStyle(f.p[i]) == style;
		if (n == 0)
			return static_cast<int>(seed % static_cast<uint32_t>(f.count));
		int k = static_cast<int>(seed % static_cast<uint32_t>(n));
		for (int i = 0; i < f.count; i++)
			if (patchGenStyle(f.p[i]) == style && k-- == 0)
				return i;
		return 0;
	}
	/// (lot1512 ondebasse) The law of GEN's draws: "drawLaw" in the patch, absent
	/// = 1 (a patch of before draws as it did); a new SPORE (instruments/Spore.cpp)
	/// the last. Law 2: ONDE in its styles.
	int drawLaw = kDrawLaw1;
	int oscilloDrawn = -1;  // (lot 2412 moteurs 2) as moteurDrawn, of law 6 (genoscillos::Engine)
	int circuitDrawn = -1;  // (lot 2512, circuits) as oscilloDrawn, of law 8 (gencircuits::Engine)
	int vintageDrawn = -1;  // (2026-12-25, moteurs 4) as moteurDrawn, of law 9 (genvintage::Engine)
	int boardDrawn = -1;  // (1.3) the model of the TB-303 the last GEN drew (genboard::modelDraw)
	int puceDrawn = -1;  // (2026-12-25, moteurs 5) as moteurDrawn, of law 10 (genpuces::Engine)
	int moteurDrawn = -1;  // (lot 2412 moteurs) the engine of the last draw (genmoteurs::Engine), -1 = none
	int ondeFlavour = -1;  // the flavour of the ONDE GEN drew last (-1: none)
	int basseDrawn = -1;  // (lot 2412 basses) the engine of the last draw (genbasses::Engine), -1 = none
	/// TARGET SOUND / ALL: the sound of a factory patch of GEN's style (its
	/// line not taken), then a light MUTATE of it; A<>B, VOLUME, RATE stay.
	/// (corrfiltres, M1) The body's FILTER a GEN draws: two times in three one of
	/// the style's short list (core/GenFilter.hpp), else the family's own. A band,
	/// a high-pass, a vowel only over a SUB that holds the low end. The dice of
	/// their own; the whole voices (ACID, MOOG...) keep theirs.
	void genFilterDraw(uint32_t seed) {
		for (int snd = 0; snd < 2; snd++) {
			core::genfilter::Dice d(hash32(seed ^ (0x46494C00u + static_cast<uint32_t>(snd))));
			if (!ownFilter(snd) && d.chance(0.65f))
				filterTake(snd, d);
		}
	}
	/// MUTATE's: the FILTER of a sound changes now and then (soundMutate's dials apart).
	void filterMutate(uint32_t seed, float amount) {
		for (int snd = 0; snd < 2; snd++) {
			core::genfilter::Dice d(hash32(seed ^ (0x46494C00u + static_cast<uint32_t>(snd))));
			if (!ownFilter(snd) && core::genfilter::mutates(d, true, amount))
				filterTake(snd, d);
		}
	}
	void filterTake(int snd, core::genfilter::Dice& d) {
		namespace gf = core::genfilter;
		float* s = knob + soundId(snd, 0);
		const int taste = gf::tasteOf(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]);
		const gf::Pick p = gf::pick(taste, d, s[S_SUBLVL] >= 0.5f, true);
		const int ft = filterOfStep(p.model);
		if (ft < 0)
			return;
		s[S_FILTER] = static_cast<float>(ft);
		// The family's RESO stays where it is under the model's own whistle.
		s[S_RESO] = std::min(0.5f * (s[S_RESO] + p.reso), gf::resoTop(p.model));
		if (gf::highModel(p.model)) {
			s[S_CUTOFF] = d.range(0.2f, 0.36f);
			s[S_ENVAMT] *= 0.35f;
		}
		else if (gf::combModel(p.model)) {  // its cutoff is a pitch: held near
			s[S_CUTOFF] = d.range(0.2f, 0.45f);
			s[S_ENVAMT] *= 0.35f;
		}
		else if (gf::thinModel(p.model))
			s[S_CUTOFF] = clampf(s[S_CUTOFF], 0.32f, 0.6f);
	}
	/// (lot 24) The last look of a GEN of the sound, before its level (new machines): what the dice may
	/// not leave. OSCAR's band-pass (or high-pass) over a pure wave, its cutoff over the wave: nothing
	/// went through (2 leads of 61 at -60 dB, 5 under -20): its low-pass there.
	void genSoundCheck() {
		if (drawLaw < kDrawLawPro)
			return;
		for (int snd = 0; snd < 2; snd++) {
			float* k = knob + soundId(snd, 0);
			if (familyOf(snd) == F_OSCAR && natValue(F_OSCAR, 0, son.nat[snd][0]) >= 0.5f && (k[S_TONE1] < 0.2f || k[S_CUTOFF] > 0.5f))
				son.nat[snd][0] = natOffset(F_OSCAR, 0, 0.f);
			// TAURUS's own fall is long: at the Release of the draws it still rang at -6 dB half a second
			// after the note, over the rests of the line.
			if (familyOf(snd) == F_DUB)
				k[S_RELEASE] = std::min(k[S_RELEASE], 0.12f);
		}
	}
	void genSound(uint32_t seed) {
		// (mot5 son) A GEN after a level the last match set, nothing turned since: it lands where the
		// first did, as RACINE's (F10). Matched to the last second heard and capped at the landing,
		// a GEN made after Stop took the tail of the note for the level: ten of them, 8 to 14 dB down.
		const bool landed = genMatch.landedAt < 0.f && !genMatch.on && !genMatch.levelTurned(knob) && son.trimDb == genMatch.wroteTrimDb;
		// (r1, n° 12) A real sound: a family of the style, its settings drawn in
		// the style's ranges around its FAM INIT (GenSound.hpp), the level the
		// family's; the factory stays in Browse. The machine's controls stay.
		{  // (v9 gen browse) a sound chosen in Browse: drawn on its two families, in the style's ranges
			int gp = genSoundPatch();
			const float* pv = gp >= 0 ? factory().p[gp].v : nullptr;
			drawSounds(gen.style, hash32(seed ^ 0x50D5EEDu), knob, pv ? static_cast<int>(pv[S_FAMILY]) : -1,
			           pv ? static_cast<int>(pv[kSoundParams + S_FAMILY]) : -1);
			// (lot1512 ondebasse) Law 2 (a new SPORE): ONDE now and then in its styles
			// (onde::bass::kStyleOnde), on dice of their own: the draw above the same.
			ondeFlavour = -1;
			if (drawLaw >= kDrawLaw2 && gp < 0 &&
			    onde::bass::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x4F4E4445u), ondeFlavour)) {
				const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
				SoundDice od(hash32(seed ^ 0x4F4E4446u));
				const bool both = familyOf(1) == familyOf(0);
				drawOneSound(r, F_ONDE, od, knob, 0.8f);
				if (both) {
					const float oct = knob[kSoundParams + S_OCTAVE];
					drawOneSound(r, F_ONDE, od, knob + kSoundParams, 0.78f);
					knob[kSoundParams + S_OCTAVE] = oct;
				}
			}
			// (lot 2412 moteurs) Law 4: the engines of that lot now and then in their styles (GenMoteurs.hpp), dice of their own too.
			moteurDrawn = -1;
			if (drawLaw >= kDrawLaw4 && gp < 0 && ondeFlavour < 0 && !isMental(gen.style)) {
				static constexpr int kFam[genmoteurs::M_COUNT] = {F_BENJOLIN, F_SYRINX, -1, F_SID, F_OSCAR};
				moteurDrawn = genmoteurs::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x4D4F5431u), 1u << genmoteurs::M_BENJOLIN | 1u << genmoteurs::M_SYRINX | 1u << genmoteurs::M_SID | 1u << genmoteurs::M_OSCAR);
				if (moteurDrawn >= 0) {
					const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
					SoundDice md(hash32(seed ^ 0x4D4F5432u));
					const bool both = familyOf(1) == familyOf(0);
					drawOneSound(r, kFam[moteurDrawn], md, knob, 0.8f);
					if (both) {
						const float oct = knob[kSoundParams + S_OCTAVE];
						drawOneSound(r, kFam[moteurDrawn], md, knob + kSoundParams, 0.78f);
						knob[kSoundParams + S_OCTAVE] = oct;
					}
				}
			}
		}
		// (lot 2412 basses) Law 5: the basses of that list now and then in their styles (GenBasses.hpp), dice of their own too.
		basseDrawn = -1;
		if (drawLaw >= kDrawLaw5 && genSoundPatch() < 0 && ondeFlavour < 0 && moteurDrawn < 0) {
			static constexpr int kFam[genbasses::B_COUNT] = {F_DEVIL, F_MONOMACH, F_MOTHER32, F_SUB37, F_MICROBRUTE, F_DUB};
			basseDrawn = genbasses::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x42415331u));
			if (basseDrawn >= 0) {
				const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
				SoundDice bd(hash32(seed ^ 0x42415332u));
				const bool both = familyOf(1) == familyOf(0);
				drawOneSound(r, kFam[basseDrawn], bd, knob, 0.8f);
				if (both) {
					const float oct = knob[kSoundParams + S_OCTAVE];
					drawOneSound(r, kFam[basseDrawn], bd, knob + kSoundParams, 0.78f);
					knob[kSoundParams + S_OCTAVE] = oct;
				}
			}
		}
		// (lot 2412 moteurs 2) Law 6: the digital and complex oscillators (moteurs/GenOscillos.hpp), when laws 4 and 5 drew none.
		oscilloDrawn = -1;
		if (drawLaw >= kDrawLaw6 && genSoundPatch() < 0 && ondeFlavour < 0 && moteurDrawn < 0 && basseDrawn < 0 && !isMental(gen.style)) {
			static constexpr int kFam[genoscillos::O_COUNT] = {F_MACRO, F_MACROB, F_LOQUEL, F_MANIS, F_CURSUS, F_HERTZ, F_PISTON, F_SHIFTER, F_CLUSTER};
			oscilloDrawn = genoscillos::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x4F534331u), 1u << genoscillos::O_MACRO | 1u << genoscillos::O_MACROB | 1u << genoscillos::O_LOQUEL | 1u << genoscillos::O_MANIS | 1u << genoscillos::O_CURSUS | 1u << genoscillos::O_HERTZ | 1u << genoscillos::O_PISTON | 1u << genoscillos::O_SHIFTER);
			if (oscilloDrawn < 0 && drawLaw >= kDrawLaw7)  // (lot 2412 moteurs 3)
				oscilloDrawn = genoscillos::clusterDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x4F534336u));
			if (oscilloDrawn >= 0) {
				const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
				SoundDice md(hash32(seed ^ 0x4F534332u));
				const bool both = familyOf(1) == familyOf(0);
				drawOneSound(r, kFam[oscilloDrawn], md, knob, 0.8f);
				if (both) {
					const float oct = knob[kSoundParams + S_OCTAVE];
					drawOneSound(r, kFam[oscilloDrawn], md, knob + kSoundParams, 0.78f);
					knob[kSoundParams + S_OCTAVE] = oct;
				}
			}
		}
		// (lot 2512, circuits) Law 8: BLIPPOO, PUNK, SPELL, MOUTH (moteurs/GenCircuits.hpp), when the laws before drew none.
		circuitDrawn = -1;
		if (drawLaw >= kDrawLaw8 && genSoundPatch() < 0 && ondeFlavour < 0 && moteurDrawn < 0 && basseDrawn < 0 && oscilloDrawn < 0 && !isMental(gen.style)) {
			static constexpr int kFam[gencircuits::C_COUNT] = {F_BLIPPOO, F_PUNK, F_SPELL, F_MOUTH};
			circuitDrawn = gencircuits::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x43495231u));
			if (circuitDrawn >= 0) {
				const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
				SoundDice md(hash32(seed ^ 0x43495232u));
				const bool both = familyOf(1) == familyOf(0);
				drawOneSound(r, kFam[circuitDrawn], md, knob, 0.8f);
				if (both) {
					const float oct = knob[kSoundParams + S_OCTAVE];
					drawOneSound(r, kFam[circuitDrawn], md, knob + kSoundParams, 0.78f);
					knob[kSoundParams + S_OCTAVE] = oct;
				}
			}
		}
		// (2026-12-25, moteurs 4) Law 9: TRAVELER and CS-30 (racine/GenVintage.hpp), when the laws before drew none.
		vintageDrawn = -1;
		if (drawLaw >= kDrawLaw9 && genSoundPatch() < 0 && ondeFlavour < 0 && moteurDrawn < 0 && basseDrawn < 0 && oscilloDrawn < 0 && circuitDrawn < 0 && !isMental(gen.style)) {
			static constexpr int kFam[genvintage::V_COUNT] = {F_TRAVELER, F_CS30};
			vintageDrawn = genvintage::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x56494E31u));
			if (vintageDrawn >= 0) {
				const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
				SoundDice md(hash32(seed ^ 0x56494E32u));
				const bool both = familyOf(1) == familyOf(0);
				drawOneSound(r, kFam[vintageDrawn], md, knob, 0.8f);
				if (both) {
					const float oct = knob[kSoundParams + S_OCTAVE];
					drawOneSound(r, kFam[vintageDrawn], md, knob + kSoundParams, 0.78f);
					knob[kSoundParams + S_OCTAVE] = oct;
				}
			}
		}
		// (2026-12-25, moteurs 5) Law 10: the sound chips (racine/GenPuces.hpp), when the laws before drew none.
		puceDrawn = -1;
		if (drawLaw >= kDrawLaw10 && genSoundPatch() < 0 && ondeFlavour < 0 && moteurDrawn < 0 && basseDrawn < 0 && oscilloDrawn < 0 && circuitDrawn < 0 && vintageDrawn < 0 && !isMental(gen.style)) {
			puceDrawn = genpuces::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x50554331u), kPuceCount);
			if (puceDrawn >= 0) {
				const SoundRecipe& r = kSoundRecipes[clampi(gen.style, 0, GS_COUNT - 1)];
				SoundDice md(hash32(seed ^ 0x50554332u));
				const bool both = familyOf(1) == familyOf(0);
				drawOneSound(r, kPuceFamily[puceDrawn], md, knob, 0.8f);
				if (both) {
					const float oct = knob[kSoundParams + S_OCTAVE];
					drawOneSound(r, kPuceFamily[puceDrawn], md, knob + kSoundParams, 0.78f);
					knob[kSoundParams + S_OCTAVE] = oct;
				}
			}
		}
		// (1.3) Law 11: the 303 drawn is the one of the circuit two times in three (racine/GenBoard.hpp), its knobs as drawn.
		boardDrawn = -1;
		if (drawLaw >= kDrawLaw11 && genSoundPatch() < 0 && (familyOf(0) == F_ACID || familyOf(1) == F_ACID)) {
			boardDrawn = genboard::modelDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x54423331u));
			for (int snd = 0; snd < 2 && boardDrawn >= 0; snd++)
				if (familyOf(snd) == F_ACID)
					knob[soundId(snd, S_FAMILY)] = static_cast<float>(F_BOARD);
		}
		for (int snd = 0; snd < 2; snd++)
			for (int k = S_LFORATE; k <= S_LFORETRIG; k++)
				knob[soundId(snd, k)] = spec(soundId(snd, k)).def;  // no LFO left from the sound of before
		sound = -1;  // no factory patch
		soundExtrasOf(-1);  // (r1, S2) MORPH, the SUB+ at their defaults
		{  // (lot1512 ondebasse) Law 3: ETAGES now and then in its styles (GenStages.hpp), dice of their own
			float xo = 0.4f;
			if (drawLaw >= kDrawLaw3 && genSoundPatch() < 0 &&
			    genstages::styleDraw(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], hash32(seed ^ 0x45544147u), xo)) {
				son.layer = static_cast<float>(LY_STAGES);
				knob[kSoundParams + S_XOVER] = xo;  // B's X-Over: the BASSE / MID crossover
			}
		}
		if (isMental(gen.style))  // (lot 0812D mental) A's drive hard, BEFORE the filter (lot 0812 A7: in the voice); B's PRE too
			for (int snd = 0; snd < 2; snd++) {
				son.drvType[snd] = static_cast<float>(snd == 0 ? core::drive::DT_HARD : core::drive::DT_FUZZ);
				knob[soundId(snd, S_DRVPOS)] = 0.f;
			}
		son.bassReg = isLeadStyle(gen.style) ? 0.f : 1.f;  // (lot 0812B basse) a bass style: RACINE's register
		{  // (r2) the NATIVE settings of the two families drawn too (dice of their own: the draw above stays)
			SoundDice nd(hash32(seed ^ 0x4E415456u));
			for (int snd = 0; snd < 2; snd++)
				drawNatives(son.nat[snd], familyOf(snd), [&nd] { return nd.next(); });
			for (int snd = 0; snd < 2; snd++)  // (SONS4) AMAPIANO's log drum (GenSound.hpp)
				genfig4Natives(gen.style, familyOf(snd), son.nat[snd], [&nd] { return nd.next(); });
			if (moteurDrawn >= 0)  // (lot 2412 moteurs)
				for (int snd = 0; snd < 2; snd++) {
					const int f = familyOf(snd);
					if (f > F_ONDE && f != F_BOARD)
						genmoteurs::natives(moteurDrawn, isLeadStyle(gen.style), hash32(seed ^ (0x4D4F5433u + static_cast<uint32_t>(snd))),
						                    [&](int k, float v) { son.nat[snd][k] = natOffset(f, k, v); });
				}
			if (circuitDrawn >= 0)  // (lot 2512, circuits)
				for (int snd = 0; snd < 2; snd++) {
					const int f = familyOf(snd);
					if (f >= F_BLIPPOO && f <= F_MOUTH)
						gencircuits::settings(circuitDrawn, hash32(seed ^ (0x43495233u + static_cast<uint32_t>(snd))),
						                      [&](int t, float v) { knob[soundId(snd, t == 1 ? S_TONE1 : S_TONE2)] = v; },
						                      [&](int k, float v) { son.nat[snd][k] = natOffset(f, k, v); });
				}
			if (oscilloDrawn >= 0)  // (lot 2412 moteurs 2)
				for (int snd = 0; snd < 2; snd++) {
					const int f = familyOf(snd);
					if (f >= F_MACRO && f != F_BOARD)
						genoscillos::natives(oscilloDrawn, isLeadStyle(gen.style), hash32(seed ^ (0x4F534333u + static_cast<uint32_t>(snd))), [&](int k, float v) {
							son.nat[snd][k] = natOffset(f, k, v);
							if (f == F_MACROB && k == 0 && v == static_cast<float>(moteurs::braids::BUZZ))  // its two trains 40 cents apart at most: heard on the note
								knob[soundId(snd, S_TONE2)] *= 0.4f;
						});
				}
			if (oscilloDrawn >= 0 && drawLaw >= kDrawLaw7)  // (lot 2412 moteurs 3) the models added since
				for (int snd = 0; snd < 2; snd++) {
					const int f = familyOf(snd);
					if (f >= F_MACRO && f != F_BOARD)
						genoscillos::natives7(oscilloDrawn, isLeadStyle(gen.style), hash32(seed ^ (0x4F534337u + static_cast<uint32_t>(snd))), [&](int k, float v) {
							son.nat[snd][k] = natOffset(f, k, v);
							if (f == F_MACROB && k == 0 && v == static_cast<float>(moteurs::braids::BELL))  // near the bell in tune
								knob[soundId(snd, S_TONE2)] *= 0.15f;
						});
				}
		}
		if (boardDrawn >= 0)  // (1.3)
			for (int snd = 0; snd < 2; snd++)
				if (familyOf(snd) == F_BOARD)
					son.nat[snd][0] = natOffset(F_BOARD, 0, static_cast<float>(boardDrawn));
		if (puceDrawn >= 0)  // (2026-12-25, moteurs 5)
			for (int snd = 0; snd < 2; snd++) {
				const int f = familyOf(snd);
				if (f == kPuceFamily[puceDrawn])
					genpuces::settings(puceDrawn, isLeadStyle(gen.style), hash32(seed ^ (0x50554333u + static_cast<uint32_t>(snd))),
					                   [&](int t, float v) { knob[soundId(snd, t == 1 ? S_TONE1 : S_TONE2)] = v; },
					                   [&](int k, float v) { son.nat[snd][k] = natOffset(f, k, v); });
			}
		if (vintageDrawn >= 0)  // (2026-12-25, moteurs 4)
			for (int snd = 0; snd < 2; snd++) {
				const int f = familyOf(snd);
				if (f == F_TRAVELER || f == F_CS30)
					genvintage::settings(f == F_TRAVELER ? genvintage::V_TRAVELER : genvintage::V_CS30, isLeadStyle(gen.style), hash32(seed ^ (0x56494E33u + static_cast<uint32_t>(snd))),
					                     [&](int t, float v) { knob[soundId(snd, t == 1 ? S_TONE1 : S_TONE2)] = v; },
					                     [&](int k, float v) { son.nat[snd][k] = natOffset(f, k, v); });
			}
		if (basseDrawn >= 0)  // (lot 2412 basses) what the common law leaves to the hand
			for (int snd = 0; snd < 2; snd++) {
				const int f = familyOf(snd);
				if (f == familyOf(0))
					genbasses::natives(basseDrawn, isLeadStyle(gen.style), hash32(seed ^ (0x42415333u + static_cast<uint32_t>(snd))),
					                   [&](int k, float v) { son.nat[snd][k] = natOffset(f, k, v); });
			}
		for (int snd = 0; snd < 2; snd++) {  // (lot 0412 rares2) XPANDER: a matrix that plays (its own dice); the others none
			std::memset(son.xpm[snd], 0, sizeof(son.xpm[snd]));
			if (familyOf(snd) == F_XPANDER) {
				float c[racine::xpm::kCodes];
				racine::xpm::gen(c, hash32(seed ^ (0x58504D00u + static_cast<uint32_t>(snd))), racine::xpm::CH_LEAD, genMatrixDepth(gen.style));
				son.xpmSet(snd, c);
			}
		}
		for (int snd = 0; snd < 2; snd++) {  // (lot1512 ondebasse) ONDE: a bass of its flavour, its mix on the NATIVE settings; the others none
			std::memset(son.ond[snd], 0, sizeof(son.ond[snd]));
			if (familyOf(snd) == F_ONDE) {
				float lev[onde::bass::L_COUNT];
				onde::bass::gen(son.ond[snd], lev, hash32(seed ^ (0x4F4E0000u + static_cast<uint32_t>(snd))), ondeFlavour >= 0 ? ondeFlavour : onde::bass::FL_REESE);
				for (int k = 0; k < onde::bass::L_COUNT; k++)
					son.nat[snd][k] = natOffset(F_ONDE, k, lev[k]);
			}
			son.ond[snd][onde::P_SHAPES] = onde::bass::offsetOf(onde::P_SHAPES, 1.f);  // (lot2012 basses) a new sound: the pure shapes
		}
		genFilterDraw(seed);  // (corrfiltres, M1) before F.FM, which only the 303 and the LADDER hear
		for (int snd = 0; snd < 2; snd++) {  // (lot 0812F gensons) RATIO, F.FM, P.ENV dosed by the style's genre (GenFmx.hpp, dice of their own)
			racine::genfmx::draw(racine::genfmx::doseClassOfStyle(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]), ffmHeard(snd), kFmSelf,
			                     hash32(seed ^ (0x464D5844u + static_cast<uint32_t>(snd))), son.fm[snd], son.fmx[snd]);
			// X-MOD uses its own seed for this sound.
			racine::xmod::genDraw(racine::genfmx::doseClassOfStyle(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]), xmodFamily(familyOf(snd)),
			              hash32(seed ^ (0x584D4400u + static_cast<uint32_t>(snd))), son.fmx[snd][FX_XMODE], son.fmx[snd][FX_XAMT], son.fmx[snd][FX_XRATIO]);
			// (lot 0812G enquetes) SPORE plays two octaves over RACINE: the same F.FM threw
			// its filter's sidebands over 4 kHz (MENTAL: 17 % of the energy there, 31 % on
			// some draws, against 5 % in HARDTEK / HARDCORE; tools/lot0812g_enquetes_spectra.cpp).
			// Half the travel here; the other dice as before.
			son.fmx[snd][FX_FFM] *= kGenFfmScale;
		}
		{  // (corr rythme, C13, G12) FOLD in the dark, neuro, techno and hard styles, FREE, a NEURO body (dice of their own)
			SoundDice fd(hash32(seed ^ 0x464F4C44u));
			const bool style = genFoldStyle(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]);
			for (int snd = 0; snd < 2; snd++)
				if (style || familyOf(snd) == F_NEURO)
					genFoldDraw(son.fmx[snd], [&fd] { return fd.next(); });
		}
		soundMutate(hash32(seed ^ 0xC0FFEEu), knob[M_MUTATE]);
		genSoundCheck();  // (lot 24)
		for (int snd = 0; snd < 2; snd++)  // (r2) each sound drawn at the loudness of the others (GenSound.hpp)
			genLevelSet(knob, snd, son.nat[snd], genLevelOffsetDb(gen.style));  // (v10) the style's place
		son.trimDb = 0.f;  // (v10) a new sound: none of the trim of the one before
		// (fix2) Then matched as it plays; (v10) to kGenLandLufs at most (at a Volume
		// of 80 %, its own with another): in a set SPORE played 3 to 8 LU over
		// CANOPEE, SOURCE and ROSEE, and a GEN matched to the loud one before stayed
		// so. With nothing heard before (the first GEN) it lands there too.
		const float land = kGenLandLufs + 20.f * std::log10(std::max(knob[M_VOLUME], 0.05f) / 0.8f);
		genMatch.start(knob, son.trimDb, land);
		if (landed && genMatch.on)
			genMatch.m.target = land;
		declickAsk = true;  // (r1, S1) no jump at the switch
	}
	/// (r1, S2) A factory sound loaded: its LAYER, and SUB+ of A and B at their
	/// defaults (the SUB of before), instead of what the last sound left.
	/// (lot2012 basses) A sound made from nothing (a new machine, GEN): ONDE on its
	/// pure shapes (P_SHAPES 1). Offset 0 stays ANALOG's old frames: a sound of before
	/// (saved, factory) reads the same.
	static void ondeFresh(Son& s) {
		for (int k = 0; k < 2; k++)
			s.ond[k][onde::P_SHAPES] = onde::bass::offsetOf(onde::P_SHAPES, 1.f);
	}
	/// (lot 24) VEL>VOL of a fresh sound of family `f`: 45 % (a lead), nothing on the 303s (their accent is
	/// their force). A new machine, FAM INIT, INIT, GEN and a factory sound start there; a machine saved
	/// before (its drawLaw) keeps what it has.
	static float velFreshOf(int f) { return f == F_ACID || f == F_DEVIL || f == F_BOARD ? 0.f : core::velvol::kFreshLead; }
	void velFresh(int snd) {
		if (drawLaw >= kDrawLawPro)
			son.fmx[snd & 1][FX_VVOL] = velFreshOf(familyOf(snd & 1));
	}
	void soundExtrasOf(int i) {
		const Factory& f = factory();
		son.layer = i >= 0 && i < f.count ? static_cast<float>(f.p[i].layer) : 0.f;
		son.trimDb = 0.f;  // (v10)
		son.bassReg = 0.f;  // (lot 0812B basse) a lead's register
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < SX_COUNT; k++)
				son.sub[s][k] = kSubXDef[k];
		for (int s = 0; s < 2; s++) {  // (fm_wt) and no FM, the factory's tables: the sound as its maker heard it
			std::memcpy(son.fm[s], kFmDef, sizeof(son.fm[s]));
			std::memcpy(son.fmx[s], kFmxDef, sizeof(son.fmx[s]));  // (lot 0812D modfm) RATIO .. FAST too
			velFresh(s);  // (lot 24)
			son.table[s] = 0.f;
		}
		for (int s = 0; s < 2; s++)  // (r2) and the NATIVE settings at the family's own
			for (int k = 0; k < kNatMax; k++)
				son.nat[s][k] = 0.f;
		std::memset(son.xpm, 0, sizeof(son.xpm));  // (lot 0412 rares2) and no matrix
		std::memset(son.ond, 0, sizeof(son.ond));  // (lot1512 ondebasse) and ONDE at its init
		std::memset(son.lfo, 0, sizeof(son.lfo));  // (relecture) no LFO+ nor TYPE of DRIVE left from the sound of before
		son.drvType[0] = son.drvType[1] = 0.f;
		natForget();
	}
	// (r1, S1) The declick of a sound replaced at once (process()).
	bool declickAsk = false;
	int declickLeft = 0;
	float declickFrom[6] = {}, declickLast[6] = {};
	int declickLen() const { return std::max(1, static_cast<int>(sr * 0.012f)); }
	// (r2) The FAMILY knobs and the LAYER played at the last sample (-1 = not yet).
	int famSeen[2] = {-1, -1};
	int layerSeen = -1;

	/// Allocates (the echo of the engine): from the module's constructor and
	/// onSampleRateChange only.
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		engine.setSampleRate(rate);
		engine.ondeMod = &mod;  // (lot1512 ondebasse) the sources of the common piece for ONDE's links
		ins.setSampleRate(rate);
		guard.setSampleRate(rate);
	}

	// --- helpers ------------------------------------------------------------------
	int base() const { return edit * kSoundParams; }
	/// The id of control `local` (0..37) of the sound edited.
	int edited(int local) const { return soundId(edit, local); }
	/// (v2-spore) The param encoder `i` of the first page turns (kEncoderParam).
	int mainParam(int i) const {
		int k = kEncoderParam[i < 0 ? 0 : (i >= push::kEncoders ? push::kEncoders - 1 : i)];
		return k >= kMachineEnc ? k - kMachineEnc : edited(k);
	}
	int familyOf(int sound) const { return position(knob, soundId(sound, S_FAMILY)); }
	push::PushColor hueOf(int sound) const { return sound ? kHueB : kHueA; }
	const float* soundOf(int s) const { return knob + s * kSoundParams; }
	/// DUO on the pattern edited and Out (B) edited: STEP edits B's line.
	/// (corrjeu, M11) The pad FAM INIT: the sound edited as its family starts.
	void famInit() {
		keepPanel(edit ? "sound B to its family" : "sound A to its family");
		openSound(familyOf(edit), knob + base());
		natFresh(edit & 1);
		guide.say("%c: %.6s from start (Undo)", edit ? 'B' : 'A', kFamilyShort[familyOf(edit)]);
	}
	bool editingB() const { return edit == 1 && selected >= 0 && selected < kUserPatterns && bank[selected].dual; }
	Pattern& editing() { return editingB() ? bankB[selected] : bank[selected]; }
	/// (lot 1212, longueurs) The pages of 32 on the pads: the 64 steps of before,
	/// more as the pattern edited grows past them (up to 128: four pages).
	int stepPages() const {
		const int l = editing().length;
		return core::pagesOf(l > kSavedSteps ? l : kSavedSteps);
	}
	const Pattern& editing() const { return editingB() ? bankB[selected] : bank[selected]; }
	/// DUO plays: the pattern that plays has a line for B.
	bool duoNow() const { return player.playing >= 0 && player.playing < kUserPatterns && bank[player.playing].dual; }

	// --- FREEZE: what the loop holds (core/MachineFreeze.hpp; lot0212) -----------------
	/// The line of `bank` at `at` (the line slot included, as the player reads it).
	static const Pattern& freezeLine(const Pattern* bank, int at) { return bank[at < 0 ? 0 : (at > kUserPatterns ? kUserPatterns : at)]; }
	/// (lot0212) The passes a line's A:B conditions need (1:4 = 4), their
	/// common multiple; none: 1. A note's only (a rest or a tie plays nothing).
	static int freezePasses(const Pattern& p) {
		int len = clampi(p.length, 1, kSteps), passes = 1;
		for (int i = 0; i < len; i++) {
			const Step& st = p.step[i];
			if (st.kind != ST_NOTE)
				continue;
			int b = st.cond >= C_1_2 && st.cond <= C_2_2 ? 2 : st.cond >= C_1_3 && st.cond <= C_3_3 ? 3 : st.cond >= C_1_4 && st.cond <= C_4_4 ? 4 : 1;
			passes = static_cast<int>(core::freezeLcm(passes, b, 64));
		}
		return passes;
	}
	/// The line that plays (and B's in DUO: their common multiple), at RATE
	/// `rate`, over the passes of its A:B conditions (lot0212), in ticks of Core.
	int64_t freezeLoopTicks(int rate) const {
		int r = core::clampRate(rate);
		const int64_t M = 12;  // 1/12 of a tick: every RATE lands on it
		auto cycle = [&](const Pattern& p) {
			int64_t len = std::max(1, std::min(static_cast<int>(p.length), kSteps));
			return len * freezePasses(p) * machine::kTicksPerStep * core::kRateDen[r] * M / core::kRateNum[r];
		};
		const int64_t cap = static_cast<int64_t>(core::kFreezeMeasureBars) * core::meter::ticksPerBar() * M;  // (lot2012 mesure2b) bars of the meter
		int64_t loop = cycle(freezeLine(bank, player.playing));
		if (duoNow())
			loop = core::freezeLcm(loop, cycle(freezeLine(bankB, playerB.playing)), cap);
		return (loop + M - 1) / M;
	}
	/// (lot0212) The LFOs of A and B the loop must hold: each one heard (its
	/// Depth, its LFO+ DEPTH 2, a lock of either on the line that plays, a route
	/// of MOD that keeps it running) and not started again by the notes
	/// (RETRIG: it follows the line). SYNC: its cycle at RATE (the locked
	/// Rates and Syncs of the line too); free: in Hz. And the CRY on CRY RATE.
	void freezeMods(core::FreezeMods& m, int rate) const {
		int r = core::clampRate(rate);
		const Pattern* lines[2] = {&freezeLine(bank, player.playing), duoNow() ? &freezeLine(bankB, playerB.playing) : nullptr};
		for (int s = 0; s < 2; s++) {
			const int depthId = soundId(s, S_LFODEPTH), rateId = soundId(s, S_LFORATE), syncId = soundId(s, S_LFOSYNC);
			const int plusDepth = xLockId(kXLfo + s * LP_COUNT + LP_DEPTH2), plusDest = xLockId(kXLfo + s * LP_COUNT + LP_DEST2);
			bool heard = knob[depthId] > 0.f || (son.lfo[s][LP_DEST2] >= 0.5f && son.lfo[s][LP_DEPTH2] != 0.f) || engine.lfo[s].wanted;
			float rates[1 + 2 * kSteps];
			bool syncs[2] = {knob[syncId] >= 0.5f, false};
			int nr = 0, ns = 1;
			rates[nr++] = knob[rateId];
			for (const Pattern* p : lines) {
				if (!p)
					continue;
				for (int i = 0; i < clampi(p->length, 1, kSteps); i++)
					for (const Lock& l : p->step[i].lock) {
						if (l.param == depthId)
							heard = heard || lockValue(l, knob[depthId]) > 0.f;
						else if (l.param == plusDepth || l.param == plusDest)
							heard = true;
						else if (l.param == rateId && nr < 1 + 2 * kSteps)
							rates[nr++] = lockValue(l, knob[rateId]);
						else if (l.param == syncId && ns < 2 && (lockValue(l) >= 0.5f) != syncs[0])
							syncs[ns++] = lockValue(l) >= 0.5f;
					}
			}
			if (!heard || knob[soundId(s, S_LFORETRIG)] >= 0.5f)
				continue;
			for (int k = 0; k < ns; k++)
				for (int j = 0; j < nr; j++) {
					if (!syncs[k]) {
						m.hz();
						continue;
					}
					// (lot 0812D modfm) FAST: a quarter as long, in the sub-ticks themselves.
					const bool fast = son.lfoFast(s);
					int64_t ticks = std::lround(kLfoBeats[lfoDivision(rates[j])] * core::kPPQN * (fast ? static_cast<float>(core::FreezeMods::kSub) / kLfoFastDiv : 1.f));
					m.period((fast ? ticks : ticks * core::FreezeMods::kSub) * core::kRateDen[r] / core::kRateNum[r]);
				}
		}
		// SPORE's CRY on CRY RATE (SIREN, FORMANT: a cycle on the clock at RATE).
		for (int s = 0; s < 2; s++) {
			int cry = position(knob, soundId(s, S_CRY));
			if ((cry == CRY_SIREN || cry == CRY_FORMANT) && knob[soundId(s, S_SCREAM)] > 0.f) {
				int64_t ticks = std::lround(kCryRateBeats[clampi(position(knob, M_CRYRATE), 0, kCryRates - 1)] * core::kPPQN);
				m.period(ticks * core::FreezeMods::kSub * core::kRateDen[r] / core::kRateNum[r]);
			}
		}
	}
	/// What GEN remembers as the line it drew: the pattern, + kLaneB for B's.
	int editKey() const { return selected + (editingB() ? kLaneB : 0); }
	/// The player of the line edited, and whether the step it plays is shown.
	const Player& playerEdited() const { return editingB() ? playerB : player; }
	int length() const { return clampi(editing().length, 1, kSteps); }
	int target() const { return heldStep >= 0 ? heldStep : cursor; }
	int transposition() const { return position(knob, M_TRANSP); }
	/// (lot 0812, A10: RACINE's v10) Gate, Transp and RATE as they play: a MOD
	/// jack or a route on them (before: offered as targets, the line read the
	/// knob: nothing moved). The values of the last sample (process()); none
	/// yet: the knobs.
	float seqPlayed[3] = {0.f, 0.f, 0.f};
	bool seqPlayedOn = false;
	float gatePlayed() const { return seqPlayedOn ? clampf(knob[M_GATE] + seqPlayed[0], spec(M_GATE).min, spec(M_GATE).max) : knob[M_GATE]; }
	int transpPlayed() const {
		if (!seqPlayedOn)
			return transposition();
		const Spec& sp = spec(M_TRANSP);
		return clampi(static_cast<int>(std::lround(knob[M_TRANSP] + seqPlayed[1])), static_cast<int>(sp.min), static_cast<int>(sp.max));
	}
	int ratePlayed() const {
		if (!seqPlayedOn)
			return position(knob, M_RATE);
		const Spec& sp = spec(M_RATE);
		return clampi(static_cast<int>(std::lround(knob[M_RATE] + seqPlayed[2])), static_cast<int>(sp.min), static_cast<int>(sp.max));
	}

	static int keysDegree(int row, int col) { return col + 3 * row; }
	float keyPitch(const Context& c, int degree) const { return stepVolts(*c.scale, c.root, degree, keyOctave, 0); }
	/// (clavier) The MIDI note of degree 0 in octave 0 as it is heard, the root not added
	/// (stepVolts; RACINE's register: two octaves down).
	int keysLow() const { return played.bassReg >= 0.5f ? 24 : 48; }

	void say(const char* text) { guide.say("%s", text); }

	// --- undo ---------------------------------------------------------------------
	void capture(State& st) const {
		std::memcpy(st.knob, knob, sizeof(knob));
		for (int p = 0; p <= kUserPatterns; p++) {
			st.bank[p] = bank[p];
			st.bankB[p] = bankB[p];
		}
		std::memcpy(st.sceneKnob, sceneKnob, sizeof(sceneKnob));
		std::memcpy(st.sceneSound, sceneSound, sizeof(sceneSound));
		st.sound = sound;
		st.scene = scene;
		st.selected = selected;
		st.lastUser = lastUser;
		st.mod = mod.a;
		st.live = liveSet.a;
		st.ins = ins.s;
		for (int i = 0; i < kUserPatterns; i++)
			st.sceneIns[i] = sceneIns[i];
		st.gen = gen;
		for (int i = 0; i < kUserPatterns; i++)
			st.sceneGen[i] = sceneGen[i];
		st.genSeed = genSeed;
		st.genTarget = genTarget;
		st.arpNow.from(arpK);  // (lot2012 arp)
		for (int i = 0; i < kUserPatterns; i++) {
			st.sceneArp[i] = sceneArp[i];
			st.handArp[i] = handArp[i];
		}
		st.autoStore = autoStore;
		st.chainScene = chainScene;
		st.arrBare = chainBare();
		st.playing = player.playing;
		for (int l = 0; l < 2; l++)
			for (int p = 0; p <= kUserPatterns; p++) {
				st.anchorLine[l][p] = anchorLine[l][p];
				st.mutMark[l][p] = mutMark[l][p];
			}
		std::memcpy(st.handKnob, handKnob, sizeof(handKnob));
		std::memcpy(st.handSound, handSound, sizeof(handSound));
		for (int i = 0; i < kUserPatterns; i++) {
			st.handIns[i] = handIns[i];
			st.handGen[i] = handGen[i];
		}
		st.polyVoices = polyVoices;
		st.rackNrg = rackNrg;
		st.genKeep = genKeep;
		st.chordFollow = chordFollow;  // (2026-11-05) wave 3: chord follow
		st.chordSrc = chordSrc;
		st.outSafe = outSafe;
		st.genPatch = genPatch;  // (v9 gen browse)
		st.ondeSent = ondeSentNow;  // (lot2012 atelier4)
		st.son = son;
		for (int i = 0; i < kUserPatterns; i++) {
			st.sceneSon[i] = sceneSon[i];
			st.handSon[i] = handSon[i];
		}
	}
	void apply(const State& st) {
		std::memcpy(knob, st.knob, sizeof(knob));
		for (int p = 0; p <= kUserPatterns; p++) {
			bank[p] = st.bank[p];
			bankB[p] = st.bankB[p];
		}
		std::memcpy(sceneKnob, st.sceneKnob, sizeof(sceneKnob));
		std::memcpy(sceneSound, st.sceneSound, sizeof(sceneSound));
		sound = st.sound;
		bool sceneChanged = scene != st.scene;
		scene = st.scene;
		selected = st.selected;
		lastUser = st.lastUser;
		mod.a = st.mod;
		liveSet.a = st.live;
		ins.s = st.ins;
		for (int i = 0; i < kUserPatterns; i++)
			sceneIns[i] = st.sceneIns[i];
		gen = st.gen;
		for (int i = 0; i < kUserPatterns; i++)
			sceneGen[i] = st.sceneGen[i];
		genSeed = st.genSeed;
		genTarget = st.genTarget;
		if (polyVoices != st.polyVoices) {  // (corr 2212)
			polyVoices = st.polyVoices;
			polyAllOff();
		}
		arpApply(st.arpNow);  // (lot2012 arp)
		for (int i = 0; i < kUserPatterns; i++) {
			sceneArp[i] = st.sceneArp[i];
			handArp[i] = st.handArp[i];
		}
		autoStore = st.autoStore;
		const bool byScene = chainScene || st.chainScene;
		chainScene = st.chainScene;
		chainWait = -1;
		chainRate = false;
		for (int l = 0; l < 2; l++)
			for (int p = 0; p <= kUserPatterns; p++) {
				anchorLine[l][p] = st.anchorLine[l][p];
				mutMark[l][p] = st.mutMark[l][p];
			}
		std::memcpy(handKnob, st.handKnob, sizeof(handKnob));
		std::memcpy(handSound, st.handSound, sizeof(handSound));
		for (int i = 0; i < kUserPatterns; i++) {
			handIns[i] = st.handIns[i];
			handGen[i] = st.handGen[i];
		}
		rackNrg = st.rackNrg;
		genKeep = st.genKeep;
		chordFollow = st.chordFollow;  // (2026-11-05) wave 3: chord follow
		chordSrc = st.chordSrc;
		outSafe = st.outSafe;
		genPatch = st.genPatch;  // (v9 gen browse)
		ondeSentTo(st.ondeSent);  // (lot2012 atelier4)
		son = st.son;
		for (int i = 0; i < kUserPatterns; i++) {
			sceneSon[i] = st.sceneSon[i];
			handSon[i] = st.handSon[i];
		}
		// A scene recalled and taken back: its pattern goes, the one before plays.
		// (2312 chaine) CHAIN = SCENE: the pattern of then, not the one edited (the chain may have
		// been elsewhere: the notes of one scene played with the sound of another).
		if (sceneChanged && line < 0)
			player.playing = !byScene ? selected : st.playing >= 0 && st.playing < kUserPatterns ? st.playing : scene;
		arrScene = -1;
		if (st.arrBare)
			markArrival();
	}
	/// Before a gesture that changes the machine: one entry of the sixteen.
	void keep(const char* fmt, int n = 0) {
		if (State* st = undo.keep(fmt, n))
			capture(*st);
	}
#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a scene's sound, storeScene()'s --------
	struct AllKept {
		float knob[kParamCount];
		core::InsertState ins;
		Son son;
	};
	struct AllView {
		float (&knob)[kParamCount];
		core::InsertState& ins;
		Son& son;
	};
	AllKept allKept;
	core::AllMark allMark;
	void allTake() {
		std::memcpy(allKept.knob, knob, sizeof(knob));
		allKept.ins = ins.s;
		allKept.son = son;
	}
	AllView allNow() { return {knob, ins.s, son}; }
	int allScene() const { return scene; }
	void allCapture(State& st) const { capture(st); }
	float* allAt(int i) { return i >= 0 && i < kParamCount ? &allKept.knob[i] : nullptr; }
	template <class F>
	void allEach(F f) {
		for (int i = 0; i < kUserPatterns; i++)
			if (sceneSound[i]) {
				AllView v{sceneKnob[i], sceneIns[i], sceneSon[i]};
				f(v);
			}
	}
	/// The line (Transp, Roll, Gate), RATE and the machine's own (A<>B, Master, Mutate, Morph) stay out.
	template <class M>
	static void allVisit(M& m) {
		auto knobs = [](auto& q, int id) {
			const Spec& sp = spec(id);
			q.set([id](auto& s) -> auto& { return s.knob[id]; }, sp.min, sp.max, stepped(id));
		};
		for (int s = 0; s < 2; s++) {
			for (int k = 0; k < kSoundControls; k++)
				if (k != S_FAMILY && k != S_TONE1 && k != S_TONE2)
					knobs(m, soundId(s, k));
			const int fam = clampi(static_cast<int>(std::lround(m.now.knob[soundId(s, S_FAMILY)])), 0, F_COUNT - 1);
			m.family([s](auto& v) -> auto& { return v.knob[soundId(s, S_FAMILY)]; }, [&](auto& q) {
				knobs(q, soundId(s, S_TONE1));
				knobs(q, soundId(s, S_TONE2));
				for (int k = 0; k < kNatMax; k++)
					q.set([s, k](auto& v) -> auto& { return v.son.nat[s][k]; }, -1.f, 1.f, natInfo(fam, k).stepped);
				q.set([s](auto& v) -> auto& { return v.son.table[s]; }, 0.f, kTableSrcs - 1.f, true);
				if (fam == F_XPANDER)
					for (int k = 0; k < racine::xpm::kCodes; k++)
						q.set([s, k](auto& v) -> auto& { return v.son.xpm[s][k]; }, 0.f, 0.f, true);
				if (fam == F_ONDE)
					for (int k = 0; k < onde::P_COUNT; k++) {
						const auto& d = onde::params()[k];
						const float at = onde::bass::bodyDefaults()[k];
						q.set([s, k](auto& v) -> auto& { return v.son.ond[s][k]; }, d.lo - at, d.hi - at, d.stepped);
					}
			});
			for (int k = 0; k < LP_COUNT; k++)
				m.set([s, k](auto& v) -> auto& { return v.son.lfo[s][k]; }, kLfoPlusMin[k], kLfoPlusMax[k], kLfoPlusStepped[k]);
			for (int k = 0; k < SX_COUNT; k++)
				m.set([s, k](auto& v) -> auto& { return v.son.sub[s][k]; }, kSubXMin[k], kSubXMax[k], kSubXStepped[k]);
			for (int k = 0; k < FX_COUNT; k++)
				m.set([s, k](auto& v) -> auto& { return v.son.fmx[s][k]; }, kFmxMin[k], kFmxMax[k], kFmxStepped[k]);
			for (int k = 0; k < FS_COUNT; k++)
				m.set([s, k](auto& v) -> auto& { return v.son.fm[s][k]; }, 0.f, 1.f, k == FS_FROM);
			m.set([s](auto& v) -> auto& { return v.son.drvType[s]; }, 0.f, 0.f, true);
		}
		for (int id : {M_GLUE, M_SCDEPTH, M_SCREL, M_ECHOSEND, M_ECHOTIME, M_ECHOFB, M_PRIORITY, M_LEGATO, M_PRESSTO})
			knobs(m, id);
		m.set([](auto& v) -> auto& { return v.son.sendA; }, 0.f, 1.f);
		m.set([](auto& v) -> auto& { return v.son.sendB; }, 0.f, 1.f);
		m.set([](auto& v) -> auto& { return v.son.sendC; }, 0.f, 1.f);
		m.set([](auto& v) -> auto& { return v.son.sendD; }, 0.f, 1.f);
		m.family([](auto& v) -> auto& { return v.son.glueHand; }, [](auto& q) {
			q.set([](auto& v) -> auto& { return v.son.glue.thresholdDb; }, -40.f, 0.f);
			q.set([](auto& v) -> auto& { return v.son.glue.ratio; }, 1.f, 20.f);
			q.set([](auto& v) -> auto& { return v.son.glue.attackMs; }, 0.1f, 100.f);
			q.set([](auto& v) -> auto& { return v.son.glue.releaseMs; }, 20.f, 1500.f);
			q.set([](auto& v) -> auto& { return v.son.glue.autoRelease; }, 0.f, 1.f, true);
			q.set([](auto& v) -> auto& { return v.son.glue.kneeDb; }, 0.f, 18.f);
			q.set([](auto& v) -> auto& { return v.son.glue.scHpHz; }, 0.f, 300.f);
			q.set([](auto& v) -> auto& { return v.son.glue.makeupDb; }, 0.f, 24.f);
			q.set([](auto& v) -> auto& { return v.son.glue.mix; }, 0.f, 1.f);
		});
		m.set([](auto& v) -> auto& { return v.son.duckSource; }, 0.f, DS_COUNT - 1.f, true);
		m.set([](auto& v) -> auto& { return v.son.duckAttackMs; }, 0.f, 50.f);
		m.set([](auto& v) -> auto& { return v.son.duckHoldMs; }, 0.f, 500.f);
		m.set([](auto& v) -> auto& { return v.son.duckCurve; }, 0.f, 1.f);
		m.set([](auto& v) -> auto& { return v.son.layer; }, 0.f, kLayerModes - 1.f, true);
		m.set([](auto& v) -> auto& { return v.son.subKey; }, 0.f, SK_COUNT - 1.f, true);
		m.set([](auto& v) -> auto& { return v.son.trimDb; }, 0.f, 24.f);
		m.set([](auto& v) -> auto& { return v.son.bassReg; }, 0.f, 1.f);
		core::allInsert(m, [](auto& v) -> auto& { return v.ins; });
	}
#endif
	/// Before a turn of an encoder: one entry for the whole gesture (`id`: the
	/// encoder and what it turns, so that another target is another gesture).
	void keepGesture(int id, const char* what) {
		if (State* st = undo.keepGesture(id, "%s", what))
			capture(*st);
	}
	// The gestures of before, by their old names.
	void keepPattern(int p, const char* fmt, int n = 0) {
		(void) p;
		keep(fmt, n);
	}
	void keepPanel(const char* fmt, int n = 0) { keep(fmt, n); }
	/// (patterns32) `fmt` names the scene with %s: "scene B3 cleared".
	void keepScene(int i, const char* fmt) {
		if (State* st = undo.keep(fmt, session::sceneTag(i)))
			capture(*st);
	}
	/// (corrmod, M18) INIT (Delete held + Browse), as on the machines that had it: the sound
	/// edited to its family (FAM INIT), its level, octave and tune kept, what was added
	/// to it (LFO+, SUB+, NATIVE, FM, the drive's type, ONDE's own settings) and its links gone.
#ifdef PUSHRACK_APP
	void startAgain() {
		pendAct = 0;
		keep("Start again");
		const float volume = knob[M_VOLUME];
		defaults(knob);
		knob[M_VOLUME] = volume;
		son = Son();
		ondeFresh(son);
		for (int s = 0; s < 2; s++) son.fmx[s][FX_VVOL] = velFreshOf(familyOf(s));
		ins.s.clear();
		perfReset();
		glideLeft = 0;
		sound = line = pendingLine = pendingScene = -1;
		selected = lastUser = player.playing = scene;
		player.queued = -1;
		bank[scene].clear();
		bankB[scene].clear();
		seqOn = true;
		nowInto(scene);
		handInto(scene);
	}
#endif
	void soundInit() {
		const int s = edit & 1, b = s * kSoundParams;
		const float level = knob[b + S_LEVEL], oct = knob[b + S_OCTAVE], tune = knob[b + S_TUNE];
		keepPanel(s ? "INIT B" : "INIT A");
		openSound(familyOf(s), knob + b);
		knob[b + S_LEVEL] = level;
		knob[b + S_OCTAVE] = oct;
		knob[b + S_TUNE] = tune;
		for (int l = kSoundParams; l < kSoundControls; l++)  // its LFO, what follows it
			knob[soundId(s, l)] = spec(soundId(s, l)).def;
		const Son bare;
		std::memcpy(son.lfo[s], bare.lfo[s], sizeof(son.lfo[s]));
		std::memcpy(son.sub[s], bare.sub[s], sizeof(son.sub[s]));
		std::memcpy(son.nat[s], bare.nat[s], sizeof(son.nat[s]));
		std::memcpy(son.fm[s], bare.fm[s], sizeof(son.fm[s]));
		std::memcpy(son.fmx[s], bare.fmx[s], sizeof(son.fmx[s]));
		velFresh(s);  // (lot 24)
		std::memcpy(son.xpm[s], bare.xpm[s], sizeof(son.xpm[s]));
		std::memcpy(son.ond[s], bare.ond[s], sizeof(son.ond[s]));
		son.drvType[s] = bare.drvType[s];
		son.table[s] = bare.table[s];
		natFam[s] = -1;
		const int left = mod.initModsOf(jackTable(), [&](const core::ModTarget& m) {
			return (m.ref >= 0 && m.ref < kParamCount && soundOfId(m.ref) == s && m.ref != b + S_LEVEL && m.ref != b + S_OCTAVE && m.ref != b + S_TUNE) ||
			       (m.ref >= ondeRef(s, 0) && m.ref < ondeRef(s, 0) + kOndeTargetMax) ||
			       (m.ref >= kParamCount && !std::strcmp(m.prefix, s ? "B" : "A"));  // (relecture) SUB+, LFO+, NATIVE, FM, FOLD, X-MOD
		});
		char what[24], msg[48];
		std::snprintf(what, sizeof(what), "%c %.8s", s ? 'B' : 'A', kFamilyShort[familyOf(s)]);
		core::ModIn::initText(msg, sizeof(msg), what, left);
		guide.say("%s", msg);
	}
	/// Undo, or with Shift Redo: "UNDO 3/16 : scene 2 recalled".
	void undoPress(bool redo = false) {
		// (r4, live) Undo while a GEN / MUTATE waits for the bar: that one goes, nothing
		// else (it used to take back the gesture before it, then land anyway).
		if (!redo && pendAct) {
			pendAct = 0;
			say("WAITING CANCELLED");
			return;
		}
		char msg[64];
		capture(scratch);
		bool ok = redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg));
		if (ok) {
			apply(scratch);
			genMatch.on = false;  // (corrlis) the level of the GEN taken back is not sought on the sound put back
			genMatch.m.stop();
			glideLeft = glideTotal = 0;
			pendingScene = -1;
		}
		say(msg);
	}

	// --- rack transitions (Core's Session, after the merge) ------------------------------
	enum Transition { TR_NONE, TR_BUILD, TR_CUT, TR_BREAKDOWN, TR_FADE };
	/// A rack transition in progress. kind: 0 = none, 1 = BUILD, 2 = CUT, 3 =
	/// BREAKDOWN, 4 = FADE; progress 0 -> 1 over the waiting bars, once per tick
	/// of Core; at the landing downbeat progress = 1, then kind = 0. SPORE's
	/// part:
	///   BUILD      the filter of both sounds opens (up to a third of its travel,
	///              more and more towards the end), the resonance rises, the
	///              notes of the sequencer get tighter (their gate down to a
	///              third), SNAP comes in over the last quarter;
	///   CUT        everything as it was, then silence for the last beat before
	///              the downbeat (the bass drops out under the riser);
	///   BREAKDOWN  the SUB goes away (down to a fifth), the body thins and opens
	///              and leaves into the echo;
	///   FADE       the body fades by 40 % and the echo comes up a little; no
	///              gesture of its own (the scene's MORPH does the rest).
	/// Nothing is written into the controls: the change is in what plays, and
	/// with kind 0 the machine is exactly what it was.
	void transition(int kind, float progress) {
		progress = clampf(progress, 0.f, 1.f);
		if (kind != transKind) {
			transPerTick = 0.f;
			transKind = kind < TR_NONE || kind > TR_FADE ? TR_NONE : kind;
		}
		else if (progress > transProgress)
			transPerTick = progress - transProgress;
		transProgress = transKind ? progress : 0.f;
	}
	/// The rack energy from Session: added to the strip's ENERGY, the sum kept in 0..1.
	void rackEnergy(float offset) { rackOffset = clampf(offset, -1.f, 1.f); }
	/// CUT: the last beat before the downbeat is silent (estimated from the pace
	/// of the progress: the ticks left).
	bool cutNow() const {
		if (transKind != TR_CUT || transProgress >= 1.f)
			return false;
		if (transPerTick <= 0.f)
			return false;
		float ticksLeft = (1.f - transProgress) / transPerTick;
		return ticksLeft <= static_cast<float>(core::kPPQN);
	}
	/// What a transition does to the controls that play.
	void transitionMods(float* p) const {
		if (transKind == TR_NONE)
			return;
		float t = transProgress;
		for (int snd = 0; snd < 2; snd++) {
			float* s = p + snd * kSoundParams;
			switch (transKind) {
				case TR_BUILD:
					s[S_CUTOFF] = clampf(s[S_CUTOFF] + 0.33f * t * t, 0.f, 1.f);
					s[S_RESO] = clampf(s[S_RESO] + 0.15f * t, 0.f, 1.f);
					s[S_SNAP] = clampf(s[S_SNAP] + (t > 0.75f ? (t - 0.75f) * 2.f : 0.f), 0.f, 1.f);
					break;
				case TR_BREAKDOWN:
					s[S_SUBLVL] *= 1.f - 0.8f * t;
					s[S_CUTOFF] = clampf(s[S_CUTOFF] + 0.3f * t, 0.f, 1.f);
					s[S_BODYLVL] *= 1.f - 0.35f * t;
					s[S_DRIVE] *= 1.f - 0.6f * t;
					break;
				case TR_FADE: s[S_BODYLVL] *= 1.f - 0.4f * t; break;
				default: break;
			}
		}
		if (transKind == TR_BUILD)
			p[M_GATE] *= 1.f - 0.67f * t;
		if (transKind == TR_BREAKDOWN)
			p[M_ECHOSEND] = clampf(p[M_ECHOSEND] + 0.4f * t, 0.f, 1.f);
		if (transKind == TR_FADE)
			p[M_ECHOSEND] = clampf(p[M_ECHOSEND] + 0.15f * t, 0.f, 1.f);
	}

	// --- the factory patches (Browse) ---------------------------------------------------
	/// Patch `i` onto the panel and its line into the pattern being edited.
	/// (2026-11-05) `withLine` false (Shift + Browse): the patch's two sounds
	/// only, the line written stays ("SOUND PsyRoll: line kept").
	void loadPatch(int i, bool keep = true, bool withLine = true) {
		const Factory& f = factory();
		if (i < 0 || i >= f.count)
			return;
		if (keep)
			keepPanel(withLine ? "patch %d" : "sound of patch %d", i + 1);
		float rate = knob[M_RATE];  // a sound does not change the clock
		// (relecture) nor, without its line, how the line and the keys are played
		static constexpr int kPlayed[] = {M_TRANSP, M_GATE, M_ROLL, M_ROLLFIG, M_PRIORITY, M_LEGATO, M_SCENEMORPH, M_MUTATE, M_PRESSTO};
		float played[sizeof(kPlayed) / sizeof(kPlayed[0])];
		int kp = 0;
		for (int k : kPlayed)
			played[kp++] = knob[k];
		std::memcpy(knob, f.p[i].v, sizeof(knob));
		knob[M_RATE] = rate;
		kp = 0;
		if (!withLine)
			for (int k : kPlayed)
				knob[k] = played[kp++];
		soundExtrasOf(i);  // (r1, S2)
		if (keep)
			declickAsk = true;  // (r1, S1) loaded by the hand while it plays: no jump
		if (!withLine) {
			sound = i;
			if (keep)
				guide.say("SOUND %s: line kept", f.p[i].name);
			return;
		}
		int dest = selected == kLineSlot ? lastUser : selected;
		Pattern line = linePattern(f.p[i].line);
		bool replaced = !bank[dest].empty() && std::memcmp(bank[dest].step, line.step, sizeof(line.step)) != 0;
		line.metaFrom(bank[dest]);  // DUO and the chain stay (B's line too)
		bank[dest] = line;
		selected = dest;
		sound = i;
		if (genTarget == dest)
			genTarget = -1;  // the patch's line: a GEN setting turned no longer re-shapes it
		// The pattern edited is the patch's line now: said, Undo brings it back.
		if (keep && replaced)
			guide.say("PATTERN %s REPLACED: Undo", session::sceneTag(dest));
	}

	// --- the sound edited, and the Device pages ---------------------------------------
	/// In (0) / Out (1): that sound is edited; with Shift the other one is
	/// copied over it first.
	/// (fm_wt) The FM and the choice of the table go with a sound copied over the other.
	void copyFm(int from, int to) {
		std::memcpy(son.fm[to & 1], son.fm[from & 1], sizeof(son.fm[0]));
		std::memcpy(son.fmx[to & 1], son.fmx[from & 1], sizeof(son.fmx[0]));  // (lot 0812D modfm)
		son.table[to & 1] = son.table[from & 1];
		std::memcpy(son.xpm[to & 1], son.xpm[from & 1], sizeof(son.xpm[0]));  // (lot 0412 rares2) the matrix too
		// (relecture) and the rest of the sound: NATIVE, SUB+, LFO+, ONDE, the TYPE of DRIVE
		std::memcpy(son.nat[to & 1], son.nat[from & 1], sizeof(son.nat[0]));
		std::memcpy(son.sub[to & 1], son.sub[from & 1], sizeof(son.sub[0]));
		std::memcpy(son.lfo[to & 1], son.lfo[from & 1], sizeof(son.lfo[0]));
		std::memcpy(son.ond[to & 1], son.ond[from & 1], sizeof(son.ond[0]));
		son.drvType[to & 1] = son.drvType[from & 1];
		natFam[to & 1] = -1;
	}
	/// (app) A and B change places, all that copyFm copies too. The gesture's entry of Undo is kept by the caller.
	void swapSounds() {
		for (int l = 0; l < kSoundControls; l++)
			std::swap(knob[soundId(0, l)], knob[soundId(1, l)]);
		std::swap(son.fm[0], son.fm[1]);
		std::swap(son.fmx[0], son.fmx[1]);
		std::swap(son.table[0], son.table[1]);
		std::swap(son.xpm[0], son.xpm[1]);
		std::swap(son.nat[0], son.nat[1]);
		std::swap(son.sub[0], son.sub[1]);
		std::swap(son.lfo[0], son.lfo[1]);
		std::swap(son.ond[0], son.ond[1]);
		std::swap(son.drvType[0], son.drvType[1]);
		natFam[0] = natFam[1] = -1;
	}
	void editSound(int s, bool copy) {
		if (copy) {
			keepPanel(s ? "A copied over B" : "B copied over A");
			copySound(knob, 1 - s, s);
			copyFm(1 - s, s);
		}
		bool laneWas = editingB();
		edit = s;
		if (editingB() != laneWas) {
			heldStep = -1;  // DUO: the steps under the pads are the other line's now
			dupSource = -1;
		}
		if (copy)
			guide.say("%c COPIED INTO %c (Undo)", s ? 'A' : 'B', s ? 'B' : 'A');
		else if (selected < kUserPatterns && bank[selected].dual)
			guide.say("EDIT %c: %.6s STEP=LINE %c", s ? 'B' : 'A', kFamilyShort[familyOf(s)], s ? 'B' : 'A');
		else
			guide.say("EDIT %c: %s", s ? 'B' : 'A', kFamilyShort[familyOf(s)]);
	}

	// --- DUO and the chain (2026-11-02) ---------------------------------------------------
	/// DUO of the pattern edited on or off: B plays a line of its own. Turned on
	/// with B's line empty, B's line starts as a copy of A's (to change: Out,
	/// then STEP, GEN, MUTATE...); the strip at an end goes to the middle, where
	/// both lines play in full. One entry of Undo.
	void setDual(bool on) {
		int p = selected == kLineSlot ? lastUser : selected;
		Pattern& a = bank[p];
		if ((a.dual != 0) == on)
			return;
		keep(on ? "DUO on" : "DUO off");
		if (selected == kLineSlot)
			selected = p;
		a.dual = on ? 1 : 0;
		if (on && bankB[p].empty()) {
			bankB[p] = a;
			bankB[p].metaFrom(Pattern());
		}
		if (on && (knob[M_MORPH] < 0.05f || knob[M_MORPH] > 0.95f))
			knob[M_MORPH] = 0.5f;
		heldStep = -1;
		if (on)
			guide.say(son.layer >= static_cast<float>(LY_STAGES) ? "DUO %s: STAGES, MID a line" : "DUO %s: A, B a line each", session::sceneTag(p));  // (lot1512 ondebasse) ETAGES DISSOCIABLE
		else
			guide.say("DUO %s off: 1 line, A<>B", session::sceneTag(p));
	}
	// (2026-11-04) The other machines chain their scenes with core::SceneChain,
	// SPORE's rules and limits; SPORE keeps its chain in its patterns.
	static_assert(kChainTimesMax == core::kChainPassesMax, "SPORE's passes are the other machines'");
	/// The chain of the pattern edited: `next` (-1 none, 0..7) after `times` passes.
	void setChain(int next, int times) {
		int p = selected == kLineSlot ? lastUser : selected;
		Pattern& a = bank[p];
		next = next >= 0 && next < kUserPatterns ? next : -1;
		times = clampi(times, 1, kChainTimesMax);
		if (a.chainNext == next && a.chainTimes == times)
			return;
		a.chainNext = static_cast<int8_t>(next);
		a.chainTimes = static_cast<uint8_t>(times);
		if (a.chainNext < 0)
			a.chainAny = false;  // (reanalyse 4)
		chainSay(p);
	}
	/// "CHAIN P1 x3 > P2", "CHAIN P1: none".
	void chainText(int p, char* out, size_t size) const {
		const Pattern& a = bank[clampi(p, 0, kUserPatterns - 1)];
		if (a.chained())
			std::snprintf(out, size, "CHAIN %s x%d %s %s", session::sceneTag(p), a.chainTimes, a.chainAny ? "?>" : ">", session::sceneTag(a.chainNext));  // (lot 0812C, gestes, E8) "?" seen
		else
			std::snprintf(out, size, "CHAIN %s: none", session::sceneTag(p));
	}
	void chainSay(int p) {
		char t[40];
		chainText(p, t, sizeof(t));
		say(t);
	}
	/// A scene held + another scene: the first one's pattern chains to the
	/// second (after its passes); the same pair again = the chain off.
	void chainScenes(int from, int to, bool any = false) {
		from = clampi(from, 0, kUserPatterns - 1);
		to = clampi(to, 0, kUserPatterns - 1);
		Pattern& a = bank[from];
		keep("chain of pattern %d", from + 1);
		// (reanalyse 4, manques) `any` (Shift): the chain "?", at random in the pool.
		if (a.chainNext == to && a.chainAny == any)
			a.chainNext = -1;
		else
			a.chainNext = static_cast<int8_t>(to);
		a.chainAny = any && a.chainNext >= 0;
		chainSay(from);
		if (a.chainAny)
			guide.say("%s ? > %s (at random)", session::sceneTag(from), session::sceneTag(to));
	}
	/// Core's Device button (Instrument::ownDevicePage): 0 = the views, a flat
	/// page of kTabs, or Instrument's asks: 0xFF Device (the next sub-page of
	/// the tab shown, or the tab shown last), 0xFE Shift + Device, 0xFD Add
	/// Effect (the FX tab).
	/// (2026-11-13, ultime v2_a) Add Effect on FX 5/5 SEND/DUCK: the insert of the
	/// channel of Push Core SPORE is heard on (Instrument::askChannelInsert, the
	/// module asks); Core's display says where and how to close (Volume). True:
	/// that, no page here. Anywhere else Add Effect stays SPORE's insert.
	bool coreInsertWanted(int q) {
		if (q != 0xFD || devPage != DP_SENDDUCK)
			return false;
		say("CORE INSERT  Volume = close");
		return true;
	}
	/// (v6) SUB and SUB+ while neither sound has a SUB (Sub Lvl 0 on A and B).
	bool subHidden(int q) const {
		return (q == DP_SUB || q == DP_SUBPLUS) && knob[soundId(0, S_SUBLVL)] <= 0.f && knob[soundId(1, S_SUBLVL)] <= 0.f;
	}
	void devicePage(int q) {
		liveDevice(q);
		// (lot1512 ondebasse) On SOURCE 8/8 with the family ONDE, Device and Shift +
		// Device go through its pages (OSC 1 .. MATRIX), then on to the next page.
		if ((q == 0xFF || q == 0xFE) && devPage == DP_MATRIX && ondeShown()) {
			const int to = ondeSub + (q == 0xFE ? -1 : 1);
			if (to >= 0 && to < kOndeSubs) {
				ondeSub = to;
				guide.say("ONDE %s", onde::kPageNames[kOndeSub[ondeSub]]);
				return;
			}
			ondeSub = to < 0 ? 0 : kOndeSubs - 1;
		}
		if (q == 0xFF || q == 0xFE) {
			const bool back = q == 0xFE;
			q = nav.next(kTabs, back);
			// (v6, final reanalysis) a lead with no SUB: Device walks past SUB and
			// SUB+ (16 settings of a bass); its tab button and the pages count still
			// reach them, and they come back as soon as a Sub Lvl is up.
			for (int guard = 0; guard < 6 && (subHidden(q) || pageDeaf(q)); guard++) {
				nav.show(kTabs, q);
				q = nav.next(kTabs, back);
			}
		}
		else if (q == 0xFD)  // Add Effect: INSERT when an effect is chosen, else FX
			q = core::insertAddEffect(ins, kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]), DP_INSERT);
		q = clampi(q, 0, kDevPages);
		if (q == devPage)
			return;
		int before = view();
		nav.show(kTabs, q);
		devPage = q;
		if (q == DP_TABLE)  // (fm_wt) the folder read again
			tables.asks.push({neurotable::AK_SCAN, 0, 0});
		if (view() != before) {
			releaseKeys();
			trackLetGo();
			heldStep = -1;
		}
	}
	/// A button of the row above the pads while a page is up: that tab.
	void tabPress(int tab) {
		if (nav.press(kTabs, tab))
			devicePage(nav.shown);
	}
	/// What encoder `i` turns as the Push stands: a param id, or -1 when it
	/// writes a lock, a step's setting, a note or a setting that is no param
	/// (automation follows this).
	/// (r1) THE LANES OF WHAT IS NO PARAM (Record, the automation): the X
	/// settings (SEND A / B, LFO+, SUB+ of A and B: lane = their index) and
	/// LAYER, SUB KEY (kXCount, kXCount + 1), when encoder `i` turns one now;
	/// -1 = none (a param, a lock, a note). The module gives them ids after its
	/// params (Spore.cpp, kAutoX + lane).
	static constexpr int kAutoLanesOnde = kXCount + kYXm;  // (lot1512 ondebasse) then ONDE's of A and of B
	static constexpr int kAutoLanesXm = kAutoLanesOnde + 2 * kOndeTargetMax;  // (lot2012 basses) then X-MOD's of A and of B
	static constexpr int kAutoLanes = kAutoLanesXm + 2 * kXmSlots + 2;  // (lot 24) and VEL>VOL's
	/// (lot2012 basses) The lane of Y setting `y`: X-MOD's after ONDE's, the others as before.
	static constexpr int yLane(int y) { return y >= kYOw ? -1 : y >= kYXm ? kAutoLanesXm + (y - kYXm) : kXCount + y; }
	/// The Y setting of an X-MOD lane, -1 = none.
	static constexpr int xmLaneY(int lane) { return lane >= kAutoLanesXm && lane < kAutoLanes ? kYXm + (lane - kAutoLanesXm) : -1; }
	static_assert(kAutoLanesOnde == kXCount + kYOw - 2 * kXmSlots - 2, "the lanes of before keep their numbers");
	//  // (r2) then the natives of A and B, (fm_wt) then the FM
	int encoderAutoLane(int i) const {
		if (i < 0 || i >= push::kEncoders || (view() == MODE_STEP && heldStep >= 0))
			return -1;
		if (paged()) {
			if (devPage == DP_LFOPLUS)
				return i < LP_COUNT ? xIndex(lfoPlusRef(edit, i)) : i == kLfoFastEnc ? kXCount + yFmx(edit, FX_FAST) : -1;
			if (devPage == DP_AMPPITCH) {  // (lot 7)
				const int r = ampPitchRef(edit, i);
				return r < 0 ? -1 : yIndex(r) >= 0 ? yLane(yIndex(r)) : xIndex(r);
			}
			if (devPage == DP_AMPMOD && !ondeShown())
				return ampNat(i) >= 0 ? kXCount + yNat(edit, ampNat(i)) : -1;
			if (devPage == DP_SUBPLUS)
				return i < SX_COUNT ? xIndex(subXRef(edit, i)) : -1;
			if (devPage == DP_FM)
				return i > FS_FROM && i < FS_COUNT ? kXCount + yFm(edit, i) : i >= kFmxEnc0 && i < kFmxEnc0 + FX_FAST ? kXCount + yFmx(edit, i - kFmxEnc0) : -1;
			if (devPage == DP_FOLD)  // (corr rythme, C13)
				return i < kFoldSlots ? kXCount + yFmx(edit, FX_FOLD + i) : -1;
			if (devPage == DP_AMPFILT && i == kVelVolEnc)  // (lot 24)
				return yLane(yFmx(edit, FX_VVOL));
			if (devPage == DP_XMOD)  // (lot2012 basses)
				return i < kXmSlots ? yLane(yFmx(edit, FX_XMODE + i)) : -1;
			if (ondeShown()) {  // (lot1512 ondebasse) ONDE's settings its links reach
				const int j = ondeTargetOf(ondeParamAt(i));
				return j >= 0 && onde::bass::levelOf(ondeParamAt(i)) < 0 ? kAutoLanesOnde + edit * kOndeTargetMax + j : -1;
			}
			if (devPage == DP_LAYER)
				return i == kLayerEnc ? kXCount : i == kSubKeyEnc ? kXCount + 1 : i < natCount(familyOf(edit)) ? kXCount + yNat(edit, i) : -1;
			int sn = sonSlotOf(devPage, i, dynShow);
			return sn == SN_SENDA || sn == SN_SENDB ? xIndex(kSonRef + sn) : -1;
		}
		if (view() == MODE_STEP)
			return -1;
		int id = liveParam(i);
		return yIndex(id) >= 0 ? yLane(yIndex(id)) : xIndex(id);
	}
	/// A lane's value 0..1 (as set by the hand), and written back (no Undo: the
	/// automation plays it).
	/// (lot1512 ondebasse) An ONDE lane: its sound, its param (-1: none).
	int ondeLaneParam(int lane, int& snd) const {
		const int j = lane - kAutoLanesOnde;
		snd = j >= kOndeTargetMax ? 1 : 0;
		const int k = j - snd * kOndeTargetMax;
		return j >= 0 && j < 2 * kOndeTargetMax && k < ondeTargets().n ? ondeTargets().p[k] : -1;
	}
	float autoLaneRead(int lane) const {
		if (const int y = xmLaneY(lane); y >= 0) {  // (lot2012 basses) X-MOD, over its range
			const int k = yFmxSlot(y);
			return clampf((yValue(son, y) - kFmxMin[k]) / (kFmxMax[k] - kFmxMin[k]), 0.f, 1.f);
		}
		if (lane >= kAutoLanesOnde) {  // (lot1512 ondebasse)
			int snd = 0;
			const int p = ondeLaneParam(lane, snd);
			if (p < 0)
				return 0.f;
			const onde::ParamDef& d = onde::params()[p];
			return d.hi > d.lo ? clampf((onde::bass::valueOf(son.ond[snd], p) - d.lo) / (d.hi - d.lo), 0.f, 1.f) : 0.f;
		}
		if (lane >= 0 && lane < kXCount) {
			XInfo x = xInfo(lane);
			return x.hi > x.lo ? clampf((xValue(son, lane) - x.lo) / (x.hi - x.lo), 0.f, 1.f) : 0.f;
		}
		if (lane == kXCount)
			return son.layer / static_cast<float>(LY_COUNT - 1);
		if (lane == kXCount + 1)
			return son.subKey / static_cast<float>(SK_COUNT - 1);
		if (yIsFm(lane - kXCount))
			return yFmSlot(lane - kXCount) == FS_FROM ? 0.f : yValue(son, lane - kXCount);
		if (yIsFmx(lane - kXCount)) {  // (lot 0812D modfm) over its range
			const int k = yFmxSlot(lane - kXCount);
			return clampf((yValue(son, lane - kXCount) - kFmxMin[k]) / (kFmxMax[k] - kFmxMin[k]), 0.f, 1.f);
		}
		if (lane >= kXCount + 2 && lane < kXCount + kYFm)  // (r2) a native: its offset -1..1 as 0..1
			return 0.5f * (yValue(son, lane - kXCount) + 1.f);
		return 0.f;
	}
	void autoLaneWrite(int lane, float v) {
		v = clampf(std::isfinite(v) ? v : 0.f, 0.f, 1.f);
		if (const int y = xmLaneY(lane); y >= 0) {  // (lot2012 basses)
			const int k = yFmxSlot(y);
			yPlay(son, y, kFmxMin[k] + v * (kFmxMax[k] - kFmxMin[k]));
			return;
		}
		if (lane >= kAutoLanesOnde) {  // (lot1512 ondebasse)
			int snd = 0;
			const int p = ondeLaneParam(lane, snd);
			if (p >= 0) {
				const onde::ParamDef& d = onde::params()[p];
				son.ond[snd][p] = onde::bass::offsetOf(p, d.lo + v * (d.hi - d.lo));
			}
			return;
		}
		if (lane >= 0 && lane < kXCount) {
			XInfo x = xInfo(lane);
			xPlay(son, lane, x.lo + v * (x.hi - x.lo));
		}
		else if (lane == kXCount)
			son.layer = static_cast<float>(clampi(static_cast<int>(std::lround(v * (LY_COUNT - 1))), 0, LY_COUNT - 1));
		else if (lane == kXCount + 1)
			son.subKey = static_cast<float>(clampi(static_cast<int>(std::lround(v * (SK_COUNT - 1))), 0, SK_COUNT - 1));
		else if (yIsFm(lane - kXCount)) {
			if (yFmSlot(lane - kXCount) != FS_FROM)
				yPlay(son, lane - kXCount, v);
		}
		else if (yIsFmx(lane - kXCount)) {  // (lot 0812D modfm)
			const int k = yFmxSlot(lane - kXCount);
			yPlay(son, lane - kXCount, kFmxMin[k] + v * (kFmxMax[k] - kFmxMin[k]));
		}
		else if (lane >= kXCount + 2 && lane < kXCount + kYFm)
			yPlay(son, lane - kXCount, 2.f * v - 1.f);
	}
	float autoLaneDefault(int lane) const {
		if (const int y = xmLaneY(lane); y >= 0) {  // (lot2012 basses)
			const int k = yFmxSlot(y);
			return (kFmxDef[k] - kFmxMin[k]) / (kFmxMax[k] - kFmxMin[k]);
		}
		if (lane >= kAutoLanesOnde && lane < kAutoLanes) {  // (lot1512 ondebasse) the init's value
			int snd = 0;
			const int p = ondeLaneParam(lane, snd);
			if (p < 0)
				return -1.f;
			const onde::ParamDef& d = onde::params()[p];
			return d.hi > d.lo ? clampf((onde::bass::valueOf(nullptr, p) - d.lo) / (d.hi - d.lo), 0.f, 1.f) : 0.f;
		}
		if (lane >= kXSub && lane < kXCount) {
			XInfo x = xInfo(lane);
			int k = (lane - kXSub) % SX_COUNT;
			return x.hi > x.lo ? (kSubXDef[k] - x.lo) / (x.hi - x.lo) : 0.f;
		}
		if (yIsFm(lane - kXCount))
			return kFmDef[yFmSlot(lane - kXCount)];
		if (yIsFmx(lane - kXCount)) {  // (lot 0812D modfm)
			const int k = yFmxSlot(lane - kXCount);
			return (kFmxDef[k] - kFmxMin[k]) / (kFmxMax[k] - kFmxMin[k]);
		}
		if (lane >= kXCount + 2 && lane < kXCount + kYFm)
			return 0.5f;  // (r2) a native at the family's own value
		return lane >= 0 && lane < kAutoLanes ? 0.f : -1.f;
	}
	void autoLaneName(int lane, char* out, size_t size) const {
		if (const int y = xmLaneY(lane); y >= 0) {  // (lot2012 basses)
			std::snprintf(out, size, "%s %s", ySound(y) ? "B" : "A", kFmxNames[yFmxSlot(y)]);
			return;
		}
		if (lane >= kAutoLanesOnde) {  // (lot1512 ondebasse)
			int snd = 0;
			const int p = ondeLaneParam(lane, snd);
			std::snprintf(out, size, "%s ONDE %s", snd ? "B" : "A", p >= 0 ? onde::dests()[onde::destOf(p)].name : "--");
			return;
		}
		if (lane >= 0 && lane < kXCount) {
			XInfo x = xInfo(lane);
			std::snprintf(out, size, "%s%s%s", x.prefix, x.prefix[0] ? " " : "", x.name);
		}
		else if (yIsFm(lane - kXCount))
			std::snprintf(out, size, "%s %s", ySound(lane - kXCount) ? "B" : "A", kFmNames[yFmSlot(lane - kXCount)]);
		else if (yIsTable(lane - kXCount))
			std::snprintf(out, size, "%s TABLE SRC", ySound(lane - kXCount) ? "B" : "A");
		else if (yIsFmx(lane - kXCount))  // (lot 0812D modfm)
			std::snprintf(out, size, "%s %s", ySound(lane - kXCount) ? "B" : "A", kFmxNames[yFmxSlot(lane - kXCount)]);
		else if (lane >= kXCount + 2 && lane < kAutoLanes) {
			int y = lane - kXCount, snd = (y - 2) / kNatMax, k = (y - 2) % kNatMax;
			const NativeInfo& n = natInfo(familyOf(snd), k);
			std::snprintf(out, size, "%s %s", snd ? "B" : "A", n.name[0] ? n.name : "NATIVE");
		}
		else
			std::snprintf(out, size, "%s", lane == kXCount ? "LAYER" : "SUB KEY");
	}
	int encoderParam(int i) const {
		if (i < 0 || i >= push::kEncoders)
			return -1;
		if (paged())
			return view() == MODE_STEP && heldStep >= 0 ? -1 : pageParam(devPage, i, edit);
		if (view() == MODE_STEP)
			return -1;  // the notes of the steps, or the step held
		int id = liveParam(i);
		return id == kDoseRef || id >= kParamCount ? -1 : id;  // the insert's dose, (2026-11-13) an X setting: no param
	}

	// --- (lot0312) THEREMIN: the strip is the pitch hand, the pressure the volume hand ---
	/// The sound whose THEREMIN the hands play (A first); -1: neither is one.
	int thereminSound() const {
		for (int snd = 0; snd < 2; snd++)
			if (position(knob, soundId(snd, S_FAMILY)) == F_THEREMIN)
				return snd;
		return -1;
	}
	/// Its native `k` as set (Natives.hpp: 3 RANGE, 4 SNAP, 5 HAND).
	float thereNat(int snd, int k) const { return natValue(F_THEREMIN, k, son.nat[clampi(snd, 0, 1)][k]); }
	/// The volts the strip adds to the note: 0 at its bottom, RANGE octaves at its top.
	float thereminVolts() const {
		int snd = thereminSound();
		return snd < 0 ? 0.f : clampf(thereStrip, 0.f, 1.f) * thereNat(snd, 3);
	}
	/// SNAP: the pitch (volts, 0 V = C4) drawn to the nearest note of Core's scale,
	/// a quarter of the way a step (CALE: on it; LIBRE: as it is).
	float thereminSnap(float v, const Context& c) const {
		int snd = thereminSound();
		int dose = snd < 0 ? 0 : static_cast<int>(std::lround(thereNat(snd, 4)));
		if (dose <= 0 || !c.scale || c.scale->size <= 0)
			return v;
		float semis = 12.f * v;
		float rel = semis - static_cast<float>(theory::floorMod(c.root, 12));
		float oct = std::floor(rel / 12.f);
		float in = rel - 12.f * oct, best = 0.f, bestD = 1e9f;
		for (int i = 0; i <= c.scale->size; i++) {
			float n = i < c.scale->size ? static_cast<float>(c.scale->semis[i]) : 12.f;
			if (std::fabs(in - n) < bestD) {
				bestD = std::fabs(in - n);
				best = n;
			}
		}
		float target = semis + (best - in);
		return (semis + (target - semis) * (static_cast<float>(std::min(dose, 4)) / 4.f)) / 12.f;
	}
	/// The volume hand: 1 when no pad plays (a line, the latch); else the pressure
	/// (its square root: the Push's pads are stiff) as far as HAND says.
	float thereminHand() const {
		int snd = thereminSound();
		if (snd < 0 || sounding < 0)
			return 1.f;
		float h = clampf(thereNat(snd, 5), 0.f, 1.f);
		return (1.f - h) + h * std::sqrt(clampf(pressure, 0.f, 1.f));
	}

	/// (2026-11-12) THE STRIP CAUGHT, NOT JUMPED TO (soft takeover): a finger put
	/// down away from where A<>B is leaves it there; the dose follows the finger
	/// from the moment the finger reaches it (within 3 %, or passing over it).
	/// The display says where to slide meanwhile ("slide to A70 B30"). Before:
	/// the dose jumped to the finger at the touch.
	static constexpr float kStripCatch = 0.03f;
	bool stripCaught = false;
	float stripLast = -1.f;
	/// (corrjeu) The finger at `v` moves something: BOUNCE stays while A<>B is not caught.
	bool stripTurns(float v) const {
		if (std::fabs(v - 0.5f) <= 1e-4f || std::fabs(v - push::stripValue(8192)) <= 1e-4f)
			return false;
		const float now = knob[M_MORPH];
		return !stripTouched || (v != now && (stripCaught || std::fabs(v - now) <= kStripCatch || (stripLast >= 0.f && (stripLast - now) * (v - now) <= 0.f)));
	}
	void stripFollow(float v) {
		float now = knob[M_MORPH];
		if (!stripCaught) {
			bool crossed = stripLast >= 0.f && (stripLast - now) * (v - now) <= 0.f;
			if (std::fabs(v - now) <= kStripCatch || crossed)
				stripCaught = true;
			stripLast = v;
			if (!stripCaught)
				return;
		}
		knob[M_MORPH] = v;
	}

	// --- events -----------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		soundHold = false;  // (lot2012 scene) the hand: the scene's sound is heard at once
		guide.onEvent(e, c.shift);
		shiftHeldNow = c.shift;
		// (2026-11-04) STEP REC: Delete alone = a rest, Duplicate alone = a tie.
		int tap = recTaps.onEvent(e);
		if (tap >= 0 && stepRecording(c))
			stepRow(tap, c);
		switch (e.type) {
			case T::PadDown:
				if (places.mine(e))
					noteDown(e.row * push::kPadCols + e.col, e.note, e.value, c);  // (clavier)
				else
					padDown(e.row, e.col, e.value, c);
				break;
			case T::PadUp:
				if (places.mine(e))
					keyUp(e.row * push::kPadCols + e.col);
				else
					padUp(e.row, e.col, c);
				break;
			case T::PadPressure:
				// (relecture) the ARP on: any key held (no pad has the voice then)
				if (sounding == e.row * push::kPadCols + e.col || (arpK.on && key[e.row * push::kPadCols + e.col].down))
					pressure = e.value / 127.f;
				// (2026-11-16) +SOUND: the pressure of a gesture's pad is its depth.
				if (view() == MODE_SOUND && e.row == kRowWobble && e.col == wobHeld)
					wobPress = e.value / 127.f;
				if (view() == MODE_SOUND && e.row == kRowGesture && e.col < SG_COUNT && sgHeld[e.col])
					sgPress[e.col] = e.value / 127.f;
				break;
			case T::ChannelPressure:
				if (sounding >= 0 || (arpK.on && anyKeyDown()))
					pressure = e.value / 127.f;
				if (wobHeld >= 0)
					wobPress = e.value / 127.f;
				for (int k = 0; k < SG_COUNT; k++)
					if (sgHeld[k])
						sgPress[k] = e.value / 127.f;
				break;
			case T::Strip:
				// ENERGY, the morph A -> B, follows the finger and stays where it is
				// left: the rest position the strip reports when the finger leaves
				// (pitch bend 8192 on the device, before the touch is let go; 0.5
				// from the virtual Push) is not a gesture. Before 2026-11-02 it
				// was followed, and the morph fell back to the middle at every
				// release. Touched with Shift down: the pitch bend, which springs back.
				if (bendTouch)
					bend = clampf((e.strip - 0.5f) * 2.f, -1.f, 1.f);
				else if (bendLockTouch) {  // (lot2012 bend) the rest position is no gesture either
					if (std::fabs(e.strip - 0.5f) > 1e-4f && std::fabs(e.strip - push::stripValue(8192)) > 1e-4f)
						bendLockStrip(clampf(e.strip, 0.f, 1.f));
				}
				else if (thereTouch && std::fabs(e.strip - 0.5f) > 1e-4f && std::fabs(e.strip - push::stripValue(8192)) > 1e-4f)
					thereStrip = clampf(e.strip, 0.f, 1.f);  // (lot0312) THEREMIN: the pitch hand, at once
				else if (stripTouched && std::fabs(e.strip - 0.5f) > 1e-4f && std::fabs(e.strip - push::stripValue(8192)) > 1e-4f)
					stripFollow(clampf(e.strip, 0.f, 1.f));
				break;
			case T::StripTouch:
				if (e.down) {
					// (lot0312) THEREMIN in A or B: the strip = the pitch, Shift + strip = A<>B.
					const bool th = thereminSound() >= 0;
					thereTouch = th && !c.shift;
					bendTouch = c.shift && !th;
					// (lot2012 bend) A step held, no Shift (THEREMIN keeps its strip): its bend lock (Delete held: off).
					bendLockTouch = !c.shift && !th && view() == MODE_STEP && heldStep >= 0;
					stripTouched = !bendTouch && !thereTouch && !bendLockTouch;
					stripCaught = false;  // (2026-11-12) soft takeover: caught again at each touch
					stripLast = -1.f;
					if (bendLockTouch)
						bendLockDown();
				}
				else {
					stripTouched = bendTouch = thereTouch = bendLockTouch = false;
					bend = 0.f;
				}
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index, c);
				else if (e.index == KL_FILL && fillRow) {  // (2026-11-05) FILL of the row, held
					fillRow = false;
					fillUpdate();
				}
				break;
			case T::SceneButton:
				// (patterns32) Button b = scene b of the rack's page shown; Repeat
				// held: the eight rates of the roll.
				if (e.down && repeatHeld)
					knob[M_ROLL] = static_cast<float>(e.index);
				else if (e.down)
					sceneDown(session::buttonPattern(e.index), c);
				else
					sceneUp(heldOfButton(e.index), c);
				break;
			case T::Encoder: encoder(static_cast<int>(e.encoder), e.delta, c); break;
			case T::EncoderTouch:
				// The hand leaves the encoder: its next turn is another entry of Undo.
				if (!e.down)
					undo.endGesture(-1);
				liveTouch(static_cast<int>(e.encoder), e.down);
				break;
			case T::Button: button(e.button, e.down, c); break;
			default: break;
		}
	}

	void button(push::Button b, bool down, const Context& c) {
		using B = push::Button;
		switch (b) {
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate:
				dupHeld = down;
				dupSource = -1;
				break;
			case B::FixedLength: fixedHeld = down; break;
			case B::New:
				// (2026-11-16) On +SOUND: the dice of the sound only (the line stays).
				if (devPage == DP_SOUND && !deleteHeld && !newHeld) {
					if (down && c.shift)
						soundDiceNew();
					else if (down)
						soundDiceMutate();
					break;
				}
				if (down && fixedHeld && !deleteHeld && !c.shift) {
					freezeDice(c);  // (lot 0812D, verrous, G7) Fixed Length + New = FREEZE
					break;
				}
				if (down && deleteHeld)
					anchorHand();  // Delete + New: back to the anchor (2026-11-03); (v2_a) what waits goes
				else if (down && c.shift) {
					// Shift + New = GEN, on release (a pad of the bottom row first =
					// that style, at once).
					newHeld = genArmed = true;
					newStyles.reset();  // (v1 coherence) row 1 = page 1 (the eight of before); the arrows turn it
					say("GEN: let go=new line  row 1=style");
				}
				else if (down)
					mutateOrWait(MK_ALL, c);  // New = MUTATE, as ever ((2026-11-13) on the bar when the line plays)
				else if (newHeld) {
					newHeld = false;
					if (genArmed) {
						seedAsk = 0;  // (r2) the hand's dice
						targetAsk = -1;  // (lot 0812F, scenes)
						genOrWait(-1, c);
					}
					genArmed = false;
				}
				break;
			case B::Accent:
				// (2026-11-05, charter § live 4) Shift + Accent held = FILL, in
				// every view, while held (a step held in Clip: its accent, as ever).
				if (!down) {
					if (accentFill) {
						accentFill = false;
						setFillHand(false);
					}
					break;
				}
				if (c.shift && !(view() == MODE_STEP && heldStep >= 0)) {
					accentFill = true;
					setFillHand(true);
				}
				else if (view() == MODE_STEP && heldStep >= 0) {
					// A step held: its accent (the charter's grammar).
					keep("accent of step %d", heldStep + 1);
					Step& s = editing().step[heldStep];
					s.accent = !s.accent;
					stepEdited = true;
					guide.say("STEP %d ACCENT: %s", heldStep + 1, s.accent ? "on" : "off");
				}
				else {
					accentLatch = !accentLatch;
					guide.say("ACCENT: %s", accentLatch ? "on" : "off");  // (uifin) said, as ROSEE's and CHANT's
				}
				break;
			case B::Repeat:
				if (!down && !repeatHeld)
					break;
				if (down && !roll)
					rollGate = false;
				repeatHeld = down;
				roll = down || c.shift;
				if (down)
					guide.say(c.running ? "ROLL %s   scenes = its rate" : "ROLL %s: Play starts it", spec(M_ROLL).steps ? rollName() : "");
				else if (roll)
					guide.say("ROLL %.8s stays (Repeat=stop)", rollName());
				break;
			default:
				if (!down)
					break;
				if (b == B::In || b == B::Out)
					editSound(b == B::Out ? 1 : 0, c.shift);
				else if (b == B::Note)
					setMode(MODE_KEYS);
				else if (b == B::Clip || b == B::Track) {
					// The view asked for, without the pages (Device brings them back).
					devicePage(DP_NONE);
					setMode(b == B::Clip ? MODE_STEP : MODE_PATTERNS);
				}
				else if (b == B::Undo)
					undoPress(c.shift);  // Shift + Undo = Redo
				else if (b == B::OctaveDown || b == B::OctaveUp) {
					keyOctave = clampi(keyOctave + (b == B::OctaveUp ? 1 : -1), -kMaxOctave, kMaxOctave);
					guide.say("OCTAVE: %+d", keyOctave);
				}
				else if (b == B::Record && c.shift)
					captureKeys(c);  // (reanalyse 4, manques) Shift + Record = CAPTURE
				else if (b == B::Record) {
					record = !record;
					recKept = false;
					recNoteStep = -1;
					if (record)
						takeArmed = true;  // (2026-11-22) the first key decides: an empty pattern = a take
					const bool tookTake = !record && takeEnd();  // (2026-11-22) a take ended: it says its bars
					// STEP RECORD (the clock stopped, in STEP) says itself on the
					// first line ("STEP REC > st5"): no message over it.
					if (!tookTake && !(record && !c.running && mode == MODE_STEP))
						say(record ? "RECORD: the keys are written" : "RECORD: off");
				}
				else if (b == B::Double)
					doublePattern();
				else if (b == B::Quantize)
					quantizePattern();
				else if ((b == B::Left || b == B::Right) && newHeld) {
					// (v1 coherence) Shift + New held: the page of styles of row 1 (core/StylePages.hpp).
					genArmed = false;
					newStyles.turn(b == B::Right ? 1 : -1, GS_COUNT);
					char m[40];
					newStyles.say(m, sizeof(m), GS_COUNT, [](int s) { return kGenStyleNames[kGenStylePads[s]]; });  // (v6) the order of the pads
					guide.say("%s", m);
				}
				else if ((b == B::Left || b == B::Right) && view() == MODE_PATTERNS) {
					// (2026-11-16) The arrows in Track = the page of the style pads.
					stylePage = clampi(stylePage + (b == B::Right ? 1 : -1), 0, kGenStylePages - 1);
					const int* st = kGenStylePads + 8 * stylePage;
					// (reana3) two names: four of eight characters passed the 34 of the line
					guide.say("STYLE %d/%d: %.8s %.8s..", stylePage + 1, kGenStylePages, kGenStyleNames[st[0]], kGenStyleNames[st[1]]);
				}
				else if ((b == B::Left || b == B::Right) && view() == MODE_STEP) {
					// (2026-11-04) The arrows = PAGE < > (Shift: the first / the last).
					int pages = stepPages(), to = core::arrowPage(b, c.shift, page, pages);
					if (to >= 0) {
						page = to;
						follow = false;
						guide.say("PAGE %d: steps %d-%d", page + 1, core::kStepsPerPage * page + 1, core::kStepsPerPage * page + core::kStepsPerPage);
					}
				}
				break;
		}
	}

	const char* rollName() const {
		static QT_THREAD char buf[8];
		core::deviceStepName(kRollRateSteps, position(knob, M_ROLL), buf, sizeof(buf));
		return buf;
	}

	void cycle(int id) {
		const Spec& s = spec(id);
		int n = static_cast<int>(s.max - s.min) + 1;
		knob[id] = s.min + static_cast<float>((position(knob, id) - static_cast<int>(s.min) + 1) % n);
	}
	void flip(int id) { knob[id] = knob[id] >= 0.5f ? 0.f : 1.f; }

	/// The latch that acts: the arpeggio's while it is on (its page's LATCH), else the keys'.
	bool latchOn() const { return arpK.on ? arpK.latch : latch; }
	void toggleLatch() {
		if (arpK.on) {  // (relecture) the keys go to the arpeggio: its latch, not one that does nothing
			arpK.setLatch(!arpK.latch);
			guide.say("ARP LATCH: %s", arpK.latch ? "on" : "off");
			return;
		}
		latch = !latch;
		guide.say("LATCH: %s", latch ? "on" : "off");  // (uifin)
		if (!latch && kept) {
			kept = false;
			if (!anyKeyDown())
				keysNote.active = false;
		}
		if (!latch && polyVoices) {  // (relecture) VOICES POLY: the notes no finger holds any more
			for (int pad : polyPad)
				if (pad >= 0 && pad < kChordId && !key[pad].down)
					polyLetGo(pad);
			if (sounding >= 0 && !key[sounding].down) {
				keysNote.active = false;
				sounding = -1;
			}
		}
	}
	// --- FILL held (2026-11-05, charter § live 4) ----------------------------------------
	/// FILL is on while Shift + Accent, the row's FILL or the rack FILL is held.
	bool fillHeld() const { return fillHand || fillRow || fillRack; }
	void setFillHand(bool on) {
		fillHand = on;
		fillUpdate();
	}
	/// The rack FILL (Session: Accent held), audio thread.
	void rackFill(bool on) {
		fillRack = on;
		fillUpdate();
	}
	/// FILL on: the FILL conditions are true (pc.fill) and the player reads a
	/// copy of the bank whose pattern that plays has a fill in its last bar
	/// (MUTATE FILL, Mutate.hpp; a new one each time); off: the bank again.
	/// Nothing written, nothing in the Undo. Audio thread, nothing allocated.
	void fillUpdate() {
		bool on = fillHeld();
		if (on == fillSwapped)
			return;
		fillSwapped = on;
		if (!on) {
			player.bank = bank;
			guide.say("FILL: off");
			return;
		}
		for (int p = 0; p <= kUserPatterns; p++)
			fillBank[p] = bank[p];
		int p = clampi(player.playing, 0, kUserPatterns);
		if (!bank[p].empty()) {
			GenSettings g = gen;
			g.style = static_cast<uint8_t>(genTarget == p ? gen.style : guessStyle(bank[p]));
			uint64_t bits;
			int len;
			kickRead(bits, len);  // FORET's kick, else four to the floor
			fillSeed = hash32(fillSeed + 0x9E37u);
			mutateLine(fillBank[p], bank[p], g, fillSeed, 0.8f, MK_FILL, bits, len, nullptr);
		}
		player.bank = fillBank;
		guide.say("FILL: the last bar while held");
	}

	void lowerDown(int i, const Context& c) {
		// A Device page is up, or Clip (2026-11-04, a step held or not): the row
		// is the eight tabs. PAGE went to the arrows, LEN to PAS 1 and Fixed
		// Length + step, a step's settings to the encoders; REST = a tap on a
		// step, TIE = a step held + a step further, OCT = the Octave buttons; in
		// STEP REC Delete alone = a rest, Duplicate alone = a tie.
		(void) c;
		if (paged() || view() == MODE_STEP) {
			tabPress(i);
			guide.flash = core::Guide::Flash::None;  // the tabs say it, unhidden
			return;
		}
		switch (view()) {
			case MODE_KEYS:
				switch (i) {
					// (2026-11-03) PRIO, FIGURE, PRESS left the row: they are in
					// Device (MACHINE 5, PAS 4, MOD 8), the parameters only there.
					// (2026-11-05) The switches of a song are back: FILL (held), DUO,
					// ANCHOR, LEGATO (also MACHINE 6), lit when on.
					case KL_LATCH: toggleLatch(); break;
					case KL_FILL:
						fillRow = true;
						fillUpdate();
						break;
					case KL_ROLL:
						roll = !roll;
						rollGate = false;
						break;
					case KL_SEQ: seqToggle(); break;
					case KL_TRANSP:
						transposeMode = !transposeMode;
						guide.say("TRANSPOSE: %s", transposeMode ? "on (the keys move it)" : "off");  // (uifin)
						break;
					case KL_DUO: {
						int p = selected == kLineSlot ? lastUser : selected;
						setDual(!bank[clampi(p, 0, kUserPatterns - 1)].dual);
						break;
					}
					case KL_ANCHOR: anchorHand(); break;
					case KL_LEGATO:
						keep("LEGATO");
						flip(M_LEGATO);
						say(knob[M_LEGATO] >= 0.5f ? "LEGATO: on (a key over another slides)" : "LEGATO: off");
						break;
					default: break;
				}
				break;
			case MODE_PATTERNS:
				switch (i) {
					case PL_STOP: stopLine(); break;
					case PL_COPY: copyLine(); break;
					case PL_TLATCH:
						transposeLatch = !transposeLatch;
						if (!transposeLatch)
							knob[M_TRANSP] = 0.f;
						guide.say("T-LATCH: %s", transposeLatch ? "on (it stays)" : "off");  // (uifin)
						break;
					case PL_SYNC:
						syncBeat = !syncBeat;
						guide.say("SYNC: on the %s", syncBeat ? "beat" : "bar");  // (uifin)
						break;
					case PL_SEQ: seqToggle(); break;
					default: break;
				}
				break;
			default: break;
		}
	}

	/// The row in STEP with no step held: PAGE <, PAGE >, LEN -, LEN +, REST,
	/// TIE, OCT -, OCT +.
	void stepRow(int i, const Context& c) {
		Pattern& p = editing();
		int pages = stepPages();
		switch (i) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT:
				page = clampi(page + (i == core::ROW_PAGE_NEXT ? 1 : -1), 0, pages - 1);
				follow = false;
				guide.say("PAGE %d: steps %d-%d", page + 1, core::kStepsPerPage * page + 1, core::kStepsPerPage * page + core::kStepsPerPage);
				break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				int n = c.shift ? 16 : 1;
				int len = clampi(length() + (i == core::ROW_LEN_UP ? n : -n), 1, kSteps);
				keep("length of pattern %d", selected + 1);
				p.length = static_cast<uint8_t>(len);
				lengthByHand();
				guide.say("LENGTH: %d = %s", len, core::barsWord(len, rateClock.rate).t);
				break;
			}
			case core::ROW_REST:
			case core::ROW_TIE: {
				Step s;
				s.kind = i == core::ROW_REST ? ST_REST : ST_TIE;
				if (stepRecording(c)) {
					stepRecordWrite(s);
					break;
				}
				// The step of the cursor becomes a rest / a tie.
				int st = clampi(cursor, 0, kSteps - 1);
				keep(i == core::ROW_REST ? "step %d to a rest" : "step %d to a tie", st + 1);
				p.step[st].kind = s.kind;
				guide.say(i == core::ROW_REST ? "STEP %d: rest" : "STEP %d: tie", st + 1);
				break;
			}
			default:
				keyOctave = clampi(keyOctave + (i == core::ROW_OCT_UP ? 1 : -1), -kMaxOctave, kMaxOctave);
				guide.say("OCTAVE: %+d", keyOctave);
				break;
		}
	}
	/// What a step of SPORE is in the common attributes, and back.
	static core::StepLimits stepLimits() {
		core::StepLimits l;
		l.condCount = C_COUNT;
		l.microMax = 12;
		l.ratchMax = 4;
		l.lockSlide = true;   // (lot 0812D, verrous) SLIDE: off / ON / LOCK / ON+LOCK
		l.rollShapes = true;  // Shift + RATCH: the roll's shape
		return l;
	}
	static core::StepAttrs attrsOf(const Step& s) {
		core::StepAttrs a;
		a.note = s.degree;
		a.vel = s.vel;
		a.length = s.gate;
		a.prob = s.prob;
		a.cond = s.cond;
		a.micro = s.micro;
		a.ratch = s.ratchet;
		a.slide = s.slide;
		a.glide = s.glide;  // (lot 0812D, verrous)
		a.roll = s.roll;
		return a;
	}
	static void attrsInto(const core::StepAttrs& a, Step& s) {
		s.vel = static_cast<uint8_t>(clampi(a.vel, 1, 127));
		s.gate = static_cast<uint8_t>(clampi(a.length, 0, 100));
		s.prob = static_cast<uint8_t>(clampi(a.prob, 0, 100));
		s.cond = static_cast<uint8_t>(clampi(a.cond, 0, C_COUNT - 1));
		s.micro = static_cast<int8_t>(clampi(a.micro, -12, 12));
		s.ratchet = static_cast<uint8_t>(clampi(a.ratch, 1, 4));
		s.slide = a.slide ? 1 : 0;
		s.glide = a.glide ? 1 : 0;  // (lot 0812D, verrous)
		s.roll = static_cast<uint8_t>(clampi(a.roll, 0, core::kRollShapes - 1));
	}
	/// The row with a step held: COND <, COND >, PROB <, PROB >, RATCH <,
	/// RATCH >, EARLY, LATE.
	void heldRow(int i) {
		Step& s = editing().step[heldStep];
		core::StepAttrs a = attrsOf(s);
		keep("step %d settings", heldStep + 1);
		if (!core::heldTool(i, a, stepLimits()))
			return;
		attrsInto(a, s);
		stepEdited = true;
		char v[16];
		static const int kAttrOf[8] = {core::SA_COND, core::SA_COND, core::SA_PROB, core::SA_PROB, core::SA_RATCH, core::SA_RATCH, core::SA_MICRO, core::SA_MICRO};
		core::attrText(kAttrOf[i & 7], a, stepLimits(), "", kCondNames, v, sizeof(v));
		guide.say("STEP %d %s: %s", heldStep + 1, core::kAttrNames[kAttrOf[i & 7]], v);
	}

	/// (lot 0812D, verrous, G7) Fixed Length + New: FREEZE. What the dice of
	/// the lines that play decided on their last pass (probability, A:B, PRE:
	/// Player::dice) written in their steps: a note that played plays always
	/// (100 %, ALWAYS), one that did not is a rest. FILL and FIRST are the
	/// player's: left. One entry of Undo. Returns the steps written.
	int freezeDice(const Context& c) {
		int n = 0;
		for (int pass = 0; pass < 2; pass++) {
			for (int lane = 0; lane < 2; lane++) {
				const Player& pl = lane ? playerB : player;
				if (pl.dicePat < 0 || pl.dicePat >= kUserPatterns || (lane && !duoNow()))
					continue;
				Pattern& pat = lane ? bankB[pl.dicePat] : bank[pl.dicePat];
				for (int i = 0; i < clampi(pat.length, 1, kSteps); i++) {
					Step& s = pat.step[i];
					// (lot 1512, verrous) The locks whose condition is dice (A:B,
					// PRE): played on the last pass = always, not = gone (a RATCH /
					// VEL lock that played becomes the step's own).
					if (pl.lockSeen[i])
						for (int l = 0; l < kLocks; l++) {
							Lock& lk = s.lock[l];
							if (!((pl.lockSeen[i] >> l) & 1u) || lk.param == -1 || !condIsDice(s.lockCond[l]))
								continue;
							if (pass == 0) {
								n++;
								continue;
							}
							const bool played = (pl.lockPlayed[i] >> l) & 1u;
							if (played && !pseudoLock(lk.param)) {
								s.lockCond[l] = C_ALWAYS;
								continue;
							}
							if (played)
								(lk.param == kLockRatch ? s.ratchet : s.vel) = lk.value;
							lk = Lock();
							s.lockCond[l] = C_ALWAYS;
						}
					bool plays = false;
					if (s.kind != ST_NOTE || (s.prob >= 100 && s.cond == C_ALWAYS) || (s.cond != C_ALWAYS && !condIsDice(s.cond)) || !pl.diceMemo.result(i, plays))
						continue;
					if (pass == 0) {
						n++;
						continue;
					}
					if (!plays)
						s.kind = ST_REST;
					s.prob = 100;
					s.cond = C_ALWAYS;
				}
			}
			if (pass == 0) {
				if (n == 0) {
					guide.say("%s", c.running ? "BAKE: no dice on this pass" : "BAKE: play it a pass first");
					return 0;
				}
				keep("dice frozen");
			}
		}
		player.diceMemo.clear();
		playerB.diceMemo.clear();
		std::memset(player.lockSeen, 0, sizeof(player.lockSeen));  // (lot 1512, verrous)
		std::memset(playerB.lockSeen, 0, sizeof(playerB.lockSeen));
		guide.say("BAKE: %d steps written", n);
		return n;
	}

	void seqToggle() {
		seqOn = !seqOn;
		if (!seqOn) {
			player.stop(player.queue);
			playerB.stop(playerB.queue);
			seqNotesOff();
		}
		say(seqOn ? "SEQUENCER: on" : "SEQUENCER: off");
	}
	/// The line stopped with its queue: the end of a short note went with it.
	void seqNotesOff() {
		seqNote.active = seqNoteB.active = false;
		behindOn[0] = behindOn[1] = false;
		lockPattern = lockStep = -1;
		lockPatternB = lockStepB = -1;
		rollGate = false;
		chordOff();  // (lot1512 ondebasse) the chord notes end with the line
		chordSerial = 0;
	}

	// --- the scenes -----------------------------------------------------------------------
	// Tap = that scene on the next bar (the pattern from its first step, the
	// sounds gliding over MORPH bars); Shift + tap = now; held = the machine as
	// it is stored there (holdScene: not over another filled scene); Delete + scene = cleared; Duplicate + scene = the scene
	// that plays copied there. While Repeat is held: the rate of the roll.
	// AUTO STORE on: a scene left keeps what it played (applyScene, keepLeaving).
	void sceneDown(int i, const Context& c) {
		if (repeatHeld) {
			knob[M_ROLL] = static_cast<float>(i);
			return;
		}
		if (deleteHeld) {
			clearScene(i);
			return;
		}
		if (dupHeld) {
			copyScene(i);
			return;
		}
		// (2026-11-05, charter § live 2) Select + scene = the scene as stored by
		// hand (AUTO STORE dropped), then there as a tap goes (the scene that
		// plays: at once; Shift = now).
		if (guide.select) {
			if (reloadScene(i) && (i != scene || line >= 0)) {
				if (!c.running || c.shift) {  // at once: the same entry of Undo as the reload
					applyScene(i, c.running ? lastTick / machine::kTicksPerStep + 1 : 0, c.running, false);
					guide.say("%s RELOADED", session::sceneTag(i));
				}
				else {
					sceneGo(i, false, c);
					guide.say("%s RELOADED: next bar", session::sceneTag(i));
				}
			}
			return;
		}
		// A scene held + this one (2026-11-02): the held one's pattern chains
		// to this one; the held button then neither recalls nor stores.
		for (int j = 0; j < kUserPatterns; j++)
			if (j != i && sceneDownFlag[j]) {
				sceneDownFlag[j] = false;
				scenePress[j] = -1.f;
				chainScenes(j, i, c.shift);  // (reanalyse 4) Shift: "?"
				return;
			}
		sceneDownFlag[i] = true;
		sceneTurned[i] = false;
		scenePress[i] = 0.f;
		pendingNow = c.shift;
	}
	/// (patterns32) The scene button `b` let go was pressed on (the page may
	/// have moved meanwhile), else the scene of the page shown.
	int heldOfButton(int b) const {
		for (int j = 0; j < kUserPatterns; j++)
			if (sceneDownFlag[j] && session::rowOfScene(j) == b)
				return j;
		return session::buttonPattern(b);
	}
	/// The scene button held now, -1 = none.
	int sceneHeld() const {
		for (int j = 0; j < kUserPatterns; j++)
			if (sceneDownFlag[j])
				return j;
		return -1;
	}
	/// (2026-11-05, charter § live 3) A scene held + encoder 1 = NEXT (the
	/// pattern its pattern chains to: none, P1..P8), encoder 2 = TIMES (its
	/// passes); one entry of Undo a gesture. The scene then neither recalls nor
	/// stores when it is let go.
	void sceneChainTurn(int s, int enc, int delta) {
		s = clampi(s, 0, kUserPatterns - 1);
		sceneTurned[s] = true;
		Pattern& a = bank[s];
		int next = a.chainNext, times = a.chainTimes;
		if (enc == 0)
			next = clampi(next + (delta > 0 ? 1 : -1), -1, kUserPatterns - 1);
		else
			times = clampi(times + (delta > 0 ? 1 : -1), 1, kChainTimesMax);
		if (next == a.chainNext && times == a.chainTimes)
			return;
		keepGesture(950 + enc, "chain of a scene");
		a.chainNext = static_cast<int8_t>(next);
		a.chainTimes = static_cast<uint8_t>(clampi(times, 1, kChainTimesMax));
		if (a.chainNext < 0)
			a.chainAny = false;  // (reanalyse 4)
		chainSay(s);
	}
	/// (2026-11-05, charter § live 2) Scene `i` as it was stored by hand: its
	/// two sounds and controls, its insert, GEN's settings (what AUTO STORE
	/// keeps; the pattern is live, as ever). The scene that plays takes it at
	/// once (MORPH, VOLUME and A<>B stay the hand's, as a recall). One entry of
	/// Undo. False: nothing stored there by hand (nothing done).
	bool reloadScene(int i) {
		i = clampi(i, 0, kUserPatterns - 1);
		if (!handSound[i]) {
			guide.say(holdStores(i) ? "%s: empty (hold=store)" : "%s: nothing stored by hand", session::sceneTag(i));
			return false;
		}
		keepScene(i, "scene %s reloaded");
		std::memcpy(sceneKnob[i], handKnob[i], sizeof(sceneKnob[i]));
		if (i == arrScene)
			arrScene = -1;
		sceneIns[i] = handIns[i];
		sceneGen[i] = handGen[i];
		sceneArp[i] = handArp[i];  // (lot2012 arp)
		sceneSon[i] = handSon[i];
		sceneSound[i] = true;
		if (i == scene && line < 0) {
			for (int id = 0; id < kParamCount; id++)
				if (id != M_MORPH && id != M_VOLUME && id != M_SCENEMORPH)
					knob[id] = sceneKnob[i][id];
			ins.s = sceneIns[i];
			gen = sceneGen[i];
			arpApply(sceneArp[i]);  // (lot2012 arp)
			son = sceneSon[i];
			glideLeft = glideTotal = 0;
		}
		guide.say("%s RELOADED", session::sceneTag(i));
		return true;
	}
	/// Delete + scene: cleared.
	void clearScene(int i) {
		i = clampi(i, 0, kUserPatterns - 1);
		keepScene(i, "scene %s cleared");
		bank[i].clear();
		bankB[i].clear();
		bank[i].length = bankB[i].length = static_cast<uint8_t>(core::metergen::barLength(16, kSteps));  // (lot2012 mesure2b) a bar of the meter
		sceneSound[i] = false;
		handSound[i] = false;  // (2026-11-05) nothing stored by hand there any more
		if (i == arrScene)
			arrScene = -1;
		if (genTarget == i || genTarget == i + kLaneB)
			genTarget = -1;
		guide.say("SCENE %s: cleared", session::sceneTag(i));
	}
	/// Duplicate + scene: the pattern edited (`selected`, the one shown, as
	/// storeScene()) copied there, with the sound heard. (2026-12-01) It took
	/// `scene`, the last one launched by hand: another one's notes after a
	/// chain or a pattern chosen in the STEP view.
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	/// The line (A and B), the sound stored with it and its hand copy.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kUserPatterns || to < 0 || to >= kUserPatterns || from == to)
			return;
		keepScene(to, "scene %s overwritten");
		bank[to] = bank[from];
		bankB[to] = bankB[from];
		std::memcpy(sceneKnob[to], sceneKnob[from], sizeof(sceneKnob[to]));
		if (to == arrScene)
			arrScene = -1;
		sceneIns[to] = sceneIns[from];
		sceneGen[to] = sceneGen[from];
		sceneArp[to] = sceneArp[from];  // (lot2012 arp)
		sceneSon[to] = sceneSon[from];
		sceneSound[to] = sceneSound[from];
		std::memcpy(handKnob[to], handKnob[from], sizeof(handKnob[to]));
		handIns[to] = handIns[from];
		handGen[to] = handGen[from];
		handArp[to] = handArp[from];  // (lot2012 arp)
		handSon[to] = handSon[from];
		handSound[to] = handSound[from];
		if (genTarget == to || genTarget == to + kLaneB)
			genTarget = -1;
		guide.say("SCENE %s: copy of scene %s", session::sceneTag(to), session::sceneTag(from));
	}
	void copyScene(int i) {
		i = clampi(i, 0, kUserPatterns - 1);
		if (i == selected) {
			guide.say("%s is the one shown: no copy", session::sceneTag(i));
			return;
		}
		keepScene(i, "scene %s overwritten");
		bank[i] = bank[selected];
		bankB[i] = bankB[selected];
		// The sound heard now, not the one stored in the scene (2026-11-03: a
		// knob turned since the scene was stored made the copy sound different).
		soundInto(i);
		handInto(i);  // (2026-11-05) a gesture of the hand: stored by hand too
		if (genTarget == i || genTarget == i + kLaneB)
			genTarget = -1;
		if (selected == kLineSlot)
			guide.say("SCENE %s: copy of the line", session::sceneTag(i));
		else
			guide.say("SCENE %s: copy of %s", session::sceneTag(i), session::sceneTag(selected));
	}
	/// The sound that goes with the notes of the pattern edited, into scene `i`: the one heard.
	/// (2312 chaine) CHAIN = SCENE while the chain plays another scene: the edited one's own (the
	/// notes of A1 were copied with the sound of A2).
	void soundInto(int i) {
		if (chainScene && line < 0 && selected >= 0 && selected < kUserPatterns && selected != scene && player.playing == scene && sceneSound[selected]) {
			if (i == arrScene)
				arrScene = -1;
			std::memcpy(sceneKnob[i], sceneKnob[selected], sizeof(sceneKnob[i]));
			sceneIns[i] = sceneIns[selected];
			sceneGen[i] = sceneGen[selected];
			sceneArp[i] = sceneArp[selected];
			sceneSon[i] = sceneSon[selected];
			sceneSound[i] = true;
		}
		else
			nowInto(i);
	}
	/// (2026-11-05) Scene `i` as it is stored now, its hand copy too.
	void handInto(int i) {
		i = clampi(i, 0, kUserPatterns - 1);
		std::memcpy(handKnob[i], sceneKnob[i], sizeof(handKnob[i]));
		handIns[i] = sceneIns[i];
		handGen[i] = sceneGen[i];
		handArp[i] = sceneArp[i];  // (lot2012 arp)
		handSon[i] = sceneSon[i];
		handSound[i] = sceneSound[i];
	}
	void sceneUp(int i, const Context& c) {
		if (!sceneDownFlag[i])
			return;
		sceneDownFlag[i] = false;
		float held = scenePress[i];
		scenePress[i] = -1.f;
		if (sceneTurned[i]) {  // (2026-11-05) its chain was turned: nothing else
			sceneTurned[i] = false;
			return;
		}
		bool now = pendingNow || c.shift;
		if (held >= kSceneHoldSeconds)
			holdScene(i);
		else if (i == scene && line < 0 && seqOn && !now) {
			// (2026-11-05, charter § live 1) The scene that plays tapped: nothing
			// (a scene waiting for the bar stays where it is: this one plays on);
			// Shift + tap = from the top, now.
			if (pendingScene >= 0) {
				pendingScene = -1;
				guide.say("%s PLAYS (waiting: off)", session::sceneTag(i));
			}
			else
				guide.say("%s PLAYING  Shift=restart", session::sceneTag(i));
		}
		else
			sceneGo(i, now, c);
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `i` holds something a store would
	/// lose: a sound (its hand copy too), a chain that starts there, A's line
	/// or B's (DUO off too, and the steps after the length).
	bool sceneFilled(int i) const {
		return sceneSound[i] || handSound[i] || bank[i].chained() || bank[i].written() || bankB[i].written();
	}
	/// Edited = `selected`, the only scene that storeScene() leaves its notes
	/// (not `scene`, the last one launched, nor player.playing, the chain's; a
	/// line of PATTERNS, kLineSlot, is no scene: every filled one is kept).
	/// CHAIN = SCENE: only when it is also the one heard (its sound would
	/// become the other scene's).
	bool holdStores(int i) const { return core::sceneHoldStores(i == selected && (!chainScene || i == scene), sceneFilled(i)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then).
	void holdScene(int i) {
		i = clampi(i, 0, kUserPatterns - 1);
		if (holdStores(i))
			storeScene(i);
		else
			guide.say("%s", core::SceneFullText(i, i != selected).text);  // copyScene() copies `selected`
	}
	/// What the machine is now, into scene `i` (the pattern edited goes with it).
	void storeScene(int i) {
		keepScene(i, "scene %s stored over");
		if (chainScene && i != selected)
			soundInto(i);  // (2312 chaine)
		else {
			std::memcpy(sceneKnob[i], knob, sizeof(knob));
			sceneIns[i] = ins.s;
			sceneGen[i] = gen;
			sceneArp[i].from(arpK);  // (lot2012 arp)
			sceneSon[i] = son;
			sceneSound[i] = true;
			if (i == arrScene)
				arrScene = -1;
		}
		handInto(i);  // (2026-11-05) what Select + scene brings back
		if (i != selected) {
			bank[i] = bank[selected];
			bankB[i] = bankB[selected];
		}
		guide.say("SCENE %s: stored", session::sceneTag(i));
	}
	/// Scene `i`: on the next bar, or now.
	void sceneGo(int i, bool now, const Context& c) {
		i = clampi(i, 0, kUserPatterns - 1);
		if (!c.running || now) {
			applyScene(i, c.running ? lastTick / machine::kTicksPerStep + 1 : 0, c.running);
			return;
		}
		pendingScene = i;
		guide.say("SCENE %s: next bar", session::sceneTag(i));
	}
	/// The scene arrives: its pattern from its first step at `sixteenth`, its
	/// sounds gliding there over MORPH bars (at once when MORPH is 0 or the clock
	/// is stopped).
	/// AUTO STORE on: the scene left first keeps what it played (keepLeaving),
	/// in the same entry of Undo as the recall (Undo gives the scene left its
	/// state of before back, and the scene that played). The scene that plays
	/// tapped again: kept, then recalled = its sound stays, its pattern starts
	/// again from its first step.
	void applyScene(int i, int64_t sixteenth, bool running, bool keepUndo = true) {
		core::tempLeave();  // (corrjeu) TEMP
		if (pendAct && i != selected)
			pendLand();  // a GEN / MUTATE waiting for the bar: into the scene it was asked for
		if (xf.active()) {  // launched with the crossfader between the two
			chainWait = -1;
			if (i != scene)
				rackXfadeEnd(core::XF_DROP);
			xf.end();
		}
		int left = clampi(scene, 0, kUserPatterns - 1);
		const bool xfLeft = xf.leaves(left, undo.serial);  // before this recall's own entry
		if (keepUndo)
			keepScene(clampi(i, 0, kUserPatterns - 1), "scene %s recalled");  // a recall is taken back by Undo
		// (2026-11-05) wave 3: the rack crossfader took this scene: the scene
		// left keeps what it played before the hand slid it (not B's sound).
		bool xfTaken = xfLeft && left != i;
		xf.taken = false;
		if (autoStore && xfTaken) {
			float now[kParamCount];
			std::memcpy(now, knob, sizeof(knob));
			std::memcpy(knob, xf.from, sizeof(knob));
			std::swap(son, xfSon);
			keepLeaving();
			std::swap(son, xfSon);
			std::memcpy(knob, now, sizeof(knob));
		}
		else if (autoStore)
			keepLeaving();
		pendingScene = -1;
		chainWait = -1;  // (2312 chaine) the hand's scene
		chainRate = false;
		scene = selected = lastUser = i;
		line = -1;
		pendingLine = -1;
		seqOn = true;
		if (running)
			player.launch(i, sixteenth);
		else {
			player.playing = i;
			player.queued = -1;
		}
		recallSound(i, running);
		arrScene = -1;  // (2312 chaine) launched by hand: AUTO STORE keeps what plays there, as ever
		if (!autoStore)
			guide.say("SCENE %s", session::sceneTag(i));
		else if (left == i)
			guide.say("SCENE %s kept > from the top", session::sceneTag(i));
		else
			guide.say("SC %s kept > SC %s", session::sceneTag(left), session::sceneTag(i));
	}
	/// The sound stored in scene `i`, if any: at once, or over MORPH bars.
	void recallSound(int i, bool running) {
		if (sceneSound[i]) {
			int bars = position(knob, M_SCENEMORPH);
			std::memcpy(glideFrom, knob, sizeof(knob));
			std::memcpy(glideTo, sceneKnob[i], sizeof(knob));
			// The performance stays the hand's: the energy, the volume, MORPH itself.
			for (int id : {static_cast<int>(M_MORPH), static_cast<int>(M_VOLUME), static_cast<int>(M_SCENEMORPH)})
				glideTo[id] = knob[id];
			// The scene's RATE lands with it, on the bar (it does not glide);
			// its insert too (a change of effect fades over 5 ms).
			knob[M_RATE] = glideFrom[M_RATE] = glideTo[M_RATE];
			ins.s = sceneIns[i];
			gen = sceneGen[i];  // GEN's settings, as the other settings of PAS
			arpApply(sceneArp[i]);  // (lot2012 arp) the arpeggiator's too
			if (glideLeft <= 0 || glideTotal <= 0)
				sonGlide = son;  // (relecture) else what glides now, as glideFrom
			son = sceneSon[i];
			natForget();
			if (bars <= 0 || !running) {
				if (running && !soundHold) {  // (lot2012 scene) what sounds keeps its sound (soundHold)
					std::memcpy(holdKnob, glideFrom, sizeof(knob));
					holdSon = sonGlide;
					soundHold = true;
					holdQuiet = holdTicks = 0;
				}
				std::memcpy(knob, glideTo, sizeof(knob));
				glideLeft = glideTotal = 0;
			}
			else {
				glideSon = sonGlide;
				glideLeft = glideTotal = core::meter::bars(bars);
			}
		}
	}
	/// (2026-12-01) CHAIN = SCENE: the chain has just started pattern `i`; its
	/// scene arrives with its sound. AUTO STORE: the one left keeps what it
	/// played. No entry of Undo (the chain is not a gesture); the pattern
	/// edited stays the hand's. The rack crossfader under the hand: it waits.
	void chainArrived(int i) {
		core::tempLeave();  // (corrjeu) TEMP
		if (!chainScene || i < 0 || i >= kUserPatterns || line >= 0)
			return;
		chainRate = false;
		if (xf.active()) {
			chainWait = i == scene ? -1 : i;  // (2312 chaine) it lands when the hand lets go (rackXfadeEnd)
			return;
		}
		chainWait = -1;
		if (i == scene)
			return;
		// (2312 chaine) The crossfader took a scene that waits for its bar: the scene left keeps
		// what it played before the hand slid it, as in applyScene.
		if (xf.leaves(scene, undo.serial)) {
			for (int id = 0; id < kParamCount; id++)
				if (!xfadeKeeps(id))
					knob[id] = xf.from[id];
			son = xfSon;
		}
		xf.taken = false;
		if (autoStore)
			keepLeaving();
		scene = i;
		recallSound(i, true);
		markArrival();
		chainRate = position(knob, M_RATE) != rateClock.rate;
	}
	/// (2312 chaine) Bar line `tick` of Core, before its tick: the chain ends a pattern there and the
	/// scene that comes plays at another RATE: it lands as one launched by hand, on this bar (its
	/// RATE waited for the next bar: a loop of two scenes played each one at the other's RATE). One
	/// that came inside a bar plays at the RATE of before up to this bar, then starts again on it.
	void chainBar(int64_t tick, const Context& c) {
		if (!chainScene || line >= 0 || !seqOn || !c.running)
			return;
		const int64_t t = rateClock.at(tick);
		int n = t % machine::kTicksPerStep == 0 ? player.chainDue(t / machine::kTicksPerStep) : -1;
		if (n < 0 && chainRate && player.playing == scene)
			n = scene;
		if (n < 0 || (sceneSound[n] ? position(sceneKnob[n], M_RATE) : position(knob, M_RATE)) == rateClock.rate)
			return;
		chainArrived(n);
		chainRate = false;
		if (scene == n)
			player.launch(n, barStart(tick, c) / machine::kTicksPerStep);
	}
	/// (2312 chaine) An event of the pattern the chain goes to, before its first sixteenth (a note
	/// played early, HUMAN): its scene comes in with it (the note played whole on the sound of before).
	void chainEarly(const Event& e) {
		if (!chainScene || e.type == Event::NOTE_OFF || e.pattern == player.playing || player.queued >= 0 || player.playing < 0 || player.playing >= kUserPatterns)
			return;
		const int len = clampi(bank[player.playing].length, 1, kSteps);
		const int64_t next = player.sixteenthNow + 1;
		if (len > 2 && (next - player.passStart) % len == 0 && player.chainDue(next) == e.pattern)
			chainArrived(e.pattern);
	}
	void setChainScene(bool on) {
		if (on == chainScene)
			return;
		keep(on ? "CHAIN: SCENE" : "CHAIN: NOTES");
		chainScene = on;
		say(on ? "CHAIN: the notes and the sound" : "CHAIN: the notes, same sound");
	}
	/// AUTO STORE: what plays, into the scene that plays (the scene being left),
	/// as storeScene does (the two sounds and the controls, the insert, GEN's
	/// settings; the pattern is already there, live in bank[]), without an
	/// entry of Undo of its own: applyScene's covers both. A scene gliding in
	/// (MORPH bars): it keeps where it was going, glideTo, with what the hand
	/// changed since the last tick of the glide on top (a control the glide
	/// does not move is the hand's anyway). The glide rewrites each control it
	/// moves at each tick, so the place it was going is what the player was
	/// hearing the scene become; a half-way mix would be a sound nobody chose.
	/// A line of PATTERNS playing: the sounds still are the scene's, kept there.
	/// (2312 chaine) CHAIN = SCENE: a scene left as it came in is not written.
	void keepLeaving() {
		if (!(chainScene && untouched()))
			nowInto(scene);
	}
	/// (2312 chaine) What the controls are, a glide counted where it is going.
	void knobsNow(float* to) const {
		std::memcpy(to, knob, sizeof(knob));
		if (glideLeft > 0 && glideTotal > 0) {
			float t = glideT();
			for (int id = 0; id < kParamCount; id++)
				if (glideFrom[id] != glideTo[id] && knob[id] == glideAt(id, t))
					to[id] = glideTo[id];
		}
	}
	/// (2312 chaine) The scene that plays has just come in with this sound.
	void markArrival() {
		arrScene = scene;
		knobsNow(arrKnob);
		arrIns = ins.s;
		arrGen = gen;
		arrArp.from(arpK);
		arrSon = son;
	}
	/// (2312 chaine) Nothing of its sound changed since (the volume, the strip and MORPH are no scene's).
	bool untouched() const {
		if (arrScene != scene)
			return false;
		float now[kParamCount];
		knobsNow(now);
		for (int id = 0; id < kParamCount; id++)
			if (id != M_MORPH && id != M_VOLUME && id != M_SCENEMORPH && std::fabs(now[id] - arrKnob[id]) > 1e-5f * std::max(1.f, std::fabs(now[id])))
				return false;
		arp::ArpSettings a;
		a.from(arpK);
		return ins.s == arrIns && gen == arrGen && a == arrArp && son == arrSon;
	}
	/// (2312 chaine) The scene that plays has no sound of its own, only what the chain left there ("chainBare").
	bool chainBare() const { return chainScene && scene >= 0 && scene < kUserPatterns && !sceneSound[scene] && untouched(); }
	/// What plays now (a glide counted where it is going) into scene `i`.
	void nowInto(int i) {
		i = clampi(i, 0, kUserPatterns - 1);
		knobsNow(sceneKnob[i]);
		if (i == arrScene)
			arrScene = -1;
		sceneIns[i] = ins.s;
		sceneGen[i] = gen;
		sceneArp[i].from(arpK);  // (lot2012 arp)
		sceneSon[i] = son;
		sceneSound[i] = true;
	}
	/// AUTO STORE on or off (Device > MACHINE, encoder 7; the panel's editor):
	/// one entry of Undo a change.
	void setAutoStore(bool on) {
		if (on == autoStore)
			return;
		keep(on ? "AUTO STORE on" : "AUTO STORE off");
		autoStore = on;
		say(on ? "AUTO STORE: on" : "AUTO STORE: off (hold = store)");
	}
	/// AUTO STORE as the patch says it: 1 on, 0 off, -1 absent = a patch saved
	/// before it, off, so that its scenes play as they were saved.
	void patchAutoStore(int saved) { autoStore = saved > 0; }
	/// How far the glide has come (after its last tick), and what it wrote then
	/// into control `id`.
	float glideT() const { return 1.f - static_cast<float>(glideLeft) / static_cast<float>(glideTotal); }
	float glideAt(int id, float t) const {
		return stepped(id) ? (t >= 0.5f ? glideTo[id] : glideFrom[id]) : glideFrom[id] + (glideTo[id] - glideFrom[id]) * t;
	}
	// --- (2026-11-05) wave 3: the rack crossfader (core/RackXfade.hpp) ----------
	/// The performance stays the hand's: the energy, the volume, MORPH, RATE.
	static bool xfadeKeeps(int id) { return id == M_MORPH || id == M_VOLUME || id == M_SCENEMORPH || id == M_RATE; }
	/// The hand at `x` between what played (0) and scene `p`'s sound (1): the
	/// continuous controls glide, the switches change at half way.
	void rackXfade(int p, float x) {
		if (p < 0 || p >= kUserPatterns || !sceneSound[p]) {
			if (xf.active())
				rackXfade(xf.pattern, 0.f);  // B asks nothing of SPORE: back where it was
			return;
		}
		if (!xf.active())
			xfSon = glideLeft > 0 && glideTotal > 0 ? sonGlide : son;  // (relecture) the settings beside the knobs too
		xf.begin(knob, kParamCount, p);
		xf.x = x;
		for (int id = 0; id < kParamCount; id++)
			if (!xfadeKeeps(id))
				knob[id] = core::XfadeBlend<kParamCount>::mix(xf.from[id], sceneKnob[p][id], x, stepped(id));
		sonMix(xfSon, xf.from, sceneSon[p], sceneKnob[p], x, son);
		glideLeft = glideTotal = 0;  // the hand has the controls
	}
	/// It ends: XF_TAKE (the scene comes on the bar: B's sound stays, the scene
	/// left will keep `from`), XF_BACK (what played back), XF_DROP (as it is).
	void rackXfadeEnd(int how) {
		if (!xf.active())
			return;
		if (how == core::XF_BACK) {
			for (int id = 0; id < kParamCount; id++)
				if (!xfadeKeeps(id))
					knob[id] = xf.from[id];
			son = xfSon;
		}
		else if (how == core::XF_TAKE) {
			rackXfade(xf.pattern, 1.f);
			xf.leave(scene);
			xf.taken = scene != xf.pattern;  // already there (the clock stopped): nothing to keep
			chainWait = -1;
		}
		else if (how == core::XF_DROP)  // what is heard stays, the scene left keeps what played before the slide
			xf.leave(scene, undo.serial);
		xf.end();
		if (chainWait >= 0 && chainWait == player.playing)
			chainArrived(chainWait);  // (2312 chaine) the chain went on under the hand
		chainWait = -1;
	}

	/// One tick of the glide between two scenes.
	void glideTick() {
		if (glideLeft <= 0)
			return;
		glideLeft--;
		float t = glideT();
		for (int id = 0; id < kParamCount; id++) {
			if (glideFrom[id] == glideTo[id])
				continue;
			knob[id] = glideAt(id, t);
		}
		if (glideLeft > 0)
			sonMix(glideSon, glideFrom, son, glideTo, t, sonGlide);
	}

	void setMode(int m) {
		if (m == mode)
			return;
		releaseKeys();
		trackLetGo();
		heldStep = -1;
		mode = m;
		guide.say("VIEW: %s", kModeNames[m]);
	}

	// --- pads ---------------------------------------------------------------------------
	bool anyKeyDown() const {
		for (const Key& k : key)
			if (k.down)
				return true;
		return false;
	}
	/// The key that has the voice among those held, by the priority chosen.
	int winner() const {
		int prio = position(knob, M_PRIORITY), w = -1;
		for (int p = 0; p < push::kPadCount; p++) {
			if (!key[p].down)
				continue;
			if (w < 0)
				w = p;
			else if (prio == PRIO_LAST ? key[p].order > key[w].order
			         : prio == PRIO_LOW ? key[p].pitch < key[w].pitch : key[p].pitch > key[w].pitch)
				w = p;
		}
		return w;
	}
	bool rolling(const Context& c) const { return roll && c.running; }

	// --- (lot1512 ondebasse) VOICES POLY: the keys held besides the one that sounds ---
	/// MONO (false, the machine of before, "voices" absent from the patch) or POLY:
	/// the keys held besides the one the priority gives the voice play on three more
	/// voices of the first body (Engine::poly). The sequencer, a cable, the SUB stay
	/// on the one voice. PRIORITY LOW keeps the lowest key on it (and on the SUB).
	bool polyVoices = false;
	int polyPad[spore::Engine::kPolyExtra] = {-1, -1, -1};
	float polyPitch[spore::Engine::kPolyExtra] = {};  // the key's pitch (Core's tuning at the sample)
	uint32_t polyOrder[spore::Engine::kPolyExtra] = {};
	bool polyTrig[spore::Engine::kPolyExtra] = {};
	int voicesPos() const { return polyVoices ? 2 : knob[M_LEGATO] >= 0.5f ? 1 : 0; }
	void setVoicesPos(int v) {
		v = clampi(v, 0, 2);
		if (v == voicesPos())
			return;
		keepGesture(4180, "VOICES");
		knob[M_LEGATO] = v == 1 ? 1.f : 0.f;
		setVoices(v == 2);
		if (v < 2)
			say(v ? "VOICES: LEGATO (keys slide)" : "VOICES: MONO");
	}
	void setVoices(bool on) {
		if (on == polyVoices)
			return;
		polyVoices = on;
		polyAllOff();
		say(on ? "VOICES: POLY (4 voices)" : "VOICES: MONO");
	}
	void polyAllOff() {
		for (int k = 0; k < spore::Engine::kPolyExtra; k++) {
			polyPad[k] = -1;
			polyTrig[k] = false;
			engine.polyPlay[k].gate = false;
		}
	}
	/// Key `pad` onto a voice of its own: a free one (the longest let go), else the oldest held.
	void polyTake(int pad) {
		if (!polyVoices || pad < 0)
			return;
		for (int k = 0; k < spore::Engine::kPolyExtra; k++)
			if (polyPad[k] == pad)
				return;
		int best = -1;
		for (int k = 0; k < spore::Engine::kPolyExtra; k++)
			if (polyPad[k] < 0 && (best < 0 || polyOrder[k] < polyOrder[best]))
				best = k;
		if (best < 0)
			for (int k = 0; k < spore::Engine::kPolyExtra; k++)
				if (best < 0 || polyOrder[k] < polyOrder[best])
					best = k;
		const Key& k = key[pad];
		polyPad[best] = pad;
		polyPitch[best] = k.pitch;
		polyOrder[best] = ++orderCounter;
		polyTrig[best] = true;
		Play& pl = engine.polyPlay[best];
		pl.gate = true;
		pl.slide = false;
		pl.accent = k.vel;
		pl.accented = accentLatch || k.vel * 127.f >= kAccentVelocity;
	}
	/// (lot1512 ondebasse) The chord of a step: the keys after its note while it is held.
	int chordStep = -1, chordKeysHeld = 0, chordBaseDegree = 0;
	void chordToggle(Step& st, int semis, int index) {
		semis = clampi(semis, -24, 24);
		if (semis == 0)
			return;
		keep("chord of step %d", index + 1);
		for (int k = 0; k < 3; k++)
			if (st.chord[k] == semis) {
				st.chord[k] = 0;
				guide.say("STEP %d CHORD OUT %+d", index + 1, semis);
				return;
			}
		for (int k = 0; k < 3; k++)
			if (st.chord[k] == 0) {
				st.chord[k] = static_cast<int8_t>(semis);
				guide.say("STEP %d CHORD %+d", index + 1, semis);
				stepEdited = true;
				return;
			}
		guide.say("STEP %d: 4 NOTES AT MOST", index + 1);
	}
	/// The sequencer's chord notes on the POLY voices (ids kChordId + k: no pad has
	/// them): the step's chord over its note; let go at the note's end.
	static constexpr int kChordId = 1000;
	uint32_t chordSerial = 0;
	void polyNote(int id, float pitch, float vel, bool accented, bool slide) {
		int at = -1;
		for (int k = 0; k < spore::Engine::kPolyExtra; k++)
			if (polyPad[k] == id)
				at = k;
		if (at < 0) {
			for (int k = 0; k < spore::Engine::kPolyExtra; k++)
				if (polyPad[k] < 0 && (at < 0 || polyOrder[k] < polyOrder[at]))
					at = k;
			if (at < 0)
				for (int k = 0; k < spore::Engine::kPolyExtra; k++)
					if (at < 0 || polyOrder[k] < polyOrder[at])
						at = k;
			slide = false;
		}
		polyPad[at] = id;
		polyPitch[at] = pitch;
		polyOrder[at] = ++orderCounter;
		polyTrig[at] = !slide;
		Play& pl = engine.polyPlay[at];
		pl.gate = true;
		pl.slide = slide;
		pl.accent = vel;
		pl.accented = accented;
	}
	void chordOff() {
		for (int k = 0; k < 3; k++)
			polyLetGo(kChordId + k);
	}
	/// A NOTE_ON of A's line: its chord (POLY), or none (the chord of before let go).
	void chordOn(const Event& e, float vel) {
		if (!polyVoices)
			return;
		bool any = false;
		for (int k = 0; k < 3; k++)
			if (e.chord[k]) {
				polyNote(kChordId + k, e.pitch + static_cast<float>(e.chord[k]) / 12.f, vel, e.accent, e.slide);
				any = true;
			}
			else
				polyLetGo(kChordId + k);
		chordSerial = any ? e.serial : 0;
	}
	void polyLetGo(int pad) {
		for (int k = 0; k < spore::Engine::kPolyExtra; k++)
			if (polyPad[k] == pad) {
				polyPad[k] = -1;
				engine.polyPlay[k].gate = false;
			}
	}
	/// Each sample, before the engine: the voices' pitches in Core's tuning, the bend.
	void polyFeed(const Context& c) {
		engine.polyOn = polyVoices;
		if (!polyVoices)
			return;
		for (int k = 0; k < spore::Engine::kPolyExtra; k++) {
			Play& pl = engine.polyPlay[k];
			pl.pitch = core::tuning::volts(polyPitch[k], c.root) + (bend < 0.f ? 2.f * bend : bend) - (played.bassReg >= 0.5f ? 2.f : 0.f);
			pl.trigger = polyTrig[k];
			polyTrig[k] = false;
		}
	}


	/// (clavier) A key of a MIDI keyboard: its own note (60 = C4), whatever the pads show.
	/// The pen has it too: the next step clicked or tapped gets the note just played, its half tone with it.
	void noteDown(int pad, int note, int vel, const Context& c) {
		const int semis = note - keysLow() - theory::floorMod(c.root, 12), size = c.scale->size > 0 ? c.scale->size : 7;
		const int deg = theory::pitchToDegree(*c.scale, 0, semis), oct = clampi(theory::floorDiv(deg, size), -2, 2);
		const KeyAt at{deg - oct * size, oct, semis - theory::degreeToSemitone(*c.scale, deg)};
		pen.degree = static_cast<int8_t>(clampi(at.degree, -14, 21));
		pen.octave = static_cast<int8_t>(at.octave);
		pen.semi = static_cast<int8_t>(clampi(at.semi, -1, 2));
		keyDown(pad, static_cast<float>(note - keysLow() - 12) / 12.f, at, vel, c);
	}
	void keyDown(int pad, float pitch, int degree, int vel, const Context& c) { keyDown(pad, pitch, KeyAt{degree, keyOctave, 0}, vel, c); }
	void keyDown(int pad, float pitch, const KeyAt& at, int vel, const Context& c) {
		if (arpK.on) {  // (lot2012 arp) the keys go to the arpeggio, which plays the note
			Key& k = key[pad];
			k.down = true;
			k.pitch = pitch;
			k.degree = at.degree;
			k.vel = vel / 127.f;
			k.order = ++orderCounter;
			arpPress(pitch, vel);
			// Record writes the keys, as CANOPEE does (not the notes of the arpeggio).
			if (record && c.running)
				recordKey(at, false, accentLatch || vel >= kAccentVelocity, vel);
			else if (c.running)
				capKeep(at, accentLatch || vel >= kAccentVelocity);
			return;
		}
		if (latch && kept && !anyKeyDown()) {
			kept = false;  // a new gesture after the latch
			if (polyVoices) {  // (relecture) POLY: the chord kept is let go
				for (int k = 0; k < spore::Engine::kPolyExtra; k++)
					if (polyPad[k] >= 0 && polyPad[k] < kChordId)
						polyLetGo(polyPad[k]);
				sounding = -1;
			}
		}
		bool before = keysNote.active;
		Key& k = key[pad];
		k.down = true;
		k.pitch = pitch;
		k.degree = at.degree;
		k.vel = vel / 127.f;
		k.order = ++orderCounter;
		int w = winner();
		// (relecture) POLY: the voice keeps the key it plays (held, or kept by LATCH), the new one
		// takes a voice of its own: moving the first one there struck it again. PRIORITY LOW alone
		// moves it, for the SUB, that follows the voice.
		const bool taken = polyVoices && before && sounding >= 0 && sounding != pad && (key[sounding].down || latch);
		if (polyVoices)
			w = taken && !(position(knob, M_PRIORITY) == PRIO_LOW && pitch < key[sounding].pitch) ? sounding : pad;
		if (w != pad) {
			polyLetGo(pad);
			polyTake(pad);  // (lot1512 ondebasse) POLY: a voice of its own
			if (polyVoices && c.running) {  // (relecture) written too
				if (record)
					recordKey(at, false, accentLatch || vel >= kAccentVelocity, vel, pad);
				else
					capKeep(at, accentLatch || vel >= kAccentVelocity, pad);
			}
			return;  // the priority keeps the key that sounds
		}
		if (taken)
			polyTake(sounding);  // (lot1512 ondebasse) POLY: the key that sounded goes on, on a voice of its own
		polyLetGo(pad);
		bool legato = before && knob[M_LEGATO] >= 0.5f;
		sounding = pad;
		// (lot0312) THEREMIN: a pad without the strip starts from its own note;
		// the volume hand starts from the velocity until the pressure comes.
		if (thereminSound() >= 0) {
			if (!thereTouch)
				thereStrip = 0.f;
			pressure = 0.5f * k.vel;
		}
		keysNote.active = true;
		keysNote.pitch = pitch;
		keysNote.vel = k.vel;
		keysNote.accented = accentLatch || vel >= kAccentVelocity;
		keysNote.slide = legato;
		// Rolling: a key that comes within the first tick of a step is in time
		// for it, a later one waits for the next step.
		if (!rolling(c) || (rollGate && rollSince == 0))
			keysNote.trigger = true;
		if (record && c.running)
			recordKey(at, legato && before, keysNote.accented, vel, polyVoices ? pad : -1);
		else if (c.running)
			capKeep(at, keysNote.accented, polyVoices ? pad : -1);  // (reanalyse 4) for CAPTURE
	}

	void keyUp(int pad) {
		Key& k = key[pad];
		if (!k.down)
			return;
		k.down = false;
		if (arpK.on) {  // (lot2012 arp)
			arpK.release(arpNoteOf(k.pitch));
			if (!anyKeyDown()) {
				recordGate();
				recNoteStep = -1;
				pressure = 0.f;
			}
			return;
		}
		if (!latch)
			polyLetGo(pad);  // (lot1512 ondebasse); (relecture) LATCH: the chord stays, whole
		if (pad != sounding) {
			if (polyVoices && !anyKeyDown()) {  // the last key of a chord whose voice was let go, or is kept
				recordGate();
				recNoteStep = -1;
				kept = latch;
				if (!latch)
					pressure = 0.f;
			}
			return;
		}
		int w = winner();
		if (w >= 0 && polyVoices && (latch || position(knob, M_PRIORITY) != PRIO_LOW)) {
			// (relecture) POLY: the keys still held go on, each on its voice: none is struck again
			if (!latch) {
				keysNote.active = false;
				sounding = -1;
				pressure = 0.f;
			}
			return;
		}
		if (w >= 0) {
			polyLetGo(w);  // (lot1512 ondebasse) POLY: the key the voice takes back leaves its own
			sounding = w;
			keysNote.pitch = key[w].pitch;
			keysNote.vel = key[w].vel;
			bool legato = knob[M_LEGATO] >= 0.5f;
			keysNote.slide = legato;
			keysNote.trigger = true;
			return;
		}
		recordGate();
		recNoteStep = -1;
		if (latch) {
			kept = true;
			return;
		}
		keysNote.active = false;
		sounding = -1;
		pressure = 0.f;
	}

	void releaseKeys() {
		if (arpK.on) {  // (lot2012 arp) the hand leaves the arpeggio (HOLD keeps its notes)
			for (Key& k : key)
				k.down = false;
			if (arpK.latch) {
				for (int i = 0; i < arpK.keys; i++)
					arpK.held[i] = false;
			}
			else {
				ArpSink sk = arpSink();
				arpK.stop(sk);
				arpK.clear();
				keysNote.active = false;
			}
			pressure = 0.f;
			return;
		}
		if (!(polyVoices && latch && kept))  // (relecture) LATCH keeps the chord, not one note of it
			polyAllOff();  // (lot1512 ondebasse)
		for (int p = 0; p < push::kPadCount; p++)
			if (key[p].down && !(latch))
				keyUp(p);
		for (Key& k : key)
			k.down = false;
		if (!latch || !kept) {
			keysNote.active = false;
			sounding = -1;
		}
		pressure = 0.f;
	}

	// --- (lot2012 arp) the arpeggiator of the keys, PAS 7/7 ARP -------------------------------
	struct ArpSink : arp::NoteSink {
		Surface* s = nullptr;
		void sinkOn(int note, int velocity) override { s->arpNoteOn(note, velocity); }
		void sinkOff(int note) override { s->arpNoteOff(note); }
	};
	ArpSink arpSink() {
		ArpSink k;
		k.s = this;
		return k;
	}
	/// The key's pitch as a note of the arpeggio (a semitone a step, C4 = 60).
	static int arpNoteOf(float pitch) {
		const int n = static_cast<int>(std::lround(pitch * 12.f)) + 60;
		return n < 0 ? 0 : (n > 127 ? 127 : n);
	}
	/// And back: the pitch of the key it came from (Core's tuning kept), an octave up a volt.
	float arpPitch(int note) const {
		for (int o = 0; o < 4; o++) {
			const int b = note - 12 * o;
			if (b >= 0 && arpPitchSet[b])
				return arpPitchOf[b] + static_cast<float>(o);
		}
		return static_cast<float>(note - 60) / 12.f;
	}
	void arpNoteOn(int note, int velocity) {
		keysNote.active = true;
		keysNote.pitch = arpPitch(note);
		keysNote.vel = static_cast<float>(velocity) / 127.f;
		keysNote.accented = accentLatch || velocity >= kAccentVelocity;
		keysNote.slide = false;
		keysNote.trigger = true;
	}
	void arpNoteOff(int) { keysNote.active = false; }
	void arpPress(float pitch, int vel) {
		const int n = arpNoteOf(pitch);
		arpPitchOf[n] = pitch;
		arpPitchSet[n] = true;
		arpK.press(n, vel);
	}
	/// On: the keys held go into the arpeggio; off: the voice is let go (keys again).
	void arpSwitch(bool on) {
		if (arpK.on == on)
			return;
		ArpSink sk = arpSink();
		arpK.stop(sk);
		arpK.clear();
		for (int k = 0; k < spore::Engine::kPolyExtra; k++)  // VOICES POLY: the other keys of the chord held
			if (polyPad[k] >= 0 && polyPad[k] < kChordId)
				polyLetGo(polyPad[k]);
		arpK.on = on;
		keysNote.active = false;
		sounding = -1;
		kept = false;
		if (on)
			for (int p = 0; p < push::kPadCount; p++)
				if (key[p].down)
					arpPress(key[p].pitch, static_cast<int>(key[p].vel * 127.f + 0.5f));
	}
	void arpApply(const arp::ArpSettings& s) {
		arpSwitch(s.on);
		arpK.mode = s.mode < 0 ? 0 : (s.mode >= arp::kArpKeyModes ? arp::kArpKeyModes - 1 : s.mode);
		arpK.rate = s.rate;
		arpK.gate = s.gate;
		arpK.octaves = s.octaves < 1 ? 1 : (s.octaves > 3 ? 3 : s.octaves);
		arpK.setLatch(s.latch);
		arpK.pat = s.pat;
	}
	/// The patch's text of the settings (absent or not one: off, the defaults).
	void arpLoad(const char* now) {
		arp::ArpSettings s;
		if (!s.read(now ? now : "", arp::kArpKeyModes))
			s = arp::ArpSettings();
		arpApply(s);
	}
	void arpTurn(int i, int delta, bool fine) {
		if (i == 7)
			return;
		keepGesture(9900 + i, "arp");
		if (i == 0) {
			if ((delta > 0) != arpK.on) {
				arpSwitch(delta > 0);
				say(arpK.on ? "ARP ON: hold keys (Note)" : "ARP OFF");
			}
			return;
		}
		if (arp::arpPageTurn(arpK, i, delta, fine, arp::kArpKeyModes, genSeed ^ (arpDice++ * 0x9E37u))) {
			char v[16];
			arp::arpPageValue(arpK, i, v, sizeof(v));
			guide.say("ARP %s: %s", arp::kArpPageLabels[i], v);
		}
	}
	void renderArpPage(core::Canvas& cv) const {
		for (int e = 0; e < push::kEncoders; e++) {
			char v[16];
			cv.setColumn(1, e, arp::kArpPageLabels[e]);
			arp::arpPageValue(arpK, e, v, sizeof(v));
			v[push::kDisplayColumnWidth] = 0;
			cv.setColumn(2, e, v);
		}
		cv.setBlock(0, 3, arpK.on ? "ARP: hold keys (Note)" : "ARP off: enc 1 = on");
	}

	void padDown(int row, int col, int vel, const Context& c) {
		int pad = row * push::kPadCols + col;
		// Shift + New held: a pad of the bottom row = that style of GEN, a new line at once.
		if (newHeld && (row == 0 || (row == 2 && newStyles.styleAtRow3(col, GS_COUNT) >= 0))) {
			genArmed = false;
			seedAsk = 0;  // (r2) the hand's dice
			targetAsk = -1;  // (lot 0812F, scenes)
			// (v6) the pager walks the order of the pads (kGenStylePads: the leads first),
			// not the raw enum (the basses of RACINE first): pad 1 of page 1 = DARKPSY.
			int slot = row == 2 ? newStyles.styleAtRow3(col, GS_COUNT) : newStyles.styleAt(col, GS_COUNT);  // (lot 1212 styles) row 3: the page after
			if (slot >= 0)
				genOrWait(kGenStylePads[slot], c);
			return;
		}
		// Shift + New held: a pad of row 2 = a mutation of one kind (2026-11-03).
		if (newHeld && row == 1) {
			genArmed = false;
			if (col < kMutPads)
				mutateOrWait(kMutPadKind[col], c);
			else
				say("row2 ALL NOTES RHYTHM ACC FILL OCT");
			return;
		}
		// CV IN / CV OUT: row 8 is LEARN (the other rows stay the view's; a pad
		// let go there still goes to the view: nothing hangs).
		if (cvPage() && row == core::kModPadRow) {
			modPadDown(col);
			return;
		}
		// (r2) PAS 2/6 GEN: row 8 pads 1-3 = KEEP SOUND A, SOUND B, LINE (the charter).
		// (lot 0812C, gestes, E7) not in Note: row 8 stays the cry's gestures
		// (SCREECH, DIVE, SIREN posed a KEEP unseen); KEEP is in Clip and Track.
		if (keepPadsShown() && row == core::kModPadRow && col < kKeepPads) {
			genKeepToggle(col);
			return;
		}
		switch (view()) {
			case MODE_KEYS: {
				if (row == kGestureRowKeys) {  // (v2-spore) the cry's gestures
					sporeGestureDown(col, c.shift);
					break;
				}
				int d = keysDegree(row, col);
				if (transposeMode) {
					knob[M_TRANSP] = static_cast<float>(clampi(d, -14, 14));
					return;
				}
				penFromKey(d, c);
				keyDown(pad, keyPitch(c, d), d, vel, c);
				break;
			}
			case MODE_SOUND: soundPadDown(row, col, vel, c); break;
			case MODE_PATTERNS:
				if (col < 4) {
					int d = 4 * row + col - 4;
					knob[M_TRANSP] = static_cast<float>(clampi(d, -14, 14));
					transposeHeld = true;
					transposePad = pad;
				}
				else if (row >= 2)
					trackPadDown(row, col - 4, c);  // (2026-11-16) the gestures of the line (the lines left the pads)
				else {
					int p = session::buttonPattern((1 - row) * 4 + col - 4);  // (relecture) the page of scenes shown, as the scene buttons
					if (deleteHeld) {
						keepScene(p, "pattern %s cleared");
						guide.say("PATTERN %s CLEARED (Undo)", session::sceneTag(p));
						bank[p].clear();
						bankB[p].clear();
						if (genTarget == p || genTarget == p + kLaneB)
							genTarget = -1;  // (relecture) a setting of GEN writes no line there (clearScene)
						bank[p].length = bankB[p].length = static_cast<uint8_t>(core::metergen::barLength(16, kSteps));  // (lot2012 mesure2b) a bar of the meter
					}
					else if (dupHeld) {
						if (p != selected) {
							keepScene(p, "pattern %s overwritten");
							guide.say("PATTERN COPIED TO %s (Undo)", session::sceneTag(p));
							bank[p] = bank[selected];
							bankB[p] = bankB[selected];
							if (genTarget == p || genTarget == p + kLaneB)
								genTarget = -1;
						}
					}
					else
						choosePattern(p, c);
				}
				break;
			default: stepPadDown(row, col, vel, c); break;
		}
	}

	void padUp(int row, int col, const Context& c) {
		int pad = row * push::kPadCols + col;
		switch (view()) {
			case MODE_KEYS:
				if (row == kGestureRowKeys)
					sporeGestureUp(col);
				else
					keyUp(pad);
				break;
			case MODE_SOUND:
				if (row == kRowWobble)
					wobUp(col);
				else if (row == kRowGesture)
					gestureUp(col);
				else
					keyUp(pad);
				break;
			case MODE_PATTERNS:
				if (col < 4) {
					if (pad == transposePad) {  // (relecture) the pad that gave it, not one let go under it
						transposeHeld = false;
						transposePad = -1;
						if (!transposeLatch)
							knob[M_TRANSP] = 0.f;
					}
				}
				else if (col >= 4)
					trackPadUp(row, col - 4);
				break;
			default:
				if (row >= push::kPadRows - core::kStepRows) {
					// The pad says it, not the page: it may have turned under the step held.
					if (heldStep < 0 || row != core::stepRow(heldStep) || col != core::stepCol(heldStep))
						return;
					const int st = heldStep;
					if (!stepCreated && !stepEdited && heldTime < kHoldSeconds) {
						keepPattern(selected, "step %d erased", st + 1);
						editing().step[st].kind = ST_REST;
					}
					heldStep = -1;
					stepCreated = stepEdited = false;
				}
				else
					keyUp(pad);
				break;
		}
		(void) c;
	}

	// --- SOUND (a Device page up, from KEYS or PATTERNS) ---------------------------------------
	void soundPadDown(int row, int col, int vel, const Context& c) {
		if (row < kSoundKeyRows) {
			int d = keysDegree(row, col);
			penFromKey(d, c);
			keyDown(row * push::kPadCols + col, keyPitch(c, d), d, vel, c);
			return;
		}
		if (row == kRowMorph) {
			knob[M_MORPH] = static_cast<float>(col) / 7.f;
			return;
		}
		char name[12];
		// (2026-11-16) Rows 8-7: WOBBLE and the gestures of the sound, held (the
		// families are SOURCE's encoder 1 and Browse). Shift + pad = it stays.
		if (row == kRowWobble) {
			wobDown(col, vel, c.shift);
			return;
		}
		if (row == kRowGesture) {
			gestureDown(col, vel, c.shift);
			return;
		}
		// The filter row, FAM INIT and PH RESET.
		int ft = c.shift ? kFiltersPerPage + col : col < kFiltersPerPage ? col : -1;
		if (ft >= FT_COUNT)
			return;
		if (ft >= 0) {
			// (29/12) a whole voice goes through it too; the one that plays pressed again: its own filter back
			if (wholeVoice(familyOf(edit)) && (ownFilter(edit) || position(knob, edited(S_FILTER)) == ft)) {
				const bool own = !ownFilter(edit);
				keep("filter");
				son.fmx[edit][FX_OWNF] = own ? 0.f : 1.f;
				knob[edited(S_FILTER)] = static_cast<float>(ft);
				handLevelFollow();
				core::deviceStepName(kFilterSteps, ft, name, sizeof(name));
				guide.say("%c FILTER: %s", edit ? 'B' : 'A', own ? "ITS OWN" : name);
				return;
			}
			if (knob[edited(S_FILTER)] != static_cast<float>(ft)) {
				keep("filter");
				knob[edited(S_FILTER)] = static_cast<float>(ft);
				genMatch.start(knob, son.trimDb);  // (v10) the level heard before stays
			}
			core::deviceStepName(kFilterSteps, ft, name, sizeof(name));
			guide.say("%c FILTER: %s", edit ? 'B' : 'A', name);
		}
		else if (col == SP_FAMINIT) {
			famInit();
		}
		else {
			keep("phase reset");
			flip(edited(S_PHASE));
			guide.say("%c PHASE RESET: %s", edit ? 'B' : 'A', knob[edited(S_PHASE)] >= 0.5f ? "on" : "off");
		}
	}

	// --- STEP -----------------------------------------------------------------------------
	/// The pen (the note a tapped step gets) from degree `d` of the keyboard:
	/// a degree of the mood and an octave.
	void penFromKey(int d, const Context& c) {
		int size = c.scale->size > 0 ? c.scale->size : 7;
		pen.degree = static_cast<int8_t>(theory::floorMod(d, size));
		pen.octave = static_cast<int8_t>(clampi(keyOctave + theory::floorDiv(d, size), -2, 2));
		pen.semi = 0;
	}
	void stepPadDown(int row, int col, int vel, const Context& c) {
		Pattern& p = editing();
		if (row >= push::kPadRows - core::kStepRows) {
			int st = core::stepAt(row, col, page);
			if (st < 0 || st >= kSteps)
				return;
			if (deleteHeld) {
				keepPattern(selected, "step %d erased", st + 1);
				p.step[st] = Step();
				cursor = st;
				return;
			}
			if (fixedHeld) {
				keep("length of pattern %d", selected + 1);
				p.length = static_cast<uint8_t>(st + 1);
				lengthByHand();
				if (cursor > st)
					cursor = st;
				guide.say("LAST STEP: %d = %s", st + 1, core::barsWord(st + 1, rateClock.rate).t);
				return;
			}
			if (dupHeld) {
				// Duplicate + the source step + the target step.
				if (dupSource < 0) {
					dupSource = st;
					guide.say("COPY STEP %d: tap where it goes", st + 1);
				}
				else if (st != dupSource) {
					keep("step %d copied", dupSource + 1);
					p.step[st] = p.step[dupSource];
					guide.say("STEP %d COPIED TO %d", dupSource + 1, st + 1);
				}
				cursor = st;
				return;
			}
			if (heldStep >= 0) {
				// A step held + a step further: the note lasts up to there (TIE).
				if (st > heldStep) {
					keep("tie to step %d", st + 1);
					for (int k = heldStep + 1; k <= st && k < kSteps; k++)
						p.step[k].kind = ST_TIE;
					stepEdited = true;
					guide.say("STEP %d TIED TO %d", heldStep + 1, st + 1);
				}
				return;
			}
			if (c.shift) {
				// Shift + step: a soft note (velocity 40), or back to 100.
				Step& s = p.step[st];
				keep("velocity of step %d", st + 1);
				if (s.kind != ST_NOTE) {
					s.kind = ST_NOTE;
					s.degree = pen.degree;
					s.semi = pen.semi;
					s.octave = pen.octave;
					s.vel = static_cast<uint8_t>(kSoftVelocity);
				}
				else
					s.vel = static_cast<uint8_t>(s.vel == kSoftVelocity ? 100 : kSoftVelocity);
				cursor = st;
				guide.say("STEP %d VEL %d", st + 1, s.vel);
				return;
			}
			if (devPage == DP_ENV) {
				// PAS 3/4 ENV: a tap moves the cursor (its row on the encoders),
				// held = its ENV on any encoder; nothing written, nothing erased.
				heldStep = cursor = st;
				bendPageStep = -1;  // (lot2012 bend) the BEND page comes with the strip only
				heldTime = 0.f;
				stepEdited = true;
				stepCreated = false;
				char e[8];
				envText(p.step[st].env, e, sizeof(e));
				guide.say("STEP %d ENV %s", st + 1, e);
				return;
			}
			heldStep = cursor = st;
			bendPageStep = -1;  // (lot2012 bend) the BEND page comes with the strip only
			heldTime = 0.f;
			stepEdited = false;
			stepCreated = p.step[st].kind == ST_REST;
			chordStep = st;  // (lot1512 ondebasse) the first key now is the step's note
			chordKeysHeld = 0;
			if (stepCreated) {
				keep("step %d written", st + 1);
				Step& s = p.step[st];
				s.kind = ST_NOTE;
				s.degree = pen.degree;
				s.semi = pen.semi;
				s.octave = pen.octave;
				s.vel = static_cast<uint8_t>(clampi(vel, 1, 127) >= kAccentVelocity ? 100 : clampi(vel, 1, 127));
			}
			return;
		}
		// Rows 4-1: the keyboard (KEYS' layout): the pen, the step held, step record.
		int d = keysDegree(row, col);
		// (lot1512 ondebasse) VOICES POLY: a step held, the first key its note, the keys
		// after it (while it is held) its chord, up to three; a key of the chord again = out.
		if (polyVoices && heldStep >= 0 && chordStep == heldStep && chordKeysHeld > 0 && p.step[heldStep].kind == ST_NOTE) {
			const int semis = static_cast<int>(std::lround((keyPitch(c, d) - keyPitch(c, chordBaseDegree)) * 12.f));
			chordToggle(p.step[heldStep], semis, heldStep);
			keyDown(row * push::kPadCols + col, keyPitch(c, d), d, vel, c);
			return;
		}
		penFromKey(d, c);
		if (heldStep >= 0) {
			if (heldStep != chordStep) {
				chordStep = heldStep;
				chordKeysHeld = 0;
			}
			chordKeysHeld++;
			chordBaseDegree = d;
			keep("note of step %d", heldStep + 1);
			Step& s = p.step[heldStep];
			s.kind = ST_NOTE;
			s.degree = pen.degree;
			s.semi = pen.semi;
			s.octave = pen.octave;
			stepEdited = true;
		}
		else if (stepRecording(c)) {
			Step s;
			s.kind = ST_NOTE;
			s.degree = pen.degree;
			s.semi = pen.semi;
			s.octave = pen.octave;
			s.accent = accentLatch || vel >= kAccentVelocity;
			stepRecordWrite(s);
		}
		keyDown(row * push::kPadCols + col, keyPitch(c, d), d, vel, c);
	}

	// --- STEP RECORD: Record with the clock stopped, in STEP ---------------------------------
	bool stepRecording(const Context& c) const { return record && !c.running && mode == MODE_STEP; }
	/// `s` into the cursor's step, and the cursor to the next one.
	void stepRecordWrite(const Step& s) {
		int len = length();
		int st = clampi(cursor, 0, len - 1);
		if (!recKept) {
			keepPattern(selected, "step record in pattern %d", selected + 1);
			recKept = true;
		}
		editing().step[st] = s;
		cursor = (st + 1) % len;
		page = core::stepPage(cursor);
		follow = false;
	}

	void doublePattern() {
		Pattern& p = editing();
		if (2 * p.length > kSteps) {
			say("DOUBLE: 128 steps is the most");
			return;
		}
		keepPattern(selected, "pattern doubled");
		p.makeDouble();
		guide.say("DOUBLE: %d = %s", p.length, core::barsWord(p.length, rateClock.rate).t);
	}

	void quantizePattern() {
		keepPattern(selected, "micro-timing quantized");
		for (Step& s : editing().step)
			s.micro = 0;
		say("QUANTIZE: steps back on the grid");
	}

	/// MUTATE: a variation of the anchor with the seed, then the next seed.
	/// Shift (the panel's DICE): another seed only (the pattern is not touched).
	void mutatePress(bool reseed) {
		if (reseed) {
			mutateSeed = hash32(mutateSeed + 77u);
			guide.say("MUTATE: new dice %u", static_cast<unsigned>(mutateSeed % 1000u));
			return;
		}
		mutateKind(MK_ALL);
	}

	// --- MUTATE anchored (2026-11-03, Mutate.hpp) --------------------------------------------
	/// The line edited: its lane (0 = A's patterns, 1 = B's own) and its slot.
	int mutLane() const { return editingB() ? 1 : 0; }
	int mutSlot() const { return clampi(selected, 0, kUserPatterns); }
	/// The line edited is still what MUTATE wrote, over the anchor kept.
	bool anchorHeld() const { return varied(mutLane(), mutSlot()); }
	/// The style MUTATE hears in the anchor: the one GEN drew it in, else guessed.
	int mutateStyle() const {
		if (genTarget == editKey() || gen.style == GS_FREE)  // (2026-11-16) FREE: no genre guessed
			return gen.style;
		return guessStyle(anchorHeld() ? anchorLine[mutLane()][mutSlot()] : editing());
	}
	/// New, Shift + New + a pad of row 2, the panel: a mutation of kind `kind`,
	/// with the machine's seed and Mutate, then the next seed.
	void mutateKind(int kind) {
		// (2026-11-13) GEN's TARGET: SOUND = a light MUTATE of the two sounds
		// (the line stays), ALL = both (one entry of Undo).
		// (r2) KEEP: a sound kept, or the line, is left as it is.
		const bool line = gen.target != GT_SOUND && !keptLine();
		const bool snd = gen.target != GT_NOTES && !(keptSound(0) && keptSound(1));
		if (!line && !snd) {
			say("MUTATE: all kept (SEQ:GEN row 8)");
			return;
		}
		KeptSounds kept;
		if (!line) {
			keep("sound mutated");
			keptTake(kept);
			soundMutate(hash32(mutateSeed ^ 0x50D5u), knob[M_MUTATE]);
			filterMutate(hash32(mutateSeed ^ 0x46494Cu), knob[M_MUTATE]);  // (corrfiltres, M1)
			keptPut(kept);
			foldLevelBack();  // (corr2 rythme, R6)
			guide.say("MUTATE SOUND %d%%  Undo=back", static_cast<int>(std::lround(knob[M_MUTATE] * 100.f)));
			mutateSeed++;
			return;
		}
		mutateWith(kind, mutateSeed, -1, knob[M_MUTATE], nullptr);
		if (snd) {
			keptTake(kept);
			soundMutate(hash32(mutateSeed ^ 0x50D5u), knob[M_MUTATE]);
			filterMutate(hash32(mutateSeed ^ 0x46494Cu), knob[M_MUTATE]);  // (corrfiltres, M1)
			keptPut(kept);
			foldLevelBack();  // (corr2 rythme, R6)
		}
		mutateSeed++;
	}
	/// THE MUTATE OF THE MACHINE, callable from outside (the rack's MUTATE,
	/// Session): the line edited becomes a variation of its anchor (the line
	/// itself when it is no variation any more: the anchor taken now), of kind
	/// `kind` (MutKind), with the dice `seed`, in style `style` (GenStyle; -1 =
	/// the line's), as strong as `amount` (0..1). One entry of Undo,
	/// `undoLabel` (nullptr = "pattern mutated"). Audio thread: nothing
	/// allocated, no lock.
	/// (lot 24) A MUTATE of 40 % and over that left every attack in place (95 to 98 % of them stayed):
	/// one note at least starts a sixteenth earlier or later, the last half of the line first.
	static void mutateMoves(Pattern& now, const Pattern& was, const GenSettings& g, uint32_t seed, uint64_t bits, int len) {
		auto kindOf = [](const Pattern& p, int i) { return i >= p.length ? -1 : p.step[i].kind == ST_NOTE ? 1 : p.step[i].kind == ST_TIE ? 2 : 0; };
		const bool avoid = genKickMode(g) == GK_AVOID;
		int to = -1;
		const int i = core::genfresh::attackToMove([&](int k) { return kindOf(now, k); }, [&](int k) { return kindOf(was, k); }, clampi(now.length, 1, kSteps), seed,
		                                           [&](int k) { return avoid && genKickAt(bits, len, k); }, to);
		if (i < 0)
			return;
		const bool held = i + 1 < now.length && now.step[i + 1].kind == ST_TIE, before = i > 0 && now.step[i - 1].kind != ST_REST;
		const bool tied = now.step[to].kind == ST_TIE;
		now.step[to] = now.step[i];
		now.step[i] = Step();
		if (to < i ? held : (tied && before))
			now.step[i].kind = ST_TIE;  // earlier: the note still held to its end; later: the note before held up to it
	}
	void mutateWith(int kind, uint32_t seed, int style, float amount, const char* undoLabel) {
		kind = clampi(kind, 0, MK_COUNT - 1);
		int st = style >= 0 && style < GS_COUNT ? style : mutateStyle();
		keepPattern(selected, undoLabel ? undoLabel : "pattern mutated");
		const int l = mutLane(), p = mutSlot();
		Pattern& now = l ? bankB[p] : bank[p];  // editing()
		if (!anchorHeld()) {
			anchorLine[l][p] = now;
			mutMark[l][p].anchor = lineHash(now);
		}
		GenSettings g = gen;
		g.style = static_cast<uint8_t>(st);
		uint64_t bits;
		int len;
		kickForet = kickRead(bits, len);
		// (lot2012 mesure3) Not in 4/4: varied in 4/4 bars, projected back onto the meter's
		// (its cells the meter's beats, core/MeterGen.hpp); FILL keeps its last sixteenths.
		if (kind == MK_FILL || !core::metergen::mutateInMeter<kSteps>(now, anchorLine[l][p], bits, len, l ? &bank[p] : nullptr,
		                                                               [&](Pattern& o16, const Pattern& a16, uint64_t b16, int k16, const Pattern* part) {
			                                                               mutateLine(o16, a16, g, seed, amount, kind, b16, k16, part);
		                                                               }))
			mutateLine(now, anchorLine[l][p], g, seed, amount, kind, bits, len, l ? &bank[p] : nullptr);
		if (drawLaw >= kDrawLawPro && amount >= core::genfresh::kMoves && (kind == MK_ALL || kind == MK_RHYTHM))
			mutateMoves(now, anchorLine[l][p], g, seed, bits, len);  // (lot 24)
		mutMark[l][p].result = lineHash(now);
		int pct = static_cast<int>(std::lround(clampf(amount, 0.f, 1.f) * 100.f));
		if (kind == MK_ALL)
			guide.say("MUTATE %.8s %d%% Del+New=back", kGenStyleNames[g.style], pct);
		else
			guide.say("MUTATE %.9s %.8s %d%%", kMutKindNames[kind], kGenStyleNames[g.style], pct);
	}
	/// Delete + New, the panel's ANCHOR: the line edited back to its anchor, bit
	/// for bit (DUO and the chain stay). One entry of Undo.
	bool anchorBack() {
		if (!anchorHeld()) {
			say("ANCHOR: no variation here");
			return false;
		}
		const int l = mutLane(), p = mutSlot();
		Pattern& now = l ? bankB[p] : bank[p];  // editing()
		if (lineHash(now) == mutMark[l][p].anchor) {
			say("MUTATE: at the anchor already");
			return false;
		}
		keepPattern(selected, "back to the anchor");
		Pattern a = anchorLine[l][p];
		a.metaFrom(now);
		now = a;
		mutMark[l][p].result = lineHash(now);
		say("MUTATE: back to the anchor");
		return true;
	}
	/// THE GEN OF THE MACHINE, callable from outside (the rack's GEN, Session):
	/// a new line in the pattern edited with the dice `seed`, in style `style`
	/// (-1 = GEN's setting), by GEN's other settings; one entry of Undo,
	/// `undoLabel` (nullptr = "GEN: a new line"). Audio thread: nothing
	/// allocated, no lock.
	void genWith(uint32_t seed, int style, const char* undoLabel) {
		// (lot 0812C) the rule of the empty machine and of the style changed (charter, Ultime § 1)
		const bool withSound = genDrawsSound(style);
		keepPattern(selected, undoLabel ? undoLabel : "GEN: a new line");
		if (style >= 0)
			gen.style = static_cast<uint8_t>(clampi(style, 0, GS_COUNT - 1));
		genSeed = seed;
		genWriteNew(true);
		if (withSound)
			genSoundKept(genSeed);
		guide.say("GEN %.8s > P%d%s", kGenStyleNames[gen.style], selected == kLineSlot ? 0 : selected + 1, withSound ? " +SND" : "");
	}
	/// (lot 0812C, charter Ultime § 1) GEN's TARGET on NOTES draws the sound too
	/// on an EMPTY machine (the first GEN fills it all, as FORET, CANOPEE,
	/// BRUME, ROSEE), and when `style` (>= 0) is another style than the one
	/// chosen (Shift + New held + a pad, the rack's GEN). The same style again:
	/// the TARGET as it is.
	bool genDrawsSound(int style) const {
		if (gen.target != GT_NOTES || (keptSound(0) && keptSound(1)))
			return false;
		return machineEmpty() || (style >= 0 && clampi(style, 0, GS_COUNT - 1) != gen.style);
	}
	/// genSound, the sounds KEEP holds left as they are.
	void genSoundKept(uint32_t seed) {
		KeptSounds kept;
		keptTake(kept);
		genSound(seed);
		keptPut(kept);
		keptLevel(kept);
	}

	// --- GEN, the bass line generator (Generator.hpp) ---------------------------------------
	/// FORET's kick pattern (core::KickPattern, published within four seconds),
	/// else four to the floor; true = FORET's.
	bool kickRead(uint64_t& bits, int& len) const {
		// (lot 0812F, scenes) A GEN of the rack into a scene that does not play:
		// the kick of FORET's pattern of that scene, when FORET has published it.
		if (kickScene && core::KickPattern::get().readScene(bits, len))
			return true;
		if (core::KickPattern::get().read(frameNow, static_cast<int64_t>(4.f * sr), bits, len))
			return true;
		bits = kKickFourBits;
		len = 16;
		return false;
	}
	/// "KICK FORET AVOID", "KICK 4/4 WITH": where the kick comes from, what GEN does with it.
	void kickText(char* out, size_t size) const {
		static const char* const kMode[4] = {"", "AVOID", "WITH", "FREE"};
		std::snprintf(out, size, "KICK %s %s", kickForet ? "FORET" : "4/4", kMode[clampi(genKickMode(gen), 0, 3)]);
	}
	/// The line of seed genSeed into the pattern edited (its length kept).
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	void genWrite() {
		uint64_t bits;
		int len;
		kickForet = kickRead(bits, len);
		// DUO, B's line: drawn as an answer to A's (fewer notes where A has one).
		// (lot2012 mesure2b) Not in 4/4: drawn in 4/4 bars, projected onto the
		// meter's (core/MeterGen.hpp), a bar of 16 becoming a bar of the meter.
		if (!core::metergen::genInMeter<kSteps>(editing(), bits, len, editingB() ? &bank[selected] : nullptr,
		                                        [&](int l16, uint64_t b16, int k16, const Pattern* part) {
			                                        generate(editing(), gen, genSeed, l16, b16, k16, part, scaleNow, drawLaw >= kDrawLawPro);
		                                        })) {
			generate(editing(), gen, genSeed, length(), bits, len, editingB() ? &bank[selected] : nullptr, scaleNow, drawLaw >= kDrawLawPro);  // (lot 0812B) Core's scale
		}
		else if (!editingB() && genRollsTriplets(gen.style)) {
			// (lot2012 mesure3) 6/8, 12/8: the bass rolls in triplet eighths between the kicks
			const int spb = core::meter::stepsPerBar();
			const bool avoid = genKickMode(gen) == GK_AVOID;
			core::metergen::rollTriplets(editing(), gen.density / 100.f, genSeed, [&](int i) {
				return avoid && len > 0 && len % spb == 0 && ((bits >> (i % len)) & 1u);
			});
		}
		core::libertyLine(editing().step, length(), core::libertyDose(genLiberty, false), genSeed, -2, 2);  // (lot 1212 styles) LIBERTE (FREE had its own: no floor)
		genTarget = editKey();
		if (!isLeadStyle(gen.style))
			duckForKick(editing(), bits, len);  // (lot 0812B basse) a bass style's line (RACINE's)
	}
	/// (lot 0812B basse) The share of the kicks a line plays on (a note or a
	/// tie on the kick's sixteenth), 0..1; a line with no kick under it: 0.
	static float kickShare(const Pattern& p, uint64_t bits, int len) {
		int n = 0, on = 0;
		for (int i = 0; i < p.length && i < kSteps; i++)
			if (genKickAt(bits, len, i)) {
				n++;
				on += p.step[i].kind != ST_REST ? 1 : 0;
			}
		return n ? static_cast<float>(on) / static_cast<float>(n) : 0.f;
	}
	/// (lot 0812B basse) A line on the kick (half of its kicks or more, as
	/// TechRmbl: 74 % of its sub under the kick, 2.1 dB over it there) gets
	/// the DUCK deeper: SC Depth 0.8 (-16 dB under the kick, instead of the
	/// default's -8). Only where GEN writes a bass style's line (a
	/// patch of before keeps its SC Depth); a deeper one stays.
	static constexpr float kKickShareDuck = 0.5f, kDuckOnKick = 0.8f;
	void duckForKick(const Pattern& p, uint64_t bits, int len) {
		if (kickShare(p, bits, len) >= kKickShareDuck && knob[M_SCDEPTH] < kDuckOnKick)
			knob[M_SCDEPTH] = kDuckOnKick;
	}
	/// (lot 24) A NEW LINE IN AN EMPTY PATTERN takes 32 steps, 64 in the slow styles
	/// (core/GenFresh.hpp): one bar looped was all GEN ever wrote. Only where the length is still
	/// the bar nobody chose: `handLen` keeps the length last set by hand (a pattern's, A's and B's
	/// line); a line written keeps its own. B's line (DUO) takes A's length. A machine saved before
	/// (its drawLaw) draws as it did.
	uint8_t handLen[2][kUserPatterns + 1] = {};
	core::genfresh::Recent genRecent;
	void lengthByHand() { handLen[editingB() ? 1 : 0][clampi(selected, 0, kUserPatterns)] = editing().length; }
	void genFreshLength() {
		Pattern& p = editing();
		if (drawLaw < kDrawLawPro || !p.empty() || handLen[editingB() ? 1 : 0][clampi(selected, 0, kUserPatterns)] == p.length
		    || p.length != core::metergen::barLength(16, kSteps))
			return;
		if (editingB() && !bank[selected].empty())
			p.length = bank[selected].length;
		else
			p.length = static_cast<uint8_t>(core::metergen::barLength(16 * core::genfresh::bars(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]), kSteps));
	}
	/// (lot 24) A new line: genWrite() with genSeed, or with the first seed after it whose rhythm is
	/// none of the last four GENs'. `asked`: that seed and no other (a line played again).
	void genWriteNew(bool asked) {
		genFreshLength();
		if (drawLaw < kDrawLawPro) {
			genWrite();
			return;
		}
		auto kindOf = [&](int i) {
			const Pattern& p = editing();
			return i >= p.length ? -1 : p.step[i].kind == ST_NOTE ? 1 : p.step[i].kind == ST_TIE ? 2 : 0;
		};
		if (asked) {
			genWrite();
			genRecent.add(kindOf);
			return;
		}
		const float duckWas = knob[M_SCDEPTH];
		genRecent.draw(genSeed, [&](uint32_t s) {
			knob[M_SCDEPTH] = duckWas;  // of the line kept, not of the ones passed
			genSeed = s;
			genWrite();
		}, kindOf);
	}
	/// Shift + New (let go), the panel's GEN: a new line, a new seed; `style` >=
	/// 0 (Shift + New + a pad of the bottom row): that style first. Undo takes it back.
	void genNew(int style) {
		// (lot 0812F, scenes) The rack's target (NOTES / SOUND alone), else GEN's
		// TARGET; forced, NOTES draws no sound even in another style.
		const int tg = targetAsk >= 0 ? targetAsk : gen.target;
		const bool forced = targetAsk >= 0;
		targetAsk = -1;
		// (r2) KEEP: the line kept, or both sounds, are not drawn again.
		const bool line = tg != GT_SOUND && !keptLine();
		// (lot 0812C) an empty SPORE, or another style: the sound too (genDrawsSound)
		const bool snd = (tg != GT_NOTES && !(keptSound(0) && keptSound(1))) || (line && !forced && genDrawsSound(style));
		if (!line && !snd) {
			seedAsk = 0;
			say("GEN: all kept (SEQ:GEN row 8)");
			return;
		}
		keepPattern(selected, "GEN: a new line");
		if (style >= 0)
			gen.style = static_cast<uint8_t>(clampi(style, 0, GS_COUNT - 1));
		uint32_t& dice = line ? genSeed : soundSeed;
		const bool asked = seedAsk != 0;  // (lot 24)
		dice = seedAsk ? seedAsk : hash32((line ? genSeed : soundSeed ^ genSeed) + 0x9E3779B9u);
		seedAsk = 0;
		// (2026-11-13) GEN's TARGET: NOTES a line (as before), SOUND a sound of
		// the style (the line stays), ALL both.
		if (line)
			genWriteNew(asked);
		if (snd) {
			KeptSounds kept;
			keptTake(kept);
			genSound(dice);
			keptPut(kept);
			keptLevel(kept);
			if (!line) {
				guide.say("GEN %.8s > %.8s (Undo)", kGenStyleNames[gen.style], factory().p[clampi(sound, 0, factory().count - 1)].name);
				return;
			}
		}
		const char* k = snd ? "+SND" : kickForet ? "KICK FORET" : "KICK 4/4";  // (corrjeu) the kick answered, whole; or the sound drawn too
		if (editingB())
			guide.say("GEN %.8s>B%d %s Undo", kGenStyleNames[gen.style], selected + 1, k);
		else
			guide.say("GEN %.8s>P%d %s Undo", kGenStyleNames[gen.style], selected == kLineSlot ? 0 : selected + 1, k);
	}
	/// A setting of GEN to `v` (in its own units); the line GEN wrote last, if
	/// it is the pattern edited, re-shaped with the same seed.
	void genSet(int x, int v) {
		GenSettings was = gen;
		switch (x) {
			case X_GSTYLE: gen.style = static_cast<uint8_t>(clampi(v, 0, GS_COUNT - 1)); break;
			case X_GDENSITY: gen.density = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case X_GACCENTS: gen.accents = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case X_GSLIDES: gen.slides = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case X_GRANGE: gen.range = static_cast<uint8_t>(clampi(v, 0, kGenRangeMax)); break;
			case X_GSWING: gen.swing = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case X_GKICK: gen.kick = static_cast<uint8_t>(clampi(v, 0, GK_COUNT - 1)); break;
			default: return;
		}
		if (gen == was)
			return;
		if (genTarget == editKey())
			genWrite();
		else
			guide.say("GEN %.8s: Shift+New=new line", kGenStyleNames[gen.style]);
	}
	int genValue(int x) const {
		switch (x) {
			case X_GSTYLE: return gen.style;
			case X_GDENSITY: return gen.density;
			case X_GACCENTS: return gen.accents;
			case X_GSLIDES: return gen.slides;
			case X_GRANGE: return gen.range;
			case X_GSWING: return gen.swing;
			case X_GKICK: return gen.kick;
			default: return 0;
		}
	}
	/// An encoder of PAS 2/2 GEN: one entry of Undo a gesture (the line re-shaped with it).
	void genTurn(int x, int delta, bool fine) {
		keepGesture(700 + x, "GEN setting");
		int v = genValue(x);
		if (x == X_GSTYLE) {
			// (2026-11-16) in the order of the pads of Track; (familles) by genre: PSY, HARD,
			// ACID, CLUB..., Shift = the next one.
			v = core::families::styleTurn(kGenStyleNames, kGenStylePads, clampi(v, 0, GS_COUNT - 1), delta, fine);
			guide.say("STYLE %s: %.10s", core::families::styleFamily(kGenStyleNames[v]), kGenStyleNames[v]);
		}
		else if (x == X_GRANGE || x == X_GKICK)
			v = machine::nudgeStepped(v, delta, 0, static_cast<int>(extraMax(x)));
		else
			v += delta * (fine ? 1 : 2);
		genSet(x, v);
	}

	// --- patterns, lines --------------------------------------------------------------------
	/// A pattern asked for (the Patterns view, Push Session): its scene.
	void choosePattern(int p, const Context& c) { sceneGo(p, false, c); }
	bool sceneUsed(int i) const { return sceneSound[i] || !bank[i].empty(); }
	/// (patterns32) How many scenes the patch lists: the eight of before always,
	/// more only up to the last that holds something (a light patch).
	int savedScenes() const {
		int n = 8;
		for (int i = 8; i < kUserPatterns; i++)
			if (sceneUsed(i) || handSound[i] || !bankB[i].empty() || varUsed[i] || i == scene || i == selected || i == lastUser
			    || i == player.playing || i == genTarget || i + kLaneB == genTarget || varied(0, i) || varied(1, i))
				n = i + 1;
		return n;
	}
	void launchLine(int i, const Context& c) {
		if (i < 0 || i >= kLineCount)
			return;
		seqOn = true;
		if (!c.running) {
			bank[kLineSlot] = linePattern(i);
			line = i;
			player.playing = kLineSlot;
			player.queued = -1;
			selected = kLineSlot;
		}
		else
			pendingLine = i;
		guide.say("LINE: %s (%s)", kLines[i].name, kLines[i].style);
	}
	void stopLine() {
		pendingLine = -1;
		if (player.playing == kLineSlot || line >= 0) {
			line = -1;
			player.queued = -1;
			player.playing = lastUser;
			selected = lastUser;
			say("LINE: stopped, back to the pattern");
		}
	}
	void copyLine() {
		if (line < 0) {
			say("COPY: no line plays");
			return;
		}
		keepPattern(lastUser, "line into pattern %d", lastUser + 1);
		if (genTarget == lastUser)
			genTarget = -1;
		const char* name = kLines[line].name;
		Pattern copied = bank[kLineSlot];
		copied.metaFrom(bank[lastUser]);  // DUO and the chain stay the pattern's
		bank[lastUser] = copied;
		player.playing = lastUser;
		selected = lastUser;
		line = -1;
		mode = MODE_STEP;
		guide.say("COPY: %s is pattern %s", name, session::sceneTag(lastUser));
	}

	// --- (reanalyse 4, manques) CAPTURE -------------------------------------------------
	/// A key with Record off, the clock running: kept with its step (as recordKey would write it).
	/// (relecture) VOICES POLY: a key `volts` over the note of the step, into its chord (four notes at most).
	static void chordWrite(Step& s, float volts) {
		const int semis = clampi(static_cast<int>(std::lround(volts * 12.f)), -24, 24);
		if (semis == 0)
			return;
		for (int k = 0; k < 3; k++)
			if (s.chord[k] == semis)
				return;
		for (int k = 0; k < 3; k++)
			if (s.chord[k] == 0) {
				s.chord[k] = static_cast<int8_t>(semis);
				return;
			}
	}
	int recChordStep = -1, recChordPattern = -1, recChordPad = -1;  // the step the last key wrote (Record, POLY)
	float recChordBase = 0.f;
	/// `polyKey`: the key's pad with VOICES on POLY, else -1.
	void capKeep(const KeyAt& at, bool accent, int polyKey = -1) {
		bool b = duoNow() && edit == 1;
		const Player& pl = b ? playerB : player;
		if (pl.stepNow < 0 || lastTick < 0)
			return;
		const Pattern& pat = b ? bankB[player.playing] : bank[player.playing];
		int len = clampi(pat.length, 1, kSteps);
		CapKey& k = capKeys[capHead];
		k.tick = lastTick;
		k.step = static_cast<int8_t>((ticksInStep < machine::kHalfStep ? pl.stepNow : pl.stepNow + 1) % len);
		k.degree = static_cast<int8_t>(at.degree);
		k.octave = static_cast<int8_t>(at.octave);
		k.semi = static_cast<int8_t>(at.semi);
		k.accent = accent;
		k.b = b;
		k.more = false;
		k.pitch = polyKey >= 0 ? key[polyKey].pitch : 0.f;
		if (polyKey >= 0 && !b)  // (B's line has no chord)
			for (int o = 0; o < push::kPadCount; o++)
				if (o != polyKey && key[o].down)
					k.more = true;
		capHead = (capHead + 1) % kCapKeys;
		if (capCount < kCapKeys)
			capCount++;
	}
	/// Shift + Record: the keys of the last pass (the pattern's length, up to
	/// now) written into the pattern that plays, one entry of Undo.
	void captureKeys(const Context& c) {
		if (!c.running || lastTick < 0) {
			say("CAPTURE: play, then Shift+Rec");
			return;
		}
		int p = player.playing;
		int written = 0;
		bool kept = false;
		int chordAt = -1;  // (relecture) the step the key before wrote, its time, its pitch
		int64_t chordTick = 0;
		float chordBase = 0.f;
		for (int i = 0; i < capCount; i++) {
			const CapKey& k = capKeys[(capHead - capCount + i + kCapKeys) % kCapKeys];
			Pattern& pat = k.b ? bankB[p] : bank[p];
			int len = clampi(pat.length, 1, kSteps);
			if (k.tick > lastTick || k.tick < lastTick - static_cast<int64_t>(len) * machine::kTicksPerStep || k.step >= len)
				continue;
			if (!kept) {
				keepPattern(p, "capture in pattern %d", p + 1);
				kept = true;
			}
			if (k.more && k.step == chordAt && k.tick - chordTick < machine::kTicksPerStep) {
				chordWrite(pat.step[k.step], k.pitch - chordBase);
				written++;
				continue;
			}
			chordAt = k.b ? -1 : k.step;
			chordTick = k.tick;
			chordBase = k.pitch;
			Step s;
			s.kind = ST_NOTE;
			s.degree = k.degree;
			s.octave = k.octave;
			s.semi = k.semi;
			s.accent = k.accent;
			pat.step[k.step] = s;
			written++;
		}
		capCount = 0;
		if (written)
			guide.say("CAPTURE: %d notes written", written);
		else
			say("CAPTURE: nothing played lately");
	}

	// --- Record --------------------------------------------------------------------
	void recordKey(const KeyAt& at, bool over, bool accent, int vel = 100, int polyKey = -1) {

		// DUO, B edited: the keys are written into B's line.
		bool b = duoNow() && edit == 1;
		const Player& pl = b ? playerB : player;
		if (pl.stepNow < 0)
			return;
		int p = player.playing;
		Pattern& pat = b ? bankB[p] : bank[p];
		if (!recKept) {
			keepPattern(p, "recording in pattern %d", p + 1);
			recKept = true;
		}
		if (takeArmed) {  // (2026-11-22) an empty pattern: a take over the longest span
			takeArmed = false;
			if (pat.empty() && p >= 0 && p < kUserPatterns) {
				take = true;
				takeWrapped = false;
				takeB = b;
				takePattern = p;
				takeFirst = takeLast = -1;
				takeLenBefore = pat.length;
				pat.length = static_cast<uint8_t>(core::takeStartLength(core::meter::stepsPerBar(), kSteps));  // (v1 coherence) one bar, then it grows
			}
		}
		int len = clampi(pat.length, 1, kSteps);
		int st = (ticksInStep < machine::kHalfStep ? pl.stepNow : pl.stepNow + 1) % len;
		if (take && p == takePattern && b == takeB && pl.sixteenthNow >= pl.passStart) {
			// (v1 coherence) The loop follows the bars played (core/RecTake.hpp):
			// the note's place from the start of the pass, the loop grown past it.
			int64_t a = pl.sixteenthNow - pl.passStart + (ticksInStep < machine::kHalfStep ? 0 : 1);
			if (takeFirst < 0 || a < takeFirst)
				takeFirst = static_cast<int>(a);
			if (a > takeLast)
				takeLast = static_cast<int>(a);
			int grown = core::takeLoopLength(takeFirst, takeLast, core::meter::stepsPerBar(), kSteps, len);
			for (int i = len; i < grown; i++)
				pat.step[i] = pat.step[i % len];  // what was heard there stays
			pat.length = static_cast<uint8_t>(grown);
			len = grown;
			st = static_cast<int>(a % len);
		}
		// (relecture) VOICES POLY: a key more, the one that wrote this step still held = its chord
		if (polyKey >= 0 && !b && st == recChordStep && p == recChordPattern && recChordPad != polyKey && recChordPad >= 0 && key[recChordPad].down
		    && pat.step[st].kind == ST_NOTE) {
			chordWrite(pat.step[st], key[polyKey].pitch - recChordBase);
			return;
		}
		recChordStep = polyKey >= 0 && !b ? st : -1;
		recChordPattern = p;
		recChordPad = polyKey;
		recChordBase = polyKey >= 0 ? key[polyKey].pitch : 0.f;
		if (over && recNoteStep >= 0 && recNoteStep != st)
			pat.step[recNoteStep].slide = 1;
		Step s;
		s.kind = ST_NOTE;
		s.degree = static_cast<int8_t>(at.degree);
		s.octave = static_cast<int8_t>(at.octave);
		s.semi = static_cast<int8_t>(at.semi);
		s.accent = accent;
		// (lot 2012, record) its velocity, as a step written by a pad (above the
		// accent's: 100, the accent says the rest)
		vel = clampi(vel, 1, 127);
		s.vel = static_cast<uint8_t>(vel >= kAccentVelocity ? 100 : vel);
		recOnPos = pl.sixteenthNow * machine::kTicksPerStep + ticksInStep;
		recSkipStep = ticksInStep < machine::kHalfStep ? -1 : st;
		recSkipB = b;
		recSkipSixteenth = pl.sixteenthNow + 1;
		// (2026-11-22) its micro-timing when it comes late in the step (a key
		// early is the next step, on time: the steps only play late).
		if (ticksInStep < machine::kHalfStep)
			s.micro = static_cast<int8_t>(clampi(ticksInStep * 24 / machine::kTicksPerStep, 0, 12));
		pat.step[st] = s;
		recNoteStep = st;
	}
	/// (2026-11-22) Record off: a take gets the bars it touched (1, 2, 4),
	/// what lies beyond folded onto it. True: a take ended (said).
	bool takeEnd() {
		takeArmed = false;
		if (!take)
			return false;
		take = false;
		if (takePattern < 0 || takePattern >= kUserPatterns)
			return false;
		Pattern& pat = takeB ? bankB[takePattern] : bank[takePattern];
		if (takeFirst < 0) {
			pat.length = static_cast<uint8_t>(takeLenBefore);
			return false;
		}
		// (lot 1212, longueurs) FREE takes (Fixed Length + Record): the take ends
		// on the press, to the step (core/RecTake.hpp), what was heard folded in.
		const Player& pl = takeB ? playerB : player;
		if (takeFree && player.playing == takePattern && pl.sixteenthNow >= pl.passStart) {
			const int grown = clampi(pat.length, 1, kSteps);
			const int64_t off = pl.sixteenthNow - pl.passStart + (ticksInStep < machine::kHalfStep ? 0 : 1);
			const int len = core::takeFreeLength(takeFirst, off, core::meter::stepsPerBar(), kSteps);
			if (len > 0) {
				core::takeFreeFold(pat.step, takeScratch, grown, core::takeFreeBase(takeFirst, core::meter::stepsPerBar()), len, Step());
				pat.length = static_cast<uint8_t>(len);
				guide.say("RECORD: %d steps (free)", len);
				return true;
			}
		}
		// (v1 coherence) The loop grew with the notes: its length is the take's.
		const int l = clampi(pat.length, 1, kSteps);
		const int bars = l / std::max(1, static_cast<int>(core::meter::stepsPerBar()));
		guide.say("RECORD: %d steps, %d bar%s", l, bars, bars > 1 ? "s" : "");
		return true;
	}
	Step takeScratch[kSteps];  // (lot 1212) the fold of a FREE take (not on the audio thread's stack)
	/// (lot 2012, record) The key recorded let go within its step (no tie after
	/// it): its length becomes the step's gate (5..100 % of the step).
	void recordGate() {
		if (!record || recNoteStep < 0 || recOnPos < 0)
			return;
		const bool b = duoNow() && edit == 1;
		const Player& pl = b ? playerB : player;
		Pattern& pat = b ? bankB[player.playing] : bank[player.playing];
		const int len = clampi(pat.length, 1, kSteps);
		if (recNoteStep >= len || pat.step[recNoteStep].kind != ST_NOTE || pat.step[(recNoteStep + 1) % len].kind == ST_TIE)
			return;
		const int64_t dur = pl.sixteenthNow * machine::kTicksPerStep + ticksInStep - recOnPos;
		if (dur < 0 || dur >= machine::kTicksPerStep)
			return;  // a whole step or more: the machine's Gate, as before
		pat.step[recNoteStep].gate = static_cast<uint8_t>(clampi(static_cast<int>((dur * 100 + machine::kTicksPerStep / 2) / machine::kTicksPerStep), 5, 100));
		recOnPos = -1;
	}
	void recordTie(int st) {
		bool b = duoNow() && edit == 1;  // DUO, B edited: B's line
		if (b)
			st = playerB.stepNow;
		if (!record || recNoteStep < 0 || st < 0 || st == recNoteStep || sounding < 0)
			return;
		(b ? bankB : bank)[player.playing].step[st].kind = ST_TIE;
	}

	// --- encoders ----------------------------------------------------------------------
	/// (v10) Family or Filter turned by the hand: the level heard before stays
	/// (GenMatch, as a GEN SOUND does). v8: turning Family after a GEN moved the
	/// level over 18 LU (PLONK -27.0 .. PPG -9.0 LUFS), Filter over 23 LU (HP 24
	/// -39.8 .. BELGRAD -16.7). A Level turned by the hand stops it, as before.
	bool levelFollowsHand(int id) const {
		return id == soundId(0, S_FAMILY) || id == soundId(1, S_FAMILY) || id == soundId(0, S_FILTER) || id == soundId(1, S_FILTER);
	}
	/// (2026-12-24, familles) A stepped setting turned: the engine by its groups (kBodyTable),
	/// a long list (the filters) by its families, else one position a turn event.
	int listTurn(int id, int now, int delta, bool family) const {
		const Spec& s = spec(id);
		if (id == soundId(0, S_FAMILY) || id == soundId(1, S_FAMILY))
			return core::families::turn(kBodyTable.list(), clampi(now, 0, F_COUNT - 1), delta, family);
		int to = now;
		if (s.min == 0.f && core::families::stepsTurn(s.steps, to, delta, family))
			return to;
		return machine::nudgeStepped(now, delta, static_cast<int>(s.min), static_cast<int>(s.max));
	}
	/// The group of a list's value, line 1 of its column; nullptr: the setting's own name.
	const char* listFamily(int id, float v) const {
		const int snd = id == soundId(0, S_FAMILY) || id == soundId(0, S_FILTER) ? 0 : id == soundId(1, S_FAMILY) || id == soundId(1, S_FILTER) ? 1 : -1;
		if (snd < 0)
			return nullptr;
		if (id == soundId(snd, S_FAMILY))
			return kBodyTable.list().name(static_cast<int>(std::lround(v)));
		return ownFilter(snd) ? nullptr : core::families::stepsFamily(kFilterSteps, static_cast<int>(std::lround(v)));
	}
	void sayList(int id, float v) {
		const char* fam = listFamily(id, v);
		if (!fam)
			return;
		char w[24];
		core::deviceStepName(spec(id).steps, static_cast<int>(std::lround(v)), w, sizeof(w));
		guide.say("%c %s: %s", soundOfId(id) ? 'B' : 'A', fam, w);
	}
	/// (relecture) FAMILY of sound `snd` turned by the hand, from family `was`: the NATIVE settings
	/// are offsets of each family's own (Natives.hpp), another family read them as its own (an
	/// oscillator 2 ten half tones low). The new one starts from its own values, or takes back
	/// those it had if the hand turns back onto it. Not in the patch.
	float natMemo[2][F_COUNT][kNatMax] = {};
	bool natMemoOn[2][F_COUNT] = {};
	int natFam[2] = {-1, -1};  // the family the hand turned to last
	void natForget() {
		natFam[0] = natFam[1] = -1;
	}
	/// (lot 24) Nothing heard yet (the follower of a turned Family has no level to keep): the Level and the
	/// Body Lvl of the family's opening (Patches.hpp openLevel), when nobody turned them.
	void openLevelTaken(int snd, int was, int now) {
		if (drawLaw < kDrawLawPro || genMatch.on || genMatch.heard >= 20)
			return;
		float* k = knob + soundId(snd, 0);
		float a[kSoundParams] = {}, b[kSoundParams] = {}, c[kSoundParams];
		a[S_LEVEL] = b[S_LEVEL] = spec(S_LEVEL).def;
		a[S_BODYLVL] = b[S_BODYLVL] = spec(S_BODYLVL).def;
		std::memcpy(c, a, sizeof(c));
		openLevel(was, c);  // (FAM INIT)
		openLevel(was, a, true);
		openLevel(now, b, true);
		auto at = [k](float l, float y) { return std::fabs(k[S_LEVEL] - l) < 1e-3f && std::fabs(k[S_BODYLVL] - y) < 1e-3f; };
		if (at(a[S_LEVEL], a[S_BODYLVL]) || at(c[S_LEVEL], c[S_BODYLVL]) || at(spec(S_LEVEL).def, spec(S_BODYLVL).def)) {
			k[S_LEVEL] = b[S_LEVEL];
			k[S_BODYLVL] = b[S_BODYLVL];
		}
	}
	void natFamily(int snd, int was) {
		const int now = familyOf(snd);
		if (now == was || was < 0 || was >= F_COUNT || now < 0 || now >= F_COUNT)
			return;
		if (std::fabs(son.fmx[snd][FX_VVOL] - velFreshOf(was)) < 1e-3f)  // (lot 24) VEL>VOL not turned: the new family's
			velFresh(snd);
		if (natFam[snd] != was)  // another sound came since
			for (bool& on : natMemoOn[snd])
				on = false;
		std::memcpy(natMemo[snd][was], son.nat[snd], sizeof(son.nat[snd]));
		natMemoOn[snd][was] = true;
		if (natMemoOn[snd][now])
			std::memcpy(son.nat[snd], natMemo[snd][now], sizeof(son.nat[snd]));
		else
			std::memset(son.nat[snd], 0, sizeof(son.nat[snd]));
		natFam[snd] = now;
		openLevelTaken(snd, was, now);  // (lot 24)
	}
	/// FAM INIT: the NATIVE settings of the family, and ONDE's sound, from their start too.
	void natFresh(int snd) {
		velFresh(snd);  // (lot 24)
		std::memset(son.nat[snd], 0, sizeof(son.nat[snd]));
		if (familyOf(snd) == F_ONDE) {
			std::memset(son.ond[snd], 0, sizeof(son.ond[snd]));
			son.ond[snd][onde::P_SHAPES] = onde::bass::offsetOf(onde::P_SHAPES, 1.f);
		}
	}
	/// What valueTextIn() has to know besides the knobs: LFO+ FAST of A, B (bits 0, 1), FILTER of the list (bits 2, 3).
	int shownBits() const { return (son.lfoFast(0) ? 1 : 0) | (son.lfoFast(1) ? 2 : 0) | (son.fmx[0][FX_OWNF] >= 0.5f ? 4 : 0) | (son.fmx[1][FX_OWNF] >= 0.5f ? 8 : 0); }
	/// (29/12) The filter of sound `snd` is the voice's own (FILTER: ITS OWN).
	bool ownFilter(int snd) const { return wholeVoice(familyOf(snd)) && son.fmx[snd & 1][FX_OWNF] < 0.5f; }
	void handLevelFollow() { genMatch.start(knob, son.trimDb); }  // the level heard before stays
	/// (29/12) What of a whole voice of family `f` keeps setting `local` from being read while it is ITS OWN: FX_OWNE, FX_OWNF, FX_OWNK, or -1.
	static int openerOf(int f, int local) {
		if (!wholeVoice(f))
			return -1;
		if (local == S_FILTER)
			return FX_OWNF;
		if (local == S_KEYTRK)
			return f == F_ACID || f == F_BOARD || f == F_DUB ? static_cast<int>(FX_OWNK) : -1;
		if (!ownEnvelope(f))
			return -1;
		const bool v303 = f == F_ACID || f == F_BOARD || f == F_DEVIL;
		bool shut = false;
		switch (local) {
			case S_FATTACK: shut = v303 || f == F_SH101; break;
			case S_FSUSTAIN: shut = true; break;
			case S_DECAY: shut = f == F_SH101; break;
			case S_ADECAY: shut = f == F_ACID || f == F_BOARD || f == F_DUB; break;
			case S_SUSTAIN:
			case S_RELEASE: shut = v303; break;
			default: break;
		}
		return shut ? static_cast<int>(FX_OWNE) : -1;
	}
	/// The same for sound `snd` as it plays now: -1 when it reads it already.
	int closedBy(int snd, int local) const {
		const int k = openerOf(familyOf(snd), local);
		return k < 0 || son.fmx[snd & 1][k] >= 0.5f || (k == FX_OWNK && !ownFilter(snd)) ? -1 : k;
	}
	/// (29/12) The hand on a setting a whole voice did not read: the voice opens to it, and it is said. True: it just did.
	bool voiceOpens(int id) {
		const int snd = id >= 0 && id < kParamCount ? soundOfId(id) : -1;
		if (snd < 0 || snd > 1)
			return false;
		const int k = closedBy(snd, localOfId(id));
		if (k < 0)
			return false;
		son.fmx[snd][k] = 1.f;
		if (k == FX_OWNF)
			handLevelFollow();
		guide.say(k == FX_OWNE ? "%c ENVELOPE: FULL" : k == FX_OWNF ? "%c FILTER: FROM THE LIST" : "%c KEY TRACK: ON", snd ? 'B' : 'A');
		return true;
	}
	/// (29/12) A step's lock of a setting the voice does not read: that step alone opens to it (a lock of ENVELOPE, FILTER or
	/// KEY beside it), the sound stays as it is.
	void stepOpens(Step& s, int id) {
		const int snd = id >= 0 && id < kParamCount ? soundOfId(id) : -1;
		const int k = snd == 0 || snd == 1 ? closedBy(snd, localOfId(id)) : -1;
		if (k < 0)
			return;
		const int y = yFmx(snd, k), l = s.lockOf(yLockId(y));
		if (l >= 0 && yLockValue(y, s.lock[l], yNow(y)) >= 0.5f)
			return;
		if (!s.setLock(yLockId(y), yLockNorm(y, 1.f)))
			say("LOCKS: eight on this step already");
		else
			guide.say(k == FX_OWNE ? "%c ENVELOPE: FULL, this step" : k == FX_OWNF ? "%c FILTER: LIST, this step" : "%c KEY TRACK: ON, this step", snd ? 'B' : 'A');
	}
	/// The last of those locks taken off step `s`: what stepOpens() put goes with it.
	void stepCloses(Step& s, int id) {
		const int snd = id >= 0 && id < kParamCount ? soundOfId(id) : -1;
		const int k = snd == 0 || snd == 1 ? openerOf(familyOf(snd), localOfId(id)) : -1;
		if (k < 0 || son.fmx[snd][k] >= 0.5f)
			return;
		for (const Lock& o : s.lock)
			if (o.param >= 0 && o.param < kParamCount && soundOfId(o.param) == snd && openerOf(familyOf(snd), localOfId(o.param)) == k)
				return;
		if (const int l = s.lockOf(yLockId(yFmx(snd, k))); l >= 0)
			s.lock[l] = Lock(), s.lockCond[l] = 0;
	}
	void nudgeParam(int id, int delta, bool fine) {
		const Spec& s = spec(id);
		if (const int snd = id == soundId(0, S_FILTER) ? 0 : id == soundId(1, S_FILTER) ? 1 : -1; snd >= 0 && wholeVoice(familyOf(snd))) {
			// (29/12) ITS OWN stands before the first filter of the list
			if (ownFilter(snd)) {
				if (delta > 0) {
					voiceOpens(id);
					knob[id] = 0.f;
					sayList(id, 0.f);
				}
				return;
			}
			if (delta < 0 && position(knob, id) == 0) {
				son.fmx[snd][FX_OWNF] = 0.f;
				handLevelFollow();
				guide.say("%c FILTER: ITS OWN", snd ? 'B' : 'A');
				return;
			}
		}
		voiceOpens(id);
		const float was = knob[id];
		const int famSnd = id == soundId(0, S_FAMILY) ? 0 : id == soundId(1, S_FAMILY) ? 1 : -1;
		if (stepped(id)) {
			knob[id] = static_cast<float>(listTurn(id, position(knob, id), delta, fine));
			sayList(id, knob[id]);
		}
		else {
			machine::KnobDef k{"", s.min, s.max, s.def, false};
			knob[id] = machine::nudge(k, knob[id], delta, fine);
		}
		if (famSnd >= 0)
			natFamily(famSnd, static_cast<int>(std::lround(was)));
		if (levelFollowsHand(id) && knob[id] != was)
			genMatch.start(knob, son.trimDb);  // (v10) the Filter
	}

	// --- (lot 1512, verrous) a condition by lock ----------------------------------------
	int condTurn = 0;  // the encoder's turn while Fixed Length and a step are held (0: none)
	/// The name of lock `id` (a param, the dose, an X / insert / Y setting, RATCH, VEL).
	const char* lockName(int id) const {
		if (id == kLockRatch)
			return "RATCH";
		if (id == kLockVel)
			return "VEL";
		if (id == spore::kLockBend)  // (lot2012 bend)
			return "BEND";
		if (id == kDoseRef)
			return "Dose";
		if (int x = xOfLock(id); x >= 0)
			return xInfo(x).name;
		if (int m = insOfLock(id); m >= 0) {
			const int k = core::insertSpec(ins.s.fx).main[m];
			return k >= 0 ? core::insertSpec(ins.s.fx).p[k].name : "Insert";
		}
		if (int y = yOfLock(id); y >= 0)
			return yName(y);
		return id >= 0 && id < kParamCount ? spec(id).name : "?";
	}
	/// Fixed Length held + the step held + the encoder of setting `id`: the
	/// condition of its lock (the list of COND: ALWAYS 1:2 ... !PRE 1:5 ... 8:8).
	/// No lock of it on the step: nothing (turn the encoder first).
	void lockCondTurn(int id, int delta) {
		if (heldStep < 0)
			return;
		Step& s = editing().step[heldStep];
		const int l = s.lockOf(id);
		if (l < 0) {
			guide.say("%.8s: no lock (turn first)", lockName(id));
			return;
		}
		stepEdited = true;
		keepGesture(990, "condition of a lock");
		s.lockCond[l] = static_cast<uint8_t>(clampi(s.lockCond[l] + (delta > 0 ? 1 : -1), 0, C_COUNT - 1));
		guide.say("STEP %d %.8s: %s", heldStep + 1, lockName(id), s.lockCond[l] == C_ALWAYS ? "always" : kCondNames[s.lockCond[l]]);
	}
	/// Fixed Length held + the step held + VEL / RATCH: the step's velocity /
	/// ratchet as a lock with a condition (out of ALWAYS: the step's own moves into
	/// the lock, the step back to 100 / x1; back to ALWAYS: the step's own again).
	void attrCondTurn(int attr, int delta) {
		if (attr != core::SA_VEL && attr != core::SA_RATCH) {
			guide.say("FixLen+enc: VEL RATCH, a lock");
			return;
		}
		Step& s = editing().step[heldStep];
		const bool ratch = attr == core::SA_RATCH;
		const int id = ratch ? kLockRatch : kLockVel;
		int l = s.lockOf(id);
		const int now = l >= 0 ? static_cast<int>(s.lockCond[l]) : static_cast<int>(C_ALWAYS);
		const int to = clampi(now + (delta > 0 ? 1 : -1), 0, C_COUNT - 1);
		if (to == now)
			return;
		stepEdited = true;
		keepGesture(990, "condition of a lock");
		if (to == C_ALWAYS) {
			(ratch ? s.ratchet : s.vel) = s.lock[l].value;
			s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
			s.lockCond[l] = C_ALWAYS;
		}
		else {
			if (l < 0) {
				if (!s.setPseudo(id, ratch ? s.ratchet : s.vel)) {
					say("LOCKS: eight on this step already");
					return;
				}
				l = s.lockOf(id);
				if (ratch)
					s.ratchet = 1;
				else
					s.vel = 100;
			}
			s.lockCond[l] = static_cast<uint8_t>(to);
		}
		char t[16];
		pseudoText(s, id, t, sizeof(t));
		guide.say("STEP %d %s: %s", heldStep + 1, ratch ? "RATCH" : "VEL", t[0] ? t : "always");
	}
	/// A pseudo lock as the display says it: "x4 2:2", "v127 4:4" ("" = none).
	static void pseudoText(const Step& s, int id, char* out, size_t size) {
		const int l = s.lockOf(id);
		if (l < 0) {
			out[0] = 0;
			return;
		}
		std::snprintf(out, size, "%s%d %s", id == kLockRatch ? "x" : "v", static_cast<int>(s.lock[l].value), kCondNames[clampi(s.lockCond[l], 0, C_COUNT - 1)]);
	}
	/// The lock encoder `i` reaches on the page shown with the step held (-1: none).
	int encoderLock(int i) const {
		if (bendPageOn())  // (lot2012 bend) the BEND page: its lock (line 4 under encoder 1)
			return i == 0 ? spore::kLockBend : -1;
		if (devPage == DP_STEP || !paged())
			return i == core::SA_VEL ? kLockVel : i == core::SA_RATCH ? kLockRatch : -1;
		if (devPage == DP_LFOPLUS)
			return i < LP_COUNT ? xLockId(xIndex(lfoPlusRef(edit, i))) : i == kLfoFastEnc ? yLockId(yFmx(edit, FX_FAST)) : -1;
		if (devPage == DP_AMPPITCH) {  // (lot 7)
			const int r = ampPitchRef(edit, i);
			return r < 0 ? -1 : yIndex(r) >= 0 ? yLockId(yIndex(r)) : xLockId(xIndex(r));
		}
		if (devPage == DP_AMPMOD && !ondeShown())
			return ampNat(i) >= 0 ? yLockId(yNat(edit, ampNat(i))) : -1;
		if (devPage == DP_SUBPLUS)
			return i < SX_COUNT ? xLockId(xIndex(subXRef(edit, i))) : -1;
		if (devPage == DP_FM)
			return i < FS_COUNT ? yLockId(yFm(edit, i)) : i < kFmxEnc0 + FX_FAST ? yLockId(yFmx(edit, i - kFmxEnc0)) : -1;
		if (devPage == DP_FOLD)
			return i < kFoldPageSlots ? yLockId(yFmx(edit, foldPageSlot(i))) : -1;
		if (devPage == DP_AMPFILT && i == kVelVolEnc)  // (lot 24)
			return yLockId(yFmx(edit, FX_VVOL));
		if (devPage == DP_XMOD)  // (lot2012 basses)
			return i < kXmSlots ? yLockId(yFmx(edit, FX_XMODE + i)) : -1;
		if (devPage == DP_LAYER) {
			const int y = i == kLayerEnc ? 0 : i == kSubKeyEnc ? 1 : i < natCount(familyOf(edit)) ? yNat(edit, i) : -1;
			return y >= 0 ? yLockId(y) : -1;
		}
		if (cvPage() || devPage == DP_TABLE || devPage == DP_MATRIX || devPage == DP_ENV || devPage == DP_CLIP)
			return -1;
		const int sn = sonSlotOf(devPage, i, dynShow);
		if (sn == SN_SENDA || sn == SN_SENDB)
			return xLockId(xIndex(kSonRef + sn));
		if (sn >= 0 || devPage == DP_DYN || devPage == DP_SENDDUCK)
			return -1;
		if (insPage())
			return devPage == DP_INSERT && i == kDoseEncoder ? kDoseRef : devPage == DP_INSERT && i >= 3 ? insLockId(i - 3) : -1;
		if (extraOf(devPage, i) >= 0)
			return -1;
		return pageParam(devPage, i, edit);
	}
	/// Line 4 with the step held: under an encoder whose lock has a condition,
	/// that condition ("1:2"; RATCH / VEL: "x4 2:2"); Fixed Length held: every
	/// lock's (ALWAYS too), the encoders then turn them.
	void condBottom(core::Canvas& cv) const {
		if (view() != MODE_STEP || heldStep < 0)
			return;
		const Step& s = editing().step[heldStep];
		if (!s.lockConditional() && !fixedHeld)
			return;
		for (int e = 0; e < push::kEncoders; e++) {
			const int id = encoderLock(e);
			int l = id != -1 ? s.lockOf(id) : -1;
			if (id == -1 && ondeShown()) {  // (lot2012 bend) ONDE's lock of this encoder, by its setting (each its own)
				const int p = ondeParamAt(e), j = p >= 0 ? ondeTargetOf(p) : -1;
				l = j >= 0 ? s.ondeLockOf(ondeRef(edit, j) - kOndeRef) : -1;
			}
			if (l < 0 || (s.lockCond[l] == C_ALWAYS && !fixedHeld))
				continue;
			char t[16];
			if (pseudoLock(id))
				pseudoText(s, id, t, sizeof(t));
			else
				std::snprintf(t, sizeof(t), "%s", kCondNames[clampi(s.lockCond[l], 0, C_COUNT - 1)]);
			t[push::kDisplayColumnWidth] = 0;
			cv.setBottomColumn(e, t);
		}
	}

	/// A lock of control `id` on step `st`, turned from where it is.
	void lockTurn(int st, int id, int delta, bool fine) {
		if (condTurn) {  // (lot 1512, verrous) Fixed Length held: its condition
			lockCondTurn(id, delta);
			return;
		}
		Step& s = editing().step[st];
		stepEdited = true;
		const Spec& sp = spec(id);
		int l = s.lockOf(id);
		float now = l >= 0 ? lockValue(s.lock[l], knob[id]) : knob[id];
		float v;
		if (l < 0 && (id == soundId(0, S_FILTER) || id == soundId(1, S_FILTER)) && closedBy(soundOfId(id), S_FILTER) >= 0)
			v = now;  // (29/12) out of ITS OWN: the filter of the list it stands on first
		else if (stepped(id))
			v = static_cast<float>(listTurn(id, static_cast<int>(std::lround(now)), delta, fine));
		else {
			machine::KnobDef k{"", sp.min, sp.max, sp.def, false};
			v = machine::nudge(k, now, delta, fine);
		}
		if (!s.setLock(id, core::stepStore(lockNorm(id, knob[id]), lockNorm(id, v), stepped(id) || familyLockId(id) || filterLockId(id))))  // (v2_a) FAMILY: the byte of before (Sequencer.hpp)
			say("LOCKS: eight on this step already");
		else
			stepOpens(s, id);
	}

	// --- (lot2012 bend) the pitch bend as a lock ------------------------------------------
	// A step held + the strip (no Shift) = that step's bend lock, the value where the
	// finger is (whole semitones over the range); the BEND page then stays while the
	// step is held: encoders 1-4 = BEND (Shift: an eighth), RANGE, SHAPE, TIME. Fixed
	// Length + one of them = the lock's condition; Delete + one of them (or + the
	// strip) = the lock off. Shift + strip, the bend of the hand, adds to it.
	bool bendPageOn() const { return view() == MODE_STEP && heldStep >= 0 && heldStep == bendPageStep; }
	spore::BendLock bendOfHeld() const {
		const Step& s = editing().step[heldStep];
		const int l = s.bendLockOf();
		if (l >= 0)
			return s.bendLock(l);
		spore::BendLock b;
		b.range = bendRangeLast;
		b.shape = bendShapeLast;
		b.time = b.shape == spore::BS_FIXED ? 0 : bendTimeLast;
		return b;
	}
	static void bendValueText(float semis, char* out, size_t n) {
		if (std::fabs(semis - std::round(semis)) < 1e-3f)
			std::snprintf(out, n, "%+d", static_cast<int>(std::lround(semis)));
		else
			std::snprintf(out, n, "%+.2f", static_cast<double>(semis));
	}
	void bendSay(const spore::BendLock& b) {
		char v[12];
		bendValueText(b.semis, v, sizeof(v));
		guide.say("STEP %d BEND %s /%d %s%s%s", heldStep + 1, v, b.range, spore::kBendShapeNames[b.shape], b.shape != spore::BS_FIXED ? " " : "",
		          b.shape != spore::BS_FIXED ? spore::kBendTimeNames[b.time - 1] : "");
	}
	void bendWrite(const spore::BendLock& b) {
		Step& s = editing().step[heldStep];
		stepEdited = true;
		if (!s.setBendLock(b)) {
			say("LOCKS: eight on this step already");
			return;
		}
		bendSay(b);
	}
	void bendOff() {
		Step& s = editing().step[heldStep];
		stepEdited = true;
		if (s.bendLockOf() < 0)
			return;
		keep("lock off step %d", heldStep + 1);
		s.clearBendLock();
		guide.say("STEP %d: BEND unlocked", heldStep + 1);
	}
	void bendLockDown() {
		stepEdited = true;
		bendPageStep = heldStep;
		if (deleteHeld) {
			bendOff();
			bendLockTouch = false;
			return;
		}
		bendSay(bendOfHeld());
	}
	void bendLockStrip(float x) {
		if (!bendPageOn())
			return;
		spore::BendLock b = bendOfHeld();
		const float semis = std::round((x - 0.5f) * 2.f * static_cast<float>(b.range));
		const Step& s = editing().step[heldStep];
		if (s.bendLockOf() >= 0 && semis == b.semis)
			return;
		keepGesture(970, "bend lock of a step");
		b.semis = clampf(semis, -static_cast<float>(b.range), static_cast<float>(b.range));
		bendWrite(b);
	}
	void bendTurn(int i, int delta, bool fine) {
		if (i >= 4 || delta == 0)
			return;
		if (condTurn) {
			lockCondTurn(spore::kLockBend, delta);
			return;
		}
		if (deleteHeld) {
			bendOff();
			return;
		}
		keepGesture(971 + i, "bend lock of a step");
		spore::BendLock b = bendOfHeld();
		const int dir = delta > 0 ? 1 : -1;
		switch (i) {
			case 0:
				b.semis = fine ? b.semis + static_cast<float>(delta) / 8.f : std::round(b.semis) + static_cast<float>(delta);
				b.semis = clampf(b.semis, -12.f, 12.f);
				b.range = clampi(std::max(b.range, static_cast<int>(std::ceil(std::fabs(b.semis) - 1e-4f))), spore::kBendRangeMin, spore::kBendRangeMax);
				break;
			case 1:
				b.range = clampi(b.range + dir, spore::kBendRangeMin, spore::kBendRangeMax);
				b.semis = clampf(b.semis, -static_cast<float>(b.range), static_cast<float>(b.range));
				break;
			case 2:
				b.shape = clampi(b.shape + dir, 0, spore::BS_COUNT - 1);
				if (b.shape != spore::BS_FIXED && b.time == 0)
					b.time = bendTimeLast;
				bendShapeLast = b.shape;
				break;
			default:
				if (b.shape == spore::BS_FIXED) {
					guide.say("BEND FIXED: no time (SHAPE)");
					return;
				}
				b.time = clampi(b.time + dir, 1, spore::kBendTimes);
				bendTimeLast = b.time;
				break;
		}
		bendRangeLast = b.range;
		bendWrite(b);
	}
	/// The BEND page over the display (line 4: condBottom says the condition).
	void renderBendPage(core::Canvas& cv) const {
		const spore::BendLock b = bendOfHeld();
		const bool has = editing().step[heldStep].bendLockOf() >= 0;
		static const char* kNames[4] = {"BEND", "RANGE", "SHAPE", "TIME"};
		char t[24];
		for (int i = 0; i < push::kEncoders; i++) {
			cv.setColumn(1, i, i < 4 ? kNames[i] : "");
			t[0] = 0;
			if (i == 0)
				has ? bendValueText(b.semis, t, sizeof(t)) : (void) std::snprintf(t, sizeof(t), "--");
			else if (i == 1)
				std::snprintf(t, sizeof(t), "+-%d", b.range);
			else if (i == 2)
				std::snprintf(t, sizeof(t), "%s", spore::kBendShapeNames[b.shape]);
			else if (i == 3)
				std::snprintf(t, sizeof(t), "%s", b.shape == spore::BS_FIXED ? "--" : spore::kBendTimeNames[b.time - 1]);
			cv.setColumn(2, i, t);
		}
		std::snprintf(t, sizeof(t), "STEP %d BEND LOCK", heldStep + 1);
		cv.setBlock(0, 2, t);
		cv.setBlock(0, 3, has ? "strip = value" : "strip = set it");
	}
	/// The bend lock of the step that plays on lane `lane` (A 0, B 1), in semitones now.
	float lockBendSemis(int lane) const {
		const int p = lane ? lockPatternB : lockPattern, st = lane ? lockStepB : lockStep;
		if (p < 0 || st < 0 || st >= kSteps || !seqOn)
			return 0.f;
		const Step& s = lane ? bankB[p].step[st] : player.bank[p].step[st];
		const int l = s.bendLockOf();
		if (l < 0 || ((lockOff[lane & 1] >> l) & 1u))
			return 0.f;
		return s.bendLock(l).at(lockAge[lane & 1], lockLen[lane & 1]);
	}

	// The notes of eight steps on the encoders (STEP, no step held): the row of
	// the page the cursor is on.
	int noteRow() const { return (clampi(cursor, 0, kSteps - 1) % core::kStepsPerPage) / push::kPadCols; }
	int noteStep(int i) const { return core::kStepsPerPage * page + push::kPadCols * noteRow() + i; }
	void noteTurn(int i, int delta, const Context& c) {
		int st = noteStep(i);
		if (st < 0 || st >= kSteps)
			return;
		// One undo for the gesture of an encoder.
		keepGesture(100 + i, "notes of the steps");
		Step& s = editing().step[st];
		int d = delta > 0 ? 1 : -1;
		if (s.kind == ST_REST) {
			// A rest becomes the note of the pen.
			s.kind = ST_NOTE;
			s.degree = pen.degree;
			s.semi = pen.semi;
			s.octave = pen.octave;
		}
		else {
			s.kind = ST_NOTE;
			if (c.shift)
				s.octave = static_cast<int8_t>(clampi(s.octave + d, -2, 2));
			else
				s.degree = static_cast<int8_t>(clampi(s.degree + d, -14, 21)), s.semi = 0;
		}
		pen.degree = s.degree;
		pen.octave = s.octave;
		pen.semi = s.semi;
		cursor = st;
		if (!c.running)
			preview(stepVolts(*c.scale, c.root, s.degree, s.octave, transposition()));
	}
	// --- ENV, the envelope of each step (PAS 3/4, 2026-11-02) -------------------------------
	// The encoders are the ENV of the eight steps of the cursor's row (as the
	// notes in STEP), -100 = short and tight ... +100 = long and open, 0 = the
	// sound's own; a step held = its ENV on any encoder; Shift = fine; Delete +
	// encoder = back to 0. A tap on a step there only moves the cursor (its row
	// on the encoders): nothing written, nothing erased.
	int envStep(int i) const { return heldStep >= 0 ? heldStep : noteStep(i); }
	void envTurn(int i, int delta, const Context& c) {
		int st = envStep(i);
		if (st < 0 || st >= kSteps)
			return;
		Step& s = editing().step[st];
		if (heldStep >= 0)
			stepEdited = true;
		if (deleteHeld) {
			if (s.env != 0) {
				keep("ENV of step %d", st + 1);
				s.env = 0;
			}
			guide.say("STEP %d ENV: the sound's", st + 1);
			return;
		}
		keepGesture(500 + (heldStep >= 0 ? push::kEncoders : i), "ENV of a step");
		s.env = static_cast<int8_t>(clampi(s.env + delta * (c.shift ? 1 : 4), -kEnvMax, kEnvMax));
	}
	/// "-60" (shorter), "+40" (longer), "0" (the sound's).
	static void envText(int env, char* out, size_t size) { std::snprintf(out, size, env ? "%+d" : "0", env); }

	/// A note heard for a moment (the clock stopped): a step whose note was turned.
	void preview(float volts) {
		previewNote.active = true;
		previewNote.pitch = volts;
		previewNote.vel = 0.8f;
		previewNote.accented = false;
		previewNote.slide = false;
		previewNote.trigger = true;
		previewLeft = kPreviewSeconds;
	}

	/// A setting of PAS that is no Rack param, turned.
	void extraTurn(int x, int delta, bool fine = false) {
		int d = delta > 0 ? 1 : -1;
		switch (x) {
			case X_LENGTH:
				keepGesture(300, "length");
				editing().length = static_cast<uint8_t>(clampi(length() + d, 1, kSteps));
				lengthByHand();
				break;
			case X_FOLLOW: follow = d > 0; break;
			case X_FILL: fill = d > 0; break;
			case X_AUTOSTORE: setAutoStore(d > 0); break;
			case X_DUO: setDual(d > 0); break;
			case X_NEXT:
			case X_TIMES:
			case X_BLEN: extraSet(x, static_cast<int>(extraValue(x)) + d, 310 + x); break;
			default:
				if (isGen(x))
					genTurn(x, delta, fine);
				break;
		}
	}
	/// The pattern whose DUO and chain PAS 4/4 shows: the one edited (a line
	/// of PATTERNS: the pattern it came from).
	int chainPattern() const { return selected == kLineSlot ? lastUser : clampi(selected, 0, kUserPatterns - 1); }
	/// Next, Times, B Len to `v` (the encoder, the panel): one entry of Undo a gesture.
	void extraSet(int x, int v, int gesture) {
		int p = chainPattern();
		Pattern& a = bank[p];
		keepGesture(gesture, x == X_BLEN ? "length of B's line" : "chain");
		if (x == X_NEXT)
			setChain(clampi(v, 0, kUserPatterns) - 1, a.chainTimes);
		else if (x == X_TIMES)
			setChain(a.chainNext, v);
		else if (x == X_BLEN) {
			bankB[p].length = static_cast<uint8_t>(clampi(v, 1, kSteps));
			handLen[1][clampi(p, 0, kUserPatterns)] = bankB[p].length;
			guide.say("LINE B: %d steps", bankB[p].length);
		}
	}
	float extraValue(int x) const {
		switch (x) {
			case X_LENGTH: return static_cast<float>(length());
			case X_FOLLOW: return follow ? 1.f : 0.f;
			case X_FILL: return fill ? 1.f : 0.f;
			case X_AUTOSTORE: return autoStore ? 1.f : 0.f;
			case X_DUO: return bank[chainPattern()].dual ? 1.f : 0.f;
			case X_NEXT: return static_cast<float>(bank[chainPattern()].chainNext + 1);
			case X_TIMES: return static_cast<float>(clampi(bank[chainPattern()].chainTimes, 1, kChainTimesMax));
			case X_BLEN: return static_cast<float>(clampi(bankB[chainPattern()].length, 1, kSteps));
			default: return isGen(x) ? static_cast<float>(genValue(x)) : 0.f;
		}
	}

	// --- the assignable jacks: MOD 2/3 CV IN, 3/3 CV OUT (core/ModIn.hpp) ---------------
	/// An entry of Undo before the target of MOD n (slot 0..3) or the source of
	/// CV OUT n (4..5) changes.
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (mod.gestureKeep())
				keep("MOD routes");
			return;
		}
		if (slot < core::kModIns)
			keep("MOD %d target", slot + 1);
		else
			keep("CV OUT %d source", slot - core::kModIns + 1);
	}
	/// The encoders of CV IN (1-4 the targets, 5-8 the amounts) and of CV OUT
	/// (1-2 the sources).
	void modEncoder(int i, int delta, const Context& c) {
		const core::ModTable& t = jackTable();
		char msg[48];
		if (devPage == DP_CVIN) {
			if (i < core::kModIns) {
				keepGesture(500 + i, "MOD target");
				mod.turnTarget(i, delta, t, c.shift, [&](int k) {  // (v10) not the inserts not chosen; not FAMILY (a voltage jumped 6 LU)
					const int ref = t.t[k].ref;
					return !(insRef(ref) && core::insertTargetIdle(t.t[k].key, ins.s)) && ref != soundId(0, S_FAMILY) && ref != soundId(1, S_FAMILY);
				});
				mod.assignedText(i, t, msg, sizeof(msg));
				say(msg);
			}
			else {
				keepGesture(510 + i, "MOD amount");
				mod.turnAmount(i - core::kModIns, delta, c.shift);
			}
			return;
		}
		if (i < core::kCvOuts) {
			keepGesture(520 + i, "CV OUT source");
			mod.turnSource(i, delta, t, c.shift);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			say(msg);
		}
	}
	/// Row 8 on CV IN / CV OUT: LEARN (again = off), Delete + pad = cleared.
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, devPage == DP_CVOUT);
		if (slot < 0)
			return;
		char msg[48], n[8];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			keepModSlot(slot);
			mod.clear(slot);
			guide.say("%s: cleared (Undo)", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		say(msg);
	}
	/// The right-click menu of a jack (UI thread, core::ModIn::askSet), taken
	/// here on the audio thread, with its entry of Undo.
	void takeModAsk() {
		takeInsertAsk();
		takeLiveAsk();
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		keepModSlot(slot);
		mod.applyAsk(slot, index, jackTable());
	}

	/// The insert's menu on the panel (UI thread, core::Insert::askEffect),
	/// taken here on the audio thread, with its entry of Undo.
	void takeInsertAsk() {
		int f;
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
		say(msg);
	}
	/// An encoder of FX 2/3 INSERT or 3/3 INSERT 2.
	// --- the insert's dose as a target (2026-11-03) -----------------------------------------
	static constexpr int kDoseEncoder = 1;  // FX 2/3 INSERT: encoder 2 is MIX
	/// The dose as the insert sets it (`otherwise`), or a step's lock of it.
	static float doseLocked(const Step& s, float otherwise) {
		int l = s.lockOf(kDoseRef);
		return l >= 0 ? core::stepPlay(otherwise, core::unpackStep(s.lock[l].value)) : otherwise;
	}
	/// Encoder 2 (MIX) of FX 2/3 INSERT: what learns takes the dose; a step
	/// held in STEP = its lock of the dose (Delete too = off). False: MIX turns.
	bool doseEncoder(int delta, bool fine) {
		if (mod.learning >= 0 && (mod.learning < core::kModIns || mod.gesture()) && mod.learnWants(jackTable(), kDoseRef)) {
			char msg[48];
			keepModSlot(mod.learning);
			mod.learnTurn(jackTable(), kDoseRef);
			mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
			say(msg);
			return true;
		}
		if (liveSet.learning >= 0 && liveLearn(kDoseRef))
			return true;
		if (view() != MODE_STEP || heldStep < 0)
			return false;
		Step& s = editing().step[heldStep];
		stepEdited = true;
		int l = s.lockOf(kDoseRef);
		if (deleteHeld) {
			if (l >= 0) {
				keep("lock off step %d", heldStep + 1);
				s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
				guide.say("STEP %d: Dose unlocked", heldStep + 1);
			}
			return true;
		}
		if (condTurn) {  // (lot 1512, verrous) Fixed Length held: its condition
			lockCondTurn(kDoseRef, delta);
			return true;
		}
		keepGesture(200 + kDoseEncoder, "lock of a step");
		machine::KnobDef k{"", 0.f, 1.f, 1.f, false};
		float v = machine::nudge(k, doseLocked(s, ins.s.mix), delta, fine);
		if (!s.setLock(kDoseRef, core::stepStore(ins.s.mix, v)))
			say("LOCKS: eight on this step already");
		else
			guide.say("STEP %d: Dose %d%%", heldStep + 1, static_cast<int>(std::lround(v * 100.f)));
		return true;
	}

	/// (2026-11-13, ultime v2_a) The ref of encoder 4-8 (`m`) of FX 2/5 INSERT for
	/// the effect chosen, -1 when it has nothing there.
	int insMainRef(int m) const {
		int k = m >= 0 && m < core::kInsertMain ? core::insertSpec(ins.s.fx).main[m] : -1;
		int place = core::insertModPlace(ins.s.fx, k);
		return place < 0 ? -1 : kInsRefBase + place;
	}
	/// (28/12) The insert from the panel while one step is edited ("Settings of this step only", "Insert on this
	/// step"): its MIX and main settings are the locks of the Push's steps held; they moved on every step. The
	/// effect chosen from there, when there was none or the same: heard on this step only (MIX 0, locked at 100
	/// here). Another one: the effect of every step, as the machine has one insert.
	void insertStepAsk(const core::EditAsk& e) {
		const int st = e.b, slot = core::editInsSlot(e.a);
		if (st < 0 || st >= kSteps || core::editInsSecond(e.a) || !std::isfinite(e.v))
			return;
		Step& s = editing().step[st];
		const bool off = e.op == core::EA_UNLOCK;
		if (slot == -3) {
			const int fx = static_cast<int>(std::lround(e.v));
			if (off || fx <= core::IFX_NONE || fx >= core::IFX_COUNT)
				return;
			const bool here = ins.s.fx == core::IFX_NONE || ins.s.fx == fx;
			keepGesture(e.gesture, "insert of a step");
			if (s.lockOf(kDoseRef) < 0 && !s.setLock(kDoseRef, core::stepStore(ins.s.fx == core::IFX_NONE ? 0.f : ins.s.mix, 1.f))) {
				say("LOCKS: eight on this step already");
				return;
			}
			if (ins.s.fx != fx)
				clearAppInsert();
			if (ins.s.fx == core::IFX_NONE)
				ins.s.mix = 0.f;
			ins.s.fx = static_cast<uint8_t>(fx);
			guide.say(here ? "STEP %d: %s, on it only" : "STEP %d: %s, on every step", st + 1, core::insertSpec(fx).name);
			return;
		}
		int id = slot == -2 ? kDoseRef : -1;
		float n = e.v;
		for (int m = 0; m < core::kInsertMain && slot >= 0; m++)
			if (ins.s.fx != core::IFX_NONE && core::insertSpec(ins.s.fx).main[m] == slot) {
				float lo, hi;
				bool stepped;
				core::insertModRange(ins.s.fx, slot, lo, hi, stepped);
				id = insLockId(m);
				n = hi > lo ? (e.v - lo) / (hi - lo) : 0.f;
				break;
			}
		if (id == -1)
			return;
		if (off) {
			const int l = s.lockOf(id);
			if (l < 0)
				return;
			keepGesture(e.gesture, "lock off step");
			s.lock[l] = Lock(), s.lockCond[l] = 0;
			guide.say("STEP %d: insert unlocked", st + 1);
			return;
		}
		keepGesture(e.gesture, "lock of a step");
		if (!s.setLock(id, core::insertStep(ins.s, id == kDoseRef ? -1 : insOfLock(id), n, true)))
			say("LOCKS: eight on this step already");
	}
	/// (v2_a) Encoder 4-8 of FX 2/5 INSERT (`m` 0..4): a LEARN pad tapped (CV IN /
	/// CV OUT) or a finger on a LIVE encoder = that setting of that effect as the
	/// target; a step held in STEP = its lock (Delete too = off). False: it turns.
	bool insMainEncoder(int m, int delta, bool fine) {
		int ref = insMainRef(m);
		if (ref < 0)
			return false;
		if (mod.learning >= 0 && (mod.learning < core::kModIns || mod.gesture()) && mod.learnWants(jackTable(), ref)) {
			char msg[48];
			keepModSlot(mod.learning);
			mod.learnTurn(jackTable(), ref);
			mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
			say(msg);
			return true;
		}
		if (liveSet.learning >= 0 && liveLearn(ref))
			return true;
		if (view() != MODE_STEP || heldStep < 0)
			return false;
		Step& s = editing().step[heldStep];
		stepEdited = true;
		const int id = insLockId(m);
		int l = s.lockOf(id);
		const int k = core::insertSpec(ins.s.fx).main[m];
		const char* name = core::insertSpec(ins.s.fx).p[k].name;
		if (deleteHeld) {
			if (l >= 0) {
				keep("lock off step %d", heldStep + 1);
				s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
				guide.say("STEP %d: %s unlocked", heldStep + 1, name);
			}
			return true;
		}
		if (condTurn) {  // (lot 1512, verrous) Fixed Length held: its condition
			lockCondTurn(id, delta);
			return true;
		}
		keepGesture(200 + 3 + m, "lock of a step");
		// The lock turns as the setting does, from where it is (the lock, else the setting).
		core::InsertState probe = ins.s;
		int place;
		float v;
		if (l >= 0 && insLockPlace(m, s.lock[l], place, v))
			probe.p[probe.fx][k] = v;
		core::insertTurn(probe, 0, 3 + m, delta, fine);
		v = probe.p[probe.fx][k];
		float lo, hi;
		bool stepped;
		core::insertModRange(ins.s.fx, k, lo, hi, stepped);
		if (!s.setLock(id, core::insertStep(ins.s, m, hi > lo ? (v - lo) / (hi - lo) : 0.f, true)))
			say("LOCKS: eight on this step already");
		else {
			char t[24];
			core::insertValueText(ins.s.fx, k, v, t, sizeof(t));
			guide.say("STEP %d: %s %s", heldStep + 1, name, t);
		}
		return true;
	}
	// --- (2026-11-13, ultime v2_a) the twin tabs of a CHANT: FX 2 SEND/DUCK and FX
	// 3 INSERT (Spore.cpp twinSubs / twinCell / twinSet), as CANOPEE's
	// (PushCanopee.hpp twinSendCell / twinInsertCell): the same eight controls as
	// SPORE's FX 5/5 SEND/DUCK and FX 2/5 INSERT. SPORE's are the machine's
	// (no sound A / B there).
	static float clamp01(float v) { return !(v > 0.f) ? 0.f : (v > 1.f ? 1.f : v); }
	bool twinSendCell(int enc, core::TwinCell& cell) const {
		int sn = sendDuckSlot(enc);
		if (sn < 0)
			return false;
		char buf[32];
		cell.on = true;
		if (sn == SN_DDEPTH || sn == SN_DRELEASE) {  // the params SC Depth, SC Rel
			int id = sn == SN_DDEPTH ? M_SCDEPTH : M_SCREL;
			const Spec& sp = spec(id);
			std::snprintf(cell.name, sizeof(cell.name), "%s", sn == SN_DDEPTH ? "Duck" : "DuckRel");
			valueText(id, knob[id], buf, sizeof(buf));
			std::snprintf(cell.value, sizeof(cell.value), "%.8s", buf);
			cell.norm = sp.max > sp.min ? clamp01((knob[id] - sp.min) / (sp.max - sp.min)) : 0.f;
			return true;
		}
		float v = sonValue(son, sn, knob[M_GLUE], dynShow);
		std::snprintf(cell.name, sizeof(cell.name), "%s", sn == SN_DSOURCE ? "DuckSrc" : kSonNames[sn]);
		sonText(sn, v, buf, sizeof(buf));
		std::snprintf(cell.value, sizeof(cell.value), "%.8s", buf);
		cell.norm = kSonMax[sn] > kSonMin[sn] ? clamp01((v - kSonMin[sn]) / (kSonMax[sn] - kSonMin[sn])) : 0.f;
		cell.positions = static_cast<int16_t>(kSonStepped[sn] ? std::lround(kSonMax[sn] - kSonMin[sn]) + 1 : 0);
		return true;
	}
	/// A control of the twin SEND/DUCK to `norm`: Son's here; for SC Depth / SC
	/// Rel the param id is returned with its value (`paramValue`: the module sets
	/// its Rack param, as a turn of its knob), else -1.
	int twinSendSet(int enc, float norm, float& paramValue) {
		int sn = sendDuckSlot(enc);
		if (sn < 0)
			return -1;
		if (sn == SN_DDEPTH || sn == SN_DRELEASE) {
			int id = sn == SN_DDEPTH ? M_SCDEPTH : M_SCREL;
			const Spec& sp = spec(id);
			paramValue = sp.min + (sp.max - sp.min) * clamp01(norm);
			return id;
		}
		sonSet(son, sn, kSonMin[sn] + (kSonMax[sn] - kSonMin[sn]) * clamp01(norm), knob[M_GLUE]);
		return -1;
	}
	bool twinInsertCell(int enc, core::TwinCell& cell) const {
		const core::InsertState& st = ins.s;
		int slot = core::insertSlotOf(st, 0, enc);
		if (slot == core::kInsertNothing)
			return false;
		char name[16], value[24];
		core::insertColumn(st, 0, enc, name, sizeof(name), value, sizeof(value));
		cell.on = true;
		std::snprintf(cell.name, sizeof(cell.name), "%.9s", name);
		std::snprintf(cell.value, sizeof(cell.value), "%.9s", value);
		if (slot == -3) {
			cell.positions = static_cast<int16_t>(core::IFX_COUNT);
			cell.norm = static_cast<float>(st.fx) / static_cast<float>(core::IFX_COUNT - 1);
		}
		else if (slot == -2)
			cell.norm = st.mix;
		else if (slot == -1) {
			cell.positions = 2;
			cell.norm = st.pos == core::INS_POST ? 1.f : 0.f;
		}
		else {
			int steps = core::insertSpec(st.fx).p[slot].steps;
			float v = st.p[st.fx][slot];
			cell.positions = static_cast<int16_t>(steps > 1 ? steps : 0);
			cell.norm = steps > 1 ? v / static_cast<float>(steps - 1) : v;
		}
		cell.norm = clamp01(cell.norm);
		return true;
	}
	void twinInsertSet(int enc, float norm) {
		core::InsertState& st = ins.s;
		int slot = core::insertSlotOf(st, 0, enc);
		if (slot == core::kInsertNothing)
			return;
		float n = clamp01(norm), v = n;
		if (slot == -3)
			v = std::round(n * static_cast<float>(core::IFX_COUNT - 1));
		else if (slot == -1)
			v = n >= 0.5f ? 1.f : 0.f;
		else if (slot >= 0 && core::insertSpec(st.fx).p[slot].steps > 1)
			v = std::round(n * static_cast<float>(core::insertSpec(st.fx).p[slot].steps - 1));
		core::insertSet(st, slot, v);
	}
	void insertEncoder(int i, int delta, bool fine) {
		int sub = devPage == DP_INSERT2 ? 1 : 0;
		if (!ins.turns(sub, i))
			return;
		keepGesture(600 + 8 * sub + i, ins.nameOf(sub, i));
		uint8_t was = ins.s.fx;
		ins.turn(sub, i, delta, fine);
		if (ins.s.fx != was) {
			char msg[48];
			ins.sayText(msg, sizeof(msg));
			say(msg);
		}
	}

	// --- the steps on the panel (the mouse) ----------------------------------------------
	/// Audio thread: the edits the panel asked for, in order.
	void takePanelEdits() {
		PanelEdit e;
		while (panelEdits.pop(e))
			panelEdit(e);
	}
	/// One edit of step `e.step` of the pattern edited, the Push's grammar, its Undo.
	void panelEdit(const PanelEdit& e) {
		int st = e.step;
		if (st < 0 || st >= kSteps)
			return;
		Pattern& p = editing();
		Step& s = p.step[st];
		auto noteFromPen = [&]() {
			s.kind = ST_NOTE;
			s.degree = pen.degree;
			s.semi = pen.semi;
			s.octave = pen.octave;
		};
		switch (e.op) {
			case PO_TAP:
				if (s.kind == ST_REST) {
					keep("step %d written", st + 1);
					noteFromPen();
					s.vel = 100;
				}
				else {
					keep("step %d erased", st + 1);
					s.kind = ST_REST;
				}
				break;
			case PO_LAST:
				keep("length of pattern %d", selected + 1);
				p.length = static_cast<uint8_t>(st + 1);
				lengthByHand();
				if (cursor > st)
					cursor = st;
				guide.say("LAST STEP: %d = %s", st + 1, core::barsWord(st + 1, rateClock.rate).t);
				break;
			case PO_DEGREE:
			case PO_OCTAVE:
				// The wheel: one entry a gesture (a second without a turn ends it).
				keepGesture(600 + st, "note of a step (panel)");
				if (s.kind != ST_NOTE)
					noteFromPen();
				else if (e.op == PO_DEGREE)
					s.degree = static_cast<int8_t>(clampi(s.degree + e.a, -14, 21)), s.semi = 0;
				else
					s.octave = static_cast<int8_t>(clampi(s.octave + e.a, -2, 2));
				pen.degree = s.degree;
				pen.octave = s.octave;
				pen.semi = s.semi;
				break;
			case PO_NOTE:
				keep("note of step %d", st + 1);
				if (s.kind != ST_NOTE || s.degree != clampi(e.a, -14, 21))
					s.semi = 0;  // another note (the same degree an octave over keeps its half tone)
				s.kind = ST_NOTE;
				s.degree = static_cast<int8_t>(clampi(e.a, -14, 21));
				s.octave = static_cast<int8_t>(clampi(e.b, -2, 2));
				pen.degree = s.degree;
				pen.octave = s.octave;
				pen.semi = s.semi;
				break;
			case PO_ACCENT:
				keep("accent of step %d", st + 1);
				s.accent = !s.accent;
				break;
			case PO_SLIDE:
				keep("slide of step %d", st + 1);
				s.slide = !s.slide;
				break;
			case PO_TIE:
				keep("step %d to a tie", st + 1);
				s.kind = ST_TIE;
				break;
			case PO_REST:
				keep("step %d to a rest", st + 1);
				s.kind = ST_REST;
				break;
			case PO_VEL:
				if (e.b != 2)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
					keepGesture(30000 + st * 8, "velocity of a step");  // (28/12) a bar dragged: one entry
				s.vel = static_cast<uint8_t>(clampi(e.a, 1, 127));
				break;
			case PO_PROB:
				if (e.b != 2)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
					keepGesture(30000 + st * 8 + 1, "settings of a step");
				s.prob = static_cast<uint8_t>(clampi(e.a, 0, 100));
				break;
			case PO_COND:
				keep("step %d settings", st + 1);
				s.cond = static_cast<uint8_t>(clampi(e.a, 0, C_COUNT - 1));
				break;
			case PO_RATCH:
				keepGesture(30000 + st * 8 + 2, "settings of a step");
				s.ratchet = static_cast<uint8_t>(clampi(e.a, 1, 4));
				break;
			case PO_PAGE:
				page = clampi(e.a, 0, stepPages() - 1);
				follow = false;
				break;
			case PO_GATE:
				keepGesture(30000 + st * 8 + 3, "settings of a step");
				s.gate = static_cast<uint8_t>(clampi(e.a, 0, 100));
				break;
			case PO_ENV:
				keep("ENV of step %d", st + 1);
				s.env = static_cast<int8_t>(clampi(e.a, -kEnvMax, kEnvMax));
				break;
			case PO_MICRO:
				keepGesture(30000 + st * 8 + 4, "settings of a step");
				s.micro = static_cast<int8_t>(clampi(e.a, -12, 12));
				break;
			case PO_COPY:
				if (e.a < 0 || e.a >= kSteps || e.a == st)
					break;
				keep("step %d copied", e.a + 1);
				s = p.step[e.a];
				guide.say("STEP %d COPIED TO %d", e.a + 1, st + 1);
				break;
			case PO_CLEAR:
				keep("step %d erased", st + 1);
				s = Step();
				break;
			case PO_SOFT:
				// As Shift + step at the Push: a soft note (the pen's), or back to 100.
				keep("velocity of step %d", st + 1);
				if (s.kind != ST_NOTE) {
					noteFromPen();
					s.vel = static_cast<uint8_t>(kSoftVelocity);
				}
				else
					s.vel = static_cast<uint8_t>(s.vel == kSoftVelocity ? 100 : kSoftVelocity);
				guide.say("STEP %d VEL %d", st + 1, s.vel);
				break;
			case PO_TIE_FROM: {
				int from = st - 1;
				while (from >= 0 && p.step[from].kind != ST_NOTE)
					from--;
				if (from < 0)
					break;
				keep("tie to step %d", st + 1);
				for (int k = from + 1; k <= st; k++)
					p.step[k].kind = ST_TIE;
				guide.say("STEP %d TIED TO %d", from + 1, st + 1);
				break;
			}
			default: break;
		}
		if (e.op != PO_PAGE)
			cursor = st;
	}

	// Main locks belong to the old effect. Keep MIX and unrelated locks.
	static void clearAppMain(Step& s) {
		for (int m = 0; m < core::kInsertMain; m++) {
			const int i = s.lockOf(insLockId(m));
			if (i >= 0)
				s.lock[i] = Lock(), s.lockCond[i] = 0;
		}
	}
	void clearAppInsert() {
		if (selected < 0)
			return;
		for (Step& s : bank[selected].step)
			clearAppMain(s);
		for (Step& s : bankB[selected].step)
			clearAppMain(s);
	}
#ifdef PUSHRACK_APP
	// --- (app) its steps on its page (core/AppSteps.hpp): the lines A and B of the pattern edited ---------
	enum AppWord { AW_ON, AW_TIE, AW_NOTE, AW_VEL, AW_PROB, AW_GATE, AW_RATCH, AW_ACCENT, AW_SLIDE, AW_MICRO, AW_COND, AW_ENV, AW_GLIDE, AW_ROLL,
	               AW_INS, AW_FX, AW_MIX, AW_BEND, AW_BENDV, AW_BENDT, AW_LOCKS, AW_Q1, AW_Q2, AW_Q3, AW_Q4, AW_Q5, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"t", 1.f}, {"s", 1.f}, {"v", 1.f}, {"p", 1.f}, {"g", 0.01f}, {"r", 1.f}, {"a", 1.f}, {"sl", 1.f},
	    {"mi", 1.f}, {"c", 1.f}, {"e", 1.f}, {"gl", 1.f}, {"ro", 1.f}, {"ins", 1.f}, {"ef", 1.f}, {"mix", 0.01f}, {"be", 1.f}, {"bv", 1.f / 192.f}, {"bt", 1.f}, {"lk", 1.f},
	    {"q1", 1.f}, {"q2", 1.f}, {"q3", 1.f}, {"q4", 1.f}, {"q5", 1.f}};
	static constexpr const char* kAppLines[2] = {"A", "B"};
	static constexpr const char* kAppHeads[2] = {"seq", "duo"};
	/// The line `line` edited for as long as this lives: the hand's own choice comes back after.
	struct OnLine {
		int& at;
		int was;
		OnLine(int& e, int line) : at(e), was(e) { at = line; }
		~OnLine() { at = was; }
	};
	/// The two lines as they were before the gesture that copies steps.
	Pattern appWas[2];
	int appWasOf = -1;
	/// One word of one step, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e, const Context& c) {
		const int st = e.b, line = e.element, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (st < 0 || st >= kSteps || line < 0 || line > 1 || selected < 0 || (line == 1 && (selected >= kUserPatterns || !bank[selected].dual)))
			return;
		if (appWasOf != e.gesture) {
			appWasOf = e.gesture;
			appWas[0] = bank[selected];
			appWas[1] = bankB[selected];
		}
		keepGesture(e.gesture, "steps");
		OnLine on(edit, line);
		Pattern& p = editing();
		Step& s = p.step[st];
		const auto insert = [&](int slot, float x, bool off = false) {
			core::EditAsk q = e;
			q.op = off ? core::EA_UNLOCK : core::EA_LOCK;
			q.a = static_cast<int16_t>(core::editInsLock(0, false, slot));
			q.v = x;
			insertStepAsk(q);
		};
		const auto bend = [&](auto change) {
			const int l = s.bendLockOf();
			spore::BendLock b = l >= 0 ? s.bendLock(l) : spore::BendLock();
			if (l < 0)
				b.semis = 6.f, b.range = spore::kBendRangeMax;
			change(b);
			b.range = std::max(b.range, std::min(spore::kBendRangeMax, static_cast<int>(std::ceil(std::fabs(b.semis)))));
			if (!s.setBendLock(b))
				say("LOCKS: eight on this step already");
		};
		// 0 follows the effect, 1..1001 holds a normalized value (including zero).
		if (e.a >= AW_Q1 && e.a < AW_COUNT) {
			const int m = e.a - AW_Q1, fx = ins.s.fx;
			const int slot = core::insertSpec(fx).main[m];
			if (slot < 0 || v < 0 || v > 1001)
				return;
			const int key = insLockId(m);
			if (!v) {
				const int at = s.lockOf(key);
				if (at >= 0)
					s.lock[at] = Lock(), s.lockCond[at] = 0;
			}
			else if (s.lockOf(kDoseRef) >= 0) {
				const float u = static_cast<float>(v - 1) * 0.001f;
				if (!s.setLock(key, core::insertStep(ins.s, m, u, true)))
					say("LOCKS: eight on this step already");
			}
			return;
		}
		switch (e.a) {
			case appcore::kStepClear: s = Step(); break;
			case appcore::kStepCopy:
				if (v >= 0 && v < 2 * kSteps)
					s = appWas[v / kSteps].step[v % kSteps];
				break;
			case appcore::kStepEnd:
				p.length = static_cast<uint8_t>(st + 1);
				lengthByHand();
				cursor = std::min(cursor, st);
				break;
			case AW_ON:
				if (v)
					s.kind = ST_NOTE;
				else if (s.kind == ST_NOTE)
					s.kind = ST_REST;
				break;
			case AW_TIE:
				if (v)
					s.kind = ST_TIE;
				else if (s.kind == ST_TIE)
					s.kind = ST_REST;
				break;
			case AW_NOTE: {  // semitones over the root, as noteDown()
				const int size = c.scale->size > 0 ? c.scale->size : 7, deg = theory::pitchToDegree(*c.scale, 0, v), oct = clampi(theory::floorDiv(deg, size), -2, 2);
				s.degree = pen.degree = static_cast<int8_t>(clampi(deg - oct * size, -14, 21));
				s.octave = pen.octave = static_cast<int8_t>(oct);
				s.semi = pen.semi = static_cast<int8_t>(clampi(v - theory::degreeToSemitone(*c.scale, deg), -1, 2));
				break;
			}
			case AW_VEL: s.vel = static_cast<uint8_t>(clampi(v, 1, 127)); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case AW_GATE: s.gate = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case AW_RATCH: s.ratchet = static_cast<uint8_t>(clampi(v, 1, 4)); break;
			case AW_ACCENT: s.accent = v != 0; break;
			case AW_SLIDE: s.slide = v != 0; break;
			case AW_MICRO: s.micro = static_cast<int8_t>(clampi(v, -12, 12)); break;
			case AW_COND: s.cond = static_cast<uint8_t>(clampi(v, 0, C_COUNT - 1)); break;
			case AW_ENV: s.env = static_cast<int8_t>(clampi(v, -kEnvMax, kEnvMax)); break;
			case AW_GLIDE: s.glide = v != 0; break;
			case AW_ROLL: s.roll = static_cast<uint8_t>(clampi(v, 0, 7)); break;  // three bits kept: no FLAM
			case AW_INS:
				if (v > 0)
					insert(-3, static_cast<float>(appcore::insertNth(v, core::insertSpec(ins.s.fx).family == v ? appcore::insertPlace(ins.s.fx) : 0)));
				else {
					clearAppMain(s);
					insert(-2, 0.f, true);
				}
				break;
			case AW_FX:
				if (s.lockOf(kDoseRef) >= 0 && ins.s.fx != core::IFX_NONE)
					insert(-3, static_cast<float>(appcore::insertNth(core::insertSpec(ins.s.fx).family, v)));
				break;
			case AW_MIX:
				if (s.lockOf(kDoseRef) >= 0)
					insert(-2, 0.01f * static_cast<float>(v));
				break;
			case AW_BEND:
				if (v <= 0)
					s.clearBendLock();
				else
					bend([&](spore::BendLock& b) { b.shape = clampi(v - 1, 0, spore::BS_COUNT - 1), b.time = b.shape == spore::BS_FIXED ? 0 : b.time > 0 ? b.time : 5; });
				break;
			case AW_BENDV:
				if (s.bendLockOf() >= 0)
					bend([&](spore::BendLock& b) { b.semis = clampf(static_cast<float>(v - 96) / 8.f, -12.f, 12.f); });
				break;
			case AW_BENDT:
				if (s.bendLockOf() >= 0)
					bend([&](spore::BendLock& b) { b.time = b.shape == spore::BS_FIXED ? 0 : clampi(v + 1, 1, spore::kBendTimes); });
				break;
			default: break;
		}
	}
	void appHead(int what, int arg) {  // -1: the other way
		if (what == 0 && (arg < 0 || (arg != 0) != seqOn))
			seqToggle();
		else if (what == 1)
			setDual(arg < 0 ? !bank[chainPattern()].dual : arg != 0);
	}
	/// At each publication of the panel, while a page is up.
	void publishSteps(const Context& c) {
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked() || !c.scale || c.scale->size <= 0 || selected < 0)
			return;
		for (int line = 0; line < 2; line++) {
			const Pattern& p = line ? bankB[selected] : bank[selected];
			const Player& pl = line ? playerB : player;
			for (int i = 0; i < kSteps; i++) {
				const Step& s = p.step[i];
				const auto put = [&](int w, int v) { b.put(line, i, w, v); };
				const int dose = s.lockOf(kDoseRef), be = s.bendLockOf();
				const bool fx = dose >= 0 && ins.s.fx != core::IFX_NONE;
				int locks = 0;
				for (const spore::Lock& l : s.lock)
					locks += l.param != -1;
				put(AW_ON, s.kind == ST_NOTE), put(AW_TIE, s.kind == ST_TIE);
				put(AW_NOTE, theory::degreeToSemitone(*c.scale, s.degree + c.scale->size * s.octave) + s.semi);
				put(AW_VEL, s.vel), put(AW_PROB, s.prob), put(AW_GATE, s.gate), put(AW_RATCH, s.ratchet), put(AW_ACCENT, s.accent != 0), put(AW_SLIDE, s.slide != 0);
				put(AW_MICRO, s.micro), put(AW_COND, s.cond), put(AW_ENV, s.env), put(AW_GLIDE, s.glide != 0), put(AW_ROLL, s.roll);
				put(AW_INS, fx ? core::insertSpec(ins.s.fx).family : 0), put(AW_FX, fx ? appcore::insertPlace(ins.s.fx) : 0);
				put(AW_MIX, dose >= 0 ? static_cast<int>(std::lround(100.f * doseLocked(s, ins.s.mix))) : 50);
				for (int m = 0; m < core::kInsertMain; m++) {
					const int pos = s.lockOf(insLockId(m));
					put(AW_Q1 + m, pos < 0 ? 0 : 1 + static_cast<int>(std::lround(1000.f * core::insertStep(ins.s, m, core::unpackStep(s.lock[pos].value)))));
				}
				const spore::BendLock k = be >= 0 ? s.bendLock(be) : spore::BendLock();
				put(AW_BEND, be >= 0 ? k.shape + 1 : 0), put(AW_BENDV, be >= 0 ? 96 + static_cast<int>(std::lround(k.semis * 8.f)) : 144), put(AW_BENDT, k.time > 0 ? k.time - 1 : 4);
				put(AW_LOCKS, locks);
			}
			b.lineIs(line, clampi(p.length, 1, kSteps), wasRunning && seqOn && player.playing == selected && (!line || p.length) ? pl.stepNow : -1, keysLow() + theory::floorMod(c.root, 12));
		}
		const int low = keysLow() + theory::floorMod(c.root, 12), last = low + theory::degreeToSemitone(*c.scale, pen.degree + c.scale->size * pen.octave) + pen.semi;
		if (last >= 0 && last < 128)
			b.penIs(&last, 1);
		b.headIs(0, seqOn), b.headIs(1, bank[chainPattern()].dual != 0);
		b.shown();
	}
#endif

	// --- the editor of the panel (core/Editor.hpp) ------------------------------------------
	/// Audio thread: what the panel's editor asked, in order, each with its Undo
	/// (a drag of the mouse = one entry, as a gesture of an encoder).
	void takeEditorAsks(const Context& c) {
		core::EditAsk e;
		while (editor.take(e))
			editorAsk(e, c);
	}
	void editorAsk(const core::EditAsk& e, const Context& c) {
#ifdef PUSHRACK_APP
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
		if ((e.op == core::EA_LOCK || e.op == core::EA_UNLOCK) && e.b >= kSteps) {  // a step of line B, from the page
			core::EditAsk q = e;
			q.b -= kSteps;
			if (selected < 0 || selected >= kUserPatterns || !bank[selected].dual)
				return;
			OnLine on(edit, 1);
			editorAsk(q, c);
			return;
		}
#endif
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e, c); break;
			case core::EA_HEAD: appHead(e.a, e.b); break;
#endif
			case core::EA_SET: {
				int ref = e.a;
				if (ref >= 0 && ref < kParamCount) {
					const Spec& sp = spec(ref);
					keepGesture(e.gesture, sp.name);
					voiceOpens(ref);
					float v = clampf(std::isfinite(e.v) ? e.v : sp.def, sp.min, sp.max);
					const float was = knob[ref];
					knob[ref] = stepped(ref) ? static_cast<float>(std::lround(v)) : v;
					if (levelFollowsHand(ref) && knob[ref] != was) {  // (relecture) as the encoder (nudgeParam)
						if (ref == soundId(0, S_FAMILY) || ref == soundId(1, S_FAMILY))
							natFamily(ref == soundId(1, S_FAMILY) ? 1 : 0, static_cast<int>(std::lround(was)));
						genMatch.start(knob, son.trimDb);
					}
					if (ref == M_GLUE)
						son.glueHand = 0.f;  // (2026-11-05) GLUE set: its macro again
				}
				else if (ref == kEditExtra + X_LENGTH) {
					keepGesture(e.gesture, "length");
					editing().length = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(e.v)), 1, kSteps));
					lengthByHand();
				}
				else if (ref == kEditExtra + X_FOLLOW)
					follow = e.v >= 0.5f;
				else if (ref >= kClipRef && ref < kClipRef + CE_COUNT) {
					// (2026-11-04) PAS 5/6 CLIP from the panel.
					int v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
					if (ref == kClipRef + CE_PAGE) {
						page = clampi(v - 1, 0, stepPages() - 1);
						follow = false;
					}
					else if (ref == kClipRef + CE_OCT)
						keyOctave = clampi(v, -kMaxOctave, kMaxOctave);
					else if (v > 0 && stepRecording(c))
						stepRow(ref == kClipRef + CE_REST ? core::ROW_REST : core::ROW_TIE, c);
				}
				else if (ref == kEditExtra + X_FILL)
					fill = e.v >= 0.5f;
				else if (ref == kRackNrgRef)
					setRackNrg(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)));
				else if (ref == kChordFollowRef)  // (2026-11-05) wave 3: chord follow
					setChordFollow(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)));
				else if (ref == kChordSrcRef)
					setChordSrc(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)));
				else if (ref == kOutSafeRef)  // (2026-11-12) OUTPUT
					setOutSafe(std::isfinite(e.v) && e.v >= 0.5f);
				else if (ref >= kDrvTypeRef && ref < kDrvTypeRef + 2)  // (2026-11-23, v1 drives) the drive's TYPE and place
					setDrvPlace(ref - kDrvTypeRef, static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)), e.gesture);
				else if (ref >= kLfoPlusRef && ref < kLfoPlusRef + 2 * LP_COUNT) {  // (2026-11-12) LFO+
					int snd = (ref - kLfoPlusRef) / LP_COUNT, slot = (ref - kLfoPlusRef) % LP_COUNT;
					keepGesture(e.gesture, kLfoPlusNames[slot]);
					lfoPlusSet(son, snd, slot, e.v);
				}
				else if (ref >= kSubXRef && ref < kSubXRef + 2 * SX_COUNT) {  // (2026-11-13) SUB+
					int snd = (ref - kSubXRef) / SX_COUNT, slot = (ref - kSubXRef) % SX_COUNT;
					keepGesture(e.gesture, kSubXNames[slot]);
					subXSet(son, snd, slot, e.v);
				}
				else if (ref == kGenTargetRef)  // (2026-11-13) GEN's TARGET
					setGenTarget(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)));
				else if (yIsFm(yIndex(ref))) {  // (fm_wt) FM by another machine
					const int y = yIndex(ref);
					keepGesture(e.gesture, kFmNames[yFmSlot(y)]);
					yPlay(son, y, fmFromPanel(y, e.v));
				}
				else if (yIsFmx(yIndex(ref))) {  // (lot 0812D modfm) RATIO .. FAST
					const int y = yIndex(ref);
					keepGesture(e.gesture, kFmxNames[yFmxSlot(y)]);
					yPlay(son, y, std::isfinite(e.v) ? e.v : kFmxDef[yFmxSlot(y)]);
					if (yFmxSlot(y) == FX_OWNF && wholeVoice(familyOf(ySound(y))))  // (29/12) as another filter: the level heard stays
						handLevelFollow();
				}
				else if (yIsTable(yIndex(ref))) {  // (fm_wt) NEURO's table
					keepGesture(e.gesture, "Table Src");
					yPlay(son, yIndex(ref), std::isfinite(e.v) ? e.v : 0.f);
				}
				else if (yIndex(ref) >= 2) {  // (r2) a NATIVE setting (its offset)
					keepGesture(e.gesture, "NATIVE");
					yPlay(son, yIndex(ref), e.v);
				}
				else if (ref == kLayerRef)  // (2026-11-13) LAYER, SUB KEY
					setLayer(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)));
				else if (ref == kSubKeyRef)
					setSubKey(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)));
				else if (ref == kSonRef + SN_SHOW)
					dynShow = clampi(static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f)), SHOW_GLUE, SHOW_SENDS);  // (volume2) + SENDS
				else if (ref >= kSonRef && ref < kSonRef + SN_COUNT) {
					// (2026-11-05) SEND A / B, the glue and the duck in detail.
					keepGesture(e.gesture, kSonNames[ref - kSonRef]);
					sonSet(son, ref - kSonRef, e.v, knob[M_GLUE]);
				}
				else if (ref == kEditExtra + X_AUTOSTORE)
					setAutoStore(e.v >= 0.5f);
				else if (ref == kEditExtra + X_DUO)
					setDual(e.v >= 0.5f);
				else if (ref == kChainSonRef)
					setChainScene(e.v >= 0.5f);
				else if (ref == kEditExtra + X_NEXT || ref == kEditExtra + X_TIMES || ref == kEditExtra + X_BLEN)
					extraSet(ref - kEditExtra, static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : extraDefault(ref - kEditExtra))), e.gesture);
				else if (ref >= kEditExtra && ref < kEditExtra + X_COUNT && isGen(ref - kEditExtra)) {
					keepGesture(e.gesture, "GEN setting");
					genSet(ref - kEditExtra, static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : extraDefault(ref - kEditExtra))));
				}
				break;
			}
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: {
				int st = e.b, id = e.a;
				if (core::isEditInsLock(id)) {
					insertStepAsk(e);
					break;
				}
				// (2026-11-13, ultime v2_a) an X setting's cell (SEND A / B, LFO+, SUB+): its lock.
				if (st >= 0 && st < kSteps && xIndex(id) >= 0) {
					const int x = xIndex(id);
					const XInfo xi = xInfo(x);
					Step& s = editing().step[st];
					int l = s.lockOf(xLockId(x));
					if (e.op == core::EA_UNLOCK) {
						if (l < 0)
							break;
						keep("lock off step %d", st + 1);
						s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
						guide.say("STEP %d: %s unlocked", st + 1, xi.name);
						break;
					}
					keepGesture(e.gesture, "lock of a step");
					float v = clampf(std::isfinite(e.v) ? e.v : xi.lo, xi.lo, xi.hi);
					if (xi.stepped)
						v = static_cast<float>(std::lround(v));
					if (!s.setLock(xLockId(x), core::stepStore(xLockNorm(x, xValue(son, x)), xLockNorm(x, v), xInfo(x).stepped || xLockByIndex(x))))  // (r1, M4) a list: the index
						say("LOCKS: eight on this step already");
					break;
				}
				if (st >= 0 && st < kSteps && yIndex(id) >= kYFm) {  // (fm_wt) the cells of the FM, of the table
					const int y = yIndex(id);
					Step& s = editing().step[st];
					int l = s.lockOf(yLockId(y));
					if (e.op == core::EA_UNLOCK) {
						if (l < 0)
							break;
						keep("lock off step %d", st + 1);
						s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
						guide.say("STEP %d: %s unlocked", st + 1, yName(y));
						break;
					}
					keepGesture(e.gesture, "lock of a step");
					if (!s.setLock(yLockId(y), yStored(y, fmFromPanel(y, e.v))))
						say("LOCKS: eight on this step already");
					break;
				}
				if (st < 0 || st >= kSteps || id < 0 || id >= kParamCount)
					break;
				Step& s = editing().step[st];
				if (e.op == core::EA_UNLOCK) {
					int l = s.lockOf(id);
					if (l < 0)
						break;
					keep("lock off step %d", st + 1);
					s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
					stepCloses(s, id);
					guide.say("STEP %d: %s unlocked", st + 1, spec(id).name);
					break;
				}
				const Spec& sp = spec(id);
				keepGesture(e.gesture, "lock of a step");
				float v = clampf(e.v, sp.min, sp.max);
				if (stepped(id))
					v = static_cast<float>(std::lround(v));
				if (!s.setLock(id, core::stepStore(lockNorm(id, knob[id]), lockNorm(id, v), stepped(id) || familyLockId(id) || filterLockId(id))))  // (v2_a) FAMILY: the byte of before
					say("LOCKS: eight on this step already");
				else
					stepOpens(s, id);
				break;
			}
			case core::EA_INSERT: {
				uint8_t was = ins.s.fx;
				core::InsertState next = ins.s;
				if (!core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				if (next.fx != ins.s.fx)
					clearAppInsert();
				ins.s = next;
				if (ins.s.fx != was) {
					char msg[48];
					ins.sayText(msg, sizeof(msg));
					say(msg);
				}
				break;
			}
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				keepGesture(e.gesture, "MOD amount");
				mod.a.amount[e.a] = clampf(e.v, -1.f, 1.f);
				break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				int i = clampi(e.b, 0, kUserPatterns - 1);
				switch (e.a) {
					case core::SC_GO: sceneGo(i, false, c); break;
					case core::SC_NOW: sceneGo(i, true, c); break;
					case core::SC_STORE: storeScene(i); break;
					case core::SC_HOLD: holdScene(i); break;
					case core::SC_CLEAR: clearScene(i); break;
					case core::SC_COPY: copyScene(i); break;
					// (2026-11-04) The panel's "Chain to...": the gesture of the
					// scenes (scene held + scene), or no chain.
					case core::SC_CHAIN:
						if (e.element >= 0) {
							// (2026-11-04) a set: already there, nothing (the menu may be older)
							if (!(bank[i].chained() && bank[i].chainNext == e.element))
								chainScenes(i, e.element);
						}
						else if (bank[i].chained()) {
							keep("chain of pattern %d", i + 1);
							bank[i].chainNext = -1;
							bank[i].chainAny = false;  // (reanalyse 4)
							chainSay(i);
						}
						break;
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b, c); break;
			default: break;
		}
	}
	/// (fm_wt) A value of the panel's cell of FM setting `y` as the setting's
	/// (FROM: the cells leave the machine itself out), and back.
	static float fmFromPanel(int y, float v) {
		if (yIsFmx(y))  // (lot 0812D modfm) as it is
			return std::isfinite(v) ? clampf(v, kFmxMin[yFmxSlot(y)], kFmxMax[yFmxSlot(y)]) : kFmxDef[yFmxSlot(y)];
		if (yIsTable(y))
			return std::isfinite(v) ? clampf(v, 0.f, kTableSrcs - 1.f) : 0.f;
		if (!std::isfinite(v))
			return kFmDef[yFmSlot(y)];
		return yFmSlot(y) == FS_FROM ? static_cast<float>(fmFromOfCell(clampi(static_cast<int>(std::lround(clampf(v, 0.f, 255.f))), 0, kFmFromCells - 1))) : clampf(v, 0.f, 1.f);
	}
	static float fmToPanel(int y, float v) {
		if (yIsTable(y) || yIsFmx(y))
			return v;
		return yFmSlot(y) == FS_FROM ? static_cast<float>(fmFromToCell(core::fmFromSafe(static_cast<int>(std::lround(clampf(v, 0.f, 255.f))), kFmSelf))) : v;
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the arpeggio, what MUTATE changes.
	/// Then what the family of A and of B has of its own: ONDE's pages, the Xpander's matrix.
	enum MoreOwn { MS_ONDE = 100, MS_ONDES = 400, MS_XPM = 1000, MS_XPMS = 200 };
	static_assert(onde::P_COUNT <= MS_ONDES && racine::xpm::kAts <= MS_XPMS, "the numbers of MoreOwn");
	uint32_t appMoreKey() const { return static_cast<uint32_t>(familyOf(0) * 64 + familyOf(1)); }
	void appMoreOwn(appcore::MoreList& o) const {
		for (int s = 0; s < 2; s++) {
			o.element = s;
			const std::string pre = s ? "B" : "A";
			if (familyOf(s) == F_ONDE)
				onde::bass::more(o, MS_ONDE + s * MS_ONDES, pre, son.ond[s], kOndeSub, kOndeSubs);
			else if (familyOf(s) == F_XPANDER)
				racine::xpm::more(o, MS_XPM + s * MS_XPMS, pre,
				          [this, s](int f, int it) {
					          float c[racine::xpm::kCodes];
					          son.xpmCodes(s, c);
					          return racine::xpm::getField(c, f, it);
				          },
				          [this, s](int f, int it, int v, char* out, int size) {
					          float c[racine::xpm::kCodes];
					          son.xpmCodes(s, c);
					          racine::xpm::setField(c, f, it, v);
					          racine::xpm::fieldText(c, f, it, out, size);
				          });
		}
		o.element = 0;
	}
	void appMoreOwnSet(int k, float v) {
		const int s = k >= MS_XPM ? (k - MS_XPM) / MS_XPMS : (k - MS_ONDE) / MS_ONDES;
		if (s < 0 || s > 1 || familyOf(s) != (k >= MS_XPM ? F_XPANDER : F_ONDE))
			return;
		keepGesture(20000 + k, k >= MS_XPM ? "MATRIX" : "ONDE");
		if (k < MS_XPM)
			onde::bass::ownSet(son.ond[s], (k - MS_ONDE) % MS_ONDES, v);
		else if ((k - MS_XPM) % MS_XPMS < racine::xpm::kAts) {
			const racine::xpm::At a = racine::xpm::at((k - MS_XPM) % MS_XPMS);
			float c[racine::xpm::kCodes];
			son.xpmCodes(s, c);
			racine::xpm::setField(c, a.f, a.it, clampi(static_cast<int>(std::lround(v)), 0, racine::xpm::fieldMax(a.f)));
			son.xpmSet(s, c);
		}
	}
	void appMore(appcore::MoreList& o) const {
		o.kinds(PA_MUTATE_KIND, MK_COUNT, kMutKindNames);
		o.arpeggio(0, arp::kArpKeyModes);
		appMoreOwn(o);
		static const char* const kG[SPG_COUNT] = {"GEST_1", "GEST_2", "GEST_3", "GEST_4", "GEST_5", "GEST_6", "GEST_7", "GEST_8"};
		for (int g = 0; g < SPG_COUNT; g++)
			o.hold(kG[g], kSporeGestureNames[g], [set = o.sets(10 + g)](bool down) { set(down ? 1.f : 0.f); });
	}
	void appMoreSet(int k, float v) {
		if (k >= MS_ONDE)
			return appMoreOwnSet(k, v);
		if (k == 0 || (k < 7 && k > 0)) {
			keepGesture(9900 + k, "arp");
			if (k == 0)
				arpSwitch(v > 0.5f);
			else
				appcore::arpSet(arpK, k, v, arp::kArpKeyModes, genSeed ^ (arpDice++ * 0x9E37u));
		}
		else if (k >= 10 && k < 10 + SPG_COUNT) {  // a gesture of the cry held with the mouse, whatever the Push shows
			const uint8_t bit = static_cast<uint8_t>(1u << (k - 10));
			sporeMouse = static_cast<uint8_t>(v > 0.5f ? sporeMouse | bit : sporeMouse & ~bit);
		}
	}
#endif
	/// A button of the panel's editor (PanelAction): what the Push button does.
	void panelAction(int a, int arg, const Context& c) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		switch (a) {
			case PA_COPY_BA:
			case PA_COPY_AB: {
				int to = a == PA_COPY_AB ? 1 : 0;
				keepPanel(to ? "A copied over B" : "B copied over A");
				copySound(knob, 1 - to, to);
				copyFm(1 - to, to);
				guide.say("%c COPIED INTO %c (Undo)", to ? 'A' : 'B', to ? 'B' : 'A');
				break;
			}
			case PA_SWAP_AB:
				keepPanel("A and B exchanged");
				swapSounds();
				guide.say("A AND B EXCHANGED (Undo)");
				break;
			case PA_MUTATE: mutateOrWait(MK_ALL, c); break;  // (corr3) on the bar when the line plays, as New
			case PA_DICE: mutatePress(true); break;
			case PA_DOUBLE: doublePattern(); break;
			case PA_QUANTIZE: quantizePattern(); break;
			case PA_LATCH: toggleLatch(); break;
			case PA_ROLL:
				roll = !roll;
				rollGate = false;
				break;
			case PA_SEQ: seqToggle(); break;
			case PA_ACCENT: accentLatch = !accentLatch; break;
			case PA_OCT_DOWN:
			case PA_OCT_UP:
				keyOctave = clampi(keyOctave + (a == PA_OCT_UP ? 1 : -1), -kMaxOctave, kMaxOctave);
				guide.say("OCTAVE: %+d", keyOctave);
				break;
			case PA_FAMINIT: {
				int snd = arg ? 1 : 0;
				keepPanel(snd ? "sound B to its family" : "sound A to its family");
				openSound(familyOf(snd), knob + snd * kSoundParams);
				natFresh(snd);
				guide.say("%c: %.6s from start (Undo)", snd ? 'B' : 'A', kFamilyShort[familyOf(snd)]);
				break;
			}
			case PA_LINE: launchLine(arg, c); break;
			case PA_LINE_STOP: stopLine(); break;
			case PA_LINE_COPY: copyLine(); break;
			case PA_TLATCH:
				transposeLatch = !transposeLatch;
				if (!transposeLatch)
					knob[M_TRANSP] = 0.f;
				break;
			case PA_SYNC: syncBeat = !syncBeat; break;
			case PA_PATCH: pickPatch(arg); break;  // (v9 gen browse) GEN's style with it
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_GEN: genOrWait(-1, c); break;
			case PA_GEN_STYLE: genOrWait(clampi(arg, 0, GS_COUNT - 1), c); break;
			case PA_ANCHOR: anchorHand(); break;
			case PA_MUTATE_KIND: mutateOrWait(clampi(arg, 0, MK_COUNT - 1), c); break;
			default: break;
		}
	}
	/// What the panel's editor shows: every value by its ref, what the Push
	/// shows (the option "follow the Push"), the state of the buttons, the
	/// locks of the step the panel edits.
	void publishEditor() {
#ifdef PUSHRACK_APP
		appcore::showArpeggio(editor, arpK);
#endif
		for (int id = 0; id < kParamCount; id++)
			editor.show(id, knob[id]);
		for (int x = 0; x < X_COUNT; x++)
			editor.show(kEditExtra + x, extraValue(x));
		editor.show(kClipRef + CE_PAGE, static_cast<float>(page + 1));
		editor.show(kClipRef + CE_REST, 0.f);
		editor.show(kClipRef + CE_TIE, 0.f);
		editor.show(kClipRef + CE_OCT, static_cast<float>(keyOctave));
		editor.show(kRackNrgRef, static_cast<float>(rackNrg));
		editor.show(kChordFollowRef, static_cast<float>(chordFollow));  // (2026-11-05) wave 3: chord follow
		editor.show(kChordSrcRef, static_cast<float>(chordSrc));
		editor.show(kChainSonRef, chainScene ? 1.f : 0.f);
		editor.show(kOutSafeRef, outSafe ? 1.f : 0.f);  // (2026-11-12) OUTPUT
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < LP_COUNT; k++)
				editor.show(lfoPlusRef(s, k), son.lfoPlus(s, k));  // (2026-11-12) LFO+
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < SX_COUNT; k++)
				editor.show(subXRef(s, k), son.subX(s, k));  // (2026-11-13) SUB+
		editor.show(kLayerRef, son.layer);
		for (int s = 0; s < 2; s++)  // (r2) the natives
			for (int k = 0; k < kNatMax; k++)
				editor.show(natRef(s, k), natBase(familyOf(s), k, son.nat[s]));
		for (int y = kYFm; y < kYCount; y++)  // (fm_wt)
			editor.show(yRef(y), fmToPanel(y, yValue(son, y)));
		editor.show(kGenTargetRef, static_cast<float>(gen.target));
		editor.show(kSubKeyRef, son.subKey);
		for (int s = 0; s < 2; s++)  // (2026-11-23, v1 drives)
			editor.show(kDrvTypeRef + s, static_cast<float>(drvPlace(s)));
		for (int k = 0; k < SN_COUNT; k++)
			editor.show(kSonRef + k, sonValue(son, k, knob[M_GLUE], dynShow));
		shown.dynShow.store(dynShow, std::memory_order_relaxed);
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(edit, std::memory_order_relaxed);
		editor.showAction(PA_LATCH, latchOn());
		editor.showAction(PA_ROLL, roll);
		editor.showAction(PA_SEQ, seqOn);
		editor.showAction(PA_ACCENT, accentLatch);
		editor.showAction(PA_OCT_DOWN, keyOctave);
		editor.showAction(PA_OCT_UP, keyOctave);
		editor.showAction(PA_LINE, line);
		editor.showAction(PA_TLATCH, transposeLatch);
		editor.showAction(PA_SYNC, syncBeat);
		editor.showAction(PA_PATCH, sound);
		editor.showAction(PA_MUTATE, static_cast<int>(std::lround(knob[M_MUTATE] * 100.f)));
		editor.showAction(PA_DICE, static_cast<int>(mutateSeed % 1000u));
		editor.showAction(PA_GEN, kickForet ? 1 : 0);
		editor.showAction(PA_GEN_STYLE, gen.style);
		editor.showAction(PA_ANCHOR, anchorHeld() ? 1 : 0);
		editor.showAction(PA_MUTATE_KIND, mutateStyle());
		for (int i = 0; i < kUserPatterns; i++)  // (patterns32) the 32
			editor.showChain(i, bank[i].chained() ? bank[i].chainNext : -1);
		int n = 0;
		auto show = [&](const Step& s, uint8_t off) {  // `off`: the locks whose condition is not met (lockOff)
			for (const Lock& l : s.lock) {
				if ((off >> (&l - s.lock)) & 1u)
					continue;
				if (l.param >= 0 && l.param < kParamCount)
					editor.showLock(n++, l.param, lockValue(l, knob[l.param]), core::unpackStep(l.value));
				else if (int x = xOfLock(l.param); x >= 0)  // (2026-11-13, ultime v2_a) SEND A / B, LFO+, SUB+: their cells
					editor.showLock(n++, xRef(x), xLockValue(x, l, xValue(son, x)), core::unpackStep(l.value));
				else if (int y = yOfLock(l.param); y >= kYFm)  // (fm_wt)
					editor.showLock(n++, yRef(y), fmToPanel(y, yLockValue(y, l, yNow(y))), core::unpackStep(l.value));
				else if (l.param == kDoseRef)  // (28/12) the insert's
					editor.showLock(n++, core::editInsLock(0, false, -2), core::stepPlay(ins.s.mix, core::unpackStep(l.value)), core::unpackStep(l.value));
				else if (int m = insOfLock(l.param); m >= 0) {
					int place;
					float v;
					if (insLockPlace(m, l, place, v))
						editor.showLock(n++, core::editInsLock(0, false, core::insertSpec(ins.s.fx).main[m]), v, core::unpackStep(l.value));
				}
			}
		};
		int st = editor.lockPass(0, -1);
		if (st >= 0 && st < kSteps)
			show(editing().step[st], 0);
#ifdef PUSHRACK_APP
		else if (st >= kSteps && st < 2 * kSteps && selected >= 0 && selected < kUserPatterns)  // line B's, from the page
			show(bankB[selected].step[st - kSteps], 0);
#endif
		else
			st = -1;
		editor.showLocksEnd(st, n);
		// (28/12) The locks heard now: the step that plays, DUO: B's over A's (EditorLink::playedOf takes the first).
		n = 0;
		editor.lockPass(1, -1);
		if (wasRunning && seqOn) {
			if (duoNow() && lockPatternB >= 0 && lockStepB >= 0)
				show(bankB[lockPatternB].step[lockStepB], lockOff[1]);
			if (lockPattern >= 0 && lockStep >= 0)
				show(player.bank[lockPattern].step[lockStep], lockOff[0]);
		}
		editor.showLocksEnd(-1, n);
	}

	void encoder(int i, int delta, const Context& c) {
		if (i >= push::kEncoders)
			return;
		// (lot 1512, verrous) Fixed Length held + a step held: the encoder of a
		// locked setting turns that lock's condition (the lock paths read condTurn).
		struct CondTurn {
			int& v;
			CondTurn(int& r, int d) : v(r) { v = d; }
			~CondTurn() { v = 0; }
		} condGuard(condTurn, fixedHeld && view() == MODE_STEP && heldStep >= 0 ? delta : 0);
		if (bendPageOn()) {  // (lot2012 bend) a step held after the strip: its bend lock
			bendTurn(i, delta, c.shift);
			return;
		}
		// (2026-11-05, charter § live 3) A scene held: encoders 1-2 = its chain.
		if (int sh = sceneHeld(); sh >= 0 && i < 2) {
			sceneChainTurn(sh, i, delta);
			return;
		}
		// (lot2012 arp) PAS 7/7 ARP: the arpeggiator of the keys.
		if (devPage == DP_ARP) {
			arpTurn(i, delta, c.shift);
			return;
		}
		// (lot1512 ondebasse) VOICES, MACHINE encoder 6 (LEGATO's): MONO, LEGATO, POLY.
		if (devPage == DP_MACHINE && i == kVoicesEnc && !(view() == MODE_STEP && heldStep >= 0) && mod.learning < 0 && liveSet.learning < 0) {
			setVoicesPos(voicesPos() + (delta > 0 ? 1 : -1));
			return;
		}
		// (2026-11-05) RACK NRG, MACHINE encoder 8.
		if (devPage == DP_MACHINE && i == kRackNrgEnc && !(view() == MODE_STEP && heldStep >= 0)) {
			setRackNrg(rackNrg + (delta > 0 ? 1 : -1), 960);
			return;
		}
		// (2026-11-23, v1 drives) AMPLI encoder 8: the drive's TYPE and place
		// (with a step held: Drv Pos's lock, below, as before).
		if (devPage == DP_AMPLI && i == kDrvTypeEnc && !(view() == MODE_STEP && heldStep >= 0) && mod.learning < 0 && liveSet.learning < 0) {
			setDrvPlace(edit, drvPlace(edit) + (delta > 0 ? 1 : -1), 971);
			return;
		}
		// (2026-11-12) OUTPUT, SOURCE 2/2 encoder 8.
		if (devPage == DP_SUB && i == kOutSafeEnc && !(view() == MODE_STEP && heldStep >= 0)) {
			setOutSafe(delta > 0, 963);
			return;
		}
		// (2026-11-12) MOD 4/4 LFO+: the sound edited's. (2026-11-13) A target of
		// the jacks and of LIVE, a step's lock, as a param (xEncoder).
		if (devPage == DP_LFOPLUS) {
			if (i < LP_COUNT)
				xEncoder(lfoPlusRef(edit, i), delta, c);
			else if (i == kLfoFastEnc)  // (lot 0812D modfm) FAST
				yEncoder(yFmx(edit, FX_FAST), delta, c);
			return;
		}
		if (devPage == DP_AMPPITCH) {  // (lot 7) AMP PITCH+SUB ENV: FM's and SUB+'s own
			const int r = ampPitchRef(edit, i);
			if (r >= 0 && yIndex(r) >= 0)
				yEncoder(yIndex(r), delta, c);
			else if (r >= 0)
				xEncoder(r, delta, c);
			return;
		}
		if (devPage == DP_AMPMOD && ampNat(i) >= 0) {  // AMP MOD ENV: NATIVE's own
			yEncoder(yNat(edit, ampNat(i)), delta, c);
			return;
		}
		// (2026-11-13, ultime) SOURCE 3/4 SUB+: the sound edited's, as LFO+.
		if (devPage == DP_SUBPLUS) {
			if (i < SX_COUNT)
				xEncoder(subXRef(edit, i), delta, c);
			return;
		}
		// (2026-11-13) PAS 2/6 GEN encoder 7: TARGET.
		if (devPage == DP_GEN && i == kGenTargetEnc && !(view() == MODE_STEP && heldStep >= 0)) {
			setGenTarget(gen.target + (delta > 0 ? 1 : -1), 967);
			return;
		}
		// (2026-12-02, lot fm_wt) SOURCE FM: FROM, AMT, TONE of the sound edited; a
		// step held = their locks, LEARN of a jack or of LIVE (AMT, TONE).
		if (devPage == DP_FM) {
			if (i < FS_COUNT)
				yEncoder(yFm(edit, i), delta, c);
			else if (i < kFmxEnc0 + FX_FAST)  // (lot 0812D modfm) RATIO NORM F.FM P.ENV P.TIME
				yEncoder(yFmx(edit, i - kFmxEnc0), delta, c);
			return;
		}
		if (devPage == DP_TABLE) {  // (fm_wt) SOURCE TABLE
			tableEncoder(i, delta, c);
			return;
		}
		if (devPage == DP_AMPFILT && i == kVelVolEnc) {  // (lot 24) VEL>VOL: a step held = its lock, LEARN, LIVE
			yEncoder(yFmx(edit, FX_VVOL), delta, c);
			return;
		}
		if (devPage == DP_XMOD) {  // (lot2012 basses) SOURCE X-MOD: a step held = their locks, LEARN, LIVE
			if (i < kXmSlots)
				yEncoder(yFmx(edit, FX_XMODE + i), delta, c);
			return;
		}
		if (devPage == DP_FOLD) {  // (corr rythme, C13) FILTRE 2/2 FOLD: a step held = their locks, LEARN, LIVE
			if (i < kFoldPageSlots)
				yEncoder(yFmx(edit, foldPageSlot(i)), delta, c);
			return;
		}
		if (ondeShown()) {  // (lot1512 ondebasse) SOURCE 8/8 of ONDE: its pages
			ondeEncoder(i, delta, c);
			return;
		}
		if (devPage == DP_MATRIX || devPage == DP_AMPMOD) {  // (lot 0412 rares2) SOURCE MATRIX (lot 7: its ENV view)
			matrixEncoder(i, delta);
			return;
		}
		// (2026-11-13) SOURCE 4/4 LAYER: LAYER, SUB KEY.
		if (devPage == DP_LAYER) {
			// (r2) SOURCE 4/4 NATIVE: the natives of the sound edited, LAYER, SUB KEY;
			// a step held = their locks (yEncoder).
			int y = i == kLayerEnc ? 0 : i == kSubKeyEnc ? 1 : i < natCount(familyOf(edit)) ? yNat(edit, i) : -1;
			if (y >= 2 || (y >= 0 && view() == MODE_STEP && heldStep >= 0)) {
				yEncoder(y, delta, c);
				return;
			}
			if (view() == MODE_STEP && heldStep >= 0)
				return;
			// (r1) a LEARN pad tapped (CV IN / CV OUT): LAYER / SUB KEY = the target.
			int lref = i == kLayerEnc ? kLayerRef : i == kSubKeyEnc ? kSubKeyRef : -1;
			if (lref >= 0 && mod.learning >= 0 && (mod.learning < core::kModIns || mod.gesture()) && mod.learnWants(jackTable(), lref)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(jackTable(), lref);
				mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
				say(msg);
				return;
			}
			if (lref >= 0 && liveSet.learning >= 0 && liveLearn(lref))  // (relecture) or of LIVE
				return;
			if (i == kLayerEnc)
			{
				if (c.shift && son.layer >= static_cast<float>(LY_STAGES)) {  // (lot1512 ondebasse) Shift: ETAGES' mute / solo
					setStageFocus(stageFocus + (delta > 0 ? 1 : -1));
					return;
				}
				setLayer(static_cast<int>(son.layer) + (delta > 0 ? 1 : -1), 965);
			}
			else if (i == kSubKeyEnc)
				setSubKey(static_cast<int>(son.subKey) + (delta > 0 ? 1 : -1), 966);
			return;
		}
		// (2026-11-05) wave 3: chord follow, PAS 4/4 CHAIN encoders 5-6.
		if (devPage == DP_CHAIN && i == kChainSonEnc && !(view() == MODE_STEP && heldStep >= 0)) {  // (2026-12-01)
			setChainScene(delta > 0);
			return;
		}
		if (devPage == DP_CHAIN && (i == kChordFollowEnc || i == kChordSrcEnc) && !(view() == MODE_STEP && heldStep >= 0)) {
			int d = delta > 0 ? 1 : -1;
			if (i == kChordFollowEnc)
				setChordFollow(chordFollow + d, 961);
			else
				setChordSrc(chordSrc + d, 962);
			return;
		}
		if (cvPage()) {
			modEncoder(i, delta, c);
			return;
		}
		// (2026-11-05, sound batch) SEND A / B on FX 1/4, FX 4/4 DYN.
		if (sonEncoder(i, delta, c))
			return;
		if (insPage()) {
			// (2026-11-03) MIX, the dose: LEARN of a MOD jack or of LIVE, a step's lock.
			if (devPage == DP_INSERT && i == kDoseEncoder && doseEncoder(delta, c.shift))
				return;
			// (2026-11-13, ultime v2_a) encoders 4-8: LEARN, a step's lock.
			if (devPage == DP_INSERT && i >= 3 && insMainEncoder(i - 3, delta, c.shift))
				return;
			insertEncoder(i, delta, c.shift);
			return;
		}
		// A LEARN pad tapped (CV IN / CV OUT): the first control turned, in any
		// tab, is the target; its value does not move.
		if (mod.learning >= 0) {
			int id = paged() ? pageParam(devPage, i, edit) : (view() == MODE_STEP ? -1 : mainParam(i));
			if (mod.learnWants(jackTable(), id)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(jackTable(), id);
				mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
				say(msg);
				return;
			}
		}
		// A finger on a LIVE encoder + Device: the first control turned in a
		// tab takes its place; its value does not move.
		if (liveSet.learning >= 0 && paged() && liveLearn(pageParam(devPage, i, edit)))
			return;
		if (devPage == DP_ENV) {
			envTurn(i, delta, c);
			return;
		}
		if (devPage == DP_CLIP) {
			clipTurn(i, delta, c);
			return;
		}
		if (devPage == DP_STEP) {
			// (2026-11-04) PAS 6/6 STEP: a step held, its attributes (not locks).
			if (view() == MODE_STEP && heldStep >= 0)
				heldAttrTurn(i, delta, c);
			else
				guide.say("STEP: hold a step (Clip)");
			return;
		}
		if (paged()) {
			// A tab of Device: its controls, or with a step held (the pads of
			// STEP) their locks; Delete + a step held + an encoder = that lock off.
			int x = extraOf(devPage, i);
			if (x >= 0) {
				extraTurn(x, delta, c.shift);
				return;
			}
			int id = pageParam(devPage, i, edit);
			if (id < 0)
				return;
			if (view() == MODE_STEP && heldStep >= 0) {
				Step& s = editing().step[heldStep];
				stepEdited = true;
				if (deleteHeld) {
					int l = s.lockOf(id);
					if (l >= 0) {
						keep("lock off step %d", heldStep + 1);
						s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
						stepCloses(s, id);
						guide.say("STEP %d: %s unlocked", heldStep + 1, spec(id).name);
					}
					return;
				}
				keepGesture(200 + i, "lock of a step");
				lockTurn(heldStep, id, delta, c.shift);
			}
			else {
				keepGesture(3000 + id, spec(id).name);  // (2026-11-12) a gesture per target, not per encoder
				nudgeParam(id, delta, c.shift);
				if (id == M_GLUE)
					son.glueHand = 0.f;  // (2026-11-05) GLUE turned: its macro again
			}
			return;
		}
		if (view() == MODE_STEP && heldStep >= 0) {
			heldAttrTurn(i, delta, c);
			return;
		}
		if (view() == MODE_STEP) {
			noteTurn(i, delta, c);
			return;
		}
		liveEncoder(i, delta, c.shift);
	}
	/// (2026-11-05, sound batch) What Son.hpp's settings take on the encoders:
	/// FX 1/4 encoders 7-8 (SEND A / B), FX 4/4 DYN (SHOW, then the glue or
	/// the duck). Each turn with its Undo. False: not one of them.
	bool sonEncoder(int i, int delta, const Context& c) {
		int sn = sonSlotOf(devPage, i, dynShow);
		if (sn < 0 || delta == 0)
			return devPage == DP_DYN || devPage == DP_SENDDUCK;
		// (2026-11-13) SEND A / B: a target, a step's lock (xEncoder).
		if (sn == SN_SENDA || sn == SN_SENDB) {
			xEncoder(kSonRef + sn, delta, c);
			return true;
		}
		if (sn == SN_SHOW) {
			dynShow = clampi(dynShow + (delta > 0 ? 1 : -1), SHOW_GLUE, SHOW_SENDS);  // (volume2) GLUE, DUCK, SENDS
			return true;
		}
		if (sn == SN_DDEPTH || sn == SN_DRELEASE) {
			int id = sn == SN_DDEPTH ? M_SCDEPTH : M_SCREL;
			keepGesture(3000 + id, spec(id).name);  // (2026-11-12) a gesture per target, not per encoder
			nudgeParam(id, delta, c.shift);
			return true;
		}
		keepGesture(980 + sn, kSonNames[sn]);
		sonTurn(son, sn, delta, c.shift, knob[M_GLUE]);
		return true;
	}
	/// (2026-11-13, ultime) The encoder of an X setting (SEND A / B, LFO+, SUB+;
	/// `ref` its cell), as the encoder of a param: a LEARN pad tapped (CV IN /
	/// CV OUT) or a finger on a LIVE encoder = the target; a step held in STEP =
	/// its lock (Delete too = off); else the setting, one entry of Undo a gesture.
	void xEncoder(int ref, int delta, const Context& c) {
		int x = xIndex(ref);
		if (x < 0 || delta == 0)
			return;
		if (mod.learning >= 0 && (mod.learning < core::kModIns || mod.gesture()) && mod.learnWants(jackTable(), ref)) {
			char msg[48];
			keepModSlot(mod.learning);
			mod.learnTurn(jackTable(), ref);
			mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
			say(msg);
			return;
		}
		if (liveSet.learning >= 0 && liveLearn(ref))
			return;
		XInfo xi = xInfo(x);
		if (view() == MODE_STEP && heldStep >= 0) {
			Step& s = editing().step[heldStep];
			stepEdited = true;
			int l = s.lockOf(xLockId(x));
			if (deleteHeld) {
				if (l >= 0) {
					keep("lock off step %d", heldStep + 1);
					s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
					guide.say("STEP %d: %s unlocked", heldStep + 1, xi.name);
				}
				return;
			}
			if (condTurn) {  // (lot 1512, verrous) Fixed Length held: its condition
				lockCondTurn(xLockId(x), delta);
				return;
			}
			keepGesture(200 + (ref & 7), "lock of a step");
			// The lock turns as the setting does, from where it is.
			Son probe = son;
			xPlay(probe, x, l >= 0 ? xLockValue(x, s.lock[l], xValue(son, x)) : xValue(son, x));
			xTurn(probe, x, delta, c.shift, knob[M_GLUE]);
			float v = xValue(probe, x);
			if (!s.setLock(xLockId(x), core::stepStore(xLockNorm(x, xValue(son, x)), xLockNorm(x, v), xInfo(x).stepped || xLockByIndex(x))))  // (r1, M4) a list: the index
				say("LOCKS: eight on this step already");
			else {
				char t[16];
				xText(x, v, t, sizeof(t));
				guide.say("STEP %d: %s %s", heldStep + 1, xi.name, t);
			}
			return;
		}
		Son next = son;
		if (xTurn(next, x, delta, c.shift, knob[M_GLUE])) {
			keepGesture(3000 + ref, xi.name);
			son = next;
		}
	}
	/// (2026-11-13) An X setting on the display: its value as it plays ('~' while
	/// a jack or a route moves it), a step held's lock in its place.
	void xShown(int x, const Step* held, char* name, size_t ns, char* value, size_t vs) const {
		XInfo xi = xInfo(x);
		int l = held ? held->lockOf(xLockId(x)) : -1;
		std::snprintf(name, ns, "%s%s", xi.name, l >= 0 ? "*" : "");
		if (ns > static_cast<size_t>(push::kDisplayColumnWidth))
			name[push::kDisplayColumnWidth] = 0;
		float v = l >= 0 ? xLockValue(x, held->lock[l], xValue(son, x)) : xValue(son, x);
		float playedV;
		char t[24];
		if (l < 0 && mod.modulated(jackTable(), xRef(x), playedV)) {
			xText(x, playedV, t, sizeof(t));
			std::snprintf(value, vs, "~%s", t);
		}
		else
			xText(x, v, value, vs);
		if (l >= 0) core::offsetColumn(value, vs, core::unpackStep(held->lock[l].value));
		if (vs > static_cast<size_t>(push::kDisplayColumnWidth))
			value[push::kDisplayColumnWidth] = 0;
	}
	/// (r2) Y setting `y` (LAYER, SUB KEY, a native) as the display writes it.
	void yText(int y, float v, char* out, size_t size) const {
		if (y == 0)
			std::snprintf(out, size, "%s", kLayerNames[clampi(static_cast<int>(std::lround(v)), 0, kLayerModes - 1)]);
		else if (y == 1)
			std::snprintf(out, size, "%s", kSubKeyNames[clampi(static_cast<int>(std::lround(v)), 0, SK_COUNT - 1)]);
		else if (yIsFm(y))
			fmText(yFmSlot(y), v, out, size);
		else if (yIsTable(y))
			tableSrcText(static_cast<int>(std::lround(clampf(v, 0.f, 255.f))), out, size);
		else if (yIsFmx(y) && yFmxSlot(y) == FX_XRATIO)  // (lot2012 basses) as its MODE plays it
			xmodRatioText(son, ySound(y), v, out, size);
		else if (yIsFmx(y))
			fmxText(yFmxSlot(y), v, out, size);
		else {
			int snd = (y - 2) / kNatMax, k = (y - 2) % kNatMax, f = familyOf(snd);
			natText(f, k, natValue(f, k, v), out, size);
		}
	}
	const char* yName(int y) const {
		if (y < 2)
			return y ? "Sub Key" : "Layer";
		if (yIsFm(y))
			return kFmNames[yFmSlot(y)];
		if (yIsTable(y))
			return "TableSrc";
		if (yIsFmx(y))
			return kFmxNames[yFmxSlot(y)];
		return natInfo(familyOf((y - 2) / kNatMax), (y - 2) % kNatMax).name;
	}
	/// As xShown: its value as it plays ('~' moved by a jack), a step held's lock ('*').
	void yShown(int y, const Step* held, char* name, size_t ns, char* value, size_t vs) const {
		int l = held ? held->lockOf(yLockId(y)) : -1;
		std::snprintf(name, ns, "%s%s", yName(y), l >= 0 ? "*" : "");
		if (ns > static_cast<size_t>(push::kDisplayColumnWidth))
			name[push::kDisplayColumnWidth] = 0;
		float v = l >= 0 ? yLockValue(y, held->lock[l], yNow(y)) : yNow(y);
		if (yIsNat(y)) {  // (lot 2412 moteurs 3) a long list: the family of its choice over it
			const int f = familyOf((y - 2) / kNatMax), k = (y - 2) % kNatMax;
			const char* own = natInfo(f, k).name;
			const char* over = core::families::columnName(natInfo(f, k).steps, natValue(f, k, v), own);
			if (over != own)
				std::snprintf(name, std::min(ns, static_cast<size_t>(push::kDisplayColumnWidth) + 1), "%s%s", over, l >= 0 ? "*" : "");
		}
		float playedV;
		char t[24];
		if (l < 0 && mod.modulated(jackTable(), yRef(y), playedV)) {
			yText(y, playedV, t, sizeof(t));
			std::snprintf(value, vs, "~%s", t);
		}
		else
			yText(y, v, value, vs);
		if (l >= 0) core::offsetColumn(value, vs, core::unpackStep(held->lock[l].value));
		if (vs > static_cast<size_t>(push::kDisplayColumnWidth))
			value[push::kDisplayColumnWidth] = 0;
	}
	/// (r2) One detent of a native of the family (its value by one step of its
	/// own: a switch a position, a dial 1/100 of its travel, Shift 1/1000).
	static float natStep(int family, int k, float off, int delta, bool fine) {
		const NativeInfo& n = natInfo(family, k);
		float span = n.hi - n.lo;
		if (span <= 0.f)
			return off;
		if (n.stepped) {
			// (lot 2412 moteurs 3) a long list by families, Shift = the next one (core/Families.hpp)
			return natOffset(family, k, core::families::stepsValue(n.steps, n.lo, n.hi, natValue(family, k, off), delta, fine));
		}
		// (relecture) stopped where the value stops: past it, up to a hundred detents did nothing
		const float lo = std::max(-1.f, (n.lo - n.def) / span), hi = std::min(1.f, (n.hi - n.def) / span);
		return clampf(clampf(off, lo, hi) + static_cast<float>(delta) * (fine ? 0.001f : 0.01f), lo, hi);
	}
	// --- (2026-12-04, lot 0412 rares2) SOURCE MATRIX: the Xpander's matrix of the sound ------
	// As RACINE's page (PushRacine.hpp): encoder 1 the view (MATRIX, LFO, ENV,
	// RAMP), 2 which slot (1-20), LFO, ENV (1-5) or RAMP (1-4), 3-7 its
	// settings: MATRIX 3 Source 4 Dest 5 Amount (6 the slots used); LFO 3 Shape
	// 4 Rate 5 Delay 6 Sync; ENV 3 Delay 4 Attack 5 Decay 6 Sustain 7 Release;
	// RAMP 3 Time, 6-7 the lag's input and time. XPANDER only; Son::xpm of the
	// sound edited (Undo, scenes, the bank, the patch; no step lock).
	int xpmView = 0, xpmItem = 0;
	// --- (lot1512 ondebasse) SOURCE ONDE: the pages of CANOPEE's ONDE on the sound edited ---
	/// The pages shown: ONDE's but FILTER 1 and 2 (the family's filter is RACINE's, FILTRE).
	static constexpr int kOndeSubs = 15;
	static constexpr int kOndeSub[kOndeSubs] = {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 22, 12, 13, 14, 15};  // (lot 7) 22: ENV 4, on no page before
	static_assert(onde::kPageParams[22][0] == onde::envP(3, 0), "ONDE: ENV 4 is page 22");
	int ondeSub = 0;   // the ONDE page shown (index in kOndeSub)
	/// SOURCE 7/7 with the family ONDE: its pages (MATRIX is XPANDER's).
	/// (lot 7) or AMP's MOD ENV: its ENV 3 and ENV 4 (ENV 1 and 2 are SPORE's AMP and FILTER).
	bool ondeShown() const { return (devPage == DP_MATRIX || devPage == DP_AMPMOD) && familyOf(edit) == F_ONDE; }
	/// (lot 7) The NATIVE setting encoder `i` of AMP MOD ENV turns, -1 = none (ONDE, XPANDER: their own envelopes).
	int ampNat(int i) const {
		const int f = familyOf(edit);
		return f == F_ONDE || f == F_XPANDER ? -1 : natEnvAt(f, i);
	}
	/// What MATRIX shows: AMP MOD ENV is its ENV view, whatever the view chosen on SOURCE.
	int xpmViewNow() const { return devPage == DP_AMPMOD ? static_cast<int>(racine::xpm::V_ENV) : clampi(xpmView, 0, racine::xpm::V_COUNT - 1); }
	int xpmItemNow() const { return clampi(xpmItem, 0, racine::xpm::itemsOf(xpmViewNow()) - 1); }
	/// (corrjeu, 24/12) SOURCE's pages the sound edited does not hear (TABLE: NEURO's,
	/// MATRIX: XPANDER's and ONDE's, X-MOD: not a whole voice): Device walks past them.
	/// SOURCE held + a scene button still opens them, and no page changes its number.
	bool pageDeaf(int q) const {
		if (q == DP_TABLE)
			return familyOf(0) != F_NEURO && familyOf(1) != F_NEURO;
		if (q == DP_MATRIX)
			return familyOf(edit) != F_XPANDER && familyOf(edit) != F_ONDE;
		if (q == DP_AMPMOD)  // (lot 7) no envelope of its own
			return familyOf(edit) != F_XPANDER && familyOf(edit) != F_ONDE && natEnvAt(familyOf(edit), 0) < 0;
		return q == DP_XMOD && !xmodFamily(familyOf(edit));
	}
	int ondeLink = 0;  // MATRIX: the link shown (ONDE's LINK, a choice of the page, not of the sound)
	std::unique_ptr<onde::Engine> ondeView = std::make_unique<onde::Engine>();  // its words (valueText), never played
	/// (lot1512 ondebasse) MOD:ALL (the Instrument contract 6): the links of ONDE of the sound edited.
	int modLinkCount() const { return familyOf(edit) == F_ONDE ? onde::bass::linksUsed(son.ond[edit]) : 0; }
	bool modLinkText(int i, char* src8, char* dst8, float& amount) const {
		amount = 0.f;
		return familyOf(edit) == F_ONDE && onde::bass::linkText(son.ond[edit], i, src8, dst8, amount);
	}
	bool modLinkDelete(int i) {
		if (familyOf(edit) != F_ONDE || onde::bass::linkAt(son.ond[edit], i) < 0)
			return false;
		keepGesture(4199, "ONDE link off");
		onde::bass::linkDelete(son.ond[edit], i);
		say("ONDE: link off");
		return true;
	}
	/// The param of ONDE encoder `i` reaches on the page shown, -1 = none.
	int ondeParamAt(int i) const {
		if (i < 0 || i >= push::kEncoders)
			return -1;
		if (devPage == DP_AMPMOD)  // (lot 7) ENV 3, ENV 4
			return onde::envP(2 + i / 4, i % 4);
		const int id = onde::kPageParams[kOndeSub[clampi(ondeSub, 0, kOndeSubs - 1)]][i];
		if (id >= onde::V_SRC && id < onde::V_END)
			return onde::linkP(clampi(ondeLink, 0, onde::kLinks - 1), id - onde::V_SRC);
		return id;
	}
	/// The NATIVE setting (onde::bass::Level) encoder `i` turns, -1 = none.
	int ondeLevelAt(int i) const { return familyOf(edit) == F_ONDE ? onde::bass::levelOf(ondeParamAt(i)) : -1; }
	// --- (lot2012 atelier2) ATELIER's SEND -------------------------------------------
	/// A sound posted on onde::SendBus for SPORE (or ALL), polled every 256
	/// samples on the audio thread (a seqlock: nothing waits, nothing allocated).
	uint32_t ondeSeen = onde::SendBus::get().now();
	int ondeCheck = 0;
	int64_t sendId = -1;  // (1.7) the module's id: a sound sent to this machine alone
	bool ondeInbox() {
		float v[onde::P_COUNT];
		int at = core::kSendOpen;
		uint32_t ticket = 0;
		char n[onde::SendBus::kName];
		if (!onde::SendBus::get().take(ondeSeen, sendId, onde::SEND_SPORE, v, at, ticket, n, &ondeIn))
			return false;
		const int snd = ondeReceive(v, n, at);  // keep(): the Undo holds the tables of before
		ondeSentTo(ondeIn);
		core::SendTickets::get().landed(ticket, snd);
		return true;
	}
	// (lot2012 atelier4) The files of USER 1-8 and the drawing of DRAWN the sound of
	// ATELIER plays: ONDE's bodies play them (their own shelf, `ondeSent`; NEURO's
	// eight slots, `tables`, are not touched). One set for the machine, as NEURO's:
	// in the patch ("ondeSent") and the Undo, not in the scenes.
	onde::SentShelf ondeSent;
	onde::SentTables ondeSentNow, ondeIn;
	void ondeSentTo(const onde::SentTables& t) {
		if (ondeSentNow.same(t))
			return;
		ondeSentNow = t;
		ondeSent.post(ondeSentNow);
	}
	/// The sound into the family ONDE: the edited sound if it is ONDE, else the
	/// other one if it is, else the edited one turned to ONDE. One entry of Undo;
	/// held in Son as a sound set by the hand (the patch, the scenes). Its bass
	/// keeps what it owns (onde::bass::owned: both filters, ENV 1, the glide, the
	/// legato, the velocity on the amp, the level, the route, the law): those of
	/// ATELIER are lost; its levels of the mix go on the NATIVE settings; TONE 1 /
	/// TONE 2 at their middle (nothing added). The unison stays under QUALITY's
	/// most; the GEN tables play as ANALOG; no effects, no options of ATELIER.
	/// (1.7) `at` 0 / 1: into A / B, whatever they play. The sound it went to.
	int ondeReceive(const float* v, const char* name, int at = core::kSendOpen) {
		int snd = familyOf(edit) == F_ONDE ? edit : (familyOf(1 - edit) == F_ONDE ? 1 - edit : edit);
		if (at == 0 || at == 1)
			snd = at;
		keep("ONDE from ATELIER");
		if (familyOf(snd) != F_ONDE)
			knob[soundId(snd, S_FAMILY)] = static_cast<float>(F_ONDE);
		for (int p = 0; p < onde::P_COUNT; p++)
			if (!onde::keptParam(p) && !onde::bass::owned(p) && onde::bass::levelOf(p) < 0)
				son.ond[snd][p] = onde::bass::offsetOf(p, v[p]);
		for (int k = 0; k < onde::bass::L_COUNT; k++)
			son.nat[snd][k] = natOffset(F_ONDE, k, v[onde::bass::kLevelParam[k]]);
		knob[soundId(snd, S_TONE1)] = 0.5f;
		knob[soundId(snd, S_TONE2)] = 0.5f;
		// (1.6) at the level a GEN lands on: it kept the gain of the sound it replaces
		genMatch.start(knob, son.trimDb, kGenLandLufs + 20.f * std::log10(std::max(knob[M_VOLUME], 0.05f) / 0.8f));
		const bool unheard = snd ? knob[M_MORPH] < 0.02f : knob[M_MORPH] > 0.98f;
		if (at == snd)
			guide.say("SOUND %c: %.15s from ATELIER%s", snd ? 'B' : 'A', name, unheard ? (snd ? ", MORPH is on A" : ", MORPH is on B") : "");
		else
			guide.say("ONDE: %.15s from ATELIER%s", name, snd != edit ? (snd ? " (B)" : " (A)") : "");
		return snd;
	}
	/// (lot1512 ondebasse) MOD held + an encoder of ONDE's pages: the link from the
	/// gesture's source (the machine's LFO; a pad of the top row: its source) to
	/// that setting, its amount turned (Shift fine); Delete held: the link off; at
	/// 0 it goes. In the sound's links (ONDE's MATRIX shows it, MOD:ALL lists it).
	void ondeGestureTurn(int p) {
		if (mod.probing)
			return;
		mod.gestureTurns++;  // (corrmod) taken: a link of ONDE's own
		const int dst = onde::destOf(p);
		if (dst <= 0) {
			say("ONDE: this setting takes no link");
			return;
		}
		float* off = son.ond[edit];
		const int src = 1 + mod.gestureSource();
		int k = -1, free = -1;
		for (int i = 0; i < onde::kLinks; i++) {
			const int s = static_cast<int>(std::lround(onde::bass::valueOf(off, onde::linkP(i, onde::LK_SRC))));
			const int d = static_cast<int>(std::lround(onde::bass::valueOf(off, onde::linkP(i, onde::LK_DST))));
			if (s == src && d == dst && k < 0)
				k = i;
			if (s == onde::SRC_OFF && free < 0)
				free = i;
		}
		auto clear = [&](int i) {
			for (int f = 0; f < onde::LK_COUNT; f++)
				off[onde::linkP(i, f)] = onde::bass::offsetOf(onde::linkP(i, f), onde::bass::bodyDefaults()[onde::linkP(i, f)]);
		};
		if (mod.gestureKeep())
			keep("ONDE link");
		if (mod.gestureDelete) {
			if (k >= 0)
				clear(k);
			say(k >= 0 ? "ONDE link off" : "ONDE: no link from it here");
			return;
		}
		const float was = k >= 0 ? onde::bass::valueOf(off, onde::linkP(k, onde::LK_AMT)) : 0.f;
		const float amt = clampf(was + static_cast<float>(mod.gestureDelta) * (mod.gestureFine ? 0.002f : 0.01f), -1.f, 1.f);
		if (k < 0) {
			if (std::fabs(amt) < 1e-4f)
				return;
			if (free < 0) {
				say("ONDE: its 16 links are taken");
				return;
			}
			k = free;
			clear(k);
			off[onde::linkP(k, onde::LK_SRC)] = onde::bass::offsetOf(onde::linkP(k, onde::LK_SRC), static_cast<float>(src));
			off[onde::linkP(k, onde::LK_DST)] = onde::bass::offsetOf(onde::linkP(k, onde::LK_DST), static_cast<float>(dst));
		}
		if (std::fabs(amt) < 1e-4f) {
			clear(k);
			say("ONDE link off");
			return;
		}
		off[onde::linkP(k, onde::LK_AMT)] = onde::bass::offsetOf(onde::linkP(k, onde::LK_AMT), amt);
		char msg[48];
		std::snprintf(msg, sizeof(msg), "%s > %s %+d%%", onde::sourceName(src), onde::dests()[dst].name, static_cast<int>(std::lround(amt * 100.f)));
		say(msg);
	}
	/// (lot1512 ondebasse) ONDE's settings the jacks and the routes aim at: their values into
	/// eff[] before apply() (the others are not computed), then into `played` (the one a
	/// jack left: back to the sound's). Nothing aimed: nothing done.
	int ondeJackRef[core::kModIns + core::kModRoutes + 2 * kLocks] = {};
	int ondeJackN = 0;
	int ondeJackWas[core::kModIns + core::kModRoutes + 2 * kLocks] = {};
	int ondeJackWasN = 0;
	bool ondeRefOf(int r, int& snd, int& p) const {
		if (r < kOndeRef || r >= kPlayedOnde)
			return false;
		snd = (r - kOndeRef) / kOndeTargetMax;
		const int j = (r - kOndeRef) % kOndeTargetMax;
		if (j >= ondeTargets().n)
			return false;
		p = ondeTargets().p[j];
		return true;
	}
	void ondeJacksFill(float* eff) {
		const core::ModTable& jt = jackTable();
		ondeJackN = 0;
		// (lot1512 ondebasse) the locks of the steps that play; (lot2012 bend) their condition
		// failed: not (SPORE could not give them one before: all ALWAYS, the same)
		auto locks = [&](const Step& st, uint8_t off) {
			for (int l = 0; l < kLocks; l++) {
				if (st.lock[l].param != Step::kLockOnde || ((off >> l) & 1u) || st.lockOnde[l] == 0)
					continue;
				const int r = kOndeRef + st.lockOnde[l] - 1;
				int snd = 0, p = 0;
				if (!ondeRefOf(r, snd, p) || ondeJackN >= core::kModIns + core::kModRoutes)
					continue;
				const onde::ParamDef& d = onde::params()[p];
				eff[r] = d.lo + (d.hi - d.lo) * core::stepPlay(onde::lockNorm(p, onde::bass::valueOf(son.ond[snd], p)), core::unpackStep(st.lock[l].value));
				bool there = false;
				for (int k = 0; k < ondeJackN; k++)
					there = there || ondeJackRef[k] == r;
				if (!there)
					ondeJackRef[ondeJackN++] = r;
			}
		};
		if (lockPattern >= 0 && lockStep >= 0 && seqOn)
			locks(player.bank[lockPattern].step[lockStep], lockOff[0]);
		if (duoNow() && lockPatternB >= 0 && lockStepB >= 0 && seqOn)
			locks(bankB[lockPatternB].step[lockStepB], lockOff[1]);
		auto take = [&](int target) {
			if (!jt.valid(target))
				return;
			const int r = jt.t[target].ref;
			int snd = 0, p = 0;
			if (!ondeRefOf(r, snd, p))
				return;
			for (int k = 0; k < ondeJackN; k++)
				if (ondeJackRef[k] == r)
					return;  // locked: the jack over the lock (apply() adds to it)
			if (ondeJackN >= core::kModIns + core::kModRoutes)
				return;
			eff[r] = onde::bass::valueOf(sonPlays().ond[snd], p);
			ondeJackRef[ondeJackN++] = r;
		};
		for (int k = 0; k < core::kModIns; k++)
			if (mod.active(k))
				take(mod.a.target[k]);
		for (int k = 0; k < core::kModRoutes; k++)
			if (mod.routeActive(k))
				take(mod.a.route[k].target);
	}
	void ondeJacksPlay(const float* eff) {
		if (ondeJackN == 0 && ondeJackWasN == 0)
			return;
		int snd = 0, p = 0;
		for (int i = 0; i < ondeJackWasN; i++) {
			bool still = false;
			for (int k = 0; k < ondeJackN; k++)
				still = still || ondeJackRef[k] == ondeJackWas[i];
			if (!still && ondeRefOf(ondeJackWas[i], snd, p))
				played.ond[snd][p] = sonPlays().ond[snd][p];
		}
		for (int k = 0; k < ondeJackN; k++)
			if (ondeRefOf(ondeJackRef[k], snd, p))
				played.ond[snd][p] = onde::bass::offsetOf(p, std::isfinite(eff[ondeJackRef[k]]) ? eff[ondeJackRef[k]] : onde::bass::valueOf(sonPlays().ond[snd], p));
		for (int k = 0; k < ondeJackN; k++)
			ondeJackWas[k] = ondeJackRef[k];
		ondeJackWasN = ondeJackN;
	}
	/// (lot1512 ondebasse) ONDE's lock on the step held: turned from the setting (or its
	/// lock), Delete held = off. Its index: the setting among ONDE's targets, of A then of B.
	void ondeLockTurn(int p, int delta) {
		const int j = ondeTargetOf(p);
		if (j < 0) {
			say("ONDE: no lock on this one");
			return;
		}
		const int idx = ondeRef(edit, j) - kOndeRef;
		Step& s = editing().step[heldStep];
		stepEdited = true;
		const int l = s.ondeLockOf(idx);
		const char* nm = onde::dests()[onde::destOf(p)].name;
		if (deleteHeld) {
			if (l >= 0) {
				keep("lock off step %d", heldStep + 1);
				s.lock[l] = Lock(), s.lockCond[l] = 0, s.lockOnde[l] = 0;  // (lot2012 bend) its condition with it
				guide.say("STEP %d: %s unlocked", heldStep + 1, nm);
			}
			return;
		}
		if (condTurn) {  // (lot2012 bend) Fixed Length held: the condition of this ONDE lock (its own place), as RACINE
			if (l < 0) {
				guide.say("%.8s: no lock (turn first)", nm);
				return;
			}
			keepGesture(990, "condition of a lock");
			s.lockCond[l] = static_cast<uint8_t>(clampi(s.lockCond[l] + (delta > 0 ? 1 : -1), 0, C_COUNT - 1));
			guide.say("STEP %d %.8s: %s", heldStep + 1, nm, s.lockCond[l] == C_ALWAYS ? "always" : kCondNames[s.lockCond[l]]);
			return;
		}
		keepGesture(4300 + j, "lock of a step");
		const onde::ParamDef& d = onde::params()[p];
		float x = l >= 0 ? d.lo + (d.hi - d.lo) * core::stepPlay(onde::lockNorm(p, onde::bass::valueOf(son.ond[edit], p)), core::unpackStep(s.lock[l].value)) : onde::bass::valueOf(son.ond[edit], p);
		const char* fam = "";  // (familles) the long lists by families, Shift = the next one
		const int to = d.stepped ? onde::listTurn(p, static_cast<int>(std::lround(x)), delta, shiftHeldNow, &fam) : -1;
		if (to >= 0)
			x = static_cast<float>(to);
		else if (d.stepped)
			x += delta > 0 ? 1.f : -1.f;
		else
			x += (d.hi - d.lo) * 0.01f * static_cast<float>(delta) * (shiftHeldNow ? 0.1f : 1.f);
		x = clampf(x, d.lo, d.hi);
		if (!s.setOndeLock(idx, core::stepStore(onde::lockNorm(p, onde::bass::valueOf(son.ond[edit], p)), d.hi > d.lo ? (x - d.lo) / (d.hi - d.lo) : 0.f, d.stepped)))
			say("LOCKS: eight on this step already");
		else {
			char b[24];
			onde::bass::valuesOf(son.ond[edit], ondeView->v);  // the table a position is read in
			ondeView->textOf(p, d.stepped ? std::round(x) : x, b, sizeof(b));  // (relecture) a list by its name
			guide.say("STEP %d: %s %.8s", heldStep + 1, nm, b);
		}
	}
	void ondeEncoder(int i, int delta, const Context& c) {
		if (delta == 0)
			return;
		if (familyOf(edit) != F_ONDE) {
			say("ONDE: family ONDE only");
			return;
		}
		// (inserts6) MATRIX, Delete + encoder 1-4: the link shown deleted, one Undo (the turns
		// after the first find it empty). A step held: Delete takes its lock off, as ever.
		if (deleteHeld && i < 4 && devPage == DP_MATRIX && onde::kPageParams[kOndeSub[clampi(ondeSub, 0, kOndeSubs - 1)]][0] == onde::V_SRC && !mod.gesture() &&
		    !(view() == MODE_STEP && heldStep >= 0)) {
			float probe[onde::P_COUNT];
			std::memcpy(probe, son.ond[edit], sizeof(probe));
			const int n = onde::bass::deleteLinkOf(probe, ondeLink);
			if (n) {
				keep("ONDE link");
				std::memcpy(son.ond[edit], probe, sizeof(probe));
				char msg[40];
				onde::deletedText(ondeLink, n, msg, sizeof(msg));
				say(msg);
			}
			return;
		}
		const int p = ondeParamAt(i);
		if (p < 0)
			return;
		const int lv = onde::bass::levelOf(p);
		if (lv >= 0) {  // a level: the NATIVE setting (its lock with a step held, LEARN, LIVE)
			yEncoder(yNat(edit, lv), delta, c);
			return;
		}
		if (p == onde::P_LINK) {
			ondeLink = clampi(ondeLink + (delta > 0 ? 1 : -1), 0, onde::kLinks - 1);
			return;
		}
		if (onde::bass::owned(p)) {
			say(p == onde::P_GLIDE ? "ONDE: GLIDE = SOURCE Glide" : "ONDE: SPORE's (FILTER, AMP)");
			return;
		}
		if (mod.gesture()) {  // (lot1512 ondebasse) MOD held + an encoder: a link of ONDE from the gesture's source
			ondeGestureTurn(p);
			return;
		}
		if (view() == MODE_STEP && heldStep >= 0) {  // (lot1512 ondebasse) a step held: ONDE's lock of that setting
			ondeLockTurn(p, delta);
			return;
		}
		{  // (lot1512 ondebasse) a LEARN pad tapped (CV IN): this setting is the jack's target
			const int j = ondeTargetOf(p);
			const int ref = j >= 0 ? ondeRef(edit, j) : -1;
			if (ref >= 0 && mod.learning >= 0 && (mod.learning < core::kModIns || mod.gesture()) && mod.learnWants(jackTable(), ref)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(jackTable(), ref);
				mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
				say(msg);
				return;
			}
		}
		keepGesture(4100 + i, "ONDE");
		const onde::ParamDef& d = onde::params()[p];
		float x = onde::bass::valueOf(son.ond[edit], p);
		const char* fam = "";  // (familles) the long lists by families, Shift = the next one
		const int to = d.stepped ? onde::listTurn(p, static_cast<int>(std::lround(x)), delta, shiftHeldNow, &fam) : -1;
		if (to >= 0)
			x = static_cast<float>(to);
		else if (d.stepped)
			x += delta > 0 ? 1.f : -1.f;
		else
			x += (d.hi - d.lo) * 0.01f * static_cast<float>(delta) * (shiftHeldNow ? 0.1f : 1.f);
		{  // (lot2012 onde) ANALOG's Pos stops on its shapes; a hand on it reads them pure
			onde::bass::valuesOf(son.ond[edit], ondeView->v);
			x = onde::shapesTurn(ondeView->v, p, ondeView->v[p], clampf(x, d.lo, d.hi));
			if (ondeView->v[onde::P_SHAPES] > 0.5f)
				son.ond[edit][onde::P_SHAPES] = onde::bass::offsetOf(onde::P_SHAPES, 1.f);
		}
		son.ond[edit][p] = onde::bass::offsetOf(p, clampf(x, d.lo, d.hi));
		if (fam[0])
			guide.say("ONDE %s", fam);
	}
	void ondeColumn(int e, const Step* held, char* nm, size_t ns, char* val, size_t vs) const {
		nm[0] = val[0] = 0;
		if (familyOf(edit) != F_ONDE) {
			if (e == 0) {
				std::snprintf(nm, ns, "ONDE");
				std::snprintf(val, vs, "family");
			}
			return;
		}
		const int p = ondeParamAt(e);
		if (p < 0)
			return;
		const int lv = onde::bass::levelOf(p);
		if (lv >= 0) {
			yShown(yNat(edit, lv), held, nm, ns, val, vs);
			return;
		}
		std::snprintf(nm, ns, "%.8s", p == onde::P_LINK ? "Link" : onde::params()[p].name);
		if (p == onde::P_LINK) {
			std::snprintf(val, vs, "%d", ondeLink + 1);
			return;
		}
		if (onde::bass::owned(p)) {
			std::snprintf(val, vs, "%s", p == onde::P_GLIDE ? "SOURCE" : "SPORE");
			return;
		}
		onde::bass::valuesOf(son.ond[edit], ondeView->v);
		char b[24];
		ondeView->textOf(p, ondeView->v[p], b, sizeof(b));
		std::snprintf(val, vs, "%.8s", b);
		// (relecture) a step held: its lock, with the star, as on the other pages (yShown)
		const int j = held ? ondeTargetOf(p) : -1;
		const int l = j >= 0 ? held->ondeLockOf(ondeRef(edit, j) - kOndeRef) : -1;
		if (l >= 0) {
			const onde::ParamDef& d = onde::params()[p];
			const float stored = core::unpackStep(held->lock[l].value);
			const float x = d.lo + (d.hi - d.lo) * core::stepPlay(onde::lockNorm(p, ondeView->v[p]), stored);
			ondeView->textOf(p, d.stepped ? std::round(x) : x, b, sizeof(b));
			std::snprintf(val, vs, "%.8s", b);
			core::offsetColumn(val, vs, stored);
			std::snprintf(nm, ns, "%.7s*", d.name);
		}
	}
	void matrixEncoder(int i, int delta) {
		namespace xpm = racine::xpm;
		if (delta == 0)
			return;
		if (familyOf(edit) != F_XPANDER) {
			say(devPage == DP_AMPMOD ? "MOD ENV: none in this family" : "MATRIX: XPANDER, ONDE");
			return;
		}
		const int dir = delta > 0 ? 1 : -1;
		if (i == 0) {
			if (devPage == DP_AMPMOD)  // (lot 7) the envelopes alone
				return;
			xpmView = clampi(xpmView + dir, 0, xpm::V_COUNT - 1);
			xpmItem = clampi(xpmItem, 0, xpm::itemsOf(xpmView) - 1);
			guide.say("MATRIX: %s", xpm::kViewNames[xpmView]);
			return;
		}
		if (i == 1) {
			xpmItem = clampi(xpmItemNow() + dir, 0, xpm::itemsOf(xpmViewNow()) - 1);
			return;
		}
		const int f = xpm::fieldAt(xpmViewNow(), i);
		if (f < 0)
			return;
		keepGesture(3990 + i, "MATRIX");
		float c[xpm::kCodes];
		son.xpmCodes(edit, c);
		xpm::turnField(c, f, xpm::fieldIsGlobal(f) ? 0 : xpmItemNow(), delta, shiftHeldNow);
		son.xpmSet(edit, c);
	}
	void matrixColumn(int e, char* nm, size_t ns, char* val, size_t vs) const {
		namespace xpm = racine::xpm;
		nm[0] = val[0] = 0;
		if (familyOf(edit) != F_XPANDER) {
			if (e == 0 && devPage == DP_AMPMOD) {  // (lot 7)
				std::snprintf(nm, ns, "MOD ENV");
				std::snprintf(val, vs, "none");
			}
			else if (e == 0) {
				std::snprintf(nm, ns, "MATRIX");
				std::snprintf(val, vs, "XPANDER");
			}
			return;
		}
		float c[xpm::kCodes];
		son.xpmCodes(edit, c);
		static const char* kItem[xpm::V_COUNT] = {"Slot", "LFO", "ENV", "Ramp"};
		if (e == 0) {
			std::snprintf(nm, ns, "View");
			std::snprintf(val, vs, "%s", xpm::kViewNames[xpmViewNow()]);
			return;
		}
		if (e == 1) {
			std::snprintf(nm, ns, "%s", kItem[xpmViewNow()]);
			std::snprintf(val, vs, "%d/%d", xpmItemNow() + 1, xpm::itemsOf(xpmViewNow()));
			return;
		}
		if (xpmViewNow() == xpm::V_MATRIX && e == 5) {
			std::snprintf(nm, ns, "Used");
			std::snprintf(val, vs, "%d/20", xpm::slotsUsed(c));
			return;
		}
		const int f = xpm::fieldAt(xpmViewNow(), e);
		if (f < 0)
			return;
		std::snprintf(nm, ns, "%s", xpm::kFieldNames[f]);
		xpm::fieldText(c, f, xpm::fieldIsGlobal(f) ? 0 : xpmItemNow(), val, static_cast<int>(vs));
		if (vs > static_cast<size_t>(push::kDisplayColumnWidth))
			val[push::kDisplayColumnWidth] = 0;
	}

	// --- (2026-12-02, lot fm_wt) SOURCE TABLE: the player's wavetables in NEURO ----------------
	// The eight slots are the machine's (its scenes share them: a file loaded is
	// not in the Undo); which one a sound plays, TABLE SRC, is the sound's (Son).
	neurotable::Shelf tables;
	int tableCycle[neurotable::kSlots] = {};  // CYCLE as the Push turns it (a refused file waits for it)
	bool tableAsked[neurotable::kSlots] = {};  // a file asked, not answered yet (or waiting for CYCLE)
	bool tableEdited = false;                  // a table came by the hand: FREEZE thaws (the module)
	int tableWait = 0;
	/// Encoders 1 TABLE SRC (a lock, as FROM), 2 FILE (the next one of the
	/// folder into the slot chosen; on FACTORY: into the first empty slot,
	/// chosen at once; Delete held: the slot emptied), 3 CYCLE.
	void tableEncoder(int i, int delta, const Context& c) {
		if (i == 0) {
			yEncoder(kYTable + edit, delta, c);
			return;
		}
		if (i > 2 || delta == 0)
			return;
		const int dir = delta > 0 ? 1 : -1;
		int slot = son.tableSrc(edit) - 1;
		if (i == 2) {
			if (slot < 0 || (!tables.name(slot)[0] && !tableAsked[slot])) {
				say("CYCLE: choose a FILE first");
				return;
			}
			tableCycle[slot] = clampi(tableCycle[slot] + dir, 0, neurotable::CY_COUNT - 1);
			tables.asks.push({neurotable::AK_CYCLE, static_cast<int8_t>(slot), static_cast<int16_t>(tableCycle[slot])});
			return;
		}
		if (deleteHeld) {
			if (slot >= 0) {
				tables.asks.push({neurotable::AK_CLEAR, static_cast<int8_t>(slot), 0});
				tableAsked[slot] = false;
				tableCycle[slot] = neurotable::CY_AUTO;
				guide.say("USER %d emptied", slot + 1);
			}
			return;
		}
		if (slot < 0) {
			for (int k = 0; k < neurotable::kSlots && slot < 0; k++)
				if (!tables.name(k)[0] && !tableAsked[k])
					slot = k;
			if (slot < 0) {
				say("USER 1-8 full: choose Table Src");
				return;
			}
			keepGesture(3000 + yRef(kYTable + edit), "Table Src");
			son.table[edit] = static_cast<float>(slot + 1);
		}
		tableAsked[slot] = true;
		tableCycle[slot] = neurotable::CY_AUTO;  // another file: cut by itself first
		tables.asks.push({neurotable::AK_TURN, static_cast<int8_t>(slot), static_cast<int16_t>(dir)});
	}
	/// Once a sample: the tables that came (no lock, nothing freed here), and
	/// now and then what the worker has to say.
	void tablesTake() {
		const int came = tables.take([this](const neurotable::Table* t) { return engine.readsTable(t); });
		if (came >= 0) {
			const neurotable::Table* t = tables.raw(came);
			tableAsked[came] = false;
			tableCycle[came] = tables.cycleShown[came].load(std::memory_order_relaxed);
			if (t->frames > 0 && !t->byPatch) {
				tableEdited = true;
				guide.say("U%d %.12s %dx%d%s", came + 1, t->name, t->frames, t->size, t->rest ? " cut" : "");
			}
		}
		if (++tableWait < 256)
			return;
		tableWait = 0;
		neurotable::News n;
		while (tables.news.pop(n)) {
			if (n.slot >= 0 && n.slot < neurotable::kSlots && n.why != neurotable::W_CHOOSE && n.why != neurotable::W_SHORT && n.why != neurotable::W_LONG)
				tableAsked[n.slot] = false;
			if (n.why == neurotable::W_NO_FILES)
				say("Put WAVs in PushRack/Wavetables");
			else if (n.why == neurotable::W_CHOOSE)
				guide.say("%.10s %d: choose Cycle", n.name, n.frames);
			else
				guide.say("%.12s: %s", n.name, neurotable::whyText(n.why));
		}
	}
	/// Encoder `e` of the page TABLE on the display (held: a step's lock of TABLE SRC).
	void tableColumn(int e, const Step* held, char* nm, size_t ns, char* val, size_t vs) const {
		nm[0] = val[0] = 0;
		const int slot = son.tableSrc(edit) - 1;
		const neurotable::Table* t = tables.raw(slot);
		const bool named = t && t->name[0];
		switch (e) {
			case 0: yShown(kYTable + edit, held, nm, ns, val, vs); break;
			case 1:
				std::snprintf(nm, ns, "File");
				if (slot < 0)
					std::snprintf(val, vs, "turn");
				else if (tables.loading[slot].load(std::memory_order_relaxed))
					std::snprintf(val, vs, "...");
				else
					std::snprintf(val, vs, "%s", !named ? "empty" : t->frames > 0 ? "loaded" : "MISSING");
				break;
			case 2:
				std::snprintf(nm, ns, "Cycle");
				std::snprintf(val, vs, "%s", slot < 0 ? "--" : neurotable::kCycleNames[clampi(tableCycle[slot], 0, neurotable::CY_COUNT - 1)]);
				break;
			case 3:  // the file's name, on two lines
				if (named) {
					std::snprintf(nm, ns, "%.8s", t->name);
					if (std::strlen(t->name) > 8)
						std::snprintf(val, vs, "%.8s", t->name + 8);
				}
				break;
			case 4:
				if (t && t->frames > 0) {
					std::snprintf(nm, ns, "%d cyc", t->frames);
					std::snprintf(val, vs, "of %d", t->size);
				}
				break;
			case 5:
				if (t && t->frames > 0) {
					std::snprintf(nm, ns, "%s", t->stereo ? "L+R mono" : "mono");
					std::snprintf(val, vs, "%s", t->clm ? "clm" : t->rest ? "end cut" : "");
				}
				break;
			case 7:
				if (familyOf(edit) != F_NEURO) {
					std::snprintf(nm, ns, "NEURO");
					std::snprintf(val, vs, "only");
				}
				break;
			default: break;
		}
	}
	/// (2026-12-26) Y setting `y` as it plays with nothing on it (natBase(): the TAURUS in tune).
	float yStored(int y, float v) const {
		const bool dial = yIsNat(y) ? !natInfo(familyOf(ySound(y)), (y - 2) % kNatMax).stepped :
		                  yIsFm(y) ? yFmSlot(y) != FS_FROM : yIsFmx(y) && !kFmxStepped[yFmxSlot(y)];
		if (!dial) return yLockNorm(y, v);
		const float lo = yLow(y);
		return core::stepStore((yNow(y) - lo) / (1.f - lo), (v - lo) / (1.f - lo));
	}
	float yNow(int y) const { return yIsNat(y) ? natBase(familyOf(ySound(y)), (y - 2) % kNatMax, son.nat[ySound(y)]) : yValue(son, y); }
	/// What one detent makes of a value of Y setting `y`.
	float yTurned(int y, float from, int delta, bool fine) const {
		if (y == 0)
			return static_cast<float>(clampi(static_cast<int>(std::lround(from)) + (delta > 0 ? 1 : -1), 0, kLayerModes - 1));
		if (y == 1)
			return static_cast<float>(clampi(static_cast<int>(std::lround(from)) + (delta > 0 ? 1 : -1), 0, SK_COUNT - 1));
		if (yIsFm(y))
			return fmTurned(yFmSlot(y), from, delta, fine);
		if (yIsTable(y))
			return clampf(std::round(from) + (delta > 0 ? 1.f : -1.f), 0.f, kTableSrcs - 1.f);
		if (yIsFmx(y))
			return fmxTurned(yFmxSlot(y), from, delta, fine);
		return natStep(familyOf(ySound(y)), (y - 2) % kNatMax, from, delta, fine);
	}
	/// (r2) An encoder of SOURCE 4/4 NATIVE on Y setting `y`: LEARN of a jack or
	/// of LIVE, a step held = its lock (Delete held = off), else the setting.
	void yEncoder(int y, int delta, const Context& c) {
		if (y < 0 || y >= kYCount || delta == 0)
			return;
		const int ref = yRef(y);
		if (mod.learning >= 0 && (mod.learning < core::kModIns || mod.gesture()) && mod.learnWants(jackTable(), ref)) {
			char msg[48];
			keepModSlot(mod.learning);
			mod.learnTurn(jackTable(), ref);
			mod.assignedText(mod.lastLearned, jackTable(), msg, sizeof(msg));
			say(msg);
			return;
		}
		if (liveSet.learning >= 0 && liveLearn(ref))  // (fm_wt) (lot 0812D modfm); (relecture) the NATIVE settings too: what the table has
			return;
		auto turned = [&](float from) { return yTurned(y, from, delta, c.shift); };
		char t[16];
		if (view() == MODE_STEP && heldStep >= 0) {
			Step& s = editing().step[heldStep];
			stepEdited = true;
			int l = s.lockOf(yLockId(y));
			if (deleteHeld) {
				if (l >= 0) {
					keep("lock off step %d", heldStep + 1);
					s.lock[l] = Lock(), s.lockCond[l] = 0;  // (lot 1512, verrous) its condition with it
					guide.say("STEP %d: %s unlocked", heldStep + 1, yName(y));
				}
				return;
			}
			if (condTurn) {  // (lot 1512, verrous) Fixed Length held: its condition
				lockCondTurn(yLockId(y), delta);
				return;
			}
			keepGesture(260 + y, "lock of a step");
			float v = turned(l >= 0 ? yLockValue(y, s.lock[l], yNow(y)) : yNow(y));
			if (!s.setLock(yLockId(y), yStored(y, v)))
				say("LOCKS: eight on this step already");
			else {
				yText(y, v, t, sizeof(t));
				guide.say("STEP %d: %s %s", heldStep + 1, yName(y), t);
			}
			return;
		}
		if (y == 0) {
			setLayer(static_cast<int>(turned(son.layer)), 965);
			return;
		}
		if (y == 1) {
			setSubKey(static_cast<int>(turned(son.subKey)), 966);
			return;
		}
		float v = turned(yNow(y));
		if (v == yNow(y))
			return;
		keepGesture(3000 + ref, yName(y));
		yPlay(son, y, v);
		if (yIsFm(y) && !fmFamily(familyOf(ySound(y)))) {  // (fm_wt) said: nothing would be heard
			guide.say("%.8s takes no FM", kFamilyShort[familyOf(ySound(y))]);
			return;
		}
		if (yIsTable(y) && familyOf(ySound(y)) != F_NEURO) {
			guide.say("Table Src: NEURO only");
			return;
		}
		if (yIsFmx(y)) {  // (lot 0812D modfm) said: what would not be heard
			const int k = yFmxSlot(y), snd = ySound(y);
			if ((k == FX_RATIO || k == FX_NORM) && !fmFamily(familyOf(snd))) {
				guide.say("%.8s takes no FM", kFamilyShort[familyOf(snd)]);
				return;
			}
			if ((k == FX_RATIO || k == FX_NORM) && son.fmFrom(snd) == core::FMF_OFF) {
				guide.say("%.8s: choose FM From first", kFmxNames[k]);
				return;
			}
			if (k == FX_NORM && son.fmx[snd][FX_RATIO] >= 0.5f) {
				guide.say("FM Norm: RATIO is normed already");
				return;
			}
			if (fmxIsXm(k) && !xmodFamily(familyOf(snd))) {  // (lot2012 basses)
				guide.say(familyOf(snd) == F_ONDE ? "X-MOD: ONDE has its warps" : "X-MOD: %.8s is a whole voice", kFamilyShort[familyOf(snd)]);
				return;
			}
			if (k == FX_FFM && !ffmHeard(snd)) {
				guide.say("F.FM: 303, LADDER or ACID");
				return;
			}
		}
		yText(y, v, t, sizeof(t));
		guide.say("%.1s %.12s: %.16s", ySound(y) ? "B" : "A", yName(y), t);
	}
	/// (r2) The step's locks of LAYER, SUB KEY and the natives into `eff`: the
	/// step that plays (DUO: B's after A's).
	void playedYLocks(float* eff) const {
		auto take = [eff](const Step& s, uint8_t off) {  // `off`: the locks whose condition is not met (lockOff)
			int i = 0;
			for (const Lock& l : s.lock) {
				const int y = (off >> i++) & 1u ? -1 : yOfLock(l.param);
				if (y >= 0)
					eff[yRef(y)] = yLockValue(y, l, eff[yRef(y)]);
			}
		};
		if (lockPattern >= 0 && lockStep >= 0 && seqOn)
			take(player.bank[lockPattern].step[lockStep], lockOff[0]);
		if (duoNow() && lockPatternB >= 0 && lockStepB >= 0 && seqOn)
			take(bankB[lockPatternB].step[lockStepB], lockOff[1]);
	}
	/// The attributes of the step held: NOTE VEL LENGTH PROB COND MICRO RATCH
	/// SLIDE (the encoders of Clip, and of PAS 6/6 STEP).
	void heldAttrTurn(int i, int delta, const Context& c) {
		if (condTurn) {  // (lot 1512, verrous) Fixed Length held: VEL / RATCH as a lock with a condition
			attrCondTurn(i, delta);
			return;
		}
		Step& s = editing().step[heldStep];
		stepEdited = true;
		keepGesture(400 + i, "step settings");
		if (i == core::SA_NOTE) {
			int d = delta > 0 ? 1 : -1;
			if (c.shift)
				s.octave = static_cast<int8_t>(clampi(s.octave + d, -2, 2));
			else
				s.degree = static_cast<int8_t>(clampi(s.degree + d, -14, 21)), s.semi = 0;
			s.kind = ST_NOTE;
			return;
		}
		core::StepAttrs a = attrsOf(s);
		if (core::attrTurn(i, delta, c.shift, a, stepLimits()))
			attrsInto(a, s);
	}
	/// (2026-11-04) PAS 5/6 CLIP, the old row of Clip as encoders: PAGE (a
	/// detent = PAGE < / >), LEN (a detent = LEN - / +, Shift: 16), REST and
	/// TIE (step record: a detent right = one written), OCT (OCT - / +).
	void clipTurn(int i, int delta, const Context& c) {
		if (delta == 0)
			return;
		bool up = delta > 0;
		switch (i) {
			case CE_PAGE: stepRow(up ? core::ROW_PAGE_NEXT : core::ROW_PAGE_BACK, c); break;
			case CE_LEN: {
				int n = c.shift ? 16 : 1;
				int len = clampi(length() + (up ? n : -n), 1, kSteps);
				keepGesture(300, "length");
				editing().length = static_cast<uint8_t>(len);
				lengthByHand();
				guide.say("LENGTH: %d = %s", len, core::barsWord(len, rateClock.rate).t);
				break;
			}
			case CE_REST:
			case CE_TIE:
				if (!stepRecording(c)) {
					guide.say("%.4s: in step record (Record)", i == CE_REST ? "REST" : "TIE");
					break;
				}
				for (int k = 0; up && k < delta && k < kSteps; k++)
					stepRow(i == CE_REST ? core::ROW_REST : core::ROW_TIE, c);
				break;
			case CE_OCT: stepRow(up ? core::ROW_OCT_UP : core::ROW_OCT_DOWN, c); break;
			default: break;
		}
	}

	// --- the LIVE page (core/Live.hpp) ---------------------------------------------------
	/// The control LIVE encoder `i` turns: the one it was given, or its own.
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(jackTable(), i);
		return m ? m->ref : i < core::kLiveSlots ? mainParam(i) : -1;  // page 2: nothing of its own
	}
	/// An encoder of KEYS / PATTERNS (or of Push Core's console): its control,
	/// as its tab turns it (Shift = fine), with the Undo.
	void liveEncoder(int i, int delta, bool fine) {
		if (i < 0 || i >= core::kLiveAll)
			return;
		if (liveSet.assigned(i)) {
			int id = liveParam(i);
			if (id == kDoseRef) {
				// The insert's dose: as MIX turns it on FX 2/3 INSERT.
				if (!ins.turns(0, kDoseEncoder)) {
					say("DOSE: no insert (FX 2/5)");
					return;
				}
				keepGesture(3000 + id, "Dose");
				ins.turn(0, kDoseEncoder, delta, fine);
				return;
			}
			if (int x = xIndex(id); x >= 0) {  // (2026-11-13) SEND A / B, LFO+, SUB+
				Son next = son;
				if (xTurn(next, x, delta, fine, knob[M_GLUE])) {
					keepGesture(3000 + id, xInfo(x).name);
					son = next;
				}
				return;
			}
			if (int y = yIndex(id); y >= 0) {  // (fm_wt) LAYER, SUB KEY, the natives, the FM
				float v = yTurned(y, yNow(y), delta, fine);
				if (v != yNow(y)) {
					keepGesture(3000 + id, yName(y));
					yPlay(son, y, v);
				}
				return;
			}
			if (insRef(id)) {  // (v2_a) a main setting of the insert: as INSERT turns it
				int fx, k;
				core::insertModAt(id - kInsRefBase, fx, k);
				if (fx != ins.s.fx) {
					guide.say("LIVE: %.8s not in INSERT 2/5", core::insertSpec(fx).name);
					return;
				}
				for (int m = 0; m < core::kInsertMain; m++)
					if (core::insertSpec(fx).main[m] == k) {
						keepGesture(3000 + id, core::insertSpec(fx).p[k].name);
						ins.turn(0, 3 + m, delta, fine);
						break;
					}
				return;
			}
			keepGesture(3000 + id, spec(id).name);
			nudgeParam(id, delta, fine);
			return;
		}
		if (i >= core::kLiveSlots)
			return;
		keepGesture(i + 8 * edit, spec(mainParam(i)).name);
		nudgeParam(mainParam(i), delta, fine);
	}
	/// What KEYS shows over encoder `i`: the name and the value; its target in
	/// the table (-1 = its own).
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (id < 0) {  // page 2, nothing given
			std::snprintf(name, ns, "--");
			if (vs)
				value[0] = 0;
			return -1;
		}
		if (const core::ModTarget* m = liveSet.targetOf(jackTable(), i))
			core::Live::nameOf(*m, name, ns);
		else
			std::snprintf(name, ns, "%s", spec(id).name);
		if (id == kDoseRef) {
			// The insert's dose: its MIX, "--" with no effect there.
			if (vs)
				std::snprintf(value, vs, ins.s.fx ? "%d%%" : "--", static_cast<int>(std::lround(ins.s.mix * 100.f)));
			return liveSet.target(i);
		}
		if (int x = xIndex(id); x >= 0) {  // (2026-11-13) SEND A / B, LFO+, SUB+
			if (vs)
				xText(x, xValue(son, x), value, vs);
			return liveSet.target(i);
		}
		if (int y = yIndex(id); y >= 0) {  // (fm_wt)
			if (vs)
				yText(y, yNow(y), value, vs);
			return liveSet.target(i);
		}
		if (insRef(id)) {  // (v2_a) a main setting of the insert, "--" when its effect is not chosen
			int fx, k;
			core::insertModAt(id - kInsRefBase, fx, k);
			if (vs) {
				if (fx == ins.s.fx)
					core::insertValueText(fx, k, ins.s.p[fx][k], value, vs);
				else
					std::snprintf(value, vs, "--");
			}
			return liveSet.target(i);
		}
		valueShown(id, knob[id], value, vs);
		return liveSet.target(i);
	}
	/// A finger on / off an encoder; Delete held + a finger = back to its own.
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage());
		if (!down || !livePage() || !deleteHeld)
			return;
		char msg[48];
		if (liveSet.assigned(i)) {
			keep("LIVE %d back", i + 1);
			liveSet.reset(i);
		}
		liveSet.assignedText(i, jackTable(), spec(mainParam(i)).name, msg, sizeof(msg));
		say(msg);
	}
	/// Device (0xFF) with a finger on a LIVE encoder: LEARN for it; Note (0) = off.
	void liveDevice(int q) {
		char msg[48];
		if (q == 0xFF && livePage() && liveSet.touched) {
			int s = liveSet.arm();
			if (liveSet.learning >= 0)
				liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			say(msg);
		}
		else if (q == 0 && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			say(msg);
		}
	}
	/// Learning: control `id` of a tab takes the place; true = the turn was taken.
	bool liveLearn(int id) {
		if (!liveSet.learnWants(jackTable(), id))
			return false;
		char msg[48];
		keep("LIVE %d", liveSet.learning + 1);
		liveSet.learnTurn(jackTable(), id);
		liveSet.assignedText(liveSet.lastLearned, jackTable(), "", msg, sizeof(msg));
		say(msg);
		return true;
	}
	/// The panel's menu (UI thread), taken here with its entry of Undo.
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keep("LIVE");
		liveSet.applyAsk(s, index, jackTable());
		char msg[48];
		liveSet.askText(s, jackTable(), s < core::kLiveSlots ? spec(mainParam(s)).name : "", msg, sizeof(msg));
		say(msg);
	}

	// --- clock --------------------------------------------------------------------------
	int rollTicks() const { return core::kRepeatRateTicks[position(knob, M_ROLL)]; }
	/// The figure of the roll on its sixteenths: ALL, OFF KICK (not on the
	/// beat), OFF BEAT (the "and" only), GALLOP (the second sixteenth left out).
	bool figureAllows(int64_t sixteenth) const {
		int phase = static_cast<int>(sixteenth % 4);
		switch (position(knob, M_ROLLFIG)) {
			case FIG_OFFKICK: return phase != 0;
			case FIG_OFFBEAT: return phase == 2;
			case FIG_GALLOP: return phase != 1;
			default: return true;
		}
	}
	static bool rollDue(int64_t tick, float swing, int rate) {
		if (rate != machine::kTicksPerStep && rate != machine::kHalfStep)
			return tick % rate == 0;
		int64_t s;
		if (machine::stepStarts(tick, swing, s))
			return true;
		if (rate != machine::kHalfStep)
			return false;
		int phase = static_cast<int>(tick % machine::kTicksPerStep);
		bool off = s % 2 == 1;
		int late = static_cast<int>(swing * machine::kHalfStep);
		int start = off ? late : 0;
		int next = machine::kTicksPerStep + (off ? 0 : late);
		return phase == (start + next) / 2;
	}

	int64_t meterOriginSeen = 0;  // (lot2012 mesure2b) the meter's origin last seen (Core)
	bool meterAnchor = false;     // the line starts again on the next sixteenth
	bool landAnchor = false;      // (trous) a set landed: its line is counted from the bar line (below)
	int64_t coreTick = 0;         // Core's tick of the machineTick under way
	void onTransportReset() {
		// (2026-11-18, fix2) Stop with the clock already stopped (Core's TAILS
		// EMPTIED): the SUB's release and the echo go too (Engine::flushAll), if
		// the clock is still stopped a millisecond later (a Play also resets it).
		if (!wasRunning)
			stopAgain = 48;
		capCount = 0;  // CAPTURE: the ticks begin again at 0
		tickTimed = false;
		rateClock.stop();
		player.restart();
		playerB.restart();
		capCount = 0;  // CAPTURE: the ticks start again from 0
		landAnchor = false;
		rollGate = false;
		rollSince = 0;
	}

	/// A tick of Core. Core's grid first (a scene waiting for the bar lands on
	/// Core's bar, its sounds glide over MORPH bars of Core), then SPORE's own
	/// time: its RATE turns Core's ticks into its own (core/Rate.hpp), which
	/// machineTick() plays.
	void onTick(int64_t tick, const Context& c) {
		coreTick = tick;
		if (soundHold && ++holdTicks > core::kTicksPerWhole)  // (lot2012 scene) a bar at most
			soundHold = false;
		// (lot2012 mesure2b) The meter changed on this bar line (Core): the line starts
		// again on it, so that its bars are the new meter's (a 4/4 never changed: never).
		{
			const int64_t o = core::meter::current().origin;
			if (o != meterOriginSeen) {
				meterOriginSeen = o;
				meterAnchor = c.running && tick == o && o > 0;
			}
		}
		// (2026-11-13) A GEN / MUTATE of the hand waiting: Core's bar.
		if (pendAct && core::meter::isBarLine(tick))
			pendLand();
		if (pendingScene >= 0 && core::meter::isBarLine(tick))
			applyScene(pendingScene, barStart(tick, c) / machine::kTicksPerStep, true);
		else if (core::meter::isBarLine(tick))
			chainBar(tick, c);  // (2312 chaine)
		glideTick();
		rateClock.ask(ratePlayed(), c.running);  // (lot 0812) a MOD jack on RATE too
		rateClock.onCoreTick(tick, [&](int64_t t) { machineTick(t, c); });
	}
	/// Bar line `tick` of Core: a pattern starts there. SPORE's clock starts a
	/// bar of its own there; its tick (to launch the pattern on).
	int64_t barStart(int64_t tick, const Context& c) {
		rateClock.ask(ratePlayed(), c.running);
		return rateClock.realign(tick, [&](int64_t t) { machineTick(t, c); });
	}
	/// The rate that plays (a new one waits for Core's bar).
	int rate() const { return rateClock.rate; }

	/// A tick of SPORE's own time (Core's at NORMAL).
	void machineTick(int64_t tick, const Context& c) {
		// (2026-11-30) Not across a Stop: the pause was taken for one tick, and the
		// first note after Play held until the next one.
		if (tickTimed && samplesSinceTick > 0)
			samplesPerTick = static_cast<float>(samplesSinceTick);
		tickTimed = true;
		samplesSinceTick = 0;
		lastTick = tick;
		ticksInStep++;
		// A line waits for the bar (or the beat).
		if (pendingLine >= 0 && (syncBeat ? tick % core::kPPQN == 0 : core::meter::isBarLine(tick))) {
			bank[kLineSlot] = linePattern(pendingLine);
			line = pendingLine;
			pendingLine = -1;
			player.launch(kLineSlot, tick / machine::kTicksPerStep);
			selected = kLineSlot;
		}
		{  // (lot2012 arp) the arpeggio of the keys, on the machine's time and Core's swing
			ArpSink sk = arpSink();
			arpK.swing = c.swing;
			arpK.onTick(tick, sk);
		}
		// The roll.
		if (roll) {
			int rate = rollTicks();
			int64_t s16 = tick / machine::kTicksPerStep;
			if (rollDue(tick, c.swing, rate) && (rate != machine::kTicksPerStep || figureAllows(s16))) {
				rollGate = true;
				rollSince = 0;
				if (keysNote.active) {
					keysNote.trigger = true;
					keysNote.slide = false;
				}
			}
			else if (rollGate && ++rollSince >= std::max(1, rate / 2))
				rollGate = false;
		}
		// The sequencer, on the sixteenths.
		int64_t sixteenth;
		if (machine::stepStarts(tick, c.swing, sixteenth)) {
			ticksInStep = 0;
			if (seqOn) {
				PlayContext pc;
				pc.scale = c.scale;
				pc.root = c.root;
				pc.transpose = transpPlayed();  // (lot 0812) as they play (a MOD jack)
				pc.gate = transKind == TR_BUILD ? gatePlayed() * (1.f - 0.67f * transProgress) : gatePlayed();
				pc.samplesPerStep = machine::kTicksPerStep * (samplesPerTick > 0.f ? samplesPerTick : sr * 60.f / (bpmSeen * static_cast<float>(core::rateSpeed(rateClock.rate)) * core::kPPQN));
				if (sgOn(SG_GLIDE))
					pc.gate = 1.f;  // (2026-11-16) GLIDE held: the notes joined, so that each slides into the next
				pc.fill = fill || fillHeld();  // (2026-11-05) FILL held too
				pc.swingTicks = static_cast<int>(c.swing * machine::kHalfStep);
				pc.follow = followMode();  // (2026-11-05) wave 3: chord follow; (lot 0812B) STYLE resolved
				pc.chord = chordHeard;
				pc.walkApproach = gen.style == GS_WALKING;  // (corr2 rythme, R8)
				pc.feel = feel;  // (2026-11-17, SONS3 jeu) HUMAN
				const int wasPlaying = player.playing, wasQueued = player.queued;
				if (landAnchor) {
					// (trous) A set recalled in march kept the count of the line of before (a scene
					// launched at once, off the bar): its bass fell steps beside the rest of the rack.
					landAnchor = false;
					const double in = static_cast<double>(std::max<int64_t>(0, core::meter::tickInBar(coreTick)));
					const int64_t back = static_cast<int64_t>(in * core::rateSpeed(rateClock.rate) / machine::kTicksPerStep);
					player.passStart = player.origin16 = std::max<int64_t>(0, sixteenth - back);
					player.passNow = 0;
				}
				if (meterAnchor) {  // (lot2012 mesure2b) the new meter's first bar: step 1 of the line
					meterAnchor = false;
					player.passStart = player.origin16 = sixteenth;
					player.passNow = 0;
				}
				player.onSixteenth(sixteenth, pc);
				if (player.playing != wasPlaying && player.playing != wasQueued)
					chainArrived(player.playing);  // (2026-12-01) CHAIN = SCENE
				if (player.chainSkipped >= 0) {  // (lot 0812, RACINE's v10) it says so and goes on
					guide.say("CHAIN: PATTERN %s empty, goes on", session::sceneTag(player.chainSkipped));
					player.chainSkipped = -1;
				}
				// DUO: B's line, on A's pattern and pass (its own length).
				if (duoNow()) {
					playerB.playing = player.playing;
					playerB.queued = -1;
					playerB.passStart = player.passStart;
					playerB.origin16 = player.origin16;
					playerB.seed = player.seed ^ 0xB0B0u;
					pc.lane = 1;  // (SONS3 jeu) B's line: a lane of its own
					playerB.onSixteenth(sixteenth, pc);
				}
				else if (playerB.held || playerB.stepNow >= 0) {
					playerB.stop(playerB.queue);
					lockPatternB = lockStepB = -1;
				}
				recordTie(player.stepNow);
				if (follow && heldStep < 0 && player.playing == selected)
					page = clampi(core::stepPage(playerEdited().stepNow), 0, stepPages() - 1);
			}
		}
	}

	// --- audio --------------------------------------------------------------------------
	/// The controls as they play: the panel, and the locks of the step that plays.
	/// (2026-11-03) The insert's dose as it plays: as it is set, or the lock of
	/// the step that plays (DUO: B's step's after A's).
	float playedDose() const {
		float d = ins.s.mix;
		if (lockPattern >= 0 && lockStep >= 0 && seqOn)
			d = doseSlid(0, player.bank[lockPattern].step[lockStep], d);  // (2026-11-05) FILL held: its copy
		if (duoNow() && lockPatternB >= 0 && lockStepB >= 0 && seqOn)
			d = doseSlid(1, bankB[lockPatternB].step[lockStepB], d);
		return d;
	}
	// --- (lot 0812D, verrous, G2) the locks that slide --------------------------------------
	/// The step after the one whose locks play on lane `lane` (A 0, B 1), when
	/// that one slides (Step::glide): its locks are where they go. nullptr: no slide.
	const Step* slideNext(int lane) const {
		const int p = lane ? lockPatternB : lockPattern, st = lane ? lockStepB : lockStep;
		if (p < 0 || st < 0 || st >= kSteps || !seqOn)
			return nullptr;
		const Pattern& pat = lane ? bankB[p] : player.bank[p];
		if (!pat.step[st].glide)
			return nullptr;
		return &pat.step[(st + 1) % clampi(pat.length, 1, kSteps)];
	}
	float slidePhase(int lane) const { return core::stepPhase(lockAge[lane], lockLen[lane]); }
	/// The locks of `s` (lane `lane`) of one kind into `eff`: `slot(param)` its
	/// place there (-1: not this kind), `conv(lock)` its value, `steps(param)`
	/// a setting that jumps (a switch: it never slides). Sliding: from its value
	/// to the next step's lock of it, or to what `eff` holds when the next has
	/// none; a lock the next step has and this one not slides from `eff` to it.
	template <class Slot, class Conv, class Steps>
	void lockInto(int lane, const Step& s, float* eff, Slot&& slot, Conv&& conv, Steps&& steps) const {
		const Step* nx = slideNext(lane);
		const float ph = nx ? slidePhase(lane) : 0.f;
		// (lot 1512, verrous) A lock whose condition failed on this pass is as
		// none (the step's, `off`; the next step's, `nextOff`).
		const uint8_t off = lockOff[lane & 1], nextOff = lockNextOff[lane & 1];
		auto nextLock = [&](int param) {
			const int j = nx->lockOf(param);
			return j >= 0 && !((nextOff >> j) & 1u) ? j : -1;
		};
		for (int i = 0; i < kLocks; i++) {
			const Lock& l = s.lock[i];
			const int k = slot(l.param);
			if (k < 0 || ((off >> i) & 1u))
				continue;
			float v = conv(l);
			if (nx && !steps(l.param)) {
				const int j = nextLock(l.param);
				v = core::lockSlideAt(v, j >= 0 ? conv(nx->lock[j]) : eff[k], ph);
			}
			eff[k] = v;
		}
		if (nx)
			for (int j = 0; j < kLocks; j++) {
				const Lock& l = nx->lock[j];
				const int k = l.param == -1 ? -1 : slot(l.param);
				if (k < 0 || ((nextOff >> j) & 1u) || steps(l.param))
					continue;
				const int i = s.lockOf(l.param);
				if (i >= 0 && !((off >> i) & 1u))
					continue;
				eff[k] = core::lockSlideAt(eff[k], conv(l), ph);
			}
	}
	/// The dose (doseLocked) as it slides.
	float doseSlid(int lane, const Step& s, float d) const {
		float out[1] = {d};
		lockInto(lane, s, out, [](int id) { return id == kDoseRef ? 0 : -1; }, [d](const Lock& l) { return core::stepPlay(d, core::unpackStep(l.value)); }, [](int) { return false; });
		return out[0];
	}
	/// (2026-11-13) The step's locks of the X settings (SEND A / B, LFO+, SUB+)
	/// into `eff` (kPlayedX values): the step that plays (DUO: B's after A's).
	void playedXLocks(float* eff) const {
		auto take = [this, eff](int lane, const Step& s) {  // (lot 0812D) sliding too
			lockInto(lane, s, eff, [](int id) { int i = xOfLock(id); return i >= 0 ? xRef(i) : -1; },
			         [eff](const Lock& l) { int x = xOfLock(l.param); return xLockValue(x, l, eff[xRef(x)]); }, [](int id) { return xInfo(xOfLock(id)).stepped; });
		};
		if (lockPattern >= 0 && lockStep >= 0 && seqOn)
			take(0, player.bank[lockPattern].step[lockStep]);
		if (duoNow() && lockPatternB >= 0 && lockStepB >= 0 && seqOn)
			take(1, bankB[lockPatternB].step[lockStepB]);
	}
	/// (2026-11-13, ultime v2_a) The value of a lock of encoder 4-8 (`m`) of INSERT
	/// for the effect chosen, on that setting's range; false when the effect
	/// has nothing there. `place` its place in the table.
	bool insLockPlace(int m, const Lock& l, int& place, float& v) const {
		place = -1;
		int k = m >= 0 && m < core::kInsertMain ? core::insertSpec(ins.s.fx).main[m] : -1;
		place = core::insertModPlace(ins.s.fx, k);
		if (place < 0)
			return false;
		float lo, hi;
		bool stepped;
		core::insertModRange(ins.s.fx, k, lo, hi, stepped);
		v = lo + (hi - lo) * core::insertStep(ins.s, m, core::unpackStep(l.value));
		if (stepped)
			v = std::round(v);
		return true;
	}
	/// (v2_a) The step's locks of the insert's main settings into `eff`
	/// (kPlayedAll values): the step that plays (DUO: B's after A's).
	void playedInsLocks(float* eff) const {
		auto take = [this, eff](int lane, const Step& s) {  // (lot 0812D) sliding too (a switch jumps)
			auto slot = [this](int id) {
				int m = insOfLock(id), place;
				float v;
				return m >= 0 && insLockPlace(m, Lock(), place, v) ? kInsRefBase + place : -1;
			};
			auto conv = [this](const Lock& l) {
				int place;
				float v = 0.f;
				insLockPlace(insOfLock(l.param), l, place, v);
				return v;
			};
			auto steps = [this](int id) {
				int m = insOfLock(id);
				int k = m >= 0 && m < core::kInsertMain ? core::insertSpec(ins.s.fx).main[m] : -1;
				float lo, hi;
				bool stepped = true;
				if (k >= 0)
					core::insertModRange(ins.s.fx, k, lo, hi, stepped);
				return stepped;
			};
			lockInto(lane, s, eff, slot, conv, steps);
		};
		if (lockPattern >= 0 && lockStep >= 0 && seqOn)
			take(0, player.bank[lockPattern].step[lockStep]);
		if (duoNow() && lockPatternB >= 0 && lockStepB >= 0 && seqOn)
			take(1, bankB[lockPatternB].step[lockStepB]);
	}
	/// (lot 0812D, verrous, G2) A step's locks of the controls into `out`, as
	/// they slide (a switch, a number, FAMILY jump).
	void paramLocksInto(int lane, const Step& s, float* out) const {
		lockInto(lane, s, out, [](int id) { return id >= 0 && id < kParamCount ? id : -1; }, [out](const Lock& l) { return lockValue(l, out[l.param]); },
		         [](int id) { return familyLockId(id) || spec(id).kind == K_SWITCH || spec(id).kind == K_NUMBER; });
	}
	void effective(float* out) const {
		std::memcpy(out, soundKnob(), sizeof(knob));  // (lot2012 scene)
		bool duo = duoNow();
		if (lockPattern >= 0 && lockStep >= 0 && seqOn) {
			const Step& s = player.bank[lockPattern].step[lockStep];  // (2026-11-05) FILL held: its copy
			paramLocksInto(0, s, out);  // (lot 0812D) sliding too
			// Its ENV, over the locks: on both sounds (DUO: on A's, B has its line).
			stepEnvInto(out, s.env);
			if (!duo)
				stepEnvInto(out + kSoundParams, s.env);
		}
		// DUO: the step of B's line, its locks and its ENV.
		if (duo && lockPatternB >= 0 && lockStepB >= 0 && seqOn) {
			const Step& s = bankB[lockPatternB].step[lockStepB];
			paramLocksInto(1, s, out);  // (lot 0812D) sliding too
			stepEnvInto(out + kSoundParams, s.env);
		}
		// (2026-11-05) The rack ENERGY of Session, by RACK NRG: nothing (OFF),
		// SPORE's own ENERGY (both sounds: the filter opens, the envelope and
		// the drive rise; down, the other way), or the dose A<>B (as before).
		const int nrg = core::reachMode(rackNrg, RN_OFF, RN_ENERGY);  // (lot 0812B) the rack's ALL: OFF = ENERGY
		if (rackOffset != 0.f && nrg == RN_MORPH)
			out[M_MORPH] = clampf(out[M_MORPH] + rackOffset, 0.f, 1.f);
		else if (rackOffset != 0.f && nrg == RN_ENERGY)
			for (int snd = 0; snd < 2; snd++) {
				float* sp = out + snd * kSoundParams;
				sp[S_CUTOFF] = clampf(sp[S_CUTOFF] + 0.3f * rackOffset, 0.f, 1.f);
				sp[S_ENVAMT] = clampf(sp[S_ENVAMT] + 0.15f * rackOffset, 0.f, 1.f);
				sp[S_DRIVE] = clampf(sp[S_DRIVE] + 0.25f * rackOffset, 0.f, 1.f);
			}
		transitionMods(out);
	}

	/// (lot6) The note each line started while it was muted, its end not come yet: a tied note is
	/// played from the first tie heard after the unmute (it waited for the next note written, up
	/// to a whole pass later).
	Event behind[2];
	bool behindOn[2] = {false, false};
	/// A timed event of a player into its note (`w`) and the step whose locks play.
	void takeEvent(const Event& e, Wish& w, int& lp, int& ls) {
		const int line = &w == &seqNoteB ? 1 : 0;
		switch (e.type) {
			case Event::NOTE_ON:
				// (corr2 rythme, R1) Muted musically: no new note; the one held (a tie
				// the new note would have replaced) is let go into its release.
				if (notesOff) {
					w.active = false;
					behind[line] = e;
					behindOn[line] = true;
					break;
				}
				behindOn[line] = false;
				w.active = true;
				w.pitch = e.pitch;
				w.accented = e.accent;
				w.slide = e.slide;
				w.vel = e.accent ? 1.f : clampf(0.7f * e.vel, 0.f, 1.f);  // velocity 100 = 0.7, as ever
				w.trigger = true;
				w.serial = e.serial;
				lateNote(e, &w);  // (corr2 rythme, R8)
				if (&w == &seqNote)
					chordOn(e, w.vel);  // (lot1512 ondebasse) VOICES POLY: the step's chord
				break;
			case Event::NOTE_OFF:
				if (behindOn[line] && e.serial == behind[line].serial)
					behindOn[line] = false;
				// The end of the note that plays, not of one an early step replaced.
				if (e.serial == w.serial)
					w.active = false;
				if (&w == &seqNote && chordSerial && e.serial == chordSerial) {
					chordOff();  // (lot1512 ondebasse)
					chordSerial = 0;
				}
				break;
			default:
				lp = e.pattern;
				ls = e.step;
				if (behindOn[line] && !notesOff && lp >= 0 && lp <= kUserPatterns && ls >= 0 && (line ? bankB : bank)[lp].step[ls].kind == ST_TIE) {
					Event on = behind[line];
					on.slide = false;
					takeEvent(on, w, lp, ls);
				}
				break;
		}
	}
	/// The note of a voice from its owner `own` (1 keys, 2 the sequencer's
	/// `seq`, 3 the cable, 4 a note turned, 0 none); `was`, `last`: that voice's
	/// owner and note at the sample before.
	Play voice(int own, int& was, Play& last, Wish& seq, const Context& c) {
		Wish* w = own == 1 ? &keysNote : own == 2 ? &seq : own == 3 ? &cableNote : own == 4 ? &previewNote : nullptr;
		Play play;
		if (w) {
			play.gate = own == 1 && rolling(c) ? rollGate && keysNote.active : w->active;
			// (2026-11-17, SONS3 jeu) Core's tuning (not a cable's pitch: it comes tuned or not, as it is).
			// (lot0312) THEREMIN: the strip's volts on the keys and the line, SNAP after them.
			const float hand = (own == 1 || own == 2) && thereminSound() >= 0 ? thereminSnap(w->pitch + thereminVolts(), c) : w->pitch;
			play.pitch = (own == 3 ? w->pitch : core::tuning::volts(hand, c.root)) + (bend < 0.f ? 2.f * bend : bend);  // (v2-spore) Shift + strip: DIVE to two octaves down, RISE an octave up
			if (own == 2)  // (lot2012 bend) the step's bend lock (none: + 0, as before)
				play.pitch += lockBendSemis(&seq == &seqNoteB ? 1 : 0) / 12.f;
			play.trigger = w->trigger || own != was;
			play.slide = (own == was) && w->slide;
			play.accent = w->vel;
			play.accented = w->accented || accentLatch;
			if (play.trigger && !play.slide)
				w->slide = false;
		}
		else
			play.pitch = last.pitch;  // (2026-11-23) the accent's fall is smoothed by the bodies (Engine.hpp)
		was = own;
		last = play;
		return play;
	}

	/// (fm_wt) The FM of another machine in the sound as it plays this sample.
	bool fmPlays() const {
		for (int s = 0; s < 2; s++)
			if (played.fmFrom(s) != core::FMF_OFF && played.fm[s][FS_AMT] > 0.f)
				return true;
		return false;
	}
	/// ... or in what the patterns that play may bring (a lock, a jack or a
	/// route on the amount): FREEZE says no.
	bool fmHears() const {
		bool from = false, amt = false;
		const core::ModTable& jt = jackTable();
		for (int s = 0; s < 2; s++) {
			from = from || son.fmFrom(s) != core::FMF_OFF;
			amt = amt || son.fm[s][FS_AMT] > 0.f;
			const int t = jt.findRef(yRef(yFm(s, FS_AMT)));
			for (int k = 0; k < core::kModIns; k++)
				amt = amt || (t >= 0 && mod.a.target[k] == t);
			for (int r = 0; r < core::kModRoutes; r++)
				amt = amt || (t >= 0 && mod.a.route[r].target == t);
		}
		auto look = [&](const Pattern& p) {
			for (const Step& st : p.step)
				for (const Lock& l : st.lock) {
					const int y = yOfLock(l.param);
					if (!yIsFm(y))
						continue;
					from = from || (yFmSlot(y) == FS_FROM && l.value != core::FMF_OFF);
					amt = amt || (yFmSlot(y) == FS_AMT && l.value > 0);
				}
		};
		look(bank[clampi(player.playing, 0, kUserPatterns)]);
		if (duoNow())
			look(bankB[clampi(playerB.playing, 0, kUserPatterns)]);
		return (from && amt) || fmPlays();
	}

	// (corr2 rythme, R8, in the rack) A walking line in chord follow played the chord of
	// before on the one: the chord changes on the bar line and the machine that publishes
	// it (CANOPEE) may come a sample after RACINE (the root on the one 0 % in the rack).
	// A chord heard within 30 ms of a walking note's start tunes it again (no new attack).
	Event lateEv[2];
	Wish* lateWish[2] = {nullptr, nullptr};
	int lateAge[2] = {1 << 30, 1 << 30};
	void lateNote(const Event& e, Wish* w) {
		const int k = w == &seqNoteB ? 1 : 0;
		lateAge[k] = e.late ? 0 : 1 << 30;
		lateEv[k] = e;
		lateWish[k] = w;
	}
	void lateChord(const core::ChordNow& ch) {
		for (int k = 0; k < 2; k++) {
			if (lateAge[k] >= (1 << 30))
				continue;
			Event& e = lateEv[k];
			const bool other = ch.on && (ch.root != e.lateChRoot || ch.mask != e.lateChMask);
			if (other && lateAge[k] < static_cast<int>(0.03f * sr) && lateWish[k] && lateWish[k]->active && lateWish[k]->serial == e.serial && e.lateScale) {
				lateWish[k]->pitch = e.lateBase + static_cast<float>(core::chordFollowWalk(e.late, *e.lateScale, e.lateRoot, e.lateDeg, e.lateOct, e.lateTr, e.lateMode, ch)) / 12.f;
				e.lateChRoot = static_cast<int8_t>(ch.root);
				e.lateChMask = ch.mask;
			}
		}
	}
	void lateTick() {
		for (int& a : lateAge)
			if (a < (1 << 30))
				a++;
	}
	bool notesOff = false;  // (corr2 rythme, R1) In::notesOff of this sample
	bool engineFrozen = false;  // (freeze, 22/11) set by the module at each sample
	Out process(const In& in, const Context& c, bool voiceOn = true) {
		notesOff = in.notesOff;
		tablesTake();  // (fm_wt)
		ondeSent.tick([this](const neurotable::Table* t) { return engine.ondeReads(t); });  // (lot2012 atelier4)
		lateTick();  // (corr2 rythme, R8)
		chordHeard = in.chord;  // (2026-11-05) wave 3: chord follow
		lateChord(chordHeard);  // (corr2 rythme, R8) a walking note just started: tuned to the chord heard now
		samplesSinceTick++;
		if (++ondeCheck >= 256) {  // (lot2012 atelier2) a sound sent by ATELIER
			ondeCheck = 0;
			ondeInbox();
		}
		if (!c.running) {  // Play starts from Core's tempo (bpmSeen)
			tickTimed = false;
			samplesPerTick = 0.f;
		}
		if (in.bpm > 20.f)
			bpmSeen = in.bpm;
		if (!c.running && arpK.on) {  // (lot2012 arp) clock stopped: the arpeggio on its own clock
			ArpSink sk = arpSink();
			arpK.swing = c.swing;
			arpFree.sample(bpmSeen, sr, [&](int64_t t) { arpK.onTick(t, sk); });
		}
		// FORET's kick pattern, for GEN (the display says which kick it hears).
		frameNow = in.frame;
		if (++kickCheck >= 512) {
			kickCheck = 0;
			uint64_t bits;
			int len;
			kickForet = kickRead(bits, len);
		}
		// SPORE's ticks that fall between two of Core's (DOUBLE, TRIPLET...), at their sample.
		if (c.running)
			rateClock.onSample(sr, bpmSeen, [&](int64_t t) { machineTick(t, c); });
		else
			rateClock.ask(position(knob, M_RATE), false);
		for (float& t : scenePress)
			if (t >= 0.f)
				t += dt;
		guide.advance(dt);
		undo.advance(dt);
		if (heldStep >= 0)
			heldTime += dt;
		if (stopAgain > 0 && --stopAgain == 0 && !c.running) {
			engine.flushAll();  // (fix2) Stop again
			ins.flush();
		}
		if (!c.running && wasRunning) {
			rateClock.stop();
			// (2026-11-17, crash test) Stop empties the filters and the insert.
			engine.flushTails();
			ins.flush(true);
			if (pendingScene >= 0)
				applyScene(pendingScene, 0, false);
			glideLeft = 0;
			player.stop(player.queue);
			playerB.stop(playerB.queue);
			// (2312 chaine) the end of a short note was dropped with the queue: Play on a line that
			// starts with a rest sounded that note again.
			seqNotesOff();
		}
		wasRunning = c.running;
		if (pendAct && !c.running)
			pendLand();  // (2026-11-13) the clock stopped: what waited lands now

		// The sequencer's timed events (DUO: B's line into its own note).
		lockAge[0] += 1.0;  // (lot 0812D, verrous, G2) the step whose locks play goes on
		lockAge[1] += 1.0;
		player.queue.advance([this](const Event& e) {
			if (e.type == Event::NOTE_ON && recSkipStep >= 0 && !recSkipB && e.step == recSkipStep && e.pattern == player.playing) {
				const bool now = player.sixteenthNow == recSkipSixteenth;
				recSkipStep = -1;
				if (now)
					return;  // (lot 2012, record) the hand played it a moment ago
			}
			chainEarly(e);  // (2312 chaine)
			takeEvent(e, seqNote, lockPattern, lockStep);
			if (e.type == Event::STEP) {
				lockAge[0] = 0.0;
				lockLen[0] = e.len;
				lockOff[0] = e.lockOff;  // (lot 1512, verrous)
				lockNextOff[0] = e.nextOff;
			}
		});
		playerB.queue.advance([this](const Event& e) {
			if (e.type == Event::NOTE_ON && recSkipStep >= 0 && recSkipB && e.step == recSkipStep && e.pattern == player.playing) {
				const bool now = playerB.sixteenthNow == recSkipSixteenth;  // (relecture) as A's
				recSkipStep = -1;
				if (now)
					return;
			}
			takeEvent(e, seqNoteB, lockPatternB, lockStepB);
			if (e.type == Event::STEP) {
				lockAge[1] = 0.0;
				lockLen[1] = e.len;
				lockOff[1] = e.lockOff;  // (lot 1512, verrous)
				lockNextOff[1] = e.nextOff;
			}
		});
		lateChord(chordHeard);  // (corr2 rythme, R8) a note of this sample read on the chord of before

		// A cable in GATE, or a Chords next door (handed in as a cable).
		bool cg = cableGate.process(sane(in.gate));
		if (cg && !cableWas) {
			cableNote.trigger = true;
			cableNote.slide = false;
		}
		cableWas = cg;
		cableNote.active = cg;
		if (cg && cableNote.pitch != in.voct && !cableNote.trigger)
			cableNote.slide = knob[M_LEGATO] >= 0.5f;
		cableNote.pitch = in.voct;
		cableNote.accented = in.accent >= 1.f;
		cableNote.vel = 0.8f;

		// A note turned on an encoder, heard a moment while the clock is stopped.
		if (previewLeft > 0.f) {
			previewLeft -= dt;
			if (previewLeft <= 0.f)
				previewNote.active = false;
		}
		if (c.running)
			previewNote.active = false;

		// Who has the voice: the keys (the 303's rule), then a note turned,
		// then the sequencer, then the cable. DUO: B's line has a voice of its
		// own; the keys and a note turned play the line of the sound edited.
		bool duo = duoNow();
		bool handB = duo && edit == 1;
		bool keysOwn = keysNote.active && !transposeMode;
		owner = keysOwn && !handB ? 1 : previewNote.active && !handB ? 4 : (c.running && seqOn && seqNote.active ? 2 : (cableNote.active ? 3 : 0));
		Play play = voice(owner, ownerWas, lastPlay, seqNote, c);
		Play playB;
		if (duo) {
			ownerB = keysOwn && handB ? 1 : previewNote.active && handB ? 4 : (c.running && seqOn && seqNoteB.active ? 2 : 0);
			playB = voice(ownerB, ownerWasB, lastPlayB, seqNoteB, c);
		}
		else {
			ownerB = ownerWasB = 0;
			seqNoteB.active = false;
		}
		keysNote.trigger = seqNote.trigger = seqNoteB.trigger = cableNote.trigger = previewNote.trigger = false;
		// (2026-11-16) GLIDE held: a note that starts while the one before still
		// sounds slides into it.
		if (sgAmt[SG_GLIDE] > 0.5f) {
			if (play.trigger && play.gate && glideGateWas[0])
				play.slide = true;
			if (duo && playB.trigger && playB.gate && glideGateWas[1])
				playB.slide = true;
		}
		glideGateWas[0] = play.gate;
		glideGateWas[1] = duo && playB.gate;

		// (v10, v8 perf) At rest (the clock stopped, the engine asleep, nothing held,
		// 4 s of silence out of the inserts too): the controls, the jacks and the
		// inserts are looked at one sample in 16. SPORE stopped cost 3 % of a core
		// with its engine asleep: a thousand controls copied at every sample.
		if (!c.running && doze.asleep && !engineFrozen && voiceOn && outQuiet >= static_cast<int>(4.f * sr) && !play.gate && !play.trigger
		    && !(duo && (playB.gate || playB.trigger)) && !declickAsk && declickLeft == 0 && glideLeft == 0 && !genMatch.on
		    && !in.cvOutWired[0] && !in.cvOutWired[1] && (++restCount & 15) != 0) {
			Out rest;
			rest.cv = play.pitch;
			return rest;
		}

		// kPlayed values: the controls, then the insert's dose (2026-11-03).
		// (2026-11-13) then every cell up to SUB+'s: the X settings (SEND A / B,
		// LFO+, SUB+) as the hand set them, a step's lock over them.
		// (2026-11-13, ultime v2_a) then the insert's main settings (the effect
		// chosen's places), a step's lock over them.
		// (lot2012 scene) The scene's sound lands with its first note (the sample of before:
		// a note on the bar sounds as it did), once what sounded is silent, or the clock stopped.
		if (soundHold && (play.trigger || (duo && playB.trigger) || !c.running || doze.asleep || holdQuiet >= static_cast<int>(0.05f * sr)))
			soundHold = false;
		const Son& sp = sonPlays();  // (relecture) `son`, or what is held or glides
		float eff[kPlayedOnde];  // (lot1512 ondebasse) + ONDE's targets
		effective(eff);
		for (int k = kParamCount; k < kPlayedAll; k++)
			eff[k] = 0.f;
		eff[kDoseRef] = playedDose();
		for (int i = 0; i < kXCount; i++)
			eff[xRef(i)] = xValue(sp, i);
		playedXLocks(eff);
		eff[kLayerRef] = sp.layer;  // (r1) LAYER and SUB KEY: targets of the jacks
		eff[kSubKeyRef] = sp.subKey;
		for (int s = 0; s < 2; s++)  // (r2) the NATIVE offsets: targets of the jacks too
			for (int k = 0; k < kNatMax; k++)
				eff[natRef(s, k)] = natBase(static_cast<int>(std::lround(eff[soundId(s, S_FAMILY)])), k, sp.nat[s]);  // (2026-12-26) TAURUS in tune
		for (int y = kYFm; y < kYCount; y++)  // (fm_wt)
			eff[yRef(y)] = yValue(sp, y);
		playedYLocks(eff);  // (r2) LAYER, SUB KEY and the natives: a step's locks
		{
			int places[core::kInsertMain];
			int n = core::insertModPlaces(ins.s, places);
			for (int k = 0; k < n; k++)
				eff[kInsRefBase + places[k]] = core::insertModValue(ins.s, places[k]);
			playedInsLocks(eff);
		}
		// The MOD jacks onto the controls as they play (the knobs do not move).
		mod.setJacks(in.mod, in.modWired, in.cvOutWired);
		// (2026-11-05) The routes of MOD: a setting of A takes the LFO of A, of
		// B that of B, the machine's the two as the morph mixes them.
		{
			const core::ModTable& jt = jackTable();
			// One pass instead of four over the same (usually empty) routes.
			engine.lfo[0].wanted = engine.lfo[1].wanted = false;
			for (int k = 0; k < core::kModRoutes; ++k) {
				const auto& link = mod.a.route[k];
				if (!mod.routeActive(k) || link.source != core::MSRC_LFO || !jt.valid(link.target)) continue;
				const char* pre = jt.t[link.target].prefix;
				if (!*pre || !std::strcmp(pre, "A")) engine.lfo[0].wanted = true;
				if (!*pre || !std::strcmp(pre, "B")) engine.lfo[1].wanted = true;
				if (engine.lfo[0].wanted && engine.lfo[1].wanted) break;
			}
			auto source = [this, &jt](int src, int t) {
				if (src == core::MSRC_PRESS)
					return mod.pressNow;
				const char* pre = jt.valid(t) ? jt.t[t].prefix : "";
				return pre[0] == 'A' ? engine.lfoRaw[0] : pre[0] == 'B' ? engine.lfoRaw[1] : engine.lfoShown;
			};
			// (v2-spore) FAMILY's jacks on its whole span (SPORE has no patch of before).
			ondeJacksFill(eff);  // (lot1512 ondebasse) ONDE's settings a jack or a route aims at
			mod.apply(jt, eff, [](int ref) { return ref; }, source);
		}
		seqPlayed[0] = eff[M_GATE] - soundKnob()[M_GATE];  // (lot 0812) what the jacks add, for the line's next steps (onTick)
		seqPlayed[1] = eff[M_TRANSP] - soundKnob()[M_TRANSP];
		seqPlayed[2] = eff[M_RATE] - soundKnob()[M_RATE];
		seqPlayedOn = true;
		gesturesPlay(eff, c);  // (2026-11-16) WOBBLE and the gestures of the sound, held
		spore::In ei;
		ei.sidechain = in.sidechainPatched ? in.sidechain : 0.f;
		// SC IN empty: the side-chain bus (FORET's kick, core/Sidechain.hpp) ducks.
		ei.sidechainInternal = in.sidechainPatched ? 0.f : clampf(in.sidechainBus, 0.f, 1.f);
		// (2026-11-05) DUCK's SOURCE (FX 4/4 DYN): AUTO as above, KICK the bus
		// whatever SC IN has, SC IN the cable alone.
		int duckSrc = clampi(static_cast<int>(std::lround(sp.duckSource)), 0, DS_COUNT - 1);
		if (duckSrc == DS_KICK) {
			ei.sidechain = 0.f;
			ei.sidechainInternal = clampf(in.sidechainBus, 0.f, 1.f);
		}
		else if (duckSrc == DS_SCIN)
			ei.sidechainInternal = 0.f;
		ei.bpm = in.bpm;
		ei.pressure = owner == 1 || ownerB == 1 ? pressure : 0.f;
		ei.hand = owner == 1 || ownerB == 1 ? thereminHand() : 1.f;  // (lot0312) THEREMIN's volume hand
		ei.subOut = in.subWired;
		ei.bodyOut = in.bodyWired;
		ei.subMono = outSafe;  // (2026-11-12) OUTPUT SAFE
		ei.subZeroOld = !subWhole;  // (lot 0812I kickbasse)
		ei.rootSemi = c.root;  // (2026-11-13) SUB KEY ROOT
		if (view() != MODE_KEYS)
			sporeHeld = 0;  // (lot 0812, A10) the view left: what was held is let go for good (its release goes elsewhere)
		ei.gestures = view() == MODE_KEYS || sporeLatch || sporeMouse ? sporeGestures() : 0;  // (v2-spore) the view left: what was held lets go
		// (2026-11-13) `son` as it plays: the X settings with their locks and jacks.
		// (corr rythme, C18, G67) `played` is made again only when what it is made of
		// moved: `son`, or one of the values below as a lock, a jack or a route puts
		// them (before: 650 bytes copied and 80 settings compared at every sample,
		// the machine stopped too). The same `played` to the bit (tests/test_corr_rythme_cost.cpp).
		const bool playedSame = playedFresh && playedEffSame(eff) && sp == playedFrom;  // (corr rythme, C18) by runs
		if (!playedSame) {
		played = sp;
		for (int i = 0; i < kXCount; i++)
			if (eff[xRef(i)] != xValue(sp, i))
				xPlay(played, i, eff[xRef(i)]);
		// (r1) LAYER / SUB KEY as a jack or a route puts them (nothing aimed: as set).
		if (eff[kLayerRef] != sp.layer)
			played.layer = static_cast<float>(clampi(static_cast<int>(std::lround(eff[kLayerRef])), 0, LY_COUNT - 1));
		if (eff[kSubKeyRef] != sp.subKey)
			played.subKey = static_cast<float>(clampi(static_cast<int>(std::lround(eff[kSubKeyRef])), 0, SK_COUNT - 1));
		for (int s = 0; s < 2; s++)  // (r2) the natives as a lock or a jack puts them
			for (int k = 0; k < kNatMax; k++)
				if (eff[natRef(s, k)] != sp.nat[s][k])
					played.nat[s][k] = clampf(std::isfinite(eff[natRef(s, k)]) ? eff[natRef(s, k)] : 0.f, -1.f, 1.f);
		for (int y = kYFm; y < kYCount; y++)  // (fm_wt) the FM as a lock, a jack or a route puts it
			if (eff[yRef(y)] != yValue(sp, y))
				yPlay(played, y, eff[yRef(y)]);
		playedFrom = sp;  // (corr rythme, C18)
		playedEffKeep(eff);  // (corr rythme, C18)
		playedFresh = true;
		}
		ondeJacksPlay(eff);  // (lot1512 ondebasse) after `played`: ONDE's settings as the jacks put them
		// Where Core's clock is, for an LFO on the tempo (on the bar).
		if (c.running && lastTick >= 0) {
			float spt = samplesPerTick > 0.f ? samplesPerTick : sr * 60.f / (bpmSeen * core::kPPQN);
			double frac = std::min(1.0, static_cast<double>(samplesSinceTick) / static_cast<double>(spt));
			ei.beat = (static_cast<double>(lastTick) + frac) / core::kPPQN;
		}
		// The insert plays the dose as it plays (a lock, a jack) for this sample.
		const float doseSet = ins.s.mix;
		ins.s.mix = clampf(eff[kDoseRef], 0.f, 1.f);
		// (v2_a) and its main settings as they play (Insert::play; nothing moved: nothing).
		core::insertModPlay(ins, eff, kInsRefBase);
		// (r2) A FAMILY turned by the hand, or LAYER switched (by the hand, a
		// jack or a route), while it plays: the body changes at once, so the
		// output glides over the declick below, as for a sound loaded. A step's
		// lock of FAMILY keeps its switch (a patch of before plays the same).
		{
			int fa = static_cast<int>(std::lround(soundKnob()[soundId(0, S_FAMILY)]));  // (lot2012 scene)
			int fb = static_cast<int>(std::lround(soundKnob()[soundId(1, S_FAMILY)]));
			int ly = static_cast<int>(std::lround(played.layer));
			if (famSeen[0] >= 0 && (fa != famSeen[0] || fb != famSeen[1] || ly != layerSeen))
				declickAsk = true;
			famSeen[0] = fa;
			famSeen[1] = fb;
			layerSeen = ly;
		}
		// (r4 perf) Asleep: no note, no CV OUT read, 1 s under -114 dBFS (a probe
		// every 0.1 s: what rings on its own wakes it). The sample not computed is silence.
		spore::Out eo;
		{
			bool cvRead = false;
			for (int k = 0; k < core::kCvOuts; k++)
				cvRead = cvRead || in.cvOutWired[k];
			bool busy = play.gate || play.trigger || (duo && (playB.gate || playB.trigger)) || cvRead || declickAsk || declickLeft > 0
			            || engine.polyActive() > 0  // (lot1512 ondebasse) a POLY voice still sounding
			            || std::fabs(engine.fenvShown) > 1e-4f;  // the filter's contour still falling: a note would start from it
			// (freeze, 22/11) FROZEN (core/MachineFreeze.hpp): the voice and its
			// effects not computed (the module plays its tape), the Doze left as it was.
			if (!engineFrozen && doze.run(busy, dt)) {
				polyFeed(c);  // (lot1512 ondebasse) VOICES POLY
				engine.stageMute = stageMuteBits();  // (lot1512 ondebasse) ETAGES' mute / solo
				engine.stageSolo = stageSoloBits();
				if (played.bassReg >= 0.5f) {  // (lot 0812B basse) RACINE's register: the voice two octaves down
					Play low = play, lowB = playB;
					low.pitch -= 2.f;
					lowB.pitch -= 2.f;
					eo = engine.process(eff, low, ei, duo ? &lowB : nullptr);
				}
				else
					eo = engine.process(eff, play, ei, duo ? &playB : nullptr);
				doze.heard(std::max(std::max(std::fabs(eo.left), std::fabs(eo.right)), std::max(std::fabs(eo.send), std::fabs(eo.sub))), dt);
				if (soundHold)  // (lot2012 scene) what sounded before the scene: silent yet?
					holdQuiet = !play.gate && std::fabs(eo.left) + std::fabs(eo.right) < 1e-4f ? holdQuiet + 1 : 0;
			}
		}

		Out o;
		o.cv = play.pitch;
		o.gate = play.gate ? 10.f : 0.f;
		{  // (lot1512 sounddesign) the two bands as the parts the followers hear
			static const char* const kParts[2] = {"SUB", "BODY"};
			mod.src.partCount = 2;
			mod.src.partNames = kParts;
			mod.src.part[0] = eo.sub;
			mod.src.part[1] = eo.body;
		}
		// The two CV OUT, the sources chosen.
		cvFrame.lfo = engine.lfoShown;
		cvFrame.energy = eff[M_MORPH];
		cvFrame.morph = glideTotal > 0 && glideLeft > 0 ? 1.f - static_cast<float>(glideLeft) / static_cast<float>(glideTotal) : 0.f;
		cvFrame.natural[CVN_FENV] = engine.fenvShown;
		cvFrame.natural[CVN_AENV] = engine.sub.level;
		cvFrame.natural[CVN_PITCH] = play.pitch;
		cvFrame.natural[CVN_GATE] = play.gate ? 1.f : 0.f;
		cvFrame.natural[CVN_ACCENT] = play.gate && play.accented ? 1.f : 0.f;
		for (int k = 0; k < core::kCvOuts; k++)
			o.cvOut[k] = mod.outVolts[k] = mod.cvVolts(k, jackTable(), cvFrame, [&](int id) { return eff[id]; });
		// CUT: the last beat before the downbeat in silence (a millisecond ramp).
		float cutTarget = cutNow() ? 0.f : 1.f;
		if (cutGain != cutTarget) {
			float step = dt / 0.001f;
			cutGain = cutTarget > cutGain ? std::min(cutTarget, cutGain + step) : std::max(cutTarget, cutGain - step);
		}
		if (cutGain != 1.f) {
			eo.left *= cutGain;
			eo.right *= cutGain;
			eo.sub *= cutGain;
			eo.body *= cutGain;
			eo.send *= cutGain;
			eo.subMix *= cutGain;
		}
		// (r1, S1) A sound replaced at once (GEN SOUND, a sound loaded by the
		// hand): the body starts from rest, so the output glides from its last
		// sample to the new sound over kDeclick samples instead of jumping.
		// Nothing asked (a patch that plays): not a sample changes.
		{
			float* ch[6] = {&eo.left, &eo.right, &eo.sub, &eo.body, &eo.send, &eo.subMix};
			if (declickAsk) {
				declickAsk = false;
				declickLeft = declickLen();
				for (int k = 0; k < 6; k++)
					declickFrom[k] = declickLast[k];
			}
			if (declickLeft > 0) {
				float g = 1.f - static_cast<float>(declickLeft) / static_cast<float>(declickLen());
				for (int k = 0; k < 6; k++)
					*ch[k] = *ch[k] * g + declickFrom[k] * (1.f - g);
				declickLeft--;
			}
			for (int k = 0; k < 6; k++)
				declickLast[k] = *ch[k];
		}
		// (2026-11-17, crash test) No DC out (up to 80 mV on the saturated
		// subs): a 5 Hz high pass (-0.1 dB at 30 Hz), before the guard, one
		// estimate for both sides (the mid: no side added); a CUT takes it
		// away with the sound (cutGain), the silence of the CUT stays silence.
		{
			if (dcSr != sr) {  // (r4 perf) was an exp at every sample
				dcSr = sr;
				dcA = 1.f - std::exp(-2.f * 3.14159265f * 5.f / sr);
			}
			if (cutGain >= 1.f) {
				dcL += dcA * (0.5f * (eo.left + eo.right) - dcL);
				if (!std::isfinite(dcL))
					dcL = 0.f;
			}
			dcR = dcL * cutGain;
			eo.left -= dcR;
			eo.right -= dcR;
			if (outSafe)
				eo.subMix -= dcR;  // SAFE: the DC is the SUB's; none of it goes through the insert POST
		}
		if (voiceOn && !engineFrozen) {  // (freeze) frozen: no insert, no guard (the tape plays)
			o.left = eo.left;
			o.right = eo.right;
			o.sub = eo.sub;
			o.body = eo.body;
			o.send = eo.send;
			// The insert, POST: at the very end (it also moves its fades).
			if (outSafe) {
				// (2026-11-12) OUTPUT SAFE: the insert POST takes all but the SUB,
				// which comes back after it, mono, as late as the insert delays.
				bool post = ins.cur != core::IFX_NONE && ins.curPos == core::INS_POST;
				float late = subAlignPost.push(eo.subMix, post ? ins.dryLag : 0);
				if (post) {
					float l = o.left - eo.subMix, r = o.right - eo.subMix;
					ins.post(l, r);
					o.left = l + late;
					o.right = r + late;
					o.subMix = late;
				}
				else {
					ins.post(o.left, o.right);
					o.subMix = eo.subMix;
				}
				// The output guard: nothing under 10 V, the peaks held there.
				genMatch.setRate(sr);
				genMatch.feed(o.left, o.right, knob, son.trimDb);  // (fix2)
				guard.limit = spore::OutGuard::kSafeThreshold;  // (fix2) under 0 dBTP
				guard.process(o.left, o.right);
				o.subMix *= guard.gain;
			}
			else {
				ins.post(o.left, o.right);
				// (2026-11-17, crash test) RAW too: the peak guard (nothing under
				// 10 V changes; RAW was up to +9.6 dBTP with everything at the top).
				genMatch.setRate(sr);
				genMatch.feed(o.left, o.right, knob, son.trimDb);  // (fix2)
				guard.limit = spore::OutGuard::kThreshold;
				guard.process(o.left, o.right);
			}
		}
		ins.s.mix = doseSet;
		{  // (v10) how long nothing has come out (the rest above)
			const float m = std::max(std::max(std::fabs(o.left), std::fabs(o.right)), std::max(std::max(std::fabs(o.sub), std::fabs(o.body)), std::fabs(o.send)));
			outQuiet = m <= 2e-5f ? std::min(outQuiet + 1, 1 << 29) : 0;
		}
		// What the panel shows.
		if (++scopeDecim >= std::max(1, static_cast<int>(sr / 6000.f))) {
			scopeDecim = 0;
			int pos = shown.scopePos.load(std::memory_order_relaxed);
			shown.scope[pos].store(o.left, std::memory_order_relaxed);
			shown.scopeSc[pos].store(in.sidechainPatched ? in.sidechain : 0.f, std::memory_order_relaxed);
			shown.scopePos.store((pos + 1) % kScope, std::memory_order_relaxed);
		}
		shown.subLevel.store(eo.subLevel, std::memory_order_relaxed);
		shown.bodyLevel.store(eo.bodyLevel, std::memory_order_relaxed);
		shown.duck.store(eo.duck, std::memory_order_relaxed);
		shown.gate.store(play.gate, std::memory_order_relaxed);
		return o;
	}

	/// The Push went to another instrument: the pads let go (the latch keeps
	/// its note, a roll left on goes on).
	void releaseAll() {
		releaseKeys();
		heldStep = -1;
		dupSource = -1;
		deleteHeld = dupHeld = fixedHeld = false;
		newHeld = genArmed = false;
		trackLetGo();  // (2026-11-16) what a pad held is let go (what was left on stays).
		wobHeld = -1;
		for (bool& h : sgHeld)
			h = false;
		sporeHeld = 0;  // (lot 0812, A10) a hit of row 8 held: CHOKE, DIVE... no longer stuck
		fill = false;
		fillHand = fillRow = accentFill = false;  // (2026-11-05) the rack FILL stays Session's
		fillUpdate();
		stripTouched = false;
		// (reana2) A scene held, the bend: their release may go elsewhere (a page
		// of Core, Session, takes it): a scene left "held" took encoders 1-2 and
		// chained the next scene tapped, the bend stayed bent.
		for (int j = 0; j < kUserPatterns; j++) {
			sceneDownFlag[j] = false;
			sceneTurned[j] = false;
			scenePress[j] = -1.f;
		}
		bendTouch = false;
		bend = 0.f;
		bendLockTouch = false;  // (lot2012 bend)
		thereTouch = false;  // (lot0312) the strip's pitch stays where it was left
		previewNote.active = false;
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		if (repeatHeld) {
			repeatHeld = false;
			roll = false;
		}
		guide.release();
	}

	/// Published for the panel at each redraw.
	void publish() { publish(Context()); }
	/// `c`: the mood and the root, for the pitch of each step on the panel.
	void publish(const Context& c) {
		mod.publish();
		liveSet.publish();
		ins.publish();
		publishEditor();
		shown.scaleSize.store(c.scale ? c.scale->size : 7, std::memory_order_relaxed);
		shown.playSemi.store(liveSemis(c), std::memory_order_relaxed);
		shown.mode.store(view(), std::memory_order_relaxed);
		shown.edit.store(edit, std::memory_order_relaxed);
		shown.famA.store(position(knob, S_FAMILY), std::memory_order_relaxed);
		shown.famB.store(position(knob, kSoundParams + S_FAMILY), std::memory_order_relaxed);
		shown.lfoFast.store(shownBits(), std::memory_order_relaxed);  // (lot 0812F)
		shown.filterA.store(position(knob, S_FILTER), std::memory_order_relaxed);
		shown.filterB.store(position(knob, kSoundParams + S_FILTER), std::memory_order_relaxed);
		shown.morph.store(engine.morph, std::memory_order_relaxed);
		shown.energy.store(knob[M_MORPH], std::memory_order_relaxed);
		shown.scene.store(line < 0 ? scene : -1, std::memory_order_relaxed);
		shown.pendingScene.store(pendingScene, std::memory_order_relaxed);
		shown.glide.store(glideTotal > 0 ? 1.f - static_cast<float>(glideLeft) / static_cast<float>(glideTotal) : 1.f, std::memory_order_relaxed);
		uint32_t used = 0;
		for (int i = 0; i < kUserPatterns; i++)
			used |= sceneUsed(i) ? 1u << i : 0u;
		shown.scenesUsed.store(used, std::memory_order_relaxed);
		shown.pattern.store(selected, std::memory_order_relaxed);
		shown.line.store(line, std::memory_order_relaxed);
		shown.page.store(page, std::memory_order_relaxed);
		shown.sound.store(sound, std::memory_order_relaxed);
		shown.transpose.store(transposition(), std::memory_order_relaxed);
		shown.length.store(length(), std::memory_order_relaxed);
		shown.step.store(wasRunning && seqOn && player.playing == selected ? playerEdited().stepNow : -1, std::memory_order_relaxed);
		shown.latch.store(latchOn(), std::memory_order_relaxed);
		shown.roll.store(roll, std::memory_order_relaxed);
		shown.seqOn.store(seqOn, std::memory_order_relaxed);
		const Pattern& p = editing();
		shown.duo.store(bank[chainPattern()].dual != 0, std::memory_order_relaxed);
		shown.lane.store(editingB() ? 1 : 0, std::memory_order_relaxed);
		shown.chainNext.store(bank[chainPattern()].chainNext, std::memory_order_relaxed);
		shown.chainTimes.store(bank[chainPattern()].chainTimes, std::memory_order_relaxed);
		for (int i = 0; i < kSteps; i++) {
			const Step& s = p.step[i];
			shown.stepEnv[i].store(s.env, std::memory_order_relaxed);
			shown.stepTime[i].store(s.gate | ((s.micro + 12) << 8), std::memory_order_relaxed);
			uint32_t v = s.kind | (s.accent ? 4u : 0u) | (s.slide ? 8u : 0u) | (s.hasLocks() ? 16u : 0u)
			           | ((s.prob < 100 || s.cond != C_ALWAYS) ? 32u : 0u) | (static_cast<uint32_t>(s.degree + 64) << 8);
			shown.steps[i].store(v, std::memory_order_relaxed);
			shown.stepSemi[i].store(stepSemis(s, c), std::memory_order_relaxed);
			shown.stepRegister[i].store(stepRegisterOf(s, c), std::memory_order_relaxed);
			shown.stepMore[i].store(static_cast<uint32_t>(s.vel & 127) | (static_cast<uint32_t>(s.prob & 127) << 7)
			                            | (static_cast<uint32_t>(s.cond & 63) << 14) | (static_cast<uint32_t>(s.ratchet & 7) << 20)
			                            | (static_cast<uint32_t>(clampi(s.octave + 2, 0, 4)) << 23),
			                        std::memory_order_relaxed);
		}
#ifdef PUSHRACK_APP
		publishSteps(c);
#endif
	}

	// --- Push view ------------------------------------------------------------------------
	/// The keyboards are in the colour of the sound edited.
	push::PushColor soundHue() const { return hueOf(edit); }

	/// The pitch of a step in semitones from C4 (as the display names it: the
	/// transposition left out); its register: 0 under the root's octave, 1 in
	/// it, 2 above.
	static int stepSemis(const Step& s, const Context& c) {
		return static_cast<int>(std::lround(stepVolts(*c.scale, c.root, s.degree, s.octave, 0) * 12.f)) + s.semi;
	}
	static int stepRegisterOf(const Step& s, const Context& c) {
		int size = c.scale && c.scale->size > 0 ? c.scale->size : 7;
		int p = s.degree + size * s.octave;
		return p < 0 ? 0 : (p >= size ? 2 : 1);
	}
	static push::PushColor registerHue(int reg) { return reg == 0 ? kHueLow : reg == 2 ? kHueHigh : kHueA; }
	/// The note the sequencer plays now, in semitones (the transposition in), or
	/// -1000 when it plays none.
	int liveSemis(const Context& c) const {
		if (!c.running || !seqOn || !seqNote.active || owner != 2)
			return -1000;
		return static_cast<int>(std::lround(seqNote.pitch * 12.f));
	}
	void keyboardPads(core::Canvas& cv, const Context& c, int rows) const {
		using push::PushColor;
		push::PushColor hue = soundHue();
		// The pitch shows: the note the sequencer plays (cyan), the step held's (lighter).
		int live = liveSemis(c);
		int heldSemis = view() == MODE_STEP && heldStep >= 0 && editing().step[heldStep].kind == ST_NOTE
		                    ? static_cast<int>(std::lround(stepVolts(*c.scale, c.root, editing().step[heldStep].degree, editing().step[heldStep].octave, 0) * 12.f)) + editing().step[heldStep].semi
		                    : -1000;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int pad = row * push::kPadCols + col;
				int d = keysDegree(row, col);
				int deg = theory::floorMod(d, c.scale->size);
				PushColor pc = pad == sounding && keysNote.active ? PushColor::White
				             : key[pad].down ? PushColor::Grey
				             : transposeMode && view() == MODE_KEYS && d == transposition() ? PushColor::White
				             : deg == 0 ? hue
				             : theory::isThirdOrFifth(*c.scale, deg) ? push::dim(hue) : PushColor::DarkGrey;
				if ((live > -1000 || heldSemis > -1000) && pc != PushColor::White && pc != PushColor::Grey) {
					int k = static_cast<int>(std::lround(keyPitch(c, d) * 12.f));
					if (k == live)
						pc = kHueLive;
					else if (k == heldSemis)
						pc = push::light(hue);
				}
				cv.setPad(row, col, pc);
			}
	}

	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::ButtonColor;
		using push::Led;
		switch (view()) {
			case MODE_KEYS:
				keyboardPads(cv, c, kGestureRowKeys);
				// (v2-spore) the top row: the cry's gestures, lit while on
				for (int k = 0; k < SPG_COUNT; k++)
					cv.setPad(kGestureRowKeys, k, (sporeGestures() >> k) & 1u ? push::PushColor::White : kGestureHue[k]);
				break;
			case MODE_STEP: renderStep(cv, c); break;
			case MODE_PATTERNS: renderPatterns(cv, c); break;
			default: renderSound(cv, c); break;
		}
		// CV IN / CV OUT: row 8 = the LEARN pads under their encoders.
		if (cvPage())
			mod.drawPads(cv, devPage == DP_CVOUT, soundHue());
		// (r2) PAS 2/6 GEN: KEEP on row 8 (lit = kept: GEN and MUTATE leave it).
		if (keepPadsShown())
			for (int k = 0; k < kKeepPads; k++)
				cv.setPad(core::kModPadRow, k, (genKeep >> k) & 1u ? push::light(soundHue()) : push::dark(soundHue()));
		// The lower row, and line 4 of the display that names it.
		auto lit = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		static const ButtonColor kThree[3] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red};
		if (paged() || view() == MODE_STEP) {
			// The eight tabs, the one shown in the colour of the sound edited (in
			// Clip with no page up, 2026-11-04: none shown, all dim).
			core::drawTabs(cv, kTabs, paged() ? devPage : 0, edit ? ButtonColor::Red : ButtonColor::Amber);
			core::tabsLine(cv, kTabs, paged() ? devPage : 0);
		}
		else if (view() == MODE_KEYS) {
			// (2026-11-05, charter § live 6) The switches of a song, lit when on.
			lit(KL_LATCH, latchOn(), ButtonColor::Green);
			lit(KL_FILL, fillHeld(), ButtonColor::Yellow);
			lit(KL_SEQ, seqOn, ButtonColor::Green);
			lit(KL_TRANSP, transposeMode, ButtonColor::Yellow);
			lit(KL_DUO, bank[chainPattern()].dual, ButtonColor::Green);
			lit(KL_ANCHOR, anchorHeld(), ButtonColor::Yellow);
			lit(KL_LEGATO, knob[M_LEGATO] >= 0.5f, ButtonColor::Green);
			lit(KL_ROLL, roll, ButtonColor::Green);
			core::rowLine(cv, kKeysLowerNames);
		}
		else if (view() == MODE_PATTERNS) {
			cv.setLower(PL_STOP, line >= 0 || pendingLine >= 0 ? ButtonColor::Red : ButtonColor::Amber, line >= 0 ? Led::Full : Led::Dim);
			cv.setLower(PL_COPY, ButtonColor::Amber, line >= 0 ? Led::Full : Led::Dim);
			lit(PL_TLATCH, transposeLatch, ButtonColor::Green);
			cv.setLower(PL_SYNC, syncBeat ? ButtonColor::Yellow : ButtonColor::Green, Led::Full);
			lit(PL_SEQ, seqOn, ButtonColor::Green);
			core::rowLine(cv, kPatternsLowerNames);
		}
		if (view() == MODE_STEP)
			core::pageArrows(cv, page, stepPages());  // (2026-11-04) PAGE < >
		else if (view() == MODE_PATTERNS)
			core::pageArrows(cv, stylePage, kGenStylePages);  // (2026-11-16) the page of the style pads
		// The scene buttons: the eight scenes (green = plays, blinking = waits for
		// the bar, dim amber = holds something), the rates of the roll while
		// Repeat is held.
		// (2026-11-16) A chain: the pattern that plays is the one lit, the one
		// it goes to next blinks yellow (as on FORET).
		const int chainAt = line < 0 && seqOn && player.playing >= 0 && player.playing < kUserPatterns && bank[player.playing].chained() ? player.playing : -1;
		const int chainTo = chainAt >= 0 ? bank[chainAt].chainNext : -1;
		const int sceneLit = chainAt >= 0 && c.running ? chainAt : scene;
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int i = session::buttonPattern(b);  // (patterns32) the rack's page shown
			if (repeatHeld) {
				bool on = b == position(knob, M_ROLL);
				cv.setScene(b, on ? ButtonColor::Green : ButtonColor::Amber, on ? Led::Full : Led::Dim);
			}
			else if (i == pendingScene)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (i == sceneLit && line < 0)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (i == chainTo)
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else
				cv.setScene(b, sceneUsed(i) ? ButtonColor::Amber : ButtonColor::Off, Led::Dim);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::Delete, deleteHeld);
		machine::drawHeld(cv, push::Button::Duplicate, dupHeld);
		machine::drawHeld(cv, push::Button::Accent, accentLatch || accentFill || (view() == MODE_STEP && heldStep >= 0 && editing().step[heldStep].accent));
		machine::drawHeld(cv, push::Button::OctaveDown, keyOctave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, keyOctave > 0);
		machine::drawHeld(cv, push::Button::Repeat, roll);
		// The views of the charter: Clip = STEP, Track = PATTERNS (Note is Core's light).
		cv.setButton(push::Button::Clip, mode == MODE_STEP ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, mode == MODE_PATTERNS ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Record, record ? (c.running ? Led::Blink : Led::Full) : Led::Dim);
		cv.setButton(push::Button::Double, 2 * length() <= kSteps ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Quantize, Led::Dim);
		cv.setButton(push::Button::New, pendAct ? Led::Blink : Led::Dim);  // (2026-11-13) blinks while a GEN / MUTATE waits for the bar
		// In = A, Out = B: the sound edited lit.
		cv.setButton(push::Button::In, edit == 0 ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Out, edit == 1 ? Led::Full : Led::Dim);

		renderDisplay(cv, c);
		// (2026-11-05, charter § live 3) A scene held: encoders 1-2 = its chain.
		if (int sh = sceneHeld(); sh >= 0) {
			char t[24];
			const Pattern& a = bank[sh];
			std::snprintf(t, sizeof(t), "%s HELD: CHAIN", session::sceneTag(sh));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, "enc1 NEXT enc2 TIMES");
			cv.setColumn(1, 0, "NEXT");
			std::snprintf(t, sizeof(t), "%s", a.chainNext >= 0 ? session::sceneTag(a.chainNext) : "none");
			cv.setColumn(2, 0, t);
			cv.setColumn(1, 1, "TIMES");
			std::snprintf(t, sizeof(t), "x%d", static_cast<int>(a.chainTimes));
			cv.setColumn(2, 1, t);
		}
		if (bendPageOn())  // (lot2012 bend)
			renderBendPage(cv);
		condBottom(cv);  // (lot 1512, verrous) the conditions of the held step's locks, on line 4
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		// (02/12) New held: the arrows taken (Core forwards them only then) and the names of the page over row 1
		if (newHeld)
			core::showStylePage(cv, newStyles, GS_COUNT, [](int s) { return kGenStyleNames[kGenStylePads[s]]; });
		(void) kThree;
	}

	/// The look of step `st` of the pattern edited (core::stepColor).
	core::StepLook stepLook(int st, int play) const {
		const Pattern& p = editing();
		const Step& s = p.step[st];
		core::StepLook l;
		l.inLength = st < length();
		l.note = s.kind == ST_NOTE;
		l.vel = s.vel;
		l.accent = s.accent;
		l.locked = s.hasLocks();
		l.unsure = s.kind == ST_NOTE && (s.prob < 100 || s.cond != C_ALWAYS || s.lockConditional());  // (lot 1512, verrous) a lock's condition pulses too
		l.legato = s.kind == ST_TIE || (s.kind == ST_NOTE && st > 0 && p.step[st - 1].kind != ST_REST && p.step[st - 1].slide);
		l.playhead = st == play || st == heldStep;
		l.beat = core::metergen::stepIsBeat(st, length());  // (lot2012 mesure2b) the meter's beats
		return l;
	}

	void renderStep(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		int play = c.running && seqOn && player.playing == selected ? playerEdited().stepNow : -1;
		for (int i = 0; i < core::kStepsPerPage; i++) {
			int st = core::kStepsPerPage * page + i;
			core::StepLook l = stepLook(st, play);
			// A touched encoder: its step (the notes on the encoders); the cursor grey.
			if (!paged() && heldStep < 0 && i / push::kPadCols == noteRow() && (guide.touched >> (i % push::kPadCols) & 1u))
				l.playhead = true;
			push::PadState ps = core::stepColor(l, registerHue(stepRegisterOf(editing().step[st], c)));
			if (st == cursor && ps.color == PushColor::Off && l.inLength)
				ps.color = PushColor::Grey;
			cv.setPad(core::stepRow(st), core::stepCol(st), ps.color, ps.anim, ps.color2);
		}
		keyboardPads(cv, c, kStepKeyRows);
	}

	void renderPatterns(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		for (int row = 0; row < 8; row++) {
			for (int col = 0; col < 4; col++) {
				int d = 4 * row + col - 4;
				int deg = theory::floorMod(d, c.scale->size);
				cv.setPad(row, col, d == transposition() ? PushColor::White : deg == 0 ? kHueA : theory::isFifth(*c.scale, deg) ? push::dim(kHueA) : PushColor::DarkGrey);
			}
			for (int col = 4; col < 8; col++) {
				if (row >= 2) {
					// (2026-11-16) The gestures of the line.
					int k = col - 4;
					PushColor pc = PushColor::Off;
					if (row == kTrackRowStyle || row == kTrackRowStyle2) {
						int style = stylePadStyle(row, k, c.shift);
						if (style >= 0) {  // (lot 0812D mental) the last page: two lit
							PushColor hue = static_cast<PushColor>(kStyleHue[style]);
							pc = style == gen.style ? PushColor::White : push::dim(hue);
						}
					}
					else if (row == kTrackRowEnergy)
						pc = k == perf.energy ? PushColor::White : push::dim(PushColor::Green);
					else if (row == kTrackRowLoop)
						pc = k == loopHeld ? PushColor::White : push::dim(PushColor::Cyan);
					else if (row == kTrackRowXform)
						pc = xfLatch[k] ? PushColor::White : xfHeld[k] ? PushColor::Grey : push::dim(PushColor::Yellow);
					else {
						int p = chainPattern();
						pc = !((varUsed[p] >> k) & 1u) ? PushColor::DarkGrey : varIs(p, k) ? PushColor::White : pendAct == 4 && pendVar == k ? push::light(kHueA) : kHueA;
					}
					cv.setPad(row, col, pc);
				}
				else {
					int p = session::buttonPattern((1 - row) * 4 + col - 4);  // (relecture) the page of scenes shown, as the scene buttons
					bool playing = player.playing == p && seqOn;
					cv.setPad(row, col, playing ? kHueA : player.queued == p ? push::light(kHueA) : bank[p].empty() ? PushColor::DarkGrey : push::dark(kHueA));
				}
			}
		}
	}

	void renderSound(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		PushColor hue = hueOf(edit), other = hueOf(1 - edit);
		int famOther = familyOf(1 - edit);
		bool whole = ownFilter(edit);
		int m = clampi(static_cast<int>(std::lround(engine.morph * 7.f)), 0, 7);
		// Shift held: the second page of the families and of the filters.
		int famFirst = c.shift ? kFamiliesPerPage : 0;
		int ftNow = position(knob, edited(S_FILTER));
		(void) famFirst;
		(void) famOther;
		(void) other;
		for (int col = 0; col < 8; col++) {
			// (2026-11-16) Row 8 WOBBLE, row 7 the gestures of the sound: white =
			// held, light = left on, dim = at rest.
			cv.setPad(kRowWobble, col, col == wobHeld ? PushColor::White : col == wobLatch ? push::light(PushColor::Cyan) : push::dim(PushColor::Cyan));
			cv.setPad(kRowGesture, col, col >= SG_COUNT ? PushColor::Off : sgHeld[col] ? PushColor::White : sgLatch[col] ? push::light(hue) : push::dark(hue));
			PushColor pc = PushColor::Off;
			int ft = c.shift ? kFiltersPerPage + col : col < kFiltersPerPage ? col : -1;
			if (ft >= FT_COUNT)
				pc = PushColor::Off;
			else if (ft >= 0)
				pc = !whole && ftNow == ft ? push::light(hue) : PushColor::DarkGrey;
			else if (col == SP_FAMINIT)
				pc = PushColor::Grey;
			else if (col == SP_PHASE)
				pc = knob[edited(S_PHASE)] >= 0.5f ? kHueSlide : PushColor::DarkGrey;
			cv.setPad(kRowFilter, col, pc);
			cv.setPad(kRowMorph, col, col == m ? PushColor::White : col < 4 ? push::dim(kHueA) : push::dim(kHueB));
		}
		keyboardPads(cv, c, kSoundKeyRows);
	}

	static void bar(char* out, size_t size, float m) {
		char b[13];
		int pos = clampi(static_cast<int>(std::lround(m * 11.f)), 0, 11);
		for (int i = 0; i < 12; i++)
			b[i] = i == pos ? '|' : (i < pos ? '=' : '-');
		b[12] = 0;
		std::snprintf(out, size, "A%sB", b);
	}

	void noteName(float volts, char* out, size_t size) const {
		int semis = static_cast<int>(std::lround(volts * 12.f));
		std::snprintf(out, size, "%s%d", theory::noteName(semis), 4 + theory::floorDiv(semis, 12));
	}

	void stepText(const Step& s, const Context& c, int index, char* out, size_t size) const {
		char nn[8];
		noteName(stepVolts(*c.scale, c.root, s.degree, s.octave, 0) + static_cast<float>(s.semi) / 12.f, nn, sizeof(nn));
		static const char* kKind[3] = {"rest", "", "tie"};
		std::snprintf(out, size, "st%d %s%s%s%s", index + 1, s.kind == ST_NOTE ? nn : kKind[s.kind], s.accent ? " A" : "",
		              s.slide ? " S" : "", s.ratchet > 1 ? " R" : "");
	}

	/// The first line of the display, the same on every machine (core::header):
	/// "SPORE  A:REESE  CLIP P1  /2 REC". `where`: the mode or the tab.
	void header(core::Canvas& cv, const char* where) const {
		char edited[16], badges[24];
		std::snprintf(edited, sizeof(edited), "%c:%s", edit ? 'B' : 'A', kFamilyShort[familyOf(edit)]);
		const char* rateBadge = core::kRateBadge[core::clampRate(rateClock.rate)];
		std::snprintf(badges, sizeof(badges), "%s%s%s%s", rateBadge, rateBadge[0] && record ? " " : "", record ? "REC" : "",
		              latch ? (rateBadge[0] || record ? " LATCH" : "LATCH") : "");
		core::modBadge(mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		// (lot 0812F finitions) RACINE's register (a bass style's GEN: the voice
		// two octaves down, Son::bassReg) shows: "BASS".
		if (son.bassReg >= 0.5f) {
			char r[24];
			std::snprintf(r, sizeof(r), "BASS%s%s", badges[0] ? " " : "", badges);
			std::snprintf(badges, sizeof(badges), "%s", r);
		}
		// (2026-11-17, crash test) A WOBBLE left on (Shift + pad on +SOUND)
		// shows on every page ("WOB"): it was a wobble no one could see.
		if (wobLatch >= 0 && view() != MODE_SOUND) {
			char w[24];
			std::snprintf(w, sizeof(w), "WOB%s%s", badges[0] ? " " : "", badges);
			std::snprintf(badges, sizeof(badges), "%s", w);
		}
		// The dose of A and B (the strip, A<>B) when B is in: "A70 B30".
		int b = clampi(static_cast<int>(std::lround(clampf(knob[M_MORPH] + (core::reachMode(rackNrg, RN_OFF, RN_ENERGY) == RN_MORPH ? rackOffset : 0.f), 0.f, 1.f) * 100.f)), 0, 100);
		if (b > 0) {
			char dose[40];
			std::snprintf(dose, sizeof(dose), "A%d B%d%s%s", 100 - b, b, badges[0] ? " " : "", badges);
			std::snprintf(badges, sizeof(badges), "%s", dose);
		}
		core::header(cv, "SPORE", edited, where, badges);
	}
	/// Where we are, for the header: NOTE, CLIP P1, TRACK, or the tab.
	void where(char* out, size_t size) const {
		if (cvPage())
			std::snprintf(out, size, "MOD:%s", kPageNames[devPage]);
		else if (insPage())
			core::Insert::title(devPage == DP_INSERT2 ? 1 : 0, out, size);
		else if (devPage == DP_GEN)
			std::snprintf(out, size, "SEQ:GEN");
		else if (devPage == DP_ENV)
			std::snprintf(out, size, "SEQ:ENV");
		else if (devPage == DP_ARP)  // (lot2012 arp)
			std::snprintf(out, size, "SEQ:ARP");
		else if (devPage == DP_CHAIN)
			std::snprintf(out, size, "SEQ:CHAIN");
		else if (devPage == DP_MATRIX && ondeShown())  // (lot1512 ondebasse) its page, as CANOPEE names it
			std::snprintf(out, size, "ONDE:%s", onde::kPageNames[kOndeSub[clampi(ondeSub, 0, kOndeSubs - 1)]]);
		else if (paged() && (devPage < DP_FILTRE || (devPage >= DP_AMPLI && devPage <= DP_AMPMOD)))
			kTabs.walkTitle(devPage, out, size, [&](int q) { return subHidden(q) || pageDeaf(q); },
			                devPage == DP_SOURCE || devPage == DP_AMPLI ? "" : kPageNames[devPage]);
		else if (devPage == DP_SENDDUCK)  // (dekel vue) its name, as on every machine
			std::snprintf(out, size, "FX:%s", core::kSendDuckPageName);
		else if (devPage == DP_CLIP || devPage == DP_STEP)
			std::snprintf(out, size, "SEQ:%s", devPage == DP_CLIP ? core::kClipPageName : core::kStepPageName);
		else if (paged())
			kTabs.title(devPage, out, size);
		else if (view() == MODE_STEP)
			std::snprintf(out, size, editingB() ? "CLIP B P%d" : "CLIP P%d", page + 1);  // DUO: B's line
		else
			std::snprintf(out, size, "%s", view() == MODE_PATTERNS ? "TRACK" : "NOTE");
	}

	/// The name of encoder `enc` of page `page` (TONE 1 / TONE 2: what they are
	/// on the family of the sound edited).
	const char* pageLabel(int page, int enc) const { return slotName(page, enc, familyOf(edit)); }

	/// A Device page: the header names the tab ("FILTRE", "SOURCE 2/2"), line 4
	/// the eight tabs (render()); the eight controls on lines 2-3, a lock
	/// marked '*' while a step is held (STEP).
	void renderPage(core::Canvas& cv) const {
		char buf[24];
		if (devPage == DP_CVIN) {
			mod.drawInPage(cv, jackTable());
			return;
		}
		if (devPage == DP_CVOUT) {
			mod.drawOutPage(cv, jackTable());
			return;
		}
		const Step* held = view() == MODE_STEP && heldStep >= 0 ? &editing().step[heldStep] : nullptr;
		if (insPage()) {
			ins.draw(cv, devPage == DP_INSERT2 ? 1 : 0);
			// (2026-11-13, ultime v2_a) a step held: its locks of MIX and of encoders
			// 4-8 in their place, '*' on the name.
			if (held && devPage == DP_INSERT) {
				for (int e = 1; e < push::kEncoders; e++) {
					int l = e == kDoseEncoder ? held->lockOf(kDoseRef) : e >= 3 ? held->lockOf(insLockId(e - 3)) : -1;
					if (l < 0 || !ins.turns(0, e))
						continue;
					char nm[16], val[24];
					core::insertColumn(ins.s, 0, e, nm, sizeof(nm), val, sizeof(val));
					int place;
					float v = core::stepPlay(ins.s.mix, core::unpackStep(held->lock[l].value));
					if (e == kDoseEncoder)
						std::snprintf(val, sizeof(val), "%d%%", static_cast<int>(std::lround(v * 100.f)));
					else if (insLockPlace(e - 3, held->lock[l], place, v)) {
						int fx, k;
						core::insertModAt(place, fx, k);
						core::insertValueText(fx, k, v, val, sizeof(val));
					}
					char star[16];
					std::snprintf(star, sizeof(star), "%.7s*", nm);
					core::offsetColumn(val, sizeof(val), core::unpackStep(held->lock[l].value));
					val[push::kDisplayColumnWidth] = 0;
					cv.setColumn(1, e, star);
					cv.setColumn(2, e, val);
				}
			}
			return;
		}
		if (devPage == DP_ARP) {  // (lot2012 arp)
			renderArpPage(cv);
			return;
		}
		if (devPage == DP_ENV) {
			renderEnvPage(cv);
			return;
		}
		if (devPage == DP_CHAIN) {
			// CHAIN: what follows the pattern edited, and its DUO.
			chainText(chainPattern(), buf, sizeof(buf));
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, bank[chainPattern()].dual ? "DUO: Out = line B" : "scene+scene=chain");
		}
		if (devPage == DP_GEN && !held) {
			// GEN: the kick it hears (FORET's or four to the floor), what it does with it.
			kickText(buf, sizeof(buf));
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, genTarget == editKey() ? "turn = re-shape" : "Shift+New = GEN");
		}
		for (int e = 0; e < push::kEncoders; e++) {
			int x = extraOf(devPage, e);
			if (x >= 0) {
				cv.setColumn(1, e, x == X_GSTYLE ? core::families::styleFamily(kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)]) : kExtraNames[x]);
				extraText(x, extraValue(x), buf, sizeof(buf));
				buf[push::kDisplayColumnWidth] = 0;
				cv.setColumn(2, e, buf);
				continue;
			}
			if (devPage == DP_MACHINE && e == kVoicesEnc && !held) {  // (lot1512 ondebasse) VOICES
				cv.setColumn(1, e, "Voices");
				cv.setColumn(2, e, kVoicesNames[voicesPos()]);
				continue;
			}
			if (devPage == DP_MACHINE && e == kRackNrgEnc) {  // (2026-11-05)
				cv.setColumn(1, e, core::words::kRackNrg);
				cv.setColumn(2, e, kRackNrgNames[clampi(rackNrg, 0, RN_COUNT - 1)]);
				continue;
			}
			if (devPage == DP_AMPLI && e == kDrvTypeEnc && !held) {  // (2026-11-23, v1 drives) the drive's TYPE and place
				cv.setColumn(1, e, "DrvType");
				drvTypeText(drvPlace(edit), buf, sizeof(buf));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (devPage == DP_SUB && e == kOutSafeEnc) {  // (2026-11-12) OUTPUT
				cv.setColumn(1, e, "Output");
				cv.setColumn(2, e, kOutSafeNames[outSafe ? 1 : 0]);
				continue;
			}
			if (devPage == DP_AMPPITCH || (devPage == DP_AMPMOD && ampNat(e) >= 0)) {  // (lot 7) the envelopes behind AMP
				char nm[16] = "", val[16] = "";
				const int r = devPage == DP_AMPPITCH ? ampPitchRef(edit, e) : natRef(edit, ampNat(e));
				if (r >= 0 && yIndex(r) >= 0)
					yShown(yIndex(r), held, nm, sizeof(nm), val, sizeof(val));
				else if (r >= 0)
					xShown(xIndex(r), held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_LFOPLUS || devPage == DP_SUBPLUS) {  // (2026-11-12) LFO+, (2026-11-13) SUB+ of the sound edited
				int n = devPage == DP_LFOPLUS ? static_cast<int>(LP_COUNT) : static_cast<int>(SX_COUNT);
				if (devPage == DP_LFOPLUS && e == kLfoFastEnc) {  // (lot 0812D modfm) FAST
					char nm[16];
					yShown(yFmx(edit, FX_FAST), held, nm, sizeof(nm), buf, sizeof(buf));
					cv.setColumn(1, e, nm);
					cv.setColumn(2, e, buf);
				}
				else if (e < n) {
					char nm[16];
					xShown(xIndex(devPage == DP_LFOPLUS ? lfoPlusRef(edit, e) : subXRef(edit, e)), held, nm, sizeof(nm), buf, sizeof(buf));
					cv.setColumn(1, e, nm);
					cv.setColumn(2, e, buf);
				}
				else {
					cv.setColumn(1, e, "");
					cv.setColumn(2, e, "");
				}
				continue;
			}
			if (devPage == DP_GEN && e == kGenTargetEnc) {  // (2026-11-13) TARGET
				cv.setColumn(1, e, "Target");
				cv.setColumn(2, e, kGenTargetNames[clampi(gen.target, 0, GT_COUNT - 1)]);
				continue;
			}
			if (ondeShown()) {  // (lot1512 ondebasse) ONDE's page
				char nm[24], val[24];
				ondeColumn(e, held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_MATRIX || devPage == DP_AMPMOD) {  // (lot 0412 rares2) the Xpander's matrix
				char nm[24], val[24];
				matrixColumn(e, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_TABLE) {  // (2026-12-02, lot fm_wt) the player's wavetables
				char nm[24], val[24];
				tableColumn(e, held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_AMPFILT && e == kVelVolEnc) {  // (lot 24) VEL>VOL
				char nm[16] = "", val[16] = "";
				yShown(yFmx(edit, FX_VVOL), held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_XMOD) {  // (lot2012 basses) X-MOD
				char nm[16] = "", val[16] = "";
				if (e < kXmSlots)
					yShown(yFmx(edit, FX_XMODE + e), held, nm, sizeof(nm), val, sizeof(val));
				else if (e == kXmSlots && !xmodFamily(familyOf(edit))) {  // the family has none: the display says so
					std::snprintf(nm, sizeof(nm), "%.8s", kFamilyShort[familyOf(edit)]);
					std::snprintf(val, sizeof(val), "%s", familyOf(edit) == F_ONDE ? "its warp" : "no X-MOD");
				}
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_FOLD) {  // (corr rythme, C13) FOLD
				char nm[16] = "", val[16] = "";
				if (e < kFoldPageSlots)
					yShown(yFmx(edit, foldPageSlot(e)), held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_FM) {  // (2026-12-02, lot fm_wt) FM by another machine
				char nm[16] = "", val[16] = "";
				if (e < FS_COUNT)
					yShown(yFm(edit, e), held, nm, sizeof(nm), val, sizeof(val));
				else if (e < kFmxEnc0 + FX_FAST)  // (lot 0812D modfm) RATIO .. P.TIME
					yShown(yFmx(edit, e - kFmxEnc0), held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				if (e == FS_COUNT && !fmFamily(familyOf(edit))) {  // the family has none: the display says so
					std::snprintf(buf, sizeof(buf), "%.8s", kFamilyShort[familyOf(edit)]);
					cv.setColumn(1, e, buf);
					cv.setColumn(2, e, "no FM");
				}
				continue;
			}
			if (devPage == DP_LAYER) {  // (2026-11-13) LAYER, SUB KEY; (r2) the natives on 1-6
				char nm[16], val[16];
				int y = e == kLayerEnc ? 0 : e == kSubKeyEnc ? 1 : e < natCount(familyOf(edit)) ? yNat(edit, e) : -1;
				if (y < 0) {
					cv.setColumn(1, e, e == 0 && natCount(familyOf(edit)) == 0 ? "no NATV" : "");
					cv.setColumn(2, e, "");
					continue;
				}
				yShown(y, held, nm, sizeof(nm), val, sizeof(val));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, val);
				continue;
			}
			if (devPage == DP_CHAIN && e == kChordFollowEnc) {  // (2026-11-05) wave 3: chord follow
				cv.setColumn(1, e, "Chords");
				cv.setColumn(2, e, core::kChordFollowNames[clampi(chordFollow, 0, core::CF_COUNT - 1)]);
				continue;
			}
			if (devPage == DP_CHAIN && e == kChordSrcEnc) {
				cv.setColumn(1, e, "From");
				cv.setColumn(2, e, core::kChordSourceNames[clampi(chordSrc, 0, core::CS_COUNT - 1)]);
				continue;
			}
			if (devPage == DP_CHAIN && e == kChainSonEnc) {  // (2026-12-01)
				cv.setColumn(1, e, "Chain");
				cv.setColumn(2, e, kChainSonNames[chainScene ? 1 : 0]);
				continue;
			}
			if (devPage == DP_CHAIN && e == kChordSrcEnc + 1) {  // the chord heard now
				core::chordName(chordHeard, buf, sizeof(buf));
				buf[push::kDisplayColumnWidth] = 0;
				cv.setColumn(1, e, "Heard");
				cv.setColumn(2, e, buf);
				continue;
			}
			// (2026-11-05, sound batch) SEND A / B, FX 4/4 DYN.
			int sn = sonSlotOf(devPage, e, dynShow);
			if (sn == SN_DDEPTH || sn == SN_DRELEASE) {
				int id = sn == SN_DDEPTH ? M_SCDEPTH : M_SCREL;
				cv.setColumn(1, e, sn == SN_DDEPTH ? "Duck" : "DuckRel");
				valueShown(id, knob[id], buf, sizeof(buf));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (sn == SN_SENDA || sn == SN_SENDB) {  // (2026-11-13) as they play, a lock in their place
				char nm[16];
				xShown(xIndex(kSonRef + sn), held, nm, sizeof(nm), buf, sizeof(buf));
				cv.setColumn(1, e, nm);
				cv.setColumn(2, e, buf);
				continue;
			}
			if (sn >= 0) {
				// (v2_a) SEND/DUCK: "DuckSrc", the label of every machine's page.
				cv.setColumn(1, e, sn == SN_SHOW ? "Show" : devPage == DP_SENDDUCK && sn == SN_DSOURCE ? "DuckSrc" : kSonNames[sn]);
				sonText(sn, sonValue(son, sn, knob[M_GLUE], dynShow), buf, sizeof(buf));
				buf[push::kDisplayColumnWidth] = 0;
				cv.setColumn(2, e, buf);
				continue;
			}
			if (devPage == DP_DYN || devPage == DP_SENDDUCK) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			int id = pageParam(devPage, e, edit);
			if (id < 0) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			int l = held ? held->lockOf(id) : -1;
			const char* fam = listFamily(id, l >= 0 ? lockValue(held->lock[l], knob[id]) : knob[id]);  // (familles) line 1 = the group
			std::snprintf(buf, sizeof(buf), "%.*s%s", l >= 0 ? push::kDisplayColumnWidth - 1 : push::kDisplayColumnWidth, fam ? fam : pageLabel(devPage, e), l >= 0 ? "*" : "");
			buf[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, e, buf);
			valueShown(id, l >= 0 ? lockValue(held->lock[l], knob[id]) : knob[id], buf, sizeof(buf));
			if (l >= 0) core::offsetColumn(buf, sizeof(buf), core::unpackStep(held->lock[l].value));
			if (id == soundId(edit, S_TONE2) && l < 0 && familyOf(edit) == F_NEURO && tables.at(son.tableSrc(edit) - 1))
				tableSrcText(son.tableSrc(edit), buf, sizeof(buf));  // (fm_wt) TONE 2 waits: a table of the player plays
			cv.setColumn(2, e, buf);
		}
	}
	/// The attributes of the step held (core/StepGrammar.hpp): Clip, PAS 6/6 STEP.
	void renderHeldAttrs(core::Canvas& cv, const Context& c) const {
		const Step& s = editing().step[heldStep];
		char nn[8] = "--";
		if (s.kind == ST_NOTE)
			noteName(stepVolts(*c.scale, c.root, s.degree, s.octave, 0) + static_cast<float>(s.semi) / 12.f, nn, sizeof(nn));
		else if (s.kind == ST_TIE)
			std::snprintf(nn, sizeof(nn), "tie");
		core::drawAttrs(cv, attrsOf(s), stepLimits(), nn, kCondNames);
	}
	/// (2026-11-04) PAS 5/6 CLIP: PAGE LEN REST TIE OCT, names over values.
	void renderClipPage(core::Canvas& cv, const Context& c) const {
		char buf[16];
		for (int i = 0; i < push::kEncoders; i++) {
			cv.setColumn(1, i, i < CE_COUNT ? kClipEncNames[i] : "");
			buf[0] = 0;
			switch (i) {
				case CE_PAGE: std::snprintf(buf, sizeof(buf), "%d/%d", page + 1, stepPages()); break;
				case CE_LEN: std::snprintf(buf, sizeof(buf), "%d", length()); break;
				case CE_REST:
				case CE_TIE: std::snprintf(buf, sizeof(buf), "%s", stepRecording(c) ? "rec >" : "st rec"); break;
				case CE_OCT: std::snprintf(buf, sizeof(buf), "%+d", keyOctave); break;
				default: break;
			}
			cv.setColumn(2, i, buf);
		}
	}
	/// PAS 3/4 ENV: the eight steps of the cursor's row, their number over their
	/// ENV ("-60" shorter, "+40" longer, "0" the sound's); a step held: in brackets.
	void renderEnvPage(core::Canvas& cv) const {
		char buf[24];
		if (heldStep >= 0)
			std::snprintf(buf, sizeof(buf), "st%d held: ENV", heldStep + 1);
		else
			std::snprintf(buf, sizeof(buf), "enc = st%d-%d", noteStep(0) + 1, noteStep(7) + 1);
		cv.setBlock(0, 2, buf);
		cv.setBlock(0, 3, "- short  + long");
		const Pattern& p = editing();
		for (int i = 0; i < push::kEncoders; i++) {
			int st = noteStep(i);
			bool mark = st == heldStep || (heldStep < 0 && (guide.touched >> i & 1u) != 0);
			std::snprintf(buf, sizeof(buf), mark ? "[%d]" : "st%d", st + 1);  // (v10) st1-8: the steps
			cv.setColumn(1, i, buf);
			if (st >= length())
				std::snprintf(buf, sizeof(buf), "..");
			else
				envText(p.step[st].env, buf, sizeof(buf));
			cv.setColumn(2, i, buf);
		}
	}
	/// A control's value on the display: as it plays, with '~' in front, while
	/// a cabled MOD jack moves it (core/ModIn.hpp).
	void valueShown(int id, float v, char* out, size_t size) const {
		float played;
		if (!mod.modulated(jackTable(), id, played)) {
			valueText(id, v, out, size);
			return;
		}
		char t[24];
		valueText(id, played, t, sizeof(t));
		std::snprintf(out, size, "~%s", t);
		if (size > static_cast<size_t>(push::kDisplayColumnWidth))
			out[push::kDisplayColumnWidth] = 0;
	}

	void renderDisplay(core::Canvas& cv, const Context& c) const {
		char buf[48];
		char w[20];
		where(w, sizeof(w));
		header(cv, w);
		char morph[20];
		bar(morph, sizeof(morph), engine.morph);
		// The right half of the first line: the machine's (the two-second
		// messages go over it).
		switch (view()) {
			case MODE_KEYS:
			case MODE_SOUND: {
				char nn[8] = "-";
				if (keysNote.active)
					noteName(keysNote.pitch, nn, sizeof(nn));
				std::snprintf(buf, sizeof(buf), "%s%s%s", transposeMode ? "TRANSP" : nn, roll ? " roll" : "", seqOn ? " seq" : "");
				cv.setBlock(0, 2, buf);
				cv.setBlock(0, 3, morph);
				break;
			}
			case MODE_STEP: {
				if (stepRecording(c)) {
					core::stepRecText(buf, sizeof(buf), clampi(cursor, 0, length() - 1));
					cv.setBlock(0, 2, buf);
				}
				else {
					if (selected == kLineSlot)
						std::snprintf(buf, sizeof(buf), "%s len%d", line >= 0 ? kLines[line].name : "line", length());
					else
						std::snprintf(buf, sizeof(buf), "pat%d len%d", selected + 1, length());
					// The note that plays, liveSet.
					int live = liveSemis(c);
					if (live > -1000) {
						char nn[8];
						noteName(static_cast<float>(live) / 12.f, nn, sizeof(nn));
						std::snprintf(buf, sizeof(buf), "%s len%d >%s", selected == kLineSlot ? "line" : "pat", length(), nn);
						if (selected != kLineSlot)
							std::snprintf(buf, sizeof(buf), "pat%d len%d >%s", selected + 1, length(), nn);
					}
					cv.setBlock(0, 2, buf);
				}
				// A step held: the encoders are its attributes, or (Device open) its locks; said.
				if (heldStep >= 0 && !stepRecording(c)) {
					std::snprintf(buf, sizeof(buf), paged() && devPage != DP_STEP ? "st%d held: LOCKS" : "st%d held: ATTRS", heldStep + 1);
					cv.setBlock(0, 2, buf);
				}
				if (heldStep >= 0 || stepRecording(c))
					stepText(editing().step[clampi(target(), 0, kSteps - 1)], c, target(), buf, sizeof(buf));
				else
					std::snprintf(buf, sizeof(buf), "enc = st%d-%d", noteStep(0) + 1, noteStep(7) + 1);
				cv.setBlock(0, 3, buf);
				break;
			}
			case MODE_PATTERNS:
				if (line >= 0)
					std::snprintf(buf, sizeof(buf), "line %s", kLines[line].name);
				else
					std::snprintf(buf, sizeof(buf), "pattern %s", session::sceneTag(player.playing % kUserPatterns));
				cv.setBlock(0, 2, buf);
				std::snprintf(buf, sizeof(buf), "transp %+d %s", transposition(), syncBeat ? "beat" : "bar");
				cv.setBlock(0, 3, buf);
				break;
			default: break;
		}

		// (2026-11-16) The gestures of the line and of the sound that are on.
		if (view() == MODE_PATTERNS) {
			char t[40];
			perfText(t, sizeof(t));
			if (t[0])
				cv.setBlock(0, 3, t);
			else {
				std::snprintf(buf, sizeof(buf), "%s tr%+d %s", kGenStyleNames[clampi(gen.style, 0, GS_COUNT - 1)], transposition(), syncBeat ? "beat" : "bar");
				cv.setBlock(0, 3, buf);
			}
		}
		else if (view() == MODE_SOUND) {
			char t[40];
			soundGestureText(t, sizeof(t));
			if (t[0])
				cv.setBlock(0, 3, t);
		}
		// (2026-11-05, charter § live 8) Empty: what to do.
		if (machineEmpty() && view() != MODE_STEP) {
			cv.setBlock(0, 2, "EMPTY Brws=PATCH");
			cv.setBlock(0, 3, "Shift+New=GEN");
		}
		// (2026-11-05, charter § live 5) The strip touched: its name, A<>B, and the dose.
		if (thereTouch) {  // (lot0312) THEREMIN: the pitch hand, semitones over the pad's note
			int snd = thereminSound();
			std::snprintf(buf, sizeof(buf), "+%.1f st %s", static_cast<double>(12.f * thereminVolts()),
			              snd >= 0 && std::lround(thereNat(snd, 4)) >= 4 ? "CALE" : snd >= 0 && std::lround(thereNat(snd, 4)) > 0 ? "SNAP" : "FREE");
			cv.setBlock(0, 2, "STRIP = PITCH");
			cv.setBlock(0, 3, buf);
		}
		if (stripTouched) {
			int b = clampi(static_cast<int>(std::lround(clampf(knob[M_MORPH], 0.f, 1.f) * 100.f)), 0, 100);
			// (2026-11-12) Not caught yet: where the finger has to go.
			std::snprintf(buf, sizeof(buf), stripCaught || stripLast < 0.f ? "A%d B%d" : "slide to A%d B%d", 100 - b, b);
			cv.setBlock(0, 2, "STRIP = A<>B");
			cv.setBlock(0, 3, buf);
		}
		// A scene gliding in: how far it has come.
		if (glideLeft > 0) {
			std::snprintf(buf, sizeof(buf), "SCENE %s MORPH %d%%", session::sceneTag(scene),
			              static_cast<int>(std::lround(100.f * (1.f - static_cast<float>(glideLeft) / static_cast<float>(glideTotal)))));
			cv.setBlock(0, 3, buf);
		}

		// A LEARN pad tapped: said until a control is turned (or the pad again).
		if (mod.learning >= 0) {
			char t[40];
			mod.learnText(t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
		}
		core::liveLearnLine(liveSet, cv);  // a LIVE encoder learning: the same

		if (devPage == DP_CLIP) {
			renderClipPage(cv, c);
			return;
		}
		if (devPage == DP_STEP) {
			// (2026-11-04) PAS 6/6 STEP: the attributes of the step held, as in Clip.
			if (view() == MODE_STEP && heldStep >= 0)
				renderHeldAttrs(cv, c);
			else {
				for (int i = 0; i < push::kEncoders; i++) {
					cv.setColumn(1, i, core::kAttrNames[i]);
					cv.setColumn(2, i, "--");
				}
				cv.setBlock(0, 2, "hold a step");
			}
			return;
		}
		if (paged()) {
			renderPage(cv);
			return;
		}
		// The encoders.
		if (view() == MODE_STEP && heldStep >= 0) {
			renderHeldAttrs(cv, c);
			return;
		}
		if (view() == MODE_STEP) {
			// The notes of the eight steps of the encoders: their number (a for an
			// accent, s for a slide; a touched encoder in brackets) over their note.
			const Pattern& p = editing();
			for (int i = 0; i < 8; i++) {
				int st = noteStep(i);
				const Step& s = p.step[st];
				bool touched = (guide.touched >> i & 1u) != 0;
				std::snprintf(buf, sizeof(buf), touched ? "[%d%s%s]" : "%d%s%s", st + 1, s.accent ? "a" : "", s.slide ? "s" : "");
				buf[8] = 0;
				cv.setColumn(1, i, buf);
				if (st >= length())
					std::snprintf(buf, sizeof(buf), "..");
				else if (s.kind == ST_NOTE)
					noteName(stepVolts(*c.scale, c.root, s.degree, s.octave, 0) + static_cast<float>(s.semi) / 12.f, buf, sizeof(buf));
				else
					std::snprintf(buf, sizeof(buf), s.kind == ST_TIE ? "tie" : "--");
				cv.setColumn(2, i, buf);
			}
			return;
		}
		for (int i = 0; i < 8; i++) {
			char name[24];
			liveColumn(i, name, sizeof(name), buf, sizeof(buf));
			cv.setColumn(1, i, name);
			cv.setColumn(2, i, buf);
		}
	}

	/// A control in the eight characters under its name.
	void valueText(int id, float v, char* out, size_t size) const {
		if (id == M_SCREL) {  // (corr surface, B4) the duck's release in ms, at Core's tempo, as it plays
			core::fmtValue(core::FMT_S, scReleaseSecondsAt(v, bpmSeen), out, size);
			return;
		}
		// (lot 0812D modfm) LFO+ FAST: the Rate of that sound as it plays.
		valueTextIn(knob, id, v, out, size, shownBits());
	}
	/// (lot 0812D modfm) F.FM is heard on sound `snd`: ACID, or a family through the 303 or the LADDER.
	bool ffmHeard(int snd) const {
		const int f = familyOf(snd);
		const int ft = clampi(static_cast<int>(std::lround(knob[soundId(snd, S_FILTER)])), 0, FT_COUNT - 1);
		return (ownFilter(snd) && (f == F_ACID || f == F_DEVIL || f == F_BOARD)) || (!ownFilter(snd) && (ft == FT_DIODE || ft == FT_LADDER));
	}
	/// The same from any set of the 94 controls `k` (the panel's editor: what
	/// the surface published).
	/// (lot 0812F, insertb) `fast`: LFO+ FAST of A (bit 0) and B (bit 1), as
	/// Shown::lfoFast publishes it: the Rate as it plays (400Hz, 1/64).
	static void valueTextIn(const float* k, int id, float v, char* out, size_t size, int fast = 0) {
		const Spec& sp = spec(id);
		int snd = soundOfId(id);
		int local = snd >= 0 ? localOfId(id) : -1;
		if (local == S_LFORATE && ((fast >> snd) & 1)) {  // (lot 0812D modfm) LFO+ FAST
			if (k[soundId(snd, S_LFOSYNC)] >= 0.5f)
				std::snprintf(out, size, "%s", kLfoFastDivisionNames[lfoDivision(v)]);
			else
				std::snprintf(out, size, "%.0fHz", static_cast<double>(lfoHz(v) * kLfoFastHz));
			return;
		}
		int fam = snd >= 0 ? position(k, soundId(snd, S_FAMILY)) : -1;
		if (local == S_FILTER && fam >= 0 && wholeVoice(fam) && !((fast >> (snd + 2)) & 1))  // (29/12) bits 2, 3 of `fast`: A, B through the list
			std::snprintf(out, size, "own");  // (reana2) ACID, MOOG, DUB, SH-101: their own filter (the pads say it)
		else if (local == S_GLIDE)
			std::snprintf(out, size, v < 0.005f ? "%.0f ms" : (glideSeconds(v) < 1.f ? "%.0f ms" : "%.2f s"),
			              glideSeconds(v) < 1.f ? glideSeconds(v) * 1000.f : glideSeconds(v));
		else if (local == S_SUBLVL || local == S_LFODEPTH)
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		else if (local == S_LFORATE) {
			if (k[soundId(snd, S_LFOSYNC)] >= 0.5f)
				std::snprintf(out, size, "%s", kLfoDivisionNames[lfoDivision(v)]);
			else
				std::snprintf(out, size, lfoHz(v) < 10.f ? "%.2fHz" : "%.1fHz", lfoHz(v));
		}
		else if (local == S_TONE1 && fam == F_SQUARE)
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(50.f - 45.f * v)));
		else if (local == S_TONE1 && fam == F_SYNC)
			std::snprintf(out, size, "+%.1f st", 36.f * v);
		else if (local == S_TONE1 && fam == F_WAVETABLE)
			std::snprintf(out, size, "wave %d", WaveSource::waveOf(v));
		else if (local == S_TONE2 && fam == F_WAVETABLE)
			std::snprintf(out, size, "%.8s", wave22::kTableNames[WaveSource::tableOf(v)]);
		else if (local == S_TONE1 && fam == F_BASIC) {
			// The wave, or the two it is between: "Saw>Sqr".
			float place = BasicSource::placeOf(v);
			int w = clampi(static_cast<int>(place), 0, BasicSource::kWaves - 1);
			float f = place - static_cast<float>(w);
			if (f < 0.12f || w == BasicSource::kWaves - 1)
				std::snprintf(out, size, "%s", BasicSource::kWaveNames[w]);
			else if (f > 0.88f)
				std::snprintf(out, size, "%s", BasicSource::kWaveNames[w + 1]);
			else
				std::snprintf(out, size, "%s>%s", BasicSource::kWaveAbbrev[w], BasicSource::kWaveAbbrev[w + 1]);
		}
		else if (local == S_TONE2 && fam == F_CZ)
			std::snprintf(out, size, "%s", CzSource::kWaveNames[CzSource::waveOf(v)]);
		else if (local == S_TONE2 && fam == F_XMOD)
			std::snprintf(out, size, "%s", XmodSource::kRatioNames[XmodSource::ratioOf(v)]);
		else if (id == M_ECHOTIME)
			std::snprintf(out, size, "%s", echoName(v));
		else if (id == M_MORPH) {
			// A<>B, the dose of the two sounds: "A70 B30".
			int b = clampi(static_cast<int>(std::lround(clampf(v, 0.f, 1.f) * 100.f)), 0, 100);
			std::snprintf(out, size, "A%d B%d", 100 - b, b);
		}
		else if (id == M_SCENEMORPH)
		{
			int bars = static_cast<int>(std::lround(v));
			if (bars <= 0)
				std::snprintf(out, size, "jump");
			else
				std::snprintf(out, size, "%d bar", bars);
		}
		else if (sp.kind == K_SWITCH) {
			if (!core::deviceStepName(sp.steps, static_cast<int>(std::lround(v - sp.min)), out, size))
				std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
		}
		else if (sp.kind == K_NUMBER)
			std::snprintf(out, size, sp.min < 0.f ? "%+d" : "%d", static_cast<int>(std::lround(v)));
		else  // (corr surface, B4 / T9) a percent, as every machine (was the 0-10 dial "4.5")
			core::fmtValue(core::FMT_PCT, v, out, size);
		if (size > static_cast<size_t>(push::kDisplayColumnWidth))
			out[push::kDisplayColumnWidth] = 0;
	}

	/// The names of the buttons (Select, Shift: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer) const {
		char v[9];
		if (shiftLayer) {
			if (view() == MODE_STEP && !paged())
				l.setHint("SHIFT+step = soft (vel 40)  +enc = octave  +Undo = redo  +New = GEN");
			else if (view() == MODE_SOUND)
				l.setHint("SHIFT: rows 8-7 pad = stays  row 6 = 8 more filters  +New = GEN");
			else if (view() == MODE_PATTERNS)
				l.setHint("SHIFT: 8-7 = next style page  row 4 pad = stays  row 3 = keep");
			else if (thereminSound() >= 0)  // (lot0312)
				l.setHint("SHIFT: fine +strip=A<>B +scene=now +Accent=FILL +New=GEN");
			else
				l.setHint("SHIFT: fine +strip=DIVE/RISE +scene=now +Accent=FILL +New=GEN");
			if (view() == MODE_STEP && !paged())  // (lot 0812F) Shift + RATCH, FREEZE
				l.setHint2("%s", core::kStepShiftHint);
			else
				l.setHint2("Shift + In = B copied into A   Shift + Out = A into B");
			return;
		}
		if (paged() || view() == MODE_STEP) {  // Clip too (2026-11-04): the tabs
			for (int t = 0; t < core::TAB_COUNT; t++)
				l.setLower(t, t == core::TAB_PLUS ? "+SOUND" : core::kTabNames[t], paged() && kTabs.tabOf(devPage) == t ? "here" : "");
		}
		else {
			const char* const* names = view() == MODE_KEYS ? kKeysLowerNames : kPatternsLowerNames;
			for (int i = 0; i < 8; i++) {
				const char* val = "";
				if (view() == MODE_KEYS) {
					switch (i) {
						case KL_LATCH: val = latchOn() ? "on" : "off"; break;
						case KL_FILL: val = fillHeld() ? "on" : "held"; break;
						case KL_ROLL: val = roll ? "on" : "off"; break;
						case KL_SEQ: val = seqOn ? "on" : "off"; break;
						case KL_TRANSP: val = transposeMode ? "on" : "off"; break;
						case KL_DUO: val = bank[chainPattern()].dual ? "on" : "off"; break;
						case KL_ANCHOR: val = anchorHeld() ? "varied" : "--"; break;
						case KL_LEGATO: val = knob[M_LEGATO] >= 0.5f ? "on" : "off"; break;
						default: break;
					}
				}
				else {
					if (i == PL_TLATCH)
						val = transposeLatch ? "on" : "off";
					else if (i == PL_SYNC)
						val = syncBeat ? "beat" : "bar";
					else if (i == PL_SEQ)
						val = seqOn ? "on" : "off";
				}
				if (names[i][0])
					l.setLower(i, names[i], val);
			}
		}
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int i = session::buttonPattern(b);  // (patterns32) the rack's page shown
			std::snprintf(v, sizeof(v), "SCENE %s", session::sceneTag(i));
			const char* state = i == pendingScene ? "next" : i == scene && line < 0 ? "play" : sceneUsed(i) ? "used" : "empty";
			char chained[12];
			// (2026-11-02) a pattern that chains: where it goes ("play>P2").
			if (i < kUserPatterns && bank[i].chained()) {
				std::snprintf(chained, sizeof(chained), "%s>%s", state, session::sceneTag(bank[i].chainNext));
				state = chained;
			}
			l.setScene(b, repeatHeld ? "ROLL" : v, repeatHeld ? core::kRepeatRateNames[b] : state);
		}
		static const char* const kHints[MODE_COUNT] = {
			"row 8 held: SCREECH DIVE SIREN OCT+ FDBK STUTTER METAL CHOKE  1-7 keys",  // (v2-spore)
			"rows 8-5 steps  4-1 keys  hold step: enc = NOTE..SLIDE, Accent",
			"8-7 STYLE (< > page) 6 ENERGY 5 LOOP 4 HALF DBL REV HOLE 3 VAR",
			"8 WOBBLE held 7 SUB BODY OPEN CLOSE DRIVE OCT GLIDE ECHO New=dice",
		};
		if (devPage == DP_CVIN)
			l.setHint("%s", core::kModInHint);
		else if (devPage == DP_CVOUT)
			l.setHint("%s", core::kCvOutHint);
		else if (insPage())
			l.setHint("%s", devPage == DP_INSERT2 ? core::kInsert2Hint : core::kInsertHint);
		else if (devPage == DP_GEN)
			l.setHint("GEN: Shift+New = new line  +bottom pad = style  turn = re-shape");
		else if (devPage == DP_DYN)
			l.setHint(dynShow == SHOW_DUCK ? "DYN: enc 1 GLUE/DUCK  Depth, Release = SC Depth, SC Rel of FX 1"
			                               : "DYN: enc 1 GLUE/DUCK  turn = by hand  GLUE of FX 1 = macro again");
		else if (devPage == DP_SENDDUCK)  // (2026-11-13, ultime v2_a)
			l.setHint("1-2 REVERB ECHO (Core)  3-8 the duck  Device = CORE BUSES");
		else if (devPage == DP_ENV)
			l.setHint("ENV: enc = steps of the row  - short + long  tap = row  Delete = 0");
		else if (devPage == DP_CHAIN)
			l.setHint("CHAIN: DUO  next  times  B len   hold scene + scene = chain");
		else if (devPage == DP_CRY)  // (v2-spore)
			l.setHint("CRY: the cry SCREAM pushes  FEEDBACK METAL DIVE their own  RATE on the tempo");
		else if (devPage == DP_DIRT)  // (v2-spore)
			l.setHint("DIRT: DIRT and its TYPE  CRUSH  SPACE (SPORE's reverb)  the echo");
		else if (devPage == DP_TABLE)  // (fm_wt)
			l.setHint("TABLE: 1 its source  2 next file (Delete = empty)  3 its cycle");
		else if (devPage >= DP_AMPFILT && devPage <= DP_AMPMOD)  // (lot 7)
			l.setHint("AMP: every envelope  Device = the next page  step held = lock");
		else if (ondeShown())  // (lot1512 ondebasse)
			l.setHint("ONDE: Device = its next page  Shift fine  Level = NATIVE (locks)");
		else if (devPage == DP_MATRIX)  // (lot 0412 rares2)
			l.setHint("MATRIX: 1 view  2 slot/LFO/ENV/RAMP  3-7 settings  Shift fine");
		else if (devPage == DP_XMOD)  // (lot2012 basses)
			l.setHint("X-MOD: 1 OFF/AM/RING/SYNC  2 amount  3 ratio  step held = lock");
		else if (devPage == DP_FM)  // (fm_wt)
			l.setHint("FM: 1-3 machine  4 RATIO 5 NORM  6 F.FM  7-8 P.ENV  step = lock");
		else if (devPage == DP_LAYER)  // (r2)
			l.setHint("NATIVE: 1-6 the family's own  7 LAYER  8 SUB KEY  step held = lock");
		else if (devPage == DP_CLIP)
			l.setHint("CLIP: PAGE  LEN (Shift 16)  REST TIE (step rec)  OCT");
		else if (devPage == DP_ARP)  // (lot2012 arp)
			l.setHint("ARP: 1 on  2 mode  3 rate  4 gate  5 oct  6 hold  7 pattern");
		else if (devPage == DP_STEP)
			l.setHint("STEP: hold a step + enc = NOTE VEL LENGTH PROB COND MICRO..");
		else if (paged() && view() == MODE_STEP)
			l.setHint("hold a step + encoder = its lock  Delete too = unlock  Note=back");
		else
			l.setHint("%s", kHints[view()]);
		if (devPage == DP_STEP)  // (lot 0812F) SLIDE's positions, Shift + RATCH
			l.setHint2("%s", core::kStepSlideHint);
		else if (thereminSound() >= 0)  // (lot0312) THEREMIN: the two hands
			l.setHint2("THEREMIN  strip = pitch  pad pressure = volume  Shift+strip = A<>B");
		else if (bank[chainPattern()].dual)  // DUO: In/Out also choose the line STEP edits
			l.setHint2("DUO  In/Out = sound + line A/B  strip = balance (mid = both)");
		else
			l.setHint2("In/Out = edit A/B  strip = dose A<>B  Dbl+scene = RATE (%s)", core::kRateNames[core::clampRate(rateClock.rate)]);
	}

	void status(char* buf, size_t size, const Context& c) const {
		std::snprintf(buf, size, "%s %c  %s>%s  %s%s", paged() ? kPageNames[devPage] : kModeNames[view()], edit ? 'B' : 'A',
		              kFamilyShort[position(knob, S_FAMILY)], kFamilyShort[position(knob, kSoundParams + S_FAMILY)],
		              c.running && seqOn ? (line >= 0 ? kLines[line].name : "seq") : "keys", latch ? " latch" : "");
	}

	// --- persistence (JSON text, Rack-free) ---------------------------------------------
	/// A pattern as text: the length, then 27 bytes a step (10, eight locks of
	/// two, the ENV), then DUO, the next pattern and its passes, in
	/// hexadecimal (version 4, 2026-11-02). The patches saved before have no
	/// ENV nor the three after the steps (version 3), or no velocity (2), or
	/// four locks a step (1): unpackPattern() reads them all.
	std::string packPattern(int p) const { return pack(bank[p]); }
	static std::string pack(const Pattern& pat) {
		static const char kHex[] = "0123456789abcdef";
		std::string s;
		auto put = [&](int v) {
			uint8_t b = static_cast<uint8_t>(v);
			s += kHex[b >> 4];
			s += kHex[b & 15];
		};
		put(pat.length);
		auto putStep = [&](const Step& st) {
			put(st.kind);
			put(st.degree);
			put(st.octave);
			put((st.accent ? 1 : 0) | (st.slide ? 2 : 0) | (st.glide ? 4 : 0) | ((st.roll & 7) << 3) | (st.semi > 1 ? 0xC0 : st.semi > 0 ? 0x40 : st.semi < 0 ? 0x80 : 0));  // (lot 0812D) glide, roll
			put(st.prob);
			put(st.cond);
			put(st.micro);
			put(st.ratchet);
			put(st.gate);
			put(st.vel);
			for (const Lock& l : st.lock) {
				put(l.param);
				put(l.value);
			}
			put(st.env);  // version 4
		};
		for (int i = 0; i < kSavedSteps; i++)
			putStep(pat.step[i]);
		// Version 4: DUO and the chain, after the steps.
		put(pat.dual);
		put(pat.chainNext);
		put(pat.chainTimes);
		// (lot 1212, longueurs) The steps past kSavedSteps, only when one holds
		// something (after the "?" byte, written then whatever it is): a pattern
		// of 64 steps or less writes the text of before.
		bool more = false;
		for (int i = kSavedSteps; i < kSteps && !more; i++)
			more = !blankStep(pat.step[i]);
		if (pat.chainAny || more)
			put(pat.chainAny ? 1 : 0);  // (reanalyse 4, manques) "?": one more byte, only then (old texts unchanged)
		if (more)
			for (int i = kSavedSteps; i < kSteps; i++)
				putStep(pat.step[i]);
		return s;
	}
	/// Pattern `p` of the second bank: B's own line (DUO).
	std::string packPatternB(int p) const { return pack(bankB[p]); }
	/// The line of lane `l` (0 A's patterns, 1 B's own), slot `p`.
	const Pattern& laneLine(int l, int p) const { return l ? bankB[p] : bank[p]; }
	/// The line is still the variation MUTATE wrote over its anchor.
	bool varied(int l, int p) const {
		const MutMark& m = mutMark[l][p];
		return m.result != 0 && m.result == lineHash(laneLine(l, p)) && m.anchor == lineHash(anchorLine[l][p]);
	}
	/// MUTATE's anchors in the patch (2026-11-03): each line that is a variation
	/// as it is saved, "lane slot anchor;" (the anchor as pack() writes it).
	/// Empty: no variation anywhere.
	std::string anchorsText() const {
		std::string s;
		for (int l = 0; l < 2; l++)
			for (int p = 0; p <= kUserPatterns; p++) {
				if (!varied(l, p))
					continue;
				char head[16];
				std::snprintf(head, sizeof(head), "%d %d ", l, slotToSaved(p));  // (patterns32) the line at 8, as before
				s += head;
				s += pack(anchorLine[l][p]);
				s += ";";
			}
		return s;
	}
	/// Reads anchorsText(), once the patterns are read: each line named is a
	/// variation of its anchor again. Nothing (a patch of before) = no anchor
	/// anywhere: the first MUTATE takes the line as it is.
	void readAnchorsText(const char* text) {
		for (int l = 0; l < 2; l++)
			for (int p = 0; p <= kUserPatterns; p++) {
				mutMark[l][p] = MutMark();
				anchorLine[l][p].clear();
			}
		if (!text)
			return;
		const char* at = text;
		while (*at) {
			char* end = nullptr;
			long l = std::strtol(at, &end, 10);
			if (end == at)
				break;
			long p = savedToSlot(static_cast<int>(std::strtol(end, &end, 10)));  // (patterns32)
			while (*end == ' ')
				end++;
			const char* semi = std::strchr(end, ';');
			if (!semi)
				break;
			std::string line(end, static_cast<size_t>(semi - end));
			Pattern a;
			if (l >= 0 && l < 2 && p >= 0 && p <= kUserPatterns && unpack(line.c_str(), a)) {
				anchorLine[l][p] = a;
				mutMark[l][p].result = lineHash(laneLine(static_cast<int>(l), static_cast<int>(p)));
				mutMark[l][p].anchor = lineHash(a);
			}
			at = semi + 1;
		}
	}
	/// (2026-11-13, ultime v2_a) The locks of those anchors by key ("lane slot
	/// locksOf|"): the hex of anchorsText() carries no lock that is no param
	/// (SEND A / B, LFO+, SUB+, the insert's encoders 4-8: negative ids), so a
	/// MUTATE's way back lost them. In the patch as "mutateAnchorLocks"; empty
	/// when no anchor has a lock. Absent (a patch of before) = as before.
	/// `of` = chordsOf: their chords, the same way ("mutateAnchorChords").
	std::string anchorLocksText(std::string (*of)(const Pattern&) = locksOf) const {
		std::string s;
		for (int l = 0; l < 2; l++)
			for (int p = 0; p <= kUserPatterns; p++) {
				if (!varied(l, p))
					continue;
				std::string k = of(anchorLine[l][p]);
				if (k.empty())
					continue;
				char head[16];
				std::snprintf(head, sizeof(head), "%d %d ", l, slotToSaved(p));  // (patterns32)
				s += head;
				s += k;
				s += "|";
			}
		return s;
	}
	/// Reads anchorLocksText(), after readAnchorsText(): the anchors it names get
	/// their locks by key (every lock: the params' too), still anchors.
	void readAnchorLocksText(const char* text, void (*into)(Pattern&, const char*) = readLocksInto) {
		if (!text)
			return;
		const char* at = text;
		while (*at) {
			char* end = nullptr;
			long l = std::strtol(at, &end, 10);
			if (end == at)
				break;
			long p = savedToSlot(static_cast<int>(std::strtol(end, &end, 10)));  // (patterns32)
			while (*end == ' ')
				end++;
			const char* bar = std::strchr(end, '|');
			if (!bar)
				break;
			std::string locks(end, static_cast<size_t>(bar - end));
			if (l >= 0 && l < 2 && p >= 0 && p <= kUserPatterns && mutMark[l][p].anchor != 0) {
				bool still = varied(static_cast<int>(l), static_cast<int>(p));
				into(anchorLine[l][p], locks.c_str());
				if (still)
					mutMark[l][p].anchor = lineHash(anchorLine[l][p]);
			}
			at = bar + 1;
		}
	}
	bool unpackPatternB(int p, const char* text) {
		Pattern pat;
		if (!unpack(text, pat))
			return false;
		bankB[p] = pat;
		return true;
	}
	bool unpackPattern(int p, const char* text) {
		Pattern pat;
		if (!unpack(text, pat))
			return false;
		bank[p] = pat;
		return true;
	}
	static bool unpack(const char* text, Pattern& out) {
		size_t size = text ? std::strlen(text) : 0;
		// Version 4 (an ENV a step, DUO and the chain), 3 (a velocity a step),
		// 2 (eight locks), 1 (four locks): told by the size of the first
		// kSavedSteps steps. (lot 1212, longueurs) Then, only when a step past
		// them holds something, the "?" byte and the steps kSavedSteps..kSteps.
		int version = size >= static_cast<size_t>(2 + kSavedSteps * kStepChars)     ? 4
		              : size >= static_cast<size_t>(2 + kSavedSteps * kStepCharsV3) ? 3
		              : size >= static_cast<size_t>(2 + kSavedSteps * kStepCharsV2) ? 2
		              : size >= static_cast<size_t>(2 + kSavedSteps * kStepCharsV1) ? 1
		                                                                            : 0;
		if (!version)
			return false;
		int locks = version == 1 ? 4 : kLocks;
		int at = 0;
		auto get = [&]() -> int {
			int v = 0;
			for (int j = 0; j < 2; j++) {
				char ch = text[at++];
				int d = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : 0;
				v = v * 16 + d;
			}
			return v;
		};
		auto readStep = [&](Step& st) {
			st.kind = static_cast<uint8_t>(clampi(get(), 0, 2));
			st.degree = static_cast<int8_t>(get());
			st.octave = static_cast<int8_t>(clampi(static_cast<int8_t>(get()), -2, 2));
			int f = get();
			st.accent = f & 1;
			st.slide = (f >> 1) & 1;
			st.glide = (f >> 2) & 1;  // (lot 0812D, verrous) 0 in a pattern of before
			st.semi = static_cast<int8_t>(((f >> 6) & 3) == 1 ? 1 : ((f >> 6) & 3) == 2 ? -1 : ((f >> 6) & 3) == 3 ? 2 : 0);  // (corr rythme, C16) 0 in a pattern of before
			st.roll = static_cast<uint8_t>(clampi((f >> 3) & 7, 0, core::kRollShapes - 1));
			st.prob = static_cast<uint8_t>(clampi(get(), 0, 100));
			st.cond = static_cast<uint8_t>(clampi(get(), 0, C_COUNT - 1));
			st.micro = static_cast<int8_t>(clampi(static_cast<int8_t>(get()), -12, 12));
			st.ratchet = static_cast<uint8_t>(clampi(get(), 1, 4));
			st.gate = static_cast<uint8_t>(clampi(get(), 0, 100));
			st.vel = static_cast<uint8_t>(version >= 3 ? clampi(get(), 1, 127) : 100);
			for (int k = 0; k < locks; k++) {
				Lock& l = st.lock[k];
				int8_t id = static_cast<int8_t>(get());
				l.param = id >= 0 && (id < kParamCount || id == kDoseRef) ? id : -1;
				l.value = static_cast<uint8_t>(get());
			}
			if (version >= 4)
				st.env = static_cast<int8_t>(clampi(static_cast<int8_t>(get()), -kEnvMax, kEnvMax));
		};
		Pattern pat;
		pat.length = static_cast<uint8_t>(clampi(get(), 1, kSteps));
		for (int i = 0; i < kSavedSteps; i++)
			readStep(pat.step[i]);
		const size_t meta = static_cast<size_t>(2 + kSavedSteps * kStepChars + kMetaChars);
		if (version >= 4 && size >= meta) {
			pat.dual = get() ? 1 : 0;
			int next = static_cast<int8_t>(get());
			pat.chainNext = static_cast<int8_t>(next >= 0 && next < kUserPatterns ? next : -1);
			pat.chainTimes = static_cast<uint8_t>(clampi(get(), 1, kChainTimesMax));
			if (size >= meta + 2)  // (reanalyse 4) "?"
				pat.chainAny = get() != 0 && pat.chained();
			if (size >= meta + 2 + static_cast<size_t>((kSteps - kSavedSteps) * kStepChars))  // (lot 1212) the steps past kSavedSteps
				for (int i = kSavedSteps; i < kSteps; i++)
					readStep(pat.step[i]);
		}

		out = pat;
		return true;
	}

	// --- the locks by key (the charter: a patch of a later version, whose ids
	// moved, still finds them) ------------------------------------------------------
	/// "st:key=v key=v;st:..." for the steps of pattern `p` that have locks; the
	/// key is the control's in Params.hpp ("A_CUTOFF"), the value 0..1.
	std::string locksText(int p) const { return locksOf(bank[p]); }
	// (lot 1512, verrous) The pseudo locks RATCH / VEL by key ("STEP_RATCH=",
	// their byte / 255), and a lock's condition after the locks of its step as
	// "<key>?=<cond>" (only when set: a text of before reads ALWAYS; an older
	// SPORE skips the unknown key).
	static constexpr int kRatchLockRef = 1 << 19, kVelLockRef = kRatchLockRef + 1;
	static constexpr int kBendLockRef = kRatchLockRef + 2, kBendParRef = kRatchLockRef + 3;  // (lot2012 bend) "STEP_BEND", "STEP_BENDP"
	static constexpr int kCondKeyRef = 1 << 20;  // + a ref: the condition of that lock
	static const char* lockRefKey(int id) {
		if (id >= kOndeRef && id < kPlayedOnde) {  // (lot1512 ondebasse) ONDE's
			const int snd = (id - kOndeRef) / kOndeTargetMax, j = (id - kOndeRef) % kOndeTargetMax;
			return j < ondeTargets().n ? ondeTargets().key[snd][j] : nullptr;
		}
		return id >= 0 && id < kParamCount ? spec(id).key : id == kDoseRef ? kDoseKey : xIndex(id) >= 0 ? xInfo(xIndex(id)).key
		       : id >= kInsLockRef && id < kInsLockRef + core::kInsertMain ? kInsLockKeys[id - kInsLockRef]
		       : yIndex(id) >= 0                                           ? kYKeys[yIndex(id)]
		       : id == kRatchLockRef                                       ? "STEP_RATCH"
		       : id == kVelLockRef                                         ? "STEP_VEL"
		       : id == kBendLockRef                                        ? "STEP_BEND"  // (lot2012 bend)
		       : id == kBendParRef                                         ? "STEP_BENDP"
		                                                                   : nullptr;
	}
	static int lockRefOfKey(const char* key) {
		if (!std::strncmp(key, "A_OND_", 6) || !std::strncmp(key, "B_OND_", 6)) {  // (lot1512 ondebasse) ONDE's
			const OndeTargets& ot = ondeTargets();
			const int snd = key[0] == 'B' ? 1 : 0;
			for (int j = 0; j < ot.n; j++)
				if (!std::strcmp(ot.key[snd][j], key))
					return ondeRef(snd, j);
			return -1;
		}
		for (int id = 0; id < kParamCount; id++)
			if (!std::strcmp(spec(id).key, key))
				return id;
		for (int x = 0; x < kXCount; x++)  // (2026-11-13) SEND A / B, LFO+, SUB+
			if (!std::strcmp(xInfo(x).key, key))
				return xRef(x);
		for (int m = 0; m < core::kInsertMain; m++)  // (v2_a) the insert's encoders 4-8
			if (!std::strcmp(kInsLockKeys[m], key))
				return kInsLockRef + m;
		for (int y = 0; y < kYCount; y++)  // (r2) LAYER, SUB KEY, the natives
			if (!std::strcmp(kYKeys[y], key))
				return yRef(y);
		if (!std::strcmp(key, "STEP_RATCH"))  // (lot 1512, verrous)
			return kRatchLockRef;
		if (!std::strcmp(key, "STEP_VEL"))
			return kVelLockRef;
		if (!std::strcmp(key, "STEP_BEND"))  // (lot2012 bend)
			return kBendLockRef;
		if (!std::strcmp(key, "STEP_BENDP"))
			return kBendParRef;
		return !std::strcmp(key, kDoseKey) ? kDoseRef : -1;
	}
	static int lockIdOfRef(int id) {
		return xIndex(id) >= 0                                                ? xLockId(xIndex(id))
		       : id >= kInsLockRef && id < kInsLockRef + core::kInsertMain ? insLockId(id - kInsLockRef)
		       : yIndex(id) >= 0                                           ? yLockId(yIndex(id))
		       : id == kRatchLockRef                                       ? kLockRatch
		       : id == kVelLockRef                                         ? kLockVel
		       : id == kBendLockRef                                        ? spore::kLockBend  // (lot2012 bend)
		                                                                   : id;
	}
	/// (lot1512 ondebasse) The chords of a line as text: "step a b c;" for each step that
	/// has one (empty: none, the key is not written).
	static std::string chordsOf(const Pattern& pat) {
		std::string s;
		char b[32];
		for (int i = 0; i < kSteps; i++)
			if (pat.step[i].hasChord()) {
				std::snprintf(b, sizeof(b), "%d %d %d %d;", i, pat.step[i].chord[0], pat.step[i].chord[1], pat.step[i].chord[2]);
				s += b;
			}
		return s;
	}
	static void readChordsInto(Pattern& pat, const char* text) {
		for (Step& st : pat.step)
			st.chord[0] = st.chord[1] = st.chord[2] = 0;
		if (!text)
			return;
		const char* q = text;
		while (*q) {
			int i = -1, a = 0, b = 0, d = 0, n = 0;
			if (std::sscanf(q, "%d %d %d %d;%n", &i, &a, &b, &d, &n) < 4 || n <= 0)
				break;
			if (i >= 0 && i < kSteps) {
				pat.step[i].chord[0] = static_cast<int8_t>(clampi(a, -24, 24));
				pat.step[i].chord[1] = static_cast<int8_t>(clampi(b, -24, 24));
				pat.step[i].chord[2] = static_cast<int8_t>(clampi(d, -24, 24));
			}
			q += n;
		}
	}
	static std::string locksOf(const Pattern& pat) {
		std::string out;
		for (int i = 0; i < kSteps; i++) {
			const Step& st = pat.step[i];
			if (!st.hasLocks())
				continue;
			int ids[kLocks], cids[kLocks];
			float values[kLocks], conds[kLocks];
			bool anyCond = false;
			for (int k = 0; k < kLocks; k++) {
				// (2026-11-13) An X setting's lock (a negative id) by its cell's ref.
				int x = xOfLock(st.lock[k].param);
				int m = insOfLock(st.lock[k].param);  // (v2_a) an insert's encoder 4-8
				int y = yOfLock(st.lock[k].param);   // (r2) LAYER, SUB KEY, a native
				ids[k] = st.lock[k].param == Step::kLockOnde ? (st.lockOnde[k] ? kOndeRef + st.lockOnde[k] - 1 : -1)  // (lot1512 ondebasse)
				         : x >= 0 ? xRef(x) : m >= 0 ? kInsLockRef + m : y >= 0 ? yRef(y)
				         : st.lock[k].param == kLockRatch ? kRatchLockRef : st.lock[k].param == kLockVel ? kVelLockRef
				         : st.lock[k].param == spore::kLockBend ? kBendLockRef : st.lock[k].param;  // (lot2012 bend)
				values[k] = core::unpackStep(st.lock[k].value);
				cids[k] = st.lock[k].param != -1 && st.lockCond[k] != C_ALWAYS ? ids[k] : -1;
				conds[k] = static_cast<float>(st.lockCond[k]);
				anyCond = anyCond || cids[k] >= 0;
			}
			char head[8];
			std::snprintf(head, sizeof(head), "%d:", i);
			out += head;
			core::writeLocks(out, ids, values, kLocks, [](int id) { return lockRefKey(id); });
			if (anyCond) {
				std::string key;
				core::writeLocks(out, cids, conds, kLocks, [&key](int id) {
					const char* k = lockRefKey(id);
					key = k ? std::string(k) + "?" : std::string();
					return k ? key.c_str() : nullptr;
				});
			}
			if (const int b = st.bendLockOf(); b >= 0) {  // (lot2012 bend) its settings, after it
				const int bid[1] = {kBendParRef};
				const float bv[1] = {st.lockOnde[b] / 255.f};
				core::writeLocks(out, bid, bv, 1, [](int id) { return lockRefKey(id); });
			}
			out += ";";
		}
		return out;
	}
	/// Reads locksText(): the locks of the steps it names replace theirs.
	void readLocksText(int p, const char* text) { readLocksInto(bank[p], text); }
	static void readLocksInto(Pattern& pat, const char* text) {
		if (!text)
			return;
		const char* at = text;
		while (at && *at) {
			char* end = nullptr;
			long st = std::strtol(at, &end, 10);
			if (end == at || *end != ':')
				break;
			at = end + 1;
			if (st < 0 || st >= kSteps) {
				at = core::readLocks(at, [](const char*) { return -1; }, [](int, float) {});
				continue;
			}
			Step& s = pat.step[st];
			s.clearLocks();
			at = core::readLocks(
			    at,
			    [](const char* key) {
				    // (lot 1512, verrous) "<key>?": the condition of that lock.
				    const size_t n = std::strlen(key);
				    if (n > 1 && key[n - 1] == '?') {
					    char base[48];
					    std::snprintf(base, sizeof(base), "%.*s", static_cast<int>(n - 1), key);
					    const int r = lockRefOfKey(base);
					    return r >= 0 ? kCondKeyRef + r : -1;
				    }
				    return lockRefOfKey(key);
			    },
			    [&](int id, float v) {
				    if (id >= kCondKeyRef) {  // (lot 1512, verrous) after its lock
					    const int r = id - kCondKeyRef;
					    const int l = r >= kOndeRef && r < kPlayedOnde ? s.ondeLockOf(r - kOndeRef) : s.lockOf(lockIdOfRef(r));
					    if (l >= 0)
						    s.lockCond[l] = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(v)), 0, C_COUNT - 1));
					    return;
				    }
				    if (id == kBendParRef) {  // (lot2012 bend) the settings of the bend lock read before
					    const int b = s.bendLockOf();
					    if (b >= 0)
						    s.lockOnde[b] = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(v * 255.f)), 0, 255));
					    return;
				    }
				    if (id >= kOndeRef && id < kPlayedOnde) {  // (lot1512 ondebasse) ONDE's lock
					    s.setOndeLock(id - kOndeRef, v);
					    return;
				    }
				    s.setLock(lockIdOfRef(id), v);
			    });
		}
	}

	// --- (fm_wt) a sound of the bank and the USER tables it names -----------------
	/// The slots (bit s = USER s + 1) that the choice of A and B and the locks name.
	static uint32_t tablesUsed(const Son& s, const Pattern& a, const Pattern& b) {
		uint32_t m = 0;
		auto add = [&m](int src) { m |= src > 0 && src < kTableSrcs ? 1u << (src - 1) : 0u; };
		add(s.tableSrc(0));
		add(s.tableSrc(1));
		for (const Pattern* p : {&a, &b})
			for (const Step& st : p->step)
				for (const Lock& l : st.lock)
					if (yIsTable(yOfLock(l.param)))
						add(l.value);
		return m;
	}
	/// ATELIER's tables the ONDE of A and B names: bit s = USER s + 1, bit kUserSlots = DRAWN.
	static uint32_t ondeTablesUsed(const Son& s) {
		uint32_t m = 0;
		for (int snd = 0; snd < 2; snd++)
			for (int o = 0; o < onde::kOsc; o++)
				for (int p : {onde::oscP(o, onde::OP_TABLE), static_cast<int>(onde::P_TABLEB) + o}) {
					const int t = static_cast<int>(onde::bass::valueOf(s.ond[snd], p));
					if (t >= onde::kTableDrawnAt)
						m |= 1u << onde::kUserSlots;
					else if (t >= onde::kTables && t < onde::kTableMoreAt)
						m |= 1u << (t - onde::kTables);
				}
		return m;
	}
	/// Each slot s + 1 becomes to[s] (0 = FACTORY).
	static void tablesMove(Son& s, Pattern& a, Pattern& b, const int (&to)[neurotable::kSlots]) {
		auto moved = [&to](int src) { return src > 0 && src < kTableSrcs ? to[src - 1] : 0; };
		for (int k = 0; k < 2; k++)
			s.table[k] = static_cast<float>(moved(s.tableSrc(k)));
		for (Pattern* p : {&a, &b})
			for (Step& st : p->step)
				for (Lock& l : st.lock)
					if (yIsTable(yOfLock(l.param)))
						l.value = static_cast<uint8_t>(moved(l.value));
	}

	// --- the bank (User): the two sounds and the pattern edited ------------------
	/// Audio thread, User pressed: what is edited, into userSnap.
	void userCapture() {
		std::memcpy(userSnap.knob, knob, sizeof(knob));
		userSnap.ins = ins.s;
		userSnap.son = son;
		userSnap.hasSon = true;
		userSnap.gen = gen;
		userSnap.hasGen = true;
		userSnap.pattern = bank[selected == kLineSlot ? lastUser : selected];
		userSnap.patternB = bankB[selected == kLineSlot ? lastUser : selected];
		userSnap.voices = polyVoices ? 1 : 0;
		// Only the tables this sound plays: the others are other sounds'.
		userSnap.ondeSent = ondeSentNow;
		const uint32_t tables = ondeTablesUsed(son);
		for (int s = 0; s < onde::kUserSlots; s++)
			if (!((tables >> s) & 1u))
				userSnap.ondeSent.setPath(s, "");
		if (!((tables >> onde::kUserSlots) & 1u))
			userSnap.ondeSent.drawnOn = 0;
	}
	/// Audio thread: a sound of the bank (userIn) in place of the two sounds and
	/// the pattern edited; Undo takes it back. RATE stays (a sound is no clock).
	void userApply() {
		keep("user sound loaded");
		float rate = knob[M_RATE];
		std::memcpy(knob, userIn.knob, sizeof(knob));
		knob[M_RATE] = rate;
		ins.s = userIn.ins;
		if (userIn.hasSon)
			son = userIn.son, natForget();
		if (userIn.hasGen)
			gen = userIn.gen;
		if (userIn.voices >= 0 && polyVoices != (userIn.voices > 0)) {
			polyVoices = userIn.voices > 0;
			polyAllOff();
		}
		if (userIn.ondeSent.any()) {  // its tables in their slots, the others stay
			ondeIn = ondeSentNow;
			for (int s = 0; s < onde::kUserSlots; s++)
				if (userIn.ondeSent.path[s][0])
					ondeIn.setPath(s, userIn.ondeSent.path[s]);
			if (userIn.ondeSent.drawnOn) {
				ondeIn.drawn = userIn.ondeSent.drawn;
				ondeIn.drawnOn = 1;
			}
			ondeSentTo(ondeIn);
		}
		int dest = selected == kLineSlot ? lastUser : selected;
		const Pattern chainOf = bank[dest];  // (relecture) the chain of the scene stays (loadPatch), DUO is the sound's
		bank[dest] = userIn.pattern;
		bank[dest].chainNext = chainOf.chainNext;
		bank[dest].chainTimes = chainOf.chainTimes;
		bank[dest].chainAny = chainOf.chainAny;
		bankB[dest] = userIn.patternB;  // DUO: B's line (a sound saved before it: none, DUO off)
		if (genTarget == dest || genTarget == dest + kLaneB)
			genTarget = -1;
		selected = dest;
		sound = -1;
		declickAsk = true;  // loaded by the hand while it plays: no jump (loadPatch)
	}
};

// --- the Device button ---------------------------------------------------------------------
// SPORE draws and turns its pages itself (kPageSlots above; the module
// answers Instrument::ownDevicePages): they follow the sound edited, which a
// table of Rack params cannot. Every control of both sounds and of the
// machine is on a page (ENERGY is the touch strip and the morph pads).
namespace device {

// The 94 controls, then the amounts of MOD 1-4 (core/ModIn.hpp), added at the end.
constexpr int kRackParams = kParamCount + core::kModIns;

}  // namespace device

}  // namespace pushspore
