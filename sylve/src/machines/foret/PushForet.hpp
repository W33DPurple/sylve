#pragma once
// Push FORÊT — an original 8-track drum machine built for the Push 1. Pure
// C++17, no Rack dependency: tests/test_foret.cpp drives it with the host
// compiler.
//
// Eight tracks, one per pad column and encoder. Each track is a voice of the
// Circuit layer (the 808 / 909 / CR-78 / 606 / FM library of Library.hpp, or
// one of the sixteen ACOUSTIC voices of Acoustic.hpp: darbuka DOUM TEK KA,
// djembe, bendir, riqq, tabla NA and GE, hang, singing bowl, kalimba, shaker,
// wood block, claves, cajón, udu; HANG BOWL KALIMBA in Core's key), a
// sequencer track of up to 64 steps (its own length, its own Euclid), with
// parameter locks, micro-timing, ratchets, probability and trig conditions.
// It wears the unified charter of the machines (25/10/2026, core/README_charte.md),
// RACINE's way: the same four modes, the same eight tabs, the same grammar of
// the steps, sixteen levels of Undo, a bank of its own on User.
//
// CLIP = PAS (row 1 = the bottom row)
//   rows 8-5  the 32 steps of the selected track (row 8 = steps 1-8, read like
//             a text; PAGE < > for 33-64). Tap an empty step = on at the pad's
//             velocity (Accent latched: 127), a short tap on a step = off,
//             Shift + step = soft (velocity 40) / back to 100, Fixed Length +
//             step = the last step, Delete + step = cleared, Duplicate + a
//             step + another = copied, Accent with a step held = its accent.
//             (lot 1412) A step held, then Fixed Length + the encoder of a
//             locked setting = that lock's condition (COND's list; VEL /
//             RATCH: the step's own as a lock with a condition), on line 4.
//   rows 4-1  the tracks, a column each: row 4 the alternate sound (hold it +
//             an encoder = that sound), row 3 play and select, row 2 solo,
//             row 1 mute (as the console of Track).
//   row above the pads, no step held: PAGE <, PAGE >, LEN -, LEN + (Shift:
//             16), EUCLID (Shift: one pulse less), ROTATE (Shift: back), LEN x2
//             (the track twice), FILL (held: the FILL conditions are true);
//             a step held: COND <, COND >, PROB <, PROB >, RATCH <, RATCH >,
//             EARLY, LATE (core::kRowHeld).
//   encoders  no step held: SOURCE 1/2 (below); a step held: its attributes
//             NOTE (the step's TUNE, a lock; a track SCALE ON: a degree of
//             Core's key, shown as its note "*E1"), VEL, LENGTH (the step's
//             DECAY, a lock), PROB, COND, MICRO, RATCH, SLIDE (--). Delete +
//             NOTE / LENGTH = that lock off.
// NOTE = JOUER
//   rows 8-5  the steps, as in Clip (hold one + the encoders = its attributes,
//             as in Clip; a page of Device up = its locks: the rule of
//             26/10/2026, the display says "STEP 5 = ATTRS" / "= LOCKS")
//   left 4x4  rows 1-2 = tracks 1-4 / 5-8 (velocity, pressure: MOD > Press>),
//             rows 3-4 = the same eight tracks with their ALTERNATE sound (a
//             set of locks: hold the pad + turn an encoder; the display says
//             "ALT" and names it)
//   right 4x4 rows 1-2 = note repeat at 1/4 1/4t 1/8 1/8t / 1/16 1/16t 1/32
//             1/32t (hold a rate + track pads), row 3 = the velocity of the
//             repeats (pad, pressure, rise, fall), row 4 = LATCH. Record
//             writes what is played, repeats included.
// TRACK = CONSOLE
//   a column a track: row 1 mute, row 2 solo, rows 3-8 the level fader (six
//   notches, 0.8 = unity on row 7; the lit top pad again = 0). Shift held:
//   the eight pads of a column are its pan (row 5 = the centre). Encoders =
//   the eight levels, Shift = the eight pans.
// Row above the pads in Note and Track: the eight tracks (Shift = mute).
// In / Out = the track before / after (on every mode).
// DEVICE: the eight tabs of every machine (core/Tabs.hpp; FORET draws them,
// Instrument::ownDevicePages / deviceTabs): SOURCE (1/2 = page 1: the voice's
// first four controls, LEVEL, PAN, VOICE, LENGTH; 2/2 the voice's further
// controls and the pitch envelope), FILTRE, AMPLI, FX (sends, duck, EQ, choke,
// retrig), MOD (1/4 the LFO, 2/4 the pressure, 3/4 CV IN, 4/4 CV OUT: the
// assignable jacks, below), PAS (1/5 length, Euclid, rotation, ENERGY
// mode, encoder 8 AUTO STORE of the scenes; 2/5 EUCLIDE; 3/5 GEN: below; 4/5
// CLIP and 5/5 STEP, 2026-11-04: the old row of Clip; (final) PAS 1/4 PAS
// (+ CHAIN Next / Times, FILL latched), 2/4 EUCLIDE, 3/4 GEN, 4/4 STEP; MACHINE
// 1/6, 2/6 echo + reverb, 3/6 ECHO+RVB, 4/6-5/6 MST INSERT, 6/6 SCALE; (dekel fx2) the echo and reverb went to FX 5/7 OWN ECHO, 6/7 OWN VERB: MACHINE 1/4 the bus, 2/4-3/4 MST INSERT, 4/4 SCALE), MACHINE (1/3 master, MORPH, RATE, ENERGY, glue, tape, the side chain; 2/3
// the echo and the reverb; 3/3 SCALE, the eight tracks' TUNE in Core's key:
// below), + = KIT (the eight voices; Shift + an encoder = the
// first voice of the next family: 808, 909, CR-78, 606, SYNTH, ACOUSTIC, and
// back the other way). The row above the pads
// = the tabs, line 4 names them, the header says where ("FORET  3:SNARE
// FILTRE"); Device again = the next sub-page, Add Effect = FX. The pads stay
// those of the mode: a step held + an encoder of a tab = its lock (Delete
// too = off), an alternate pad held = its alternate sound.
// Scene buttons: the eight scenes (patterns, with their sound), published to
// Session. Tap = on the next bar, hold = store (an empty scene or the one
// that plays, never over another filled one: core/SceneHold.hpp), Shift =
// now; Delete + = clear,
// Duplicate + = copy. MORPH = the bars over which a new scene takes over.
// AUTO STORE (27/10/2026, as on Elektron machines, RACINE's; Device > PAS
// 1/3, encoder 8: MACHINE's three pages are full, and on FORET a scene is a
// pattern; on the panel's editor too, PAS): each scene remembers the state
// it was left in. Whatever changes the scene (a tap, Shift + tap, Push
// Session's select and launch, the panel's scenes, a transition), the scene
// left first keeps what a scene button held stores (the sound of the eight
// tracks and the machine's block, the names, the alternate sounds, the
// insert, the RATE it played at if it has one; its pattern is live already), then the new
// one comes in as before: "SCENE 2 kept > SCENE 3". A scene never stored
// keeps the sound that plays when it arrives, and has its own from the moment
// it is left. Shift + tap on the scene that plays (it starts again from its
// first step): kept, its sound as it is ("SCENE 2 kept > from the top"); a
// plain tap on it does what it did (nothing; or it takes back the scene
// waiting for the bar). Left while its sound glides in (MORPH bars): it
// keeps where it was going, with what the hand turned since the glide's last
// step. MASTER, MORPH, ENERGY stay the hand's (no scene holds them, as
// before); SCALE is the track's (not in the scenes). Undo takes the recall
// and the keeping back in one step. Hold = store at once, Delete / Duplicate
// unchanged. On for a new FORET (and Initialize); a patch saved before it
// loads with AUTO STORE off, so it plays as it was saved ("autoStore" in the
// patch; Undo takes a switch back).
// Repeat held = roll the held track pads, the scene buttons are the rates.
// Touch strip: ENERGY. 0.5 = as written; lower = only the strong steps;
// higher = ghost notes; at the top the FILL conditions are true. Track by
// track (26/10/2026, PAS 1/3 encoder 4 E.Mode, Track::emode): OFF (ENERGY and
// its FILL do nothing; FILL held still does), EUCLID (ENERGY moves the pulses
// of the track's Euclid, a quarter of its length at either end), THIN (the
// soft steps out, only), GHOST (the ghosts, only), THIN+GH (both: every track
// before). The ghosts are dealt by the track and the bar (a phrase of four):
// the same ENERGY plays the same ghosts, more ENERGY adds to them. A factory
// kit's kick (SC Trk's track) is OFF; an empty pattern's track 1 THIN (it
// never ghosted). A patch of before keeps the dice of before (Track::legacy,
// the engine's shared random()): it plays as it did, to the sample; changing
// a track's mode ends it for that track.
// PAS 2/3 EUCLIDE (the selected track's Euclid): PULSES ROTATE LENGTH, ACC
// PULSES and ACC ROT (accents, an Euclid of their own: 127), PROB and VEL of
// the Euclid's hits (VEL 0 = each step's own), FILL+ (pulses more while FILL
// is on). All neutral = the Euclid of before.
// GEN and MUTATE (Gen.hpp): New = MUTATE (the tracks not kept varied, as
// strong as MUTATE; one Undo), Shift + New = GEN (a whole new pattern on the
// tracks not kept, a new seed, on the next bar when the clock runs; one Undo).
// (2026-11-03, Mutate.hpp, RACINE's law) MUTATE is anchored: a variation of
// the pattern's anchor (the pattern before the first MUTATE, or as GEN, a kit,
// the hand last wrote it), the kick and the backbone kept, the changes in the
// hats and the percussion, mostly at the end of the phrase; Delete + New =
// back to the anchor; Shift + New + a pad of row 2 = ALL HATS PERC FILL
// ACCENTS; GEN on letting go of Shift + New (+ a pad of the bottom row = GEN
// in that style). mutateWith() and genWith(): for the rack (Session).
// PAS 3/3 GEN: STYLE (PSY PSYCHILL TECHNO HOUSE DnB BREAK DUB ORIENT),
// DENSITY, SWING, GHOSTS, FILLS, COMPLEX, MUTATE (the strength of New), KEEP
// (the tracks kept: turned = the first n, row 8 of the pads = a pad a track).
// A turn of STYLE .. COMPLEX re-shapes the pattern GEN wrote with the same
// dice. Each track plays the role of its voice (Gen.hpp genRole), the kick
// is SC Trk's track. The kick's steps are published (core::KickPattern,
// publishKickPattern()): RACINE's GEN avoids them or lands on them.
// Undo: sixteen levels (a turn, a step, a kit, a scene recalled, a pattern
// cleared...), Shift + Undo = redo. User = save into FORET's own bank
// (Clip: kit + pattern, Note / Track: the kit, Device on PAS: the pattern);
// Browse: FACTORY (the 32 kits by style with their pattern, then sound only: the
// sixteen, then ORIENT, HANDPAN, RITUEL, MIXTE of the ACOUSTIC family), User
// in Browse = the USER page. The kick is published on core::SidechainBus
// (publishKick()): the machines with a Duck duck under it with no cable.
// The first line is the header of every machine ("FORET  1:KICK  CLIP P1
// /2 REC"); line 4 names the row above the pads.
// The sound of a track after its voice is TrackChain (Fx.hpp); the master bus
// MasterBus; the side chain is kickEnvelope(). A scene stored by holding its
// button keeps the sound with the pattern (SceneSound): it comes back with it
// on the bar, its continuous params gliding over MORPH.
// Record (own): hits on the track pads go into the pattern that plays, on the
// nearest step with their micro-timing (Shift + Quantize: on the grid); two in
// a step make a ratchet. Quantize: the selected track's micro-timing to 0.
// Double: every track of the pattern twice (up to 64).
// Rack transitions (Session, Push Core): transition() and rackEnergy().
// The Rack panel (facades/ForetFacade.hpp) is clickable as the Push is: a
// click on a step, Shift + click, Alt + click (the last step), the wheel (the
// velocity), the menu of a step (its attributes, its locks to take off), the
// tools of the row of Clip, mute, solo, the voice of a track, Undo / Redo. It
// asks through panelAsks (PanelAsk); panelAsk() does it on the audio thread,
// with the entry of Undo of the same gesture on the Push. Shown tells the
// panel the eight tracks (all, lengths, playing) and the step under the mouse
// (peekAsk / peekAt). What plays on the Push: Clip = the playhead white on the
// steps, row 3 = the pad of a track lights up as it strikes (white for the
// selected one); Note = the track pad lights up; Track = the top of its fader.
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of Note (and of Clip with no step held: the same eight, page 1 of
// the selected track) are FORET's live page. Each stays what it was until it
// is given another control: a finger on the encoder, Device, then turn any
// control of any tab ("LIVE 3 > FX:*:REVERB"; its value does not move; Note
// = learn off); Delete + a finger on the encoder = back to its own. It turns
// as its tab turns it: "*" = the selected track, steps held = their lock, an
// alternate pad held = its alternate sound; Shift + encoders stays the
// console. Undo takes it back; in the patch ("live", by key), not in the
// scenes nor the bank. Right-click the module > LIVE = the same; Push Core's
// console turns them.
// The assignable jacks (core/ModIn.hpp, 25/10/2026, RACINE's way): MOD 1-4 add
// their CV to a setting chosen without moving it (+5 V at +100 % = the whole
// travel; a step locked on that setting plays its lock), CV OUT 1-2 give a
// source chosen. A target is a setting of a tab of the track chosen
// ("*:CUTOFF": it follows the selected track, kModChosen), of one track
// ("3:DECAY") or of the machine (MASTER, MORPH, ENERGY, the bus, the side
// chain; not RATE nor the sequencer): modTable(). The sources: LFO (the
// selected track's), ENERGY, MORPH (a scene morphing in), KICK ENV (the side
// chain published), TRIG and TRK ENV of the selected track, ACCENT (a hit of
// velocity 110 or more, any track), or a setting as it plays. Device > MOD 3/4
// CV IN: encoders 1-4 the targets, 5-8 the amounts; 4/4 CV OUT: 1-2 the
// sources; on both, row 8 = LEARN (then turn any control: the track chosen,
// or in Track / with Shift the encoder's own track), Delete + pad = cleared.
// A jack acting: the engine reads `played` (param + the jacks), the display
// shows the value with '~', the header the badge MOD. In the patch ("modIn",
// "cvOut", by key) and the Undo, not in the scenes nor the bank.
// RATE (core/Rate.hpp): the whole machine plays at one of the eight rates of
// Core's tempo (Double held + scene button, or Device > MACHINE next to MORPH):
// its sequencer, its note repeat and its morph count its own ticks; a scene
// still lands on Core's bar (off NORMAL, through launch() on that bar), and a
// scene stored by holding its button keeps the RATE it was stored with.
// THE INSERT (core/Insert.hpp, 2026-10-25): one effect of the house on the
// master bus (foret::Engine::ins; one a track would be eight times the
// engines). Device > FX 2/3 INSERT (encoder 1 = the effect, 2 = MIX, 3 =
// POSITION, 4-8 = its main settings) and 3/3 INSERT 2 (all of them); Add
// Effect opens INSERT when an effect is chosen. PRE (the default): on the dry
// sum of the tracks, before the bus (the sends go to the echo and the reverb
// as they are; the glue and the tape take the insert's sound); POST: at the
// very end. Each scene's sound keeps it, the bank's kits too; a factory kit
// leaves it. The track outputs stay dry of it. None = the sound of before.
// THE TRACK INSERTS (2026-11-02): one more insert on each of the eight tracks
// (foret::Engine::trackIns), after the track's EQ and amp envelope, before
// its LEVEL, duck, PAN and sends; its own output takes it (the two sides
// summed: the jack is mono). A stereo effect makes the track stereo, PAN a
// balance. Device > FX 2/5 TRK INSERT and 3/5 TRK INSERT 2, of the selected
// track: the master's layout (encoder 1 = the effect, Shift = a family, 2 =
// MIX, 4-8 = its main settings; INSERT 2 = all of them), encoder 3 the SLOT
// A / B instead of a POSITION (one place). The header tells the two apart:
// "FX:MST INSERT" = the master bus, "FX:TRK INSERT" = the track (its number and
// name before it). (2026-11-04) The FX tab goes from the track to the master:
// 1/5 SENDS (the selected track's echo and reverb), 2/5 - 3/5 the track's
// insert, 4/5 - 5/5 the master's (they were 2/5 - 3/5, the track's 4/5 - 5/5);
// Add Effect opens the selected track's insert, FX 2/5 (it opened the track's
// when it had one, else the master's when it had one, else FX where it was). Kept with the track: the Undo, each scene's
// sound, the bank's kits, the patch (lines TINS / STINS of save()); a
// factory kit has none. The panel: the editor's FX tab of each track, and a
// right click on a strip's waveform (the menu of the effects).
// THE EDITOR OF THE PANEL (core/Editor.hpp, 26/10/2026, RACINE's way: the
// charter § 10): everything the Push sets, with the mouse on the panel. Its
// cells come from the same description as the jacks (describeControl ->
// editorBuild): the eight tabs of every track 1-8 (the elements; "the track
// chosen" of the jacks is no element: the selector is), the names the Push
// writes (the voice's own on SOURCE, the tracks' on KIT), LENGTH / Euclid /
// Rotate of each track, the insert and CV IN / CV OUT drawn by Core, the
// views (the filter and its envelope, the amp envelope, the LFO). The panel
// asks (core::EditorLink: a value, a lock of a step or the alternate sound of
// a track - lockStep = track * 256 + step, + 255 = its alternate sound -, the
// insert, an amount, a button of PanelAction, Undo, a scene); takeEditorAsks()
// does it on the audio thread, each with its Undo (a drag = one entry);
// publishEditor() shows the values, the page and the track the Push shows
// (the panel can follow), the locks. The panel's tab and track are its own:
// it never moves the Push.
// TUNE IN CORE'S KEY (Scale.hpp, 27/10/2026): Device > MACHINE 3/3 SCALE,
// encoder n = track n (right = ON, left = OFF; the panel's editor
// MACHINE:SCALE, a switch a track). OFF, the default (every factory kit,
// every patch of before): TUNE turns freely. ON: the track's TUNE steps
// through the notes of Core's key (root + mood) within what the voice
// reaches, and is shown as the note it settles at ("KICK  A1": the tail of
// the kick, after its sweep); the NOTE of a held step (a lock of TUNE), the
// alternate sound, Shift + the console and a LIVE encoder on TUNE step the
// same way. Core's key changes: the track keeps its degree (the root stays
// the root; the display says "KICK  A1 > C2" when it is the track shown).
// The pitch envelope, the LFO, the pressure and a MOD jack on TUNE still bend
// freely on top. A voice with no definite pitch (snares, hats, noises): the
// switch does nothing there ("--"); HANG, BOWL, KALIMBA are in the key
// already. The switch is the track's: in the patch, the Undo and the bank's
// kits; a factory kit turns it OFF; not in the scenes (a turn of it turns
// the TUNE of the scenes' sounds and of the eight patterns' locks with it, so
// that every scene plays the same notes).
// BY FAMILY (Families.hpp, 2026-11-03): Browse shows the kits a family a
// page (scene 1-8 = FOREST PSY ... INIT with the pattern, Shift + scene = the
// sound alone; encoder 2 = the next family); a turn of VOICE walks the
// voices family by family (KICK, SNARE/CLAP, HATS/CYMB, TOMS/CONGA, PERC,
// HAND DRUM, TONAL, SYNTH, NONE), Shift + VOICE on KIT the first of the next
// family; the bank's kits carry a family (bankFamily: the kit loaded last),
// the USER page is sorted by it (encoder 3 = the highlighted kit's family).
// THE SOUNDS BY INSTRUMENT (Sounds.hpp, 2026-11-03): Shift + Browse = the
// sounds of the selected track by what they are (KICK, CLAP, SNARE, CH, OH,
// CYMBAL ... twenty fine families): the kits' sounds, the bare voices, then
// his own (the bank's "SND" files); moving plays each on the track, Select /
// the button under it loads it (Undo), leaving gives the track back its own;
// User there = the track's sound saved alone (soundsEvent, drawSounds). A
// turn of VOICE walks the fine families in order (808 CH, 606 CH, 78 HAT,
// then the open hats).
// EMPTY AND BY MACHINE (2026-11-03, "vide"): the sounds by machine too (808,
// 909, CR-78, 606, SYNTH, ACOUSTIC, MINE; Shift + encoder 1 switches), EMPTY
// first of every list (the track silent); a new FORET (and Initialize)
// starts empty (startEmpty), a patch of before loads on the first kit as it
// always did (startLegacy, the module's fromJson).
// THE LIVE BATCH (2026-11-05, core/README_charte.md "Live rules"):
//   - The scene that plays tapped = nothing but the display ("S1 PLAYING
//     Shift=restart"); Shift + tap = from the top, as before. Held = its
//     sound stored there, by hand (before: nothing; its pattern is live).
//   - The scenes as stored by hand (sceneHand, sceneHandRate): a scene held,
//     Duplicate + scene; AUTO STORE never writes them. Select + scene = that
//     scene's sound as stored by hand, then there as a tap (Shift = now; the
//     scene that plays: at once), one entry of Undo ("S3 RELOADED");
//     reloadStoredScene() for Session. In the text (HRATES, HSOUND / HSP ...
//     where they differ from the scene's, HSAME, HNONE) and "handInserts";
//     a patch of before: the scenes as saved.
//   - A scene held + encoder 1 = NEXT, encoder 2 = TIMES of its chain.
//   - Shift + Accent held = FILL in every view (Clip only before); the rack
//     FILL (onRackFill: Session's Accent held) the same.
//   - The strip touched: line 4 = the ENERGY mode of each track, the row lit
//     where a track follows ENERGY; strip touched + a track's button = its
//     next mode (one entry of Undo).
//   - FX = the selected track (1/3 SENDS, 2/3 TRK INSERT, 3/3 TRK INSERT 2;
//     2026-11-05: 4/4 DYN, its sends to Core and its dynamics: dynPage()),
//     MACHINE = the bus (1/5 master, 2/5 echo and reverb, 3/5 MST INSERT,
//     4/5 MST INSERT 2, 5/5 SCALE): the flat pages of MOD and PAS two earlier.
//   - VOICE walks on past the last circuit voice of the family into the
//     family's samples and back (voiceIntoSamples).
//   - The sounds (Shift + Browse), by instrument: the four free pads after
//     the families = EMPTY, CIRCUITS, MINE, SAMPLES (jumps in the list).
#include "../../core/Quantum.hpp"
#include "../../core/Browse.hpp"
#include "../../core/RackXfade.hpp"  // (2026-11-05) wave 3: the rack crossfader
#include "../../core/Device.hpp"
#include "../../core/StylePages.hpp"  // (v1 coherence) Shift + New + arrows = the pages of styles
#include "../../core/Editor.hpp"
#ifdef PUSHRACK_APP
#include "../../core/AppInsert.hpp"
#endif
#include "../../core/Bars.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/LiveCore.hpp"  // (final) PendingMix: the mutes on the bar
#include "../../core/ModIn.hpp"
#include "../../core/MachineFreeze.hpp"  // (lot0212) FREEZE: the loop's length
#include "../../core/SharedFxPage.hpp"  // (dekel vue) the names of REVERB/ECHO/DUCK
#include "../../core/ModSpan.hpp"  // (r1, G1) FAMILY / VOICE: the span of before for the jacks
#include "../../core/Rate.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 scenes, the page of the rack on the buttons
#include "../../core/RecTake.hpp"  // (2026-11-22) RECORD into an empty pattern: its length to the bar
#include "../../core/Sidechain.hpp"
#include "../../core/SpscQueue.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../../core/Doze.hpp"  // (v10) the engine asleep, stopped and silent
#include "../../core/UserBank.hpp"
#include "../../push/Push1.hpp"
#include "Engine.hpp"
#include "Families.hpp"
#include "Gen.hpp"
#include "GenSound.hpp"  // (ultime) GEN of the sound
#include "GenLevel.hpp"  // (2026-11-17) the loudness of what GEN drew, matched as it plays
#include "Mutate.hpp"
#include "../../core/SceneLevel.hpp"  // (r4, live) GEN and MUTATE keep the scene's level
#include "AutoFill.hpp"  // (lot2012 foret2) AUTO FILL
#include "Breaks.hpp"  // (sons2, breaks) a break on a track: GEN, MUTATE, as played
#include "Kits.hpp"
#include "Samples.hpp"
#include "Sounds.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace pushforet {

using namespace foret;
using push::PushColor;

/// What the module tells the surface at each call.
struct Context {
	bool running = false;
	bool shift = false;
	float swing = 0.f;
	float bpm = 120.f;
	acoustic::Key key;  // Core's root and mood: HANG, BOWL, KALIMBA play in it, TABLA NA on its root
};

enum Mode { MODE_STEP, MODE_PLAY, MODE_MIX, kModes };  // saved: Clip, Note, Track
/// A scene button held this long stores the pattern on the pads there.
constexpr float kStoreSeconds = core::kSceneStoreSeconds;  // a scene button held this long stores
/// The row above the pads while a step is held: the common one
/// (core::kRowHeld: COND <, COND >, PROB <, PROB >, RATCH <, RATCH >, EARLY, LATE).
enum StepButton {
	SB_COND_DOWN = core::ROW_COND_BACK, SB_COND_UP = core::ROW_COND_NEXT, SB_PROB_DOWN = core::ROW_PROB_DOWN,
	SB_PROB_UP = core::ROW_PROB_UP, SB_RATCH_DOWN = core::ROW_RATCH_DOWN, SB_RATCH_UP = core::ROW_RATCH_UP,
	SB_EARLY = core::ROW_EARLY, SB_LATE = core::ROW_LATE
};
/// The row above the pads in Clip with no step held: PAGE <, PAGE >, LEN -,
/// LEN + (core::kRowFree), then FORET's four tools.
enum ClipTool { CT_EUCLID = core::ROW_TOOL1, CT_ROTATE, CT_DOUBLE, CT_FILL };
constexpr const char* kClipRowNames[push::kRowButtons] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "EUCLID", "ROTATE", "LEN x2", "FILL"};
/// The velocity of the repeated hits (Play, row 2 on the right).
enum RepeatVel { RV_PAD, RV_PRESSURE, RV_RISE, RV_FALL, kRepeatVels };

constexpr int kWindow = core::kStepsPerPage;  // steps on the pads (rows 8-5)
constexpr int kRowWindow = 4;      // the lowest of the four step rows
// Clip, rows 4-1 (row 0 = the bottom): the tracks, a column each. The bottom
// two as in the console of Track (mute, solo), then play / select, and the
// alternate sound above it as in Note.
constexpr int kRowAlt = 3, kRowSelect = 2, kRowSolo = 1, kRowMute = 0;
// (Before the charter row 4 was the eight groups of eight steps: PAGE < > of
// the row above the pads took their place.)
/// LEN - / LEN + with Shift: this many steps.
constexpr int kLenShift = 16;
/// Undo: the gesture ids of the encoders (core::UndoStack::keepGesture), one
/// per target, so that another target is another entry.
enum GestureId { G_PARAM = 0, G_LOCK = 200, G_ALT = 300, G_ATTR = 400, G_CONSOLE = 500, G_LEVEL = 600, G_TRACK = 700, G_PAGE = 1000, G_PANEL = 1300, G_MOD = 1400, G_LIVE = 2000, G_GEN = 2500, G_TRKINS = 3000,
	G_CHAINHELD = 3100, G_JEU = 3200, G_LOCKCOND = 3300, G_ALL = 3400 };  // (lot 1412, condverrou) Fixed Length + a step held + an encoder  // (v2 styles rythme) JEU: a track pad held in Note + an encoder  // (2026-11-05) a scene held + encoders 1-2
// (2026-11-05, merge) G_PANEL 1200 -> 1300: KIT is flat page 25 now (G_PAGE + 25 * 8 = 1200). Not saved.
constexpr int kGhostVelocity = 40;
/// The velocity a step gets from Accent while it is held (and back).
constexpr int kAccentVelocity = 127;
/// A step held this long is looked at, not toggled. TODO(verify): on the pads.
constexpr float kHoldSeconds = 0.3f;
/// The extra sound of a page-1 encoder: the track's length (not a Rack param).
constexpr int kEncLength = 100;
/// (2026-11-03) FAMILY, next to VOICE on page 1 (encoder 8, LENGTH before):
/// the fine family of the track's voice (Families.hpp), no param of its own.
constexpr int kEncFamily = 101;
constexpr int kVoiceEncoders = 4;  // page 1: the voice's first four controls, then LEVEL PAN VOICE FAMILY

const PushColor kTrackHue[kTracks] = {
	PushColor::Amber, PushColor::Yellow, PushColor::Lime, PushColor::Green,
	PushColor::Spring, PushColor::Turquoise, PushColor::Sky, PushColor::Orchid,
};
/// The hue a p-locked step takes: the turn of every machine (core::lockHue).
inline PushColor lockHue(PushColor hue) { return core::lockHue(hue); }
/// The colour of a step that is on: brightness follows its velocity.
inline PushColor velocityShade(PushColor hue, int vel) {
	return vel >= 110 ? push::light(hue) : vel >= 56 ? hue : push::dim(hue);
}

/// The pad of a step in the window (row, col), and back.
constexpr int windowRow(int i) { return 7 - (i % kWindow) / 8; }
constexpr int windowStep(int row, int col, int page) { return page * kWindow + (7 - row) * 8 + col; }

/// The note-repeat rates on the right of Play (core::kRepeatRateTicks).
constexpr int rateAt(int row, int col) { return (1 - row) * 4 + col - 4; }
constexpr int kRepeatTicks[8] = {24, 16, 12, 8, 6, 4, 3, 2};
constexpr const char* kRepeatNames[8] = {"1/4", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/32t"};
constexpr const char* kRepeatVelNames[kRepeatVels] = {"PAD", "PRESSURE", "RISE", "FALL"};
constexpr const char* kModeNames[kModes] = {"STEP", "PLAY", "MIX"};
/// The modes under the names of the charter (the header): Clip, Note, Track.
constexpr const char* kModeWhere[kModes] = {"CLIP", "NOTE", "TRACK"};
/// Track (the console): rows 3-8 a fader of six notches (row 2 up to row 7,
/// 0.8 = unity); the pad of the level there again = 0 (the zero).
constexpr int kFaderRow = 2, kFaderNotches = 6;
constexpr float kFaderLevels[kFaderNotches] = {0.2f, 0.35f, 0.5f, 0.65f, 0.8f, 1.f};
/// Shift held in Track: each column is the pan, eight notches with the centre
/// (row 5 from the bottom: zero) - hard left at the bottom, hard right at the top.
constexpr float kPanNotches[8] = {0.f, 0.125f, 0.25f, 0.375f, 0.5f, 0.666f, 0.833f, 1.f};

/// The eight tabs of Device (core/Tabs.hpp): SOURCE 1/2 is the page of the
/// encoders (the voice's first four controls, LEVEL, PAN, VOICE, LENGTH),
/// SOURCE 2/2 the voice's other controls and the pitch envelope; MOD 2/4 the
/// pressure, 3/4 CV IN and 4/4 CV OUT (the assignable jacks, core/ModIn.hpp:
/// drawn by the surface, no page of device::kPages); FX 2/5 TRK INSERT and
/// 3/5 TRK INSERT 2 (the selected track's, 2026-11-02), 4/5 MST INSERT and 5/5
/// MST INSERT 2 (the insert of the master bus, core/Insert.hpp; both drawn by
/// the surface; the track's first since 2026-11-04); MACHINE 2/3 the echo and the reverb, 3/3 SCALE (the eight
/// tracks in Core's key, drawn by the surface: scalePage()); "+" is KIT, the eight
/// voices. PAS 1/3 the track's length, Euclid, rotation and ENERGY mode, 2/3
/// EUCLIDE (the Euclid's eight settings), 3/3 GEN (the generator's, the
/// machine's: 26/10/2026, sub-pages added at the end of PAS). MACHINE 3/3
/// SCALE (27/10/2026): the eight tracks in Core's key or not. Flat page p
/// (1..23) is place device::pageIndex(p) + 1 of device::kPageTab
/// (device::flatPage back); MACHINE 3/3 is no place of it (scalePage()).
/// (2026-11-04) PAS 4/5 CLIP and 5/5 STEP: what left the row of Clip, drawn
/// by the surface (no place of kPageTab either): clipPasTurn(), stepPasTurn().
/// (2026-11-04) PAS 6/6 CHAIN: the chain of the scene that plays (Next,
/// Times; core/SceneChain.hpp), a page of the surface too (chainPage()), after
/// CLIP and STEP: PAS 1/6..5/6 keep their places, MACHINE and KIT come one later.
/// (2026-11-05, live batch: FX = the track, MACHINE = the bus) FX has three
/// sub-pages, the selected track's: 1/3 SENDS, 2/3 TRK INSERT, 3/3 TRK
/// INSERT 2; MACHINE five, the master bus: 1/5 master (MORPH, RATE, ENERGY,
/// glue, tape, side chain), 2/5 the echo and the reverb, 3/5 MST INSERT, 4/5
/// MST INSERT 2, 5/5 SCALE. The flat pages of MOD and PAS come two earlier
/// (MOD 8-11, PAS 12-17), MACHINE 18-22; SOURCE, FILTRE, AMPLI, the track's
/// inserts, SCALE (22) and KIT (23) stay where they were. (Not saved: only
/// the tests know the numbers.)
/// (2026-11-05, sound batch) FX 4/4 DYN: the selected track's SEND A / SEND B
/// to Core's shared reverb and echo, and the detail of its dynamics (DUCK,
/// GATE) and of the bus glue (foret/Dynamics.hpp): a page of the surface
/// (dynPage()), after the track's insert. MOD, PAS, MACHINE and KIT come one
/// later (DP_CVIN 10 -> 11 ...).
/// (2026-11-05, son) MACHINE 6/6 ECHO+RVB, after SCALE: KIT one later again.
/// (final) The options of the final phase (Surface::finalOpts): on for a new
/// FORET, off for a patch saved before them (its sound and its gestures as
/// they were). In the patch: the line FINAL of save().
enum FinalOpt {
	FO_CLIP = 1,     // the bus clip with a linear zone (Engine::kneeClip)
	FO_GHOST = 2,    // the side chain goes on while its track is muted
	FO_MUTEBAR = 4,  // a mute / solo asked while the clock runs lands on the bar; scenes keep the mutes
	FO_STRIP = 8,    // the strip takes ENERGY only once the finger passes it
	FO_GUARD = 16,   // VOICE / FAMILY of Note load when the encoder is let go
	FO_ALL = 31,     // what a new FORET started with ((corr rythme, C14) now FO_ALL | FO_TAIL, startEmpty)
	FO_TAIL = 32,    // a mute lets the tail ring (no new hit) instead of closing in 5 ms: off unless asked
	FO_LEVELS = 64,  // (lot 25) each voice at the level of its family (VoiceLevels.hpp); the kits and the sounds loaded keep theirs
	FO_VTONE = 128,  // (lot 25) VEL>TONE at 30 % on a track where nobody set it (0 on the circuits of the 808 and the 606)
	FO_MASK = 255
};
constexpr int kFinalOpts = 8;
constexpr const char* kFinalKeys[kFinalOpts] = {"clip", "ghost", "mbar", "strip", "guard", "tail", "levels", "vtone"};
/// (final) PAS folds from six sub-pages to four: CLIP went (PAGE = the arrows,
/// LEN / EUCLID / ROTATE = PAS 1/4, LEN x2 = Fixed Length + Double, its FILL
/// latch = PAS 1/4 encoder 7) and CHAIN went into PAS 1/4 (encoders 5-6).
/// MACHINE: ECHO+RVB (the detail) comes right after the echo and the reverb
/// (3/6), then MST INSERT (4/6, 5/6), SCALE (6/6). Every control keeps its
/// param (locks, MOD targets, automation, LIVE are by param or key, never by
/// page): only the flat numbers below moved (not saved).
/// (ultime, 2026-11-13) FX 5/5 SEND/DUCK, the last of FX (the common page of
/// releve_jeu.md B.3: Send A, Send B, Duck Src, Depth, Attack, Hold, Release,
/// Curve; the settings of DYN shown again, the same keys): every page after
/// it one later. PAS 2/4 is GEN now, 3/4 EUCLIDE (the place of GEN on every
/// machine: the second sub-page of PAS). Not saved: only the code and the
/// tests know the numbers.
/// (dekel fx2, 2026-11-17) FORET's own echo and reverb leave MACHINE (2/6 and
/// 3/6 ECHO+RVB) for FX, where the other machines have theirs (CANOPEE: just
/// before SEND/DUCK): FX 5/7 OWN ECHO (E.Time E.Fbk E.Tone E.Level, then
/// Ec HiCut Ec LoCut Ec Ping, FX Duck), FX 6/7 OWN VERB (R.Size R.Tone
/// R.Level Rv Pre Rv Damp), FX 7/7 REVERB/ECHO/DUCK (Core's) the last of FX
/// still. MACHINE has four sub-pages: 1/4 the bus, 2/4-3/4 MST INSERT, 4/4
/// SCALE. MOD and PAS come one later, MACHINE's inserts, SCALE and KIT stay.
/// The same params and keys (locks, MOD targets, automation by param or key).
/// (v3 couches) KIT 2/3 COUCHES S and 3/3 COUCHES M: the layers of the selected
/// track (Layers.hpp), pages of the surface after KIT (flat 25, 26): nothing before moves.
/// (corrjeu) PAS 5/5 EUCLID 2, after STEP: MACHINE and KIT come one later.
/// (lot 7) AMPLI 2/2: the track's other envelopes (the filter's, the pitch's, the layers'
/// decays), the same settings as on FILTRE, SOURCE 2/2 and KIT: FX and what follows one later.
constexpr core::TabSet kTabs = {{2, 1, 3, 7, 4, 5, 4, 3}, "KIT"};
constexpr int DP_LAYS = 28, DP_LAYM = 29;
constexpr int kDevPages = 29;  // (final) 25 -> 23: PAS 6 -> 4; (ultime) 24: FX 5/5; (fx2) 24: FX 7, MACHINE 4
/// FX 2/3 and 3/3 (2026-11-02): the sub-pages of the selected track's insert
/// (they were 4/5 and 5/5 until 2026-11-04: the track before the master).
constexpr int DP_TINSERT = 8, DP_TINSERT2 = 9;
/// (2026-11-23, v1 drives) AMPLI, its single page (SOURCE 1/2, 2/2, FILTRE before it).
constexpr int DP_AMPLI = 4, DP_AMPENV = 5, DP_DIRT = 6;
constexpr int kDirtAt[push::kEncoders] = {DI_FOLD, DI_SYM, DI_LEVEL, DI_VEL, DI_TYPE, DI_PLACE, -1, DI_DPLACE};
/// FX 4/4 DYN (2026-11-05).
constexpr int DP_TDYN = 10;
/// (fx2) FX 5/7 OWN ECHO and 6/7 OWN VERB: FORET's own (MACHINE 2/6, 3/6 before).
constexpr int DP_OWNECHO = 11, DP_OWNVERB = 12;
/// (ultime) FX 5/5 SEND/DUCK (sendDuckPage()); (fx2) FX 7/7, still the last of FX.
constexpr int DP_TSEND = 13;
/// MACHINE 3/5 and 4/5 (2026-11-05; FX 4/5 and 5/5 before, 2/5 and 3/5 until
/// 2026-11-04): the sub-pages of the insert of the master bus (MST INSERT).
constexpr int DP_INSERT = 24, DP_INSERT2 = 25;  // (final) MACHINE 4/6, 5/6; (fx2) 2/4, 3/4
/// MOD 3/4 and 4/4: the sub-pages of the assignable jacks.
constexpr int DP_CVIN = 16, DP_CVOUT = 17;  // (fx2) 12, 13 before
/// PAS 1/6, 2/6 EUCLIDE and 3/6 GEN.
constexpr int DP_PAS = 18, DP_GEN = 19, DP_EUCLID = 20;  // (ultime) GEN 2/4, EUCLIDE 3/4; (fx2) 14-16 before
/// PAS 4/4 STEP (the held steps' attributes, NOTE ... SLIDE; 5/6 before the final phase).
constexpr int DP_STEPT = 21;  // (fx2) 17 before
/// (corrjeu) PAS 5/5: the second Euclid of the track.
constexpr int DP_EUCLID2 = 22;
/// MACHINE 3/3 SCALE (27/10/2026): the eight tracks' TUNE in Core's key or
/// free (Scale.hpp); a page of its own (device::scalePage), no place of
/// device::kPages.
constexpr int DP_SCALE = 26;  // (final) MACHINE 6/6; (fx2) 4/4
/// (2026-11-05, son) MACHINE 6/6 ECHO+RVB: the detail of the bus's echo and
/// reverb (Ec HiCut, Ec LoCut, Ec Ping, Rv Pre, Rv Damp; kSpaceDetails); a
/// page of the surface (device::spacePage), after SCALE: KIT comes one later.
/// (fx2) No page of its own any more: the echo's detail is on FX 5/7 OWN ECHO
/// (encoders 5-7), the reverb's on FX 6/7 OWN VERB (4-5), pages of kPages.
/// MACHINE 1/4 the bus.
constexpr int DP_MACHINE = 23;

// --- the assignable jacks (core/ModIn.hpp, 25/10/2026) ----------------------------------
/// The MOD targets "the track chosen" (prefix "*") are this code + a sound
/// index (kSoundParams): resolved to the selected track's param at each
/// sample. The same code as device::kTrack (the pages' "selected track").
constexpr int kModChosen = kParams;
/// The CV OUT sources of FORET's own, after LFO (the selected track's),
/// ENERGY and MORPH (a scene morphing in, 0 V at rest).
enum CvNaturalId { CVN_KICK, CVN_TRIG, CVN_ACCENT, CVN_ENV, CVN_COUNT };
constexpr core::CvNatural kCvNaturals[CVN_COUNT] = {
	{"@KICK", "KICK ENV", core::CV_UNI},  // the side chain FORET publishes (kickEnvelope())
	{"@TRIG", "TRIG", core::CV_GATE},     // the hits of the selected track, 1 ms
	{"@ACCENT", "ACCENT", core::CV_GATE}, // an accented hit (velocity >= 110) on any track, 1 ms
	{"@ENV", "TRK ENV", core::CV_UNI},    // the selected track as it sounds (its meter, 0..5 V of the track = 0..10 V)
};
/// A hit this hard is an accent for CV OUT (velocity 110 of 127).
constexpr float kAccentHit = 110.f / 127.f;
/// The table of what a MOD jack can aim at (defined after device::).
inline const core::ModTable& modTable();
/// (2026-11-03) The LIVE page's table: modTable(), the same indices, then the
/// dose (MIX) of each track's insert, a setting of LIVE only (no MOD jack, no
/// CV OUT, not in the editor's cells): ref kLiveDose + the track. Page 2 of
/// Core's deck defaults to the eight track LEVELs (liveDefaults()).
inline const core::ModTable& liveTable();
constexpr int kLiveDose = 1 << 20;
/// (ultime, 2026-11-13) MOD targets beyond the params (foret::ModExt): each
/// track's SEND A / SEND B and its insert's five main settings ("3_senda",
/// "3_ins4"), the sends of the track chosen ("*_senda"), and each track's
/// insert dose ("3_insdose": the LIVE page's ref, kLiveDose + the track, a MOD
/// target now too). `played` carries them after the params (kModValues).
constexpr int kExtRef = 1 << 19;             // + a ModExt index
constexpr int kExtChosen = kExtRef + 4096;   // + 0 SEND A, 1 SEND B of the track chosen
constexpr int kModValues = kParams + kModExt;

struct Surface;
namespace device {
/// Encoder `enc` turned on the page up (Surface::devPage).
inline void pageTurn(Surface& s, int enc, int delta);
/// Lines 2-3 of the page up.
inline void drawPage(const Surface& s, core::Canvas& cv);
/// The Rack param encoder `enc` turns on the page up, -1 = none (a lock, a setting).
inline int pageTarget(const Surface& s, int enc);
/// The control of the page up under encoder `enc` as the page names it (a
/// Rack param, kTrack + a sound index, a sequencer setting), -1 = none.
inline int pageControl(const Surface& s, int enc);
/// (lot 1412, condverrou) The lock id encoder `enc` of the page up reaches with
/// steps held (a sound param, SEND A / B), -1 = none.
inline int pageLock(const Surface& s, int enc);
/// The range of a Rack param of the module.
inline void rackRange(int id, float& lo, float& hi);
/// (ultime) 0 for SEND A, 1 for SEND B (a code of DYN or SEND/DUCK), -1 for anything else.
inline int sendOfCode(int id);
}  // namespace device

/// A value of 0..1 in percent, "*" before it when a step locks it.
/// (corr2 surface, S13 / G22, T9) one notation: "27%" (was a bar of four and the 0-100
/// number, "|...  27", glued two by two on NOTE / CLIP).
inline void barValue(char* out, size_t size, float v, bool locked) {
	std::snprintf(out, size, "%s%d%%", locked ? "*" : "", static_cast<int>(std::lround(v * 100.f)));
}
inline void panValue(char* out, size_t size, float pan, bool locked) {
	int p = static_cast<int>(std::lround((pan - 0.5f) * 200.f));
	if (p == 0)
		std::snprintf(out, size, "%sC", locked ? "*" : "");
	else
		std::snprintf(out, size, "%s%c%d", locked ? "*" : "", p < 0 ? 'L' : 'R', p < 0 ? -p : p);
}

/// A request of the Rack panel (facades/ForetFacade.hpp): the mouse edits
/// what a gesture of the Push edits, never from the UI thread itself. The
/// panel pushes these into Surface::panelAsks; the audio thread takes them
/// (Surface::panelAsk) with the same Undo entries as the Push's gestures.
enum PanelKind : uint8_t {
	PK_SELECT,     // the track
	PK_STEP,       // a click on a step: on at 100 / off (the Push's tap)
	PK_SOFT,       // Shift + click: soft (40) / back to 100 (Shift + step)
	PK_VEL,        // a = the velocity, 1..127 (the step turns on); PK_VEL, PK_PROB with shift: the same drag goes on
	PK_VEL_NUDGE,  // the wheel over a step that is on: a = how much
	PK_ACCENT,     // the step's accent: 127 / back to 100 (Accent + step)
	PK_PROB,       // a = percent
	PK_COND,       // a = a condition (foret::Cond, COND_RATIO + n for A:B)
	PK_RATCH,      // a = hits in the step (1 2 3 4 6 8)
	PK_MICRO,      // a = micro-timing, -kMicroMax..+kMicroMax (1/24 of a step)
	PK_LOCK_OFF,   // a = the sound param of the lock to take off, -1 = every lock
	PK_CLEAR,      // the step back to empty (Delete + step)
	PK_LAST,       // the track's last step (Fixed Length + step)
	PK_TOOL,       // a = a button of the row above the pads in Clip (kClipRowNames), shift
	PK_FILL,       // a = 1: FILL held, 0: let go
	PK_MUTE,
	PK_SOLO,
	PK_VOICE,      // a = the voice of the track
	PK_UNDO,       // a = 1: redo
	// The sounds by instrument (Sounds.hpp, 2026-11-03):
	PK_SOUND,      // a = a sound of the library (soundLibrary().item[a]) loaded on the track
	PK_SOUND_USER, // a = a file of the bank (his sound) loaded on the track
	PK_SOUND_SAVE, // the track's sound saved alone into the bank (the module saves)
	PK_SOUND_EMPTY,  // (2026-11-03, "vide") EMPTY on the track: silent, the NONE voice at its init values
	PK_SAMPLE,     // (2026-11-04) a = a sample loaded by the panel (an id of Samples.hpp's pool) on the track
	PK_KEYFIT,     // (lot1512 liste, 19) the track's sample tuned into Core's key (its key found at the load)
	// (souris) The grid of the eight tracks (app/ui/Notes.cpp).
	PK_GROUP,      // a = 1: what follows is one entry of the Undo, up to a = 0 (a stroke of the mouse)
	PK_GRAB,       // the eight tracks as they are, kept for PK_PUT with shift (Ctrl + C)
	PK_PUT,        // the step becomes the step a = track * 128 + step of the group's start (shift: of PK_GRAB)
	PK_PAINT,      // a = 0: off, else on at that velocity (its locks and the rest of it stay)
	PK_AUTOFILL,   // a = AUTO FILL (AutoFill.hpp), as Shift + encoder 7 of SEQ 1/5
	PK_COPY,       // (28/12) the step becomes a copy of step a = track * 128 + step (Duplicate + a step + another)
};
struct PanelAsk {
	uint8_t kind = PK_SELECT;
	int8_t track = 0;
	int8_t step = -1;
	bool shift = false;
	int16_t a = 0;
};
/// How far a notch of the wheel moves a velocity (Shift: 1).
constexpr int kWheelVelocity = 5;

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") ---------------
/// The refs of the editor: the 400 params (their ids), then the settings of a
/// track's sequencer that are no param (LENGTH, Euclid, Rotate; since
/// 26/10/2026 the ENERGY mode and the page EUCLIDE), then the eight of the
/// page GEN (the machine's). Not saved: refs may move.
enum EditExtra { EX_LENGTH, EX_PULSES, EX_ROTATE, EX_EMODE, EX_ACCP, EX_ACCROT, EX_EPROB, EX_EVEL, EX_FILLP, EX_E2PUL, EX_E2ROT, EX_E2MODE, EX_COUNT };
constexpr int kEditExtra = kParams;
/// The page GEN: STYLE DENSITY SWING GHOSTS FILLS COMPLEX MUTATE KEEP.
/// (ultime) GC_TARGET after them (NOTES / SOUND / ALL): the page shows 1 Style,
/// 2 Density, 3-6 Swing Ghosts Fills Complex, 7 Target, 8 Mutate; KEEP is row
/// 8 of the pads (it left encoder 8).
enum GenControl { GC_STYLE, GC_DENSITY, GC_SWING, GC_GHOSTS, GC_FILLS, GC_COMPLEX, GC_MUTATE, GC_KEEP, GC_TARGET, GC_COUNT };
constexpr const char* kGenNames[GC_COUNT] = {"Style", "Density", "Swing", "Ghosts", "Fills", "Complex", "Mutate", "Keep", "Target"};
constexpr const char* kGenKeys[GC_COUNT] = {"gen_style", "gen_density", "gen_swing", "gen_ghosts", "gen_fills", "gen_complex", "gen_mutate", "gen_keep", "gen_target"};
constexpr int kEditGen = kEditExtra + kTracks * EX_COUNT;
/// MACHINE:SCALE, the switch of each track (27/10/2026).
constexpr int kEditScale = kEditGen + GC_COUNT;
constexpr int kEditRefs = kEditScale + kTracks;
constexpr int editExtraRef(int track, int x) { return kEditExtra + track * EX_COUNT + x; }
static_assert(kEditRefs <= core::kEditValuesMax, "the refs of the editor fit");
/// PAS: AUTO STORE of the scenes, the machine's (27/10/2026): after the others.
constexpr int kEditAutoStore = kEditRefs;
static_assert(kEditAutoStore < core::kEditValuesMax, "the ref of AUTO STORE fits");
/// SOURCE 1/2, encoder 8: FAMILY of each track (2026-11-03), its place in
/// Families.hpp's list (0 = EMPTY); no param: setting it sets VOICE.
constexpr int kEditFamily = kEditAutoStore + 1;
static_assert(kEditFamily + kTracks <= core::kEditValuesMax, "the refs of FAMILY fit");
/// (2026-11-04) PAS 6/6 CHAIN: Next (0 = none, 1..8) and Times of the scene that plays.
constexpr int kEditChainNext = kEditFamily + kTracks, kEditChainTimes = kEditChainNext + 1;
static_assert(kEditChainTimes < core::kEditValuesMax, "the refs of CHAIN fit");
/// (2026-11-05) FX 4/4 DYN: the section shown, each track's DynSlots, the bus glue's GlueSlots.
constexpr int kEditDynSec = kEditChainTimes + 1;
constexpr int kEditDyn = kEditDynSec + 1;
constexpr int kEditDynGlue = kEditDyn + kTracks * DS_COUNT;
static_assert(kEditDynGlue + GS_COUNT <= core::kEditValuesMax, "the refs of DYN fit");
/// (2026-11-05, son) MACHINE 6/6 ECHO+RVB: the detail of the echo and the reverb.
constexpr int kEditSpace = kEditDynGlue + GS_COUNT;
static_assert(kEditSpace + kSpaceDetails <= core::kEditValuesMax, "the refs of ECHO+RVB fit");
/// (final) PAS 1/4, encoder 7: FILL latched.
constexpr int kEditFillLatch = kEditSpace + kSpaceDetails;
static_assert(kEditFillLatch < core::kEditValuesMax, "the ref of FILL fits");
/// (reanalyse 4, manques) PAS 3/4 EUCLIDE encoder 3: the SPEED of each track.
constexpr int kEditSpeed = kEditFillLatch + 1;
static_assert(kEditSpeed + kTracks <= core::kEditValuesMax, "the refs of SPEED fit");
/// (2026-11-23, v1 drives) AMPLI encoder 8: the TYPE of each track's DRIVE.
constexpr int kEditDType = kEditSpeed + kTracks;
static_assert(kEditDType + kTracks <= core::kEditValuesMax, "the refs of TYPE fit");
/// (v3 couches) KIT 2/3, 3/3: the layers of each track (track * LY_COUNT + LayerVal).
constexpr int kEditLayer = kEditDType + kTracks;
static_assert(kEditLayer + kTracks * LY_COUNT <= core::kEditValuesMax, "the refs of the layers fit");
/// (corr2 rythme, R2) FX 6/7 encoder 8: MUTE TAIL, the machine's.
constexpr int kEditMuteTail = kEditLayer + kTracks * LY_COUNT;
static_assert(kEditMuteTail < core::kEditValuesMax, "the ref of MUTE TAIL fits");
/// (lot1512 son, 3-4) KIT 2/3 encoders 6-8: LEN and CLICK of each track, K.BASS (the machine's).
constexpr int kEditKLen = kEditMuteTail + 1;
constexpr int kEditKClick = kEditKLen + kTracks;
constexpr int kEditKBass = kEditKClick + kTracks;
static_assert(kEditKBass < core::kEditValuesMax, "the refs of LEN, CLICK, K.BASS fit");
/// (lot 25) MOD 2/4 encoder 3: VEL>TONE of each track.
constexpr int kEditVTone = kEditKBass + 1;
static_assert(kEditVTone + kTracks <= core::kEditValuesMax, "the refs of VEL>TONE fit");
/// (29/12) The panel's: the place of each track's DRIVE and its FOLD (track * DI_COUNT + DirtVal, Dirt.hpp).
constexpr int kEditDirt = kEditVTone + kTracks;
static_assert(kEditDirt + kTracks * DI_COUNT <= core::kEditValuesMax, "the refs of the fold fit");
// Mouse controls after all saved editor refs. No Push encoder is reassigned.
enum LaneControl { LC_KEEP, LC_DENSITY, LC_LIBERTY, LC_TARGET, LC_COUNT };
constexpr int kEditLane = kEditDirt + kTracks * DI_COUNT;
static_assert(kEditLane + kTracks * LC_COUNT <= core::kEditValuesMax, "GEN lanes fit");
/// EditorLink::lockStep on FORET: which locks the panel edits. A step of a
/// track (track * 256 + step), or the alternate sound of a track (+ 255).
constexpr int kAltLock = 255;
/// (lot 1212, longueurs) A bit per step, 128 of them (a uint64_t held 64): the steps under a finger.
struct StepBits {
	uint64_t w[2] = {};
	explicit operator bool() const { return (w[0] | w[1]) != 0; }
	bool has(int i) const { return i >= 0 && i < 128 && ((w[i >> 6] >> (i & 63)) & 1ull); }
	void set(int i) {
		if (i >= 0 && i < 128)
			w[i >> 6] |= 1ull << (i & 63);
	}
	void reset(int i) {
		if (i >= 0 && i < 128)
			w[i >> 6] &= ~(1ull << (i & 63));
	}
	StepBits& operator=(uint64_t v) {  // held = 0, or the first 64 steps (as the uint64_t of before)
		w[0] = v;
		w[1] = 0;
		return *this;
	}
	bool operator==(uint64_t v) const { return w[0] == v && w[1] == 0; }
	bool operator!=(uint64_t v) const { return !(*this == v); }
};
static_assert(kSteps <= 128, "StepBits holds 128 steps");
constexpr int editLockKey(int track, int step) { return track * 256 + step; }
/// The buttons of the panel's editor (core::EditorLink::act): what the Push
/// does by a button on FORET and no encoder turns (the tools of the row of
/// Clip, mute and solo are the sequencer's on the panel already).
enum PanelAction {
	PA_DOUBLE,       // Double: every track twice
	PA_QUANTIZE,     // Quantize: the micro-timing of track `arg` to 0
	PA_KIT,          // Browse: factory kit `arg` with its pattern (+ kKits: the sound only)
	PA_USER_SAVE,    // User: save (the module does it: Surface::userSaveAsked)
	PA_TRACK_CLEAR,  // Delete + a track pad: track `arg` cleared
	PA_TRACK_COPY,   // Duplicate + a track pad: track arg / 8 copied over track arg % 8
	PA_GEN,          // Shift + New: GEN, a new pattern on the tracks not kept (arg >= 0: in style `arg` first)
	PA_MUTATE,       // New: MUTATE the tracks not kept
	PA_GEN_KEEP,     // KEEP of track `arg` on / off (row 8 on the page GEN)
	// (2026-11-03) MUTATE anchored (Mutate.hpp)
	PA_ANCHOR,       // Delete + New: back to the anchor
	PA_MUTATE_KIND,  // Shift + New + a pad of row 2: a mutation of kind `arg` (MutKind)
	PA_GEN_ONE,
	PA_COUNT
};

/// What the panel shows, written by the audio thread (publish()).
struct Shown {
#ifdef PUSHRACK_APP
	std::atomic<int> fileId[kTracks], fileGroup[kTracks], syncFlags[kTracks];
#endif
	std::atomic<int> track{0}, mode{MODE_STEP}, pattern{0}, queued{-1}, page{0}, held{-1};
	std::atomic<int> length{16}, playStep{-1};
	std::atomic<uint8_t> cell[kSteps];  // bit 0-1: velocity (0 off, 1-3), 2 locked, 3 conditional
	std::atomic<uint8_t> cellVel[kSteps], cellProb[kSteps];  // (souris) of the same steps: 1-127, percent
	std::atomic<uint8_t> muted{0}, soloed{0};
	std::atomic<uint32_t> used{0};  // (patterns32) the 32 scenes
	std::atomic<float> meter[kTracks];
	std::atomic<float> flash[kTracks];
	std::atomic<bool> running{false}, fill{false}, record{false};
	std::atomic<float> morph{1.f};  // how far the scene morph has gone (1 = none)
	std::atomic<int> voice[kTracks]{};
	std::atomic<uint64_t> name[kTracks];  // eight characters of the track's name
	// The eight tracks at once (the panel's overview): their cells (as cell),
	// their lengths, the step each one plays (-1 = none).
	std::atomic<uint8_t> all[kTracks][kSteps];
	std::atomic<int> lengths[kTracks], playing[kTracks];
	std::atomic<int> pulses{0}, rotate{0};  // the selected track's Euclid
	std::atomic<bool> follow{true}, canUndo{false}, canRedo{false}, fillHeld{false};
	// The step under the mouse (the panel sets peekAsk = track * 256 + step;
	// publish() copies that step and then sets peekAt to the same key).
	std::atomic<int> peekAsk{-1}, peekAt{-1};
	std::atomic<int> peekOn{0}, peekVel{0}, peekProb{0}, peekCond{0}, peekRatch{1}, peekMicro{0}, peekLocks{0};
	std::atomic<int> peekLockId[kStepLocks];
	std::atomic<float> peekLockValue[kStepLocks];
	// TUNE in Core's key (Scale.hpp): the tracks ON, and Core's key packed
	// (root 4 bits, size 4 bits, then 4 bits a degree: 56 bits for twelve), for the panel's notes.
	std::atomic<uint8_t> scaleMask{0};
	std::atomic<uint64_t> key{0};
	std::atomic<int> dynSection{0};  // (2026-11-05) FX 4/4 DYN: the section shown (the panel's names follow)
	static uint64_t packKey(const acoustic::Key& k) {
		uint64_t v = static_cast<uint64_t>(k.root & 15) | (static_cast<uint64_t>(k.size & 15) << 4);
		for (int i = 0; i < acoustic::Key::kMax; i++)
			v |= static_cast<uint64_t>(k.semis[i] & 15) << (8 + 4 * i);
		return v;
	}
	acoustic::Key keyNow() const {
		uint64_t v = key.load(std::memory_order_relaxed);
		acoustic::Key k;
		if (!v)
			return k;
		k.root = static_cast<int>(v & 15);
		k.size = static_cast<int>((v >> 4) & 15);
		for (int i = 0; i < acoustic::Key::kMax; i++)
			k.semis[i] = static_cast<int>((v >> (8 + 4 * i)) & 15);
		return k;
	}
	Shown() {
		for (auto& c : cell)
			c.store(0, std::memory_order_relaxed);
		for (auto& c : cellVel)
			c.store(100, std::memory_order_relaxed);
		for (auto& c : cellProb)
			c.store(100, std::memory_order_relaxed);
		for (int t = 0; t < kTracks; t++) {
#ifdef PUSHRACK_APP
			fileId[t].store(-1);
			fileGroup[t].store(SF_NONE);
			syncFlags[t].store(0);
#endif
			meter[t].store(0.f, std::memory_order_relaxed);
			flash[t].store(0.f, std::memory_order_relaxed);
			name[t].store(0, std::memory_order_relaxed);
			lengths[t].store(16, std::memory_order_relaxed);
			playing[t].store(-1, std::memory_order_relaxed);
			for (auto& c : all[t])
				c.store(0, std::memory_order_relaxed);
		}
		for (int i = 0; i < kStepLocks; i++) {
			peekLockId[i].store(0, std::memory_order_relaxed);
			peekLockValue[i].store(0.f, std::memory_order_relaxed);
		}
	}
	void names(int t, char out[9]) const {
		uint64_t v = name[t].load(std::memory_order_relaxed);
		for (int i = 0; i < 8; i++)
			out[i] = static_cast<char>((v >> (8 * i)) & 0xFF);
		out[8] = 0;
	}
};

/// The sound a scene keeps (charter: a scene is the whole state): every sound
/// param of the eight tracks, the machine's step-2 block (master bus, side
/// chain), the names and the alternate sounds. MASTER, MORPH, ENERGY stay the
/// hand's; RATE has its own place (Surface::sceneRate).
constexpr int kSceneParams = kTracks * kSoundParams + kMachineCount;
/// The Rack param of place `i` of a scene's sound.
constexpr int sceneParamId(int i) {
	return i < kTracks * kSoundParams ? soundParam(i / kSoundParams, i % kSoundParams) : kMachineFirst + (i - kTracks * kSoundParams);
}
struct SceneSound {
	bool stored = false;
	float params[kSceneParams] = {};
	char names[kTracks][9] = {};
	uint64_t altMask[kTracks] = {};
	float alt[kTracks][kLockParams] = {};
	core::InsertState ins;  // the insert of the master bus (core/Insert.hpp)
	core::InsertState trackIns[kTracks];  // the tracks' inserts (2026-11-02): none in a scene of before
	int16_t sampleId[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};  // (2026-11-04) each track's sample (Samples.hpp), -1 = none
	int16_t mutes = -1;  // (final) the tracks' mutes stored with it (FO_MUTEBAR), -1 = none: the hand's stay
	int8_t afill = -1;   // (lot2012 restes3) its AUTO FILL, -1 = none (a scene of before): the hand's stays
	int8_t sync[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};  // each track's times on the tempo (syncOf()), -1 = none (a scene of before): the hand's stays
};
static_assert(kTracks == 8, "SceneSound::sampleId names eight tracks");

struct Surface {
	foret::Engine engine;
	float param[kParams];        // the module's params, as the module reads them
	bool paramsChanged = false;  // the surface moved params on the audio thread (a scene's sound): the module writes them back
	char names[kTracks][9];
	int kit = 0;                 // the factory kit loaded last (Browse), -1 = none
	bool kitWithPattern = true;
	int bankFamily = -1;         // the family of the bank's kit loaded last (Families.hpp), -1 = none
	/// The family a kit saved now goes into: that of the kit it came from
	/// (-1 = none known: the bank judges it from its voices, guessKitFamily()).
	int kitFamilyNow() const { return kit >= 0 ? kitFamilyOf(kit) : bankFamily; }

	// The view.
	int mode = MODE_STEP;
	int track = 0;               // selected
	int page = 0;                // the 32 steps on the pads: 0 = 1-32, 1 = 33-64 ... 3 = 97-128 (lot 1212)
	bool follow = true;          // the page follows the playhead
	int consoleKind = TP_LEVEL;  // Shift + encoders: this control of the eight tracks
	bool consoleFamily = false;  // (2026-11-03) with consoleKind VOICE: FAMILY was turned last, the console turns the families
	bool stripTouched = false;
	float stripRest = 0.5f;
	int sceneHeld = -1;          // a scene button down, and for how long
	float sceneTime = 0.f;
	bool repeatHeld = false;     // Repeat held: a roll, and the rates on the scene buttons
	int lastShown = 0;           // the scene the display last named
	// The rack (Session): a transition in progress and the rack's energy.
	int transKind = 0;
	float transProgress = 0.f, transStep = 0.f;  // progress, and how much it moves a tick
	float transEnergy = 0.f;     // what the transition adds to ENERGY
	float rackOffset = 0.f;

	// Held things.
	StepBits held;               // steps of the selected track under a finger ((lot 1212) 128 bits)
	int firstHeld = -1;
	bool heldCreated = false, heldEdited = false;
	float heldTime = 0.f;
	int altHeld = -1;            // Play: the alternate pad of this track is held
	bool deleteHeld = false, dupHeld = false, muteHeld = false, soloHeld = false, fixedHeld = false;
	bool accentLatch = false;

	// Play: the pads and the note repeat.
	struct PadHold {
		bool down = false;
		bool alt = false;
		int vel = 100;
		float pressure = 0.f;
		int64_t since = 0;  // the tick it was pressed on
	} pad[kTracks];
	int repeatRate = 4;          // 1/16
	int ratePadHeld = -1;        // a rate pad under a finger: the repeat runs while held
	bool repeatLatch = false;    // the Repeat button or the LATCH pad
	int repeatVel = RV_PRESSURE;
	// (v2 styles rythme) JEU: a track pad held in Note (rows 1-2 of the left,
	// no page of Device, no step held) gives the encoders a roll of its own:
	//   1 RATE   OFF, then 1/4 .. 1/64 continuously: the pad held rolls (the
	//            first turn from OFF starts it under the finger)
	//   2 RAMP   the roll speeds up (right) or slows down (left) as it is held
	//   3 PITCH  a pitch step each hit, up or down (+-3 semitones)
	//   4 DECAY  each hit softer
	//   5 DRIVE  the track's DRIVE (AMPLI), 6 TYPE its type (core/Drive.hpp)
	//   7 CUTOFF the track's filter (FILTRE), 8 ECHO its send to the echo
	// RATE .. DECAY are the track's (saved: "JEU"; a patch of before: OFF);
	// the pad, every time it is held again, rolls with them. The pressure of
	// the pad is the roll's velocity. Not written by Record (a roll is a gesture).
	struct JeuSet {
		float rate = 0.f, ramp = 0.5f, pitch = 0.5f, decay = 0.f;
		bool rest() const { return rate == 0.f && ramp == 0.5f && pitch == 0.5f && decay == 0.f; }
	} jeu[kTracks];
	int jeuTrack = -1;  // the track pad of Note held last (-1: none)
	// (v6) JEU took the encoders of the sound the moment a pad was down: a pad
	// tapped while an encoder turned left it rolling for good (saved). Now the
	// encoders are JEU's only when the pad has been held kHoldSeconds before
	// the first turn, or when the track rolls already (a RATE): a quick turn
	// on a pad just hit is page 1 as before, for the whole hold.
	float jeuHeld = 0.f;  // seconds jeuTrack's pad has been down
	int jeuChoice = -1;   // this hold: -1 not decided, 0 page 1, 1 JEU
	bool jeuHeldPad() const { return mode == MODE_PLAY && jeuTrack >= 0 && pad[jeuTrack].down && !pad[jeuTrack].alt && altHeld < 0 && !held && !paged(); }
	bool jeuOn() const {
		if (!jeuHeldPad() || jeuChoice == 0)
			return false;
		return jeuChoice == 1 || jeu[jeuTrack].rate > 0.f || jeuHeld >= kHoldSeconds;
	}
	/// (v6) Delete with a track pad held in Note: its JEU back to rest (no roll).
	bool jeuClear() {
		if (!jeuHeldPad() || jeu[jeuTrack].rest())
			return false;
		jeu[jeuTrack] = JeuSet();
		engine.rollStop(jeuTrack);
		guide.say("PLAY %.8s cleared", names[jeuTrack]);
		return true;
	}
	static void jeuRateText(float rate, char* out, size_t size) {
		if (rate <= 0.f)
			std::snprintf(out, size, "OFF");
		else
			std::snprintf(out, size, "1/%d", static_cast<int>(std::lround(foret::Engine::rollDivision(rate, 0.5f, 0.0))));
	}
	void jeuApply(int t) {
		const JeuSet& j = jeu[t];
		if (pad[t].down && j.rate > 0.f && !engine.rolling(t))
			engine.rollStart(t, hitVelocity(pad[t].vel), pad[t].alt, j.rate, j.ramp, j.pitch, j.decay);
		else
			engine.rollSet(t, j.rate, j.ramp, j.pitch, j.decay);
	}
	void jeuTurn(int e, int delta) {
		int t = jeuTrack;
		JeuSet& j = jeu[t];
		auto step = [&](float& v, float lo, float hi) { v = clampF(v + 0.01f * static_cast<float>(delta), lo, hi); };
		switch (e) {
			case 0: {
				char r[12];
				step(j.rate, 0.f, 1.f);
				jeuApply(t);
				jeuRateText(j.rate, r, sizeof(r));
				guide.say("PLAY %.8s RATE %s", names[t], r);
			} break;
			case 1: step(j.ramp, 0.f, 1.f); jeuApply(t); break;
			case 2: step(j.pitch, 0.f, 1.f); jeuApply(t); break;
			case 3: step(j.decay, 0.f, 1.f); jeuApply(t); break;
			case 4:
			case 6:
			case 7: {
				int k = e == 4 ? TF_DRIVE : e == 6 ? TF_CUTOFF : TF_ECHO;
				keepGesture(G_JEU + e + 8 * t, fxDef(k).label);
				float& v = param[fxParam(t, k)];
				v = nudge(v, fxDef(k).d, delta, false);
			} break;
			case 5: setDriveType(t, driveType(t) + (delta > 0 ? 1 : -1), G_JEU + e + 8 * t); break;
			default: break;
		}
	}
	/// Lines 2-3 of JEU: the eight encoders.
	void drawJeu(core::Canvas& cv) const {
		int t = jeuTrack;
		const JeuSet& j = jeu[t];
		char v[16];
		static const char* const names8[8] = {"RATE", "RAMP", "PITCH", "DECAY", "DRIVE", "TYPE", "CUTOFF", "ECHO"};
		for (int e = 0; e < push::kEncoders; e++)
			cv.setColumn(1, e, names8[e]);
		jeuRateText(j.rate, v, sizeof(v));
		cv.setColumn(2, 0, v);
		if (j.ramp == 0.5f)
			std::snprintf(v, sizeof(v), "steady");
		else
			std::snprintf(v, sizeof(v), "%+d%%", static_cast<int>(std::lround((j.ramp - 0.5f) * 200.f)));
		cv.setColumn(2, 1, v);
		if (j.pitch == 0.5f)
			std::snprintf(v, sizeof(v), "0");
		else
			std::snprintf(v, sizeof(v), "%+.1fst", static_cast<double>((j.pitch - 0.5f) * 6.f));
		cv.setColumn(2, 2, v);
		barValue(v, sizeof(v), j.decay, false);
		cv.setColumn(2, 3, v);
		barValue(v, sizeof(v), param[fxParam(t, TF_DRIVE)], false);
		cv.setColumn(2, 4, v);
		cv.setColumn(2, 5, core::drive::kTypeNames[driveType(t)]);
		barValue(v, sizeof(v), param[fxParam(t, TF_CUTOFF)], false);
		cv.setColumn(2, 6, v);
		barValue(v, sizeof(v), param[fxParam(t, TF_ECHO)], false);
		cv.setColumn(2, 7, v);
		char b[32];
		std::snprintf(b, sizeof(b), "PLAY %d:%s", t + 1, names[t]);
		cv.setBlock(0, 2, b);
		cv.setBlock(0, 3, engine.rolling(t) ? "rolling" : "RATE = roll");
	}
	int64_t tickNow = 0;
	// RATE (core/Rate.hpp): FORET's own time, and what goes with the scenes.
	core::RateClock rateClock;
	int sceneRate[kPatterns];  // the RATE a scene was stored with, -1 = none
	bool coreQueued = false;   // engine.queued waits for Core's bar (launch()), not FORET's

	// Record.
	bool record = false, recQuantize = false, recKept = false;
	// (2026-11-22) RECORD into an empty pattern, the clock running
	// (core/RecTake.hpp): a take over the bars (every track up to kSteps), the
	// tracks' length set when Record goes off (the bars played: 1, 2 or 4),
	// what lies beyond folded onto it. Not saved.
	bool takeArmed = false, take = false;
	int takePattern = -1;
	int64_t takeFirst = -1, takeLast = -1;
	uint8_t takeLenBefore[kTracks] = {};
	bool takeFree = false;  // (lot 1212, longueurs) Fixed Length + Record (PlayWrite's, the module copies it in)
	int64_t recS16[kTracks];     // the sixteenth each track last wrote in this pass
	int recCount[kTracks] = {};
	// (reanalyse 4, manques) CAPTURE (Shift + Record): the hits played with
	// Record off, the clock running, kept in a ring; Shift + Record writes the
	// last pass of each track into the pattern (Ableton's Capture).
	struct CapHit {
		double pos;
		float vel;
		uint8_t track;
		bool alt;
	};
	static constexpr int kCapHits = 512;
	CapHit capHits[kCapHits];
	int capHead = 0, capCount = 0;

	Context ctx;
	core::Guide guide;
	Shown shown;
	std::atomic<int> askTrack{-1};   // the panel: select this track
	SpscQueue<PanelAsk, 2048> panelAsks;  // the panel's edits (UI thread in, audio thread out: takePanelAsks())
	int publishCount = 0;
	uint32_t shownUsed = 0;  // (patterns32) the panel's used scenes, one read a publish
	int shownScan = 0;
	// The editor of the panel (core/Editor.hpp): what it asks, what it shows.
	core::EditorLink editor;
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument's bank)
	// TUNE in Core's key (Scale.hpp, MACHINE 3/3 SCALE): a bit a track, ON =
	// its TUNE is a degree of the key. In the patch, the Undo, the bank.
	uint8_t scaleMask = 0;
	bool keyKnown = false;       // Core gave its key once (a change after is said)

	// Sixteen levels of undo, and redo (core/Undo.hpp, the charter § 5): the
	// whole machine before each gesture - the sound (every param but ENERGY
	// and RATE, which are the hand's), the names, the alternate sounds, the
	// eight patterns, the scenes' sounds and RATEs, the scene that plays. A
	// setting turned, a scene recalled, a kit loaded, a pattern cleared, a
	// recording: each is an entry; Shift + Undo = redo.
	enum UndoKind { UNDO_PATTERN = 1, UNDO_KIT = 2, UNDO_SCENE = 4 };  // (the kinds of before: all kept now)
	struct State {
		float param[kParams];
		uint32_t lenHand;  // (29/12) the scenes whose length the hand set, the one GEN's settings write again
		int genShaped;
		char names[kTracks][9];
		uint64_t altMask[kTracks];
		float alt[kTracks][kLockParams];
		Pattern patterns[kPatterns];
		SceneSound sceneSound[kPatterns];
		int sceneRate[kPatterns];
		int current, kit;
		bool kitWithPattern;
		core::ModAssign mod;  // the assignable jacks: a change of target is an entry too
		core::InsertState ins;  // the insert of the master bus
		core::InsertState trackIns[kTracks];  // the tracks' inserts
		DynState dyn;           // (2026-11-05) the sends to Core, the detail of the dynamics
		core::LiveAssign live;  // the LIVE page (core/Live.hpp): the same as the jacks
		GenSettings gen;        // the page GEN (a turn re-shapes the pattern: both come back)
		uint8_t scaleMask;      // MACHINE 3/3 SCALE: the tracks in Core's key
		bool autoStore;         // AUTO STORE (27/10/2026): Undo takes a switch back
		core::SceneChain<kPatterns> chain;  // the chain of the scenes (2026-11-04): the table only comes back
		uint64_t mutResult[kPatterns], mutAnchor[kPatterns];  // MUTATE's marks (2026-11-03; the anchors stay out: too big)
		int16_t sampleId[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};  // (2026-11-04) each track's sample (fiabilité: none in an entry never written)
		int8_t sync[kTracks] = {};  // each track's times on the tempo (syncOf())
		SceneSound sceneHand[kPatterns];  // (2026-11-05) the scenes as stored by hand
		int sceneHandRate[kPatterns];  // (patterns32) capture() writes the 32
		float space[kSpaceDetails] = {};  // (2026-11-05, son) MACHINE 6/6 ECHO+RVB
		uint8_t mutes = 0, solo = 0;      // (final) the tracks' mutes and solos (given back with FO_MUTEBAR only)
		core::SceneLevel sceneLevel;     // (r4) the scenes' trims
		int autoFill = 0;                // (lot2012 foret2) AUTO FILL
		float all[foret::Engine::AL_COUNT] = {};  // (corrjeu) ALL TRACKS
	};
	core::UndoStack<State> undo;
	State undoScratch;    // the state now, while an Undo swaps it (too big for the stack)
	KitSound kitScratch;  // a load is built here (no allocation, no big stack)
	Pattern patScratch;

	// The eight tabs of Device (core/Tabs.hpp), drawn and turned here: the
	// page up (0 = none, else a flat page of kTabs) and the sub-page each tab
	// was left on. The pads stay those of the mode.
	int devPage = 0;
	core::TabNav nav;
	bool paged() const { return devPage > 0; }
	/// Steps held in Note or Clip with no page of Device up: the encoders are
	/// their attributes. With a page up they are the locks of the page's
	/// controls (the display says which: "STEP 5 = ATTRS" / "= LOCKS").
	/// (2026-11-04) PAS 5/5 STEP is the page of the attributes: no locks there.
	bool heldAttrs() const { return held && (!paged() || devPage == DP_STEPT) && mode != MODE_MIX; }
	// Clip: FILL held (the tool), Duplicate + a step: the step copied next.
	bool fillHeld = false;
	bool accentFill = false;  // (2026-11-04) FILL held from Shift + Accent
	bool fillLatch = false;   // (2026-11-04) FILL of PAS 4/5 CLIP: on until turned back
	int dupSource = -1;

	// The machine's own bank (User, core/UserBank.hpp): a kit (the sound of
	// the eight tracks and the master bus), a pattern, or both. Taken on the
	// audio thread when User is pressed (userSnap), filled by the UI thread
	// from a file (userIn).
	enum UserWhat { USER_KIT, USER_PATTERN, USER_BOTH, USER_SOUND };  // USER_SOUND (2026-11-03): one track's sound, in track 0
	struct UserSound {
		int what = USER_KIT;
		float param[kParams];
		char names[kTracks][9];
		uint64_t altMask[kTracks];
		float alt[kTracks][kLockParams];
		Pattern pattern;
		core::InsertState ins;  // with the kit: the insert of the master bus
		core::InsertState trackIns[kTracks];  // with the kit: the tracks' inserts (lines I of the kit's text)
		uint8_t scaleMask = 0;  // the tracks in Core's key (the TUNE of the kit and the locks of the pattern read so)
		int family = -1;        // its family in the bank (Families.hpp: a kit family, kBankPattern, kBankUser), -1 = to be judged
		// (2026-11-04) Each track's sample: its id here (-1 = none), its path in
		// the bank's text (lines P). The audio thread copies the path in
		// (userCapture: no allocation); the UI thread loads it back (resolveUserSamples).
		int16_t sampleId[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};
		char samplePath[kTracks][kSamplePathMax] = {};
		bool hat909 = false;  // (28/12) saved with the 909's TONE and METAL (line "H909 1"; absent: before, hats909())
		bool levels = false;  // (lot 25) its LEVELs were set with FO_LEVELS (line "LV 1"; absent: before)
		int autoFill = 0;  // (lot2012 restes3) with the kit: its AUTO FILL (line "AFILL"; a kit of before: OFF)
		int8_t sync[kTracks] = {};  // with the kit: its times on the tempo (syncOf(); line "KSYNC"; a kit of before: none)
	};
	UserSound userSnap, userIn;

	// Step 2: the sound of the scenes (charter § 5), and its glide over MORPH.
	SceneSound sceneSound[kPatterns];
	int soundScene = 0;           // the scene whose sound was last taken (or the one loaded)
	int glideScene = -1;          // a scene's sound gliding in: from glideFrom, over the morph
	float glideFrom[kSceneParams] = {};
	float glideM = 1.f;           // how far that glide was at its last step (glideStep), for keepLeaving
	// (2026-11-05) wave 3: the rack crossfader (Session, Shift + the strip;
	// core/RackXfade.hpp): the scene params from what played to a scene's sound.
	core::XfadeBlend<kSceneParams> xf;
	// AUTO STORE (27/10/2026, as on Elektron machines; RACINE's): a scene left
	// keeps what it played (keepLeaving). On for a new FORET; a patch saved
	// before it loads with it off ("autoStore" absent), so it plays as it was saved.
	bool autoStore = true;
	int rateLeaving = -1;         // the RATE the scene being left played at (selectPattern, launch: before the new one's)
	// (2026-11-05, live batch, charter § live 2) THE SCENES AS STORED BY HAND:
	// a scene button held (and Duplicate + scene) stores here too, AUTO STORE
	// never does; Select + scene (and Session's Select + a rack scene:
	// reloadStoredScene) brings the scene's sound back as it was stored by
	// hand. In the Undo and the patch (lines HRATES, HSOUND...; a patch of
	// before: the scenes as they were saved).
	SceneSound sceneHand[kPatterns];
	int sceneHandRate[kPatterns];  // (patterns32) -1 x 32: the constructor
	/// What load() read of each hand copy: nothing (a text of before: the
	/// scene as it was saved), its own lines, HSAME (the scene's), HNONE.
	enum HandLoad : uint8_t { HL_ABSENT, HL_OWN, HL_SAME, HL_NONE };
	uint8_t handLoad[kPatterns] = {};
	// (2026-11-05, charter § live 3) A scene held + encoder 1 / 2 = NEXT /
	// TIMES of its chain: the scene then neither recalls nor stores.
	bool sceneTurned = false;
	// (2026-11-05, charter § live 4) The rack FILL (Session: Accent held).
	bool fillRack = false;
	// (final) The options of the final phase (FinalOpt bits): all on for a
	// new FORET (startEmpty), all off for a patch of before (startLegacy, a
	// text without FINAL) and for a bare Surface (the tests of before). The
	// panel's menu asks a new set through finalAsk (UI -> audio thread).
	uint8_t finalOpts = 0;
	std::atomic<int> finalAsk{-1};
	std::atomic<int> finalShown{0};  // what the panel's menu ticks
	bool opt(int bit) const { return (finalOpts & bit) != 0; }
	void finalSet(int bits) {
		finalOpts = static_cast<uint8_t>(bits & FO_MASK);
		finalShown.store(finalOpts, std::memory_order_relaxed);
		engine.clipKnee = opt(FO_CLIP);
		engine.ghostKick = opt(FO_GHOST);
		engine.muteTail = opt(FO_TAIL);
		engine.voiceTrims = opt(FO_LEVELS);
		engine.velToneNew = opt(FO_VTONE);
		if (!opt(FO_MUTEBAR))
			mutesAsked.clear();
		if (!opt(FO_GUARD))
			voicePending = -1;
	}
	/// (final) Mutes and solos asked for the bar (FO_MUTEBAR, the clock
	/// running): Core's own table (core/LiveCore.hpp), channels 0-7 = tracks.
	livecore::PendingMix mutesAsked;
#ifdef PUSHRACK_APP
	int64_t songAt = -1;
	unsigned songMask = 0, songBits = 0;
	void songSet(int bit, bool on) {
		if (bit < 8) engine.mute[bit] = on;
		else engine.solo = uint8_t((engine.solo & ~(1u << (bit - 8))) | (unsigned(on) << (bit - 8)));
	}
#endif
	// (final) The strip's soft take-over (FO_STRIP): it takes ENERGY only
	// once the finger has passed where ENERGY is.
	bool stripCaught = true;
	int stripSide = 0;   // where the finger was first, against ENERGY: -1 below, +1 above, 0 not yet
	// (final) VOICE / FAMILY of Note turned (FO_GUARD): shown, loaded when the
	// encoder is let go (CANOPEE's engine): an accidental detent changes nothing
	// unless the hand lets go elsewhere than where it started.
	int voicePending = -1;   // the turns waiting (their sum in voiceDelta), -1 = none; else the encoder
	int voiceDelta = 0;
	int voiceTrack = 0;      // the track they were turned on
	float voiceRest = 0.f;   // seconds since the last turn (no finger on it: loaded after kVoiceRest)
	bool voiceReplay = false;
	bool encTouched[push::kEncoders] = {};
	float encTouchTime[push::kEncoders] = {};
	static constexpr float kVoiceHold = 0.4f;  // a touch shorter than this let go = an accident: nothing changes
	static constexpr float kVoiceRest = 1.5f;  // turned with no finger on it (Core's deck): loaded after this
	// (2026-11-04) The chain of the scenes (core/SceneChain.hpp, RACINE's
	// gesture): a scene held + another = the first goes to the second by
	// itself after its passes (a pass = a round of the pattern's longest
	// track). The machine's, not the scenes': in the patch ("sceneChain"), the
	// Undo; a hold stores none of it. chainOrigin: the sixteenth the scene
	// counted started on (every recall moves it: the count starts again).
	core::SceneChain<kPatterns> chain;
	int64_t chainOrigin = -1;
	std::atomic<float> kickOut{0.f};  // the side chain, published each sample (kickEnvelope())

	// The assignable jacks (core/ModIn.hpp): what is assigned (mod.a: in the
	// patch and the Undo, not in the scenes nor the bank), the learn gesture.
	// The module writes the jacks here before process() and reads cvOut after;
	// the amounts are Rack params after the machine's (Foret::MODAMT_PARAM).
	core::ModIn mod;
	core::CvFrame cvFrame;
	float modVolts[core::kModIns] = {};
	bool modWired[core::kModIns] = {};
	bool cvOutWired[core::kCvOuts] = {};
	float cvOut[core::kCvOuts] = {};
	float played[kModValues];  // param + the MOD jacks (ultime: then the ModExt values), what the engine reads while a jack acts
	int trigLeft = 0, accentLeft = 0;  // the 1 ms of TRIG and ACCENT (CV OUT)
	// (corr flux F16, T52) The hits of the track VEL follows (MOD:ENV, mod.src.velFrom,
	// the KICK by default), whatever track is selected: the count, the velocity.
	uint32_t modVelHits = 0;
	float modVelVel = 0.f;
	float modVelPitch = 0.f;  // (corr2 flux F2) that track's TUNE in volts (octaves from the middle): NOTE
	bool cvPage() const { return devPage == DP_CVIN || devPage == DP_CVOUT; }
	/// FX 2/5 - 5/5: an insert's page (the selected track's, or the master's).
	bool insPage() const { return devPage == DP_INSERT || devPage == DP_INSERT2 || trackInsPage(); }
	bool trackInsPage() const { return devPage == DP_TINSERT || devPage == DP_TINSERT2; }
	int insSub() const { return devPage == DP_INSERT2 || devPage == DP_TINSERT2 ? 1 : 0; }
	/// The insert the page up shows: the selected track's, or the master's.
	core::Insert& insShown() { return trackInsPage() ? engine.trackIns[track] : engine.ins; }
	const core::Insert& insShown() const { return trackInsPage() ? engine.trackIns[track] : engine.ins; }
	/// "INSERT: Vibe (Uni-Vibe)" for the master (`t` < 0); "3:SNARE INSERT: Vibe ..." for track `t`.
	void insSay(int t) {
		char what[48];
		core::insertSayText(t < 0 ? engine.ins.s : engine.trackIns[t].s, what, sizeof(what));
		if (t < 0)
			guide.say("%s", what);
		else
			guide.say("%d:%s %s", t + 1, names[t][0] ? names[t] : "-", what);
	}

	// GEN (Shift + New) and MUTATE (New), Gen.hpp: the page GEN's settings,
	// a GEN waiting for the bar (the tracks not kept of genNext go into scene
	// genScene there).
	GenSettings gen;
	bool genWaiting = false;
	int genScene = 0;
	Pattern genNext;
	// (ultime) The rule of every machine: a MUTATE lands on the next bar while
	// the scene plays (the clock running), at once when stopped; the LED of
	// New blinks while one waits. What it will do (the dice drawn at the press).
	bool mutWaiting = false;
	struct MutAsk {
		int kind = 0;
		uint32_t seed = 1;
		int style = -1;
		float amount = 0.f;
		char label[32] = {};
	} mutAsk;
	// (ultime) GEN SOUND waiting with the pattern (genSndMask: the tracks that
	// get a sound), and the anchor of the sound MUTATE (the four controls of
	// each track, kSoundMutParams; sndVaried: what MUTATE wrote is still there).
	uint8_t genSndMask = 0, genNoteMask = 0;
	// (r2) The Target of the GEN being drawn: the page's, or ALL on an empty
	// FORET (J1: Shift + New fills a new machine, a kit's sounds drawn and a
	// pattern). Not saved (a GEN waiting is not either).
	uint8_t genTgt = 0;
	float sndAnchor[kTracks][4] = {};
	float sndResult[kTracks][4] = {};
	// (corrfiltres, M1) MUTATE of the sound draws a track's filter now and then: its five
	// controls (kGenFilterParams) have an anchor of their own.
	float filAnchor[kTracks][5] = {};
	float filResult[kTracks][5] = {};
	uint8_t filVaried = 0;
	bool filterStill(int t) const {
		if (!((filVaried >> t) & 1u))
			return false;
		for (int k = 0; k < 5; k++)
			if (param[fxParam(t, kGenFilterParams[k])] != filResult[t][k])
				return false;
		return true;
	}
	void filterMutate(uint32_t seed, float amount) {
		int roles[kTracks];
		genRolesNow(roles);
		const int taste = core::genfilter::tasteOf(kGenStyleNames[gen.style < kGenStyles ? gen.style : 0]);
		for (int t = 0; t < kTracks; t++) {
			if (gen.kept(t) || trackFilterChance(roles[t]) <= 0.f)
				continue;
			if (filterStill(t)) {  // from the anchor each time, as the four controls
				for (int k = 0; k < 5; k++)
					param[fxParam(t, kGenFilterParams[k])] = filAnchor[t][k];
				filVaried = static_cast<uint8_t>(filVaried & ~(1u << t));
			}
			core::genfilter::Dice d(seed * 0x9E3779B1u ^ (0x46494D00u + static_cast<uint32_t>(t)));
			if (!core::genfilter::mutates(d, param[fxParam(t, TF_FTYPE)] >= 0.5f, amount))
				continue;
			float f[5];
			drawTrackFilter(f, roles[t], taste, d);
			for (int k = 0; k < 5; k++) {
				float& v = param[fxParam(t, kGenFilterParams[k])];
				filAnchor[t][k] = v;
				v = filResult[t][k] = f[k];
			}
			filVaried = static_cast<uint8_t>(filVaried | (1u << t));
		}
	}
	void filterBack() {
		for (int t = 0; t < kTracks; t++)
			if (filterStill(t))
				for (int k = 0; k < 5; k++)
					param[fxParam(t, kGenFilterParams[k])] = filAnchor[t][k];
		filVaried = 0;
	}
	uint8_t sndVaried = 0;
	// MUTATE anchored (2026-11-03, Mutate.hpp): the anchor of each scene's
	// pattern and its marks, the hash of what MUTATE wrote last there and of
	// the anchor it varied (0 = none; in the Undo, the anchors not: a mark
	// whose anchor is no longer the one kept is no mark). The pattern still
	// what MUTATE wrote = the next MUTATE varies the anchor; else it is the
	// new anchor. In the patch ("mutateAnchors").
	Pattern anchorPat[kPatterns];
	uint64_t mutResult[kPatterns] = {}, mutAnchor[kPatterns] = {};
	// Shift + New held (2026-11-03, the grammar of RACINE): let go = GEN, a pad
	// of the bottom row = GEN in that style, a pad of row 2 = a typed MUTATE.
	bool newHeld = false, genArmed = false;
	core::StylePager newStyles;  // (v1 coherence) Shift + New held: the page of styles of row 1
	/// The kick's steps published for the bass lines (core::KickPattern): the
	/// bits of the kick track of the scene that plays, when they change and
	/// at least every half bar.
	uint64_t kickBits = 0;
	int kickLen = 16;
	bool kickDirty = true;
	int64_t kickPubAt = -1;

	Surface() {
		for (int t = 0; t < kTracks; t++)
			recS16[t] = -1;
		for (int i = 0; i < kParams; i++)
			param[i] = paramDefault(i);
		param[P_MASTER] = 0.8f;
		param[P_MORPH] = 0.f;
		param[P_ENERGY] = 0.5f;
		param[P_RATE] = static_cast<float>(core::RATE_NORMAL);
		for (int& r : sceneRate)
			r = -1;
		for (int& r : sceneHandRate)  // (patterns32) the 32, not 8 (an initializer of eight left 24 at 0)
			r = -1;
		stripRest = push::stripValue(8192);
		liveDefaults();  // page 2 of Core's deck: the eight LEVELs (core/Live.hpp)
		loadKit(0, true, false);
		clearKitInserts();  // (lot 0812) what a patch of before is read on: no insert
		std::memcpy(played, param, sizeof(param));
		modTable();  // built here, not on the audio thread
		soundLibrary();  // the sounds by instrument too (Sounds.hpp)
		engine.samples = &samples.pool.table;  // (2026-11-04) SAMPLE: the files of the tracks
		forgetFamilies();
		emptyItem();     // and EMPTY (2026-11-03): made here, not on the audio thread
		foretlib::r1000::warmShapers();  // (lot 0812C live, D5) the 909 clips, not at a tom's first hit
		editor.showChains(true);  // the panel's scenes: "Chain to..." (2026-11-04)
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, kTracks, kAppWords, AW_COUNT);
		editor.steps.element = true;  // a line = a track
		editor.steps.lockKey = [](int t, int i) { return editLockKey(t, i); };
#endif
	}
	// Main locks belong to the old effect. Keep MIX and unrelated locks.
	static void clearAppMain(Step& s, bool second) {
		for (int m = 0; m < core::kInsertMain; m++)
			s.clearLock((second ? LK_INSB4 : LK_INS4) + m);
	}
	void clearAppInsert(int t, bool second) {
		for (Step& s : trackData(t).steps)
			clearAppMain(s, second);
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp): a line a track ---------------------
	enum AppWord { AW_ON, AW_VEL, AW_PROB, AW_RATCH, AW_MICRO, AW_COND, AW_GLIDE, AW_ROLL, AW_INS, AW_FX, AW_MIX, AW_INS2, AW_FX2, AW_MIX2, AW_LOCKS, AW_Q1, AW_Q2, AW_Q3, AW_Q4, AW_Q5, AW_U1, AW_U2, AW_U3, AW_U4, AW_U5, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"v", 1.f}, {"p", 1.f}, {"r", 1.f}, {"mi", 1.f}, {"c", 1.f}, {"gl", 1.f}, {"ro", 1.f},
	    {"ins", 1.f}, {"ef", 1.f}, {"mix", 0.01f}, {"ins2", 1.f}, {"ef2", 1.f}, {"mix2", 0.01f}, {"lk", 1.f},
	    {"q1", 1.f}, {"q2", 1.f}, {"q3", 1.f}, {"q4", 1.f}, {"q5", 1.f}, {"u1", 1.f}, {"u2", 1.f}, {"u3", 1.f}, {"u4", 1.f}, {"u5", 1.f}};
	static constexpr const char* kAppLines[8] = {"T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7"};
	static_assert(kTracks <= 8, "a line a track");
	int appWasOf = -1;  // the gesture gridWas was taken for
	/// One word of one step, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e) {
		const int t = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (t < 0 || t >= kTracks || i < 0 || i >= kSteps)
			return;
		if (e.a == appcore::kLineMute || e.a == appcore::kLineSolo) {
			const uint8_t bits = (e.a == appcore::kLineMute ? shown.muted : shown.soloed).load(std::memory_order_relaxed);
			if (((bits >> t) & 1) != (v != 0))
				e.a == appcore::kLineMute ? toggleMute(t) : toggleSolo(t);
			return;
		}
		if (appWasOf != e.gesture)
			appWasOf = e.gesture, gridCopy(gridWas);
		keepGesture(e.gesture, "steps");
		Track& tr = trackData(t);
		Step& s = tr.steps[i];
		core::InsertState& st = engine.trackIns[t].s;
		// The effect of slot A or B on this step only: its MIX is 0 on the others, locked here.
		const auto effect = [&](bool b, int family, int n) {
			uint8_t& fx = b ? st.fx2 : st.fx;
			const int lock = b ? LK_INSBDOSE : LK_INSDOSE;
			if (family <= 0) {
				clearAppMain(s, b);
				s.clearLock(lock);
				return;
			}
			const int want = appcore::insertNth(family, n);
			if (want == core::IFX_NONE)
				return;
			if (!s.hasLock(lock)) {
				if (!s.setLock(lock, fx == core::IFX_NONE ? core::nativeStore(0.f, 1.f, 0.f, 1.f) : storeLock(t, lock, 1.f))) {
					sayFull(i);
					return;
				}
				if (fx == core::IFX_NONE)
					(b ? st.mix2 : st.mix) = 0.f;
			}
			if (fx != want)
				clearAppInsert(t, b);
			fx = static_cast<uint8_t>(want);
		};
		const auto place = [&](bool b) { const int fx = b ? st.fx2 : st.fx; return fx == core::IFX_NONE || !s.hasLock(b ? LK_INSBDOSE : LK_INSDOSE) ? 0 : static_cast<int>(core::insertSpec(fx).family); };
		// 0 follows the effect, 1..1001 holds a normalized value (including zero).
		if (e.a >= AW_Q1 && e.a < AW_COUNT) {
			const bool second = e.a >= AW_U1;
			const int m = e.a - (second ? AW_U1 : AW_Q1), fx = (second ? st.fx2 : st.fx);
			const int slot = core::insertSpec(fx).main[m];
			if (slot < 0 || core::insertSpec(fx).p[slot].steps || v < 0 || v > 1001)
				return;
			const int key = (second ? LK_INSB4 : LK_INS4) + m;
			if (!v)
				s.clearLock(key);
			else if (s.hasLock(second ? LK_INSBDOSE : LK_INSDOSE)) {
				const float u = static_cast<float>(v - 1) * 0.001f;
				if (!s.setLock(key, storeLock(t, key, u)))
					sayFull(i);
			}
			return;
		}
		switch (e.a) {
			case appcore::kStepClear: s = Step(); break;
			case appcore::kStepCopy:
				if (v >= 0 && v < kTracks * 128 && v % 128 < kSteps)
					s = gridWas[v / 128][v % 128];
				break;
			case appcore::kStepEnd:
				lenByHand();
				tr.length = static_cast<uint8_t>(i + 1);
				trackChanged(t);
				break;
			case AW_ON: s.on = v != 0; break;
			case AW_VEL: s.vel = static_cast<uint8_t>(clampInt(v, 1, 127)); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(clampInt(v, 0, 100)); break;
			case AW_RATCH: s.ratchet = static_cast<uint8_t>(kRatchets[ratchetIndex(clampInt(v, 1, 8))]); break;
			case AW_MICRO: s.micro = static_cast<int8_t>(clampInt(v, -kMicroMax, kMicroMax)); break;
			case AW_COND: s.cond = static_cast<uint8_t>(clampInt(appcore::condOfPage(v), 0, kConds - 1)); break;
			case AW_GLIDE: s.glide = v != 0; break;
			case AW_ROLL: s.roll = static_cast<uint8_t>(clampInt(v, 0, core::kRollShapes - 1)); break;
			case AW_INS: effect(false, v, core::insertSpec(st.fx).family == v ? appcore::insertPlace(st.fx) : 0); break;
			case AW_FX: effect(false, place(false), v); break;
			case AW_INS2: effect(true, v, core::insertSpec(st.fx2).family == v ? appcore::insertPlace(st.fx2) : 0); break;
			case AW_FX2: effect(true, place(true), v); break;
			case AW_MIX:
			case AW_MIX2: {
				const int k = e.a == AW_MIX ? LK_INSDOSE : LK_INSBDOSE;
				if (s.hasLock(k))
					s.setLock(k, storeLock(t, k, 0.01f * static_cast<float>(v)));
				break;
			}
			default: break;
		}
	}
	/// With the editor's values, while a page is up.
	void publishSteps() {
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = trackData(t);
			const core::InsertState& st = engine.trackIns[t].s;
			const int fam[2] = {st.fx == core::IFX_NONE ? 0 : core::insertSpec(st.fx).family, st.fx2 == core::IFX_NONE ? 0 : core::insertSpec(st.fx2).family};
			const int at[2] = {fam[0] ? appcore::insertPlace(st.fx) : 0, fam[1] ? appcore::insertPlace(st.fx2) : 0};
			for (int i = 0; i < kSteps; i++) {
				const Step& s = tr.steps[i];
				const auto put = [&](int w, int v) { b.put(t, i, w, v); };
				put(AW_ON, s.on != 0), put(AW_VEL, s.vel), put(AW_PROB, s.prob), put(AW_RATCH, s.ratchet), put(AW_MICRO, s.micro);
				put(AW_COND, appcore::condToPage(s.cond)), put(AW_GLIDE, s.glide != 0), put(AW_ROLL, s.roll), put(AW_LOCKS, s.nlocks);
				for (int j = 0; j < 2; j++) {
					const int k = j ? LK_INSBDOSE : LK_INSDOSE;
					const bool here = fam[j] && s.nlocks && s.hasLock(k);
					put(j ? AW_INS2 : AW_INS, here ? fam[j] : 0), put(j ? AW_FX2 : AW_FX, here ? at[j] : 0);
					put(j ? AW_MIX2 : AW_MIX, here ? static_cast<int>(std::lround(100.f * s.lockValue(k, lockBase(t, k)))) : 50);
					for (int m = 0; m < core::kInsertMain; m++) {
						const int pos = s.lockAt((j ? LK_INSB4 : LK_INS4) + m);
						put((j ? AW_U1 : AW_Q1) + m, pos < 0 ? 0 : 1 + static_cast<int>(std::lround(1000.f * s.lockValue(s.lock[pos].id, lockBase(t, s.lock[pos].id)))));
					}
				}
			}
			char name[9];
			shown.names(t, name);
			b.lineIs(t, tr.length, ctx.running ? engine.playingStep[t] : -1, -1);
			b.lineSays(t, name, (shown.muted.load(std::memory_order_relaxed) >> t) & 1, (shown.soloed.load(std::memory_order_relaxed) >> t) & 1);
		}
		b.shown();
	}
#endif

	// --- the sound -----------------------------------------------------------------------
	int voiceOf(int t) const { return static_cast<int>(std::lround(param[trackParam(t, TP_VOICE)])); }
	// --- FAMILY (2026-11-03, Families.hpp) -----------------------------------------------
	/// The voice each fine family had last on each track (-1 = none): where a
	/// turn of FAMILY lands. The hand's memory: not saved, not in the Undo.
	int16_t familyMemory[kTracks][kSoundFamilies];
	void forgetFamilies() {
		for (auto& t : familyMemory)
			for (int16_t& v : t)
				v = -1;
	}
	/// Track `t` plays voice `v` now: its family remembers it.
	void rememberVoice(int t, int v) {
		if (t >= 0 && t < kTracks && circuitVoice(v))  // (ultime) the Basimilus too
			familyMemory[t][voiceSoundFamily(v)] = static_cast<int16_t>(v);
	}
	/// (jeu, 25/12) Track `t` went from voice `was` to `now` by a turn: a control
	/// the voice before had not under that name, or that nobody had turned, is at the new one's own
	/// value (the WIRES of a DMX SD took the SNAP of a 909: a thin snare), all of them after
	/// SAMPLE or NONE (its REVERSE at 0 was the MEMORY of a DMX: 6 ms of sound). The others stay.
	void settleVoice(int t, int was, int now) {
		if (t >= 0 && t < kTracks && now != kSampleVoice) pageSerial[t] = 0;
		if (t < 0 || t >= kTracks || was == now || now == kSampleVoice || isNone(voiceInstrument(now)))
			return;
		const bool all = was == kSampleVoice || isNone(voiceInstrument(was));
		const lib::InstrumentInfo &a = infoOf(voiceInstrument(was)), &b = infoOf(voiceInstrument(now));
		for (int i = 0; i < lib::kControls; i++)
			if (b.label[i][0]) {
				float& v = param[trackParam(t, controlParam(i))];
				if (all || std::strcmp(a.label[i], b.label[i]) != 0 || std::fabs(v - a.init[i]) < 1e-3f)
					v = b.init[i];
			}
	}
	/// A turn of FAMILY of voice `v` on track `t` (the voice it lands on).
	int familyTurnOf(int t, int v, int delta) {
		// (2026-11-04) From SAMPLE: the circuits of the sample's family (its last
		// voice there), whichever way; a file of no family: KICK right, EMPTY left.
		if (v == kSampleVoice && t >= 0 && t < kTracks) {
			int sf = sampleFamilyOfTrack(t);
			if (sf == SF_NONE || familyPlace(sf) < 0)
				sf = delta > 0 ? SF_KICK : SF_NONE;
			return familyVoice(sf, familyMemory[t][sf]);
		}
		rememberVoice(t, v);
		return familyTurn(v, delta, t >= 0 && t < kTracks ? familyMemory[t] : nullptr);
	}
	/// True while the turn in progress is FAMILY's (soundNudge on a lock, the alternate sound).
	bool familyGesture = false;
	Track& trackData(int t) { return engine.track(t); }
	const Track& trackData(int t) const { return engine.patterns[engine.current].track[t]; }

	/// The params of page 1, at places that never move: encoders 1-4 the
	/// voice's first four controls (its library names; -1, shown "--", where
	/// the voice has fewer), 5 LEVEL, 6 PAN, 7 VOICE, 8 FAMILY (kEncFamily;
	/// LENGTH before 2026-11-03: it stays on PAS 1/3 and Fixed Length + a step).
	/// VOICE stays under the finger whatever voice it turns to. A voice's
	/// controls beyond the fourth are on the second Device page, SOURCE.
	int encoderParam(int e) const {
		if (mode == MODE_MIX)
			return TP_LEVEL;
		if (e < 0 || e >= push::kEncoders)
			return -1;
		if (e >= kVoiceEncoders) {
			const int fixed[4] = {TP_LEVEL, TP_PAN, TP_VOICE, kEncFamily};
			return fixed[e - kVoiceEncoders];
		}
		return voiceControl(voiceOf(track), e);
	}
	/// The track param of the voice's control number `n` (0 = its first), -1 = none.
	static int voiceControl(int voice, int n) {
		const lib::InstrumentInfo& info = infoOf(voiceInstrument(voice));
		for (int i = 0, k = 0; i < lib::kControls; i++)
			if (info.label[i][0] && k++ == n)
				return controlParam(i);
		return -1;
	}
	static const char* voiceControlName(int voice, int n) {
		const lib::InstrumentInfo& info = infoOf(voiceInstrument(voice));
		for (int i = 0, k = 0; i < lib::kControls; i++)
			if (info.label[i][0] && k++ == n)
				return info.label[i];
		return "";
	}
	/// The Rack param an encoder of page 1 turns, -1 = none (or not a param).
	int encoderTarget(int e) const {
		if (trackHeld)  // (corrjeu) ALL TRACKS is no param
			return -1;
		if (paged() && devPage != 1)
			return device::pageTarget(*this, e);
		if (livePage() && liveSet.assigned(e))
			return liveRef(e);
		int k = paged() ? pageOneParam(e) : encoderParam(e);
		if (k < 0 || k == kEncLength || k == kEncFamily)
			return -1;
		return trackParam(mode == MODE_MIX && !paged() ? e : track, k);
	}

	// --- kits ----------------------------------------------------------------------------
	/// The whole machine, for Undo.
	void capture(State& st) const {
		std::memcpy(st.param, param, sizeof(param));
		st.lenHand = lenHand;
		st.genShaped = genShaped;
		std::memcpy(st.names, names, sizeof(names));
		std::memcpy(st.altMask, engine.altMask, sizeof(st.altMask));
		std::memcpy(st.alt, engine.alt, sizeof(st.alt));
		for (int p = 0; p < kPatterns; p++) {
			st.patterns[p] = engine.patterns[p];
			st.sceneSound[p] = sceneSound[p];
			st.sceneRate[p] = sceneRate[p];
		}
		st.current = engine.current;
		st.kit = kit;
		st.kitWithPattern = kitWithPattern;
		st.mod = mod.a;
		st.ins = engine.ins.s;
		for (int t = 0; t < kTracks; t++)
			st.trackIns[t] = engine.trackIns[t].s;
		st.dyn = engine.dyn;
		st.live = liveSet.a;
		st.gen = gen;
		st.scaleMask = scaleMask;
		st.autoStore = autoStore;
		st.chain = chain;
		for (int p = 0; p < kPatterns; p++) {
			st.mutResult[p] = mutResult[p];
			st.mutAnchor[p] = mutAnchor[p];
		}
		std::memcpy(st.sampleId, engine.sampleId, sizeof(st.sampleId));
		for (int t = 0; t < kTracks; t++)
			st.sync[t] = syncOf(t);
		for (int p = 0; p < kPatterns; p++) {
			st.sceneHand[p] = sceneHand[p];
			st.sceneHandRate[p] = sceneHandRate[p];
		}
		std::memcpy(st.space, engine.space, sizeof(st.space));
		st.mutes = muteBits();
		st.solo = engine.solo;
		st.sceneLevel = sceneLevel;
		st.autoFill = autoFill;  // (lot2012 foret2)
		std::memcpy(st.all, engine.all, sizeof(st.all));
	}
	/// And back. ENERGY and RATE stay where the hand left them; a scene
	/// recall taken back puts the scene before on at once (it goes on where
	/// the bar is), its sound with it.
	void applyState(const State& st) {
		float energy = param[P_ENERGY], rate = param[P_RATE];
		std::memcpy(param, st.param, sizeof(param));
		lenHand = st.lenHand;
		genShaped = st.genShaped;
		param[P_ENERGY] = energy;
		param[P_RATE] = rate;
		std::memcpy(names, st.names, sizeof(names));
		std::memcpy(engine.altMask, st.altMask, sizeof(st.altMask));
		std::memcpy(engine.alt, st.alt, sizeof(st.alt));
		for (int p = 0; p < kPatterns; p++) {
			engine.patterns[p] = st.patterns[p];
			sceneSound[p] = st.sceneSound[p];
			sceneRate[p] = st.sceneRate[p];
			sceneHand[p] = st.sceneHand[p];
			sceneHandRate[p] = st.sceneHandRate[p];
		}
		if (st.current != engine.current) {
			// The scene before plays again at once, from the step the clock is on.
			int p = clampInt(st.current, 0, kPatterns - 1);
			if (ctx.running && engine.lastTick >= 0)
				engine.launch(p, engine.lastTick / kTicksPerStep * kTicksPerStep);
			else
				engine.current = p;
			engine.morphFrom = -1;
		}
		engine.queued = -1;
		engine.switchAt16 = -1;
		coreQueued = false;
		soundScene = lastShown = engine.current;
		glideScene = -1;
		kit = st.kit;
		kitWithPattern = st.kitWithPattern;
		mod.a = st.mod;  // the amounts go back to Rack with the params (paramsChanged)
		mod.learning = -1;
		liveSet.a = st.live;
		gen = st.gen;
		scaleMask = st.scaleMask;
		autoStore = st.autoStore;
		sceneLevel = st.sceneLevel;  // (r4)
		autoFill = clampInt(st.autoFill, 0, kAutoFills - 1);  // (lot2012 foret2)
		std::memcpy(engine.all, st.all, sizeof(engine.all));  // (corrjeu)
		lvl.scene = -1;  // (r4) the ear stops: Undo's level stays
		lvl.gliding = false;
		std::memcpy(engine.space, st.space, sizeof(engine.space));
		if (opt(FO_MUTEBAR)) {  // (final) the mutes are part of the state (a patch of before: the hand's, as they were)
			setMuteBits(st.mutes);
			engine.solo = st.solo;
			mutesAsked.clear();
		}
		chain.copyFrom(st.chain);
		for (int p = 0; p < kPatterns; p++) {
			mutResult[p] = st.mutResult[p];
			mutAnchor[p] = st.mutAnchor[p];
		}
		genWaiting = false;  // a GEN waiting for the bar is taken back with the rest
		engine.ins.s = st.ins;
		for (int t = 0; t < kTracks; t++)
			engine.trackIns[t].s = st.trackIns[t];
		engine.dyn = st.dyn;
		std::memcpy(engine.sampleId, st.sampleId, sizeof(engine.sampleId));
		for (int t = 0; t < kTracks; t++)
			syncTo(t, st.sync[t]);
		paramsChanged = true;
		held = 0;
		firstHeld = -1;
	}
	/// Before a gesture that changes the machine: one entry of the sixteen.
	void keep(const char* what) {
		if (grouped)  // (souris) a stroke in the grid of the window: PK_GROUP kept already
			return;
		if (State* st = undo.keep("%s", what))
			capture(*st);
	}
	/// Before a turn of an encoder: one entry for the whole gesture (`id`: the
	/// encoder and what it turns; another target is another gesture).
	void keepGesture(int id, const char* what) {
		if (grouped)
			return;
		if (State* st = undo.keepGesture(id, "%s", what))
			capture(*st);
	}

	// --- FX 4/4 DYN (2026-11-05, sound batch: foret/Dynamics.hpp) -------------------------
	/// Encoder 3 of FX 4/4 DYN: DUCK, GATE, GLUE, GLUE+ (the view's: not saved).
	int dynSection = SEC_DUCK;
	/// A setting of DYN (a DynSlot of track `t`, or kGlueCode + a GlueSlot), as
	/// it acts now: a duck or a glue never detailed shows the law it follows.
	float dynValue(int t, int code) const {
		const DynState& d = engine.dyn;
		if (code >= kGlueCode) {
			int k = code - kGlueCode;
			if (k < 0 || k >= GS_COUNT)
				return 0.f;
			return d.glueOwn ? d.glue[k] : DynState::glueDef(k, param[M_GLUE]);
		}
		if (t < 0 || t >= kTracks || code < 0 || code >= DS_COUNT)
			return 0.f;
		if (isDuckSlot(code) && !d.duckOwn[t]) {
			if (code == DS_DREL)
				return dynLog(scReleaseMs(param[M_SC_RELEASE]), 10.f, 2000.f);
			return code == DS_DATK ? DynState::def(DS_DATK) : 0.f;
		}
		return d.t[t][code];
	}
	/// Sets it (an encoder, the panel): one entry of Undo a gesture. The first
	/// turn of a duck's (a glue's) detail takes the law it followed over.
	void dynSet(int t, int code, float v, int gesture) {
		if (!std::isfinite(v))
			return;
		DynState& d = engine.dyn;
		char buf[40];
		if (code >= kGlueCode) {
			int k = code - kGlueCode;
			if (k < 0 || k >= GS_COUNT)
				return;
			std::snprintf(buf, sizeof(buf), "GLUE %s", kGlueNames[k]);
			keepGesture(gesture, buf);
			d.ownGlue(param[M_GLUE]);
			d.glue[k] = DynState::glueStepped(k) ? (v >= 0.5f ? 1.f : 0.f) : clampF(v, 0.f, 1.f);
			return;
		}
		if (t < 0 || t >= kTracks || code < 0 || code >= DS_COUNT)
			return;
		std::snprintf(buf, sizeof(buf), "%s %s%s", names[t], isDuckSlot(code) ? "DUCK " : code >= DS_GTHR && code <= DS_GRANGE ? "GATE " : "", kDynNames[code]);
		keepGesture(gesture, buf);
		if (isDuckSlot(code))
			d.ownDuck(t, param[M_SC_RELEASE]);
		d.t[t][code] = clampF(v, 0.f, 1.f);
	}
	/// Its value as the Push writes it.
	void dynColumn(int t, int code, char* out, size_t size) const {
		float v = dynValue(t, code);
		if (code >= kGlueCode)
			glueText(code - kGlueCode, v, out, size);
		else
			dynText(code, v, out, size);
	}
	/// Before an edit of the selected track's length, Euclid or rotation: one
	/// entry for a run of them (a turn of LENGTH, the PAS page, the row's tools).
	void keepTrack(const char* what) {
		char buf[32];
		std::snprintf(buf, sizeof(buf), "%s %s", names[track], what);
		keepGesture(G_TRACK + track, buf);
	}
	/// The gestures of before, by their old name (the kind no longer matters:
	/// every entry holds the whole machine).
	void keepUndo(int kind, const char* what, int scene = -1) {
		(void) kind;
		(void) scene;
		keep(what);
	}
	/// Undo, or with Shift Redo: "UNDO 3/16 : kit TECHNO loaded".
	void undoPress(bool redo = false) {
		// (r4, live) Undo while a GEN / MUTATE waits for the bar: that one goes, nothing
		// else (it used to take back the gesture before it, then land anyway).
		if (!redo && mutWaiting) {
			mutWaiting = false;
			guide.say("MUTATE cancelled");
			return;
		}
		genLevel.cancel();  // (2026-11-17) the LEVELs as the Undo puts them
		char msg[64];
		capture(undoScratch);
		if (redo ? undo.redo(undoScratch, msg, sizeof(msg)) : undo.undo(undoScratch, msg, sizeof(msg)))
			applyState(undoScratch);
		guide.say("%s", msg);
	}

	/// Factory kit `i`: its sound, and with `withPattern` its pattern into the
	/// pattern on the pads. `keep`: Undo can take it back.
	void loadKit(int i, bool withPattern, bool keep = true) {
		if (i < 0 || i >= kKits)
			return;
		genLevel.cancel();  // (2026-11-17) a kit's own LEVELs
		if (withPattern)
			sceneGrid[clampInt(engine.current, 0, kPatterns - 1)] = -1;  // (lot2012 foret2) the kit's pattern: kGrid's
		if (keep) {
			char what[32];
			std::snprintf(what, sizeof(what), "kit %s loaded", kitName(i));
			keepUndo(UNDO_KIT | (withPattern ? UNDO_PATTERN : 0), what);
		}
		// A factory kit has every track's TUNE free (SCALE OFF): the tracks in
		// the key go back to free first, their locks and scenes with them.
		for (int t = 0; t < kTracks; t++)
			setScale(t, false);
		factoryKit(i, kitScratch, patScratch);
		if (opt(FO_LEVELS))  // (lot 25) mixed with the voices as they were: the kit does not move
			for (int t = 0; t < kTracks; t++)
				relevel(kitScratch.params + soundParam(t, 0), kitScratch.altMask[t], kitScratch.alt[t], true);
		// The sound of the eight tracks (step 1 and step 2) and the machine's
		// step-2 block (master bus, side chain); MASTER, MORPH, ENERGY and RATE
		// are the hand's.
		std::memcpy(param, kitScratch.params, sizeof(float) * kTracks * TP_COUNT);
		std::memcpy(param + kFxBase, kitScratch.params + kFxBase, sizeof(float) * (kParams - kFxBase));
		std::memcpy(names, kitScratch.names, sizeof(names));
		std::memcpy(engine.altMask, kitScratch.altMask, sizeof(engine.altMask));
		std::memcpy(engine.alt, kitScratch.alt, sizeof(engine.alt));
		// A factory kit has no track insert (the master bus's stays the machine's),
		// nor a sample (2026-11-04).
		for (core::Insert& ti : engine.trackIns)
			ti.s.clear();
		for (int t = 0; t < kTracks; t++)  // (v2 styles rythme) its tracks' TYPE of DRIVE (0 = SOFT: every kit of before)
			engine.trackIns[t].s.drive = kitScratch.drive[t];
		// (lot 0812) The insert a kit brings (a TRANSIENT on the kick of some
		// psy kits); none in every kit of before. A patch keeps its own.
		for (int t = 0; t < kTracks; t++) {
			const KitSound::Ins& in = kitScratch.ins[t];
			if (in.fx == core::IFX_NONE || in.fx >= core::IFX_COUNT)
				continue;
			core::InsertState& s = engine.trackIns[t].s;
			s.fx = in.fx;
			s.mix = in.mix;
			for (int j = 0; j < in.n; j++)
				if (in.k[j] < core::kInsertParams)
					s.p[in.fx][in.k[j]] = in.v[j];
		}
		for (int16_t& id : engine.sampleId)
			id = -1;
		for (int t = 0; t < kTracks; t++)
			syncTo(t, 0);
		if (withPattern) {
			engine.patterns[engine.current] = patScratch;
			sceneLevel.clear(engine.current);  // (r4) a kit with its pattern: a new start
			lvl.scene = -1;
			lvl.gliding = false;
		}
		kit = i;
		kitWithPattern = withPattern;
	}
	/// (lot 0812) The track inserts a factory kit brought (FOREST's TRANSIENT on
	/// its kick) taken off again: the module's start and a patch of before are
	/// read on FOREST as it was, without an insert (a text that names none keeps none).
	void clearKitInserts() {
		for (int t = 0; t < kTracks; t++) {
			core::InsertState& st = engine.trackIns[t].s;
			uint8_t drive = st.drive;
			st.clear();
			st.drive = drive;
		}
	}
	/// (v9 gen browse) A kit chosen by the hand (Browse, the panel's KIT menu):
	/// loaded as loadKit does (one entry of Undo, the style with it), and GEN's
	/// Style set to the kit's (GenSound.hpp kKitGenStyle), said once; the next
	/// Shift + New and MUTATE write in it, GEN SOUND draws in the kit's family.
	/// INIT has no style: GEN's stays.
	void browseKit(int i, bool withPattern) {
		if (i < 0 || i >= kKits)
			return;
		loadKit(i, withPattern);
		int st = kitGenStyle(i);
		if (st < 0) {
			gen.kit = -1;
			return;
		}
		gen.style = static_cast<uint8_t>(st);
		gen.kit = static_cast<int8_t>(i);
		guide.say("GEN style: %.8s%s", kGenStyleNames[st], kitGenStyleExact(i) ? "" : " (nearest)");
	}
	/// (v9 gen browse) The family GEN SOUND draws in: the kit Browse chose while
	/// it is the kit loaded and GEN's style is still its own; -1 = the style's kits.
	int genSoundFamily() const {
		if (gen.kit < 0 || gen.kit != kit || kitGenStyle(gen.kit) != gen.style)
			return -1;
		return kitFamilyOf(gen.kit);
	}

	/// A new FORET (2026-11-03, "vide"; the module's constructor and
	/// Initialize): the eight tracks EMPTY (the NONE voice, every setting at
	/// its init value, no name, no alternate sound, no insert, SCALE off), the
	/// machine's block at its defaults, no pattern, no kit. MASTER, MORPH,
	/// ENERGY and RATE are the hand's. No Undo (a start).
	/// (v1 coherence) Initialize: no scene keeps a sound (stored, or by hand), and
	/// the scene whose sound plays is the first (before, a scene stored before
	/// Initialize still held its sound: recalled, it brought back the old kit).
	void forgetSceneSounds() {
		for (int p = 0; p < kPatterns; p++) {
			sceneSound[p] = SceneSound();
			sceneHand[p] = SceneSound();
			sceneHandRate[p] = -1;
		}
		soundScene = lastShown = 0;
		glideScene = -1;
	}
	void startEmpty() {
		for (int t = 0; t < kTracks; t++)
			setScale(t, false);
		for (int i = 0; i < kTracks * TP_COUNT; i++)
			param[i] = paramDefault(i);
		for (int i = kFxBase; i < kParams; i++)
			param[i] = paramDefault(i);
		emptySound(soundScratch);
		for (int t = 0; t < kTracks; t++)
			putTrackSound(t, soundScratch, false);
		spaceRest();
		for (Pattern& p : engine.patterns)
			p.clear();
		lenHand = 0;
		kit = -1;
		kitWithPattern = false;
		paramsChanged = false;  // the module writes them to Rack itself (its constructor, onReset)
		for (float& v : engine.velTone)
			v = -1.f;
		finalSet(FO_ALL | FO_TAIL | FO_LEVELS | FO_VTONE);  // (final) a new FORET: the options of the final phase on; (corr rythme, C14) the musical mute too (A1)
		mutRowCommon = true;  // (r1) row 2 in the common order
	}
	/// What a Surface is made with (the first kit, FOREST, with its pattern
	/// in scene 1): the start of a patch saved before 2026-11-03, on which
	/// its text and its params are read (the module's fromJson), so that it
	/// loads as it was saved whatever it lacks.
	void startLegacy() {
		for (Pattern& p : engine.patterns)
			p.clear();
		engine.current = 0;
		finalSet(FO_TAIL);  // (lot 25) before the kit: its LEVELs as they were
		loadKit(0, true, false);
		clearKitInserts();  // (lot 0812) a patch of before had none from its kit
		// (final) a patch of before: as it played (its text's FINAL line says otherwise);
		// (corr2 rythme, R2, U6) but its mutes musical (the owner's exception): MUTE TAIL on.
		finalSet(FO_TAIL);
		mutRowCommon = false;  // (r1) its row 2 of before (the module's "mutRowCommon" says otherwise)
	}

	// --- events --------------------------------------------------------------------------
	Clock clock() const {
		Clock c;
		c.running = ctx.running;
		c.swing = ctx.swing;
		c.bpm = ctx.bpm * static_cast<float>(core::rateSpeed(rateClock.rate));  // the tempo of FORET's own time
		return c;
	}
	void setContext(const Context& c) {
		ctx = c;
		if (!scale::sameKey(c.key, engine.key))
			keyChanged(c.key);
		const bool keyMoved = keyKnown && !scale::sameKey(c.key, engine.key);
		keyKnown = true;
		engine.key = c.key;
		if (keyMoved)
			kickRefit();  // (corr2 rythme, R5)
		engine.scaleMask = scaleMask;
		// (final) While a MOD jack or route acts, ENERGY and MORPH as they play
		// (played, of the sample before): a tick decides its steps with them.
		sequencerReads(modLive ? played : param);
	}
	/// (final) What the sequencer reads outside the engine's params: ENERGY (the
	/// strip, the rack's, a transition's), FILL (ENERGY at its top, FILL held,
	/// the FILL latched of PAS, the rack FILL) and MORPH, from `p` (param, or
	/// played while a MOD jack acts). One place: setContext() and modPlay().
	void sequencerReads(const float* p) {
		float e = clampF(p[P_ENERGY] + rackOffset + transEnergy, 0.f, 1.f);
		engine.energy = e;
		engine.fill = e >= kFillEnergy || fillHeld || fillLatch || fillRack;  // FILL held (Shift + Accent, the panel), or PAS 4/5 CLIP
		engine.fillHand = fillHeld || fillLatch || fillRack;  // (2026-11-05) the rack FILL too
		engine.morphBars = clampInt(std::lround(p[P_MORPH]), 0, kMorphBarsMax);
	}
	bool modLive = false;      // (final) a MOD jack or route acted at the last sample: `played` is what plays
	uint32_t modPlays = 0;     // (final) how many times modPlay() ran (a test: once a sample)

	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		setContext(c);
		guide.onEvent(e, c.shift);
		switch (e.type) {
			case T::PadDown: padDown(e.row, e.col, e.value); break;
			case T::PadUp: padUp(e.row, e.col); break;
			case T::PadPressure: padPressure(e.row, e.col, e.value / 127.f); break;
			case T::ChannelPressure:
				for (int t = 0; t < kTracks; t++)
					if (pad[t].down)
						setPressure(t, e.value / 127.f);
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index);
				else
					lowerUp(e.index);
				break;
			case T::EncoderTouch:
				// (v10) Delete + a finger on Master (MACHINE 1/4): the trim of the scene back to 0 dB.
				if (e.down && deleteHeld && static_cast<int>(e.encoder) == 0 && paged() && devPage == kTabs.page(core::TAB_MACHINE, 0) && !held && altHeld < 0) {
					levelTrimZero();
					break;
				}
				voiceTouch(static_cast<int>(e.encoder), e.down);  // (final) VOICE / FAMILY waiting: let go = they land
				// The hand leaves the encoder: its next turn is another entry of Undo.
				if (!e.down)
					undo.endGesture(-1);
				liveTouch(static_cast<int>(e.encoder), e.down);
				break;
			case T::SceneButton: sceneButton(e.index, e.down); break;
			case T::Encoder: onEncoder(static_cast<int>(e.encoder), e.delta); break;
			case T::StripTouch:
				stripTouched = e.down;
				if (e.down) {  // (final) FO_STRIP: a new touch takes ENERGY once it passes it
					stripCaught = !opt(FO_STRIP);
					stripSide = 0;
				}
				break;
			case T::Strip:
				// ENERGY stays where the finger leaves it: the strip's rest position,
				// reported when the finger goes, is not a gesture.
				if (stripTouched && std::fabs(e.strip - stripRest) > 1e-4f)
					stripTo(clampF(e.strip, 0.f, 1.f));
				break;
			case T::Button: button(e.button, e.down); break;
			default: break;
		}
		setContext(c);
	}

	/// (final) The finger on the strip at `v`. FO_STRIP: ENERGY follows only
	/// once the finger is on it (within 3 %) or has crossed it (soft take-over);
	/// until then the display says where ENERGY is. Off: at once (before).
	static constexpr float kStripCatch = 0.03f;
	/// (corrjeu) The finger at `v` moves ENERGY: BOUNCE stays while it is not caught.
	bool stripTurns(float v) const {
		const float now = param[P_ENERGY];
		if (!stripTouched || std::fabs(v - stripRest) <= 1e-4f || v == now)
			return false;
		const int side = v < now - kStripCatch ? -1 : (v > now + kStripCatch ? 1 : 0);
		return stripCaught || side == 0 || (stripSide != 0 && side != stripSide);
	}
	void stripTo(float v) {
		if (!stripCaught) {
			float now = param[P_ENERGY];
			int side = v < now - kStripCatch ? -1 : (v > now + kStripCatch ? 1 : 0);
			if (side == 0 || (stripSide != 0 && side != stripSide))
				stripCaught = true;
			else {
				stripSide = side;
				guide.say("ENERGY %d%%: slide %.4s to catch", static_cast<int>(std::lround(now * 100.f)), side < 0 ? "up" : "down");
				return;
			}
		}
		param[P_ENERGY] = v;
	}
	void button(push::Button b, bool down) {
		using push::Button;
		switch (b) {
			case Button::Delete:
				if (down && trackHeld) {  // (corrjeu) Track held + Delete: ALL TRACKS back to 0
					allZero();
					break;
				}
				deleteHeld = down;
				if (down && jeuClear())
					deleteHeld = false;  // (v6) the pad held is not cleared on its way up
				break;
			case Button::Duplicate:
				dupHeld = down;
				dupSource = -1;
				break;
			case Button::Mute:
				muteHeld = down;
				if (down)
					muteDryWho = -1;  // (corr rythme, C14) the two presses of a dry cut: within one hold of Mute
				break;
			case Button::Solo: soloHeld = down; break;
			case Button::FixedLength: fixedHeld = down; break;
			case Button::Undo:
				if (down)
					undoPress(ctx.shift);  // Shift + Undo = redo
				break;
			case Button::Accent:
				if (!down) {
					if (accentFill && fillHeld) {
						fillHeld = false;
						setContext(ctx);
					}
					accentFill = false;
					break;
				}
				if (ctx.shift && !held) {
					// (2026-11-04) FILL left the row: Shift + Accent, held.
					// (2026-11-05, charter § live 4) In every view: Note, Clip,
					// Track, Device.
					fillHeld = accentFill = true;
					setContext(ctx);
					guide.say("FILL: FILL steps play while held");
				}
				else if (held)
					accentHeld();  // a step held: its accent (the grammar of every machine; (reana2) a page up too, as RACINE: it flipped the latch)
				else {
					accentLatch = !accentLatch;
					guide.say("ACCENT: %s", accentLatch ? "on" : "off");  // (uifin) said, as ROSEE's and CHANT's
				}
				break;
			// In / Out: the track before / after (the machines of eight voices).
			case Button::In:
			case Button::Out:
				if (down) {
					selectTrack((track + (b == Button::Out ? 1 : kTracks - 1)) % kTracks);
					guide.say("TRACK %d: %s", track + 1, names[track]);
				}
				break;
			case Button::Repeat:
				// Held: the held track pads roll; the scene buttons are the rates.
				repeatHeld = down;
				break;
			// The modes of every machine: Clip = PAS (the steps), Note = JOUER,
			// Track = CONSOLE. Each closes the pages of Device.
			case Button::Clip:
			case Button::Note:
			case Button::Track:
				if (b == Button::Track)
					allHold(down);
				if (down) {
					devicePage(0);
					setMode(b == Button::Clip ? MODE_STEP : b == Button::Note ? MODE_PLAY : MODE_MIX);
				}
				break;
			case Button::Record:
				if (down && ctx.shift) {  // (reanalyse 4, manques) Shift + Record = CAPTURE
					captureHits();
					break;
				}
				if (down) {
					record = !record;
					recKept = false;
					for (int t = 0; t < kTracks; t++)
						recS16[t] = -1;
					takeArmed = record;  // (2026-11-22) the first hit decides: an empty pattern = a take
					if (!record && takeEnd())
						break;
					guide.say(record ? (ctx.running ? "RECORD: the hits are written" : "RECORD: on, from Play") : "RECORD: off");
				}
				break;
			case Button::Quantize:
				if (down) {
					if (ctx.shift) {
						recQuantize = !recQuantize;
						guide.say(recQuantize ? "QUANTIZE: Record writes on the grid" : "QUANTIZE: Record keeps the timing");
					}
					else
						quantizeTrack();
				}
				break;
			case Button::Double:
				if (down && fixedHeld && mode == MODE_STEP)
					doubleTrack();  // (2026-11-04) LEN x2 of the row: Fixed Length + Double
				else if (down)
					doublePattern();
				break;
			// (2026-11-04) The arrows in Clip = PAGE < > (Shift: follow the
			// playhead, as Shift + PAGE did); Fixed Length + arrow = LEN - / +,
			// (lot1512 surface) Shift + Fixed Length + arrow = ROTATE.
			case Button::Left:
			case Button::Right:
				if (down && newHeld) {
					// (v1 coherence) Shift + New held: the page of styles of row 1 (core/StylePages.hpp).
					genArmed = false;
					newStyles.turn(b == Button::Right ? 1 : -1, kGenStyles);
					char m[40];
					newStyles.say(m, sizeof(m), kGenStyles, [](int s) { return kGenStyleNames[genStyleAtPlace(s)]; });  // (v6) by genre
					guide.say("%s", m);
					break;
				}
				if (!down || mode != MODE_STEP)
					break;
				// (lot1512 surface) "a button, a family": Fixed Length + arrow =
				// the length, as ORAGE and RECOLTE (LEN - / + of the track; Shift:
				// by 16 as LEN on the row); ROTATE moved to Shift + Fixed Length + arrow.
				if (fixedHeld && ctx.shift)
					rotateTrack(b == Button::Right ? 1 : -1);
				else if (fixedHeld)
					clipRow(b == Button::Right ? core::ROW_LEN_UP : core::ROW_LEN_DOWN);
				else if (ctx.shift) {
					follow = true;
					guide.say("PAGE: follows the playhead");
				}
				else {
					int pages = core::pagesOf(trackData(track).length), to = core::arrowPage(b, false, viewPage(), pages);
					if (to >= 0) {
						page = to;
						follow = false;
						guide.say("PAGE %d/%d: steps %d-%d", page + 1, pages, kWindow * page + 1, kWindow * page + kWindow);
					}
				}
				break;
			// New = MUTATE, Shift + New (let go) = GEN (Gen.hpp; the page PAS 3/3
			// GEN), Delete + New = back to the anchor (2026-11-03, Mutate.hpp).
			case Button::New:
				if (down && fixedHeld && !deleteHeld && !ctx.shift)
					freezeDice();  // (lot 0812D, verrous, G7) Fixed Length + New = FREEZE
				else if (down && deleteHeld)
					anchorBack();
				else if (down && ctx.shift) {
					newHeld = genArmed = true;
					newStyles.reset();  // (v1 coherence) row 1 = page 1; the arrows turn it
					guide.say("GEN on let go  pad: style / MUT");
				}
				else if (down)
					mutatePress();
				else if (newHeld) {
					newHeld = false;
					if (genArmed)
						genPress();
					genArmed = false;
				}
				break;
			default: break;
		}
	}

	// --- (corrjeu) ALL TRACKS: Track held + an encoder ------------------------------------
	/// One control of the eight tracks at once, as an offset (Engine::all): each track
	/// keeps its own setting and its locks. Track held + Delete = all back to 0. Track let
	/// go after it: the view of before the press.
	bool trackHeld = false;
	bool allTurned = false;       // an encoder or Delete while Track is held
	int allMode = 0, allPage = 0;  // the view of before
	static const char* allName(int k) {
		static const char* const n[foret::Engine::AL_COUNT] = {"CUTOFF", "RESO", "DECAY", "DRIVE", "OwnEcho", "OwnVerb", "REVERB", "ECHO"};
		return n[clampInt(k, 0, foret::Engine::AL_COUNT - 1)];
	}
	/// Before the view of Track comes (down), or once the finger goes.
	void allHold(bool down) {
		if (down) {
			allMode = mode;
			allPage = devPage;
			allTurned = false;
		}
		else if (trackHeld && allTurned) {
			undo.endGesture(-1);
			if (mode == MODE_MIX && !paged()) {
				setMode(allMode);
				devicePage(allPage);
			}
			guide.say(engine.allUsed() ? "ALL TRACKS on (Track blinks)" : "ALL TRACKS: all at 0");
		}
		trackHeld = down;
	}
	void allTurn(int e, int delta) {
		if (e < 0 || e >= foret::Engine::AL_COUNT)
			return;
		allTurned = true;
		char what[24];
		std::snprintf(what, sizeof(what), "ALL %s", allName(e));
		keepGesture(G_ALL + e, what);
		float& v = engine.all[e];
		const float was = v;
		v = clampF(v + 0.02f * static_cast<float>(delta) * (ctx.shift ? 0.1f : 1.f), -1.f, 1.f);
		if (std::fabs(v) < 5e-4f || (was != 0.f && (was < 0.f) != (v < 0.f)))
			v = 0.f;  // it stops on 0 on its way
	}
	void allZero() {
		allTurned = true;
		if (!engine.allUsed()) {
			guide.say("ALL TRACKS: all at 0");
			return;
		}
		keep("ALL TRACKS to 0");
		for (float& v : engine.all)
			v = 0.f;
		guide.say("ALL TRACKS: all at 0");
	}

	/// The Push went to another instrument: nothing stays held.
	void releaseAll() {
		trackHeld = false;
		held = 0;
		firstHeld = -1;
		heldCreated = heldEdited = false;
		altHeld = -1;
		deleteHeld = dupHeld = muteHeld = soloHeld = fixedHeld = false;
		voicePending = -1;  // (final) nothing waits to land
		for (bool& t : encTouched)
			t = false;
		newHeld = genArmed = false;
		repeatHeld = stripTouched = false;
		fillHeld = accentFill = false;
		sceneTurned = false;
		dupSource = -1;
		undo.endGesture(-1);
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();

		sceneHeld = -1;
		ratePadHeld = -1;
		for (int t = 0; t < kTracks; t++) {
			pad[t] = PadHold();
			engine.voice[t].pressure = 0.f;
		}
		guide.release();
	}

	// --- pads ----------------------------------------------------------------------------
	/// The page of 32 on the pads: the second one only for a track that has it.
	int viewPage() const { return trackData(track).length > kWindow ? page : 0; }

	void selectTrack(int t) {
		if (t == track)
			return;
		track = t;
		held = 0;
		firstHeld = -1;
	}

	/// (r1) Row 2 of Shift + New: the common order (charter: ALL, ..., ACCENTS
	/// before FILL) on a new FORET: ALL HATS PERC ACCENTS FILL; a patch of
	/// before ("mutRowCommon" absent): ALL HATS PERC FILL ACCENTS, as it was.
	bool mutRowCommon = false;
	int mutKindOfPad(int col) const {
		if (mutRowCommon && (col == MF_FILL || col == MF_ACCENTS))
			return col == MF_FILL ? MF_ACCENTS : MF_FILL;
		return col;
	}
	// (uifin) The pads under a finger, and those pressed in the view before: their release
	// does nothing (it let go another track held).
	uint64_t padsNow = 0, padsStale = 0;
	void padDown(int row, int col, int velocity) {
		const uint64_t bit = uint64_t(1) << ((row & 7) * 8 + (col & 7));
		padsNow |= bit;
		padsStale &= ~bit;
		// Shift + New held (2026-11-03): the bottom row = GEN in that style, row 2
		// = a mutation of one kind (ALL HATS PERC FILL ACCENTS).
		if (newHeld && (row == 0 || row == 1 || row == 2)) {  // (SONS4) row 3: the second page of styles
			genArmed = false;
			// (v1 coherence) row 1: the page shown; (v6) the styles by genre (kGenStyleOrder), row 3 the second page
			// (lot 1212 styles) row 3: the page after the one shown, as every machine
			// (page 1 shown: the second page, as before); the last page: none there
			const int place3 = newStyles.styleAtRow3(col, kGenStyles);
			int st = row == 0 ? genStyleAtPlace(newStyles.styleAt(col, kGenStyles)) : row == 2 ? (place3 >= 0 ? genStyleAtPlace(place3) : -1) : genStyleAtPlace(col + kGenStylePage);
			if ((row == 0 || row == 2) && st >= 0 && st < kGenStyles)
				genPress(st);
			else if (row == 1 && col < kMutKinds)
				mutateKind(mutKindOfPad(col));
			return;
		}
		// MOD CV IN / CV OUT: row 8 = LEARN (pads 1-4 / 1-2), Delete + pad = cleared.
		if (cvPage() && row == core::kModPadRow) {
			modPadDown(col);
			return;
		}
		// PAS 3/3 GEN: row 8 = KEEP, a pad a track (lit = kept).
		if (devPage == DP_GEN && row == core::kModPadRow) {
			genKeepToggle(col);
			return;
		}
		if (mode == MODE_MIX) {
			mixPad(row, col);
			return;
		}
		if (row >= kRowWindow) {
			stepDown(windowStep(row, col, viewPage()), velocity);
			return;
		}
		if (mode == MODE_STEP) {
			// Rows 4-1: the tracks (alternate, play / select, solo, mute).
			if (row == kRowAlt)
				trackPad(col, velocity, true);
			else if (row == kRowSelect)
				trackPad(col, velocity, false);
			else if (row == kRowSolo)
				toggleSolo(col, ctx.shift);  // (final) Shift = now, not on the bar
			else
				toggleMute(col, ctx.shift);
			return;
		}
		// Play.
		if (col < 4) {
			int t = (row % 2) * 4 + col;
			trackPad(t, velocity, row >= 2);
		}
		else if (row < 2) {
			repeatRate = rateAt(row, col);
			ratePadHeld = repeatRate;
			for (int t = 0; t < kTracks; t++)
				if (pad[t].down)
					pad[t].since = tickNow;
		}
		else if (row == 2)
			repeatVel = col - 4;
		else if (col == 4) {
			repeatLatch = !repeatLatch;
			guide.say(repeatLatch ? "REPEAT LATCH: on" : "REPEAT LATCH: off");
		}
	}

	void padUp(int row, int col) {
		const uint64_t bit = uint64_t(1) << ((row & 7) * 8 + (col & 7));
		padsNow &= ~bit;
		if (padsStale & bit) {
			padsStale &= ~bit;
			return;
		}
		if (mode == MODE_MIX || ((cvPage() || devPage == DP_GEN) && row == core::kModPadRow))
			return;
		if (row >= kRowWindow) {
			int i = windowStep(row, col, viewPage());
			for (int k = i % kWindow; k < kSteps && !held.has(i); k += kWindow)
				if (held.has(k))
					i = k;  // the page turned while this pad was down: the step it holds
			stepUp(i);
			return;
		}
		if (mode == MODE_STEP) {
			if (row == kRowSelect || row == kRowAlt)
				trackUp(col);
			return;
		}
		if (col < 4)
			trackUp((row % 2) * 4 + col);
		else if (row < 2 && rateAt(row, col) == ratePadHeld)
			ratePadHeld = -1;
	}

	/// The pressure of a held track pad: its destination is MOD > Press> (never hidden).
	void padPressure(int row, int col, float p) {
		if (mode == MODE_PLAY && row < 4 && col < 4)
			setPressure((row % 2) * 4 + col, p);
		else if (mode == MODE_STEP && (row == kRowSelect || row == kRowAlt))
			setPressure(col, p);
	}
	void setPressure(int t, float p) {
		if (!pad[t].down)
			return;
		pad[t].pressure = p;
		engine.voice[t].pressure = p;
	}

	float hitVelocity(int velocity) const {
		if (accentLatch)
			return 1.f;
		return (velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)) / 127.f;
	}

	void trackPad(int t, int velocity, bool alt) {
		if (muteHeld) {
			toggleMute(t, ctx.shift);
			return;
		}
		if (soloHeld) {
			toggleSolo(t, ctx.shift);
			return;
		}
		if (deleteHeld) {
			clearTrack(t);
			return;
		}
		if (dupHeld) {
			copyTrack(track, t);
			return;
		}
		selectTrack(t);
		if (alt) {
			altHeld = t;
			guide.say("ALT %d:%.8s turn=alternate", t + 1, names[t]);
		}
		pad[t].down = true;
		pad[t].alt = alt;
		pad[t].vel = accentLatch ? 127 : velocity;
		pad[t].pressure = 0.f;
		pad[t].since = tickNow;
		engine.voice[t].pressure = 0.f;
		float v = hitVelocity(velocity);
		engine.hitNow(t, v, alt);
		recordHit(t, v, alt, false);
		capKeep(t, v, alt);  // (reanalyse 4) for CAPTURE
		if (mode == MODE_PLAY) {  // (v2 styles rythme) JEU: this pad's roll
			jeuTrack = t;
			jeuHeld = 0.f;
			jeuChoice = -1;
			if (jeu[t].rate > 0.f)
				engine.rollStart(t, v, alt, jeu[t].rate, jeu[t].ramp, jeu[t].pitch, jeu[t].decay);
		}
	}
	/// Delete + a track pad: its steps cleared (Undo).
	void clearTrack(int t) {
		t = clampInt(t, 0, kTracks - 1);
		char what[32];
		std::snprintf(what, sizeof(what), "%s cleared", names[t]);
		keep(what);
		Track& tr = trackData(t);
		for (Step& s : tr.steps)
			s = Step();
		tr.pulses = 0;
		guide.say("DELETE: %s", what);
	}
	/// Duplicate + a track pad: track `from` copied over track `to` (Undo).
	void copyTrack(int from, int to) {
		from = clampInt(from, 0, kTracks - 1);
		to = clampInt(to, 0, kTracks - 1);
		if (from == to)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "%s copied to %d", names[from], to + 1);
		keep(what);
		trackData(to) = trackData(from);
		// One track in Core's key, the other not: the locks of TUNE play the same notes.
		if (scaleOn(from) != scaleOn(to))
			for (Step& st : trackData(to).steps)
				if (st.hasLock(TP_TUNE) && !core::nativeOffset(st.lock[st.lockAt(TP_TUNE)].value)) {
					int locked = st.hasLock(TP_VOICE) ? static_cast<int>(std::lround(st.lockValue(TP_VOICE))) : -1;
					st.setLock(TP_TUNE, convertTune(st.lockValue(TP_TUNE), locked >= 0 ? locked : voiceOf(from), scaleOn(from),
					                                locked >= 0 ? locked : voiceOf(to), scaleOn(to), c2Of(to)));
				}
		guide.say("DUPLICATE: %s", what);
	}
	void trackUp(int t) {
		if (t < 0 || t >= kTracks)
			return;
		pad[t].down = false;
		pad[t].pressure = 0.f;
		engine.voice[t].pressure = 0.f;
		if (altHeld == t)
			altHeld = -1;
		engine.rollStop(t);  // (v2 styles rythme) JEU: the roll ends with the finger
		if (jeuTrack == t) {
			jeuTrack = -1;
			for (int o = 0; o < kTracks; o++)
				if (pad[o].down && !pad[o].alt)
					jeuTrack = o;
		}
	}

	/// A mute of track `t` turned over. (final) With FO_MUTEBAR and the clock
	/// running it waits for FORET's next bar (the same gesture again: taken
	/// back); `now` (Shift where Shift is not the gesture itself) = at once.
	/// One entry of Undo (FO_MUTEBAR: the mutes are part of the state).
	void toggleMute(int t, bool now = false) {
		if (t < 0 || t >= kTracks)
			return;
		if (muteWaitsBar(now)) {
			bool waits = mutesAsked.ask(t, false, !engine.mute[t]);
			guide.say("%s: %s", names[t], !waits ? "mute taken back" : engine.mute[t] ? "plays on the bar" : "MUTED on the bar");
			return;
		}
		if (opt(FO_MUTEBAR))
			keep(engine.mute[t] ? "unmute" : "mute");
		mutesAsked.mute[t] = -1;
		engine.mute[t] = !engine.mute[t];
		guide.say("%s: %s", names[t], engine.mute[t] ? "MUTED" : "plays");
	}
	// (corr rythme, C14, T32) Mute held + the track's button twice within 300 ms:
	// the track muted at once and cut dry (5 ms, as a mute was before FO_TAIL);
	// the first press did what it always does. True: that was the second press.
	int64_t muteClock = 0;  // samples, counted by process()
	int muteDryWho = -1;
	int64_t muteDryAt = 0;
	bool muteDryTwice(int t) {
		if (t < 0 || t >= kTracks)
			return false;
		const bool twice = t == muteDryWho && muteClock - muteDryAt < static_cast<int64_t>(0.3f * engine.sampleRate);
		muteDryWho = twice ? -1 : t;
		muteDryAt = muteClock;
		if (!twice)
			return false;
		mutesAsked.mute[t] = -1;
		engine.mute[t] = true;
		engine.muteDry[t] = true;
		guide.say("%s: CUT dry", names[t]);
		return true;
	}
	/// (corr2 rythme, R2) MUTE TAIL (FX 6/7, encoder 8): on, a mute lets the tail
	/// ring (no new hit); off, the mutes close in 5 ms as before FO_TAIL.
	void setMuteTail(bool on) {
		if (on == opt(FO_TAIL))
			return;
		finalSet(on ? (finalOpts | FO_TAIL) : (finalOpts & ~FO_TAIL));
		guide.say("%s", on ? "MUTE TAIL on: tails ring" : "MUTE TAIL off: cut in 5 ms");
	}
	/// (corr2 rythme, R3, U1) Shift + Mute + the track's button: the track cut dry
	/// at once (5 ms, its sends with it, what waited for the bar taken back); a
	/// track muted already: heard again at once. All eight cut dry: FORET's echo
	/// and reverb returns close too (foret::Engine::returnsAllDry). `say`: the guide.
	void dryCutTrack(int t, bool say = true) {
		if (t < 0 || t >= kTracks)
			return;
		const bool was = engine.mute[t];
		mutesAsked.mute[t] = -1;
		if (opt(FO_MUTEBAR))
			keep(was ? "unmute" : "mute");
		engine.mute[t] = !was;
		engine.muteDry[t] = !was;
		if (say)
			guide.say("%s: %s", names[t], was ? "plays" : "CUT dry");
	}
	void toggleSolo(int t, bool now = false) {
		if (t < 0 || t >= kTracks)
			return;
		bool on = (engine.solo >> t) & 1u;
		if (muteWaitsBar(now)) {
			bool waits = mutesAsked.ask(t, true, !on);
			guide.say("%s: %s", names[t], !waits ? "solo taken back" : on ? "solo off on the bar" : "SOLO on the bar");
			return;
		}
		if (opt(FO_MUTEBAR))
			keep(on ? "solo off" : "solo");
		mutesAsked.solo[t] = -1;
		engine.solo = static_cast<uint8_t>(engine.solo ^ (1u << t));
		guide.say("%s: %s", names[t], (engine.solo >> t) & 1u ? "SOLO" : "solo off");
	}
	/// (final) A mute asked now waits for the bar: FO_MUTEBAR, the clock
	/// running and FORET playing (not asked `now`).
	bool muteWaitsBar(bool now) const { return opt(FO_MUTEBAR) && !now && ctx.running && engine.lastTick >= 0; }
	/// (final) What waits for the bar lands: on FORET's bar line (machineTick),
	/// or at once when the clock stops. One entry of Undo for them all.
	void landMutes() {
		if (!mutesAsked.any())
			return;
		keep("mutes on the bar");
		mutesAsked.land([this](int i, bool isSolo, bool value) {
			if (i < 0 || i >= kTracks)
				return;
			if (isSolo)
				engine.solo = static_cast<uint8_t>(value ? engine.solo | (1u << i) : engine.solo & ~(1u << i));
			else
				engine.mute[i] = value;
		});
	}
	/// (final) The pads of mute and solo of track `t` blink while their change waits for the bar.
	void waitingPads(core::Canvas& cv, int t, push::PushColor h) const {
		using push::PushColor;
		if (muteWaiting(t))
			cv.setPad(kRowMute, t, PushColor::Red, push::PadAnim::BlinkQuarter, push::dark(h));
		if (soloWaiting(t))
			cv.setPad(kRowSolo, t, PushColor::Yellow, push::PadAnim::BlinkQuarter, PushColor::DarkGrey);
	}
	uint8_t muteBits() const {
		uint8_t m = 0;
		for (int t = 0; t < kTracks; t++)
			m = static_cast<uint8_t>(m | (engine.mute[t] ? 1u << t : 0u));
		return m;
	}
	void setMuteBits(uint8_t m) {
		for (int t = 0; t < kTracks; t++)
			engine.mute[t] = (m >> t) & 1u;
	}
	bool muteWaiting(int t) const { return mutesAsked.waiting(t, false); }
	bool soloWaiting(int t) const { return mutesAsked.waiting(t, true); }

	/// The row above the pads in Clip with no step held: PAGE <, PAGE >, LEN -,
	/// LEN +, EUCLID, ROTATE, LEN x2, FILL (kClipRowNames).
	void clipRow(int b) {
		Track& tr = trackData(track);
		switch (b) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT: {
				if (ctx.shift) {
					follow = true;
					guide.say("PAGE: follows the playhead");
					break;
				}
				int pages = core::pagesOf(tr.length);
				page = clampInt(viewPage() + (b == core::ROW_PAGE_NEXT ? 1 : -1), 0, pages - 1);
				follow = false;
				guide.say("PAGE %d/%d: steps %d-%d", page + 1, pages, kWindow * page + 1, kWindow * page + kWindow);
				break;
			}
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				int n = ctx.shift ? kLenShift : 1;
				keepTrack("length");
				tr.length = static_cast<uint8_t>(clampInt(tr.length + (b == core::ROW_LEN_UP ? n : -n), 1, kSteps));
				lenByHand();
				trackChanged();
				guide.say("LENGTH: %d = %s", tr.length, trackBars(tr).t);
				break;
			}
			case CT_EUCLID:
				setEuclid(tr.pulses + (ctx.shift ? -1 : 1), tr.rotate, tr.length);
				if (tr.pulses)
					guide.say("EUCLID: %d / %d", tr.pulses, tr.length);
				else
					guide.say("EUCLID: off (the steps as written)");
				break;
			case CT_ROTATE: rotateTrack(ctx.shift ? -1 : 1); break;
			case CT_DOUBLE: doubleTrack(); break;
			case CT_FILL:
				fillHeld = true;
				setContext(ctx);
				guide.say("FILL: FILL steps play while held");
				break;
			default: break;
		}
	}
	void lowerUp(int b) {
		if (b == CT_FILL && fillHeld) {
			fillHeld = false;
			setContext(ctx);
		}
	}
	/// ROTATE: the Euclid's rotation when the track has one, else the steps
	/// written, one place (Shift: back).
	void rotateTrack(int d) {
		Track& tr = trackData(track);
		if (tr.pulses) {
			int n = tr.length;
			setEuclid(tr.pulses, ((tr.rotate + d) % n + n) % n, n);
			guide.say("ROTATE: %d", tr.rotate);
			return;
		}
		keepTrack("rotation");
		int n = tr.length;
		if (n < 2)
			return;
		if (d > 0) {
			Step last = tr.steps[n - 1];
			for (int i = n - 1; i > 0; i--)
				tr.steps[i] = tr.steps[i - 1];
			tr.steps[0] = last;
		}
		else {
			Step first = tr.steps[0];
			for (int i = 0; i < n - 1; i++)
				tr.steps[i] = tr.steps[i + 1];
			tr.steps[n - 1] = first;
		}
		guide.say("ROTATE: %s one step", d > 0 ? "late" : "early");
	}
	/// LEN x2: the selected track twice (its steps copied after themselves).
	void doubleTrack() {
		Track& tr = trackData(track);
		int n = tr.length;
		if (2 * n > kSteps) {
			guide.say("LEN x2: %d steps is the most", kSteps);
			return;
		}
		keepTrack("doubled");
		for (int i = 0; i < n; i++)
			tr.steps[n + i] = tr.steps[i];
		tr.length = static_cast<uint8_t>(2 * n);
		tr.pulses = 0;
		guide.say("LEN x2: %d steps", tr.length);
	}


	/// (final) PAS 1/4 encoder 7 (CLIP's before): FILL latched, right = on, left = off.
	void setFillLatch(bool on) {
		if (fillLatch != on) {
			fillLatch = on;
			setContext(ctx);
		}
		guide.say("FILL: %s", fillLatch ? "on (the FILL conditions are true), turn back = off" : "off");
	}
	/// Track = the console: row 1 mute, row 2 solo, rows 3-8 the level fader
	/// (six notches; the lit top pad again = 0). Shift held: the eight pads of
	/// the column are its pan (row 5 = the centre).
	void mixPad(int row, int col) {
		int t = col;
		char what[32];
		// (corrjeu, 24/12) A button held means what it means on Note, not a level.
		if ((muteHeld || soloHeld || deleteHeld || dupHeld) && row >= kFaderRow) {
			if (muteHeld)
				toggleMute(t, ctx.shift);
			else if (soloHeld)
				toggleSolo(t, ctx.shift);
			else if (deleteHeld)
				clearTrack(t);
			else
				copyTrack(track, t);
			return;
		}
		if (ctx.shift) {
			std::snprintf(what, sizeof(what), "pan of %s", names[t]);
			keep(what);
			param[trackParam(t, TP_PAN)] = kPanNotches[clampInt(row, 0, 7)];
		}
		else if (row == kRowMute)
			toggleMute(t);
		else if (row == kRowSolo)
			toggleSolo(t);
		else {
			int n = clampInt(row - kFaderRow, 0, kFaderNotches - 1);
			float& level = param[trackParam(t, TP_LEVEL)];
			std::snprintf(what, sizeof(what), "level of %s", names[t]);
			keep(what);
			level = faderNotch(level) == n && std::fabs(level - kFaderLevels[n]) < 0.01f ? 0.f : kFaderLevels[n];
			guide.say("%s: LEVEL %d", names[t], static_cast<int>(std::lround(level * 100.f)));
		}
		selectTrack(t);
	}
	/// The highest notch of the fader a level reaches, -1 = under the first.
	static int faderNotch(float level) {
		int top = -1;
		for (int n = 0; n < kFaderNotches; n++)
			if (level >= kFaderLevels[n] - 0.01f)
				top = n;
		return top;
	}
	/// The notch of the pan pads nearest a pan.
	static int panNotch(float pan) {
		int best = 0;
		for (int n = 1; n < 8; n++)
			if (std::fabs(pan - kPanNotches[n]) < std::fabs(pan - kPanNotches[best]))
				best = n;
		return best;
	}

	// --- steps ---------------------------------------------------------------------------
	/// (28/12) How long track `tr` lasts, in bars, at its SPEED and the machine's RATE.
	core::BarsWord trackBars(const Track& tr) const {
		const int sp = tr.speed < kTrackSpeeds ? tr.speed : kSpeedNormal;
		return core::barsWord(tr.length, rateClock.rate, kTicksPerStep * kSpeedDen[sp], kSpeedNum[sp]);
	}
	void stepDown(int i, int velocity) {
		Track& tr = trackData(track);
		if (fixedHeld) {
			keepTrack("length");
			lenByHand();
			tr.length = static_cast<uint8_t>(i + 1);
			trackChanged();
			guide.say("LAST STEP: %d = %s", tr.length, trackBars(tr).t);
			return;
		}
		if (i >= tr.length) {
			guide.say("STEP %d: past the length (%d)", i + 1, tr.length);
			return;
		}
		Step& s = tr.steps[i];
		char what[32];
		if (deleteHeld) {
			if (s.on || !s.plain()) {
				std::snprintf(what, sizeof(what), "%s step %d erased", names[track], i + 1);
				keep(what);
			}
			s = Step();
			return;
		}
		if (dupHeld) {
			// Duplicate + the source step + the target step.
			if (dupSource < 0) {
				dupSource = i;
				guide.say("COPY STEP %d: tap where it goes", i + 1);
			}
			else if (i != dupSource) {
				std::snprintf(what, sizeof(what), "step %d copied", dupSource + 1);
				keep(what);
				tr.steps[i] = tr.steps[dupSource];
				guide.say("STEP %d COPIED TO %d", dupSource + 1, i + 1);
			}
			return;
		}
		if (ctx.shift) {  // a soft step, or a soft step back to a full one
			std::snprintf(what, sizeof(what), "velocity of step %d", i + 1);
			keep(what);
			if (s.on && s.vel <= kGhostVelocity)
				s.vel = 100;
			else {
				s.on = 1;
				s.vel = kGhostVelocity;
			}
			return;
		}
		held.set(i);
		if (firstHeld < 0) {
			firstHeld = i;
			heldTime = 0.f;
			heldEdited = false;
			heldCreated = !s.on;
		}
		if (!s.on) {
			std::snprintf(what, sizeof(what), "%s step %d on", names[track], i + 1);
			keep(what);
			s.on = 1;
			s.vel = static_cast<uint8_t>(accentLatch ? 127 : (velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)));
		}
	}

	void stepUp(int i) {
		if (!held.has(i))
			return;
		held.reset(i);
		if (i == firstHeld) {
			// A plain tap on a step that was on turns it off; a step held longer,
			// or edited while held, stays.
			if (!heldCreated && !heldEdited && heldTime < kHoldSeconds) {
				Step& s = trackData(track).steps[i];
				char what[32];
				std::snprintf(what, sizeof(what), "%s step %d off", names[track], i + 1);
				keep(what);
				s.on = 0;
			}
			firstHeld = -1;
		}
		if (!held)
			firstHeld = -1;
	}

	// --- the attributes of a step (core/StepGrammar.hpp) -------------------------------
	/// What FORET's steps have of the common attributes: NOTE is the step's TUNE
	/// and LENGTH its DECAY (two locks), RATCH the places of kRatchets (1, 2,
	/// 3, 4, 6, 8), no SLIDE (a drum does not slide: "--").
	/// (lot 0812D, verrous) SLIDE = the locks slide (off / LOCK, G2; a drum's
	/// pitch never), Shift + RATCH = the roll's shape (G6).
	static core::StepLimits stepLimits() {
		core::StepLimits l;
		l.condCount = kConds;
		l.microMax = kMicroMax;
		l.ratchMax = 6;
		l.pitchSlide = false;
		l.lockSlide = true;
		l.rollShapes = true;
		l.rollMax = core::RS_FLAM;  // (lot2012 foret2) FORET plays the flam
		return l;
	}
	static core::StepAttrs attrsOf(const Step& s) {
		core::StepAttrs a;
		a.vel = s.vel;
		a.prob = s.prob;
		a.cond = s.cond;
		a.micro = s.micro;
		a.ratch = ratchetIndex(s.ratchet) + 1;
		a.glide = s.glide;  // (lot 0812D, verrous)
		a.roll = s.roll;
		return a;
	}
	static void attrsInto(const core::StepAttrs& a, Step& s) {
		s.vel = static_cast<uint8_t>(clampInt(a.vel, 1, 127));
		s.prob = static_cast<uint8_t>(clampInt(a.prob, 0, 100));
		s.cond = static_cast<uint8_t>(clampInt(a.cond, 0, kConds - 1));
		s.micro = static_cast<int8_t>(clampInt(a.micro, -kMicroMax, kMicroMax));
		s.ratchet = static_cast<uint8_t>(kRatchets[clampInt(a.ratch - 1, 0, 5)]);
		s.glide = a.glide ? 1 : 0;  // (lot 0812D, verrous)
		s.roll = static_cast<uint8_t>(clampInt(a.roll, 0, core::kRollShapes - 1));
	}
	/// The two attributes that are locks: NOTE = TUNE, LENGTH = DECAY.
	static int attrLock(int attr) { return attr == core::SA_NOTE ? TP_TUNE : attr == core::SA_LENGTH ? TP_DECAY : -1; }
	/// The names of the conditions, for the display ("-", "FILL", "1:2"...).
	static const char* const* condNames() {
		static char text[kConds][8];
		static const char* ptr[kConds];
		static qt::Built made{false};
		if (!made) {
			for (int c = 0; c < kConds; c++) {
				condName(c, text[c], sizeof(text[c]));
				ptr[c] = text[c];
			}
			made = true;
		}
		return ptr;
	}

	/// The row above the pads while steps are held: COND <, COND >, PROB <,
	/// PROB >, RATCH <, RATCH >, EARLY, LATE, on each of them.
	void stepButton(int b) {
		Track& tr = trackData(track);
		heldEdited = true;
		char what[32];
		std::snprintf(what, sizeof(what), "step %d settings", (firstHeld >= 0 ? firstHeld : 0) + 1);
		keep(what);
		core::StepLimits lim = stepLimits();
		for (int i = 0; i < kSteps; i++) {
			if (!held.has(i))
				continue;
			Step& s = tr.steps[i];
			core::StepAttrs a = attrsOf(s);
			if (core::heldTool(b, a, lim))
				attrsInto(a, s);
		}
	}
	/// (lot 0812D, verrous, G7) Fixed Length + New: FREEZE. What the dice of
	/// the pattern that plays decided on the last pass of each track (its
	/// probabilities, its A:B, PRE and NEI: core::DiceMemo) written in its
	/// steps: a step that played plays always (100 %, no condition), one that
	/// did not is off. FILL and 1ST are the player's: left. One entry of Undo.
	/// Returns the steps written.
	int freezeDice() {
		Pattern& pat = engine.patterns[engine.current];
		int n = 0;
		for (int pass = 0; pass < 2; pass++) {
			for (int t = 0; t < kTracks; t++) {
				Track& tr = pat.track[t];
				for (int i = 0; i < tr.length && i < kSteps; i++) {
					Step& s = tr.steps[i];
					// (lot 1412, condverrou) The locks whose condition is dice (A:B, PRE,
					// NEI): one that played on the last pass plays always, one that did
					// not goes (a RATCH / VEL lock that played becomes the step's own).
					if (engine.dicePat[t] == engine.current && s.on && engine.lockSeen[t][i])
						for (int l = s.nlocks - 1; l >= 0; l--) {
							const Lock lk = s.lock[l];
							if (!((engine.lockSeen[t][i] >> l) & 1u) || !core::trigCondIsDice(lk.cond))
								continue;
							if (pass == 0) {
								n++;
								continue;
							}
							const bool played = (engine.lockPlayed[t][i] >> l) & 1u;
							if (played && !pseudoLock(lk.id)) {
								s.lock[l].cond = COND_NONE;
								continue;
							}
							if (played && lk.id == kLockMicro)  // (lot 1512, verrous)
								s.micro = static_cast<int8_t>(Step::pseudoMicro(lk.value));
							else if (played)
								(lk.id == kLockRatch ? s.ratchet : s.vel) = static_cast<uint8_t>(lk.id == kLockRatch ? Step::pseudoRatch(lk.value) : Step::pseudoVel(lk.value));
							s.clearLock(lk.id);
						}
					bool plays = false;
					if (engine.dicePat[t] != engine.current || !s.on || !s.conditional() || (s.cond != COND_NONE && !core::trigCondIsDice(s.cond)) ||
					    !engine.dice[t].result(i, plays))
						continue;
					if (pass == 0) {
						n++;
						continue;
					}
					s.on = plays ? 1 : 0;
					s.prob = 100;
					s.cond = COND_NONE;
				}
			}
			if (pass == 0) {
				if (n == 0) {
					guide.say("%s", ctx.running ? "BAKE: no dice on this pass" : "BAKE: play it a pass first");
					return 0;
				}
				keep("dice frozen");
			}
		}
		for (core::DiceMemo& d : engine.dice)
			d.clear();
		std::memset(engine.lockSeen, 0, sizeof(engine.lockSeen));  // (lot 1412, condverrou)
		guide.say("BAKE: %d steps written", n);
		return n;
	}

	/// Accent with steps held: their accent (127), or back to 100.
	void accentHeld() {
		Track& tr = trackData(track);
		heldEdited = true;
		keep("accent of a step");
		bool on = firstHeld >= 0 && tr.steps[firstHeld].vel < kAccentVelocity;
		for (int i = 0; i < kSteps; i++)
			if (held.has(i)) {
				tr.steps[i].on = 1;
				tr.steps[i].vel = static_cast<uint8_t>(on ? kAccentVelocity : 100);
			}
		guide.say("STEP %d ACCENT: %s", (firstHeld >= 0 ? firstHeld : 0) + 1, on ? "on" : "off");
	}
	/// Encoder `attr` turned with steps held in Clip: their attribute.
	void attrTurnHeld(int attr, int delta) {
		if (condTurn) {  // (lot 1412, condverrou) Fixed Length held: a lock's condition
			attrCondTurn(attr, delta);
			return;
		}
		Track& tr = trackData(track);
		heldEdited = true;
		keepGesture(G_ATTR + attr, core::kAttrNames[attr]);
		core::StepLimits lim = stepLimits();
		int k = attrLock(attr);
		if (attr == core::SA_NOTE && breakOf(track))
			k = TP_X3;  // (sons2, breaks) a break: NOTE = the step's SLICE
		for (int i = 0; i < kSteps; i++) {
			if (!held.has(i))
				continue;
			Step& s = tr.steps[i];
			if (k >= 0) {
				if (deleteHeld)
					s.clearLock(k);
				else if (!s.setLock(k, storeLock(track, k, soundNudge(track, k, s.lockValue(k, param[soundParam(track, k)]), delta, ctx.shift))))
					sayFull(i);
				else if (k == TP_TUNE && i == firstHeld)
					sayTune(track, s.lockValue(k, lockBase(track, k)));  // NOTE in the key: "KICK  A1"
				continue;
			}
			core::StepAttrs a = attrsOf(s);
			if (core::attrTurn(attr, delta, ctx.shift, a, lim))
				attrsInto(a, s);
		}
	}

	/// The row above the pads: the tabs while a page of Device is up and in
	/// Clip (2026-11-04; before, PAGE / LEN / the four tools, or the trig of
	/// the held steps: clipRow and stepButton, the panel's); in Note and
	/// Track the eight tracks (Shift = mute, Delete = clear, Duplicate = copy
	/// the selected track there).
	/// (2026-11-05, rapport_machines FORET #5) The strip touched + a track's
	/// button: that track's next ENERGY mode (OFF > EUCLID > THIN > GHOST >
	/// THIN+GH), one entry of Undo; line 4 shows the eight, the row lights
	/// the tracks that follow ENERGY.
	void energyModeNext(int t) {
		if (t < 0 || t >= kTracks)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "%s ENERGY mode", names[t][0] ? names[t] : "track");
		keep(what);
		setTrackSetting(t, EX_EMODE, (trackData(t).emode + 1) % kEnergyModes);
	}
	void lowerDown(int b) {
		if (stripTouched) {
			energyModeNext(b);
			return;
		}
		// (2026-11-04) Clip too, steps held or not: the tabs. PAGE < > = the
		// arrows, LEN = PAS 1 and Fixed Length + step, EUCLID / ROTATE = PAS
		// 1-2, LEN x2 = Fixed Length + Double, ROTATE of the steps written =
		// Shift + Fixed Length + the arrows (lot1512 surface; Fixed Length + the
		// arrows = LEN), FILL = Shift + Accent held; a step's
		// settings are on the encoders.
		// (reana2) Mute / Solo held + the row = that track's mute / solo there
		// too (charter § live 10): holding Mute to open a tab means nothing.
		if ((paged() || mode == MODE_STEP) && (muteHeld || soloHeld)) {
			if (muteHeld && ctx.shift) {  // (corr2 rythme, R3, U1) Shift + Mute + the row: dry, now
				dryCutTrack(b);
				return;
			}
			if (muteHeld)
				toggleMute(b, ctx.shift);
			else
				toggleSolo(b, ctx.shift);
			return;
		}
		if (paged() || mode == MODE_STEP) {
			tabPress(b);
			guide.flash = core::Guide::Flash::None;  // the tabs say it, unhidden
			return;
		}
		int t = b;
		// (corr2 rythme, R3, U1) Shift + Mute + the row = the dry cut (the two presses
		// within 300 ms went: a second press takes a mute that waits back).
		if (muteHeld && ctx.shift) {
			dryCutTrack(t);
			return;
		}
		// (corr surface, B14 / T6) Mute held + the row only (Shift + the row no longer
		// mutes: one gesture, the charter's).
		if (muteHeld) {
			toggleMute(t, ctx.shift);
			return;
		}
		if (soloHeld) {
			toggleSolo(t, ctx.shift);
			return;
		}
		if (deleteHeld || dupHeld) {
			trackPad(t, 100, false);
			return;
		}
		selectTrack(t);
	}

	void setMode(int m) {
		if (m != mode) {  // (uifin) the tracks and the rate held are let go with the view (REPEAT LATCH stays)
			for (int t = 0; t < kTracks; t++)
				if (pad[t].down)
					trackUp(t);
			ratePadHeld = -1;
			padsStale = padsNow;
		}
		mode = m;
		held = 0;
		firstHeld = -1;
		altHeld = -1;
		dupSource = -1;
		if (fillHeld && !accentFill) {  // (2026-11-05) Shift + Accent held goes on in the next view
			fillHeld = false;
			setContext(ctx);
		}
		static const char* const kSay[kModes] = {"CLIP: the steps of the track", "NOTE: play the eight tracks", "TRACK: the console"};
		guide.say("%s", kSay[m]);
	}

	// --- the eight tabs of Device (core/Tabs.hpp) ----------------------------------------
	/// Core's Device button (Instrument::ownDevicePage): 0 = no page, a flat page
	/// of kTabs, or Instrument's asks: 0xFF Device (the next sub-page of the tab
	/// shown, or the tab shown last), 0xFE Shift + Device, 0xFD Add Effect (FX).
	/// (2026-11-13, ultime v2_a) Add Effect on FX 5/5 SEND/DUCK: the insert of the
	/// channel of Push Core FORET is heard on (Instrument::askChannelInsert, the
	/// module asks); Core's display says where and how to close (Volume). True:
	/// that, no page here. Anywhere else Add Effect stays the track's insert.
	bool coreInsertWanted(int q) {
		if (q != 0xFD || devPage != DP_TSEND)
			return false;
		guide.say("CORE INSERT  Volume = close");
		return true;
	}
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)  // Add Effect (2026-11-04): the selected track's insert, FX 2/5, always
			q = DP_TINSERT;
		q = clampInt(q, 0, kDevPages);
		nav.show(kTabs, q);
		devPage = q;
	}
	/// A button of the row above the pads while a page is up: that tab.
	void tabPress(int tab) {
		if (nav.press(kTabs, tab))
			devicePage(nav.shown);
	}

	// --- silent (2026-11-02): a scene of Session says "nothing" ----------------------------
	// The sequencer stops deciding steps (the hits already ringing ring out, a
	// pad by hand still plays, the clock goes on). A scene asked then (Session,
	// a scene button) plays again from its first step on Core's next bar, in
	// time with the others; at once with the clock stopped. Not saved.
	int wakeTo = -1;  // the scene that ends the silence on Core's next bar, -1 = none
	void rest() {
		wakeTo = -1;
		if (engine.resting)
			return;
		engine.resting = true;
		engine.pending.clear();  // what was decided ahead is not to play
		engine.queued = -1;
		engine.switchAt16 = -1;
		engine.morphFrom = -1;
		coreQueued = false;
		kickDirty = true;
		guide.say("FORET silent: a scene wakes it");
	}
	bool resting() const { return engine.resting; }
	/// The scene Session sees waiting.
	int queuedShown() const { return wakeTo >= 0 ? wakeTo : engine.queued; }
	void wakeNow() {
		wakeTo = -1;
		if (!engine.resting)
			return;
		engine.resting = false;
		engine.morphFrom = -1;  // no morph out of the silence
		kickDirty = true;
	}

	void selectPattern(int p) {
		chainLanding = -1;  // (2026-11-04) the hand's: a recall with its Undo
		held = 0;
		firstHeld = -1;
		if (engine.resting) {
			if (ctx.running && engine.lastTick >= 0 && p >= 0 && p < kPatterns) {
				wakeTo = p;  // on Core's next bar (onTick: launch)
				return;
			}
			wakeNow();
		}
		// Off NORMAL (or to a scene stored at another RATE) the scene waits for
		// Core's bar, not FORET's own: launch() takes it there.
		if (coreQueued && p == engine.current) {
			coreQueued = false;
			engine.queued = -1;
			return;
		}
		bool otherRate = p >= 0 && p < kPatterns && sceneRate[p] >= 0 && sceneRate[p] != rateAsked();
		if (ctx.running && engine.lastTick >= 0 && p >= 0 && p < kPatterns && p != engine.current
		    && (rateClock.rate != core::RATE_NORMAL || rateClock.waiting() || otherRate)) {
			coreQueued = true;
			engine.queued = p;
			engine.switchAt16 = -1;
			return;
		}
		coreQueued = false;
		rateLeaving = rateAsked();  // AUTO STORE: the RATE the scene left played at
		engine.select(p, clock());
		if (!ctx.running && p >= 0 && p < kPatterns && sceneRate[p] >= 0)
			param[P_RATE] = static_cast<float>(sceneRate[p]);
		syncSceneSound();
		rateLeaving = -1;
	}
	/// Pattern `p` from its first step on the bar line `tick` of Core (a scene
	/// that waited for the bar, Session's EVERYBODY ON THE BAR), with its RATE.
	void launch(int p, int64_t tick) {
		if (p < 0 || p >= kPatterns)
			return;
		coreQueued = false;
		keepRestart(p);  // AUTO STORE: the scene that plays, from its first step: kept
		rateLeaving = rateAsked();  // AUTO STORE: the RATE the scene left played at
		if (sceneRate[p] >= 0)
			param[P_RATE] = static_cast<float>(sceneRate[p]);
		rateClock.ask(rateAsked(), ctx.running);
		int64_t at = rateClock.realign(tick, [&](int64_t t) { machineTick(t, ctx); });
		engine.launch(p, at);
		wakeNow();  // a scene on the bar ends a silence
		syncSceneSound();
		rateLeaving = -1;
	}
	int rateAsked() const { return core::rateOf(param[P_RATE]); }
	/// Shift + a scene: that scene now, from where the bar is, with the morph.
	void jumpPattern(int p) {
		if (!ctx.running || engine.lastTick < 0) {
			selectPattern(p);
			return;
		}
		keepRestart(p);  // AUTO STORE: the scene that plays, from its first step: kept
		coreQueued = false;  // (relecture) a scene that waited for the bar is off: the chain goes on
		rateLeaving = rateAsked();  // (relecture) with its RATE, as launch() (on Core's next bar: onTick)
		if (p >= 0 && p < kPatterns && sceneRate[p] >= 0)
			param[P_RATE] = static_cast<float>(sceneRate[p]);
		engine.launch(p, engine.lastTick / kTicksPerStep * kTicksPerStep);
		wakeNow();
		held = 0;
		firstHeld = -1;
		syncSceneSound();
		rateLeaving = -1;
	}
	/// A pattern into another slot (Undo takes it back), and its sound: stored,
	/// the sound that plays; copied, the sound the scene copied keeps (or the
	/// one that plays, if it keeps none).
	void copyPattern(int from, int to, const char* verb) {
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s %s", session::sceneTag(to), verb);
		int was = engine.current;
		engine.current = to;
		keepUndo(UNDO_PATTERN | UNDO_SCENE, what, to);
		engine.current = was;
		engine.patterns[to] = engine.patterns[from];
		sceneLevel.copy(from, to);  // (r4)
		bool stored = !std::strcmp(verb, "stored");
		// Stored: with the RATE that plays (copied: the one of the scene copied).
		sceneRate[to] = stored ? rateAsked() : sceneRate[from];
		if (!stored && sceneSound[from].stored)
			sceneSound[to] = sceneSound[from];
		else
			takeSound(sceneSound[to]);
		// (2026-11-05) A gesture of the hand: what Select + scene brings back.
		sceneHand[to] = sceneSound[to];
		sceneHandRate[to] = sceneRate[to];
		guide.say("SCENE %s: %s", session::sceneTag(to), verb);
	}

	// --- the sound of the scenes (charter § 5: a scene is the whole state) ------------------
	/// The sound that plays now, into `out`.
	void takeSound(SceneSound& out) const {
		out.stored = true;
		for (int i = 0; i < kSceneParams; i++)
			out.params[i] = param[sceneParamId(i)];
		std::memcpy(out.names, names, sizeof(names));
		std::memcpy(out.altMask, engine.altMask, sizeof(out.altMask));
		std::memcpy(out.alt, engine.alt, sizeof(out.alt));
		out.ins = engine.ins.s;
		for (int t = 0; t < kTracks; t++)
			out.trackIns[t] = engine.trackIns[t].s;
		std::memcpy(out.sampleId, engine.sampleId, sizeof(out.sampleId));
		for (int t = 0; t < kTracks; t++)
			out.sync[t] = syncOf(t);
		out.mutes = opt(FO_MUTEBAR) ? static_cast<int16_t>(muteBits()) : -1;  // (final)
		out.afill = static_cast<int8_t>(autoFill);  // (lot2012 restes3)
	}
#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a scene's sound (takeSound()) ---------
	SceneSound allKept, allLive;
	core::AllMark allMark;
	void allTake() { takeSound(allKept); }
	const SceneSound& allNow() {
		takeSound(allLive);
		return allLive;
	}
	int allScene() const { return engine.current; }
	void allCapture(State& st) const { capture(st); }
	float* allAt(int id) {
		for (int i = 0; i < kSceneParams; i++)
			if (sceneParamId(i) == id)
				return &allKept.params[i];
		return nullptr;
	}
	template <class F>
	void allEach(F f) {
		for (int p = 0; p < kPatterns; p++)
			if (sceneSound[p].stored)
				f(sceneSound[p]);
	}
	/// Not the mutes nor AUTO FILL. What a voice names itself (C1, C2, X1-X6): the scenes where the track plays that voice.
	template <class M>
	static void allVisit(M& m) {
		auto one = [](auto& q, int i) {
			const int id = sceneParamId(i);
			const ParamDef& d = id >= kMachineFirst ? machineDef(id).d : soundParamDef(soundIndex(id));
			q.set([i](auto& s) -> auto& { return s.params[i]; }, d.min, d.max, d.stepped);
		};
		for (int t = 0; t < kTracks; t++) {
			const int at = t * kSoundParams;
			for (int k = 0; k < kSoundParams; k++)
				if (k == TP_TUNE || k == TP_DECAY || k == TP_LEVEL || k == TP_PAN || k >= TP_COUNT)
					one(m, at + k);
			m.family([at](auto& s) -> auto& { return s.params[at + TP_VOICE]; }, [&](auto& q) {
				for (int k : {TP_C1, TP_C2, TP_X1, TP_X2, TP_X3, TP_X4, TP_X5, TP_X6})
					one(q, at + k);
				q.set([t](auto& s) -> auto& { return s.sampleId[t]; }, 0.f, 0.f, true);
				q.raw([t](auto& s) -> auto& { return s.names[t]; });
			});
			m.set([t](auto& s) -> auto& { return s.altMask[t]; }, 0.f, 0.f, true);
			m.set([t](auto& s) -> auto& { return s.sync[t]; }, 0.f, 0.f, true);
			for (int k = 0; k < kLockParams; k++) {
				const ParamDef& d = soundParamDef(k);
				m.set([t, k](auto& s) -> auto& { return s.alt[t][k]; }, d.min, d.max, d.stepped);
			}
			core::allInsert(m, [t](auto& s) -> auto& { return s.trackIns[t]; });
			for (int k = 0; k < LY_COUNT; k++) {
				float lo, hi;
				layerRange(k, lo, hi);
				m.set([t, k](auto& s) -> auto& { return s.trackIns[t].lay[k]; }, lo, hi, layerStepped(k));
			}
			for (int k = 0; k < DI_COUNT; k++)  // (29/12)
				m.set([t, k](auto& s) -> auto& { return s.trackIns[t].dirt[k]; }, dirtDef(k).min, dirtDef(k).max, dirtDef(k).steps != nullptr);
		}
		for (int i = kTracks * kSoundParams; i < kSceneParams; i++)
			one(m, i);
		core::allInsert(m, [](auto& s) -> auto& { return s.ins; });
	}
#endif
	static bool sceneStepped(int i) {
		int id = sceneParamId(i);
		return id >= kMachineFirst ? machineDef(id).d.stepped : soundParamDef(soundIndex(id)).stepped;
	}
	/// Scene `p` took over: its sound comes in, if it keeps one (Undo takes it
	/// back: one Undo, the sound before). With MORPH the continuous params glide
	/// over the morph's bars (glideStep() each tick); the switches (voices,
	/// filter types, LFO shapes...) change at once.
	/// AUTO STORE on: the scene left first keeps what it played (keepLeaving),
	/// in the same entry of Undo as the recall; "SCENE 2 kept > SCENE 3".
	void sceneSoundIn(int p) {
		int was = soundScene;
		core::tempLeave();  // (corrjeu) TEMP
		soundsRest();
		if (xf.active()) {  // launched with the crossfader between the two
			if (was != p)
				rackXfadeEnd(core::XF_DROP);
			xf.end();
		}
		const bool xfLeft = xf.leaves(was, undo.serial);  // before this recall's own entry
		bool wasGliding = glideScene >= 0 && glideScene == was;
		soundScene = p;
		glideScene = -1;
		// A scene recalled is one entry of Undo: the scene before, its sound and
		// its pattern come back with it (the state is taken before the sound
		// comes in; the scene that played is the one before the recall).
		// (2026-11-04) Not the chain's: it is not a gesture (a long chain filled the Undo).
		bool byChain = p == chainLanding;
		chainLanding = -1;
		bool kept = recallKept;  // (2026-11-05) Select + scene: the reload's entry covers it
		recallKept = false;
		if (State* st = byChain || kept ? nullptr : undo.keep("scene %s recalled", session::sceneTag(p))) {
			capture(*st);
			st->current = was >= 0 && was < kPatterns ? was : p;
		}
		// (2026-11-05) wave 3: the rack crossfader took this scene: the scene
		// left keeps what it played before the hand slid it (not B's sound).
		bool xfTaken = xfLeft && was != p;
		xf.taken = false;
		if (autoStore && was >= 0 && was < kPatterns && p >= 0 && p < kPatterns) {
			if (xfTaken) {
				float now[kSceneParams];
				for (int k = 0; k < kSceneParams; k++) {
					now[k] = param[sceneParamId(k)];
					param[sceneParamId(k)] = xf.from[k];
				}
				keepLeaving(was, false);
				for (int k = 0; k < kSceneParams; k++)
					param[sceneParamId(k)] = now[k];
			}
			else
				keepLeaving(was, wasGliding);
			guide.say("SCENE %s kept > SCENE %s%s", session::sceneTag(was), session::sceneTag(p), engine.morphFrom >= 0 ? " morph" : "");
			lastShown = engine.current;  // said: the tick does not say it again
		}
		if (p < 0 || p >= kPatterns || !sceneSound[p].stored) {
			if (sounds.open)
				takeTrackSound(sounds.track, soundKeep);  // the sound of the scene that comes: what leaving the browser gives back
			return;
		}
		const SceneSound& sc = sceneSound[p];
		engine.ins.s = sc.ins;  // its insert at once (a change of effect fades over 5 ms)
		for (int t = 0; t < kTracks; t++)
			engine.trackIns[t].s = sc.trackIns[t];  // and the tracks' (a scene of before: none)
		std::memcpy(engine.sampleId, sc.sampleId, sizeof(engine.sampleId));  // and their samples (2026-11-04; a scene of before: none)
		for (int t = 0; t < kTracks; t++)
			syncTo(t, sc.sync[t]);
		std::memcpy(names, sc.names, sizeof(names));
		std::memcpy(engine.altMask, sc.altMask, sizeof(engine.altMask));
		std::memcpy(engine.alt, sc.alt, sizeof(engine.alt));
		if (opt(FO_MUTEBAR) && sc.mutes >= 0) {  // (final) its mutes, on its bar (a scene of before: the hand's stay)
			setMuteBits(static_cast<uint8_t>(sc.mutes));
			for (int t = 0; t < kTracks; t++)
				mutesAsked.mute[t] = -1;
		}
		if (sc.afill >= 0)  // (lot2012 restes3) its AUTO FILL (a scene of before: the hand's stays)
			autoFillTo(sc.afill);
		bool glide = engine.morphFrom >= 0 && engine.morphLen16 > 0;
		for (int i = 0; i < kSceneParams; i++) {
			int id = sceneParamId(i);
			if (glide && !sceneStepped(i))
				glideFrom[i] = param[id];
			else
				param[id] = sc.params[i];
		}
		if (sounds.open) {
			takeTrackSound(sounds.track, soundKeep);
			for (int k = 0; k < kSoundParams; k++)  // MORPH: where it goes, not the way there
				soundKeep.s[k] = sc.params[sounds.track * kSoundParams + k];
		}
		paramsChanged = true;
		if (glide) {
			glideScene = p;
			glideStep();
		}
	}
	// --- (2026-11-05) wave 3: the rack crossfader (core/RackXfade.hpp) ----------
	/// The hand at `x` between what played (0) and scene `p`'s sound (1): the
	/// continuous scene params glide, the switches change at half way.
	void rackXfade(int p, float x) {
		if (p < 0 || p >= kPatterns || !sceneSound[p].stored) {
			if (xf.active())
				rackXfade(xf.pattern, 0.f);  // B asks nothing of FORET: back where it was
			return;
		}
		if (!xf.active()) {
			float now[kSceneParams];
			for (int k = 0; k < kSceneParams; k++)
				now[k] = param[sceneParamId(k)];
			xf.begin(now, kSceneParams, p);
		}
		else
			xf.pattern = p;
		xf.x = x;
		glideScene = -1;  // the hand has the controls
		const SceneSound& sc = sceneSound[p];
		for (int k = 0; k < kSceneParams; k++)
			param[sceneParamId(k)] = core::XfadeBlend<kSceneParams>::mix(xf.from[k], sc.params[k], x, sceneStepped(k));
		paramsChanged = true;
	}
	/// It ends: XF_TAKE (the scene comes on the bar: its sound stays, the scene
	/// left will keep `from`), XF_BACK (what played back), XF_DROP (as it is).
	void rackXfadeEnd(int how) {
		if (!xf.active())
			return;
		if (how == core::XF_BACK) {
			for (int k = 0; k < kSceneParams; k++)
				param[sceneParamId(k)] = xf.from[k];
			paramsChanged = true;
		}
		else if (how == core::XF_TAKE) {
			rackXfade(xf.pattern, 1.f);
			xf.leave(soundScene);
			xf.taken = soundScene != xf.pattern;  // already there (the clock stopped): nothing to keep
		}
		else if (how == core::XF_DROP)  // what is heard stays, the scene left keeps what played before the slide
			xf.leave(soundScene, undo.serial);
		xf.end();
	}

	/// A scene's sound on its way in: where the morph is.
	void glideStep() {
		if (glideScene < 0)
			return;
		if (glideScene != engine.current) {
			glideScene = -1;
			return;
		}
		float m = engine.lastTick >= 0 ? engine.morphAt(engine.lastTick / kTicksPerStep) : 1.f;
		glideM = m;
		const SceneSound& sc = sceneSound[glideScene];
		for (int i = 0; i < kSceneParams; i++)
			if (!sceneStepped(i))
				param[sceneParamId(i)] = glideFrom[i] + (sc.params[i] - glideFrom[i]) * m;
		paramsChanged = true;
		if (m >= 1.f)
			glideScene = -1;
	}
	/// Whatever changed the scene that plays, its sound follows.
	void syncSceneSound() {
		if (engine.current != soundScene)
			sceneSoundIn(engine.current);
	}
	/// AUTO STORE (27/10/2026, RACINE's): what plays, into scene `i` (the scene
	/// being left), as a scene button held stores it (copyPattern "stored":
	/// the sound of the eight tracks and the machine's block, the names, the
	/// alternate sounds, the insert, the RATE it played at if it has one; its
	/// pattern is live already), without an entry of Undo of its own: the
	/// recall's covers both. MASTER, MORPH, ENERGY stay the hand's (no scene
	/// holds them, as before), and so does the RATE of a scene that has none.
	/// Left while its sound glides in (MORPH): it keeps where it was going,
	/// with what the hand turned since the glide's last step on top (a
	/// half-way mix would be a sound nobody chose).
	void keepLeaving(int i, bool gliding) {
		if (i < 0 || i >= kPatterns)
			return;
		SceneSound& sc = sceneSound[i];
		bool glide = gliding && sc.stored;
		for (int k = 0; k < kSceneParams; k++) {
			float v = param[sceneParamId(k)];
			if (glide && !sceneStepped(k) && v == glideFrom[k] + (sc.params[k] - glideFrom[k]) * glideM)
				continue;  // the glide put it there: the scene keeps where it was going
			sc.params[k] = v;
		}
		sc.stored = true;
		std::memcpy(sc.names, names, sizeof(names));
		std::memcpy(sc.altMask, engine.altMask, sizeof(sc.altMask));
		std::memcpy(sc.alt, engine.alt, sizeof(sc.alt));
		sc.ins = engine.ins.s;
		for (int t = 0; t < kTracks; t++)
			sc.trackIns[t] = engine.trackIns[t].s;
		std::memcpy(sc.sampleId, engine.sampleId, sizeof(sc.sampleId));
		for (int t = 0; t < kTracks; t++)
			sc.sync[t] = syncOf(t);
		if (opt(FO_MUTEBAR))
			sc.mutes = static_cast<int16_t>(muteBits());  // (final) and its mutes
		sc.afill = static_cast<int8_t>(autoFill);  // (lot2012 restes3) and its AUTO FILL
		// The RATE: a scene that has one keeps the RATE it played at; a scene
		// with none (-1, never held) goes on following the RATE that plays when
		// it arrives, as before (the hand's, as MASTER).
		if (sceneRate[i] >= 0)
			sceneRate[i] = rateLeaving >= 0 ? rateLeaving : rateAsked();
	}
	/// AUTO STORE: the scene that plays started again from its first step
	/// (Shift + tap on it, Session's launch of it): kept first, one entry of
	/// Undo; its sound stays as it is. "SCENE 2 kept > from the top".
	void keepRestart(int p) {
		if (!autoStore || p < 0 || p >= kPatterns || p != engine.current || p != soundScene)
			return;
		soundsRest();
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s kept", session::sceneTag(p));
		keep(what);
		keepLeaving(p, glideScene == p);
		guide.say("SCENE %s kept > from the top", session::sceneTag(p));
		lastShown = p;
	}
	/// AUTO STORE on or off (Device > PAS 1/3, encoder 8; the panel's editor):
	/// one entry of Undo a change.
	void setAutoStore(bool on) {
		if (on == autoStore)
			return;
		keep(on ? "AUTO STORE on" : "AUTO STORE off");
		autoStore = on;
		guide.say("%s", on ? "AUTO STORE: on" : "AUTO STORE: off (hold = store)");
	}
	/// (2026-11-05, son) MACHINE 6/6 ECHO+RVB: a detail of the bus's echo or
	/// reverb (SD_*, 0..1); `gesture` groups a turn in one entry of Undo.
	void spaceSet(int i, float v, int gesture) {
		if (i < 0 || i >= kSpaceDetails)
			return;
		v = clampF(std::isfinite(v) ? v : kSpaceRest[i], 0.f, 1.f);
		if (v == engine.space[i])
			return;
		keepGesture(gesture, kSpaceNames[i]);
		engine.space[i] = v;
	}
	void spaceRest() {
		for (int i = 0; i < kSpaceDetails; i++)
			engine.space[i] = kSpaceRest[i];
	}
	bool spaceAtRest() const {
		for (int i = 0; i < kSpaceDetails; i++)
			if (engine.space[i] != kSpaceRest[i])
				return false;
		return true;
	}
	/// A detail as the display writes it: "6.0k", "OFF", "120Hz", "35%", "40ms".
	static void spaceText(int i, float v, char* out, size_t size) {
		switch (i) {
			case SD_HICUT:
			case SD_DAMP: {
				float hz = i == SD_HICUT ? spacefx::hiCutHz(v) : spacefx::dampHz(v);
				std::snprintf(out, size, "%.1fk", static_cast<double>(hz * 0.001f));
				break;
			}
			case SD_LOCUT: {
				float hz = spacefx::loCutHz(v);
				if (hz <= 0.f)
					std::snprintf(out, size, "OFF");
				else
					std::snprintf(out, size, "%dHz", static_cast<int>(std::lround(hz)));
				break;
			}
			case SD_PRE: std::snprintf(out, size, "%dms", static_cast<int>(std::lround(spacefx::preMs(v)))); break;
			default: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		}
	}
	/// AUTO STORE as the patch says it: 1 on, 0 off, -1 absent = a patch saved
	/// before it, off, so that its scenes play as they were saved.
	void patchAutoStore(int saved) { autoStore = saved > 0; }
	/// The side chain FORET publishes (0..1): the hits of the track M_SC_TRACK
	/// (the kick), each up to its velocity, falling over SC Rel. Any thread
	/// may read it; the audio thread writes it each sample.
	float kickEnvelope() const { return kickOut.load(std::memory_order_relaxed); }
	/// The kick on the side-chain bus of the plugin (core/Sidechain.hpp), each
	/// sample: the machines with a Duck (RACINE...) duck under it with no cable.
	/// `who` = the module's id, `frame` = the engine's frame.
	void publishKick(int64_t who, int64_t frame) const { core::SidechainBus::get().publish(who, frame, kickEnvelope()); }
	static void dropKick(int64_t who) { core::SidechainBus::get().drop(who); }

	/// The scene buttons are the eight scenes (patterns): a tap goes there on
	/// the next bar, a hold stores the pattern on the pads there (holdScene:
	/// not over another filled scene), Shift = now;
	/// Delete + = clear, Duplicate + = copy the one on the pads there. With
	/// Repeat held they are the eight roll rates.
	/// (patterns32) Button `b` is scene b of the rack's page shown (B3 on page B).
	void sceneButton(int b, bool down) {
		if (b < 0 || b >= push::kSceneButtons)
			return;
		if (repeatHeld) {
			if (down) {
				repeatRate = b;
				for (int t = 0; t < kTracks; t++)
					if (pad[t].down)
						pad[t].since = tickNow;
				guide.say("REPEAT: %s", kRepeatNames[b]);
			}
			else if (sceneHeld >= 0 && session::heldPattern(sceneHeld, b) == sceneHeld) {  // (relecture) pressed before Repeat
				sceneHeld = -1;
				sceneTurned = false;
			}
			return;
		}
		const int i = down ? session::buttonPattern(b) : session::heldPattern(sceneHeld, b);
		if (down) {
			if (deleteHeld)
				clearScene(i);
			else if (dupHeld)
				copyScene(i);
			else if (guide.select) {
				// (2026-11-05, charter § live 2) Select + scene = the scene as
				// stored by hand (AUTO STORE dropped), then there as a tap goes
				// (Shift = now); the scene that plays: its sound at once.
				if (reloadScene(i) && i != engine.current) {
					bool now = ctx.shift || !ctx.running || engine.lastTick < 0;
					recallKept = now;  // one entry of Undo: the reload's
					if (ctx.shift)
						jumpPattern(i);
					else
						selectPattern(i);
					recallKept = false;
					guide.say(now ? "%s RELOADED" : "%s RELOADED: next bar", session::sceneTag(i));
				}
			}
			else if (sceneHeld >= 0 && sceneHeld != i) {
				// (2026-11-04) A scene held + this one: the held one chains to
				// this one (the same pair again: off). The held button then
				// neither recalls nor stores when it is let go.
				int from = sceneHeld;
				sceneHeld = -1;
				chainScenes(from, i);
			}
			else if (ctx.shift)
				jumpPattern(i);
			else {
				sceneHeld = i;
				sceneTime = 0.f;
				sceneTurned = false;
			}
			return;
		}
		if (sceneHeld != i)
			return;
		sceneHeld = -1;
		if (sceneTurned) {  // (2026-11-05) its chain was turned: nothing else
			sceneTurned = false;
			return;
		}
		if (sceneTime >= kStoreSeconds)
			holdScene(i);
		else if (i == engine.current && !engine.resting && engine.queued < 0 && !coreQueued && wakeTo < 0)
			guide.say("%s PLAYING  Shift=restart", session::sceneTag(i));  // (2026-11-05, charter § live 1): nothing
		else
			selectPattern(i);
	}
	/// (2026-11-05, charter § live 3) Scene `s` held + encoder 1 = NEXT (the
	/// scene it chains to: none, S1..S8), encoder 2 = TIMES (its passes); one
	/// entry of Undo a gesture. The scene then neither recalls nor stores.
	void sceneChainTurn(int s, int enc, int delta) {
		if (!chain.valid(s))
			return;
		sceneTurned = true;
		int next = chain.next(s), times = chain.times(s);
		if (enc == 0)
			next = clampInt(next + (delta > 0 ? 1 : -1), -1, kPatterns - 1);
		else
			times = clampInt(times + (delta > 0 ? 1 : -1), 1, core::kChainPassesMax);
		core::SceneChain<kPatterns> t = chain;
		if (!t.set(s, next, times, core::kChainPassesMax))
			return;
		keepGesture(G_CHAINHELD + enc, "chain of a scene");
		chain.set(s, next, times, core::kChainPassesMax);
		chainSay(s);
	}
	bool recallKept = false;  // (2026-11-05) the next recall keeps no entry of Undo (Select + scene)
	/// (2026-11-05, charter § live 2) Scene `i` as it was stored by hand: its
	/// sound (the eight tracks, the machine's block, the names, the alternate
	/// sounds, the inserts, the samples) and its RATE; the pattern is live, as
	/// ever. The scene that plays takes it at once (MASTER, MORPH, ENERGY
	/// stay the hand's). One entry of Undo. False: nothing stored there by
	/// hand (nothing done).
	bool reloadScene(int i) {
		if (i < 0 || i >= kPatterns)
			return false;
		if (!sceneHand[i].stored) {
			guide.say(holdStores(i) ? "%s: not stored (hold = store)" : "%s: nothing stored by hand", session::sceneTag(i));
			return false;
		}
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s reloaded", session::sceneTag(i));
		keep(what);
		sceneSound[i] = sceneHand[i];
		sceneRate[i] = sceneHandRate[i];
		if (i == engine.current && i == soundScene) {
			const SceneSound& sc = sceneSound[i];
			engine.ins.s = sc.ins;
			for (int t = 0; t < kTracks; t++)
				engine.trackIns[t].s = sc.trackIns[t];
			std::memcpy(engine.sampleId, sc.sampleId, sizeof(engine.sampleId));
			for (int t = 0; t < kTracks; t++)
				syncTo(t, sc.sync[t]);
			std::memcpy(names, sc.names, sizeof(names));
			std::memcpy(engine.altMask, sc.altMask, sizeof(engine.altMask));
			std::memcpy(engine.alt, sc.alt, sizeof(engine.alt));
			for (int k = 0; k < kSceneParams; k++)
				param[sceneParamId(k)] = sc.params[k];
			// (relecture) its mutes, its AUTO FILL, its RATE (on Core's next bar), as sceneSoundIn() and launch()
			if (opt(FO_MUTEBAR) && sc.mutes >= 0) {
				setMuteBits(static_cast<uint8_t>(sc.mutes));
				for (int t = 0; t < kTracks; t++)
					mutesAsked.mute[t] = -1;
			}
			if (sc.afill >= 0)
				autoFillTo(sc.afill);
			if (sceneRate[i] >= 0)
				param[P_RATE] = static_cast<float>(sceneRate[i]);
			glideScene = -1;
			paramsChanged = true;
		}
		guide.say("%s RELOADED", session::sceneTag(i));
		return true;
	}

	/// Delete + scene: cleared (its pattern, its sound, its RATE).
	void clearScene(int i) {
		if (i < 0 || i >= kPatterns)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s cleared", session::sceneTag(i));
		int was = engine.current;
		engine.current = i;
		keepUndo(UNDO_PATTERN | UNDO_SCENE, what, i);
		engine.current = was;
		engine.patterns[i].clear();
		for (Track& tr : engine.patterns[i].track)  // (lot2012 mesure2) a bar of the rack's meter
			tr.length = static_cast<uint8_t>(barSteps());
		sceneMeter[i] = static_cast<int8_t>(core::meter::id());
		lenHand &= ~(1u << i);  // (lot 25)
		sceneLevel.clear(i);  // (r4)
		if (lvl.scene == i) {
			lvl.scene = -1;
			lvl.gliding = false;
		}
		chain.unlink(i);  // (2026-11-04) it chains to nothing any more (the same entry of Undo)
		sceneRate[i] = -1;
		sceneSound[i].stored = false;
		for (int16_t& id : sceneSound[i].sampleId)
			id = -1;  // (2026-11-04, fiabilité) its samples named no more (the gc frees them, the patch no longer copies them)
		sceneHand[i] = SceneSound();  // (2026-11-05) nothing stored by hand there any more
		sceneHandRate[i] = -1;
		guide.say("DELETE: %s", what);
	}
	/// Duplicate + scene: the scene that plays copied there.
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kPatterns || to < 0 || to >= kPatterns || from == to)
			return;
		copyPattern(from, to, "copied");
		chain.link[to] = chain.link[from];
	}
	void copyScene(int i) {
		if (i >= 0 && i < kPatterns && i != engine.current) {
			copyPattern(engine.current, i, "overwritten");
			chain.link[i] = chain.link[engine.current];  // (2026-11-04) and its chain, as RACINE's pattern
		}
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `i` holds something: a step on or
	/// its locks (the steps after a track's length too), a sound or a RATE
	/// stored (the hand copy's too), a level trim, a chain that starts there.
	bool sceneFilled(int i) const {
		for (const Track& t : engine.patterns[i].track)
			for (const Step& s : t.steps)
				if (s.on || s.locked())
					return true;
		return sceneSound[i].stored || sceneHand[i].stored || sceneRate[i] >= 0 || sceneHandRate[i] >= 0
		       || sceneLevel.db[i] != 0.f || chain.chained(i);
	}
	/// Edited = the pattern on the pads (engine.current).
	bool holdStores(int i) const { return core::sceneHoldStores(i == engine.current, sceneFilled(i)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then).
	void holdScene(int i) {
		if (i < 0 || i >= kPatterns)
			return;
		if (holdStores(i))
			storeScene(i);
		else
			guide.say("%s", core::SceneFullText(i).text);
	}
	/// What plays stored in scene `i`.
	void storeScene(int i) {
		if (i >= 0 && i < kPatterns && i != engine.current)
			copyPattern(engine.current, i, "stored");
		else if (i == engine.current) {
			// (2026-11-05) The scene that plays held: its sound stored there (its
			// pattern is live already), by hand: what Select + scene brings back.
			char what[32];
			std::snprintf(what, sizeof(what), "scene %s stored", session::sceneTag(i));
			keep(what);
			takeSound(sceneSound[i]);
			sceneRate[i] = rateAsked();
			sceneHand[i] = sceneSound[i];
			sceneHandRate[i] = sceneRate[i];
			guide.say("SCENE %s: stored", session::sceneTag(i));
		}
	}

	// --- the chain of the scenes (2026-11-04, core/SceneChain.hpp) -----------------------
	// RACINE's gesture on FORET: a scene held + another tapped = the first
	// chains to the second, the same pair again = off; Device > PAS 6/6 CHAIN
	// = Next and Times of the scene that plays. A pass is one round of the
	// pattern's longest track (chainPassLength: the tracks all start again
	// with the pattern, the longest closes the round). At the end of its last
	// pass the next scene comes in on that sixteenth as a scene launched on
	// the bar does (MORPH, its sound, AUTO STORE keeping the scene left: one
	// entry of Undo "scene N recalled", as any recall); a scene waiting by
	// hand (a tap, Session, the panel) wins: no chain while one waits.
	/// "CHAIN S1 x3 > S2", "CHAIN S1: no chain".
	void chainSay(int s) {
		char t[40];
		chain.text(s, false, t, sizeof(t));
		guide.say("CHAIN %s", t);
	}
	/// Scene `from` held + scene `to` tapped: one entry of Undo.
	void chainScenes(int from, int to) {
		if (!chain.valid(from) || !chain.valid(to))
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "chain of scene %s", session::sceneTag(from));
		keep(what);
		chain.toggle(from, to);
		chainSay(from);
	}
	/// The panel's "Chain to...": `to` a scene (the same again = off, as the
	/// gesture), -1 = no chain.
	void chainAsk(int from, int to) {
		if (!chain.valid(from))
			return;
		if (to >= 0) {
			if (chain.next(from) != to)  // (2026-11-04) a set: already there, nothing
				chainScenes(from, to);
			return;
		}
		if (chain.chained(from)) {
			char what[32];
			std::snprintf(what, sizeof(what), "chain of scene %s", session::sceneTag(from));
			keep(what);
			chain.set(from, -1, chain.times(from), core::kChainPassesMax);
		}
		chainSay(from);
	}
	/// PAS 6/6 CHAIN (and the panel's cells): Next (-1 none) and Times of the
	/// scene that plays, one entry of Undo a gesture.
	void chainEdit(int next, int times, int gesture) {
		int p = clampInt(engine.current, 0, kPatterns - 1);
		core::SceneChain<kPatterns> t = chain;
		if (!t.set(p, next, times, core::kChainPassesMax))
			return;
		keepGesture(gesture, "chain");
		chain.set(p, next, times, core::kChainPassesMax);
		chainSay(p);
	}
	/// A pass of pattern `p`: its longest track, in sixteenths.
	int chainPassLength(int p) const {
		int len = 1;
		for (int t = 0; t < kTracks; t++)
			len = std::max(len, static_cast<int>(engine.patterns[clampInt(p, 0, kPatterns - 1)].track[t].length));
		return len;
	}
	/// Each tick of FORET's time, before the engine's: a recall (any) starts
	/// the count again; at the end of a pass, the chain's next scene. Nothing
	/// allocated.
	void chainTick(int64_t tick) {
		if (engine.current != chain.playing || engine.origin16 != chainOrigin) {
			chain.start(engine.current);
			chainOrigin = engine.origin16;
		}
		if (!ctx.running || engine.resting || tick % kTicksPerStep != 0)
			return;
		int64_t s16 = tick / kTicksPerStep;
		if (s16 <= engine.origin16 || (s16 - engine.origin16) % chainPassLength(engine.current) != 0)
			return;
		if (engine.queued >= 0 || coreQueued || wakeTo >= 0)
			return;  // a scene waits, asked by hand: it wins
		int n = chain.passEnded();
		// (2026-11-04) A scene cleared since (no step, no sound): the one that
		// plays goes on, as on the other machines.
		if (n >= 0 && !(engine.patterns[n].empty() && !sceneSound[n].stored))
			chainGo(n, tick);
		else if (n >= 0)  // (v10) and says so, as LIANE and RACINE (v8: silently)
			guide.say("CHAIN: SCENE %s empty, goes on", session::sceneTag(n));
	}
	/// (corrjeu) LAST: the ticks of FORET's time left before the chain brings another scene, 0 = none.
	int64_t chainLeft() const {
		const int passes = chain.playing == engine.current ? chain.passesLeft() : 0, n = chain.goesTo();
		const int64_t len = static_cast<int64_t>(chainPassLength(engine.current)) * kTicksPerStep, at = engine.evalTick - engine.origin16 * kTicksPerStep;
		if (passes <= 0 || at < 0 || (engine.patterns[n].empty() && !sceneSound[n].stored))
			return 0;
		return passes * len - at % len;
	}
	int chainLanding = -1;  // (2026-11-04) the scene the chain brings in: its recall keeps no Undo
	/// The chain's next scene, now (on the sixteenth `tick`), as a scene on
	/// the bar comes in. A scene stored at another RATE (or FORET off NORMAL)
	/// waits for Core's bar, as a tap does.
	void chainGo(int n, int64_t tick) {
		chainLanding = n;
		bool otherRate = sceneRate[n] >= 0 && sceneRate[n] != rateAsked();
		if (rateClock.rate != core::RATE_NORMAL || rateClock.waiting() || otherRate) {
			coreQueued = true;
			engine.queued = n;
			engine.switchAt16 = -1;
			return;
		}
		rateLeaving = rateAsked();  // AUTO STORE: the RATE the scene left played at
		engine.launch(n, tick);
		syncSceneSound();
		chainLanding = -1;
		rateLeaving = -1;
		chain.start(n);
		chainOrigin = engine.origin16;
	}

	// --- encoders ------------------------------------------------------------------------
	static float nudge(float v, const ParamDef& d, int delta, bool fine) {
		if (d.stepped)
			return clampF(std::round(v) + (delta > 0 ? 1.f : -1.f), d.min, d.max);
		return clampF(v + (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), d.min, d.max);
	}

	void onEncoder(int e, int delta) {
		if (e < 0 || e >= push::kEncoders || delta == 0)
			return;
		// (lot 1412, condverrou) Fixed Length held + steps held: an encoder of a
		// locked setting turns that lock's condition (the turns below that would
		// lock read condTurn), not its value.
		struct CondTurn {
			int& v;
			CondTurn(int& r, int d) : v(r) { v = d; }
			~CondTurn() { v = 0; }
		} condGuard(condTurn, fixedHeld && held ? delta : 0);
		if (trackHeld) {  // (corrjeu) ALL TRACKS
			allTurn(e, delta);
			return;
		}
		// (2026-11-05, charter § live 3) A scene held: encoders 1-2 = its chain.
		if (sceneHeld >= 0 && e < 2 && !repeatHeld) {
			sceneChainTurn(sceneHeld, e, delta);
			return;
		}
		// MOD 3/4 CV IN, 4/4 CV OUT: the targets, amounts and sources.
		if (cvPage()) {
			modEncoder(e, delta);
			return;
		}
		// FX 2/5 TRK INSERT, 3/5 TRK INSERT 2: the track's; 4/5, 5/5 the master bus's.
		// (2026-11-03) A LIVE encoder learning: MIX of the track's insert is its dose.
		if (devPage == DP_TINSERT && e == 1 && liveSet.learning >= 0 && liveLearn(engine.trackIns[track].s.edit ? kExtRef + XV_DOSEB + track : kLiveDose + track))
			return;
		// (ultime) A LEARN pad tapped: the dose and the main settings of the track's insert are targets.
		if (trackInsPage() && mod.learning >= 0) {
			int ref = learnRef(e);
			if (ref >= 0 && mod.gesture())
				ref = trackRefOf(ref);
			if (ref >= 0 && mod.learnWants(modTable(), ref)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(modTable(), ref);
				mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
				guide.say("%s", msg);
				return;
			}
		}
		// (ultime) Steps held on the track's insert: the dose and the main settings locked on them.
		if (trackInsPage() && insSub() == 0 && held && insLockTurn(e, delta))
			return;
		// (2026-11-13, ultime v2_a) MST INSERT encoders 4-8: LEARN of a MOD jack or
		// of a LIVE encoder takes that setting of that effect.
		if (devPage == DP_INSERT && e >= 3 && (mod.learning >= 0 || liveSet.learning >= 0)) {
			int ref = busMainRef(e - 3);
			if (ref >= 0 && mod.learning >= 0 && mod.learnWants(modTable(), ref)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(modTable(), ref);
				mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
				guide.say("%s", msg);
				return;
			}
			if (ref >= 0 && liveSet.learning >= 0 && liveLearn(ref))
				return;
		}
		if (insPage()) {
			insertEncoder(e, delta);
			return;
		}
		if (devPage == DP_DIRT) {
			const int k = kDirtAt[e];
			if (k < 0)
				return;
			const auto& d = dirtDef(k);
			if (held && k == DI_FOLD) {  // the one of the page a step can lock
				lockHeldTo(LK_FOLD, clampF(heldValue(LK_FOLD) + delta * (ctx.shift ? 0.002f : 0.02f), 0.f, 1.f));
				return;
			}
			if (held || altHeld >= 0) {
				guide.say("Track only: no lock here");
				return;
			}
			const float by = d.steps ? (delta > 0 ? 1.f : -1.f)
			    : (d.max - d.min) * delta * (ctx.shift ? 0.002f : 0.02f);
			setDirt(track, k, dirtValue(track, k) + by, G_PAGE + DP_DIRT * push::kEncoders + e);
			return;
		}
		// PAS 4/4 STEP: the held steps' attributes (nothing to learn there).
		if (devPage == DP_STEPT) {
			if (heldAttrs())
				attrTurnHeld(e, delta);
			else
				guide.say("STEP: hold a step (%.8s)", core::kAttrNames[e]);
			return;
		}
		// A LEARN pad tapped: the first control turned, in any tab, is the
		// target (its value does not move).
		if (mod.learning >= 0) {
			int ref = learnRef(e);
			if (mod.gesture() && ref >= 0)  // (2026-11-05) the gesture: that track's, not "the track chosen"
				ref = trackRefOf(ref);
			if (mod.learnWants(modTable(), ref)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(modTable(), ref);
				mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
				guide.say("%s", msg);
				return;
			}
		}
		// A finger on a LIVE encoder + Device: the control turned takes its place.
		if (liveSet.learning >= 0 && paged() && liveLearn(learnRef(e)))
			return;
		// A page of Device: its controls (SOURCE 1/2 is page 1 below), or the
		// locks of the held steps, or the alternate sound of the pad held.
		// (lot2012 foret2) PAS 1/4, Shift + encoder 7 (FILL): AUTO FILL
		if (paged() && devPage == DP_PAS && e == 6 && ctx.shift && !held) {
			autoFillTurn(delta);
			return;
		}
		if (paged() && devPage != 1) {
			device::pageTurn(*this, e, delta);
			return;
		}
		// Steps held, Note or Clip, no page of Device: their attributes (NOTE
		// VEL LENGTH PROB COND MICRO RATCH SLIDE). A page of Device up: their
		// locks (above, and page 1 below) - the rule of 26/10/2026.
		if (heldAttrs()) {
			attrTurnHeld(e, delta);
			return;
		}
		// (v2 styles rythme) A track pad of Note held: JEU (Shift still the console).
		if (jeuOn() && !ctx.shift) {
			jeuChoice = 1;
			jeuTurn(e, delta);
			return;
		}
		if (jeuHeldPad() && !ctx.shift && jeuChoice < 0)
			jeuChoice = 0;  // (v6) a quick turn: page 1 for this hold
		page1Turn(e, delta);
	}
	/// (lot1512 liste, 17) Select + TUNE on a track of SAMPLE: SYNC, the sample at Core's tempo:
	/// off, VARI (the pitch follows), STRETCH (the pitch kept) to the right, back to the left, a
	/// place every three steps of the encoder. True: the turn was that one.
	int syncSteps = 0;
	bool syncTurn(int e, int delta) {
		if (!guide.select || ctx.shift || held || altHeld >= 0 || (mode == MODE_MIX && !paged()) || (livePage() && liveSet.assigned(e))
		    || (paged() ? pageOneParam(e) : encoderParam(e)) != TP_TUNE || voiceOf(track) != kSampleVoice) {
			syncSteps = 0;
			return false;
		}
		if ((syncSteps > 0) != (delta > 0))
			syncSteps = 0;
		syncSteps += delta;
		if (std::abs(syncSteps) < 3)
			return true;
		const int dir = syncSteps > 0 ? 1 : -1;
		syncSteps = 0;
		bool& on = engine.sampleSync[track];
		bool& st = engine.syncStretch[track];
		const int was = !on ? 0 : st ? 2 : 1, now = clampInt(was + dir, 0, 2);
		if (now != was) {
			keepGesture(G_PAGE + push::kEncoders + e, "sample SYNC");
			on = now > 0;
			st = now == 2;
			paramsChanged = true;
		}
		const SampleData* sd = engine.sampleOf(track);
		if (on && !(sd && sd->bpm > 0.f))
			guide.say("SYNC: no tempo found");
		else if (on)
			guide.say("SYNC %s: %d BPM to Core", st ? "STRETCH" : "VARI", static_cast<int>(std::lround(sd->bpm)));
		else
			guide.say("SYNC off: the sample as recorded");
		return true;
	}
	/// Page 1 (SOURCE 1/2): the voice's first four controls, LEVEL, PAN, VOICE,
	/// LENGTH; Track: the eight levels.
	void page1Turn(int e, int delta) {
		if (syncTurn(e, delta))  // (relecture) Select + TUNE: SYNC of a sample
			return;
		// Shift: one control across the eight tracks, a console (Mix: the pans;
		// elsewhere the control last turned, LEVEL at first).
		if (ctx.shift && !held && altHeld < 0 && !paged()) {
			int kind = mode == MODE_MIX ? TP_PAN : consoleKind;
			bool fam = kind == TP_VOICE && consoleFamily && mode != MODE_MIX;
			keepGesture(G_CONSOLE + e, fam ? "FAMILY" : paramLabel(kind, voiceOf(e)));
			float& v = param[trackParam(e, kind)];
			const int was = voiceOf(e);
			v = kind == TP_TUNE ? tuneNudge(e, v, delta, false)
			    : fam ? static_cast<float>(familyTurnOf(e, static_cast<int>(std::lround(v)), delta))  // FAMILY of each track
			    : kind == TP_VOICE ? static_cast<float>(voiceTurnInFamily(static_cast<int>(std::lround(v)), delta))  // inside its family
			                       : nudge(v, trackParamDef(kind), delta, false);
			if (kind == TP_VOICE) {
				settleVoice(e, was, static_cast<int>(std::lround(v)));  // (lot6)
				rememberVoice(e, static_cast<int>(std::lround(v)));
			}
			if (kind == TP_TUNE)
				sayTune(e, v);
			return;
		}
		// The LIVE page: an encoder given another control turns that one.
		if (livePage() && liveSet.assigned(e)) {
			liveAssignedTurn(e, delta, false);
			return;
		}
		int k = paged() ? pageOneParam(e) : encoderParam(e);
		if (k < 0)
			return;
		if (voiceGuarded(k)) {  // (final) VOICE / FAMILY of Note: shown, loaded when let go
			voiceTurn(e, k, delta);
			return;
		}
		if (mode == MODE_MIX && !paged()) {
			keepGesture(G_LEVEL + e, "level");
			float& v = param[trackParam(e, TP_LEVEL)];
			v = nudge(v, trackParamDef(TP_LEVEL), delta, false);
			return;
		}
		if (k == kEncLength) {
			if (held)
				return;
			Track& tr = trackData(track);
			keepTrack("length");
			lenByHand();
			tr.length = static_cast<uint8_t>(clampInt(tr.length + (delta > 0 ? 1 : -1), 1, kSteps));
			trackChanged();
			return;
		}
		if (k == kEncFamily) {
			familyEncoder(e, delta);
			return;
		}
		if (held) {
			heldEdited = true;
			keepGesture(G_LOCK + e, "lock of a step");
			lockHeld(k, delta);
			return;
		}
		if (altHeld >= 0) {
			keepGesture(G_ALT + e, "alternate sound");
			altTurn(altHeld, k, delta);
			return;
		}
		if (k == TP_VOICE && voiceIntoSamples(track, delta, G_PARAM + e + 8 * track)) {
			// (2026-11-04) SAMPLE: the next file of its family; (2026-11-05) and
			// from the last circuit voice of the family into its samples, back.
			consoleKind = k;
			consoleFamily = false;
			return;
		}
		keepGesture(G_PARAM + e + 8 * track, paramLabel(k, voiceOf(track)));
		float& v = param[trackParam(track, k)];
		// (lot 0812C, gestes, E2) SOURCE 1/2 (a page up: Shift is no console there):
		// Shift = fine, as on every page of every machine (it did nothing).
		const bool fine = ctx.shift && paged();
		const int was = voiceOf(track);
		v = k == TP_TUNE ? tuneNudge(track, v, delta, fine)
		    : k == TP_VOICE ? static_cast<float>(voiceTurnInFamily(static_cast<int>(std::lround(v)), delta))  // inside its family (FAMILY, 2026-11-03)
		    : boxSteps(track, k) ? soundNudge(track, k, v, delta, fine)  // (relecture) a place a detent
		                         : nudge(v, trackParamDef(k), delta, fine);
		if (k == TP_TUNE)
			sayTune(track, v);
		if (k == TP_VOICE) {
			settleVoice(track, was, static_cast<int>(std::lround(v)));
			rememberVoice(track, static_cast<int>(std::lround(v)));
			sayVoice(names[track], static_cast<int>(std::lround(v)));
		}
		consoleKind = k;
		consoleFamily = false;
	}
	// --- (final) VOICE and FAMILY of Note, guarded (FO_GUARD) ---------------------------
	/// Note (no page of Device, no step nor alternate pad held): VOICE and
	/// FAMILY change the instrument of the track; their turns wait.
	bool voiceGuarded(int k) const {
		return opt(FO_GUARD) && !voiceReplay && !paged() && mode != MODE_MIX && !held && altHeld < 0 &&
		       (k == TP_VOICE || k == kEncFamily);
	}
	/// A turn of VOICE / FAMILY waits: the display says where it would go;
	/// the turns back to where it was = nothing waits.
	void voiceTurn(int e, int k, int delta) {
		if (voicePending >= 0 && (voicePending != e || voiceTrack != track))
			voiceLand(true);  // another encoder or track: the one before lands first
		if (voicePending < 0) {
			voicePending = e;
			voiceDelta = 0;
			voiceTrack = track;
		}
		voiceDelta += delta > 0 ? 1 : -1;
		voiceRest = 0.f;
		if (voiceDelta == 0) {
			voicePending = -1;
			guide.say("%s: %s kept", names[track], k == kEncFamily ? "FAMILY" : "VOICE");
			return;
		}
		// Where it would land, without loading anything (a sample's file is
		// named when it lands: its list is read on the way).
		int v = voiceOf(track);
		for (int i = 0; i < std::abs(voiceDelta); i++)
			v = k == kEncFamily ? familyTurnOf(track, v, voiceDelta > 0 ? 1 : -1) : voiceTurnInFamily(v, voiceDelta > 0 ? 1 : -1);
		char nm[40];
		if (v == kSampleVoice)
			std::snprintf(nm, sizeof(nm), "SAMPLE");
		else
			voiceFamilyText(v, nm, sizeof(nm));
		guide.say("> %s ? (let go)", nm);
	}
	/// The turns that waited land (`go`), as if turned now; or are dropped.
	void voiceLand(bool go) {
		int e = voicePending;
		int n = voiceDelta;
		voicePending = -1;
		voiceDelta = 0;
		if (!go || e < 0 || n == 0 || voiceTrack != track)
			return;
		voiceReplay = true;
		for (int i = 0; i < std::abs(n); i++)
			page1Turn(e, n > 0 ? 1 : -1);
		voiceReplay = false;
	}
	/// The hand on encoder `e` (EncoderTouch): let go after kVoiceHold or
	/// more = what waited lands; a brush shorter than that = nothing changes.
	void voiceTouch(int e, bool down) {
		if (e < 0 || e >= push::kEncoders)
			return;
		if (down) {
			encTouched[e] = true;
			encTouchTime[e] = 0.f;
			return;
		}
		encTouched[e] = false;
		if (voicePending != e)
			return;
		if (encTouchTime[e] >= kVoiceHold)
			voiceLand(true);
		else {
			voiceLand(false);
			guide.say("%.8s: kept (hold enc = edit)", names[track]);
		}
	}
	/// Time passes: turned with no finger on it (Core's deck), it lands after kVoiceRest.
	void voiceAdvance(float dt) {
		for (int i = 0; i < push::kEncoders; i++)
			if (encTouched[i])
				encTouchTime[i] += dt;
		if (voicePending < 0)
			return;
		voiceRest += dt;
		if (!encTouched[voicePending] && voiceRest >= kVoiceRest)
			voiceLand(true);
	}
	/// Encoder `e` as FAMILY (page 1, the LIVE page's own): the track's VOICE
	/// to the voice of the next fine family; steps held: their lock of VOICE;
	/// the alternate pad held: its VOICE. One Undo entry a turn, as VOICE.
	void familyEncoder(int e, int delta) {
		familyGesture = true;
		if (held) {
			heldEdited = true;
			keepGesture(G_LOCK + e, "lock of a step");
			lockHeld(TP_VOICE, delta);
		}
		else if (altHeld >= 0) {
			keepGesture(G_ALT + e, "alternate sound");
			altTurn(altHeld, TP_VOICE, delta);
			sayVoice(names[altHeld], static_cast<int>(std::lround(engine.alt[altHeld][TP_VOICE])));
		}
		else {
			keepGesture(G_PARAM + e + 8 * track, "FAMILY");
			float& v = param[trackParam(track, TP_VOICE)];
			const int was = static_cast<int>(std::lround(v));
			v = static_cast<float>(familyTurnOf(track, was, delta));
			settleVoice(track, was, static_cast<int>(std::lround(v)));
			sayVoice(names[track], static_cast<int>(std::lround(v)));
			consoleKind = TP_VOICE;
			consoleFamily = true;
		}
		familyGesture = false;
	}
	// --- the LIVE page (core/Live.hpp): the eight encoders of Note and Clip ----------------
	core::Live liveSet;
	/// The eight encoders are page 1 of the selected track: Note, or Clip.
	bool livePage() const { return !paged() && mode != MODE_MIX; }
	/// The param LIVE encoder `i` was given ("*" = the selected track's), -1 = its own.
	int liveRef(int i) const {
		const core::ModTarget* m = liveSet.targetOf(liveTable(), i);
		int r = m && m->ref < kLiveDose ? modResolve(m->ref) : -1;  // an insert's dose is no param
		return r < kParams ? r : -1;  // (ultime) nor a send, nor an insert's setting
	}
	/// Page 2 of Core's deck (core/Live.hpp): LIVE 9-16 default to the LEVEL of tracks 1-8.
	void liveDefaults() {
		for (int t = 0; t < kTracks && t < core::kLiveSlots; t++)
			liveSet.setDefault(core::kLiveSlots + t, liveTable().findRef(soundParam(t, TP_LEVEL)));
	}
	/// The dose of track `t`'s insert (LIVE only): as encoder 2 (MIX) of FX 2/5
	/// turns it, its Undo the same entry. False: no effect there (nothing to dose).
	bool liveDoseTurn(int t, int delta, bool fine) {
		// (lot 0812F, insertb) slot A's dose, whatever slot the page shows (B has its own).
		return insSlotTurn(t, 0, 1, delta, fine, G_TRKINS + (t * 2) * push::kEncoders + 1);
	}
	/// (lot 0812F, insertb) Encoder `enc` (1 MIX, 3-7 the main settings) of
	/// track `t`'s insert turned on slot `b` (0 A, 1 B) as its page turns it,
	/// whatever slot the page shows (put back after). False: nothing there.
	bool insSlotTurn(int t, int b, int enc, int delta, bool fine, int gesture) {
		core::InsertState& st = engine.trackIns[t].s;
		const uint8_t shown = st.edit;
		st.edit = static_cast<uint8_t>(b ? 1 : 0);
		const bool ok = core::insertSlotOf(st, 0, enc, false) != core::kInsertNothing;
		if (ok) {
			keepGesture(gesture, core::insertNameOf(st, 0, enc, false));
			core::insertTurn(st, 0, enc, delta, fine, false);
		}
		st.edit = shown;
		return ok;
	}
	/// (lot 0812F, insertb) Main setting `n` (0..4) of slot `b` of track `t`'s
	/// insert: its index in the effect, -1 for none (or a switch: never moved so).
	int insSlotMain(int t, int b, int n) const {
		const core::InsertState& st = engine.trackIns[t].s;
		const int fx = b ? st.fx2 : st.fx;
		if (fx == core::IFX_NONE || n < 0 || n >= core::kInsertMain)
			return -1;
		const core::InsertSpec& sp = core::insertSpec(fx);
		const int m = sp.main[n];
		return m >= 0 && m < sp.count && !sp.p[m].steps ? m : -1;
	}
	/// (2026-11-13, ultime v2_a) The ModExt index a LIVE / MOD ref aims at (the
	/// sends of "the track chosen" follow the selected track), -1 = none.
	int extOfRef(int ref) const {
		if (ref >= kExtChosen && ref < kExtChosen + 2)
			return (ref == kExtChosen ? XV_SENDA : XV_SENDB) + track;
		if (ref >= kExtRef && ref < kExtRef + kModExt)
			return ref - kExtRef;
		return -1;
	}
	/// (v2_a) A LIVE encoder given a send, a main setting of a track's insert or
	/// of the master insert: turned as its page turns it, its own entry of Undo.
	/// False: not one of them.
	bool liveExtTurn(int ref, int delta, bool fine) {
		int i = extOfRef(ref);
		if (i < 0)
			return false;
		if (i < XV_DOSE) {  // SEND A / B of a track
			int t = i < XV_SENDB ? i - XV_SENDA : i - XV_SENDB;
			float& v = engine.dyn.t[t][i < XV_SENDB ? DS_SENDA : DS_SENDB];
			keepGesture(5000 + i, i < XV_SENDB ? "Reverb" : "Echo");
			v = clampF(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0.f, 1.f);
			return true;
		}
		if (i < XV_INS) {  // the dose (LIVE has it as kLiveDose; MOD's ref the same)
			liveDoseTurn(i - XV_DOSE, delta, fine);
			return true;
		}
		if (i < XV_BUS) {  // a track insert's encoder 4-8 (lot 0812F: slot A's, whatever is shown)
			int t = (i - XV_INS) / core::kInsertMain, n = (i - XV_INS) % core::kInsertMain;
			if (!insSlotTurn(t, 0, 3 + n, delta, fine, 5000 + i))
				guide.say("LIVE: T%d insert empty (FX 2/7)", t + 1);
			return true;
		}
		if (i >= XV_DOSEB && i < kModExt) {  // (lot 0812F, insertb) SLOT B's dose, encoders 4-8
			const bool dose = i < XV_INSB;
			int t = dose ? i - XV_DOSEB : (i - XV_INSB) / core::kInsertMain;
			int enc = dose ? 1 : 3 + (i - XV_INSB) % core::kInsertMain;
			if (engine.trackIns[t].s.fx2 == core::IFX_NONE || !insSlotTurn(t, 1, enc, delta, fine, 5000 + i))
				guide.say("LIVE: T%d slot B empty", t + 1);
			return true;
		}
		int fx, k;
		if (!core::insertModAt(i - XV_BUS, fx, k))
			return true;
		core::InsertState& st = engine.ins.s;
		if (fx != st.fx) {
			guide.say("LIVE: %.8s not in MST INSERT", core::insertSpec(fx).name);
			return true;
		}
		for (int m = 0; m < core::kInsertMain; m++)
			if (core::insertSpec(fx).main[m] == k) {
				keepGesture(5000 + i, core::insertSpec(fx).p[k].name);
				core::insertTurn(st, 0, 3 + m, delta, fine);
				break;
			}
		return true;
	}
	/// (v2_a) Its value on the display ("--": the effect is not the one chosen).
	bool liveExtText(int ref, char* value, size_t vs) const {
		int i = extOfRef(ref);
		if (i < 0)
			return false;
		if (i < XV_DOSE || (i >= XV_DOSE && i < XV_INS)) {
			std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(extNow(i) * 100.f)));
			return true;
		}
		if (i < XV_BUS || (i >= XV_INSB && i < kModExt)) {  // (lot 0812F) slot A's, or B's
			const bool b = i >= XV_INSB;
			int j = i - (b ? XV_INSB : XV_INS), t = j / core::kInsertMain, n = j % core::kInsertMain;
			const core::InsertState& st = engine.trackIns[t].s;
			const int fx = b ? st.fx2 : st.fx;
			const core::InsertSpec& sp = core::insertSpec(fx);
			int slot = fx != core::IFX_NONE ? sp.main[n] : -1;
			if (slot >= 0 && slot < sp.count)
				core::insertValueText(fx, slot, st.p[fx][slot], value, vs);
			else
				std::snprintf(value, vs, "--");
			return true;
		}
		if (i >= XV_DOSEB && i < XV_INSB) {  // (lot 0812F) slot B's dose
			if (engine.trackIns[i - XV_DOSEB].s.fx2 != core::IFX_NONE)
				std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(extNow(i) * 100.f)));
			else
				std::snprintf(value, vs, "--");
			return true;
		}
		int fx, k;
		if (core::insertModAt(i - XV_BUS, fx, k) && fx == engine.ins.s.fx)
			core::insertValueText(fx, k, engine.ins.s.p[fx][k], value, vs);
		else
			std::snprintf(value, vs, "--");
		return true;
	}
	const char* controlName(int id, const char* fallback) const {
		const int t = soundTrack(id), k = soundIndex(id);
		if (t < 0 || libControl(k) < 0) return fallback;
		const char* label = paramLabel(k, voiceOf(t));
		return *label ? label : fallback;
	}
	/// LIVE encoder `i` given a control: as its tab turns it. A sound control
	/// of the selected track: steps held = their lock, an alternate pad held =
	/// its alternate sound.
	void liveAssignedTurn(int i, int delta, bool fine) {
		const core::ModTarget* m = liveSet.targetOf(liveTable(), i);
		if (!m)
			return;
		if (m->ref >= kLiveDose) {
			int t = m->ref - kLiveDose;
			if (t >= 0 && t < kTracks)
				liveDoseTurn(t, delta, fine);
			return;
		}
		if (liveExtTurn(m->ref, delta, fine))  // (v2_a) a send, a setting of an insert
			return;
		if (m->ref >= kModChosen && m->ref < kModChosen + kSoundParams) {
			int k = m->ref - kModChosen;
			if (held) {
				heldEdited = true;
				keepGesture(G_LOCK + i, "lock of a step");
				lockHeld(k, delta);
				return;
			}
			if (altHeld >= 0) {
				keepGesture(G_ALT + i, "alternate sound");
				altTurn(altHeld, k, delta);
				return;
			}
		}
		int r = modResolve(m->ref);
		if (r < 0 || r >= kParams)
			return;
		keepGesture(G_LIVE + r, controlName(r, m->name));
		float v = param[r];
		if (soundIndex(r) == TP_TUNE && scaleOn(soundTrack(r))) {  // TUNE of a track in the key: a degree
			param[r] = tuneNudge(soundTrack(r), v, delta, fine);
			return;
		}
		if (soundTrack(r) >= 0 && boxSteps(soundTrack(r), soundIndex(r))) {  // (relecture) a place a detent
			param[r] = soundNudge(soundTrack(r), soundIndex(r), v, delta, fine);
			return;
		}
		if (m->stepped)
			v = std::round(v) + (delta > 0 ? 1.f : -1.f);
		else
			v += (m->max - m->min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		param[r] = clampF(v, m->min, m->max);
	}
	/// Push Core's console: LIVE encoder `i`, as Note turns it (no step held).
	void liveEncoder(int i, int delta, bool fine) {
		if (i < 0 || i >= core::kLiveAll)  // LIVE 9-16: page 2 of Core's deck
			return;
		if (liveSet.assigned(i)) {
			liveAssignedTurn(i, delta, fine);
			return;
		}
		int k = pageOneParam(i);
		if (k < 0)
			return;
		if (k == kEncLength) {
			Track& tr = trackData(track);
			keepTrack("length");
			lenByHand();
			tr.length = static_cast<uint8_t>(clampInt(tr.length + (delta > 0 ? 1 : -1), 1, kSteps));
			trackChanged();
			return;
		}
		if (k == kEncFamily) {
			familyEncoder(i, delta);
			return;
		}
		if (k == TP_VOICE && voiceIntoSamples(track, delta, G_PARAM + i + 8 * track))  // (2026-11-05) on into the family's samples
			return;
		keepGesture(G_PARAM + i + 8 * track, paramLabel(k, voiceOf(track)));
		float& v = param[trackParam(track, k)];
		if (k == TP_VOICE) {  // inside its family (2026-11-03)
			const int was = static_cast<int>(std::lround(v));
			v = static_cast<float>(voiceTurnInFamily(was, delta));
			settleVoice(track, was, static_cast<int>(std::lround(v)));
			rememberVoice(track, static_cast<int>(std::lround(v)));
			sayVoice(names[track], static_cast<int>(std::lround(v)));
		}
		else
			v = k == TP_TUNE ? tuneNudge(track, v, delta, fine) : boxSteps(track, k) ? soundNudge(track, k, v, delta, fine) : nudge(v, trackParamDef(k), delta, fine);
		consoleKind = k;
		consoleFamily = false;
	}
	/// What Note shows over LIVE encoder `i`; its target in the table (-1 = its own).
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const core::ModTarget* m = liveSet.targetOf(liveTable(), i);
		if (!m && core::Live::page2(i)) {  // page 2, nothing given
			std::snprintf(name, ns, "--");
			if (vs)
				value[0] = 0;
			return -1;
		}
		if (!m) {
			pageOneColumn(i, name, ns, value, vs);
			return -1;
		}
		core::Live::nameOf(*m, name, ns);
		if (m->ref >= kLiveDose) {  // an insert's dose: its MIX, "--" with no effect there
			int t = m->ref - kLiveDose;
			const core::InsertState* st = t >= 0 && t < kTracks ? &engine.trackIns[t].s : nullptr;
			if (st && st->on())
				std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(st->mix * 100.f)));
			else
				std::snprintf(value, vs, "--");
			return liveSet.target(i);
		}
		if (vs && liveExtText(m->ref, value, vs))  // (v2_a) a send, a setting of an insert
			return liveSet.target(i);
		int r = modResolve(m->ref);
		if (const char* label = controlName(r, nullptr))
			std::snprintf(name, ns, "%s%s%s", m->prefix, *m->prefix ? ":" : "", label);
		float v = r >= 0 && r < kParams ? param[r] : 0.f;
		bool locked = false;
		if (m->ref >= kModChosen && m->ref < kModChosen + kSoundParams) {
			int k = m->ref - kModChosen;
			if (held && firstHeld >= 0 && trackData(track).steps[firstHeld].hasLock(k)) {
				v = trackData(track).steps[firstHeld].lockValue(k, lockBase(track, k));
				locked = true;
			}
		}
		bool moved = !locked && mod.modulated(modTable(), r, v);
		char t[16];
		char note[8];
		if (soundIndex(r) == TP_TUNE && tuneText(soundTrack(r), moved ? param[r] : v, note, sizeof(note)))
			std::snprintf(t, sizeof(t), "%s%s", locked ? "*" : moved ? "~" : "", note);  // in Core's key: the note
		else if (m->stepped)
			std::snprintf(t, sizeof(t), "%s%d", locked ? "*" : "", static_cast<int>(std::lround(v)));
		else
			barValue(t, sizeof(t), m->max > m->min ? (v - m->min) / (m->max - m->min) : 0.f, locked);
		if (moved && t[0] != '~')
			t[0] = '~';
		std::snprintf(value, vs, "%s", t);
		return liveSet.target(i);
	}
	/// Encoder `e` of page 1 on the display (Note, Clip, SOURCE 1/2): its name
	/// over its value, as ever.
	void pageOneColumn(int e, char* name, size_t ns, char* value, size_t vs) const {
		const Track& tr = trackData(track);
		int k = pageOneParam(e);
		if (vs)
			value[0] = 0;
		if (k < 0) {
			std::snprintf(name, ns, "--");  // the voice has no control here (its place stays)
			return;
		}
		if (k == kEncLength) {
			std::snprintf(name, ns, "LENGTH");
			std::snprintf(value, vs, "%d", tr.length);
			return;
		}
		if (k == kEncFamily) {  // the family of the voice shown (a lock's, the alternate's), "*" when it is theirs
			int ft = altHeld >= 0 && !held ? altHeld : track;
			float fv = param[trackParam(ft, TP_VOICE)];
			bool flock = false;
			if (held && firstHeld >= 0 && tr.steps[firstHeld].hasLock(TP_VOICE)) {
				fv = tr.steps[firstHeld].lockValue(TP_VOICE);
				flock = true;
			}
			else if (altHeld >= 0 && !held && ((engine.altMask[ft] >> TP_VOICE) & 1ull)) {
				fv = engine.alt[ft][TP_VOICE];
				flock = true;
			}
			char f[16];
			if (std::lround(fv) == kSampleVoice)
				std::snprintf(f, sizeof(f), "SAMPLE");  // (2026-11-04) in no family's turn
			else
				familyColumn(static_cast<int>(std::lround(fv)), f, sizeof(f));
			std::snprintf(name, ns, "FAMILY");
			std::snprintf(value, vs, "%s%s", flock ? "*" : "", f);
			return;
		}
		int t = altHeld >= 0 && !held ? altHeld : track;
		bool locked = false;
		float v = param[trackParam(t, k)];
		if (held && firstHeld >= 0 && tr.steps[firstHeld].hasLock(k)) {
			v = tr.steps[firstHeld].lockValue(k, lockBase(track, k));
			locked = true;
		}
		else if (altHeld >= 0 && !held && ((engine.altMask[t] >> k) & 1ull)) {
			v = engine.alt[t][k];
			locked = true;
		}
		// A cabled MOD jack moves it: the value as it plays, '~' in front.
		bool moved = !locked && altHeld < 0 && mod.modulated(modTable(), trackParam(t, k), v);
		std::snprintf(name, ns, "%s", paramLabel(k, voiceOf(t)));
		char val[16], note[8] = "";
		if (k == TP_PAN)
			panValue(val, sizeof(val), v, locked);
		else if (k == TP_VOICE && std::lround(v) == kSampleVoice) {
			char w[12];  // (2026-11-04) SAMPLE: the track's file (MISSING, -- )
			sampleWordOf(t, w, sizeof(w));
			std::snprintf(val, sizeof(val), "%s%s", locked ? "*" : "", w);
		}
		else if (k == TP_VOICE)
			std::snprintf(val, sizeof(val), "%s%s", locked ? "*" : "", voiceShort(static_cast<int>(std::lround(v))));
		else if (k == TP_TUNE && tuneText(t, moved ? param[trackParam(t, k)] : v, note, sizeof(note)))
			std::snprintf(val, sizeof(val), "%s%s", locked ? "*" : "", note);  // in Core's key: the note ("A1")
		else if (k == TP_TUNE && voiceOf(t) == kSampleVoice)
			std::snprintf(val, sizeof(val), "%s%+dst", locked ? "*" : "", static_cast<int>(SampleVoice::semitones(moved ? param[trackParam(t, k)] : v)));  // (2026-11-04) in semitones
		else if (k == TP_X3 && voiceOf(t) == kSampleVoice)
			sliceText(t, v, locked, val, sizeof(val));  // (sons2, breaks) SLICE
		else if (k == TP_X4 && voiceOf(t) == kSampleVoice)
			std::snprintf(val, sizeof(val), "%s%s", locked ? "*" : "", kSpNames[spOfValue(v)]);  // (lot 0312, percus) SP-1200
		else if (boxWord(t, k, v))
			std::snprintf(val, sizeof(val), "%s%.7s", locked ? "*" : "", boxWord(t, k, v));  // (lot 2412) the ER-1's switches
		else
			barValue(val, sizeof(val), v, locked);
		if (locked && held && firstHeld >= 0 && tr.steps[firstHeld].hasLock(k))
			core::offsetColumn(val, sizeof(val), core::nativeMark(tr.steps[firstHeld].lock[tr.steps[firstHeld].lockAt(k)].value));
		if (moved && (k == TP_VOICE || note[0])) {
			char t2[16];
			std::snprintf(t2, sizeof(t2), "~%s", val);
			std::snprintf(val, sizeof(val), "%.*s", push::kDisplayColumnWidth, t2);
		}
		else if (moved && k == TP_PAN) {
			char t2[16];
			std::snprintf(t2, sizeof(t2), "~%s", val);
			std::snprintf(val, sizeof(val), "%s", t2);
		}
		else if (moved)
			val[0] = '~';
		std::snprintf(value, vs, "%s", val);
	}
	/// The name encoder `i` has of its own (what Delete + a finger brings back).
	void liveOwnName(int i, char* out, size_t size) const {
		char v[16];
		pageOneColumn(i, out, size, v, sizeof(v));
	}
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		bool here = livePage() && !held && altHeld < 0 && !ctx.shift;
		liveSet.touch(i, down && here);
		if (!down || !here || !deleteHeld)
			return;
		char msg[48], own[16];
		if (liveSet.assigned(i)) {
			keep("LIVE back");
			liveSet.reset(i);
		}
		liveOwnName(i, own, sizeof(own));
		liveSet.assignedText(i, liveTable(), own, msg, sizeof(msg));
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
		else if (q == 0 && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			guide.say("%s", msg);
		}
	}
	/// Learning: the control of a tab (learnRef) takes the place.
	bool liveLearn(int ref) {
		// (ultime) the sends, the inserts' settings were MOD only; (v2_a) LIVE
		// turns them too now (liveExtTurn): learned as any control.
		if (ref < 0 || !liveSet.learnWants(liveTable(), ref))
			return false;
		char msg[48];
		keep("LIVE");
		liveSet.learnTurn(liveTable(), ref);
		liveSet.assignedText(liveSet.lastLearned, liveTable(), "", msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keep("LIVE");
		char own[16] = "";
		if (s < core::kLiveSlots)
			liveOwnName(s, own, sizeof(own));
		liveSet.applyAsk(s, index, liveTable());
		char msg[48];
		liveSet.askText(s, liveTable(), own, msg, sizeof(msg));
		guide.say("%s", msg);
	}
	/// Page 1 as Device shows it (SOURCE 1/2): the encoders of Note and Clip,
	/// whatever the mode (Track's are the levels).
	int pageOneParam(int e) const {
		if (e < 0 || e >= push::kEncoders)
			return -1;
		if (e >= kVoiceEncoders) {
			const int fixed[4] = {TP_LEVEL, TP_PAN, TP_VOICE, kEncFamily};
			return fixed[e - kVoiceEncoders];
		}
		return voiceControl(voiceOf(track), e);
	}

	/// Track `t`'s times on the tempo: 1 its Hold, 2 its sample's SYNC, 4 SYNC STRETCH.
	int8_t syncOf(int t) const {
		return static_cast<int8_t>((engine.holdSync[t] ? 1 : 0) | (engine.sampleSync[t] ? 2 : 0) | (engine.syncStretch[t] ? 4 : 0));
	}
	void syncTo(int t, int v) {
		pageSerial[t] = 0;  // a scene, kit or Undo supersedes a pending page load
		if (v < 0)
			return;  // not said: the hand's stays
		engine.holdSync[t] = (v & 1) != 0;
		engine.sampleSync[t] = (v & 2) != 0;
		engine.syncStretch[t] = (v & 4) != 0;
	}
	/// The eight tracks in one number of the text, three bits each.
	static int syncPack(const int8_t (&v)[kTracks]) {
		int all = 0;
		for (int t = 0; t < kTracks; t++)
			all |= (v[t] > 0 ? v[t] & 7 : 0) << (3 * t);
		return all;
	}
	static void syncUnpack(int8_t (&v)[kTracks], int all) {
		for (int t = 0; t < kTracks; t++)
			v[t] = static_cast<int8_t>((all >> (3 * t)) & 7);
	}

	// --- TUNE in Core's key (Scale.hpp, MACHINE 3/3 SCALE, 27/10/2026) ---------------------
	bool scaleOn(int t) const { return t >= 0 && t < kTracks && ((scaleMask >> t) & 1u); }
	float c2Of(int t) const { return param[trackParam(t, TP_C2)]; }
	/// The TUNE of track `t` turned by `delta`: on a track in the key whose
	/// voice has a pitch, one degree of the key (within its travel); otherwise
	/// as ever.
	float tuneNudge(int t, float v, int delta, bool fine) const {
		if (scaleOn(t)) {
			scale::Pitch p = scale::pitchOfVoice(voiceOf(t));
			if (p.pitched())
				return scale::stepDegree(p, v, delta, engine.key, c2Of(t));
		}
		return nudge(v, trackParamDef(TP_TUNE), delta, fine);
	}
	/// (lot 2412) Param `k` of track `t` as a switch of a drum box's voice (boites::stepsOf): how
	/// many places it has (0 = none), and the word of a value (null = none).
	int boxSteps(int t, int k) const {
		const int v = voiceOf(t);
		if (boxOfVoice(v) < 0 && !worldVoice(v))
			return 0;
		for (int i = 0; i < lib::kControls; i++)
			if (controlParam(i) == k)
				return worldVoice(v) ? monde::stepsOf(v - kWorldVoiceFirst, i) : boites::stepsOf(boxKindOfVoice(v), i);  // (lot 2512) the strokes of the world's
		return 0;
	}
	const char* boxWord(int t, int k, float value) const {
		if (worldVoice(voiceOf(t)))
			return !boxSteps(t, k) ? nullptr : monde::stepWord(voiceOf(t) - kWorldVoiceFirst, 3, value);
		if (!boxSteps(t, k))
			return nullptr;
		int at = 5;
		for (int i = 0; i < lib::kControls; i++)
			if (controlParam(i) == k)
				at = i;
		return boites::stepWord(boxKindOfVoice(voiceOf(t)), at, value);
	}
	/// Sound param `k` of track `t` turned (TUNE: tuneNudge()).
	float soundNudge(int t, int k, float v, int delta, bool fine) const {
		if (k == TP_VOICE)  // a lock, the alternate sound: inside the family, or FAMILY's turn (2026-11-03)
			return static_cast<float>(familyGesture ? familyTurn(static_cast<int>(std::lround(v)), delta)
			                                        : voiceTurnInFamily(static_cast<int>(std::lround(v)), delta));
		if (k == TP_X3)  // (sons2, breaks) SLICE of a break: a slice a detent
			if (const SampleData* d = breakOf(t))
				return sliceNudge(v, d->nslices, delta);
		if (k == TP_X4 && voiceOf(t) == kSampleVoice)  // (lot 0312, percus) SP-1200: a colour a detent
			return spNudge(v, delta);
		if (int n = boxSteps(t, k))  // (lot 2412) a switch of a drum box: a place a detent
			return (static_cast<float>(clampInt(boites::stepAt(n, v) + (delta > 0 ? 1 : -1), 0, n - 1)) + 0.5f) / static_cast<float>(n);
		return k == TP_TUNE ? tuneNudge(t, v, delta, fine) : nudge(v, soundParamDef(k), delta, fine);
	}
	/// The display names the family of a voice chosen: "HAT C: HATS/CYMB 808 OH".
	void sayVoice(const char* who, int v) {  // the fine family, the voice's place in it (2026-11-03): "KICK: KICK 3/14 PSY KICK"
		if (v == kSampleVoice) {
			guide.say("%.8s: SAMPLE (Shift+Browse)", who);  // (2026-11-04)
			return;
		}
		char b[40];
		voiceFamilyText(v, b, sizeof(b));
		guide.say("%s: %s", who, b);
	}
	/// A TUNE value of track `t` as the note it plays ("A1"), when the track
	/// is in the key and its voice has a pitch; false = a plain value.
	bool tuneText(int t, float v, char* out, size_t size) const {
		if (!scaleOn(t))
			return false;
		int m = scale::degreeMidi(scale::pitchOfVoice(voiceOf(t)), v, engine.key, c2Of(t));
		if (m < 0)
			return false;
		scale::noteName(m, out, size);
		return true;
	}
	/// A TUNE value set from the panel on track `t`: in the key, the degree it
	/// names, kept in the travel.
	float tuneSnap(int t, float v) const {
		if (!scaleOn(t))
			return v;
		scale::Range r = scale::rangeOf(scale::pitchOfVoice(voiceOf(t)), engine.key, c2Of(t));
		return r.any ? scale::degreeValue(r.clamp(scale::degreeOf(v))) : v;
	}
	/// A TUNE value of voice `fromVoice` (read as a degree when `fromOn`) as
	/// the value that plays the same note on `toVoice` (a degree when `toOn`;
	/// a free TUNE: the nearest note's degree). The same reading on both
	/// sides, or a voice with no pitch: the value as it is.
	float convertTune(float v, int fromVoice, bool fromOn, int toVoice, bool toOn, float c2) const {
		if (fromOn == toOn)
			return v;
		scale::Pitch a = scale::pitchOfVoice(fromVoice), b = scale::pitchOfVoice(toVoice);
		if (!a.pitched() || !b.pitched())
			return v;
		const acoustic::Key& k = engine.key;
		float hz = scale::hzAt(a, fromOn ? scale::freeTune(a, v, k, c2) : v, k, c2);
		return toOn ? scale::degreeValue(scale::nearestDegree(b, hz, k, c2)) : scale::tuneAt(b, hz, k, c2);
	}
	/// The TUNE locks of track `t` in pattern `pat` read again (`from` ->
	/// `to`, as convertTune()); `voice`: the voice that plays them (a step
	/// that locks VOICE: its own).
	void convertLocks(Pattern& pat, int t, int voice, bool from, bool to, float c2) {
		for (Step& st : pat.track[t].steps)
			if (st.hasLock(TP_TUNE) && !core::nativeOffset(st.lock[st.lockAt(TP_TUNE)].value)) {
				int v = st.hasLock(TP_VOICE) ? static_cast<int>(std::lround(st.lockValue(TP_VOICE))) : voice;
				st.setLock(TP_TUNE, convertTune(st.lockValue(TP_TUNE), v, from, v, to, c2));
			}
	}
	/// Track `t` in Core's key or free (no entry of Undo: the caller keeps
	/// one). What its TUNE holds is read again so that it plays the same
	/// notes: the param, its alternate sound, the locks of the eight
	/// patterns, the sound the scenes keep (and a glide of it).
	void setScale(int t, bool on) {
		if (t < 0 || t >= kTracks || scaleOn(t) == on)
			return;
		bool was = !on;
		float c2 = c2Of(t);
		int voice = voiceOf(t);
		auto conv = [&](float v, int vc) { return convertTune(v, vc, was, vc, on, c2); };
		auto altVoice = [&](uint64_t mask, const float* alt, int otherwise) {
			return (mask >> TP_VOICE) & 1ull ? static_cast<int>(std::lround(alt[TP_VOICE])) : otherwise;
		};
		float& tune = param[trackParam(t, TP_TUNE)];
		tune = conv(tune, voice);
		if ((engine.altMask[t] >> TP_TUNE) & 1ull)
			engine.alt[t][TP_TUNE] = conv(engine.alt[t][TP_TUNE], altVoice(engine.altMask[t], engine.alt[t], voice));
		for (int p = 0; p < kPatterns; p++) {
			SceneSound& sc = sceneSound[p];
			int sv = sc.stored ? static_cast<int>(std::lround(sc.params[t * kSoundParams + TP_VOICE])) : voice;
			convertLocks(engine.patterns[p], t, sv, was, on, c2);
			SceneSound& sh = sceneHand[p];
			if (sh.stored) {  // the scene as stored by hand: Select + scene plays it at its pitch
				const int hv = static_cast<int>(std::lround(sh.params[t * kSoundParams + TP_VOICE]));
				float& ht = sh.params[t * kSoundParams + TP_TUNE];
				ht = conv(ht, hv);
				if ((sh.altMask[t] >> TP_TUNE) & 1ull)
					sh.alt[t][TP_TUNE] = conv(sh.alt[t][TP_TUNE], altVoice(sh.altMask[t], sh.alt[t], hv));
			}
			if (!sc.stored)
				continue;
			float& st = sc.params[t * kSoundParams + TP_TUNE];
			st = conv(st, sv);
			if ((sc.altMask[t] >> TP_TUNE) & 1ull)
				sc.alt[t][TP_TUNE] = conv(sc.alt[t][TP_TUNE], altVoice(sc.altMask[t], sc.alt[t], sv));
		}
		if (glideScene >= 0)
			glideFrom[t * kSoundParams + TP_TUNE] = conv(glideFrom[t * kSoundParams + TP_TUNE], voice);
		scaleMask = static_cast<uint8_t>(on ? scaleMask | (1u << t) : scaleMask & ~(1u << t));
		engine.scaleMask = scaleMask;
		paramsChanged = true;  // the module writes the TUNE back to Rack
	}
	/// MACHINE 3/3 SCALE (and the panel's switch): track `t` in the key or
	/// free, one entry of Undo; the display says what it is now.
	void scaleSet(int t, bool on) {
		if (t < 0 || t >= kTracks)
			return;
		if (scaleOn(t) != on) {
			char what[32];
			std::snprintf(what, sizeof(what), "%s scale %s", names[t], on ? "on" : "off");
			keep(what);
			setScale(t, on);
		}
		sayScale(t);
	}
	/// What MACHINE 3/3 shows under track `t`: its note ("A1"), "off", "--"
	/// (a voice with no pitch), "in key" (HANG, BOWL, KALIMBA).
	void scaleColumn(int t, char* out, size_t size) const {
		scale::Pitch p = scale::pitchOfVoice(voiceOf(t));
		if (p.law == scale::LAW_KEYED)
			std::snprintf(out, size, "in key");
		else if (!p.pitched())
			std::snprintf(out, size, "%s", scaleOn(t) ? "on --" : "--");
		else if (!scaleOn(t) || !tuneText(t, param[trackParam(t, TP_TUNE)], out, size))
			std::snprintf(out, size, "off");
	}
	void sayScale(int t) {
		int voice = voiceOf(t);
		scale::Pitch p = scale::pitchOfVoice(voice);
		char note[8];
		if (p.law == scale::LAW_KEYED)
			guide.say("%.8s: %.8s already in key", names[t], voiceShort(voice));
		else if (!p.pitched())
			guide.say("%.8s SCALE %.3s: no pitch", names[t], scaleOn(t) ? "ON" : "OFF");
		else if (scaleOn(t) && tuneText(t, param[trackParam(t, TP_TUNE)], note, sizeof(note)))
			guide.say("%s  %s  SCALE ON", names[t], note);
		else
			guide.say("%s SCALE OFF: TUNE free", names[t]);
	}
	/// TUNE of track `t` turned to `v`: the note, on the display.
	void sayTune(int t, float v) {
		char note[8];
		if (tuneText(t, v, note, sizeof(note)))
			guide.say("%s  %s", names[t], note);
	}
	/// Core's key changed: the tracks in it keep their degree (the engine
	/// plays the new notes); the track shown says where it went.
	void keyChanged(const acoustic::Key& next) {
		engine.keyStamp++;
		if (!keyKnown || !scaleOn(track))
			return;
		scale::Pitch p = scale::pitchOfVoice(voiceOf(track));
		float v = param[trackParam(track, TP_TUNE)];
		int a = scale::degreeMidi(p, v, engine.key, c2Of(track)), b = scale::degreeMidi(p, v, next, c2Of(track));
		if (a < 0 || b < 0)
			return;
		char na[8], nb[8];
		scale::noteName(a, na, sizeof(na));
		scale::noteName(b, nb, sizeof(nb));
		guide.say("%.8s %.4s > %.4s (key)", names[track], na, nb);
	}

	/// The alternate sound of track `t` (its upper pad in Play held): sound
	/// param `k` turned into its set of locks (Delete held: out of it).
	void altTurn(int t, int k, int delta) {
		if (k < 0 || k >= kLockParams)
			return;
		float from = (engine.altMask[t] >> k) & 1ull ? engine.alt[t][k] : param[soundParam(t, k)];
		if (deleteHeld)
			engine.altMask[t] &= ~(1ull << k);
		else {
			engine.alt[t][k] = soundNudge(t, k, from, delta, ctx.shift);
			engine.altMask[t] |= 1ull << k;
			if (k == TP_TUNE)
				sayTune(t, engine.alt[t][k]);
		}
	}
	// --- (lot 1412, condverrou) a condition by lock ----------------------------------------
	int condTurn = 0;  // the encoder's turn while Fixed Length and steps are held (0: none)
	/// The name of lock `k` for the display (8 characters at most).
	void lockName(int k, char* out, size_t size) const {
		if (pseudoLock(k))
			std::snprintf(out, size, "%s", k == kLockRatch ? "RATCH" : k == kLockMicro ? "MICRO" : "VEL");
		else if (k < kSoundParams)
			std::snprintf(out, size, "%.8s", soundLabel(k, voiceOf(track))[0] ? soundLabel(k, voiceOf(track)) : soundParamDef(k).name);
		else
			std::snprintf(out, size, "%.8s", patternLockDef(k).name);
	}
	/// Fixed Length held + steps held + the encoder of setting `k`: the condition
	/// of that lock on each held step that locks it (the list of COND: - FILL
	/// !FILL PRE !PRE NEI !NEI 1ST !1ST 1:2 ... 8:8). A step without that lock:
	/// nothing (turn the encoder first). One entry of Undo a gesture.
	void lockCondTurn(int k, int delta) {
		Track& tr = trackData(track);
		bool any = false;
		for (int i = 0; i < kSteps && !any; i++)
			any = held.has(i) && tr.steps[i].hasLock(k);
		char nm[12];
		lockName(k, nm, sizeof(nm));
		if (!any) {
			guide.say("%.8s: no lock (turn first)", nm);
			return;
		}
		heldEdited = true;
		keepGesture(G_LOCKCOND, "condition of a lock");
		for (int i = 0; i < kSteps; i++) {
			if (!held.has(i))
				continue;
			Step& s = tr.steps[i];
			int l = s.lockAt(k);
			if (l >= 0)
				s.lock[l].cond = static_cast<uint8_t>(clampInt(s.lock[l].cond + (delta > 0 ? 1 : -1), 0, kConds - 1));
		}
		const Step& f = tr.steps[firstHeld >= 0 ? firstHeld : 0];
		char c[8];
		condName(f.lockCond(k), c, sizeof(c));
		guide.say("STEP %d %.8s: %s", (firstHeld >= 0 ? firstHeld : 0) + 1, nm, f.lockCond(k) == COND_NONE ? "always" : c);
	}
	/// Fixed Length held + steps held + an encoder of their attributes: NOTE and
	/// LENGTH = the condition of their lock (TUNE, DECAY); VEL and RATCH = the
	/// step's velocity / ratchet as a lock with a condition: the first turn out of
	/// "-" moves the step's own into the lock (the step back to 100 / x1, turn its
	/// encoder for the other passes), back to "-" the lock is the step's again.
	void attrCondTurn(int attr, int delta) {
		int k = attr == core::SA_VEL ? kLockVel : attr == core::SA_RATCH ? kLockRatch : attr == core::SA_MICRO ? kLockMicro : attrLock(attr);
		if (attr == core::SA_NOTE && breakOf(track))
			k = TP_X3;
		if (k < 0) {
			guide.say("FixLen+enc: NOTE VEL LEN MIC RAT");
			return;
		}
		if (!pseudoLock(k)) {
			lockCondTurn(k, delta);
			return;
		}
		Track& tr = trackData(track);
		heldEdited = true;
		keepGesture(G_LOCKCOND, "condition of a lock");
		const bool ratch = k == kLockRatch, mic = k == kLockMicro;  // (lot 1512, verrous) + MICRO
		for (int i = 0; i < kSteps; i++) {
			if (!held.has(i))
				continue;
			Step& s = tr.steps[i];
			int l = s.lockAt(k);
			int now = l >= 0 ? s.lock[l].cond : COND_NONE;
			int to = clampInt(now + (delta > 0 ? 1 : -1), 0, kConds - 1);
			if (to == now)
				continue;
			if (to == COND_NONE) {  // the lock is the step's own again
				if (ratch)
					s.ratchet = static_cast<uint8_t>(Step::pseudoRatch(s.lock[l].value));
				else if (mic)
					s.micro = static_cast<int8_t>(Step::pseudoMicro(s.lock[l].value));
				else
					s.vel = static_cast<uint8_t>(Step::pseudoVel(s.lock[l].value));
				s.clearLock(k);
				continue;
			}
			if (l < 0) {
				if (!s.setLock(k, ratch ? static_cast<float>(s.ratchet) : mic ? static_cast<float>(s.micro) : static_cast<float>(s.vel))) {
					sayFull(i);
					continue;
				}
				l = s.lockAt(k);
				s.on = 1;
				if (ratch)
					s.ratchet = 1;
				else if (mic)
					s.micro = 0;
				else
					s.vel = 100;
			}
			s.lock[l].cond = static_cast<uint8_t>(to);
		}
		const Step& f = tr.steps[firstHeld >= 0 ? firstHeld : 0];
		char t[16];
		pseudoText(f, k, t, sizeof(t));
		guide.say("STEP %d %s: %s", (firstHeld >= 0 ? firstHeld : 0) + 1, ratch ? "RATCH" : mic ? "MICRO" : "VEL", t[0] ? t : "always");
	}
	/// A pseudo lock as the display says it: "x4 2:2", "v127 4:4" ("" = none).
	static void pseudoText(const Step& s, int k, char* out, size_t size) {
		int l = s.lockAt(k);
		if (l < 0) {
			out[0] = 0;
			return;
		}
		char c[8];
		condName(s.lock[l].cond, c, sizeof(c));
		if (k == kLockRatch)
			std::snprintf(out, size, "x%d %s", Step::pseudoRatch(s.lock[l].value), c);
		else if (k == kLockMicro)  // (lot 1512, verrous)
			std::snprintf(out, size, "%+d %s", Step::pseudoMicro(s.lock[l].value), c);
		else
			std::snprintf(out, size, "v%d %s", Step::pseudoVel(s.lock[l].value), c);
	}
	/// The lock encoder `e` reaches on the page shown with steps held (-1: none).
	int encoderLock(int e) const {
		if (heldAttrs()) {
			if (e == core::SA_VEL)
				return kLockVel;
			if (e == core::SA_RATCH)
				return kLockRatch;
			if (e == core::SA_MICRO)  // (lot 1512, verrous)
				return kLockMicro;
			if (e == core::SA_NOTE && breakOf(track))
				return TP_X3;
			return attrLock(e);
		}
		if (trackInsPage() && insSub() == 0) {
			const core::InsertState& st = engine.trackIns[track].s;
			const bool b = st.edit != 0;
			return e == 1 ? (b ? LK_INSBDOSE : LK_INSDOSE) : e >= 3 ? (b ? LK_INSB4 : LK_INS4) + (e - 3) : -1;
		}
		if (insPage() || cvPage())
			return -1;
		if (paged() && devPage != 1)
			return device::pageLock(*this, e);
		int k = paged() ? pageOneParam(e) : encoderParam(e);
		return k == kEncFamily ? TP_VOICE : (k >= 0 && k < kSoundParams ? k : -1);
	}
	/// Line 4 with steps held: under an encoder whose lock has a condition, that
	/// condition ("1:2"; RATCH / VEL: "x4 2:2"); Fixed Length held: every lock's
	/// ("-" = always), the encoders then turn them.
	void condBottom(core::Canvas& cv) const {
		if (!held || firstHeld < 0)
			return;
		const Step& s = trackData(track).steps[firstHeld];
		if (!s.lockConditional() && !fixedHeld)
			return;
		for (int e = 0; e < push::kEncoders; e++) {
			int k = encoderLock(e);
			int l = k >= 0 ? s.lockAt(k) : -1;
			if (l < 0 || (s.lock[l].cond == COND_NONE && !fixedHeld))
				continue;
			char t[16];
			if (pseudoLock(k))
				pseudoText(s, k, t, sizeof(t));
			else
				condName(s.lock[l].cond, t, sizeof(t));
			t[push::kDisplayColumnWidth] = 0;
			cv.setBottomColumn(e, t);
		}
	}
	/// A step with all its places taken: the display says it once.
	void sayFull(int i) { guide.say("STEP %d: %d locks (Del+enc frees)", i + 1, kStepLocks); }
	/// An encoder turned while steps are held: the lock of each of them (Delete
	/// held: the lock off). `k`: a sound param (kSoundParams).
	void lockHeld(int k, int delta) {
		if (condTurn) {  // (lot 1412, condverrou) Fixed Length held: the lock's condition
			lockCondTurn(k, delta);
			return;
		}
		Track& tr = trackData(track);
		for (int i = 0; i < kSteps; i++) {
			if (!held.has(i))
				continue;
			Step& s = tr.steps[i];
			if (deleteHeld) {
				s.clearLock(k);
				continue;
			}
			float from = s.lockValue(k, param[soundParam(track, k)]);
			if (!s.setLock(k, storeLock(track, k, soundNudge(track, k, from, delta, ctx.shift))))
				sayFull(i);
			else if (k == TP_TUNE && i == firstHeld)
				sayTune(track, s.lockValue(k, lockBase(track, k)));
		}
	}
	/// What a page of Device sets while steps are held: a lock.
	void lockHeldTo(int k, float v) {
		Track& tr = trackData(track);
		heldEdited = true;
		const ParamDef& d = patternLockDef(k);  // (ultime) a send's too
		for (int i = 0; i < kSteps; i++)
			if (held.has(i)) {
				if (deleteHeld)
					tr.steps[i].clearLock(k);
				else if (!tr.steps[i].setLock(k, storeLock(track, k, clampF(v, d.min, d.max))))
					sayFull(i);
			}
	}
	float heldValue(int k) const {
		if (firstHeld >= 0)
			return trackData(track).steps[firstHeld].lockValue(k, lockBase(track, k));
		return lockBase(track, k);
	}
	/// (ultime) What lock `k` of track `t` stands on when its step has none: the
	/// sound param, the send of DYN, the dose or main setting of its insert.
	float storeLock(int t, int k, float v) const {
		const ParamDef& d = patternLockDef(k);
		bool fixed = d.stepped || k == LK_DTYPE;
		if (k < kSoundParams)
			fixed = fixed || boxWord(t, k, v) || (voiceOf(t) == kSampleVoice && (k == TP_X2 || k == TP_X3 || k == TP_X4));
		return core::nativeStore(lockBase(t, k), v, d.min, d.max, fixed);
	}
	float lockBase(int t, int k) const {
		if (k >= 0 && k < kSoundParams)
			return param[soundParam(t, k)];
		if (k == LK_SENDA || k == LK_SENDB)
			return engine.dyn.t[t][k == LK_SENDA ? DS_SENDA : DS_SENDB];
		if (k == LK_INSDOSE)
			return engine.trackIns[t].s.mix;
		if (k >= LK_INS4 && k <= LK_INS8)
			return extNow(XV_INS + t * core::kInsertMain + (k - LK_INS4));
		if (k == LK_INSBDOSE)  // (lot 0812D, verrous, G3) SLOT B's dose and main settings
			return engine.trackIns[t].s.mix2;
		if (k == LK_FOLD)
			return dirtValue(t, DI_FOLD);
		if (k == LK_DTYPE)  // (lot 1512, verrous) the drive TYPE
			return static_cast<float>(driveType(t));
		if (k >= LK_INSB4 && k <= LK_INSB8) {
			const core::InsertState& st = engine.trackIns[t].s;
			const core::InsertSpec& sp = core::insertSpec(st.fx2);
			int m = st.fx2 != core::IFX_NONE ? sp.main[k - LK_INSB4] : -1;
			return m >= 0 && m < sp.count && !sp.p[m].steps ? st.p[st.fx2][m] : 0.f;
		}
		return 0.f;
	}
	/// (ultime) Steps held on FX 2/5 TRK INSERT: encoder 2 (MIX) = the dose
	/// locked on them, 4-8 = the effect's main settings (a continuous one; a
	/// switch is never locked), Delete held = the lock off. True: done.
	bool insLockTurn(int e, int delta) {
		const core::InsertState& st = engine.trackIns[track].s;
		if (!st.on())
			return false;
		// (lot 0812, A18) The lock went to slot A whatever the page showed.
		// (lot 0812D, verrous, G3) Now the slot shown: B shown = B's dose (2)
		// and main settings (4-8), its own locks (Engine: insBPlay). The slot
		// shown empty: refused, said; the turn is taken.
		const bool slotB = st.edit != 0;
		if ((e == 1 || e >= 3) && (slotB ? st.fx2 : st.fx) == core::IFX_NONE) {
			guide.say("%s", slotB ? "Step lock: slot B empty" : "Step lock: slot A empty");
			return true;
		}
		int k = -1;
		if (e == 1)
			k = slotB ? LK_INSBDOSE : LK_INSDOSE;
		else if (e >= 3) {
			int m = core::insertSlotOf(st, 0, e, false);
			if (m < 0 || core::insertSpec(st.editFx()).p[m].steps)
				return false;
			k = (slotB ? LK_INSB4 : LK_INS4) + (e - 3);
		}
		else
			return false;
		if (condTurn) {  // (lot 1412, condverrou) Fixed Length held: the lock's condition
			lockCondTurn(k, delta);
			return true;
		}
		heldEdited = true;
		keepGesture(G_LOCK + e, "lock of a step");
		Track& tr = trackData(track);
		float base = lockBase(track, k), step = 0.02f * static_cast<float>(delta) * (ctx.shift ? 0.1f : 1.f);
		for (int i = 0; i < kSteps; i++) {
			if (!held.has(i))
				continue;
			Step& s = tr.steps[i];
			if (deleteHeld) {
				s.clearLock(k);
				continue;
			}
			if (!s.setLock(k, storeLock(track, k, s.lockValue(k, base) + step)))
				sayFull(i);
		}
		if (firstHeld >= 0) {
			const Step& f = tr.steps[firstHeld];
			if (f.hasLock(k))
				guide.say("STEP %d %s%s %d%%", firstHeld + 1, slotB ? "B " : "", e == 1 ? "DOSE" : core::insertNameOf(st, 0, e, false),
				          static_cast<int>(std::lround(f.lockValue(k, base) * 100.f)));
			else
				guide.say("STEP %d: lock off", firstHeld + 1);
		}
		return true;
	}

	/// The length, the pulses or the rotation of the selected track moved: the
	/// Euclid writes its trigs again (Undo takes them back).
	void trackChanged(int t = -1) {
		Track& tr = trackData(t < 0 ? track : t);
		if (tr.pulses > tr.length)
			tr.pulses = tr.length;
		if (tr.rotate >= tr.length)
			tr.rotate = static_cast<uint8_t>(tr.length - 1);
		if (tr.pulses2 > tr.length)  // (corrjeu)
			tr.pulses2 = tr.length;
		if (tr.rotate2 >= tr.length)
			tr.rotate2 = static_cast<uint8_t>(tr.length - 1);
		if (tr.pulses)
			tr.generate();
		if ((t < 0 || t == track) && page * kWindow >= tr.length)
			page = 0;
	}
	/// (reanalyse 4, manques) The SPEED of track `t` (kTrackSpeedNames), one entry of Undo.
	/// (2026-11-23, v1 drives) The TYPE of track `t`'s DRIVE (core/Drive.hpp),
	/// kept in the track's insert state (core::InsertState::drive: with the
	/// insert it is in the Undo, the scenes, the kits, the bank, a sound saved).
	int driveType(int t) const { return core::drive::clampType(engine.trackIns[clampInt(t, 0, kTracks - 1)].s.drive); }
	void setDriveType(int t, int v, int gesture) {
		t = clampInt(t, 0, kTracks - 1);
		v = core::drive::clampType(v);
		if (driveType(t) == v)
			return;
		keepGesture(gesture, "drive type");
		engine.trackIns[t].s.drive = static_cast<uint8_t>(v);
		guide.say("%.8s DRIVE %s", names[t], core::drive::kTypeNames[v]);
	}
	/// (29/12) The place of track `t`'s DRIVE and its FOLD (Dirt.hpp), kept in the same place. A
	/// type or a symmetry chosen on a fold at 0 opens it, in the same entry of Undo.
	float dirtValue(int t, int k) const {
		return k >= 0 && k < DI_COUNT ? engine.trackIns[clampInt(t, 0, kTracks - 1)].s.dirt[k] : 0.f;
	}
	void setDirt(int t, int k, float v, int gesture) {
		if (k < 0 || k >= DI_COUNT)
			return;
		t = clampInt(t, 0, kTracks - 1);
		v = dirtClamp(k, v);
		float* d = engine.trackIns[t].s.dirt;
		if (d[k] == v)
			return;
		keepGesture(gesture, k == DI_DPLACE ? "drive place" : "fold");
		d[k] = v;
		if ((k == DI_TYPE || k == DI_SYM) && v != dirtDef(k).def && !dirtFolds(d))
			d[DI_FOLD] = 0.35f;
		char b[16];
		dirtText(k, v, b, sizeof(b));
		guide.say("%.8s %s %s", names[t], dirtDef(k).name, b);
	}
	/// (v3 couches) The layers of track `t` (Layers.hpp), kept in its insert's
	/// state as its drive type is (Undo, scenes, kits, the bank, a sound saved).
	float layerValue(int t, int k) const {
		return k >= 0 && k < LY_COUNT ? engine.trackIns[clampInt(t, 0, kTracks - 1)].s.lay[k] : 0.f;
	}
	void setLayer(int t, int k, float v, int gesture) {
		if (k < 0 || k >= LY_COUNT)
			return;
		t = clampInt(t, 0, kTracks - 1);
		v = layerClamp(k, v);
		float& now = engine.trackIns[t].s.lay[k];
		if (now == v)
			return;
		keepGesture(gesture, "layer");
		now = v;
		char b[16];
		layerText(k, v, b, sizeof(b));
		guide.say("%.8s %s %s", names[t], kLayerNames[k], b);
	}
	// --- (lot1512 son, 3) KICK LEN and CLICK (KIT 2/3 COUCHES S, encoders 6-7) ------------------
	// LEN: the amp's HOLD and DECAY as one length. 1 = HOLD 100 % (the voice free, as a kit
	// leaves it); under 1: HOLD 20 ms + 400 ms x LEN, the decay to -60 dB 150 ms + 600 ms x LEN
	// (GEN's short psy kick: LEN 0.15-0.22). What it reads back: from HOLD. The params of
	// before, no key of its own: a patch of before plays and saves as it did.
	// CLICK: the sample layer's level (S.LEVEL); from 0 with no sample picked, its click is
	// picked as GEN's psy kick has it (the bank's NOISE, S.DECAY 0.12: 60 dB in 39 ms).
	static constexpr int kClickPick = 1;  // (lot1512 son, 3) 01_CLICK of the layer bank
	// (lot1512 son, 4) K.BASS: the kick (the side chain's track) on the note of RACINE's line at
	// each hit (core/BassLink.hpp; its class in 43-62 Hz, else its fifth); RACINE absent or
	// silent so far: the TUNE as ever. Off by default; saved ("KBASS 1") only when on.
	/// (lot 25) VEL>TONE of track `t` (VoiceLevels.hpp VelTone): what it plays, whether the hand set
	/// it or not. Saved ("VTONE") where the hand did.
	float velToneOf(int t) const {
		t = clampInt(t, 0, kTracks - 1);
		return engine.velToneOf(t, voiceInstrument(voiceOf(t)));
	}
	void setVelTone(int t, float v) {
		t = clampInt(t, 0, kTracks - 1);
		engine.velTone[t] = clampF(v, 0.f, 1.f);
		guide.say("%d:%.8s VEL>TONE %d%%: soft hits darker", t + 1, names[t], static_cast<int>(std::lround(100.f * engine.velTone[t])));
	}
	bool kickBass = false;
	void setKickBass(bool on) {
		if (on == kickBass)
			return;
		kickBass = on;
		engine.bassFollow = on;
		guide.say("%s", on ? "K.BASS on: duck source follows RACINE" : "K.BASS off: source on its TUNE");
	}
	/// (lot1512 son, 3) LEN: the kick's own decay (its DECAY, page 1) and the amp's hold with it,
	/// so that neither cuts the other: hold 10 ms + 0.6 s x LEN, fall (-60 dB) 0.12 s + 0.6 s x LEN.
	float kickLenOf(int t) const {
		t = clampInt(t, 0, kTracks - 1);
		return clampF(param[soundParam(t, TP_DECAY)], 0.f, 1.f);
	}
	void setKickLen(int t, float v, int gesture) {
		t = clampInt(t, 0, kTracks - 1);
		v = clampF(v, 0.f, 1.f);
		if (std::fabs(v - kickLenOf(t)) < 1e-6f)
			return;
		keepGesture(gesture, "kick length");
		param[soundParam(t, TP_DECAY)] = v;
		float& h = param[soundParam(t, soundFx(TF_HOLD))];
		if (h < 0.995f && !engine.holdSync[t]) {  // leave a tempo division untouched; an amp that holds: its hold and fall follow (free: it stays free)
			const float holdS = 0.01f + 0.6f * v, t60 = 0.12f + 0.6f * v;
			h = v >= 0.995f ? 1.f : clampF(std::sqrt(holdS * 0.5f), 0.f, 0.994f);
			param[soundParam(t, soundFx(TF_DEC))] = clampF(std::log2(t60 / 0.02f) / 8.f, 0.f, 1.f);
		}
		paramsChanged = true;
		guide.say("%.8s LEN %d%%", names[t], static_cast<int>(std::lround(v * 100.f)));
	}
	float kickClickOf(int t) const { return layerValue(t, LY_SPICK) > 0.5f ? layerValue(t, LY_SLEVEL) : 0.f; }
	void setKickClick(int t, float v, int gesture) {
		t = clampInt(t, 0, kTracks - 1);
		v = clampF(v, 0.f, 1.f);
		if (layerValue(t, LY_SPICK) < 0.5f) {
			if (v <= 0.f)
				return;
			setLayer(t, LY_SPICK, static_cast<float>(kClickPick), gesture);
			setLayer(t, LY_SDECAY, 0.12f, gesture);
		}
		setLayer(t, LY_SLEVEL, v, gesture);
	}
	void setTrackSpeed(int t, int v) {
		t = clampInt(t, 0, kTracks - 1);
		v = clampInt(v, 0, kTrackSpeeds - 1);
		if (trackData(t).speed == v)
			return;
		keepTrack("speed");
		trackData(t).speed = static_cast<uint8_t>(v);
		guide.say("%.8s SPEED x%s", names[t], kTrackSpeedNames[v]);
	}
	void setEuclid(int pulses, int rotate, int length) {
		keepTrack("euclid");
		euclidOf(track, pulses, rotate, length);
	}
	/// The length, the pulses and the rotation of track `t` (no entry of Undo:
	/// the caller keeps one).
	void euclidOf(int t, int pulses, int rotate, int length) {
		Track& tr = trackData(t);
		if (length != tr.length)
			lenByHand();
		tr.length = static_cast<uint8_t>(clampInt(length, 1, kSteps));
		tr.pulses = static_cast<uint8_t>(clampInt(pulses, 0, tr.length));
		tr.rotate = static_cast<uint8_t>(clampInt(rotate, 0, tr.length - 1));
		trackChanged(t);
	}

	// --- ENERGY by track and the page EUCLIDE (26/10/2026) ------------------------------------
	/// Setting `x` (EX_EMODE .. EX_E2MODE) of track `t`, and its top.
	int trackSetting(int t, int x) const {
		const Track& tr = trackData(t);
		switch (x) {
			case EX_EMODE: return tr.emode;
			case EX_ACCP: return tr.accPulses;
			case EX_ACCROT: return tr.accRotate;
			case EX_EPROB: return tr.eprob;
			case EX_EVEL: return tr.evel;
			case EX_FILLP: return tr.fillPlus;
			case EX_E2PUL: return tr.pulses2;
			case EX_E2ROT: return tr.rotate2;
			case EX_E2MODE: return tr.mode2;
			default: return 0;
		}
	}
	float trackSettingMax(int t, int x) const {
		const Track& tr = trackData(t);
		switch (x) {
			case EX_EMODE: return kEnergyModes - 1.f;
			case EX_E2MODE: return kEuclid2Modes - 1.f;
			case EX_E2ROT:
			case EX_ACCROT: return static_cast<float>(tr.length > 1 ? tr.length - 1 : 0);
			case EX_EPROB: return 100.f;
			case EX_EVEL: return 127.f;
			default: return static_cast<float>(tr.length);  // ACC PULSES, FILL+
		}
	}
	/// No entry of Undo (the caller keeps one). A new ENERGY mode ends the dice
	/// of before (Track::legacy): the ghosts are dealt by the seed from then on.
	void setTrackSetting(int t, int x, int v) {
		t = clampInt(t, 0, kTracks - 1);
		Track& tr = trackData(t);
		v = clampInt(v, 0, static_cast<int>(trackSettingMax(t, x)));
		const bool e2 = tr.euclid2();
		switch (x) {
			case EX_EMODE:
				if (v != tr.emode)
					tr.legacy = 0;
				tr.emode = static_cast<uint8_t>(v);
				guide.say("%s ENERGY: %s", names[t], kEnergyModeKeys[tr.emode]);
				break;
			case EX_ACCP: tr.accPulses = static_cast<uint8_t>(v); break;
			case EX_ACCROT: tr.accRotate = static_cast<uint8_t>(v); break;
			case EX_EPROB: tr.eprob = static_cast<uint8_t>(v); break;
			case EX_EVEL: tr.evel = static_cast<uint8_t>(v); break;
			case EX_FILLP: tr.fillPlus = static_cast<uint8_t>(v); break;
			case EX_E2PUL: tr.pulses2 = static_cast<uint8_t>(v); break;
			case EX_E2ROT: tr.rotate2 = static_cast<uint8_t>(v); break;
			case EX_E2MODE: tr.mode2 = static_cast<uint8_t>(v); break;
			default: break;
		}
		if (x >= EX_E2PUL && (e2 || tr.euclid2()))  // (corrjeu) heard before or now: the trigs again
			tr.generate();
		if (x != EX_EMODE && !tr.pulses)
			guide.say("EUCLID: %.8s has PULSES 0", names[t]);
	}

	// --- GEN (Shift + New) and MUTATE (New), Gen.hpp ---------------------------------------------
	/// The kick: the side chain's track (SC Trk; track 1 in every kit).
	int kickTrack() const { return engine.scTrack(param); }
	// --- (sons2, breaks) A BREAK ON A TRACK (Breaks.hpp) ------------------------------------------
	/// Track `t`'s sample when it is a break (its voice SAMPLE, its file cut
	/// on its hits), else null.
	const SampleData* breakOf(int t) const {
		if (t < 0 || t >= kTracks || voiceOf(t) != kSampleVoice)
			return nullptr;
		const SampleData* d = engine.sampleOf(t);
		return d && d->isBreak() ? d : nullptr;
	}
	/// GEN written on pattern `p`: the tracks not kept that play a break get a
	/// break's pattern (genBreak) instead of their role's.
	// GEN draws tune in knob units. Attach it once the new sound is in place.
	void genOffsets(Pattern& p, uint8_t tracks) const {
		for (int t = 0; t < kTracks; ++t)
			if ((tracks >> t) & 1u)
				for (Step& st : p.track[t].steps) {
					int i = st.lockAt(TP_TUNE);
					if (i >= 0 && !core::nativeOffset(st.lock[i].value))
						st.lock[i].value = storeLock(t, TP_TUNE, st.lock[i].value);
				}
	}
	void genBreaks(Pattern& p) {
		for (int t = 0; t < kTracks; t++)
			if (!gen.kept(t))
				if (const SampleData* d = breakOf(t)) {
					// (2026-11-18, fix2) A break of 2 bars on a 16-step GEN: its
					// whole length (a multiple of GEN's), its second bar played too.
					// (lot2012 mesure3) its bars in the rack's meter (16 steps a bar in 4/4)
					int len = genLength(), blen = d->bars * barSteps();
					if (blen > len && len > 0)
						len = std::min(kSteps, len * static_cast<int>(std::lround(static_cast<float>(blen) / static_cast<float>(len))));
					GenSettings settings = gen;
					settings.density = gen.densityOf(t);
					genBreak(p.track[t], t, breakMapOf(d), settings, len);
				}
	}
	/// A break just put on track `t` (Duplicate + Browse, VOICE onto it): an
	/// empty track of the scene gets it as it was played (in the Undo of the
	/// gesture that brought the sample).
	void breakArrived(int t) {
		const SampleData* d = breakOf(t);
		if (!d)
			return;
		genLevel.startBreak(t, param);  // (2026-11-18, fix2) its GAIN to the kit's tracks (16 LU under before)
		Track& tr = trackData(t);
		for (int i = 0; i < kSteps; i++)
			if (tr.steps[i].on) {
				guide.say("%d:%s %d slices: NOTE=SLICE", t + 1, names[t], d->nslices);
				return;
			}
		asPlayed(tr, breakMapOf(d));
		kickDirty = true;
		guide.say("%d:%.8s %d sl. Shift+New=GEN", t + 1, names[t], d->nslices);
	}
	/// SLICE `v` turned by `delta` on a break of `n` slices: S1 .. Sn, then ALL
	/// (the whole file, from the middle of the knob up).
	static float sliceNudge(float v, int n, int delta) {
		int cur = sliceOfValue(v, n);
		int idx = cur < 0 ? n : cur;
		idx += delta > 0 ? 1 : -1;
		idx = idx < 0 ? 0 : (idx > n ? n : idx);
		return idx >= n ? kSliceWhole : sliceValue(idx);
	}
	/// SLICE `v` of track `t` as the display says it: "ALL", "S5/21" (a break).
	void sliceText(int t, float v, bool locked, char* out, size_t size) const {
		const SampleData* d = breakOf(t);
		int k = d ? sliceOfValue(v, d->nslices) : -1;
		if (k < 0)
			std::snprintf(out, size, "%sALL", locked ? "*" : "");
		else
			std::snprintf(out, size, "%sS%d/%d", locked ? "*" : "", k + 1, d->nslices);
	}
	/// The roles of the eight tracks from their voices (the kick: kickTrack()).
	// GR_HAT also covers shakers and GR_OPEN covers rides. Only choke actual hats.
	uint8_t genHats(uint8_t drawn = 0) const {
		uint8_t mask = 0;
		for (int t = 0; t < kTracks; t++) {
			const int voice = (drawn & (1u << t)) ? static_cast<int>(std::lround(genSnd[t].s[TP_VOICE])) : voiceOf(t);
			const int sf = voiceSoundFamily(voice);
			if (sf == SF_CH || sf == SF_OH) mask |= 1u << t;
		}
		return mask;
	}
	void genRolesNow(int* roles) const {
		int voices[kTracks];
		for (int t = 0; t < kTracks; t++)
			voices[t] = voiceOf(t);
		// (corr2 rythme, R10) CLASSIC: no track is the KICK (the timpani a TONE by its voice)
		genRoles(voices, gen.style == GS_CLASSIC ? -1 : kickTrack(), roles);
		// In the new kits FM bass, stabs and cowbell otherwise all read as percussion.
		if (gen.style >= GS_AMAPIANO) {
			for (int t = 0; t < kTracks; ++t) {
				if (roles[t] == GR_KICK) continue;
				const int ins = voiceInstrument(voices[t]);
				if (gen.style == GS_PHONK && ins == lib::I808_CB)
					roles[t] = GR_TONE;
				if (ins == lib::ISYN_FM && t == 7)
					roles[t] = gen.style == GS_PHONK ? GR_PERC : gen.style == GS_EBM ? GR_TONE : GR_LOW;
				if (gen.style == GS_EBM && ins == lib::I909_LT)
					roles[t] = GR_LOW;
			}
		}
	}
	/// The length GEN writes: the kick track's (ORIENT: 14 or 28 = 7/8, 18 or 36 = 9/8).
	/// (lot2012 mesure2) As many bars of the rack's meter as it held bars of the meter GEN
	/// wrote it in (sceneMeter; a scene not written by GEN: 4/4): 16 steps in 3/4 = 12, 32
	/// in 12/8 = 48; a length of no whole bar stays. 4/4 from a 4/4 scene: as before.
	/// (lot2012 mesure3) In 6/8 the bell of AFRO and LATIN (x.x.xx.x.x.x) lasts two bars:
	/// a GEN of a pattern of one bar writes two (genBellBars), else half the bell plays.
	int genLength() const {
		const int l = genLengthBase();
		return genBellBars(l) ? 2 * l : l;
	}
	/// (lot 25) SEVERAL BARS IN AN EMPTY PATTERN. GEN wrote the one bar a cleared pattern has:
	/// in 26 styles of 39 the second bar was the first, and the phrases of Gen.hpp (its end, its
	/// answer) never came. An empty pattern whose length nobody chose takes 4 bars (64 steps),
	/// 2 in TEKNO, HARDTEK, HARDTECH; written, it keeps the length it has, whatever GEN comes.
	uint32_t lenHand = 0;       // the scenes whose length the hand set (saved while empty: LENHAND)
	int genLenAsk = 0;          // the length of the GEN being drawn (0: the kick track's)
	bool genSeedBack = false;   // (Foret.cpp rackGen) a seed of before given back by hand: its law, its bar
	void lenByHand() { lenHand |= 1u << clampInt(engine.current, 0, kPatterns - 1); }
	int genNewLength() const {
		int bars = gen.style == GS_TEKNO || gen.style == GS_HARDTEK || gen.style == GS_HARDTECH ? 2 : 4;
		while (bars > 1 && bars * barSteps() > 64)
			bars /= 2;
		return bars * barSteps();
	}
	/// Scene `p` waits for a GEN to say how long it is.
	bool genLenOpen(int p) const {
		if (genSeedBack || p < 0 || p >= kPatterns || (!genAnew && (((lenHand >> p) & 1u) || !engine.patterns[p].empty())))
			return false;
		for (int t = 0; t < kTracks; t++) {
			const int n = engine.patterns[p].track[t].length;
			if (!genAnew && n != 16 && n != barSteps())
				return false;
		}
		return true;
	}
	int genLengthBase() const {
		if (genLenAsk > 0)
			return genLenAsk;
		int n = trackData(kickTrack()).length;
		if (n < 4)
			return barSteps();
		const int was = sceneMeter[clampInt(engine.current, 0, kPatterns - 1)];
		return barmap::relength(n, was < 0 ? 0 : was, gen.meter, kSteps);
	}
	bool genBellBars(int l) const {
		return gen.meter == core::meter::M68 && (gen.style == GS_AFRO || gen.style == GS_LATIN) && l == barmap::steps(core::meter::M68) && 2 * l <= kSteps;
	}
	/// (lot2012 mesure2) A bar of the rack's meter in steps (16 in 4/4).
	static int barSteps() { return core::meter::stepsPerBar(); }
	/// (lot2012 mesure2) The meter GEN wrote each scene in (core::meter::Id), -1 = not
	/// GEN's since the machine was made (read as 4/4). Not saved.
	int8_t sceneMeter[kPatterns] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	                                -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
	/// (lot2012 mesure2) Each tick: the rack's meter to GEN and to the engine; on a bar
	/// line of a meter that is not 4/4 from 0, a pattern out of phase starts on it.
	void meterTick(int64_t tick) {
		const core::meter::State m = core::meter::current();
		gen.meter = static_cast<uint8_t>(m.id);
		engine.barSteps = m.stepsPerBar();
		engine.barOrigin16 = m.origin / kTicksPerStep;
		if (m.id == core::meter::M44 && m.origin == 0)
			return;
		if (tick == m.origin)  // the meter changed on this bar line (its first step decided in the old one, on its bar too)
			engine.meterAnchor(tick / kTicksPerStep);
		else if (m.isBarLine(tick + kTicksPerStep / 2))
			engine.meterAnchor((tick + kTicksPerStep / 2) / kTicksPerStep);
	}
	static uint32_t nextSeed(uint32_t s) {
		s = s * 1664525u + 1013904223u;
		return s ? s : 1u;
	}
	/// Setting `g` of the page GEN (KEEP: the mask), 0..1 for the amounts.
	float genValue(int g) const {
		switch (g) {
			case GC_STYLE: return gen.style;
			case GC_DENSITY: return gen.density;
			case GC_SWING: return gen.swing;
			case GC_GHOSTS: return gen.ghosts;
			case GC_FILLS: return gen.fills;
			case GC_COMPLEX: return gen.complex;
			case GC_MUTATE: return gen.mutate;
			case GC_KEEP: return gen.keep;
			case GC_TARGET: return gen.target;
			default: return 0.f;
		}
	}
	/// The scene GEN wrote last: a turn of a GEN encoder re-shapes it with the
	/// same seed; -1 = none (a turn only sets).
	int genShaped = -1;
	/// Setting `g` to `v`, one entry of Undo a gesture. STYLE .. COMPLEX on the
	/// scene GEN wrote: written again at once, the same dice.
	void genSet(int g, float v, int gesture) {
		if (g < 0 || g >= GC_COUNT || !std::isfinite(v))
			return;
		keepGesture(gesture, kGenNames[g]);
		switch (g) {
			case GC_STYLE: gen.style = static_cast<uint8_t>(clampInt(std::lround(v), 0, kGenStyles - 1)); break;
			case GC_DENSITY: gen.density = clampF(v, 0.f, 1.f); break;
			case GC_SWING: gen.swing = clampF(v, 0.f, 1.f); break;
			case GC_GHOSTS: gen.ghosts = clampF(v, 0.f, 1.f); break;
			case GC_FILLS: gen.fills = clampF(v, 0.f, 1.f); break;
			case GC_COMPLEX: gen.complex = clampF(v, 0.f, 1.f); break;
			case GC_MUTATE: gen.mutate = clampF(v, 0.f, 1.f); break;
			case GC_KEEP: gen.keep = static_cast<uint8_t>(clampInt(std::lround(v), 0, 255)); break;
			case GC_TARGET: gen.target = static_cast<uint8_t>(clampInt(std::lround(v), 0, kGenTargets - 1)); break;
			default: break;
		}
		if (g == GC_TARGET) {
			guide.say("%.6s: Shift+New=%.14s", kGenTargetNames[gen.target],
			          gen.target == GT_NOTES ? "new pattern" : gen.target == GT_SOUND ? "new sounds" : "pattern+sounds");
			return;
		}
		if (g <= GC_COMPLEX && genShaped == engine.current)
			genReshape();
		else if (g == GC_STYLE)
			guide.say("GEN %.8s: Shift+New=pattern", kGenStyleNames[gen.style]);
	}
	int keptCount() const {
		int n = 0;
		for (int t = 0; t < kTracks; t++)
			n += gen.kept(t);
		return n;
	}
	/// The encoder KEEP: `n` tracks kept - the first ones not kept come in
	/// (turned up), the last ones kept go (down). The pads of row 8 toggle any.
	void keepCount(int n) {
		n = clampInt(n, 0, kTracks);
		keepGesture(G_GEN + GC_KEEP, "KEEP");
		for (int t = 0; t < kTracks && keptCount() < n; t++)
			gen.keep = static_cast<uint8_t>(gen.keep | (1u << t));
		for (int t = kTracks - 1; t >= 0 && keptCount() > n; t--)
			gen.keep = static_cast<uint8_t>(gen.keep & ~(1u << t));
		char m[12];
		keepText(gen.keep, m, sizeof(m));
		guide.say("KEEP %s", m);
	}
	/// Row 8 on the page GEN (and the panel's KEEP menu): track `t` kept or not.
	void genKeepToggle(int t) {
		if (t < 0 || t >= kTracks)
			return;
		keep("KEEP");
		gen.keep = static_cast<uint8_t>(gen.keep ^ (1u << t));
		char m[12];
		keepText(gen.keep, m, sizeof(m));
		guide.say("KEEP %s  (%s %s)", m, names[t], gen.kept(t) ? "kept" : "new");
	}
	/// "1......8": the tracks kept, a character each.
	static void keepText(uint8_t mask, char* out, size_t size) {
		char m[kTracks + 1];
		for (int t = 0; t < kTracks; t++)
			m[t] = (mask >> t) & 1u ? static_cast<char>('1' + t) : '.';
		m[kTracks] = 0;
		std::snprintf(out, size, "%s", m);
	}
	/// Shift + New: a new pattern on the tracks not kept (a new seed), one
	/// entry of Undo; on the next bar when the clock runs. `style` >= 0: in
	/// that style (the panel's menu).
	void genPress(int style = -1, int only = -1, bool rackSeed = false) {
		if (only < -1 || only >= kTracks || (only >= 0 && gen.kept(only))) {
			guide.say("Track kept: turn Keep off");
			return;
		}
		if (style >= 0 && style < kGenStyles)
			gen.style = static_cast<uint8_t>(style);
		if (gen.keep == 0xFF) {
			guide.say("GEN: all kept (SEQ 2/5, row 8)");
			return;
		}
		char what[32];
		std::snprintf(what, sizeof(what), "GEN %s", kGenStyleNames[gen.style]);
		// (2026-11-17, crash test) A GEN asked again while one waits for the
		// bar: the same entry of Undo (30 presses ate the 16 levels).
		if (!genWaiting)
			keep(what);
		// Only skip a repeated grid on the local sequence of presses. An explicit
		// rack seed also drives GEN into a scene and must yield the same draw.
		const int previousGrid = gridVarOf(gen);
		gen.seed = nextSeed(gen.seed);
		if (!rackSeed && !genSeedBack && genNotes(gen.target))
			for (int retry = 0; retry < 8 && gridVarOf(gen) == previousGrid; retry++)
				gen.seed = nextSeed(gen.seed);
		gen.pool = genSeedBack ? 5 : kGenPool;  // (lot 2512); (lot 25) a seed of before given back: the sounds it drew from
		if (only < 0)
			genFillEmpty();
		else {
			genTgt = genTgtAsk >= 0 ? genTgtAsk : gen.target;
			genFromEmpty = false;
		}
		genLenAsk = genLenOpen(engine.current) ? genNewLength() : 0;  // (lot 25)
		genPrepare(only);
		const bool bell = genNoteMask && genBellBars(genLengthBase());
		genLenAsk = 0;
		const char* where = genTgt == GT_SOUND ? "SOUND" : genTgt == GT_ALL ? "ALL" : "PATTERN";
		if (ctx.running && engine.lastTick >= 0) {
			genWaiting = true;
			guide.say(bell ? "GEN %.8s > %.8s 2 bars: bell" : "GEN %.8s > %.8s next bar", kGenStyleNames[gen.style], where);
		}
		else {
			genApply();
			guide.say(bell ? "GEN %.8s > %.8s 2 bars: bell" : "GEN %.8s > %.8s (Undo)", kGenStyleNames[gen.style], where);
		}
	}
	/// (lot 0812C, genrack) The rack's GEN into scene `p` that does not play
	/// (Session, the scene held): the tracks not kept of pattern p written at
	/// once, in style `style` (-1 its own; the style stays chosen, as Shift +
	/// New + a pad), the notes only (the sounds are the ones that play),
	/// never launched; one entry of Undo. False: p plays (the caller GENs
	/// what plays) or is not a pattern.
	Pattern rackNext;
	bool rackGenInto(int p, uint32_t seed, int style) {
		if (p < 0 || p >= kPatterns || p == engine.current)
			return false;
		if (style >= 0 && style < kGenStyles)
			gen.style = static_cast<uint8_t>(style);
		if (gen.keep == 0xFF) {
			guide.say("GEN: all kept (SEQ 2/5, row 8)");
			return true;
		}
		char what[32];
		std::snprintf(what, sizeof(what), "rack GEN %s", session::sceneTag(p));
		keep(what);
		if (seed)
			gen.seed = seed;
		gen.seed = nextSeed(gen.seed);
		int roles[kTracks];
		genRolesNow(roles);
		rackNext = engine.patterns[p];
		// (lot 25) the length of the scene it writes: several bars when it is empty, else its own
		// (it took the length of the scene that plays: 64 steps came back to 16)
		if (!genSeedBack)
			genLenAsk = genLenOpen(p) ? genNewLength() : std::max<int>(1, engine.patterns[p].track[kickTrack()].length);
		generate(rackNext, roles, gen, genLength());
		sceneGrid[p] = static_cast<int8_t>(gridVarOf(gen));  // (lot2012 foret2)
		sceneMeter[p] = static_cast<int8_t>(gen.meter);  // (lot2012 mesure2)
		genKickPunch(rackNext, roles, gen, genLength());  // (corr rythme, C5)
		genCycles(rackNext, roles, gen, genLength());
		genBreaks(rackNext);
		genOffsets(rackNext, static_cast<uint8_t>(~gen.keep));
		libertyKit(rackNext, roles, gen, genLength(), genLiberty, genHats());  // (lot 1212 styles) LIBERTE
		genLenAsk = 0;
		for (int t = 0; t < kTracks; t++)
			if (!gen.kept(t))
				engine.patterns[p].track[t] = rackNext.track[t];
		kickDirty = true;
		guide.say("GEN %.8s > %s (not played)", kGenStyleNames[gen.style], session::sceneTag(p));
		return true;
	}
	/// (ultime) What GEN writes, drawn now with gen.seed: the pattern of the
	/// tracks not kept (Target NOTES, ALL), their sounds (SOUND, ALL).
	/// (r2, J1) Before a GEN: an empty FORET takes Target ALL for this GEN and
	/// first the sound of the first factory kit of the style's family (its
	/// voices give the roles, its bus the echo / reverb / glue); the drawn
	/// sounds then go on the tracks with the pattern. Otherwise the page's
	/// Target. No Undo of its own (the GEN's keeps the empty machine).
	/// (2026-11-17) The loudness of what GEN drew (GenLevel.hpp); true: the GEN started from an empty FORET.
	foret::GenLevel genLevel;
	/// (r4, live) THE LEVEL OF A SCENE (core/SceneLevel.hpp): GEN, MUTATE and
	/// back to the anchor keep the scene where it was. Saved ("sceneTrim"),
	/// in Undo; a kit with its pattern, a scene cleared: 0 dB; copied: with it.
	core::SceneLevel sceneLevel;
	float sceneDbAt = 0.f, sceneGainAt = 1.f;
	core::Doze doze;  // (v10, perf) asleep when stopped and silent (process())
	/// (r4) Then FORET listens: the estimate is the first move; over the next
	/// two seconds the mix (before MASTER and the trim, K-weighted) is heard and
	/// the trim corrected so that the scene sounds as it did over the two
	/// seconds before the gesture (the estimate adds hits; long sounds cut by
	/// the next hit, chords, rolls make it wrong by several dB over an hour).
	/// A change of scene, of the mutes, of FILL or ENERGY meanwhile: no
	/// correction (the hand moved the level: it is the hand's). The trim glides
	/// there over half a second.
	struct LevelListen {
		int scene = -1;          // listening for this scene (-1: not)
		double pre = 0.0;        // the mix's mean before the gesture
		float trimFrom = 0.f;    // the trim before the gesture (dB)
		double sum = 0.0;
		int n = 0, len = 96000, skip = 4800;
		uint8_t mutes = 0, solo = 0;
		bool fill = false;
		float energy = 0.5f;
		float goal = 0.f;
		bool gliding = false;
		bool waits = false;      // (corrlis) read from a patch: until the clock runs
		uint64_t hash = 0;       // the pattern as it landed: a step of the hand meanwhile = no correction
		double knobs = 0.0;      // and the knobs (a level, a sound turned meanwhile: the hand's)
		int heard = 0, young = 0, moved = 0, edited = 0;  // what the ear did (tests)
	} lvl;
	double knobSum() const {
		double k = 0.0;
		for (int i = 0; i < kParams; i++)
			k += static_cast<double>(param[i]) * (1.0 + 1e-3 * i);
		return k;
	}
	/// A bar of FORET's time in samples (the last tick's length, at least 0.5 s, at most 8 s).
	float barSamples() const {
		float b = engine.samplesPerTick * core::meter::ticksPerBar();  // (lot2012 mesure2) the rack's bar (96 in 4/4)
		return b < 0.5f * engine.sampleRate ? 0.5f * engine.sampleRate : (b > 8.f * engine.sampleRate ? 8.f * engine.sampleRate : b);
	}
	/// What the scene that plays gave since it started, its last bar at most
	/// (the reference of the ear: never the scene before it).
	/// (v10) The EXACT mean of that bar: the mix in blocks of kLvlBlk samples,
	/// the last bar's blocks added at the gesture. Until v10 it was a running
	/// mean with a bar's memory (a recent beat weighs more than one a bar ago):
	/// read mid-bar, before a kick, it sat under the true mean of a bar that the
	/// ear compares it with after, always on the same side, and every MUTATE
	/// walked the trim down (v8: -3.7 dB in 64 MUTATE in HARDTEK, the 8 scenes
	/// at the floor after 10 min of gestures).
	static constexpr int kLvlBlk = 256, kLvlRing = 8192;  // 8192 blocks: 21 s at 96 kHz (levelSpan() <= 4 bars of 8 s at most: capped)
	double lvlRing[kLvlRing] = {};
	double lvlBlkSum = 0.0;
	int lvlRingAt = 0, lvlBlkN = 0, scBlocks = 0, scAt = -1;
	/// (v10) The span the ear compares: the whole pattern of scene `sc` (its
	/// longest track, 1 to 4 bars): a pattern of two bars heard on one bar
	/// against the other differed by its own phrase.
	float levelSpan(int sc) const {
		const int bs = barSteps();  // (lot2012 mesure2) bars of the rack's meter
		int len = bs;
		if (sc >= 0 && sc < kPatterns)
			for (int t = 0; t < kTracks; t++)
				len = std::max(len, static_cast<int>(engine.patterns[sc].track[t].length));
		int bars = (len + bs - 1) / bs;
		bars = bars < 1 ? 1 : (bars > 4 ? 4 : bars);
		float span = bars * barSamples();
		const float cap = static_cast<float>(kLvlRing) * kLvlBlk;
		return span > cap ? cap : span;
	}
	/// The exact mean of the last pattern of scene `sc` (-1: it came in less than half a bar ago).
	double levelPreMean(int sc) const {
		if (sc < 0 || sc >= kPatterns || scAt != sc)
			return -1.0;
		int want = static_cast<int>(std::lround(levelSpan(sc) / kLvlBlk));
		want = want < 1 ? 1 : (want > kLvlRing ? kLvlRing : want);
		int nb = scBlocks < want ? scBlocks : want;
		if (nb * kLvlBlk < static_cast<int>(0.5f * barSamples()))
			return -1.0;
		double sum = 0.0;
		for (int i = 1; i <= nb; i++)
			sum += lvlRing[(lvlRingAt - i + kLvlRing) & (kLvlRing - 1)];
		return sum / (static_cast<double>(nb) * kLvlBlk);
	}
	/// (v10) THE REFERENCE OF EACH SCENE: what it sounded like (its mix x its
	/// trim, a bar's exact mean) and the estimate of its pattern, taken at the
	/// first GEN / MUTATE after the hand last set it. Every GEN / MUTATE then
	/// aims back at it, the estimate first, the ear after: never at the bar
	/// before the gesture, so an error is no longer handed on to the next
	/// gesture (the trim no longer walks: v8 measured -0.05 dB a MUTATE, always
	/// down). Taken again when the hand moved the level (a knob, a mute, the
	/// solo, FILL, ENERGY), or the trim moved by another way (Undo, a patch, a
	/// scene cleared or copied, Delete + Master). Not saved: a patch reloaded
	/// takes it at its first gesture, as it plays.
	struct LevelRef {
		double pow = 0.0, energy = 0.0;
		float trim = 0.f, setDb = 0.f;
		uint64_t ctx = 0;
		bool on = false;
	};
	LevelRef lref[kPatterns];
	uint64_t levelContext() const {
		double k = knobSum();
		uint64_t h = 0;
		std::memcpy(&h, &k, sizeof(h));
		float e = param[P_ENERGY];
		uint32_t eb = 0;
		std::memcpy(&eb, &e, sizeof(eb));
		h ^= (static_cast<uint64_t>(eb) << 21) ^ (static_cast<uint64_t>(muteBits()) << 3) ^ (static_cast<uint64_t>(engine.solo) << 11)
		     ^ (engine.fillHand ? 0x9e3779b97f4a7c15ull : 0ull);
		return h;
	}
	/// (v10) A GEN / MUTATE / back to the anchor rewrote scene `sc` (the
	/// pattern's estimate `before` -> `after`): the trim aims back at the scene's
	/// reference (the estimate at once), then the ear listens to the next bar.
	void levelGesture(int sc, double before, double after) {
		if (sc < 0 || sc >= kPatterns)
			return;
		genLevel.mixStop();  // (v10) the scene's own trim from here
		if (lvl.gliding && lvl.scene == sc)
			sceneLevel.db[sc] = lvl.goal;  // a glide not finished lands first
		lvl.gliding = false;
		lvl.scene = -1;
		const float trimFrom = sceneLevel.db[sc];
		LevelRef& r = lref[sc];
		const uint64_t ctx = levelContext();
		const double pre = levelPreMean(sc);
		if (!r.on || r.ctx != ctx || std::fabs(trimFrom - r.setDb) > 0.05f) {
			r.on = before > 0.0 && pre > 1e-9 && std::isfinite(before);
			r.energy = before;
			r.trim = trimFrom;
			r.pow = pre * std::pow(10.0, trimFrom / 10.0);
			r.ctx = ctx;
		}
		if (r.on && after > 0.0 && std::isfinite(after)) {
			const float range = core::SceneLevel::kRangeDb, step = core::SceneLevel::kStepDb;
			float d = r.trim + sceneLevel.amount * static_cast<float>(10.0 * std::log10(r.energy / after));
			d = d < trimFrom - step ? trimFrom - step : (d > trimFrom + step ? trimFrom + step : d);
			d = d < -range ? -range : (d > range ? range : d);
			if (std::fabs(d - trimFrom) >= core::SceneLevel::kDeadDb)
				sceneLevel.db[sc] = d;
		}
		else
			sceneLevel.keep(sc, before, after);  // no reference yet (the scene came in just now): as before
		r.setDb = sceneLevel.db[sc];
		levelListen(sc, trimFrom, pre);
	}
	/// (v10) Delete + a finger on Master (MACHINE 1/4): the trim of the scene that plays back to 0 dB.
	void levelTrimZero() {
		const int sc = clampInt(engine.current, 0, kPatterns - 1);
		if (sceneLevel.db[sc] != 0.f || (lvl.scene == sc)) {
			keep("scene trim 0 dB");
			lvl.gliding = false;
			lvl.scene = -1;
			sceneLevel.db[sc] = 0.f;
		}
		lref[sc].on = false;
		guide.say("%s TRIM 0 dB (GEN / MUTATE level)", session::sceneTag(sc));
	}
	void levelListen(int sc, float trimFrom, double pre) {
		if (sc < 0 || sc >= kPatterns || !(pre > 1e-9)) {
			lvl.young++;
			return;  // the scene came in less than half a bar ago: the estimate alone
		}
		lvl.scene = sc;
		lvl.pre = pre;
		lvl.trimFrom = trimFrom;
		lvl.sum = 0.0;
		lvl.n = 0;
		// (v10) Three quarters of a bar after the landing, the whole pattern: the
		// echo and the reverb of the pattern before are still heard at first (a
		// sparse DUB after a dense one read 3 dB too loud, the trim stayed down:
		// 3.5 LU off, 1.1 so). A pattern turns: where it starts does not matter,
		// and one of a bar is heard before a gesture two bars later.
		lvl.skip = static_cast<int>(0.75f * barSamples());
		lvl.len = static_cast<int>(levelSpan(sc));  // (v10) the whole pattern
		lvl.mutes = muteBits();
		lvl.solo = engine.solo;
		lvl.fill = engine.fillHand;
		lvl.energy = param[P_ENERGY];
		lvl.gliding = false;
		lvl.waits = false;
		lvl.hash = patternHash(engine.patterns[sc]);
		lvl.knobs = knobSum();
	}
	/// (corrlis) The levels still sought when the patch is saved (what GEN drew, the trim of the
	/// scene it wrote) go on once it is read (after load() and the params).
	template <typename A>
	void levelKeep(A& a) {
		genLevel.keep(a);
		LevelListen& v = lvl;
		a(v.scene), a(v.pre), a(v.trimFrom), a(v.mutes), a(v.solo), a(v.fill), a(v.energy), a(v.goal), a(v.gliding);
		LevelRef none;
		LevelRef& r = v.scene >= 0 && v.scene < kPatterns ? lref[v.scene] : none;
		a(r.pow), a(r.energy), a(r.trim), a(r.on);
	}
	std::string levelSave() {
		core::KeepOut o;
		if (genLevel.busy() || (lvl.scene >= 0 && (lvl.gliding || (knobSum() == lvl.knobs && patternHash(engine.patterns[lvl.scene]) == lvl.hash))))
			levelKeep(o);
		return o.text;
	}
	void levelLoad(const char* text) {
		core::KeepIn in(text);
		levelKeep(in);
		if (!in.whole() || !genLevel.kept(param))
			genLevel.cancel();
		if (!in.whole() || lvl.scene < 0 || lvl.scene >= kPatterns || lvl.scene != engine.current) {
			lvl.scene = -1;
			lvl.gliding = false;
			return;
		}
		// The ear starts its pattern again: what plays starts again too.
		const bool gliding = lvl.gliding;
		const uint8_t mutes = lvl.mutes, solo = lvl.solo;
		const bool fill = lvl.fill;
		const float energy = lvl.energy;
		LevelRef& r = lref[lvl.scene];
		r.setDb = sceneLevel.db[lvl.scene];
		r.ctx = levelContext();
		if (gliding)
			return;
		levelListen(lvl.scene, lvl.trimFrom, lvl.pre);
		lvl.mutes = mutes;
		lvl.solo = solo;
		lvl.fill = fill;
		lvl.energy = energy;
		lvl.waits = true;
	}
	/// Every sample (process()).
	void levelHear() {
		if (engine.current != scAt) {
			scAt = engine.current;
			scBlocks = 0;
			lvlBlkN = 0;
			lvlBlkSum = 0.0;
		}
		lvlBlkSum += engine.mixNow;  // (v10) the bar's blocks (levelPreMean())
		if (++lvlBlkN >= kLvlBlk) {
			lvlRing[lvlRingAt] = lvlBlkSum;
			lvlRingAt = (lvlRingAt + 1) & (kLvlRing - 1);
			if (scBlocks < kLvlRing)
				scBlocks++;
			lvlBlkSum = 0.0;
			lvlBlkN = 0;
		}
		if (lvl.gliding) {
			float& d = sceneLevel.db[lvl.scene];
			float k = 1.f / (0.5f * engine.sampleRate);
			d += (lvl.goal - d) * k * 4.f;
			if (std::fabs(lvl.goal - d) < 0.01f) {
				d = lvl.goal;
				lvl.gliding = false;
				lvl.scene = -1;
			}
			return;
		}
		if (lvl.scene < 0)
			return;
		if (lvl.waits) {
			if (!ctx.running)
				return;
			lvl.waits = false;
		}
		if (engine.current != lvl.scene || muteBits() != lvl.mutes || engine.solo != lvl.solo || engine.fillHand != lvl.fill ||
		    param[P_ENERGY] != lvl.energy || !ctx.running) {
			lvl.scene = -1;  // the hand moved it: no correction
			lvl.moved++;
			return;
		}
		if (++lvl.n <= lvl.skip)
			return;
		lvl.sum += engine.mixNow;
		if (lvl.n < lvl.skip + lvl.len)
			return;
		double post = lvl.sum / lvl.len;
		if (post < 1e-9 || patternHash(engine.patterns[lvl.scene]) != lvl.hash || knobSum() != lvl.knobs) {
			lvl.edited++;
			lvl.scene = -1;
			return;
		}
		// (v10) Against the scene's reference (levelGesture()), not the bar before
		// the gesture: the error of one pattern heard (a dB or two with the
		// phrase: ghosts, fills) is no longer handed on, so it cannot add up.
		// (Until v10 the scene walked: -3.7 dB in 64 MUTATE.)
		const LevelRef& r = lref[lvl.scene];
		float ear = r.on && r.pow > 0.0 ? static_cast<float>(10.0 * std::log10(r.pow / post))
		                                : lvl.trimFrom + static_cast<float>(10.0 * std::log10(lvl.pre / post));
		// All the way to what the ear says: the whole pattern, without the echo
		// of the one before (levelListen()). Without a reference, half way.
		float d = r.on && r.pow > 0.0 ? ear : lvl.trimFrom + 0.5f * (ear - lvl.trimFrom);
		d = d < -core::SceneLevel::kRangeDb ? -core::SceneLevel::kRangeDb : (d > core::SceneLevel::kRangeDb ? core::SceneLevel::kRangeDb : d);
		lref[lvl.scene].setDb = d;
		lvl.goal = d;
		lvl.gliding = true;
		lvl.heard++;
	}
	/// The energy of pattern `p` as FORET plays it now: each track's steps
	/// (velocity squared, probability, ratchets, a condition half), a bar of
	/// them, times what a hit of that track gives (Engine::perHit; a track not
	/// heard yet: the mean of those heard). -1: nothing heard yet.
	double patternEnergy(const Pattern& p) const {
		double sum = 0.0;
		int known = 0;
		for (int t = 0; t < kTracks; t++)
			if (engine.perHit(t) >= 0.0) {
				sum += engine.perHit(t);
				known++;
			}
		if (known == 0 || sum <= 0.0)
			return -1.0;
		double mean = sum / known, e = 0.0;
		for (int t = 0; t < kTracks; t++) {
			if (isNone(voiceInstrument(static_cast<int>(std::lround(param[trackParam(t, TP_VOICE)])))))
				continue;
			const Track& tr = p.track[t];
			int len = tr.length < 1 ? 1 : tr.length;
			double h = 0.0;
			for (int i = 0; i < len && i < kSteps; i++) {
				const Step& st = tr.steps[i];
				if (!st.on)
					continue;
				double v = st.vel / 127.0;
				double r = st.ratchet <= 1 ? 1.0 : 1.0 + 0.5 * (st.ratchet - 1);
				h += v * v * r * (st.prob / 100.0) * (st.cond == COND_NONE ? 1.0 : 0.5);
			}
			double w = engine.perHit(t);
			e += (w >= 0.0 ? w : mean) * h * 16.0 / len;
		}
		return e;
	}
	bool ranLast = false;  // (fix2) the clock ran at the last sample (onTransportReset: Stop again?)
	int stopAgain = 0;     // (fix2) samples before Stop again is judged
	/// (lot 0812F finitions) Core's PANIC: what Stop again empties (the voices'
	/// tails, the echo, the reverb, the inserts), at once.
	void panic() { engine.flushAll(); }
	bool genFromEmpty = false;
	int genTgtAsk = -1;  // (lot 0812F, scenes) the target of the rack for this GEN (-1: GEN's TARGET)
	int genEmptyKit = -1;  // (relecture) the kit the first GEN of an empty FORET loaded
	void genFillEmpty() {
		genTgt = genTgtAsk >= 0 && genTgtAsk < kGenTargets ? static_cast<uint8_t>(genTgtAsk) : gen.target;
		if (gen.keep) {
			genFromEmpty = false;
			return;
		}
		// (relecture) Asked again before the bar: the machine is still the empty one, with the kit of that first GEN alone.
		const bool again = genWaiting && genFromEmpty && genEmptyKit >= 0 && kit == genEmptyKit;
		genFromEmpty = false;
		if (!machineEmpty() && !genAnew && !again)
			return;
		genTgt = GT_ALL;
		genFromEmpty = true;
		loadKit(styleFirstKit(gen.style < kGenStyles ? gen.style : 0), false, false);  // (v2 styles rythme) the style's own kit (the family's first before: the same kit for the styles of before)
		genEmptyKit = kit;
	}
	/// (souris) An example of the help: what the first GEN of an empty FORET does (the kit of the
	/// style, its sounds and its pattern), at once, whatever was in the machine.
	bool genAnew = false;
	void genExample(int style) {
		genAnew = true;
		genPress(style);
		genAnew = false;
		if (genWaiting)
			genApply();
	}
	void genPrepare(int only = -1) {
		const uint8_t keepBefore = gen.keep;
		uint8_t sounds = 0;
		genNoteMask = 0;
		for (int t = 0; t < kTracks; t++) {
			if (gen.kept(t) || (only >= 0 && only != t))
				continue;
			const int target = genFromEmpty || genTgtAsk >= 0 || !gen.lane[t].target ? genTgt : gen.lane[t].target - 1;
			if (genNotes(target)) genNoteMask |= 1u << t;
			if (genSound(target)) sounds |= 1u << t;
		}
		genTgt = genNoteMask ? (sounds ? GT_ALL : GT_NOTES) : GT_SOUND;
		genScene = engine.current;
		genNext = engine.patterns[genScene];
		int roles[kTracks];
		genRolesNow(roles);
		if (genNoteMask) {
			gen.keep = static_cast<uint8_t>(~genNoteMask);
			generate(genNext, roles, gen, genLength());
			genKickPunch(genNext, roles, gen, genLength());  // (corr rythme, C5)
			genCycles(genNext, roles, gen, genLength());  // (v10) odd cycles, speeds, the roll of the phrase
			genBreaks(genNext);  // (sons2, breaks)
			libertyKit(genNext, roles, gen, genLength(), genLiberty, sounds ? 0 : genHats());  // (lot 1212 styles) LIBERTE
			gen.keep = keepBefore;
		}
		genSndMask = 0;
		if (!sounds)
			return;
		const SoundLibrary& L = soundLibrary();
		bool jazzSnare = false, jazzRide = false;  // (lot1512 son, 9) the first of each
		for (int t = 0; t < kTracks; t++) {
			if (!(sounds & (1u << t)))
				continue;
			int i = genSoundPick(L, gen.style, roles[t], gen.seed, t, genSoundFamily(), gen.pool);  // (v9) the chosen kit's family
			bool& jazzDone = roles[t] == GR_SNARE ? jazzSnare : jazzRide;
			if (!jazzDone) {
				const int j = jazzKitPick(L, gen.style, roles[t], genSoundFamily());  // (lot1512 son, 9) the brush, the ride
				if (j >= 0) {
					i = j;
					jazzDone = true;
				}
			}
			if (i < 0)
				continue;
			itemSound(L.item[i], genSnd[t]);
			genDrawVoice(genSnd[t], gen.seed, t);  // (r2) the voice's own controls drawn (was: a light MUTATE)
			genSnd[t].ins = engine.trackIns[t].s;  // the track keeps its insert
			// (v2 styles rythme) The hard and psy styles: the TYPE of DRIVE of the
			// kit the sound came from, else the style's (genStyleDrive), and a
			// DRIVE at least genStyleDriveMin on the kick and the low drum.
			int dt = genStyleDrive(gen.style, roles[t], gen.seed, t);
			if (dt >= 0) {
				genSnd[t].ins.drive = static_cast<uint8_t>(L.item[i].drive ? L.item[i].drive : dt);
				float& dr = genSnd[t].s[soundFx(TF_DRIVE)];
				dr = std::max(dr, genStyleDriveMin(gen.style, roles[t]));
			}
			genLayers(genSnd[t].ins.lay, gen.style, roles[t], gen.seed, t);  // (v3 couches)
			genFold(genSnd[t].ins.dirt, roles[t], gen.seed, t);  // (29/12)
			genSpColour(genSnd[t].ins, gen.style, gen.seed, t);  // (lot 0312, percus) the SP-1200 of the samplers' styles
			if (roles[t] == GR_KICK && psyKickStyle(gen.style)) {  // (corr rythme, C1, T14) short, with its click
				genPsyKickAmp(genSnd[t].s, gen.style, gen.seed, t);
				// the click: the bank's NOISE (44 % of it at 2-8 kHz; its CLICK has 0.7 %),
				// cut short (S.DECAY 0.12: 60 dB in 39 ms, -20 dB at 13 ms), near the
				// top of S.LEVEL: 0.2-0.3 % of the hit's power at 2-8 kHz (his bank's
				// psy kicks 0.2-0.9 %; at S.LEVEL 0.25 it was 0.02 %)
				genSnd[t].ins.lay[LY_SPICK] = 5.f;
				genSnd[t].ins.lay[LY_SDECAY] = 0.12f;
				genSnd[t].ins.lay[LY_SLEVEL] = 0.9f + 0.1f * genDice(gen.seed, t, 52, 983);
			}
			genSnd[t].scale = scaleOn(t);  // and its SCALE
			if (roles[t] == GR_KICK && genMuffledKick(gen.style)) {  // (corr rythme, C15) DUBTECH: felt on the kick
				genSnd[t].s[soundFx(TF_FTYPE)] = static_cast<float>(FK_LP);
				genSnd[t].s[soundFx(TF_CUTOFF)] = 0.5f;  // 20 Hz x 2^(10 x 0.5) = 640 Hz
				genSnd[t].s[soundFx(TF_RESO)] = 0.f;
			}
			genTrackFilter(genSnd[t].s, roles[t], kGenStyleNames[gen.style < kGenStyles ? gen.style : 0], gen.seed, t);  // (corrfiltres, M1)
			if (roles[t] == GR_KICK)  // (corrfiltres, S6)
				genSnd[t].s[TP_DECAY] = std::max(genSnd[t].s[TP_DECAY], genKickDecayMin(gen.style, static_cast<int>(std::lround(genSnd[t].s[TP_VOICE])), gen.pool));
			genKickTune[t] = -1.f;  // (corr2 rythme, R5)
			if (roles[t] == GR_KICK && genTunesKick(gen.style)) {  // (corr rythme, C2, T15) in Core's key
				const float d = genKickDegree(genSnd[t]);
				if (d >= 0.f) {
					genSnd[t].scale = true;
					genSnd[t].s[TP_TUNE] = d;
					genKickTune[t] = d;  // (corr2 rythme, R5) found again at each key
				}
			}
			genSndMask = static_cast<uint8_t>(genSndMask | (1u << t));
		}
		if (genNoteMask)
			resolveHats(genNext, roles, static_cast<uint8_t>(~genNoteMask), genHats(genSndMask), hasLiberty(gen, genLiberty));
	}
	/// (corr2 rythme, R5, E18) The kick GEN put in Core's key (its TUNE as GEN wrote
	/// it, -1 = none): at each key it is found again (genKickDegree: the tonic, else
	/// the fifth, between 43 and 62 Hz), not left on its degree (PSY 37 Hz in C,
	/// FOREST 29 Hz in A#, GOA 67-79 Hz: 6-7 keys of 12 in its range before). The hand
	/// turned its TUNE (or another sound came): it is the player's, left alone.
	/// Saved ("KKEY"); absent, a patch of before: none (as before).
	float kickKeyed[kTracks] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};
	float genKickTune[kTracks] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};
	struct KickView {
		float s[kSoundParams];
	};
	void kickRefit() {
		for (int t = 0; t < kTracks; t++) {
			if (kickKeyed[t] < 0.f)
				continue;
			float& v = param[soundParam(t, TP_TUNE)];
			if (!scaleOn(t) || std::fabs(v - kickKeyed[t]) > 1e-6f) {
				kickKeyed[t] = -1.f;
				continue;
			}
			KickView k;
			for (int i = 0; i < kSoundParams; i++)
				k.s[i] = param[soundParam(t, i)];
			const float d = genKickDegree(k);
			if (d >= 0.f)
				v = kickKeyed[t] = d;
		}
	}
	/// (corr rythme, C2) The degree value (SCALE on) that puts kick sound `snd` on
	/// the tonic of Core's key, between 43 and 62 Hz (the notes of his bank's psy
	/// kicks: 47-61 Hz); no tonic there: the fifth there; neither: the one of
	/// the two nearest 52 Hz. -1: a voice with no pitch (left as drawn).
	template <class Sound>
	float genKickDegree(const Sound& snd) const {
		const int voice = static_cast<int>(std::lround(snd.s[TP_VOICE]));
		const scale::Pitch p = scale::pitchOfVoice(voice);
		if (!p.pitched())
			return -1.f;
		const acoustic::Key& k = engine.key;
		const float c2 = snd.s[TP_C2];
		const scale::Range r = scale::rangeOf(p, k, c2);
		if (!r.any)
			return -1.f;
		const int root = ((k.root % 12) + 12) % 12;
		int best = -1000, bestRank = 99;
		float bestFar = 1e9f;
		for (int d = r.lo; d <= r.hi; d++) {
			const int m = scale::degreeNote(k, r.root, d);
			const int pc = ((m - root) % 12 + 12) % 12;
			const float hz = scale::hzOf(static_cast<float>(m));
			const bool in = hz >= 43.f && hz < 62.f;
			// (corr2 rythme, R5) neither the tonic nor the fifth in the range the voice
			// reaches (PSY's kick in E: 41 Hz): the fourth there, then another degree
			// there, before a tonic / fifth out of it
			if (pc != 0 && pc != 7 && !in)
				continue;
			const int rank = in ? (pc == 0 ? 0 : pc == 7 ? 1 : pc == 5 ? 2 : 3) : 4;
			const float far = std::fabs(std::log2(hz / 52.f));
			if (rank < bestRank || (rank == bestRank && far < bestFar)) {
				best = d;
				bestRank = rank;
				bestFar = far;
			}
		}
		return best > -1000 ? scale::degreeValue(best) : -1.f;
	}
	/// (corr rythme, C3) THE SECOND LOOK of a GEN from an empty FORET (CANOPEE's
	/// crestWatch): its mix matched to the style's target ended held by its crests (or at
	/// +12 dB) more than kCrestShortLu under it was drawn again, pattern and sounds.
	/// (lot2012 foret2) Never again (a GEN's sound changing by itself after it): the match
	/// takes the crests into the bus's knee (GenLevel::kCeilingEmpty), and a mix still held
	/// under its level stays; the screen says by how much.
	static constexpr float kCrestSayLu = 1.5f;
	bool crestArm = false;
	void crestWatch() {
		crestArm = false;
		const levelmatch::Matcher& m = genLevel.mix;
		if (m.blocks < levelmatch::Matcher::kBlocksDone || !(m.peakIn > 1e-6f) || genWaiting)
			return;
		const bool held = (m.ceiling > 0.f && m.want * m.peakIn >= 0.98f * m.ceiling) || m.want >= 0.99f * foret::GenLevel::kTrimMax;
		const float reach = m.measured() + 20.f * std::log10(m.want > 1e-6f ? m.want : 1e-6f);
		const float shortBy = m.target - reach;
		if (held && shortBy > kCrestSayLu)
			guide.say("GEN: -%d LU (crests)", static_cast<int>(shortBy + 0.5f));
	}
	/// (29/12) GEN SOUND draws the fold too: a new sound starts without one (the drive keeps its place),
	/// then, one percussion in seven, a light one of any type, more on the harder hits. Never the kick.
	static void genFold(float* d, int role, uint32_t seed, int t) {
		for (int i = 0; i < DI_COUNT; i++)
			if (i != DI_DPLACE)
				d[i] = core::InsertState::dirtDefault(i);
		const bool perc = role == GR_PERC || role == GR_TONE;
		if (role == GR_KICK || genDice(seed, t, 60, 977) >= (perc ? 0.15f : 0.05f))
			return;
		d[DI_FOLD] = 0.15f + 0.25f * genDice(seed, t, 61, 977);
		d[DI_VEL] = 0.3f * genDice(seed, t, 62, 977);
		d[DI_TYPE] = static_cast<float>(clampInt(static_cast<int>(genDice(seed, t, 63, 977) * static_cast<float>(core::drive::FO_COUNT)), 0, core::drive::FO_COUNT - 1));
		if (genDice(seed, t, 64, 977) < 0.4f)
			d[DI_SYM] = 0.6f * genDice(seed, t, 65, 977) - 0.3f;
	}
	/// (v3 couches) GEN SOUND draws the layers too: a new sound starts with its
	/// layers at rest, then, by the dice and the style, the click of a psy or
	/// hard kick (the bank's CLICK, CRUSH, TAIL, THUMP), a skin under a dub kick,
	/// a metal body on a tekno snare, a bell or wood on the percussion of the
	/// chill and the world styles.
	static void genLayers(float* lay, int style, int role, uint32_t seed, int t) {
		for (int i = 0; i < LY_COUNT; i++)
			lay[i] = core::InsertState::layerDefault(i);
		float d = genDice(seed, t, 40, 977), e = genDice(seed, t, 41, 977);
		int bank = factoryLayers().size();
		auto sample = [&](int pick, float level) {
			if (pick <= bank) {
				lay[LY_SPICK] = static_cast<float>(pick);
				lay[LY_SLEVEL] = level;
			}
		};
		auto body = [&](int b, float tune, float decay, float level) {
			lay[LY_MBODY] = static_cast<float>(b);
			lay[LY_MTUNE] = tune;
			lay[LY_MDECAY] = decay;
			lay[LY_MBRIGHT] = 0.4f + 0.3f * e;
			lay[LY_MLEVEL] = level;
		};
		const bool kick = role == GR_KICK, snare = role == GR_SNARE, perc = role == GR_PERC || role == GR_TONE;
		switch (style) {
			case GS_TEKNO:
			case GS_HARDTEK:
			case GS_TRIBE:  // (v4 balayage)
				if (kick && d < 0.5f)
					d < 0.25f ? sample(1, 0.45f) : sample(12, 0.35f);  // CLICK, TAIL
				else if (snare && d < 0.35f)
					body(MB_METAL, 0.6f, 0.35f, 0.25f);
				break;
			case GS_HARDTECH:
			case GS_HARDCORE:
			case GS_MENTAL:    // (lot 0812D mental)
			case GS_ACIDCORE:
				if (kick && d < 0.6f)
					d < 0.3f ? sample(15, 0.4f) : sample(1, 0.5f);  // CRUSH, CLICK
				else if (snare && d < 0.4f)
					sample(5, 0.4f);  // NOISE
				break;
			case GS_TECHNO:
				if (kick && d < 0.3f)
					sample(4, 0.3f);  // THUMP
				break;
			case GS_PSY:
			case GS_GOA:
			case GS_FULLON:
			case GS_DARKPSY:
			case GS_HITECH:
				if (kick && d < 0.4f)
					sample(1, 0.3f);  // the click of a psy kick
				else if (perc && style == GS_DARKPSY && d < 0.3f)
					body(MB_METAL, 0.55f + 0.2f * e, 0.3f, 0.25f);
				break;
			case GS_FOREST:  // (v4 balayage) the click of the kick, wood and glass on the clicks
				if (kick && d < 0.4f)
					sample(1, 0.3f);
				else if (perc && d < 0.45f)
					body(e < 0.6f ? MB_WOOD : MB_GLASS, 0.5f + 0.3f * e, 0.25f, 0.3f);
				break;
			case GS_INDUS:  // (v4 balayage) metal and plates on the clanks, a metal on the snare
				if (kick && d < 0.5f)
					sample(15, 0.35f);  // CRUSH
				else if (perc && d < 0.6f)
					body(e < 0.5f ? MB_METAL : MB_PLATE, 0.35f + 0.4f * e, 0.35f, 0.35f);
				else if (snare && d < 0.4f)
					body(MB_METAL, 0.5f, 0.3f, 0.25f);
				break;
			case GS_DUB:
			case GS_AMBIENT:
			case GS_DOWNTEMPO:
			case GS_PSYCHILL:
			case GS_ORIENT:
				if (kick && d < 0.3f)
					body(MB_SKIN, 0.15f, 0.55f, 0.3f);
				else if (perc && d < 0.35f)
					body(e < 0.5f ? MB_BELL : MB_GLASS, 0.55f + 0.15f * e, 0.6f, 0.3f);
				break;
			case GS_AFRO:
			case GS_LATIN:
				if (perc && d < 0.3f)
					body(MB_WOOD, 0.45f + 0.2f * e, 0.3f, 0.3f);
				break;
			default: break;
		}
	}
	/// (r2, P1) A real GEN of the sound: from the library sound that suits the
	/// style and the role (genSoundPick), every control the voice has (TUNE,
	/// DECAY, CTRL 1, CTRL 2 and the further ones of its page 2: the X controls
	/// its library labels) drawn around its value with the dice of the GEN: TUNE
	/// a little (6 % of its travel: the kit stays in tune), DECAY a fifth, the
	/// others a quarter. LEVEL follows DECAY back (a longer sound a little lower,
	/// a shorter one a little higher), so that the kit keeps its balance.
	template <class Sound>  // TrackSound (declared further down the class)
	void genDrawVoice(Sound& snd, uint32_t seed, int t) const {
		const lib::InstrumentInfo& info = infoOf(voiceInstrument(static_cast<int>(std::lround(snd.s[TP_VOICE]))));
		float decayWas = snd.s[TP_DECAY];
		for (int c = 0; c < lib::kControls; c++) {
			int p = controlParam(c);
			if (!info.label[c][0] || p < 0 || p >= TP_COUNT)
				continue;
			float amount = p == TP_TUNE ? 0.06f : p == TP_DECAY ? 0.2f : 0.25f;
			float d = genDice(seed, t, 20 + c, 811) - 0.5f;
			snd.s[p] = clampF(snd.s[p] + 2.f * d * amount, 0.f, 1.f);
		}
		snd.s[TP_LEVEL] = clampF(snd.s[TP_LEVEL] * clampF(1.f - 0.6f * (snd.s[TP_DECAY] - decayWas), 0.75f, 1.25f), 0.f, 1.f);
	}
	/// The GEN waiting goes in (the bar, or the clock stopped).
	void genApply() {
		genWaiting = false;
		Pattern& p = engine.patterns[clampInt(genScene, 0, kPatterns - 1)];
		genSndMask &= ~gen.keep;
		genNoteMask &= ~gen.keep;
		const bool soundsLeft = genSndMask != 0 && genScene != engine.current;
		if (soundsLeft)  // (relecture) another scene came first: the sounds that play are its own
			genSndMask = 0;
		// (v10) GEN ALL: the sounds change with the pattern, the estimate of the
		// old sounds says nothing: GenLevel hears the mix and brings it back.
		const bool mixHeard = genSndMask != 0 && genLevel.mixReady();
		genLevel.patternBefore = genSndMask ? patternHash(p) : 0;
		double before = genNotes(genTgt) && !genFromEmpty && !mixHeard ? patternEnergy(p) : -1.0;
		for (int t = 0; t < kTracks; t++)
			if (genNoteMask & (1u << t))
				p.track[t] = genNext.track[t];
		if (genNotes(genTgt))  // (lot2012 foret2) the grid it was drawn on, for MUTATE
		{
			sceneGrid[clampInt(genScene, 0, kPatterns - 1)] = static_cast<int8_t>(gridVarOf(gen));
			sceneMeter[clampInt(genScene, 0, kPatterns - 1)] = static_cast<int8_t>(gen.meter);  // (lot2012 mesure2)
		}
		if (before > 0.0) {  // (r4) the scene keeps its level: the estimate, then the ear
			const int gs = clampInt(genScene, 0, kPatterns - 1);
			levelGesture(gs, before, patternEnergy(p));  // (v10) aims at the scene's reference
		}
		for (int t = 0; t < kTracks; t++)  // (ultime) GEN SOUND: the sounds drawn
			if ((genSndMask >> t) & 1u) {
				putTrackSound(t, genSnd[t], true);
				kickKeyed[t] = genKickTune[t];  // (corr2 rythme, R5)
			}
		genOffsets(p, genNoteMask);
		if (genSndMask)
			sndVaried &= ~genSndMask;  // Only drawn sounds receive a new anchor.
		// (2026-11-17, crash test) What was drawn matched to the loudness of
		// before (GEN SOUND came up to +8 LU over the kit; from an empty FORET
		// -22.5 .. -9.8 LUFS): the LEVELs glide there over its first 2 s of sound.
		if (genSndMask) {
			genLevel.barLen = barSamples();  // (v10) the span it matches over: two bars
			genLevel.patternAfter = patternHash(p);
			genLevel.emptyOffsetDb = gen.pool >= 6 ? 0.f : genStyleLevelDb(gen.style);  // (corr rythme, C3) (lot 25) AMBIENT, freed of its kick below, gets there by itself
			int kick = -1;  // (lot 25) none in CLASSIC and AMBIENT, where it is one colour of eight (held to it, CLASSIC stayed 5 to 12 dB short)
			for (int t = gen.style == GS_CLASSIC || gen.style == GS_AMBIENT ? -1 : kTracks - 1; t >= 0; t--)
				if (voiceSoundFamily(static_cast<int>(std::lround(param[trackParam(t, TP_VOICE)]))) == SF_KICK)
					kick = t;
			genLevel.start(genSndMask, param, genFromEmpty, gen.pool >= 6 && genNoteMask == 0xff, kick);
			// (corr rythme, C3) a second look once it is matched; (corr2 rythme, R4, U21)
			// no more: what GEN gave never changes after (2-3 LU between GENs kept).
			// (lot2012 foret2) a look that only tells: what stayed short of its level.
			crestArm = genFromEmpty && genLevel.mixOn;
		}
		genFromEmpty = false;
		genSndMask = 0;
		// Do not let a later global turn overwrite the untouched tracks of a partial GEN.
		genShaped = genNoteMask && (genNoteMask | gen.keep) == 0xff ? genScene : -1;
		if (soundsLeft)
			guide.say("GEN > scene %s: pattern only, you left it", session::sceneTag(genScene));
		kickDirty = true;
		held = 0;
		firstHeld = -1;
	}
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	/// (lot2012 foret2) AUTO FILL (AutoFill.hpp): PAS 1/4, Shift + encoder 7. 0 OFF, else
	/// kAutoFillSteps. The machine's: patch ("AFILL", absent = OFF), Undo, scenes of Core.
	int autoFill = 0;
	int autoFillAcc = 0;  // the detents of the turn (a step each kAutoFillDetents)
	static constexpr int kAutoFillDetents = 3;
	void setAutoFill(int v) {
		v = clampInt(v, 0, kAutoFills - 1);
		if (v == autoFill)
			return;
		keepGesture(G_PAGE + DP_PAS * push::kEncoders + 6, "AUTO FILL");
		autoFill = v;
		if (!kAutoFillEvery[v])
			engine.fillPlan.bar = -1;
		const int n = kAutoFillEvery[v];
		if (n)
			guide.say("AUTO FILL: every %d bars, %s", n, autoFillLong(v) ? "the last bar" : "the last beat");
		else
			guide.say("AUTO FILL: off");
	}
	/// (lot2012 restes3) A scene or a kit of the bank brings its AUTO FILL (no Undo entry, no message).
	void autoFillTo(int v) {
		autoFill = clampInt(v, 0, kAutoFills - 1);
		if (!kAutoFillEvery[autoFill])
			engine.fillPlan.bar = -1;
	}
	void autoFillTurn(int delta) {
		autoFillAcc += delta;
		if (std::abs(autoFillAcc) < kAutoFillDetents)
			return;
		const int step = autoFillAcc > 0 ? 1 : -1;
		autoFillAcc = 0;
		setAutoFill(autoFill + step);
	}
	/// Twice a bar: the fill of the bar ahead (the one starting, the next one) drawn when
	/// it is the last of its N; the plan of a fill that plays stays to its end.
	void autoFillTick(int64_t tick) {
		const int every = kAutoFillEvery[clampInt(autoFill, 0, kAutoFills - 1)];
		if (!every) {
			engine.fillPlan.bar = -1;
			return;
		}
		// (lot2012 mesure2) twice a bar of the rack's meter (4/4 from 0: tick % 48)
		const int bs = barSteps();
		if (core::meter::tickInBar(tick) % (bs * kTicksPerStep / 2) != 0)
			return;
		const int64_t pos = tick / kTicksPerStep - engine.origin16;
		if (pos < 0)
			return;
		const int64_t bar = (pos + bs / 2) / bs;
		if (bar % every == every - 1) {  // drawn again each time: the same seed, the same fill
			int roles[kTracks];
			genRolesNow(roles);
			autoFillPlan(engine.fillPlan, roles, gen.style, gen.seed, bar, autoFillLong(autoFill), core::meter::id());
		}
		else if (engine.fillPlan.bar != pos / bs)
			engine.fillPlan.bar = -1;
	}
	/// (lot2012 foret2) The grid of its style (gridVarOf) GEN drew each scene's pattern on, for
	/// MUTATE and the breaks; -1 = not drawn by GEN since the machine was made (a kit, a
	/// patch): kGrid's, as before. Not saved.
	int8_t sceneGrid[kPatterns] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	                               -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
	/// A GEN encoder turned on the scene GEN wrote: written again, the same seed.
	void genReshape() {
		int roles[kTracks];
		genRolesNow(roles);
		generate(engine.patterns[engine.current], roles, gen, genLength());
		genKickPunch(engine.patterns[engine.current], roles, gen, genLength());  // (an2212) as GEN: the same seed gave another LOW track
		sceneGrid[clampInt(engine.current, 0, kPatterns - 1)] = static_cast<int8_t>(gridVarOf(gen));  // (lot2012 foret2)
		sceneMeter[clampInt(engine.current, 0, kPatterns - 1)] = static_cast<int8_t>(gen.meter);  // (lot2012 mesure2)
		genCycles(engine.patterns[engine.current], roles, gen, genLength());  // (v10)
		genBreaks(engine.patterns[engine.current]);
		genOffsets(engine.patterns[engine.current], static_cast<uint8_t>(~gen.keep));  // (sons2, breaks)
		libertyKit(engine.patterns[engine.current], roles, gen, genLength(), genLiberty, genHats());  // (lot 1212 styles) LIBERTE
		genWaiting = false;
		kickDirty = true;
		held = 0;
		firstHeld = -1;
	}
	/// New: MUTATE the tracks not kept, as strong as MUTATE (PAS 3/3), then
	/// the next dice. One entry of Undo, at once. (2026-11-03) A variation of
	/// the anchor (Mutate.hpp), never of the one before.
	void mutatePress() { mutateKind(MF_ALL); }
	/// New, Shift + New + a pad of row 2, the panel: a mutation of kind `kind`
	/// with the machine's dice and MUTATE, then the next dice.
	void mutateKind(int kind) {
		if (gen.keep == 0xFF) {
			guide.say("MUTATE: all kept (SEQ 2/5, row 8)");
			return;
		}
		if (gen.mutate <= 0.f && kind != MF_FILL) {
			guide.say("MUTATE 0%%: SEQ 2/5, encoder 8");
			return;
		}
		mutateWith(kind, gen.mutateSeed, -1, gen.mutate, nullptr);
		gen.mutateSeed = nextSeed(gen.mutateSeed);
	}
	/// The pattern of scene `p` is still the variation MUTATE wrote over its anchor.
	bool varied(int p) const {
		return p >= 0 && p < kPatterns && mutResult[p] != 0 && mutResult[p] == patternHash(engine.patterns[p]) && mutAnchor[p] == patternHash(anchorPat[p]);
	}
	/// THE MUTATE OF THE MACHINE, callable from outside (the rack's MUTATE,
	/// Session): the tracks not kept of the scene that plays become a variation
	/// of its anchor (the pattern itself when it is no variation any more: the
	/// anchor taken now), of kind `kind` (MutKind), with the dice `seed`, in
	/// style `style` (GenStyle; -1 = GEN's), as strong as `amount` (0..1). One
	/// entry of Undo, `undoLabel` (nullptr = "pattern mutated"). Audio thread:
	/// nothing allocated, no lock.
	void mutateWith(int kind, uint32_t seed, int style, float amount, const char* undoLabel) {
		// (ultime) The scene plays: on the next bar (the LED of New blinks);
		// asked again before it, the last ask lands. Stopped: at once.
		if (ctx.running && engine.lastTick >= 0) {
			mutWaiting = true;
			mutAsk.kind = clampInt(kind, 0, kMutKinds - 1);
			mutAsk.seed = seed;
			mutAsk.style = style;
			mutAsk.amount = amount;
			std::snprintf(mutAsk.label, sizeof(mutAsk.label), "%s", undoLabel ? undoLabel : "");
			int st = style >= 0 && style < kGenStyles ? style : gen.style;
			int pct = static_cast<int>(std::lround(clampF(amount, 0.f, 1.f) * 100.f));
			if (mutAsk.kind == MF_ALL)
				guide.say("MUTATE %.8s %d%% next bar", kGenStyleNames[st < kGenStyles ? st : 0], pct);
			else
				guide.say("MUTATE %.8s %d%% next bar", kMutKindNames[mutAsk.kind], pct);
			return;
		}
		mutateNow(kind, seed, style, amount, undoLabel);
	}
	/// (ultime) The MUTATE waiting lands (the bar; the clock stopped).
	void mutateLand() {
		if (!mutWaiting)
			return;
		mutWaiting = false;
		mutateNow(mutAsk.kind, mutAsk.seed, mutAsk.style, mutAsk.amount, mutAsk.label[0] ? mutAsk.label : nullptr);
	}
	/// The MUTATE itself (mutateWith: at once or on the bar). (ultime) Target
	/// SOUND or ALL: the sound of the tracks not kept moves around its anchor
	/// (kSoundMutParams), NOTES or ALL: the pattern as before.
	void mutateNow(int kind, uint32_t seed, int style, float amount, const char* undoLabel) {
		kind = clampInt(kind, 0, kMutKinds - 1);
		if (gen.target == GT_SOUND) {
			keep(undoLabel ? undoLabel : "sound mutated");
			mutateSound(seed, amount);
			guide.say("MUTATE SOUND %d%%  Del+New=back", static_cast<int>(std::lround(clampF(amount, 0.f, 1.f) * 100.f)));
			return;
		}
		keep(undoLabel ? undoLabel : "pattern mutated");
		if (gen.target == GT_ALL)  // (ultime) the sound with the pattern, in the same entry of Undo
			mutateSound(seed, amount);
		const int sc = clampInt(engine.current, 0, kPatterns - 1);
		Pattern& p = engine.patterns[sc];
		if (!varied(sc)) {
			anchorPat[sc] = p;
			mutAnchor[sc] = patternHash(p);
		}
		GenSettings g = gen;
		if (style >= 0 && style < kGenStyles)
			g.style = static_cast<uint8_t>(style);
		g.grid = static_cast<int8_t>(sceneGrid[sc] >= 0 ? sceneGrid[sc] : 0);  // (lot2012 foret2) the grid the scene was drawn on
		int roles[kTracks];
		genRolesNow(roles);
		double before = patternEnergy(p);  // (r4) the scene keeps its level
		mutatePattern(p, anchorPat[sc], roles, g, amount, seed, kind);
		for (int t = 0; t < kTracks; t++)  // (sons2, breaks) a break: its own variation of the anchor
			if (!g.kept(t))
				if (const SampleData* d = breakOf(t))
					mutateBreak(p.track[t], anchorPat[sc].track[t], t, breakMapOf(d), g, amount, seed, kind);
		levelGesture(sc, before, patternEnergy(p));  // (v10)
		mutResult[sc] = patternHash(p);
		kickDirty = true;
		held = 0;
		firstHeld = -1;
		int pct = static_cast<int>(std::lround(clampF(amount, 0.f, 1.f) * 100.f));
		if (kind == MF_ALL)
			guide.say("MUTATE %.8s %d%% Del+New=back", kGenStyleNames[g.style < kGenStyles ? g.style : 0], pct);
		else
			guide.say("MUTATE %s %d%%", kMutKindNames[kind], pct);
	}
	/// Delete + New, the panel's ANCHOR: the pattern of the scene that plays back
	/// to its anchor, bit for bit. One entry of Undo.
	/// (ultime) The sound of the tracks not kept around its anchor (taken now
	/// when what MUTATE wrote last is no longer there: a turn, a kit, a GEN).
	void mutateSound(uint32_t seed, float amount) {
		filterMutate(seed, amount);  // (corrfiltres, M1)
		for (int t = 0; t < kTracks; t++) {
			if (gen.kept(t))
				continue;
			bool still = (sndVaried >> t) & 1u;
			for (int k = 0; k < 4 && still; k++)
				still = param[soundParam(t, kSoundMutParams[k])] == sndResult[t][k];
			if (!still)
				for (int k = 0; k < 4; k++)
					sndAnchor[t][k] = param[soundParam(t, kSoundMutParams[k])];
			for (int k = 0; k < 4; k++) {
				float v = soundMutated(sndAnchor[t][k], amount, seed, t, k);
				if (kSoundMutParams[k] == TP_TUNE && scaleOn(t))
					v = tuneSnap(t, v);
				param[soundParam(t, kSoundMutParams[k])] = v;
				sndResult[t][k] = v;
			}
			sndVaried = static_cast<uint8_t>(sndVaried | (1u << t));
		}
		paramsChanged = true;
	}
	/// (ultime) Delete + New with the sound varied: the four controls back to their anchor.
	bool soundBack() {
		filterBack();  // (corrfiltres, M1)
		bool any = false;
		for (int t = 0; t < kTracks; t++) {
			if (!((sndVaried >> t) & 1u))
				continue;
			bool still = true;
			for (int k = 0; k < 4 && still; k++)
				still = param[soundParam(t, kSoundMutParams[k])] == sndResult[t][k];
			if (!still)
				continue;
			for (int k = 0; k < 4; k++)
				param[soundParam(t, kSoundMutParams[k])] = sndAnchor[t][k];
			any = true;
		}
		sndVaried = 0;
		if (any)
			paramsChanged = true;
		return any;
	}
	bool anchorBack() {
		mutWaiting = false;  // (ultime) a MUTATE waiting goes too
		genWaiting = false;  // (r1, D4) and a GEN waiting for the bar (it fell after the anchor)
		genSndMask = 0;
		const int sc = clampInt(engine.current, 0, kPatterns - 1);
		if (gen.target != GT_NOTES && sndVaried) {  // (ultime) the sound first (SOUND), with the pattern (ALL)
			keep("back to the anchor");
			bool snd = soundBack();
			bool pat = gen.target == GT_ALL && varied(sc) && mutResult[sc] != mutAnchor[sc];
			if (pat) {
				double before = patternEnergy(engine.patterns[sc]);
				engine.patterns[sc] = anchorPat[sc];
				levelGesture(sc, before, patternEnergy(engine.patterns[sc]));  // (r4, v10)
				mutResult[sc] = mutAnchor[sc];
				kickDirty = true;
				held = 0;
				firstHeld = -1;
			}
			guide.say("MUTATE: back to the anchor%s", snd ? " (sound)" : "");
			return snd || pat;
		}
		// (lot2012 retourC) Target SOUND with no sound varied (a second Delete + New):
		// the notes are not SOUND's, they stay as they play.
		if (gen.target == GT_SOUND) {
			guide.say("MUTATE: at the anchor already");
			return false;
		}
		if (!varied(sc)) {
			guide.say("ANCHOR: no variation here");
			return false;
		}
		if (mutResult[sc] == mutAnchor[sc]) {
			guide.say("MUTATE: at the anchor already");
			return false;
		}
		keep("back to the anchor");
		double before = patternEnergy(engine.patterns[sc]);
		engine.patterns[sc] = anchorPat[sc];
		levelGesture(sc, before, patternEnergy(engine.patterns[sc]));  // (r4, v10)
		mutResult[sc] = mutAnchor[sc];
		kickDirty = true;
		held = 0;
		firstHeld = -1;
		guide.say("MUTATE: back to the anchor");
		return true;
	}
	/// THE GEN OF THE MACHINE, callable from outside (the rack's GEN, Session):
	/// a new pattern on the tracks not kept with the dice `seed`, in style
	/// `style` (-1 = GEN's), on the next bar when the clock runs (as Shift +
	/// New); one entry of Undo, `undoLabel` (nullptr = "GEN <style>"). Audio
	/// thread: nothing allocated, no lock.
	void genWith(uint32_t seed, int style, const char* undoLabel) {
		if (style >= 0 && style < kGenStyles)
			gen.style = static_cast<uint8_t>(style);
		char what[32];
		std::snprintf(what, sizeof(what), "GEN %s", kGenStyleNames[gen.style]);
		keep(undoLabel ? undoLabel : what);
		gen.seed = seed ? seed : 1u;
		gen.pool = kGenPool;
		genFillEmpty();  // (r2) an empty FORET: Target ALL
		genPrepare();  // (ultime) with the page's Target
		if (ctx.running && engine.lastTick >= 0)
			genWaiting = true;
		else
			genApply();
		guide.say("GEN %s", kGenStyleNames[gen.style]);
	}
	/// MUTATE's anchors in the patch (2026-11-03): the anchor of each scene
	/// whose pattern is a variation as it is saved (writePattern's text), or
	/// nothing. `out(scene, text)` for each.
	template <typename Out>
	void anchorsWrite(Out&& out) const {
		for (int p = 0; p < kPatterns; p++) {
			if (!varied(p))
				continue;
			std::string s;
			writePattern(anchorPat[p], [&](const char* text) { s += text; });
			out(p, s);
		}
	}
	/// Reads one anchor of anchorsWrite(), once the patterns are read: the
	/// pattern of `p` is a variation of it again.
	void anchorRead(int p, const char* text) {
		if (p < 0 || p >= kPatterns || !text || !readPattern(anchorPat[p], text))
			return;
		mutAnchor[p] = patternHash(anchorPat[p]);
		mutResult[p] = patternHash(engine.patterns[p]);
	}
	/// No anchor anywhere (a patch of before, a new FORET): the first MUTATE
	/// takes the pattern as it is.
	void anchorsClear() {
		for (int p = 0; p < kPatterns; p++)
			mutResult[p] = mutAnchor[p] = 0;
	}

	// --- the kick's steps for the bass lines (core::KickPattern, 26/10/2026) -------------------
	/// The steps where the kick track of the scene that plays strikes (its
	/// steps as written: mutes, probabilities and conditions aside), its length.
	void kickPatternOf(uint64_t& bits, int& length) const {
		const Track& tr = trackData(kickTrack());
		bits = 0;
		length = tr.length < 1 ? 1 : (tr.length > 64 ? 64 : tr.length);  // (lot 1212) the bass lines read 64 bits: the first 64 steps
		if (engine.resting)
			return;  // silent (2026-11-02): no kick to follow
		for (int i = 0; i < length; i++)
			if (tr.steps[i].on)
				bits |= 1ull << i;
	}
	/// Each sample (the module): published when it changed, and at least every
	/// half bar (a second at the most), so that a reader never finds it stale.
	void publishKickPattern(int64_t who, int64_t frame) {
		uint64_t bits;
		int len;
		if (++kickCheck >= 64) {  // a change of the kick track, looked for every 64 samples
			kickCheck = 0;
			kickPatternOf(bits, len);
			kickDirty = kickDirty || bits != kickBits || len != kickLen;
			publishSceneKick(who);  // (lot 0812F, scenes)
		}
		if (kickDirty || kickPubAt < 0 || frame - kickPubAt >= kickEvery() || frame < kickPubAt) {
			kickPatternOf(bits, len);
			core::KickPattern::get().publish(who, frame, bits, len);
			kickBits = bits;
			kickLen = len;
			kickDirty = false;
			kickPubAt = frame;
		}
	}
	int kickCheck = 0;
	/// (lot 0812F, scenes) The kick of pattern `p` (as kickPatternOf, resting aside).
	void kickPatternIn(int p, uint64_t& bits, int& length) const {
		const Track& tr = engine.patterns[p].track[kickTrack()];
		bits = 0;
		length = tr.length < 1 ? 1 : (tr.length > 64 ? 64 : tr.length);
		for (int i = 0; i < length; i++)
			if (tr.steps[i].on)
				bits |= 1ull << i;
	}
	/// (lot 0812F, scenes) Push Core asked for the kick of a pattern that does
	/// not play (a GEN of the rack into a scene held, core::KickPattern
	/// askScene): published at once, then watched two seconds (its own GEN
	/// there lands meanwhile). Nothing asked: one atomic read every 64 samples.
	uint32_t sceneKickSerial = 0xFFFFFFFFu;
	int sceneKickWatch = 0;
	uint64_t sceneKickBits = 0;
	int sceneKickLen = 0;
	void publishSceneKick(int64_t who) {
		uint32_t serial;
		const int p = core::KickPattern::get().sceneAsked(who, serial);
		if (p < 0 || p >= kPatterns)
			return;
		const bool fresh = serial != sceneKickSerial;
		if (fresh) {
			sceneKickSerial = serial;
			sceneKickWatch = static_cast<int>(2.f * engine.sampleRate / 64.f);
		}
		else if (sceneKickWatch <= 0)
			return;
		else
			sceneKickWatch--;
		uint64_t bits;
		int len;
		kickPatternIn(p, bits, len);
		if (fresh || bits != sceneKickBits || len != sceneKickLen) {
			core::KickPattern::get().publishScene(serial, bits, len);
			sceneKickBits = bits;
			sceneKickLen = len;
		}
	}
	int64_t kickEvery() const {
		float halfBar = engine.sampleRate * 120.f / std::max(20.f, ctx.bpm);
		return static_cast<int64_t>(std::min(halfBar, engine.sampleRate));
	}
	static void dropKickPattern(int64_t who) { core::KickPattern::get().drop(who); }

	// --- Quantize, Double --------------------------------------------------------------------
	void quantizeTrack(int t = -1) {
		t = t < 0 || t >= kTracks ? track : t;
		char what[32];
		std::snprintf(what, sizeof(what), "%s on the grid", names[t]);
		keepUndo(UNDO_PATTERN, what);
		for (Step& s : trackData(t).steps)
			s.micro = 0;
		guide.say("QUANTIZE: %s", what);
	}
	void doublePattern() {
		bool any = false;
		for (int t = 0; t < kTracks; t++)
			any = any || 2 * trackData(t).length <= kSteps;
		if (!any) {
			guide.say("DOUBLE: %d steps is the most", kSteps);
			return;
		}
		keepUndo(UNDO_PATTERN, "pattern doubled");
		for (int t = 0; t < kTracks; t++) {
			Track& tr = trackData(t);
			int n = tr.length;
			if (2 * n > kSteps)
				continue;
			for (int i = 0; i < n; i++)
				tr.steps[n + i] = tr.steps[i];
			tr.length = static_cast<uint8_t>(2 * n);
			tr.pulses = 0;  // the doubled steps are written: the generator lets them be
		}
		guide.say("DOUBLE: every track twice");
	}

	// --- Record --------------------------------------------------------------------------
	/// A hit by hand (or a repeat) while Record is on and the clock runs: on the
	/// nearest step of the pattern that plays, with its micro-timing; a second hit
	/// in the same step of the pass is a ratchet. `fine`: a repeat of 1/32 or
	/// 1/32t, which belongs to the step it falls in.
	void recordHit(int t, float vel, bool alt, bool fine, double at = -1.0) {
		if (at < 0.0 && (!record || !ctx.running || engine.lastTick < 0))
			return;
		double pos = at >= 0.0 ? at : engine.position();  // (reanalyse 4) CAPTURE: a hit of before, at its place
		int64_t s0 = static_cast<int64_t>(pos / kTicksPerStep);
		int64_t s = s0;
		if (!fine) {
			double best = 1e9;
			for (int64_t c = s0 - 1; c <= s0 + 1; c++) {
				if (c < 0)
					continue;
				double d = std::fabs(pos - static_cast<double>(foret::Engine::stepTick(c, ctx.swing)));
				if (d < best - 1e-9) {
					best = d;
					s = c;
				}
			}
		}
		else
			while (s > 0 && static_cast<double>(foret::Engine::stepTick(s, ctx.swing)) > pos)
				s--;
		int64_t origin;
		int p = engine.patternFor(s, origin);
		if (s < origin)
			s = origin;
		if (takeArmed && at < 0.0) {  // (2026-11-22) an empty pattern: a take over four bars
			takeArmed = false;
			if (engine.patterns[p].empty()) {
				take = true;
				takePattern = p;
				takeFirst = takeLast = -1;
				for (int k = 0; k < kTracks; k++) {
					takeLenBefore[k] = engine.patterns[p].track[k].length;
					engine.patterns[p].track[k].length = static_cast<uint8_t>(core::takeStartLength(barSteps(), kSteps));  // (v1 coherence) one bar, then it grows
				}
			}
		}
		if (take && p == takePattern) {
			if (takeFirst < 0 || s - origin < takeFirst)
				takeFirst = s - origin;
			takeLast = std::max(takeLast, s - origin);
			// (v1 coherence) The loop follows the bars played (core/RecTake.hpp): every
			// track grows with it, the steps it grows into a copy of what was heard.
			Pattern& tp = engine.patterns[p];
			int len = clampInt(tp.track[t].length, 1, kSteps);
			int grown = core::takeLoopLength(takeFirst, takeLast, barSteps(), kSteps, len);
			if (grown > len)
				for (int k = 0; k < kTracks; k++) {
					Track& tk = tp.track[k];
					int lk = clampInt(tk.length, 1, kSteps);
					for (int i = lk; i < grown; i++)
						tk.steps[i] = tk.steps[i % lk];
					tk.length = static_cast<uint8_t>(grown);
				}
		}
		Track& tr = engine.patterns[p].track[t];
		int idx = engine.stepAt(t, tr, s - origin);  // (reanalyse 4) its SPEED and the DIRECTION

		if (!recKept) {
			int was = engine.current;
			engine.current = p;
			keepUndo(UNDO_PATTERN, "recording");
			engine.current = was;
			recKept = true;
		}
		Step& st = tr.steps[idx];
		if (recS16[t] == s && st.on) {
			recCount[t]++;
			st.ratchet = static_cast<uint8_t>(kRatchets[ratchetIndex(recCount[t] > 8 ? 8 : recCount[t])]);
		}
		else {
			int micro = fine || recQuantize ? 0 : static_cast<int>(std::lround((pos - static_cast<double>(foret::Engine::stepTick(s, ctx.swing))) * 4.0));
			st = Step();
			st.on = 1;
			st.vel = static_cast<uint8_t>(clampInt(std::lround(vel * 127.f), 1, 127));
			st.micro = static_cast<int8_t>(clampInt(micro, -kMicroMax, kMicroMax));
			if (alt)  // the alternate sound as the step's locks (the first kStepLocks of it)
				for (int k = 0; k < kLockParams; k++)
					if ((engine.altMask[t] >> k) & 1ull)
						st.setLock(k, storeLock(t, k, engine.alt[t][k]));
			recS16[t] = s;
			recCount[t] = 1;
		}
		tr.pulses = 0;
		// Heard now: the step must not play again when the sequencer reaches it.
		if (s >= engine.nextEval16[t])
			engine.skipOnce16[t] = s;
	}

	/// (2026-11-22) Record off: a take gets the bars it touched (1, 2, 4) on
	/// every track, what lies beyond folded onto it. True: a take ended (said).
	bool takeEnd() {
		takeArmed = false;
		if (!take)
			return false;
		take = false;
		if (takePattern < 0 || takePattern >= kPatterns)
			return false;
		Pattern& pat = engine.patterns[takePattern];
		if (takeFirst < 0) {  // nothing played: the lengths of before
			for (int k = 0; k < kTracks; k++)
				pat.track[k].length = takeLenBefore[k];
			return false;
		}
		// (lot 1212, longueurs) FREE takes (Fixed Length + Record): every track
		// ends on the press, to the step (core/RecTake.hpp), what was heard folded in.
		if (takeFree && ctx.running && engine.lastTick >= 0) {
			const int64_t s = std::llround(engine.position() / kTicksPerStep);
			int64_t origin = 0;
			const int p = engine.patternFor(s, origin);
			const int len = p == takePattern && s >= origin ? core::takeFreeLength(takeFirst, s - origin, barSteps(), kSteps) : 0;
			if (len > 0) {
				for (int k = 0; k < kTracks; k++) {
					Track& tk = pat.track[k];
					core::takeFreeFold(tk.steps, takeScratch, clampInt(tk.length, 1, kSteps), core::takeFreeBase(takeFirst, barSteps()), len, Step());
					tk.length = static_cast<uint8_t>(len);
				}
				kickDirty = true;
				guide.say("RECORD: %d steps (free)", len);
				return true;
			}
		}
		// (v1 coherence) The loop grew with the hits: its length is the take's.
		const int l = clampInt(pat.track[0].length, 1, kSteps);
		kickDirty = true;
		guide.say("RECORD: %d steps, %d bar%s", l, l / barSteps(), l > barSteps() ? "s" : "");
		return true;
	}
	Step takeScratch[kSteps];  // (lot 1212) the fold of a FREE take (not on the audio thread's stack)
	/// (reanalyse 4, manques) A hit by hand with Record off, the clock running: kept.
	void capKeep(int t, float vel, bool alt) {
		if (record || !ctx.running || engine.lastTick < 0)
			return;
		CapHit& h = capHits[capHead];
		h.pos = engine.position();
		h.vel = vel;
		h.track = static_cast<uint8_t>(t);
		h.alt = alt;
		capHead = (capHead + 1) % kCapHits;
		if (capCount < kCapHits)
			capCount++;
	}
	/// Shift + Record: what was played with Record off, written into the
	/// pattern as Record would have written it, the last pass of each track
	/// (its length at its SPEED, up to now), one entry of Undo. The ring empties.
	void captureHits() {
		if (!ctx.running || engine.lastTick < 0) {
			guide.say("CAPTURE: play, then Shift+Rec");
			return;
		}
		double now = engine.position();
		int64_t s0 = static_cast<int64_t>(now / kTicksPerStep);
		int64_t origin;
		int p = engine.patternFor(s0, origin);
		recKept = false;
		for (int t = 0; t < kTracks; t++)
			recS16[t] = -1;
		int written = 0;
		for (int i = 0; i < capCount; i++) {
			const CapHit& h = capHits[(capHead - capCount + i + kCapHits) % kCapHits];
			const Track& tr = engine.patterns[p].track[h.track];
			int sp = tr.speed < kTrackSpeeds ? tr.speed : kSpeedNormal;
			int64_t span = (static_cast<int64_t>(tr.length < 1 ? 1 : tr.length) * kSpeedDen[sp] + kSpeedNum[sp] - 1) / kSpeedNum[sp];
			int64_t hs = static_cast<int64_t>(h.pos / kTicksPerStep);
			if (hs < s0 - span || hs > s0)
				continue;  // older than a pass of its track
			recordHit(h.track, h.vel, h.alt, false, h.pos);
			written++;
		}
		capCount = 0;
		if (written)
			guide.say("CAPTURE: %d hits written", written);
		else
			guide.say("CAPTURE: nothing played lately");
	}

	// --- the rack's transitions (Push Core's Session) ------------------------------------

	enum TransitionKind { TR_NONE, TR_BUILD, TR_CUT, TR_BREAKDOWN, TR_FADE };
	/// A rack transition in progress, once a tick: progress 0 -> 1 over the bars
	/// before the new scene's downbeat (1 on it), then kind 0. FORET's part:
	///   BUILD      ENERGY climbs (ghosts thicken), the FILL conditions come in for
	///              the last quarter, every track but the kick rolls in twos, then
	///              in fours over the last tenth
	///   CUT        the last beat before the downbeat is silent (nothing struck,
	///              everything muted in 5 ms); the downbeat hits
	///   BREAKDOWN  the tails open (DECAY up to +0.3), the soft steps thin out
	///              (ENERGY down), the kick leaves at half way, the hats at three
	///              quarters
	///   FADE       nothing of its own: the scene's MORPH does it
	/// Kind 0: all of it back to neutral, as if there had been no transition.
	/// (lot 1212 jointures, ANALYSE_1212 genres) The styles whose BUILD rolls the
	/// kick too (the 16ths of the kick before the drop): MENTAL, ACIDCORE, TEKNO, HARDTEK.
	static bool buildRollsKick(int style) {
		return style == GS_MENTAL || style == GS_ACIDCORE || style == GS_TEKNO || style == GS_HARDTEK;
	}
	void transition(int kind, float progress) {
		progress = clampF(progress, 0.f, 1.f);
		if (kind != transKind)
			transStep = 0.f;
		else if (progress > transProgress)
			transStep = progress - transProgress;
		transKind = kind;
		transProgress = progress;
		transEnergy = 0.f;
		engine.roll = 1;
		engine.rollKick = false;
		engine.cut = false;
		engine.dropMask = 0;
		engine.decayAdd = 0.f;
		bool landed = progress >= 1.f;
		switch (landed ? TR_NONE : kind) {
			case TR_BUILD:
				transEnergy = 0.45f * progress;
				engine.roll = progress >= 0.9f ? 4 : progress >= 0.75f ? 2 : 1;
				engine.rollKick = buildRollsKick(gen.style);  // (lot 1212 jointures)
				if (progress >= 0.75f)
					transEnergy = std::max(transEnergy, kFillEnergy + 0.05f - clampF(param[P_ENERGY] + rackOffset, 0.f, 1.f));
				break;
			case TR_CUT: {
				// One beat (24 ticks) before the downbeat, from how fast the progress moves.
				float ticksLeft = transStep > 0.f ? (1.f - progress) / transStep : 1e9f;
				engine.cut = ticksLeft <= 24.f;
				break;
			}
			case TR_BREAKDOWN: {
				engine.decayAdd = 0.3f * progress;
				transEnergy = -0.4f * progress;
				uint8_t drop = 0;
				for (int t = 0; t < kTracks; t++) {
					int inst = voiceInstrument(voiceOf(t));
					bool kick = t == 0 || inst == lib::I808_BD || inst == lib::I909_BD || inst == lib::I78_BD || inst == lib::I606_BD;
					bool hat = isClosedHat(inst) || isOpenHat(inst);
					if ((kick && progress >= 0.5f) || (hat && progress >= 0.75f))
						drop = static_cast<uint8_t>(drop | (1u << t));
				}
				engine.dropMask = drop;
				break;
			}
			default: break;
		}
		setContext(ctx);
	}
	/// The rack's energy from Session, -1..+1: added to the strip's ENERGY.
	void rackEnergy(float offset) {
		rackOffset = clampF(offset, -1.f, 1.f);
		setContext(ctx);
	}
	/// (2026-11-05, charter § live 4) The rack FILL (Session: Accent held):
	/// FORET's FILL while it is held, as Shift + Accent.
	void rackFill(bool on) {
		fillRack = on;
		setContext(ctx);
	}
	/// (lot 1212 jointures, ANALYSE_1212 chaine M3) SENTIER's section takes the
	/// kick out (bit 1): the kick tracks leave as in a BREAKDOWN (track 1 and
	/// every track on a bass drum voice), the others play on; 0 = back.
	void songMute(uint8_t bits) {
		uint8_t drop = 0;
		if (bits & 1u)
			for (int t = 0; t < kTracks; t++) {
				int inst = voiceInstrument(voiceOf(t));
				if (t == 0 || inst == lib::I808_BD || inst == lib::I909_BD || inst == lib::I78_BD || inst == lib::I606_BD)
					drop = static_cast<uint8_t>(drop | (1u << t));
			}
		engine.songDrop = drop;
	}

	// --- clock -------------------------------------------------------------------------
	void onTransportReset() {
		// (2026-11-18, fix2) Stop with the clock already stopped (Core's TAILS
		// EMPTIED): everything that rings goes (Engine::flushAll), if the clock
		// is still stopped a millisecond later (a Play also resets the clock).
		if (!ranLast)
			stopAgain = 48;
		capCount = 0;  // CAPTURE: the positions begin again at 0
		rateClock.stop();
		engine.reset();
		for (int t = 0; t < kTracks; t++)
			recS16[t] = -1;
		chain.start(engine.current);  // (2026-11-04) the chain counts from the top again
		chainOrigin = engine.origin16;
	}

	/// A tick of Core: a scene waiting for Core's bar first, then FORET's own
	/// time (its RATE turns Core's ticks into its own: machineTick()).
	void onTick(int64_t tick, const Context& c) {
		setContext(c);
		if (wakeTo >= 0 && core::meter::isBarLine(tick))
			launch(wakeTo, tick);  // out of a silence (2026-11-02)
		if (coreQueued && engine.queued >= 0 && core::meter::isBarLine(tick))
			launch(engine.queued, tick);
		rateClock.ask(rateAsked(), c.running);
		rateClock.onCoreTick(tick, [&](int64_t t) { machineTick(t, c); });
	}
	/// The rate that plays (a new one waits for Core's bar).
	int rate() const { return rateClock.rate; }

	// --- FREEZE: what the loop holds (core/MachineFreeze.hpp; lot0212) -----------------
	/// A track that plays: a step on, or its Euclid.
	bool freezeTrackPlays(const Track& tr) const {
		int len = std::max(1, static_cast<int>(tr.length));
		for (int s = 0; s < len && s < kSteps; s++)
			if (tr.steps[s].on)
				return true;
		return tr.pulses != 0;
	}
	/// The scene's loop: each track's cycle (its length at its SPEED and the
	/// machine's RATE `rate`, over B passes when a step has an A:B condition);
	/// their common multiple (a polymeter), in ticks of Core.
	int64_t freezeLoopTicks(int rate) const {
		if (engine.current < 0 || engine.current >= kPatterns)
			return core::meter::ticksPerBar();  // (lot2012 mesure2) a bar of the rack's meter
		const Pattern& p = engine.patterns[engine.current];
		int r = core::clampRate(rate);
		const int64_t M = 144;  // 1/144 of a tick: every SPEED x RATE lands on it
		const int64_t cap = static_cast<int64_t>(core::kFreezeMeasureBars) * core::meter::ticksPerBar() * M;
		int64_t loop = 0;
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = p.track[t];
			if (!freezeTrackPlays(tr))
				continue;
			int len = std::max(1, static_cast<int>(tr.length)), passes = 1;
			for (int s = 0; s < len && s < kSteps; s++)
				if (tr.steps[s].on && tr.steps[s].cond >= COND_RATIO) {
					int a = 1, b = 1;
					condRatio(tr.steps[s].cond, a, b);
					passes = static_cast<int>(core::freezeLcm(passes, b, 64));
				}
			int sp = std::min(std::max(0, static_cast<int>(tr.speed)), kTrackSpeeds - 1);
			int64_t num = static_cast<int64_t>(kSpeedNum[sp]) * core::kRateNum[r];
			int64_t den = static_cast<int64_t>(kSpeedDen[sp]) * core::kRateDen[r];
			int64_t cycle = static_cast<int64_t>(len) * passes * foret::kTicksPerStep * den * M / num;
			loop = core::freezeLcm(loop, cycle, cap);
		}
		return loop <= 0 ? core::meter::ticksPerBar() : (loop + M - 1) / M;
	}
	/// (lot0212) The LFO of each track that plays and is heard (its Depth off
	/// the centre, a lock of it on a step that plays, a route of MOD that keeps
	/// it running): FREE or HOLD on SYNC (a division of FORET's clock: its cycle
	/// at RATE, the locked SYNCs too), or in Hz. TRIG, ONE, HALF start again on
	/// the hits: they follow the track.
	void freezeMods(core::FreezeMods& m, int rate) const {
		if (engine.current < 0 || engine.current >= kPatterns)
			return;
		const Pattern& p = engine.patterns[engine.current];
		int r = core::clampRate(rate);
		const int kDepth = soundFx(TF_LDEPTH), kSync = soundFx(TF_LSYNC), kMode = soundFx(TF_LMODE);
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = p.track[t];
			if (!freezeTrackPlays(tr))
				continue;
			auto base = [&](int k) { return param[soundParam(t, k)]; };
			bool heard = std::fabs(bipolar(base(kDepth))) > 1e-4f || engine.lfoWanted[t];
			int syncs[1 + kSteps], modes[1 + kSteps];
			int ns = 0, nm = 0;
			syncs[ns++] = clampInt(std::lround(base(kSync)), 0, 7);
			modes[nm++] = clampInt(std::lround(base(kMode)), 0, kLfoModes - 1);
			int len = std::max(1, static_cast<int>(tr.length));
			for (int s = 0; s < len && s < kSteps; s++) {
				const Step& st = tr.steps[s];
				if (!st.on)
					continue;
				for (int i = 0; i < st.nlocks && i < kStepLocks; i++) {
					const Lock& l = st.lock[i];
					if (l.id == kDepth)
						heard = heard || std::fabs(bipolar(stepLockPlayed(kDepth, base(kDepth), l.value))) > 1e-4f;
					else if (l.id == kSync && ns < 1 + kSteps)
						syncs[ns++] = clampInt(std::lround(l.value), 0, 7);
					else if (l.id == kMode && nm < 1 + kSteps)
						modes[nm++] = clampInt(std::lround(l.value), 0, kLfoModes - 1);
				}
			}
			bool runs = false;  // a mode whose LFO runs on through the hits
			for (int k = 0; k < nm; k++)
				runs = runs || modes[k] == LM_FREE || modes[k] == LM_HOLD;
			if (!heard || !runs)
				continue;
			for (int k = 0; k < ns; k++) {
				if (syncs[k] == 0)
					m.hz();
				else
					m.period(static_cast<int64_t>(kSyncTicks[syncs[k]]) * core::FreezeMods::kSub * core::kRateDen[r] / core::kRateNum[r]);
			}
		}
	}
	/// A tick of FORET's own time (Core's at NORMAL).
	void machineTick(int64_t tick, const Context& c) {
		setContext(c);
		tickNow = tick;
		meterTick(tick);  // (lot2012 mesure2)
		// Note repeat: a rate held (or latched) and track pads held.
		if ((ratePadHeld >= 0 || repeatLatch || repeatHeld) && tick % kRepeatTicks[repeatRate] == 0) {
			bool fine = kRepeatTicks[repeatRate] <= 3;
			for (int t = 0; t < kTracks; t++) {
				if (!pad[t].down || tick == pad[t].since)
					continue;
				float v = repeatVelocity(t, tick);
				engine.hitNow(t, v, pad[t].alt);
				recordHit(t, v, pad[t].alt, fine);
				capKeep(t, v, pad[t].alt);  // (reanalyse 4) for CAPTURE
			}
		}
		// GEN waiting for the bar: in before the first step of the bar is
		// decided (a step played early is decided half a step ahead).
		if (genWaiting && core::meter::isBarLine(tick + kTicksPerStep / 2))
			genApply();
		if (mutWaiting && core::meter::isBarLine(tick + kTicksPerStep / 2))  // (ultime) MUTATE on the bar
			mutateLand();
		chainTick(tick);  // (2026-11-04) the end of a pass: the chain's next scene
		autoFillTick(tick);  // (lot2012 foret2)
		if (core::meter::isBarLine(tick))
			landMutes();  // (final) the mutes and solos asked for the bar
#ifdef PUSHRACK_APP
		if (songAt >= 0 && tick >= songAt) {
			for (int bit = 0; bit < 16; ++bit)
				if (songMask >> bit & 1u) songSet(bit, songBits >> bit & 1u);
			songAt = -1;
		}
#endif
		engine.onTick(tick, clock());
		syncSceneSound();
		glideStep();
		if (engine.current != lastShown) {  // a scene took over: its name for two seconds (AUTO STORE: said by sceneSoundIn)
			lastShown = engine.current;
			guide.say("SCENE %s%s", session::sceneTag(engine.current), engine.morphFrom >= 0 ? "  morphing" : "");
		}
		if (follow && c.running && !held) {  // a step held: its page stays
			int ps = engine.playingStep[track];
			if (ps >= 0)
				page = ps / kWindow;
		}
	}
	float repeatVelocity(int t, int64_t tick) const {
		float base = hitVelocity(pad[t].vel);
		float ramp = std::min(1.f, static_cast<float>(tick - pad[t].since) / kTicksPerBar);
		switch (repeatVel) {
			case RV_PRESSURE: return pad[t].pressure > 0.f ? std::max(0.08f, pad[t].pressure) : base;
			case RV_RISE: return 0.3f + 0.7f * ramp;
			case RV_FALL: return 1.f - 0.7f * ramp;
			default: return base;
		}
	}

	// --- the Rack panel (facades/ForetFacade.hpp) ------------------------------------------
	/// The panel's requests, on the audio thread (process()).
	void takePanelAsks() {
		PanelAsk q;
		while (panelAsks.pop(q)) {
			grouped = groupOpen && q.kind != PK_GROUP;  // (souris) the Push's own edits meanwhile keep their entries
			panelAsk(q);
			grouped = false;
		}
	}
	bool groupOpen = false, grouped = false;
	Step gridWas[kTracks][kSteps], gridKept[kTracks][kSteps];
	void gridCopy(Step (&to)[kTracks][kSteps]) {
		for (int t = 0; t < kTracks; t++)
			for (int i = 0; i < kSteps; i++)
				to[t][i] = trackData(t).steps[i];
	}
	/// One request of the panel: what the same gesture does on the Push, with
	/// the same entry of Undo. A step edited belongs to the track the request
	/// names, which becomes the selected one (as a pad of the Push selects it).
	void panelAsk(const PanelAsk& q) {
		int t = clampInt(q.track, 0, kTracks - 1);
		char what[40];
		switch (q.kind) {
			case PK_SELECT: selectTrack(t); return;
			case PK_MUTE: toggleMute(t); return;
			case PK_SOLO: toggleSolo(t); return;
			case PK_UNDO: undoPress(q.a != 0); return;
			case PK_AUTOFILL: setAutoFill(q.a); return;
			case PK_VOICE: {
				int v = clampInt(q.a, 0, kAllVoices - 1);  // (ultime) the Basimilus too
				if (v == kSampleVoice)
					return;  // a sample comes by PK_SAMPLE
				int id = trackParam(t, TP_VOICE);
				if (static_cast<int>(std::lround(param[id])) == v)
					return;
				std::snprintf(what, sizeof(what), "voice of %s", names[t]);
				keep(what);
				param[id] = static_cast<float>(v);
				paramsChanged = true;
				sayVoice(names[t], v);
				return;
			}
			case PK_TOOL: {
				selectTrack(t);
				bool shift = ctx.shift;
				ctx.shift = q.shift;
				if (q.a != CT_FILL)
					clipRow(q.a);
				ctx.shift = shift;
				return;
			}
			case PK_FILL:
				if (q.a)
					clipRow(CT_FILL);
				else
					lowerUp(CT_FILL);
				return;
			// The sounds by instrument (2026-11-03): the right click on a track.
			case PK_SOUND: loadLibrarySound(t, q.a); return;
			case PK_SOUND_USER:
				if (!bank || q.a < 0 || q.a >= bank->count())
					return;
				if (sounds.open)
					soundsClose();
				if (soundStale == q.a)
					soundStale = -1;
				soundTarget = t;
				soundTargetFile = q.a;
				bank->askLoad(q.a);
				return;
			case PK_SOUND_SAVE: soundSaveAsked = t; return;
			case PK_SAMPLE:  // (2026-11-04) a file the panel read (pinned until now)
				if (!samples.pool.at(q.a)) {  // (2026-11-04, fiabilité) no id left: the track keeps its sound
					guide.say("SAMPLES: no room");
					return;
				}
				if (sounds.open)
					soundsClose();
				sampleLoad(t, q.a);
				return;
			case PK_SOUND_EMPTY: loadEmptySound(t); return;
			case PK_KEYFIT: keyFit(t); return;  // (lot1512 liste, 19)
			case PK_GROUP:
				if (q.a) {
					keep("grid");
					gridCopy(gridWas);
				}
				groupOpen = q.a != 0;
				return;
			case PK_GRAB: gridCopy(gridKept); return;
			case PK_PUT:
			case PK_PAINT: {
				if (q.step < 0 || q.step >= kSteps || q.step >= trackData(t).length)
					return;
				if (!grouped)
					keep("grid");
				Step& s = trackData(t).steps[q.step];
				if (q.kind == PK_PUT)
					s = (q.shift ? gridKept : gridWas)[clampInt(q.a / 128, 0, kTracks - 1)][clampInt(q.a % 128, 0, kSteps - 1)];
				else if (q.a > 0)
					s.on = 1, s.vel = static_cast<uint8_t>(clampInt(q.a, 1, 127));
				else
					s.on = 0;
				return;
			}
			default: break;
		}
		// The steps.
		int i = q.step;
		if (i < 0 || i >= kSteps)
			return;
		selectTrack(t);
		Track& tr = trackData(t);
		if (q.kind == PK_LAST) {
			keepTrack("length");
			lenByHand();
			tr.length = static_cast<uint8_t>(i + 1);
			trackChanged();
			guide.say("LAST STEP: %d = %s", tr.length, trackBars(tr).t);
			return;
		}
		if (i >= tr.length) {
			guide.say("STEP %d: past the length (%d)", i + 1, tr.length);
			return;
		}
		Step& s = tr.steps[i];
		switch (q.kind) {
			case PK_STEP:
				std::snprintf(what, sizeof(what), "%s step %d %s", names[t], i + 1, s.on ? "off" : "on");
				keep(what);
				if (s.on)
					s.on = 0;
				else {
					s.on = 1;
					s.vel = 100;
				}
				return;
			case PK_SOFT:
				std::snprintf(what, sizeof(what), "velocity of step %d", i + 1);
				keep(what);
				if (s.on && s.vel <= kGhostVelocity)
					s.vel = 100;
				else {
					s.on = 1;
					s.vel = kGhostVelocity;
				}
				return;
			case PK_VEL_NUDGE:
				if (!s.on || q.a == 0)
					return;
				keepGesture(G_PANEL + i, "velocity of a step");
				s.vel = static_cast<uint8_t>(clampInt(s.vel + q.a, 1, 127));
				guide.say("STEP %d: VEL %d", i + 1, s.vel);
				return;
			case PK_CLEAR:
				if (s.on || !s.plain()) {
					std::snprintf(what, sizeof(what), "%s step %d erased", names[t], i + 1);
					keep(what);
				}
				s = Step();
				return;
			case PK_COPY: {
				const int from = clampInt(q.a % 128, 0, kSteps - 1), ft = clampInt(q.a / 128, 0, kTracks - 1);
				if (ft == t && from == i)
					return;
				std::snprintf(what, sizeof(what), "step %d copied", from + 1);
				keep(what);
				s = trackData(ft).steps[from];
				guide.say("STEP %d COPIED TO %d", from + 1, i + 1);
				return;
			}
			case PK_LOCK_OFF:
				if (q.a >= 0 ? !s.hasLock(q.a) : !s.locked())
					return;
				std::snprintf(what, sizeof(what), "lock of step %d off", i + 1);
				keep(what);
				if (q.a >= 0)
					s.clearLock(q.a);
				else
					s.clearLocks();
				return;
			default: break;
		}
		// An attribute: the step is on with it (on the Push a step held to be
		// edited is on too).
		std::snprintf(what, sizeof(what), "step %d settings", i + 1);
		if (!q.shift)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
			keepGesture(1000000 + (t * kSteps + i) * 128 + q.kind, what);  // (28/12) a bar dragged: one entry
		s.on = 1;
		switch (q.kind) {
			case PK_VEL: s.vel = static_cast<uint8_t>(clampInt(q.a, 1, 127)); break;
			case PK_ACCENT: s.vel = static_cast<uint8_t>(s.vel < kAccentVelocity ? kAccentVelocity : 100); break;
			case PK_PROB: s.prob = static_cast<uint8_t>(clampInt(q.a, 0, 100)); break;
			case PK_COND: s.cond = static_cast<uint8_t>(clampInt(q.a, 0, kConds - 1)); break;
			case PK_RATCH: s.ratchet = static_cast<uint8_t>(kRatchets[ratchetIndex(clampInt(q.a, 1, 8))]); break;
			case PK_MICRO: s.micro = static_cast<int8_t>(clampInt(q.a, -kMicroMax, kMicroMax)); break;
			default: break;
		}
	}

	// --- the editor of the panel (core/Editor.hpp) ------------------------------------------
	/// Audio thread: what the panel's editor asked, in order, each with its Undo
	/// (a drag of the mouse = one entry, as a gesture of an encoder).
	void takeEditorAsks() {
		core::EditAsk e;
		while (editor.take(e))
			editorAsk(e);
	}
	/// A param that is a switch or a number (rounded).
	static bool paramStepped(int id) {
		int k = soundIndex(id);
		if (k >= 0)
			return soundParamDef(k).stepped;
		if (id >= kMachineFirst && id < kParams)
			return machineDef(id).d.stepped;
		return id == P_MORPH || id == P_RATE;
	}
	/// Ref `ref` (a param, or a sequencer setting of a track) set to `v`, as
	/// an encoder of the Push sets it; `gesture` groups a drag in one entry.
	/// (2026-11-17, crash test) AMPLI Decay did nothing while Hold stood at
	/// 100 % (the voice free): Decay turned there brings Hold to 0 (the amp
	/// envelope on, a plain AD), in the same entry of Undo as the turn.
	void decayWakesAmp(int t) {
		if (t < 0 || t >= kTracks)
			return;
		float& hold = param[fxParam(t, TF_HOLD)];
		if (hold < 0.995f)
			return;
		hold = 0.f;
		paramsChanged = true;
		guide.say("Decay: Hold 100%% > 0 (amp env on)");
	}
	void editorSet(int ref, float v, int gesture) {
		if (ref >= kEditLane && ref < kEditLane + kTracks * LC_COUNT) {
			if (!std::isfinite(v)) return;
			const int t = (ref - kEditLane) / LC_COUNT;
			keepGesture(gesture, "GEN track");
			auto& lane = gen.lane[t];
			switch ((ref - kEditLane) % LC_COUNT) {
				case LC_KEEP:
					if (gen.kept(t) != (v >= 0.5f)) gen.keep ^= 1u << t;
					break;
				case LC_DENSITY: lane.density = clampF(v, 0.f, 1.f); break;
				case LC_LIBERTY: lane.liberty = clampF(v, 0.f, 1.f); break;
				case LC_TARGET: lane.target = static_cast<uint8_t>(clampInt(std::lround(v), 0, 3)); break;
			}
			return;
		}
		if (ref >= 0 && ref < kParams) {
			float lo, hi;
			device::rackRange(ref, lo, hi);
			int k = soundIndex(ref), t = soundTrack(ref);
			const char* what = k >= 0 ? controlName(ref, soundParamDef(k).name) : ref >= kMachineFirst ? machineDef(ref).d.name : "MACHINE";
			char buf[40];
			if (t >= 0)
				std::snprintf(buf, sizeof(buf), "%s %s", names[t], what);
			else
				std::snprintf(buf, sizeof(buf), "%s", what);
			keepGesture(gesture, buf);
			if (ref == M_GLUE)
				engine.dyn.glueOwn = 0;  // (2026-11-05) the knob's law again (FX 4/4 DYN's detail set aside)
			v = clampF(std::isfinite(v) ? v : paramDefault(ref), lo, hi);
			const int was = k == TP_VOICE ? voiceOf(t) : 0;
			param[ref] = paramStepped(ref) ? static_cast<float>(std::lround(v)) : v;
			if (k == TP_VOICE) {  // (29/12) as from Note: the controls the voice before had under another name are not kept
				settleVoice(t, was, voiceOf(t));
				rememberVoice(t, voiceOf(t));
			}
			if (k == TP_TUNE && scaleOn(t)) {  // in Core's key: the degree it names
				param[ref] = tuneSnap(t, param[ref]);
				sayTune(t, param[ref]);
			}
			if (k == soundFx(TF_DEC))  // (2026-11-17) Decay with Hold at 100 %: Hold to 0
				decayWakesAmp(t);
			paramsChanged = true;  // the module writes it back to Rack
			return;
		}
		// MACHINE:SCALE, a track in Core's key or free.
		if (ref >= kEditScale && ref < kEditScale + kTracks) {
			scaleSet(ref - kEditScale, std::isfinite(v) && v >= 0.5f);
			return;
		}
		// (2026-11-05) FX 4/4 DYN: the section (the view's), a track's sends and
		// dynamics, the bus glue's detail.
		if (ref == kEditDynSec) {
			dynSection = std::isfinite(v) ? clampInt(static_cast<int>(std::lround(v)), 0, kDynSections - 1) : 0;
			return;
		}
		if (ref >= kEditDyn && ref < kEditDynGlue) {
			dynSet((ref - kEditDyn) / DS_COUNT, (ref - kEditDyn) % DS_COUNT, v, gesture);
			return;
		}
		if (ref >= kEditDynGlue && ref < kEditDynGlue + GS_COUNT) {
			dynSet(-1, kGlueCode + ref - kEditDynGlue, v, gesture);
			return;
		}
		// PAS: AUTO STORE of the scenes (the machine's).
		if (ref == kEditAutoStore) {
			setAutoStore(std::isfinite(v) && v >= 0.5f);
			return;
		}
		// (2026-11-05, son) MACHINE:ECHO+RVB.
		if (ref >= kEditSpace && ref < kEditSpace + kSpaceDetails) {
			spaceSet(ref - kEditSpace, v, gesture);
			return;
		}
		if (ref == kEditFillLatch) {  // (final) PAS 1/4: FILL latched
			setFillLatch(std::isfinite(v) && v >= 0.5f);
			return;
		}
		if (ref == kEditMuteTail) {  // (corr2 rythme, R2) MUTE TAIL
			setMuteTail(std::isfinite(v) && v >= 0.5f);
			return;
		}
		if (ref >= kEditKLen && ref < kEditKLen + kTracks) {  // (lot1512 son, 3) LEN
			if (std::isfinite(v))
				setKickLen(ref - kEditKLen, v, gesture);
			return;
		}
		if (ref >= kEditKClick && ref < kEditKClick + kTracks) {  // (lot1512 son, 3) CLICK
			if (std::isfinite(v))
				setKickClick(ref - kEditKClick, v, gesture);
			return;
		}
		if (ref >= kEditVTone && ref < kEditVTone + kTracks) {  // (lot 25)
			if (std::isfinite(v))
				setVelTone(ref - kEditVTone, v);
			return;
		}
		if (ref == kEditKBass) {  // (lot1512 son, 4) K.BASS
			setKickBass(std::isfinite(v) && v >= 0.5f);
			return;
		}
		if (ref >= kEditSpeed && ref < kEditSpeed + kTracks) {  // (reanalyse 4, manques) a track's SPEED
			setTrackSpeed(ref - kEditSpeed, std::isfinite(v) ? static_cast<int>(std::lround(v)) : kSpeedNormal);
			return;
		}
		if (ref >= kEditDType && ref < kEditDType + kTracks) {  // (2026-11-23, v1 drives) a track's drive TYPE
			setDriveType(ref - kEditDType, std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0, gesture);
			return;
		}
		if (ref >= kEditDirt && ref < kEditDirt + kTracks * DI_COUNT) {  // (29/12) the drive's place, the fold
			setDirt((ref - kEditDirt) / DI_COUNT, (ref - kEditDirt) % DI_COUNT, v, gesture);
			return;
		}
		if (ref >= kEditLayer && ref < kEditLayer + kTracks * LY_COUNT) {  // (v3 couches) a layer of a track
			setLayer((ref - kEditLayer) / LY_COUNT, (ref - kEditLayer) % LY_COUNT, v, gesture);
			return;
		}
		// (2026-11-04) PAS:CHAIN, the scene that plays: Next (0 = none), Times.
		if (ref == kEditChainNext || ref == kEditChainTimes) {
			int n = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
			int p = clampInt(engine.current, 0, kPatterns - 1);
			if (ref == kEditChainNext)
				chainEdit(n - 1, chain.times(p), gesture);
			else
				chainEdit(chain.next(p), n, gesture);
			return;
		}
		// SOURCE: FAMILY of a track (2026-11-03): its VOICE to that family's.
		if (ref >= kEditFamily && ref < kEditFamily + kTracks) {
			int t = ref - kEditFamily;
			int place = std::isfinite(v) ? clampInt(static_cast<int>(std::lround(v)), 0, kFamilyPlaces - 1) : 0;
			int now = voiceOf(t);
			if (now != kSampleVoice && place == familyPlaceOfVoice(now))
				return;
			char buf[40];
			std::snprintf(buf, sizeof(buf), "%s FAMILY", names[t]);
			keepGesture(gesture, buf);
			rememberVoice(t, now);
			int sf = familyAt(place);
			int to = familyVoice(sf, familyMemory[t][sf]);
			param[trackParam(t, TP_VOICE)] = static_cast<float>(to);
			settleVoice(t, now, to);
			sayVoice(names[t], to);
			paramsChanged = true;
			return;
		}
		// The page GEN (the machine's).
		if (ref >= kEditGen && ref < kEditScale) {
			genSet(ref - kEditGen, v, gesture);
			return;
		}
		if (ref < kEditExtra || ref >= kEditRefs)
			return;
		int t = (ref - kEditExtra) / EX_COUNT, x = (ref - kEditExtra) % EX_COUNT;
		const Track& tr = trackData(t);
		int n = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
		char buf[40];
		std::snprintf(buf, sizeof(buf), "%s %s", names[t], x == EX_LENGTH ? "length" : x == EX_PULSES ? "euclid" : x == EX_ROTATE ? "rotation" : x == EX_EMODE ? "ENERGY mode" : "euclid");
		keepGesture(gesture, buf);
		if (x == EX_LENGTH)
			euclidOf(t, tr.pulses, tr.rotate, n);
		else if (x == EX_PULSES)
			euclidOf(t, n, tr.rotate, tr.length);
		else if (x == EX_ROTATE)
			euclidOf(t, tr.pulses, n, tr.length);
		else
			setTrackSetting(t, x, n);
	}
	/// The locks the panel edits (EditorLink::lockStep `key`): ref `ref`
	/// locked to `v` (or off) on step key % 256 of track key / 256, or in the
	/// alternate sound of that track (kAltLock). False: `ref` is no sound of
	/// that track (the caller sets it as usual).
	/// (28/12) The insert of a track from the panel while one step is edited: MIX and the main settings are the
	/// locks of the Push's steps held (insLockTurn); they moved on every step. The effect chosen from there, when
	/// the slot was empty or had it: heard on this step only (MIX 0, locked at 100 here).
	void insertStepAsk(const core::EditAsk& e) {
		const int t = e.b / 256, i = e.b % 256, slot = core::editInsSlot(e.a);
		if (e.b < 0 || t >= kTracks || i >= kSteps || !std::isfinite(e.v))
			return;
		const bool slotB = core::editInsSecond(e.a), off = e.op == core::EA_UNLOCK;
		core::InsertState& st = engine.trackIns[t].s;
		Step& s = trackData(t).steps[i];
		if (slot == -3) {
			const int fx = static_cast<int>(std::lround(e.v));
			if (off || slotB || fx <= core::IFX_NONE || fx >= core::IFX_COUNT)
				return;
			const bool here = st.fx == core::IFX_NONE || st.fx == fx;
			keepGesture(e.gesture, "insert of a step");
			if (here && !s.setLock(LK_INSDOSE, core::nativeStore(0.f, 1.f, 0.f, 1.f))) {
				sayFull(i);
				return;
			}
			if (st.fx != fx)
				clearAppInsert(t, false);
			st.fx = static_cast<uint8_t>(fx);
			if (here)
				st.mix = 0.f;
			guide.say(here ? "STEP %d: %s, on it only" : "STEP %d: %s, on every step", i + 1, core::insertSpec(fx).name);
			return;
		}
		int k = slot == -2 ? (slotB ? LK_INSBDOSE : LK_INSDOSE) : -1;
		const int fx = slotB ? st.fx2 : st.fx;
		for (int m = 0; m < core::kInsertMain && slot >= 0 && fx != core::IFX_NONE; m++)
			if (core::insertSpec(fx).main[m] == slot && !core::insertSpec(fx).p[slot].steps)
				k = (slotB ? LK_INSB4 : LK_INS4) + m;
		if (k < 0)
			return;
		if (off) {
			if (!s.hasLock(k))
				return;
			char what[40];
			std::snprintf(what, sizeof(what), "lock of step %d off", i + 1);
			keep(what);
			s.clearLock(k);
			return;
		}
		keepGesture(e.gesture, "lock of a step");
		if (!s.setLock(k, storeLock(t, k, e.v)))
			sayFull(i);
	}
	bool editorLock(int key, int ref, float v, bool off, int gesture) {
		int t = key / 256, i = key % 256, k = soundIndex(ref);
		if (key < 0 || t >= kTracks || (i >= kSteps && i != kAltLock))
			return false;
		if (i < kSteps && ref == kEditDirt + t * DI_COUNT + DI_FOLD)  // the fold's amount, after the sound params
			k = LK_FOLD;
		else if (k < 0 || k >= kLockParams || soundTrack(ref) != t)
			return false;
		const ParamDef& d = patternLockDef(k);
		v = clampF(std::isfinite(v) ? v : d.def, d.min, d.max);
		if (d.stepped)
			v = static_cast<float>(std::lround(v));
		if (k == TP_TUNE)
			v = tuneSnap(t, v);  // a track in Core's key: a degree of it
		if (i == kAltLock) {
			bool has = (engine.altMask[t] >> k) & 1ull;
			if (off) {
				if (!has)
					return true;
				keep("alternate sound");
				engine.altMask[t] &= ~(1ull << k);
				return true;
			}
			keepGesture(gesture, "alternate sound");
			engine.alt[t][k] = v;
			engine.altMask[t] |= 1ull << k;
			return true;
		}
		Step& s = trackData(t).steps[i];
		if (off) {
			if (!s.hasLock(k))
				return true;
			char what[40];
			std::snprintf(what, sizeof(what), "lock of step %d off", i + 1);
			keep(what);
			s.clearLock(k);
			return true;
		}
		keepGesture(gesture, "lock of a step");
		if (!s.setLock(k, storeLock(t, k, v)))
			sayFull(i);
		return true;
	}
	void editorAsk(const core::EditAsk& e) {
#ifdef PUSHRACK_APP
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
#endif
			case core::EA_SET: editorSet(e.a, e.v, e.gesture); break;
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_LOCK:
				if (core::isEditInsLock(e.a)) {
					insertStepAsk(e);
					break;
				}
				// Not a sound of the track whose locks are edited (the machine, a
				// sequencer setting, another track): set as usual.
				if (!editorLock(e.b, e.a, e.v, false, e.gesture))
					editorSet(e.a, e.v, e.gesture);
				break;
			case core::EA_UNLOCK:
				if (core::isEditInsLock(e.a))
					insertStepAsk(e);
				else
					editorLock(e.b, e.a, 0.f, true, e.gesture);
				break;
			case core::EA_INSERT: {
				// `b` = the editor's page: FX 2/5, 3/5 are the insert of track
				// `element` (no POSITION there), any other the master bus's.
				bool onTrack = e.b == DP_TINSERT || e.b == DP_TINSERT2;
				int t = clampInt(e.element, 0, kTracks - 1);
				core::Insert& ins = onTrack ? engine.trackIns[t] : engine.ins;
				uint8_t was = ins.s.fx;
				core::InsertState next = ins.s;
				if ((onTrack && e.a == -1) || !core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				if (onTrack && next.fx != ins.s.fx)
					clearAppInsert(t, false);
				if (onTrack && next.fx2 != ins.s.fx2)
					clearAppInsert(t, true);
				ins.s = next;
				if (ins.s.fx != was)
					insSay(onTrack ? t : -1);
				break;
			}
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				keepGesture(e.gesture, "MOD amount");
				mod.a.amount[e.a] = clampF(std::isfinite(e.v) ? e.v : core::kModAmountDefault, -1.f, 1.f);
				paramsChanged = true;  // the amounts are Rack params
				break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				int i = clampInt(e.b, 0, kPatterns - 1);
				switch (e.a) {
					case core::SC_GO: selectPattern(i); break;
					case core::SC_NOW: jumpPattern(i); break;
					case core::SC_STORE: storeScene(i); break;
					case core::SC_HOLD: holdScene(i); break;
					case core::SC_CLEAR: clearScene(i); break;
					case core::SC_COPY: copyScene(i); break;
					case core::SC_CHAIN: chainAsk(i, e.element >= 0 && e.element < kPatterns ? e.element : -1); break;  // (2026-11-04)
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			default: break;
		}
	}
	/// A button of the panel's editor (PanelAction): what the Push button does.
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp).
	void appMore(appcore::MoreList& o) {
		o.kinds(PA_MUTATE_KIND, kMutKinds, kMutKindNames);
		o.list("AUTOFILL", "Every", 0, kAutoFills, kAutoFillNames, 0, [this] { return autoFill; }).words = [](float v) {
			const int i = clampInt(static_cast<int>(std::lround(v)), 0, kAutoFills - 1);
			return i ? std::to_string(kAutoFillEvery[i]) + (autoFillLong(i) ? " BARS, A BAR" : " BARS, A BEAT") : std::string("OFF");
		};
		// Track switches share the existing sync bits. Files are selected by their
		// library position only in the UI. The session still keeps their path.
		const int before = o.element;
		for (int t = 0; t < kTracks; ++t) {
			o.element = t;
			o.toggle(o.of("holdsync"), "Hold Sync", 1 + t, false, [this, t] { return shown.syncFlags[t].load() & 1; });
			static const char* const modes[] = {"OFF", "VARISPEED", "STRETCH"};
			o.list(o.of("samplesync"), "Sample Sync", 1 + kTracks + t, 3, modes, 0, [this, t] {
				const int f = shown.syncFlags[t].load();
				return !(f & 2) ? 0 : f & 4 ? 2 : 1;
			});
			auto entry = [this, t] { return samples.pool.at(shown.fileId[t].load(std::memory_order_acquire)); };
			o.add(o.of("file"), "Sample", -1.f, 32767.f, -1.f, true, [this, t, entry] {
				const SampleEntry* e = entry();
				const SampleLibrary* l = samples.lib();
				const int g = shown.fileGroup[t].load();
				const int i = e ? e->libIndex.load() : -1;
				return e && l && i >= 0 && i < l->count(g) && l->at(g, i).path == e->path ? float(i) : -1.f;
			}, [this, t, link = o.link](float v) {
				const int i = int(std::lround(v)), g = shown.fileGroup[t].load();
				const SampleLibrary* l = samples.lib();
				if (link && i == -1 && shown.fileId[t].load() >= 0)
					link->act(appcore::kMoreAct + 1 + 2 * kTracks + t, -1);
				else if (link && l && i >= 0 && i < l->count(g) && i <= 32767)
					link->act(appcore::kMoreAct + 1 + 2 * kTracks + t, (g << 16) | i);
			}).words = [this, t, entry](float v) -> std::string {
				const int i = int(std::lround(v)), g = shown.fileGroup[t].load();
				const SampleEntry* e = entry();
				if (i == -1) return e ? e->name : "";
				if (i == -4) return (shown.syncFlags[t].load() & 8) ? "1" : "0";
				// Status for the page, including files loaded outside this folder.
				if (i == -2) return std::to_string(e ? e->nslices : 0) + "," + std::to_string(e && e->bpm > 0.f);
				const SampleLibrary* l = samples.lib();
				if (!l) samples.scanWanted.store(true);
				const int n = l && g != SF_NONE ? std::min(32768, l->count(g)) : 0;
				if (i == -3) return std::to_string(n);
				return i >= 0 && i < n ? l->at(g, i).stem : "";
			};
		}
		o.element = before;
	}
	void appMoreSet(int k, float v) {
		if (k == 0)
			setAutoFill(static_cast<int>(std::lround(v)));
		else if (k > 0 && k <= 2 * kTracks) {
			const int t = (k - 1) % kTracks, mode = int(std::lround(v));
			keepGesture(G_PANEL + 64 + k, k <= kTracks ? "Hold Sync" : "Sample Sync");
			if (k <= kTracks) engine.holdSync[t] = mode != 0;
			else {
				engine.sampleSync[t] = mode != 0;
				engine.syncStretch[t] = mode == 2;
			}
			paramsChanged = true;
		}
	}
#endif
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		const int file = a - appcore::kMoreAct - 1 - 2 * kTracks;
		if (file >= 0 && file < kTracks) {
			pageSerial[file] = turnSerial[file] = 0;
			if (arg == -1) {
				if (trackSample(file)) {
					sampleLoad(file, engine.sampleId[file]);
					soundHit(file);
				}
				return;
			}
			const int g = arg >> 16, i = arg & 65535;
			if (samples.lib() && i < samples.lib()->count(g))
				pageSerial[file] = sampleAsk(file, SP_LOAD, g, i);
			return;
		}
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		switch (a) {
			case PA_DOUBLE: doublePattern(); break;
			case PA_QUANTIZE: quantizeTrack(clampInt(arg, 0, kTracks - 1)); break;
			case PA_KIT:
				if (arg >= 0 && arg < 2 * kKits) {
					browseKit(arg % kKits, arg < kKits);  // (v9 gen browse) GEN's style with it
					paramsChanged = true;
					guide.say("KIT %s%s", kitName(arg % kKits), arg < kKits ? "" : " (sound)");
				}
				break;
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_TRACK_CLEAR: clearTrack(arg); break;
			case PA_TRACK_COPY: copyTrack(arg / kTracks, arg % kTracks); break;
			case PA_GEN_ONE: genPress(-1, arg); break;
			case PA_GEN: genPress(arg >= 0 && arg < kGenStyles ? arg : -1); break;
			case PA_MUTATE: mutatePress(); break;
			case PA_GEN_KEEP: genKeepToggle(arg); break;
			case PA_ANCHOR: anchorBack(); break;
			case PA_MUTATE_KIND: mutateKind(clampInt(arg, 0, kMutKinds - 1)); break;
			default: break;
		}
	}
	/// What the panel's editor shows: every value by its ref, what the Push
	/// shows (the option "follow the Push"), the state of the buttons, the
	/// locks the panel edits.
	void publishEditor() {
		for (int id = 0; id < kParams; id++)
			editor.show(id, param[id]);
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = trackData(t);
			editor.show(editExtraRef(t, EX_LENGTH), tr.length);
			editor.show(editExtraRef(t, EX_PULSES), tr.pulses);
			editor.show(editExtraRef(t, EX_ROTATE), tr.rotate);
			for (int x = EX_EMODE; x < EX_COUNT; x++)
				editor.show(editExtraRef(t, x), static_cast<float>(trackSetting(t, x)));
		}
		for (int g = 0; g < GC_COUNT; g++)
			editor.show(kEditGen + g, genValue(g));
		for (int t = 0; t < kTracks; t++)
			editor.show(kEditScale + t, scaleOn(t) ? 1.f : 0.f);
		for (int t = 0; t < kTracks; t++) {
			const int ref = kEditLane + t * LC_COUNT;
			editor.show(ref + LC_KEEP, gen.kept(t) ? 1.f : 0.f);
			editor.show(ref + LC_DENSITY, gen.lane[t].density);
			editor.show(ref + LC_LIBERTY, gen.lane[t].liberty);
			editor.show(ref + LC_TARGET, gen.lane[t].target);
		}
		editor.show(kEditAutoStore, autoStore ? 1.f : 0.f);
		// (2026-11-04) The chain: of each scene (the panel's scenes), of the one that plays (PAS:CHAIN).
		for (int p = 0; p < kPatterns; p++)
			editor.showChain(p, chain.next(p));
		editor.show(kEditChainNext, static_cast<float>(chain.next(engine.current) + 1));
		editor.show(kEditChainTimes, static_cast<float>(chain.times(engine.current)));
		editor.show(kEditFillLatch, fillLatch ? 1.f : 0.f);  // (final)
		editor.show(kEditMuteTail, opt(FO_TAIL) ? 1.f : 0.f);  // (corr2 rythme, R2)
		for (int t = 0; t < kTracks; t++) {  // (lot1512 son, 3)
			editor.show(kEditKLen + t, kickLenOf(t));
			editor.show(kEditKClick + t, kickClickOf(t));
			editor.show(kEditVTone + t, velToneOf(t));  // (lot 25)
		}
		editor.show(kEditKBass, kickBass ? 1.f : 0.f);  // (lot1512 son, 4)
		for (int t = 0; t < kTracks; t++)  // (reanalyse 4, manques)
			editor.show(kEditSpeed + t, static_cast<float>(trackData(t).speed));
		for (int t = 0; t < kTracks; t++)  // (2026-11-23, v1 drives)
			editor.show(kEditDType + t, static_cast<float>(driveType(t)));
		for (int t = 0; t < kTracks; t++)  // (v3 couches)
			for (int k = 0; k < LY_COUNT; k++)
				editor.show(kEditLayer + t * LY_COUNT + k, layerValue(t, k));
		for (int t = 0; t < kTracks; t++)  // (29/12)
			for (int k = 0; k < DI_COUNT; k++)
				editor.show(kEditDirt + t * DI_COUNT + k, dirtValue(t, k));
		for (int i = 0; i < kSpaceDetails; i++)
			editor.show(kEditSpace + i, engine.space[i]);
		for (int t = 0; t < kTracks; t++)
			editor.show(kEditFamily + t, static_cast<float>(voiceOf(t) == kSampleVoice ? familyPlace(pageSampleFamily(t)) : familyPlaceOfVoice(voiceOf(t))));
		// (2026-11-05) FX 4/4 DYN.
		editor.show(kEditDynSec, static_cast<float>(dynSection));
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; k < DS_COUNT; k++)
				editor.show(kEditDyn + t * DS_COUNT + k, dynValue(t, k));
		for (int k = 0; k < GS_COUNT; k++)
			editor.show(kEditDynGlue + k, dynValue(-1, kGlueCode + k));
		editor.showAction(PA_GEN, genWaiting ? 1 : 0);
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(track, std::memory_order_relaxed);
		editor.showAction(PA_KIT, kit < 0 ? -1 : kit + (kitWithPattern ? 0 : kKits));
		int key = editor.lockPass(0, -1), t = key / 256, i = key % 256, n = 0;
		if (key >= 0 && t < kTracks && i < kSteps) {
			const Step& s = trackData(t).steps[i];
			for (int l = 0; l < s.nlocks && n < core::kEditLocksMax; l++)
				if (const int ref = editLockRef(t, s.lock[l].id); ref >= 0)
					editor.showLock(n++, ref, s.lockValue(s.lock[l].id, lockBase(t, s.lock[l].id)), core::nativeMark(s.lock[l].value));
			editor.showLocksEnd(key, n);
		}
		else if (key >= 0 && t < kTracks && i == kAltLock) {
			for (int k = 0; k < kLockParams && n < core::kEditLocksMax; k++)
				if ((engine.altMask[t] >> k) & 1ull)
					editor.showLock(n++, soundParam(t, k), engine.alt[t][k]);
			editor.showLocksEnd(key, n);
		}
		else
			editor.showLocksEnd(-1, 0);
		// (28/12) Those of the hit that sounds, on the track the panel shows: they hold until its next hit.
		editor.lockPass(1, -1);
		n = 0;
		if (const int on = editor.panelElement.load(std::memory_order_relaxed); ctx.running && on >= 0 && on < kTracks)
			for (int k = 0; k < kPatternLockIds && n < core::kEditLocksMax && engine.voice[on].lockMask >> k; k++)
				if ((engine.voice[on].lockMask >> k) & 1ull)
					if (const int ref = editLockRef(on, k); ref >= 0)
						editor.showLock(n++, ref, engine.voice[on].lock[k]);
		editor.showLocksEnd(-1, n);
	}
	/// The editor's ref of lock `id` (Step::lock) of track `t`, -1 = no cell of its own.
	int editLockRef(int t, int id) const {
		if (id < kLockParams)
			return soundParam(t, id);
		if (id == LK_FOLD)
			return kEditDirt + t * DI_COUNT + DI_FOLD;
		if (!isInsertLock(id))
			return -1;
		const bool b = isInsertLockB(id);  // (28/12) the insert of the track
		const core::InsertState& is = engine.trackIns[t].s;
		const int fx = b ? is.fx2 : is.fx, main = id - (b ? LK_INSB4 : LK_INS4);
		const int slot = main < 0 ? -2 : fx != core::IFX_NONE ? core::insertSpec(fx).main[main] : -1;
		return slot == -1 ? -1 : core::editInsLock(t, b, slot);
	}

	// --- the assignable jacks: MOD 3/4 CV IN, 4/4 CV OUT (core/ModIn.hpp) ------------------
	/// An entry of Undo before the target of MOD n (slot 0..3) or the source of
	/// CV OUT n (4..5) changes.
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (mod.gestureKeep())
				keep("MOD routes");
			return;
		}
		if (slot < core::kModIns)
			keep(slot == 0 ? "MOD 1 target" : slot == 1 ? "MOD 2 target" : slot == 2 ? "MOD 3 target" : "MOD 4 target");
		else
			keep(slot == core::kModIns ? "CV OUT 1 source" : "CV OUT 2 source");
	}
	/// The encoders of CV IN (1-4 the targets, 5-8 the amounts, Shift = fine)
	/// and of CV OUT (1-2 the sources).
	void modEncoder(int i, int delta) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (devPage == DP_CVIN) {
			if (i < core::kModIns) {
				keepGesture(G_MOD + i, "MOD target");
				mod.turnTarget(i, delta, t, ctx.shift);
				mod.assignedText(i, t, msg, sizeof(msg));
				guide.say("%s", msg);
			}
			else {
				keepGesture(G_MOD + i, "MOD amount");
				mod.turnAmount(i - core::kModIns, delta, ctx.shift);
			}
			return;
		}
		if (i < core::kCvOuts) {
			keepGesture(G_MOD + 8 + i, "CV OUT source");
			mod.turnSource(i, delta, t, ctx.shift);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			guide.say("%s", msg);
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
		guide.say("%s", msg);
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
		mod.applyAsk(slot, index, modTable());
	}
	/// The insert's menu on the panel (UI thread, core::Insert::askEffect),
	/// taken here on the audio thread, with its entry of Undo.
	void takeInsertAsk() {
		int f;
		if (engine.ins.takeAsk(f) && (f != engine.ins.s.fx || engine.ins.diced())) {
			keep("insert");
			engine.ins.s.fx = static_cast<uint8_t>(f);
			engine.ins.diceNow();
			insSay(-1);
		}
		// The tracks' (the editor's FX tab, a strip's waveform).
		for (int t = 0; t < kTracks; t++) {
			core::Insert& ti = engine.trackIns[t];
			if (!ti.takeAsk(f) || (f == ti.s.fx && !ti.diced()))
				continue;
			keep("track insert");
			const int old = ti.s.fx, oldB = ti.s.fx2;
			ti.s.fx = static_cast<uint8_t>(f);
			ti.diceNow();
			if (old != ti.s.fx)
				clearAppInsert(t, false);
			if (oldB != ti.s.fx2)
				clearAppInsert(t, true);
			insSay(t);
		}
	}
	/// An encoder of FX 2/5 TRK INSERT or 3/5 TRK INSERT 2 (the selected
	/// track's: no POSITION), of 4/5 MST INSERT or 5/5 MST INSERT 2 (the master bus's).
	void insertEncoder(int e, int delta) {
		bool onTrack = trackInsPage();
		core::Insert& ins = insShown();
		int sub = insSub();
		if (core::insertSlotOf(ins.s, sub, e, !onTrack) == core::kInsertNothing)
			return;
		int id = onTrack ? G_TRKINS + (track * 2 + sub) * push::kEncoders + e : G_PAGE + devPage * push::kEncoders + e;
		keepGesture(id, core::insertNameOf(ins.s, sub, e, !onTrack));
		uint8_t was = ins.s.fx;
		core::insertTurn(ins.s, sub, e, delta, ctx.shift, !onTrack);
		if (onTrack && ctx.shift && sub == 0 && e == 2) {
			char say[40];
			core::insertSlotText(ins.s, say, sizeof(say));
			guide.say("T%d %s", track + 1, say);
		}
		if (ins.s.fx != was)
			insSay(onTrack ? track : -1);
	}
	/// What encoder `e` turns now, as the MOD table names it, for LEARN: on a
	/// tab, its control (a sound param of the selected track = "the track
	/// chosen", kModChosen + its index); on page 1 the same; in Track (the
	/// console) and with Shift (a control across the eight tracks) the track of
	/// the encoder itself. -1 = nothing to learn (a step's attributes, LENGTH).
	/// (2026-11-13, ultime v2_a) The ref of MST INSERT encoder 4-8 (`m` 0..4) for
	/// the master insert's effect chosen, -1 when it has nothing there.
	int busMainRef(int m) const {
		int fx = engine.ins.s.fx;
		int k = m >= 0 && m < core::kInsertMain ? core::insertSpec(fx).main[m] : -1;
		int place = core::insertModPlace(fx, k);
		return place < 0 ? -1 : kExtRef + XV_BUS + place;
	}
	int learnRef(int e) const {
		if (paged() && devPage != 1) {
			int id = device::pageControl(*this, e);
			if (device::sendOfCode(id) >= 0)  // (ultime) "*:SEND A"
				return kExtChosen + device::sendOfCode(id);
			if (trackInsPage() && insSub() == 0) {  // (ultime) the track's insert: its dose, its main settings
				// (lot 0812F, insertb) SLOT B shown: B's (its effect there).
				const core::InsertState& st = engine.trackIns[track].s;
				if (st.edit) {
					if (st.fx2 == core::IFX_NONE)
						return -1;
					if (e == 1)
						return kExtRef + XV_DOSEB + track;
					if (e >= 3 && core::insertSlotOf(st, 0, e, false) != core::kInsertNothing)
						return kExtRef + XV_INSB + track * core::kInsertMain + (e - 3);
					return -1;
				}
				if (e == 1)
					return kLiveDose + track;
				if (e >= 3 && core::insertSlotOf(st, 0, e, false) != core::kInsertNothing)
					return kExtRef + XV_INS + track * core::kInsertMain + (e - 3);
				return -1;
			}
			return id >= 0 && id < kModChosen + kSoundParams ? id : -1;
		}
		if (heldAttrs())
			return -1;
		if (ctx.shift && !held && altHeld < 0 && !paged())
			return trackParam(e, mode == MODE_MIX ? TP_PAN : consoleKind);
		if (mode == MODE_MIX && !paged())
			return trackParam(e, TP_LEVEL);
		int k = paged() ? pageOneParam(e) : encoderParam(e);
		return k < 0 || k == kEncLength || k == kEncFamily ? -1 : kModChosen + k;
	}
	/// A MOD target's ref onto an index of the params: "the track chosen"
	/// follows the selected track.
	int modResolve(int ref) const {
		if (ref >= kModChosen && ref < kModChosen + kSoundParams)
			return soundParam(track, ref - kModChosen);
		if (ref >= kExtChosen && ref < kExtChosen + 2)  // (ultime) the sends of the track chosen
			return kParams + (ref == kExtChosen ? XV_SENDA : XV_SENDB) + track;
		if (ref >= kExtRef && ref < kExtRef + kModExt)
			return kParams + (ref - kExtRef);
		if (ref >= kLiveDose && ref < kLiveDose + kTracks)
			return kParams + XV_DOSE + (ref - kLiveDose);
		return ref;
	}
	/// (ultime) A ref of "the track chosen" as the ref of that track's own
	/// setting (MOD by gesture learns the track's, not "*").
	int trackRefOf(int ref) const {
		if (ref >= kExtChosen && ref < kExtChosen + 2)
			return kExtRef + (ref == kExtChosen ? XV_SENDA : XV_SENDB) + track;
		return ref >= kModChosen && ref < kModChosen + kSoundParams ? modResolve(ref) : ref;
	}
	/// (ultime) ModExt value `i` as the state holds it (no MOD): the sends of
	/// FX 4/5 DYN, the dose and main settings of the track's insert.
	float extNow(int i) const {
		if (i >= XV_SENDA && i < XV_SENDA + kTracks)
			return engine.dyn.t[i - XV_SENDA][DS_SENDA];
		if (i >= XV_SENDB && i < XV_SENDB + kTracks)
			return engine.dyn.t[i - XV_SENDB][DS_SENDB];
		if (i >= XV_DOSE && i < XV_DOSE + kTracks)
			return engine.trackIns[i - XV_DOSE].s.mix;
		if (i >= XV_INS && i < XV_BUS) {
			int t = (i - XV_INS) / core::kInsertMain, n = (i - XV_INS) % core::kInsertMain;
			const core::InsertState& st = engine.trackIns[t].s;
			const core::InsertSpec& sp = core::insertSpec(st.fx);
			int m = sp.main[n];
			return m >= 0 && m < sp.count && !sp.p[m].steps ? st.p[st.fx][m] : 0.f;
		}
		if (i >= XV_BUS && i < XV_DOSEB)  // (2026-11-13, ultime v2_a) the master insert's main settings
			return core::insertModValue(engine.ins.s, i - XV_BUS);
		if (i >= XV_DOSEB && i < XV_INSB)  // (lot 0812F, insertb) SLOT B's dose and main settings
			return engine.trackIns[i - XV_DOSEB].s.mix2;
		if (i >= XV_INSB && i < kModExt) {
			int t = (i - XV_INSB) / core::kInsertMain, m = insSlotMain(t, 1, (i - XV_INSB) % core::kInsertMain);
			return m >= 0 ? engine.trackIns[t].s.p[engine.trackIns[t].s.fx2][m] : 0.f;
		}
		return 0.f;
	}
	/// Index `idx` of what plays: a param of `p`, or a ModExt value.
	float valueAt(const float* p, int idx) const {
		if (idx >= 0 && idx < kParams)
			return p[idx];
		if (idx >= kParams && idx < kModValues)
			return p == played && extLive ? played[idx] : extNow(idx - kParams);
		return 0.f;
	}
	/// (2026-11-05) The track of setting `i` of the table ("3": track 3), the
	/// track chosen for "*" and the machine's own.
	int routeTrack(const core::ModTable& mt, int i) const {
		const char* pre = mt.valid(i) ? mt.t[i].prefix : "";
		return pre[0] >= '1' && pre[0] <= '0' + kTracks && !pre[1] ? pre[0] - '1' : track;
	}
	/// played = param + the MOD jacks; ENERGY and MORPH, which the sequencer
	/// reads outside the engine, as they play too.
	bool extLive = false;  // (relecture) a jack or a route aims at a ModExt value: else they are not copied, nor read (Engine::ext)
	bool extAimed() {
		const core::ModTable& mt = modTable();
		auto past = [&](int target) { return mt.valid(target) && modResolve(mt.t[target].ref) >= kParams; };
		for (int s = 0; s < core::kModIns; s++)
			if (mod.active(s) && past(mod.a.target[s]))
				return true;
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r) && past(mod.a.route[r].target))
				return true;
		return false;
	}
	void modPlay() {
		std::memcpy(played, param, sizeof(param));
		extLive = extAimed();
		if (extLive) {
			for (int i = 0; i < XV_BUS; i++)  // (ultime) the sends, the inserts' dose and settings
				played[kParams + i] = extNow(i);
			// (v2_a) the master insert's table: the effect chosen's places, the rest 0.
			std::memset(played + kParams + XV_BUS, 0, sizeof(float) * core::kInsertModCount);
			int places[core::kInsertMain];
			int n = core::insertModPlaces(engine.ins.s, places);
			for (int k = 0; k < n; k++)
				played[kParams + XV_BUS + places[k]] = core::insertModValue(engine.ins.s, places[k]);
			for (int i = XV_DOSEB; i < kModExt; i++)  // (lot 0812F, insertb) SLOT B's dose and settings
				played[kParams + i] = extNow(i);
		}
		// (2026-11-05) The routes of MOD: the LFO of the track the setting is
		// on (the track chosen for the machine's own), kept running.
		const core::ModTable& mt = modTable();
		for (int t = 0; t < kTracks; t++)
			engine.lfoWanted[t] = false;
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r) && mod.a.route[r].source == core::MSRC_LFO)
				engine.lfoWanted[routeTrack(mt, mod.a.route[r].target)] = true;
		auto source = [this, &mt](int src, int target) { return src == core::MSRC_PRESS ? mod.pressNow : engine.voice[routeTrack(mt, target)].fx.lfoRaw; };
		mod.apply(mt, played, [this](int ref) { return modResolve(ref); }, source);
		// (r1, G1) VOICE's jacks and routes on its span of before (up to SAMPLE):
		// `played` was `param` before apply().
		for (int t = 0; t < kTracks; t++) {
			int id = trackParam(t, TP_VOICE);
			core::modOldSpan(mod, mt, played, id, param[id], static_cast<float>(kSampleVoice), source);
			// (lot2012 restes) The filter's type on its span of before (OFF..VOWEL):
			// the kinds past VOWEL are chosen by hand or by a lock.
			id = soundParam(t, soundFx(TF_FTYPE));
			core::modOldSpan(mod, mt, played, id, param[id], static_cast<float>(kFilterKindsOld - 1), source);
		}
		// (final) FILL as setContext() says it: the FILL latched and the rack
		// FILL too (they were lost here while a jack acted).
		sequencerReads(played);
		modPlays++;
	}
	/// The two CV OUT after a sample: the sources chosen, from what played.
	void modOut(const foret::Engine::Out& o, const float* p) {
		int ms = static_cast<int>(engine.sampleRate * 1e-3f);
		if (o.hit[track] > 0.f)
			trigLeft = ms;
		{  // (corr flux F16)
			const int vt = mod.src.velFrom < 0 ? 0 : (mod.src.velFrom >= kTracks ? kTracks - 1 : mod.src.velFrom);
			if (o.hit[vt] > 0.f) {
				modVelHits++;
				modVelVel = engine.voice[vt].velocity;
				modVelPitch = 4.f * ((((engine.scaleMask >> vt) & 1u) ? engine.voice[vt].controls.tune : engine.voice[vt].value(p, vt, TP_TUNE)) - 0.5f);  // (corr2 flux F2)
			}
		}
		for (int t = 0; t < kTracks; t++)
			if (o.hit[t] >= 0.01f + kAccentHit - 1e-4f)
				accentLeft = ms;
		cvFrame.lfo = engine.voice[track].fx.lfoOut;
		cvFrame.energy = engine.energy;
		float m = engine.lastTick >= 0 ? engine.morphAt(engine.lastTick / kTicksPerStep) : 1.f;
		cvFrame.morph = m < 1.f ? m : 0.f;
		cvFrame.natural[CVN_KICK] = engine.kickEnv;
		cvFrame.natural[CVN_TRIG] = trigLeft > 0 ? 1.f : 0.f;
		cvFrame.natural[CVN_ACCENT] = accentLeft > 0 ? 1.f : 0.f;
		cvFrame.natural[CVN_ENV] = clampF(engine.voice[track].meter / kTrackVolts, 0.f, 1.f);
		if (trigLeft > 0)
			trigLeft--;
		if (accentLeft > 0)
			accentLeft--;
		for (int k = 0; k < core::kCvOuts; k++)
			cvOut[k] = mod.outVolts[k] = mod.cvVolts(k, modTable(), cvFrame, [&](int ref) { return valueAt(p, modResolve(ref)); });
	}

	// --- audio -----------------------------------------------------------------------------
	void setSampleRate(float sr) {
		engine.sampleRate = sr;
		if (sr != engine.ins.sr && sr > 1000.f) {
			engine.ins.setSampleRate(sr);  // a change of rate only (the module calls this every sample)
			for (core::Insert& ti : engine.trackIns)
				ti.setSampleRate(sr);
		}
	}

	bool engineFrozen = false;  // (freeze, 22/11) set by the module at each sample
	foret::Engine::Out process(const bool* individual, const Context& c, bool voiceOn = true) {
		setContext(c);
		muteClock++;  // (corr rythme, C14)
		if (askTrack.load(std::memory_order_relaxed) >= 0) {
			int t = askTrack.exchange(-1, std::memory_order_relaxed);
			if (t >= 0 && t < kTracks)
				selectTrack(t);
		}
		takePanelAsks();
		takeEditorAsks();  // the editor of the panel (core/Editor.hpp)
		takeModAsk();
		takeSampleAnswers();  // (2026-11-04) the files the UI thread read
		if (++sampleGcCount >= kSampleGcSamples) {
			sampleGcCount = 0;
			sampleGc();
		}
		// The MOD jacks: the sequencer (ENERGY, MORPH) and the engine read the
		// params with them, the knobs do not move. No jack acting: the params
		// themselves, as before.
		// (final) Once a sample, after the ticks (a tick may move the params: a
		// scene's sound); the ticks of this sample read ENERGY and MORPH as they
		// played at the sample before (setContext, modLive).
		mod.setJacks(modVolts, modWired, cvOutWired);
		bool modOn = mod.any();
		if (!modOn && modLive) {  // the last jack let go: the params themselves again
			modLive = false;
			for (int t = 0; t < kTracks; t++)
				engine.lfoWanted[t] = false;  // the LFOs the routes kept running are free
			setContext(c);
		}
		float dt = 1.f / engine.sampleRate;
		guide.advance(dt);
		voiceAdvance(dt);  // (final) VOICE / FAMILY turned with no finger on them
		undo.advance(dt);  // a gesture of an encoder ends after a second without a turn
		if (firstHeld >= 0)
			heldTime += dt;
		if (jeuTrack >= 0)
			jeuHeld += dt;
		if (sceneHeld >= 0)
			sceneTime += dt;
		if (c.running)
			rateClock.onSample(engine.sampleRate, c.bpm, [&](int64_t t) { machineTick(t, c); });
		else {
			rateClock.stop();
			if (wakeTo >= 0) {  // stopped: out of the silence now
				int w = wakeTo;
				wakeNow();
				selectPattern(w);
			}
			if (coreQueued) {  // stopped: what waited for the bar is taken now
				coreQueued = false;
				int p = engine.queued;
				engine.queued = -1;
				selectPattern(p);
			}
			rateClock.ask(rateAsked(), false);
		}
		if (!c.running && engine.lastTick >= 0) {
			engine.stop();
			engine.flushTails(true);  // (2026-11-17) Stop empties the filters and the inserts
		}
		if (stopAgain > 0 && --stopAgain == 0 && !c.running)
			engine.flushAll();  // (fix2) Stop again: the voices' tails, the echo and the reverb too
		ranLast = c.running;
		if (!c.running && genWaiting)  // stopped: no bar to wait for
			genApply();
		if (!c.running && mutWaiting)  // (ultime) the same for a MUTATE
			mutateLand();
		if (!c.running)
			landMutes();  // (final) stopped: the mutes asked land now
		if (finalAsk.load(std::memory_order_relaxed) >= 0) {  // (final) the panel's menu
			int bits = finalAsk.exchange(-1, std::memory_order_relaxed);
			if (bits >= 0)
				finalSet(bits);
		}
		const float* p = param;
		if (modOn) {
			modPlay();  // after the ticks: one may have moved the params (a scene's sound)
			modLive = true;
			p = played;
		}
		engine.scaleMask = scaleMask;
		levelHear();  // (r4) the ear after a GEN / MUTATE
		{  // (r4) the trim of the scene that plays (its gain computed when it moves)
			float d = engine.current >= 0 && engine.current < kPatterns ? sceneLevel.db[engine.current] : 0.f;
			if (d != sceneDbAt) {
				sceneDbAt = d;
				sceneGainAt = core::SceneLevel::gainOfDb(d);
			}
			engine.sceneGain = sceneGainAt;
		}
		engine.base = param;  // a MOD jack on the TUNE of a track in the key bends it freely
		engine.ext = modOn && extLive ? played + kParams : nullptr;  // (ultime) MOD on the sends and the inserts
		// (freeze, 22/11) FROZEN (core/MachineFreeze.hpp): the voices and the effects
		// are not computed, the module plays its tape; the sequencer above goes on.
		// (v10, perf) Asleep (core/Doze.hpp, as RACINE): the clock stopped, no hit
		// waiting, no hand roll, 1 s under -114 dBFS (sends and tracks too): the
		// samples not computed are that silence (v8: 3.5 to 5.2 % of a core for it).
		bool compute = !engineFrozen;
		if (compute) {
			bool busy = ctx.running || engine.fires.count > 0 || engine.pending.count > 0 || jeuOn() || record;
			for (int k = 0; k < core::kCvOuts; k++)
				busy = busy || cvOutWired[k];  // a CV OUT read (its LFO, its envelopes) keeps it awake
			compute = doze.run(busy, 1.f / engine.sampleRate);
		}
		foret::Engine::Out o = compute ? engine.process(p, individual, voiceOn) : foret::Engine::Out();
		{  // (lot1512 sounddesign) the eight tracks as the parts the followers hear (AMP from KICK...)
			static const char* const kParts[foret::kTracks] = {"TRACK 1", "TRACK 2", "TRACK 3", "TRACK 4", "TRACK 5", "TRACK 6", "TRACK 7", "TRACK 8"};
			mod.src.partCount = foret::kTracks;
			mod.src.partNames = kParts;
			for (int t = 0; t < foret::kTracks; t++)
				mod.src.part[t] = compute ? engine.partOut[t] : 0.f;
		}
		if (compute) {
			float m = std::max(std::fabs(o.left), std::fabs(o.right));
			m = std::max(m, std::max(std::max(std::fabs(o.sendAL), std::fabs(o.sendAR)), std::max(std::fabs(o.sendBL), std::fabs(o.sendBR))));
			m = std::max(m, std::max(std::max(std::fabs(o.sendCL), std::fabs(o.sendCR)), std::max(std::fabs(o.sendDL), std::fabs(o.sendDR))));
			for (int t = 0; t < kTracks; t++)
				m = std::max(m, std::fabs(o.track[t]));
			doze.heard(m, 1.f / engine.sampleRate);
		}
		genLevel.setRate(engine.sampleRate);
		genLevel.context = static_cast<uint64_t>(engine.current & 0xFF) | (static_cast<uint64_t>(muteBits()) << 8) |
		                   (static_cast<uint64_t>(engine.solo) << 16) | (engine.fillHand ? 1ull << 24 : 0ull) | (ctx.running ? 1ull << 25 : 0ull) |
		                   (static_cast<uint64_t>(std::lround(param[P_ENERGY] * 1000.f)) << 32);
		uint8_t shut = 0;  // (relecture) the tracks GEN SOUND matches that cannot be heard now
		if (genLevel.plainOn)
			for (int t = 0; t < kTracks; t++)
				if (engine.notesOff || !engine.audible(t))
					shut = static_cast<uint8_t>(shut | (1u << t));
		if (!engineFrozen && genLevel.feed(o.track, o.trackK, o.hit, o.left, o.right, param, compute ? engine.mixNow : 0.0, shut))
			paramsChanged = true;  // (2026-11-17) GEN's level match wrote a LEVEL
		if (crestArm && !genLevel.mixOn)
			crestWatch();  // (corr rythme, C3)
		kickOut.store(engine.kickEnv, std::memory_order_relaxed);
		modOut(o, p);
		if (++publishCount >= 64) {
			publishCount = 0;
			publish();
		}
		return o;
	}

	/// What the panel draws.
	void publish() {
		const std::memory_order r = std::memory_order_relaxed;
		mod.publish();  // the labels under the jacks
		liveSet.publish();
		engine.ins.publish();  // the insert's name
		for (core::Insert& ti : engine.trackIns)
			ti.publish();  // the tracks' (the editor, the strips)
		shown.track.store(track, r);
#ifdef PUSHRACK_APP
		for (int t = 0; t < kTracks; ++t) {
			const int v = voiceOf(t);
			const int sf = engine.sampleId[t] >= 0 || v == kSampleVoice ? pageSampleFamily(t) : SF_NONE;
			const int group = v == kSampleVoice ? sf : voiceSoundFamily(v);
			shown.fileGroup[t].store(group, r);
			shown.fileId[t].store(group == sf ? engine.sampleId[t] : -1, std::memory_order_release);
			shown.syncFlags[t].store(syncOf(t) | (engine.sampleId[t] >= 0 ? 8 : 0), r);
		}
#endif
		shown.mode.store(mode, r);
		shown.scaleMask.store(scaleMask, r);
		shown.dynSection.store(dynSection, r);
		shown.key.store(Shown::packKey(engine.key), r);
		shown.pattern.store(engine.current, r);
		shown.queued.store(engine.queued, r);
		shown.page.store(page, r);
		shown.held.store(firstHeld, r);
		shown.morph.store(engine.lastTick >= 0 ? engine.morphAt(engine.lastTick / kTicksPerStep) : 1.f, r);
		const Track& tr = trackData(track);
		shown.length.store(tr.length, r);
		shown.playStep.store(ctx.running ? engine.playingStep[track] : -1, r);
		for (int i = 0; i < kSteps; i++) {
			const Step& s = tr.steps[i];
			uint8_t v = !s.on ? 0 : s.vel >= 110 ? 3 : s.vel >= 56 ? 2 : 1;
			v = static_cast<uint8_t>(v | (s.on && s.locked() ? 4 : 0) | (s.on && (s.conditional() || s.lockConditional()) ? 8 : 0));
			shown.cell[i].store(v, r);
			shown.cellVel[i].store(s.vel, r);
			shown.cellProb[i].store(s.prob, r);
		}
		uint8_t m = 0, so = engine.solo;
		for (int t = 0; t < kTracks; t++) {
			m = static_cast<uint8_t>(m | (engine.audible(t) ? 0 : 1u << t));
			shown.meter[t].store(engine.voice[t].meter, r);
			shown.flash[t].store(engine.voice[t].flash, r);
			uint64_t n = 0;
			for (int i = 0; i < 8 && names[t][i]; i++)
				n |= static_cast<uint64_t>(static_cast<uint8_t>(names[t][i])) << (8 * i);
			shown.name[t].store(n, r);
			shown.voice[t].store(voiceOf(t), r);
		}
		// (patterns32) One scene a publish (and the one that plays): the 32 are
		// seen again every 32 publishes, no more reading than the 8 of before.
		const int scanned[2] = {shownScan, clampInt(engine.current, 0, kPatterns - 1)};
		for (int p : scanned)
			shownUsed = engine.patterns[p].empty() ? shownUsed & ~(1u << p) : shownUsed | (1u << p);
		shownScan = (shownScan + 1) % kPatterns;
		const uint32_t used = shownUsed;
		shown.muted.store(m, r);
		shown.soloed.store(so, r);
		shown.used.store(used, r);
		shown.running.store(ctx.running, r);
		shown.fill.store(engine.fill, r);
		shown.record.store(record, r);
		// The panel's overview, its tools, the step under the mouse.
		shown.pulses.store(tr.pulses, r);
		shown.rotate.store(tr.rotate, r);
		shown.follow.store(follow, r);
		shown.fillHeld.store(fillHeld, r);
		shown.canUndo.store(undo.canUndo(), r);
		shown.canRedo.store(undo.canRedo(), r);
		for (int t = 0; t < kTracks; t++) {
			const Track& k = trackData(t);
			shown.lengths[t].store(k.length, r);
			shown.playing[t].store(ctx.running ? engine.playingStep[t] : -1, r);
			if (t == publishTurn % kTracks)  // (relecture) one track of the grid a publish: 1024 steps read 94 times a second, not 750
				for (int i = 0; i < kSteps; i++)
					shown.all[t][i].store(cellOf(k.steps[i]), r);
		}
		int key = shown.peekAsk.load(r);
		if (key >= 0) {
			int pt = clampInt(key / 256, 0, kTracks - 1), pi = clampInt(key % 256, 0, kSteps - 1);
			const Step& s = trackData(pt).steps[pi];
			shown.peekAt.store(-1, std::memory_order_release);
			shown.peekOn.store(s.on, r);
			shown.peekVel.store(s.vel, r);
			shown.peekProb.store(s.prob, r);
			shown.peekCond.store(s.cond, r);
			shown.peekRatch.store(s.ratchet, r);
			shown.peekMicro.store(s.micro, r);
			shown.peekLocks.store(s.nlocks, r);
			for (int i = 0; i < kStepLocks; i++) {
				shown.peekLockId[i].store(s.lock[i].id, r);
				shown.peekLockValue[i].store(i < s.nlocks ? s.lockValue(s.lock[i].id, lockBase(pt, s.lock[i].id)) : 0.f, r);
			}
			shown.peekAt.store(key, std::memory_order_release);
		}
		if (publishTurn == 0) {  // (relecture) every eighth publish: 94 times a second, the screen reads 60
			publishEditor();
#ifdef PUSHRACK_APP
			publishSteps();
#endif
		}
		publishTurn = (publishTurn + 1) % 8;
	}
	int publishTurn = 0;
	/// A step as the panel draws it: bits 0-1 the velocity (0 off, 1-3), 2 locked, 3 conditional.
	static uint8_t cellOf(const Step& s) {
		uint8_t v = !s.on ? 0 : s.vel >= 110 ? 3 : s.vel >= 56 ? 2 : 1;
		return static_cast<uint8_t>(v | (s.on && s.locked() ? 4 : 0) | (s.on && (s.conditional() || s.lockConditional()) ? 8 : 0));
	}

	// --- the Push view ---------------------------------------------------------------------
	/// (corr rythme, C18) One pattern: written in, the rack's page shown asks only its eight.
	bool patternUsed(int p) const { return p >= 0 && p < kPatterns && !engine.patterns[p].empty(); }
	uint32_t usedPatterns() const {
		uint32_t mask = 0;
		for (int p = 0; p < kPatterns; p++)
			mask |= engine.patterns[p].empty() ? 0u : 1u << p;
		return mask;
	}

	/// The look of step `i` of a track (core::stepColor, the colours of every
	/// machine): brightness = velocity, light = accent (110 and up), the hue
	/// turned = locked, pulsing = a condition or a probability, white = the
	/// playhead or a held step.
	push::PadState stepPad(const Track& tr, int i, PushColor hue, int playStep) const {
		const Step& s = tr.steps[i];
		core::StepLook l;
		l.inLength = i < tr.length;
		l.note = s.on != 0;
		l.vel = s.on ? tr.euclidVel(i, s.vel) : s.vel;  // the page EUCLIDE's VEL and accents, as they play
		l.accent = s.on && l.vel >= 110;
		l.locked = s.on && s.locked();
		l.unsure = s.on && (s.conditional() || s.lockConditional());  // (lot 1412, condverrou) a lock's condition pulses too
		l.playhead = i == playStep || held.has(i);
		l.beat = barmap::isBeat(gen.meter, i);  // (lot2012 mesure2) the beats of the rack's meter (4/4: i % 4 == 0)
		return core::stepColor(l, hue);
	}

	/// The Push, and the sounds of a track over it when they are up (Shift + Browse).
	void render(core::Canvas& cv) const {
		renderMachine(cv);
		if (sounds.open)
			drawSounds(cv);
	}
	void renderMachine(core::Canvas& cv) const {
		using push::ButtonColor;
		using push::Led;
		const Track& tr = trackData(track);
		PushColor hue = kTrackHue[track];
		int playStep = ctx.running ? engine.playingStep[track] : -1;

		if (mode != MODE_MIX) {
			for (int k = 0; k < kWindow; k++) {
				int i = viewPage() * kWindow + k;
				push::PadState ps = stepPad(tr, i, hue, playStep);
				cv.setPad(windowRow(k), k % 8, ps.color, ps.anim, ps.color2);
			}
		}
		if (mode == MODE_STEP) {
			// Rows 4-1: the alternate sound, play / select, solo, mute.
			for (int t = 0; t < kTracks; t++) {
				PushColor h = kTrackHue[t];
				bool flashing = engine.voice[t].flash > 0.f;
				PushColor alt = !engine.audible(t) ? PushColor::DarkGrey
				              : pad[t].down && pad[t].alt ? PushColor::White : engine.altMask[t] ? lockHue(h) : push::dark(h);
				cv.setPad(kRowAlt, t, alt);
				cv.setPad(kRowSelect, t, flashing ? (t == track ? PushColor::White : push::light(h)) : t == track ? h : push::dim(h));
				cv.setPad(kRowSolo, t, (engine.solo >> t) & 1u ? PushColor::Yellow : PushColor::DarkGrey);
				cv.setPad(kRowMute, t, engine.mute[t] ? PushColor::Red : push::dark(h));
				waitingPads(cv, t, h);  // (final) a mute / solo waiting for the bar blinks
			}
		}
		else if (mode == MODE_PLAY) {
			for (int t = 0; t < kTracks; t++) {
				PushColor h = kTrackHue[t];
				bool flashing = engine.voice[t].flash > 0.f;
				PushColor main = !engine.audible(t) ? PushColor::DarkGrey
				               : pad[t].down && !pad[t].alt ? PushColor::White : flashing ? push::light(h) : t == track ? h : push::dim(h);
				PushColor alt = !engine.audible(t) ? PushColor::DarkGrey
				              : pad[t].down && pad[t].alt ? PushColor::White : engine.altMask[t] ? lockHue(h) : push::dark(h);
				// (v6) a track with a JEU RATE pulses: held, that pad rolls
				if (jeu[t].rate > 0.f && engine.audible(t) && !pad[t].down)
					cv.setPad(t / 4, t % 4, main, push::PadAnim::PulseTwoBeats, push::dark(h));
				else
					cv.setPad(t / 4, t % 4, main);
				cv.setPad(2 + t / 4, t % 4, alt);
			}
			bool repeating = ratePadHeld >= 0 || repeatLatch;
			for (int r = 0; r < 8; r++)
				cv.setPad(1 - r / 4, 4 + r % 4, r == repeatRate ? (repeating ? PushColor::White : PushColor::Grey) : PushColor::DarkGrey);
			for (int v = 0; v < kRepeatVels; v++)
				cv.setPad(2, 4 + v, v == repeatVel ? PushColor::Amber : PushColor::AmberDark);
			cv.setPad(3, 4, repeatLatch ? PushColor::Red : PushColor::RedDark);
		}
		else {  // Track: the console
			for (int t = 0; t < kTracks; t++) {
				PushColor h = kTrackHue[t];
				float level = param[trackParam(t, TP_LEVEL)], pan = param[trackParam(t, TP_PAN)];
				if (ctx.shift) {
					// The pan: the notch lit, the centre marked.
					int n = panNotch(pan);
					for (int r = 0; r < 8; r++)
						cv.setPad(r, t, r == n ? (t == track ? PushColor::White : push::light(h)) : r == 4 ? push::dim(h) : push::dark(h));
					continue;
				}
				cv.setPad(kRowMute, t, engine.mute[t] ? PushColor::Red : push::dark(h));
				cv.setPad(kRowSolo, t, (engine.solo >> t) & 1u ? PushColor::Yellow : PushColor::DarkGrey);
				waitingPads(cv, t, h);
				int top = faderNotch(level);
				for (int n = 0; n < kFaderNotches; n++) {
					PushColor c = n > top ? PushColor::Off : n == top && engine.voice[t].flash > 0.f ? push::light(h) : t == track ? h : push::dim(h);
					cv.setPad(kFaderRow + n, t, c);
				}
			}
		}

		// MOD CV IN / CV OUT: row 8 = the LEARN pads (lit = cabled, blinking = learning).
		if (cvPage())
			mod.drawPads(cv, devPage == DP_CVOUT, hue);
		// PAS 3/3 GEN: row 8 = KEEP (lit = kept, dark = GEN and MUTATE write it).
		if (devPage == DP_GEN)
			for (int t = 0; t < kTracks; t++)
				cv.setPad(core::kModPadRow, t, gen.kept(t) ? push::light(kTrackHue[t]) : push::dark(kTrackHue[t]));

		// Scene buttons: the eight scenes of the rack's page shown (Repeat held: the roll rates).
		// (corr rythme, C18, D5) Only the patterns of the eight buttons shown are
		// looked at, and only those the colours below ask (before: all 32, eight
		// tracks of 128 steps each, at every frame: most of the 46 us of a render).
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int p = session::buttonPattern(b);  // (patterns32)
			if (repeatHeld)
				cv.setScene(b, b == repeatRate ? ButtonColor::Yellow : ButtonColor::Amber, b == repeatRate ? Led::Full : Led::Dim);
			else if (p == engine.current)
				cv.setScene(b, ButtonColor::Green, engine.queued >= 0 ? Led::Dim : Led::Full);
			else if (p == engine.queued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (p == chain.next(engine.current))  // (2026-11-04) where the chain goes next: yellow, blinking
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else if (patternUsed(p))
				cv.setScene(b, ButtonColor::Amber, Led::Dim);
		}

		// The row above the pads, and line 4 of the display that names it.
		if (paged() || mode == MODE_STEP) {
			// The tabs; in Clip with no page up too (2026-11-04: none shown, all
			// dim), steps held or not. PAGE < > went to the arrows.
			core::drawTabs(cv, kTabs, paged() ? devPage : 0, ButtonColor::Green);
			core::tabsLine(cv, kTabs, paged() ? devPage : 0);
			if (mode == MODE_STEP)
				core::pageArrows(cv, viewPage(), core::pagesOf(tr.length));
		}
		else {
			// Note, Track: the eight tracks (green = selected, red = muted).
			const char* row[kTracks];
			for (int t = 0; t < kTracks; t++) {
				if (muteWaiting(t) || soloWaiting(t))
					cv.setLower(t, ButtonColor::Red, Led::Blink);  // (final) waits for the bar (Core's upper row: the same)
				else if (!engine.audible(t))
					cv.setLower(t, ButtonColor::Red, t == track ? Led::Full : Led::Dim);
				else
					cv.setLower(t, t == track ? ButtonColor::Green : ButtonColor::Amber, t == track ? Led::Full : Led::Dim);
				row[t] = names[t];
			}
			core::rowLine(cv, row);
		}
		if (muteHeld && !soloHeld && !stripTouched) {
			// (corr surface, B14 / T6) Mute held: the row = the tracks a press mutes, in red
			// (muted lit, the others dim); Core's row above, the machines, in amber.
			for (int t = 0; t < kTracks; t++)
				cv.setLower(t, ButtonColor::Red, muteWaiting(t) ? Led::Blink : (engine.mute[t] ? Led::Full : Led::Dim));
		}
		if (stripTouched) {
			// (2026-11-05) The strip touched: the row = the tracks' ENERGY modes
			// (lit = follows ENERGY; a press = the next mode), line 4 names them.
			static const char* const kShort[kEnergyModes] = {"off", "euclid", "thin", "ghost", "thin+gh"};
			static QT_THREAD char modeNames[kTracks][push::kDisplayColumnWidth + 1];
			const char* row[kTracks];
			for (int t = 0; t < kTracks; t++) {
				int m = trackData(t).emode < kEnergyModes ? static_cast<int>(trackData(t).emode) : static_cast<int>(EM_OFF);
				cv.setLower(t, m == EM_OFF ? ButtonColor::Amber : ButtonColor::Green, m == EM_OFF ? Led::Dim : Led::Full);
				std::snprintf(modeNames[t], sizeof(modeNames[t]), "%d %s", t + 1, kShort[m]);
				row[t] = modeNames[t];
			}
			core::rowLine(cv, row);
		}
		cv.setButton(push::Button::Clip, mode == MODE_STEP && !paged() ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, engine.allUsed() ? Led::Blink : mode == MODE_MIX && !paged() ? Led::Full : Led::Dim);  // (corrjeu) ALL TRACKS on
		// In / Out: the track before / after.
		cv.setButton(push::Button::In, Led::Dim);
		cv.setButton(push::Button::Out, Led::Dim);

		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Record, record ? (ctx.running ? Led::Blink : Led::Full) : Led::Dim);
		cv.setButton(push::Button::Double, Led::Dim);
		cv.setButton(push::Button::New, genWaiting || mutWaiting ? Led::Blink : Led::Dim);  // MUTATE, Shift = GEN (ultime: a MUTATE waits too)
		cv.setButton(push::Button::Quantize, recQuantize ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Repeat, repeatHeld || repeatLatch || ratePadHeld >= 0 ? Led::Full : Led::Dim);
		bool heldAccent = held && firstHeld >= 0 && tr.steps[firstHeld].vel >= kAccentVelocity;
		cv.setButton(push::Button::Accent, accentLatch || heldAccent || accentFill ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Delete, deleteHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Duplicate, dupHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Shift, ctx.shift ? Led::Full : Led::Dim);
		bool anyMute = false;
		for (bool m : engine.mute)
			anyMute = anyMute || m;
		cv.setButton(push::Button::Mute, muteHeld || anyMute ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Solo, soloHeld || engine.solo ? Led::Full : Led::Dim);

		drawDisplay(cv);
		// (2026-11-05, charter § live 3) A scene held: encoders 1-2 = its chain.
		if (sceneHeld >= 0 && !repeatHeld) {
			char t[24];
			std::snprintf(t, sizeof(t), "%s HELD: CHAIN", session::sceneTag(sceneHeld));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, "enc1 NEXT enc2 TIMES");
			int n = chain.next(sceneHeld);
			cv.setColumn(1, 0, "NEXT");
			std::snprintf(t, sizeof(t), "%s", n >= 0 ? session::sceneTag(n) : "none");
			cv.setColumn(2, 0, t);
			cv.setColumn(1, 1, "TIMES");
			std::snprintf(t, sizeof(t), "x%d", chain.times(sceneHeld));
			cv.setColumn(2, 1, t);
		}
		// (2026-11-05) The strip touched: ENERGY and the tracks that follow it.
		else if (stripTouched && !sounds.open) {
			char t[24];
			std::snprintf(t, sizeof(t), "%s ENERGY %d%s", session::sceneTag(engine.current), static_cast<int>(std::lround(param[P_ENERGY] * 100.f)), engine.fill ? " FILL" : "");
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, "row = track mode");
		}
		// A LEARN pad tapped: said in the right half of the first line until a
		// control is turned (or the pad again).
		if (mod.learning >= 0) {
			char t[40];
			mod.learnText(t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
		}
		core::liveLearnLine(liveSet, cv);  // a LIVE encoder learning: the same
		condBottom(cv);  // (lot 1412, condverrou) the conditions of the held step's locks, on line 4
		guide.apply(cv, ctx.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		// (02/12) New held: the arrows taken (Core forwards them only then) and the names of the page over row 1
		if (newHeld)
			core::showStylePage(cv, newStyles, kGenStyles, [](int s) { return kGenStyleNames[genStyleAtPlace(s)]; });
	}

	/// The first line, the same on every machine (core::header):
	/// "FORET  3:SNARE  CLIP P1  /2 REC". The right half stays FORET's.
	void header(core::Canvas& cv) const {
		char edited[16], where[24], badges[24];
		std::snprintf(edited, sizeof(edited), "%d:%s", track + 1, names[track][0] ? names[track] : "empty");  // (corr2 surface, S18) "1:empty" (was "1:-")
		if (cvPage())
			std::snprintf(where, sizeof(where), "MOD:%s", devPage == DP_CVIN ? "CV IN" : "CV OUT");
		else if (trackInsPage())  // the track's insert: "FORET  3:SNARE  FX:TRK INSERT"
			std::snprintf(where, sizeof(where), "%s", insSub() == 1 ? "FX:TRK INSERT 2" : "FX:TRK INSERT");
		else if (insPage())  // (2026-11-04) the master bus's (2026-11-05: in MACHINE, the bus): "MACH:MST INSERT"
			std::snprintf(where, sizeof(where), "%s", insSub() == 1 ? "MACH:MST INSERT 2" : "MACH:MST INSERT");
		else if (devPage == kTabs.page(core::TAB_FX, 0))  // (2026-11-04) the selected track's sends: "FX 1/3 SENDS"
			std::snprintf(where, sizeof(where), "FX 1/%d TRACK", kTabs.pages[core::TAB_FX]);  // (final) SENDS before: it holds the duck, the EQ, choke, retrig too
		else if (devPage == DP_TDYN)  // (2026-11-05) "FX:DYN DUCK"
			std::snprintf(where, sizeof(where), "FX:DYN %s", kDynSectionShort[clampInt(dynSection, 0, kDynSections - 1)]);
		else if (devPage == DP_TSEND)  // (ultime)
			std::snprintf(where, sizeof(where), "FX:%s", core::kSendDuckPageName);
		else if (devPage == DP_DIRT)
			std::snprintf(where, sizeof(where), "AMP:FOLD");
		else if (devPage == DP_AMPENV)  // (lot 7)
			std::snprintf(where, sizeof(where), "AMP:FLT PITCH ENV");
		else if (devPage == DP_EUCLID || devPage == DP_GEN)
			std::snprintf(where, sizeof(where), "%s", devPage == DP_GEN ? "SEQ:GEN" : "SEQ:EUCLID");
		else if (devPage == DP_EUCLID2)
			std::snprintf(where, sizeof(where), "SEQ:EUCLID 2");
		else if (devPage == DP_SCALE)
			std::snprintf(where, sizeof(where), "MACHINE:SCALE");
		else if (devPage == DP_LAYS || devPage == DP_LAYM)  // (v3 couches)
			std::snprintf(where, sizeof(where), "%s", devPage == DP_LAYS ? "KIT:LAYER S" : "KIT:LAYER M");
		else if (devPage == DP_OWNECHO || devPage == DP_OWNVERB)  // (fx2) FORET's own, in FX (MACHINE 2/6, 3/6 before)
			std::snprintf(where, sizeof(where), "%s", devPage == DP_OWNECHO ? "FX:OWN ECHO" : "FX:OWN VERB");
		else if (devPage == DP_STEPT)  // (2026-11-04) what left the row of Clip
			std::snprintf(where, sizeof(where), "SEQ:%s", core::kStepPageName);
		else if (paged())
			kTabs.title(devPage, where, sizeof(where));
		else if (mode == MODE_STEP)
			std::snprintf(where, sizeof(where), "CLIP P%d", viewPage() + 1);
		else if (mode == MODE_PLAY)
			std::snprintf(where, sizeof(where), "%s", altHeld >= 0 ? "NOTE ALT" : "NOTE");
		else
			std::snprintf(where, sizeof(where), "TRACK");
		const char* rate = core::kRateBadge[core::clampRate(rateClock.rate)];
		std::snprintf(badges, sizeof(badges), "%s%s%s", rate, rate[0] && record ? " " : "", record ? "REC" : "");
		core::modBadge(mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		// (reana2) "FX:REVERB/ECHO/DUCK" does not fit the 34 characters with a
		// name and the badges (REC, MOD, the RATE went): the short one then.
		if (devPage == DP_TSEND
		    && 5 + 2 + std::strlen(edited) + 2 + std::strlen(where) + (badges[0] ? 2 + std::strlen(badges) : 0) > static_cast<size_t>(2 * push::kDisplayBlockWidth))
			std::snprintf(where, sizeof(where), "FX:RV/EC/DUCK");
		core::header(cv, "FORET", edited, where, badges);
	}

	void drawDisplay(core::Canvas& cv) const {
		char buf[40];
		const Track& tr = trackData(track);
		header(cv);
		if (trackHeld) {  // (corrjeu) ALL TRACKS
			cv.setBlock(0, 2, "ALL TRACKS +/-");
			cv.setBlock(0, 3, "Delete = all 0");
			for (int e = 0; e < foret::Engine::AL_COUNT; e++) {
				char val[16];
				cv.setColumn(1, e, allName(e));
				std::snprintf(val, sizeof(val), engine.all[e] == 0.f ? "0" : "%+d%%", static_cast<int>(std::lround(engine.all[e] * 100.f)));
				cv.setColumn(2, e, val);
			}
			return;
		}
		if (mode == MODE_MIX && !paged()) {
			// A column a track: its pan over its level (M = muted, S = solo); the
			// names are on line 4, over the row above the pads.
			for (int t = 0; t < kTracks; t++) {
				char v[12];
				panValue(v, sizeof(v), param[trackParam(t, TP_PAN)], false);
				char pan[12];
				std::snprintf(pan, sizeof(pan), "pan %s", v);
				cv.setColumn(1, t, pan);
				float level = param[trackParam(t, TP_LEVEL)];
				bool moved = mod.modulated(modTable(), trackParam(t, TP_LEVEL), level);
				barValue(v, sizeof(v), level, false);
				if (moved)
					v[0] = '~';
				if (engine.mute[t])
					v[0] = 'M';
				else if ((engine.solo >> t) & 1u)
					v[0] = 'S';
				cv.setColumn(2, t, v);
			}
			cv.setBlock(0, 2, ctx.shift ? "pads = PAN" : "enc = LEVELS");
			cv.setBlock(0, 3, ctx.shift ? "enc = PANS" : "Shift = pans");
			return;
		}
		if (held && firstHeld >= 0) {
			const Step& s = tr.steps[firstHeld];
			char cond[8];
			condName(s.cond, cond, sizeof(cond));
			// The hint line: what the encoders are now, attributes or locks.
			if (heldAttrs()) {
				std::snprintf(buf, sizeof(buf), "STEP %d = ATTRS", firstHeld + 1);
				cv.setBlock(0, 2, buf);
				cv.setBlock(0, 3, devPage == DP_STEPT ? "SEQ:STEP" : "Device = locks");
			}
			else {
				std::snprintf(buf, sizeof(buf), "STEP %d = LOCKS", firstHeld + 1);
				cv.setBlock(0, 2, buf);
				std::snprintf(buf, sizeof(buf), "v%d %s P%d%%", s.vel, cond, s.prob);
				cv.setBlock(0, 3, buf);
			}
		}
		else if (altHeld >= 0) {
			std::snprintf(buf, sizeof(buf), "ALT %d:%s", altHeld + 1, names[altHeld]);
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "turn = its sound");
		}
		else {
			int pages = core::pagesOf(tr.length);
			if (mode == MODE_PLAY)
				std::snprintf(buf, sizeof(buf), "ALT = rows 3-4");
			else if (tr.pulses)
				std::snprintf(buf, sizeof(buf), "len %d euc %d/%d", tr.length, tr.pulses, tr.length);
			else
				std::snprintf(buf, sizeof(buf), "len %d pg %d/%d%s", tr.length, viewPage() + 1, pages, follow ? "" : " H");
			cv.setBlock(0, 2, buf);
			float morph = engine.lastTick >= 0 ? engine.morphAt(engine.lastTick / kTicksPerStep) : 1.f;
			if (record)
				cv.setBlock(0, 3, ctx.running ? "REC" : "REC (Play)");
			else if (morph < 1.f) {
				std::snprintf(buf, sizeof(buf), "MORPH %d%%", static_cast<int>(morph * 100.f));
				cv.setBlock(0, 3, buf);
			}
			else if (engine.queued >= 0) {
				std::snprintf(buf, sizeof(buf), "SCENE %s > %s", session::sceneTag(engine.current), session::sceneTag(engine.queued));
				cv.setBlock(0, 3, buf);
			}
			else if (repeatHeld || (mode == MODE_PLAY && (ratePadHeld >= 0 || repeatLatch))) {
				std::snprintf(buf, sizeof(buf), "rpt %s %s", kRepeatNames[repeatRate], kRepeatVelNames[repeatVel]);
				cv.setBlock(0, 3, buf);
			}
			else {
				std::snprintf(buf, sizeof(buf), "%s ENERGY %d%s", session::sceneTag(engine.current), static_cast<int>(std::lround(param[P_ENERGY] * 100.f)),
				              engine.fill ? " FILL" : "");
				cv.setBlock(0, 3, buf);
			}
			// An empty FORET (2026-11-03, "vide"): how to fill it.
			if (machineEmpty() && !record) {
				cv.setBlock(0, 2, "EMPTY Brws=KIT");  // (r2, J1) and Shift + New fills it all
				cv.setBlock(0, 3, "Shift+New=GEN");
			}
		}
		if (devPage == DP_CVIN) {
			mod.drawInPage(cv, modTable());
			return;
		}
		if (devPage == DP_CVOUT) {
			mod.drawOutPage(cv, modTable());
			return;
		}
		if (trackInsPage()) {
			// The track's insert: the master's layout, encoder 3 names the track
			// (no POSITION: one place).
			// (v10) Encoder 3 says what it turns, the SLOT (A / B): "TRACK" sat
			// over it and nothing it showed moved (v8). The title has the track.
			core::insertDraw(cv, engine.trackIns[track].s, insSub(), false);
			engine.trackIns[track].markShown();  // finger on encoder 1 + New = its DICE
			return;
		}
		if (insPage()) {
			engine.ins.draw(cv, insSub());
			return;
		}
		if (devPage == DP_DIRT) {
			for (int e = 0; e < push::kEncoders; ++e) {
				const int k = kDirtAt[e];
				char value[16] = {};
				if (k >= 0) {
					const float v = dirtValue(track, k);
					if (dirtDef(k).steps)
						dirtText(k, v, value, sizeof(value));
					else
						std::snprintf(value, sizeof(value), dirtDef(k).min < 0.f ? "%+.1f%%" : "%.1f%%", 100.0 * v);
				}
				cv.setColumn(1, e, k < 0 ? "" : dirtDef(k).name);
				cv.setColumn(2, e, value);
			}
			return;
		}
		// PAS 5/5 STEP: the held steps' attributes, as in Clip; none held: "--".
		if (devPage == DP_STEPT) {
			if (heldAttrs() && firstHeld >= 0)
				drawAttrs(cv, tr.steps[firstHeld]);
			else {
				for (int e = 0; e < push::kEncoders; e++) {
					cv.setColumn(1, e, core::kAttrNames[e]);
					cv.setColumn(2, e, "--");
				}
				cv.setBlock(0, 3, "hold a step");
			}
			return;
		}
		if (paged() && devPage != 1) {
			device::drawPage(*this, cv);
			// (r1) PAS 1/4: above Next and Times, what the chain of the scene that
			// plays does ("S1 x3 > S2"), as PAS 6/6 CHAIN said it.
			if (devPage == DP_PAS) {
				char cb[40];
				chain.text(engine.current, false, cb, sizeof(cb));
				cv.setBlock(0, 2, cb);
				// (lot2012 foret2) AUTO FILL (Shift + encoder 7), when it is on
				if (autoFill) {
					std::snprintf(cb, sizeof(cb), "AUTO %s", kAutoFillNames[clampInt(autoFill, 0, kAutoFills - 1)]);
					cv.setBlock(0, 3, cb);
				}
			}
			// (v10) MACHINE 1/4: the trim GEN / MUTATE gave the scene that plays
			// (core/SceneLevel.hpp), and how to bring it back to 0.
			if (devPage == kTabs.page(core::TAB_MACHINE, 0)) {
				const int sc = clampInt(engine.current, 0, kPatterns - 1);
				char tb[24];
				float d = std::fabs(sceneLevel.db[sc]) < 0.05f ? 0.f : sceneLevel.db[sc];
				if (d == 0.f)
					std::snprintf(tb, sizeof(tb), "%s TRIM 0 dB", session::sceneTag(sc));
				else
					std::snprintf(tb, sizeof(tb), "%s TRIM %+.1f dB", session::sceneTag(sc), static_cast<double>(d));
				cv.setBlock(0, 2, tb);
				if (d != 0.f)
					cv.setBlock(0, 3, "Del+tch Master=0");
			}
			return;
		}
		// Note or Clip, steps held: their attributes (core/StepGrammar.hpp).
		if (heldAttrs() && firstHeld >= 0) {
			drawAttrs(cv, tr.steps[firstHeld]);
			return;
		}
		if (jeuOn() && !ctx.shift) {  // (v2 styles rythme) a track pad of Note held
			drawJeu(cv);
			return;
		}
		// Shift: the console, one control across the eight tracks.
		if (ctx.shift && !held && altHeld < 0 && !paged()) {
			int kind = consoleKind;
			for (int t = 0; t < kTracks; t++) {
				char name[9], val[16];
				std::snprintf(name, sizeof(name), "%d %s", t + 1, kind == TP_LEVEL ? "LEVEL" : kind == TP_PAN ? "PAN" : kind == TP_VOICE && consoleFamily ? "FAMILY" : paramLabel(kind, voiceOf(t)));
				cv.setColumn(1, t, name);
				float v = param[trackParam(t, kind)];
				if (kind == TP_PAN)
					panValue(val, sizeof(val), v, false);
				else if (kind == TP_VOICE && consoleFamily)
					familyColumn(static_cast<int>(std::lround(v)), val, sizeof(val));
				else if (kind == TP_VOICE)
					std::snprintf(val, sizeof(val), "%s", voiceShort(static_cast<int>(std::lround(v))));
				else if (kind == TP_TUNE && tuneText(t, v, val, sizeof(val))) {
				}
				else
					barValue(val, sizeof(val), v, false);
				cv.setColumn(2, t, val);
			}
			return;
		}
		for (int e = 0; e < push::kEncoders; e++) {
			char name[24], val[16];
			if (livePage())
				liveColumn(e, name, sizeof(name), val, sizeof(val));  // the LIVE page (its own by default)
			else
				pageOneColumn(e, name, sizeof(name), val, sizeof(val));
			cv.setColumn(1, e, name);
			if (val[0])
				cv.setColumn(2, e, val);
		}
	}
	/// Lines 2-3 with steps held in Clip: NOTE VEL LENGTH PROB COND MICRO RATCH
	/// SLIDE, the first held step's (NOTE and LENGTH: its TUNE and DECAY, '*'
	/// when locked, "trk" = the track's).
	void drawAttrs(core::Canvas& cv, const Step& s) const {
		char note[12], len[12], ratch[12];
		auto lockText = [&](int k, char* out, size_t size) {
			char n[8];
			if (k == TP_TUNE && s.hasLock(k) && tuneText(track, s.lockValue(k, lockBase(track, k)), n, sizeof(n)))
				std::snprintf(out, size, "*%s", n);  // in Core's key: the note of the lock
			else if (s.hasLock(k))
				std::snprintf(out, size, "*%+d", static_cast<int>(std::lround((s.lockValue(k, lockBase(track, k)) - 0.5f) * 100.f)));
			else
				std::snprintf(out, size, "trk");
		};
		lockText(TP_TUNE, note, sizeof(note));
		if (breakOf(track))  // (sons2, breaks) a break: NOTE = the step's SLICE ("*S5/21", "trk")
			sliceText(track, s.lockValue(TP_X3, param[trackParam(track, TP_X3)]), s.hasLock(TP_X3), note, sizeof(note));
		core::drawAttrs(cv, attrsOf(s), stepLimits(), note, condNames());
		if (s.hasLock(TP_DECAY))
			std::snprintf(len, sizeof(len), "*%d%%", static_cast<int>(std::lround(s.lockValue(TP_DECAY, lockBase(track, TP_DECAY)) * 100.f)));
		else
			std::snprintf(len, sizeof(len), "trk");
		cv.setColumn(2, core::SA_LENGTH, len);
		std::snprintf(ratch, sizeof(ratch), "x%d", s.ratchet);
		cv.setColumn(2, core::SA_RATCH, ratch);
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp),
	/// the row above the pads counted from the left, the scenes from the top.
	void legend(core::Legend& l, bool shiftLayer) const {
		char name[9];
		// (relecture) The names of the scenes left no line for the sentences below.
		l.sceneCompact = (shiftLayer || paged()) && !repeatHeld;
		if (paged() || mode == MODE_STEP) {  // Clip too (2026-11-04): the tabs
			for (int t = 0; t < core::TAB_COUNT; t++)
				l.setLower(t, t == core::TAB_PLUS ? "+KIT" : core::kTabNames[t], paged() && kTabs.tabOf(devPage) == t ? "here" : "");
		}
		else {
			for (int t = 0; t < kTracks; t++) {
				std::snprintf(name, sizeof(name), "%s", names[t][0] ? names[t] : "-");
				l.setLower(t, name, t == track ? "sel" : engine.audible(t) ? "" : "muted");  // (corr surface, B14) Shift + the row no longer mutes
			}
		}
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int p = session::buttonPattern(b);  // (patterns32) the rack's page shown
			std::snprintf(name, sizeof(name), "SCENE %s", session::sceneTag(p));
			const char* state = p == engine.current ? "play" : p == engine.queued ? "next" : patternUsed(p) ? "used" : "empty";  // (corr rythme, C18)
			char chained[12];
			// (2026-11-04) a scene that chains: where it goes ("play>S2"), as RACINE.
			if (chain.chained(p)) {
				std::snprintf(chained, sizeof(chained), "%s>%s", state, session::sceneTag(chain.next(p)));
				state = chained;
			}
			l.setScene(b, repeatHeld ? "ROLL" : name, repeatHeld ? kRepeatNames[b] : state);
		}
		if (shiftLayer) {
			if (mode == MODE_MIX && !paged())
				l.setHint("SHIFT: pads = the pans (row 5 centre)   encoders = pans");
			else if (mode == MODE_STEP && !paged())
				l.setHint("SHIFT + step = soft (vel 40)  + arrow = follow  + Accent = FILL");
			else if (paged() && kTabs.tabOf(devPage) == core::TAB_PLUS)
				l.setHint("SHIFT + KIT encoder = next family: 808 909 78 606 SYNTH ACOUSTIC");
			else if (paged())  // (lot 0812C, gestes, E2) a page up: Shift = fine (the console is Note's)
				l.setHint("SHIFT: encoders = fine  scene = now  Undo=redo");
			else
				l.setHint("SHIFT: scene = now  encoders = console  Undo=redo");
			if (mode == MODE_STEP && !paged())  // (lot 0812F) Shift + RATCH, FREEZE
				l.setHint2("%s", core::kStepShiftHint);
			else
				l.setHint2("SHIFT + Quantize = Record on the grid (%s)   + arrow = follow", recQuantize ? "on" : "off");
			return;
		}
		if (trackInsPage()) {
			l.setHint("%s", insSub() == 1 ? core::kInsert2Hint : "TRK INSERT: 1 effect (Sh: family) 2 mix 3 A/B (Sh: slide, B band) 4-8");
			l.setHint2("the track's: after its EQ, before level / pan  MACHINE 2/4 = bus's");
		}
		else if (insPage()) {
			l.setHint("%s", insSub() == 1 ? core::kInsert2Hint : core::kInsertHint);
			l.setHint2("MST: the master bus's, all the tracks  FX 2/7 = the track's");
		}
		else if (devPage == DP_CVIN || devPage == DP_CVOUT) {
			l.setHint("%s", devPage == DP_CVIN ? core::kModInHint : core::kCvOutHint);
			l.setHint2("LEARN then turn any control: \"*\" = the track chosen  Undo = back");
		}
		else if (devPage == DP_GEN) {
			l.setHint("GEN: Shift+New = GEN  New = MUTATE  7 Target  8 Mutate  row 8 KEEP");
			l.setHint2("a turn re-shapes the pattern GEN wrote (same dice)  Undo = back");
		}
		else if (devPage == DP_TDYN) {
			l.setHint("DYN: 1-2 REVERB ECHO (Core)  3 DUCK GATE GLUE GLUE+  4-8 settings");
			l.setHint2("DUCK GATE: the track's  GLUE: the bus's (Glue knob = its law)");
		}
		else if (devPage == DP_TSEND) {  // (ultime)
			l.setHint("1-2 REVERB ECHO (Core)  3 DuckSrc  4 Duck  Device = CORE BUSES");
			l.setHint2("steps held + 1-2 = a locked send  FORET's own: OWN ECHO, OWN VERB");
		}
		else if (devPage == DP_LAYS) {  // (v3 couches)
			l.setHint("LAYERS: C.LEVEL the circuit, then a SAMPLE struck with it");
			l.setHint2("S.PICK: OWN (the track's file) or the bank's  S.TUNE S.DECAY");
		}
		else if (devPage == DP_LAYM) {
			l.setHint("MODAL: a body struck with the hit  M.BODY SKIN TOM BAR BELL...");
			l.setHint2("M.TUNE M.DECAY M.BRIGHT (the mallet)  C.LEVEL the circuit");
		}
		else if (devPage == DP_SCALE) {
			l.setHint("SCALE: encoder n = track n's TUNE in Core's key (right ON, left OFF)");
			l.setHint2("ON: TUNE steps the notes of the key (\"A1\"), root stays root");
		}
		else if (devPage == DP_OWNECHO) {  // (fx2) MACHINE 2/6 + 3/6 before
			l.setHint("OWN ECHO: TIME FBK TONE LEVEL  5-7 HiCut LoCut Ping  8 FX Duck");
			l.setHint2("FORET's own echo (tracks' Own Echo, FX 1)  Core's: REVERB/ECHO/DUCK");
		}
		else if (devPage == DP_OWNVERB) {
			l.setHint("OWN VERB: SIZE TONE LEVEL  4 Pre-delay  5 Damp");
			l.setHint2("FORET's own reverb (tracks' Own Rvb, FX 1)  Core's: REV/ECHO/DUCK");
		}
		else if (devPage == DP_STEPT) {
			l.setHint("STEP: hold a step + enc = NOTE VEL LENGTH PROB COND MICRO RATCH");
			l.setHint2("%s", core::kStepSlideLockHint);  // (lot 0812F) was: MICRO, Accent, Delete
		}
		else if (devPage == DP_PAS) {  // (final) CHAIN and FILL came here
			l.setHint("SEQ: LEN EUCLID ROT E.MODE  5-6 CHAIN  7 FILL (Shift: AUTO)  8 STORE");
			l.setHint2("Next = the scene after, Times = its passes  FILL right = on");
		}
		else if (devPage == DP_EUCLID) {
			l.setHint("EUCLID of the track: PULSES ROTATE SPEED ACCENTS PROB VEL FILL+");
			l.setHint2("VEL 0 = the steps' own  PROB/VEL/ACC = the Euclid's hits  In/Out");
		}
		else if (devPage == DP_EUCLID2) {  // (corrjeu)
			l.setHint("EUCLID 2: PULSES ROTATE MODE  OR both AND common XOR one SUB 1-2");
			l.setHint2("joins the Euclid of SEQ 3 (PULSES above 0)  ENERGY moves the first");
		}
		else if (paged()) {
			l.setHint("hold a step + encoder = its lock  Delete too = off  Note=back");
			if (kTabs.tabOf(devPage) == core::TAB_PLUS)
				l.setHint2("KIT: encoder = a voice   Shift + encoder = the next family");
			else
				l.setHint2("hold an ALT pad + encoder = its alternate sound  In/Out = track");
		}
		else if (mode == MODE_MIX) {
			l.setHint("TRACK: row 1 mute, 2 solo, 3-8 level (top again = 0)  enc = levels");
			l.setHint2("Shift: pads and encoders = pans   In/Out = track   User = save");
		}
		else if (held) {
			l.setHint("held step (Note, Clip): enc = NOTE VEL LENGTH PROB COND MICRO RATCH");
			l.setHint2("Accent = its accent  Device open + enc = a lock  Delete+NOTE/LENGTH");
		}
		else if (mode == MODE_STEP) {
			l.setHint("rows 8-5 steps  4 ALT  3 play  2 solo  1 mute  Dupl + step + step");
			l.setHint2("hold step: enc = its attributes  Fixed Length + step = last step");
		}
		else {
			l.setHint("NOTE: rows 1-2 tracks  3-4 ALT (hold + enc)  right = rpt  8-5 steps");
			l.setHint2("row = track (Mute + row: mute)  In/Out = track  Double+scene = RATE");
		}
	}

	/// The line of the module panel.
	void status(char* buf, size_t size) const {
		uint32_t lost = engine.pending.lost + engine.fires.lost;  // (final) hits that did not fit (ratchets x 8 tracks)
		char tail[32] = "";
		if (lost)
			std::snprintf(tail, sizeof(tail), "  %u hits lost", static_cast<unsigned>(lost));
		std::snprintf(buf, size, "%s  %d %s  %s%s%s", kModeNames[mode], track + 1, names[track], session::sceneTag(engine.current),
		              ctx.running ? "" : "  stopped", tail);
	}

	// --- the bank of its own (User, core/UserBank.hpp) -------------------------------------
	/// What User saves, from where the hand is: Clip = the kit and the pattern
	/// on the pads, Note / Track = the kit (the sound of the eight tracks and
	/// of the machine), Device on PAS = the pattern alone.
	int userWhat() const {
		if (paged() && kTabs.tabOf(devPage) == core::TAB_PAS)
			return USER_PATTERN;
		return mode == MODE_STEP && !paged() ? USER_BOTH : USER_KIT;
	}
	static const char* userWhatName(int what) { return what == USER_PATTERN ? "PATTERN" : what == USER_BOTH ? "KIT + PATTERN" : what == USER_SOUND ? "SOUND" : "KIT"; }
	/// Audio thread, User pressed: what is edited, into userSnap.
	void userCapture() {
		userSnap.what = userWhat();
		std::memcpy(userSnap.param, param, sizeof(param));
		std::memcpy(userSnap.names, names, sizeof(names));
		std::memcpy(userSnap.altMask, engine.altMask, sizeof(userSnap.altMask));
		std::memcpy(userSnap.alt, engine.alt, sizeof(userSnap.alt));
		userSnap.ins = engine.ins.s;
		for (int t = 0; t < kTracks; t++)
			userSnap.trackIns[t] = engine.trackIns[t].s;
		userSnap.scaleMask = scaleMask;
		for (int t = 0; t < kTracks; t++)
			snapSample(userSnap, t, engine.sampleId[t]);
		for (int t = 0; t < kTracks; t++)
			userSnap.sync[t] = syncOf(t);
		userSnap.pattern = engine.patterns[engine.current];
		userSnap.autoFill = autoFill;  // (lot2012 restes3)
		userSnap.levels = opt(FO_LEVELS);
		userSnap.hat909 = true;
		userSnap.family = userSnap.what == USER_PATTERN ? kBankPattern : kitFamilyNow();
		guide.say("USER: saving the %s", userWhatName(userSnap.what));
	}
	/// Audio thread: a sound of the bank (userIn) in place of the kit and / or the
	/// pattern on the pads, as a factory kit loads (Undo takes it back). MASTER,
	/// MORPH, ENERGY and RATE stay the hand's.
	void userApply() { userApply(-1); }
	/// `file`: its place in the bank (-1 = unknown). A track's sound saved
	/// alone (USER_SOUND) goes to the sounds' browser or onto a track (soundIncoming).
	void userApply(int file) {
		if (userIn.what != USER_PATTERN && !userIn.hat909) {
			for (int t = 0; t < (userIn.what == USER_SOUND ? 1 : kTracks); t++)
				hats909(userIn.param + soundParam(t, 0), userIn.altMask[t], userIn.alt[t]);
			userIn.hat909 = true;
		}
		if (userIn.what != USER_PATTERN && userIn.levels != opt(FO_LEVELS)) {  // (lot 25) saved the other side of FO_LEVELS
			for (int t = 0; t < (userIn.what == USER_SOUND ? 1 : kTracks); t++)
				relevel(userIn.param + soundParam(t, 0), userIn.altMask[t], userIn.alt[t], opt(FO_LEVELS));
			userIn.levels = opt(FO_LEVELS);
		}
		if (userIn.what == USER_SOUND) {
			soundIncoming(file);
			unpinUserIn();
			return;
		}
		char what[32];
		std::snprintf(what, sizeof(what), "user %s loaded", userIn.what == USER_PATTERN ? "pattern" : "kit");
		keep(what);
		if (userIn.what != USER_PATTERN) {
			// The kit's tracks in Core's key: the patterns and the scenes read
			// their TUNE so first, then the kit's sound comes in as it was saved.
			for (int t = 0; t < kTracks; t++)
				setScale(t, (userIn.scaleMask >> t) & 1u);
			std::memcpy(param, userIn.param, sizeof(float) * kTracks * TP_COUNT);
			std::memcpy(param + kFxBase, userIn.param + kFxBase, sizeof(float) * (kParams - kFxBase));
			std::memcpy(names, userIn.names, sizeof(names));
			std::memcpy(engine.altMask, userIn.altMask, sizeof(engine.altMask));
			std::memcpy(engine.alt, userIn.alt, sizeof(engine.alt));
			engine.ins.s = userIn.ins;
			for (int t = 0; t < kTracks; t++)
				engine.trackIns[t].s = userIn.trackIns[t];  // a kit saved before them: none
			std::memcpy(engine.sampleId, userIn.sampleId, sizeof(engine.sampleId));  // (2026-11-04) loaded by the UI thread (resolveUserSamples)
			for (int t = 0; t < kTracks; t++)
				syncTo(t, userIn.sync[t]);
			kit = -1;
			autoFillTo(userIn.autoFill);  // (lot2012 restes3) the kit's AUTO FILL (a kit of before: OFF)
			bankFamily = userIn.family;
			glideScene = -1;
			paramsChanged = true;
		}
		if (userIn.what != USER_KIT) {
			engine.patterns[engine.current] = userIn.pattern;
			// A pattern saved with other tracks in the key: its TUNE locks play the same notes here.
			for (int t = 0; t < kTracks; t++)
				convertLocks(engine.patterns[engine.current], t, voiceOf(t), (userIn.scaleMask >> t) & 1u, scaleOn(t), c2Of(t));
		}
		held = 0;
		firstHeld = -1;
		unpinUserIn();
	}
	/// (2026-11-04) The samples of a sound of the bank are on the tracks (or
	/// not wanted): the pool may free them when nothing names them.
	void unpinUserIn() {
		for (int16_t id : userIn.sampleId)
			samples.pool.unpin(id);
	}
	/// The kit of a bank sound as text, by key (a later version whose ids move
	/// still reads it): "T <track> key=v ...", "M key=v ..." (the machine's
	/// block), "N <track> <name>", "A <track> key=v ..." (the alternate sound).
	static std::string userKitText(const UserSound& u) {
		std::string s;
		char buf[64];
		for (int t = 0; t < kTracks; t++) {
			std::snprintf(buf, sizeof(buf), "T %d", t);
			s += buf;
			for (int k = 0; k < kSoundParams; k++) {
				std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(u.param[soundParam(t, k)]));
				s += buf;
			}
			char clean[9];
			std::snprintf(clean, sizeof(clean), "%s", u.names[t]);
			for (char& ch : clean)
				if (ch == ' ')
					ch = '_';
			std::snprintf(buf, sizeof(buf), "\nN %d %s\nA %d", t, clean[0] ? clean : "-", t);
			s += buf;
			for (int k = 0; k < kLockParams; k++)
				if ((u.altMask[t] >> k) & 1ull) {
					std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(u.alt[t][k]));
					s += buf;
				}
			s += "\n";
		}
		s += "M";
		for (int id = kMachineFirst; id < kParams; id++) {
			std::snprintf(buf, sizeof(buf), " %s=%.5f", machineDef(id).d.key, static_cast<double>(u.param[id]));
			s += buf;
		}
		s += "\n";
		// The tracks in Core's key (27/10/2026; absent: all free).
		std::snprintf(buf, sizeof(buf), "S %u\n", static_cast<unsigned>(u.scaleMask));
		s += buf;
		// The tracks' inserts (2026-11-02), by key, the rest of the line: only
		// those not at their defaults (a kit with none writes what it wrote before).
		writeTrackInserts(s, "I", -1, u.trackIns);
		writeSamplePaths(s, u);
		if (u.levels)  // (lot 25)
			s += "LV 1\n";
		if (u.hat909)
			s += "H909 1\n";
		if (u.autoFill > 0) {  // (lot2012 restes3) its AUTO FILL, only when on (a reader of before skips it)
			std::snprintf(buf, sizeof(buf), "AFILL %d\n", u.autoFill);
			s += buf;
		}
		if (const int v = syncPack(u.sync)) {  // its times on the tempo, only when on
			std::snprintf(buf, sizeof(buf), "KSYNC %d\n", v);
			s += buf;
		}
		return s;
	}
	/// (2026-11-04) Lines "P <track> <path>" of the tracks with a sample (the
	/// path to the end of the line; a reader of before skips them).
	static void writeSamplePaths(std::string& s, const UserSound& u, int tracks = kTracks) {
		for (int t = 0; t < tracks; t++)
			if (u.samplePath[t][0]) {
				char head[16];
				std::snprintf(head, sizeof(head), "P %d ", t);
				s += head;
				s += u.samplePath[t];
				s += "\n";
			}
	}
	/// The rest of a line (from `q`, its spaces skipped) into `out`.
	static void restOfLine(const char* q, char* out, size_t size) {
		while (*q == ' ')
			q++;
		size_t n = 0;
		while (q[n] && q[n] != '\n' && q[n] != '\r' && n + 1 < size) {
			out[n] = q[n];
			n++;
		}
		out[n] = 0;
	}
	/// Audio thread: track `t`'s sample `id` into a sound of the bank, its path
	/// copied (no allocation).
	void snapSample(UserSound& u, int t, int id) const {
		const SampleEntry* e = samples.pool.at(id);
		u.sampleId[t] = static_cast<int16_t>(e ? id : -1);
		std::snprintf(u.samplePath[t], kSamplePathMax, "%s", e ? e->path.c_str() : "");
	}
	/// UI thread: the paths of a sound of the bank loaded (pinned: the audio
	/// thread unpins them when it puts them on the tracks, userApply).
	void resolveUserSamples(UserSound& u) {
		for (int t = 0; t < kTracks; t++)
			u.sampleId[t] = static_cast<int16_t>(u.samplePath[t][0] ? samples.loadFile(u.samplePath[t]) : -1);
	}
	/// Lines "<kind> [<scene>] <track> <InsertState::write()>" of the inserts
	/// of `ins` (eight) that are not as new.
	static void writeTrackInserts(std::string& s, const char* kind, int scene, const core::InsertState* ins) {
		static const core::InsertState kNew;
		char text[core::kInsertTextMax];
		for (int t = 0; t < kTracks; t++) {
			if (ins[t] == kNew)
				continue;
			ins[t].write(text, sizeof(text));
			char head[24];
			if (scene >= 0)
				std::snprintf(head, sizeof(head), "%s %d %d ", kind, scene, t);
			else
				std::snprintf(head, sizeof(head), "%s %d ", kind, t);
			s += head;
			s += text;
			s += "\n";
		}
	}
	/// The rest of a line (from `q`) as an insert's text, into `ins` (one place:
	/// always PRE).
	static void readTrackInsert(const char* q, core::InsertState& ins) {
		char text[core::kInsertTextMax];
		size_t n = 0;
		while (*q == ' ')
			q++;
		while (q[n] && q[n] != '\n' && q[n] != '\r' && n + 1 < sizeof(text)) {
			text[n] = q[n];
			n++;
		}
		text[n] = 0;
		ins.read(text);
		ins.pos = core::INS_PRE;
	}
	/// And back: what the text does not say keeps its default (the first kit's
	/// neutral values, paramDefault()).
	static void userKitRead(UserSound& u, const char* text) {
		for (int i = 0; i < kParams; i++)
			u.param[i] = paramDefault(i);
		std::memset(u.names, 0, sizeof(u.names));
		std::memset(u.altMask, 0, sizeof(u.altMask));
		std::memset(u.alt, 0, sizeof(u.alt));
		u.scaleMask = 0;
		u.autoFill = 0;  // (lot2012 restes3) a kit of before: AUTO FILL OFF
		u.levels = u.hat909 = false;
		syncUnpack(u.sync, 0);
		for (core::InsertState& i : u.trackIns)
			i.clear();  // a kit of before: no track insert
		for (int t = 0; t < kTracks; t++) {
			u.sampleId[t] = -1;  // a kit of before: no sample
			u.samplePath[t][0] = 0;
		}
		const char* at = text ? text : "";
		char w[48];
		while (*at) {
			const char* q = nextWord(at, w, sizeof(w));
			char kind = w[0];
			int t = 0;
			if (!std::strcmp(w, "AFILL")) {  // (lot2012 restes3) the kit's AUTO FILL (before the 'A' of the alternate sounds)
				q = nextWord(q, w, sizeof(w));
				u.autoFill = clampInt(static_cast<int>(std::strtol(w, nullptr, 10)), 0, kAutoFills - 1);
				kind = 0;
				w[0] = 0;
			}
			else if (!std::strcmp(w, "LV")) {  // (lot 25)
				q = nextWord(q, w, sizeof(w));
				u.levels = std::strtol(w, nullptr, 10) != 0;
				kind = 0;
				w[0] = 0;
			}
			else if (!std::strcmp(w, "H909")) {  // (28/12)
				q = nextWord(q, w, sizeof(w));
				u.hat909 = std::strtol(w, nullptr, 10) != 0;
				kind = 0;
				w[0] = 0;
			}
			else if (!std::strcmp(w, "KSYNC")) {
				q = nextWord(q, w, sizeof(w));
				syncUnpack(u.sync, static_cast<int>(std::strtol(w, nullptr, 10)));
				kind = 0;
				w[0] = 0;
			}
			else if (kind == 'T' || kind == 'N' || kind == 'A') {
				q = nextWord(q, w, sizeof(w));
				t = clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1);
			}
			if (kind == 'N') {
				q = nextWord(q, w, sizeof(w));
				char n[9];
				std::snprintf(n, sizeof(n), "%s", std::strcmp(w, "-") ? w : "");
				for (char& ch : n)
					if (ch == '_')
						ch = ' ';
				std::memcpy(u.names[t], n, sizeof(n));
			}
			else if (!std::strcmp(w, "S")) {
				q = nextWord(q, w, sizeof(w));
				u.scaleMask = static_cast<uint8_t>(std::strtoul(w, nullptr, 10) & 0xFFu);
			}
			else if (!std::strcmp(w, "I")) {  // a track's insert (2026-11-02)
				q = nextWord(q, w, sizeof(w));
				readTrackInsert(q, u.trackIns[clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1)]);
			}
			else if (!std::strcmp(w, "P")) {  // a track's sample (2026-11-04): its path
				q = nextWord(q, w, sizeof(w));
				restOfLine(q, u.samplePath[clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1)], kSamplePathMax);
			}
			else if (kind == 'T' || kind == 'A' || kind == 'M') {
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char* eq = std::strchr(w, '=');
					if (!eq)
						continue;
					*eq = 0;
					float v = std::strtof(eq + 1, nullptr);
					if (kind == 'M') {
						for (int id = kMachineFirst; id < kParams; id++)
							if (!std::strcmp(machineDef(id).d.key, w))
								u.param[id] = clampF(v, machineDef(id).d.min, machineDef(id).d.max);
						continue;
					}
					int k = soundParamByKey(w);
					if (k < 0)
						continue;
					const ParamDef& d = soundParamDef(k);
					if (kind == 'T')
						u.param[soundParam(t, k)] = clampF(v, d.min, d.max);
					else {
						u.alt[t][k] = clampF(v, d.min, d.max);
						u.altMask[t] |= 1ull << k;
					}
				}
			}
			while (*q && *q != '\n')
				q++;
			at = *q ? q + 1 : q;
		}
	}


	// --- the sounds of a track, by instrument (Sounds.hpp, 2026-11-03) ---------------------
	// Shift + Browse = the sounds of the selected track by what they are (CH,
	// OH, KICK, CLAVE...): the factory's (the kits' sounds and the bare voices,
	// soundLibrary()), then the owner's (the User bank's files "SND <family>").
	// Moving through them plays each on the track (a preview: no Undo); Select
	// or the button under a name loads it (one entry of Undo); leaving gives
	// the track back what it had when nothing was loaded. User = the track's
	// sound saved alone into the bank, in its family.
	// (2026-11-03, "vide") Two views: by instrument (the twenty families) or
	// by machine (808, 909, CR-78, 606, SYNTH, ACOUSTIC, then MINE = his
	// sounds), each machine by instrument inside; Shift + encoder 1 switches
	// (right = by machine, left = by instrument), the highlight stays on its
	// sound. The first place of every list is EMPTY: the track silent (the
	// NONE voice at its init values); its preview is silence.
	//   pads rows 8-6  the twenty families (row 8 = KICK .. CYMBAL ...), the one shown white;
	//                  by machine: row 8 the machines and MINE, rows 7-6 the instruments of the one shown
	//   pads rows 5-2  the sounds of the list (32 a block): a pad = that sound, and a hit
	//   pad row 1      the eight tracks: a hit (the sound against the others)
	//   encoder 1      the family (the machine); Shift: the view; 2 the sound; 3 (a sound of his) its family, the file rewritten
	//   row above      the eight sounds of the page shown: a press = loaded
	//   scene buttons  the pages of the family (eight sounds a page; Shift: 9-16)
	//   In / Out       the track before / after (the one left gets its sound back)
	//   Delete + a button under one of his = deleted from the bank
	//   Browse         back (Shift + Browse too); any other button: back, then that button
	/// A track's sound alone: what the browser loads, keeps and gives back.
	struct TrackSound {
		float s[kSoundParams] = {};
		char name[9] = {};
		bool keepName = false;  // a bare voice: the track keeps its name
		uint64_t altMask = 0;
		float alt[kLockParams] = {};
		core::InsertState ins;  // the track's insert (a factory sound has none)
		bool scale = false;     // MACHINE 3/3 SCALE: its TUNE a degree of Core's key
		int16_t sampleId = -1;  // (2026-11-04) its sample (Samples.hpp), -1 = none
	};
	TrackSound genSnd[kTracks];  // (ultime) GEN SOUND: what each track gets on the bar (genSndMask)
	void takeTrackSound(int t, TrackSound& o) const {
		for (int k = 0; k < kSoundParams; k++)
			o.s[k] = param[soundParam(t, k)];
		std::memcpy(o.name, names[t], sizeof(o.name));
		o.keepName = false;
		o.altMask = engine.altMask[t];
		std::memcpy(o.alt, engine.alt[t], sizeof(o.alt));
		o.ins = engine.trackIns[t].s;
		o.scale = scaleOn(t);
		o.sampleId = engine.sampleId[t];
	}
	/// Sound `snd` on track `t`. `withScale`: the track's SCALE as the sound
	/// says first (a load, as a kit's); a preview leaves it as it is.
	void putTrackSound(int t, const TrackSound& snd, bool withScale) {
		pageSerial[t] = 0;
		if (withScale)
			setScale(t, snd.scale);
		for (int k = 0; k < kSoundParams; k++)
			param[soundParam(t, k)] = snd.s[k];
		if (!snd.keepName)
			std::memcpy(names[t], snd.name, sizeof(names[t]));
		engine.altMask[t] = snd.altMask;
		std::memcpy(engine.alt[t], snd.alt, sizeof(snd.alt));
		engine.trackIns[t].s = snd.ins;
		engine.sampleId[t] = snd.sampleId;
		paramsChanged = true;
	}
	/// (lot 25) The LEVEL of a sound set with the voices as they were (`on`), for a FORET with
	/// FO_LEVELS: it keeps the loudness it had (`s`: kSoundParams, its step-1 params first); its
	/// alternate sound too. `on` false: back, for a patch of before.
	static void relevel(float* s, uint64_t altMask, float* alt, bool on) {
		static_assert(TP_VOICE < TP_COUNT && TP_LEVEL < TP_COUNT, "VOICE and LEVEL side by side in a track");
		const int voice = static_cast<int>(std::lround(s[TP_VOICE]));
		s[TP_LEVEL] = levelledFor(s[TP_LEVEL], voice, on);
		if ((altMask >> TP_LEVEL) & 1ull)
			alt[TP_LEVEL] = levelledFor(alt[TP_LEVEL], (altMask >> TP_VOICE) & 1ull ? static_cast<int>(std::lround(alt[TP_VOICE])) : voice, on);
	}
	/// (28/12, analog) A sound whose voice is the 909's open hat, ride or crash, saved when their
	/// CTRL 1 was PEDAL / DAMP (a second DECAY) and their CTRL 2 BITS (nothing heard): the
	/// length goes to DECAY, TONE and METAL stand in the middle. The 909's kick and snare:
	/// their DECAY, now with the machine's length in its middle (decay909()). (The locks of steps stay.)
	static void hats909(float* s, uint64_t altMask, float* alt) {
		const int voice = static_cast<int>(std::lround(s[TP_VOICE]));
		s[TP_DECAY] = decay909(voice, s[TP_DECAY]);
		if ((altMask >> TP_DECAY) & 1ull)
			alt[TP_DECAY] = decay909(voice, alt[TP_DECAY]);
		const int k = voice - kPercFirst;
		if (k < perc::H909_OH || k > perc::H909_CRASH)
			return;
		const float per = std::log(k == perc::H909_OH ? 0.12f : 0.04f) / std::log(2.5f / 0.35f);  // of DECAY, for the whole pedal
		const bool altC1 = (altMask >> TP_C1) & 1ull, altDecay = (altMask >> TP_DECAY) & 1ull;
		if (altDecay)
			alt[TP_DECAY] = clampF(alt[TP_DECAY] + per * (altC1 ? alt[TP_C1] : s[TP_C1]), 0.f, 1.f);
		s[TP_DECAY] = clampF(s[TP_DECAY] + per * s[TP_C1], 0.f, 1.f);
		s[TP_C1] = s[TP_C2] = 0.5f;
		if (altC1)
			alt[TP_C1] = 0.5f;
		if ((altMask >> TP_C2) & 1ull)
			alt[TP_C2] = 0.5f;
	}
	bool old909 = false;  // the text just read is of before (no "hat909" in its FINAL line): the module turns its params too
	/// A sound of the library as a track's: no insert, SCALE off (a factory kit's).
	void itemSound(const SoundItem& it, TrackSound& o) const {
		std::memcpy(o.s, it.s, sizeof(o.s));
		std::snprintf(o.name, sizeof(o.name), "%s", it.name);
		o.keepName = it.bare();
		o.altMask = it.altMask;
		std::memcpy(o.alt, it.alt, sizeof(o.alt));
		if (opt(FO_LEVELS) && !it.bare())  // (lot 25) a kit's sound; a bare voice takes its level
			relevel(o.s, o.altMask, o.alt, true);
		o.ins.clear();
		o.ins.drive = it.drive;  // (v2 styles rythme) the kit's TYPE of DRIVE comes with the sound
		o.scale = false;
		o.sampleId = -1;
	}
	/// The sound of a bank file (its track 0) as a track's.
	static void userSound(const UserSound& u, TrackSound& o) {
		for (int k = 0; k < kSoundParams; k++)
			o.s[k] = u.param[soundParam(0, k)];
		std::memcpy(o.name, u.names[0], sizeof(o.name));
		o.keepName = !o.name[0];
		o.altMask = u.altMask[0];
		std::memcpy(o.alt, u.alt[0], sizeof(o.alt));
		o.ins = u.trackIns[0];
		o.scale = u.scaleMask & 1u;
		o.sampleId = u.sampleId[0];
	}
	/// What the sound of track `t` is (Families.hpp): by its name, then its voice.
	int trackSoundFamily(int t) const { return soundFamilyOf(names[t], voiceOf(t)); }

	struct SoundBrowse {
		bool open = false;
		int track = 0;
		int family = 0;            // by instrument: the fine family shown
		int machine = 0;           // by machine: the machine shown (kSoundMine = his sounds)
		int cursor = 0;            // in the list shown: EMPTY, the factory's, then his
		bool previewing = false;   // the track plays another sound than soundKeep
		int shown = -1;            // the place of the list the track plays (-1 = its own sound)
		int bankWait = -1;         // a file of the bank asked for (its place in the bank)
		bool commitWait = false;   // ... to be loaded when it comes in (else a preview)
		bool hitWait = false;      // ... and struck then
		int turn[3] = {};
		bool deleteHeld = false;
		uint64_t padTaken = 0;
		uint8_t lowerTaken = 0, sceneTaken = 0;
		uint32_t sampleWait = 0;   // (2026-11-04) a sample of the list asked for (the question's serial, 0 = none)
	} sounds;
	/// The view of the sounds (2026-11-03, "vide"): by instrument (CH, OH,
	/// KICK...) or by machine (808, 909, CR-78, 606, SYNTH, ACOUSTIC, MINE).
	/// Shift + encoder 1 switches; it stays for the next opening (not saved:
	/// where the hand browses, not the sound).
	bool soundsByMachine = false;
	TrackSound soundKeep;      // what the track had (or what was loaded last): leaving gives it back
	TrackSound soundShown;     // what the track plays as a preview
	TrackSound soundScratch;
	core::UserBank* bank = nullptr;  // the module's bank (his sounds), null = none (tests without one)
	int soundStale = -1;       // a file asked for a preview no longer wanted: dropped when it comes
	int soundTarget = -1, soundTargetFile = -1;  // the panel asked file soundTargetFile for track soundTarget
	int soundSaveAsked = -1;   // the panel: track n's sound saved (the module saves: its bank)
	bool soundPreviewSaid = false;  // a file came in as a preview: the module says so (not "loaded")
	static constexpr int kSoundPage = push::kRowButtons;  // eight a page (the row above the pads)
	static constexpr int kSoundPads = 32;                 // rows 5-2
	static constexpr int kSoundJumps = 16;                // by machine: rows 7-6, its instruments

	/// His sounds of family `f` in the bank: how many, and the bank's place of the i-th.
	int soundUserCount(int f) const {
		int n = 0;
		for (int i = 0; bank && i < bank->count(); i++)
			n += bank->tag(i) == soundTag(f);
		return n;
	}
	int soundUserAt(int f, int i) const {
		for (int b = 0; bank && b < bank->count(); b++)
			if (bank->tag(b) == soundTag(f) && i-- == 0)
				return b;
		return -1;
	}
	/// (2026-11-04) The samples of the folders in family `f` (0 until they are read).
	int sampleCount(int f) const {
		const SampleLibrary* L = samples.lib();
		return L ? L->count(f) : 0;
	}
	/// The sounds of family `f`: the factory's and his (EMPTY not counted).
	int soundCount(int f) const { return soundLibrary().countOf(f) + soundUserCount(f); }
	/// His sounds, every family (MINE, by family): how many, the bank's place of the i-th.
	int soundMineCount() const {
		int n = 0;
		for (int i = 0; bank && i < bank->count(); i++)
			n += isSoundTag(bank->tag(i));
		return n;
	}
	int soundMineAt(int i) const {
		for (int f = 0; f < kSoundFamilies; f++) {
			int nf = soundUserCount(f);
			if (i < nf)
				return soundUserAt(f, i);
			i -= nf;
		}
		return -1;
	}

	// The lists of the sounds (2026-11-03, "vide"): a list is a family (by
	// instrument) or a machine (by machine); its place 0 is EMPTY, then the
	// factory's sounds, then his.
	enum SoundKind { SK_NONE, SK_EMPTY, SK_LIB, SK_USER, SK_SAMPLE };
	/// (lot2012 graine2) By machine, after MINE (pad 8 of row 8): ATELIER's
	/// renders, the newest first (SK_SAMPLE of group kAtelierGroup), read again
	/// each time the sounds open (Samples::atelierScan).
	static constexpr int kSoundAtelier = kSoundMine + 1;  // SK_SAMPLE (2026-11-04): file = its family, lib = its index there
	struct SoundEntry {
		int kind = SK_NONE;
		int lib = -1;   // SK_LIB: an index of soundLibrary().item
		int file = -1;  // SK_USER: a place of the bank
		bool operator==(const SoundEntry& o) const { return kind == o.kind && lib == o.lib && file == o.file; }
	};
	/// How many places list `g` of a view has (EMPTY included).
	int soundListCount(bool byMachine, int g) const {
		if (!byMachine)
			return g < 0 || g >= kSoundFamilies ? 0 : 1 + soundCount(g) + sampleCount(g);
		if (g == kSoundMine)
			return 1 + soundMineCount();
		if (g == kSoundAtelier)
			return 1 + samples.atelierCount();  // (lot2012 graine2)
		return g < 0 || g > kSoundMine ? 0 : 1 + soundLibrary().countOfMachine(g);
	}
	SoundEntry soundListAt(bool byMachine, int g, int c) const {
		SoundEntry e;
		if (c < 0 || c >= soundListCount(byMachine, g))
			return e;
		if (c == 0) {
			e.kind = SK_EMPTY;
			return e;
		}
		const SoundLibrary& L = soundLibrary();
		c--;
		if (byMachine && g == kSoundAtelier) {  // (lot2012 graine2) a render of ATELIER
			e.kind = SK_SAMPLE;
			e.file = kAtelierGroup;
			e.lib = c;
			return e;
		}
		if (byMachine && g < kSoundMine) {
			e.kind = SK_LIB;
			e.lib = L.machineItem[L.machineFirst[g] + c];
			return e;
		}
		if (!byMachine && c < L.countOf(g)) {
			e.kind = SK_LIB;
			e.lib = L.first[g] + c;
			return e;
		}
		// (2026-11-04) After his sounds: the samples of the folders of that family.
		if (!byMachine && c >= soundCount(g)) {
			e.kind = SK_SAMPLE;
			e.file = g;
			e.lib = c - soundCount(g);
			return e;
		}
		e.file = byMachine ? soundMineAt(c) : soundUserAt(g, c - L.countOf(g));
		e.kind = e.file >= 0 ? SK_USER : SK_NONE;
		return e;
	}
	/// The place of `e` in list `g` of a view, -1 = not there.
	int soundListFind(bool byMachine, int g, const SoundEntry& e) const {
		int n = soundListCount(byMachine, g);
		for (int c = 0; c < n; c++)
			if (soundListAt(byMachine, g, c) == e)
				return c;
		return -1;
	}
	/// The list shown now.
	int soundGroup() const { return soundsByMachine ? sounds.machine : sounds.family; }
	int soundShownCount() const { return soundListCount(soundsByMachine, soundGroup()); }
	SoundEntry soundShownAt(int c) const { return soundListAt(soundsByMachine, soundGroup(), c); }
	/// Where the list shown starts when it is changed: its first sound (after EMPTY).
	int soundFirst() const { return soundShownCount() > 1 ? 1 : 0; }
	/// The fine family of an entry, -1 = EMPTY (or nothing).
	int soundEntryFamily(const SoundEntry& e) const {
		if (e.kind == SK_LIB)
			return soundLibrary().item[e.lib].family;
		if (e.kind == SK_USER && bank)
			return soundOfTag(bank->tag(e.file));
		if (e.kind == SK_SAMPLE)
			return e.file < kSampleGroups ? e.file : -1;  // (lot2012 graine2) ATELIER's: no family
		return -1;
	}
	/// The name of the list shown: "CH", "808".
	const char* soundGroupName() const {
		if (soundsByMachine && sounds.machine == kSoundAtelier)
			return "ATELIER";  // (lot2012 graine2)
		return soundsByMachine ? soundMachineName(sounds.machine) : kSoundFamilyName[clampInt(sounds.family, 0, kSoundFamilies - 1)];
	}
	/// The two words of place `c` of the list shown (the kit over the voice;
	/// "MINE" over the file; EMPTY). By machine, `b` is what the sound is (CH).
	void soundWords(int c, char* a, size_t as, char* b, size_t bs) const {
		SoundEntry e = soundShownAt(c);
		const SoundLibrary& L = soundLibrary();
		a[0] = b[0] = 0;
		if (e.kind == SK_EMPTY) {
			std::snprintf(a, as, "EMPTY");
			std::snprintf(b, bs, "-");
		}
		else if (e.kind == SK_LIB) {
			std::snprintf(a, as, "%s", L.item[e.lib].line1);
			std::snprintf(b, bs, "%s", soundsByMachine ? kSoundFamilyName[L.item[e.lib].family] : L.item[e.lib].line2);
		}
		else if (e.kind == SK_USER && bank) {
			std::snprintf(a, as, "%s", soundsByMachine ? kSoundFamilyName[clampInt(soundEntryFamily(e), 0, kSoundFamilies - 1)] : "MINE");
			std::snprintf(b, bs, "%s", bank->name(e.file));
		}
		else if (e.kind == SK_SAMPLE && e.file == kAtelierGroup) {  // (lot2012 graine2) "A:" + the render's first word
			if (const SampleFile* f = samples.atelierAt(e.lib)) {
				std::snprintf(a, as, "A:%.6s", f->a);
				std::snprintf(b, bs, "%s", f->b[0] ? f->b : "ATELIER");
			}
		}
		else if (e.kind == SK_SAMPLE) {
			const SampleLibrary* L = samples.lib();
			if (L && e.lib < L->count(e.file)) {  // "S:" + the file's first word: a sample, not a circuit
				const SampleFile& f = L->at(e.file, e.lib);
				std::snprintf(a, as, "S:%.6s", f.a);
				std::snprintf(b, bs, "%s", f.b[0] ? f.b : f.source == SRC_MINE ? "MINE" : "-");
			}
		}
	}
	/// The place of the factory's list that is this sound, -1 = none.
	static int soundFind(int f, const TrackSound& snd) {
		const SoundLibrary& L = soundLibrary();
		for (int i = 0; i < L.countOf(f); i++)
			if (soundIs(L.at(f, i), snd))
				return i;
		return -1;
	}
	static bool soundIs(const SoundItem& it, const TrackSound& snd) {
		bool same = it.altMask == snd.altMask;
		for (int k = 0; same && k < kSoundParams; k++)
			same = it.s[k] == snd.s[k];
		for (int k = 0; same && k < kLockParams; k++)
			same = !((it.altMask >> k) & 1ull) || it.alt[k] == snd.alt[k];
		return same;
	}
	/// EMPTY: the track silent. The NONE voice, every setting at its init
	/// value, no alternate sound, no insert, no name, SCALE off.
	static const SoundItem& emptyItem() {
		static const SoundItem it = [] {
			SoundItem e;
			SoundLibrary::bareSound(kNoneVoice, e);
			e.voice = static_cast<int16_t>(kNoneVoice);
			e.family = SF_NONE;
			return e;
		}();
		return it;
	}
	static void emptySound(TrackSound& o) {
		std::memcpy(o.s, emptyItem().s, sizeof(o.s));
		std::memset(o.name, 0, sizeof(o.name));
		o.keepName = false;
		o.altMask = 0;
		std::memset(o.alt, 0, sizeof(o.alt));
		o.ins.clear();
		o.scale = false;
		o.sampleId = -1;
	}
	static bool isEmptySound(const TrackSound& snd) { return soundIs(emptyItem(), snd); }
	/// A track is empty when its voice is NONE; the machine when all eight are.
	bool trackEmpty(int t) const { return voiceOf(t) == kNoneVoice; }
	bool machineEmpty() const {
		for (int t = 0; t < kTracks; t++)
			if (!trackEmpty(t))
				return false;
		return true;
	}
	/// The place of the list shown that is this sound: EMPTY, a factory's; -1 = none.
	int soundPlaceOf(const TrackSound& snd) const {
		if (isEmptySound(snd))
			return 0;
		if (std::lround(snd.s[TP_VOICE]) == kSampleVoice) {  // (2026-11-04) its sample, when it is in the list shown
			const SampleEntry* e = samples.pool.at(snd.sampleId);
			SoundEntry want;
			want.kind = SK_SAMPLE;
			want.file = e ? e->libGroup.load() : -1;
			want.lib = e ? e->libIndex.load() : -1;
			return e && e->libGroup >= 0 ? soundListFind(soundsByMachine, soundGroup(), want) : -1;
		}
		const SoundLibrary& L = soundLibrary();
		int n = soundShownCount();
		for (int c = 1; c < n; c++) {
			SoundEntry e = soundShownAt(c);
			if (e.kind == SK_LIB && soundIs(L.item[e.lib], snd))
				return c;
		}
		return -1;
	}
	/// By machine: the instruments of the list shown (rows 7-6), each the
	/// place of its first sound. How many (kSoundJumps at most).
	int soundJumps(int* place, int* family) const {
		int n = soundShownCount(), count = 0, last = -1;
		for (int c = 1; c < n && count < kSoundJumps; c++) {
			int f = soundEntryFamily(soundShownAt(c));
			if (f < 0 || f == last)
				continue;
			bool seen = false;
			for (int j = 0; j < count; j++)
				seen |= family[j] == f;
			last = f;
			if (seen)
				continue;
			place[count] = c;
			family[count++] = f;
		}
		return count;
	}

	/// (2026-11-05, rapport_machines FORET) The four free pads of rows 8-6 by
	/// instrument (after the twenty families): jumps in the family's list,
	/// EMPTY, CIRCUITS (the kits' sounds and the bare voices), MINE (his),
	/// SAMPLES (the folders'). The first place of that kind, -1 = none.
	static constexpr int kJumpPads = 4;
	static constexpr int kJumpKind[kJumpPads] = {SK_EMPTY, SK_LIB, SK_USER, SK_SAMPLE};
	int soundKindFirst(int kind) const {
		int n = soundShownCount();
		for (int c = 0; c < n; c++)
			if (soundShownAt(c).kind == kind)
				return c;
		return -1;
	}
	/// Shift + Browse: the sounds of track `t`, its list open (its family, or
	/// the machine of its voice), the highlight on the sound it plays (else on
	/// the bare voice it plays, else the first). An empty track opens on what
	/// that track is in the first kit (1 KICK, 3 CH...), EMPTY highlighted.
	void soundsOpen(int t) {
		t = clampInt(t, 0, kTracks - 1);
		sounds = SoundBrowse();
		sounds.open = true;
		sounds.track = t;
		takeTrackSound(t, soundKeep);
		// (2026-11-04) The samples of the folders come after the sounds of each
		// family: read (once) by the UI thread the first time the sounds open.
		if (!samples.lib())
			samples.scanWanted.store(true);
		samples.atelierWanted.store(true);  // (lot2012 graine2) a render made just now is listed
		const SoundLibrary& L = soundLibrary();
		bool empty = trackEmpty(t);
		sounds.family = empty ? L.homeFamily[t] : trackSoundFamily(t);
		int m = soundMachineOf(voiceOf(t));
		sounds.machine = m < 0 ? L.homeMachine[t] : m;
		int at = soundPlaceOf(soundKeep);
		sounds.shown = at;
		if (at < 0 && !empty) {
			int n = soundShownCount();
			for (int c = 1; c < n && at < 0; c++) {
				SoundEntry e = soundShownAt(c);
				if (e.kind == SK_LIB && L.item[e.lib].bare() && L.item[e.lib].voice == voiceOf(t))
					at = c;
			}
		}
		sounds.cursor = at < 0 ? (empty ? 0 : soundFirst()) : at;
		guide.say("SOUNDS %d:%.8s %.14s", t + 1, names[t][0] ? names[t] : "-",
		          soundsByMachine ? soundMachineLong(sounds.machine) : kSoundFamilyLong[sounds.family]);
	}
	/// Shift + encoder 1: by machine (`toMachine`) or by instrument. The
	/// highlight stays on the same sound (in the list where it is there).
	void soundsView(bool toMachine) {
		if (toMachine != soundsByMachine) {
			SoundEntry cur = soundShownAt(sounds.cursor), was = soundShownAt(sounds.shown);
			if (sounds.bankWait >= 0)
				soundStale = sounds.bankWait;  // a file on its way: no longer wanted
			sounds.bankWait = -1;
			sounds.commitWait = false;
			if (toMachine) {
				int m = cur.kind == SK_USER ? kSoundMine : cur.kind == SK_LIB ? soundMachineOf(soundLibrary().item[cur.lib].voice) : -1;
				if (m >= 0)
					sounds.machine = m;
			}
			else {
				int f = soundEntryFamily(cur);
				if (f >= 0)
					sounds.family = f;
			}
			soundsByMachine = toMachine;
			int at = soundListFind(toMachine, soundGroup(), cur);
			sounds.cursor = at < 0 ? 0 : at;
			sounds.shown = was.kind == SK_NONE ? -1 : soundListFind(toMachine, soundGroup(), was);
		}
		guide.say("SOUNDS BY %.7s: %.12s", soundsByMachine ? "MACHINE" : "INSTR", soundGroupName());
	}
	/// A scene comes: the track plays its own sound again, the browser stays open.
	void soundsRest() {
		if (!sounds.open || !sounds.previewing)
			return;
		putTrackSound(sounds.track, soundKeep, false);
		sounds.previewing = false;
		sounds.shown = -1;
	}
	/// Leaving: the track gets back what it had, when nothing was loaded.
	void soundsClose() {
		if (!sounds.open)
			return;
		if (sounds.previewing)
			putTrackSound(sounds.track, soundKeep, false);
		if (sounds.bankWait >= 0)
			soundStale = sounds.bankWait;
		sounds = SoundBrowse();  // a file of SAMPLES on its way: its answer finds no question (sampleWait 0)
	}
	void soundHit(int t, int velocity = 100) { engine.hitNow(clampInt(t, 0, kTracks - 1), hitVelocity(velocity), false); }
	/// Place `c` of the list shown played on the track (a preview, no Undo);
	/// `hit`: struck once too. EMPTY: silence.
	void soundPreview(int c, bool hit) {
		int n = soundShownCount();
		if (n <= 0)
			return;
		c = clampInt(c, 0, n - 1);
		sounds.cursor = c;
		SoundEntry e = soundShownAt(c);
		if (e.kind == SK_SAMPLE) {  // (2026-11-04) a file: asked for, played when it comes (takeSampleAnswers)
			if (sounds.bankWait >= 0)
				soundStale = sounds.bankWait;
			sounds.bankWait = -1;
			sounds.commitWait = false;
			sounds.hitWait = hit;
			sounds.sampleWait = sampleAsk(sounds.track, SP_PREVIEW, e.file, e.lib);
			return;
		}
		sounds.sampleWait = 0;
		if (e.kind == SK_EMPTY || e.kind == SK_LIB) {
			if (sounds.bankWait >= 0)
				soundStale = sounds.bankWait;
			sounds.bankWait = -1;
			sounds.commitWait = false;
			if (e.kind == SK_EMPTY)
				emptySound(soundShown);
			else
				itemSound(soundLibrary().item[e.lib], soundShown);
			putTrackSound(sounds.track, soundShown, false);
			sounds.previewing = true;
			sounds.shown = c;
			if (hit)
				soundHit(sounds.track);
			return;
		}
		int file = e.file;
		if (e.kind != SK_USER || file < 0 || !bank)
			return;
		if (sounds.bankWait >= 0 && sounds.bankWait != file)
			soundStale = sounds.bankWait;
		bank->askLoad(file);
		if (soundStale == file)
			soundStale = -1;
		sounds.bankWait = file;
		sounds.commitWait = false;
		sounds.hitWait = hit;
	}
	/// Sound `snd` loaded on track `t`: one entry of Undo (the sound it had
	/// before the previews), then the sound with its SCALE.
	void loadTrackSound(int t, const TrackSound& snd, const char* what, bool turned = false) {
		t = clampInt(t, 0, kTracks - 1);
		if (sounds.open && sounds.previewing && t == sounds.track) {
			putTrackSound(t, soundKeep, false);
			sounds.previewing = false;
		}
		char buf[48];
		std::snprintf(buf, sizeof(buf), "%d:%s %s", t + 1, names[t][0] ? names[t] : "-", what);
		if (turned)
			keepTurn(t, buf);  // (lot6) a turn of VOICE brought it
		else
			keep(buf);
		putTrackSound(t, snd, true);
		if (sounds.open && t == sounds.track)
			takeTrackSound(t, soundKeep);
		guide.say("%s", buf);
	}
	/// Sound `i` of the library (soundLibrary().item[i]) loaded on track `t` (the panel).
	void loadLibrarySound(int t, int i) {
		const SoundLibrary& L = soundLibrary();
		if (i < 0 || i >= L.count)
			return;
		if (sounds.open)
			soundsClose();
		const SoundItem& it = L.item[i];
		itemSound(it, soundScratch);
		char what[40];
		std::snprintf(what, sizeof(what), "%s %s %s", kSoundFamilyName[it.family], it.line1, it.line2);
		loadTrackSound(t, soundScratch, what);
	}
	/// EMPTY loaded on track `t` (the panel): the track silent, Undo takes it back.
	void loadEmptySound(int t) {
		if (sounds.open)
			soundsClose();
		emptySound(soundScratch);
		loadTrackSound(t, soundScratch, "EMPTY");
	}
	/// (ergo) INIT (Delete + Browse): the track selected keeps its VOICE (its sample, its slices),
	/// its name, its level, its choke group and, SCALE on, its note; the rest as the bare voice
	/// opens: no filter, LFO, drive, insert, send, own dynamics, alternate sound, route. The
	/// locks of its steps in the pattern that plays go, but the notes, levels and slices.
#ifdef PUSHRACK_APP
	void startAgain() {
		keep("Start again");
		const int i = engine.current;
		// TUNE is shared with the other patterns. Keep their SCALE and their locks.
		const uint8_t scale = scaleMask;
		scaleMask = 0;
		loadKit(0, false, false);
		scaleMask = engine.scaleMask = scale;
		for (int t = 0; t < kTracks; t++) {
			if (!scaleOn(t)) continue;
			float& tune = param[trackParam(t, TP_TUNE)];
			tune = convertTune(tune, voiceOf(t), false, voiceOf(t), true, c2Of(t));
		}
		genWaiting = mutWaiting = false;
		spaceRest();
		engine.dyn.clear();
		glideScene = -1;
		engine.patterns[i].clear();
		engine.pending.clear();
		engine.ins.s.clear();
		engine.queued = -1;
		sceneLevel.clear(i);
		setMuteBits(0);
		engine.solo = 0;
		mutesAsked.clear();
		wakeNow();
		takeSound(sceneSound[i]);
		sceneHand[i] = sceneSound[i];
	}
#endif
	void soundInit() {
		const int t = clampInt(track, 0, kTracks - 1), v = voiceOf(t);
		if (v == kNoneVoice) {
			guide.say("TRACK %d empty: a VOICE first", t + 1);
			return;
		}
		const bool smp = v == kSampleVoice;
		TrackSound& o = soundScratch;
		takeTrackSound(t, o);
		SoundItem bare;
		SoundLibrary::bareSound(v, bare);
		for (int k = 0; k < kSoundParams; k++) {
			const bool kept = k == TP_VOICE || (k == TP_LEVEL && o.s[k] > 0.1f) || (k == TP_TUNE && o.scale) || k == soundFx(TF_CHOKE) || (smp && k == TP_X3);
			if (!kept)
				o.s[k] = bare.s[k];
		}
		o.altMask = 0;
		std::memset(o.alt, 0, sizeof(o.alt));
		o.ins.clear();
		loadTrackSound(t, o, "INIT");  // the one entry of Undo: everything below is in it
		for (int k = 0; k < DS_COUNT; k++)
			engine.dyn.t[t][k] = DynState::def(k);
		engine.dyn.duckOwn[t] = 0;
		for (Step& st : trackData(t).steps)
			for (int i = st.nlocks - 1; i >= 0; i--) {
				const int id = st.lock[i].id;
				if (!pseudoLock(id) && id != TP_TUNE && id != TP_LEVEL && !(smp && id == TP_X3))
					st.clearLock(id);
			}
		char pre[4];
		std::snprintf(pre, sizeof(pre), "%d", t + 1);
		if (const int left = mod.initMods(modTable(), pre, true))
			guide.say("INIT %d:%s  %d MOD still on", t + 1, names[t], left);
		else
			guide.say("INIT %d:%s %s bare", t + 1, names[t], voiceShort(v));
	}
	/// Place `c` of the list shown loaded on the track (Select, the button under it).
	void soundLoad(int c) {
		int n = soundShownCount();
		if (c < 0 || c >= n)
			return;
		SoundEntry e = soundShownAt(c);
		char what[40];
		if (e.kind == SK_SAMPLE) {  // (2026-11-04) the file previewed: loaded; another: asked for, loaded when it comes
			sounds.cursor = c;
			if (sounds.shown == c && sounds.previewing && !sounds.sampleWait) {
				const SampleEntry* se = samples.pool.at(soundShown.sampleId);
				std::snprintf(what, sizeof(what), "SAMPLE %s", se ? se->name : "--");
				loadTrackSound(sounds.track, soundShown, what);
				return;
			}
			soundPreview(c, false);
			sounds.commitWait = true;
			return;
		}
		sounds.sampleWait = 0;
		if (e.kind == SK_EMPTY || e.kind == SK_LIB) {
			sounds.cursor = c;
			if (sounds.bankWait >= 0)
				soundStale = sounds.bankWait;
			sounds.bankWait = -1;
			if (e.kind == SK_EMPTY) {
				emptySound(soundShown);
				std::snprintf(what, sizeof(what), "EMPTY");
			}
			else {
				const SoundItem& it = soundLibrary().item[e.lib];
				itemSound(it, soundShown);
				std::snprintf(what, sizeof(what), "%s %s %s", kSoundFamilyName[it.family], it.line1, it.line2);
			}
			loadTrackSound(sounds.track, soundShown, what);
			sounds.shown = c;
			return;
		}
		int file = e.file;
		if (e.kind != SK_USER || file < 0 || !bank)
			return;
		sounds.cursor = c;
		if (sounds.shown == c && sounds.previewing && sounds.bankWait < 0) {
			std::snprintf(what, sizeof(what), "%s %s", kSoundFamilyName[clampInt(soundEntryFamily(e), 0, kSoundFamilies - 1)], bank->name(file));
			loadTrackSound(sounds.track, soundShown, what);
			return;
		}
		soundPreview(c, false);
		sounds.commitWait = true;  // loaded when the file comes in
	}
	/// A sound of the bank came in (userApply: userIn, the bank's place `file`, -1 = unknown).
	void soundIncoming(int file) {
		userSound(userIn, soundScratch);
		if (file >= 0 && file == soundStale) {
			soundStale = -1;  // asked for a preview no longer wanted
			return;
		}
		if (sounds.open && sounds.bankWait >= 0 && (file < 0 || file == sounds.bankWait)) {
			sounds.bankWait = -1;
			soundShown = soundScratch;
			sounds.shown = sounds.cursor;
			if (sounds.commitWait) {
				sounds.commitWait = false;
				char what[40];
				int f = bank && file >= 0 ? soundOfTag(bank->tag(file)) : -1;
				std::snprintf(what, sizeof(what), "%s %s", f >= 0 ? kSoundFamilyName[f] : soundGroupName(), bank && file >= 0 ? bank->name(file) : "MINE");
				loadTrackSound(sounds.track, soundShown, what);
				return;
			}
			putTrackSound(sounds.track, soundShown, false);
			sounds.previewing = true;
			soundPreviewSaid = true;
			if (sounds.hitWait)
				soundHit(sounds.track);
			return;
		}
		// From the panel, or from Browse's USER page: on the track asked, else the selected one.
		int t = file >= 0 && file == soundTargetFile && soundTarget >= 0 ? soundTarget : track;
		soundTarget = soundTargetFile = -1;
		if (sounds.open)
			soundsClose();
		char what[40];
		std::snprintf(what, sizeof(what), "sound %s loaded", file >= 0 && bank ? bank->name(file) : "MINE");
		loadTrackSound(t, soundScratch, what);
	}
	/// User in the sounds (or the panel's "Save this sound"): track `t`'s sound
	/// alone into userSnap, its family by its name and voice (the sound as
	/// loaded, not a preview).
	void soundCapture(int t) {
		t = clampInt(t, 0, kTracks - 1);
		if (sounds.open && sounds.previewing && t == sounds.track)
			soundScratch = soundKeep;
		else
			takeTrackSound(t, soundScratch);
		userSnap.what = USER_SOUND;
		userSnap.levels = opt(FO_LEVELS);
		for (int i = 0; i < kParams; i++)
			userSnap.param[i] = paramDefault(i);
		std::memset(userSnap.names, 0, sizeof(userSnap.names));
		std::memset(userSnap.altMask, 0, sizeof(userSnap.altMask));
		std::memset(userSnap.alt, 0, sizeof(userSnap.alt));
		for (core::InsertState& i : userSnap.trackIns)
			i.clear();
		userSnap.ins.clear();
		for (int k = 0; k < kSoundParams; k++)
			userSnap.param[soundParam(0, k)] = soundScratch.s[k];
		std::memcpy(userSnap.names[0], soundScratch.name, sizeof(userSnap.names[0]));
		userSnap.altMask[0] = soundScratch.altMask;
		std::memcpy(userSnap.alt[0], soundScratch.alt, sizeof(userSnap.alt[0]));
		userSnap.trackIns[0] = soundScratch.ins;
		userSnap.scaleMask = soundScratch.scale ? 1u : 0u;
		for (int k = 0; k < kTracks; k++)
			snapSample(userSnap, k, k == 0 ? soundScratch.sampleId : -1);
		int f = soundFamilyOf(soundScratch.name, static_cast<int>(std::lround(soundScratch.s[TP_VOICE])));
		userSnap.family = soundTag(f);
		guide.say("USER %d:%.8s sound (%.8s)", t + 1, soundScratch.name[0] ? soundScratch.name : "-", kSoundFamilyName[f]);
	}
	/// The text of a sound saved alone: the lines of a kit's text for one
	/// track (track 0): T, N, A, S, I (userKitRead reads it back).
	static std::string soundText(const UserSound& u) {
		std::string s;
		char buf[64];
		s += "T 0";
		for (int k = 0; k < kSoundParams; k++) {
			std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(u.param[soundParam(0, k)]));
			s += buf;
		}
		char clean[9];
		std::snprintf(clean, sizeof(clean), "%s", u.names[0]);
		for (char& ch : clean)
			if (ch == ' ')
				ch = '_';
		std::snprintf(buf, sizeof(buf), "\nN 0 %s\nA 0", clean[0] ? clean : "-");
		s += buf;
		for (int k = 0; k < kLockParams; k++)
			if ((u.altMask[0] >> k) & 1ull) {
				std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(u.alt[0][k]));
				s += buf;
			}
		std::snprintf(buf, sizeof(buf), "\nS %u\n", static_cast<unsigned>(u.scaleMask & 1u));
		s += buf;
		writeTrackInserts(s, "I", -1, u.trackIns);  // track 0's, the others are as new
		writeSamplePaths(s, u, 1);  // (2026-11-04) its sample
		return s;
	}
	/// The family of the sound of a bank file's text (its track 0): by its name and voice.
	static int soundTextFamily(const char* text) {
		auto u = std::make_unique<UserSound>();
		userKitRead(*u, text);
		return soundFamilyOf(u->names[0], static_cast<int>(std::lround(u->param[trackParam(0, TP_VOICE)])));
	}

	/// In / Out in the sounds: the track before / after (the one left gets its sound back).
	void soundsTrack(int t) {
		if (sounds.open)
			soundsClose();
		selectTrack(t);
		soundsOpen(t);
	}
	/// Every Push event while the sounds are up, before anything else. True:
	/// taken. False: the event goes on as ever (the sounds closed first when it
	/// is another button: "leaving").
	bool soundsEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		using push::Button;
		if (!sounds.open)
			return false;
		const int n = soundShownCount();
		switch (e.type) {
			case T::Button:
				if (e.button == Button::Shift)
					return false;
				if (e.button == Button::Browse) {
					if (e.down)
						soundsClose();
					return true;
				}
				if (e.button == Button::Delete) {
					sounds.deleteHeld = e.down;
					return e.down;  // its release goes on (the surface may have seen it down)
				}
				if (!e.down)
					return false;
				if (e.button == Button::Select) {
					soundLoad(sounds.cursor);
					return true;
				}
				if (e.button == Button::In || e.button == Button::Out) {
					soundsTrack((sounds.track + (e.button == Button::Out ? 1 : kTracks - 1)) % kTracks);
					return true;
				}
				soundsClose();  // leaving: the button does what it does
				return false;
			case T::Encoder: {
				int enc = static_cast<int>(e.encoder);
				if (enc > 2)
					return true;  // the other encoders rest while the sounds are up
				int& turn = sounds.turn[enc];
				if ((turn > 0 && e.delta < 0) || (turn < 0 && e.delta > 0))
					turn = 0;
				turn += e.delta;
				int moves = turn / core::Browse::kTurnsPerItem;
				turn -= moves * core::Browse::kTurnsPerItem;
				if (moves == 0)
					return true;
				if (enc == 0 && ctx.shift)
					soundsView(moves > 0);  // Shift + encoder 1: by machine (right) / by instrument (left)
				else if (enc == 0 && soundsByMachine) {
					int last = samples.atelierCount() > 0 ? kSoundAtelier : soundMineCount() > 0 ? kSoundMine : kSoundMine - 1;
					int to = clampInt(sounds.machine + moves, 0, last);
					if (to != sounds.machine) {
						sounds.machine = to;
						soundPreview(soundFirst(), !ctx.running);
					}
				}
				else if (enc == 0) {
					int to = clampInt(sounds.family + moves, 0, kSoundFamilies - 1);
					if (to != sounds.family) {
						sounds.family = to;
						soundPreview(soundFirst(), !ctx.running);
					}
				}
				else if (enc == 1 && n > 0)
					soundPreview(clampInt(sounds.cursor + moves, 0, n - 1), !ctx.running);
				else if (enc == 2 && bank) {
					// One of his: into another family (its file rewritten).
					SoundEntry it = soundShownAt(sounds.cursor);
					int f = soundEntryFamily(it);
					int to = soundFamilyTurn(f, moves);
					if (it.kind == SK_USER && f >= 0 && to != f) {
						bank->askTag(it.file, soundTag(to));
						guide.say("%s > %s", bank->name(it.file), kSoundFamilyName[to]);
					}
				}
				return true;
			}
			case T::EncoderTouch:
				if (static_cast<int>(e.encoder) < 3)
					sounds.turn[static_cast<int>(e.encoder)] = 0;
				return e.down;
			case T::LowerButton: {
				if (e.index >= push::kRowButtons)
					return false;
				if (!e.down) {
					bool mine = (sounds.lowerTaken >> e.index) & 1u;
					sounds.lowerTaken = static_cast<uint8_t>(sounds.lowerTaken & ~(1u << e.index));
					return mine;
				}
				sounds.lowerTaken = static_cast<uint8_t>(sounds.lowerTaken | (1u << e.index));
				int c = (sounds.cursor / kSoundPage) * kSoundPage + e.index;
				if (c >= n)
					return true;
				SoundEntry it = soundShownAt(c);
				if (sounds.deleteHeld && it.kind == SK_USER && bank) {
					if (sounds.shown == c && sounds.previewing) {
						putTrackSound(sounds.track, soundKeep, false);
						sounds.previewing = false;
					}
					sounds.shown = -1;
					bank->askDelete(it.file);
					sounds.cursor = clampInt(sounds.cursor, 0, n - 2 < 0 ? 0 : n - 2);
					return true;
				}
				soundLoad(c);
				return true;
			}
			case T::SceneButton: {
				if (e.index >= push::kSceneButtons)
					return false;
				if (!e.down) {
					bool mine = (sounds.sceneTaken >> e.index) & 1u;
					sounds.sceneTaken = static_cast<uint8_t>(sounds.sceneTaken & ~(1u << e.index));
					return mine;
				}
				sounds.sceneTaken = static_cast<uint8_t>(sounds.sceneTaken | (1u << e.index));
				int c = (e.index + (ctx.shift ? push::kSceneButtons : 0)) * kSoundPage;
				if (c < n)
					soundPreview(c, !ctx.running);
				return true;
			}
			case T::PadDown:
			case T::PadUp:
			case T::PadPressure: {
				int bit = e.row * 8 + e.col;
				if (e.type != T::PadDown) {
					bool mine = (sounds.padTaken >> bit) & 1ull;
					if (e.type == T::PadUp)
						sounds.padTaken &= ~(1ull << bit);
					return mine;
				}
				sounds.padTaken |= 1ull << bit;
				if (soundsByMachine && e.row >= (ctx.shift ? 3 : 5)) {
					// Row 8: the machines (and MINE), with Shift the drum boxes (rows 8 to 4); rows 7-6: the instruments of the one shown.
					int p = (7 - e.row) * 8 + e.col;
					if (p < 8 || (ctx.shift && p < 40)) {
						int m = soundMachinePad(p);
						if (m >= 0 && (m != kSoundAtelier || samples.atelierCount() > 0) && m != sounds.machine) {
							sounds.machine = m;
							soundPreview(soundFirst(), true);
						}
						else if (m == sounds.machine)
							soundHit(sounds.track, e.value);
						return true;
					}
					int place[kSoundJumps], family[kSoundJumps];
					int jumps = soundJumps(place, family);
					if (p - 8 < jumps)
						soundPreview(place[p - 8], true);
					return true;
				}
				if (e.row >= 5) {
					// Rows 8-6: the families.
					int to = (7 - e.row) * 8 + e.col;
					if (to >= kSoundFamilies && to < kSoundFamilies + kJumpPads) {
						// (2026-11-05) The four free pads: EMPTY, CIRCUITS, MINE, SAMPLES.
						static const char* const kJumpNames[kJumpPads] = {"EMPTY", "CIRCUITS", "MINE", "SAMPLES"};
						int c = soundKindFirst(kJumpKind[to - kSoundFamilies]);
						if (c >= 0)
							soundPreview(c, true);
						else
							guide.say("%s: none in %s", kJumpNames[to - kSoundFamilies], kSoundFamilyName[sounds.family]);
						return true;
					}
					if (to < kSoundFamilies && to != sounds.family) {
						sounds.family = to;
						soundPreview(soundFirst(), true);
					}
					else if (to == sounds.family)
						soundHit(sounds.track, e.value);
					return true;
				}
				if (e.row >= 1) {
					// Rows 5-2: the sounds of the block the highlight is in.
					int c = (sounds.cursor / kSoundPads) * kSoundPads + (4 - e.row) * 8 + e.col;
					if (c < n) {
						if (c == sounds.shown)
							soundHit(sounds.track, e.value);
						else
							soundPreview(c, true);
						sounds.cursor = c;
					}
					return true;
				}
				soundHit(e.col, e.value);  // row 1: the eight tracks
				return true;
			}
			default:
				return false;  // the strip (ENERGY), the pressure: as ever
		}
	}
	/// The hue of a family of sounds: that of its family of voices.
	static PushColor soundHue(int f) {
		static const PushColor hue[kVoiceFamilies] = {PushColor::Red, PushColor::Orange, PushColor::Yellow, PushColor::Lime, PushColor::Turquoise,
		                                              PushColor::Amber, PushColor::Sky, PushColor::Orchid, PushColor::Grey};
		return hue[kSoundBroad[clampInt(f, 0, kSoundFamilies - 1)]];
	}
	/// (lot 2412) The machine of pad `p` of row 8: the six of the library, MINE and ATELIER
	/// where they were; with Shift the drum boxes (boites/), on rows 8 to 4 (rows 5 and 4 are the sounds' again when Shift is let go). -1 = none.
	int soundMachinePad(int p) const {
		if (ctx.shift)
			return p < boites::kBoxes ? kSoundCircuits + p : -1;
		return p < kSoundCircuits ? p : p == kSoundCircuits ? kSoundMine : kSoundAtelier;
	}
	/// The hue of a machine (by machine, row 8); MINE is his colour (Orchid).
	static PushColor soundMachineHue(int m) {
		static const PushColor hue[kSoundAtelier + 1] = {PushColor::Red, PushColor::Orange, PushColor::Yellow, PushColor::Lime,
		                                                 PushColor::Sky, PushColor::Amber,
		                                                 // (lot 2412) DRM1, Mini Pops 7, ER-1, DR-110, Pulsar-23, KPR-77, Techstar
		                                                 PushColor::Turquoise, PushColor::Yellow, PushColor::Lime, PushColor::Orange, PushColor::Cyan, PushColor::Red, PushColor::Sky,
		                                                 // Machinedrum, Rytm, Nord Drum, Volca Kick, Volca Beats
		                                                 PushColor::Amber, PushColor::Orange, PushColor::Red, PushColor::Turquoise, PushColor::Lime,
		                                                 // (lot 2512) XBase, Perkons, Plumbutter, Hardcore, DMX
		                                                 PushColor::Yellow, PushColor::Cyan, PushColor::Sky, PushColor::Red, PushColor::Amber,
		                                                 // (lot 2512c) Tubes, Bent, Mouth, Vactrol, Mesh, Motors
		                                                 PushColor::Orange, PushColor::Lime, PushColor::Red, PushColor::Turquoise, PushColor::Yellow, PushColor::Sky,
		                                                 // (lot 2512d) Water, Glass, Paper, Wires, Phone, Radio, Fauna, Palmas
		                                                 PushColor::Cyan, PushColor::Turquoise, PushColor::Amber, PushColor::Yellow, PushColor::Red, PushColor::Sky, PushColor::Lime, PushColor::Orange,
		                                                 // (lot 2612) Disco, Larsen, Prepared, Scrap, Gated, Swarm
		                                                 PushColor::Yellow, PushColor::Red, PushColor::Turquoise, PushColor::Amber, PushColor::Sky, PushColor::Lime,
		                                                 // (28/12) TR-707
		                                                 PushColor::Orange,
		                                                 PushColor::Orchid, PushColor::Pink};  // (lot2012 graine2) ATELIER pink
		return hue[clampInt(m, 0, kSoundAtelier)];
	}
	/// The sounds over everything the surface drew (render()).
	void drawSounds(core::Canvas& cv) const {
		using push::ButtonColor;
		using push::Led;
		const int n = soundShownCount();
		const int t = sounds.track;
		char a[16], b[16], buf[48];
		for (int l = 0; l < push::kDisplayLines; l++)
			cv.setLine(l, "");
		std::snprintf(buf, sizeof(buf), "SOUNDS %d:%s", t + 1, names[t][0] ? names[t] : "-");
		cv.setBlock(0, 0, buf);
		std::snprintf(buf, sizeof(buf), "%s  %d/%d", soundGroupName(), n > 0 ? sounds.cursor + 1 : 0, n);
		cv.setBlock(0, 1, buf);
		SoundEntry cur = soundShownAt(sounds.cursor);
		if (soundsByMachine && cur.kind == SK_LIB) {
			const SoundItem& it = soundLibrary().item[cur.lib];
			std::snprintf(buf, sizeof(buf), "%.8s %.8s", it.line1, it.line2);
		}
		else {
			soundWords(sounds.cursor, a, sizeof(a), b, sizeof(b));
			std::snprintf(buf, sizeof(buf), "%.8s %.8s", a, b);
		}
		cv.setBlock(0, 2, buf);
		cv.setBlock(0, 3, sounds.bankWait >= 0 || sounds.sampleWait ? "reading..." : sounds.previewing ? "preview" : sounds.shown >= 0 ? "loaded" : "its own sound");
		int page = sounds.cursor / kSoundPage;
		for (int i = 0; i < kSoundPage; i++) {
			int c = page * kSoundPage + i;
			if (c >= n) {
				cv.setLower(i, ButtonColor::Off, Led::Off);
				continue;
			}
			soundWords(c, a, sizeof(a), b, sizeof(b));
			std::snprintf(buf, sizeof(buf), "%c%.7s", c == sounds.cursor ? '>' : soundShownAt(c).kind == SK_USER ? '*' : ' ', a);
			cv.setColumn(1, i, buf);
			std::snprintf(buf, sizeof(buf), "%.8s", b);
			cv.setColumn(2, i, buf);
			bool loaded = c == sounds.shown && !sounds.previewing;
			cv.setLower(i, loaded ? ButtonColor::Green : c == sounds.cursor ? ButtonColor::Yellow : ButtonColor::Amber,
			            loaded || c == sounds.cursor ? Led::Full : Led::Dim);
		}
		cv.setLine(3, soundsByMachine ? ctx.shift ? "DRMPER11P2KPTSMD|ARNDVKVBXBPKPBHC|DXTBBNMTLGMSMOWT|GLPPWRPHRDFAPLDS" : "enc1 MACHINE  Sh+enc1 INSTR  Sh+row8-4 BOXES  enc2 SOUND  User=save"
		                              : "enc1 FAMILY  Sh+enc1 MACHINES  enc2 SOUND  Select=load  User=save");
		if (soundsByMachine && ctx.shift && sounds.machine >= kSoundCircuits + 32 && sounds.machine < kSoundMine)  // (lot 2612) row 4: its names in full
			for (int i = 0; i < 8; i++)
				cv.setColumn(3, i, 32 + i < boites::kBoxes ? boites::kBoxName[32 + i] : "");
		// The pages of the list: the one shown bright.
		int pages = (n + kSoundPage - 1) / kSoundPage, base = ctx.shift ? push::kSceneButtons : 0;
		for (int s = 0; s < push::kSceneButtons; s++) {
			int p = base + s;
			cv.setScene(s, p >= pages ? ButtonColor::Off : p == page ? ButtonColor::Yellow : ButtonColor::Amber, p >= pages ? Led::Off : p == page ? Led::Full : Led::Dim);
		}
		// Rows 8-6: the families (by instrument); the machines, then the
		// instruments of the one shown (by machine).
		if (soundsByMachine) {
			bool mine = soundMineCount() > 0, atelier = samples.atelierCount() > 0;
			for (int i = 0; i < (ctx.shift ? 40 : 8); i++) {
				int m = soundMachinePad(i);
				cv.setPad(7 - i / 8, i % 8, m < 0 || (m == kSoundAtelier && !atelier) ? PushColor::Off : m == sounds.machine ? PushColor::White
				                : m == kSoundMine && !mine ? push::dark(soundMachineHue(m)) : push::dim(soundMachineHue(m)));
			}
			int place[kSoundJumps], family[kSoundJumps];
			int jumps = soundJumps(place, family);
			int here = soundEntryFamily(cur);
			for (int i = ctx.shift ? kSoundJumps : 0; i < kSoundJumps; i++)
				cv.setPad(6 - i / 8, i % 8, i >= jumps ? PushColor::Off : family[i] == here ? PushColor::White : push::dim(soundHue(family[i])));
		}
		else {
			for (int i = 0; i < 24; i++)
				cv.setPad(7 - i / 8, i % 8, i >= kSoundFamilies ? PushColor::Off : i == sounds.family ? PushColor::White : push::dim(soundHue(i)));
			// (2026-11-05) The four jumps after the families: EMPTY grey, CIRCUITS
			// the family's hue, MINE orchid, SAMPLES cyan; white = the highlight is
			// there, dark = none of that kind in the list.
			static const PushColor kJumpHue[kJumpPads] = {PushColor::Grey, PushColor::Amber, PushColor::Orchid, PushColor::Cyan};
			for (int j = 0; j < kJumpPads && kSoundFamilies + j < 24; j++) {
				int i = kSoundFamilies + j;
				int first = soundKindFirst(kJumpKind[j]);
				PushColor h = j == 1 ? soundHue(sounds.family) : kJumpHue[j];
				cv.setPad(7 - i / 8, i % 8, first < 0 ? PushColor::Off : cur.kind == kJumpKind[j] ? PushColor::White : push::dim(h));
			}
		}
		// Rows 5-2: the sounds of the block (EMPTY grey, his orchid); row 1 the eight tracks.
		int block = (sounds.cursor / kSoundPads) * kSoundPads;
		PushColor hue = soundsByMachine ? soundMachineHue(sounds.machine) : soundHue(sounds.family);
		for (int i = soundsByMachine && ctx.shift ? 16 : 0; i < kSoundPads; i++) {  // (rows 5 and 4 are the last boxes' while Shift is held)
			int c = block + i;
			int kind = c < n ? soundShownAt(c).kind : SK_NONE;
			PushColor col = c >= n ? PushColor::Off
			              : c == sounds.cursor ? PushColor::White
			              : c == sounds.shown ? push::light(hue)
			              : kind == SK_EMPTY ? push::dark(PushColor::Grey)
			              : kind == SK_USER ? PushColor::Orchid : push::dark(hue);
			cv.setPad(4 - i / 8, i % 8, col);
		}
		for (int k = 0; k < kTracks; k++) {
			PushColor h = kTrackHue[k];
			bool flashing = engine.voice[k].flash > 0.f;
			cv.setPad(0, k, flashing ? PushColor::White : k == t ? h : push::dark(h));
		}
	}

	// --- SAMPLE (2026-11-04, "ajoute des samples à FORÊT") ------------------------------------
	// A track's voice may be SAMPLE (Library.hpp): it plays a one-shot file
	// (SampleVoice.hpp), its id in engine.sampleId. The files are read off
	// the audio thread (Samples.hpp): the audio thread asks (sampleAsk), the
	// UI thread answers (Samples::service, each frame of the panel), the
	// answer is taken here (takeSampleAnswers). An id travels as the track's
	// alternate sound does: the Undo, the scenes (AUTO STORE too), the bank's
	// kits and sounds (by path), the patch (by path, a copy in its storage).
	// Nothing names an id any more (sampleGc): the file is freed, UI side.
	//   Push: Shift + Browse, by instrument: each family lists its samples
	//   ("S:" + the file's name) after its own sounds and his; moving plays
	//   one on the track, Select loads it, as any sound of the list. VOICE on
	//   a SAMPLE track = the next / previous file of its family; FAMILY = the circuits.
	foret::Samples samples;
	uint32_t sampleSerial = 0;              // the last question's number
	uint32_t pageSerial[kTracks] = {};  // cancel a pending file when another sound takes its place
	uint32_t turnSerial[kTracks] = {};      // a VOICE turn's file on its way (0 = none)
	// (lot6) The gesture of VOICE that asked for it, and its entry of Undo when it has one already:
	// from the circuits into the files and on, one turn is one Undo (it was one a file, and more).
	int turnGesture[kTracks] = {};
	unsigned turnEntry[kTracks] = {};
	bool turnKept[kTracks] = {};
	void keepTurn(int t, const char* what) {
		if (turnKept[t] && undo.canUndo() && undo.serial == turnEntry[t])
			return;
		keepGesture(turnGesture[t], what);
	}
	int16_t turnGroup[kTracks] = {}, turnIndex[kTracks] = {};
	int sampleGcCount = 0;
	static constexpr int kSampleGcSamples = 12000;  // the pool looked over about four times a second

	const SampleEntry* trackSample(int t) const { return samples.pool.at(t >= 0 && t < kTracks ? engine.sampleId[t] : -1); }
	/// The display's word for track `t`'s sample: its name, MISSING (the file
	/// was not found), BAD (no WAV / AIFF it reads), FULL (no memory left), "--" (none).
	void sampleWordOf(int t, char* out, size_t size) const {
		const SampleEntry* e = trackSample(t);
		if (!e)
			std::snprintf(out, size, "--");
		else if (e->status == SST_MISSING)
			std::snprintf(out, size, "MISSING");
		else if (e->status == SST_BAD)
			std::snprintf(out, size, "BAD");
		else if (e->status == SST_FULL)
			std::snprintf(out, size, "FULL");
		else
			std::snprintf(out, size, "%s", e->word1[0] ? e->word1 : e->word2);
	}
	/// What track `t`'s sample is: its file's family, else the track's name's.
	int sampleFamilyOfTrack(int t) const {
		const SampleEntry* e = trackSample(t);
		if (e && e->family >= 0 && e->family < SF_NONE)
			return e->family;
		return soundFamilyOf(names[t], kSampleVoice);
	}
	/// A folder above the file can supply a family its own name did not give.
	int pageSampleFamily(int t) const {
		const SampleEntry* e = trackSample(t);
		const int g = e ? e->libGroup.load() : -1;
		return g >= 0 && g < SF_NONE ? g : sampleFamilyOfTrack(t);
	}
	/// A question to the UI thread: file `index` of group `g` for track `t`.
	/// Its number (0: the queue is full, nothing asked).
	uint32_t sampleAsk(int t, uint8_t purpose, int g, int index) {
		SampleAsk a;
		if (++sampleSerial == 0)
			sampleSerial = 1;
		a.serial = sampleSerial;
		a.track = static_cast<int8_t>(clampInt(t, 0, kTracks - 1));
		a.purpose = purpose;
		a.group = static_cast<int16_t>(g);
		a.index = static_cast<int16_t>(index);
		if (!samples.lib())
			samples.scanWanted.store(true);
		return samples.asks.push(a) ? a.serial : 0u;
	}
	/// Sample `id` as the sound `base` with it: VOICE SAMPLE, the name of its
	/// family; its controls at their init (the whole file, as recorded, 0 dB)
	/// unless `base` played a sample already (they stay, as a turn of VOICE
	/// keeps them). The rest (LEVEL, PAN, the chain, the insert, the alternate
	/// sound, SCALE) is `base`'s.
	void sampleSound(const TrackSound& base, int id, TrackSound& o) const {
		o = base;
		if (std::lround(base.s[TP_VOICE]) != kSampleVoice) {
			const lib::InstrumentInfo& info = sampleInfo();
			for (int i = 0; i < lib::kControls; i++)
				o.s[controlParam(i)] = info.init[i];
		}
		o.s[TP_VOICE] = static_cast<float>(kSampleVoice);
		const SampleEntry* e = samples.pool.at(id);
		int f = e ? static_cast<int>(e->family) : static_cast<int>(SF_NONE);
		o.keepName = f == SF_NONE && base.name[0];  // a file that says nothing: the track keeps its name
		std::snprintf(o.name, sizeof(o.name), "%s", sampleTrackName(f));
		o.sampleId = static_cast<int16_t>(id);
	}
	/// Sample `id` loaded on track `t` (one entry of Undo), as a sound of the
	/// browser is; `id` is unpinned (the track names it now).
	void sampleLoad(int t, int id, bool turned = false) {
		t = clampInt(t, 0, kTracks - 1);
		takeTrackSound(t, soundScratch);
		if (sounds.open && sounds.previewing && t == sounds.track)
			soundScratch = soundKeep;
		TrackSound base = soundScratch;
		sampleSound(base, id, soundScratch);
		const SampleEntry* e = samples.pool.at(id);
		char what[48];
		std::snprintf(what, sizeof(what), "SAMPLE %s%s", e ? e->name : "--", e && e->status == SST_MISSING ? " MISSING" : "");
		loadTrackSound(t, soundScratch, what, turned);
		samples.pool.unpin(id);
		if (e && e->keyRoot >= 0) {  // (lot1512 liste, 19) its key, said
			core::KeyGuess k;
			k.root = e->keyRoot;
			k.minor = e->keyMinor;
			char kn[8];
			core::keyName(k, kn, sizeof(kn));
			guide.say("SAMPLE %.14s: key %s", e->name, kn);
		}
		breakArrived(t);  // (sons2, breaks) a break: an empty track gets it as played, in the same Undo
	}
	/// (lot1512 liste, 19) Track `t`'s sample tuned into Core's key: TUNE (whole semitones,
	/// 0.5 = as recorded) moved by the shift of its key onto Core's (-6..+5), from as
	/// recorded. One entry of Undo. A track in the key (scale on): TUNE is a degree there.
	int keyShiftOf(int t) const {
		if (voiceOf(t) != kSampleVoice)
			return 99;
		const SampleEntry* e = samples.pool.at(engine.sampleId[t]);
		if (!e || e->keyRoot < 0)
			return 99;
		bool minor = false;
		for (int i = 0; i < engine.key.size && i < acoustic::Key::kMax; i++)
			minor = minor || engine.key.semis[i] == 3;
		return core::keyShift(e->keyRoot, e->keyMinor, ((engine.key.root % 12) + 12) % 12, minor);
	}
	void keyFit(int t) {
		t = clampInt(t, 0, kTracks - 1);
		const int st = keyShiftOf(t);
		if (st == 99) {
			guide.say("KEY: no key found in the sample");
			return;
		}
		if (scaleOn(t)) {
			guide.say("KEY: the track plays in the key");
			return;
		}
		keepGesture(G_PARAM + 2 + 8 * t, "sample in the key");
		param[trackParam(t, TP_TUNE)] = 0.5f + static_cast<float>(st) / 48.f;
		paramsChanged = true;
		guide.say("KEY: sample %+d st into Core's key", st);
	}
	/// The answers of the UI thread (process()).
	void takeSampleAnswers() {
		SampleAnswer a;
		while (samples.answers.pop(a)) {
			int t = clampInt(a.track, 0, kTracks - 1);
			const SampleEntry* e = samples.pool.at(a.id);
			if (a.purpose == SP_LOAD) {
				if (a.serial == pageSerial[t]) {
					pageSerial[t] = 0;
					if (a.id >= 0) {
						sampleLoad(t, a.id);
						soundHit(t);
					}
				}
			}
			else if (a.purpose == SP_ENTER) {
				// (2026-11-05) VOICE past the family's circuits: its first file, a
				// sound of the track as the browser loads it (its own Undo).
				if (a.serial == turnSerial[t]) {
					turnSerial[t] = 0;
					if (voiceOf(t) != kSampleVoice && a.id >= 0) {
						sampleLoad(t, a.id, true);
						int g = clampInt(a.group, 0, kSoundFamilies - 1);
						if (a.group == kRecGroup)  // (2026-11-05) wave 3
							guide.say("%d:%s REC %d/%d %s", t + 1, names[t], a.index + 1, core::SliceShelf::get().count.load(), e ? e->name : "--");
						else
							guide.say("%d:%.8s %.6s S%d/%d %.7s", t + 1, names[t], kSoundFamilyName[g], a.index + 1, samples.lib() ? samples.lib()->count(a.group) : 0,
							          e ? e->name : "--");
					}
				}
			}
			else if (a.purpose == SP_TURN) {
				if (a.serial == turnSerial[t]) {
					turnSerial[t] = 0;
					if (voiceOf(t) == kSampleVoice && a.id >= 0) {
						keepTurn(t, "sample");
						engine.sampleId[t] = a.id;
						if (a.group == kRecGroup)  // (2026-11-05) wave 3: a slice of RECOLTE
							guide.say("%d:%s REC %d/%d  %s", t + 1, names[t], a.index + 1, core::SliceShelf::get().count.load(), e ? e->name : "--");
						else if (a.group == kAtelierGroup)  // (lot2012 graine2)
							guide.say("%d:%.6s ATELIER %d/%d %.8s", t + 1, names[t], a.index + 1, samples.atelierCount(), e ? e->name : "--");
						else
							guide.say("%d:%.6s SMP %.5s %d/%d %.6s", t + 1, names[t], kSoundFamilyName[clampInt(a.group, 0, kSoundFamilies - 1)], a.index + 1,
							          samples.lib() ? samples.lib()->count(a.group) : 0, e ? e->name : "--");
					}
				}
			}
			else if (a.purpose == SP_REC) {
				// (2026-11-05) wave 3: Duplicate + Browse, REC 1 as the track's sound.
				if (a.serial == turnSerial[t]) {
					turnSerial[t] = 0;
					if (a.id >= 0) {
						sampleLoad(t, a.id);
						if (!breakOf(t))  // (sons2, breaks) a break said it (sampleLoad)
							guide.say("%d:%.6s REC1 %.8s VOICE=next", t + 1, names[t], e ? e->name : "--");
					}
					else
						guide.say("REC: no slice (RECOLTE slice+Dupl)");
				}
			}
			else if (sounds.open && sounds.sampleWait && a.serial == sounds.sampleWait && t == sounds.track) {
				sounds.sampleWait = 0;
				sampleSound(soundKeep, a.id, soundShown);
				SoundEntry want;
				want.kind = SK_SAMPLE;
				want.file = a.group;
				want.lib = a.index;
				sounds.shown = soundListFind(soundsByMachine, soundGroup(), want);
				if (sounds.commitWait) {
					sounds.commitWait = false;
					char what[48];
					std::snprintf(what, sizeof(what), "SAMPLE %s", e ? e->name : "--");
					loadTrackSound(t, soundShown, what);
				}
				else {
					putTrackSound(t, soundShown, false);
					sounds.previewing = true;
					if (sounds.hitWait)
						soundHit(t);
					if (e && e->status != SST_OK)
						guide.say("SAMPLE %s: %s", e->name, e->status == SST_MISSING ? "not found" : e->status == SST_FULL ? "no memory left" : "cannot read it");
				}
			}
			samples.pool.unpin(a.id);
		}
	}
	/// (2026-11-05, rapport_machines FORET #1: "des samples direct dans les
	/// hats, clave, bongo, pas un browse par piste") A turn of VOICE on track
	/// `t` walks on past the last circuit voice of its fine family into the
	/// family's samples (his first, then Ableton's: the library's order),
	/// "CH 9/9 808 CH" > "CH S1/40 Hat Tight", and back from the first file to
	/// the last circuit voice. True: the turn was that (or a file is on its
	/// way); false: an ordinary turn of VOICE (inside the circuits).
	bool voiceIntoSamples(int t, int delta, int gesture) {
		if (t < 0 || t >= kTracks || delta == 0)
			return false;
		turnGesture[t] = gesture;
		turnKept[t] = undo.gesture == gesture;
		if (turnKept[t])
			undo.idle = 0.f;  // a turn whose file is still read is a turn too: the gesture stays open
		turnEntry[t] = undo.serial;
		int v = voiceOf(t);
		if (v == kSampleVoice) {
			sampleTurn(t, delta);
			return true;
		}
		if (delta < 0 || voiceTurnInFamily(v, delta) != v)
			return false;  // not at the end of the family's circuits
		int sf = voiceSoundFamily(v);
		if (sf < 0 || sf >= kSampleGroups || sf == SF_NONE)
			return false;
		const SampleLibrary* L = samples.lib();
		if (!L) {
			samples.scanWanted.store(true);
			guide.say("SAMPLES: reading the folders...");
			return true;
		}
		int ent = sf;
		if (L->count(sf) <= 0) {
			// (2026-11-05) wave 3: no file in the family: RECOLTE's slices (REC 1..n), else as before.
			if (core::SliceShelf::get().count.load(std::memory_order_acquire) <= 0)
				return false;  // VOICE stops at its end
			ent = kRecGroup;
		}
		if (turnSerial[t])
			return true;  // one on its way
		uint32_t s = sampleAsk(t, SP_ENTER, ent, 0);
		if (!s)
			return true;
		turnSerial[t] = s;
		turnGroup[t] = static_cast<int16_t>(ent);
		turnIndex[t] = 0;
		return true;
	}
	/// (2026-11-05) Before the first file of family `g`: track `t` back to the
	/// last circuit voice of the family (one entry of Undo, as a turn of VOICE).
	void sampleBack(int t, int g) {
		int vs[kOrderCount];
		int n = voicesOfSound(g, vs);
		if (n <= 0) {
			guide.say("SAMPLES %s: first file", kSoundFamilyName[clampInt(g, 0, kSoundFamilies - 1)]);
			return;
		}
		keepTurn(t, "VOICE");
		const int was = voiceOf(t);
		param[trackParam(t, TP_VOICE)] = static_cast<float>(vs[n - 1]);
		settleVoice(t, was, vs[n - 1]);
		paramsChanged = true;
		rememberVoice(t, vs[n - 1]);
		sayVoice(names[t], vs[n - 1]);
	}
	/// VOICE turned on a track that plays SAMPLE: the next (`delta` > 0) or the
	/// previous file of its group in the folders; stops at the ends.
	void sampleTurn(int t, int delta) {
		const SampleLibrary* L = samples.lib();
		if (!L) {
			samples.scanWanted.store(true);
			guide.say("SAMPLES: reading the folders...");
			return;
		}
		int g, i;
		if (turnSerial[t]) {  // one on its way: from it
			g = turnGroup[t];
			i = turnIndex[t];
		}
		else {
			const SampleEntry* e = trackSample(t);
			g = e && e->libGroup >= 0 ? e->libGroup.load() : sampleFamilyOfTrack(t);
			i = e && e->libGroup >= 0 ? e->libIndex.load() : -1;
		}
		// (2026-11-05) wave 3: REC 1..n (RECOLTE's slices) after the last file of
		// the family; before REC 1, the family's last file (or its circuits).
		int recs = core::SliceShelf::get().count.load(std::memory_order_acquire);
		if (g == kAtelierGroup) {  // (lot2012 graine2) a render of ATELIER: the next / previous render, stops at the ends
			int to = i + (delta > 0 ? 1 : -1);
			if (to < 0 || to >= samples.atelierCount())
				return;
			if (uint32_t s = sampleAsk(t, SP_TURN, kAtelierGroup, to)) {
				turnSerial[t] = s;
				turnGroup[t] = static_cast<int16_t>(kAtelierGroup);
				turnIndex[t] = static_cast<int16_t>(to);
			}
			return;
		}
		if (g == kRecGroup) {
			int to = i + (delta > 0 ? 1 : -1);
			if (to >= recs)
				return;
			if (to >= 0) {
				if (uint32_t s = sampleAsk(t, SP_TURN, kRecGroup, to)) {
					turnSerial[t] = s;
					turnGroup[t] = static_cast<int16_t>(kRecGroup);
					turnIndex[t] = static_cast<int16_t>(to);
				}
				return;
			}
			g = clampInt(sampleFamilyOfTrack(t), 0, kSampleGroups - 1);
			int last = L->count(g) - 1;
			if (last < 0) {
				sampleBack(t, g);
				return;
			}
			if (uint32_t s = sampleAsk(t, SP_TURN, g, last)) {
				turnSerial[t] = s;
				turnGroup[t] = static_cast<int16_t>(g);
				turnIndex[t] = static_cast<int16_t>(last);
			}
			return;
		}
		g = clampInt(g, 0, kSampleGroups - 1);
		int n = L->count(g);
		if (delta > 0 && recs > 0 && (n <= 0 || i >= n - 1)) {
			if (uint32_t s = sampleAsk(t, SP_TURN, kRecGroup, 0)) {
				turnSerial[t] = s;
				turnGroup[t] = static_cast<int16_t>(kRecGroup);
				turnIndex[t] = 0;
			}
			return;
		}
		if (n <= 0 && delta < 0) {
			sampleBack(t, g);  // (2026-11-05) back to the circuits of the family
			return;
		}
		if (n <= 0) {
			guide.say("SAMPLES %s: no file", kSoundFamilyName[g]);
			return;
		}
		int to = clampInt(i + (delta > 0 ? 1 : -1), 0, n - 1);
		if (to == i && delta < 0 && i == 0) {
			sampleBack(t, g);  // (2026-11-05) before the first file: the circuits again
			return;
		}
		if (to == i)
			return;
		uint32_t s = sampleAsk(t, SP_TURN, g, to);
		if (!s)
			return;
		turnSerial[t] = s;
		turnGroup[t] = static_cast<int16_t>(g);
		turnIndex[t] = static_cast<int16_t>(to);
	}
	/// (2026-11-05) wave 3: Duplicate + Browse = REC 1 (the last slice copied on
	/// RECOLTE) as the sound of track `t` (one entry of Undo, as the browser).
	void recPaste(int t) {
		t = clampInt(t, 0, kTracks - 1);
		if (core::SliceShelf::get().count.load(std::memory_order_acquire) <= 0) {
			guide.say("REC: no slice (RECOLTE slice+Dupl)");
			return;
		}
		if (uint32_t s = sampleAsk(t, SP_REC, kRecGroup, 0)) {
			turnSerial[t] = s;
			turnGroup[t] = static_cast<int16_t>(kRecGroup);
			turnIndex[t] = 0;
		}
	}
	/// The ids nothing names any more (the tracks, the scenes, the sixteen
	/// levels of Undo, the bank's sounds, the browser) and no voice plays:
	/// emptied, their files handed back to the UI thread to free.
	void sampleGc() {
		samples.pool.flush();  // (2026-11-04, fiabilité) the entries let go while the trash was full
		int held = 0;  // (relecture) no sample anywhere: nothing to look for in the scenes and the Undo
		while (held < kSampleSlots && !samples.pool.table.get(held))
			held++;
		if (held == kSampleSlots)
			return;
		uint64_t used[kSampleSlots / 64] = {};
		auto mark = [&](int id) {
			if (id >= 0 && id < kSampleSlots)
				used[id >> 6] |= 1ull << (id & 63);
		};
		auto markScenes = [&](const SceneSound* sc) {
			for (int p = 0; p < kPatterns; p++)
				for (int t = 0; t < kTracks; t++)
					mark(sc[p].sampleId[t]);
		};
		for (int t = 0; t < kTracks; t++) {
			mark(engine.sampleId[t]);
			mark(userSnap.sampleId[t]);
			mark(userIn.sampleId[t]);
		}
		markScenes(sceneSound);
		markScenes(sceneHand);  // (2026-11-05) the scenes as stored by hand
		for (const auto& en : undo.entry) {
			for (int t = 0; t < kTracks; t++)
				mark(en.state.sampleId[t]);
			markScenes(en.state.sceneSound);
			markScenes(en.state.sceneHand);
		}
		mark(soundKeep.sampleId);
		mark(soundShown.sampleId);
		mark(soundScratch.sampleId);
		for (int id = 0; id < kSampleSlots; id++) {
			if ((used[id >> 6] >> (id & 63)) & 1ull)
				continue;
			const SampleData* d = samples.pool.table.get(id);
			if (!d)
				continue;
			bool playing = false;
			for (int t = 0; t < kTracks && !playing; t++) {
				const SampleVoice& sv = engine.voice[t].circuit.sampleVoice;
				const SampleVoice& sl = engine.voice[t].sampleLayer;  // (v3 couches) the SAMPLE layer, OWN
				playing = sv.src == d || sv.next == d || engine.voice[t].circuit.nextSample == d || sl.src == d || sl.next == d;
			}
			if (!playing)
				samples.pool.release(id);
		}
	}

	// --- persistence ------------------------------------------------------------------------

	/// Everything the patch keeps that is not a Rack param, as text. Keywords
	/// first; a reader skips what it does not know (later steps add theirs).
	///   FORET <version>
	///   STATE mode <m> track <t> pattern <p> kit <k> ...
	///   NAME <track> <name>
	///   ALT <track> <key>=<value> ...
	///   MUTE <mask> SOLO <mask>
	///   SOUND <scene>, then SP <scene> <track> <key>=<value> ... (the sound
	///     params that are not at their default), SM <scene> <key>=<value> ...
	///     (the machine's block), SN <scene> <track> <name>, SA <scene>
	///     <track> <key>=<value> ... (its alternate sound): the sound a scene
	///     keeps (step 2, version 2)
	///   GEN style <key> dens <x> swing <x> ghosts <x> fills <x> complex <x>
	///     mutate <x> keep <mask> seed <n> mseed <n> shaped <scene>: the page GEN
	///   PATTERN <p>   then the lines of writePattern()
	/// Version 1: a patch of step 1 (Foret.cpp then sets the step-2 params to
	/// their neutral defaults: the sound of step 1). Version 3 (26/10/2026):
	/// ENERGY by track; a text of before plays every track as it did (Track::
	/// legacy, the dice of before, on the eight scenes).
	static constexpr int kVersion = 3;

	/// (patterns32) How many scenes the patch lists in its per-scene lists
	/// (RATES, HRATES, the module's arrays): the eight of before always, more
	/// only up to the last scene that holds something (a light patch).
	int savedScenes() const {
		int n = push::kSceneButtons;
		for (int p = n; p < kPatterns; p++)
			if (!engine.patterns[p].empty() || p == engine.current || sceneSound[p].stored || sceneHand[p].stored || sceneRate[p] >= 0
			    || sceneHandRate[p] >= 0 || chain.chained(p) || mutResult[p] != 0 || sceneLevel.db[p] != 0.f)
				n = p + 1;
		return n;
	}
	/// The stored sounds of the scenes, as lines of save().
	void saveSceneSounds(std::string& s) const {
		for (int p = 0; p < kPatterns; p++)
			if (sceneSound[p].stored)
				sceneSoundText(s, sceneSound[p], p, "");
	}
	/// (2026-11-05) The scenes as stored by hand (Select + scene): HRATES, then
	/// a scene's own lines (HSOUND, HSP...) where they differ from the scene's,
	/// HSAME where they do not, HNONE where nothing is stored by hand. Nothing
	/// when no scene holds anything (a text as before).
	void saveHands(std::string& s) const {
		bool any = false;
		for (int p = 0; p < kPatterns; p++)
			any = any || sceneHand[p].stored || sceneSound[p].stored;
		if (!any)
			return;
		char buf[64];
		s += "HRATES";
		for (int p = 0; p < savedScenes(); p++) {
			std::snprintf(buf, sizeof(buf), " %d", sceneHandRate[p]);
			s += buf;
		}
		s += "\n";
		for (int p = 0; p < kPatterns; p++) {
			if (!sceneHand[p].stored) {
				if (sceneSound[p].stored) {
					std::snprintf(buf, sizeof(buf), "HNONE %d\n", p);
					s += buf;
				}
				continue;
			}
			std::string mine, theirs;
			sceneSoundText(mine, sceneHand[p], p, "H");
			if (sceneSound[p].stored)
				sceneSoundText(theirs, sceneSound[p], p, "H");
			if (sceneSound[p].stored && mine == theirs) {
				std::snprintf(buf, sizeof(buf), "HSAME %d\n", p);
				s += buf;
			}
			else
				s += mine;
		}
	}
	/// (2026-11-05) The lines of one scene's sound, each keyword after `pre`
	/// ("" the scenes, "H" the scenes as stored by hand: HSOUND, HSP...).
	void sceneSoundText(std::string& s, const SceneSound& sc, int p, const char* pre) const {
		char buf[64];
		{
			std::snprintf(buf, sizeof(buf), "%sSOUND %d\n", pre, p);
			s += buf;
			for (int t = 0; t < kTracks; t++) {
				std::snprintf(buf, sizeof(buf), "%sSP %d %d", pre, p, t);
				s += buf;
				for (int k = 0; k < kSoundParams; k++) {
					float v = sc.params[t * kSoundParams + k];
					if (v != soundParamDef(k).def) {
						std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(v));
						s += buf;
					}
				}
				s += "\n";
				char clean[9];
				std::snprintf(clean, sizeof(clean), "%s", sc.names[t]);
				for (char& ch : clean)
					if (ch == ' ')
						ch = '_';
				std::snprintf(buf, sizeof(buf), "%sSN %d %d %s\n", pre, p, t, clean[0] ? clean : "-");
				s += buf;
				std::snprintf(buf, sizeof(buf), "%sSA %d %d", pre, p, t);
				s += buf;
				for (int k = 0; k < kLockParams; k++)
					if ((sc.altMask[t] >> k) & 1ull) {
						std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(sc.alt[t][k]));
						s += buf;
					}
				s += "\n";
			}
			std::snprintf(buf, sizeof(buf), "%sSM %d", pre, p);
			s += buf;
			for (int i = 0; i < kMachineCount; i++) {
				const FxDef& d = machineDef(kMachineFirst + i);
				std::snprintf(buf, sizeof(buf), " %s=%.5f", d.d.key, static_cast<double>(sc.params[kTracks * kSoundParams + i]));
				s += buf;
			}
			s += "\n";
			// The scene's track inserts (2026-11-02): STINS <scene> <track> <text>, those not as new.
			writeTrackInserts(s, pre[0] ? "HSTINS" : "STINS", p, sc.trackIns);
			// (final) Its mutes: SMUTE <scene> <bits> (none stored: no line).
			if (sc.mutes >= 0) {
				std::snprintf(buf, sizeof(buf), "%sSMUTE %d %d\n", pre, p, static_cast<int>(sc.mutes));
				s += buf;
			}
			// (lot2012 restes3) Its AUTO FILL: SAFILL <scene> <v> (none stored: no line).
			if (sc.afill >= 0) {
				std::snprintf(buf, sizeof(buf), "%sSAFILL %d %d\n", pre, p, static_cast<int>(sc.afill));
				s += buf;
			}
			// Its times on the tempo: SSYNC <scene> <v> (none stored: no line).
			if (sc.sync[0] >= 0) {
				std::snprintf(buf, sizeof(buf), "%sSSYNC %d %d\n", pre, p, syncPack(sc.sync));
				s += buf;
			}
			// Its samples (2026-11-04): SSMP <scene> <track> <path>.
			for (int t = 0; t < kTracks; t++)
				if (const SampleEntry* e = samples.pool.at(sc.sampleId[t])) {
					std::snprintf(buf, sizeof(buf), "%sSSMP %d %d ", pre, p, t);
					s += buf;
					s += e->path;
					s += "\n";
				}
		}
	}
	/// A line of a scene's sound (keyword `w`, the rest at `q`). False: not one.
	bool loadSceneSound(const char* w, const char* q) {
		char a[48];
		// (2026-11-05) "H" + a keyword of the scenes: the scenes as stored by hand.
		SceneSound* scenes = sceneSound;
		if (w[0] == 'H' && w[1] == 'S') {
			scenes = sceneHand;
			w++;
		}
		auto scene = [&]() {
			q = nextWord(q, a, sizeof(a));
			return clampInt(std::strtol(a, nullptr, 10), 0, kPatterns - 1);
		};
		if (!std::strcmp(w, "SOUND")) {
			int at = scene();
			SceneSound& sc = scenes[at];
			if (scenes == sceneHand)
				handLoad[at] = HL_OWN;
			sc = SceneSound();
			sc.stored = true;
			for (int t = 0; t < kTracks; t++)
				for (int k = 0; k < kSoundParams; k++)
					sc.params[t * kSoundParams + k] = soundParamDef(k).def;
			for (int i = 0; i < kMachineCount; i++)
				sc.params[kTracks * kSoundParams + i] = machineDef(kMachineFirst + i).d.def;
			return true;
		}
		if (!std::strcmp(w, "SMUTE")) {  // (final) the scene's mutes
			SceneSound& sc = scenes[scene()];
			q = nextWord(q, a, sizeof(a));
			sc.mutes = static_cast<int16_t>(clampInt(std::strtol(a, nullptr, 10), -1, 255));
			return true;
		}
		if (!std::strcmp(w, "SAFILL")) {  // (lot2012 restes3) the scene's AUTO FILL
			SceneSound& sc = scenes[scene()];
			q = nextWord(q, a, sizeof(a));
			sc.afill = static_cast<int8_t>(clampInt(std::strtol(a, nullptr, 10), -1, kAutoFills - 1));
			return true;
		}
		if (!std::strcmp(w, "SSYNC")) {  // the scene's times on the tempo
			SceneSound& sc = scenes[scene()];
			q = nextWord(q, a, sizeof(a));
			syncUnpack(sc.sync, static_cast<int>(std::strtol(a, nullptr, 10)));
			return true;
		}
		if (!std::strcmp(w, "SSMP")) {  // a track's sample in the scene (2026-11-04)
			SceneSound& sc = scenes[scene()];
			q = nextWord(q, a, sizeof(a));
			int t = clampInt(std::strtol(a, nullptr, 10), 0, kTracks - 1);
			char path[kSamplePathMax];
			restOfLine(q, path, sizeof(path));
			sc.sampleId[t] = static_cast<int16_t>(path[0] ? samples.loadFile(path) : -1);
			return true;
		}
		if (!std::strcmp(w, "STINS")) {  // a track's insert in the scene (2026-11-02)
			SceneSound& sc = scenes[scene()];
			q = nextWord(q, a, sizeof(a));
			readTrackInsert(q, sc.trackIns[clampInt(std::strtol(a, nullptr, 10), 0, kTracks - 1)]);
			return true;
		}
		bool sp = !std::strcmp(w, "SP"), sa = !std::strcmp(w, "SA"), sn = !std::strcmp(w, "SN"), sm = !std::strcmp(w, "SM");
		if (!sp && !sa && !sn && !sm)
			return false;
		SceneSound& sc = scenes[scene()];
		int t = 0;
		if (!sm) {
			q = nextWord(q, a, sizeof(a));
			t = clampInt(std::strtol(a, nullptr, 10), 0, kTracks - 1);
		}
		if (sn) {
			q = nextWord(q, a, sizeof(a));
			char n[9];
			std::snprintf(n, sizeof(n), "%s", std::strcmp(a, "-") ? a : "");
			for (char& ch : n)
				if (ch == '_')
					ch = ' ';
			std::memcpy(sc.names[t], n, sizeof(n));
			return true;
		}
		for (;;) {
			q = nextWord(q, a, sizeof(a));
			if (!a[0])
				break;
			char* eq = std::strchr(a, '=');
			if (!eq)
				continue;
			*eq = 0;
			float v = std::strtof(eq + 1, nullptr);
			if (sm) {
				for (int i = 0; i < kMachineCount; i++) {
					const ParamDef& d = machineDef(kMachineFirst + i).d;
					if (!std::strcmp(d.key, a))
						sc.params[kTracks * kSoundParams + i] = clampF(v, d.min, d.max);
				}
				continue;
			}
			int k = soundParamByKey(a);
			if (k < 0)
				continue;
			const ParamDef& d = soundParamDef(k);
			if (sp)
				sc.params[t * kSoundParams + k] = clampF(v, d.min, d.max);
			else {
				sc.alt[t][k] = clampF(v, d.min, d.max);
				sc.altMask[t] |= 1ull << k;
			}
		}
		return true;
	}
	std::string save() const {
		std::string s;
		char buf[256];
		std::snprintf(buf, sizeof(buf), "FORET %d\n", kVersion);
		s += buf;
		uint32_t mutes = 0;
		for (int t = 0; t < kTracks; t++)
			mutes |= engine.mute[t] ? 1u << t : 0u;
		std::snprintf(buf, sizeof(buf), "STATE mode %d track %d pattern %d kit %d page %d follow %d rate %d rvel %d latch %d accent %d recq %d mute %u solo %u scale %u\n",
		              mode, track, engine.current, kit, page, follow ? 1 : 0, repeatRate, repeatVel, repeatLatch ? 1 : 0,
		              accentLatch ? 1 : 0, recQuantize ? 1 : 0, mutes, static_cast<unsigned>(engine.solo), static_cast<unsigned>(scaleMask));
		s += buf;
		// The RATE each scene was stored with (before the patterns, whose blocks run to END; -1: none, it keeps the machine's).
		s += "RATES";
		for (int p = 0; p < savedScenes(); p++) {
			std::snprintf(buf, sizeof(buf), " %d", sceneRate[p]);
			s += buf;
		}
		s += "\n";
		for (int t = 0; t < kTracks; t++) {
			char clean[9];
			std::snprintf(clean, sizeof(clean), "%s", names[t]);
			for (char& ch : clean)
				if (ch == ' ')
					ch = '_';
			std::snprintf(buf, sizeof(buf), "NAME %d %s\n", t, clean[0] ? clean : "-");
			s += buf;
			std::snprintf(buf, sizeof(buf), "ALT %d", t);
			s += buf;
			for (int k = 0; k < kLockParams; k++)
				if ((engine.altMask[t] >> k) & 1ull) {
					std::snprintf(buf, sizeof(buf), " %s=%.5f", soundParamDef(k).key, static_cast<double>(engine.alt[t][k]));
					s += buf;
				}
			s += "\n";
		}
		// The tracks' inserts (2026-11-02): TINS <track> <text>, those not as new.
		{
			core::InsertState now[kTracks];
			for (int t = 0; t < kTracks; t++)
				now[t] = engine.trackIns[t].s;
			writeTrackInserts(s, "TINS", -1, now);
		}
		// The tracks' samples (2026-11-04): SMP <track> <path> (the module keeps a
		// copy of each file in the patch's storage, read first).
		for (int t = 0; t < kTracks; t++)
			if (const SampleEntry* e = samples.pool.at(engine.sampleId[t])) {
				std::snprintf(buf, sizeof(buf), "SMP %d ", t);
				s += buf;
				s += e->path;
				s += "\n";
			}
		saveSceneSounds(s);
		saveHands(s);
		// (v2 styles rythme) JEU's rolls, the tracks away from their rest (a text of before has none: OFF).
		{
			bool any = false;
			for (int t = 0; t < kTracks; t++)
				if (!jeu[t].rest()) {
					if (!any)
						s += "PLAY";
					any = true;
					std::snprintf(buf, sizeof(buf), " %d %.4f %.4f %.4f %.4f", t, static_cast<double>(jeu[t].rate), static_cast<double>(jeu[t].ramp),
					              static_cast<double>(jeu[t].pitch), static_cast<double>(jeu[t].decay));
					s += buf;
				}
			if (any)
				s += "\n";
		}
		// (2026-11-05, son) MACHINE 6/6 ECHO+RVB, only away from its rest (a text of before has none).
		if (!spaceAtRest()) {
			s += "SPACE";
			for (int i = 0; i < kSpaceDetails; i++) {
				std::snprintf(buf, sizeof(buf), " %s %.5f", kSpaceKeys[i], static_cast<double>(engine.space[i]));
				s += buf;
			}
			s += "\n";
		}
		// (final) The options of the final phase, when one is on (a text of before has none: all off).
		// (corr2 rythme, R2) always now, with "mtail": MUTE TAIL as the player set it
		// (absent, a text of before: on, U6); an older FORET reads the same bits.
		{
			s += "FINAL";
			for (int i = 0; i < kFinalOpts; i++) {
				std::snprintf(buf, sizeof(buf), " %s %d", kFinalKeys[i], opt(1 << i) ? 1 : 0);
				s += buf;
			}
			s += opt(FO_TAIL) ? " mtail 1" : " mtail 0";
			s += " hat909 1";  // (28/12) the 909's open hat, ride and crash with TONE and METAL: hats909()
			s += "\n";
		}
		{  // (corr2 rythme, R5) the kicks GEN put in Core's key; none: no line (as before)
			std::string kk;
			for (int t = 0; t < kTracks; t++)
				if (kickKeyed[t] >= 0.f) {
					std::snprintf(buf, sizeof(buf), " %d %.6f", t, static_cast<double>(kickKeyed[t]));
					kk += buf;
				}
			if (!kk.empty())
				s += "KKEY" + kk + "\n";
		}
		{  // (lot 25) VEL>TONE where the hand set it; nowhere: no line
			std::string vt;
			for (int t = 0; t < kTracks; t++)
				if (engine.velTone[t] >= 0.f) {
					std::snprintf(buf, sizeof(buf), " %d %.4f", t, static_cast<double>(engine.velTone[t]));
					vt += buf;
				}
			if (!vt.empty())
				s += "VTONE" + vt + "\n";
		}
		if (kickBass)  // (lot1512 son, 4) only when on: a FORET of before writes as it did
			s += "KBASS 1\n";
		{  // (lot 25) the empty scenes whose length the hand chose; none: no line (as before)
			uint32_t m = 0;
			for (int p = 0; p < kPatterns; p++)
				if (((lenHand >> p) & 1u) && engine.patterns[p].empty())
					m |= 1u << p;
			if (m) {
				std::snprintf(buf, sizeof(buf), "LENHAND %u\n", static_cast<unsigned>(m));
				s += buf;
			}
		}
		if (autoFill) {  // (lot2012 foret2) only when on
			std::snprintf(buf, sizeof(buf), "AFILL %d\n", autoFill);
			s += buf;
		}
		for (int t = 0; t < kTracks; t++) {
			const auto& lane = gen.lane[t];
			if (lane.density == 0.5f && lane.liberty == 0.f && !lane.target) continue;
			std::snprintf(buf, sizeof(buf), "GENLANE %d %.5f %.5f %d\n", t, lane.density, lane.liberty, lane.target);
			s += buf;
		}
		std::snprintf(buf, sizeof(buf), "GEN style %s dens %.5f swing %.5f ghosts %.5f fills %.5f complex %.5f mutate %.5f keep %d seed %u mseed %u shaped %d\n",
		              kGenStyleKeys[gen.style < kGenStyles ? gen.style : 0], static_cast<double>(gen.density), static_cast<double>(gen.swing),
		              static_cast<double>(gen.ghosts), static_cast<double>(gen.fills), static_cast<double>(gen.complex), static_cast<double>(gen.mutate),
		              gen.keep, static_cast<unsigned>(gen.seed), static_cast<unsigned>(gen.mutateSeed), genShaped);
		if ((gen.target != GT_NOTES || gen.kit >= 0 || gen.pool) && buf[0]) {  // (ultime) " target sound" before the end of the line
			size_t n = std::strlen(buf);
			if (n && buf[n - 1] == '\n')
				buf[n - 1] = 0;
			s += buf;
			if (gen.target != GT_NOTES) {
				s += " target ";
				s += kGenTargetKeys[gen.target < kGenTargets ? gen.target : 0];
			}
			if (gen.kit >= 0) {  // (v9 gen browse) the kit Browse set the style from (absent: none)
				std::snprintf(buf, sizeof(buf), " gkit %d", static_cast<int>(gen.kit));
				s += buf;
			}
			if (gen.pool)  // (lot 2512) absent: the sounds of before
				s += " pool " + std::to_string(static_cast<int>(gen.pool));
			s += "\n";
		}
		else
			s += buf;
		for (int p = 0; p < kPatterns; p++) {
			if (engine.patterns[p].empty() && p != engine.current)
				continue;
			std::snprintf(buf, sizeof(buf), "PATTERN %d\n", p);
			s += buf;
			writePattern(engine.patterns[p], [&](const char* text) { s += text; });
		}
		s += "END\n";
		return s;
	}

	/// Reads what save() wrote. False: not a FORÊT text (nothing is changed).
	bool load(const char* text) {
		if (!text || std::strncmp(text, "FORET ", 6) != 0)
			return false;
		// (corr flux F3, analyse finale G37) a patch or a set put in place: the Undo of
		// before does not reach into it (an Undo just after a recall gave the old set back).
		undo.clear();
		engine.resting = false;  // silenced from Session before a set came: the set plays
		wakeTo = -1;
		coreQueued = false;
		int version = static_cast<int>(std::strtol(text + 6, nullptr, 10));
		old909 = true;
		gen = GenSettings();  // a text of before: the page GEN as new
		genWaiting = false;
		mutWaiting = false;  // (corr 2212) a MUTATE waiting too
		// (an2212 robot) nor what listened to the pattern of before: its level went on to this one
		genLevel.cancel();
		lenHand = 0;  // (lot 25)
		fillLatch = false;  // (relecture) FILL left on, and the grids of the GENs of the set before
		for (int8_t& g : sceneGrid)
			g = -1;
		for (int8_t& g : sceneMeter)
			g = -1;
		crestArm = false;
		lvl.scene = -1;
		lvl.gliding = false;
		for (LevelRef& r : lref)
			r = LevelRef();
		genShaped = -1;
		kickDirty = true;
		// The patterns: each PATTERN line starts a block that runs to the next one.
		for (Pattern& p : engine.patterns)
			p.clear();
		for (int& r : sceneRate)
			r = -1;  // a text from before RATE: no scene changes it
		for (SceneSound& sc : sceneSound) {
			sc.stored = false;  // a text from before step 2: no scene changes the sound
			for (core::InsertState& i : sc.trackIns)
				i.clear();
		}
		bool handRates = false;  // (2026-11-05) the scenes as stored by hand: as the scenes unless the text says
		for (int p = 0; p < kPatterns; p++) {
			sceneHand[p] = SceneSound();
			sceneHandRate[p] = -1;
			handLoad[p] = HL_ABSENT;
		}
		for (core::Insert& ti : engine.trackIns)
			ti.s.clear();  // a text from before 2026-11-02: no track insert
		for (int t = 0; t < kTracks; t++) {
			engine.sampleId[t] = -1;  // a text from before 2026-11-04: no sample
			for (SceneSound& sc : sceneSound)
				sc.sampleId[t] = -1;
		}
		coreQueued = false;
		scaleMask = 0;  // a text from before 27/10/2026: every TUNE free
		engine.scaleMask = 0;
		spaceRest();  // (2026-11-05, son) a text without SPACE: the echo and the reverb of before
		for (JeuSet& j : jeu)
			j = JeuSet();  // (v2 styles rythme) a text without JEU: no roll
		for (float& k : kickKeyed)  // (corr2 rythme, R5) a text without KKEY: none
			k = -1.f;
		kickBass = engine.bassFollow = false;  // (lot1512 son, 4) a text without KBASS: off
		for (float& v : engine.velTone)  // (lot 25) a text without VTONE: nobody set it
			v = -1.f;
		autoFill = 0;  // (lot2012 foret2) a text without AFILL: off
		engine.fillPlan.bar = -1;
		finalSet(FO_TAIL);  // (final) a text without FINAL: the sound and the gestures of before; (corr2 rythme, R2, U6) the mutes musical
		const char* at = text;
		char w[48];
		while (*at) {
			const char* q = nextWord(at, w, sizeof(w));
			if (!std::strcmp(w, "STATE")) {
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char v[24];
					q = nextWord(q, v, sizeof(v));
					long n = std::strtol(v, nullptr, 10);
					if (!std::strcmp(w, "mode")) mode = clampInt(n, 0, kModes - 1);
					else if (!std::strcmp(w, "track")) track = clampInt(n, 0, kTracks - 1);
					else if (!std::strcmp(w, "pattern")) engine.current = clampInt(n, 0, kPatterns - 1);
					else if (!std::strcmp(w, "kit")) kit = clampInt(n, -1, kKits - 1);
					else if (!std::strcmp(w, "page")) page = clampInt(n, 0, kSteps / kWindow - 1);  // (lot 1212) four pages of 32
					else if (!std::strcmp(w, "follow")) follow = n != 0;
					else if (!std::strcmp(w, "rate")) repeatRate = clampInt(n, 0, 7);
					else if (!std::strcmp(w, "rvel")) repeatVel = clampInt(n, 0, kRepeatVels - 1);
					else if (!std::strcmp(w, "latch")) repeatLatch = n != 0;
					else if (!std::strcmp(w, "accent")) accentLatch = n != 0;
					else if (!std::strcmp(w, "recq")) recQuantize = n != 0;
					else if (!std::strcmp(w, "mute")) {
						for (int t = 0; t < kTracks; t++)
							engine.mute[t] = (n >> t) & 1;
					}
					else if (!std::strcmp(w, "solo")) engine.solo = static_cast<uint8_t>(n & 0xFF);
					else if (!std::strcmp(w, "scale")) scaleMask = static_cast<uint8_t>(n & 0xFF);
				}
			}
			else if (!std::strcmp(w, "GENLANE")) {
				int t, target;
				float density, liberty;
				if (std::sscanf(q, "%d %f %f %d", &t, &density, &liberty, &target) == 4 &&
				    t >= 0 && t < kTracks && std::isfinite(density) && std::isfinite(liberty))
					gen.lane[t] = {clampF(density, 0.f, 1.f), clampF(liberty, 0.f, 1.f), static_cast<uint8_t>(clampInt(target, 0, 3))};
			}
			else if (!std::strcmp(w, "GEN")) {
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char v[24];
					q = nextWord(q, v, sizeof(v));
					float x = clampF(std::strtof(v, nullptr), 0.f, 1.f);
					if (!std::strcmp(w, "style")) {
						for (int k = 0; k < kGenStyles; k++)
							if (!std::strcmp(v, kGenStyleKeys[k]))
								gen.style = static_cast<uint8_t>(k);
					}
					else if (!std::strcmp(w, "dens")) gen.density = x;
					else if (!std::strcmp(w, "swing")) gen.swing = x;
					else if (!std::strcmp(w, "ghosts")) gen.ghosts = x;
					else if (!std::strcmp(w, "fills")) gen.fills = x;
					else if (!std::strcmp(w, "complex")) gen.complex = x;
					else if (!std::strcmp(w, "mutate")) gen.mutate = x;
					else if (!std::strcmp(w, "keep")) gen.keep = static_cast<uint8_t>(clampInt(std::strtol(v, nullptr, 10), 0, 255));
					else if (!std::strcmp(w, "seed")) gen.seed = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
					else if (!std::strcmp(w, "mseed")) gen.mutateSeed = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
					else if (!std::strcmp(w, "shaped")) genShaped = clampInt(std::strtol(v, nullptr, 10), -1, kPatterns - 1);
					else if (!std::strcmp(w, "pool")) gen.pool = static_cast<uint8_t>(clampInt(std::strtol(v, nullptr, 10), 0, kGenPool));  // (lot 2512)
					else if (!std::strcmp(w, "gkit")) gen.kit = static_cast<int8_t>(clampInt(std::strtol(v, nullptr, 10), -1, kKits - 1));  // (v9 gen browse) absent: none
					else if (!std::strcmp(w, "target")) {  // (ultime) absent: NOTES
						for (int k = 0; k < kGenTargets; k++)
							if (!std::strcmp(v, kGenTargetKeys[k]))
								gen.target = static_cast<uint8_t>(k);
					}
				}
			}
			else if (!std::strcmp(w, "FINAL")) {  // (final) the options of the final phase: "FINAL clip 1 ghost 1 ..."
				int bits = 0;
				int mtail = -1;  // (corr2 rythme, R2) absent: a text of before
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char v[24];
					q = nextWord(q, v, sizeof(v));
					for (int i = 0; i < kFinalOpts; i++)
						if (!std::strcmp(w, kFinalKeys[i]) && std::strtol(v, nullptr, 10) != 0)
							bits |= 1 << i;
					if (!std::strcmp(w, "mtail"))
						mtail = std::strtol(v, nullptr, 10) != 0 ? 1 : 0;
					if (!std::strcmp(w, "hat909"))
						old909 = false;
				}
				// (corr2 rythme, R2, U6) MUTE TAIL: as the player set it; a text of
				// before (no "mtail"): on, its "tail 0" too (the musical mute everywhere).
				if (mtail != 0)
					bits |= FO_TAIL;
				else
					bits &= ~FO_TAIL;
				finalSet(bits);
			}
			else if (!std::strcmp(w, "VTONE")) {  // (lot 25) " track dose" pairs
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					const int t = static_cast<int>(std::strtol(w, nullptr, 10));
					char v[24];
					q = nextWord(q, v, sizeof(v));
					const float x = std::strtof(v, nullptr);
					if (t >= 0 && t < kTracks && std::isfinite(x))
						engine.velTone[t] = clampF(x, 0.f, 1.f);
				}
			}
			else if (!std::strcmp(w, "LENHAND")) {  // (lot 25)
				char v[24];
				q = nextWord(q, v, sizeof(v));
				lenHand = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
			}
			else if (!std::strcmp(w, "AFILL")) {  // (lot2012 foret2)
				char v[24];
				q = nextWord(q, v, sizeof(v));
				autoFill = clampInt(static_cast<int>(std::strtol(v, nullptr, 10)), 0, kAutoFills - 1);
			}
			else if (!std::strcmp(w, "KBASS")) {  // (lot1512 son, 4)
				char v[24];
				q = nextWord(q, v, sizeof(v));
				kickBass = engine.bassFollow = std::strtol(v, nullptr, 10) != 0;
			}
			else if (!std::strcmp(w, "KKEY")) {  // (corr2 rythme, R5)
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char v[24];
					q = nextWord(q, v, sizeof(v));
					const int t = static_cast<int>(std::strtol(w, nullptr, 10));
					if (t >= 0 && t < kTracks)
						kickKeyed[t] = static_cast<float>(std::strtod(v, nullptr));
				}
			}
			else if (!std::strcmp(w, "PLAY")) {  // (v2 styles rythme)
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					int t = clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1);
					float f[4];
					for (float& x : f) {
						char v[24];
						q = nextWord(q, v, sizeof(v));
						x = clampF(std::strtof(v, nullptr), 0.f, 1.f);
					}
					jeu[t].rate = f[0];
					jeu[t].ramp = f[1];
					jeu[t].pitch = f[2];
					jeu[t].decay = f[3];
				}
			}
			else if (!std::strcmp(w, "SPACE")) {  // (2026-11-05, son) MACHINE 6/6 ECHO+RVB
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char v[24];
					q = nextWord(q, v, sizeof(v));
					for (int i = 0; i < kSpaceDetails; i++)
						if (!std::strcmp(w, kSpaceKeys[i]))
							engine.space[i] = clampF(std::strtof(v, nullptr), 0.f, 1.f);
				}
			}
			else if (!std::strcmp(w, "RATES")) {
				for (int p = 0; p < kPatterns; p++) {
					q = nextWord(q, w, sizeof(w));
					sceneRate[p] = w[0] ? clampInt(std::strtol(w, nullptr, 10), -1, core::kRates - 1) : -1;
				}
			}
			else if (!std::strcmp(w, "HRATES")) {
				handRates = true;
				for (int p = 0; p < kPatterns; p++) {
					q = nextWord(q, w, sizeof(w));
					sceneHandRate[p] = w[0] ? clampInt(std::strtol(w, nullptr, 10), -1, core::kRates - 1) : -1;
				}
			}
			else if (!std::strcmp(w, "HSAME") || !std::strcmp(w, "HNONE")) {
				bool same = !std::strcmp(w, "HSAME");
				q = nextWord(q, w, sizeof(w));
				handLoad[clampInt(std::strtol(w, nullptr, 10), 0, kPatterns - 1)] = same ? HL_SAME : HL_NONE;
			}
			else if (loadSceneSound(w, q)) {
			}
			else if (!std::strcmp(w, "TINS")) {
				q = nextWord(q, w, sizeof(w));
				readTrackInsert(q, engine.trackIns[clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1)].s);
			}
			else if (!std::strcmp(w, "SMP")) {  // a track's sample (2026-11-04): read now (the UI thread)
				q = nextWord(q, w, sizeof(w));
				int t = clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1);
				char path[kSamplePathMax];
				restOfLine(q, path, sizeof(path));
				engine.sampleId[t] = static_cast<int16_t>(path[0] ? samples.loadFile(path) : -1);
			}
			else if (!std::strcmp(w, "NAME")) {
				q = nextWord(q, w, sizeof(w));
				int t = clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1);
				q = nextWord(q, w, sizeof(w));
				char n[9];
				std::snprintf(n, sizeof(n), "%s", std::strcmp(w, "-") ? w : "");
				for (char& ch : n)
					if (ch == '_')
						ch = ' ';
				std::memcpy(names[t], n, sizeof(n));
			}
			else if (!std::strcmp(w, "ALT")) {
				q = nextWord(q, w, sizeof(w));
				int t = clampInt(std::strtol(w, nullptr, 10), 0, kTracks - 1);
				engine.altMask[t] = 0;
				for (;;) {
					q = nextWord(q, w, sizeof(w));
					if (!w[0])
						break;
					char* eq = std::strchr(w, '=');
					if (!eq)
						continue;
					*eq = 0;
					int k = soundParamByKey(w);
					if (k < 0)
						continue;
					const ParamDef& d = soundParamDef(k);
					engine.alt[t][k] = clampF(std::strtof(eq + 1, nullptr), d.min, d.max);
					engine.altMask[t] |= 1ull << k;
				}
			}
			else if (!std::strcmp(w, "PATTERN")) {
				q = nextWord(q, w, sizeof(w));
				int p = clampInt(std::strtol(w, nullptr, 10), 0, kPatterns - 1);
				while (*q && *q != '\n')
					q++;
				const char* body = *q ? q + 1 : q;
				// The block ends at the next PATTERN or END line.
				const char* end = body;
				while (*end && std::strncmp(end, "PATTERN ", 8) != 0 && std::strncmp(end, "END", 3) != 0) {
					while (*end && *end != '\n')
						end++;
					if (*end)
						end++;
				}
				std::string block(body, static_cast<size_t>(end - body));
				readPattern(engine.patterns[p], block.c_str());
				at = end;
				continue;
			}
			while (*q && *q != '\n')
				q++;
			at = *q ? q + 1 : q;
		}
		// A text of before ENERGY by track: every track of the eight scenes
		// plays ENERGY as it did, with the dice of before (the scenes it did
		// not write too: they are empty, but ghosts came on them).
		if (version < 3)
			for (int pi = 0; pi < push::kSceneButtons; pi++)  // (patterns32) the eight of before; B-D are new
				for (int t = 0; t < kTracks; t++) {
					engine.patterns[pi].track[t].emode = legacyEnergyMode(t);
					engine.patterns[pi].track[t].legacy = 1;
				}
		engine.queued = -1;
		engine.switchAt16 = -1;
		engine.origin16 = 0;  // (trous) from the start of Core's clock: a set recalled in march kept the sixteenth where the scene of before was launched
		held = 0;
		firstHeld = -1;
		soundScene = engine.current;  // the params loaded are the sound: nothing comes in over them
		glideScene = -1;
		for (core::Insert& ti : engine.trackIns)
			ti.restart();  // the tracks' inserts sound at once, from their start
		if (old909)
			for (int p = 0; p < kPatterns; p++)
				for (int t = 0; t < kTracks; t++) {
					hats909(sceneSound[p].params + t * kSoundParams, sceneSound[p].altMask[t], sceneSound[p].alt[t]);
					if (handLoad[p] == HL_OWN)
						hats909(sceneHand[p].params + t * kSoundParams, sceneHand[p].altMask[t], sceneHand[p].alt[t]);
				}
		// (2026-11-05) The scenes as stored by hand: a text of before (or HSAME)
		// = the scene as it was saved; HNONE = nothing stored by hand there.
		for (int p = 0; p < kPatterns; p++) {
			if (handLoad[p] == HL_ABSENT || handLoad[p] == HL_SAME)
				sceneHand[p] = sceneSound[p];
			else if (handLoad[p] == HL_NONE)
				sceneHand[p] = SceneSound();
			if (!handRates)
				sceneHandRate[p] = sceneRate[p];
		}
		// The samples read are named now: the pool may free them when nothing does.
		for (int t = 0; t < kTracks; t++) {
			samples.pool.unpin(engine.sampleId[t]);
			for (const SceneSound& sc : sceneSound)
				samples.pool.unpin(sc.sampleId[t]);
			for (const SceneSound& sc : sceneHand)
				samples.pool.unpin(sc.sampleId[t]);
		}
		return true;
	}
};

// --- the Device button: the pages after the first one --------------------------------
namespace device {

using namespace core;
constexpr int kRackParams = kParams;
/// Not one param: a sound param of the selected track (`kTrack + s`, s a
/// sound index of kSoundParams: TrackParam, or soundFx(TrackFx)), which the
/// module turns into that track's param (paramOf()); and three settings of
/// the selected track's sequencer, which are no Rack params.
enum Selected {
	kTrack = kRackParams, X_LENGTH = kTrack + kSoundParams, X_PULSES, X_ROTATE,
	// 26/10/2026: the ENERGY mode (PAS 1/3), the page EUCLIDE (PAS 2/3), the page GEN (PAS 3/3, the machine's).
	X_EMODE, X_ACCP, X_ACCROT, X_EPROB, X_EVEL, X_FILLP,
	X_GEN, X_GEN_END = X_GEN + GC_COUNT,
	// 27/10/2026: MACHINE 3/3 SCALE, track n's TUNE in Core's key (X_SCALE + n).
	X_SCALE = X_GEN_END, X_SCALE_END = X_SCALE + kTracks,
	// 27/10/2026: AUTO STORE of the scenes (PAS 1/3, encoder 8), the machine's.
	X_AUTOSTORE = X_SCALE_END,
	// 2026-11-04: PAS 6/6 CHAIN of the scene that plays, Next (0 = none, 1..8) and Times.
	X_CHAINNEXT, X_CHAINTIMES,
	// 2026-11-05: FX 4/4 DYN, the selected track's SEND A / B, the section, its five settings.
	X_DSENDA, X_DSENDB, X_DSEC, X_DSLOT, X_DSLOT_END = X_DSLOT + 5,
	// 2026-11-05 (son): MACHINE 6/6 ECHO+RVB, the detail of the bus's echo and reverb (X_SPACE + SD_*).
	X_SPACE, X_SPACE_END = X_SPACE + kSpaceDetails,
	// (final) PAS 1/4 encoder 7: FILL latched (PAS 4/6 CLIP's before).
	X_FILLLATCH = X_SPACE_END,
	// (ultime) FX 5/5 SEND/DUCK, encoders 5-8: the duck's ATTACK HOLD RELEASE CURVE (DS_DATK + i).
	X_DDUCK, X_DDUCK_END = X_DDUCK + 4,
	// (reanalyse 4, manques) PAS 3/4 EUCLIDE encoder 3: the selected track's SPEED.
	X_TSPEED,
	// (2026-11-23, v1 drives) AMPLI encoder 8: the TYPE of the selected track's DRIVE.
	X_DTYPE,
	// (v3 couches) KIT 2/3, 3/3: the layers of the selected track (Layers.hpp, X_LAY + LayerVal).
	X_LAY, X_LAY_END = X_LAY + LY_COUNT,
	// (corr2 rythme, R2) FX 6/7 OWN VERB encoder 8: MUTE TAIL, the machine's.
	X_MTAIL = X_LAY_END,
	// (lot1512 son, 3) KIT 2/3 COUCHES S encoders 6-7: KICK LEN (the amp's hold and decay as one
	// length) and CLICK (the level of the sample layer, its click sample taken when there is none).
	X_KLEN, X_KCLICK,
	// (lot1512 son, 4) encoder 8: K.BASS, the kick on the note of RACINE's line (off by default).
	X_KBASS,
	// (lot 25) MOD 2/4 encoder 3: VEL>TONE, the selected track's.
	X_VTONE,
	// (corrjeu) PAS 5/5: the second Euclid of the track.
	X_E2PUL, X_E2ROT, X_E2MODE,
	X_END
};
/// The sequencer setting of a track a code of the pages is (EditExtra), -1 = none.
constexpr int trackExtraOf(int code) {
	return code == X_LENGTH ? EX_LENGTH : code == X_PULSES ? EX_PULSES : code == X_ROTATE ? EX_ROTATE : code >= X_EMODE && code < X_GEN ? EX_EMODE + (code - X_EMODE)
	       : code >= X_E2PUL && code <= X_E2MODE ? EX_E2PUL + (code - X_E2PUL) : -1;
}
static_assert(X_FILLP - X_EMODE == EX_FILLP - EX_EMODE, "the codes of the pages and the refs of the editor agree");
constexpr int T(int k) { return kTrack + soundFx(k); }

/// The tabs of the charter (charte_unifiee.md § 2), in their order: the pages
/// are named after them and come in this order, a tab with more than eight
/// controls on pages that follow each other under the same name. The page
/// before them (page 0, the machine's own: the first four controls of the
/// voice, LEVEL, PAN, VOICE, LENGTH) is the first page of SOURCE.
enum Tab { TAB_SOURCE, TAB_FILTRE, TAB_AMPLI, TAB_FX, TAB_MOD, TAB_PAS, TAB_MACHINE, TAB_KIT, kTabs };
constexpr const char* kTabNames[kTabs] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "MACHINE", "KIT"};

/// The pages as declared. Encoders 1-6 of the second SOURCE page are the
/// selected voice's controls beyond its fourth, and the names of KIT are the
/// tracks': the module shows livePages() (this table stays the list of what
/// the pages can reach).
constexpr DevicePage kPages[] = {
	{"SOURCE", {
		{kTrack + TP_X1, "Ctrl 5", DEV_PERCENT, nullptr}, {kTrack + TP_X2, "Ctrl 6", DEV_PERCENT, nullptr},
		{kTrack + TP_X3, "Ctrl 7", DEV_PERCENT, nullptr}, {kTrack + TP_X4, "Ctrl 8", DEV_PERCENT, nullptr},
		{kTrack + TP_X5, "Ctrl 9", DEV_PERCENT, nullptr}, {kTrack + TP_X6, "Ctrl 10", DEV_PERCENT, nullptr},
		{T(TF_PENV), "P.Env", DEV_BIPOLAR, nullptr}, {T(TF_PTIME), "P.Time", DEV_PERCENT, nullptr}}},
	{"FILTER", {
		{T(TF_FTYPE), "Filter", DEV_SWITCH, kFilterSteps}, {T(TF_CUTOFF), "Cutoff", DEV_PERCENT, nullptr},
		{T(TF_RESO), "Reso", DEV_PERCENT, nullptr}, {T(TF_FENV), core::words::kEnvAmt, DEV_BIPOLAR, nullptr},
		{T(TF_FATK), "F.Atk", DEV_PERCENT, nullptr}, {T(TF_FDEC), core::words::kFDecay, DEV_PERCENT, nullptr},
		{T(TF_VELF), "Vel>F", DEV_PERCENT, nullptr}, {T(TF_KEY), "Key", DEV_PERCENT, nullptr}}},
	{"AMP", {
		{T(TF_ATK), "Attack", DEV_PERCENT, nullptr}, {T(TF_HOLD), "Hold", DEV_PERCENT, nullptr},
		{T(TF_DEC), "Decay", DEV_PERCENT, nullptr}, {T(TF_VELA), "Vel>Amp", DEV_PERCENT, nullptr},
		{T(TF_DRIVE), "Drive", DEV_PERCENT, nullptr}, {T(TF_BITS), "Bits", DEV_PERCENT, nullptr},
		// (2026-11-23, v1 drives) encoder 8 (free until then): the TYPE of DRIVE
		// (core/Drive.hpp), next to it: SOFT (the curve of before) .. STACK.
		{T(TF_CRUSH), "Crush", DEV_PERCENT, nullptr}, {X_DTYPE, "Type", DEV_SWITCH, core::drive::kTypeSteps}}},
	// (lot 7) AMPLI 2/2: the filter's envelope, the pitch's, the decays of the sample and modal layers.
	{"AMP", {
		{T(TF_FATK), "F.Atk", DEV_PERCENT, nullptr}, {T(TF_FDEC), core::words::kFDecay, DEV_PERCENT, nullptr},
		{T(TF_FENV), core::words::kEnvAmt, DEV_BIPOLAR, nullptr}, {T(TF_VELF), "Vel>F", DEV_PERCENT, nullptr},
		{T(TF_PENV), "P.Env", DEV_BIPOLAR, nullptr}, {T(TF_PTIME), "P.Time", DEV_PERCENT, nullptr},
		{X_LAY + LY_SDECAY, "S.Decay", DEV_PERCENT, nullptr}, {X_LAY + LY_MDECAY, "M.Decay", DEV_PERCENT, nullptr}}},
	{"FX", {
		{T(TF_ECHO), core::words::kOwnEcho, DEV_PERCENT, nullptr}, {T(TF_VERB), "Own Rvb", DEV_PERCENT, nullptr},  // (dekel vue) FORET's, not Core's
		{T(TF_DUCK), "Duck", DEV_PERCENT, nullptr}, {T(TF_LOW), "Low", DEV_BIPOLAR, nullptr},
		{T(TF_HIGH), "High", DEV_BIPOLAR, nullptr}, {T(TF_CHOKE), "Choke", DEV_SWITCH, kChokeSteps},
		{T(TF_RETRIG), "Retrig", DEV_SWITCH, kRetrigSteps}, {T(TF_RLEN), "R.Len", DEV_PERCENT, nullptr}}},
	// (fx2) FX 5/7 OWN ECHO: FORET's own echo, its four settings (MACHINE 2/6
	// encoders 1-4 before), its detail (MACHINE 3/6 ECHO+RVB 1-3 before), the
	// duck of both returns (MACHINE 2/6 encoder 8 before).
	{"FX", {
		{M_ECHO_TIME, core::words::kEchoTim, DEV_SWITCH, kEchoSteps}, {M_ECHO_FBK, core::words::kEchoFbk, DEV_PERCENT, nullptr},
		{M_ECHO_TONE, "E.Tone", DEV_BIPOLAR, nullptr}, {M_ECHO_LEVEL, core::words::kEchoRet, DEV_PERCENT, nullptr},
		{X_SPACE + SD_HICUT, "Ec HiCut", DEV_PERCENT, nullptr}, {X_SPACE + SD_LOCUT, "EcLoCut", DEV_PERCENT, nullptr},
		{X_SPACE + SD_PING, "Ec Ping", DEV_PERCENT, nullptr}, {M_FX_DUCK, "FX Duck", DEV_PERCENT, nullptr}}},
	// (fx2) FX 6/7 OWN VERB: FORET's own reverb (MACHINE 2/6 encoders 5-7, 3/6 5-6 before).
	{"FX", {
		{M_VERB_SIZE, "R.Size", DEV_PERCENT, nullptr}, {M_VERB_TONE, "R.Tone", DEV_BIPOLAR, nullptr},
		{M_VERB_LEVEL, core::words::kRvbRet, DEV_PERCENT, nullptr}, {X_SPACE + SD_PRE, "Rv Pre", DEV_PERCENT, nullptr},
		// (corr2 rythme, R2) encoder 8: MUTE TAIL (the tails of the mutes ring through this reverb).
		{X_SPACE + SD_DAMP, "Rv Damp", DEV_PERCENT, nullptr}, kDeviceNone, kDeviceNone, {X_MTAIL, "M.Tail", DEV_SWITCH, "off|on"}}},
	{"MOD", {
		{T(TF_LSPEED), core::words::kLfoRate, DEV_PERCENT, nullptr}, {T(TF_LSYNC), "Sync", DEV_SWITCH, kSyncSteps},
		{T(TF_LWAVE), "Wave", DEV_SWITCH, kWaveSteps}, {T(TF_LDEST), "Dest", DEV_SWITCH, kDestSteps},
		{T(TF_LDEPTH), "Depth", DEV_BIPOLAR, nullptr}, {T(TF_LFADE), "Fade", DEV_BIPOLAR, nullptr},
		{T(TF_LMODE), "Mode", DEV_SWITCH, kModeSteps}, {T(TF_LPHASE), "Phase", DEV_PERCENT, nullptr}}},
	{"MOD", {
		{T(TF_PDEST), core::words::kPressTo, DEV_SWITCH, kPressSteps}, {T(TF_PAMT), core::words::kPress, DEV_PERCENT, nullptr},
		{X_VTONE, "Vel>Tone", DEV_PERCENT, nullptr}, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone}},
	{"SEQ", {
		{X_LENGTH, "Length", DEV_NUMBER, nullptr}, {X_PULSES, "Euclid", DEV_NUMBER, nullptr},
		{X_ROTATE, "Rotate", DEV_NUMBER, nullptr}, {X_EMODE, "E.Mode", DEV_SWITCH, kEnergyModeSteps},
		// (final) 5-6: the chain of the scene that plays (PAS 6/6 CHAIN before),
		// 7: FILL latched (PAS 4/6 CLIP's before).
		{X_CHAINNEXT, "Next", DEV_NUMBER, nullptr}, {X_CHAINTIMES, "Times", DEV_NUMBER, nullptr},
		{X_FILLLATCH, "FILL", DEV_SWITCH, "off|on"},
		// Encoder 8 (27/10/2026): AUTO STORE, the machine's (a scene left keeps what it played).
		{X_AUTOSTORE, "AutoStor", DEV_SWITCH, "off|on"}}},
	// (ultime) PAS 2/4 GEN: the generator (Shift + New) and MUTATE (New), the machine's.
	{"SEQ", {
		{X_GEN + GC_STYLE, "Style", DEV_SWITCH, kGenStyleSteps}, {X_GEN + GC_DENSITY, "Density", DEV_PERCENT, nullptr},
		{X_GEN + GC_SWING, "Swing", DEV_PERCENT, nullptr}, {X_GEN + GC_GHOSTS, "Ghosts", DEV_PERCENT, nullptr},
		{X_GEN + GC_FILLS, "Fills", DEV_PERCENT, nullptr}, {X_GEN + GC_COMPLEX, "Complex", DEV_PERCENT, nullptr},
		// (ultime) 7 Target, 8 Mutate (Mutate was 7, KEEP 8: KEEP is row 8 of the pads).
		{X_GEN + GC_TARGET, "Target", DEV_SWITCH, kGenTargetSteps}, {X_GEN + GC_MUTATE, "Mutate", DEV_PERCENT, nullptr}}},
	// (ultime) PAS 3/4 EUCLIDE: the Euclid of the track, its eight settings.
	{"SEQ", {
		// (reanalyse 4, manques) encoder 3: SPEED of the track (its Length stays PAS 1/4's encoder 1).
		{X_PULSES, "Pulses", DEV_NUMBER, nullptr}, {X_ROTATE, "Rotate", DEV_NUMBER, nullptr},
		{X_TSPEED, "Speed", DEV_SWITCH, kTrackSpeedSteps}, {X_ACCP, "Acc.Pul", DEV_NUMBER, nullptr},
		{X_ACCROT, "Acc.Rot", DEV_NUMBER, nullptr}, {X_EPROB, "Prob", DEV_NUMBER, nullptr},
		{X_EVEL, "Vel", DEV_NUMBER, nullptr}, {X_FILLP, "Fill+", DEV_NUMBER, nullptr}}},
	// (corrjeu) PAS 5/5 EUCLID 2: a second Euclid of the track, joined to the first.
	{"SEQ", {
		{X_E2PUL, "Pulses", DEV_NUMBER, nullptr}, {X_E2ROT, "Rotate", DEV_NUMBER, nullptr},
		{X_E2MODE, "Mode", DEV_SWITCH, kEuclid2Steps}, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone}},
	{"MACHINE", {
		{P_MASTER, "Master", DEV_PERCENT, nullptr}, {P_MORPH, "MORPH", DEV_NUMBER, nullptr},
		{P_RATE, "RATE", DEV_SWITCH, kRateSteps},  // next to MORPH, on every machine
		{P_ENERGY, "Energy", DEV_PERCENT, nullptr}, {M_GLUE, "Glue", DEV_PERCENT, nullptr},
		{M_TAPE, "Tape", DEV_PERCENT, nullptr}, {M_SC_TRACK, "SC Trk", DEV_SWITCH, kScSteps},
		{M_SC_RELEASE, "SC Rel", DEV_PERCENT, nullptr}}},
	{"KIT", {
		{trackParam(0, TP_VOICE), "1 VOICE", DEV_SWITCH, kVoiceSteps}, {trackParam(1, TP_VOICE), "2 VOICE", DEV_SWITCH, kVoiceSteps},
		{trackParam(2, TP_VOICE), "3 VOICE", DEV_SWITCH, kVoiceSteps}, {trackParam(3, TP_VOICE), "4 VOICE", DEV_SWITCH, kVoiceSteps},
		{trackParam(4, TP_VOICE), "5 VOICE", DEV_SWITCH, kVoiceSteps}, {trackParam(5, TP_VOICE), "6 VOICE", DEV_SWITCH, kVoiceSteps},
		{trackParam(6, TP_VOICE), "7 VOICE", DEV_SWITCH, kVoiceSteps}, {trackParam(7, TP_VOICE), "8 VOICE", DEV_SWITCH, kVoiceSteps}}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

constexpr int kPageCount = sizeof(kPages) / sizeof(kPages[0]);

/// The tab of each place of Device: 0 = the machine's own page, then the pages
/// of kPages (DeviceMap::at(): 1..kPageCount). For the tabs of the charter.
constexpr int kPageTab[1 + kPageCount] = {TAB_SOURCE, TAB_SOURCE, TAB_FILTRE, TAB_AMPLI, TAB_AMPLI, TAB_FX, TAB_FX, TAB_FX, TAB_MOD, TAB_MOD,
                                          TAB_PAS, TAB_PAS, TAB_PAS, TAB_PAS, TAB_MACHINE, TAB_KIT};  // (fx2) FX 1, OWN ECHO, OWN VERB
static_assert(sizeof(kPageTab) / sizeof(kPageTab[0]) == 1 + kPageCount, "a tab for each place");
/// The place of kPageTab a flat page of kTabs shows, minus one (the index of
/// kPages: flat page 2 = kPages[0]), -1 for page 1 (the machine's own) and for
/// MOD 3/4 CV IN, 4/4 CV OUT (the assignable jacks, drawn by the surface).
/// FX 2/5 - 5/5 (the inserts: the track's, the master's) are no place of
/// kPageTab either (drawn by the surface).
constexpr bool surfacePage(int flat) {
	return flat == DP_DIRT || flat == DP_INSERT || flat == DP_INSERT2 || flat == DP_TINSERT || flat == DP_TINSERT2 || flat == DP_TDYN || flat == DP_TSEND || flat == DP_CVIN || flat == DP_CVOUT || flat == DP_SCALE ||
	       flat == DP_STEPT || flat == DP_LAYS || flat == DP_LAYM;  // (v3 couches) the layers
}
/// (final) SOURCE 2/2 FILTRE AMPLI FX 1/4 = 0-3, MOD 1/4 2/4 = 4-5, PAS 1/4 2/4
/// 3/4 = 6-8, MACHINE 1/6 2/6 = 9-10, KIT = 11.
/// (fx2) SOURCE 2/2 FILTRE AMPLI FX 1/7 = 0-3, FX 5/7 OWN ECHO 6/7 OWN VERB =
/// 4-5, MOD 1/4 2/4 = 6-7, PAS 1/4 2/4 3/4 = 8-10, MACHINE 1/4 = 11, KIT = 12.
/// (lot 7) AMPLI 2/2 = 3: FX 1/7 and all that follow one more.
constexpr int pageIndex(int flat) {
	if (flat < 2 || surfacePage(flat) || flat > kDevPages)
		return -1;
	return flat < DP_DIRT ? flat - 2 : flat < DP_TINSERT ? flat - 3
	     : flat < DP_TSEND ? flat - 6 : flat < DP_CVIN ? flat - 7
	     : flat < DP_STEPT ? flat - 9 : flat < DP_INSERT ? flat - 10 : flat - 13;
}
constexpr int flatPage(int i) {
	return i < 4 ? i + 2 : i < 5 ? i + 3 : i < 7 ? i + 6 : i < 9 ? i + 7
	     : i < 12 ? i + 9 : i < 14 ? i + 10 : i + 13;
}
static_assert(pageIndex(DP_DIRT) == -1 && flatPage(4) == DP_DIRT + 1, "AMP 3/3");
static_assert(pageIndex(DP_LAYS - 1) == kPageCount - 1 && flatPage(kPageCount - 1) == DP_LAYS - 1 && DP_LAYM == kDevPages, "FX has six more sub-pages, MOD two more, MACHINE three");
static_assert(flatPage(2) == DP_AMPLI && flatPage(3) == DP_AMPENV, "(lot 7) AMP 1/2, 2/2");
static_assert(flatPage(4) == DP_TINSERT - 1 && DP_TINSERT2 == DP_TDYN - 1 && flatPage(5) == DP_OWNECHO && flatPage(6) == DP_OWNVERB
                  && DP_OWNECHO == DP_TDYN + 1 && DP_TSEND == DP_OWNVERB + 1 && flatPage(7) == DP_TSEND + 1,
              "(fx2) FX 1/7, its track's insert, 4/7 DYN, 5/7 OWN ECHO, 6/7 OWN VERB, 7/7 REVERB/ECHO/DUCK, then MOD 1/4");
static_assert(flatPage(8) == DP_CVIN - 1 && DP_CVOUT == DP_CVIN + 1 && flatPage(9) == DP_CVOUT + 1, "MOD 1/4 2/4, CV IN, CV OUT, then SEQ");
static_assert(pageIndex(flatPage(3)) == 3 && pageIndex(flatPage(4)) == 4 && pageIndex(flatPage(5)) == 5 && pageIndex(flatPage(6)) == 6
                  && pageIndex(flatPage(9)) == 9 && pageIndex(flatPage(12)) == 12 && pageIndex(flatPage(14)) == 14, "the places and the flat pages agree");
static_assert(flatPage(9) == DP_PAS && flatPage(10) == DP_GEN && flatPage(11) == DP_EUCLID, "(ultime) SEQ 1/4, 2/4 GEN, 3/4 EUCLID");
static_assert(DP_STEPT == DP_EUCLID + 1 && flatPage(12) == DP_EUCLID2 && DP_EUCLID2 == DP_STEPT + 1 && pageIndex(DP_STEPT) < 0,
              "(final) SEQ 1/4, 2/4 EUCLID, 3/4 GEN, 4/4 STEP (the surface's), then MACHINE");
static_assert(flatPage(13) == DP_MACHINE && DP_INSERT == DP_MACHINE + 1 && DP_INSERT2 == DP_INSERT + 1 && DP_SCALE == DP_INSERT2 + 1
                  && flatPage(14) == DP_SCALE + 1,
              "(fx2) MACHINE 1/4, 2/4 - 3/4 MST INSERT, 4/4 SCALE, then KIT");
static_assert(kPageTab[1 + 5] == TAB_FX && kPageTab[1 + 6] == TAB_FX && kPageTab[1 + 13] == TAB_MACHINE, "(fx2) the own echo and reverb in FX");
static_assert(kModChosen == kTrack, "the MOD targets of the track chosen are the pages' codes");
static_assert(G_PAGE + (kDevPages + 1) * push::kEncoders <= G_PANEL, "the gestures of the pages stay theirs");

/// The first place of a tab (0 for SOURCE: the machine's own page).
constexpr int firstPageOf(int tab) {
	for (int p = 0; p <= kPageCount; p++)
		if (kPageTab[p] == tab)
			return p;
	return 0;
}
/// Which of its tab's pages place `page` is (0 = the first) and how many the tab has.
constexpr int subPageOf(int page) { return page <= 0 ? 0 : page - firstPageOf(kPageTab[page]); }
constexpr int pagesOfTab(int tab) {
	int n = 0;
	for (int p = 0; p <= kPageCount; p++)
		n += kPageTab[p] == tab;
	return n;
}

/// The pages as the selected track's voice has them: on the second SOURCE
/// page, encoders 1-6 turn the voice's fifth to tenth controls (FM DRUM,
/// DRUM SYNTH) under their library names, nothing where the voice has none
/// (never a dead encoder with another voice's name); 7-8 the pitch envelope,
/// for every voice. KIT names each encoder after its track.
inline void livePages(const Surface& s, DevicePage (&out)[kPageCount]) {
	for (int p = 0; p < kPageCount; p++)
		out[p] = kPages[p];
	DevicePage& src = out[0];
	int voice = s.voiceOf(s.track);
	for (int e = 0; e < 6; e++) {
		int k = Surface::voiceControl(voice, kVoiceEncoders + e);
		src.control[e] = k < 0 ? kDeviceNone : DeviceControl{kTrack + k, Surface::voiceControlName(voice, kVoiceEncoders + e), DEV_PERCENT, nullptr};
	}
	DevicePage& kit = out[kPageCount - 1];
	for (int t = 0; t < kTracks; t++)
		if (s.names[t][0])
			kit.control[t].name = s.names[t];
}

/// MACHINE 3/3 SCALE (27/10/2026): encoder n = track n's TUNE in Core's key
/// (OFF / ON), under the track's name. No place of kPages: the machine's
/// count of pages stays what it was, the page is the surface's.
inline void scalePage(const Surface& s, DevicePage& out) {
	out.name = "MACHINE";
	for (int t = 0; t < kTracks; t++)
		out.control[t] = DeviceControl{X_SCALE + t, s.names[t][0] ? s.names[t] : "-", DEV_SWITCH, "OFF|ON"};
}


/// (v3 couches) KIT 2/3 COUCHES S: C.LEVEL (the circuit), then the SAMPLE
/// layer (S.LEVEL, S.PICK, S.TUNE, S.DECAY); KIT 3/3 COUCHES M: the MODAL layer
/// (M.LEVEL, M.BODY, M.TUNE, M.DECAY, M.BRIGHT). The selected track's.
inline void layersPage(int page, DevicePage& out) {
	out.name = "KIT";
	for (int e = 0; e < push::kEncoders; e++)
		out.control[e] = kDeviceNone;
	if (page == DP_LAYS) {
		out.control[0] = DeviceControl{X_LAY + LY_CLEVEL, "C.Level", DEV_PERCENT, nullptr};
		out.control[1] = DeviceControl{X_LAY + LY_SLEVEL, "S.Level", DEV_PERCENT, nullptr};
		out.control[2] = DeviceControl{X_LAY + LY_SPICK, "S.Pick", DEV_SWITCH, factoryLayers().steps};
		out.control[3] = DeviceControl{X_LAY + LY_STUNE, "S.Tune", DEV_BIPOLAR, nullptr};
		out.control[4] = DeviceControl{X_LAY + LY_SDECAY, "S.Decay", DEV_PERCENT, nullptr};
		out.control[5] = DeviceControl{X_KLEN, "Len", DEV_PERCENT, nullptr};  // (lot1512 son, 3)
		out.control[6] = DeviceControl{X_KCLICK, "Click", DEV_PERCENT, nullptr};
		out.control[7] = DeviceControl{X_KBASS, "K.Bass", DEV_SWITCH, "off|on"};  // (lot1512 son, 4)
	}
	else {
		out.control[0] = DeviceControl{X_LAY + LY_MLEVEL, "M.Level", DEV_PERCENT, nullptr};
		out.control[1] = DeviceControl{X_LAY + LY_MBODY, "M.Body", DEV_SWITCH, kBodySteps};
		out.control[2] = DeviceControl{X_LAY + LY_MTUNE, "M.Tune", DEV_PERCENT, nullptr};
		out.control[3] = DeviceControl{X_LAY + LY_MDECAY, "M.Decay", DEV_PERCENT, nullptr};
		out.control[4] = DeviceControl{X_LAY + LY_MBRIGHT, "M.Bright", DEV_PERCENT, nullptr};
		out.control[5] = DeviceControl{X_LAY + LY_CLEVEL, "C.Level", DEV_PERCENT, nullptr};
	}
}
/// FX 4/4 DYN (2026-11-05): SEND A, SEND B, the section (DUCK GATE GLUE
/// GLUE+), its five settings (Dynamics.hpp). DUCK's DEPTH is the track's Duck
/// (FX 1/4, a param: locks, MOD as ever), GLUE+'s last the bus's Glue knob.
inline void dynPage(const Surface& s, DevicePage& out) {
	out.name = "FX";
	for (int e = 0; e < push::kEncoders; e++)
		out.control[e] = kDeviceNone;
	out.control[0] = DeviceControl{X_DSENDA, core::kSendReverbLabel, DEV_PERCENT, nullptr};  // (dekel vue) once SEND A
	out.control[1] = DeviceControl{X_DSENDB, core::kSendEchoLabel, DEV_PERCENT, nullptr};
	out.control[2] = DeviceControl{X_DSEC, "DYN", DEV_SWITCH, kDynSectionSteps};
	for (int slot = 0; slot < 5; slot++) {
		int code = dynSlotOf(s.dynSection, slot);
		DeviceControl& c = out.control[3 + slot];
		if (code == kDynDepth)
			c = DeviceControl{kTrack + soundFx(TF_DUCK), "DEPTH", DEV_PERCENT, nullptr};
		else if (code == kDynGlueKnob)
			c = DeviceControl{M_GLUE, "GLUE", DEV_PERCENT, nullptr};
		else if (code >= kGlueCode)
			c = DeviceControl{X_DSLOT + slot, kGlueNames[code - kGlueCode], code == kGlueCode + GS_AUTO ? DEV_SWITCH : DEV_PERCENT,
			                  code == kGlueCode + GS_AUTO ? "off|AUTO" : nullptr};
		else if (code >= 0)
			c = DeviceControl{X_DSLOT + slot, kDynNames[code], DEV_PERCENT, nullptr};
	}
}
/// (ultime) FX 5/5 SEND/DUCK, the last of FX, the same page on every machine
/// (releve_jeu.md B.3): SEND A, SEND B, Duck Src (the side chain's track, SC
/// Trk of MACHINE 1/6), Depth (the track's Duck, FX 1/5), then the duck's
/// ATTACK, HOLD, RELEASE, CURVE. The settings of DYN and FX 1/5 shown again:
/// the same values, the same keys, the same locks and MOD targets.
inline void sendDuckPage(DevicePage& out) {
	out.name = "FX";
	out.control[0] = DeviceControl{X_DSENDA, core::kSendReverbLabel, DEV_PERCENT, nullptr};  // (dekel vue) once Send A
	out.control[1] = DeviceControl{X_DSENDB, core::kSendEchoLabel, DEV_PERCENT, nullptr};
	out.control[2] = DeviceControl{M_SC_TRACK, "DuckSrc", DEV_SWITCH, kScSteps};
	out.control[3] = DeviceControl{kTrack + soundFx(TF_DUCK), "Duck", DEV_PERCENT, nullptr};
	static const char* const kNames[4] = {"Attack", "Hold", "DuckRel", "Curve"};
	for (int i = 0; i < 4; i++)
		out.control[4 + i] = DeviceControl{X_DDUCK + i, kNames[i], DEV_PERCENT, nullptr};
}
inline int sendOfCode(int id) { return id == X_DSENDA ? 0 : id == X_DSENDB ? 1 : -1; }
/// The DynSlot (or kGlueCode + GlueSlot) of a code of DYN, -1 = none.
inline int dynCodeOf(const Surface& s, int id) {
	if (id >= X_DDUCK && id < X_DDUCK_END)  // (ultime) SEND/DUCK
		return DS_DATK + (id - X_DDUCK);
	if (id == X_DSENDA)
		return DS_SENDA;
	if (id == X_DSENDB)
		return DS_SENDB;
	if (id >= X_DSLOT && id < X_DSLOT_END) {
		int code = dynSlotOf(s.dynSection, id - X_DSLOT);
		return code >= 0 ? code : -1;
	}
	return -1;
}
/// (fx2) Where each detail of the bus's echo and reverb (SpaceDetailCtl) is:
/// FX 5/7 OWN ECHO encoders 5-7, FX 6/7 OWN VERB encoders 4-5 (MACHINE 3/6
/// ECHO+RVB, a page of the surface, before). For the gestures of Undo.
constexpr int kSpacePage[kSpaceDetails] = {DP_OWNECHO, DP_OWNECHO, DP_OWNECHO, DP_OWNVERB, DP_OWNVERB};
constexpr int kSpaceEnc[kSpaceDetails] = {4, 5, 6, 3, 4};

/// The Rack param of a control of the pages, for the selected track `track`.
constexpr int paramOf(int id, int track) { return id >= kTrack && id < kTrack + kSoundParams ? soundParam(track, id - kTrack) : id; }

/// The controls of the pages that the surface keeps itself: the sequencer
/// settings always; a sound param of the selected track while steps are held
/// (the page then sets their lock) or while the alternate pad of a track is
/// held in Play (its alternate sound). False: a Rack param.
inline bool extra(const Surface& s, int id, float& min, float& max, float& value) {
	const Track& tr = s.trackData(s.track);
	if (id >= X_SCALE && id < X_SCALE_END) {  // MACHINE 3/3 SCALE
		min = 0.f;
		max = 1.f;
		value = s.scaleOn(id - X_SCALE) ? 1.f : 0.f;
		return true;
	}
	if (id >= X_SPACE && id < X_SPACE_END) {  // (2026-11-05, son) MACHINE 6/6 ECHO+RVB
		min = 0.f;
		max = 1.f;
		value = s.engine.space[id - X_SPACE];
		return true;
	}
	if (id == X_FILLLATCH) {  // (final) PAS 1/4, encoder 7
		min = 0.f;
		max = 1.f;
		value = s.fillLatch ? 1.f : 0.f;
		return true;
	}
	if (id == X_AUTOSTORE) {  // PAS 1/3, encoder 8
		min = 0.f;
		max = 1.f;
		value = s.autoStore ? 1.f : 0.f;
		return true;
	}
	if (id == X_MTAIL) {  // (corr2 rythme, R2) FX 6/7, encoder 8
		min = 0.f;
		max = 1.f;
		value = s.opt(FO_TAIL) ? 1.f : 0.f;
		return true;
	}
	if (id == X_DSEC) {  // (2026-11-05) FX 4/4 DYN: the section
		min = 0.f;
		max = kDynSections - 1.f;
		value = static_cast<float>(s.dynSection);
		return true;
	}
	if (dynCodeOf(s, id) >= 0) {  // (2026-11-05) FX 4/4 DYN: the sends, the dynamics' detail
		min = 0.f;
		max = 1.f;
		value = s.dynValue(s.track, dynCodeOf(s, id));
		if (s.held && (id == X_DSENDA || id == X_DSENDB))  // (ultime) the lock of the held step
			value = s.heldValue(id == X_DSENDA ? LK_SENDA : LK_SENDB);
		return true;
	}
	if (id == X_CHAINNEXT || id == X_CHAINTIMES) {  // PAS 6/6 CHAIN (2026-11-04), the scene that plays
		int p = s.engine.current;
		min = id == X_CHAINNEXT ? 0.f : 1.f;
		max = id == X_CHAINNEXT ? static_cast<float>(kPatterns) : static_cast<float>(core::kChainPassesMax);
		value = id == X_CHAINNEXT ? static_cast<float>(s.chain.next(p) + 1) : static_cast<float>(s.chain.times(p));
		return true;
	}
	if (id == X_TSPEED) {  // (reanalyse 4, manques) the track's SPEED
		min = 0.f;
		max = kTrackSpeeds - 1.f;
		value = tr.speed;
		return true;
	}
	if (id == X_DTYPE) {  // (2026-11-23, v1 drives) the TYPE of the track's DRIVE
		min = 0.f;
		max = core::drive::kTypes - 1.f;
		value = s.held ? std::round(s.heldValue(LK_DTYPE)) : static_cast<float>(s.driveType(s.track));  // (lot 1512, verrous) the held step's lock
		return true;
	}
	if (id >= X_LAY && id < X_LAY_END) {  // (v3 couches) a layer of the selected track
		layerRange(id - X_LAY, min, max);
		value = s.layerValue(s.track, id - X_LAY);
		return true;
	}
	if (id == X_VTONE) {  // (lot 25)
		min = 0.f;
		max = 1.f;
		value = s.velToneOf(s.track);
		return true;
	}
	if (id == X_KBASS) {  // (lot1512 son, 4) K.BASS
		min = 0.f;
		max = 1.f;
		value = s.kickBass ? 1.f : 0.f;
		return true;
	}
	if (id == X_KLEN || id == X_KCLICK) {  // (lot1512 son, 3) KICK LEN, CLICK
		min = 0.f;
		max = 1.f;
		value = id == X_KLEN ? s.kickLenOf(s.track) : s.kickClickOf(s.track);
		return true;
	}
	if (id == X_LENGTH) {
		min = 1.f;
		max = kSteps;
		value = tr.length;
		return true;
	}
	if (id == X_PULSES) {
		min = 0.f;
		max = tr.length;
		value = tr.pulses;
		return true;
	}
	if (id == X_ROTATE) {
		min = 0.f;
		max = static_cast<float>(tr.length > 1 ? tr.length - 1 : 0);
		value = tr.rotate;
		return true;
	}
	// The ENERGY mode, the page EUCLIDE (the selected track's), the page GEN (the machine's).
	int x = trackExtraOf(id);
	if (x >= EX_EMODE) {
		min = 0.f;
		max = s.trackSettingMax(s.track, x);
		value = s.trackSetting(s.track, x);
		return true;
	}
	if (id >= X_GEN && id < X_GEN_END) {
		int g = id - X_GEN;
		min = 0.f;
		max = g == GC_STYLE ? kGenStyles - 1.f : g == GC_KEEP ? static_cast<float>(kTracks) : g == GC_TARGET ? kGenTargets - 1.f : 1.f;
		value = g == GC_KEEP ? static_cast<float>(s.keptCount()) : s.genValue(g);
		return true;
	}
	if (id >= kTrack && id < kTrack + kSoundParams && (s.held || s.altHeld >= 0)) {
		int k = id - kTrack;
		const ParamDef& d = soundParamDef(k);
		min = d.min;
		max = d.max;
		if (s.held)
			value = s.heldValue(k);
		else {
			int t = s.altHeld;
			value = (s.engine.altMask[t] >> k) & 1ull ? s.engine.alt[t][k] : s.param[soundParam(t, k)];
		}
		return true;
	}
	return false;
}
inline void setExtra(Surface& s, int id, float value) {
	const Track& tr = s.trackData(s.track);
	int n = static_cast<int>(std::lround(value));
	if (id >= X_SCALE && id < X_SCALE_END)
		s.scaleSet(id - X_SCALE, n != 0);
	else if (id == X_DSEC)  // (2026-11-05) the section of DYN: the view's, no Undo
		s.dynSection = clampInt(n, 0, kDynSections - 1);
	else if ((id == X_DSENDA || id == X_DSENDB) && s.held) {  // (ultime) the send locked on the held steps
		s.keepGesture(G_LOCK + (id == X_DSENDA ? 0 : 1), "lock of a step");
		s.lockHeldTo(id == X_DSENDA ? LK_SENDA : LK_SENDB, value);
	}
	else if (dynCodeOf(s, id) >= 0)
		s.dynSet(s.track, dynCodeOf(s, id), value,
		         id >= X_DDUCK && id < X_DDUCK_END ? G_PAGE + DP_TSEND * push::kEncoders + 4 + (id - X_DDUCK)
		                                           : G_PAGE + DP_TDYN * push::kEncoders + (id == X_DSENDA ? 0 : id == X_DSENDB ? 1 : 3 + id - X_DSLOT));
	else if (id == X_AUTOSTORE)
		s.setAutoStore(n != 0);
	else if (id == X_MTAIL)  // (corr2 rythme, R2) a setting, no Undo (as AUTO STORE)
		s.setMuteTail(n != 0);
	else if (id >= X_SPACE && id < X_SPACE_END)  // (2026-11-05, son) one entry of Undo a gesture
		s.spaceSet(id - X_SPACE, value, G_PAGE + kSpacePage[id - X_SPACE] * push::kEncoders + kSpaceEnc[id - X_SPACE]);
	else if (id == X_CHAINNEXT)  // (2026-11-04) one entry of Undo a gesture of the encoder (final: PAS 1/4, 5)
		s.chainEdit(n - 1, s.chain.times(s.engine.current), G_PAGE + DP_PAS * push::kEncoders + 4);
	else if (id == X_CHAINTIMES)
		s.chainEdit(s.chain.next(s.engine.current), n, G_PAGE + DP_PAS * push::kEncoders + 5);
	else if (id == X_FILLLATCH)  // (final) the view's latch, no Undo (as CLIP's was)
		s.setFillLatch(n != 0);
	else if (id == X_TSPEED)  // (reanalyse 4, manques) one entry of Undo
		s.setTrackSpeed(s.track, n);
	else if (id == X_DTYPE && s.held) {  // (lot 1512, verrous) the TYPE locked on the held steps
		s.keepGesture(G_LOCK + 7, "lock of a step");
		s.lockHeldTo(LK_DTYPE, static_cast<float>(core::drive::clampType(n)));
		if (!s.deleteHeld)
			s.guide.say("STEP %d DRIVE %s", (s.firstHeld >= 0 ? s.firstHeld : 0) + 1, core::drive::kTypeNames[core::drive::clampType(n)]);
	}
	else if (id == X_DTYPE)  // (2026-11-23, v1 drives) one entry of Undo a gesture
		s.setDriveType(s.track, n, G_PAGE + DP_AMPLI * push::kEncoders + 7);
	else if (id >= X_LAY && id < X_LAY_END)  // (v3 couches) one entry of Undo a gesture
		s.setLayer(s.track, id - X_LAY, value, G_PAGE + DP_LAYS * push::kEncoders + (id - X_LAY));
	else if (id == X_KLEN)  // (lot1512 son, 3) one entry of Undo a gesture
		s.setKickLen(s.track, value, G_PAGE + DP_LAYS * push::kEncoders + 5);
	else if (id == X_KCLICK)
		s.setKickClick(s.track, value, G_PAGE + DP_LAYS * push::kEncoders + 6);
	else if (id == X_VTONE)  // (lot 25) a setting, no Undo (as K.BASS)
		s.setVelTone(s.track, value);
	else if (id == X_KBASS)  // (lot1512 son, 4) a setting, no Undo (as MUTE TAIL)
		s.setKickBass(n != 0);
	else if (id == X_LENGTH)
		s.setEuclid(tr.pulses, tr.rotate, n);
	else if (id == X_PULSES)
		s.setEuclid(n, tr.rotate, tr.length);
	else if (id == X_ROTATE)
		s.setEuclid(tr.pulses, n, tr.length);
	else if (trackExtraOf(id) >= EX_EMODE) {
		if (id >= X_E2PUL) {  // (corrjeu) an entry of Undo for each control, not the first Euclid's
			char what[24];
			std::snprintf(what, sizeof(what), "%.10s euclid 2", s.names[s.track]);
			s.keepGesture(G_PAGE + DP_EUCLID2 * push::kEncoders + (id - X_E2PUL), what);
		}
		else
			s.keepTrack(trackExtraOf(id) == EX_EMODE ? "ENERGY mode" : "euclid");
		s.setTrackSetting(s.track, trackExtraOf(id), n);
	}
	else if (id == X_GEN + GC_KEEP)
		s.keepCount(n);
	else if (id >= X_GEN && id < X_GEN_END)
		s.genSet(id - X_GEN, value, G_GEN + (id - X_GEN));
	else if (id >= kTrack && id < kTrack + kSoundParams && s.held)
		s.lockHeldTo(id - kTrack, value);
	else if (id >= kTrack && id < kTrack + kSoundParams && s.altHeld >= 0) {
		int k = id - kTrack, t = s.altHeld;
		const ParamDef& d = soundParamDef(k);
		if (s.deleteHeld)
			s.engine.altMask[t] &= ~(1ull << k);
		else {
			s.engine.alt[t][k] = clampF(value, d.min, d.max);
			s.engine.altMask[t] |= 1ull << k;
		}
	}
}

// --- the tabs, drawn and turned by the surface (Surface::devPage) ----------------------
// Flat page 1 of pushforet::kTabs is SOURCE 1/2, the machine's own page 1
// (Surface::page1Turn); flat page p >= 2 is kPages[p - 2] as the selected
// voice has it (livePages()).

/// The range of a Rack param of the module.
inline void rackRange(int id, float& lo, float& hi) {
	int k = soundIndex(id);
	lo = 0.f;
	hi = 1.f;
	if (k >= 0) {
		lo = soundParamDef(k).min;
		hi = soundParamDef(k).max;
	}
	else if (id >= kMachineFirst && id < kParams) {
		lo = machineDef(id).d.min;
		hi = machineDef(id).d.max;
	}
	else if (id == P_MORPH)
		hi = static_cast<float>(kMorphBarsMax);
	else if (id == P_RATE)
		hi = static_cast<float>(core::kRates - 1);
}

/// The controls of the pages behind core::deviceNudge / deviceValue: a Rack
/// param of the selected track or of the machine, or what extra() keeps.
struct PageParams : core::DeviceParams {
	Surface* s;
	int showId = -1;        // a param a MOD jack moves (the display): shown as it plays
	float showValue = 0.f;
	explicit PageParams(Surface* surface) : s(surface) {}
	float deviceMin(int id) const override {
		float lo, hi, v;
		if (extra(*s, id, lo, hi, v))
			return lo;
		rackRange(paramOf(id, s->track), lo, hi);
		return lo;
	}
	float deviceMax(int id) const override {
		float lo, hi, v;
		if (extra(*s, id, lo, hi, v))
			return hi;
		rackRange(paramOf(id, s->track), lo, hi);
		return hi;
	}
	float deviceGet(int id) const override {
		float lo, hi, v;
		if (extra(*s, id, lo, hi, v))
			return v;
		int r = paramOf(id, s->track);
		return r == showId ? showValue : s->param[r];
	}
	void deviceSet(int id, float value) override {
		float lo, hi, v;
		if (extra(*s, id, lo, hi, v))
			setExtra(*s, id, value);
		else
			s->param[paramOf(id, s->track)] = value;
	}
};

/// The page of flat page `page` (2..kDevPages) as the selected voice has it
/// (false for page 1 and for CV IN / CV OUT, which the surface draws).
inline bool livePage(const Surface& s, int page, core::DevicePage& out) {
	if (page == DP_LAYS || page == DP_LAYM) {  // (v3 couches)
		layersPage(page, out);
		return true;
	}
	if (page == DP_SCALE) {
		scalePage(s, out);
		return true;
	}
	if (page == DP_TDYN) {
		dynPage(s, out);
		return true;
	}
	if (page == DP_TSEND) {  // (ultime)
		sendDuckPage(out);
		return true;
	}
	int i = pageIndex(page);
	if (i < 0 || i >= kPageCount)
		return false;
	core::DevicePage pages[kPageCount];
	livePages(s, pages);
	out = pages[i];
	return true;
}

inline void pageTurn(Surface& s, int enc, int delta) {
	core::DevicePage pg;
	if (!livePage(s, s.devPage, pg) || enc < 0 || enc >= push::kEncoders)
		return;
	const core::DeviceControl& c = pg.control[enc];
	if (c.param < 0)
		return;
	bool sound = c.param >= kTrack && c.param < kTrack + kSoundParams;
	if (s.condTurn && s.held) {  // (lot 1412, condverrou) Fixed Length held: the condition of the lock
		int k = s.encoderLock(enc);
		if (k >= 0)
			s.lockCondTurn(k, delta);
		else
			s.guide.say("FixLen: no lock here");
		return;
	}
	const bool voice = c.param < kTrack && soundIndex(c.param) == TP_VOICE;
	const int voiceG = G_PAGE + s.devPage * push::kEncoders + enc;
	if (voice && !s.ctx.shift && s.voiceIntoSamples(soundTrack(c.param), delta, voiceG))  // (2026-11-05) on into the family's samples
		return;
	if (sound && s.held) {
		s.heldEdited = true;
		s.keepGesture(G_LOCK + enc, "lock of a step");
	}
	else if (sound && s.altHeld >= 0)
		s.keepGesture(G_ALT + enc, "alternate sound");
	else if (c.param < X_LENGTH)  // the sequencer's settings keep their own (Surface::keepTrack)
		s.keepGesture(G_PAGE + s.devPage * push::kEncoders + enc, s.controlName(paramOf(c.param, s.track), c.name));
	// KIT: a turn = the next voice family by family, Shift + a turn = the
	// first voice of the next family (KICK, SNARE/CLAP, HATS/CYMB, TOMS/CONGA,
	// PERC, HAND DRUM, TONAL, SYNTH, NONE; Families.hpp) or back, so that the
	// long list is short to cross; the display says which. (Before
	// 2026-11-03: the list's own order, and Shift by machine: 808, 909...)
	// (2026-11-03, FAMILY) a turn = the next voice inside its fine family
	// (KICK: the kicks), Shift + a turn = FAMILY (EMPTY, KICK, CLAP, SNARE,
	// CH, OH ...: the voice it had last there, else the first). Before: the
	// whole list family by family, Shift the first of the next broad family.
	if (voice) {
		int t = soundTrack(c.param);
		int from = static_cast<int>(std::lround(s.param[c.param]));
		int to = s.ctx.shift ? s.familyTurnOf(t, from, delta) : voiceTurnInFamily(from, delta);
		s.param[c.param] = static_cast<float>(to);
		s.settleVoice(t, from, to);  // (lot6) as from Note: the controls of the voice before under another name are not kept
		s.rememberVoice(t, to);
		s.sayVoice(c.name, to);
		return;
	}
	// (2026-11-05) The bus's Glue knob, turned: its own law again (the detail of DYN set aside).
	if (c.param == M_GLUE)
		s.engine.dyn.glueOwn = 0;
	PageParams pp(&s);
	// (r1) LENGTH (PAS 1/4): Shift + a turn = 16 steps, as PAS CLIP's LEN did.
	if (c.param == X_LENGTH && s.ctx.shift && delta != 0) {
		const Track& tr = s.trackData(s.track);
		s.setEuclid(tr.pulses, tr.rotate, clampInt(tr.length + (delta > 0 ? 16 : -16), 1, kSteps));
		return;
	}
	// (v9 gen browse) GEN's Style (PAS 2/4): (familles) a turn walks the styles by
	// genre (FREE, PSY, HARD, ACID...), in each in the order of the pages of Shift + New
	// (kGenStyleOrder), Shift = the next genre. The value set, shown and
	// saved is the style's number as before (a patch of before reads the same).
	if (c.param == X_GEN + GC_STYLE && delta != 0) {
		s.genSet(GC_STYLE, static_cast<float>(core::families::styleTurn(kGenStyleNames, kGenStyleOrder, s.gen.style, delta, s.ctx.shift)), G_GEN + GC_STYLE);
		return;
	}
	// (lot1512 liste, 18) Select + the Hold encoder: the track's Hold in musical time, or in seconds.
	if (sound && !s.held && s.altHeld < 0 && s.guide.select && c.param >= kTrack && c.param - kTrack == soundFx(TF_HOLD) && delta != 0) {
		bool& on = s.engine.holdSync[s.track];  // (relecture) right = on the tempo, left = in seconds
		on = delta > 0;
		s.paramsChanged = true;
		s.guide.say(on ? "HOLD: on the tempo (1/16..2 bars)" : "HOLD: in seconds");
		return;
	}
	if (sound && s.boxSteps(s.track, c.param - kTrack))  // (relecture) a switch of a drum box: a place a detent
		pp.deviceSet(c.param, s.soundNudge(s.track, c.param - kTrack, pp.deviceGet(c.param), delta, s.ctx.shift));
	else
		core::deviceNudge(c, pp, delta, s.ctx.shift);
	// (2026-11-17, crash test) AMPLI Decay turned while Hold is at 100 % (the
	// voice free, the factory's): Hold goes to 0 so that the Decay is heard.
	if (sound && !s.held && s.altHeld < 0 && c.param - kTrack == soundFx(TF_DEC))
		s.decayWakesAmp(s.track);
}

inline void drawPage(const Surface& s, core::Canvas& cv) {
	core::DevicePage pg;
	if (!livePage(s, s.devPage, pg))
		return;
	PageParams pp(const_cast<Surface*>(&s));  // read only
	const Step* held = s.held && s.firstHeld >= 0 ? &s.trackData(s.track).steps[s.firstHeld] : nullptr;
	char buf[24];
	for (int e = 0; e < push::kEncoders; e++) {
		const core::DeviceControl& c = pg.control[e];
		if (c.param < 0) {
			cv.setColumn(1, e, "");
			cv.setColumn(2, e, "");
			continue;
		}
		int k = c.param >= kTrack && c.param < kTrack + kSoundParams ? c.param - kTrack : -1;
		bool locked = k >= 0 && ((held && held->hasLock(k)) || (!held && s.altHeld >= 0 && ((s.engine.altMask[s.altHeld] >> k) & 1ull)));
		int sendLock = c.param == X_DSENDA ? LK_SENDA : c.param == X_DSENDB ? LK_SENDB : c.param == X_DTYPE ? LK_DTYPE : -1;  // (ultime); (lot 1512, verrous) TYPE
		if (sendLock >= 0 && held && held->hasLock(sendLock))
			locked = true;
		std::snprintf(buf, sizeof(buf), "%s%s", core::deviceName(c, pp), locked ? "*" : "");  // (familles)
		buf[push::kDisplayColumnWidth] = 0;
		cv.setColumn(1, e, buf);
		// A cabled MOD jack moves it (not a lock, not an alternate sound): the
		// value as it plays, '~' in front.
		float lo, hi, v;
		int r = paramOf(c.param, s.track);
		pp.showId = -1;
		bool moved = !extra(s, c.param, lo, hi, v) && s.mod.modulated(modTable(), r, pp.showValue);
		if (moved)
			pp.showId = r;
		core::deviceValue(c, pp, buf, push::kDisplayColumnWidth + 1);
		if (k == soundFx(TF_ATK) || k == soundFx(TF_DEC) || k == soundFx(TF_FATK) || k == soundFx(TF_FDEC) ||
		    (k == soundFx(TF_HOLD) && !s.engine.holdSync[s.track])) {
			const float x = pp.deviceGet(c.param);
			const float ms = k == soundFx(TF_ATK) ? 500.f * x * x : k == soundFx(TF_FATK) ? 1000.f * x * x
			               : k == soundFx(TF_DEC) ? 20.f * std::exp2(8.f * x) : k == soundFx(TF_FDEC) ? 10.f * std::exp2(9.f * x)
			               : 2000.f * x * x;
			if (k == soundFx(TF_HOLD) && x >= 0.995f)
				std::snprintf(buf, sizeof(buf), "FREE");
			else
				std::snprintf(buf, sizeof(buf), "%.0f ms", static_cast<double>(ms));
		}
		// (lot1512 liste, 18) Hold on the tempo: its length ("1/8"), 100 % stays "free".
		if (k == soundFx(TF_HOLD) && s.engine.holdSync[s.track]) {
			const float hv = pp.deviceGet(c.param);
			std::snprintf(buf, sizeof(buf), "%s", hv >= 0.995f ? "free" : kHoldSyncNames[holdSyncIndex(hv)]);
		}
		// The page GEN's KEEP: the tracks kept ("1......8"); EUCLIDE's VEL 0 = each step's own.
		if (c.param == X_GEN + GC_KEEP)
			Surface::keepText(s.gen.keep, buf, sizeof(buf));
		else if (c.param == X_EVEL && s.trackData(s.track).evel == 0)
			std::snprintf(buf, sizeof(buf), "step");
		else if (c.param == X_EPROB)
			std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(s.trackData(s.track).eprob));
		else if (c.param >= X_SCALE && c.param < X_SCALE_END)
			s.scaleColumn(c.param - X_SCALE, buf, sizeof(buf));  // the note ("A1"), off, -- (no pitch)
		else if (c.param == X_CHAINNEXT) {  // (2026-11-04) "--" or "S2"
			int n = s.chain.next(s.engine.current);
			if (n < 0)
				std::snprintf(buf, sizeof(buf), "--");
			else
				std::snprintf(buf, sizeof(buf), "%s", session::sceneTag(n));
		}
		else if (c.param == X_CHAINTIMES)
			std::snprintf(buf, sizeof(buf), "x%d", s.chain.times(s.engine.current));
		else if (sendLock >= 0 && s.held) {  // (ultime) the held step's send
			char t[12];
			dynText(dynCodeOf(s, c.param), s.heldValue(sendLock), t, sizeof(t));
			std::snprintf(buf, sizeof(buf), "%s%s", locked ? "*" : "", t);
		}
		else if (dynCodeOf(s, c.param) >= 0)  // (2026-11-05) DYN: ms, dB, OFF...
			s.dynColumn(s.track, dynCodeOf(s, c.param), buf, sizeof(buf));
		else if (c.param >= X_SPACE && c.param < X_SPACE_END)  // (2026-11-05, son) Hz, ms
			Surface::spaceText(c.param - X_SPACE, s.engine.space[c.param - X_SPACE], buf, sizeof(buf));
		else if (k == TP_X3 && s.voiceOf(s.track) == kSampleVoice)  // (sons2, breaks) SLICE: ALL, S5/21
			s.sliceText(s.track, held && held->hasLock(k) ? held->lockValue(k) : s.param[trackParam(s.track, TP_X3)], locked, buf, sizeof(buf));
		else if (k == TP_X4 && s.voiceOf(s.track) == kSampleVoice)  // (lot 0312, percus) SP-1200: OFF, SP FIX, SP DYN, SP RAW
			std::snprintf(buf, sizeof(buf), "%s%s", locked ? "*" : "", kSpNames[spOfValue(held && held->hasLock(k) ? held->lockValue(k) : s.param[trackParam(s.track, TP_X4)])]);
		else if (k >= 0 && k < TP_COUNT && s.boxSteps(s.track, k))  // (lot 2412) the ER-1's TYPE and WAVE
			std::snprintf(buf, sizeof(buf), "%s%.7s", locked ? "*" : "", s.boxWord(s.track, k, held && held->hasLock(k) ? held->lockValue(k) : s.param[trackParam(s.track, k)]));
		if (moved) {
			char t[24];
			std::snprintf(t, sizeof(t), "~%s", buf);
			std::snprintf(buf, sizeof(buf), "%.*s", push::kDisplayColumnWidth, t);
		}
		const int key = sendLock >= 0 ? sendLock : k;
		if (held && key >= 0 && held->hasLock(key))
			core::offsetColumn(buf, sizeof(buf), core::nativeMark(held->lock[held->lockAt(key)].value));
		cv.setColumn(2, e, buf);
	}
}

inline int pageLock(const Surface& s, int enc) {
	int id = pageControl(s, enc);
	return id >= kTrack && id < kTrack + kSoundParams ? id - kTrack : id == X_DSENDA ? LK_SENDA : id == X_DSENDB ? LK_SENDB
	     : id == X_DTYPE ? LK_DTYPE : -1;  // (lot 1512, verrous) the drive TYPE
}

inline int pageControl(const Surface& s, int enc) {
	core::DevicePage pg;
	if (!livePage(s, s.devPage, pg) || enc < 0 || enc >= push::kEncoders)
		return -1;
	return pg.control[enc].param;
}

inline int pageTarget(const Surface& s, int enc) {
	core::DevicePage pg;
	if (!livePage(s, s.devPage, pg) || enc < 0 || enc >= push::kEncoders)
		return -1;
	int id = pg.control[enc].param;
	float lo, hi, v;
	if (id < 0 || extra(s, id, lo, hi, v))
		return -1;
	return paramOf(id, s.track);
}

// --- (r2, D-N1) the automation of what is no Rack param ----------------------------------
// Record on a page whose encoder turns a send (FX 4/5 DYN, 5/5 SEND/DUCK: SEND A
// / B of the selected track), the detail of ECHO+RVB (MACHINE 3/6), the dose and
// main settings of the track's insert (FX 2/5) or the main settings of the
// master insert (MACHINE 4/6): a lane of its own, as BRUME's. Its id after every
// param (saved by id: kAutoExt + the ModExt index, kAutoSpace + the detail),
// read and written on the state the encoder turns (the effect chosen now: a
// lane of an insert's place reads 0 and writes nothing while another effect is
// there). Nothing recorded: nothing changes.
constexpr int kAutoExt = 1 << 21;
constexpr int kAutoSpace = kAutoExt + 8192;
constexpr int kAutoDirt = kAutoSpace + kSpaceDetails;
inline bool autoLaneIs(int lane) { return lane >= kAutoExt && lane < kAutoDirt + kTracks * DI_COUNT; }
/// The lane encoder `enc` records on the page up, -1 = none (a Rack param, or nothing).
inline int autoLane(const Surface& s, int enc) {
	if (!s.paged() || s.devPage == 1 || s.held || s.altHeld >= 0 || enc < 0 || enc >= push::kEncoders)
		return -1;
	if (s.devPage == DP_DIRT)
		return kDirtAt[enc] < 0 || s.trackHeld || (s.sceneHeld >= 0 && enc < 2 && !s.repeatHeld)
		    ? -1 : kAutoDirt + s.track * DI_COUNT + kDirtAt[enc];
	if (s.trackInsPage()) {
		if (s.insSub() != 0)
			return -1;
		const core::InsertState& st = s.engine.trackIns[s.track].s;
		if (st.edit) {  // (lot 0812F, insertb) SLOT B shown: B's lanes
			if (st.fx2 == core::IFX_NONE)
				return -1;
			if (enc == 1)
				return kAutoExt + XV_DOSEB + s.track;
			if (enc >= 3 && s.insSlotMain(s.track, 1, enc - 3) >= 0)
				return kAutoExt + XV_INSB + s.track * core::kInsertMain + (enc - 3);
			return -1;
		}
		if (enc == 1)
			return kAutoExt + XV_DOSE + s.track;
		if (enc >= 3 && core::insertSlotOf(s.engine.trackIns[s.track].s, 0, enc, false) != core::kInsertNothing)
			return kAutoExt + XV_INS + s.track * core::kInsertMain + (enc - 3);
		return -1;
	}
	if (s.devPage == DP_INSERT) {
		if (enc < 3)
			return -1;
		const core::InsertState& st = s.engine.ins.s;
		int k = core::insertSpec(st.fx).main[enc - 3];
		int place = core::insertModPlace(st.fx, k);
		return place >= 0 ? kAutoExt + XV_BUS + place : -1;
	}
	int id = pageControl(s, enc);
	if (sendOfCode(id) >= 0)
		return kAutoExt + (sendOfCode(id) ? XV_SENDB : XV_SENDA) + s.track;
	if (id >= X_SPACE && id < X_SPACE_END)
		return kAutoSpace + (id - X_SPACE);
	return -1;
}
/// The range of a track insert's main setting `n` (the effect chosen), false = nothing there.
inline bool autoInsRange(const core::InsertState& st, int n, int& k, float& lo, float& hi, bool& step) {
	const core::InsertSpec& sp = core::insertSpec(st.fx);
	k = n >= 0 && n < core::kInsertMain ? sp.main[n] : -1;
	if (k < 0 || k >= sp.count)
		return false;
	core::insertModRange(st, st.fx, k, lo, hi, step);  // (lot2012 restes) the insert's scale
	return hi > lo;
}
/// The lane's value as 0..1.
inline float autoLaneRead(const Surface& s, int lane) {
	if (lane >= kAutoDirt && autoLaneIs(lane)) {
		const int i = lane - kAutoDirt, k = i % DI_COUNT;
		const auto& d = dirtDef(k);
		return (s.dirtValue(i / DI_COUNT, k) - d.min) / (d.max - d.min);
	}
	if (lane >= kAutoSpace)
		return clampF(s.engine.space[clampInt(lane - kAutoSpace, 0, kSpaceDetails - 1)], 0.f, 1.f);
	int i = lane - kAutoExt;
	if (i < XV_INS)  // the sends, the dose: 0..1
		return clampF(s.extNow(i), 0.f, 1.f);
	if (i < XV_BUS) {
		int t = (i - XV_INS) / core::kInsertMain, n = (i - XV_INS) % core::kInsertMain, k;
		const core::InsertState& st = s.engine.trackIns[t].s;
		float lo, hi;
		bool step;
		return autoInsRange(st, n, k, lo, hi, step) ? clampF((st.p[st.fx][k] - lo) / (hi - lo), 0.f, 1.f) : 0.f;
	}
	if (i >= XV_DOSEB && i < kModExt)  // (lot 0812F, insertb) SLOT B: its dose, a continuous setting (0..1)
		return clampF(s.extNow(i), 0.f, 1.f);
	int fx, k;
	if (i >= XV_DOSEB || !core::insertModAt(i - XV_BUS, fx, k) || fx != s.engine.ins.s.fx)
		return 0.f;
	float lo, hi;
	bool step;
	core::insertModRange(s.engine.ins.s, fx, k, lo, hi, step);  // (lot2012 restes)
	return hi > lo ? clampF((s.engine.ins.s.p[fx][k] - lo) / (hi - lo), 0.f, 1.f) : 0.f;
}
/// Audio thread (the lane plays): the setting, as its encoder writes it (no Undo).
inline void autoLaneWrite(Surface& s, int lane, float x) {
	x = clampF(std::isfinite(x) ? x : 0.f, 0.f, 1.f);
	if (lane >= kAutoDirt && autoLaneIs(lane)) {
		const int i = lane - kAutoDirt, k = i % DI_COUNT;
		const auto& d = dirtDef(k);
		s.engine.trackIns[i / DI_COUNT].s.dirt[k] = dirtClamp(k, d.min + (d.max - d.min) * x);
		return;
	}
	if (lane >= kAutoSpace) {
		s.engine.space[clampInt(lane - kAutoSpace, 0, kSpaceDetails - 1)] = x;
		return;
	}
	int i = lane - kAutoExt;
	if (i < XV_SENDB + kTracks && i >= XV_SENDA) {
		int t = i < XV_SENDB ? i - XV_SENDA : i - XV_SENDB;
		s.engine.dyn.t[t][i < XV_SENDB ? DS_SENDA : DS_SENDB] = x;
		return;
	}
	if (i >= XV_DOSE && i < XV_INS) {
		s.engine.trackIns[i - XV_DOSE].s.mix = x;
		return;
	}
	if (i >= XV_DOSEB && i < XV_INSB) {  // (lot 0812F, insertb) SLOT B
		if (s.engine.trackIns[i - XV_DOSEB].s.fx2 != core::IFX_NONE)
			s.engine.trackIns[i - XV_DOSEB].s.mix2 = x;
		return;
	}
	if (i >= XV_INSB && i < kModExt) {
		int t = (i - XV_INSB) / core::kInsertMain, m = s.insSlotMain(t, 1, (i - XV_INSB) % core::kInsertMain);
		core::InsertState& b = s.engine.trackIns[t].s;
		if (m >= 0)
			b.p[b.fx2][m] = core::InsertState::clampSetting(x, 0);
		return;
	}
	core::InsertState* st = nullptr;
	int k = -1;
	float lo = 0.f, hi = 1.f;
	bool step = false;
	if (i >= XV_INS && i < XV_BUS) {
		int t = (i - XV_INS) / core::kInsertMain, n = (i - XV_INS) % core::kInsertMain;
		st = &s.engine.trackIns[t].s;
		if (!autoInsRange(*st, n, k, lo, hi, step))
			return;
	}
	else if (i >= XV_BUS && i < XV_DOSEB) {
		int fx;
		if (!core::insertModAt(i - XV_BUS, fx, k) || fx != s.engine.ins.s.fx)
			return;
		st = &s.engine.ins.s;
		core::insertModRange(*st, fx, k, lo, hi, step);  // (lot2012 restes)
	}
	if (!st || k < 0)
		return;
	float v = lo + (hi - lo) * x;
	st->p[st->fx][k] = core::InsertState::clampSetting(step ? std::round(v) : v, core::insertSpec(st->fx).p[k].steps);
}
/// Its default as 0..1 (< 0: none): the sends at 0, the rest none.
inline float autoLaneDefault(int lane) {
	if (lane >= kAutoDirt && autoLaneIs(lane)) {
		const auto& d = dirtDef((lane - kAutoDirt) % DI_COUNT);
		return (d.def - d.min) / (d.max - d.min);
	}
	int i = lane - kAutoExt;
	return lane < kAutoSpace && i >= XV_SENDA && i < XV_SENDB + kTracks ? 0.f : -1.f;
}

}  // namespace device

// --- the assignable jacks: what a MOD jack can aim at ---------------------------------------
/// Every setting of the tabs, element by element: first "the track chosen"
/// ("*:CUTOFF", follows the selected track) with the machine's own settings
/// (MASTER, MORPH, ENERGY, the bus, the side chain), then track 1 ("1:CUTOFF")
/// ... track 8. Page 1 lists the voice's controls by their places (TUNE,
/// DECAY, CTRL 1, CTRL 2: the names the voice gives them change, the key does
/// not), then LEVEL, PAN, VOICE; LENGTH and PAS (the sequencer) and RATE
/// (a clock that lands on Core's bar) are no targets; KIT's voices are each
/// track's VOICE. The key is the element and the param's key ("*_cutoff",
/// "3_decay", "glue"); the ref the Rack param (kModChosen + the sound index for
/// "the track chosen"). The same description gives the cells of the editor of
/// the panel (editorBuild). `el` 0 = the track chosen and the machine, 1..8 =
/// the tracks; false = nothing there.
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	using device::kTrack;
	using device::kRackParams;
	using device::rackRange;
	static const int kPageOne[push::kEncoders] = {TP_TUNE, TP_DECAY, TP_C1, TP_C2, TP_LEVEL, TP_PAN, TP_VOICE, -1};
	static const char* const kPageOneName[push::kEncoders] = {"Tune", "Decay", "Ctrl 1", "Ctrl 2", "Level", "Pan", "Voice", ""};
	if (enc < 0 || enc >= push::kEncoders)
		return false;
	int code;
	const char* name;
	if (page == 1) {
		if (kPageOne[enc] < 0)
			return false;
		code = kTrack + kPageOne[enc];
		name = kPageOneName[enc];
	}
	else {
		int i = device::pageIndex(page);
		if (i < 0 || i >= device::kPageCount || device::kPages[i].control[enc].param < 0)
			return false;
		code = device::kPages[i].control[enc].param;
		name = device::kPages[i].control[enc].name;
	}
	char key[24], pre[4];
	if (code >= kTrack && code < kTrack + kSoundParams) {
		int k = code - kTrack;
		const ParamDef& d = soundParamDef(k);
		if (el == 0)
			std::snprintf(pre, sizeof(pre), "*");
		else
			std::snprintf(pre, sizeof(pre), "%d", el);
		std::snprintf(key, sizeof(key), "%s_%s", pre, d.key);
		m.set(key, pre, name, el == 0 ? code : soundParam(el - 1, k), d.min, d.max, d.stepped);
		return true;
	}
	// The machine's own, once (with the track chosen); a track's VOICE
	// on KIT is that track's (listed on SOURCE); RATE and the sequencer no.
	if (el != 0 || code >= kRackParams || code == P_RATE || soundTrack(code) >= 0)
		return false;
	float lo, hi;
	rackRange(code, lo, hi);
	const char* k = code == P_MASTER ? "master" : code == P_MORPH ? "morph" : code == P_ENERGY ? "energy" : machineDef(code).d.key;
	bool stepped = code == P_MORPH || (code >= kMachineFirst && machineDef(code).d.stepped);
	m.set(k, "", name, code, lo, hi, stepped);
	return true;
}
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1 + kTracks, describeControl, true);
		t.setNaturals(kCvNaturals, CVN_COUNT, true);  // KICK ENV, TRIG, ACCENT, TRK ENV
		// (ultime) After every target of before (saved by key: none moves): the
		// sends of the track chosen, then each track's sends, its insert's dose
		// and its five main settings (the effect's own, encoders 4-8).
		core::ModTarget m;
		m.set("*_senda", "*", "Reverb", kExtChosen, 0.f, 1.f, false);  // (dekel vue) names: once Send A / B
		t.add(m, core::TAB_FX, DP_TSEND);
		m.set("*_sendb", "*", "Echo", kExtChosen + 1, 0.f, 1.f, false);
		t.add(m, core::TAB_FX, DP_TSEND);
		for (int tr = 0; tr < kTracks; tr++) {
			char key[16], pre[4], name[12];
			std::snprintf(pre, sizeof(pre), "%d", tr + 1);
			std::snprintf(key, sizeof(key), "%d_senda", tr + 1);
			m.set(key, pre, "Reverb", kExtRef + XV_SENDA + tr, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_TSEND);
			std::snprintf(key, sizeof(key), "%d_sendb", tr + 1);
			m.set(key, pre, "Echo", kExtRef + XV_SENDB + tr, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_TSEND);
			std::snprintf(key, sizeof(key), "%d_insdose", tr + 1);
			m.set(key, pre, "Dose", kLiveDose + tr, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_TINSERT);
			for (int n = 0; n < core::kInsertMain; n++) {
				std::snprintf(key, sizeof(key), "%d_ins%d", tr + 1, n + 4);
				std::snprintf(name, sizeof(name), "Ins %d", n + 4);
				m.set(key, pre, name, kExtRef + XV_INS + tr * core::kInsertMain + n, 0.f, 1.f, false);
				t.add(m, core::TAB_FX, DP_TINSERT);
			}
		}
		// (2026-11-13, ultime v2_a) then the main settings of the master bus's
		// insert (MACHINE 4/6 MST INSERT), every effect: "BINS_FILTER_1".
		core::insertModAdd(t, "B", "", kExtRef + XV_BUS, core::TAB_MACHINE, DP_INSERT);
		// (lot 0812F, insertb) then each track's SLOT B: its dose, its five main
		// settings ("3_insbdose", "3_insb4"), after all of before.
		for (int tr = 0; tr < kTracks; tr++) {
			char key[16], pre[4], name[12];
			std::snprintf(pre, sizeof(pre), "%d", tr + 1);
			std::snprintf(key, sizeof(key), "%d_insbdose", tr + 1);
			m.set(key, pre, "Dose B", kExtRef + XV_DOSEB + tr, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_TINSERT);
			for (int n = 0; n < core::kInsertMain; n++) {
				std::snprintf(key, sizeof(key), "%d_insb%d", tr + 1, n + 4);
				std::snprintf(name, sizeof(name), "InsB %d", n + 4);
				m.set(key, pre, name, kExtRef + XV_INSB + tr * core::kInsertMain + n, 0.f, 1.f, false);
				t.add(m, core::TAB_FX, DP_TINSERT);
			}
		}
		return &t;
	}();
	return *table;
}
/// (r2, D-N1) The name of an automation lane of device::autoLane(): the MOD
/// table's ("3:Reverb", "3:Ins 5", "B:FILTER Cutoff"), "ECHO+RVB <detail>".  (fx2) "OWN <detail>" (FX OWN ECHO / VERB).
inline void autoLaneName(int lane, char* out, size_t size) {
	if (lane >= device::kAutoDirt && device::autoLaneIs(lane)) {
		const int i = lane - device::kAutoDirt;
		std::snprintf(out, size, "%d:%s", 1 + i / DI_COUNT, dirtDef(i % DI_COUNT).name);
		return;
	}
	if (lane >= device::kAutoSpace) {
		std::snprintf(out, size, "OWN %s", kSpaceNames[clampInt(lane - device::kAutoSpace, 0, kSpaceDetails - 1)]);
		return;
	}
	const core::ModTable& t = modTable();
	int ref = kExtRef + (lane - device::kAutoExt);
	for (int i = 0; i < t.count; i++)
		if (t.t[i].ref == ref) {
			if (t.t[i].prefix[0])
				std::snprintf(out, size, "%s:%s", t.t[i].prefix, t.t[i].name);
			else
				std::snprintf(out, size, "%s", t.t[i].name);
			return;
		}
	int i = lane - device::kAutoExt;
	if (i >= XV_DOSE && i < XV_INS)
		std::snprintf(out, size, "%d:Dose", i - XV_DOSE + 1);
	else
		std::snprintf(out, size, "%s", "SETTING");
}
inline const core::ModTable& liveTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t = modTable();
		for (int tr = 0; tr < kTracks; tr++) {
			core::ModTarget m;
			char key[16], pre[4];
			std::snprintf(key, sizeof(key), "%d_insdose", tr + 1);
			std::snprintf(pre, sizeof(pre), "%d", tr + 1);
			m.set(key, pre, "Dose", kLiveDose + tr, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_TINSERT);  // FX 2/3 TRK INSERT
		}
		return &t;
	}();
	return *table;
}

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") ---------------
/// The keys of the sequencer settings of a track in the editor.
constexpr const char* kEditExtraKeys[EX_COUNT] = {"length", "euclid", "rotate", "emode", "accp", "accrot", "eprob", "evel", "fillp", "e2pul", "e2rot", "e2mode"};
constexpr const char* kEditExtraNames[EX_COUNT] = {"Length", "Euclid", "Rotate", "E.Mode", "Acc.Pul", "Acc.Rot", "Prob", "Vel", "Fill+", "E2.Pul", "E2.Rot", "E2.Mode"};
/// The top of a sequencer setting of a track in the editor (its bottom: 0, LENGTH 1).
constexpr float editExtraMax(int x) {
	return x == EX_E2MODE ? kEuclid2Modes - 1.f : x == EX_LENGTH || x == EX_ACCP || x == EX_FILLP || x == EX_E2PUL ? static_cast<float>(kSteps) : x == EX_EMODE ? kEnergyModes - 1.f : x == EX_EPROB ? 100.f : x == EX_EVEL ? 127.f : static_cast<float>(kSteps - 1);
}
constexpr float editExtraDefault(int x) { return x == EX_LENGTH ? 16.f : x == EX_EMODE ? static_cast<float>(EM_BOTH) : x == EX_EPROB ? 100.f : 0.f; }
constexpr float kGenDefaults[GC_COUNT] = {0.f, 0.5f, 0.f, 0.3f, 0.3f, 0.3f, 0.3f, 0.f, 0.f};
/// The cells of the editor: the eight tabs of each of the eight tracks (the
/// elements "1".."8"), from the same description as the jacks
/// (describeControl), the names as the Push writes them: on SOURCE the voice's
/// own controls by their library names (`voices`: the voice of each track;
/// nothing where the voice has none, as on the Push), on KIT the tracks' names
/// (`names`); LENGTH, Euclid and Rotate of each track (no params: kEditExtra),
/// RATE and the eight VOICE of KIT (params, no targets of the jacks); the
/// insert and the two pages of the jacks drawn by Core's pieces; the views:
/// the filter and its envelope (FILTRE), the amp envelope (AMPLI: attack,
/// hold, decay), the LFO (MOD). Allocates nothing.
inline void editorBuild(core::EditorTable& t, const int* voices = nullptr, const char (*names)[9] = nullptr, int dynSection = SEC_DUCK) {
	using device::kTrack;
	t.build(kTabs, kTracks, [&](int page, int enc, int tr, core::EditCell& c) {
		int voice = voices ? voices[tr] : 0;
		char key[24], pre[4];
		std::snprintf(pre, sizeof(pre), "%d", tr + 1);
		// (2026-11-05) FX 4/4 DYN: SEND A, SEND B, the section, its five settings
		// (the section the Push shows: the panel's names follow it).
		if (page == DP_TDYN) {
			if (enc == 2) {
				c.t.set("dyn_section", "", "Dyn", kEditDynSec, 0.f, kDynSections - 1.f, true);
				c.def = 0.f;
				return true;
			}
			int code = enc == 0 ? DS_SENDA : enc == 1 ? DS_SENDB : dynSlotOf(dynSection, enc - 3);
			if (code == kDynDepth) {
				std::snprintf(key, sizeof(key), "%s_duck", pre);
				c.t.set(key, pre, "Duck", soundParam(tr, soundFx(TF_DUCK)), 0.f, 1.f, false);
				c.def = 0.f;
			}
			else if (code == kDynGlueKnob) {
				c.t.set("glue", "", "Glue", M_GLUE, 0.f, 1.f, false);
				c.def = 0.f;
			}
			else if (code >= kGlueCode) {
				int k = code - kGlueCode;
				std::snprintf(key, sizeof(key), "glue_%s", kGlueKeys[k]);
				c.t.set(key, "", kGlueNames[k], kEditDynGlue + k, 0.f, 1.f, DynState::glueStepped(k));
				c.def = DynState::glueDef(k);
			}
			else if (code >= 0) {
				std::snprintf(key, sizeof(key), "%s_%s", pre, kDynKeys[code]);
				c.t.set(key, pre, kDynNames[code], kEditDyn + tr * DS_COUNT + code, 0.f, 1.f, false);
				c.def = DynState::def(code);
			}
			else
				return false;
			return true;
		}
		// (ultime) FX 5/5 SEND/DUCK: the sends, the side chain's track, Depth, the duck.
		if (page == DP_TSEND) {
			if (enc == 2) {
				c.t.set("sctrack", "", "DuckSrc", M_SC_TRACK, 0.f, 7.f, true);
				c.def = 0.f;
				return true;
			}
			if (enc == 3) {
				std::snprintf(key, sizeof(key), "%s_duck", pre);
				c.t.set(key, pre, "Duck", soundParam(tr, soundFx(TF_DUCK)), 0.f, 1.f, false);
				c.def = 0.f;
				return true;
			}
			int code = enc == 0 ? DS_SENDA : enc == 1 ? DS_SENDB : DS_DATK + (enc - 4);
			std::snprintf(key, sizeof(key), "%s_%s", pre, kDynKeys[code]);
			c.t.set(key, pre, kDynNames[code], kEditDyn + tr * DS_COUNT + code, 0.f, 1.f, false);
			c.def = DynState::def(code);
			return true;
		}
		// (v3 couches) KIT 2/3, 3/3: the layers of the track.
		if (page == DP_LAYS || page == DP_LAYM) {
			core::DevicePage lp;
			device::layersPage(page, lp);
			int code = lp.control[enc].param;
			if (code == device::X_KLEN || code == device::X_KCLICK) {  // (lot1512 son, 3)
				const bool len = code == device::X_KLEN;
				std::snprintf(key, sizeof(key), "%s_%s", pre, len ? "klen" : "kclick");
				c.t.set(key, pre, len ? "Len" : "Click", (len ? kEditKLen : kEditKClick) + tr, 0.f, 1.f, false);
				c.def = len ? infoOf(voiceInstrument(voice)).init[1] : 0.f;
				return true;
			}
			if (code == device::X_KBASS) {  // (lot1512 son, 4) the machine's
				c.t.set("machine_kbass", "", "K.Bass", kEditKBass, 0.f, 1.f, true);
				c.def = 0.f;
				return true;
			}
			if (code < device::X_LAY || code >= device::X_LAY_END)
				return false;
			int k = code - device::X_LAY;
			float lo, hi;
			layerRange(k, lo, hi);
			if (k == LY_SPICK)
				hi = static_cast<float>(FactoryLayers::kMax);  // the bank may come after the table
			std::snprintf(key, sizeof(key), "%s_%s", pre, kLayerKeys[k]);
			c.t.set(key, pre, kLayerNames[k], kEditLayer + tr * LY_COUNT + k, lo, hi, layerStepped(k));
			c.def = core::InsertState::layerDefault(k);
			return true;
		}
		// MACHINE 3/3 SCALE: the switch of each track, under its name (any track shows it).
		if (page == DP_SCALE) {
			char name[12];
			std::snprintf(name, sizeof(name), "%s", names && names[enc][0] ? names[enc] : "Scale");
			std::snprintf(key, sizeof(key), "%d_scale", enc + 1);
			c.t.set(key, "", name, kEditScale + enc, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
		// SOURCE: the voice's controls, at the places the Push gives them.
		if ((page == 1 && enc < kVoiceEncoders) || (page == 2 && enc < 6)) {
			int n = page == 1 ? enc : kVoiceEncoders + enc;
			int k = Surface::voiceControl(voice, n);
			if (k < 0)
				return false;
			const ParamDef& d = soundParamDef(k);
			std::snprintf(key, sizeof(key), "%s_%s", pre, d.key);
			c.t.set(key, pre, Surface::voiceControlName(voice, n), soundParam(tr, k), d.min, d.max, d.stepped);
			c.def = infoOf(voiceInstrument(voice)).init[libControl(k)];
			return true;
		}
		// SOURCE 1/2, encoder 8: FAMILY (2026-11-03; LENGTH before, on PAS still).
		if (page == 1 && enc == 7) {
			std::snprintf(key, sizeof(key), "%s_family", pre);
			c.t.set(key, pre, "Family", kEditFamily + tr, 0.f, static_cast<float>(kFamilyPlaces - 1), true);
			c.def = 0.f;
			return true;
		}
		// PAS: the track's sequencer.
		int x = -1;
		if (page > 1) {
			int i = device::pageIndex(page);
			int code = i >= 0 && i < device::kPageCount ? device::kPages[i].control[enc].param : -1;
			x = device::trackExtraOf(code);
			// PAS 1/3, encoder 8: AUTO STORE of the scenes, the machine's (any track shows it).
			if (code == device::X_AUTOSTORE) {
				c.t.set("scene_autostore", "", "AutoStor", kEditAutoStore, 0.f, 1.f, true);
				c.def = 1.f;
				return true;
			}
			// (final) PAS 1/4, 5-6: the chain of the scene that plays (PAS 6/6 CHAIN
			// before); 7: FILL latched (the panel's CLIP TOOLS have it too).
			if (code == device::X_CHAINNEXT || code == device::X_CHAINTIMES) {
				bool next = code == device::X_CHAINNEXT;
				c.t.set(next ? "scene_chainnext" : "scene_chaintimes", "", next ? "Next" : "Times", next ? kEditChainNext : kEditChainTimes,
				        next ? 0.f : 1.f, next ? static_cast<float>(kPatterns) : static_cast<float>(core::kChainPassesMax), true);
				c.def = next ? 0.f : 1.f;
				return true;
			}
			// (2026-11-05, son) the detail of the bus's echo and reverb (any track
			// shows them); (fx2) on FX OWN ECHO / OWN VERB (MACHINE 3/6 before).
			if (code >= device::X_SPACE && code < device::X_SPACE_END) {
				int d = code - device::X_SPACE;
				std::snprintf(key, sizeof(key), "space_%s", kSpaceKeys[d]);
				c.t.set(key, "", kSpaceNames[d], kEditSpace + d, 0.f, 1.f, false);
				c.def = kSpaceRest[d];
				return true;
			}
			if (code == device::X_FILLLATCH) {
				c.t.set("pas_filllatch", "", "FILL", kEditFillLatch, 0.f, 1.f, true);
				c.def = 0.f;
				return true;
			}
			if (code == device::X_VTONE) {  // (lot 25)
				std::snprintf(key, sizeof(key), "%s_vtone", pre);
				c.t.set(key, pre, "Vel>Tone", kEditVTone + tr, 0.f, 1.f, false);
				c.def = foret::Engine::velToneFlat(voiceInstrument(voice)) ? 0.f : kVelToneNew;
				return true;
			}
			if (code == device::X_MTAIL) {  // (corr2 rythme, R2) MUTE TAIL, the machine's
				c.t.set("machine_mtail", "", "M.Tail", kEditMuteTail, 0.f, 1.f, true);
				c.def = 1.f;
				return true;
			}
			if (code == device::X_TSPEED) {  // (reanalyse 4, manques) the track's SPEED
				std::snprintf(key, sizeof(key), "%s_speed", pre);
				c.t.set(key, pre, "Speed", kEditSpeed + tr, 0.f, kTrackSpeeds - 1.f, true);
				c.def = static_cast<float>(kSpeedNormal);
				return true;
			}
			if (code == device::X_DTYPE) {  // (2026-11-23, v1 drives) the track's drive TYPE
				std::snprintf(key, sizeof(key), "%s_dtype", pre);
				c.t.set(key, pre, "Type", kEditDType + tr, 0.f, core::drive::kTypes - 1.f, true);
				c.def = 0.f;
				return true;
			}
			if (code >= device::X_LAY && code < device::X_LAY_END) {  // (lot 7) AMPLI 2/2: the layers' decays, the cells of KIT
				const int k = code - device::X_LAY;
				float lo, hi;
				layerRange(k, lo, hi);
				std::snprintf(key, sizeof(key), "%s_%s", pre, kLayerKeys[k]);
				c.t.set(key, pre, kLayerNames[k], kEditLayer + tr * LY_COUNT + k, lo, hi, layerStepped(k));
				c.def = core::InsertState::layerDefault(k);
				return true;
			}
			// The page GEN: the machine's (any track shows it).
			if (code >= device::X_GEN && code < device::X_GEN_END) {
				int g = code - device::X_GEN;
				bool stepped = g == GC_STYLE || g == GC_KEEP || g == GC_TARGET;
				c.t.set(kGenKeys[g], "", kGenNames[g], kEditGen + g, 0.f, g == GC_STYLE ? kGenStyles - 1.f : g == GC_KEEP ? 255.f : g == GC_TARGET ? kGenTargets - 1.f : 1.f, stepped);
				c.def = kGenDefaults[g];
				if (g == GC_KEEP)
					c.turned = true;  // a mask of eight tracks: turned (the KEEP menu ticks them one by one)
				return true;
			}
			// RATE (MACHINE 1/2) and the voices of KIT: params, but no targets.
			if (code == P_RATE || (code >= 0 && code < kTrack && soundIndex(code) == TP_VOICE)) {
				float lo, hi;
				device::rackRange(code, lo, hi);
				int vt = soundTrack(code);
				char name[12];
				if (vt >= 0 && names && names[vt][0])
					std::snprintf(name, sizeof(name), "%s", names[vt]);
				else
					std::snprintf(name, sizeof(name), "%s", device::kPages[i].control[enc].name);
				if (vt >= 0)
					std::snprintf(key, sizeof(key), "%d_voice", vt + 1);
				c.t.set(vt >= 0 ? key : "rate", "", name, code, lo, hi, true);
				c.def = code == P_RATE ? static_cast<float>(core::RATE_NORMAL) : paramDefault(code);
				return true;
			}
		}
		// PAS 4/4 STEP: the step's menu of the panel.
		if (page == DP_STEPT && x < 0)
			return false;
		if (x >= 0) {
			std::snprintf(key, sizeof(key), "%s_%s", pre, kEditExtraKeys[x]);
			c.t.set(key, pre, kEditExtraNames[x], editExtraRef(tr, x), x == EX_LENGTH ? 1.f : 0.f, editExtraMax(x), true);
			c.def = editExtraDefault(x);
			c.kind = core::EK_KNOB;
			if (x > EX_EMODE && x != EX_E2MODE)
				c.turned = true;  // the page EUCLIDE, up to 128 positions: turned, not listed (the ENERGY mode: a list of five)
			return true;
		}
		// Every other setting: the track's, then the machine's (any track shows it).
		if (describeControl(page, enc, tr + 1, c.t) || describeControl(page, enc, 0, c.t)) {
			// SOURCE's VOICE (2026-11-03): named after what the track's sound is (CH, KICK, WOOD...).
			if (voices && soundTrack(c.t.ref) == tr && soundIndex(c.t.ref) == TP_VOICE)
				std::snprintf(c.t.name, sizeof(c.t.name), "%s", kSoundFamilyName[soundFamilyOf(names ? names[tr] : "", voices[tr])]);
			c.def = paramDefault(c.t.ref);
			if (c.t.ref == P_MASTER)
				c.def = 0.8f;
			else if (c.t.ref == P_ENERGY)
				c.def = 0.5f;
			else if (c.t.ref == P_MORPH)
				c.def = 0.f;
			return true;
		}
		return false;
	});
	for (int tr = 0; tr < kTracks; tr++) {
		char n[4];
		std::snprintf(n, sizeof(n), "%d", tr + 1);
		t.setElement(tr, n);
	}
	t.setPage(DP_DIRT, core::EP_CELLS, "AMP:FOLD");
	for (int tr = 0; tr < kTracks; tr++)
		for (int k = 0; k < DI_COUNT && t.count < core::kEditCellsMax; k++) {
			const core::shape::Def& d = dirtDef(k);
			core::EditCell c;
			char key[24], pre[4];
			std::snprintf(pre, sizeof(pre), "%d", tr + 1);
			std::snprintf(key, sizeof(key), "%s_%s", pre, kDirtKeys[k]);
			c.t.set(key, pre, d.name, kEditDirt + tr * DI_COUNT + k, d.min, d.max, d.steps != nullptr);
			c.t.page = c.page = static_cast<int16_t>(DP_DIRT);
			c.t.tab = core::TAB_AMPLI;
			for (int e = 0; e < push::kEncoders; ++e)
				if (kDirtAt[e] == k)
					c.enc = static_cast<int8_t>(e);
			c.element = static_cast<int8_t>(tr);
			c.def = d.def;
			c.help = d.hint;
			if (d.steps)
				c.kind = c.positions() <= 3 ? core::EK_SWITCH : core::EK_LIST;
			t.c[t.count++] = c;
		}
	// (2026-11-04) The FX tab from the track to the master: its sends, its insert, the master's.
	t.setPage(kTabs.page(core::TAB_FX, 0), core::EP_CELLS, "FX 1/7 TRACK");  // (fx2) FX has seven
	// The track's insert (2026-11-02): the same pieces, on the insert of the track shown.
	t.setPage(DP_TINSERT, core::EP_INSERT, "FX:TRK INSERT");
	t.setPage(DP_TINSERT2, core::EP_INSERT2, "FX:TRK INSERT 2");
	t.setPage(DP_TDYN, core::EP_CELLS, "FX:DYN");  // (2026-11-05) the sends to Core, the dynamics
	t.setPage(DP_TSEND, core::EP_CELLS, "FX:REVERB/ECHO/DUCK");  // (ultime) the same, the common page (dekel vue: once SEND/DUCK)
	t.setPage(DP_INSERT, core::EP_INSERT, "MACHINE:MST INSERT");  // (2026-11-05) the bus: MACHINE 3/5
	t.setPage(DP_INSERT2, core::EP_INSERT2, "MACHINE:MST INSERT 2");
	t.setPage(DP_CVIN, core::EP_CVIN, "MOD:CV IN");
	t.setPage(DP_CVOUT, core::EP_CVOUT, "MOD:CV OUT");
	t.setPage(DP_AMPENV, core::EP_CELLS, "AMP:FILTER+PITCH ENV");  // (lot 7)
	t.setPage(DP_EUCLID, core::EP_CELLS, "SEQ:EUCLID");
	t.setPage(DP_GEN, core::EP_CELLS, "SEQ:GEN");
	t.setPage(DP_STEPT, core::EP_CELLS, "SEQ:STEP");
	t.setPage(DP_SCALE, core::EP_CELLS, "MACHINE:SCALE");
	t.setPage(DP_LAYS, core::EP_CELLS, "KIT:LAYER S");  // (v3 couches)
	t.setPage(DP_LAYM, core::EP_CELLS, "KIT:LAYER M");
	t.setPage(DP_OWNECHO, core::EP_CELLS, "FX:OWN ECHO");  // (fx2) FORET's own echo, in FX (MACHINE 2/6, 3/6 before)
	t.setPage(DP_OWNVERB, core::EP_CELLS, "FX:OWN VERB");
	const int pFiltre = device::flatPage(1), pAmpli = device::flatPage(2), pLfo = device::flatPage(7);  // (fx2) MOD 1/4: index 6, (lot 7) 7 (4 before the own echo and reverb came to FX)
	for (int tr = 0; tr < kTracks; tr++) {
		auto id = [tr](int k) { return fxParam(tr, k); };
		t.addView(core::EV_FILTER, pFiltre, tr, "FILTER", id(TF_CUTOFF), id(TF_RESO), -1, id(TF_FTYPE));
		t.addView(core::EV_ADSR, pFiltre, tr, "FILTER ENV", id(TF_FATK), -1, -1, id(TF_FDEC));
		t.addView(core::EV_ADSR, DP_AMPENV, tr, "FILTER ENV", id(TF_FATK), -1, -1, id(TF_FDEC));  // (lot 7)
		t.addView(core::EV_ADSR, pAmpli, tr, "AMP ENV", id(TF_ATK), id(TF_HOLD), -1, id(TF_DEC));
		t.addView(core::EV_LFO, pLfo, tr, "LFO", id(TF_LSPEED), id(TF_LWAVE), id(TF_LDEPTH));
	}
	t.linkMods(modTable());
}

/// A value of the editor in the words of the Push (UI thread: from the cell
/// and the value only). Percent, bipolar (+-5.0), the positions of a switch
/// ("LP 12", "1/16"), the voice's short name, the pan (L / C / R), a number.
inline void editorValueText(const core::EditCell& c, float v, char* out, size_t size) {
	int ref = c.t.ref;
	int k = soundIndex(ref);
	if (k == TP_VOICE) {
		std::snprintf(out, size, "%s", voiceShort(clampInt(static_cast<int>(std::lround(v)), 0, kAllVoices - 1)));  // (2026-11-04) up to SAMPLE; (ultime) the Basimilus
		return;
	}
	// Same laws as Engine::control. Frequencies are nominal (before modulation).
	if (k >= TP_COUNT) {
		const float u = 2.f * v - 1.f;
		switch (k - TP_COUNT) {
			case TF_PENV: std::snprintf(out, size, "%+.1f st", 36.f * u); return;
			case TF_PTIME: std::snprintf(out, size, "%.0f ms", 5.f * std::exp2(8.f * v)); return;
			case TF_CUTOFF: std::snprintf(out, size, "%.0f Hz", 20.f * std::exp2(10.f * v)); return;
			case TF_FENV: std::snprintf(out, size, "%+.1f oct", 8.f * u); return;
			case TF_FATK: std::snprintf(out, size, "%.0f ms", 1000.f * v * v); return;
			case TF_FDEC: std::snprintf(out, size, "%.0f ms", 10.f * std::exp2(9.f * v)); return;
			case TF_ATK: std::snprintf(out, size, "%.0f ms", 500.f * v * v); return;
			case TF_DEC: std::snprintf(out, size, "%.0f ms", 20.f * std::exp2(8.f * v)); return;
			case TF_LOW: case TF_HIGH: std::snprintf(out, size, "%+.1f dB", 15.f * u); return;
			case TF_LSPEED: std::snprintf(out, size, "%.2f Hz", 0.05f * std::exp2(9.f * v)); return;
			case TF_RLEN: std::snprintf(out, size, "%.1f steps", 1.f + 15.f * v); return;
			default: break;
		}
	}
	if (k == TP_PAN) {
		panValue(out, size, v, false);
		return;
	}
	if (ref >= kEditScale && ref < kEditScale + kTracks) {
		std::snprintf(out, size, "%s", v >= 0.5f ? "ON" : "OFF");
		return;
	}
	if (ref >= kEditSpeed && ref < kEditSpeed + kTracks) {  // (reanalyse 4, manques) SPEED
		std::snprintf(out, size, "x%s", kTrackSpeedNames[clampInt(static_cast<int>(std::lround(v)), 0, kTrackSpeeds - 1)]);
		return;
	}
	if (ref >= kEditDType && ref < kEditDType + kTracks) {  // (2026-11-23, v1 drives) the drive TYPE
		std::snprintf(out, size, "%s", core::drive::kTypeNames[core::drive::clampType(static_cast<int>(std::lround(v)))]);
		return;
	}
	if (ref >= kEditDirt && ref < kEditDirt + kTracks * DI_COUNT) {  // (29/12) the drive's place, the fold
		dirtText((ref - kEditDirt) % DI_COUNT, v, out, size);
		return;
	}
	if (ref >= kEditLayer && ref < kEditLayer + kTracks * LY_COUNT) {  // (v3 couches) a layer
		const int slot = (ref - kEditLayer) % LY_COUNT;
		if (slot == LY_SDECAY && v >= 0.995f) std::snprintf(out, size, "FULL");
		else if (slot == LY_SDECAY) std::snprintf(out, size, "%.0f ms", 20.f * std::exp2(8.f * v));
		else layerText(slot, v, out, size);
		return;
	}
	if (ref == kEditKBass) {  // (lot1512 son, 4) K.BASS, as the Push writes it
		std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off");
		return;
	}
	if (ref == kEditFillLatch) {  // (final) PAS 1/4: FILL, as the Push writes it

		std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off");
		return;
	}
	if (ref == kEditAutoStore) {  // PAS: AUTO STORE, as the Push writes it
		std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off");
		return;
	}
	if (ref == kEditChainNext) {  // (2026-11-04) PAS:CHAIN, as the Push writes it
		int n = static_cast<int>(std::lround(v));
		if (n <= 0)
			std::snprintf(out, size, "--");
		else
			std::snprintf(out, size, "%s", session::sceneTag(n - 1));  // (patterns32) "B3"
		return;
	}
	if (ref == kEditChainTimes) {
		std::snprintf(out, size, "x%d", static_cast<int>(std::lround(v)));
		return;
	}
	// (2026-11-05) FX 4/4 DYN, as the Push writes it.
	if (ref == kEditDynSec) {
		std::snprintf(out, size, "%s", kDynSectionShort[clampInt(static_cast<int>(std::lround(v)), 0, kDynSections - 1)]);
		return;
	}
	if (ref >= kEditDyn && ref < kEditDynGlue) {
		dynText((ref - kEditDyn) % DS_COUNT, v, out, size);
		return;
	}
	if (ref >= kEditDynGlue && ref < kEditDynGlue + GS_COUNT) {
		glueText(ref - kEditDynGlue, v, out, size);
		return;
	}
	if (ref >= kEditSpace && ref < kEditSpace + kSpaceDetails) {  // (2026-11-05, son) ECHO+RVB in Hz / ms
		Surface::spaceText(ref - kEditSpace, v, out, size);
		return;
	}
	if (ref >= kEditFamily && ref < kEditFamily + kTracks) {  // FAMILY: its word (EMPTY, KICK, CH...)
		std::snprintf(out, size, "%s", familyName(familyAt(static_cast<int>(std::lround(v)))));
		return;
	}
	if (ref >= kEditGen && ref < kEditScale) {
		int g = ref - kEditGen, n = static_cast<int>(std::lround(v));
		if (g == GC_STYLE)
			std::snprintf(out, size, "%s", kGenStyleNames[clampInt(n, 0, kGenStyles - 1)]);
		else if (g == GC_KEEP)
			Surface::keepText(static_cast<uint8_t>(clampInt(n, 0, 255)), out, size);
		else if (g == GC_TARGET)
			std::snprintf(out, size, "%s", kGenTargetNames[clampInt(n, 0, kGenTargets - 1)]);
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		return;
	}
	if (ref >= kEditLane && ref < kEditLane + kTracks * LC_COUNT) {  // GEN of one track: its density is a trim of the general one
		const int k = (ref - kEditLane) % LC_COUNT, n = static_cast<int>(std::lround(v));
		if (k == LC_KEEP)
			std::snprintf(out, size, "%s", n ? "ON" : "OFF");
		else if (k == LC_TARGET)
			std::snprintf(out, size, "%s", n <= 0 ? "FOLLOW" : kGenTargetNames[clampInt(n - 1, 0, kGenTargets - 1)]);
		else if (k == LC_DENSITY)
			std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround((v - 0.5f) * 100.f)));
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
		return;
	}
	if (ref >= kEditExtra && ref < kEditGen) {
		int x = (ref - kEditExtra) % EX_COUNT, n = static_cast<int>(std::lround(v));
		if (x == EX_EMODE) {
			if (!core::deviceStepName(kEnergyModeSteps, clampInt(n, 0, kEnergyModes - 1), out, size))
				std::snprintf(out, size, "%d", n);
		}
		else if (x == EX_E2MODE) {
			if (!core::deviceStepName(kEuclid2Steps, clampInt(n, 0, kEuclid2Modes - 1), out, size))
				std::snprintf(out, size, "%d", n);
		}
		else if (x == EX_EVEL && n == 0)
			std::snprintf(out, size, "step");
		else if (x == EX_EPROB)
			std::snprintf(out, size, "%d%%", n);
		else
			std::snprintf(out, size, "%d", n);
		return;
	}
	core::DeviceControl dc = {ref, c.t.name, core::DEV_PERCENT, nullptr};
	int i = c.page >= 2 ? device::pageIndex(c.page) : -1;
	if (i >= 0 && i < device::kPageCount && device::kPages[i].control[c.enc].param >= 0 && (c.page != 2 || c.enc >= 6))
		dc = device::kPages[i].control[c.enc];
	if (ref == P_RATE) {
		dc.kind = core::DEV_SWITCH;
		dc.steps = core::kRateSteps;
	}
	struct One : core::DeviceParams {
		float lo, hi, v;
		One(float a, float b, float x) : lo(a), hi(b), v(x) {}
		float deviceMin(int) const override { return lo; }
		float deviceMax(int) const override { return hi; }
		float deviceGet(int) const override { return v; }
		void deviceSet(int, float) override {}
	} one(c.t.min, c.t.max, v);
	core::deviceValue(dc, one, out, size);
}
/// The TUNE of a track in Core's key as the panel shows it (UI thread, from
/// what publish() put in `sh`): the note of degree value `v` for voice
/// `voice` ("A1"). False: not a TUNE, the track free, or a voice with no
/// pitch (the caller writes the value as ever).
inline bool scaleCellText(const Shown& sh, int voice, float c2, int ref, float v, char* out, size_t size) {
	int t = soundTrack(ref);
	if (t < 0 || soundIndex(ref) != TP_TUNE || !((sh.scaleMask.load(std::memory_order_relaxed) >> t) & 1u))
		return false;
	int m = scale::degreeMidi(scale::pitchOfVoice(voice), v, sh.keyNow(), c2);
	if (m < 0)
		return false;
	scale::noteName(m, out, size);
	return true;
}

}  // namespace pushforet
