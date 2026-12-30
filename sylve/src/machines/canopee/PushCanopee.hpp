#pragma once
// Push CANOPÉE — the Push surface of CANOPÉE (Canopee.hpp). Pure C++17, no
// Rack header: tests/test_canopee.cpp drives it.
//
// The unified charter (charte_unifiee.md, 2026-10-25): the four modes, the
// eight tabs and the grammar of the steps of every machine (RACINE is the
// pilot: the same gestures, the same places, the same names).
//
// THE SOUND EDITED (2026-11-04, SON 1 / SON 2): at most two sounds; COMBINE
// (SOURCE and MACHINE, encoder 1) says how they play: ENSEMBLE (both, every
// note), MORPH (the strip goes from SON 1 to SON 2), SPLIT (SON 2 under the
// split point), VELSPLIT (SON 2 the soft notes). In = SON 1, Out = SON 2, lit
// = the one edited; Shift + In = SON 2 copied onto SON 1, Shift + Out = SON 1
// onto SON 2 (Undo takes each back). The first line of the display always
// says it: "CANOPEE  S1:JUNO  FILTRE". The strip: the morph in MORPH, the
// balance otherwise. Underneath, the layers and snapshots of before
// (Canopee::sonLayer / sonSnap): SON 1 = UPPER A, SON 2 = UPPER B in MORPH,
// LOWER A otherwise.
//
//   Note = JOUER  the pads play: CHORDS (rows 5-8 = chords of the mood, column
//               = degree, rows 1-4 a keyboard), KEYS (eight rows of keyboard),
//               ONE FINGER (each key plays the chord of its degree). Row above
//               the pads: LATCH, LAYOUT, VOICING, FLAVOUR, V.LEAD, ARP, SEQ (the
//               sequence plays or not) — dark since 2026-11-03. Encoders: the
//               common page of the sound edited, Cutoff Reso Env Amt Attack
//               Decay Sustain Release LFO Rate (the real params; "--" where
//               the engine has none).
//   Clip = PAS    rows 8-5 = 32 steps (row 8 = steps 1-8; 64 steps since
//               2026-11-19 MIX: Left / Right = the page of 32, Shift + them
//               with a line per layer, whose lines they are), rows 4-1 = the
//               keyboard of Note. Row: PAGE <, PAGE > (dark: one page), LEN -,
//               LEN + (Shift: 16), REST, TIE, OCT -, OCT +; a step held: COND <,
//               COND >, PROB <, PROB >, RATCH <, RATCH >, EARLY, LATE. Tap an
//               empty step = the pen (the last notes played: a chord too) at
//               the pad's velocity; a short tap on a step = erased; Shift +
//               step = soft (vel. 40) / back to 100; a step held + keys = its
//               notes (a chord: every key down while it is held); a step held
//               + a step further = tied up to there; Accent with a step held =
//               its accent; Fixed Length + step = the last step; Duplicate + a
//               step + another = copied; Delete + step = cleared. Encoders, no
//               step held: the notes of the eight steps of the cursor's row,
//               one degree of the mood a turn (Shift = an octave); the display
//               names them ("C4  D#4 x3  --  tie"), and the keyboard lights the
//               notes of the step held or playing. A step held: NOTE VEL LENGTH
//               PROB COND MICRO RATCH SLIDE. Record (clock stopped) = STEP
//               RECORD: each chord played writes the cursor's step and goes on,
//               REST and TIE too ("STEP REC > step 5"); clock running = the
//               notes into the step that plays.
//   Track = CONSOLE  column 1 = SON 1, 2 = SON 2 (dark in MORPH): row 1 on / off, row 2 solo,
//               rows 3-8 the level. Encoders: the two levels (Shift: their
//               reverb), the balance. Row above the pads: Note's.
//   Device = the eight tabs (core/Tabs.hpp): SOURCE (COMBINE, SON, engine, its
//               factory sound, on, octave, semitones, detune), FILTRE (Cutoff,
//               Reso, Env Amt), AMPLI (Attack, Decay, Sustain, Release, Level),
//               FX (chorus, echo, reverb, Duck: the side-chain bus), MOD (1/3:
//               LFO Rate, the engine's wheel: its Shift + strip, what the
//               pressure moves; 2/3 CV IN, 3/3 CV OUT: the jacks below), PAS (1/2 the sequence, 2/2 the arpeggiator), MACHINE
//               (COMBINE, the split points, balance,
//               ENERGY, the scenes' MORPH time, RATE, level), + ENGINE = the
//               pages of the engine edited, the very pages of its instrument
//               (its first page, then its Device pages; Device again = the
//               next one). The row above the pads is the tabs, line 4 names
//               them. The pads stay those of the mode (from Clip: the steps,
//               hold one and turn = its lock, on any tab, common and native
//               controls alike; Delete too = that lock off), except on "+"
//               from Note or Track: row 8 = the engine's own row above the
//               pads, row 7 = the same with Shift, row 6 = its scene buttons,
//               rows 4-1 the keyboard. Add Effect = FX.
//   Browse (the list of Core) rows 8-7 the categories, rows 6-5 the machines of
//               the category: a pad takes the list there. User = the sound
//               (both layers, A and B, and what the engines hold that is no
//               param) saved in the bank; User in Browse = the PERSO page.
//
// Scene buttons: tap = the scene on the next bar (Shift: now), held half a
// second = what plays stored there (an empty scene or the one that plays,
// never over another filled one: core/SceneHold.hpp), Delete + scene =
// cleared, Duplicate + scene = the scene playing copied there; a recall is taken back by Undo.
// Repeat held = roll, the scene buttons its rate. Touch strip = the morph SON 1
// -> SON 2 in MORPH, the balance otherwise (it stays where it is left); Shift + strip = the bender of the
// engines. Pressure: per note (poly aftertouch) or for all (channel
// pressure), where each engine takes it (MOD says where). Octave -/+: the
// keyboard. Undo: sixteen levels (a sound, an engine, a step, a gesture of an
// encoder, a scene recalled...), Shift + Undo = redo.
//
// THE ASSIGNABLE JACKS (core/ModIn.hpp, the same on the seven machines): four
// MOD inputs, each with its amount knob (-100 % ... +100 %, +50 % by default),
// added to the control chosen without moving it (+5 V at +100 % = its whole
// travel), and two CV OUT. A target is a control of the tabs for UPPER (S1:,
// key U_), LOWER (S2:, key L_; resting in MORPH) or the sound edited (*: follows In / Out on the common
// page), one of the machine's (BALANCE, ENERGY, SPLIT, VELSPLIT, SEQ GATE, ARP
// GATE), or a param of an engine on a layer ("U_Juno_6", the key of a lock:
// it moves while that engine plays there, as a lock). Device > MOD 2/3 CV IN:
// encoders 1-4 = the targets (the params of the engines that do not play are
// passed over), 5-8 = the amounts; 3/3 CV OUT: encoders 1-2 = the sources
// (ENERGY, MORPH, PITCH, GATE, VELOCITY, PRESSURE, ARP GATE, SEQ GATE, UP ENV,
// LO ENV, or a control as it plays), 3-4 their volts. On both pages the top
// row of pads is LEARN (lit = cabled, blinking = learning): tap, then turn any
// control in any tab or mode = the target ("MOD 1 > FX:U:ECHO"), its value
// does not move; tap again = off; Delete + pad = cleared. A control a cabled
// jack moves shows its value as it plays with '~'; the header gets MOD. Saved
// with the patch ("modIn", "cvOut", by key), not in the scenes nor the bank;
// Undo takes a change of target back. What plays is Canopee::modPass().
// THE INSERTS (core/Insert.hpp, 2026-10-25): one effect of the house a layer,
// on the layer edited, as every tab (UP / LO). Device > FX 2/3 INSERT
// (encoder 1 = the effect, 2 = MIX, 3 = POSITION, 4-8 = its main settings) and
// 3/3 INSERT 2 (all of them); Add Effect opens INSERT when the layer edited
// has an effect. PRE (the default): on the engine's sound, before the layer's
// level, chorus, echo and reverb; POST: after them. In the sound
// (LayerSettings::ins): the Undo, the scenes (half way through their glide),
// the bank, the patch; a factory sound leaves them. No lock, no MOD target, no
// automation lane on these pages. None = the sound of before.
//
// THE SEQUENCE ON THE PANEL (the mouse, 2026-10-26: "everything at the Rack
// too"; RACINE and FORET are the model): the 32 steps as the pads of Clip
// (four rows of eight, row 8 = steps 1-8), the notes of each step named, the
// step playing, the cursor, the length. Click an empty step = the pen at 100,
// a step = erased; Shift + click = soft (40) / back to 100; Alt + click = the
// last step; the wheel = its notes a degree of the mood (Shift: an octave);
// right click = the menu of the step: what holding it reaches on the Push
// (notes: the pen, a note, a chord of the mood; velocity, length, probability,
// condition, micro, ratchet, slide, accent, tie up to a step further, rest,
// copy / paste = Duplicate, clear = Delete, its locks to see and take off).
// Under the grid the row of Clip (PAGE < > LEN - + REST TIE OCT - +), SEQ
// (plays or not), REC (step record), Undo / Redo; the rate and the gate on a
// right click of the title; a right click on a scene = store, copy, clear.
// The panel only asks (PanelEdit, a queue); the surface edits on the audio
// thread (takePanelEdits), each edit an entry of the Undo; the panel reads
// what publishSeq() copies (SeqShown, atomics).
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of Note (the common page of the sound edited) are CANOPEE's live
// page. Each stays what it was until it is given another control: a finger
// on the encoder, Device, then turn any control of any tab ("LIVE 3 > FX:U:
// ECHO"; its value does not move; Note = learn off); Delete + a finger on the
// encoder = back to its own. It turns as its tab turns it ("*" follows LAYER
// and In / Out; a param of an engine plays while that engine plays in its
// layer, "--" otherwise), Undo takes it back. In the patch ("live", by key),
// not in the scenes nor the bank. Right-click the module > LIVE = the same;
// Push Core's console turns them.
//
// THE EDITOR OF THE PANEL (core/Editor.hpp, 2026-10-26, § 10 of the charter:
// "everything at the Rack too"): every page of the eight tabs on the panel,
// with the mouse, for S1 and S2 (2026-11-04: SON 1 / SON 2, UP / LO before;
// the panel's own sound: it never moves the Push's In / Out; SonScope edits
// the element as its layer and snapshot). Its cells come from the same
// description as the jacks (describeControl -> editorBuild), plus the switches
// of the structure the Push turns too (COMBINE, Engine, Sound, On, the wheel,
// Press > shown; PAS 1/2 and 2/2; COMBINE, MORPH, RATE), the inserts of the two layers and CV
// IN / CV OUT drawn by Core, the views (the filter, the envelope) and "+" =
// the pages of the engine each layer edits (rebuilt when it changes). The
// panel asks (core::EditorLink: a value, a lock of the step whose locks it
// edits, an insert, an amount, a button of PanelAction, Undo, a scene);
// takeEditorAsks() does it on the audio thread with the Undo (a drag = one
// entry), into the snapshot edited, as an encoder; publishEditor() shows the
// values (the snapshot edited, not what a lock or a jack plays), the page and
// the layer the Push shows (the panel can follow), the buttons, the locks,
// where the jacks play ('~').
// The Push's gestures on the panel: In / Out = SON (the bar); Shift + In / Out
// = S2>S1, S1>S2; Device and the tabs = the tabs; every encoder of every page
// = its cell; Add Effect = FX:INSERT; Note's row = MACHINE's buttons (LATCH,
// LAYOUT, VOICING, FLAVOUR, V.LEAD) and the bar (ARP, SEQ); Track = Level cells,
// On, SOLO; Octave - / + = OCT; Repeat = ROLL, Repeat + scene = ROLL RT;
// Undo, Shift + Undo = UNDO, REDO; User = USER; the scenes = the eight squares
// (click = next bar, Shift = now, held = store as the Push, right click = copy, clear);
// strip = MACHINE Energy or Balance (and the morph slider); a step held + an encoder =
// the step's menu "Locks: edit them in the editor", then a turn; LEARN = the
// right click of a cell, "Modulate by MOD n". At the Push only: playing the
// pads (chords, keys, pressure, the bender), Record into the steps, and the
// engine's own row above the pads on "+" (its buttons, as its instrument has them).
//
// 2026-11-03. THE ENGINE IN THE STANDARD TABS: each Device page of the engine
// edited also sits in the tab its name gives it (enginePageTab: SOURCE the
// oscillators and the mixer, FILTRE the filter, AMPLI the envelopes and the
// amplifier, FX its own effects, MOD its LFO, modulations, bender, wheels),
// after the house's own sub-pages (kBasePages: the common page first, then
// FX's inserts, MOD's CV IN / CV OUT); Device goes round them; "+ENGINE" keeps
// them all. The same params, the same locks, the same lanes (an automation id
// does not say where the page is). A LINE PER LAYER (PAS 1/2, encoder 5 Lines:
// 1 LINE / +BASS / +ARP / +MELO, 6 Lo Len, (2026-12-10) 7 S1 Line: CHORDS /
// MELODY, what GEN writes on SON 1's line): LOWER plays a line of its own, UPPER the
// sequence; in Clip, PAGE < / PAGE > = the line edited (it is the layer
// edited). GEN / MUTATE (Lines.hpp, PAS 1/2 encoders 7 Style, 8 Mutate): New =
// MUTATE of the anchor, Delete + New = back to it, Shift + New (let go) = GEN,
// + a pad of the bottom row = GEN in that style, + a pad of row 2 = CHORDS,
// RHYTHM, VOICING, FILL; for the rack: rackGen, rackMutate, rackAnchor. AUTO
// STORE: MACHINE 2/2, encoder 1. The dose of the layer's insert: AMPLI encoder
// 6 InsDose (= INSERT's MIX), a lock, a MOD target, a lane, LIVE.
#include "../../core/Quantum.hpp"
#include "Lines.hpp"
#include "Patches.hpp"
#include "../../core/Bars.hpp"
#include "../../core/Guide.hpp"
#include "Speak.hpp"  // (2026-12-26) the notes of a GEN held until the sound speaks
#include "FirstLevel.hpp"  // (lot2012 premiere) the level of a sound drawn, rendered off the audio thread
#include "../onde/OndeSend.hpp"  // (lot2012 atelier2) the sounds ATELIER sends
#include "../../core/StylePages.hpp"  // (v1 coherence) the rule of the pages of styles
#include "../../core/SharedFxPage.hpp"  // (dekel vue) the names of REVERB/ECHO/DUCK
#include "../../core/ChordName.hpp"  // (souris) sharps or flats by the mood
#include "../../core/Device.hpp"
#include "../../core/GenFresh.hpp"  // (lot 26) the last rhythms of GEN, the bars of a slow style
#include "../../core/MachineFreeze.hpp"  // (lot0212) FREEZE: the loop's length
#include "../../core/Editor.hpp"
#ifdef PUSHRACK_APP
#include "../../core/AppInsert.hpp"
#endif
#include "../../core/SpscQueue.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Twin.hpp"  // (ultime) the twin cells of FX SEND/DUCK and INSERT

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <algorithm>
#include <cstring>

namespace pushcanopee {

using namespace canopee;
using machine::Context;

enum Mode { M_PLAY, M_TRACK, M_STEP, M_COUNT };
constexpr const char* kModeNames[M_COUNT] = {"NOTE", "TRACK", "CLIP"};

// (v3 POLLEN / SOURCE) PL_GESTES: the keys on rows 1-7, the top row = the eight
// held gestures of POLLEN / SOURCE (their layout when they open; CANOPEE turns
// through the three of before only: Surface::layoutCount).
enum Layout { PL_CHORDS, PL_KEYS, PL_ONEFINGER, PL_GESTES, PL_COUNT };
constexpr const char* kLayoutNames[PL_COUNT] = {"Chords", "Keys", "1Finger", "Keys+Gst"};
enum Voicing { V_CLOSE, V_SPREAD, V_DROP2, V_OPEN, V_COUNT };
constexpr const char* kVoicingNames[V_COUNT] = {"Close", "Spread", "Drop 2", "Open"};
constexpr theory::ChordFlavor kAllFlavors[8] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth, theory::ChordFlavor::Sus,
	theory::ChordFlavor::Wide, theory::ChordFlavor::Sparse, theory::ChordFlavor::Low, theory::ChordFlavor::High,
};
constexpr const theory::ChordFlavor (&kRowFlavors)[4] = theory::kChordRows;
constexpr int kKeyRows = 4;
constexpr int kRowDegrees = 3;
constexpr int kChordNotes = 8;
constexpr int kMaxOctave = 3;
constexpr float kStoreSeconds = core::kSceneStoreSeconds;  // a scene button held this long stores
/// A step held this long is being looked at, not toggled (as on RACINE).
constexpr float kHoldSeconds = 0.5f;  // a tap shorter than this erases (0.3 until 2026-11-04: missed taps)
/// The velocity of a soft step (Shift + step), and of a step back to plain.
constexpr int kSoftVelocity = 40;
/// A note turned on an encoder is heard this long while the clock is stopped.
constexpr float kPreviewSeconds = 0.25f;
/// CANOPEE's own hue: the steps, the console.
constexpr push::PushColor kHue = push::PushColor::Turquoise;

// (2026-11-05, the charter § live 6) Note's row again: the switches flipped
// during a song (they stay in Device too); FILL is held (§ live 4).
enum PlayLower { PLO_LATCH, PLO_LAYOUT, PLO_VOICING, PLO_FLAVOR, PLO_LEAD, PLO_ARP, PLO_SEQ, PLO_FILL };
constexpr const char* kPlayLowerNames[8] = {"LATCH", "LAYOUT", "VOICING", "FLAVOUR", "V.LEAD", "ARP", "SEQ", "FILL"};
/// (2026-11-05, the charter § live 10) Track's row: the two sounds (tap = the
/// one edited, Shift / Mute held = mute, Solo held = solo).
constexpr const char* kTrackLowerNames[8] = {"SOUND 1", "SOUND 2", "", "", "", "", "", ""};
constexpr const char* kStepLowerNames[8] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "REST", "TIE", "OCT -", "OCT +"};

// The eight tabs: PAS has two sub-pages (the sequence, the arpeggiator); "+"
// as many as the engine edited has pages (its first page and its Device
// pages: Surface::refreshTabs).
constexpr int kMaxEnginePages = 40;
// 2026-11-04: Combine (ENSEMBLE / MORPH / SPLIT / VELSPLIT) and Son (1 / 2, as In / Out)
// where Layer and Edit A / B were.
constexpr const char* kSourceLabels[8] = {"Combine", "Edit", "Engine", "Sound", "On", "Octave", "Semi", "Detune"};
// PAS 1/2 (2026-11-03): the sequence, then the lines (Lines: one, + a bass of
// LOWER, + an arpeggio of LOWER; Lo Len: the length of LOWER's line), the
// style of GEN and how far MUTATE goes from the anchor.
constexpr const char* kSeqLabels[8] = {"Length", "Step", "Gate", "Play", "Lines", "S2 Len", "Style", "Mutate"};  // (final) "Lo Len": the length of SON 2's line
constexpr const char* kArpLabels[8] = {"Arp", "Mode", "Rate", "Gate", "Octaves", "Latch", "", "Strum"};  // (SONS4) 8 = STRUM (Strum.hpp)
// (2026-11-05, the charter § live 11) Encoder 5 is the morph SON 1 > SON 2 ("Energy" before: ENERGY is only the strip's / rack's energy).
// (final) "S1>S2" (also the panel's copy of SON 1 onto SON 2) is "SonMorph": the morph of the two sounds.
// (corr surface, B6 / T1) Encoder 1 is Master (the Level of encoder 8, kept there: the known gesture);
// Combine stays on SOURCE, encoder 1.
constexpr const char* kMachineLabels[8] = {core::words::kMaster, "Split", "VelSplit", "Balance", "SonMorph", "MORPH", "RATE", "Level"};
/// MACHINE 2/2 (2026-11-03): AUTO STORE of the scenes, as RACINE's.
/// (2026-11-03) Encoders 2-6: the switches of playing, once Note's row.
/// (2026-11-05) Encoders 7-8: RACK NRG (what the rack ENERGY does here) and CANOPEE's own ENERGY.
constexpr const char* kMachine2Labels[8] = {"AutoStor", "Latch", "Layout", "Voicing", "Flavour", "V.Lead", "RackNrg", "Energy"};
/// (lot1512 ondebasse) MACHINE 3/3 VOICES, the sound edited (SON 1 / SON 2):
/// POLY / MONO / LEGATO, the priority, GLIDE and its mode (LayerSettings::voice).
constexpr int kMachineVoicesSub = 2;
/// (lot1512 ondebasse) The Device sub-page a patch saved ("devTab", "devSub"): saved before
/// MACHINE 3/3 VOICES (no "machineVoices"), the engine's pages under MACHINE were one nearer.
constexpr int machineSubFromBefore(int tab, int sub, bool savedWithVoices) {
	return tab == core::TAB_MACHINE && sub >= kMachineVoicesSub && !savedWithVoices ? sub + 1 : sub;
}
constexpr const char* kVoicesLabels[8] = {"Voices", "Prio", "Glide", "GlMode", "", "", "", ""};
constexpr const char* kVoiceNames[3] = {"POLY", "MONO", "LEGATO"};
constexpr const char* kPrioNames[3] = {"LAST", "LOW", "HIGH"};
/// (2026-11-05) Track = the table of the two sounds; Shift = the sends and Fine of SON 1.
constexpr const char* kTrackLabels[8] = {"Level S1", "Level S2", "Balance", "Pan S1", "Pan S2", "Oct S1", "Oct S2", "Fine S2"};
constexpr const char* kTrackShiftLabels[8] = {"Rev S1", "Rev S2", "Fine S1", "Echo S1", "Echo S2", "Cho S1", "Cho S2", "Fine S2"};

// --- the engine's pages in the standard tabs (2026-11-03) --------------------------------
/// The sub-pages of each tab before the engine's own (the house's): SOURCE,
/// FILTRE, AMPLI one, FX three (2/3 INSERT, 3/3 INSERT 2), MOD three (2/3 CV
/// IN, 3/3 CV OUT), PAS two, MACHINE two (2/2 AUTO STORE). The Device pages of
/// the engine edited come after them, in the tab their name says (+ENGINE
/// keeps them all, as before).
// (2026-11-04) PAS four: 3/4 CLIP and 4/4 STEP, what left the row of Clip
// (core/StepGrammar.hpp kClipPageName, kStepPageName).
// (2026-11-04) PAS five: 5/5 CHAIN, the chain of the scenes (Canopee::chain),
// after them, so that no sub-page moves.
// (ultime) PAS six: 2/6 GEN (the page of every machine: Style, Density, Target,
// Mutate), the arpeggiator 3/6, CLIP 4/6, STEP 5/6, CHAIN 6/6.
constexpr uint8_t kBasePages[core::TAB_COUNT] = {1, 1, 1, 6, 3, 6, 3, 0};  // (lot1512 ondebasse) MACHINE 3/3 VOICES  // (v1 coherence) FX + SENDS A-D
constexpr int kPasGen = 1, kPasArp = 2;
/// (ultime) PAS 2/6 GEN: 1 Style, 2 Density (what GEN of the hand writes, 0.5
/// fixed before), 7 Target (NOTES / SOUND / ALL), 8 Mutate; 3-6 free.
/// (corr surface, B11 / T13) The engine in one word of 6 letters at most, for tab 8
/// ("+GRAINS", "+VOICE") and the header ("S1:VOICE"), in place of its 4-letter tag
/// ("+GRN", "+VP33"). In the order of kEngines; an engine past the table (one added
/// after) keeps its tag.
inline const char* engineWord(int e) {
	static const char* const kWords[] = {
	    "JUNO",   "PROPH5", "JUPI8",  "PPG",    "DX7",    "POLY6",  "SOLINA", "VIRUS",  "JP8000", "CZ101",  "PS3100",
	    "MONOPL", "NORD",   "TINE",   "WURLI",  "ORGAN",  "CHOIR",  "CHIP",   "HOOVER", "BOWED",  "WINDS",  "PIANO",
	    "PLUCK",  "MALLET", "DRONES", "VECTOR", "ADDITV", "POLSEM", "CS80",   "GRAINS", "VOICE",  "SPEAK",  "HARMO",
	    "TERRN",  "ONDE",   "TX81Z",  "FARFIS", "RARE",
	    "SCAN",   "EIGHTY", "DIGITL"};
	if (e < 0 || e >= E_COUNT)
		e = 0;
	return e < static_cast<int>(sizeof(kWords) / sizeof(kWords[0])) ? kWords[e] : kEngines[e].tag;
}
/// (instruments) The same of an entry of the Engine list.
inline const char* instrumentWord(int i) { return instrumentAt(i).word ? instrumentAt(i).word : engineWord(instrumentAt(i).engine); }
constexpr const char* kGenLabels[8] = {"Style", "Density", "Snd Src", "Keep", "Natives", "Engines", "Target", "Mutate"};
/// (r2) PAS 2/6 GEN encoders 5-6 (dead before, jeu.md § 3.2): "Natives", how
/// far DRAW moves the engine's own settings (0 = the eight commons only, as r1;
/// key "genNative", absent = 0, a new CANOPEE 50 %), "Engines", where DRAW
/// takes the engine from: the three of the style (r1) or all thirteen (key
/// "genEngines", absent = STYLE).
enum GenEngines { GE_STYLE, GE_ALL, GE_COUNT };
constexpr const char* kGenEnginesNames[GE_COUNT] = {"STYLE", "ALL"};  // (fusion) shown "ALL <E_COUNT>": the real number of engines
/// (r1) PAS 2/6 GEN encoder 3 "Snd Src": what GEN of SOUND does. FACTORY (a
/// patch of before, key "genSndSrc" absent): a factory sound of the style's
/// category, then a light MUTATE (as the ultime batch); DRAW (a new CANOPEE):
/// an engine of the style and its common controls drawn in the style's ranges
/// (Gen of real settings, modulation.md n. 12). Encoder 4 "Keep" (key
/// "genKeep", absent = OFF): SOUND = GEN / MUTATE / Delete + New leave the
/// sounds as they are, CHORDS = they leave the lines (the rule's KEEP, on an
/// encoder: row 8 of the pads stays the steps, jeu.md § 4 P2).
enum GenSoundSource { GSS_FACTORY, GSS_DRAW, GSS_COUNT };
constexpr const char* kGenSoundSourceNames[GSS_COUNT] = {"FACTORY", "DRAW"};
enum GenKeep { GK_OFF, GK_SOUND, GK_CHORDS, GK_COUNT };
constexpr const char* kGenKeepNames[GK_COUNT] = {"OFF", "SOUND", "CHORDS"};
/// (r1) DRAW: the engines a style draws from, and the musical range of each
/// common control (Cutoff, Reso, Env Amt, Attack, Decay, Sustain, Release, LFO
/// Rate; 0..1 of the panel's dial) for the style's role (pad, pluck, keys,
/// strings, lead, texture, bell, brass: kStyleCategory).
constexpr int kStyleEngines[GS_COUNT][3] = {
	{E_JUNO, E_JUPITER8, E_PS3100},    // PSYCHILL: pads
	{E_PROPHET5, E_POLYSIX, E_CZ101},  // FOREST: plucks
	{E_JUNO, E_POLYSIX, E_DX7},        // DUB: keys
	{E_SOLINA, E_PS3100, E_JUPITER8},  // AMBIENT: strings
	{E_JP8000, E_VIRUS, E_NORDLEAD},   // TRANCE: leads
	{E_VIRUS, E_PPG, E_CZ101},         // GOA: textures
	{E_DX7, E_PPG, E_CZ101},           // DOWNTEMPO: bells
	{E_PROPHET5, E_JUPITER8, E_MONOPOLY},  // PROG: brass
	// (v2 styles melo) the second page: the rave stabs, the hoover, the psy leads
	{E_JUPITER8, E_JP8000, E_MONOPOLY},  // TRIBE: rave stabs
	{E_POLYSIX, E_JUNO, E_PROPHET5},     // TEKNO: the minor stab (the JP-8000's plucks drawn there were silent)
	{E_JP8000, E_VIRUS, E_POLYSIX},      // HARDTEK: hard stabs
	{E_POLYSIX, E_PPG, E_MONOPOLY},      // HARDTECHNO: a dark stab
	{E_JP8000, E_JUPITER8, E_VIRUS},     // HARDCORE: the hoover, the supersaws
	{E_VIRUS, E_JP8000, E_NORDLEAD},     // FULL-ON: gated saws
	{E_PPG, E_VIRUS, E_DX7},             // DARKPSY: metallic stabs
	{E_DX7, E_VIRUS, E_CZ101},           // HI-TECH: FM zaps
	{E_POLYSIX, E_JP8000, E_VIRUS},      // (lot 0812F gensons) MENTAL: the minor stab, hard
	{E_JP8000, E_VIRUS, E_JUPITER8},     // ACIDCORE: the hoover, the supersaws
	{E_JUNO, E_POLYSIX, E_PROPHET5},     // (lot 1212 styles) TECHNO: the dub techno chord
	{E_JUNO, E_VIRUS, E_DX7},            // FREE: any, and every extra below
	// (corr melodie, M6) the genres of the rack it lacked
	{E_JUNO, E_POLYSIX, E_JUPITER8},     // HOUSE: the M1-like stab, the Juno chord
	{E_PROPHET5, E_JUNO, E_CZ101},       // FUNK: the clav-like pluck, the brass
	{E_SOLINA, E_JUNO, E_JUPITER8},      // DISCO: the string machine, the stab
	{E_DX7, E_JUNO, E_PROPHET5},         // JAZZ: the FM keys (the tine and the organ below)
	{E_PROPHET5, E_JUPITER8, E_DX7},     // SWING: the brass
	{E_JUNO, E_DX7, E_PS3100},           // LOFI: warm keys, a soft pad
	{E_SOLINA, E_PS3100, E_JUPITER8},    // CLASSIC: strings (the bowed and the piano below)
	{E_PPG, E_DX7, E_CZ101},             // WORLD: bells and plucks of the mode
	{E_DX7, E_JUNO, E_POLYSIX},          // AFRO: the piano-ish keys, the log drum's bell
	{E_JUNO, E_SOLINA, E_JUPITER8},      // (corr2 melodie, M15) DNB: the warm pads, the strings of liquid
	{E_JUNO, E_PROPHET5, E_POLYSIX},     // BREAKS: the stabs
};
/// (2026-11-17, SONS2) The keyboards a style draws from besides its three (-1 =
/// none): a style with none draws as before, to the same numbers.
constexpr int kStyleKeys[GS_COUNT][2] = {
	{-1, -1},          // PSYCHILL
	{E_REED, -1},      // FOREST: a reed pluck
	{E_TINE, E_ORGAN}, // DUB: the skank, the bubble
	{-1, -1},          // AMBIENT
	{-1, -1},          // TRANCE
	{-1, -1},          // GOA
	{E_TINE, -1},      // DOWNTEMPO: the tine's bell
	{E_ORGAN, -1},     // PROG: the organ
	{E_ORGAN, -1},     // TRIBE: the rave organ stab
	{-1, -1},          // TEKNO
	{-1, -1},          // HARDTEK
	{E_ORGAN, -1},     // HARDTECHNO: the organ held under the stab
	{-1, -1},          // HARDCORE
	{-1, -1},          // FULL-ON
	{-1, -1},          // DARKPSY
	{-1, -1},          // HI-TECH
	{-1, -1},          // (lot 0812F gensons) MENTAL
	{-1, -1},          // ACIDCORE
	{E_ORGAN, E_TINE}, // (lot 1212 styles) TECHNO: the organ chord, the tine
	{E_TINE, E_ORGAN}, // FREE
	{E_ORGAN, E_TINE}, // (corr melodie, M6) HOUSE: the organ stab, the deep house EP
	{E_TINE, E_REED},  // FUNK: the Rhodes, the Wurli
	{-1, -1},          // DISCO
	{E_TINE, E_ORGAN}, // JAZZ: the Rhodes, the 888
	{E_ORGAN, -1},     // SWING
	{E_TINE, E_REED},  // LOFI: the Rhodes, the soft reed
	{-1, -1},          // CLASSIC
	{-1, -1},          // WORLD
	{E_TINE, E_ORGAN}, // AFRO
	{E_TINE, E_PIANO}, // (corr2 melodie, M15) DNB: the Rhodes of liquid
	{E_ORGAN, E_TINE}, // BREAKS
};
/// (2026-11-17, SONS3) CANOPEE's own synthesizer a style draws from besides its
/// three (-1 = none): a style with none draws as before, to the same numbers.
constexpr int kStyleSynths[GS_COUNT] = {
	-1,        // PSYCHILL
	E_CHIP,    // FOREST: a chip pluck
	-1,        // DUB
	-1,        // AMBIENT
	-1,        // TRANCE (its draws stay those of before)
	E_HOOVER,  // GOA: the rave lead
	E_CHIP,    // DOWNTEMPO: a lo-fi bell
	E_HOOVER,  // PROG: the hoover's brass
	E_HOOVER,  // TRIBE: the mentasm
	E_HOOVER,  // TEKNO
	E_HOOVER,  // HARDTEK
	E_HOOVER,  // HARDTECHNO
	E_HOOVER,  // HARDCORE: the hoover itself
	-1,        // FULL-ON
	E_CHIP,    // DARKPSY: a bitter square
	E_CHIP,    // HI-TECH: the zaps
	E_HOOVER,  // (lot 0812F gensons) MENTAL: the mentasm
	E_HOOVER,  // ACIDCORE
	-1,        // (lot 1212 styles) TECHNO
	E_CHIP,    // FREE
	-1, -1, -1, -1, -1,  // (corr melodie, M6) HOUSE FUNK DISCO JAZZ SWING
	E_CHIP,    // LOFI: the bit-crushed keys
	-1, -1, -1,  // CLASSIC WORLD AFRO
	-1, -1,      // (corr2 melodie, M15) DNB BREAKS
};
/// (2026-11-18, SONS4) The acoustic engines a style draws from besides its
/// three (-1 = none): a style with none draws as before, to the same numbers.
constexpr int kStyleCordes[GS_COUNT][2] = {
	{E_PLUCK, -1},        // PSYCHILL: the sitar, the koto
	{E_PLUCK, E_MALLET},  // FOREST: plucks, marimba
	{E_PIANO, -1},        // DUB: the piano's skank
	{E_PIANO, -1},        // AMBIENT: the felt piano
	{-1, -1},             // TRANCE
	{-1, -1},             // GOA
	{E_MALLET, E_PIANO},  // DOWNTEMPO: the bells, the keys
	{-1, -1},             // PROG
	{-1, -1},             // TRIBE
	{-1, -1},             // TEKNO
	{-1, -1},             // HARDTEK
	{-1, -1},             // HARDTECHNO
	{-1, -1},             // HARDCORE
	{-1, -1},             // FULL-ON
	{E_MALLET, -1},       // DARKPSY: struck metal
	{E_MALLET, -1},       // HI-TECH: the clicks
	{-1, -1},             // (lot 0812F gensons) MENTAL
	{-1, -1},             // ACIDCORE
	{E_MALLET, -1},       // (lot 1212 styles) TECHNO: struck metal, the minimal's
	{E_PLUCK, E_MALLET},  // FREE
	{E_PIANO, -1},        // (corr melodie, M6) HOUSE: the house piano
	{E_PLUCK, -1},        // FUNK: the funk mute, the clavinet
	{E_PLUCK, -1},        // DISCO: the clean electric
	{E_PIANO, E_MALLET},  // JAZZ: the grand, the vibraphone
	{E_PIANO, -1},        // SWING: the honky tonk
	{E_PIANO, -1},        // LOFI: the lo-fi upright
	{E_PIANO, E_PLUCK},   // CLASSIC: the grand, the harp
	{E_PLUCK, E_MALLET},  // WORLD: the oud, the koto, the gamelan
	{E_MALLET, E_PIANO},  // AFRO: the marimba, the mbira, the piano
	{E_PIANO, -1},        // (corr2 melodie, M15) DNB: the grand
	{-1, -1},             // BREAKS
};
/// (2026-11-19, réanalyse 3) The reeds and drones a style draws from besides
/// the others (-1 = none): the shruti, the didgeridoo, the pipes.
constexpr int kStyleDrones[GS_COUNT] = {
	E_DRONES,  // PSYCHILL: the didgeridoo, the shruti
	-1,        // FOREST
	-1,        // DUB
	E_DRONES,  // AMBIENT: the shruti box, the harmonium
	-1,        // TRANCE
	E_DRONES,  // GOA: the didgeridoo, the throat song
	-1,        // DOWNTEMPO
	-1,        // PROG
	E_DRONES,  // TRIBE: the didgeridoo of the free parties
	-1,        // TEKNO
	-1,        // HARDTEK
	-1,        // HARDTECHNO
	-1,        // HARDCORE
	-1,        // FULL-ON
	E_DRONES,  // DARKPSY: the throat song in the dark
	-1,        // HI-TECH
	-1, -1,    // (lot 0812F gensons) MENTAL ACIDCORE
	-1,        // (lot 1212 styles) TECHNO
	E_DRONES,  // FREE
	-1, -1, -1, -1, -1, -1,  // (corr melodie, M6) HOUSE FUNK DISCO JAZZ SWING LOFI
	-1,        // CLASSIC
	E_DRONES,  // WORLD: the shruti, the harmonium, the hurdy-gurdy
	-1,        // AFRO
	-1, -1,    // (corr2 melodie, M15) DNB BREAKS
};
/// (2026-11-23, lot v2 moteurs) The polysynths of the house a style draws from
/// besides the others (-1 = none): VECTOR and ADDITIVE for the slow pads, POLY
/// SEM and CS-80 for the brass (MANQUES_STYLES.md § 3.2).
constexpr int kStyleOwnPolys[GS_COUNT][2] = {
	{E_VECTOR, E_ADDITIVE},  // PSYCHILL: pads that move by themselves, spectral pads
	{-1, -1},                // FOREST
	{-1, -1},                // DUB
	{E_ADDITIVE, E_VECTOR},  // AMBIENT
	{-1, -1},                // TRANCE
	{E_VECTOR, E_POLYSEM},   // GOA: the vector textures, the Oberheim's brass
	{E_POLYSEM, E_CS80},     // DOWNTEMPO
	{E_CS80, E_POLYSEM},     // PROG: the Blade Runner brass, the Oberheim's
	{E_POLYSEM, -1},         // TRIBE: the Oberheim stab
	{-1, -1},                // TEKNO
	{-1, -1},                // HARDTEK
	{E_VECTOR, -1},          // HARDTECHNO: a pad that moves under the stab
	{E_CS80, -1},            // HARDCORE: the big brass
	{E_VECTOR, -1},          // FULL-ON
	{E_VECTOR, -1},          // DARKPSY
	{-1, -1},                // HI-TECH
	{-1, -1},                // (lot 0812F gensons) MENTAL
	{-1, -1},                // ACIDCORE
	{E_VECTOR, -1},          // (lot 1212 styles) TECHNO: a pad that moves under the chord
	{E_VECTOR, E_ADDITIVE},  // FREE
	{-1, -1},                // (corr melodie, M6) HOUSE
	{E_POLYSEM, -1},         // FUNK: the Oberheim brass
	{E_POLYSEM, -1},         // DISCO
	{-1, -1},                // JAZZ
	{E_POLYSEM, E_CS80},     // SWING: the brass
	{-1, -1},                // LOFI
	{E_CS80, E_ADDITIVE},    // CLASSIC: the brass of the score, the organ-like spectra
	{-1, -1},                // WORLD
	{-1, -1},                // AFRO
	{-1, -1}, {-1, -1},      // (corr2 melodie, M15) DNB BREAKS
};
/// (lot 0312, nappes) WAVE TERRAIN in the styles of the strange textures and the
/// slow pads (-1 = none: those draw as before, to the same numbers).
constexpr int kStyleTerrain[GS_COUNT] = {
	E_TERRAIN,  // PSYCHILL: a pad that turns on its surface
	E_TERRAIN,  // FOREST: the dunes plucked, the insects
	-1, -1, -1,  // DUB, AMBIENT, TRANCE
	E_TERRAIN,  // GOA: (lot 0412) back, the Virus fixed (Forest Squelch's S&H, virus/Env.hpp)
	-1, -1, -1, -1, -1, -1, -1, -1,  // DOWNTEMPO .. FULL-ON
	E_TERRAIN,  // DARKPSY: the folds
	-1,         // HI-TECH
	-1, -1,     // (lot 0812F gensons) MENTAL ACIDCORE
	-1,         // (lot 1212 styles) TECHNO
	E_TERRAIN,  // FREE
	-1, -1, -1, -1, -1, -1, -1, -1, -1,  // (corr melodie, M6) HOUSE .. AFRO
	-1, -1,                              // (corr2 melodie, M15) DNB BREAKS
};
/// (2026-12-04, lot 0312, souffles) WINDS a style draws from besides the
/// others (-1 = none): the duduk, the shakuhachi, the bansuri (WINDS draws its
/// own sound for the style: AcousticHosts.hpp WindsHost::drawOwn).
constexpr int kStyleWinds[GS_COUNT] = {
	E_WINDS,  // PSYCHILL: the shakuhachi, the bansuri
	E_WINDS,  // FOREST: the duduk in the forest
	-1,       // DUB
	E_WINDS,  // AMBIENT: the shakuhachi's breath
	-1,       // TRANCE
	E_WINDS,  // GOA: (lot 0412) back, the duduk, the Virus fixed (virus/Env.hpp)
	E_WINDS,  // DOWNTEMPO
	-1,       // PROG
	E_WINDS,  // TRIBE: the duduk of the parties
	-1, -1, -1, -1, -1,  // TEKNO HARDTEK HARDTECHNO HARDCORE FULL-ON
	-1,       // DARKPSY
	-1,       // HI-TECH
	-1, -1,   // (lot 0812F gensons) MENTAL ACIDCORE
	-1,       // (lot 1212 styles) TECHNO
	E_WINDS,  // FREE
	-1,       // (corr melodie, M6) HOUSE
	E_WINDS,  // FUNK: the horn section, the tenor sax
	-1,       // DISCO
	E_WINDS,  // JAZZ: the sax, the trumpet
	E_WINDS,  // SWING: the horns
	-1,       // LOFI
	E_WINDS,  // CLASSIC: the flute, the oboe, the clarinet
	E_WINDS,  // WORLD: the duduk, the bansuri
	-1,       // AFRO
	-1, -1,   // (corr2 melodie, M15) DNB BREAKS
};
/// (corr melodie, M7) BOWED a style draws from besides the others (-1 = none):
/// the cello and the section of the slow styles (it was in none).
constexpr int kStyleBowed[GS_COUNT] = {
	-1, -1, -1,  // PSYCHILL FOREST DUB
	E_BOWED,     // AMBIENT: the section, the flautando
	-1, -1,      // TRANCE GOA
	E_BOWED,     // DOWNTEMPO: the cello
	E_BOWED,     // PROG: the strings of the build
	-1, -1, -1, -1, -1, -1, -1, -1,  // TRIBE .. HI-TECH
	-1, -1,      // MENTAL ACIDCORE
	-1, -1,      // TECHNO FREE
	-1, -1,      // (corr melodie, M6) HOUSE FUNK
	E_BOWED,     // DISCO: the string section
	-1, -1, -1,  // JAZZ SWING LOFI
	E_BOWED,     // CLASSIC: the section, the cello
	E_BOWED,     // WORLD: the vielle
	-1,          // AFRO
	E_BOWED,     // (corr2 melodie, M15) DNB: the strings of liquid
	-1,          // BREAKS
};
/// (lot 1412) ONDE in the styles the brief names: psytrance (acid leads, plucks,
/// stabs), psychill and downtempo (wide pads that move), techno (dark stabs),
/// FREE (-1 = none: those draw as before, to the same numbers).
constexpr int kStyleOnde[GS_COUNT] = {
	E_ONDE,  // PSYCHILL: the pads that move, the textures
	-1, -1, -1, -1,  // FOREST DUB AMBIENT TRANCE
	E_ONDE,  // GOA: the acid leads
	E_ONDE,  // DOWNTEMPO
	-1, -1, -1, -1, -1, -1,  // PROG TRIBE TEKNO HARDTEK HARDTECHNO HARDCORE
	E_ONDE,  // FULL-ON: the plucks, the stabs
	E_ONDE,  // DARKPSY: (the owner) its folds
	-1, -1, -1,  // HI-TECH MENTAL ACIDCORE
	E_ONDE,  // TECHNO: the dark stabs
	E_ONDE,  // FREE
	-1, -1, -1, -1, -1, -1, -1, -1, -1,  // (fusion) HOUSE FUNK DISCO JAZZ SWING LOFI CLASSIC WORLD AFRO (corr melodie): as drawn by melodie
	-1, -1,  // (corr2 melodie, M15) DNB BREAKS
};
static_assert(kStyleOnde[GS_COUNT - 1] == -1, "kStyleOnde: one line per style (a missing one is 0, an engine)");
/// (2026-12-24, lot 2412 moteurs) Law 4: the TX81Z (the house and rave basses, the stabs, the
/// dry keys) and the Farfisa (the psychedelic organ, the surf, the roller rink), one place
/// each where the style has a use for them. The genres of kGenreTimbres2 stay as they are.
constexpr int kStyleMoteurs[GS_COUNT][2] = {
	{E_FARFISA, -1}, {E_FARFISA, -1}, {E_FARFISA, -1}, {-1, -1},                // PSYCHILL FOREST DUB AMBIENT
	{-1, -1}, {E_TX81Z, -1}, {E_FARFISA, -1}, {E_TX81Z, -1},                    // TRANCE GOA DOWNTEMPO PROG
	{E_FARFISA, E_TX81Z}, {E_TX81Z, -1}, {E_TX81Z, -1}, {E_TX81Z, -1},          // TRIBE TEKNO HARDTEK HARDTECHNO
	{-1, -1}, {E_TX81Z, -1}, {E_FARFISA, E_TX81Z}, {E_TX81Z, -1},               // HARDCORE FULL-ON DARKPSY HI-TECH
	{E_FARFISA, -1}, {E_TX81Z, -1}, {E_TX81Z, -1}, {E_FARFISA, E_TX81Z},        // MENTAL ACIDCORE TECHNO FREE
	{E_TX81Z, -1}, {-1, -1}, {-1, -1}, {-1, -1},                                // HOUSE FUNK DISCO JAZZ
	{-1, -1}, {-1, -1}, {-1, -1}, {E_FARFISA, -1}, {E_FARFISA, -1},             // SWING LOFI CLASSIC WORLD AFRO
	{-1, -1}, {E_TX81Z, -1},                                                    // DNB BREAKS
};
/// (2026-12-25) Law 5: RARITIES in every style, one place (its GEN draws which of its six
/// instruments, by the role), but JAZZ, SWING and CLASSIC, whose timbres are a closed list.
constexpr bool rareStyle(int st) { return st != GS_JAZZ && st != GS_SWING && st != GS_CLASSIC; }
/// (lot 2412 moteurs 3) Law 6: the scanned string, one place where a style likes a timbre
/// that moves by itself.
constexpr int kStyleScanned[GS_COUNT] = {
	E_SCANNED, E_SCANNED, -1, E_SCANNED,  // PSYCHILL FOREST DUB AMBIENT
	-1, E_SCANNED, E_SCANNED, -1,         // TRANCE GOA DOWNTEMPO PROG
	-1, E_SCANNED, -1, E_SCANNED,         // TRIBE TEKNO HARDTEK HARDTECHNO
	-1, -1, E_SCANNED, E_SCANNED,         // HARDCORE FULL-ON DARKPSY HI-TECH
	E_SCANNED, -1, E_SCANNED, -1,         // MENTAL ACIDCORE TECHNO FREE
	-1, -1, -1, -1,                       // HOUSE FUNK DISCO JAZZ
	-1, -1, -1, -1, -1,                   // SWING LOFI CLASSIC WORLD AFRO
	-1, E_SCANNED,                        // DNB BREAKS
};
static_assert(kStyleScanned[GS_COUNT - 1] == E_SCANNED, "kStyleScanned: one line per style");
/// (corr2 melodie, M2, U35) The law of the draw, versioned: a seed gives the same
/// engine whatever table is added later. A patch without the key "drawLaw" and a seed
/// given back by hand on Session draw by law 1 (the draw of 28701744, the version the
/// patches were saved with: BOWED and ONDE in one place, the pilot's choice at the corr2
/// fusion; melodie had 2fa1d602's, without them); a NEW CANOPEE draws by the
/// last law and writes it in its patch. A table that changes what a law draws is a
/// new law (kDrawLawLast + 1), never an edit of law 1 or 2 (test_corr2_melodie_draws
/// pins both).
constexpr int kDrawLaw1 = 1, kDrawLaw2 = 2;
/// (lot1512 son, 8) Law 3: law 2, and in JAZZ the WINDS DRAW gives draws the tenor sax or the
/// trumpet (law 2: G_SOLO, the flute 6 times in 10). The engines drawn are law 2's, number for number.
constexpr int kDrawLaw3 = 3;
/// (lot 2412 moteurs) Law 4: law 3, plus kStyleMoteurs.
constexpr int kDrawLaw4 = 4;
/// (2026-12-25) Law 5: law 4, plus rareStyle, and the factory sounds added to BOWED, REED, CHOIR, PLUCK, MALLET
/// and DRONES that day are drawn too (drawNatives). By the laws before, those engines
/// have the sounds they had: a seed gives its sound back.
constexpr int kDrawLaw5 = 5;
/// The first factory sound of engine `e` that only law 5 draws.
constexpr int soundsBefore5(int e) {
	return e == E_BOWED ? 8 : e == E_REED || e == E_CHOIR ? 6 : e == E_PLUCK || e == E_MALLET ? 12 : e == E_DRONES ? 10 : 1 << 15;
}
/// (lot 2412 moteurs 3) Law 6: law 5, plus kStyleScanned.
constexpr int kDrawLaw6 = 6;
/// (lot 2512, circuits) Law 7: law 6, and GEN gives SPEAK another chip now and then.
constexpr int kDrawLaw7 = 7;
/// (2026-12-25, moteurs 4) Law 8: law 7, plus EIGHTIES in the styles of RARITIES, one place.
constexpr int kDrawLaw8 = 8;
/// (2026-12-25, moteurs 5) Law 9: law 8, plus DIGITAL in the same styles, one place.
constexpr int kDrawLaw9 = 9;
/// (2026-12-25, mot5 son) Law 11 (there is no law 10): law 9, and GEN keeps SCANNED's ring near its note (ScannedPoly.hpp).
constexpr int kDrawLaw11 = 11;
/// (2026-12-25, moteurs 5) Law 12: the laws before, and the instruments added that day: the models added to RARITIES, EIGHTIES
/// and WINDS (Host::genLaw), the factory sounds of BOWED and PLUCK after the fourteenth.
constexpr int kDrawLaw12 = 12;
/// (2026-12-26, lot 2612) Law 13: law 12, plus GRUNGE and PARTIALS among the instruments of EIGHTIES.
constexpr int kDrawLaw13 = 13;
/// (lot 7) Law 14: law 13, and GEN moves the common controls the CZ-101, the DX7 and the PS-3100 got then
/// (commonNew) round a factory sound; DRAW draws them when Natives is at 0 (their own GEN draws the envelopes else).
constexpr int kDrawLaw14 = 14;
/// (corr3) Law 15: law 14, plus the six factory sounds of GRUNGE and PARTIALS, missing in the library until then.
constexpr int kDrawLaw15 = 15;
/// (lot 21) Law 16: law 15, and SPEAK, VOCODER and HARMO draw for the thirty-one styles (the fifteen after HI-TECH all
/// had DUB's words and settings), four phrases a style, their new settings with them.
constexpr int kDrawLaw16 = 16;
/// (lot 26) Law 17: law 16, and WORLD draws an instrument of the world three times in four, AFRO its kora, its mbira and
/// its wood (worldPick); the notes never have the rhythm of one of the last four GEN, a slow style writes four bars,
/// and a length set by hand is kept (genLines).
constexpr int kDrawLaw17 = 17, kDrawLawLast = kDrawLaw17;
struct WorldPick {
	int8_t engine, model;  // `model`: of the factory sound drawn; -1 any (WINDS draws its own of the world)
};
constexpr WorldPick kWorldPicks[] = {
	{E_PLUCK, 12}, {E_PLUCK, 8}, {E_PLUCK, 14}, {E_PLUCK, 13}, {E_PLUCK, 6}, {E_PLUCK, 7}, {E_PLUCK, 19}, {E_PLUCK, 15},
	{E_PLUCK, 18}, {E_PLUCK, 17}, {E_PLUCK, 16}, {E_PLUCK, 9}, {E_BOWED, 9}, {E_WINDS, -1}, {E_WINDS, -1}, {E_WINDS, -1},
	{E_WINDS, -1}, {E_DRONES, -1}, {E_DRONES, -1}, {E_MALLET, cordes::mallet::M_GAMELAN},
};
constexpr WorldPick kAfroPicks[] = {
	{E_PLUCK, 12}, {E_PLUCK, 12}, {E_MALLET, cordes::mallet::M_MBIRA}, {E_MALLET, cordes::mallet::M_MBIRA}, {E_MALLET, cordes::mallet::M_MARIMBA}, {E_MALLET, cordes::mallet::M_LOG},
};
/// An instrument of the world for GEN of `st` (engine -1: the style's own draw). WORLD 3 in 4, AFRO 1 in 2.
constexpr WorldPick worldPick(int st, uint32_t drawn) {
	const uint32_t k = drawn / 4u;
	if (st == GS_WORLD && drawn % 4u != 0u)
		return kWorldPicks[k % (sizeof(kWorldPicks) / sizeof(kWorldPicks[0]))];
	if (st == GS_AFRO && drawn % 2u != 0u)
		return kAfroPicks[k % (sizeof(kAfroPicks) / sizeof(kAfroPicks[0]))];
	return WorldPick{-1, -1};
}
constexpr int soundsBefore15(int e) { return e == E_EIGHTY ? 20 : 1 << 15; }
static_assert(kFactoryTags[E_EIGHTY].count == eighty::Engine::kFactoryCount, "EIGHTIES: a factory sound has no category (Library.hpp)");
constexpr int soundsBefore12(int e) { return e == E_BOWED || e == E_PLUCK || e == E_RARE ? 14 : e == E_WINDS ? 10 : e == E_EIGHTY ? 15 : 1 << 15; }
static_assert(WindsHost::kStyleWorld == GS_WORLD && GS_AFRO == GS_WORLD + 1, "WindsHost: the styles of the world");
/// (corr2 melodie, M3, U36) Law 2: ONDE in two places in the 7 styles that name it, and
/// in TRANCE (its Super Saw is THE trance sound) and HI-TECH (0-3 draws in 30 by law 1).
constexpr bool ondeTwice2(int st) {
	return st == GS_PSYCHILL || st == GS_GOA || st == GS_DOWNTEMPO || st == GS_FULLON || st == GS_DARKPSY || st == GS_TECHNO ||
	       st == GS_FREE || st == GS_TRANCE || st == GS_HITECH;
}
/// (corr2 melodie, M7, U33) Law 2: the genres drawn from the timbres of the genre
/// (-1 ends a list; a style without a list draws as law 1, + BOWED, + ONDE). JAZZ: the
/// Rhodes, the Wurli, the grand, the organ, the vibraphone, the sax (not the bright
/// Prophet-5 nor the DX7: 14.5-25.5 % above 6 kHz); FUNK: the EP and the clavinet; CLASSIC:
/// the strings (11 Strings, the section, the cello), the grand, the woodwinds, the harp;
/// SWING: the horns, the piano, the organ, the accordion; LOFI: the keys, no Chiptune.
constexpr int kGenreTimbres2[GS_COUNT][8] = {
	{-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1},  // PSYCHILL .. HARDTEK
	{-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1},  // HARDTECHNO .. FREE
	{-1},                                                                            // HOUSE
	{E_TINE, E_REED, E_PLUCK, E_TINE, E_PLUCK, E_ORGAN, E_REED, E_WINDS},            // FUNK
	{-1},                                                                            // DISCO
	{E_TINE, E_PIANO, E_REED, E_ORGAN, E_MALLET, E_TINE, E_PIANO, E_WINDS},          // JAZZ
	{E_WINDS, E_PIANO, E_WINDS, E_ORGAN, E_PIANO, E_DRONES, E_POLYSEM, -1},          // SWING
	{E_TINE, E_REED, E_PIANO, E_MALLET, E_TINE, E_PS3100, -1},                       // LOFI
	{E_BOWED, E_PIANO, E_BOWED, E_WINDS, E_BOWED, E_PLUCK, E_SOLINA, -1},            // CLASSIC
	{-1}, {-1},                                                                      // WORLD AFRO
	{E_TINE, E_JUNO, E_SOLINA, E_PIANO, E_BOWED, E_JUPITER8, -1},                    // (corr2 melodie, M15) DNB: liquid's keys and strings
	{-1},                                                                            // BREAKS
};
/// (corr2 melodie, M7) Law 2: no Chiptune in these (LOFI, DOWNTEMPO = the rack's TRIPHOP,
/// DARKPSY: a bit-crushed lead where a pad was asked).
constexpr bool noChip2(int st) { return st == GS_LOFI || st == GS_DOWNTEMPO || st == GS_DARKPSY; }
/// (fusion) An engine of style `st` for DRAW, from a number drawn: its three,
/// then its keyboards, its synthesizer... (-1 = none); a style with none
/// draws as before, to the same numbers. (corr2 melodie, M2) `law`: kDrawLaw1 (the
/// draw of 28701744, corr2 fusion), kDrawLaw2 (M3, M7).
inline int styleEngine(int st, uint32_t drawn, int law = kDrawLaw1) {
	if (law >= kDrawLaw2 && kGenreTimbres2[st][0] >= 0) {
		int n = 0;
		while (n < 8 && kGenreTimbres2[st][n] >= 0)
			n++;
		if (law >= kDrawLaw5 && rareStyle(st)) {
			const int k = static_cast<int>(drawn % static_cast<uint32_t>(law >= kDrawLaw9 ? n + 3 : (law >= kDrawLaw8 ? n + 2 : n + 1)));
			return k < n ? kGenreTimbres2[st][k] : static_cast<int>(k == n ? E_RARE : (k == n + 1 ? E_EIGHTY : E_DIGITAL));
		}
		return kGenreTimbres2[st][drawn % static_cast<uint32_t>(n)];
	}
	int extra[24], n = 0;  // (corr melodie) 11 tables of extras
	const bool chipOut = law >= kDrawLaw2 && noChip2(st);
	auto add = [&](int e) {
		if (e >= 0 && !(chipOut && e == E_CHIP))
			extra[n++] = e;
	};
	for (int e : kStyleKeys[st])
		add(e);
	add(kStyleSynths[st]);
	for (int e : kStyleCordes[st])  // (SONS4)
		add(e);
	add(kStyleDrones[st]);  // (réanalyse 3)
	for (int e : kStyleOwnPolys[st])  // (v2 moteurs)
		add(e);
	add(kStyleTerrain[st]);  // (lot 0312)
	add(kStyleWinds[st]);    // (lot 0312, souffles)
	add(kStyleBowed[st]);  // (corr melodie, M7)
	if (law >= kDrawLaw2 && ondeTwice2(st)) {  // (corr2 melodie, M3) two places
		add(E_ONDE);
		add(E_ONDE);
	}
	else
		add(kStyleOnde[st]);  // (lot 1412)
	if (law >= kDrawLaw4)
		for (int e : kStyleMoteurs[st])  // (lot 2412 moteurs)
			add(e);
	if (law >= kDrawLaw5 && rareStyle(st))
		add(E_RARE);
	if (law >= kDrawLaw6)
		add(kStyleScanned[st]);  // (lot 2412 moteurs 3)
	if (law >= kDrawLaw8 && rareStyle(st))
		add(E_EIGHTY);
	if (law >= kDrawLaw9 && rareStyle(st))
		add(E_DIGITAL);
	int base[3], nb = 0;
	for (int e : kStyleEngines[st])
		if (!(chipOut && e == E_CHIP))
			base[nb++] = e;
	if (n == 0)
		return base[drawn % static_cast<uint32_t>(nb)];
	int k = static_cast<int>(drawn % static_cast<uint32_t>(nb + n));
	return k < nb ? base[k] : extra[k - nb];
}
/// (fusion) True: DRAW of style `st` may give engine `e` (styleEngine()).
inline bool styleDraws(int st, int e, int law = kDrawLawLast) {
	for (uint32_t d = 0; d < 32; d++)
		if (styleEngine(st, d, law) == e)
			return true;
	return false;
}

// --- (v3 POLLEN / SOURCE) the two machines made of CANOPEE ----------------------------------
/// The same surface plays three machines (instruments/Canopee.cpp): CANOPEE,
/// POLLEN (the granular cloud: GRAINS) and SOURCE (the voice: VOCODER, SPEAK,
/// CHOIR, HARMO). What differs: the name, the engines GEN draws and the Engine
/// encoder meets first, the layout KEYS+GEST (the top row of pads = eight held
/// gestures) on a new machine, the touch strip on the engine's own param
/// (POSITION, VOWEL...), Browse opening on their engines' sounds.
enum Variant { VAR_CANOPEE, VAR_POLLEN, VAR_SOURCE, VAR_COUNT };
constexpr const char* kVariantNames[VAR_COUNT] = {"CANOPEE", "POLLEN", "SOURCE"};
/// The engines of a machine, first in the Engine encoder's order (the others follow, as in CANOPEE).
constexpr int kPollenEngines[1] = {E_GRAINS};
constexpr int kSourceEngines[4] = {E_VOCODER, E_SPEAK, E_CHOIR, E_HARMO};
inline int variantEngines(int var, const int*& list) {
	if (var == VAR_POLLEN) {
		list = kPollenEngines;
		return 1;
	}
	if (var == VAR_SOURCE) {
		list = kSourceEngines;
		return 4;
	}
	list = nullptr;
	return 0;
}
/// The Engine encoder of machine `var`: its own engines first (POLLEN, SOURCE), then
/// CANOPEE's INSTRUMENTS by groups (kInstruments; an entry under E_COUNT is that engine).
inline int variantInstrumentTurn(int var, int from, int delta, bool family) {
	const int* own;
	const int n = variantEngines(var, own);
	uint8_t fam[kInstrumentCount];
	for (int i = 0; i < kInstrumentCount; i++)
		fam[i] = static_cast<uint8_t>(kInstruments.fam[i] + 1);
	for (int k = 0; k < n; k++)
		fam[own[k]] = 0;
	const core::families::List l{fam, kInstrumentCount, EG_COUNT + 1, nullptr};
	return core::families::turn(l, from < 0 || from >= kInstrumentCount ? 0 : from, delta, family);
}
/// SOURCE's DRAW: the voice of each style (VOCODER, SPEAK, CHOIR, HARMO), weighted by repeats.
constexpr int kSourceStyleEngines[GS_COUNT][4] = {
	{E_CHOIR, E_VOCODER, E_CHOIR, E_HARMO},    // PSYCHILL: the choir, the vowels of the VP-330
	{E_SPEAK, E_VOCODER, E_VOCODER, E_SPEAK},  // FOREST: words in the dark, the robot ((lot 0812I) no HARMO: 10 LU under, held by its crests)
	{E_VOCODER, E_CHOIR, E_SPEAK, E_HARMO},    // DUB: the talk box, the toast
	{E_CHOIR, E_CHOIR, E_VOCODER, E_HARMO},    // AMBIENT: the choir
	{E_VOCODER, E_CHOIR, E_HARMO, E_VOCODER},  // TRANCE: the vocoder pad, the choir
	{E_VOCODER, E_SPEAK, E_HARMO, E_CHOIR},    // GOA: the alien voice
	{E_HARMO, E_CHOIR, E_VOCODER, E_SPEAK},    // DOWNTEMPO: the harmonies
	{E_VOCODER, E_CHOIR, E_HARMO, E_VOCODER},  // PROG
	{E_SPEAK, E_VOCODER, E_SPEAK, E_HARMO},    // TRIBE: the words of the free party
	{E_SPEAK, E_SPEAK, E_VOCODER, E_HARMO},    // TEKNO: the toy, the robot
	{E_SPEAK, E_VOCODER, E_SPEAK, E_SPEAK},    // HARDTEK
	{E_VOCODER, E_SPEAK, E_HARMO, E_VOCODER},  // HARDTECHNO: the dark robot
	{E_SPEAK, E_VOCODER, E_SPEAK, E_HARMO},    // HARDCORE: the chipmunk, the count
	{E_VOCODER, E_HARMO, E_SPEAK, E_CHOIR},    // FULL-ON
	{E_VOCODER, E_SPEAK, E_SPEAK, E_CHOIR},    // DARKPSY: the voices from below ((lot 0812I) no HARMO, as FOREST)
	{E_SPEAK, E_VOCODER, E_HARMO, E_SPEAK},    // HI-TECH: the chopped words
	{E_SPEAK, E_VOCODER, E_SPEAK, E_HARMO},    // (lot 0812F gensons) MENTAL: the words of the free party
	{E_SPEAK, E_SPEAK, E_VOCODER, E_SPEAK},    // ACIDCORE: the count, the chipmunk
	{E_VOCODER, E_SPEAK, E_VOCODER, E_HARMO},  // (lot 1212 styles) TECHNO: the robot
	{E_VOCODER, E_SPEAK, E_CHOIR, E_HARMO},    // FREE: any
	{E_VOCODER, E_SPEAK, E_HARMO, E_VOCODER},  // (corr melodie, M6) HOUSE: the diva cut, the robot
	{E_VOCODER, E_HARMO, E_SPEAK, E_VOCODER},  // FUNK: the talk box
	{E_VOCODER, E_HARMO, E_CHOIR, E_VOCODER},  // DISCO
	{E_HARMO, E_CHOIR, E_HARMO, E_SPEAK},      // JAZZ: the harmonies
	{E_HARMO, E_CHOIR, E_SPEAK, E_HARMO},      // SWING
	{E_HARMO, E_SPEAK, E_CHOIR, E_HARMO},      // LOFI
	{E_CHOIR, E_CHOIR, E_HARMO, E_CHOIR},      // CLASSIC: the choir
	{E_CHOIR, E_SPEAK, E_CHOIR, E_HARMO},      // WORLD
	{E_CHOIR, E_SPEAK, E_HARMO, E_CHOIR},      // AFRO
	{E_CHOIR, E_VOCODER, E_CHOIR, E_HARMO},    // (corr2 melodie, M15) DNB: the liquid choir
	{E_SPEAK, E_VOCODER, E_HARMO, E_SPEAK},    // BREAKS: the cut-up words
};
/// CHOIR's own GEN styles (choir::Engine::Style) for each style of SOURCE.
constexpr int kSourceChoirStyle[GS_COUNT] = {2, 1, 0, 2, 0, 6, 0, 0, 5, 5, 5, 1, 5, 6, 1, 5, 5, 5, 1, 0,
                                             3, 0, 0, 3, 0, 3, 2, 1, 0,
                                             3, 0};  // (corr2 melodie, M15) DNB (HUM), BREAKS  // (corr melodie, M6) HOUSE (HUM) .. CLASSIC (ANGELS), WORLD (MONKS)  // (lot 0812F gensons) + MENTAL ACIDCORE; (lot 1212 styles) + TECHNO FREE
/// (lot 0812I, niveaux, a_son 3.4) SOURCE's styles where DRAW never takes the
/// Harmonizer, ENGINES = ALL too: its draws of FOREST and DARKPSY sat at -27 /
/// -28 LUFS (the SPEAK of the same style -18.5), the match held by its crests
/// (+14 dB, trim x peak at the ceiling) and 10 LU short.
constexpr bool sourceNoHarmo(int st) { return st == GS_FOREST || st == GS_DARKPSY; }
/// An engine of machine `var` for DRAW of style `st` (CANOPEE: styleEngine()).
inline int variantStyleEngine(int var, int st, uint32_t drawn, int law = kDrawLaw1) {
	if (var == VAR_POLLEN)
		return E_GRAINS;
	if (var == VAR_SOURCE)
		return kSourceStyleEngines[st % GS_COUNT][drawn % 4u];
	return styleEngine(st, drawn, law);
}
constexpr float kStyleCommonLo[GS_COUNT][C_COUNT] = {
	{0.35f, 0.10f, 0.10f, 0.30f, 0.40f, 0.50f, 0.50f, 0.10f}, {0.30f, 0.15f, 0.40f, 0.00f, 0.20f, 0.00f, 0.15f, 0.10f},
	{0.30f, 0.10f, 0.20f, 0.00f, 0.30f, 0.30f, 0.30f, 0.10f}, {0.30f, 0.00f, 0.00f, 0.40f, 0.50f, 0.60f, 0.60f, 0.05f},
	{0.50f, 0.20f, 0.30f, 0.00f, 0.30f, 0.40f, 0.20f, 0.20f}, {0.40f, 0.30f, 0.30f, 0.00f, 0.30f, 0.30f, 0.30f, 0.40f},
	{0.50f, 0.00f, 0.20f, 0.00f, 0.40f, 0.00f, 0.40f, 0.10f}, {0.35f, 0.10f, 0.40f, 0.05f, 0.30f, 0.50f, 0.20f, 0.10f},
	// (v2 styles melo) Cutoff, Reso, Env Amt, Attack, Decay, Sustain, Release, LFO: short, bright stabs
	{0.45f, 0.20f, 0.40f, 0.00f, 0.20f, 0.10f, 0.10f, 0.10f}, {0.40f, 0.20f, 0.45f, 0.00f, 0.15f, 0.00f, 0.10f, 0.10f},  // TRIBE, TEKNO
	{0.50f, 0.25f, 0.50f, 0.00f, 0.25f, 0.15f, 0.10f, 0.20f}, {0.35f, 0.25f, 0.40f, 0.00f, 0.30f, 0.30f, 0.15f, 0.10f},  // HARDTEK, HARDTECHNO
	{0.55f, 0.15f, 0.30f, 0.00f, 0.30f, 0.40f, 0.15f, 0.30f}, {0.45f, 0.25f, 0.40f, 0.00f, 0.20f, 0.20f, 0.10f, 0.20f},  // HARDCORE, FULL-ON
	{0.25f, 0.30f, 0.40f, 0.00f, 0.15f, 0.00f, 0.15f, 0.30f}, {0.50f, 0.30f, 0.50f, 0.00f, 0.20f, 0.15f, 0.10f, 0.30f},  // DARKPSY, HI-TECH
	{0.40f, 0.25f, 0.45f, 0.00f, 0.15f, 0.00f, 0.10f, 0.10f}, {0.50f, 0.25f, 0.50f, 0.00f, 0.20f, 0.10f, 0.10f, 0.20f},  // (lot 0812F gensons) MENTAL, ACIDCORE
	{0.35f, 0.15f, 0.35f, 0.00f, 0.20f, 0.10f, 0.20f, 0.10f}, {0.15f, 0.00f, 0.00f, 0.00f, 0.10f, 0.00f, 0.05f, 0.00f},  // (lot 1212 styles) TECHNO, FREE (all of the range)
	// (corr melodie, M6) HOUSE, FUNK, DISCO, JAZZ, SWING, LOFI, CLASSIC, WORLD, AFRO
	{0.40f, 0.15f, 0.30f, 0.00f, 0.25f, 0.20f, 0.20f, 0.10f}, {0.45f, 0.20f, 0.45f, 0.00f, 0.15f, 0.00f, 0.10f, 0.10f},
	{0.45f, 0.10f, 0.20f, 0.05f, 0.40f, 0.50f, 0.30f, 0.10f}, {0.35f, 0.05f, 0.20f, 0.00f, 0.35f, 0.30f, 0.30f, 0.05f},
	{0.40f, 0.10f, 0.30f, 0.00f, 0.25f, 0.30f, 0.20f, 0.10f}, {0.25f, 0.05f, 0.10f, 0.00f, 0.35f, 0.30f, 0.35f, 0.05f},
	{0.35f, 0.00f, 0.00f, 0.30f, 0.50f, 0.60f, 0.50f, 0.05f}, {0.35f, 0.10f, 0.25f, 0.00f, 0.30f, 0.10f, 0.30f, 0.10f},
	{0.40f, 0.10f, 0.30f, 0.00f, 0.25f, 0.20f, 0.20f, 0.10f},
	{0.25f, 0.05f, 0.10f, 0.05f, 0.40f, 0.40f, 0.40f, 0.05f}, {0.40f, 0.20f, 0.40f, 0.00f, 0.15f, 0.05f, 0.10f, 0.10f},  // (corr2 melodie, M15) DNB, BREAKS
};
constexpr float kStyleCommonHi[GS_COUNT][C_COUNT] = {
	{0.65f, 0.40f, 0.40f, 0.70f, 0.80f, 0.90f, 0.85f, 0.40f}, {0.60f, 0.50f, 0.80f, 0.05f, 0.45f, 0.20f, 0.40f, 0.50f},
	{0.55f, 0.35f, 0.50f, 0.10f, 0.60f, 0.60f, 0.60f, 0.30f}, {0.70f, 0.25f, 0.30f, 0.85f, 0.90f, 1.00f, 0.95f, 0.30f},
	{0.85f, 0.55f, 0.60f, 0.10f, 0.60f, 0.80f, 0.50f, 0.60f}, {0.80f, 0.70f, 0.70f, 0.30f, 0.70f, 0.70f, 0.70f, 0.80f},
	{0.90f, 0.30f, 0.50f, 0.05f, 0.75f, 0.30f, 0.75f, 0.30f}, {0.65f, 0.40f, 0.75f, 0.25f, 0.60f, 0.80f, 0.50f, 0.40f},
	{0.80f, 0.50f, 0.80f, 0.05f, 0.45f, 0.50f, 0.35f, 0.40f}, {0.75f, 0.55f, 0.85f, 0.05f, 0.40f, 0.30f, 0.30f, 0.40f},  // TRIBE, TEKNO
	{0.85f, 0.60f, 0.90f, 0.05f, 0.50f, 0.45f, 0.30f, 0.60f}, {0.65f, 0.60f, 0.80f, 0.05f, 0.55f, 0.60f, 0.35f, 0.40f},  // HARDTEK, HARDTECHNO
	{0.90f, 0.45f, 0.70f, 0.05f, 0.60f, 0.80f, 0.40f, 0.70f}, {0.80f, 0.60f, 0.80f, 0.05f, 0.45f, 0.50f, 0.30f, 0.50f},  // HARDCORE, FULL-ON
	{0.60f, 0.70f, 0.85f, 0.05f, 0.40f, 0.30f, 0.40f, 0.70f}, {0.90f, 0.70f, 0.95f, 0.05f, 0.40f, 0.40f, 0.25f, 0.70f},  // DARKPSY, HI-TECH
	{0.75f, 0.60f, 0.85f, 0.05f, 0.40f, 0.30f, 0.30f, 0.40f}, {0.85f, 0.60f, 0.90f, 0.05f, 0.45f, 0.40f, 0.30f, 0.60f},  // (lot 0812F gensons) MENTAL, ACIDCORE
	{0.70f, 0.50f, 0.75f, 0.05f, 0.50f, 0.40f, 0.50f, 0.40f}, {0.95f, 0.75f, 0.95f, 0.60f, 0.90f, 1.00f, 0.90f, 0.80f},  // (lot 1212 styles) TECHNO, FREE
	// (corr melodie, M6) HOUSE, FUNK, DISCO, JAZZ, SWING, LOFI, CLASSIC, WORLD, AFRO
	{0.70f, 0.40f, 0.60f, 0.05f, 0.50f, 0.50f, 0.45f, 0.30f}, {0.80f, 0.50f, 0.80f, 0.05f, 0.40f, 0.30f, 0.30f, 0.30f},
	{0.80f, 0.35f, 0.50f, 0.25f, 0.70f, 0.90f, 0.60f, 0.40f}, {0.65f, 0.30f, 0.45f, 0.10f, 0.70f, 0.70f, 0.60f, 0.30f},
	{0.75f, 0.40f, 0.60f, 0.10f, 0.55f, 0.70f, 0.45f, 0.30f}, {0.50f, 0.25f, 0.35f, 0.10f, 0.70f, 0.70f, 0.70f, 0.30f},
	{0.70f, 0.25f, 0.30f, 0.75f, 0.90f, 1.00f, 0.90f, 0.30f}, {0.70f, 0.40f, 0.60f, 0.20f, 0.70f, 0.50f, 0.70f, 0.40f},
	{0.75f, 0.40f, 0.65f, 0.05f, 0.55f, 0.50f, 0.45f, 0.30f},
	{0.55f, 0.25f, 0.35f, 0.20f, 0.75f, 0.75f, 0.75f, 0.30f}, {0.70f, 0.40f, 0.65f, 0.05f, 0.40f, 0.35f, 0.35f, 0.30f},  // (corr2 melodie, M15) DNB, BREAKS
};
enum GenTarget { GT_NOTES, GT_SOUND, GT_ALL, GT_COUNT };
constexpr const char* kGenTargetNames[GT_COUNT] = {"NOTES", "SOUND", "ALL"};
/// PAS 1/6 at the Push: Style and Mutate went to GEN (the panel's editor keeps kSeqLabels).
// (dekel vue) Encoder 8 "View" (SIMPLE / EXPERT) is gone: every CANOPEE is EXPERT.
constexpr const char* kSeqPushLabels[8] = {"Length", "Step", "Gate", "Play", "Lines", "S2 Len", "S1 Line", ""};  // (2026-12-10) S1 Line: CHORDS / MELODY
/// (ultime) The category a style's GEN of SOUND draws from (the chords of the
/// style; SON 2's own line: a bass or a pluck).
constexpr int kStyleCategory[GS_COUNT] = {CAT_PAD, CAT_PLUCK, CAT_KEYS, CAT_STRINGS, CAT_LEAD, CAT_TEXTURE, CAT_BELL, CAT_BRASS,
                                          // (v2 styles melo) the stabs are brass or plucks, the hoover a lead, the dark ones textures
                                          CAT_BRASS, CAT_PLUCK, CAT_BRASS, CAT_PAD, CAT_LEAD, CAT_LEAD, CAT_TEXTURE, CAT_PLUCK,
                                          CAT_PLUCK, CAT_BRASS,  // (lot 0812F gensons) MENTAL (the stab), ACIDCORE
                                          CAT_KEYS, CAT_TEXTURE,  // (lot 1212 styles) TECHNO (the chord), FREE
                                          // (corr melodie, M6) HOUSE, FUNK, DISCO, JAZZ, SWING, LOFI, CLASSIC, WORLD, AFRO
                                          CAT_KEYS, CAT_KEYS, CAT_STRINGS, CAT_KEYS, CAT_BRASS, CAT_KEYS, CAT_STRINGS, CAT_PLUCK, CAT_KEYS,
                                          CAT_PAD, CAT_KEYS};  // (corr2 melodie, M15) DNB, BREAKS
// (corr2 melodie, M15) every table of the styles has its last line (a missing one reads 0: an engine)
static_assert(kStyleEngines[GS_COUNT - 1][1] == E_PROPHET5 && kStyleKeys[GS_COUNT - 1][0] == E_ORGAN && kStyleSynths[GS_COUNT - 1] == -1 &&
                  kStyleCordes[GS_COUNT - 1][0] == -1 && kStyleDrones[GS_COUNT - 1] == -1 && kStyleOwnPolys[GS_COUNT - 1][0] == -1 &&
                  kStyleTerrain[GS_COUNT - 1] == -1 && kStyleWinds[GS_COUNT - 1] == -1 && kStyleBowed[GS_COUNT - 1] == -1 && kStyleMoteurs[GS_COUNT - 1][0] == E_TX81Z &&
                  kGenreTimbres2[GS_COUNT - 1][0] == -1 && kSourceStyleEngines[GS_COUNT - 1][0] == E_SPEAK && kStyleCategory[GS_COUNT - 1] == CAT_KEYS &&
                  kStyleCommonHi[GS_COUNT - 1][0] > 0.f && kStyleCommonLo[GS_COUNT - 1][0] > 0.f,
              "the styles' tables: one line per style");
/// (2026-12-01, GEN = Browse) The GEN style of a sound of the library, -1 =
/// none (GEN's stays). CANOPEE: by its synthesizer where a style is made of
/// it, else by its category (kStyleCategory the other way round, the eight
/// styles of page 1). POLLEN's clouds and SOURCE's voices: by their name
/// (their place in kFactory), else SOURCE's engine.
inline int itemGenStyle(int var, const LibraryItem& it) {
	if (var == VAR_POLLEN && it.machine == E_GRAINS) {
		constexpr int kCloud[8] = {GS_AMBIENT, GS_PSYCHILL, GS_DOWNTEMPO, GS_AMBIENT, GS_HITECH, GS_FOREST, GS_DARKPSY, GS_TEKNO};
		return it.index >= 0 && it.index < 8 ? kCloud[it.index] : -1;
	}
	if (var == VAR_SOURCE)
		switch (it.machine) {
			case E_SPEAK: return it.index == 4 ? GS_TRIBE : it.index == 5 ? GS_DARKPSY : GS_TEKNO;  // Acid Talk, Psy Whisper
			case E_VOCODER: return it.index == 4 ? GS_GOA : it.index == 6 ? GS_DUB : GS_TRANCE;      // Psy Robot, Talk Box
			case E_HARMO: return it.index == 1 ? GS_TEKNO : GS_DOWNTEMPO;                            // Tekno Chorus
			case E_CHOIR: return GS_AMBIENT;
			default: break;
		}
	const int m = it.machine, cat = it.category;
	if (m == E_HOOVER)
		return GS_HARDCORE;
	if (m == E_VIRUS && cat == CAT_LEAD)
		return GS_FULLON;
	if (m == E_PPG && (cat == CAT_LEAD || cat == CAT_TEXTURE))
		return GS_DARKPSY;
	if (m == E_DX7 && (cat == CAT_PLUCK || cat == CAT_FX))
		return GS_HITECH;
	if (m == E_POLYSIX && cat == CAT_BRASS)
		return GS_TEKNO;
	if (m == E_JUPITER8 && cat == CAT_BRASS)
		return GS_TRIBE;
	switch (cat) {
		case CAT_PAD: return GS_PSYCHILL;
		case CAT_STRINGS: return GS_AMBIENT;
		case CAT_LEAD: return GS_TRANCE;
		case CAT_KEYS: return GS_DUB;
		case CAT_PLUCK: return GS_FOREST;
		case CAT_BELL: return GS_DOWNTEMPO;
		case CAT_BRASS: return GS_PROG;
		case CAT_TEXTURE: return GS_GOA;
		default: return -1;  // BASS, FX: no style of their own
	}
}
/// (ultime) Shift + New + row 2 with ALL first (the rule of every machine:
/// ALL, then the notes, the rhythm, the fill, the rest); a patch of before
/// keeps CHORDS RHYTHM VOICING FILL (mutKindOfColumn).
constexpr int kMutRowAll[5] = {MUT_ALL, MUT_CHORDS, MUT_RHYTHM, MUT_FILL, MUT_VOICING};
constexpr int mutKindOfPad(int col, bool allFirst) {
	return allFirst ? (col >= 0 && col < 5 ? kMutRowAll[col] : -1) : mutKindOfColumn(col);
}
/// (2026-11-05, sound batch) FX 4/5 SEND/DUCK: the sound's SEND A / SEND B to
/// Push Core's shared reverb / echo, then its Duck in detail (Canopee::kSendDuckNames).
// (final) The last sub-page of FX: Shift + Device from FX 1 = SEND/DUCK (two presses, five before).
constexpr int kFxSendSub = 5;  // (v1 coherence) 6/6 (was 5/5): SENDS A-D before it
/// (v1 coherence) FX 5/6 SENDS A-D: the sound's four sends to Core's buses (A B as on SEND/DUCK, C D).
constexpr int kFxSendsSub = 4;
// (2026-11-05, son) FX five: 5/5 ECHO+RVB, the detail of the sound's echo
// (1-4: HiCut, LoCut, Ping) and reverb (5-8: Pre, Damp), after the inserts and SEND/DUCK.
constexpr int kFxDetailSub = 3;  // (final) before SEND/DUCK
/// PAS 3/4 CLIP (2026-11-04): the row of Clip with no step held, an encoder
/// each: LINE (UPPER's / LOWER's, a line per layer: PAGE < > before), LEN,
/// REST, TIE (step record), OCT. PAS 4/4 STEP: the attributes of the step held.
constexpr int kPasClip = 3, kPasStep = 4;  // (ultime) one further: PAS 2 is GEN
/// PAS 5/5 CHAIN (2026-11-04): the scene that follows the scene playing, after
/// how many passes (core/SceneChain.hpp).
constexpr int kPasChain = 5;  // (ultime) one further: PAS 2 is GEN
// (2026-12-10) Encoders 5-8 of PAS 6/6 CHAIN: AUTO, what plays the line by itself
// (GEN IN / MUTATE IN on the bar or at once, auto-MUTATE every n rounds, its
// chance, ANCHOR or DRIFT). Not of a scene: of the machine (saved with the patch).
// (2026-12-10) Encoders 3-4: the LEASH of DRIFT (core/DriftLeash.hpp): Leash
// (OFF, 25 ... 80 %: a DRIFT further from home is drawn again from home) and
// Home (OFF, 4 ... 32: after that many DRIFTs, home exactly). The machine's.
constexpr const char* kChainLabels[8] = {"Next", "Times", "Leash", "Home", "Trig", "Every", "Chance", "Mode"};
enum TrigMode { TRIG_BAR, TRIG_NOW, TRIG_COUNT };
constexpr const char* kTrigNames[TRIG_COUNT] = {"BAR", "NOW"};
constexpr int kAutoEveryCount = 6;
constexpr int kAutoEvery[kAutoEveryCount] = {0, 1, 2, 4, 8, 16};  // rounds of the sequence, 0 = OFF
constexpr const char* kAutoEveryNames[kAutoEveryCount] = {"OFF", "1", "2", "4", "8", "16"};
enum AutoMode { AM_ANCHOR, AM_DRIFT, AM_COUNT };
constexpr const char* kAutoModeNames[AM_COUNT] = {"ANCHOR", "DRIFT"};
constexpr const char* kClipLabels[8] = {"LINE", "LEN", "REST", "TIE", "OCT", "", "", ""};
/// The tab of the Device page `name` of engine `e`, by hand for the thirteen
/// (what the name of the page says: the oscillators and the mixer in SOURCE,
/// the filter in FILTRE, the envelopes and the amplifier in AMPLI, the engine's
/// own effects in FX, its LFO, modulations, bender and wheels in MOD); -1 = on
/// +ENGINE only (its master, its arpeggiator, its keys, its system).
inline int enginePageTab(int e, const char* name) {
	struct Row {
		int8_t e;
		const char* name;
		int8_t tab;
	};
	constexpr int8_t S = core::TAB_SOURCE, F = core::TAB_FILTRE, A = core::TAB_AMPLI, X = core::TAB_FX, M = core::TAB_MOD, N = -1;
	static const Row kRows[] = {
		{E_BOWED, "BOW", S}, {E_BOWED, "STRING", S}, {E_BOWED, "PLAYER", M}, {E_BOWED, "SECTION", S},  // (SONS3)
		{E_WINDS, "MOUTH", S}, {E_WINDS, "PLAYER", M}, {E_WINDS, "BORE", F},
		{E_JUNO, "LFO+DCO", S}, {E_JUNO, "HPF+VCF", F}, {E_JUNO, "VCA+ENV", A}, {E_JUNO, "PERFORM", M},
		{E_PROPHET5, "OSC A+MIX", S}, {E_PROPHET5, "OSC B", S}, {E_PROPHET5, "FILTER", F}, {E_PROPHET5, "AMPLIFIER", A},
		{E_PROPHET5, "MOD SOURCE", M}, {E_PROPHET5, "MOD DEST", M}, {E_PROPHET5, "MASTER", N},
		{E_JUPITER8, "VCO", S}, {E_JUPITER8, "MOD+MIX", S}, {E_JUPITER8, "VCF", F}, {E_JUPITER8, "ENVELOPES", A},
		{E_JUPITER8, "ENV+LFO", M}, {E_JUPITER8, "ASSIGN+ARP", N}, {E_JUPITER8, "BENDER", M}, {E_JUPITER8, "PERF+RACK", N},
		{E_PPG, "WAVES+VCF", S}, {E_PPG, "ENVELOPES", A}, {E_PPG, "LFO+ENV 3", M}, {E_PPG, "KEYB+MOD", M},
		{E_PPG, "PITCH+KEYS", M}, {E_PPG, "TOUCH+VEL", M}, {E_PPG, "SEMIT", S}, {E_PPG, "TUNE+LCD", N},
		{E_DX7, "OPERATOR", S}, {E_DX7, "OP EG+SENS", A}, {E_DX7, "OP SCALING", S}, {E_DX7, "LFO", M},
		{E_DX7, "PITCH EG", M}, {E_DX7, "VOICE", S}, {E_DX7, "WHEEL+FOOT", M}, {E_DX7, "BRTH+AFTER", M},
		{E_POLYSIX, "VCO+MG", S}, {E_POLYSIX, "VCF+VCA", F}, {E_POLYSIX, "EG+FX", A}, {E_POLYSIX, "ARP+OUT", N},
		{E_VIRUS, "OSC", S}, {E_VIRUS, "MIXER", S}, {E_VIRUS, "FILTER", F}, {E_VIRUS, "FLT ENV", F}, {E_VIRUS, "AMP", A},
		{E_VIRUS, "FILTER 2", F}, {E_VIRUS, "OSC MENU", S}, {E_VIRUS, "OSC3+KEYS", S}, {E_VIRUS, "LFO 1", M}, {E_VIRUS, "LFO 2", M},
		{E_VIRUS, "VEL+WHEEL", M},
		{E_JP8000, "OSC 1+MIX", S}, {E_JP8000, "OSC2+PITCH", S}, {E_JP8000, "FILTER", F}, {E_JP8000, "ENVELOPES", A},
		{E_JP8000, "AMP+LFO 1", A}, {E_JP8000, "LFO 2+KEYS", M}, {E_JP8000, "EFFECTS", X}, {E_JP8000, "ARP+VOLUME", N},
		{E_JP8000, "CONTROLLER", M},
		{E_CZ101, "ENV RATES", A}, {E_CZ101, "ENV LEVELS", A}, {E_CZ101, "LINE", S}, {E_CZ101, "TONE", S},
		{E_CZ101, "VIB+WAVE", S}, {E_CZ101, "EFFECT", N}, {E_CZ101, "VELOCITY", M},
		{E_PS3100, "FILTER+ENV", F}, {E_PS3100, "RESO+AM", F}, {E_PS3100, "SIGNAL GEN", S}, {E_PS3100, "MODULATION", M},
		{E_PS3100, "MG1+SH+GEG", M}, {E_PS3100, "GEG+VCA+VP", A}, {E_PS3100, "VOLUME+CTL", A}, {E_PS3100, "TEMPER C-G", S},
		{E_PS3100, "G#-B+DRIFT", S},
		{E_MONOPOLY, "VCF", F}, {E_MONOPOLY, "VCA+LEVELS", A}, {E_MONOPOLY, "VCO", S}, {E_MONOPOLY, "TUNING", S},
		{E_MONOPOLY, "EFFECTS+PW", S}, {E_MONOPOLY, "MG+WHEELS", M}, {E_MONOPOLY, "KEYS+ARP", N}, {E_MONOPOLY, "WHEELS+OUT", N},
		{E_NORDLEAD, "OSC", S}, {E_NORDLEAD, "FILTER", F}, {E_NORDLEAD, "ENVELOPES", A}, {E_NORDLEAD, "MODENV+LFO", M},
		{E_NORDLEAD, "LFO2+VOICE", M}, {E_NORDLEAD, "PERFORM", N}, {E_NORDLEAD, "MORPH OSC", M}, {E_NORDLEAD, "MORPH ENV", M},
		{E_NORDLEAD, "MORPH MOD", M}, {E_NORDLEAD, "SYSTEM", N},
		// (2026-11-17, SONS2) CANOPEE's keyboards.
		{E_TINE, "TINE+PICK", S}, {E_TINE, "HAMMER+DMP", A}, {E_TINE, "AMP", X}, {E_TINE, "TREMOLO", M},
		{E_REED, "REED+PICK", S}, {E_REED, "HAMMER+DMP", A}, {E_REED, "AMP", X}, {E_REED, "TREMOLO", M},
		{E_ORGAN, "DRAWBARS", S}, {E_ORGAN, "PERC+VIB", S}, {E_ORGAN, "PREAMP", A},
		{E_CHOIR, "MOUTH", S}, {E_CHOIR, "SINGERS", S}, {E_CHOIR, "ENVELOPE", A},  // (SONS2 voix)
		// (2026-11-17, SONS3) CANOPEE's own synthesizers.
		{E_CHIP, "CHANNEL", S}, {E_CHIP, "ARP+VIB", M}, {E_CHIP, "VOLUME", A}, {E_CHIP, "CONVERTER", X},
		{E_HOOVER, "SAWS", S}, {E_HOOVER, "FILTER", F}, {E_HOOVER, "ENVELOPE", A}, {E_HOOVER, "DIVE+GLIDE", M}, {E_HOOVER, "CHORUS", X},
		// (2026-11-18, SONS4) the piano, the plucked strings, the mallets.
		{E_PIANO, "HAMMER", S}, {E_PIANO, "STRINGS", S}, {E_PIANO, "DAMPERS", A}, {E_PIANO, "BOARD", X},
		{E_PLUCK, "PLUCK", S}, {E_PLUCK, "STRING", S}, {E_PLUCK, "HAND", M}, {E_PLUCK, "BODY", X},
		{E_MALLET, "MALLET", S}, {E_MALLET, "BAR", S}, {E_MALLET, "DAMPERS", A}, {E_MALLET, "MOTOR", M},
		{E_DRONES, "REEDS", S}, {E_DRONES, "MOUTH", S}, {E_DRONES, "BELLOWS", A},  // (réanalyse 3)
		// (2026-11-23, lot v2 moteurs) the polysynths of the house.
		{E_VECTOR, "SOURCES", S}, {E_VECTOR, "VECTOR", M}, {E_VECTOR, "FILTER", F}, {E_VECTOR, "AMP", A},
		{E_ADDITIVE, "SPECTRUM", S}, {E_ADDITIVE, "MOTION", M}, {E_ADDITIVE, "AMP", A},
		{E_POLYSEM, "VCO", S}, {E_POLYSEM, "VCF", F}, {E_POLYSEM, "ENVELOPES", A}, {E_POLYSEM, "VOICES", A},
		{E_CS80, "LAYER I", S}, {E_CS80, "LAYER II", S}, {E_CS80, "FILTER EG", F}, {E_CS80, "AMP EG", A}, {E_CS80, "TOUCH", M},
		{E_CS80, "LAYERS+", S}, {E_CS80, "II ENV", A}, {E_CS80, "RING+TREM", M}, {E_CS80, "SUB OSC", M},  // (lot 0312)
		// (v3 POLLEN / SOURCE)
		{E_GRAINS, "CLOUD", S}, {E_GRAINS, "SOURCE", S}, {E_GRAINS, "GRAIN", F}, {E_GRAINS, "AMP", A},
		{E_VOCODER, "VOCODER", S}, {E_VOCODER, "BANK", F}, {E_VOCODER, "CARRIER", S}, {E_VOCODER, "AMP", A},
		{E_SPEAK, "WORDS", S}, {E_SPEAK, "VOICE", S}, {E_SPEAK, "TOY", F},
		{E_HARMO, "HARMONY", S}, {E_HARMO, "INPUT", S}, {E_HARMO, "AMP", A},
		{E_GRAINS, "STRETCH", S},  // (lot 0312) POLLEN's STRETCH mode
		{E_TERRAIN, "ORBIT", S}, {E_TERRAIN, "TERRAIN", S}, {E_TERRAIN, "AMP", A},  // (lot 0312)
		// (lot 1412) ONDE
		{E_ONDE, "OSC 1", S}, {E_ONDE, "OSC 1 UNI", S}, {E_ONDE, "OSC 2", S}, {E_ONDE, "OSC 2 UNI", S}, {E_ONDE, "OSC 3", S},
		{E_ONDE, "OSC 3 UNI", S}, {E_ONDE, "FOLD", S}, {E_ONDE, "SUB NOISE", S}, {E_ONDE, "FILTER 1", F}, {E_ONDE, "FILTER 2", F}, {E_ONDE, "ENV 1 2", A},
		{E_ONDE, "ENV 3", A}, {E_ONDE, "VLFO 1 2", M}, {E_ONDE, "VLFO 3 4", M}, {E_ONDE, "MOD", M}, {E_ONDE, "MATRIX", M},
		// (lot 2412 moteurs)
		{E_TX81Z, "FM", S}, {E_TX81Z, "WAVES", S}, {E_TX81Z, "MOD", M}, {E_TX81Z, "AMP", A},
		{E_FARFISA, "TABS", S}, {E_FARFISA, "BOOST+VIB", S}, {E_FARFISA, "PREAMP", A},
		// (2026-12-25) its first page has the name of the instrument MODEL gives
		{E_RARE, "FORMANT", S}, {E_RARE, "CROSS PW", S}, {E_RARE, "NOVA", S}, {E_RARE, "ONDIO", S}, {E_RARE, "VAL TONE", S},
		{E_RARE, "ADD 8BIT", S}, {E_RARE, "VOX HUM", S}, {E_RARE, "ENSEMBLE", S}, {E_RARE, "STYLO", S}, {E_RARE, "OPTI", S}, {E_RARE, "FILTER", F}, {E_RARE, "AMP", A}, {E_RARE, "MOD", M},
		{E_SCANNED, "STRING", S}, {E_SCANNED, "MOTION", M}, {E_SCANNED, "AMP", A},  // (lot 2412 moteurs 3)
		// (2026-12-25, moteurs 4) its first page has the name of the instrument MODEL gives
		{E_EIGHTY, "LINEAR", S}, {E_EIGHTY, "HOUSE", S}, {E_EIGHTY, "HYBRID", S}, {E_EIGHTY, "MEMORY", S}, {E_EIGHTY, "WAVE SEQ", S}, {E_EIGHTY, "TRIDENT", S}, {E_EIGHTY, "OMNI", S}, {E_EIGHTY, "GRUNGE", S}, {E_EIGHTY, "PARTIALS", S},
		{E_EIGHTY, "FILTER", F}, {E_EIGHTY, "AMP", A}, {E_EIGHTY, "MOD", M},
		// (2026-12-25, moteurs 5) the same
		{E_DIGITAL, "FM DAC", S}, {E_DIGITAL, "TRACKER", S}, {E_DIGITAL, "RASP", S}, {E_DIGITAL, "BUZZER", S}, {E_DIGITAL, "WAVE RAM", S},
		{E_DIGITAL, "1 BIT", S}, {E_DIGITAL, "GENDY", S}, {E_DIGITAL, "CHAIN", S}, {E_DIGITAL, "FILTER", F}, {E_DIGITAL, "AMP", A}, {E_DIGITAL, "MOD", M},
	};
	if (!name)
		return -1;
	for (const Row& r : kRows)
		if (r.e == e && !std::strcmp(r.name, name))
			return r.tab;
	// (lot 7) The envelopes CANOPEE brings behind AMPLI (EnvPages.hpp).
	static const char* const kEnvelopes[] = {"AMP ENV", "FILTER ENV", "PITCH ENV", "MOD ENV", "SPECT ENV", "LAYER2 ENV", "OP RATES", "OP LEVELS"};
	for (const char* n : kEnvelopes)
		if (!std::strncmp(n, name, std::strlen(n)))  // "MOD ENV 3"
			return A;
	// A page of no row (the JP-8000 changes its pages with its waves): by its name.
	auto has = [name](const char* w) { return std::strstr(name, w) != nullptr; };
	if (has("FILT") || has("VCF"))
		return core::TAB_FILTRE;
	if (has("ENV") || has("AMP") || has("VCA"))
		return core::TAB_AMPLI;
	if (has("OSC") || has("VCO") || has("DCO") || has("WAVE") || has("MIX"))
		return core::TAB_SOURCE;
	if (has("EFFECT"))
		return core::TAB_FX;
	if (has("LFO") || has("MOD") || has("BEND") || has("WHEEL") || has("CONTROL"))
		return core::TAB_MOD;
	return -1;
}

/// (lot 7) The pages of map `m` of engine `e` dealt to the tabs, in their order:
/// visit(k, tab, rank), k = 1.., rank = 0.. in that tab; "+" takes what no tab does.
template <class Visit>
inline void dealEnginePages(int e, const core::DeviceMap& m, Visit visit) {
	int n[core::TAB_COUNT] = {};
	for (int k = 1; k <= m.count && k < kMaxEnginePages; k++) {
		int t = enginePageTab(e, m.pages[k - 1].name);
		// (r1, D10) The engine's own effects (the JP-8000's EFFECTS) stay on
		// "+" only: FX's last sub-page is SEND/DUCK with every engine.
		if (t < 0 || t >= core::TAB_PLUS || t == core::TAB_FX || n[t] + kBasePages[t] >= kMaxEnginePages)
			t = core::TAB_PLUS;  // (corr2 onde, O7) no tab took it: "+"
		if (t == core::TAB_PLUS && n[t] + 1 >= kMaxEnginePages)
			continue;
		visit(k, t, n[t]);
		n[t]++;
	}
}
/// (lot 7) The engine page behind AMPLI's sub-page `sub` (1.. after the main one) of `h`, 0 = none; how many it has.
inline int envPageAt(const Host& h, int sub) {
	int at = 0;
	dealEnginePages(h.engine, h.shownPages(), [&](int k, int tab, int rank) {
		if (tab == core::TAB_AMPLI && rank == sub - 1)
			at = k;
	});
	return at;
}
inline int envPageCount(const Host& h) {
	int n = 0;
	dealEnginePages(h.engine, h.shownPages(), [&](int, int tab, int) { n += tab == core::TAB_AMPLI ? 1 : 0; });
	return n;
}

// Automation targets (Instrument::autoTarget): ids that stay in the patch.
constexpr int kAutoCommon = 10000;    // + layer * 100 + slot
constexpr int kAutoNative = 100000;   // + layer * 20000 + engine * 1000 + param
// (fusion, 18/11) engine * 1000 under layer * 20000 held 20 engines: from 20 on
// (WINDS, PIANO...) they go after the two layers, 140000-179999 (ids of before unchanged).
constexpr int kAutoNativeLo = 20;
// From 40 on (DIGITAL...): 180000 + layer * 10000 + (engine - 40) * 1000 + param, ten engines.
constexpr int kAutoNativeHi = 40;
static_assert(E_COUNT <= kAutoNativeHi + 10, "CANOPEE: more engines than automation ids");
inline int autoNativeId(int l, int e, int p) {
	if (e >= kAutoNativeHi)
		return kAutoNative + 2 * kLayers * 20000 + l * 10000 + (e - kAutoNativeHi) * 1000 + p;
	return e < kAutoNativeLo ? kAutoNative + l * 20000 + e * 1000 + p : kAutoNative + (kLayers + l) * 20000 + (e - kAutoNativeLo) * 1000 + p;
}
inline void autoNativeOf(int id, int& l, int& e, int& p) {
	int r = id - kAutoNative;
	if (r >= 2 * kLayers * 20000) {
		r -= 2 * kLayers * 20000;
		l = r / 10000;
		e = kAutoNativeHi + r % 10000 / 1000;
		p = r % 1000;
		return;
	}
	bool hi = r >= kLayers * 20000;
	if (hi)
		r -= kLayers * 20000;
	l = r / 20000;
	e = r % 20000 / 1000 + (hi ? kAutoNativeLo : 0);
	p = r % 1000;
}
constexpr int kAutoLayer = 200000;    // + layer * 100 + 0..6 the FX of before, 7 Level, 8 Duck
constexpr int kAutoGlobal = 300000;   // + control: 0 Energy, 1 Balance, 2 Split, 3 VelSplit, 4 MORPH (its time), 5 RATE

// Automation of the amounts of MOD 1-4 (Device > MOD 2/3 CV IN, encoders 5-8).
constexpr int kAutoModAmount = 400000;  // + jack 0..3

// --- the assignable jacks (core/ModIn.hpp) ---------------------------------------------
// The tabs as the table of targets lists them: MOD has three sub-pages (1/3 the
// LFO and the wheel, 2/3 CV IN, 3/3 CV OUT), as the surface's own.
// (2026-11-05, son) FX two: 1/2 the sends, 2/2 ECHO+RVB (the surface's FX 4/x).
// (final) FX three: 3/3 the sends A / B (the surface's FX SEND/DUCK, encoders 1-2).
inline constexpr core::TabSet kModTabs = {{1, 1, 1, 3, 3, 2, 1, 1}, "ENGINE"};
/// The sub-page of kModTabs of a sub-page of the surface's tab, -1 = none
/// (FX's inserts), and back.
constexpr int modSubOf(int tab, int sub) {
	return tab == core::TAB_FX ? (sub == 0 ? 0 : sub == kFxDetailSub ? 1 : sub == kFxSendSub ? 2 : -1) : sub;
}
constexpr int devSubOfMod(int tab, int sub) {
	return tab == core::TAB_FX && sub == 1 ? kFxDetailSub
	     : (tab == core::TAB_FX && sub == 2 ? kFxSendSub : (tab == core::TAB_PAS && sub == 1 ? kPasArp : sub));  // (ultime) the arpeggiator is PAS 3
}
/// The elements of a target: UPPER, LOWER, the sound edited ("*": the layer
/// LAYER chose and, on the common page, the snapshot In / Out chose).
constexpr const char* kModElements[3] = {"U", "L", "*"};
/// What the labels show of them (2026-11-04): SON 1, SON 2 ("S1:CUTOFF"); the
/// keys stay "U_" / "L_" (a patch of before keeps its targets).
constexpr const char* kModShown[3] = {"S1", "S2", "*"};
/// What CANOPEE gives a CV OUT by nature, besides ENERGY (the strip, the morph
/// A -> B) and MORPH (a scene gliding in, 0 at rest): no LFO of its own (its
/// engines have theirs: a CV OUT can give their rate as a setting).
enum CvNaturalId { CVN_PITCH, CVN_GATE, CVN_VEL, CVN_PRESS, CVN_ARPGATE, CVN_SEQGATE, CVN_UPENV, CVN_LOENV, CVN_COUNT };
constexpr core::CvNatural kCvNaturals[CVN_COUNT] = {
	{"@PITCH", "PITCH", core::CV_PITCH},       // the last note to the layers, 1 V/oct (0 V = C4)
	{"@GATE", "GATE", core::CV_GATE},          // a note held in the layers
	{"@VEL", "VELOCITY", core::CV_UNI},        // the velocity of the last note
	{"@PRESS", "PRESSURE", core::CV_UNI},      // the hardest pressure
	{"@ARPGATE", "ARP GATE", core::CV_GATE},   // a note of the arpeggio sounding
	{"@SEQGATE", "SEQ GATE", core::CV_GATE},   // a note of the sequence sounding
	{"@UPENV", "S1 ENV", core::CV_UNI},        // how loud UPPER (SON 1) is (a follower of its output)
	{"@LOENV", "S2 ENV", core::CV_UNI},        // how loud LOWER (SON 2 but in MORPH) is
};

/// The params of engine `e` as its "+ENGINE" pages show them, each once: its
/// first page (the names its instrument draws), then its Device pages, an
/// operator of the DX7 six times, an envelope of the CZ-101 for each line and
/// each of DCO / DCW / DCA. `add(param, name, subPage)`.
template <class Add>
void nativeTargets(const Host& h, Add add) {
	bool seen[kMaxParams] = {};
	auto put = [&](int p, const char* name, int sub) {
		if (p < 0 || p >= h.count || p >= kMaxParams || seen[p] || !h.sound(p))
			return;
		seen[p] = true;
		add(p, name, sub);
	};
	{
		core::Canvas cv;
		machine::Context ctx;
		h.render(cv, ctx);
		for (int enc = 0; enc < push::kEncoders; enc++) {
			char name[push::kDisplayColumnWidth + 1];
			std::memcpy(name, cv.lines[1] + push::displayColumnOffset(enc), push::kDisplayColumnWidth);
			name[push::kDisplayColumnWidth] = 0;
			for (int k = push::kDisplayColumnWidth - 1; k >= 0 && name[k] == ' '; k--)
				name[k] = 0;
			const char* nm = name;
			while (*nm == ' ')
				nm++;
			put(h.firstParam(enc), nm[0] ? nm : "Ctl", 0);
		}
	}
	const core::DeviceMap& map = h.allPages();
	for (int pg = 1; pg <= map.count; pg++)
		for (int enc = 0; enc < push::kEncoders; enc++) {
			const core::DeviceControl* dc = map.control(pg, enc);
			if (!dc)
				continue;
			char name[24];
			int id = dc->param;
			if (h.engine == E_DX7 && id >= pushdx7::device::X_OP && id < pushdx7::device::X_END) {
				for (int op = 0; op < 6; op++) {
					std::snprintf(name, sizeof(name), "O%d %s", op + 1, dc->name);
					put(pushdx7::device::paramOf(id, op), name, pg);
				}
			}
			else if (h.engine == E_CZ101 && id >= pushcz101::device::X_ENV && id < pushcz101::device::X_LINE) {
				for (int line = 0; line < 2; line++)
					for (int kind = 0; kind < 3; kind++) {
						std::snprintf(name, sizeof(name), "%d%c %s", line + 1, "OWA"[kind], dc->name);
						put(pushcz101::device::paramOf(id, line, kind), name, pg);
					}
			}
			else if (h.engine == E_CZ101 && id >= pushcz101::device::X_LINE && id < pushcz101::device::X_END) {
				for (int line = 0; line < 2; line++) {
					std::snprintf(name, sizeof(name), "L%d %s", line + 1, dc->name);
					put(pushcz101::device::paramOf(id, line, 0), name, pg);
				}
			}
			else
				put(h.pageParam(id), dc->name, h.livePage(pg));
		}
}

/// What encoder `enc` of flat page `page` of kModTabs turns for element `el`
/// (UPPER, LOWER, the sound edited "*"), as a target of the jacks and a cell
/// of the editor of the panel (editorBuild: its refs are the editor's own,
/// its keys these): false = no target there (a switch of the structure).
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	int tab = kModTabs.tabOf(page), sub = kModTabs.subOf(page);
	char key[24];
	auto layerSet = [&](int k, const char* keyName, const char* name, float lo, float hi, bool stepped) {
		std::snprintf(key, sizeof(key), "%s_%s", kModElements[el], keyName);
		m.set(key, kModShown[el], name, Canopee::modLayerRef(el, k), lo, hi, stepped);
		return true;
	};
	auto common = [&](int slot) {
		char kn[8];
		std::snprintf(kn, sizeof(kn), "C%d", slot);
		return layerSet(slot, kn, kCommonLabels[slot], 0.f, 1.f, false);
	};
	auto fx = [&](int k) {
		char kn[8];
		float lo, hi;
		bool st;
		Canopee::fxRange(k, lo, hi, st);
		std::snprintf(kn, sizeof(kn), "FX%d", k);
		return layerSet(Canopee::mkOfFx(k), kn, Canopee::kFxNames[k], lo, hi, st);
	};
	auto machineSet = [&](int k, const char* keyName, const char* name, float lo, float hi, bool stepped) {
		if (el != 0)
			return false;  // one machine: listed once, without an element
		m.set(keyName, "", name, Canopee::modMachineRef(k), lo, hi, stepped);
		return true;
	};
	switch (tab) {
		case core::TAB_SOURCE:
			if (enc == 5)
				return layerSet(Canopee::MK_OCTAVE, "OCT", "Octave", -3.f, 3.f, true);
			if (enc == 6)
				return layerSet(Canopee::MK_SEMI, "SEMI", "Semi", -12.f, 12.f, true);
			if (enc == 7)
				return layerSet(Canopee::MK_DETUNE, "DETUNE", "Detune", 0.f, 1.f, false);
			return false;
		case core::TAB_FILTRE: return enc < 3 && common(C_CUTOFF + enc);
		case core::TAB_AMPLI:
			if (enc < 4)
				return common(C_ATTACK + enc);
			// 5 Level, 6 InsDose, 7 Pan, 8 Fine (2026-11-05)
			return fx(enc == 4 ? 8 : enc == 5 ? Canopee::kFxInsDose : enc == 6 ? Canopee::kFxPan : Canopee::kFxFine);
		case core::TAB_FX:
			if (sub == 1) {  // (2026-11-05, son) ECHO+RVB
				int k = Canopee::fxDetailOf(enc);
				return k >= 0 && fx(k);
			}
			if (sub == 2) {  // (final) the sends A / B; (v1 fusion) C / D too (SENDS A-D, a sub-page kModTabs does not walk)
				static const int kSends[4] = {Canopee::kFxSendA, Canopee::kFxSendB, Canopee::kFxSendC, Canopee::kFxSendD};
				return enc < 4 && fx(kSends[enc]);
			}
			return fx(enc);
		case core::TAB_MOD: return sub == 0 && enc == 0 && common(C_LFO);
		case core::TAB_PAS:
			if (sub == 0 && enc == 2)
				return machineSet(Canopee::MM_SEQGATE, "SEQ_GATE", "Seq Gate", 0.05f, 1.f, false);
			if (sub == 1 && enc == 3)
				return machineSet(Canopee::MM_ARPGATE, "ARP_GATE", "Arp Gate", 0.05f, 1.f, false);
			return false;
		case core::TAB_MACHINE:
			switch (enc) {
				case 1: return machineSet(Canopee::MM_SPLIT, "SPLIT", "Split", 12.f, 108.f, true);
				case 2: return machineSet(Canopee::MM_VELSPLIT, "VELSPLIT", "VelSplit", 2.f, 127.f, true);
				case 3: return machineSet(Canopee::MM_BALANCE, "BALANCE", "Balance", -1.f, 1.f, false);
				case 4: return machineSet(Canopee::MM_ENERGY, "ENERGY", "SonMorph", 0.f, 1.f, false);  // the key of before, the morph's name (2026-11-05)
				case 7: return fx(8);
				default: return false;
			}
		default: return false;
	}
}

/// What a MOD jack can aim at, and a CV OUT give (core/ModIn.hpp), built once
/// (the first Surface builds it from its hosts, not on the audio thread): the
/// controls of the tabs for UPPER, LOWER and the sound edited ("*"), the
/// machine's own (balance, ENERGY, the split points, the two Gates), then the
/// params of every engine on each layer as their "+ENGINE" pages show them
/// ("U_Juno_6", the key of a lock: such a target moves while that engine
/// plays in that layer). The switches of the structure (the layer, A / B, the
/// engine, its sound, on / off, the layers' mode, the length and step of the
/// sequence, the arpeggiator's mode, rate, octaves and latch, the MORPH time,
/// RATE) are not targets.
inline const core::ModTable& modTable(const Canopee* from = nullptr) {
	static const core::ModTable* table = [from] {
		static core::ModTable t;
		std::unique_ptr<Canopee> own;
		const Canopee* src = from;
		if (!src) {
			own = std::make_unique<Canopee>();
			src = own.get();
		}
		t.build(kModTabs, 3, describeControl);
		// The engines' own params, UPPER then LOWER, engine by engine.
		for (int l = 0; l < kLayers; l++)
			for (int e = 0; e < E_COUNT; e++)
				nativeTargets(src->hostOf(l, e), [&, l, e](int p, const char* ctl, int sub) {
					if (t.count >= core::kModTargetsMax)
						return;
					char key[24], name[24];
					int id = Canopee::nativeLock(l, e, p);
					Canopee::lockKey(id, key, sizeof(key));
					// (instruments) a setting of one instrument says its name: "NOVA Sub", not the host's
					const int model = src->hostOf(l, e).paramModel(p);
					std::snprintf(name, sizeof(name), "%s %s", model < 0 ? kEngines[e].tag : instrumentAt(kInstruments.find(e, model)).tag, ctl);
					core::ModTarget& m = t.t[t.count++];
					m.set(key, kModShown[l], name, id, 0.f, 1.f, src->hostOf(l, e).stepped(p));
					m.tab = static_cast<int8_t>(core::TAB_PLUS);
					m.autoId = core::modAutoId(key);  // (corrmod)
					m.page = static_cast<int16_t>(sub);  // the page of the engine (0 = its first)
				});
		// (2026-11-13, ultime v2_b) The main settings of each layer's insert (core/
		// InsertMod.hpp), after all of the above: "U_INS_FILTER_1" (the lock's key).
		for (int l = 0; l < kLayers; l++) {
			const char pre[3] = {kModElements[l][0], '_', 0};
			core::insertModAdd(t, pre, kModShown[l], Canopee::insLock(l, 0), core::TAB_FX, kModTabs.page(core::TAB_FX, 0));
		}
		// (lot1512 son, 1) FOLD, SYMM, F.ENV of each element, after all of the above (the list of
		// before keeps its order): on FX, the page of the sends ("U_FX21", as describeControl's keys).
		for (int el = 0; el < 3; el++)
			for (int k = Canopee::kFxFold; k <= Canopee::kFxFoldEnv; k++) {
				core::ModTarget m;
				char key[24];
				float lo, hi;
				bool st;
				Canopee::fxRange(k, lo, hi, st);
				std::snprintf(key, sizeof(key), "%s_FX%d", kModElements[el], k);
				m.set(key, kModShown[el], Canopee::kFxNames[k], Canopee::modLayerRef(el, Canopee::mkOfFx(k)), lo, hi, st);
				t.add(m, core::TAB_FX, kModTabs.page(core::TAB_FX, 2));
			}
		// (lot2012 filtres2) The layer's filter of each element (FILTRE's last page), after all of the
		// above: "U_FX24".."U_FX28" (MODEL, CUTOFF, RESO, KEYTRK, ENV).
		for (int el = 0; el < 3; el++)
			for (int k = Canopee::kFxLfModel; k <= Canopee::kFxLfEnv; k++) {
				core::ModTarget m;
				char key[24];
				float lo, hi;
				bool st;
				Canopee::fxRange(k, lo, hi, st);
				std::snprintf(key, sizeof(key), "%s_FX%d", kModElements[el], k);
				m.set(key, kModShown[el], Canopee::kFxNames[k], Canopee::modLayerRef(el, Canopee::mkOfFx(k)), lo, hi, st);
				if (k == Canopee::kFxLfModel) {  // (corrfiltres) a jack of before keeps its span
					m.wideMax = m.max;
					m.max = core::kOwnFiltersOld - 1.f;
				}
				t.add(m, core::TAB_FILTRE, kModTabs.page(core::TAB_FILTRE, 0));
			}
		// (lot 19) The envelope CANOPEE adds to the engines that lack one (Host::addEnv), after all of the
		// above: "+ENGINE" targets, a group an engine (the page after its own).
		for (int l = 0; l < kLayers; l++)
			for (int e = 0; e < E_COUNT; e++) {
				const Host& h = src->hostOf(l, e);
				for (int k = 0; k < kEnvCount; k++) {
					if (k == ENV_SUSTAIN && sustainMoved(e))
						continue;  // (29/12) after all of them: the list of before keeps its order
					core::DeviceControl dc;
					if (!h.envControl(kEnvId + k, dc))
						continue;
					core::ModTarget m;
					char key[24], name[24];
					const int id = Canopee::nativeLock(l, e, dc.param);
					Canopee::lockKey(id, key, sizeof(key));
					std::snprintf(name, sizeof(name), "%s %s", kEngines[e].tag, dc.name);
					m.set(key, kModShown[l], name, id, 0.f, 1.f, false);
					t.add(m, core::TAB_PLUS, 100 + e);
				}
			}
		// (29/12) The envelope of the layer's filter and its DRIVE ("U_FX29".."U_FX31"), and the Sustain of the
		// ORGAN and of BOWED, after all of the above.
		for (int el = 0; el < 3; el++)
			for (int k = Canopee::kFxShAmt; k <= Canopee::kFxDrive; k++) {
				core::ModTarget m;
				char key[24];
				float lo, hi;
				bool st;
				Canopee::fxRange(k, lo, hi, st);
				std::snprintf(key, sizeof(key), "%s_FX%d", kModElements[el], k);
				m.set(key, kModShown[el], Canopee::kFxNames[k], Canopee::modLayerRef(el, Canopee::mkOfFx(k)), lo, hi, st);
				t.add(m, core::TAB_FILTRE, kModTabs.page(core::TAB_FILTRE, 0));
			}
		for (int l = 0; l < kLayers; l++)
			for (int e = 0; e < E_COUNT; e++) {
				core::DeviceControl dc;
				if (!sustainMoved(e) || !src->hostOf(l, e).envControl(kEnvId + ENV_SUSTAIN, dc))
					continue;
				core::ModTarget m;
				char key[24], name[24];
				const int id = Canopee::nativeLock(l, e, dc.param);
				Canopee::lockKey(id, key, sizeof(key));
				std::snprintf(name, sizeof(name), "%s %s", kEngines[e].tag, dc.name);
				m.set(key, kModShown[l], name, id, 0.f, 1.f, false);
				t.add(m, core::TAB_PLUS, 100 + e);
			}
		t.setNaturals(kCvNaturals, CVN_COUNT, false);
		return &t;
	}();
	return *table;
}
/// A target listed among the engines' own params (the "+ENGINE" pages).
inline bool modNative(const core::ModTarget& m) { return Canopee::isNativeRef(m.ref); }  // (fusion) both ranges

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") -------------------
// Its elements are the two layers (UP / LO); the panel's layer is its own (it
// never moves the Push's LAYER). A cell is a ref of the editor's, under
// core::kEditValuesMax (the ModTable's refs are CANOPEE's 20000s): the params of
// the engine each layer edits (its A or B, as In / Out chose), the settings of
// each layer, the machine's. The cells the jacks can aim at keep the ModTable's
// key (the menu "Modulate by MOD n" finds them).
constexpr int kEditNative = 0;                                   // + layer * kMaxParams + param of the engine edited there
constexpr int kEditLayerRefs = 48;  // (2026-11-05) 32 before SEND/DUCK (+8) and the five FX settings of ECHO+RVB (son)
constexpr int kEditLayer = kEditNative + kLayers * kMaxParams;  // + layer * kEditLayerRefs + EditLayerK
/// The settings of a layer, after its eight common controls (0..7, C_*).
enum EditLayerK {
	EL_FX = C_COUNT,                            // + 0..8: the FX tab and Level (Canopee::kFxNames)
	EL_OCTAVE = EL_FX + Canopee::kFxLockCount,  // SOURCE
	EL_SEMI,
	EL_DETUNE,
	EL_EDIT,    // SOURCE, Edit: A / B (In / Out)
	EL_ENGINE,  // SOURCE, Engine
	EL_SOUND,   // SOURCE, Sound: a factory sound of the engine
	EL_ON,      // SOURCE, On
	EL_WHEEL,   // MOD 1/3: the engine's wheel (its Shift + strip)
	EL_PRESS,   // MOD 1/3: what the pressure moves (shown only; its value is the engine)
	EL_SD,      // (2026-11-05) + 0..7: FX 4/4 SEND/DUCK (Canopee::kSendDuckNames)
	EL_SENDC = EL_SD + Canopee::kSendDuckCount,  // (v6) FX SENDS A-D on the panel: SEND C, SEND D
	EL_SENDD,
	EL_FOLD,     // (lot1512 son, 1) FX SENDS encoders 5-7: FOLD, SYMM, F.ENV (Canopee::kFxFold + 0..2)
	EL_FOLDSYM,
	EL_FOLDENV,
	EL_COUNT
};
static_assert(EL_COUNT <= kEditLayerRefs, "the settings of a layer fit their refs");
constexpr int kEditMachine = kEditLayer + kLayers * kEditLayerRefs;
/// The machine's settings (no element).
enum EditMachineK {
	EM_LAYERS, EM_SPLIT, EM_VELSPLIT, EM_BALANCE, EM_ENERGY, EM_MORPH, EM_RATE,  // MACHINE
	EM_SEQLEN, EM_SEQSTEP, EM_SEQGATE, EM_SEQPLAY,                               // PAS 1/2
	EM_ARP, EM_ARPMODE, EM_ARPRATE, EM_ARPGATE, EM_ARPOCT, EM_ARPLATCH,          // PAS 2/2
	EM_LINES, EM_LOLEN, EM_STYLE, EM_MUTATE,                                     // PAS 1/2, 5-8 (2026-11-03)
	EM_AUTOSTORE,                                                                // MACHINE 2/2
	EM_CHNEXT, EM_CHTIMES,                                                       // PAS 3/3 CHAIN (2026-11-04)
	EM_RACKNRG, EM_NRGOWN,                                                       // MACHINE 2/2, 7-8 (2026-11-05)
	EM_STRUM,                                                                    // (SONS4) PAS 3/6 ARP, 8
	EM_TRIG, EM_AUTOEVERY, EM_AUTOCHANCE, EM_AUTOMODE,                           // (2026-12-10) PAS 3/3 CHAIN, 5-8: AUTO
	EM_LEASH, EM_HOMEEVERY,                                                      // (2026-12-10) PAS 3/3 CHAIN, 3-4: the leash
	EM_MASTER,                                                                   // (corr2 melodie, M11) MACHINE 1: the output (masterOut)
	EM_S1LINE,                                                                   // (lot1512 liste) PAS 2/3 ARP, 7: S1 Line (CHORDS / MELODY)
	EM_COUNT
};
constexpr int kEditRefs = kEditMachine + EM_COUNT;
static_assert(EL_COUNT <= kEditLayerRefs, "the settings of a layer");
static_assert(kEditRefs <= core::kEditValuesMax, "the refs of the editor");
constexpr int editLayerRef(int l, int k) { return kEditLayer + l * kEditLayerRefs + k; }
constexpr int editNativeRef(int l, int p) { return kEditNative + l * kMaxParams + p; }
constexpr int editMachineRef(int k) { return kEditMachine + k; }
/// The editor's tabs before "+" are the surface's own (FX 3 sub-pages with the
/// inserts, MOD 3 with the jacks, PAS 2, MACHINE 2 with AUTO STORE; the
/// engine's pages stay on "+", all of them): "+" starts at flat page 14 and has
/// as many pages as the engine of the layer the panel shows.
/// (2026-11-04) PAS 3/3 CHAIN on the panel too (the chain of the scene
/// playing): "+" one page further.
// (2026-11-05) FX 4/5 SEND/DUCK and (son) FX 5/5 ECHO+RVB on the panel too: "+" two pages further.
// (lot 7) AMPLI has the envelopes of the engine too, after its main page, as on
// the Push: "+" starts where they end, a cell says which page is behind it (EditCell::own).
constexpr uint8_t kEditBasePages[core::TAB_PLUS] = {1, 1, 1, 6, 3, 3, 3};  // (lot1512 ondebasse) MACHINE 3/3 VOICES  // (v1 coherence) FX + SENDS A-D

/// The editor's ref of a target of the ModTable (a control of UP or LO, the
/// machine's), -1 = none (the sound edited "*" is not an element of the panel).
/// (corr3) The cell of FX setting `fx` (Canopee::kFx*): the seventeen of before, the sends (SEND/DUCK
/// for A and B), FOLD; -1 = no cell here (the layer's filter).
constexpr int editFxCell(int fx) {
	return fx < 0 ? -1 : fx < Canopee::kFxLockCount ? EL_FX + fx : fx <= Canopee::kFxSendB ? EL_SD + fx - Canopee::kFxSendA
	       : fx <= Canopee::kFxSendD ? EL_SENDC + fx - Canopee::kFxSendC : fx <= Canopee::kFxFoldEnv ? EL_FOLD + fx - Canopee::kFxFold : -1;
}
inline int editRefOfMod(int ref) {
	if (ref >= Canopee::kModMachineRef) {
		switch (ref - Canopee::kModMachineRef) {
			case Canopee::MM_BALANCE: return editMachineRef(EM_BALANCE);
			case Canopee::MM_ENERGY: return editMachineRef(EM_ENERGY);
			case Canopee::MM_SPLIT: return editMachineRef(EM_SPLIT);
			case Canopee::MM_VELSPLIT: return editMachineRef(EM_VELSPLIT);
			case Canopee::MM_SEQGATE: return editMachineRef(EM_SEQGATE);
			case Canopee::MM_ARPGATE: return editMachineRef(EM_ARPGATE);
			default: return -1;
		}
	}
	if (!Canopee::modIsLayer(ref))
		return -1;
	int el = (ref - Canopee::kModLayerRef) / 100, k = (ref - Canopee::kModLayerRef) % 100;
	if (el < 0 || el >= kLayers)
		return -1;
	if (k < C_COUNT)
		return editLayerRef(el, k);
	if (Canopee::fxOfMk(k) >= 0)
		return editFxCell(Canopee::fxOfMk(k)) < 0 ? -1 : editLayerRef(el, editFxCell(Canopee::fxOfMk(k)));
	if (k == Canopee::MK_OCTAVE)
		return editLayerRef(el, EL_OCTAVE);
	if (k == Canopee::MK_SEMI)
		return editLayerRef(el, EL_SEMI);
	if (k == Canopee::MK_DETUNE)
		return editLayerRef(el, EL_DETUNE);
	return -1;
}

/// What the editor knows of an engine without touching the ones that play (UI
/// thread, the tests): its params as its instrument opens (a double click's
/// default) and the names of its first page, from a host of its own built
/// once, read, and let go.
struct EngineFacts {
	qt::Built built{false};
	float def[kMaxParams] = {};
	char first[push::kEncoders][push::kDisplayColumnWidth + 1] = {};
};
inline const EngineFacts& engineFacts(int e) {
	static EngineFacts facts[E_COUNT];
	e = e < 0 ? 0 : (e >= E_COUNT ? E_COUNT - 1 : e);
	EngineFacts& f = facts[e];
	if (!f.built) {
		std::unique_ptr<Host> h = makeHost(e);
		h->copyTo(f.def);
		core::Canvas cv;
		machine::Context ctx;
		h->render(cv, ctx);
		for (int enc = 0; enc < push::kEncoders; enc++) {
			char name[push::kDisplayColumnWidth + 1];
			std::memcpy(name, cv.lines[1] + push::displayColumnOffset(enc), push::kDisplayColumnWidth);
			name[push::kDisplayColumnWidth] = 0;
			for (int k = push::kDisplayColumnWidth - 1; k >= 0 && name[k] == ' '; k--)
				name[k] = 0;
			const char* nm = name;
			while (*nm == ' ')
				nm++;
			std::snprintf(f.first[enc], sizeof(f.first[enc]), "%s", nm);
		}
		f.built = true;
	}
	return f;
}

/// The param of engine host `h` that encoder `enc` turns on its "+" page `sub`
/// (0 = its first page), -1 = none; `dc` = its control of the Device pages.
inline int editNativeParam(const Host& h, int sub, int enc, const core::DeviceControl** dc = nullptr) {
	if (dc)
		*dc = nullptr;
	int p = -1;
	if (sub <= 0)
		p = h.firstParam(enc);
	else if (const core::DeviceControl* d = h.shownPages().control(sub, enc)) {
		p = h.pageParam(d->param);
		if (dc)
			*dc = d;
	}
	return p >= 0 && p < h.count ? p : -1;
}

/// What the editor shows of a layer depends on the engine it edits: a key that
/// changes with it (the engines, the params their pages reach now, the layer
/// the panel shows: its "+" pages), for EditorConfig::key.
inline uint32_t editorKey(const Canopee* c, const int* engine, int shown) {
	uint32_t h = 2166136261u ^ static_cast<uint32_t>(shown);
	if (c && c->combine() == CB_MORPH)
		h = (h ^ 0x5u) * 16777619u;  // SON 2 is UPPER's B: its cells aim at UPPER (2026-11-04)
	if (c && c->masterOut)
		h = (h ^ 0x9u) * 16777619u;  // (corr2 melodie, M11) MACHINE encoder 1: the output's Master
	for (int l = 0; l < kLayers; l++) {
		int e = engine[l] < 0 || engine[l] >= E_COUNT ? 0 : engine[l];
		h = (h ^ static_cast<uint32_t>(e + 1)) * 16777619u;
		if (!c)
			continue;
		const Host& host = c->hostOf(c->sonLayer(l), e);  // the element is SON 1 / SON 2
		int pages = host.shownPages().count;
		for (int sub = 0; sub <= pages && sub < kMaxEnginePages; sub++)
			for (int enc = 0; enc < push::kEncoders; enc++)
				h = (h ^ static_cast<uint32_t>(editNativeParam(host, sub, enc) + 2)) * 16777619u;
		h = (h ^ static_cast<uint32_t>(host.presets())) * 16777619u;
		h = (h ^ static_cast<uint32_t>(c->sonInstrument(l) + 1)) * 16777619u;
		h = (h ^ static_cast<uint32_t>(host.wheelName() != nullptr)) * 16777619u;
	}
	return h;
}

/// The cells of the editor (UI thread): every page of the eight tabs, UP and
/// LO, from the same description as the jacks (describeControl) for what they
/// can aim at, then the switches of the structure the Push turns too (Edit,
/// Engine, Sound, On, the wheel; the sequence, the arpeggiator, the layers'
/// mode, the MORPH time, RATE), the inserts and the jacks drawn by Core, and
/// "+" = the pages of the engine each layer edits (`engine`: its index, as
/// published), as many as the engine of the layer `shown` has, named as the
/// Push names them. `c` gives the hosts (null in the module browser: no
/// engine pages); `tabs` is filled here and kept by the table. The views: the
/// filter (FILTRE), the envelope (AMPLI).
inline void editorBuild(core::EditorTable& t, core::TabSet& tabs, const Canopee* c, const int* engine, int shown) {
	int eng[kLayers];
	for (int l = 0; l < kLayers; l++)
		eng[l] = engine[l] < 0 || engine[l] >= E_COUNT ? 0 : engine[l];
	shown = shown == kLower ? kLower : kUpper;
	int plus = c ? 1 + c->hostOf(c->sonLayer(shown), eng[shown]).shownPages().count : 1;
	// (lot 7) AMPLI: its main page, then every envelope of the engine, in the Push's order.
	const int envs = c ? envPageCount(c->hostOf(c->sonLayer(shown), eng[shown])) : 0;
	tabs = core::TabSet{{kEditBasePages[0], kEditBasePages[1], static_cast<uint8_t>(kEditBasePages[2] + envs), kEditBasePages[3], kEditBasePages[4], kEditBasePages[5],
	                     kEditBasePages[6], static_cast<uint8_t>(plus > kMaxEnginePages ? kMaxEnginePages : plus)},
	                    "ENGINE"};
	static const LayerSettings kLayer0;
	t.build(tabs, kLayers, [&](int page, int enc, int el, core::EditCell& cell) {
		int tab = tabs.tabOf(page), sub = tabs.subOf(page);
		const bool masterOut = c && c->masterOut;  // (corr2 melodie, M11) a new module: the output's gain
		if (tab == core::TAB_MACHINE && sub == 0 && enc == 0 && !masterOut)
			enc = 7;  // (corr surface, B6) Master = the Level of encoder 8
		const Host* h = c ? &c->hostOf(c->sonLayer(el), eng[el]) : nullptr;  // the element is SON 1 / SON 2
		if (tab == core::TAB_AMPLI && sub > 0) {  // (lot 7) a page of the engine
			sub = h ? envPageAt(*h, sub) : 0;
			if (sub <= 0)
				return false;
			tab = core::TAB_PLUS;
		}
		const char* pre = kModElements[el];
		char key[24];
		auto own = [&](int k, const char* keyName, const char* name, float lo, float hi, bool stepped, float def) {
			std::snprintf(key, sizeof(key), "%s_%s", pre, keyName);
			cell.t.set(key, kModShown[el], name, editLayerRef(el, k), lo, hi, stepped);
			cell.def = def;
			return true;
		};
		auto machine = [&](int k, const char* keyName, const char* name, float lo, float hi, bool stepped, float def) {
			cell.t.set(keyName, "", name, editMachineRef(k), lo, hi, stepped);
			cell.def = def;
			return true;
		};
		// What the jacks can aim at: the ModTable's very description (its
		// kModTabs has FX and MOD without the pages of Core, the same otherwise).
		if (tab != core::TAB_PLUS && !(tab == core::TAB_FX && modSubOf(tab, sub) < 0) && !(tab == core::TAB_MOD && sub > 0) && !(tab == core::TAB_MACHINE && sub > 0)
		    && !(tab == core::TAB_PAS && sub > 1)
		    && !(tab == core::TAB_FX && sub == kFxSendSub && (enc == 2 || enc == 3))) {  // DuckSrc, Duck, as on the Push: GRAINS and SHIMMER are on 5/6
			int mp = kModTabs.page(tab, modSubOf(tab, sub));
			core::ModTarget m;
			if (describeControl(mp, enc, el, m) || (el > 0 && describeControl(mp, enc, 0, m) && !m.prefix[0])) {
				int ref = editRefOfMod(m.ref);
				if (ref < 0)
					return false;
				cell.t = m;
				cell.t.ref = ref;
				if (tab == core::TAB_PAS)  // the Push's names: "Gate"
					std::snprintf(cell.t.name, sizeof(cell.t.name), "%s", sub == 0 ? kSeqLabels[enc] : kArpLabels[enc]);
				if (ref >= kEditMachine) {
					switch (ref - kEditMachine) {
						case EM_SPLIT:
							cell.def = 60.f;
							cell.kind = core::EK_KNOB;  // a note: turned, not listed
							break;
						case EM_VELSPLIT:
							cell.def = 90.f;
							cell.kind = core::EK_KNOB;
							break;
						case EM_SEQGATE: cell.def = 0.6f; break;
						case EM_ARPGATE: cell.def = 0.5f; break;
						default: cell.def = 0.f; break;
					}
					return true;
				}
				int k = (ref - kEditLayer) % kEditLayerRefs;
				if (h && k < C_COUNT && commonAdded(h->engine, k))
					cell.def = envRest(h->engine, k - C_ATTACK);  // (lot 19) a double click: it does nothing
				else if (k < C_COUNT || k == EL_DETUNE)
					cell.def = 0.5f;
				else if (k >= EL_FX && k < EL_FX + Canopee::kFxLockCount)
					cell.def = Canopee::fxGet(kLayer0, k - EL_FX);
				else
					cell.def = 0.f;
				if (h && k < C_COUNT)
					cell.help = envHelp(h->engine, k);  // (lot 19)
				return true;
			}
		}
		switch (tab) {
			case core::TAB_FX: {  // (2026-11-05) FX 4/4 SEND/DUCK
				if (sub == kFxSendsSub) {  // (v6) SENDS A-D: the sound's four sends to Core's buses
					static const char* const kKeys[4] = {"SENDA", "SENDB", "SENDC", "SENDD"};
					static const char* const kNames[4] = {"REVERB", "ECHO", "GRAINS", "SHIMMER"};
					const LayerSettings& L0 = kLayer0;
					static const int kFx[4] = {Canopee::kFxSendA, Canopee::kFxSendB, Canopee::kFxSendC, Canopee::kFxSendD};
					if (enc >= 4 && enc < 7) {  // (lot1512 son, 1) FOLD, SYMM, F.ENV
						static const char* const kFoldKeys[3] = {"FX21", "FX22", "FX23"};  // the MOD targets' keys (U_FX21...)
						const int k = Canopee::kFxFold + enc - 4;
						float lo, hi;
						bool st;
						Canopee::fxRange(k, lo, hi, st);
						return own(EL_FOLD + enc - 4, kFoldKeys[enc - 4], Canopee::kFxNames[k], lo, hi, false, 0.f);
					}
					if (enc >= 4)
						return false;
					return own(enc < 2 ? EL_SD + enc : EL_SENDC + enc - 2, kKeys[enc], kNames[enc], 0.f, 1.f, false, Canopee::fxGet(L0, kFx[enc]));
				}
				if (sub != kFxSendSub)
					return false;
				float lo, hi;
				bool st;
				Canopee::sdRange(enc, lo, hi, st);
				char kn[12];
				std::snprintf(kn, sizeof(kn), "SD%d", enc);
				own(EL_SD + enc, kn, Canopee::kSendDuckNames[enc], lo, hi, st, Canopee::sdGet(FxSettings(), enc));
				if (enc >= 4 && enc <= 6)
					cell.kind = core::EK_KNOB;
				return true;
			}
			case core::TAB_SOURCE:
				switch (enc) {
					case 0: return machine(EM_LAYERS, "COMBINE", kSourceLabels[0], 0.f, CB_COUNT - 1.f, true, 0.f);  // 2026-11-04
					case 2:
						own(EL_ENGINE, "ENGINE", kSourceLabels[2], 0.f, kInstrumentCount - 1.f, true, 0.f);  // (instruments) the entries of kInstruments
						cell.kind = core::EK_LIST;
						return true;
					case 3: {
						int n = h ? h->presets() : 0;
						if (n <= 0)
							return false;
						own(EL_SOUND, "SOUND", kSourceLabels[3], 0.f, n - 1.f, true, 0.f);
						cell.kind = n <= 128 ? core::EK_LIST : core::EK_KNOB;
						return true;
					}
					case 4: return own(EL_ON, "ON", kSourceLabels[4], 0.f, 1.f, true, 1.f);
					default: return false;  // 1, Son: the panel's own S1 / S2
				}
			case core::TAB_MOD:
				if (sub != 0)
					return false;
				if (enc == 1 && h && h->wheelName())
					return own(EL_WHEEL, "WHEEL", h->wheelName(), 0.f, 1.f, false, 0.f);
				if (enc == 2) {
					own(EL_PRESS, "PRESS", "Press >", 0.f, E_COUNT - 1.f, true, 0.f);
					cell.kind = core::EK_TEXT;
					return true;
				}
				return false;
			case core::TAB_PAS:
				if (sub == 2) {  // PAS 3/3 CHAIN (2026-11-04): of the scene playing
					if (enc == 0)
						return machine(EM_CHNEXT, "CHAIN_NEXT", kChainLabels[0], 0.f, static_cast<float>(Canopee::kScenes), true, 0.f);
					if (enc == 1) {
						machine(EM_CHTIMES, "CHAIN_TIMES", kChainLabels[1], 1.f, static_cast<float>(core::kChainPassesMax), true, 1.f);
						cell.kind = core::EK_KNOB;
						return true;
					}
					// (2026-12-10) AUTO: GEN IN / MUTATE IN on the bar or now, auto-MUTATE
					// (2026-12-10) the leash of DRIFT
					if (enc == 2)
						return machine(EM_LEASH, "DRIFT_LEASH", kChainLabels[2], 0.f, core::kLeashSteps - 1.f, true, 0.f);
					if (enc == 3)
						return machine(EM_HOMEEVERY, "HOME_EVERY", kChainLabels[3], 0.f, core::kHomeEverySteps - 1.f, true, 0.f);
					if (enc == 4)
						return machine(EM_TRIG, "TRIG_MODE", kChainLabels[4], 0.f, TRIG_COUNT - 1.f, true, 0.f);
					if (enc == 5)
						return machine(EM_AUTOEVERY, "AUTO_EVERY", kChainLabels[5], 0.f, kAutoEveryCount - 1.f, true, 0.f);
					if (enc == 6)
						return machine(EM_AUTOCHANCE, "AUTO_CHANCE", kChainLabels[6], 0.f, 1.f, false, 1.f);
					if (enc == 7)
						return machine(EM_AUTOMODE, "AUTO_MODE", kChainLabels[7], 0.f, AM_COUNT - 1.f, true, 0.f);
					return false;
				}
				if (sub == 0)
					switch (enc) {
						case 0:
							machine(EM_SEQLEN, "SEQ_LEN", kSeqLabels[0], 1.f, static_cast<float>(Seq::kSteps), true, 16.f);
							cell.kind = core::EK_KNOB;  // 32 positions: turned, not listed
							return true;
						case 1: return machine(EM_SEQSTEP, "SEQ_STEP", kSeqLabels[1], 0.f, kRates - 1.f, true, 3.f);
						case 3: return machine(EM_SEQPLAY, "SEQ_PLAY", kSeqLabels[3], 0.f, 1.f, true, 0.f);
						case 4: return machine(EM_LINES, "LINES", kSeqLabels[4], 0.f, LN_COUNT - 1.f, true, 0.f);
						case 5:
							machine(EM_LOLEN, "LO_LEN", kSeqLabels[5], 1.f, static_cast<float>(Seq::kSteps), true, 16.f);
							cell.kind = core::EK_KNOB;
							return true;
						case 6: return machine(EM_STYLE, "GEN_STYLE", kSeqLabels[6], 0.f, GS_COUNT - 1.f, true, 0.f);
						case 7: return machine(EM_MUTATE, "MUTATE", kSeqLabels[7], 0.f, 1.f, false, 0.35f);
						default: return false;
					}
				switch (enc) {
					case 0: return machine(EM_ARP, "ARP", kArpLabels[0], 0.f, 1.f, true, 0.f);
					case 1: return machine(EM_ARPMODE, "ARP_MODE", kArpLabels[1], 0.f, ARP_MODES - 1.f, true, 0.f);
					case 2: return machine(EM_ARPRATE, "ARP_RATE", kArpLabels[2], 0.f, kRates - 1.f, true, 3.f);
					case 4: return machine(EM_ARPOCT, "ARP_OCT", kArpLabels[4], 1.f, 4.f, true, 1.f);
					case 5: return machine(EM_ARPLATCH, "ARP_LATCH", kArpLabels[5], 0.f, 1.f, true, 0.f);
					case 7: return machine(EM_STRUM, "STRUM", kArpLabels[7], 0.f, kStrumSteps - 1.f, true, 0.f);  // (SONS4)
					// (lot1512 liste) S1 Line, on the panel too (PAS 1/3 had no place left): the arp's free encoder 7
					case 6: return machine(EM_S1LINE, "S1_LINE", "S1 Line", 0.f, UP_COUNT - 1.f, true, 0.f);
					default: return false;
				}
			case core::TAB_MACHINE:
				if (sub == kMachineVoicesSub)
					return false;  // (lot1512 ondebasse) VOICES: switches of the structure, no lock
				if (sub == 1) {  // MACHINE 2/2: AUTO STORE; (2026-11-05) RACK NRG, ENERGY
					if (enc == 6)
						return machine(EM_RACKNRG, "RACK_NRG", kMachine2Labels[6], 0.f, RN_COUNT - 1.f, true, 0.f);
					if (enc == 7)
						return machine(EM_NRGOWN, "CNP_ENERGY", kMachine2Labels[7], -1.f, 1.f, false, 0.f);
					return enc == 0 && machine(EM_AUTOSTORE, "SCENE_AUTOSTORE", kMachine2Labels[0], 0.f, 1.f, true, 1.f);
				}
				if (enc == 0 && masterOut)  // (corr2 melodie, M11)
					return machine(EM_MASTER, "MASTER_OUT", core::words::kMaster, 0.f, Canopee::kMasterMax, false, 1.f);
				switch (enc) {
					case 5: return machine(EM_MORPH, "MORPH", kMachineLabels[5], 0.f, Canopee::kMorphTimes - 1.f, true, 1.f);
					case 6: return machine(EM_RATE, "RATE", kMachineLabels[6], 0.f, core::kRates - 1.f, true, static_cast<float>(core::RATE_NORMAL));
					default: return false;
				}
			case core::TAB_PLUS: {
				if (!h)
					return false;
				const core::DeviceControl* dc = nullptr;
				int p = editNativeParam(*h, sub, enc, &dc);
				if (p < 0)
					return false;
				char name[16];
				const char* first = engineFacts(eng[el]).first[enc];
				if (dc)
					std::snprintf(name, sizeof(name), "%s", dc->name);
				else if (first[0])
					std::snprintf(name, sizeof(name), "%s", first);
				else
					std::snprintf(name, sizeof(name), "Ctl %d", enc + 1);
				// The key of a lock ("U_Juno_6"): the ModTable's, for "Modulate by".
				Canopee::lockKey(Canopee::nativeLock(c ? c->sonLayer(el) : el, eng[el], p), key, sizeof(key));
				bool stepped = h->stepped(p) || (dc && (dc->kind == core::DEV_SWITCH || dc->kind == core::DEV_NUMBER));
				cell.t.set(key, pre, name, editNativeRef(el, p), h->lo[p], h->hi[p], stepped);
				cell.commonSlot = commonAlias(eng[el], p);
				cell.def = engineFacts(eng[el]).def[p];
				cell.own = static_cast<int16_t>(sub);  // (lot 7)
				if (h->envParam(p))
					cell.help = envHelp(h->engine, C_ATTACK + p - kEnvId);  // (lot 19)
				if (stepped && cell.positions() > 24)
					cell.kind = core::EK_KNOB;  // a long number: turned, not listed
				return true;
			}
			default: return false;
		}
	});
	t.setElement(kUpper, "S1");  // SON 1, SON 2 (2026-11-04: UP / LO)
	t.setElement(kLower, "S2");
	t.setPage(tabs.page(core::TAB_FX, 1), core::EP_INSERT, "FX:INSERT");
	t.setPage(tabs.page(core::TAB_FX, 2), core::EP_INSERT2, "FX:INSERT 2");
	t.setPage(tabs.page(core::TAB_FX, kFxDetailSub), core::EP_CELLS, "FX:OWN ECHO+RVB");  // (2026-11-05, son; dekel vue: the sound's own)
	t.setPage(tabs.page(core::TAB_MOD, 1), core::EP_CVIN, "MOD:CV IN");
	t.setPage(tabs.page(core::TAB_MOD, 2), core::EP_CVOUT, "MOD:CV OUT");
	// "+": the engine's tag, then the names of its pages, as the Push says them.
	for (int sub = 0; sub < tabs.pages[core::TAB_PLUS]; sub++) {
		char title[16];
		char name[16];
		std::snprintf(name, sizeof(name), "%s", c ? c->sonInfo(shown).tag : kEngines[eng[shown]].tag);
		if (sub > 0 && c)
			c->hostOf(c->sonLayer(shown), eng[shown]).pageTitle(sub, name, sizeof(name));  // (lot 7) "OP3 RATES"
		std::snprintf(title, sizeof(title), "+%d/%d %.10s", sub + 1, static_cast<int>(tabs.pages[core::TAB_PLUS]), name);
		t.setPage(tabs.page(core::TAB_PLUS, sub), core::EP_CELLS, title);
	}
	for (int sub = 1; c && sub < tabs.pages[core::TAB_AMPLI]; sub++) {  // (lot 7) "AMP ENV", "FILTER ENV", "DCA1 ST1-3"
		const Host& h = c->hostOf(c->sonLayer(shown), eng[shown]);
		char name[16], title[24];
		h.pageTitle(envPageAt(h, sub), name, sizeof(name));
		std::snprintf(title, sizeof(title), "%s %d/%d %.10s", core::kTabNames[core::TAB_AMPLI], sub + 1, static_cast<int>(tabs.pages[core::TAB_AMPLI]), name);
		t.setPage(tabs.page(core::TAB_AMPLI, sub), core::EP_CELLS, title);
	}
	for (int l = 0; l < kLayers; l++) {
		t.addView(core::EV_FILTER, tabs.page(core::TAB_FILTRE), l, "FILTER", editLayerRef(l, C_CUTOFF), editLayerRef(l, C_RESO),
		          editLayerRef(l, C_ENVAMT), -1);
		t.addView(core::EV_ADSR, tabs.page(core::TAB_AMPLI), l, "ENVELOPE", editLayerRef(l, C_ATTACK), editLayerRef(l, C_DECAY),
		          editLayerRef(l, C_SUSTAIN), editLayerRef(l, C_RELEASE));
	}
	t.linkMods(modTable());
}

/// The buttons of the panel's editor (core::EditorLink::act): what the Push
/// does on CANOPEE by a button and no encoder turns. Their state is published
/// (EditorLink::action) for the panel to light them.
enum PanelAction {
	PA_COPY_BA,     // Shift + In: SON 2 copied onto SON 1 (2026-11-04; B into A before)
	PA_COPY_AB,     // Shift + Out: SON 1 copied onto SON 2
	PA_CLEAR_B,     // (gone 2026-11-04: B cleared; does nothing, kept for the numbering)
	PA_LATCH,       // Note's row: LATCH
	PA_LAYOUT,      // LAYOUT `arg` (Chords, Keys, 1Finger)
	PA_VOICING,     // VOICING `arg`
	PA_FLAVOR,      // FLAVOUR `arg` (one finger)
	PA_LEAD,        // V.LEAD
	PA_ARP,         // ARP on / off
	PA_SEQ,         // SEQ: the sequence plays (with Play) or not
	PA_LAYER,       // SON: the other sound edited at the Push (In / Out)
	PA_SWAP,        // (app) SON 1 and SON 2 change places (the plugin: nothing)
	PA_COPY_UL,     // (gone 2026-11-04: UPPER copied onto LOWER)
	PA_SOLO,        // Track, row 2: layer `arg` soloed (again: none)
	PA_OCT_DOWN,    // Octave - (the keyboards)
	PA_OCT_UP,      // Octave +
	PA_ROLL,        // Repeat held: the roll
	PA_ROLL_RATE,   // Repeat + scene `arg`: its rate
	PA_USER_SAVE,   // User: save (the module does it: Surface::userSaveAsked)
	PA_GEN,         // Shift + New: GEN, style `arg` (-1: the style set)
	PA_MUTATE,      // New: MUTATE, kind `arg` (MutKind; 0 = all)
	PA_ANCHOR,      // Delete + New: back to the anchor
	PA_MUTE,        // (2026-11-05) Track, row 1: sound `arg` muted / back
	PA_FILL,        // (2026-11-05) FILL on / off (Shift + Accent held at the Push)
	PA_RELOAD,      // (2026-11-05) Select + scene `arg`: as stored by hand
	PA_COUNT
};

/// The params of a host, as a Device page sees them (its module's params).
struct HostParams : core::DeviceParams {
	Host& h;
	explicit HostParams(Host& host) : h(host) {}
	int at(int id) const {
		int p = h.pageParam(id);
		return p < 0 ? 0 : (p >= kMaxParams ? kMaxParams - 1 : p);
	}
	float deviceMin(int id) const override { return h.lo[at(id)]; }
	float deviceMax(int id) const override { return h.hi[at(id)]; }
	float deviceGet(int id) const override { return h.get(at(id)); }
	void deviceSet(int id, float v) override { h.set(at(id), h.turned(at(id), h.get(at(id)), v)); }  // (lot2012 onde) turned
};
/// The same, one param shown at a lock's value (a step held).
struct LockedParams : HostParams {
	int param = -1;
	float value = 0.f;
	LockedParams(Host& host, int p, float v) : HostParams(host), param(p), value(v) {}
	float deviceGet(int id) const override { return at(id) == param ? value : h.get(at(id)); }
};

// --- the sequence on the panel (the mouse) ----------------------------------------------
/// A step as the panel reads it (SeqShown::view).
struct StepView {
	int count = 0, vel = 100, prob = 100, cond = 0, ratch = 1, gate = 0, micro = 0, locks = 0;
	bool tie = false, accent = false, slide = false;
	int note[Seq::kNotes] = {-1, -1, -1, -1, -1, -1};
	int lowest() const {
		int low = -1;
		for (int k = 0; k < count; k++)
			if (note[k] >= 0 && (low < 0 || note[k] < low))
				low = note[k];
		return low;
	}
};
/// What the panel's sequencer draws, published by the audio thread
/// (Surface::publishSeq): atomics only, read by the UI thread.
struct SeqShown {
	// count (3 bits) | tie << 3 | accent << 4 | slide << 5 | locks << 6 (4) |
	// vel << 10 (7) | prob << 17 (7) | ratch << 28 (3)
	std::atomic<uint32_t> look[Seq::kSteps];
	// gate (7) | (micro + 12) << 7 (5) | cond << 12 (6)
	std::atomic<uint32_t> more[Seq::kSteps];
	// six notes, a byte each (0xFF = none)
	std::atomic<uint64_t> notes[Seq::kSteps];
	std::atomic<int> lockId[Seq::kSteps][StepLocks::kMax];
	std::atomic<float> lockValue[Seq::kSteps][StepLocks::kMax];
	std::atomic<int> at{-1}, length{16}, cursor{0}, rate{3}, held{-1}, octave{0}, scaleSize{7};
	std::atomic<int> page{0};  // (2026-11-19, MIX) the page of 32 steps the Push shows
	std::atomic<int> line{0};  // (corr3) the line shown (lineNow) | the lines there are << 2 (a bit each, 0: only one)
	std::atomic<int> pen[Seq::kNotes];
	std::atomic<float> gate{0.6f};
	std::atomic<bool> playing{false}, record{false}, running{false}, canUndo{false}, canRedo{false};
	std::atomic<bool> flats{false};  // (souris) Core's mood is written with flats (core/ChordName.hpp)
	std::atomic<int> serial{0};  // how many times it was published (0 = never: the panel draws a demo)
	SeqShown() {
		for (int i = 0; i < Seq::kSteps; i++) {
			look[i].store(100u << 10 | 100u << 17 | 1u << 28, std::memory_order_relaxed);
			more[i].store(12u << 7, std::memory_order_relaxed);
			notes[i].store(~0ull, std::memory_order_relaxed);
			for (int k = 0; k < StepLocks::kMax; k++) {
				lockId[i][k].store(-1, std::memory_order_relaxed);
				lockValue[i][k].store(0.f, std::memory_order_relaxed);
			}
		}
		for (int k = 0; k < Seq::kNotes; k++)
			pen[k].store(k == 0 ? 60 : -1, std::memory_order_relaxed);
	}
	/// One step written (the audio thread).
	void put(int i, const Seq::Step& s) {
		const std::memory_order r = std::memory_order_relaxed;
		uint32_t lk = static_cast<uint32_t>(s.count & 7) | (s.tie ? 1u << 3 : 0u) | (s.accent ? 1u << 4 : 0u) | (s.slide ? 1u << 5 : 0u) |
		              static_cast<uint32_t>(s.locks.count() & 15) << 6 | static_cast<uint32_t>(s.vel & 127) << 10 |
		              static_cast<uint32_t>(s.prob & 127) << 17 | static_cast<uint32_t>(s.ratch & 7) << 28;
		look[i].store(lk, r);
		more[i].store(static_cast<uint32_t>(s.gate & 127) | static_cast<uint32_t>((s.micro + Seq::kMicroMax) & 31) << 7 | static_cast<uint32_t>(s.cond & 63) << 12, r);
		uint64_t n = ~0ull;
		for (int k = 0; k < s.count && k < Seq::kNotes; k++) {
			n &= ~(0xFFull << (8 * k));
			n |= static_cast<uint64_t>(static_cast<uint8_t>(s.note[k])) << (8 * k);
		}
		notes[i].store(n, r);
		for (int k = 0; k < StepLocks::kMax; k++) {
			lockId[i][k].store(s.locks.id[k], r);
			lockValue[i][k].store(s.locks.value[k], r);
		}
	}
	/// One step read (the UI thread).
	StepView view(int i) const {
		const std::memory_order r = std::memory_order_relaxed;
		StepView v;
		if (i < 0 || i >= Seq::kSteps)
			return v;
		uint32_t lk = look[i].load(r), mo = more[i].load(r);
		uint64_t n = notes[i].load(r);
		v.count = static_cast<int>(lk & 7);
		v.tie = (lk >> 3) & 1;
		v.accent = (lk >> 4) & 1;
		v.slide = (lk >> 5) & 1;
		v.locks = static_cast<int>((lk >> 6) & 15);
		v.vel = static_cast<int>((lk >> 10) & 127);
		v.prob = static_cast<int>((lk >> 17) & 127);
		v.cond = static_cast<int>((mo >> 12) & 63);
		v.ratch = static_cast<int>((lk >> 28) & 7);
		v.gate = static_cast<int>(mo & 127);
		v.micro = static_cast<int>((mo >> 7) & 31) - Seq::kMicroMax;
		for (int k = 0; k < Seq::kNotes; k++) {
			int b = static_cast<int>((n >> (8 * k)) & 0xFF);
			v.note[k] = k < v.count && b != 0xFF ? b : -1;
		}
		return v;
	}
};

/// An edit asked from the panel (the UI thread): the surface takes it on the
/// audio thread (Surface::takePanelEdits), with its entry of the Undo. `step`
/// = the step it is about (-1 = none).
enum PanelOp : uint8_t {
	// A step: the Push's gestures on it.
	PO_TAP,       // click: empty = the pen at 100, a step (notes or tie) = erased
	PO_SOFT,      // Shift + click: a soft note (40) / back to 100
	PO_LAST,      // Alt + click (Fixed Length + step): the last step here
	PO_MOVE,      // the wheel: its notes `a` degrees of the mood (a rest: the pen)
	PO_MOVE_OCT,  // Shift + wheel: `a` octaves
	PO_PEN,       // its notes = the pen (the last notes played)
	PO_NOTE,      // its notes = one note, MIDI `a`
	PO_CHORD,     // its notes = the chord of degree `a` of the mood, row `b` of CHORDS (kRowFlavors)
	PO_ACCENT,    // Accent with the step held: on / off
	PO_SLIDE,     // on / off
	PO_TIE,       // the step to a tie (TIE of the row)
	PO_REST,      // the step to a rest (REST of the row)
	PO_TIE_TO,    // a step held + step `a` further: tied up to there
	PO_HOLD_TO,   // (28/12) dragged to step `a`: it lasts up to there, no further; the next written step stops it
	PO_CLEAR,     // Delete + step: notes, settings and locks
	PO_COPY,      // Duplicate + step `a` + this step: copied here
	PO_VEL,       // velocity `a` (1..127)
	PO_LENGTH,    // length `a` (% of the step, 0 = the sequence's gate)
	PO_PROB,      // probability `a` (0..100)
	PO_COND,      // condition `a` (kCondNames)
	PO_MICRO,     // micro-timing `a` (1/24 of a step, -12..12)
	PO_RATCH,     // ratchet `a` (1..4)
	PO_UNLOCK,    // Delete + step held + encoder: lock `a` off (-1: all of them)
	PO_CURSOR,    // the cursor here (REST / TIE of the row act there)
	// The sequence.
	PO_ROW,       // button `a` of the row of Clip (no step held), `b` = Shift
	PO_PLAY,      // SEQ: the sequence plays (with Play) or not
	PO_RECORD,    // Record: step record (clock stopped), into the steps (running)
	PO_UNDO,      // Undo (`a` = 1: Redo)
	PO_RATE,      // PAS 1/2, Step: rate `a` (kRateNames)
	PO_GATE,      // PAS 1/2, Gate: `a` percent (5..100)
	// The scenes (they hold the sequence: CANOPEE's patterns).
	PO_SCENE_CALL,   // scene `a`, `b` = 1 now, 0 on the next bar
	PO_SCENE_STORE,  // what plays stored in scene `a` (`b` = 1: its cell held, core/SceneHold.hpp)
	PO_SCENE_COPY,   // Duplicate + scene `a`: the scene playing copied there
	PO_SCENE_CLEAR,  // Delete + scene `a`
	PO_SCENE_CHAIN,  // (2026-11-04) scene `a` chains to scene `b` (the same again: off; -1: no chain)
	PO_LINE,         // (corr3) the line `a` edited: 0 S1's sequence, 1 its MELODY, 2 S2's (lineNow)
};
struct PanelEdit {
	uint8_t op = PO_TAP;
	int8_t step = -1;
	int16_t a = 0, b = 0;
};

struct Surface {
	std::unique_ptr<Canopee> owned = std::make_unique<Canopee>();
	Canopee& c = *owned;
	int mode = M_PLAY;

	// Device: the flat page of the tabs shown (0 = none), where each tab was left.
	// (2026-11-03) The engine's Device pages come in the standard tabs after the
	// house's (kBasePages): a change of engine changes how many pages a tab has,
	// so refreshTabs keeps the tab and the sub-page shown, and moves the flat page.
	mutable int devPage = 0;
	mutable core::TabSet tabs = {{1, 1, 1, 3, 3, 4, 2, 1}, "ENGINE"};  // FX: 2/3 INSERT, 3/3 INSERT 2 (core/Insert.hpp)  // MOD: 1/3 the LFO, 2/3 CV IN, 3/3 CV OUT  // MACHINE 2/2 AUTO STORE
	mutable core::TabNav nav;
	// The engine's pages in each standard tab (their index in its Device pages, 1..).
	mutable int8_t engPage[core::TAB_COUNT][kMaxEnginePages] = {};
	mutable uint8_t engCount[core::TAB_COUNT] = {};
	mutable const core::DevicePage* engPagesOf = nullptr;  // the pages they were sorted from
	mutable int engPagesCount = -1;
	mutable int engPagesE = -1;  // (lot 7) of which engine
	mutable const core::DevicePage* panelEnvOf = nullptr;  // (lot 7) panelEnvPages
	mutable int panelEnvN = 0;
	// (corr2 onde, O7, T2 / B7, contract 7) "+" keeps only what has no other place:
	// the engine's first page, then its pages no tab took (the JP-8000's EFFECTS...).
	// Before: "+" showed every page of the engine again (ONDE 54 pages, 16 twice).
	mutable int8_t plusPage[kMaxEnginePages] = {};
	mutable uint8_t plusCount = 0;
	// (dekel vue) The compact tabs (SIMPLE, r1) are gone: every CANOPEE shows
	// the engine's pages in their tabs and on "+", PAS has its CHAIN page. A
	// patch saved SIMPLE ("compactTabs": true) opens EXPERT (Canopee.cpp).

	// GEN / MUTATE (2026-11-03, Lines.hpp): New = MUTATE, Shift + New (let go)
	// = GEN, Shift + New + a pad of the bottom row = GEN in that style, + a pad
	// of row 2 = one kind of MUTATE, Delete + New = back to the anchor.
	bool newHeld = false, genArmed = false;
	core::StylePager stylePager;  // (v2 styles melo) Shift + New + arrows: the page of styles of row 1
	uint32_t genSeed = 1, mutSeed = 1;
	// (ultime) The rule of every machine's GEN / MUTATE:
	//   mutRowAll   Shift + New + row 2 with ALL on pad 1 (a new CANOPEE; a patch
	//               of before keeps its row: key "mutRowAll" absent = off);
	//   genDensity  what GEN of the hand writes (PAS 2/6 GEN, enc 2; 0.5 = before);
	//   genTarget   what GEN writes: the notes (as before), a sound, both (enc 7);
	//   pend*       a GEN / MUTATE / back to the anchor waiting for Core's bar
	//               while the sequence plays (the New button blinks).
	bool mutRowAll = false;
	// (2026-11-13, ultime v2_b) Add Effect on FX SEND/DUCK = the insert of Core's
	// channel CANOPEE is heard on (Instrument::askChannelInsert; Shift = INSERT 2).
	// A new CANOPEE: always ("addFxCore"); a patch of before (key absent): only
	// when the sound edited has no insert (Add Effect did nothing there), else
	// INSERT of the sound as before.
	bool addFxCore = false;
	int channelInsertAsk = 0;  // 1 INSERT, 2 INSERT 2: the module hands it to Core
	/// Add Effect pressed (Instrument's 0xFD): true = taken here (Core's insert asked).
	bool addEffectCore(bool shift) {
		if (!sendPage())
			return false;
		if (!addFxCore && c.sound.layer[c.focus].ins.on())
			return false;
		channelInsertAsk = shift ? 2 : 1;
		guide.say("INSERT%s of Core Vol=back", shift ? " 2" : "");
		return true;
	}
	float genDensity = 0.5f;
	int genTarget = GT_NOTES;
	int genSoundSrc = GSS_FACTORY;  // (r1) a new CANOPEE: DRAW (the module); absent: FACTORY
	int genKeep = GK_OFF;           // (r1) KEEP: nothing, the sounds, the lines
	// (r2) Reiteration 2, keys absent = as before (the module turns them on for a new CANOPEE):
	bool muteBar = false;      // "muteBar" (jeu.md J5): a mute asked while the clock runs lands on the bar
	bool keepRow = false;      // "keepRow" (the charter): PAS 2/6 GEN row 8 = KEEP (pad 1 SOUND, pad 2 CHORDS)
	float genNative = 0.f;     // "genNative" (P1): DRAW moves the engine's own settings this far
	int genEngines = GE_STYLE; // "genEngines" (P1): DRAW's engine among the style's three or all thirteen
	int8_t mutePend[kLayers] = {-1, -1};  // a mute waiting for the bar (-1 none, 0 / 1 the value asked)
	bool runningNow = false;
	bool ranBefore = false;  // (v10) runningNow at the last advance(): Stop seen
	enum PendKind { PEND_NONE, PEND_GEN, PEND_MUTATE, PEND_ANCHOR };
	int pendKind = PEND_NONE, pendArg = 0;
	// (2026-12-10) GEN IN, MUTATE IN and auto-MUTATE (PAS 6/6 CHAIN, encoders 5-8);
	// keys absent = BAR, OFF, 100 %, ANCHOR: a patch of before plays as it did.
	int trigMode = TRIG_BAR;          // "trigMode": the jacks' GEN / MUTATE on Core's bar, or at once
	int autoEvery = 0;                // "autoEvery": index of kAutoEvery (0 = OFF)
	float autoChance = 1.f;           // "autoChance": the chance of a MUTATE at each round due
	int autoMode = AM_ANCHOR;         // "autoMode": ANCHOR (as New) or DRIFT (from the line before)
	uint32_t autoSeed = 0x6A09E667u;  // the dice of Chance (the module draws its own, not saved)
	int autoRounds = 0;               // whole rounds counted since the last one due
	int64_t autoLastEdge = -1;        // the tick (CANOPEE's time) the last round started on
	int64_t coreTickNow = -1;         // Core's tick of now (barTick): an auto-MUTATE lands on its bar
	unsigned autoUndoSerial = ~0u;    // the Undo's serial after the last automatic GEN / MUTATE
	core::HomeCount homeCount;        // (2026-12-10) the DRIFTs since home (Home every; not saved)
	float blinkClock = 0.f;
	uint32_t soundSeed = 0x2545F491u;
	// (corr2 melodie, M2, U35) The law DRAW follows (styleEngine): "drawLaw" in the
	// patch, absent = 1 (a patch of before draws as before); a new CANOPEE: the last
	// (instruments/Canopee.cpp newModuleDefaults). drawLawOnce: a seed given back by
	// hand on Session draws by law 1, for that GEN (rackSeed); 0 = none.
	int drawLaw = kDrawLaw1;
	int drawLawOnce = 0;
	int lawNow() const { return drawLawOnce > 0 ? drawLawOnce : drawLaw; }
	// (lot 0812B couleur) The chorus a GEN of SOUND put on the layer (genChorus), -1
	// none, and what the layer had before: the next GEN puts that back when the
	// hand has not moved it since. Not saved: a patch keeps the chorus it has.
	float genChorusPosed[kLayers] = {-1.f, -1.f};
	float genChorusWas[kLayers] = {0.f, 0.f};
	int genChorusWasMode[kLayers] = {1, 1};
	// Core's mood, as the last event or publication brought it (GEN and MUTATE
	// called from the rack have no context of their own).
	const theory::Scale* moodScale = &theory::mood(0);
	int moodRoot = 0;

	// The pads.
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	push::NotePlaces places;  // (clavier) the pads that hold a note of a MIDI keyboard
	uint8_t refs[128] = {};
	bool latchedNote[128] = {};
	bool latch = false;
	int layout = PL_CHORDS;
	// (v3 POLLEN / SOURCE) Which machine this surface is (the module sets it once,
	// before anything plays), and the gestures of the top row (PL_GESTES): held
	// (the pad down) or kept (Shift + pad, again = off). (lot 0812B) The kept
	// ones are saved ("gestKept"; a POLLEN's FREEZE kept, with its cloud).
	int variant = VAR_CANOPEE;
	uint8_t gestHeld = 0, gestKept = 0;
	uint8_t gestMouse = 0;  // (app) held on its page
	int layoutCount() const { return variant == VAR_CANOPEE ? PL_GESTES : PL_COUNT; }
	const char* machineName() const { return kVariantNames[variant >= 0 && variant < VAR_COUNT ? variant : 0]; }
	/// The gestures as they play, to every engine that sounds (an engine that knows none ignores them).
	void gesturesApply() {
		uint8_t m = static_cast<uint8_t>(gestHeld | gestKept | gestMouse);
		for (int l = 0; l < kLayers; l++) {
			c.hostA(l).gestures(m);
			if (Host* b = c.hostB(l))
				b->gestures(m);
		}
	}
	void gesturePad(int col, bool down, bool shift) {
		if (col < 0 || col >= 8)
			return;
		uint8_t bit = static_cast<uint8_t>(1u << col);
		const char* const* names = variant == VAR_SOURCE ? vox::kSourceGestures : vox::kPollenGestures;
		if (down) {
			if (shift) {
				gestKept ^= bit;
				guide.say("%s %s", names[col], (gestKept & bit) ? "KEPT (Shift+pad = off)" : "off");
			}
			else {
				gestHeld |= bit;
				guide.say("%s (held)", names[col]);
			}
		}
		else
			gestHeld &= static_cast<uint8_t>(~bit);
		gesturesApply();
	}
	/// The touch strip on the engine's own param (POSITION, VOWEL...): true when
	/// an engine that sounds has one (POLLEN, SOURCE only).
	bool stripOwn(float x) {
		if (variant == VAR_CANOPEE)
			return false;
		bool any = false;
		c.locksAside();
		for (int l = 0; l < kLayers; l++) {
			if (!c.heard(l))
				continue;
			Host& h = c.hostA(l);
			int p = h.stripParam();
			if (p < 0 || p >= h.count)
				continue;
			h.setNorm(p, x);
			// (v6 textures, POLLEN) SLOT B followed too: another engine with a strip
			// param of its own takes the strip as well; the same engine (A and B one
			// host, a morph between them) gets the value in both snapshots, not only
			// the edited one (the morph pulled the strip back towards B).
			if (Host* b = c.hostB(l)) {
				int pb = b->stripParam();
				if (pb >= 0 && pb < b->count)
					b->setNorm(pb, x);
			}
			c.sync(l);
			if (c.sameEngineB(l) && h.sound(p)) {
				c.snap(l, 0).v[p] = h.get(p);
				c.snap(l, 1).v[p] = h.get(p);
			}
			any = true;
		}
		c.locksBack();
		return any;
	}
	int voicing = V_CLOSE;
	int flavor = 0;          // one finger: index in kAllFlavors
	bool lead = true;        // voice leading
	theory::Chord lastChord;
	int litRow = -1, litCol = -1;
	int octave = 0;
	bool deleteHeld = false, duplicateHeld = false, repeatHeld = false, fixedHeld = false;
	core::RecTaps recTaps;  // (2026-11-04) STEP REC: Delete alone = rest, Duplicate alone = tie

	// Clip: the step held, the gestures on it, the pen.
	int heldStep = -1;
	// (2026-11-19, MIX) 64 steps: the page of 32 the pads show (rows 8-5),
	// chosen by hand (Left / Right, Shift in a line per layer). Not saved.
	int stepView = 0;
	int stepPages() const { return core::pagesOf(line().len()); }
	int viewPage() const {
		int p = stepPages();
		return stepView < 0 ? 0 : (stepView >= p ? p - 1 : stepView);
	}
	/// The page of steps `to` (clamped), said.
	void showStepPage(int to) {
		int pages = stepPages();
		stepView = to < 0 ? 0 : (to >= pages ? pages - 1 : to);
		heldStep = -1;
		int first = core::kStepsPerPage * stepView;
		int last = first + core::kStepsPerPage < line().len() ? first + core::kStepsPerPage : line().len();
		if (last > first + 1)
			guide.say("PAGE %d/%d: steps %d-%d", stepView + 1, pages, first + 1, last);
		else
			guide.say("PAGE %d/%d: step %d", stepView + 1, pages, last);
	}
	float heldTime = 0.f;
	bool stepCreated = false, stepEdited = false;
	int dupSource = -1;
	int holdKeys = 0;        // keys down since the step was held: its chord
	int pen[Seq::kNotes] = {60, -1, -1, -1, -1, -1};
	int penCount = 1;
	float previewLeft = 0.f;
	int preview[Seq::kNotes] = {};
	int previewCount = 0;
	bool recKept = false;    // step record: one entry of Undo for the take
	bool takeFree = false;   // (lot 1212, longueurs) Fixed Length + Record (PlayWrite's, the module copies it in)

	// "+" from Note or Track: the engine's own row and scene buttons, on pads.
	bool hostPad[3 * push::kPadCols] = {};

	// The scene buttons: how long each has been held (-1 = up).
	// (patterns32) by scene (A1-D8): a button is the scene of the rack's page shown.
	float sceneHeld[Canopee::kScenes];
	bool sceneActed[Canopee::kScenes] = {};
	bool sceneShift[Canopee::kScenes] = {};

	// The strip.
	bool stripTouched = false, stripBend = false;

	// (2026-11-05, the live batch, the charter § live)
	bool muteHeld = false, soloHeld = false;  // Mute / Solo held (Push Core forwards them): + Track's row
	bool fillByAccent = false, fillByRow = false;  // FILL held: Shift + Accent, Note's 8th button
	int pendingEngine = -1;   // SOURCE, Engine turned: shown, loaded when the encoder is let go
	int pendingScene = -1;    // (corr3) ... for this scene: another came, it is dropped
	bool shiftNow = false;    // (corr3) Shift as the last event had it (autoTarget: the second set of Track)
	float pendingLeft = 0.f;  // ... or after this long without a turn
	static constexpr float kEngineWait = 0.6f;
	int splitLearn = 0;       // a finger on MACHINE Split (1) / VelSplit (2): a key played sets it

	// The browser (the house list, open): where the pads send it. The module
	// moves the list's highlight to `browseJump` (-1 = nothing asked).
	bool browseOpen = false;
	int browseCat = 0, browseMachine = -1;
	int browseJump = -1;
	// The factory sound each layer stands on (SOURCE, Sound), -1 = none.
	int (&soundIndex)[kLayers] = c.soundAt;

	core::Guide guide;

	// The sequence on the panel: what it draws (publishSeq), what it asks (the
	// UI thread pushes, the audio thread takes: takePanelEdits).
	SeqShown seqShown;
	SpscQueue<PanelEdit, 64> panelEdits;

	// The editor of the panel (core/Editor.hpp): what it asks (taken by
	// takeEditorAsks on the audio thread), what it shows (publishEditor).
	core::EditorLink editor;
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument::userBank_)
	// Where each MOD jack plays now, by the editor's ref (-1 = nowhere), and at what.
	std::atomic<int> editModRef[core::kModIns];
	std::atomic<float> editModValue[core::kModIns];

	// CANOPÉE's own sounds (Patches.hpp), built once.
	Sound own[kOwnCount];

	// The bank (User): the sound when User was pressed, the one read from a file.
	Canopee::UserSound userSnap, userIn;

	Surface() {
		c.routeLfo = &routeLfo;
		c.roundHook = &Surface::roundThunk;  // (2026-12-10) auto-MUTATE counts the rounds
		c.roundHookArg = this;
		c.playGet = [](void* s, int k) { return static_cast<Surface*>(s)->playValue(k); };
		c.playSet = [](void* s, int k, float v) { static_cast<Surface*>(s)->playBack(k, v); };
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		for (float& h : sceneHeld)
			h = -1.f;
		for (int s = 0; s < core::kModIns; s++) {
			editModRef[s].store(-1, std::memory_order_relaxed);
			editModValue[s].store(0.f, std::memory_order_relaxed);
		}
		auto b = std::make_unique<OwnBuilder>(c);
		b->build();
		for (int i = 0; i < kOwnCount; i++)
			own[i] = b->out[i];
		c.library.build(b->cats, kOwnCount);
		c.ownSounds = kOwnCount;
		// The eight scenes open on CANOPÉE's first eight sounds, so that Session
		// has something to move from the first minute. (2026-11-05) The module
		// starts empty (startEmpty); this stays the Rack-free machine of the tests
		// and what a patch with no scenes saved gets (ownScenes).
		ownScenes();
		c.undo.clear();
		editor.showChains(true);  // the panel's scenes: "Chain to..." (2026-11-04)
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, 2, kAppWords, AW_COUNT, kAppHeads, 7);
		editor.steps.lockKey = [](int ln, int i) { return (ln + 1) * Seq::kSteps + i; };
#endif
		refreshTabs();
		modTable(&c);  // built here, from these hosts, not on the audio thread
	}

	/// The eight scenes on CANOPEE's first eight sounds (as stored by hand too).
	void ownScenes() {
		for (int i = 0; i < Canopee::kScenes; i++) {
			c.scenes[i] = Canopee::Scene();
			c.scenes[i].used = i < push::kSceneButtons && i < kOwnCount;  // (patterns32) the eight of before: A1-A8
			if (c.scenes[i].used)
				c.scenes[i].sound = own[i];
			c.hand[i] = c.scenes[i];
		}
	}
	/// The empty sound of this machine. (v3 POLLEN / SOURCE) Empty too, but the engines waiting are
	/// theirs (POLLEN: GRAINS twice; SOURCE: the VP-330, then CHOIR) and the pads are KEYS+GEST:
	/// Device > SOURCE, Browse or GEN turn SON 1 on in its engine.
	Sound startSound() const {
		Sound s = c.emptySound();
		if (variant == VAR_CANOPEE)
			return s;
		const int home[2] = {variant == VAR_POLLEN ? E_GRAINS : E_VOCODER, variant == VAR_POLLEN ? E_GRAINS : E_CHOIR};
		for (int l = 0; l < kLayers; l++) {
			s.a[l].engine = home[l];
			std::memcpy(s.a[l].v, c.opening[home[l]], sizeof(s.a[l].v));
		}
		return s;
	}
	/// (2026-11-05, the charter § live 9) A new CANOPEE (the module added,
	/// Initialize): no sound (both off, emptySound), no scene, no step, no
	/// arpeggio, nothing chained; the display says how to fill it. No entry of
	/// Undo. The audio thread (or before it runs).
	void startEmpty(bool here = false) {
		c.allNotesOff();
		c.stopGlides();
		c.loadSound(startSound(), "empty");
		if (variant != VAR_CANOPEE) {
			layout = PL_GESTES;
			gestHeld = gestKept = 0;
		}
		if (!here) for (int i = 0; i < Canopee::kScenes; i++) {
			c.scenes[i].used = false;
			c.hand[i].used = false;
		}
		if (!here) c.scene = -1;
		c.sceneQueued = -1;
		c.queuedQuiet = false;
		c.noKeep = -1;
		c.resting = false;
		c.wakeTo = -1;
		if (!here) c.patchChain(nullptr);
		c.seq.clearAll();
		c.seq.length = core::metergen::barLength(16, Seq::kSteps);  // (lot2012 mesure2b) a bar of the meter
		c.seq.playing = false;
		c.seq.record = false;
		c.seqLo.clearAll();
		c.seqLo.length = c.seq.length;
		c.seqMel.clearAll();  // (lot1512 liste)
		c.seqMel.length = c.seq.length;
		c.seq.rate = c.seqLo.rate = c.seqMel.rate = Seq().rate;  // (an2212 robot) clearAll() keeps it
		c.editMel = false;
		c.melAnchor = LineAnchor();
		c.lines = LineSettings();
		for (int l = 0; l < kLayers; l++) {
			c.anchor[l] = LineAnchor();
			c.mute[l] = false;
			soundIndex[l] = -1;
		}
		c.solo = -1;
		c.loMute = false;
		mutePend[0] = mutePend[1] = -1;
		soloPend = kNoSoloPend;
		seqPend = false;
		c.setArp(false);
		c.arp.latch = false;
		c.morphTarget = c.morph = 0.f;
		c.energyOwn = 0.f;
		c.rackNrg = RN_ENERGY;  // (lot 0812B) a new CANOPEE follows the rack ENERGY as the others (was OFF; a patch keeps its own)
		c.focus = kUpper;
		c.editB = false;
		c.loaded = -1;
		latch = false;
		if (!here) c.undo.clear();
		else if (c.scene >= 0) {
			c.fillScene(c.scenes[c.scene]);
			c.hand[c.scene] = c.scenes[c.scene];
		}
		engineChanged();
	}
	/// (2026-11-05, the charter § live 4) The rack FILL of Session.
	void rackFill(bool on) { c.setFill(false, on); }
	/// (2026-11-05, the charter § live 2) Session's Select + scene: scene n as stored by hand.
	bool reloadStoredScene(int n, bool running) {
		bool ok = c.reloadScene(n, running, false);
		if (ok && !running)
			engineChanged();
		return ok;
	}
	/// (2026-11-05) What Browse loads into: "SOUND" (1 SON), "SOUND>S1", "SOUND>S2".
	const char* browseWhere() const {
		if (c.combine() == CB_ONE && c.sonEdited() == 0)
			return "SOUND";
		return c.sonEdited() == 1 ? "SOUND>S2" : "SOUND>S1";
	}

	// --- context ---------------------------------------------------------------------
	/// The line Clip, Record and the panel's sequencer edit: the sequence, or
	/// LOWER's own line (a line per layer, LOWER edited).
	Seq& line() { return c.editLine(); }
	const Seq& line() const { return c.editLine(); }
	/// Core's mood, kept for GEN and MUTATE.
	void moodFrom(const Context& ctx) {
		if (ctx.scale)
			moodScale = ctx.scale;
		moodRoot = ctx.root;
		c.followKey(moodRoot, static_cast<int>(moodScale - &theory::mood(0)));  // (lot 0812B, C3) the lines in Core's key
	}
	Host& edited() { return c.edited(); }
	const Host& edited() const { return c.edited(); }
	int engine() const { return c.editedEngine(c.focus); }
	const InstrumentInfo& instrument() const { return c.editedInfo(c.focus); }
	void say(const char* text) { guide.say("%s", text); }
	/// (lot2012 atelier2) ATELIER's SEND: a sound posted for this machine (its
	/// variant's target, or ALL) goes to the edited sound of the focused layer
	/// (Canopee::ondeReceive). Polled by the module (every 256 samples, the
	/// audio thread): the bus is a seqlock, nothing waits, nothing allocated.
	/// (1.7) An address: SOUND 1 or SOUND 2 of this machine alone, the sound the pages edit left as it is.
	uint32_t ondeSeen = onde::SendBus::get().now();
	int64_t sendId = -1;  // the module's id
	int sendKind() const { return variant == VAR_POLLEN ? onde::SEND_POLLEN : variant == VAR_SOURCE ? onde::SEND_SOURCE : onde::SEND_CANOPEE; }
	bool ondeInbox() {
		float v[onde::P_COUNT];
		int at = core::kSendOpen;
		uint32_t ticket = 0;
		float gain = 1.f;
		char n[onde::SendBus::kName];
		if (!onde::SendBus::get().take(ondeSeen, sendId, sendKind(), v, at, ticket, n, &c.ondeIn, &gain))
			return false;
		const bool told = at == 0 || at == 1;
		const int son = told ? at : c.sonEdited();
		SonScope here(c, son);  // that sound edited until the end of this
		c.ondeReceive(v, n);  // keep(): the Undo holds the tables of before
		c.ondeSentTo(c.ondeIn);  // (lot2012 atelier4) its USER 1-8 and DRAWN
		// (1.6) As loud as a sound of GEN: the gain its GEN gave it in ATELIER was left behind (up to 15 dB),
		// and its circuit is LADDER here (up to 11). From that gain, then heard, before its first note if it can.
		if (c.editSnap(c.focus) == 0) {
			levelStart(c.focus, gain);
			firstLevelAsk(c.focus);
		}
		if (told)
			guide.say("%s: %.15s from ATELIER%s", kSonNames[son], n, son == 1 && c.combine() == CB_ONE ? ", 1 SOUND plays alone" : "");
		else
			guide.say("ONDE: %.15s from ATELIER", n);
		core::SendTickets::get().landed(ticket, son);
		return true;
	}

	// --- Device: the eight tabs -------------------------------------------------------
	/// "+" has as many pages as the engine edited (its first page and its Device
	/// pages); each standard tab its own and, after them, the engine's pages its
	/// name gives it (enginePageTab). The tab and sub-page shown stay where they
	/// are when the counts change (another engine): the flat page follows.
	void refreshTabs() const {
		const core::DeviceMap& m = edited().shownPages();  // (lot 7) every envelope behind AMPLI
		int shownTab = tabs.tabOf(devPage), shownSub = tabs.subOf(devPage);
		if (m.pages != engPagesOf || m.count != engPagesCount || edited().engine != engPagesE) {
			engPagesOf = m.pages;
			engPagesCount = m.count;
			engPagesE = edited().engine;
			std::memset(engCount, 0, sizeof(engCount));
			plusCount = 0;
			dealEnginePages(engPagesE, m, [&](int k, int t, int) {
				if (t == core::TAB_PLUS)
					plusPage[plusCount++] = static_cast<int8_t>(k);
				else
					engPage[t][engCount[t]++] = static_cast<int8_t>(k);
			});
		}
		core::TabSet was = tabs;
		// (2026-11-05) Tab 8 is named after the engine edited ("+JUNO", "+DX7").
		tabs.plusName = instrumentWord(c.editedInstrument(c.focus));  // (corr surface) a word, not the tag
		for (int t = 0; t < core::TAB_PLUS; t++)
			tabs.pages[t] = static_cast<uint8_t>(kBasePages[t] + engCount[t] + (t == core::TAB_FILTRE ? 1 : 0));  // (lot2012 filtres2) + the layer's filter
		int n = 1 + plusCount;  // (corr2 onde, O7) its first page and the pages of no tab
		tabs.pages[core::TAB_PLUS] = static_cast<uint8_t>(n > kMaxEnginePages ? kMaxEnginePages : n);
		if (std::memcmp(was.pages, tabs.pages, sizeof(tabs.pages)) != 0) {
			if (shownTab >= 0) {
				int s = shownSub >= tabs.pages[shownTab] ? tabs.pages[shownTab] - 1 : shownSub;
				devPage = nav.shown = tabs.page(shownTab, s);
				nav.sub[shownTab] = static_cast<uint8_t>(s < 0 ? 0 : s);
			}
			for (int t = 0; t < core::TAB_COUNT; t++)
				if (tabs.pages[t] > 0 && nav.sub[t] >= tabs.pages[t])
					nav.sub[t] = static_cast<uint8_t>(tabs.pages[t] - 1);
		}
	}
	/// (corr2 onde, O7, contract 7) Sub-page `sub` of "+" as a patch saved before
	/// the twins left it (the engine's page `sub`, 0 its first) -> where that page
	/// is now: its tab and sub-page there (`tab`, the return), "+" when no tab took it.
	int plusSubFromBefore(int sub, int& tab, int engineNow = -1) const {
		tab = core::TAB_PLUS;
		if (sub <= 0)
			return 0;
		// The pages of the engine the patch edits (its sound may not be loaded yet:
		// `engineNow`), dealt as refreshTabs deals them.
		const int e = engineNow >= 0 && engineNow < E_COUNT ? engineNow : edited().engine;
		const Host& h = c.hostOf(c.focus, e);
		const int want = canopee::shownFromOwn(h, sub);  // (lot 7) the page that has now what it had
		int found = 0;
		dealEnginePages(e, h.shownPages(), [&](int k, int t, int rank) {
			if (k != want)
				return;
			tab = t;
			found = t == core::TAB_PLUS ? 1 + rank : kBasePages[t] + rank;
		});
		return found;
	}
	/// (lot 7) A tab and sub-page of a patch saved before the envelopes were behind
	/// AMPLI ("plusPages": 2): the page of the engine it showed, where it is now.
	int engineSubFromBefore(int sub, int& tab, int engineNow = -1) const {
		if (tab < 0 || tab >= core::TAB_COUNT || tab == core::TAB_FX)
			return sub;
		const int base = tab == core::TAB_PLUS ? 1 : kBasePages[tab];
		if (sub < base)
			return sub;
		const int e = engineNow >= 0 && engineNow < E_COUNT ? engineNow : edited().engine;
		const Host& h = c.hostOf(c.focus, e);
		int was = 0, hadThere = 0;
		dealEnginePages(e, h.pages(), [&](int k, int t, int rank) {
			if (t != tab)
				return;
			hadThere++;
			if (rank == sub - base)
				was = k;
		});
		if (was > 0)
			return plusSubFromBefore(was, tab, e);
		if (tab != core::TAB_FILTRE)
			return sub;
		int hasNow = 0;  // the layer's filter, after the engine's pages of FILTRE
		dealEnginePages(e, h.shownPages(), [&](int, int t, int) { hasNow += t == core::TAB_FILTRE ? 1 : 0; });
		return sub - hadThere + hasNow;
	}
	bool paged() const { return devPage > 0; }
	int tabShown() const { return tabs.tabOf(devPage); }
	int subShown() const { return tabs.subOf(devPage); }
	/// The page of the engine edited shown (0 = its first page, on "+" only;
	/// 1.. its Device pages, on "+" or in the tab its name gives it), -1 = none.
	int nativeSub() const {
		if (!paged())
			return -1;
		int t = tabShown(), s = subShown();
		if (t == core::TAB_PLUS)
			return s <= 0 ? 0 : (s - 1 < plusCount ? plusPage[s - 1] : -1);  // (corr2 onde, O7)
		if (t < 0 || t >= core::TAB_PLUS || s < kBasePages[t] || s - kBasePages[t] >= engCount[t])
			return -1;
		return engPage[t][s - kBasePages[t]];
	}
	/// What the encoders turn: the tab shown, or "+" on a page of the engine in a standard tab.
	int pageTab() const { return nativeSub() >= 0 ? static_cast<int>(core::TAB_PLUS) : tabShown(); }
	/// The house's sub-page shown in its tab (-1: a page of the engine there).
	int baseSub() const {
		int t = tabShown(), s = subShown();
		return t >= 0 && t < core::TAB_PLUS && s >= kBasePages[t] ? -1 : s;
	}
	/// (2026-11-04) PAS 3/4 CLIP and PAS 4/4 STEP: the tools of Clip in Device.
	bool clipPage() const { return paged() && tabShown() == core::TAB_PAS && subShown() == kPasClip; }
	bool stepPage() const { return paged() && tabShown() == core::TAB_PAS && subShown() == kPasStep; }
	bool chainPage() const { return paged() && tabShown() == core::TAB_PAS && subShown() == kPasChain; }
	/// CHAIN's Next and Times (of the scene playing) on columns `at`, `at` + 1 (PAS CHAIN's 1-2).
	void chainColumns(core::Canvas& cv, int at) const {
		char value[16];
		int s = c.scene;
		for (int e = 0; e < 2; e++) {
			value[0] = 0;
			if (e == 0)
				std::snprintf(value, sizeof(value), "%s", s >= 0 && c.chain.chained(s) ? "" : "--");
			if (e == 0 && s >= 0 && c.chain.chained(s))
				std::snprintf(value, sizeof(value), "%s", session::sceneTag(c.chain.next(s)));
			if (e == 1 && s >= 0)
				std::snprintf(value, sizeof(value), "x%d", c.chain.times(s));
			else if (e == 1)
				std::snprintf(value, sizeof(value), "--");
			cv.setColumn(1, at + e, kChainLabels[e]);
			cv.setColumn(2, at + e, value);
		}
	}
	/// FX 2/3 INSERT and 3/3 INSERT 2: the insert of the layer edited.
	bool insPage() const { return paged() && tabShown() == core::TAB_FX && subShown() >= 1 && subShown() <= 2; }  // (final) 2-3, whatever follows them
	/// (2026-11-05) FX 4/5 SEND/DUCK.
	bool sendPage() const { return paged() && tabShown() == core::TAB_FX && subShown() == kFxSendSub; }
	/// (2026-11-05, son) FX 5/x ECHO+RVB: the detail of the sound's echo and reverb.
	bool fxDetailPage() const { return paged() && tabShown() == core::TAB_FX && subShown() == kFxDetailSub; }
	/// The FX setting encoder `i` of the FX page shown turns (the sends' page or ECHO+RVB), -1 = none.
	int fxAt(int i) const {
		if (lfPage())  // (lot2012 filtres2) MODEL, CUTOFF, RESO, KEYTRK, ENV; (29/12) F.AMT, F.DEC, DRIVE
			return i >= 0 && i < 8 ? Canopee::kFxLfModel + i : -1;
		if (!paged() || tabShown() != core::TAB_FX)
			return -1;
		if (subShown() == kFxSendSub)  // (final) Send A / Send B: locks and MOD targets as the others
			return i == 0 ? Canopee::kFxSendA : (i == 1 ? Canopee::kFxSendB : -1);
		if (subShown() == kFxSendsSub) {  // (v1 coherence) SENDS A-D
			// (lot1512 son, 1) 5-7: the sound's FOLD, SYMM, F.ENV (core/MeloFold.hpp)
			static const int kS[8] = {Canopee::kFxSendA, Canopee::kFxSendB, Canopee::kFxSendC, Canopee::kFxSendD, Canopee::kFxFold, Canopee::kFxFoldSym, Canopee::kFxFoldEnv, -1};
			return i >= 0 && i < 8 ? kS[i] : -1;
		}
		return subShown() == 0 ? i : subShown() == kFxDetailSub ? Canopee::fxDetailOf(i) : -1;
	}
	int insSub() const { return subShown() - 1; }
	/// (lot2012 filtres2) FILTRE's last page, after the engine's own: the filter of the
	/// layer edited (Canopee::kFxLfModel..kFxLfEnv), whatever its engine.
	bool lfPage() const {
		return paged() && tabShown() == core::TAB_FILTRE && subShown() == kBasePages[core::TAB_FILTRE] + engCount[core::TAB_FILTRE];
	}
	/// (lot2012 filtres2) FILTRE's common page of an engine with no filter of its own (DX7,
	/// CZ-101...): Cutoff and Reso turn the layer's filter while its MODEL is not OFF.
	int lfRedirect(int i) const {
		if (!paged() || tabShown() != core::TAB_FILTRE || baseSub() != 0 || i < 0 || i > 1)
			return -1;
		return lfSlot(c.focus, C_CUTOFF + i);
	}
	/// (lot2012 filtres2) The FX setting encoder `i` of FILTRE turns (its last page, or a redirect), -1 = none.
	int filtreFx(int i) const { return lfPage() ? fxAt(i) : lfRedirect(i); }
	/// (lot2012 filtres2) A turn on the layer's filter; MODEL says what it is.
	void lfTurn(int l, int k, int delta, bool fine) {
		if (k == Canopee::kFxLfModel)  // (familles) by families, Shift = the next one
			c.sound.layer[l].lfModel = static_cast<float>(core::ownFilterTurn(core::ownFilterModel(c.sound.layer[l].lfModel), delta, fine));
		else
			fxTurn(l, k, delta, fine);
		if (k == Canopee::kFxShAmt || k == Canopee::kFxShDec) {  // (29/12) its envelope needs it
			LayerSettings& s = c.sound.layer[l];
			const bool off = core::ownFilterModel(s.lfModel) == 0;
			if (canopee::layerShapeSet(s.shape, Canopee::shapeOfFx(k)))
				c.shapeWake(l, Canopee::shapeOfFx(k));
			if (off && core::ownFilterModel(s.lfModel) != 0)
				guide.say("S%d FILTER: %s", c.sonEdited() + 1, core::ownFilterName(core::ownFilterModel(s.lfModel)));
		}
		if (k == Canopee::kFxLfModel) {
			const int m = core::ownFilterModel(c.sound.layer[l].lfModel);
			guide.say("S%d FILTER: %s", c.sonEdited() + 1, m ? core::ownFilterName(m) : "OFF");
		}
	}
	/// "+" from Note or Track: the pads are the engine's row and scene buttons.
	/// (corr2 onde, O11, U46) An engine with no button of its own (ONDE, GRAINS...:
	/// its rows 6-8 would be dark) keeps the keyboard under the fingers on "+".
	bool engineView() const { return paged() && tabShown() == core::TAB_PLUS && mode != M_STEP && engineButtons(); }
	bool engineButtons() const {
		core::Canvas own, shifted;
		Context x;
		edited().render(own, x);
		x.shift = true;
		edited().render(shifted, x);
		for (int col = 0; col < push::kPadCols; col++)
			for (const push::TriState* t : {&own.lower[col], &shifted.lower[col], &own.scene[col]})
				if (t->led != push::Led::Off && t->color != push::ButtonColor::Off)
					return true;
		for (int i = 0; i < 3 * push::kPadCols; i++)
			if (hostPad[i])
				return true;  // a button held: its release goes to the engine
		return false;
	}
	/// For Core's Device button (Instrument::ownDevicePages).
	int devicePages() const {
		refreshTabs();
		return 1 + tabs.total();
	}
	int devicePageShown() const { return devPage; }
	/// Core's Device button: 0 = the pages closed, a flat page of the tabs, or
	/// Instrument's asks: 0xFF Device (the next sub-page of the tab shown, or
	/// the tab shown last), 0xFE Shift + Device, 0xFD Add Effect (FX).
	void devicePage(int q) {
		// A flat page counted on the tabs as they were (another engine since): the same tab and sub-page.
		if (q > 0 && q < 0xFD) {
			int t = tabs.tabOf(q), s = tabs.subOf(q);
			refreshTabs();
			if (t >= 0)
				q = tabs.page(t, s);
		}
		else
			refreshTabs();
		liveDevice(q);
		if (q == 0xFF || q == 0xFE) {
			bool back = q == 0xFE;
			q = nav.next(tabs, back);
			if (emptyBase(q))
				q = back ? tabs.page(core::TAB_FILTRE, tabs.pages[core::TAB_FILTRE] - 1) : q + 1;
		}
		else if (q == 0xFD)  // Add Effect: INSERT when the layer edited has an effect, else FX
			q = c.sound.layer[c.focus].ins.on() ? tabs.page(core::TAB_FX, 1) : tabs.page(core::TAB_FX, nav.sub[core::TAB_FX]);
		q = q < 0 ? 0 : (q > tabs.total() ? tabs.total() : q);
		bool viewBefore = engineView();
		nav.show(tabs, q);
		devPage = q;
		if (engineView() != viewBefore)
			releaseHostPads();
		if (paged()) {
			char t[24];
			// Only the live header owns the page number. A flash lasts two seconds.
			tabs.tabName(tabShown(), t, sizeof(t));
			guide.hush(t);
			if (nativeSub() >= 0) {
				char name[16];
				nativeName(nativeSub(), name, sizeof(name));
				// (corr2 onde, O8, G23) the page's name in its own slot, not glued across
				if (std::strlen(t) + 1 + std::strlen(name) > 16)
					guide.say("%-16s %.16s", t, name);
				else
					guide.say("%s %s", t, name);
			}
			else if (clipPage() || stepPage())
				guide.say("%s %s", t, clipPage() ? core::kClipPageName : core::kStepPageName);
			else if (chainPage())
				guide.say("%s CHAIN", t);
			else if (lfPage())  // (lot2012 filtres2)
				guide.say("%s LAYER FILTER", t);
		}
	}
	/// A button of the row above the pads while a page is up: that tab.
	void tabPress(int tab) {
		if (nav.press(tabs, tab))
			devicePage(skipEmpty(nav.shown));
	}
	/// (2026-11-05) A common page with nothing on it for the engine edited (FILTRE
	/// of the DX7, the CZ-101, the Solina: Cutoff, Reso, Env Amt all "--") is
	/// passed over when the engine has pages of its own in that tab.
	bool emptyBase(int page) const {
		int t = tabs.tabOf(page), sub = tabs.subOf(page);
		if (t != core::TAB_FILTRE || sub != 0 || engCount[t] == 0)
			return false;
		if (core::ownFilterModel(c.sound.layer[c.focus].lfModel) != 0)
			return false;  // (lot2012 filtres2) Cutoff and Reso turn the layer's filter there
		for (int k = 0; k < 3; k++)
			if (commonMapped(engine(), C_CUTOFF + k))
				return false;
		return true;
	}
	int skipEmpty(int page) const { return emptyBase(page) ? page + 1 : page; }
	/// (2026-11-05) The name of the next page of the tab shown, when a common
	/// page has the engine's own after it ("> HPF+VCF"), "" = none.
	bool nextEnginePage(char* buf, size_t size) const {
		int t = tabShown(), sub = subShown();
		buf[0] = 0;
		if (!paged() || t < 0 || t >= core::TAB_PLUS || sub != 0 || engCount[t] == 0)
			return false;
		nativeName(engPage[t][0], buf, size);
		return buf[0] != 0;
	}
	/// The name of page `p` of the engine edited: its first page is its tag.
	void nativeName(int p, char* buf, size_t size) const {
		if (p <= 0)
			std::snprintf(buf, size, "%s", instrument().tag);
		else
			edited().pageTitle(p, buf, size);  // (lot 7) "OP3 RATES", "DCA1 ST1-3"; "" = none
	}
	/// (lot 7) Encoder `i` turns the VIEW of the engine's page shown (the operator, the envelope), no setting of the sound.
	bool viewTurned(int i) const { return edited().viewParam() >= 0 && pageTab() == core::TAB_PLUS && nativeParam(i) == edited().viewParam(); }
	/// What the view says once turned ("LINE 2 is silent"); nothing otherwise.
	void viewSay() {
		char msg[40];
		edited().viewHint(msg, sizeof(msg));
		if (msg[0])
			say(msg);
	}
	/// (ergo) INIT (Delete + Browse): Canopee::soundInit, its routes off; what still moves it said.
	void soundInit() {
		c.soundInit();
		engineChanged();
		const int e = c.editedEngine(c.focus);
		if (c.editSnap(c.focus) == 0 && e >= 0) {  // its level: as a sound drawn (the engines bare are 30 dB apart)
			levelStart(c.focus, 1.f);
			firstLevelAsk(c.focus);
		}
		if (const int left = c.mod.initMods(modTable(), kModShown[c.focus], true))
			guide.say("INIT %s  %d MOD still on", instrument().label, left);
		else
			guide.say("INIT %s: bare, no FX", instrument().label);
	}
	/// The engine changed under "+": its pages again.
	void engineChanged() {
		refreshTabs();
		if (tabShown() == core::TAB_PLUS && subShown() >= tabs.pages[core::TAB_PLUS])
			devicePage(tabs.page(core::TAB_PLUS, 0));
		if (devPage > tabs.total())
			devicePage(tabs.total());
	}

	// --- notes of the pads ---------------------------------------------------------------
	void noteOn(int note, int vel, const Context& ctx, int64_t tick) {
		if (note < 0 || note > 127)
			return;
		if (latchedNote[note]) {
			latchedNote[note] = false;
			refs[note]--;
			c.stop(note, ctx.running);
		}
		refs[note]++;
		c.play(note, vel, ctx.running, tick);
	}
	void noteOff(int note, const Context& ctx) {
		if (note < 0 || note > 127 || refs[note] == 0)
			return;
		refs[note]--;
		c.stop(note, ctx.running);
	}
	void releaseLatched(const Context& ctx) {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n]) {
				latchedNote[n] = false;
				noteOff(n, ctx);
			}
	}
	bool anyPadDown() const {
		for (bool d : padDown)
			if (d)
				return true;
		return false;
	}
	/// (final) The register the chords of the pads are led in: the walls of the
	/// chords built on `tonic` (theory::registerOf), opened to the chord as the
	/// pad builds it (a Wide or a Low flavour, a Spread or an Open voicing reach
	/// further than a triad: they are never pulled in). No voice is led beyond
	/// them, so a progression played for an hour stays where it started.
	/// The high wall is a twelfth above the tonic (theory's 26 semitones, made
	/// for the lines, let a Drop 2 triad open to 65 84 93 for good).
	static constexpr int kPadHigh = 19;
	static theory::Register padRegister(const theory::Chord& plain, int tonic) {
		theory::Register reg = theory::registerOf(tonic);
		reg.high = tonic + kPadHigh;
		if (plain.size > 0) {
			int lo = plain.pitches[0], hi = plain.pitches[plain.size - 1];
			reg.low = lo < reg.low ? lo : reg.low;
			reg.bassHigh = lo > reg.bassHigh ? lo : reg.bassHigh;
			reg.high = hi > reg.high ? hi : reg.high;
		}
		return reg;
	}
	/// (final) theory::voiceLead lets a voice that is already beyond a wall
	/// wander out there (it only never goes further out): a Spread or a Drop 2
	/// opened a triad to 65 84 93 and stayed. The chords of the pads are pulled
	/// back by octaves, a voice at a time, onto a pitch no other voice has.
	static void keepInside(theory::Chord& ch, const theory::Register& reg) {
		auto taken = [&](int p, int self) {
			for (int i = 0; i < ch.size; i++)
				if (i != self && ch.pitches[i] == p)
					return true;
			return false;
		};
		for (int i = 0; i < ch.size; i++) {
			int& p = ch.pitches[i];
			while (p > reg.high && p - 12 >= reg.low)
				p -= 12;
			while (p < reg.low && p + 12 <= reg.high)
				p += 12;
			if (taken(p, i) && p - 12 >= reg.low && !taken(p - 12, i))
				p -= 12;
			else if (taken(p, i) && p + 12 <= reg.high && !taken(p + 12, i))
				p += 12;
		}
		ch.sort();
	}
	/// The tonic the last chord was led around (kNoTonic: none yet). Another
	/// octave (the Octave buttons, a key of ONE FINGER an octave further): the
	/// chain moves there as a whole, by octaves, before the next chord is led.
	static constexpr int kNoTonic = 1 << 20;
	int leadTonic = kNoTonic;
	/// A chord voiced as the voicing asks, then led from the last one inside
	/// the register of `tonic` (the pitch of degree I in the octave played).
	/// (final) Without the register the chain wandered: the bass an octave down
	/// and the top up at each pass of Am F C G, 14 Hz and 8 kHz after 48 bars.
	theory::Chord voiced(theory::Chord ch, int tonic) {
		switch (voicing) {
			case V_SPREAD: theory::spread(ch, 1); break;
			case V_DROP2:
				if (ch.size >= 3) {
					ch.pitches[ch.size - 2] -= 12;
					ch.sort();
				}
				break;
			case V_OPEN:
				for (int i = 1; i < ch.size; i += 2)
					ch.pitches[i] += 12;
				ch.sort();
				break;
			default: break;
		}
		if (lead && lastChord.size > 0) {
			if (leadTonic != kNoTonic && leadTonic != tonic && (tonic - leadTonic) % 12 == 0)
				for (int i = 0; i < lastChord.size; i++)
					lastChord.pitches[i] += tonic - leadTonic;
			theory::Register reg = padRegister(ch, tonic);
			ch = theory::voiceLead(lastChord, ch, &reg);
			keepInside(ch, reg);
		}
		leadTonic = tonic;
		lastChord = ch;
		return ch;
	}
	/// What a pad plays: the keyboard, a chord (rows 5-8 of CHORDS, or a
	/// keyboard pad in ONE FINGER). The layout of Note, from any mode.
	int notesOf(int row, int col, const Context& ctx, int8_t* out) {
		for (int i = 0; i < kChordNotes; i++)
			out[i] = -1;
		bool chordRow = layout == PL_CHORDS && row >= kKeyRows;
		int degree = col + kRowDegrees * row;
		if (layout == PL_ONEFINGER || chordRow) {
			theory::Chord ch = chordRow ? theory::buildChord(*ctx.scale, ctx.root, col, kRowFlavors[row - kKeyRows], octave)
			                            : theory::buildChord(*ctx.scale, ctx.root, degree, kAllFlavors[flavor & 7], octave - 1);
			// The tonic of the octave this pad plays in: CHORDS' rows all in one
			// octave, a key of ONE FINGER in the octave of its degree.
			int perOct = ctx.scale->size > 0 ? ctx.scale->size : 7;
			int tonic = chordRow ? theory::degreePitch(*ctx.scale, ctx.root, 0, octave)
			                     : theory::degreePitch(*ctx.scale, ctx.root, 0, octave - 1) + 12 * (degree / perOct);
			ch = voiced(ch, tonic);
			litRow = row;
			litCol = col;
			int n = 0;
			for (int i = 0; i < ch.size && n < kChordNotes; i++) {
				int note = ch.pitches[i] + 60;
				while (note < 0)
					note += 12;
				while (note > 127)
					note -= 12;
				out[n++] = static_cast<int8_t>(note);
			}
			return n;
		}
		int note = theory::degreePitch(*ctx.scale, ctx.root, degree, octave - 1) + 60;
		out[0] = static_cast<int8_t>(note < 0 || note > 127 ? -1 : note);
		return out[0] >= 0 ? 1 : 0;
	}
	/// A pad that plays (the note loop of Core records those).
	bool playsNotes(int row, int /*col*/) const {
		if (cvPage() && row == core::kModPadRow)
			return false;  // LEARN
		if (keepPage() && row == core::kModPadRow)
			return false;  // (r2) KEEP
		if (browseOpen || engineView())
			return row < kKeyRows;
		if (mode == M_PLAY)
			return !(layout == PL_GESTES && row == push::kPadRows - 1);  // (v3) the gestures' row
		return mode == M_STEP && row < kKeyRows;
	}
	/// `note`: (clavier) a MIDI keyboard's own note (MIDI, 60 = C4), the pad only its place.
	void playPad(int row, int col, int vel, const Context& ctx, int64_t tick, int note = -1) {
		int index = row * push::kPadCols + col;
		if (padDown[index])
			return;
		if (latch && !anyPadDown())
			releaseLatched(ctx);
		bool first = !anyPadDown();
		int8_t* notes = padNotes[index];
		if (note >= 0) {
			std::fill(notes, notes + kChordNotes, int8_t(-1));
			notes[0] = static_cast<int8_t>(note);
		}
		else
			notesOf(row, col, ctx, notes);
		padDown[index] = true;
		// (2026-11-05) A finger on MACHINE Split / VelSplit: the key shows the point.
		if (splitLearn == 1 && notes[0] >= 0) {
			int low = 127;
			for (int k = 0; k < kChordNotes; k++)
				if (notes[k] >= 0 && notes[k] < low)
					low = notes[k];
			c.keepGesture(1000 + 8 * devPage + 1, "split point");
			c.sound.split = low < 12 ? 12 : (low > 108 ? 108 : low);
			guide.say("SPLIT: %.13s%d (S1 above)", theory::noteName(c.sound.split % 12), c.sound.split / 12 - 1);
		}
		else if (splitLearn == 2) {
			c.keepGesture(1000 + 8 * devPage + 2, "velocity split");
			c.sound.velSplit = vel < 2 ? 2 : (vel > 127 ? 127 : vel);
			guide.say("VELSPLIT: %d (S1 from here)", c.sound.velSplit);
		}
		// The pen: the notes of the last gesture (a chord of several pads too).
		if (first)
			penCount = penLost = 0;
		for (int i = 0; i < kChordNotes; i++)
			if (notes[i] >= 0) {
				noteOn(notes[i], vel, ctx, tick);
				bool known = false;
				for (int k = 0; k < penCount; k++)
					known = known || pen[k] == notes[i];
				if (!known && penCount < Seq::kNotes)
					pen[penCount++] = notes[i];
				else if (!known)
					penLost++;
			}
		voicesSay();
	}
	/// (final) Notes of the pen past its six (a step holds six): said, not silent.
	int penLost = 0;
	/// (final) A chord wider than an engine that plays it: the engine steals
	/// voices inside the chord. The display says it (and what the pen lost).
	void voicesSay() {
		int sounding = 0;
		for (int n = 0; n < 128; n++)
			sounding += c.refs[n] > 0 ? 1 : 0;
		int fewest = 1 << 10, which = -1;
		for (int l = 0; l < kLayers; l++) {
			if (!c.heard(l))
				continue;
			int e = c.sound.a[l].engine;
			if (e >= 0 && e < E_COUNT && kEngines[e].voices < fewest) {
				fewest = kEngines[e].voices;
				which = e;
			}
		}
		if (which >= 0 && sounding > fewest)
			guide.say("CHORD: %d notes > %d voices", sounding, fewest);
		else if (penLost > 0)
			guide.say("PEN: %d kept, %d lost (6 a step)", penCount, penLost);
	}
	void releasePad(int row, int col, const Context& ctx) {
		int index = row * push::kPadCols + col;
		if (!padDown[index])
			return;
		padDown[index] = false;
		for (int i = 0; i < kChordNotes; i++) {
			int note = padNotes[index][i];
			if (note < 0)
				continue;
			if (latch && !latchedNote[note] && refs[note] == 1)
				latchedNote[note] = true;
			else
				noteOff(note, ctx);
		}
	}
	void padPressure(int row, int col, int value) {
		int index = row * push::kPadCols + col;
		if (!padDown[index])
			return;
		for (int i = 0; i < kChordNotes; i++)
			if (padNotes[index][i] >= 0)
				c.setPressure(padNotes[index][i], static_cast<float>(value) / 127.f);
	}

	// --- events --------------------------------------------------------------------------
	/// Every Push event the module hands over. `tick`: Core's.
	void onEvent(const push::PushEvent& e, const Context& ctx, int64_t tick = 0) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, ctx.shift);
		shiftNow = ctx.shift;
		moodFrom(ctx);
		c.recStepOk = mode == M_STEP;  // (lot 2012, record) clock stopped: only Clip step-records
		// (2026-11-04) STEP REC: Delete alone = a rest, Duplicate alone = a tie.
		int tap = recTaps.onEvent(e);
		if (tap >= 0 && stepRecording(ctx))
			stepRow(tap, ctx);
		switch (e.type) {
			case T::PadDown:
				if (places.mine(e))
					playPad(e.row, e.col, e.value, ctx, tick, e.note);  // (clavier) whatever the pads show
				else
					padDownEvent(e.row, e.col, e.value, ctx, tick);
				break;
			case T::PadUp:
				if (places.mine(e))
					releasePad(e.row, e.col, ctx);
				else
					padUpEvent(e.row, e.col, ctx);
				break;
			case T::PadPressure: padPressure(e.row, e.col, e.value); break;
			case T::ChannelPressure: c.setChannelPressure(anyPadDown() ? static_cast<float>(e.value) / 127.f : 0.f); break;
			case T::StripTouch:
				stripTouched = e.down;
				if (e.down)
					stripBend = ctx.shift;
				if (stripBend)
					toBenders(e, ctx);
				if (!e.down && stripBend)
					for (int l = 0; l < kLayers; l++)
						c.applyBend(l, true);  // (2026-11-05) the bender back to Fine (and a link's bend)
				if (!e.down)
					stripBend = false;
				break;
			case T::Strip:
				if (stripBend)
					toBenders(e, ctx);
				else if (stripTouched && std::fabs(e.strip - push::stripValue(8192)) > 1e-4f)
					if (!stripOwn(e.strip))  // (v3 POLLEN / SOURCE) the engine's own param first
						stripMove(e.strip);  // it stays where the finger leaves it: the rest position is not a gesture
				break;
			case T::LowerButton:
				if (ondeOwnGesture(e))  // (corr2 onde, O2) MOD held on a page of ONDE: its own sources
					break;
				if (e.down)
					lowerDown(e.index, ctx);
				else if (e.index == PLO_FILL && fillByRow) {  // (2026-11-05) FILL let go
					fillByRow = false;
					fillUpdate();
				}
				break;
			case T::SceneButton: sceneEvent(e.index, e.down, ctx); break;
			case T::Encoder: encoder(static_cast<int>(e.encoder), e.delta, ctx, e); break;
			case T::EncoderTouch:
				if (!e.down)
					c.undo.endGesture(-1);  // the hand leaves the encoder: its next turn is another entry of Undo
				if (!e.down && pendingEngine >= 0 && static_cast<int>(e.encoder) == 2)
					applyEngine();  // (2026-11-05) SOURCE, Engine: loaded as the hand leaves it
				// (2026-11-05) A finger on MACHINE Split / VelSplit: the next key played sets it.
				if (paged() && pageTab() == core::TAB_MACHINE && subShown() == 0 && (static_cast<int>(e.encoder) == 1 || static_cast<int>(e.encoder) == 2))
					splitLearn = e.down ? static_cast<int>(e.encoder) : 0;
				liveTouch(static_cast<int>(e.encoder), e.down);
				if (paged() && tabShown() == core::TAB_PLUS && subShown() == 0)
					edited().event(e, ctx);
				break;
			case T::Button: buttonEvent(e, ctx); break;
			default: break;
		}
	}
	void setMode(int m, const Context& ctx) {
		devicePage(0);
		if (m != mode) {
			// (uifin) What the fingers hold is let go with the view (LATCH and the kept
			// gestures stay): the release that comes in the next view did not reach it.
			if (anyPadDown()) {
				for (int i = 0; i < push::kPadCount; i++)
					releasePad(i / push::kPadCols, i % push::kPadCols, ctx);
				c.setChannelPressure(0.f);
			}
			if (gestHeld) {
				gestHeld = 0;
				gesturesApply();
			}
			holdKeys = 0;
			heldStep = -1;
		}
		mode = m;
	}
	void buttonEvent(const push::PushEvent& e, const Context& ctx) {
		using push::Button;
		switch (e.button) {
			case Button::Note:
				if (e.down)
					setMode(M_PLAY, ctx);
				break;
			case Button::Clip:
				if (e.down)
					setMode(M_STEP, ctx);
				break;
			case Button::Track:
				if (e.down)
					setMode(M_TRACK, ctx);
				break;
			case Button::OctaveDown:
			case Button::OctaveUp:
				if (e.down)
					shiftOctave(e.button == Button::OctaveUp ? 1 : -1);
				break;
			case Button::Undo:
				// (r4, live) Undo while a GEN / MUTATE waits for the bar: that one goes, nothing
				// else (it used to take back the gesture before it, then land anyway).
				if (e.down && !ctx.shift && pendKind != PEND_NONE) {
					pendKind = PEND_NONE;
					say("WAITING CANCELLED");
					break;
				}
				if (e.down) {
					char msg[64];
					pendingEngine = -1;  // (corr3) an engine turned and not loaded yet: dropped
					c.undoPress(ctx.shift, msg, sizeof(msg));  // Shift + Undo = redo
					if (!latch)
						releaseLatched(ctx);  // (jeu) LATCH taken back
					engineChanged();
					say(msg);
				}
				break;
			case Button::In:
			case Button::Out:
				if (e.down)
					editSon(e.button == Button::Out ? 1 : 0, ctx.shift);
				break;
			case Button::Delete:
				deleteHeld = e.down;
				// (final) Shift + Delete = ALL OFF: every note, the latch, the
				// arpeggio, the sequence let go, the output and the tails cut.
				if (e.down && ctx.shift) {
					deleteHeld = false;
					releaseLatched(ctx);
					c.hush();
					say("ALL OFF: notes, seq, tails cut");
				}
				break;
			case Button::Quantize:  // (réanalyse 3) as on FORET: the micro-timing to the grid
				if (e.down)
					quantizePress(ctx.shift);
				break;
			case Button::Mute: muteHeld = e.down; break;  // (2026-11-05) + Track's row: a sound muted
			case Button::Solo: soloHeld = e.down; break;  // + Track's row: soloed
			case Button::Duplicate:
				duplicateHeld = e.down;
				dupSource = -1;
				break;
			case Button::FixedLength: fixedHeld = e.down; break;
			// (2026-11-04) Clip, a line per layer: Left = UPPER's, Right = LOWER's (PAGE < > before).
			case Button::Left:
			case Button::Right:
				if (e.down && newHeld) {
					// (v1 coherence) Shift + New held: the pages of styles, as every machine
					// ((v2 styles melo) two pages now).
					genArmed = false;
					stylePager.turn(e.button == Button::Right ? 1 : -1, GS_COUNT);
					char m[40];
					stylePager.say(m, sizeof(m), GS_COUNT, [](int s) { return kGenStyleNames[s]; });
					say(m);
					break;
				}
				// (2026-11-19, MIX) The pages of 32 steps: Left / Right; with a
				// line per layer (the arrows are its lines) Shift + Left / Right.
				if (e.down && mode == M_STEP && stepPages() > 1 && (ctx.shift || !lineArrows())) {
					bool duoArrows = lineArrows();
					int to = core::arrowPage(e.button, ctx.shift && !duoArrows, viewPage(), stepPages());
					if (to >= 0)
						showStepPage(to);
				}
				else if (e.down && mode == M_STEP && lineArrows())  // MORPH: one line (2026-11-04 fix); (lot1512 liste) + S1's MELODY
					lineStep(e.button == Button::Right ? 1 : -1);
				break;
			case Button::Accent:
				// (2026-11-05, the charter § live 4) Shift + Accent held = FILL, in
				// every view; let go = back (Shift may be let go first).
				if (e.down && ctx.shift && !(mode == M_STEP && heldStep >= 0)) {
					fillByAccent = true;
					fillUpdate();
					break;
				}
				if (!e.down && fillByAccent) {
					fillByAccent = false;
					fillUpdate();
					break;
				}
				if (e.down && mode == M_STEP && heldStep >= 0) {
					c.keep("accent of a step");
					Seq::Step& s = line().step[heldStep];
					s.accent = s.accent ? 0 : 1;
					stepEdited = true;
					guide.say("STEP %d ACCENT: %s", heldStep + 1, s.accent ? "on" : "off");
				}
				break;
			case Button::Record:
				// Clip: the sequence's own record (Push Core forwards Record here,
				// Instrument::recordOwnNow). Clock stopped = STEP RECORD.
				if (e.down)
					recordToggle(ctx.running);
				break;
			case Button::Repeat:
				repeatHeld = e.down;
				c.setRoll(e.down);
				break;
			case Button::New:
				// The grammar of the machines (RACINE): New = MUTATE (of the anchor),
				// Delete + New = back to the anchor, Shift + New = GEN on release (a
				// pad of the bottom row first = that style, of row 2 = one MUTATE).
				// (ultime) On Core's next bar while the sequence plays (requestGen...).
				if (e.down && ctx.shift) {
					newHeld = genArmed = true;
					stylePager.reset();  // (v2 styles melo) each press starts on page 1
					say(mutRowAll ? "GEN: r1/r3=style r2=kind E8=LIB" : "GEN: r1/r3=style r2=kind E8=LIB");
				}
				else if (e.down && deleteHeld)
					requestAnchor();
				else if (e.down && fixedHeld)
					freezeDice();  // (lot 0812F, glisse, G7) Fixed Length + New = FREEZE
				else if (e.down)
					requestMutate(MUT_ALL);
				else if (newHeld) {
					newHeld = false;
					if (genArmed)
						requestGen(-1);
					genArmed = false;
				}
				break;
			default: break;
		}
	}

	/// (lot 0812F, glisse, G7) Fixed Length + New: what the dice (PROB, A:B, PRE)
	/// decided on the last pass of the sequence written in its steps: a step
	/// that played plays always, one that did not is emptied (its locks kept).
	/// FILL and FIRST stay. One entry of Undo. Returns the steps written.
	int freezeDice() {
		Seq& q = line();  // (corr3) the line Clip shows (S1's chords, its MELODY, S2's)
		int n = 0;
		for (int i = 0; i < Seq::kSteps; i++) {
			bool plays = false;
			if (q.step[i].count > 0 && stepIsDice(q.step[i].cond, q.step[i].prob) && q.diceMemo.result(i, plays))
				n++;
			else if (freezeLocks(q, i, false))  // (lot 1512, verrous) a lock's dice
				n++;
		}
		if (n == 0) {
			say(q.playing ? "BAKE: no dice on this pass" : "BAKE: play it a pass first");
			return 0;
		}
		c.keep("dice frozen");
		for (int i = 0; i < Seq::kSteps; i++) {
			freezeLocks(q, i, true);
			Seq::Step& st = q.step[i];
			bool plays = false;
			if (st.count == 0 || !stepIsDice(st.cond, st.prob) || !q.diceMemo.result(i, plays))
				continue;
			st.cond = 0;
			st.prob = 100;
			if (!plays) {
				for (int k = 0; k < Seq::kNotes; k++)
					st.note[k] = -1;
				st.count = 0;
			}
		}
		q.diceMemo.clear();
		std::memset(q.lockSeen, 0, sizeof(q.lockSeen));  // (lot 1512, verrous)
		char msg[40];
		std::snprintf(msg, sizeof(msg), "BAKE%s: %d steps written", !lineArrows() ? "" : lineNow() == 2 ? " S2" : lineNow() == 1 ? " S1 MEL" : " S1", n);
		say(msg);
		return n;
	}

	/// (lot 1512, verrous) The locks of step `i` whose condition is dice (A:B,
	/// PRE): played on the last pass = always, not = gone (a RATCH / VEL lock that
	/// played becomes the step's own). `write` false: only whether there is one.
	static bool freezeLocks(Seq& q, int i, bool write) {
		Seq::Step& st = q.step[i];
		bool any = false;
		if (!q.lockSeen[i])
			return false;
		for (int l = 0; l < StepLocks::kMax; l++) {
			const int id = st.locks.id[l];
			if (!((q.lockSeen[i] >> l) & 1u) || id < 0 || !condIsDice(st.locks.cond[l]))
				continue;
			any = true;
			if (!write)
				continue;
			const bool played = (q.lockPlayed[i] >> l) & 1u;
			if (played && !pseudoLock(id)) {
				st.locks.cond[l] = 0;
				continue;
			}
			if (played) {
				const int b = pseudoByte(st.locks.value[l]);
				if (id == kLockRatch)
					st.ratch = static_cast<uint8_t>(b < 1 ? 1 : (b > Seq::kRatchMax ? Seq::kRatchMax : b));
				else
					st.vel = static_cast<uint8_t>(b < 1 ? 1 : (b > 127 ? 127 : b));
			}
			st.locks.remove(id);
		}
		return any;
	}

	// --- a line per layer, GEN, MUTATE (Lines.hpp, 2026-11-03) --------------------------
	Seq::Step mutOut[Seq::kSteps];  // a variation being written (not on the stack: 2 kB)
	/// Lines (PAS 1/2, encoder 5): one sequence for both layers (as before), or
	/// LOWER with a line of its own, a bass or an arpeggio. Turned on with
	/// LOWER's line empty: drawn from the chords (GEN's lower line of the
	/// style), so that it plays at once. The caller keeps the Undo.
	void linesSet(int k) {
		k = k < 0 ? 0 : (k >= LN_COUNT ? LN_COUNT - 1 : k);
		if (k == c.lines.kind)
			return;
		if (k != LN_ONE && c.combine() == CB_MORPH) {
			say("LINES: not in MORPH (one layer)");
			return;
		}
		bool was = c.lines.duo();
		c.lines.kind = static_cast<uint8_t>(k);
		heldStep = -1;
		if (!c.lines.duo()) {
			say("LINES: one sequence, both sounds");
			return;
		}
		bool empty = true;
		for (const Seq::Step& s : c.seqLo.step)
			empty = empty && s.empty();
		if (!was && empty && c.seq.any()) {
			genLowerM(*moodScale, moodRoot, c.lines.style, k, genSeed, 0.5f, c.seq.step, c.seq.len(), c.seqLo.step);
			c.seqLo.length = c.seq.len();
			guide.say("LINES %.15s: from chords", kLineKindNames[k]);
		}
		else
			guide.say("LINES %.15s: S2 own line", kLineKindNames[k]);
	}
	/// The steps `out` into line `q`, the locks each step had kept.
	static void writeSteps(Seq& q, const Seq::Step* out) {
		for (int i = 0; i < Seq::kSteps; i++) {
			StepLocks keep = q.step[i].locks;
			q.step[i] = out[i];
			if (keep.count() > 0 && out[i].locks.count() == 0)
				q.step[i].locks = keep;
		}
	}
	/// GEN of CANOPEE (Shift + New; the panel; the rack): a progression of the
	/// style (`style` < 0: the style set on PAS 1/2) at `seed` into the
	/// sequence, its rate and length, voice led in Core's mood, the sequence
	/// playing; with a line per layer, LOWER's answering it. `lowerOnly`:
	/// LOWER's line alone, answering the chords as they are. One entry of Undo
	/// (`label`); the next MUTATE takes it as its anchor. Safe on the audio
	/// thread (nothing allocated).
	/// (lot2012 scanopee) The fewest voices of the engines that play SON 1's line in `snd`
	/// (both sounds, or SON 1 alone when SON 2 has a line of its own): GEN's chords fit them.
	static int chordVoices(const canopee::Sound& snd, bool duo) {
		int fewest = 0;
		for (int l = 0; l < kLayers; l++) {
			if (!snd.layer[l].on || (duo && l != kUpper))
				continue;
			const int e = snd.a[l].engine;
			if (e >= 0 && e < E_COUNT && (fewest == 0 || kEngines[e].voices < fewest))
				fewest = kEngines[e].voices;
		}
		return fewest;
	}
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet), 0 = the style exact
	int genSub = -1;         // (lot2012 styles2) the sub-genre the last GEN drew (its name on GEN's line; not kept)
	int genSubStyle = -1;    // (lot2012 styles2) of that style
	/// (lot2012 styles2) The style and the sub-genre of the last GEN: "JAZZ BEBOP".
	const char* genStyleText(char* buf, size_t size) const {
		const int st = c.lines.style % GS_COUNT;
		const char* sn = genSubStyle == st ? subName(st, genSub) : "";
		std::snprintf(buf, size, "%s%s%s", kGenStyleNames[st], sn[0] ? " " : "", sn);
		return buf;
	}
	bool genWhole_ = false;  // (lot1512 liste) the rack's GEN: every line, whatever Clip edits
	// --- (lot 26) a GEN that does not come back on itself (core/GenFresh.hpp), by law 17 -------------
	core::genfresh::Recent genRecent;
	bool genAsked = false;  // a seed given (the rack's, a GEN with its seed): that line and no other
	int handLen = 0;        // the length last set by hand (0 none): GEN keeps it
	/// The fewest steps GEN writes: four bars in the slow styles, two in the others.
	int genLeast(int st) const { return lawNow() >= kDrawLaw17 ? core::genfresh::bars(kGenStyleNames[st]) * stepsPerBar(genStyle(st).rate) : Seq::kSavedSteps; }
	/// The line just written cut to the length of the hand, or played round to fill it.
	void genToHand(Seq::Step* s, int& len) const {
		if (lawNow() < kDrawLaw17 || handLen <= 0 || handLen != c.seq.length || handLen == len)
			return;
		for (int i = len; i < handLen; i++)
			s[i] = s[i - len];
		for (int i = handLen; i < Seq::kSteps; i++)
			s[i] = Seq::Step();
		len = handLen;
	}
	/// The seed to write with: `seed`, or the first after it whose rhythm is none of the last four.
	uint32_t genFreshSeed(uint32_t seed, int st, float amount, bool melOnly) {
		if (lawNow() < kDrawLaw17)
			return seed;
		int len = Seq::kSteps, rate = c.seq.rate;
		auto write = [&](uint32_t s) {
			const int sub = subOf(st, s);
			if (melOnly) {
				len = c.seq.len();
				genMelodyOverM(*moodScale, moodRoot, st, s ^ 0x3E1Du, amount, c.seq.step, len, mutOut, sub);
			}
			else if (c.lines.up == UP_MELO)
				genMelody(*moodScale, moodRoot, st, s, amount, mutOut, len, rate, sub);
			else
				genChords(*moodScale, moodRoot, st, s, amount, mutOut, len, rate, c.lines.jazz, chordVoices(c.sound, c.lines.duo()), sub, genLeast(st));
		};
		auto kindOf = [&](int i) { return i >= len ? -1 : mutOut[i].count > 0 ? 1 : 0; };
		if (genAsked) {
			write(seed);
			genRecent.add(kindOf);
			return seed;
		}
		return genRecent.draw(seed, write, kindOf);
	}
	void genLines(uint32_t seed, int style, float amount, const char* label, bool lowerOnly = false) {
		c.keep(label && label[0] ? label : "GEN");
		if (c.arp.pat & arp::kPatDice)  // (lot2012 arp) a motif the dice drew: GEN draws it again
			c.arp.pat = arp::patDraw(seed ^ 0xA2F1u);
		homeCount.reset();  // (2026-12-10) a new home: Home every counts again
		if (style >= 0)
			c.lines.style = static_cast<uint8_t>(style % GS_COUNT);
		amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
		const int st = c.lines.style;
		// (lot1512 liste) CH+MEL, Clip on the MELODY line: GEN draws the melody alone, over
		// the chords as they are.
		const bool melOnly = c.editsMel() && !lowerOnly && !genWhole_;
		if (!lowerOnly || !c.lines.duo())  // (lot 26)
			seed = genFreshSeed(seed, st, amount, melOnly);
		const int sub = subOf(st, seed);  // (lot2012 styles2) one sub-genre for every line of this GEN
		genSub = sub;
		genSubStyle = st;
		if (!melOnly && (!lowerOnly || !c.lines.duo())) {
			int len = Seq::kSteps, rate = c.seq.rate;
			if (c.lines.up == UP_MELO)  // (2026-12-10) S1 Line MELODY
				genMelody(*moodScale, moodRoot, st, seed, amount, mutOut, len, rate, sub);
			else
				genChords(*moodScale, moodRoot, st, seed, amount, mutOut, len, rate, c.lines.jazz, chordVoices(c.sound, c.lines.duo()), sub, genLeast(st));  // (lot1512 son, 6) (lot2012 scanopee) its voices
			linesToMeter(mutOut, len, rate);  // (lot2012 mesure2b) in the rack's meter
			genToHand(mutOut, len);  // (lot 26)
			libertySteps(*moodScale, moodRoot, mutOut, len, core::libertyDose(genLiberty, st == GS_FREE), seed);  // (lot 1212 styles)
			writeSteps(c.seq, mutOut);
			c.seq.length = len;
			c.seq.rate = rate;
			if (c.seq.cursor >= len)
				c.seq.cursor = 0;
		}
		if (c.melTwo() && (!lowerOnly || melOnly)) {  // (lot1512 liste) the MELODY over the CHORDS (as CHANT over its chord)
			genMelodyOverM(*moodScale, moodRoot, st, seed ^ 0x3E1Du, amount, c.seq.step, c.seq.len(), mutOut, sub);
			libertySteps(*moodScale, moodRoot, mutOut, c.seq.len(), core::libertyDose(genLiberty, st == GS_FREE), seed ^ 0x20u);
			writeSteps(c.seqMel, mutOut);
			c.seqMel.length = c.seq.len();
			if (c.seqMel.cursor >= c.seqMel.length)
				c.seqMel.cursor = 0;
		}
		if (c.lines.duo() && !melOnly) {
			genLowerM(*moodScale, moodRoot, st, c.lines.kind, seed, amount, c.seq.step, c.seq.len(), mutOut, sub);
			libertySteps(*moodScale, moodRoot, mutOut, c.seq.len(), core::libertyDose(genLiberty, st == GS_FREE), seed ^ 0x10u);  // (lot 1212 styles)
			writeSteps(c.seqLo, mutOut);
			c.seqLo.length = c.seq.len();
			if (c.seqLo.cursor >= c.seqLo.length)
				c.seqLo.cursor = 0;
		}
		c.seq.playing = true;
	}
	/// (2026-12-26) Seconds before the sounds that play a line are heard, a key down: the
	/// quicker one's (a chord of two sounds is heard as soon as one speaks). `lower`: LOWER's
	/// own line; `apart`: LOWER has one (the others are UPPER's alone).
	float speakOf(const Sound& snd, bool lower, bool apart) const {
		float best = -1.f;
		for (int l = 0; l < kLayers; l++) {
			const int e = snd.a[l].engine;
			if (e < 0 || e >= E_COUNT || !snd.layer[l].on || (apart && (l == kLower) != lower))
				continue;
			const Slot& slot = kCommon[e].slot[C_ATTACK];
			float n = 0.f;
			if (slot.count > 0) {
				const Host& h = c.hostOf(l, e);
				const int p = slot.t[0].param;
				n = h.hi[p] > h.lo[p] ? (snd.a[l].v[p] - h.lo[p]) / (h.hi[p] - h.lo[p]) : 0.f;
				if (slot.t[0].invert)
					n = 1.f - n;
			}
			const float t = speakSeconds(e, n);
			if (best < 0.f || t < best)
				best = t;
		}
		return best < 0.f ? 0.f : best;
	}
	/// The machines whose GEN holds its notes until the sound speaks and keeps its level.
	bool holdsNotes() const {
		switch (variant) {
			// CANOPEE: 5 GEN of notes in 45 came out more than 10 dB under the sound
			// they had kept, its flutes and its wavetables mostly.
			case VAR_CANOPEE:
				return true;
			// SOURCE: 30 GEN of notes measured, none more than 2 dB under the sound:
			// its lines stay as the style has them.
			case VAR_SOURCE:
				return false;
			// POLLEN: the clouds of AMBIENT and PSYCHILL, and every STRETCH, an
			// Attack of 45 to 80 %, take 40 to 630 ms to open.
			// The same lines as CANOPEE are played on them.
			case VAR_POLLEN:
				return true;
			default:
				return false;
		}
	}
	/// The notes just written last until the sound speaks (Speak.hpp). POLLEN holds
	/// them less, a quarter of a step always left before the next: a rhythm stays one.
	void holdLine(Seq::Step* s, int len, int rate, const Sound& snd, bool lower, bool apart) {
		if (!holdsNotes())
			return;
		const bool pulsed = variant != VAR_CANOPEE;
		const float bpm = c.bpm > 20.f ? c.bpm : 120.f;
		const float stepSeconds = static_cast<float>(kRateTicks[rate < 0 ? 0 : (rate >= kRates ? kRates - 1 : rate)]) * 60.f / (bpm * 24.f);
		holdToSpeak(s, len, stepSeconds, (pulsed ? kSpeakHoldPulsed : kSpeakHold) * speakOf(snd, lower, apart), pulsed ? 0.25f : 0.f);
	}
	/// The lines genLines just wrote (its own `lowerOnly`), on the sound they are for: the one
	/// kept, or the one drawn after them.
	void holdLines(bool lowerOnly) {
		const bool apart = c.lines.duo(), melOnly = c.editsMel() && !lowerOnly && !genWhole_;
		if (!melOnly && (!lowerOnly || !apart))
			holdLine(c.seq.step, c.seq.len(), c.seq.rate, c.sound, false, apart);
		if (c.melTwo() && (!lowerOnly || melOnly))
			holdLine(c.seqMel.step, c.seqMel.len(), c.seq.rate, c.sound, false, apart);
		if (apart && !melOnly)
			holdLine(c.seqLo.step, c.seqLo.len(), c.seq.rate, c.sound, true, true);
	}
	/// (2026-12-26) A GEN that keeps the sound: the measure still running listens to the new
	/// notes alone, and may bring the trim down, not over what it was (it took the gaps of the
	/// new line for the sound: +19 dB when the GEN came 3 s after the sound, nothing at 24 s).
	/// Several GEN in a row: the level of before the first. A match that has heard nothing yet
	/// (a sound this GEN has just drawn, the clock stopped) hears the new notes only: left alone.
	/// Under a CLIP of GEN the match goes on, as before.
	void levelKept(bool lowerOnly) {
		if (!holdsNotes())
			return;
		for (int l = 0; l < kLayers; l++) {
			if (lowerOnly && c.lines.duo() && l != kLower)
				continue;
			Layer& L = c.layer[l];
			if (L.clipLift || !(L.match.active || L.look.active) || (L.match.active && L.match.blocks <= L.firstSeed))
				continue;
			if (!(L.roof > 0.f))
				L.roof = c.sound.layer[l].trim;
			if (L.match.active) {
				L.match.again();
				L.firstSeed = 0;
				L.firstFast = false;
			}
			else
				L.look.again();
		}
	}
	/// (lot 0812C, genrack) The rack's GEN into scene `p` that does not play
	/// (Session, the scene held): new chords (and LOWER's line) of style
	/// `style` (-1 its own; it stays chosen, as Shift + New + a pad) written
	/// into that scene at once, in Core's key, never launched; an empty scene
	/// takes what plays first (sound and all), then its lines. Keep CHORDS
	/// leaves them. One entry of Undo. False: p plays (the caller GENs what plays).
	bool rackGenInto(int p, uint32_t seed, int style) {
		if (p < 0 || p >= Canopee::kScenes || (!c.resting && p == c.scene))
			return false;
		if (genKeep == GK_CHORDS) {
			guide.say("GEN: chords KEPT (SEQ GEN Keep)");  // (lot 0812C fusion) 34 characters
			return true;
		}
		if (c.empty()) {
			// (corrjeu, 24/12) Nothing in the machine: its first GEN draws a sound and the
			// lines (genNew), kept in scene p and silent until it is launched. Before, the
			// scene had notes and no sound: mute when launched.
			rackSeed(seed);
			genNew(style, true);
			Canopee::Scene& first = c.scenes[p];
			c.fillScene(first);
			first.seqPlaying = true;
			c.hand[p] = first;
			c.resting = false;
			c.rest();
			guide.say("GEN %.8s > %.3s not launched", kGenStyleNames[c.lines.style % GS_COUNT], session::sceneTag(p));
			return true;
		}
		char what[32];
		std::snprintf(what, sizeof(what), "rack GEN %s", session::sceneTag(p));
		c.keep(what);
		if (style >= 0)
			c.lines.style = static_cast<uint8_t>(style % GS_COUNT);
		Canopee::Scene& sc = c.scenes[p];
		if (!sc.used) {
			c.fillScene(sc);
			c.hand[p] = sc;
		}
		if (seed)
			genSeed = seed;
		const int st = c.lines.style % GS_COUNT;
		sc.lines.style = static_cast<uint8_t>(st);
		const float amount = genDensity < 0.f ? 0.f : (genDensity > 1.f ? 1.f : genDensity);
		const int sub = subOf(st, genSeed);  // (lot2012 styles2) one sub-genre for the scene's lines
		int len = Seq::kSteps, rate = sc.seqRate;
		if (sc.lines.up == UP_MELO)  // (2026-12-10) the scene's S1 Line
			genMelody(*moodScale, moodRoot, st, genSeed, amount, mutOut, len, rate, sub);
		else
			genChords(*moodScale, moodRoot, st, genSeed, amount, mutOut, len, rate, sc.lines.jazz, chordVoices(sc.sound, sc.lines.duo()), sub, genLeast(st));  // (lot1512 son, 6) (lot2012 scanopee)
		linesToMeter(mutOut, len, rate);  // (lot2012 mesure2b) in the rack's meter
		libertySteps(*moodScale, moodRoot, mutOut, len, core::libertyDose(genLiberty, st == GS_FREE), genSeed);  // (lot 1212 styles)
		auto put = [](Seq::Step* dst, const Seq::Step* out) {
			for (int i = 0; i < Seq::kSteps; i++) {
				StepLocks kept = dst[i].locks;
				dst[i] = out[i];
				if (kept.count() > 0 && out[i].locks.count() == 0)
					dst[i].locks = kept;
			}
		};
		put(sc.steps, mutOut);
		sc.seqLength = len;
		sc.seqRate = rate;
		sc.seqPlaying = true;
		if (sc.lines.duo()) {
			genLowerM(*moodScale, moodRoot, st, sc.lines.kind, genSeed, amount, sc.steps, len, mutOut, sub);
			libertySteps(*moodScale, moodRoot, mutOut, len, core::libertyDose(genLiberty, st == GS_FREE), genSeed ^ 0x10u);  // (lot 1212 styles)
			put(sc.loSteps, mutOut);
			sc.loLength = len;
		}
		if (sc.lines.up == UP_BOTH) {  // (lot1512 liste) the scene's MELODY over its chords
			genMelodyOverM(*moodScale, moodRoot, st, genSeed ^ 0x3E1Du, amount, sc.steps, len, mutOut, sub);
			libertySteps(*moodScale, moodRoot, mutOut, len, core::libertyDose(genLiberty, st == GS_FREE), genSeed ^ 0x20u);  // (corr3) as genLines
			put(sc.melSteps, mutOut);
			sc.melLength = len;
			holdLine(sc.melSteps, len, rate, sc.sound, false, sc.lines.duo());
		}
		// (2026-12-26) after the lines that answer the chords: they read them as written
		holdLine(sc.steps, len, rate, sc.sound, false, sc.lines.duo());
		if (sc.lines.duo())
			holdLine(sc.loSteps, len, rate, sc.sound, true, true);
		genSeed = genSeed * 1664525u + 1013904223u;
		sc.keyRoot = c.keyRoot;
		sc.keyMood = c.keyMood;
		guide.say("GEN %.8s > %.3s not launched", kGenStyleNames[st], session::sceneTag(p));  // (lot 0812C fusion) 34 characters
		return true;
	}
	/// Shift + New let go (`style` -1), or + a pad of the bottom row (that style).
	/// (ultime) GEN of the hand writes at PAS 2/6 GEN's Density (0.5 before:
	/// a patch of before keeps 0.5) and, with Target SOUND or ALL, a sound.
	int targetAsk = -1;  // (lot 0812F, scenes) the rack's target for the next genNew (-1: Target), it waits with the GEN
	void genNew(int style, bool whole = false) {
		struct LawOnceEnd {  // (corr2 melodie, M2) the law of a seed given back: this GEN only
			int& v;
			~LawOnceEnd() { v = 0; }
		} lawOnceEnd{drawLawOnce};
		struct AskedEnd {  // (lot 26) a seed asked: this GEN only
			bool& v;
			~AskedEnd() { v = false; }
		} askedEnd{genAsked};
		const int ask = targetAsk;  // (lot 0812F, scenes)
		targetAsk = -1;
		struct WholeEnd {  // (lot1512 liste)
			bool& v;
			~WholeEnd() { v = false; }
		} wholeEnd{genWhole_};
		genWhole_ = whole;
		bool lower = c.editsLower() && !whole;  // (r1, D6) the rack: both lines
		// (r2, J1) An empty CANOPEE (a new one, Initialize): GEN fills it all,
		// chords and a sound drawn (Target ALL, Snd Src DRAW), whatever Target
		// and Keep say; they rule again once a sound plays.
		if (c.empty()) {
			const int savedTarget = genTarget, savedSrc = genSoundSrc;
			genTarget = GT_ALL;
			genSoundSrc = GSS_DRAW;
			genNewTarget(style, lower);
			genTarget = savedTarget;
			genSoundSrc = savedSrc;
			return;
		}
		// (r1) KEEP: what GEN leaves as it is.
		int target = ask >= 0 && ask < GT_COUNT ? ask : genTarget;  // (lot 0812F, scenes) the rack's target first
		// (lot2012 chant) Target NOTES writes the notes only, in any style: the
		// sound drawn again when the style moved (corr melodie, M12) changed the
		// sound of a player who had asked for the notes. Target ALL draws both.
		if (genKeep == GK_SOUND && target == GT_ALL)
			target = GT_NOTES;
		else if (genKeep == GK_CHORDS && target == GT_ALL)
			target = GT_SOUND;
		else if ((genKeep == GK_SOUND && target == GT_SOUND) || (genKeep == GK_CHORDS && target == GT_NOTES)) {
			guide.say("GEN: %s KEPT (SEQ GEN Keep)", genKeep == GK_SOUND ? "the sound" : "the chords");
			return;
		}
		const int savedTarget = genTarget;
		genTarget = target;
		genNewTarget(style, lower);
		genTarget = savedTarget;
	}
	/// (souris) An example of the help: what the first GEN of an empty CANOPEE does (chords and a sound
	/// drawn), whatever was in the machine: its sound, its lines and its arpeggio start anew first.
	void genExample(int style) {
		if (!c.empty()) {
			c.loadSound(startSound(), "an example");
			c.lines = LineSettings();
			c.editMel = false;
			c.setArp(false);
			c.focus = kUpper;
			c.morphTarget = c.morph = 0.f;
			soundIndex[kUpper] = soundIndex[kLower] = -1;
			engineChanged();
		}
		genNew(style, true);
	}
	void genNewTarget(int style, bool lower) {
		if (genTarget != GT_SOUND) {
			genLines(genSeed, style, genDensity, lower ? "GEN: S2's line" : (c.lines.up == UP_MELO || c.editsMel() ? "GEN: new melody" : "GEN: new chords"), lower);
			genSeed = genSeed * 1664525u + 1013904223u;
		}
		else if (style >= 0)
			c.lines.style = static_cast<uint8_t>(style % GS_COUNT);
		bool sound = genTarget != GT_NOTES && soundGen(genTarget == GT_SOUND);
		if (genTarget != GT_SOUND) {  // (2026-12-26) on the sound that plays them, kept or just drawn
			holdLines(lower);
			levelKept(lower);
		}
		char stBuf[24];
		const char* st = genTarget == GT_SOUND ? kGenStyleNames[c.lines.style % GS_COUNT] : genStyleText(stBuf, sizeof(stBuf));  // (lot2012 styles2) + its sub-genre
		const bool melo = c.lines.up == UP_MELO;  // (2026-12-10) S1 Line MELODY
		if (genTarget == GT_SOUND)
			guide.say(sound ? "GEN %s > S%d sound %s" : "GEN %s > no sound to draw", st, c.sonEdited() + 1, instrument().tag);
		else if (sound)
			guide.say("GEN %s > %s + S%d sound", st, lower ? "S2's line" : (melo ? "melody" : "chords"), c.sonEdited() + 1);
		else if (melo && !lower)
			guide.say(c.lines.duo() ? "GEN %s > melody + S2" : "GEN %s > melody", st);
		else if (c.melTwo() && !lower)  // (lot1512 liste)
			guide.say(c.editsMel() && !genWhole_ ? "GEN %s > S1's melody" : "GEN %s > chords + melody", st);
		else
			guide.say(lower ? "GEN %s > S2's line" : (c.lines.duo() ? "GEN %s > chords + S2" : "GEN %s > chords"), st);
	}
	/// (ultime) GEN of SOUND: a factory sound of the style's category (SON 2 with
	/// a line of its own: a bass or a pluck), engine and all, drawn from the
	/// whole library, into the sound edited; then a light MUTATE of its common
	/// controls (Cutoff ... LFO, +-12 % at most). `ownUndo`: its own entry of
	/// Undo (GEN of the notes has kept one already). False: nothing to draw.
	/// The category of the sound GEN draws for the sound edited: the style's;
	/// SON 2 with a line of its own a bass, a pluck (+ARP) or a lead (+MELO);
	/// (2026-12-10) SON 1 playing a melody (S1 Line MELODY) a lead.
	int soundRole() const {
		if (c.editsLower() && c.lines.duo())
			return c.lines.kind == LN_ARP ? CAT_PLUCK : c.lines.kind == LN_MELO ? CAT_LEAD : CAT_BASS;
		if (c.lines.up == UP_MELO)
			return CAT_LEAD;
		return kStyleCategory[c.lines.style % GS_COUNT];
	}
	bool soundGen(bool ownUndo) {
		if (genSoundSrc == GSS_DRAW)
			return soundDraw(ownUndo);
		int cat = soundRole();
		// The replicas' sounds (CANOPEE's own are two sounds at once: not a sound of the one edited).
		// (moteurs 5) By the laws before the twelfth, the list as it was: a seed kept gives its sound back.
		const bool all = lawNow() >= kDrawLaw12, last = lawNow() >= kDrawLaw15;
		auto fits = [&](int i) {
			const LibraryItem& it = c.library.item[i];
			return it.category == cat && it.machine != kOwnMachine && (all || it.index < soundsBefore12(it.machine)) && (last || it.index < soundsBefore15(it.machine));
		};
		int n = 0;
		for (int i = 0; i < c.library.count; i++)
			if (fits(i))
				n++;
		if (n <= 0)
			return false;
		auto next = [&] {
			soundSeed ^= soundSeed << 13;
			soundSeed ^= soundSeed >> 17;
			soundSeed ^= soundSeed << 5;
			return soundSeed;
		};
		int pick = static_cast<int>(next() % static_cast<uint32_t>(n)), item = -1;
		for (int i = 0; i < c.library.count && item < 0; i++)
			if (fits(i) && pick-- == 0)
				item = i;
		if (item < 0)
			return false;
		const LibraryItem& it = c.library.item[item];
		c.loadFactory(c.focus, it.machine, it.index, ownUndo);
		soundIndex[c.focus] = it.index;
		c.loaded = item;
		engineChanged();
		int l = c.focus, e = engine();
		// (lot 0812B couleur) a pad of a mono engine: the chorus of the style; its
		// lift taken off the factory trim (the trim is what a factory sound has).
		const float lift = genChorus(l, e, it.category, c.lines.style % GS_COUNT);
		if (lift > 0.f && c.editSnap(l) == 0)  // B keeps A's trim (loadFactory)
			c.sound.layer[l].trim *= std::pow(10.f, -lift / 20.f);
		for (int k = 0; k < C_COUNT; k++) {
			const bool moved = k == C_SUSTAIN && sustainMoved(e);  // (29/12) sustainWas
			if (!moved && (!commonMapped(e, k) || commonAdded(e, k) || (commonNew(e, k) && lawNow() < kDrawLaw14)))
				continue;  // (lot 19) the envelope CANOPEE adds: never drawn, no die for it
			float j = (static_cast<float>(next() % 2001u) / 1000.f - 1.f) * 0.12f;
			float v = (moved ? sustainWas(l) : commonShown(l, k)) + j;
			v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			if (moved)
				sustainWasSet(l, v);
			else
				commonSet(l, k, v);
		}
		return true;
	}
	/// (r1, modulation.md n. 12) GEN of SOUND, DRAW: an engine of the style
	/// (kStyleEngines; the engine left fades out over 50 ms, Canopee::setEngine)
	/// and its eight common controls drawn in the style's ranges, into the
	/// sound edited (turned on); it becomes the anchor of MUTATE of SOUND. The
	/// natives stay as the engine was left (its own panel). `ownUndo`: an entry.
	/// (lot 0812B, A15) How many engines ENGINES = ALL draws among, as soundDraw
	/// draws: CANOPEE the ones before POLLEN's and SOURCE's, those their own.
	int genAllCount() const {
		if (variant != VAR_CANOPEE) {
			const int* own;
			return variantEngines(variant, own);
		}
		return kFirstVoxEngine;
	}
	/// (corrfiltres, M1) The layer's own filter a GEN draws: one time in three, one of the
	/// style's list (core/GenFilter.hpp), else OFF as before. Dice of their own.
	void genLayerFilter(int l, int st) {
		core::genfilter::Dice d(soundSeed ^ 0x4C46494Cu);
		LayerSettings& s = c.sound.layer[l];
		const LayerSettings def;
		s.lfModel = def.lfModel;
		s.lfCut = def.lfCut;
		s.lfReso = def.lfReso;
		s.lfKey = def.lfKey;
		s.lfEnv = def.lfEnv;
		for (int i : canopee::kLayerShape)  // (29/12) no envelope on it, no drive; the fold stays the hand's
			if (i != core::shape::SH_FVEL && i != core::shape::SH_FPLACE)
				s.shape.v[i] = def.shape.v[i];
		if (d.chance(0.35f)) {
			layerFilterTake(s, st, d);
			layerEnvTake(s, d);
		}
		c.layer[l].filtEin = c.layer[l].filtEout = 0.0;
	}
	/// (29/12) The envelope of that filter, one time in two: it opens from a little lower and falls back, plucked
	/// or slow. Dice drawn after those of before.
	static void layerEnvTake(LayerSettings& s, core::genfilter::Dice& d) {
		namespace sh = core::shape;
		namespace gf = core::genfilter;
		if (gf::highModel(core::ownFilterModel(s.lfModel)) || !d.chance(0.5f))
			return;
		const bool slow = d.chance(0.35f);
		s.shape.v[sh::SH_FAMT] = d.range(0.15f, 0.45f);
		s.shape.v[sh::SH_FATK] = slow ? d.range(0.35f, 0.65f) : 0.f;
		s.shape.v[sh::SH_FDEC] = slow ? d.range(0.45f, 0.7f) : d.range(0.2f, 0.5f);
		s.shape.v[sh::SH_FSUS] = slow ? d.range(0.3f, 0.7f) : d.range(0.f, 0.35f);
		s.shape.v[sh::SH_FREL] = d.range(0.25f, 0.55f);
		s.lfCut = std::max(std::min(0.4f, s.lfCut), s.lfCut - 0.35f * s.shape.v[sh::SH_FAMT]);
		s.lfEnv = 0.f;
	}
	/// CUTOFF: 20 Hz x 2^(10 x). A model never closes on the sound.
	static void layerFilterTake(LayerSettings& s, int st, core::genfilter::Dice& d) {
		namespace gf = core::genfilter;
		const gf::Pick p = gf::pick(gf::tasteOf(kGenStyleNames[st % GS_COUNT]), d, true, false);
		s.lfModel = static_cast<float>(p.model);
		s.lfReso = p.reso;
		s.lfCut = gf::highModel(p.model) ? d.range(0.25f, 0.42f) : gf::combModel(p.model) ? d.range(0.3f, 0.55f) : gf::thinModel(p.model) ? d.range(0.45f, 0.62f) : d.range(0.55f, 0.85f);
		s.lfKey = d.chance(0.6f) ? 0.5f : 0.f;
		s.lfEnv = !gf::highModel(p.model) && d.chance(0.4f) ? d.range(0.1f, 0.3f) : 0.f;
	}
	int drawModel = -1;  // (lot 26) the instrument asked of drawNatives, -1 any
	bool soundDraw(bool ownUndo) {
		const int st = c.lines.style % GS_COUNT;
		auto next = [&] {
			soundSeed ^= soundSeed << 13;
			soundSeed ^= soundSeed >> 17;
			soundSeed ^= soundSeed << 5;
			return soundSeed;
		};
		if (ownUndo)
			c.keep("GEN: a sound drawn");
		int l = c.focus;
		// (r2) Engines: the style's three (r1), or all thirteen.
		// (v3 POLLEN / SOURCE) CANOPEE's ALL: the engines before POLLEN's and SOURCE's
		// (its draws as before); POLLEN and SOURCE draw their own engines.
		int e;
		if (variant != VAR_CANOPEE) {
			const int* own;
			int n = variantEngines(variant, own);
			e = genEngines == GE_ALL ? own[next() % static_cast<uint32_t>(n)] : variantStyleEngine(variant, st, next(), lawNow());
			if (variant == VAR_SOURCE && e == E_HARMO && sourceNoHarmo(st))  // (lot 0812I, niveaux) the others of ALL, drawn
				e = kSourceEngines[next() % 3u];  // VOCODER, SPEAK, CHOIR (HARMO the last)
		}
		else
			e = genEngines == GE_ALL ? static_cast<int>(next() % static_cast<uint32_t>(kFirstVoxEngine)) : styleEngine(st, next(), lawNow());
		drawModel = -1;
		if (variant == VAR_CANOPEE && genEngines != GE_ALL && lawNow() >= kDrawLaw17 && (st == GS_WORLD || st == GS_AFRO)) {  // (lot 26)
			const WorldPick w = worldPick(st, next() >> 5);
			if (w.engine >= 0)
				e = w.engine, drawModel = w.model;
		}
		if (forceDrawEngine >= 0)  // (lot2012 canopee2) CHANT's instrument
			e = forceDrawEngine, drawModel = -1;
		const bool wasEmpty = c.empty();
		const int wasEngine = c.editedEngine(l);
		const float wasTrim = c.sound.layer[l].trim;
		c.setEngine(l, c.editB ? 1 : 0, e, false);
		c.sound.layer[l].on = true;
		engineChanged();
		e = c.editedEngine(l);
		if (c.hostOf(l, e).envAdds) {  // (lot 19) a sound drawn: without the envelope CANOPEE adds
			c.locksAside();
			c.hostOf(l, e).envToRest();
			c.sync(l);
			c.locksBack();
		}
		// (r2, P1) The engine's own settings: a factory sound of its instrument
		// (of the style's role when it has one), then its continuous settings
		// moved Natives far. 0: the engine as it was left (r1).
		if (genNative > 0.f)
			drawNatives(l, e, st, next);
		// (v10, pass 2) FULL-ON on the Nord Lead: its Unison sends the voices left and right
		// in turn (Out Mode AUTO), the sides came out as loud as the centre: off.
		// (lot 0812B couleur, A19) Read again, the reason holds: AUTO puts the two
		// voices of a key hard left and right, and Out Mode MONO is no cure (tried:
		// on 2 GEN of 6 the voices summed in the centre lost 8 to 13 dB, the match
		// at its top and the lead still 3 to 5 LU under). The unison stays off; the
		// width the style wants comes from the layer's chorus instead (genChorus,
		// FULL-ON: II at 0.25; side / mid -14 dB where it was mono).
		if (st == GS_FULLON && e == E_NORDLEAD) {
			c.hostOf(l, e).set(lead2::P_UNISON, 0.f);
			c.sync(l);
		}
		// (fusion 0812F, gensons) MENTAL and ACIDCORE: the line plays the stabs, the
		// engine's own arpeggiator off. A JP-8000 factory sound drawn with ARP ON
		// (TEMPO 0.74) was silent under ACIDCORE's 31 ms stabs (-120 LUFS, its third
		// GEN). The styles of before keep their draws, seed for seed.
		if ((st == GS_MENTAL || st == GS_ACIDCORE) && hasNativeArp(l)) {
			Host& h = c.hostOf(l, e);
			switch (e) {
				case E_JUPITER8: h.set(jupiter8::P_ARP_MODE, static_cast<float>(jupiter8::ARP_OFF)); break;
				case E_JP8000: h.set(jp8000::P_ARP_ON, 0.f); break;
				case E_NORDLEAD: h.set(lead2::P_ARP, static_cast<float>(lead2::ARP_OFF)); break;
				case E_MONOPOLY: h.set(monopoly::ARP_PARAM, static_cast<float>(monopoly::ARP_OFF)); break;
				default: break;
			}
			c.sync(l);
		}
		if (wasEmpty)  // (r2, J1) an empty CANOPEE filled by GEN: its name says so
			std::snprintf(c.sound.name, sizeof(c.sound.name), "GEN %s", kGenStyleNames[st]);
		float dens = genDensity < 0.f ? 0.f : (genDensity > 1.f ? 1.f : genDensity);
		// (v3 POLLEN / SOURCE) their engines drew their own envelope and tone for the
		// style (a word must not fade in over a second): the commons stay theirs.
		const bool ownCommons = variant != VAR_CANOPEE && genNative > 0.f && (c.hostOf(l, e).drawsOwn() || e == E_CHOIR);
		for (int k = 0; k < C_COUNT && !ownCommons; k++) {
			const bool moved = k == C_SUSTAIN && sustainMoved(e);  // (29/12) sustainWas
			if (!moved && (!commonMapped(e, k) || commonAdded(e, k) || (commonNew(e, k) && (genNative > 0.f || lawNow() < kDrawLaw14))))
				continue;
			float lo = kStyleCommonLo[st][k], hi = kStyleCommonHi[st][k];
			float u = static_cast<float>(next() % 10001u) / 10000.f;
			// Density leans the brightness and the movement: Cutoff, Env Amt and
			// LFO Rate toward their top at 1, their bottom at 0 (0.5: the range).
			if (k == C_CUTOFF || k == C_ENVAMT || k == C_LFO)
				u = u * 0.5f + dens * 0.5f;
			float at = lo + (hi - lo) * u;
			// (corrfiltres, S5) Their Sustain is the breath, the bow: at 5 to 20 % the tube never spoke
			// (WINDS of FUNK: 11 dB under with the match at its top). In the range of their own GEN.
			if (k == C_SUSTAIN && (e == E_WINDS || e == E_BOWED))
				at = e == E_WINDS ? 0.6f + 0.25f * at : 0.5f + 0.3f * at;
			if (moved)
				sustainWasSet(l, at);
			else
				commonSet(l, k, at);
		}
		if (e == E_WINDS && !ownCommons) {  // (corrfiltres, S5) PRESS keeps up to half of the breath for the pads
			Host& h = c.hostOf(l, e);
			if (h.get(winds::P_PRESS) > 0.3f)
				h.set(winds::P_PRESS, 0.3f);
			// FUNK's stabs last 30 to 60 ms: a reed or a flute has not spoken by then (-45 to -60 dB,
			// measured), the lips have (-33): the horn section, blown hard. Not CHANT's own instrument.
			if (st == GS_FUNK && forceDrawEngine < 0) {
				h.set(winds::P_MODEL, static_cast<float>(winds::M_BRASS));
				h.set(winds::P_BREATH, std::max(h.get(winds::P_BREATH), 0.85f));
			}
			c.sync(l);
		}
		// (lot 26) A pad of the CZ-101 (its DCA climbs for 100 ms) on the 60 ms strikes of GOA: 28 dB under the others.
		if (e == E_CZ101 && lawNow() >= kDrawLaw17 && core::genfresh::bars(kGenStyleNames[st]) < 4 && commonShown(l, C_ATTACK) > 0.03f)
			commonSet(l, C_ATTACK, 0.f);
		genLayerFilter(l, st);  // (corrfiltres, M1)
		// (v6 textures) Not POLLEN: its synced clouds drive their own output (Pollen.hpp, kSyncDrive);
		// (v6 melodie) the CLIP's LEVEL then makes up what the clip took away (clipLift).
		bool clipped = false;
		// (corr2 melodie, M9) CANOPEE: the CLIP's LEVEL from where the style's match lands (hardStart)
		if (genStyleHard(st) && variant != VAR_POLLEN)  // (v2 styles melo) the free party and the hard ones: a hard drive on it
			clipped = drawHardClip(c.sound.layer[l].ins, next, variant == VAR_CANOPEE ? hardStartClip(st, e) : 0.6f, st, variant == VAR_SOURCE, lawNow());
		// (lot 0812B couleur) a pad of a mono engine: the chorus of the style (its role:
		// the style's, SON 2's own line a bass or a pluck); the FULL-ON Nord Lead's width.
		int role = soundRole();
		const float lift = genChorus(l, e, role, st);
		soundIndex[l] = -1;
		c.loaded = -1;
		sndAnchor[l].set = false;
		soundAnchorSync(l);  // what was drawn: the anchor of the next MUTATE of SOUND
		// (r2, son.md S1) Its loudness matched as it plays (LevelMatch), from
		// the trim of before when the engine stayed (no jump), else from none.
		// (lot 0812B couleur) The match hears the sound before the chorus: what the
		// chorus adds is taken off its target.
		// (corr2 melodie, M9) a CLIP drawn on CANOPEE: from the trim the style's match lands on
		const float styleDb = (variant == VAR_POLLEN ? 0.1f * static_cast<float>(kPollenStyleTrimDb10[st]) : 0.f) - lift;
		// (lot2012 niveaux3) Another engine: from the trim its GEN sounds land on (drawStartTrim),
		// not from 1: the first note of a TINE came 11 dB under the rest of its bar.
		const float startTrim = clipped && variant == VAR_CANOPEE ? hardStartTrim(st, e) : drawStartTrim(e, kDrawLufs + styleDb);
		// (lot 26) POLLEN has one engine: its cloud starts from the clouds' landing, not from the last one's trim
		// (from one seed to the next they stand up to 18 dB apart)
		levelStart(l, e == wasEngine && e != E_GRAINS ? wasTrim : startTrim, styleDb);
		if (!clipped && static_cast<int>(c.sound.layer[l].lfModel + 0.5f) == core::OF_FORMANT)
			c.sound.layer[l].postTrim = 2.5f;  // (corrfiltres, S5) it takes 8 dB or more: from the first note
		c.layer[l].match.quick = true;  // (lot2012 niveaux3) its first block from its first 100 ms of sound
		// (v6, final reanalysis) a sound GEN put a CLIP on: the CLIP holds the
		// crests, so the match no longer stops at them (the stabs of TEKNO,
		// HARDTEK, HARD TECHNO sat 5 to 9 dB under the other GEN, held by the
		// crests of very short notes); their own clip ceiling instead.
		c.layer[l].clipLift = clipped;  // (v6) the CLIP's LEVEL makes up what the crests held back
		if (clipped)
			c.layer[l].match.ceiling = kDrawCeilingClipped;
		// (corr2 melodie, M9) CANOPEE: the CLIP's make-up lands after 0.8 s of sound, not 2 s (its own
		// match goes on measuring what comes out): the first bar of TEKNO #4 sat 6 LU under the rest
		if (clipped && variant == VAR_CANOPEE) {
			c.layer[l].match.doneBlocks = kClipDoneBlocks;
			c.layer[l].clipEarly = true;  // (lot1512 niveaux, M9) its make-up heard from the first block
		}
		// (FIX2) Watched while its level is measured: a sound that stays silent
		// under the notes is drawn again (drawWatch, advance()).
		drawWatchLayer = l;
		drawWatchNotes = 0.f;
		crestWatchLayer = !clipped ? l : -1;  // (lot 0812I, niveaux) (corr melodie, M9) CANOPEE too
		c.layer[l].heardNotes = 0;
		c.layer[l].heardSum = 0.0;
		c.layer[l].heardN = 0;
		if (!drawRedrawing)
			drawRetries = 0;
		firstLevelAsk(l);  // (lot2012 premiere) its level rendered apart, before its first note
		return true;
	}
	// --- (lot2012 canopee2) CHANT's GEN asks for an instrument -----------------------
	// CHANT next door (its melody on this CANOPEE) draws a sax, a trumpet or a
	// vibraphone in JAZZ / FUNK / LO-FI (NoteFrame::instr, instrGen): the sound its
	// notes play (the link's layer: Canopee::linkLayer) takes that instrument, by
	// GEN of SOUND's own draw (an entry of Undo, a short message): WINDS for the
	// sax and the trumpet, MALLET's Vibraphone. Once per GEN of CHANT (a new
	// number), never while it plays on; KEEP SOUND (PAS 2/6 GEN, encoder 4) keeps
	// the sound as it is. CANOPEE only (POLLEN, SOURCE have neither engine).
	// Not saved: the first number seen (a CHANT linked, a patch loaded) is taken as known.
	uint16_t chantInstrSeen = 0;
	bool chantInstrKnown = false;
	int forceDrawEngine = -1;  // soundDraw: this engine instead of the one drawn (the dice drawn as before)
	/// Every sample from the module: `driven` a link plays this CANOPEE, `f` its frame.
	void chantInstr(bool driven, const core::NoteFrame& f) {
		// (lot2012 niveaux2) The link's sound is metered while CHANT drives it (Layer::recent):
		// the level its instrument must come out at. Not driven: no meter, nothing run.
		const int ml = driven && variant == VAR_CANOPEE ? c.linkLayer() : -1;
		for (int k = 0; k < kLayers; k++)
			if (c.layer[k].recentOn != (k == ml)) {
				c.layer[k].recentOn = k == ml;
				c.layer[k].recent.reset();
			}
		if (!driven) {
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
		takeChantInstr(f.instr);
	}
	/// The instrument `in` (1 sax, 2 trumpet, 3 vibraphone) into the link's sound. False: not taken.
	bool takeChantInstr(int in) {
		static const char* const kName[4] = {"", "SAX", "TRUMPET", "VIBES"};
		if (in < 1 || in > 3 || variant != VAR_CANOPEE)
			return false;
		const int l = c.linkLayer();
		if (genKeep == GK_SOUND) {
			guide.say("CHANT %s: KEEP SOUND holds S%d", kName[in], l == kUpper ? 1 : 2);
			return false;
		}
		c.keep(in == 3 ? "CHANT: vibraphone" : in == 1 ? "CHANT: sax" : "CHANT: trumpet");
		const int was = c.focus;
		c.focus = l;
		// (lot2012 niveaux2) The level of the sound it replaces, as the hand heard it (after the
		// trim, the meter of the link's layer): the match aims there, not at a GEN's level.
		// A factory piano at its own level (0.41 V) gave way to a trumpet at a GEN's (0.98 V):
		// +7.6 dB. No meter yet (a sound not heard): a GEN's level, as before.
		const float wasLufs = c.layer[l].recentOn && c.layer[l].recent.count >= 3 ? c.layer[l].recent.measured() : -120.f;
		const int wasEngineChant = c.editedEngine(l);  // (lot2012 niveaux3)
		forceDrawEngine = in == 3 ? E_MALLET : E_WINDS;
		drawRedrawing = true;  // its retries stay as they were
		soundDraw(false);
		drawRedrawing = false;
		forceDrawEngine = -1;
		if (wasLufs > -70.f && c.layer[l].match.active) {
			const float d = wasLufs - kDrawLufs;
			c.layer[l].match.target += d;  // what the draw took off its target (a chorus) stays off
			// (lot2012 niveaux3) and from there: its first note at the level of the sound it
			// replaces (0.27 V for 0.65 the 400 ms of the match's first block). Another engine
			// only: the same one kept the trim it was heard at.
			if (c.editedEngine(l) != wasEngineChant) {
				float g = c.layer[l].match.want * std::pow(10.f, d / 20.f);
				g = g < levelmatch::Matcher::kGainMin ? levelmatch::Matcher::kGainMin : (g > levelmatch::Matcher::kGainMax ? levelmatch::Matcher::kGainMax : g);
				c.layer[l].match.want = g;
				c.sound.layer[l].trim = g;
			}
		}
		c.layer[l].recent.reset();  // the new sound's own level from now on
		const int e = c.editedEngine(l);
		Host& h = c.hostOf(l, e);
		c.locksAside();
		h.envToRest();  // (lot 19)
		if (e == E_WINDS) {
			WindsHost& w = static_cast<WindsHost&>(h);
			w.askHorn = in == 1 ? 1 : 2;
			w.drawOwn(soundSeed = soundSeed * 1664525u + 1013904223u, CAT_LEAD);
			w.askHorn = 0;
		}
		else if (e == E_MALLET) {
			char name[32];
			for (int i = 0; i < h.presets(); i++) {
				h.presetName(i, name, sizeof(name));
				if (std::strcmp(name, "Vibraphone") == 0) {
					h.loadPreset(i);
					break;
				}
			}
		}
		c.sync(l);
		c.locksBack();
		// A known instrument: not drawn again for a silence or a crest.
		drawWatchLayer = -1;
		crestWatchLayer = -1;
		c.focus = was;
		guide.say("CHANT > %s on S%d", kName[in], l == kUpper ? 1 : 2);
		return true;
	}
	/// (v2 styles melo, the drives of v1) GEN of SOUND in a hard style: the
	/// insert CLIP on the sound, in slot A when it is free (or a CLIP already),
	/// else in slot B; another effect the hand put there stays. Its curve drawn
	/// among the hard ones (HARD, STACK, RECTIFY, FUZZ, DIGITAL), DRIVE moderate,
	/// TIGHT a little (the low end stays clean), LEVEL a little under (the match
	/// of the loudness follows).
	// (corr melodie, M10) HARDCORE, MENTAL, ACIDCORE: the wall without a crest
	// (PLR 0.5 to 4.6 dB): the CLIP blended with the dry sound and driven less,
	// the grind kept, the attacks heard through it. (M11) TEKNO, HARDTEK,
	// HARDTECHNO: their chords took the kick's place (37 to 66 % under 120 Hz):
	// a low shelf after the CLIP (TIGHT before the curve did not move it). The dice drawn
	// are the same (the same engines, the same types); other styles: as before.
	static constexpr float kHardBlend = 0.55f;
	static float hardBlend(int st, int law = kDrawLaw1) { return st == GS_HARDCORE ? (law >= kDrawLaw2 ? kHardcoreBlend2 : 0.08f) : kHardBlend; }  // the hoover chords held: more of the dry
	// (corr2 melodie, M5) Law 2, HARDCORE: the dry Jupiter-8 / JP-8000 kept bright at 8 %
	// (10-16 % of the energy above 6 kHz, MELODY 22-27 %): the CLIP blended at 30 %, its TONE
	// darker, and a high shelf -6 dB from 6 kHz after it (slot B when free).
	static constexpr float kHardcoreBlend2 = 0.3f;
	static bool hardBlended(int st, bool voice = false) { return st == GS_HARDCORE || st == GS_MENTAL || st == GS_ACIDCORE || (voice && st == GS_TRIBE); }  // SOURCE's TRIBE: PLR 3.8
	static bool hardLowCut(int st) { return st == GS_TEKNO || st == GS_HARDTEK || st == GS_HARDTECHNO; }
	/// (corr2 melodie, M9) Where the match of a hard style's GEN lands on CANOPEE, by engine
	/// (medians of 10 fresh modules of each of the 7 hard styles, tools/corr2_melodie_probe.cpp):
	/// its trim (dB) and its CLIP's LEVEL (HARDCORE: its CLIP mixed, 0.61 whatever the engine).
	/// The match started from 0 dB and 0.6: the first bar 5 to 10 LU under the settled ones,
	/// the second 2 to 4 (the CLIP's make-up lands after the 2 s of the match).
	static float hardStartTrim(int st, int e) {
		float db = 12.f;
		switch (e) {
			case E_HOOVER: db = 13.f; break;
			case E_VIRUS: db = 3.f; break;
			case E_JUNO: db = 6.f; break;
			case E_PROPHET5: db = 20.f; break;
			case E_POLYSIX: db = 12.f; break;
			case E_JP8000: db = st == GS_HARDCORE ? 5.f : 12.f; break;
			case E_MONOPOLY: db = 18.f; break;
			case E_JUPITER8: db = st == GS_HARDCORE ? 12.f : 20.f; break;
			case E_ORGAN: db = 13.f; break;
			case E_PPG: db = 5.f; break;
			case E_CS80: db = 8.f; break;
			default: break;
		}
		return std::pow(10.f, db / 20.f);
	}
	static float hardStartClip(int st, int e) {
		if (st == GS_HARDCORE)
			return 0.61f;
		switch (e) {
			case E_HOOVER: return 0.60f;
			case E_JUNO: return 0.56f;
			case E_VIRUS: return 0.70f;
			case E_PPG: return 0.64f;
			case E_CS80: return 0.61f;
			case E_POLYSIX: return 0.85f;
			case E_JP8000: return 0.83f;
			case E_PROPHET5: return 0.93f;
			case E_MONOPOLY: return 0.88f;
			case E_JUPITER8: return 0.84f;
			case E_ORGAN: return 0.84f;
			default: return 0.75f;
		}
	}
	template <typename Next>
	static bool drawHardClip(core::InsertState& ins, Next& next, float level = 0.6f, int st = -1, bool voice = false, int law = kDrawLaw1) {
		using namespace core::drive;
		static const int kTypes[5] = {DT_HARD, DT_STACK, DT_RECT, DT_FUZZ, DT_DIGITAL};
		auto u = [&] { return static_cast<float>(next() % 10001u) / 10000.f; };
		const float mix = hardBlended(st, voice) ? hardBlend(st, law) : 1.f;
		if (ins.fx == core::IFX_NONE || ins.fx == core::IFX_CLIP) {
			ins.fx = core::IFX_CLIP;
			ins.mix = mix;
		}
		else if (ins.fx2 == core::IFX_NONE || ins.fx2 == core::IFX_CLIP) {
			ins.fx2 = core::IFX_CLIP;
			ins.mix2 = mix;
		}
		else
			return false;
		float* q = ins.p[core::IFX_CLIP];
		q[0] = static_cast<float>(kTypes[next() % 5u]);
		const float ud = u();
		q[1] = hardBlended(st, voice) ? 0.12f + 0.2f * ud : 0.25f + 0.3f * ud;  // DRIVE
		q[2] = 0.55f + 0.3f * u();   // TONE
		const bool dark2 = law >= kDrawLaw2 && st == GS_HARDCORE && !voice;  // (corr2 melodie, M5)
		if (dark2)
			q[2] = 0.25f + 0.25f * (q[2] - 0.55f) / 0.3f;  // the same die, darker: 0.25-0.5
		q[3] = level;                // LEVEL (0.6: -3 dB or so; the match follows, before it)
		q[4] = 0.15f + 0.2f * u();   // TIGHT
		// (corr melodie, M11) after the CLIP, in slot B when it is free: the EQ's
		// low shelf -15 dB at 150 Hz (the sub of the Polysix / Prophet sounds).
		if (hardLowCut(st) && ins.fx == core::IFX_CLIP && ins.fx2 == core::IFX_NONE) {
			ins.fx2 = core::IFX_EQ;
			ins.mix2 = 1.f;
			float* e = ins.p[core::IFX_EQ];
			e[0] = 0.f;     // LOW gain -15 dB
			e[1] = 0.572f;  // LOW 150 Hz
			e[2] = 0.5f;    // MID 0 dB
			e[3] = 0.5f;
			e[4] = 0.5f;
			e[5] = 0.5f;    // HIGH 0 dB
			e[6] = 0.5f;
		}
		if (dark2 && ins.fx == core::IFX_CLIP && ins.fx2 == core::IFX_NONE) {  // (corr2 melodie, M5)
			ins.fx2 = core::IFX_EQ;
			ins.mix2 = 1.f;
			float* e = ins.p[core::IFX_EQ];
			for (int i = 0; i < 5; i++)
				e[i] = 0.5f;  // LOW, MID flat
			e[5] = 0.3f;      // HIGH -6 dB
			e[6] = 0.586f;    // from 6 kHz (core::insdyn::eqHighHz)
		}
		return true;
	}
	/// (lot 0812B couleur, B5) The engines whose every factory sound comes out mono
	/// (measured: side / mid under -180 dB; the instruments have one output).
	static bool monoOut(int e) {
		return e == E_PROPHET5 || e == E_JUPITER8 || e == E_POLYSIX || e == E_PS3100 || e == E_MONOPOLY || e == E_DX7 || e == E_CZ101 || e == E_CHIP ||
		       e == E_BOWED;  // (lot 2412 moteurs) the TX81Z has its SPREAD, the Farfisa its WIDTH
	}
	/// The chorus GEN puts on a pad of a mono engine, by style: the send (0: none)
	/// and its mode (1 I, 2 II, 3 I+II). The chill ones the widest, the psy ones a
	/// touch, the hard ones none (their CLIP, their stab in the centre).
	static constexpr float kGenChorusSend[GS_COUNT] = {0.45f, 0.3f, 0.35f, 0.5f, 0.3f, 0.3f, 0.35f, 0.3f,
	                                                   0.f, 0.f, 0.f, 0.f, 0.f, 0.25f, 0.2f, 0.2f,
	                                                   0.f, 0.f,  // (lot 0812F gensons) MENTAL ACIDCORE: hard, none
	                                                   0.3f, 0.35f,  // (lot 1212 styles) TECHNO, FREE
	                                                   0.3f, 0.25f, 0.4f, 0.3f, 0.25f, 0.4f, 0.45f, 0.35f, 0.3f,  // (corr melodie, M6) HOUSE .. AFRO
	                                                   0.4f, 0.25f};  // (corr2 melodie, M15) DNB, BREAKS
	static constexpr int kGenChorusMode[GS_COUNT] = {3, 1, 1, 3, 2, 2, 1, 1, 1, 1, 1, 1, 1, 2, 1, 2, 1, 1, 1, 3,  // (lot 1212 styles) + TECHNO FREE
	                                                 1, 1, 3, 1, 1, 2, 3, 2, 1,  // (corr melodie, M6) HOUSE .. AFRO
	                                                 3, 1};  // (corr2 melodie, M15) DNB, BREAKS
	/// What the chorus adds to the layer, dB: its copies (1.164 x the send, Fx.hpp)
	/// taken as unrelated to the dry sound. 0.45: +1.1 dB.
	static float chorusLiftDb(float send) {
		const float g = 1.164f * send;
		return 10.f * std::log10(1.f + g * g);
	}
	/// (lot 0812B couleur, B5) GEN of SOUND: a pad (PAD, STRINGS, TEXTURE) drawn on a
	/// mono engine (P5, Jupiter-8, Polysix, PS-3100, Mono/Poly...) gets the
	/// layer's chorus of the style; the FULL-ON Nord Lead too (its unison stays
	/// off: soundDraw). The chorus a GEN put before and the hand left goes
	/// back first. Only GEN: a sound loaded keeps its own. Returns the lift, dB.
	float genChorus(int l, int e, int role, int st) {
		FxSettings& fx = c.sound.layer[l].fx;
		if (genChorusPosed[l] >= 0.f && std::fabs(fx.chorus - genChorusPosed[l]) < 1e-6f) {
			fx.chorus = genChorusWas[l];
			fx.chorusMode = genChorusWasMode[l];
		}
		genChorusPosed[l] = -1.f;
		st = st < 0 ? 0 : st % GS_COUNT;
		const bool pad = role == CAT_PAD || role == CAT_STRINGS || role == CAT_TEXTURE;
		const bool wide = (pad && monoOut(e)) || (st == GS_FULLON && e == E_NORDLEAD);
		const float send = kGenChorusSend[st];
		if (!wide || send <= 0.f || fx.chorus >= send)
			return 0.f;
		genChorusWas[l] = fx.chorus;
		genChorusWasMode[l] = fx.chorusMode;
		const float lift = chorusLiftDb(send) - chorusLiftDb(fx.chorus);
		fx.chorus = send;
		fx.chorusMode = kGenChorusMode[st];
		genChorusPosed[l] = send;
		return lift;
	}
	/// (FIX2) GEN with ENGINES = ALL married any engine to the pattern: 2 GEN in
	/// 64 were silent (a JP-8000 pad of slow attack on 62 ms steps: -180 dB for
	/// 8 s; a Mono/Poly at -52.6 dB). A sound drawn that gives nothing over the
	/// -40 dBFS (its own sound, trim in) after 3 s of the clock with notes sent to it
	/// is drawn again, 4 times at most.
	int drawWatchLayer = -1;
	float drawWatchNotes = 0.f;
	int drawRetries = 0;
	bool drawRedrawing = false;
	static constexpr float kDrawWatchSeconds = 3.f;
	static constexpr int kDrawRetriesMax = 4;
	/// (lot 0812I, niveaux, a_son 3.4) A sound DRAW drew whose match ended held by its crests
	/// (trim x the loudest sample at the ceiling) was drawn again (POLLEN from 6 LU short,
	/// CANOPEE 4, SOURCE 3). (lot2012 niveaux3) No longer: crestWatch only says it.
	int crestWatchLayer = -1;
	void crestWatch() {
		const int l = crestWatchLayer;
		if (l < 0 || l >= kLayers)
			return;
		const levelmatch::Matcher& m = c.layer[l].match;
		if (m.active)
			return;
		crestWatchLayer = -1;
		if (m.blocks < levelmatch::Matcher::kBlocksDone || m.ceiling <= 0.f || !(m.peakIn > 1e-6f))
			return;
		const bool held = m.want * m.peakIn >= 0.98f * m.ceiling;
		const float reach = m.measured() + 20.f * std::log10(m.want > 1e-6f ? m.want : 1e-6f);
		// (lot2012 niveaux3) The sound is never drawn again after the fact (Terrain became a
		// Polysix 2.3 s after its GEN, by itself): its crests go to the layer's limiter
		// (kCrestRoom), and one still held under its level stays, the screen says by how much.
		const float shortBy = m.target - reach;
		if (held && shortBy > kCrestSayLu)
			guide.say("GEN: -%d LU (crests)", static_cast<int>(shortBy + 0.5f));
	}
	static constexpr float kCrestSayLu = 1.5f;
	/// (corr2 melodie, M9) A hard style's sound that gives nothing at all (under -70 dBFS) after
	/// 0.5 s of notes is drawn again then (TRIBE #0: a JP-8000 silent two bars at 175 BPM, -99
	/// LUFS). The other styles wait the 3 s (a slow pad of AMBIENT is quiet at 0.5 s).
	static constexpr float kDrawWatchEarly = 0.5f;
	static constexpr int kClipDoneBlocks = 8;  // (corr2 melodie, M9) 0.8 s of the match's 100 ms steps
	void drawWatch(float dt) {
		int l = drawWatchLayer;
		if (l < 0 || l >= kLayers)
			return;
		const Layer& L = c.layer[l];
		if (runningNow && L.heardNotes > 0)
			drawWatchNotes += dt;
		const bool early = drawWatchNotes >= kDrawWatchEarly && drawWatchNotes - dt < kDrawWatchEarly;
		if (early && genStyleHard(c.lines.style % GS_COUNT) && (L.heardN ? L.heardSum / L.heardN : 0.0) < 1e-5 && drawRetries < kDrawRetriesMax) {
			drawWatchNotes = kDrawWatchSeconds;  // silent: drawn again below
		}
		else if (drawWatchNotes < kDrawWatchSeconds)
			return;
		drawWatchLayer = -1;
		const double ms = L.heardN ? L.heardSum / L.heardN : 0.0;
		if (ms > 0.1 * 0.1)  // -40 dBFS (10 V = 0 dB), 26 dB under the target: it is heard
			return;
		if (drawRetries >= kDrawRetriesMax)
			return;
		drawRetries++;
		int was = c.focus;
		c.focus = l;
		drawRedrawing = true;
		soundDraw(false);
		drawRedrawing = false;
		c.focus = was;
		guide.say("GEN: silent sound, drawn again");
	}
	/// (r2, son.md S1) The loudness a sound DRAW drew is matched to, LUFS of the
	/// engine's own sound (CANOPEE's output lands near -18 with its effects).
	// (FIX2) -13.7 (was -17.7): the GEN sat 3 to 5 dB under the own sounds once
	// those had their levels (Levels.hpp): GEN 11 / 222 / 3333 -23.2 / -23.9 /
	// -25.4 LUFS against -20.0 for the own sounds (the sortie measure).
	static constexpr float kDrawLufs = -13.7f;
	// (crash test, 17/11) 10 V (was 7): the plucks of FOREST sat 9 dB under the other GEN, held
	// by their crests; the machine's -5 dB comes after (5.6 V at the output) and the guard is at 9.
	// (v10) 14 V (was 10): the machine's -5 dB leaves them at 7.9 V, under the guard
	// (9 V); the styles whose crests held the match sat 2 to 6 LU under the others
	// (CANOPEE FULL-ON -22.6, HARDTEK -21.8, DUB -21.7 against a median of -19.1;
	// SOURCE's seven styles on the Harmonizer -21.8 .. -25.1 against -20.6).
	static constexpr float kDrawCeiling = 14.f;
	static constexpr float kDrawCeilingClipped = 30.f;  // (v6) before a CLIP GEN put there
	// (lot2012 niveaux3) +6 dB of crests over kDrawCeiling the layer's limiter takes (crestG):
	// a DX7 of bells, a vocoder, a Harmonizer reach their level instead of being drawn again.
	static constexpr float kCrestRoom = 2.f;
	/// (v10) An engine or a factory sound chosen by the hand: matched as it plays
	/// to the loudness a GEN's sound lands on (kDrawLufs), from the trim it comes
	/// with. v8: turning Engine went from -60.8 LUFS (Winds) to -14.1 (DX7), the
	/// trim back to 1; the 321 factory sounds sat 8 LU under a GEN (median -26.8
	/// against -19.1), 67 of them more than 6 LU from their median. Their timbre
	/// untouched; a sound of a patch is read with its own trim, as before.
	// (corr melodie, M21) `index`: the factory sound Browse loaded. Its first strike came
	// at the level of the sound before, gliding, and from the factory trim (Levels.hpp: a
	// boost held to +9 dB, a peak of 3.4 V) while the match ends far from it on some: the
	// match starts from the trim it ends on (handTrimDb10) when known, at once.
	void handLevel(int l, int index = -1) {
		float from = c.sound.layer[l].trim;
		const int e = c.editedEngine(l);
		if (index >= 0 && handTrimKnown(e, index))
			from = trimOfDb10(handTrimDb10(e, index));
		levelStart(l, from);
		// The level of the sound before glided to this one over 150 ms (levelmatch::glide):
		// the first strike of MOSSBELL after HOLOWLOG came 15 dB loud. Another sound: its own
		// level at once.
		if (index >= 0)
			c.layer[l].trimNow = from;
		if (index >= 0 && handTrimKnown(e, index))
			levelKnown(l, from);
	}
	/// (28/12) The gain a sound starts from is its own (measured before): the match only climbs over it
	/// once it has heard a second of it, and takes nothing 14 dB under it for the sound (LevelMatch::quietLufs).
	void levelKnown(int l, float from) {
		levelmatch::Matcher& m = c.layer[l].match;
		m.holdUp = 10;
		m.quietLufs = std::fmax(levelmatch::Matcher::kSilentLufs, m.target - 20.f * std::log10(std::fmax(from, 1e-3f)) - 14.f);
	}
	/// (v10, pass 2) An engine chosen by the hand. WINDS opens on an Attack of 0.25
	/// (37 ms): on the 62 ms notes of a line its tube never spoke (-42.7 LUFS, under
	/// what the match takes for sound; -60.8 in v8's line). At 0.05 it does (-22.0);
	/// an Attack the hand has set, its factory sounds and the patches keep theirs.
	static constexpr float kWindsOpening = 0.25f, kWindsAttack = 0.05f;
	static constexpr float kPpgOpening = 40.f / 63.f;
	struct OpenRelease {
		int engine;
		float opening, release;
	};
	static constexpr OpenRelease kOpenRelease[] = {{E_PPG, 46.f / 63.f, 28.f / 63.f}, {E_POLYSIX, 0.8f, 0.68f}};
	void handEngine(int l) {
		if (c.editedEngine(l) == E_WINDS && std::fabs(commonShown(l, C_ATTACK) - kWindsOpening) < 1e-3f)
			commonSet(l, C_ATTACK, kWindsAttack);
		// (lot 26) PPG and Polysix open on a pad: a key let go was still at -13 and -23 dB four seconds later,
		// under whatever came next. The same rule: only from the value they open on.
		for (const auto& r : kOpenRelease)
			if (c.editedEngine(l) == r.engine && std::fabs(commonShown(l, C_RELEASE) - r.opening) < 2e-3f)
				commonSet(l, C_RELEASE, r.release);
		// (lot 26) PPG's opening pad took 1.2 s to rise: a short key was 20 dB under a held one. 0.2 s.
		if (c.editedEngine(l) == E_PPG && std::fabs(commonShown(l, C_ATTACK) - kPpgOpening) < 2e-3f) {
			c.hostOf(l, E_PPG).set(wave22::P_A2, 18.f);
			c.sync(l);
		}
		handLevel(l);
		static_assert(sizeof(kStartTrimDb10) / sizeof(kStartTrimDb10[0]) == kInstrumentCount, "one start an instrument");
		// (lot 26) From the trim of its own, at once: not from the one of the instrument before.
		const int i = c.editedInstrument(l);
		if (i < 0 || i >= kInstrumentCount)
			return;
		const float from = trimOfDb10(kStartTrimDb10[i]);
		// With the opening saw, chords reach the matcher's target below
		// the single-key ceiling. Match their sustained level separately.
		levelStart(l, from, c.editedEngine(l) == E_PROPHET5 ? -1.6f : 0.f);
		c.layer[l].trimNow = from;
		levelKnown(l, from);
		if (swells(instrumentAt(i).label))
			c.layer[l].roof = from * kSwellRoof;
	}
	/// (v10) POLLEN: what each style's GEN lands at, against the sequence it
	/// plays (the match hears the engine alone, a note at a time): 8 seeds a style
	/// spread 5.7 LU (FULL-ON -16.8 .. TEKNO -22.5 LUFS, v8 gen8); brought to
	/// -19.5, the level of CANOPEE's, SOURCE's and ROSEE's GEN. Tenths of dB, by
	/// GenStyle (Lines.hpp).
	// (lot 0812F gensons) MENTAL as TEKNO, ACIDCORE as HARDCORE: they land 1.8 and 0.9 LU under the
	// median of the others at 190 BPM (test_lot0812f_gensons_mental; the trim did not move that GEN)
	// (lot 0812I, niveaux) Fitted again with the ceiling at 14 V and the crest watch
	// (6 GEN a style, a_son): the styles more than 1 LU from -19.5 moved by their gap
	// (was {-7, -9, -12, -19, -8, -1, 3, -9, 12, 30, 4, -15, 14, -27, -1, 20, 30, 14}),
	// but FOREST, TEKNO, DARKPSY and MENTAL: their grains held by their crests (-22
	// median), a higher target did not lift them (tried: +2.8 dB, the same -22).
	static constexpr int8_t kPollenStyleTrimDb10[GS_COUNT] = {-7, -9, -12, -19, -8, -1, -8, 3, 29, 30, 4, -15, -7, -4, -1, 8, 30, 1,
	                                                          -15, 0,  // (lot 1212 styles) TECHNO (HARDTECHNO's), FREE
	                                                          // (corr melodie, M6) HOUSE .. AFRO: the trims of their neighbours (TECHNO, DUB,
	                                                          // DOWNTEMPO, AMBIENT, PROG, PSYCHILL, AMBIENT, FOREST, TRIBE)
	                                                          -15, -12, -8, -19, 3, -7, -19, -9, 29,
	                                                          -8, -12};  // (corr2 melodie, M15) DNB (DOWNTEMPO's), BREAKS (FUNK's)
	/// (v10, merge) POLLEN's trims above were measured under 10 V, which its
	/// TEKNO, HI-TECH and HARDCORE reach: 14 V would add to their trims.
	// (lot 0812I, niveaux, a_son 3.4) 14 V (was 10), as the others: the machine's -5 dB
	// puts it at 7.9 V at the output, under the guard (9 V). At 10 (5.6 V there) the
	// 36 draws of POLLEN 6 to 13 LU under the target were all held by it (trim x the
	// crest heard = 10.0); its style trims fitted again below the match.
	static constexpr float kPollenDrawCeiling = 14.f;
	/// (lot2012 niveaux3) Where a GEN of each engine lands, in LUFS of its own sound before the
	/// trim (the match's measure): the median of 8 draws an engine over the styles
	/// (build/tmp x eng, 20/12), tenths of dB; 0 = not measured (the trim starts from 1, as
	/// before). The trim a draw starts from aims there, 1 dB under (a first note a little soft
	/// rather than loud), +-18 dB at most: the match then refines it.
	static constexpr int16_t kDrawLandLufs10[E_COUNT] = {-175, -256, -307, -195, -173, -240, -254, -181, -218, -178, -201, -271, -218,  // JUNO .. NORDLEAD
	                                                    -224, -254, -210, -198, -185, -271, -192, -202, -153, -155, -142, -232,  // TINE .. DRONES
	                                                    -251, -227, -281, -245,  // VECTOR, ADDITIVE, POLYSEM, CS80
	                                                    -216, -175, -212, -256,  // GRAINS (lot 26: less its styles' trims), VOCODER, SPEAK, HARMO (SOURCE's draws)
	                                                    // (lot 26) the eight that were not measured: 16 draws a style (28/12)
	                                                    -300, -243,        // TERRAIN, ONDE
	                                                    -273, -221, -261,  // TX81Z, FARFISA, RARITIES
	                                                    -220, -256, -218};  // SCANNED, EIGHTIES, DIGITAL
	static_assert(sizeof(kDrawLandLufs10) / sizeof(kDrawLandLufs10[0]) == E_COUNT, "one landing an engine");
	static constexpr int16_t kDrawLandSourceChoir10 = -260;  // SOURCE's CHOIR draws its own voice (CANOPEE's: -19.8)
	float drawStartTrim(int e, float target) const {
		if (e < 0 || e >= E_COUNT || kDrawLandLufs10[e] == 0)
			return 1.f;
		const int land = variant == VAR_SOURCE && e == E_CHOIR ? kDrawLandSourceChoir10 : kDrawLandLufs10[e];
		const float db = target - 0.1f * static_cast<float>(land) - 1.f;
		return std::pow(10.f, (db < -18.f ? -18.f : (db > 18.f ? 18.f : db)) / 20.f);
	}
	// --- (lot2012 premiere) the level of a sound drawn, rendered apart (FirstLevel.hpp) --------
	// A sound GEN, CHANT's instrument or a MUTATE of SOUND drew is rendered by the worker
	// (its own host, a copy of the sound) and measured as the match measures; the gain found
	// is where the match starts, until the match's first block. Asked here, posted at the next
	// sample (the draw is over: CHANT's instrument loaded), read back on the audio thread.
	// The module registers firstLevel with the worker (Canopee.cpp); without it nothing is
	// posted (the tests): the table's trim, as before. Not saved; a patch loaded is not drawn.
	canopee::FirstLevel firstLevel;
	int firstAsk = -1;     // the layer whose sound waits to be posted
	int firstPosted = -1;  // the layer of the job the worker has
	uint32_t firstSerial = 0, firstWant[kLayers] = {};
	float firstCostMs = 0.f;  // the worker's last render (ms), for the tools
	int firstApplied = 0;     // answers taken (tools)
	// The answer lands while the match has not taken its first block of the new sound; after
	// that the match knows better. The first notes are never held for it: until it lands they
	// play at the table's trim; then the trim glides there.
	void firstLevelAsk(int l) {
		if (!firstLevel.served.load(std::memory_order_relaxed) || l < 0 || l >= kLayers)
			return;
		firstAsk = l;
		firstWant[l] = ++firstSerial;
	}
	bool firstEarlyTaken = false;
	int firstPostedEngine = -1;
	void firstLevelStep() {
		// Its first 100 ms rendered (2 to 13 ms): a first answer, the gain alone; the whole one after.
		// Not the voices (VOCODER, SPEAK, HARMO, CHOIR): a consonant, a breath first, the gain of
		// 150 ms came 4 to 10 dB too high on SOURCE (7 GEN of 102 out of 2 dB, 21/12).
		if (firstPosted >= 0 && !firstEarlyTaken && firstLevel.earlyId.load(std::memory_order_acquire) == firstWant[firstPosted]) {
			firstEarlyTaken = true;
			const int e = firstPostedEngine;
			if (e != E_VOCODER && e != E_SPEAK && e != E_HARMO && e != E_CHOIR)
				firstLevelTake(firstPosted, firstLevel.earlyGain.load(std::memory_order_relaxed), false);
		}
		int st = firstLevel.state.load(std::memory_order_acquire);
		if (st == canopee::FirstLevel::FL_DONE) {
			const int l = firstPosted;
			firstPosted = -1;
			firstCostMs = firstLevel.costMs;
			if (l >= 0 && firstLevel.doneId == firstWant[l] && firstLevel.gain > 0.f)
				firstLevelTake(l, firstLevel.gain, true);
			firstLevel.state.store(canopee::FirstLevel::FL_IDLE, std::memory_order_release);
			st = canopee::FirstLevel::FL_IDLE;
		}
		if (st != canopee::FirstLevel::FL_IDLE || firstAsk < 0)
			return;
		const int l = firstAsk;
		firstAsk = -1;
		Layer& L = c.layer[l];
		Host& h = c.hostA(l);
		// A B of another engine (morphed in) or an engine that cannot be copied: the table.
		if (!L.match.active || L.match.blocks > 0 || c.hostB(l) || !canopee::FirstLevel::renderable(h.engine, h.engine == E_GRAINS ? h.get(pollen::P_FROM) : 0.f))
			return;
		canopee::FirstLevelJob& j = firstLevel.job;
		j.engine = h.engine;
		for (int p = 0; p < h.count && p < kMaxParams; p++)
			j.v[p] = h.get(p);
		h.extrasTo(j.extras);
		j.seconds = 2.f;  // at most: the worker stops at its budget (FirstLevel::kBudgetMs)
		j.sampleRate = c.sampleRate;
		// What the layer's line plays (LOWER's own line, else the sequence), from its first
		// note: each step's notes, velocity and gate at the tempo. No line: one note held, the
		// layer's last (the engine's), else middle C there, at a middle velocity.
		{
			const Seq& q = c.lines.duo() && l == kLower ? c.seqLo : c.seq;
			const float bpm = c.bpm > 20.f ? c.bpm : 120.f;
			const double tickSec = 60.0 / (bpm * 24.0);
			j.tickSamples = static_cast<float>(tickSec * j.sampleRate);
			const double stepSec = q.stepTicks() * tickSec;
			const int len = q.length > 0 && q.length <= Seq::kSteps ? q.length : 16;
			int first = -1;
			for (int s = 0; s < len && first < 0; s++)
				if (q.step[s].count > 0)
					first = s;
			j.events = 0;
			for (int k = 0; first >= 0 && j.events < canopee::FirstLevelJob::kEvents; k++) {
				const double t = k * stepSec;
				if (t >= j.seconds)
					break;
				const Seq::Step& st = q.step[(first + k) % len];
				canopee::FirstLevelJob::Event& ev = j.ev[j.events];
				ev.n = 0;
				for (int i = 0; i < st.count && i < Seq::kNotes; i++) {
					const int t2 = st.note[i] >= 0 ? c.layerNote(l, st.note[i]) : -1;
					if (t2 >= 0)
						ev.note[ev.n++] = static_cast<int8_t>(t2);
				}
				if (!ev.n)
					continue;
				ev.vel = st.vel ? st.vel : 100;
				ev.on = static_cast<int>(t * j.sampleRate);
				// The steps after it that tie (TIE): its notes go on through them.
				int ties = 0;
				while (ties < len - 1 && q.step[(first + k + ties + 1) % len].tie)
					ties++;
				ev.off = static_cast<int>((t + stepSec * (ties + q.stepGate(st))) * j.sampleRate);  // (2026-12-26) its own gate, as Seq::noteTicks
				if (ev.off <= ev.on)
					ev.off = ev.on + 1;
				j.events++;
			}
		}
		j.note = L.keyNote != 60 ? L.keyNote : c.layerNote(l, 60);
		if (j.note < 0)
			j.note = 60;
		j.velocity = 100;
		const LayerSettings& s = c.sound.layer[l];
		j.resoGain = L.resoGain * (s.lfModel != 0.f && !c.clipOn(l) ? s.postTrim : 1.f);
		j.trim = s.trim;
		const float lf[5] = {s.lfModel, s.lfCut, s.lfReso, s.lfKey, s.lfEnv};  // (lot 26)
		std::copy(lf, lf + 5, j.lf);
		j.shape = s.shape;  // (29/12) its envelope
		j.match = L.match;
		j.id = firstWant[l];
		firstPosted = l;
		firstPostedEngine = h.engine;
		firstEarlyTaken = false;
		firstLevel.state.store(canopee::FirstLevel::FL_ASKED, std::memory_order_release);
	}
	static constexpr int kFirstBlocks = 4;
	void firstLevelTake(int l, float g, bool whole) {
		Layer& L = c.layer[l];
		if (!L.match.active || L.match.blocks != L.firstSeed || g <= 0.f || !std::isfinite(g))
			return;  // the match has heard the sound: it knows better
		g = g < levelmatch::Matcher::kGainMin ? levelmatch::Matcher::kGainMin : (g > levelmatch::Matcher::kGainMax ? levelmatch::Matcher::kGainMax : g);
		const bool silent = L.heardNotes == 0 && L.match.peakIn < 1e-3f;
		L.match.want = g;
		c.sound.layer[l].trim = g;
		if (L.roof > 0.f)  // (2026-12-26) a GEN of notes came before the sound's first level: that one
			L.roof = g;
		// The match goes on from the render's blocks: what the sound itself plays next refines
		// the level by a block's share, the first notes do not start it again (SOURCE's voices
		// came 10 dB over then under on their first syllables). Not under a CLIP GEN put there
		// (its make-up counts the match's blocks from the first note): the gain alone.
		// The render counts as kFirstBlocks blocks of the doneBlocks the match hears.
		const canopee::FirstLevel& f = firstLevel;
		L.firstFast = true;
		if (whole && !L.clipLift && f.measuredZ > 0.f && L.match.doneBlocks > 2 * kFirstBlocks) {
			for (int b = 0; b < kFirstBlocks; b++)
				L.match.block[b] = f.measuredZ;
			L.match.blocks = kFirstBlocks;
			L.firstSeed = kFirstBlocks;
			L.match.peakIn = std::fmax(L.match.peakIn, f.peakIn);
			L.match.pk1 = f.pk1;
			L.match.pk2 = f.pk2;
		}
		if (silent)
			L.trimNow = g;  // nothing sounds yet: at once
		// else its first note began: the trim glides there (10 ms, Canopee::process)
		firstApplied++;
	}
	void levelStart(int l, float from, float styleDb = 0.f) {
		crestWatchLayer = -1;  // (lot 0812I) soundDraw sets it again after this
		c.sound.layer[l].trim = from;
		c.layer[l].match.start(kDrawLufs + styleDb, from);
		c.layer[l].look.stop();  // (corrfiltres, S5)
		c.layer[l].roof = 0.f;  // (2026-12-26) another sound: nothing of the one before
		c.layer[l].shift = 0.f;
		c.layer[l].firstSeed = 0;  // (lot2012 premiere)
		// (21/12, review) an answer still on its way was rendered for the sound before: a number
		// of its own, so it is refused (a firstLevelAsk after this takes a new one again)
		firstWant[l] = ++firstSerial;
		c.layer[l].firstFast = false;
		// (lot2012 niveaux3) CANOPEE and SOURCE: room over the ceiling, the layer's limiter
		// holding the crests at kDrawCeiling (Canopee::kLayerCrest); POLLEN's style trims were
		// fitted under its ceiling, as it was.
		c.layer[l].match.ceiling = variant == VAR_POLLEN ? kPollenDrawCeiling : kDrawCeiling * kCrestRoom;
		// (corr melodie, M9) SOURCE FREE: the 20 blocks over 6 s (one in three). Its CHOIR
		// sang sparse the first 2 s (-29.6 LUFS heard, +16 dB), then full: -13.1 LUFS,
		// its crests on the 10 V guard. The others: every block, as before (tried on
		// all of SOURCE: GOA and TRANCE's Harmonizer 1 to 2 LU lower).
		// (corr2 melodie, M8) and every CHOIR drawn, whatever the style (SOURCE LOFI, DISCO, WORLD
		// drew it at the guard: -10.9 LUFS, crest 9 V, 1 400-2 080 samples over 8 V).
		c.layer[l].match.every = (variant == VAR_SOURCE && c.lines.style % GS_COUNT == GS_FREE) || c.editedEngine(l) == E_CHOIR ? 3 : 1;
		c.sound.layer[l].postTrim = 1.f;  // (corr2 melodie, M4) a new measure: the CLIP's make-up again
		c.layer[l].rideSum = 0.0;
		c.layer[l].rideN = 0;
		c.layer[l].clipLift = false;
		c.layer[l].clipMatch.stop();  // (v10, pass 2)
		c.layer[l].clipEarly = false;  // (lot1512 niveaux)
		c.layer[l].earlyTrim = 1.f;
		c.layer[l].earlyBlocks = 0;
		c.layer[l].clipEin = c.layer[l].clipEout = 0.0;
	}
	/// (r2, P1) The natives of engine `e` in layer `l`: a factory sound of its
	/// own instrument (CANOPEE's library: of the style's role first, else any of
	/// the engine), then each continuous setting its pages name moved up to
	/// +-15 % x Natives (the tuning, the octaves and the switches stay: the
	/// chords stay in key, the voice structure as the sound has it).
	template <typename Next>
	void drawNatives(int l, int e, int st, Next& next) {
		int cat = kStyleCategory[st % GS_COUNT];
		// (2026-11-23, lot v2 moteurs) An engine of the house draws a sound of its
		// own for the style's role (below), no factory sound.
		const bool own = c.hostOf(l, e).drawsOwn();
		int nCat = 0, nAll = 0;
		const auto wanted = [&](int index) { return drawModel < 0 || c.hostOf(l, e).presetModel(index) == drawModel; };  // (lot 26)
		const int most = lawNow() >= kDrawLaw12 ? (lawNow() >= kDrawLaw15 ? 1 << 15 : soundsBefore15(e)) : lawNow() >= kDrawLaw5 ? soundsBefore12(e) : soundsBefore5(e);  // (2026-12-25)
		for (int i = 0; i < c.library.count && !own; i++)
			if (c.library.item[i].machine == e && c.library.item[i].index < most && wanted(c.library.item[i].index)) {
				nAll++;
				nCat += c.library.item[i].category == cat;
			}
		if (nAll > 0) {
			bool byCat = nCat > 0;
			int pick = static_cast<int>(next() % static_cast<uint32_t>(byCat ? nCat : nAll)), item = -1;
			for (int i = 0; i < c.library.count && item < 0; i++)
				if (c.library.item[i].machine == e && c.library.item[i].index < most && wanted(c.library.item[i].index) && (!byCat || c.library.item[i].category == cat) && pick-- == 0)
					item = i;
			if (item >= 0) {
				char name[sizeof(c.sound.name)], part[kLayers][sizeof(c.sound.part[0])];
				std::memcpy(name, c.sound.name, sizeof(name));
				std::memcpy(part, c.sound.part, sizeof(part));
				int category = c.sound.category;
				c.loadFactory(l, e, c.library.item[item].index, false);
				std::memcpy(c.sound.name, name, sizeof(name));  // a sound drawn, not the factory's
				std::memcpy(c.sound.part, part, sizeof(part));
				c.sound.category = category;
			}
		}
		float amount = genNative < 0.f ? 0.f : (genNative > 1.f ? 1.f : genNative);
		Host& h = c.hostOf(l, e);
		const core::DeviceMap* was = &h.pages();
		c.locksAside();
		if (own) {
			h.genLaw(lawNow());
			h.genStyle(st);  // (v3 POLLEN / SOURCE) their engines draw for the style itself
			if (e == E_WINDS)  // (lot1512 son, 8) law 3: the jazz horns
				static_cast<WindsHost&>(h).jazzHorns = lawNow() >= kDrawLaw3 && st == GS_JAZZ;
			if (e == E_SPEAK)  // (lot 2512, circuits) law 7: the chips
				static_cast<SpeakHost&>(h).e.drawChips = lawNow() >= kDrawLaw7;
			if (e == E_SCANNED)  // (mot5 son) law 11
				static_cast<OwnHost<scannedpoly::Engine>&>(h).e.nearNote = lawNow() >= kDrawLaw11;
			h.drawOwn(next(), cat);
		}
		else if (variant == VAR_SOURCE && e == E_CHOIR)  // (v3 SOURCE) CHOIR's own GEN, in the style's voice
			static_cast<ChoirHost&>(h).gen(next(), kSourceChoirStyle[st % GS_COUNT]);
		// (moteurs 5) law 12: the pages of the instrument drawn; before, of the one that was there
		const core::DeviceMap& m = lawNow() >= kDrawLaw12 ? h.pages() : *was;
		const int drawn = e == E_ONDE ? OndeHost::kHostPages - 1 : m.count;  // (lot 7) ENV 4's page came last: no die for it
		for (int i = 0; i < drawn; i++)
			for (const core::DeviceControl& k : m.pages[i].control) {
				int p = k.param;
				if (p < 0 || p >= h.count || !h.sound(p) || h.stepped(p) || !k.name || !nativeDrawable(k.name))
					continue;
				if (e == E_PLUCK && p == cordes::pluck::PL_ORNAMENT && lawNow() < kDrawLaw12)  // no die for it then
					continue;
				if (lawNow() < kDrawLaw16 && p >= h.paramsBefore16())  // (lot 21) nor for these
					continue;
				float u = static_cast<float>(next() % 2001u) / 1000.f - 1.f;
				if (!nativeTunes(e, k.name))  // (lot 2412 accord) the die thrown all the same: the settings after it as before
					h.setNorm(p, h.norm(p) + u * 0.15f * amount);
			}
		if (e == E_GRAINS && lawNow() >= kDrawLaw17)  // (lot 26)
			static_cast<PollenHost&>(h).land();
		c.sync(l);
		c.locksBack();
	}
	/// (v6) SOURCE 1/x Sound on an engine with no factory sounds: a sound of its own
	/// drawn for GEN's style (the engines of the house, CHOIR of SOURCE). False: none.
	uint32_t drawHandSeed = 0x50D;  // not saved
	bool soundDrawByHand(int l) {
		int e = c.editedEngine(l);
		Host& h = c.hostOf(l, e);
		int st = c.lines.style % GS_COUNT;
		drawHandSeed = drawHandSeed * 1664525u + 1013904223u;
		c.locksAside();
		bool ok = false;
		if (h.drawsOwn()) {
			h.genLaw(lawNow());
			h.genStyle(st);
			if (e == E_WINDS)  // (lot1512 son, 8) law 3: the jazz horns
				static_cast<WindsHost&>(h).jazzHorns = lawNow() >= kDrawLaw3 && st == GS_JAZZ;
			if (e == E_SPEAK)  // (lot 2512, circuits) law 7: the chips
				static_cast<SpeakHost&>(h).e.drawChips = lawNow() >= kDrawLaw7;
			if (e == E_SCANNED)  // (mot5 son) law 11
				static_cast<OwnHost<scannedpoly::Engine>&>(h).e.nearNote = lawNow() >= kDrawLaw11;
			ok = h.drawOwn(drawHandSeed, kStyleCategory[st]);
			h.envToRest();  // (lot 19)
		}
		else if (variant == VAR_SOURCE && e == E_CHOIR) {
			static_cast<ChoirHost&>(h).gen(drawHandSeed, kSourceChoirStyle[st]);
			ok = true;
		}
		c.sync(l);
		c.locksBack();
		return ok;
	}
	/// (lot 2412 accord) What takes an oscillator off the note, or swings it round it: the twelve notes of the
	/// PS-3100's temperament, the depth of an LFO or a contour on the pitch, a cross-modulation. DRAW leaves them
	/// as the factory sound has them (the Virus' ">Osc 1" moved by 15 % put 114 sounds in 200 off by up to 3.6 semitones).
	static bool nativeTunes(int e, const char* name) {
		static const char* const kHeld[] = {">Osc 1", ">Osc 2", "Env>Ptch", "Osc LFO1", "Osc Env", "LFO2Ptch", "VCO LFO", "VCO Env", "VCO Mod", "Mod VCO", "CrossMod", "X-Mod", "Freq Mod", "DCO LFO", "MG Level", "MG Wheel", "FM MG1", "FM GEG"};
		for (const char* w : kHeld)
			if (!std::strcmp(name, w))
				return true;
		if (e == E_RARE && !std::strcmp(name, "Siren"))
			return true;
		if (e == E_DIGITAL && !std::strcmp(name, "Lock"))  // GENDY's period, kept to the note
			return true;
		return e == E_PS3100 && name[0] >= 'A' && name[0] <= 'G' && (!name[1] || (name[1] == '#' && !name[2]));
	}
	/// A native DRAW may move: not a tuning, an octave, a range of feet, a
	/// volume or a key range (the chords stay in key and the level is LevelMatch's).
	static bool nativeDrawable(const char* name) {
		char u[16] = {};
		for (int i = 0; i < 15 && name[i]; i++)
			u[i] = static_cast<char>(name[i] >= 'a' && name[i] <= 'z' ? name[i] - 32 : name[i]);
		static const char* const kNot[] = {"TUN", "OCT", "PITCH", "SEMI", "COARSE", "FINE", "TRANSP", "RANGE", "FEET", "FOOT", "VOL", "MASTER", "KEY", "BEND", "DETUN", "RATIO", "FREQ", "CRS", "VOICE", "POLY", "UNI"};
		for (const char* w : kNot)
			if (std::strstr(u, w))
				return false;
		return true;
	}
	// --- (ultime) the moment of the rule: on Core's next bar while the sequence
	// plays (the clock running: runningNow, set by the module each sample), at
	// once otherwise; New blinks while one waits; the last asked wins.
	bool genWaits() const { return runningNow && c.seq.playing && !c.resting; }
	// (r1, D6) `whole`: the rack's (Session, a scene held + New): every line of
	// CANOPEE and, with Target SOUND / ALL, both sounds; the hand's: the line
	// and the sound edited. Kept in pendArg's bit kPendWhole while it waits.
	static constexpr int kPendWhole = 0x100;
	// (corr melodie, M20) The rack's seed: the dice of the lines AND of the sound
	// drawn (soundSeed was the module's own, drawn at its creation: two CANOPEE
	// given the same seed drew two sounds). 0: the machine's own dice.
	void rackSeed(uint32_t seed, bool givenBack = false) {
		if (!seed)
			return;
		drawLawOnce = givenBack ? kDrawLaw1 : 0;  // (corr2 melodie, M2) a seed of before: its engine of before
		genAsked = true;  // (lot 26) the line of that seed, whatever came before
		genSeed = seed;
		soundSeed = ((seed * 2654435761u) ^ 0x2545F491u) | 1u;
	}
	// (corr melodie, M20) A GEN that waits for the bar keeps the dice of the
	// moment it was asked (a GEN of the hand in between does not move them). The
	// mood is the one of the bar it lands on: the lines follow Core's key
	// (c.followKey), a mood changed meanwhile is the mood it is written in.
	uint32_t pendGenSeed = 0, pendSoundSeed = 0;
	bool pendSeeds = false;
	void requestGen(int style, bool whole = false) {
		if (!genWaits()) {
			genNew(style, whole);
			return;
		}
		pendKind = PEND_GEN;
		pendArg = (style & 0xFF) | (whole ? kPendWhole : 0);
		pendGenSeed = genSeed;
		pendSoundSeed = soundSeed;
		pendSeeds = true;
		guide.say("GEN %s on the bar", kGenStyleNames[(style >= 0 ? style : c.lines.style) % GS_COUNT]);
	}
	void requestMutate(int kind, bool whole = false) {
		if (!genWaits()) {
			mutatePress(kind, whole);
			return;
		}
		pendKind = PEND_MUTATE;
		pendArg = kind | (whole ? kPendWhole : 0);
		guide.say("MUT %.14s %d%% on the bar", kGenStyleNames[c.lines.style % GS_COUNT], static_cast<int>(std::lround(c.lines.mutate * 100.f)));
	}
	void requestAnchor(bool whole = false) {
		if (!genWaits()) {
			anchorPress(whole);
			return;
		}
		pendKind = PEND_ANCHOR;
		pendArg = whole ? kPendWhole : 0;
		say("BACK TO THE ANCHOR ... on the bar");
	}
	void firePending() {
		int k = pendKind, a = pendArg & 0xFF;
		bool whole = (pendArg & kPendWhole) != 0;
		const bool automatic = (pendArg & kPendAuto) != 0;  // (2026-12-10) a jack's, auto-MUTATE's
		if (k == PEND_GEN && a == 0xFF)
			a = -1;  // GEN in the style set
		if (k == PEND_GEN && !automatic && pendSeeds) {  // (corr melodie, M20)
			genSeed = pendGenSeed;
			soundSeed = pendSoundSeed;
		}
		pendSeeds = false;
		pendKind = PEND_NONE;
		if (k == PEND_GEN && automatic)
			autoDo([&] { genNew(a, whole); });
		else if (k == PEND_GEN)
			genNew(a, whole);
		else if (k == PEND_MUTATE && automatic)
			autoDo([&] { mutatePress(a, whole, autoMode == AM_DRIFT); });
		else if (k == PEND_MUTATE)
			mutatePress(a, whole);
		else if (k == PEND_ANCHOR)
			anchorPress(whole);
	}
	// --- (2026-12-10) GEN IN, MUTATE IN, auto-MUTATE -------------------------------------
	// The jacks (a rising edge over 1 V, Canopee.cpp): GEN IN = Shift + New let go
	// (GEN of the line edited, Target, Keep...), MUTATE IN = New (in the Mode:
	// ANCHOR as New, DRIFT from the line before). Trig BAR: on Core's next bar
	// while the sequence plays (as the hand's), NOW: at once. auto-MUTATE: every
	// Every whole rounds of the sequence, at Chance, on Core's bar. The automatic
	// ones that follow each other share one entry of Undo (autoDo): a trigger at
	// every step does not wash the sixteen entries away; a gesture of the hand
	// between them starts a new one.
	static constexpr int kPendAuto = 0x200;
	template <typename F>
	void autoDo(F f) {
		c.keepMuted = c.undo.count > 0 && c.undo.serial == autoUndoSerial;
		f();
		c.keepMuted = false;
		autoUndoSerial = c.undo.serial;
	}
	void autoMutateNow() {
		autoDo([&] { mutatePress(MUT_ALL, false, autoMode == AM_DRIFT); });
	}
	void trigGen() {
		if (trigMode == TRIG_NOW || !genWaits()) {
			autoDo([&] { genNew(-1); });
			return;
		}
		if (pendKind == PEND_GEN && (pendArg & kPendAuto))
			return;  // one waits already
		pendKind = PEND_GEN;
		pendArg = 0xFF | kPendAuto;
		guide.say("GEN IN: on the bar");
	}
	void trigMutate() {
		if (trigMode == TRIG_NOW || !genWaits()) {
			autoMutateNow();
			return;
		}
		if (pendKind == PEND_MUTATE && (pendArg & kPendAuto))
			return;
		pendKind = PEND_MUTATE;
		pendArg = MUT_ALL | kPendAuto;
		guide.say("MUTATE IN: on the bar");
	}
	static void roundThunk(void* p, int64_t tick, int64_t span) { static_cast<Surface*>(p)->roundEdge(tick, span); }
	/// A round of the sequence starts (Canopee::machineTick, before its first
	/// step plays). Whole rounds only: the first after Play, a length changed or
	/// the transport moved does not count. Due: a MUTATE at Chance, now when
	/// Core is on a bar line, else on its next bar (a hand's request waiting wins).
	void roundEdge(int64_t tick, int64_t span) {
		const bool whole = autoLastEdge >= 0 && tick - autoLastEdge == span;
		autoLastEdge = tick;
		if (autoEvery <= 0 || autoEvery >= kAutoEveryCount) {
			autoRounds = 0;
			return;
		}
		if (!whole || ++autoRounds < kAutoEvery[autoEvery])
			return;
		autoRounds = 0;
		autoSeed ^= autoSeed << 13;
		autoSeed ^= autoSeed >> 17;
		autoSeed ^= autoSeed << 5;
		if (!(static_cast<float>(autoSeed % 10000u) / 10000.f < autoChance))
			return;
		if (coreTickNow >= 0 && core::meter::isBarLine(coreTickNow))
			autoMutateNow();
		else if (pendKind == PEND_NONE) {
			pendKind = PEND_MUTATE;
			pendArg = MUT_ALL | kPendAuto;
		}
	}
	/// PAS 6/6 CHAIN encoders 5-8 (`k` 0-3): Trig, Every, Chance, Mode.
	void autoTurn(int k, int delta) {
		switch (k) {
			case 0:
				nudgeI(trigMode, 0, TRIG_COUNT - 1, delta);
				guide.say(trigMode == TRIG_NOW ? "GEN/MUTATE IN: NOW, at once" : "GEN/MUTATE IN: on the BAR");
				break;
			case 1:
				nudgeI(autoEvery, 0, kAutoEveryCount - 1, delta);
				autoRounds = 0;
				if (autoEvery > 0)
					guide.say("AUTO MUTATE each %d round%s", kAutoEvery[autoEvery], autoEvery > 1 ? "s" : "");
				else
					guide.say("AUTO MUTATE: OFF");
				break;
			case 2: {
				int p = static_cast<int>(std::lround(autoChance * 100.f));
				nudgeI(p, 0, 100, delta);
				autoChance = static_cast<float>(p) / 100.f;
				guide.say("AUTO MUTATE chance %d%%", p);
				break;
			}
			case 3:
				nudgeI(autoMode, 0, AM_COUNT - 1, delta);
				guide.say(autoMode == AM_DRIFT ? "DRIFT: from the last  Del+New=home" : "ANCHOR: from the anchor, as New");
				break;
			default: break;
		}
	}
	/// (2026-12-10) PAS 6/6 CHAIN encoders 3-4 (`k` 0-1): Leash, Home every. One
	/// entry of Undo a gesture (the machine's settings: Canopee::leash, homeEvery).
	void leashTurn(int k, int delta) {
		c.keepGesture(1100 + k, k ? "Home every" : "Leash");
		if (k == 0) {
			nudgeI(c.leash, 0, core::kLeashSteps - 1, delta);
			if (c.leash > 0)
				guide.say("LEASH %d%%: DRIFT stays near home", core::kLeashPercent[c.leash]);
			else
				guide.say("LEASH OFF: DRIFT goes anywhere");
		}
		else {
			nudgeI(c.homeEvery, 0, core::kHomeEverySteps - 1, delta);
			if (c.homeEvery > 0)
				guide.say("HOME every %d DRIFTs, exactly", core::kHomeEvery[c.homeEvery]);
			else
				guide.say("HOME every: OFF");
		}
	}
	/// (2026-12-10) The leash's two on columns `at`, `at` + 1 (PAS CHAIN's 3-4).
	void leashColumns(core::Canvas& cv, int at) const {
		cv.setColumn(1, at, kChainLabels[2]);
		cv.setColumn(2, at, core::kLeashNames[core::leashIndex(c.leash)]);
		cv.setColumn(1, at + 1, kChainLabels[3]);
		cv.setColumn(2, at + 1, core::kHomeEveryNames[core::homeEveryIndex(c.homeEvery)]);
	}
	/// AUTO's four on columns `at`..`at` + 3 (PAS CHAIN's 5-8).
	void autoColumns(core::Canvas& cv, int at) const {
		char value[16];
		for (int e = 0; e < 4; e++) {
			switch (e) {
				case 0: std::snprintf(value, sizeof(value), "%s", kTrigNames[trigMode == TRIG_NOW ? 1 : 0]); break;
				case 1: std::snprintf(value, sizeof(value), "%s", kAutoEveryNames[autoEvery < 0 || autoEvery >= kAutoEveryCount ? 0 : autoEvery]); break;
				case 2: std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(autoChance * 100.f))); break;
				default: std::snprintf(value, sizeof(value), "%s", kAutoModeNames[autoMode == AM_DRIFT ? 1 : 0]); break;
			}
			cv.setColumn(1, at + e, kChainLabels[4 + e]);
			cv.setColumn(2, at + e, value);
		}
	}
	/// The patch's keys of AUTO through `put(key, value)` (Canopee.cpp: jansson; the
	/// tests: canopee::json), read back through `num(key, default)`: absent = OFF.
	template <typename Put>
	void autoToJson(Put put) const {
		put("trigMode", static_cast<double>(trigMode));
		put("autoEvery", static_cast<double>(autoEvery));
		put("autoChance", static_cast<double>(autoChance));
		put("autoMode", static_cast<double>(autoMode));
		put("driftLeash", static_cast<double>(core::kLeashPercent[core::leashIndex(c.leash)]));  // (2026-12-10) 40 = 40 %
		put("homeEvery", static_cast<double>(core::homeEveryOf(c.homeEvery)));                // 8 = 8 DRIFTs
	}
	template <typename Num>
	void autoFromJson(Num num) {
		auto in = [](double v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : static_cast<int>(std::lround(v))); };
		trigMode = in(num("trigMode", 0.0), 0, TRIG_COUNT - 1);
		autoEvery = in(num("autoEvery", 0.0), 0, kAutoEveryCount - 1);
		double ch = num("autoChance", 1.0);
		autoChance = static_cast<float>(ch < 0.0 ? 0.0 : (ch > 1.0 ? 1.0 : ch));
		autoMode = in(num("autoMode", 0.0), 0, AM_COUNT - 1);
		c.leash = core::leashFromPercent(num("driftLeash", 0.0));  // (2026-12-10) absent = OFF
		c.homeEvery = core::homeEveryFromCount(num("homeEvery", 0.0));
		homeCount.reset();
		autoRounds = 0;
		autoLastEdge = -1;
		autoUndoSerial = ~0u;
	}
	/// Core's tick (Canopee.cpp, before CANOPEE plays it): a bar line lands what waits.
	void barTick(int64_t tick) {
		coreTickNow = tick;  // (2026-12-10) where a round's auto-MUTATE may land
		if (pendKind != PEND_NONE && core::meter::isBarLine(tick))
			firePending();
		if (mutesWait() && core::meter::isBarLine(tick))
			landMutes();  // (r2, J5)
	}
	/// MUTATE line `l` (0 = the sequence, 1 = LOWER's line): a variation of its
	/// anchor (anchorSync: the line becomes the anchor when it is not what
	/// MUTATE last wrote) at `amount`, of kind `kind` (MutKind). No Undo here.
	/// (2026-12-10) Line `l` is a melody MUTATE moves along the scale: SON 2's in
	/// +MELO; SON 1's when it holds single notes (its anchor's, as MUTATE sees it).
	bool lineMelodic(int l) const {
		if (l == 2)  // (lot1512 liste) SON 1's MELODY line (CH+MEL)
			return true;
		if (l)
			return c.lines.kind == LN_MELO;
		const LineAnchor& a = c.anchor[0];
		return a.set && lineHash(c.seq.step, c.seq.length) == a.out ? lineIsMelodic(a.step, a.length) : lineIsMelodic(c.seq.step, c.seq.length);
	}
	/// (2026-12-10) `drift` (auto-MUTATE, MUTATE IN in DRIFT): the variation of the
	/// line as it is, not of the anchor; the anchor stays where it was (the home
	/// Delete + New brings back; a GEN or a hand's edit makes a new one, anchorSync).
	/// (2026-12-10) The LEASH (core/DriftLeash.hpp): a DRIFT further from home
	/// than c.leash is not kept; variations of home are drawn instead (the dose
	/// halved after two tries), the first within the leash kept, home itself
	/// when none is. Returns the distance of the DRIFT pulled back, -1 = none.
	/// (lot1512 liste) `l` 2 = SON 1's MELODY line (CH+MEL), its own anchor (c.melAnchor).
	float mutateLine(int l, uint32_t seed, int kind, float amount, bool drift = false) {
		Seq& q = l == 2 ? c.seqMel : l ? c.seqLo : c.seq;
		LineAnchor& a = l == 2 ? c.melAnchor : c.anchor[l ? 1 : 0];
		if (!a.set || lineHash(q.step, q.length) != a.out)
			homeCount.reset();  // (2026-12-10) a new home (GEN, the hand): Home every counts again
		anchorSync(a, q.step, q.length);
		const Seq::Step* from = drift ? q.step : a.step;
		int len = drift ? q.length : a.length;
		const bool melodic = lineMelodic(l);
		auto draw = [&](const Seq::Step* in0, int n0, uint32_t sd, float am) {
			// (lot2012 mesure3) a line of the meter varied in 4/4 bars, projected back (Lines.hpp)
			mutateInMeter(c.lines.style, in0, n0, mutOut, [&](const Seq::Step* in, int n) {
				if (melodic)  // (2026-12-10) a melody: its notes along the scale
					mutateMelody(*moodScale, moodRoot, c.lines.style, sd, am, kind, in, n, mutOut);
				else if (l)
					mutateLower(*moodScale, moodRoot, c.lines.style, sd, am, kind, in, n, mutOut);
				else
					mutateChords(*moodScale, moodRoot, c.lines.style, sd, am, kind, in, n, mutOut, chordVoices(c.sound, c.lines.duo()));  // (lot2012 styles2) the engine's voices
			});
		};
		draw(from, len, seed, amount);
		float pulled = -1.f;
		const float leash = core::leashOf(c.leash);
		if (drift && leash > 0.f) {
			const float d = lineDistance(a.step, a.length, mutOut, len);
			if (d > leash + 1e-4f) {
				pulled = d;
				len = a.length;
				bool within = false;
				for (int t = 0; t < core::kLeashTries && !within; t++) {
					draw(a.step, len, core::leashSeed(seed, t), amount * core::leashDose(t));
					within = lineDistance(a.step, a.length, mutOut, len) <= leash + 1e-4f;
				}
				if (!within)
					for (int i = 0; i < Seq::kSteps; i++)
						mutOut[i] = a.step[i];
			}
		}
		for (int i = 0; i < Seq::kSteps; i++)
			q.step[i] = mutOut[i];
		q.length = len;
		a.out = lineHash(q.step, q.length);
		return pulled;
	}
	/// (2026-12-10) How far the line edited is from its home, 0..100 % (the
	/// leash's distance); 0 when it is its own home (no MUTATE since GEN or the
	/// hand: the next MUTATE takes it as its anchor).
	int homeDistance() const {
		const int l = c.editsLower() ? 1 : 0;
		const Seq& q = c.editsMel() ? c.seqMel : l ? c.seqLo : c.seq;
		const LineAnchor& a = c.editsMel() ? c.melAnchor : c.anchor[l];
		if (!a.set || lineHash(q.step, q.length) != a.out)
			return 0;
		return core::leashPercent(lineDistance(a.step, a.length, q.step, q.length));
	}
	/// New (`kind` MUT_ALL) or Shift + New + a pad of row 2 (one kind): the
	/// line edited, a fresh variation of its anchor at Mutate (PAS 1/2), the
	/// next seed. One entry of Undo.
	/// (r1, D5) PAS 2/6 GEN's Target: NOTES the line (as before), SOUND the
	/// sound edited (its common controls around their anchor), ALL both, one
	/// entry of Undo. (r1, D6) `whole` (the rack): every line, both sounds.
	void mutatePress(int kind, bool whole = false, bool drift = false) {
		bool notes = genTarget != GT_SOUND && genKeep != GK_CHORDS, sound = genTarget != GT_NOTES && genKeep != GK_SOUND;  // (r1) KEEP
		// (corr3) Line 2 = the MELODY of CH+MEL (lot1512 liste), varied, sent home and leashed as the other two.
		constexpr int kLines = 3;
		Seq* const seqs[kLines] = {&c.seq, &c.seqLo, &c.seqMel};
		LineAnchor* const homes[kLines] = {&c.anchor[0], &c.anchor[1], &c.melAnchor};
		int l = c.editsMel() ? 2 : c.editsLower() ? 1 : 0;
		bool lines[kLines] = {false, false, false};
		if (notes) {
			if (whole) {
				lines[0] = c.seq.any() || c.anchor[0].set;
				lines[1] = c.lines.duo() && (c.seqLo.any() || c.anchor[1].set);
				lines[2] = c.melTwo() && (c.seqMel.any() || c.melAnchor.set);
			}
			else
				lines[l] = seqs[l]->any() || homes[l]->set;
		}
		bool sounds[kLayers] = {false, false};
		if (sound)
			for (int q = 0; q < kLayers; q++)
				sounds[q] = (whole ? c.sound.layer[q].on : q == c.focus) && soundMutable(q);
		if (!lines[0] && !lines[1] && !lines[2] && !sounds[0] && !sounds[1]) {
			if (whole)
				return;  // the rack: nothing here to vary
			say(notes ? "MUTATE: empty line (Shift+New=GEN)" : "MUTATE: no sound (Browse = one)");
			return;
		}
		// (2026-12-10) Home every: after that many DRIFTs, home exactly (as
		// Delete + New), then the drift starts again. A new home (GEN, the
		// hand) since the last one starts the count again.
		const int every = core::homeEveryOf(c.homeEvery);
		if (drift && every > 0) {
			for (int q = 0; q < kLines; q++)
				if (lines[q] && (!homes[q]->set || lineHash(seqs[q]->step, seqs[q]->length) != homes[q]->out))
					homeCount.reset();
			if (homeCount.due(every)) {
				c.keep("DRIFT: home again");
				for (int q = 0; q < kLines; q++) {
					if (lines[q] && homes[q]->set) {
						Seq& s = *seqs[q];
						LineAnchor& a = *homes[q];
						for (int i = 0; i < Seq::kSteps; i++)
							s.step[i] = a.step[i];
						s.length = a.length;
						a.out = lineHash(s.step, s.length);
					}
					if (q < kLayers && sounds[q])
						soundBack(q);
				}
				homeCount.reset();
				char b[40];
				core::homeEverySay(b, sizeof(b), every);
				say(b);
				return;
			}
		}
		c.keep(kind == MUT_ALL ? "MUTATE" : "MUTATE (one kind)");
		float pulled = -1.f;
		for (int q = 0; q < kLines; q++)
			if (lines[q]) {
				float p = mutateLine(q, q && whole ? mutSeed ^ (q == 2 ? 0x3E1D9B5Fu : 0x9E3779B9u) : mutSeed, kind, c.lines.mutate, drift);
				pulled = p > pulled ? p : pulled;
			}
		for (int q = 0; q < kLayers; q++)
			if (sounds[q])
				soundMutate(q, c.lines.mutate, drift);
		mutSeed = mutSeed * 1664525u + 1013904223u;
		if (drift)
			homeCount.step();
		if (pulled >= 0.f) {  // (2026-12-10) the leash pulled the line back
			char b[40];
			core::leashSay(b, sizeof(b), pulled);
			say(b);
			return;
		}
		int pct = static_cast<int>(std::lround(c.lines.mutate * 100.f));
		// (ultime) The display of every machine: MUTATE <style> <n>%  Del+New=back.
		// (fix4) Within the 34 characters of the message: the sound mutated alone
		// says which (no style: it is not the style's), S2's line before the style.
		const char* what = kind == MUT_ALL ? kGenStyleNames[c.lines.style % GS_COUNT] : kMutKindNames[kind % MUT_COUNT];
		if (kind == MUT_CHORDS && notes && lineMelodic(whole ? 0 : l))
			what = "NOTES";  // (2026-12-10) a melody: the pad CHORDS moves its notes
		const char* verb = drift ? "DRIFT" : "MUTATE";  // (2026-12-10) DRIFT: from the line before
		if (!whole && !notes)
			guide.say("%s %s snd %d%% Del+New", verb, c.focus ? "S2" : "S1", pct);
		else if (!whole && l)
			guide.say("%s %s %.9s %d%% Del+New", verb, l == 2 ? "MEL" : "S2", what, pct);
		else
			guide.say("%s %.12s %d%% Del+New", verb, what, pct);
	}
	// --- (r1, D5) MUTATE of SOUND: the eight common controls (Cutoff ... LFO
	// Rate) of a sound around their anchor: what they were before the first
	// MUTATE of SOUND, or the sound as it is when it was changed since (by
	// hand, Browse, GEN: the mark of what MUTATE wrote no longer matches).
	// Not saved (as the anchors of the lines' MUTATE are not).
	struct SoundAnchor {
		bool set = false;
		int engine = -1;
		float v[C_COUNT] = {};
		float live[2 * kLiveScopeMax] = {};  // (lot 7) the params behind the slots that follow the sound (CZ-101, DX7)
		uint32_t out = 0;  // the mark of what MUTATE last wrote
		float filt[5] = {};  // (corrfiltres, M1) the layer's own filter
		core::shape::Set shape;  // (29/12) its envelope, the drive
		float was = 0.f;         // (29/12) sustainWas
	} sndAnchor[kLayers];
	/// (29/12) What the common Sustain of the ORGAN (its low drawbars) and of BOWED (the speed of the bow) moved
	/// before it was a level of the sound (sustainMoved), 0..1: GEN and MUTATE go on varying it.
	float sustainWas(int l) const {
		const int e = c.editedEngine(l), p = sustainBefore(e);
		const Host& h = c.hostOf(l, e);
		return h.hi[p] > h.lo[p] ? (editShown(l, p) - h.lo[p]) / (h.hi[p] - h.lo[p]) : 0.f;
	}
	void sustainWasSet(int l, float v) {
		Host& h = c.hostOf(l, c.editedEngine(l));
		const int p = sustainBefore(h.engine), n = h.engine == E_ORGAN ? 2 : 1;  // 16' and 5 1/3' together
		const float d = v - sustainWas(l);
		c.locksAside();
		for (int i = p; i < p + n; i++)
			h.setNorm(i, h.norm(i) + d);
		c.sync(l);
		c.locksBack();
	}
	/// (lot 7) Every param the live slots of sound `q` may move, kept in `x` or put back: their
	/// shape does not come back from the eight positions alone.
	void liveKeep(int q, float* x) const {
		int n = 0;
		for (bool times : {false, true})
			liveScope(c.editedEngine(q), times, [&](int p) { x[n++] = editShown(q, p); });
	}
	void livePut(int q, const float* x) {
		if (!commonLive(c.editedEngine(q), C_CUTOFF))
			return;
		Host& h = c.hostOf(q, c.editedEngine(q));
		int n = 0;
		c.locksAside();
		for (bool times : {false, true})
			liveScope(h.engine, times, [&](int p) { h.set(p, h.get(p) + (x[n++] - editShown(q, p))); });
		h.heldFollow();
		c.sync(q);
		c.locksBack();
	}
	uint32_t soundMark(int q) const {
		uint32_t h = 2166136261u ^ static_cast<uint32_t>(c.editedEngine(q) + 1);
		for (bool times : {false, true})
			liveScope(c.editedEngine(q), times, [&](int p) { h = (h ^ static_cast<uint32_t>(std::lround(editShown(q, p)))) * 16777619u; });
		for (int k = 0; k < C_COUNT; k++) {
			uint32_t b = static_cast<uint32_t>(std::lround(commonShown(q, k) * 100000.f));
			h = (h ^ b) * 16777619u;
		}
		for (int k = Canopee::kFxLfModel; k <= Canopee::kFxLfEnv; k++)  // (corrfiltres, M1)
			h = (h ^ static_cast<uint32_t>(std::lround(Canopee::fxGet(c.sound.layer[q], k) * 100000.f))) * 16777619u;
		for (int i : canopee::kLayerShape)  // (29/12)
			h = (h ^ static_cast<uint32_t>(std::lround(c.sound.layer[q].shape.v[i] * 100000.f))) * 16777619u;
		if (sustainMoved(c.editedEngine(q)))
			h = (h ^ static_cast<uint32_t>(std::lround(sustainWas(q) * 100000.f))) * 16777619u;
		return h;
	}
	/// A sound with common controls to vary (no engine, or none mapped: no).
	bool soundMutable(int q) const {
		int e = c.editedEngine(q);
		if (e < 0 || e >= E_COUNT)
			return false;
		for (int k = 0; k < C_COUNT; k++)
			if (commonMapped(e, k))
				return true;
		return false;
	}
	void soundAnchorSync(int q) {
		SoundAnchor& a = sndAnchor[q];
		if (a.set && a.engine == c.editedEngine(q) && soundMark(q) == a.out)
			return;
		a.set = true;
		a.engine = c.editedEngine(q);
		for (int k = 0; k < C_COUNT; k++)
			a.v[k] = commonShown(q, k);
		liveKeep(q, a.live);
		for (int k = 0; k < 5; k++)
			a.filt[k] = Canopee::fxGet(c.sound.layer[q], Canopee::kFxLfModel + k);
		a.shape = c.sound.layer[q].shape;  // (29/12)
		a.was = sustainMoved(a.engine) ? sustainWas(q) : 0.f;
		a.out = soundMark(q);
	}
	/// The common controls of sound `q`, each within +-0.4 x `amount` of its
	/// anchor (Mutate 30 %: +-12 %, GEN of SOUND's light MUTATE). No Undo here.
	void soundMutate(int q, float amount, bool drift = false) {
		soundAnchorSync(q);
		SoundAnchor& a = sndAnchor[q];
		int e = c.editedEngine(q);
		amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
		if (!drift)
			livePut(q, a.live);  // (lot 7) then each of them from there
		for (int k = 0; k < C_COUNT; k++) {
			const bool moved = k == C_SUSTAIN && sustainMoved(e);  // (29/12) sustainWas
			if (!moved && (!commonMapped(e, k) || commonAdded(e, k)))  // (lot 19) the envelope CANOPEE adds stays as the hand has it
				continue;
			soundSeed ^= soundSeed << 13;
			soundSeed ^= soundSeed >> 17;
			soundSeed ^= soundSeed << 5;
			float j = (static_cast<float>(soundSeed % 2001u) / 1000.f - 1.f) * 0.4f * amount;
			float v = (moved ? (drift ? sustainWas(q) : a.was) : drift || commonLive(e, k) ? commonShown(q, k) : a.v[k]) + j;  // (2026-12-10) DRIFT: from where it is
			// (corrfiltres) POLLEN's Attack past 0.6 outlasts the short stabs of HARDTEK, HARDCORE,
			// MINIMAL: a MUTATE at 100 % left them silent (-59 dBFS). Never further than that, or the anchor.
			if (k == C_ATTACK && variant == VAR_POLLEN && v > 0.6f)
				v = std::max(a.v[k], 0.6f);
			v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			if (moved)
				sustainWasSet(q, v);
			else
				commonSet(q, k, v);
		}
		if (!drift) {  // (corrfiltres, M1) its own filter: from the anchor's, another now and then
			for (int k = 0; k < 5; k++)
				Canopee::fxSet(c.sound.layer[q], Canopee::kFxLfModel + k, a.filt[k]);
			core::genfilter::Dice d(soundSeed ^ 0x4C46494Du);
			if (core::genfilter::mutates(d, a.filt[0] >= 0.5f, amount))
				layerFilterTake(c.sound.layer[q], c.lines.style % GS_COUNT, d);
			c.sound.layer[q].shape = a.shape;  // (29/12) what is on moves around the anchor, what is off stays off
			core::shape::mutate(c.sound.layer[q].shape, amount, [&d] { return d.next(); });
		}
		a.out = soundMark(q);
		// (r2, son.md S1) A sound DRAW drew: its loudness matched again, from where it was.
		if (genSoundSrc == GSS_DRAW && c.sound.layer[q].trim != 1.f) {
			levelStart(q, c.sound.layer[q].trim);
			if (!drift)
				firstLevelAsk(q);  // (lot2012 premiere) heard apart if nothing sounds yet
		}
	}
	/// Sound `q` back to its anchor; false: nothing mutated since (or no anchor).
	bool soundBack(int q) {
		SoundAnchor& a = sndAnchor[q];
		if (!a.set || a.engine != c.editedEngine(q) || soundMark(q) != a.out)
			return false;
		for (int k = 0; k < C_COUNT; k++)
			if (commonMapped(a.engine, k) && !commonLive(a.engine, k) && !commonAdded(a.engine, k))
				commonSet(q, k, a.v[k]);
		if (sustainMoved(a.engine))  // (29/12)
			sustainWasSet(q, a.was);
		livePut(q, a.live);  // (lot 7)
		for (int k = 0; k < 5; k++)  // (corrfiltres, M1)
			Canopee::fxSet(c.sound.layer[q], Canopee::kFxLfModel + k, a.filt[k]);
		c.sound.layer[q].shape = a.shape;  // (29/12)
		a.out = soundMark(q);
		return true;
	}
	/// (2026-11-19, réanalyse 3) Quantize did nothing on CANOPEE (no case, its
	/// light whatever it was). As on FORET: the steps of the line edited (SON 1
	/// or SON 2's line, as Clip shows it) back on the grid, their micro-timing
	/// to 0; Shift = both lines. One entry of Undo; nothing off the grid: said.
	/// (corr3) The MELODY of CH+MEL too, when it is the line shown.
	static int offGrid(const Seq& s) {
		int n = 0;
		for (int i = 0; i < Seq::kSteps; i++)
			n += s.step[i].micro != 0 && !s.step[i].empty();
		return n;
	}
	void quantizePress(bool both) {
		Seq* q[3] = {&line(), nullptr, nullptr};
		int lines = 1;
		if (both) {
			q[0] = &c.seq;
			q[lines++] = &c.seqLo;
			if (c.melTwo())
				q[lines++] = &c.seqMel;
		}
		int n = 0;
		for (int k = 0; k < lines; k++)
			n += offGrid(*q[k]);
		if (n == 0) {
			say(both ? "QUANTIZE: both lines on the grid" : "QUANTIZE: the line is on the grid");
			return;
		}
		c.keep("quantize");
		for (int k = 0; k < lines; k++)
			for (int i = 0; i < Seq::kSteps; i++)
				q[k]->step[i].micro = 0;
		char b[48];
		std::snprintf(b, sizeof(b), "QUANTIZE%s: %d step%s on the grid", both || !c.melTwo() ? "" : lineNow() == 1 ? " MEL" : lineNow() == 2 ? " S2" : " S1", n, n > 1 ? "s" : "");
		say(b);
	}
	/// Delete + New: the line edited back to its anchor, as it was before the
	/// first MUTATE. One entry of Undo.
	/// (r1, D5) With Target SOUND / ALL the sound edited too; (D6) `whole`: every
	/// line and both sounds (the rack).
	void anchorPress(bool whole = false) {
		bool notes = genTarget != GT_SOUND && genKeep != GK_CHORDS, sound = genTarget != GT_NOTES && genKeep != GK_SOUND;  // (r1) KEEP
		constexpr int kLines = 3;  // (corr3) 2 = the MELODY of CH+MEL, as the other two
		Seq* const seqs[kLines] = {&c.seq, &c.seqLo, &c.seqMel};
		LineAnchor* const homes[kLines] = {&c.anchor[0], &c.anchor[1], &c.melAnchor};
		int l = c.editsMel() ? 2 : c.editsLower() ? 1 : 0;
		auto lineVaried = [&](int q) { return homes[q]->set && lineHash(seqs[q]->step, seqs[q]->length) == homes[q]->out; };
		auto soundVaried = [&](int q) {
			const SoundAnchor& a = sndAnchor[q];
			return a.set && a.engine == c.editedEngine(q) && soundMark(q) == a.out;
		};
		bool lines[kLines] = {false, false, false}, sounds[kLayers] = {false, false};
		for (int q = 0; q < kLines; q++)
			lines[q] = notes && (whole ? q < 2 || c.melTwo() : q == l) && lineVaried(q);
		for (int q = 0; q < kLayers; q++)
			sounds[q] = sound && (whole || q == c.focus) && soundVaried(q);
		if (!lines[0] && !lines[1] && !lines[2] && !sounds[0] && !sounds[1]) {
			if (!whole)
				say("MUTATE: already the anchor");
			return;
		}
		c.keep("back to the anchor");
		homeCount.reset();  // (2026-12-10) home: Home every counts again
		for (int q = 0; q < kLines; q++) {
			if (lines[q]) {
				Seq& s = *seqs[q];
				LineAnchor& a = *homes[q];
				for (int i = 0; i < Seq::kSteps; i++)
					s.step[i] = a.step[i];
				s.length = a.length;
				a.out = lineHash(s.step, s.length);
			}
			if (q < kLayers && sounds[q])
				soundBack(q);
		}
		say(!whole && lines[2] ? "S1 melody: back to the anchor" : "MUTATE: back to the anchor");
	}
	/// GEN of the rack (wave 2: the Session page, a GEN of every machine):
	/// `style` < 0 = CANOPEE's own, `amount` 0..1 (plain .. coloured), one entry
	/// of Undo named `label`; both lines. Safe on the audio thread.
	void rackGen(uint32_t seed, int style, float amount, const char* label) {
		genAsked = true;  // (lot 26)
		genLines(seed, style, amount, label, false);
		genAsked = false;
		holdLines(false);  // (2026-12-26)
		levelKept(false);
	}
	/// MUTATE of the rack: every line of CANOPEE (the sequence, LOWER's line
	/// when it has one), a variation of each anchor at `amount` (< 0: the
	/// Mutate of PAS 1/2); `style` >= 0 sets the style MUTATE draws from. One
	/// entry of Undo named `label`. Safe on the audio thread.
	void rackMutate(uint32_t seed, int style, float amount, const char* label) {
		c.keep(label && label[0] ? label : "MUTATE");
		if (style >= 0)
			c.lines.style = static_cast<uint8_t>(style % GS_COUNT);
		float a = amount < 0.f ? c.lines.mutate : (amount > 1.f ? 1.f : amount);
		if (c.seq.any() || c.anchor[0].set)
			mutateLine(0, seed, MUT_ALL, a);
		if (c.lines.duo() && (c.seqLo.any() || c.anchor[1].set))
			mutateLine(1, seed ^ 0x9E3779B9u, MUT_ALL, a);
	}
	/// Back to the anchors, every line (the rack).
	void rackAnchor(const char* label) {
		c.keep(label && label[0] ? label : "back to the anchor");
		homeCount.reset();  // (2026-12-10) home: Home every counts again
		for (int l = 0; l < kLayers; l++) {
			Seq& q = l ? c.seqLo : c.seq;
			LineAnchor& a = c.anchor[l];
			if (!a.set || lineHash(q.step, q.length) != a.out)
				continue;
			for (int i = 0; i < Seq::kSteps; i++)
				q.step[i] = a.step[i];
			q.length = a.length;
			a.out = lineHash(q.step, q.length);
		}
	}
	/// Record (Clip, or REC on the panel): clock stopped = STEP RECORD, running =
	/// the notes into the step that plays. (lot 2012, record) In Note and Track
	/// too: what the pads play goes into the line edited, the clock running.
	void recordToggle(bool running) {
		c.seq.record = !c.seq.record;
		recKept = false;
		if (c.seq.record) {
			c.keep(running ? "sequence recorded" : "step record");  // (v10) UNDO n/10 : + it under 34
			recKept = true;
			// (2026-11-22) an empty line recorded live: a take (core/RecTake.hpp)
			c.seq.recordArm();
			c.seqLo.recordArm();
			c.seqMel.recordArm();  // (lot 2012, record) the MELODY line's take too
		}
		else {
			// (lot 2012, record) The notes still held end here; in CH+MEL, what the
			// take put as chords (two notes or more on a step) of the MELODY goes
			// to the CHORDS line. What a full step could not take is said.
			const bool mel = &c.editLine() == &c.seqMel && c.melTwo();
			const int64_t now = c.seq.lastTick;
			c.seq.recordFlush(now);
			c.seqLo.recordFlush(now);
			c.seqMel.recordFlush(now);
			const int moved = mel ? chordsToChords() : 0;
			const int dropped = c.seq.recDropped + c.seqLo.recDropped + c.seqMel.recDropped;
			const int written = c.seq.recWritten + c.seqLo.recWritten + c.seqMel.recWritten;
			c.seq.recReset();
			c.seqLo.recReset();
			c.seqMel.recReset();
			// (2026-11-22) A take ends: the line gets the bars played (1, 2, 4...).
			bool a = c.seq.takeEnd(takeFree), b = c.seqLo.takeEnd(takeFree);  // (lot 1212) FREE: to the step
			bool m = c.seqMel.takeEnd(takeFree);
			char extra[24] = "";
			if (dropped > 0)
				std::snprintf(extra, sizeof(extra), ", %d lost", dropped);
			else if (moved > 0)
				std::snprintf(extra, sizeof(extra), ", %d to CHORDS", moved);
			if (a || b || m) {
				const Seq& q = a ? c.seq : b ? c.seqLo : c.seqMel;
				int spb = core::takeStepsPerBar(q.stepTicks());
				int bars = spb > 0 ? (q.len() + spb - 1) / spb : 0;
				if (takeFree && spb > 0 && q.len() % spb != 0)
					guide.say("RECORD: %d steps (free)%s", q.len(), extra);
				else
					guide.say("RECORD: %d steps, %d bar%s%s", q.len(), bars, bars == 1 ? "" : "s", extra);
				return;
			}
			if (written > 0) {
				guide.say("RECORD: %d notes in steps%s", written, extra);
				return;
			}
		}
		if (!(c.seq.record && !running))
			say(c.seq.record ? "RECORD: the notes into the steps" : "RECORD: off");
	}
	/// (lot 2012, record) CH+MEL, the MELODY recorded: a step of the take with two
	/// notes or more is a chord, it goes to the CHORDS line (the sequence) on the
	/// same step, the MELODY's step emptied (its locks stay). Returns how many.
	int chordsToChords() {
		Seq& mq = c.seqMel;
		Seq& cq = c.seq;
		int moved = 0;
		for (int i = 0; i < mq.len(); i++) {
			if (!mq.recTouched[i] || mq.step[i].count < 2)
				continue;
			const int j = i % cq.len();
			const Seq::Step from = mq.step[i];
			Seq::Step& to = cq.step[j];
			const auto kept = to.locks;
			const auto mine = from.locks;
			to = from;
			to.locks = kept;
			to.tie = 0;
			mq.step[i] = Seq::Step();
			mq.step[i].locks = mine;
			moved++;
		}
		return moved;
	}
	/// In (SON 1) / Out (SON 2), 2026-11-04, the gesture of RACINE: the sound
	/// the pages turn; with Shift the other one is copied onto it first (Undo
	/// takes it back).
	void editSon(int son, bool copy) {
		son = son == 1 ? 1 : 0;
		if (pendingEngine >= 0)
			applyEngine();  // (corr3) the engine turned is for the sound edited until now
		if (copy) {
			copySonPress(1 - son, son);
			return;
		}
		c.editSon(son);
		engineChanged();
		if (son == 1 && c.combine() == CB_ONE)  // (2026-11-05) prepared, not heard
			guide.say("S2 %s off: COMBINE/Sh+Out", instrument().tag);
		else if (son == 1 && c.combine() == CB_MORPH)  // (2026-11-05) what MORPH shares
			guide.say("S2 %s: MORPH, S1 FX/OCT/LVL", instrument().tag);
		else
			guide.say("EDIT %.6s: %.14s%.6s", kSonNames[son], instrument().label, c.mute[c.focus] ? " (muted)" : "");
	}
	void copySonPress(int from, int to, bool select = true) {
		bool doubled = to == 1 && c.combine() == CB_ONE;
		c.copySon(from, to);
		if (select)  // the Push's Shift + In / Out edit the sound copied onto; the panel's buttons not
			c.editSon(to);
		engineChanged();
		if (doubled)  // (2026-11-05) Shift + Out in 1 SON: the sound doubled, ENSEMBLE
			guide.say("DOUBLE: S1 onto S2, ENSEMBLE");
		else
			guide.say("%.12s > %.12s (Undo)", kSonNames[from], kSonNames[to]);
	}
	/// The sound of a layer edited (Clip's PAGE < > with a line per layer, the
	/// tests): UPPER = SON 1, LOWER = SON 2.
	void setFocus(int l) { editSon(l == kLower ? 1 : 0, false); }
	/// (lot1512 liste) The arrows of Clip walk the lines: S1's sequence (the CHORDS), S1's
	/// MELODY (CH+MEL), S2's line (a line per layer, not MORPH). False: one line.
	bool lineArrows() const { return (c.lines.duo() && c.combine() != CB_MORPH) || c.melTwo(); }
	int lineNow() const { return c.editsLower() ? 2 : c.editsMel() ? 1 : 0; }
	void lineStep(int dir) {
		const bool has[3] = {true, c.melTwo(), c.lines.duo() && c.combine() != CB_MORPH};
		int n = lineNow();
		for (int k = n + dir; k >= 0 && k < 3; k += dir)
			if (has[k]) {
				n = k;
				break;
			}
		heldStep = -1;
		setFocus(n == 2 ? kLower : kUpper);
		c.editMel = n == 1;
		guide.say(n == 2 ? "CLIP: S2's line (%d steps)" : n == 1 ? "CLIP: S1's melody (%d steps)" : "CLIP: S1's sequence (%d steps)", line().len());
	}
	/// COMBINE (SOURCE and MACHINE, encoder 1; the panel): how SON 1 and SON 2 play.
	void setCombine(int cb) {
		cb = cb < 0 ? 0 : (cb >= CB_COUNT ? CB_COUNT - 1 : cb);
		if (cb == c.combine())
			return;
		c.setCombine(cb, false);  // the gesture's entry of Undo is kept by the caller
		engineChanged();
		if (cb == CB_MORPH)  // (2026-11-05) what MORPH does to SON 2, said
			guide.say("MORPH: S2 uses S1's FX OCT LVL");
		else
			guide.say("COMBINE: %s", kCombineNames[cb]);
	}
	void shiftOctave(int d) {
		int o = octave + d;
		octave = o < -kMaxOctave ? -kMaxOctave : (o > kMaxOctave ? kMaxOctave : o);
		guide.say("OCTAVE: %+d", octave);
	}
	/// The strip: ENERGY, the morph A -> B of every layer.
	void setEnergy(float x) { c.morphTarget = x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
	/// The touch strip (2026-11-04): in MORPH the morph SON 1 -> SON 2;
	/// in ENSEMBLE and the SPLITs the balance (bottom = SON 1 alone, middle =
	/// both, top = SON 2 alone). It stays where the finger leaves it.
	/// (2026-11-05) In 1 SON there is nothing to mix: CANOPEE's ENERGY (the
	/// filters closed .. opened, the middle = as set); its name on the display.
	void stripMove(float x) {
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		int cb = c.combine();
		if (cb == CB_MORPH)
			setEnergy(x);
		else if (cb == CB_ONE)
			c.energyHand(2.f * x - 1.f);
		else {
			float b = 2.f * x - 1.f;
			c.sound.balance = std::fabs(b) < 0.06f ? 0.f : b;  // (2026-11-05) a dead zone: both at full in the middle
		}
	}
	/// What the strip does now, for the display ("BALANCE", "MORPH", "ENERGY").
	const char* stripName() const {
		if (variant != VAR_CANOPEE)  // (v3 POLLEN / SOURCE) the engine's own param, when one sounds
			for (int l = 0; l < kLayers; l++) {
				const Host& h = c.hostA(l);
				int p = h.stripParam();
				if (c.heard(l) && p >= 0 && p < h.count)
					for (int pg = 0; pg < h.pages().count; pg++)
						for (const core::DeviceControl& k : h.pages().pages[pg].control)
							if (k.param == p)
								return k.name;
			}
		int cb = c.combine();
		return cb == CB_MORPH ? "MORPH" : cb == CB_ONE ? "ENERGY" : "BALANCE";
	}
	/// The balance as gains: "S1 100/S2 60".
	void balanceText(char* buf, size_t size) const {
		std::snprintf(buf, size, "S1 %d/S2 %d", static_cast<int>(std::lround(balanceGain(c.sound.balance, kUpper) * 100.f)),
		              static_cast<int>(std::lround(balanceGain(c.sound.balance, kLower) * 100.f)));
	}
	/// (2026-11-05) FILL held (Shift + Accent, Note's 8th button) or let go.
	void fillUpdate() {
		bool on = fillByAccent || fillByRow;
		if (on == c.fillHand)
			return;
		c.setFill(true, on);
		if (on)
			say("FILL");
	}
	/// Shift + strip: the bender of every engine that plays, its own way.
	void toBenders(const push::PushEvent& e, const Context& ctx) {
		Context plain = ctx;
		plain.shift = false;
		for (int l = 0; l < kLayers; l++) {
			c.hostA(l).event(e, plain);
			if (Host* b = c.hostB(l))
				b->event(e, plain);
		}
	}

	void padDownEvent(int row, int col, int vel, const Context& ctx, int64_t tick) {
		// Shift + New held: the bottom row = GEN in that style, row 2 = one kind of MUTATE.
		if (newHeld && (row == 0 || (row == 2 && stylePager.styleAtRow3(col, GS_COUNT) >= 0))) {  // (lot 1212 styles) row 3: the page after
			genArmed = false;
			int st = row == 2 ? stylePager.styleAtRow3(col, GS_COUNT) : stylePager.styleAt(col, GS_COUNT);  // (v2 styles melo) the page shown
			if (st >= 0)
				requestGen(st);
			return;
		}
		if (newHeld && row == 1) {
			int k = mutKindOfPad(col, mutRowAll);
			if (k >= 0) {
				genArmed = false;
				requestMutate(k);
			}
			return;
		}
		if (cvPage() && row == core::kModPadRow) {
			modPadDown(col);  // LEARN (Delete + pad: cleared)
			return;
		}
		if (keepPage() && row == core::kModPadRow) {
			keepPad(col);  // (r2) KEEP, the charter's row 8 (encoder 4 too)
			return;
		}
		if (browseOpen && row >= kKeyRows) {
			browsePad(row, col);
			return;
		}
		if (engineView() && row >= kKeyRows) {
			hostPadEvent(row, col, true, ctx);
			return;
		}
		if (mode == M_PLAY && layout == PL_GESTES && row == push::kPadRows - 1) {
			gesturePad(col, true, ctx.shift);  // (v3 POLLEN / SOURCE) the top row: a gesture
			return;
		}
		switch (mode) {
			case M_TRACK: consolePad(row, col); break;
			case M_STEP:
				if (row >= kKeyRows)
					stepPadDown(row, col, vel, ctx);
				else
					stepKeyDown(row, col, vel, ctx, tick);
				break;
			default: playPad(row, col, vel, ctx, tick); break;
		}
	}
	void padUpEvent(int row, int col, const Context& ctx) {
		if (cvPage() && row == core::kModPadRow && !padDown[row * push::kPadCols + col] && mode != M_STEP)
			return;
		if (keepPage() && row == core::kModPadRow && !padDown[row * push::kPadCols + col])
			return;  // (r2) a KEEP pad let go
		if (7 - row >= 0 && 7 - row < 3 && hostPad[(7 - row) * push::kPadCols + col]) {
			hostPadEvent(row, col, false, ctx);
			return;
		}
		if (mode == M_STEP && row >= kKeyRows) {
			stepPadUp(row, col);
			return;
		}
		if (row == push::kPadRows - 1 && !padDown[row * push::kPadCols + col] && ((gestHeld >> col) & 1)) {
			gesturePad(col, false, false);  // (v3 POLLEN / SOURCE) a gesture let go
			return;
		}
		if (padDown[row * push::kPadCols + col]) {
			releasePad(row, col, ctx);
			if (mode == M_STEP && holdKeys > 0)
				holdKeys--;
		}
	}

	// --- "+" from Note or Track: the engine's own buttons on the pads ---------------------
	/// Row 8 = its row above the pads, row 7 = the same with Shift, row 6 = its
	/// scene buttons: down and up, as on its instrument.
	/// (corr3) Pad (`r` 0 = row 8, 1 = row 7) is a replica's own LATCH: its notes are
	/// CANOPEE's here, so CANOPEE's LATCH holds them.
	bool hostLatchPad(int r, int col) const {
		const int e = edited().engine;
		if (e < E_JUNO || e > E_NORDLEAD || col != (e == E_DX7 || e == E_SOLINA || e == E_CZ101 ? 7 : 0))
			return false;
		return r == 0 || (r == 1 && (e == E_JUNO || e == E_SOLINA));  // these two: Shift or not, the same button
	}
	void hostPadEvent(int row, int col, bool down, const Context& ctx) {
		int r = 7 - row;  // 0 = row 8
		if (r < 0 || r > 2)
			return;
		hostPad[r * push::kPadCols + col] = down;
		if (hostLatchPad(r, col)) {
			if (down) {
				keepPlay(PK_LATCH, "LATCH");
				latch = !latch;
				if (!latch)
					releaseLatched(ctx);
				say(latch ? "LATCH: on" : "LATCH: off");
			}
			return;
		}
		Context x = ctx;
		x.shift = r == 1;
		push::PushEvent e = r == 2 ? push::PushEvent::sceneButton(col, down) : push::PushEvent::lowerButton(col, down);
		if (down)
			c.keep("the engine's own button");
		edited().event(e, x);
		c.sync(c.focus);
		engineChanged();
	}
	void releaseHostPads() {
		Context x;
		for (int i = 0; i < 3 * push::kPadCols; i++)
			if (hostPad[i])
				hostPadEvent(7 - i / push::kPadCols, i % push::kPadCols, false, x);
	}

	// --- the chain of the scenes (2026-11-04, Canopee::chain) ---------------------------
	/// "CHAIN S1 x3 > S2", "CHAIN S1: no chain".
	void chainSay(int s) {
		char t[32];
		c.chain.text(s, false, t, sizeof(t));
		guide.say("CHAIN %s", t);
	}
	/// Device > PAS 5/5 CHAIN, encoder `i`: Next (-- or S1..S8), Times (1..16
	/// passes) of the scene playing; one entry of Undo a gesture.
	void chainTurn(int i, int delta) { chainTurnOf(c.scene, i, delta, 1000 + 8 * devPage + i); }
	/// (2026-11-05, the charter § live 3) A scene held: the scene held, not the one playing.
	int sceneHeldNow() const {
		for (int j = 0; j < Canopee::kScenes; j++)
			if (sceneHeld[j] >= 0.f && (!sceneActed[j] || sceneChained[j]))
				return j;
		return -1;
	}
	bool sceneChained[Canopee::kScenes] = {};  // (patterns32) by scene; held and turned: its chain set, no recall, no store
	void chainTurnOf(int s, int i, int delta, int gesture) {
		if (s < 0) {
			say("CHAIN: no scene plays");
			return;
		}
		if (i > 1)
			return;
		c.keepGesture(gesture, "chain");
		int next = c.chain.next(s), times = c.chain.times(s);
		if (i == 0) {
			int n = next + 1;  // 0 = none
			nudgeI(n, 0, Canopee::kScenes, delta);
			next = n - 1;
		}
		else
			nudgeI(times, 1, core::kChainPassesMax, delta);
		if (c.setChain(s, next, times))
			chainSay(s);
	}

	// --- scene buttons ---------------------------------------------------------------------
	/// (patterns32) Button `b` = scene b of the rack's page shown (B3 on page B).
	void sceneEvent(int b, bool down, const Context& ctx) {
		if (b < 0 || b >= push::kSceneButtons)
			return;
		if (repeatHeld) {  // the rate of the roll
			if (down) {
				c.rollRate = b;
				guide.say("ROLL %s", core::kRepeatRateNames[b]);
			}
			else  // (corr3) held before Repeat, let go under it: no longer held (nor launched)
				for (int j = 0; j < Canopee::kScenes; j++)
					if (sceneHeld[j] >= 0.f && session::rowOfScene(j) == b) {
						sceneHeld[j] = -1.f;
						sceneChained[j] = false;
					}
			return;
		}
		int i = session::buttonPattern(b);
		if (!down)
			for (int j = 0; j < Canopee::kScenes; j++)
				if (sceneHeld[j] >= 0.f && session::rowOfScene(j) == b)
					i = j;  // the scene it was pressed on (the page may have moved)
		if (down) {
			sceneActed[i] = false;
			sceneShift[i] = ctx.shift;
			// (2026-11-05, the charter § live 2) Select + scene: the scene as it was
			// stored by hand, AUTO STORE dropped (on the bar; Shift = now).
			if (guide.select && i < Canopee::kScenes && !deleteHeld && !duplicateHeld) {
				sceneActed[i] = true;
				sceneHeld[i] = 0.f;
				if (c.reloadScene(i, ctx.running, ctx.shift)) {
					guide.say(ctx.running && !ctx.shift ? "%s RELOADED: next bar" : "%s RELOADED", session::sceneTag(i));
					if (!ctx.running || ctx.shift)
						engineChanged();
				}
				else
					guide.say("%s: nothing stored by hand", session::sceneTag(i));
				return;
			}
			// (2026-11-04) A scene held + this one: the held one chains to this
			// one (the same pair again: off); neither is recalled nor stored.
			if (!deleteHeld && !duplicateHeld)
				for (int j = 0; j < Canopee::kScenes; j++)
					if (j != i && sceneHeld[j] >= 0.f && j < Canopee::kScenes && i < Canopee::kScenes) {
						c.chainScenes(j, i);
						sceneActed[j] = true;
						sceneActed[i] = true;
						sceneHeld[i] = 0.f;
						chainSay(j);
						return;
					}
			if (deleteHeld) {
				c.clearScene(i);
				sceneActed[i] = true;
				guide.say("SCENE %s cleared", session::sceneTag(i));
			}
			else if (duplicateHeld) {
				if (c.scene >= 0 && c.scene != i && c.sceneUsed(c.scene)) {
					c.copyScene(c.scene, i);
					guide.say("SCENE %s copied to %s", session::sceneTag(c.scene), session::sceneTag(i));
				}
				else if (c.scene == i)  // (fix4) it used to say nothing: Duplicate + a scene copies the one that plays
					guide.say("%s: Dup+scene = copy", session::sceneTag(i));
				else
					say("DUPLICATE: no scene plays");
				sceneActed[i] = true;
			}
			sceneHeld[i] = 0.f;
			// (2026-11-05, the charter § live 3) Held: its chain on encoders 1-2, said.
			if (!deleteHeld && !duplicateHeld && i < Canopee::kScenes && c.sceneUsed(i)) {
				char t[32];
				c.chain.text(i, false, t, sizeof(t));
				guide.say("%s  enc1 Next 2 Times", t);
			}
			return;
		}
		// (2026-11-05) Held long enough: stored now, as it is let go (not over
		// another filled scene).
		if (sceneHeld[i] >= kStoreSeconds && !sceneActed[i] && i < Canopee::kScenes) {
			sceneActed[i] = true;
			holdScene(i);
		}
		// Released: a tap calls it (unless the hold stored it already).
		if (sceneHeld[i] >= 0.f && !sceneActed[i]) {
			// (2026-11-05, the charter § live 1) The scene that plays: nothing but
			// the display; Shift = it starts again from its start, now. Another
			// scene waiting for the bar: it stays this one (the wait cancelled).
			if (i == c.scene && c.sceneUsed(i) && !c.resting && c.sceneQueued != i && c.wakeTo < 0) {
				if (sceneShift[i]) {
					c.callScene(i, ctx.running, true);
					engineChanged();
					guide.say("%s RESTART", session::sceneTag(i));
				}
				else if (c.sceneQueued >= 0) {
					guide.say("%s STAYS (%s off)", session::sceneTag(i), session::sceneTag(c.sceneQueued));
					c.sceneQueued = -1;
					c.queuedQuiet = false;
					c.noKeep = -1;
				}
				else
					guide.say("%s PLAYING  Shift=restart", session::sceneTag(i));
			}
			else if (c.sceneUsed(i)) {
				int left = c.scene;
				c.callScene(i, ctx.running, sceneShift[i]);
				if (c.autoStore && left >= 0)  // AUTO STORE: the scene left keeps what it played
					guide.say(ctx.running && !sceneShift[i] ? "SCENE %s kept > SCENE %s: next bar" : "SCENE %s kept > SCENE %s", session::sceneTag(left), session::sceneTag(i));
				else
					guide.say(ctx.running && !sceneShift[i] ? "SCENE %s %s: next bar" : "SCENE %s %s", session::sceneTag(i), c.scenes[i].sound.name);
				if (!ctx.running || sceneShift[i])
					engineChanged();
			}
			else
				guide.say(c.holdStores(i) ? "SCENE %s empty: hold = store" : "SCENE %s empty", session::sceneTag(i));
		}
		sceneHeld[i] = -1.f;
		sceneChained[i] = false;
	}
	/// (2026-12-01, core/SceneHold.hpp) A scene button (or the panel's cell)
	/// held: stored, unless that scene is another one that holds something
	/// (nothing changes then).
	void holdScene(int i) {
		if (c.holdStores(i)) {
			c.storeScene(i);
			guide.say("SCENE %s stored: %s", session::sceneTag(i), c.sound.name);
		}
		else  // Duplicate + scene copies the one that plays, if it is stored
			guide.say("%s", core::SceneFullText(i, c.sceneUsed(c.scene)).text);
	}
	/// Time passes (the module calls it every sample with the sample time).
	void advance(float dt) {
		guide.advance(dt);
		if (firstAsk >= 0 || firstPosted >= 0)
			firstLevelStep();  // (lot2012 premiere)
		drawWatch(dt);  // (FIX2) a GEN sound that stays silent: drawn again
		crestWatch();   // (lot 0812I, niveaux) one held far under by its crests too
		if (variant != VAR_CANOPEE)
			gesturesApply();  // (v3) an engine changed by a scene, a load, GEN: it gets them too
		// (ultime) A GEN / MUTATE waiting for a bar: the clock stopped, it lands now.
		blinkClock = blinkClock > 1000.f ? 0.f : blinkClock + dt;
		if (pendKind != PEND_NONE && !runningNow)
			firePending();
		if (mutesWait() && !runningNow)
			landMutes();  // (r2, J5) the clock stopped: at once
		// (v10) Stop lets the notes LATCH holds go (v8: the chord rang on at -23 dB
		// 60 s after Stop, every pad up). LATCH stays on: the next chord latches.
		if (ranBefore && !runningNow && latch) {
			machine::Context stopped;
			stopped.running = false;
			releaseLatched(stopped);
		}
		ranBefore = runningNow;
		// (2026-11-05) The engine turned on SOURCE, loaded when the hand rests.
		if (pendingEngine >= 0 && pendingLeft > 0.f) {
			pendingLeft -= dt;
			if (pendingLeft <= 0.f)
				applyEngine();
		}
		if (heldStep >= 0)
			heldTime += dt;
		if (previewLeft > 0.f) {
			previewLeft -= dt;
			if (previewLeft <= 0.f)
				endPreview();
		}
		// (2026-11-05) Held half a second: stored when it is let go (unless its
		// chain was turned meanwhile: encoders 1-2 with the scene held).
		for (int i = 0; i < Canopee::kScenes; i++) {  // (patterns32) by scene
			if (sceneHeld[i] < 0.f || sceneActed[i])
				continue;
			float was = sceneHeld[i];
			sceneHeld[i] += dt;
			if (was < kStoreSeconds && sceneHeld[i] >= kStoreSeconds)
				guide.say(c.holdStores(i) ? "%s: let go=store e1-2=chain" : "%s FULL: e1-2 or +scene = chain", session::sceneTag(i));
		}
	}

	// --- Track: the console ---------------------------------------------------------------
	/// Column 1 = UPPER, 2 = LOWER: row 1 on / off, row 2 solo, rows 3-8 the level.
	static float faderLevel(int row) { return static_cast<float>(row - 1) / 6.f; }
	/// (ultime) Track on eight columns: 3-6 the sends (Send A of S1, of S2, Send
	/// B of S1, of S2: row n = (n - 1) / 7, row 1 = none), 7 SON 2's line muted
	/// (row 1; a line per layer only), 8 the sequence plays (row 1).
	static int sendColLayer(int col) { return (col - 2) % 2; }
	static int sendColFx(int col) { return col < 4 ? Canopee::kFxSendA : Canopee::kFxSendB; }
	static float sendLevel(int row) { return static_cast<float>(row) / 7.f; }
	void consoleExtraPad(int row, int col) {
		if (col >= 2 && col <= 5) {
			int l = sendColLayer(col);
			if (l == kLower && c.combine() == CB_MORPH) {
				say("MORPH: SOUND 2 sends with SOUND 1");
				return;
			}
			c.keep("send of a sound");
			Canopee::fxSet(c.sound.layer[l], sendColFx(col), sendLevel(row));
			c.glideHandFx(l, sendColFx(col));
			guide.say("%s %s %d%%", kSonNames[l], col < 4 ? "REVERB" : "ECHO", static_cast<int>(std::lround(sendLevel(row) * 100.f)));  // (dekel vue) once SEND A / B
			return;
		}
		if (row != 0)
			return;
		if (col == 6) {
			if (!c.lines.duo()) {
				say("S2 has no line (SEQ 1, Lines)");
				return;
			}
			c.loMute = !c.loMute;
			say(c.loMute ? "S2 LINE: muted" : "S2 LINE: plays");
		}
		else if (col == 7)
			seqToggle();
	}
	void consolePad(int row, int col) {
		if (col >= kLayers) {
			consoleExtraPad(row, col);
			return;
		}
		int l = col;
		if (l == kLower && c.combine() == CB_MORPH) {
			say("MORPH: S2 plays in S1's column");
			return;
		}
		// (corrjeu, 24/12) A button held is no level: Mute / Solo = that sound.
		if (row >= 2 && (muteHeld || soloHeld))
			row = muteHeld ? 0 : 1;
		else if (row >= 2 && (deleteHeld || duplicateHeld)) {
			guide.say("TRACK: level kept (%s held)", deleteHeld ? "Delete" : "Duplicate");
			return;
		}
		if (row == 0)
			toggleMute(l);  // (2026-11-05) a mute, apart from COMBINE (1 SON = the choice of one sound)
		else if (row == 1)
			toggleSolo(l);  // (fix4) on the bar, as the mutes (column = SON: layer l plays SON l here)
		else {
			c.keep("level of a sound");
			c.sound.layer[l].level = faderLevel(row);
			c.glideHandFx(l, 8);  // (corr3) Level
			guide.say("%s LEVEL %d%%", kSonNames[l], static_cast<int>(std::lround(c.sound.layer[l].level * 100.f)));
		}
	}

	// --- Clip: the steps ------------------------------------------------------------------
	static core::StepLimits stepLimits() {
		core::StepLimits l;
		l.condCount = kConds;
		l.microMax = Seq::kMicroMax;
		l.ratchMax = Seq::kRatchMax;
		l.lockSlide = true;  // (lot 0812F, glisse) SLIDE: off / ON / LOCK / ON+LOCK
		return l;
	}
	static core::StepAttrs attrsOf(const Seq::Step& s) {
		core::StepAttrs a;
		a.vel = s.vel;
		a.length = s.gate;
		a.prob = s.prob;
		a.cond = s.cond;
		a.micro = s.micro;
		a.ratch = s.ratch;
		a.slide = s.slide;
		a.glide = s.glide;  // (lot 0812F)
		return a;
	}
	static void attrsInto(const core::StepAttrs& a, Seq::Step& s) {
		auto clampi = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		s.vel = static_cast<uint8_t>(clampi(a.vel, 1, 127));
		s.gate = static_cast<uint8_t>(clampi(a.length, 0, 100));
		s.prob = static_cast<uint8_t>(clampi(a.prob, 0, 100));
		s.cond = static_cast<uint8_t>(clampi(a.cond, 0, kConds - 1));
		s.micro = static_cast<int8_t>(clampi(a.micro, -Seq::kMicroMax, Seq::kMicroMax));
		s.ratch = static_cast<uint8_t>(clampi(a.ratch, 1, Seq::kRatchMax));
		s.slide = a.slide ? 1 : 0;
		s.glide = a.glide ? 1 : 0;  // (lot 0812F)
	}
	bool stepRecording(const Context& ctx) const { return c.seq.record && !ctx.running && mode == M_STEP; }
	/// A note moved one degree of the mood (`d` = -1 / +1), or an octave (`octaves`).
	static int moveNote(int note, int d, bool octaves, const Context& ctx) {
		if (octaves)
			return note + 12 * d;
		bool in[12] = {};
		for (int k = 0; k < ctx.scale->size; k++)
			in[theory::floorMod(theory::degreePitch(*ctx.scale, ctx.root, k, 0), 12)] = true;
		int n = note;
		for (int k = 0; k < 12; k++) {
			n += d;
			if (in[theory::floorMod(n, 12)])
				break;
		}
		return n;
	}
	/// The notes of step `st` moved (the encoders: NOTE, or the note of a step
	/// of the row); a rest becomes the pen.
	void moveStep(int st, int delta, bool octaves, const Context& ctx) {
		Seq::Step& s = line().step[st];
		int d = delta > 0 ? 1 : -1;
		if (s.count == 0) {
			line().setNotes(st, pen, penCount, s.vel ? s.vel : 100);
		}
		else {
			int notes[Seq::kNotes], n = 0;
			for (int k = 0; k < s.count; k++) {
				int m = moveNote(s.note[k], d, octaves, ctx);
				if (m < 0 || m > 127)
					return;  // the chord would leave the keyboard: it stays
				notes[n++] = m;
			}
			int vel = s.vel;
			line().setNotes(st, notes, n, vel);
		}
		penCount = 0;
		for (int k = 0; k < s.count && penCount < Seq::kNotes; k++)
			pen[penCount++] = s.note[k];
		line().cursor = st;
		if (!ctx.running)
			startPreview(s);
	}
	void startPreview(const Seq::Step& s) {
		endPreview();
		for (int k = 0; k < s.count && previewCount < Seq::kNotes; k++) {
			preview[previewCount++] = s.note[k];
			c.sinkOn(s.note[k], s.vel);
		}
		previewLeft = kPreviewSeconds;
	}
	void endPreview() {
		for (int k = 0; k < previewCount; k++)
			c.sinkOff(preview[k]);
		previewCount = 0;
		previewLeft = 0.f;
	}
	void stepPadDown(int row, int col, int vel, const Context& ctx) {
		Seq& q = line();
		int st = core::stepAt(row, col, viewPage());  // (2026-11-19, MIX) the page shown
		if (st < 0 || st >= Seq::kSteps)
			return;
		if (deleteHeld) {
			c.keep("step erased");
			q.eraseTap(st);  // a step of a long note: the whole long note
			q.cursor = st;
			guide.say("STEP %d cleared", st + 1);
			return;
		}
		if (fixedHeld) {
			c.keep("sequence length");  // (v10) UNDO n/10 : + it under 34
			q.length = st + 1;
			if (q.cursor > st)
				q.cursor = st;
			guide.say("LAST STEP: %d = %s", st + 1, core::barsWord(st + 1, c.rateClock.rate, q.stepTicks()).t);
			return;
		}
		if (duplicateHeld) {
			// Duplicate + the source step + the target step.
			if (dupSource < 0) {
				dupSource = st;
				guide.say("COPY STEP %d: tap where it goes", st + 1);
			}
			else if (st != dupSource) {
				c.keep("step copied");
				q.step[st] = q.step[dupSource];
				guide.say("STEP %d COPIED TO %d", dupSource + 1, st + 1);
			}
			q.cursor = st;
			return;
		}
		if (heldStep >= 0) {
			// A step held + a step further: the notes last up to there (TIE).
			if (st > heldStep) {
				c.keep("tie");
				for (int k = heldStep + 1; k <= st && k < Seq::kSteps; k++) {
					q.clearStep(k);
					q.step[k].tie = 1;
				}
				stepEdited = true;
				guide.say("STEP %d TIED TO %d", heldStep + 1, st + 1);
			}
			return;
		}
		if (ctx.shift) {
			// Shift + step: a soft note (velocity 40), or back to 100.
			Seq::Step& s = q.step[st];
			c.keep("velocity of a step");
			if (s.count == 0)
				q.setNotes(st, pen, penCount, kSoftVelocity);
			else
				s.vel = static_cast<uint8_t>(s.vel == kSoftVelocity ? 100 : kSoftVelocity);
			q.cursor = st;
			guide.say("STEP %d VEL %d", st + 1, s.vel);
			return;
		}
		heldStep = st;
		q.cursor = st;
		heldTime = 0.f;
		stepEdited = false;
		holdKeys = 0;
		// (2026-11-04) A tie of a long note is held, not written over: a short
		// tap erases the long note, keys while it is held = a chord over it.
		stepCreated = q.step[st].empty();
		if (stepCreated) {
			c.keep("step written");
			int v = vel < 1 ? 1 : (vel >= 100 ? 100 : vel);  // above it: the accent
			q.setNotes(st, pen, penCount, v);
			seqOnByHand();
		}
	}
	/// (2026-11-03) A step written by hand: the sequence plays (it was off by
	/// default, and SEQ is no longer on Note's row: written steps stayed silent).
	void seqOnByHand() {
		if (!c.seq.playing)
			c.seq.playing = true, seqPend = false;
	}
	void stepPadUp(int row, int col) {
		int st = core::stepAt(row, col, viewPage());
		if (st != heldStep)
			return;
		if (!stepCreated && !stepEdited && heldTime < kHoldSeconds) {
			c.keep("step erased");
			line().eraseTap(st);  // a step of a long note: the whole long note
		}
		heldStep = -1;
		holdKeys = 0;
		stepCreated = stepEdited = false;
	}
	/// The keyboard of Clip: heard; with a step held, its notes (every key down
	/// while it is held: a chord); in step record, the sequence takes them.
	void stepKeyDown(int row, int col, int vel, const Context& ctx, int64_t tick) {
		playPad(row, col, vel, ctx, tick);
		if (heldStep < 0)
			return;
		const int8_t* notes = padNotes[row * push::kPadCols + col];
		Seq& q = line();
		int v = vel < 1 ? 1 : (vel >= 100 ? 100 : vel);
		// A tie held (2026-11-04): the keys = a chord over the long note, which goes on.
		bool over = q.step[heldStep].tie != 0;
		if (holdKeys == 0) {
			c.keep(over ? "chord over a long note" : "notes of a step");
			Seq::Step& s = q.step[heldStep];
			s.count = 0;
			std::memset(s.note, -1, sizeof(s.note));
			for (int i = 0; i < kChordNotes; i++)
				if (notes[i] >= 0)
					over ? q.addOver(heldStep, notes[i], v) : q.addTo(heldStep, notes[i], v);
			seqOnByHand();
		}
		else
			for (int i = 0; i < kChordNotes; i++)
				if (notes[i] >= 0)
					over ? q.addOver(heldStep, notes[i], q.step[heldStep].vel) : q.addTo(heldStep, notes[i], q.step[heldStep].vel);
		holdKeys++;
		stepEdited = true;
	}
	/// The row in Clip with no step held: PAGE <, PAGE >, LEN -, LEN +, REST, TIE, OCT -, OCT +.
	void stepRow(int i, const Context& ctx) {
		Seq& q = line();
		switch (i) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT:
				// A line per layer: PAGE < = UPPER's sequence, PAGE > = LOWER's line (the layer edited).
				if (lineArrows() && !(ctx.shift && stepPages() > 1))  // MORPH: one line (2026-11-04 fix); (lot1512 liste) + S1's MELODY
					lineStep(i == core::ROW_PAGE_NEXT ? 1 : -1);
				else if (stepPages() > 1)  // (2026-11-19, MIX) 64 steps: the pages of 32
					showStepPage(viewPage() + (i == core::ROW_PAGE_NEXT ? 1 : -1));
				else
					guide.say("PAGE: %d steps (LEN+ = more)", line().len());
				break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				int n = ctx.shift ? 16 : 1;
				int len = q.length + (i == core::ROW_LEN_UP ? n : -n);
				len = len < 1 ? 1 : (len > Seq::kSteps ? Seq::kSteps : len);
				c.keep("sequence length");  // (v10) UNDO n/10 : + it under 34
				q.length = len;
				if (q.cursor >= len)
					q.cursor = len - 1;
				guide.say("LENGTH: %d = %s", len, core::barsWord(len, c.rateClock.rate, q.stepTicks()).t);
				break;
			}
			case core::ROW_REST:
			case core::ROW_TIE: {
				if (stepRecording(ctx)) {
					if (i == core::ROW_REST)
						q.rest();
					else
						q.tieStep();
					break;
				}
				int st = q.cursor < 0 ? 0 : (q.cursor >= Seq::kSteps ? Seq::kSteps - 1 : q.cursor);
				c.keep(i == core::ROW_REST ? "step to a rest" : "step to a tie");
				q.clearStep(st);
				if (i == core::ROW_TIE)
					q.step[st].tie = 1;
				guide.say(i == core::ROW_REST ? "STEP %d: rest" : "STEP %d: tie", st + 1);
				break;
			}
			default: shiftOctave(i == core::ROW_OCT_UP ? 1 : -1); break;
		}
	}
	/// The row with a step held: COND <, COND >, PROB <, PROB >, RATCH <, RATCH >, EARLY, LATE.
	void heldRow(int i) {
		Seq::Step& s = line().step[heldStep];
		core::StepAttrs a = attrsOf(s);
		c.keep("step settings");
		if (!core::heldTool(i, a, stepLimits()))
			return;
		attrsInto(a, s);
		stepEdited = true;
		char v[16];
		static const int kAttrOf[8] = {core::SA_COND, core::SA_COND, core::SA_PROB, core::SA_PROB, core::SA_RATCH, core::SA_RATCH, core::SA_MICRO, core::SA_MICRO};
		core::attrText(kAttrOf[i & 7], a, stepLimits(), "", kCondNames, v, sizeof(v));
		guide.say("STEP %d %s: %s", heldStep + 1, core::kAttrNames[kAttrOf[i & 7]], v);
	}
	// The notes of eight steps on the encoders (Clip, no step held): the row of the cursor.
	int noteRow() const { return (line().cursor < 0 ? 0 : line().cursor % Seq::kSteps) / push::kPadCols; }
	int noteStep(int i) const { return push::kPadCols * noteRow() + i; }
	/// What a step plays, in eight characters: "C4", "D#4 x3", "tie", "--".
	static void stepNotes(const Seq::Step& s, char* out, size_t size) {
		if (s.count == 0) {
			std::snprintf(out, size, "%s", s.tie ? "tie" : "--");
			return;
		}
		int low = s.note[0];
		for (int k = 1; k < s.count; k++)
			low = s.note[k] < low ? s.note[k] : low;
		if (s.count > 1)
			std::snprintf(out, size, "%s%d x%d", theory::noteName(low % 12), low / 12 - 1, s.count);
		else
			std::snprintf(out, size, "%s%d", theory::noteName(low % 12), low / 12 - 1);
	}

	// --- the sequence on the panel (the mouse) --------------------------------------------
	/// Audio thread: the edits the panel asked for, in order.
	void takePanelEdits(const Context& ctx) {
		if (c.fixEdit())  // a scene, a load made the sound a MORPH while SON 2 was LOWER (2026-11-04)
			engineChanged();
		moodFrom(ctx);
		PanelEdit e;
		while (panelEdits.pop(e))
			panelEdit(e, ctx);
	}
	/// The pen: what a click on an empty step writes (the last notes played; C4 at first).
	int penNotes(int* out) const {
		int n = 0;
		for (int k = 0; k < penCount && k < Seq::kNotes; k++)
			if (pen[k] >= 0 && pen[k] <= 127)
				out[n++] = pen[k];
		if (n == 0)
			out[n++] = 60;
		return n;
	}
	void penFrom(const Seq::Step& s) {
		if (s.count == 0)
			return;
		penCount = 0;
		for (int k = 0; k < s.count && penCount < Seq::kNotes; k++)
			pen[penCount++] = s.note[k];
	}
	/// The chord of degree `degree` of the mood, as row `row` (0-3, kRowFlavors)
	/// of the chord pads plays it at the keyboard's octave (no voicing, no leading).
	int chordNotes(int degree, int row, const Context& ctx, int* out) const {
		if (!ctx.scale)
			return 0;
		theory::Chord ch = theory::buildChord(*ctx.scale, ctx.root, degree, kRowFlavors[row & 3], octave);
		int n = 0;
		for (int i = 0; i < ch.size && n < Seq::kNotes; i++) {
			int note = ch.pitches[i] + 60;
			while (note < 0)
				note += 12;
			while (note > 127)
				note -= 12;
			out[n++] = note;
		}
		return n;
	}
	/// One edit of the panel: the Push's gesture it stands for, with its Undo.
	void panelEdit(const PanelEdit& e, const Context& ctx) {
		auto lim = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		Seq& q = line();
		int st = e.step;
		if (e.op <= PO_CURSOR) {
			if (st < 0 || st >= Seq::kSteps)
				return;
			Seq::Step& s = q.step[st];
			int notes[Seq::kNotes];
			// An attribute of the step (the encoders with a step held, the row with a step held).
			auto attr = [&](auto set) {
				if (e.b != 2)  // the drag of facades/StepDrag.hpp goes on: the entry of its start
					c.keepGesture(30000 + st * 128 + e.op, "step settings");  // (28/12) a bar dragged: one entry
				core::StepAttrs a = attrsOf(s);
				set(a);
				attrsInto(a, s);
			};
			switch (e.op) {
				case PO_TAP:
					if (s.empty()) {
						c.keep("step written");
						q.setNotes(st, notes, penNotes(notes), 100);
						seqOnByHand();
						guide.say("STEP %d written", st + 1);
					}
					else {
						c.keep("step erased");
						q.eraseTap(st);  // a step of a long note: the whole long note
						guide.say("STEP %d erased", st + 1);
					}
					break;
				case PO_SOFT:
					c.keep("velocity of a step");
					if (s.count == 0)
						q.setNotes(st, notes, penNotes(notes), kSoftVelocity);
					else
						s.vel = static_cast<uint8_t>(s.vel == kSoftVelocity ? 100 : kSoftVelocity);
					guide.say("STEP %d VEL %d", st + 1, s.vel);
					break;
				case PO_LAST:
					c.keep("sequence length");  // (v10) UNDO n/10 : + it under 34
					q.length = st + 1;
					guide.say("LAST STEP: %d = %s", st + 1, core::barsWord(st + 1, c.rateClock.rate, q.stepTicks()).t);
					break;
				case PO_MOVE:
				case PO_MOVE_OCT:
					if (e.a == 0)
						return;
					// The wheel: one entry a gesture (a second without a turn ends it).
					c.keepGesture(700 + st, "notes of a step");
					moveStep(st, e.a, e.op == PO_MOVE_OCT, ctx);
					break;
				case PO_PEN:
					c.keep("notes of a step");
					q.setNotes(st, notes, penNotes(notes), s.count ? s.vel : 100);
					break;
				case PO_NOTE: {
					c.keep("notes of a step");
					int n = lim(e.a, 0, 127);
					q.setNotes(st, &n, 1, s.count ? s.vel : 100);
					penFrom(s);
					break;
				}
				case PO_CHORD: {
					int n = chordNotes(e.a, e.b, ctx, notes);
					if (n == 0)
						return;
					c.keep("notes of a step");
					q.setNotes(st, notes, n, s.count ? s.vel : 100);
					penFrom(s);
					break;
				}
				case PO_ACCENT:
					c.keep("accent of a step");
					s.accent = s.accent ? 0 : 1;
					guide.say("STEP %d ACCENT: %s", st + 1, s.accent ? "on" : "off");
					break;
				case PO_SLIDE: attr([](core::StepAttrs& a) { a.slide = a.slide ? 0 : 1; }); break;
				case PO_TIE:
				case PO_REST:
					c.keep(e.op == PO_REST ? "step to a rest" : "step to a tie");
					q.clearStep(st);
					if (e.op == PO_TIE)
						q.step[st].tie = 1;
					guide.say(e.op == PO_REST ? "STEP %d: rest" : "STEP %d: tie", st + 1);
					break;
				case PO_TIE_TO:
					if (e.a <= st || e.a >= Seq::kSteps)
						return;
					c.keep("tie");
					for (int k = st + 1; k <= e.a; k++) {
						q.clearStep(k);
						q.step[k].tie = 1;
					}
					guide.say("STEP %d TIED TO %d", st + 1, e.a + 1);
					break;
				case PO_HOLD_TO:
					if (s.count == 0 || e.a < st || e.a >= Seq::kSteps)
						return;
					c.keepGesture(30000 + st * 128 + e.op, "steps held");
					q.holdTo(st, e.a);
					guide.say("STEP %d UP TO %d", st + 1, e.a + 1);
					break;
				case PO_CLEAR:
					c.keep("step erased");
					q.clearStep(st);
					guide.say("STEP %d cleared", st + 1);
					break;
				case PO_COPY:
					if (e.a < 0 || e.a >= Seq::kSteps || e.a == st)
						return;
					c.keep("step copied");
					s = q.step[e.a];
					guide.say("STEP %d COPIED TO %d", e.a + 1, st + 1);
					break;
				case PO_VEL: attr([&](core::StepAttrs& a) { a.vel = e.a; }); break;
				case PO_LENGTH: attr([&](core::StepAttrs& a) { a.length = e.a; }); break;
				case PO_PROB: attr([&](core::StepAttrs& a) { a.prob = e.a; }); break;
				case PO_COND: attr([&](core::StepAttrs& a) { a.cond = e.a; }); break;
				case PO_MICRO: attr([&](core::StepAttrs& a) { a.micro = e.a; }); break;
				case PO_RATCH: attr([&](core::StepAttrs& a) { a.ratch = e.a; }); break;
				case PO_UNLOCK:
					if (e.a < 0 ? s.locks.count() == 0 : !s.locks.has(e.a))
						return;
					c.keep("lock off a step");
					if (e.a < 0)
						s.locks.clear();
					else
						s.locks.remove(e.a);
					guide.say("STEP %d: unlocked", st + 1);
					break;
				default: break;
			}
			q.cursor = st;
			return;
		}
		switch (e.op) {
			case PO_ROW: {
				int i = e.a & 7;
				if ((i == core::ROW_REST || i == core::ROW_TIE) && q.record && !ctx.running) {
					// Step record from the panel too: a rest or a tie, the cursor goes on.
					if (i == core::ROW_REST)
						q.rest();
					else
						q.tieStep();
					guide.say("STEP REC > step %d", q.cursor + 1);
					break;
				}
				if (i == core::ROW_PAGE_BACK || i == core::ROW_PAGE_NEXT) {  // (corr3) with the mouse the pages only: a line by its name (PO_LINE)
					if (stepPages() > 1)
						showStepPage(viewPage() + (i == core::ROW_PAGE_NEXT ? 1 : -1));
					else
						guide.say("PAGE: %d steps (LEN+ = more)", line().len());
					break;
				}
				Context x = ctx;
				x.shift = e.b != 0;
				stepRow(i, x);
				break;
			}
			case PO_LINE:
				for (int k = 0; k < 2 && lineNow() != e.a; k++)
					lineStep(e.a > lineNow() ? 1 : -1);
				break;
			case PO_PLAY:
				keepPlay(PK_SEQ, "the sequence on / off");
				seqToggle();
				break;
			case PO_RECORD: recordToggle(ctx.running); break;
			case PO_UNDO: {
				char msg[64];
				c.undoPress(e.a == 1, msg, sizeof(msg));
				if (!latch)
					releaseLatched(ctx);
				engineChanged();
				say(msg);
				break;
			}
			case PO_RATE:
				c.keep("rate of the sequence");
				q.rate = lim(e.a, 0, kRates - 1);
				guide.say("SEQ STEP: %s", kRateNames[q.rate]);
				break;
			case PO_GATE:
				c.keep("gate of the sequence");
				q.gate = static_cast<float>(lim(e.a, 5, 100)) / 100.f;
				guide.say("SEQ GATE: %d%%", lim(e.a, 5, 100));
				break;
			case PO_SCENE_CALL:
				if (e.a < 0 || e.a >= Canopee::kScenes || !c.sceneUsed(e.a))
					return;
				c.callScene(e.a, ctx.running, e.b != 0);
				guide.say(ctx.running && !e.b ? "SCENE %s %s: next bar" : "SCENE %s %s", session::sceneTag(e.a), c.scenes[e.a].sound.name);
				if (!ctx.running || e.b)
					engineChanged();
				break;
			case PO_SCENE_STORE:
				if (e.a < 0 || e.a >= Canopee::kScenes)
					return;
				if (e.b != 0) {  // (2026-12-01) its cell held
					holdScene(e.a);
					break;
				}
				c.storeScene(e.a);
				guide.say("SCENE %s stored: %s", session::sceneTag(e.a), c.sound.name);
				break;
			case PO_SCENE_COPY:
				if (c.scene < 0 || c.scene == e.a || e.a < 0 || e.a >= Canopee::kScenes)
					return;
				guide.say("SCENE %s copied to %s", session::sceneTag(c.scene), session::sceneTag(e.a));
				c.copyScene(c.scene, e.a);
				break;
			case PO_SCENE_CLEAR:
				if (e.a < 0 || e.a >= Canopee::kScenes)
					return;
				c.clearScene(e.a);
				guide.say("SCENE %s cleared", session::sceneTag(e.a));
				break;
			case PO_SCENE_CHAIN:  // (2026-11-04) the panel's "Chain to..."
				if (e.a < 0 || e.a >= Canopee::kScenes)
					return;
				if (e.b >= 0) {
					if (c.chain.next(e.a) != e.b)  // (2026-11-04) a set: already there, nothing
						c.chainScenes(e.a, e.b);
				}
				else if (c.chain.chained(e.a)) {
					char what[32];
					std::snprintf(what, sizeof(what), "chain of scene %s", session::sceneTag(e.a));
					c.keep(what);
					c.setChain(e.a, -1, c.chain.times(e.a));
				}
				chainSay(e.a);
				break;
			default: break;
		}
	}
	// --- the editor of the panel (core/Editor.hpp) ------------------------------------------
	/// The editor's elements are SON 1 and SON 2 (2026-11-04): element `s` is
	/// edited as its layer and snapshot for the time of a scope (the sound the
	/// Push edits comes back after). Its refs stay by element, its work by layer.
	struct SonScope {
		Canopee& c;
		int focus;
		bool editB;
		int kept;
		SonScope(const Canopee& cc, int s) : c(const_cast<Canopee&>(cc)), focus(cc.focus), editB(cc.editB), kept(cc.keptFocus) {
			if (kept < 0) {  // Undo keeps the Push's sound, not the panel's
				c.keptFocus = focus;
				c.keptEditB = editB;
			}
			c.editSon(s == 1 ? 1 : 0);
		}
		~SonScope() {
			c.focus = focus;
			c.editB = editB;
			c.keptFocus = kept;
		}
		int layer() const { return c.focus; }
	};
	/// SON `son` is engine `e` in layer `l` (a lock, a jack there is shown on its cells).
	bool sonOn(int son, int l, int e) const { return c.sonLayer(son) == l && c.snap(l, c.sonSnap(son)).engine == e; }
	/// The value the panel shows of param `p` of the engine layer `l` edits:
	/// the snapshot In / Out chose (what the Push turns), the host's own for
	/// what is no setting of the sound.
	float editShown(int l, int p) const {
		const Host& h = c.hostOf(l, c.editedEngine(l));
		return h.sound(p) ? c.snap(l, c.editSnap(l)).v[p] : h.get(p);
	}
	/// Common control `slot` of layer `l` as the panel shows it (0..1, its first
	/// target as a dial, upside down for an inverted one).
	float commonShown(int l, int slot) const {
		if (commonLive(c.editedEngine(l), slot)) {  // (lot 7) CZ-101, DX7
			LiveSlot v;
			liveSlot(c.editedEngine(l), slot, [&](int p) { return editShown(l, p); }, v);
			return v.shown;
		}
		const Slot& s = kCommon[c.editedEngine(l)].slot[slot];
		if (s.count == 0)
			return 0.f;
		const Host& h = c.hostOf(l, c.editedEngine(l));
		int p = s.t[0].param;
		float lo = h.lo[p], hi = h.hi[p];
		float n = hi > lo ? (editShown(l, p) - lo) / (hi - lo) : 0.f;
		return s.t[0].invert ? 1.f - n : n;
	}
	/// (lot 7) The setting of the layer's own filter that common slot `slot` of layer `l` turns
	/// instead (its MODEL is not OFF: Canopee::layerFilterTakes), -1 = the engine's own. The same
	/// under the Push's encoders, the mouse, the XL, a lock and a lane.
	int lfSlot(int l, int slot) const {
		return c.layerFilterTakes(l, c.editedEngine(l), slot) ? (slot == C_CUTOFF ? Canopee::kFxLfCut : Canopee::kFxLfReso) : -1;
	}
	// With the same engine on A and B the host holds the blend. Start a
	// turn at the edited end so the blend can't clip the move before sync().
	void startDial(int l, int p) {
		if (p < 0 || !c.sameEngineB(l)) return;
		Host& h = c.hostA(l);
		if (p >= h.count || !h.sound(p)) return;
		h.set(p, editShown(l, p));
		c.layer[l].seen[h.engine][p] = h.get(p);
		c.layer[l].morphShown = -1.f;
	}
	void finishDial(int l) {
		c.sync(l);
		c.applyMorph(l);
		c.locksBack();
	}
	/// A param of the engine layer `l` edits, set by the panel: the move goes
	/// into the snapshot edited (as a turn of the Push's encoder), the locks
	/// and the jacks set aside meanwhile.
	void nativeSet(int l, int p, float v) {
		Host& h = c.hostOf(l, c.editedEngine(l));
		if (p < 0 || p >= h.count)
			return;
		c.locksAside();
		h.heldFollow();
		startDial(l, p);
		h.set(p, v);
		finishDial(l);
	}
	// Like LiveHand, keep the unclipped shape across turns and Initialize.
	// An independent edit of any member starts a new shape.
	struct LinkedDials {
		int engine = -1, other = -1;
		float at = 0.f, base[kMaxTargets] = {}, wrote[kMaxTargets] = {};
		float move(int e, int b, int count, float shown, float want, const float* now) {
			bool same = engine == e && other == b;
			for (int k = 0; same && k < count; ++k)
				same = now[k] == wrote[k];
			if (!same) {
				engine = e;
				other = b;
				at = shown;
				for (int k = 0; k < count; ++k)
					base[k] = now[k];
			}
			return std::clamp(want, 0.f, 1.f) - at;
		}
	} linked[kLayers][2][C_COUNT], tuning[kLayers][2];
	/// Common control `slot` of layer `l` to `v` (0..1): each target moves by
	/// what the first one moves, an inverted one the other way (as a turn).
	void commonSet(int l, int slot, float v) {
		c.commonHand(l, c.editedEngine(l), slot);  // (lot 7) a hand on it
		if (commonLive(c.editedEngine(l), slot)) {
			c.locksAside();
			c.liveMove(l, slot, v, false);
			finishDial(l);
			return;
		}
		const Slot& s = kCommon[c.editedEngine(l)].slot[slot];
		if (s.count == 0)
			return;
		Host& h = c.hostOf(l, c.editedEngine(l));
		c.locksAside();
		LinkedDials& hand = linked[l][c.editSnap(l)][slot];
		float now[kMaxTargets];
		for (int k = 0; k < s.count; ++k)
			now[k] = editShown(l, s.t[k].param);
		const float d = hand.move(h.engine, -1, s.count, commonShown(l, slot), v, now);
		for (int k = 0; k < s.count; ++k) {
			const int p = s.t[k].param;
			startDial(l, p);
			h.set(p, hand.base[k] + (s.t[k].invert ? -d : d) * (h.hi[p] - h.lo[p]));
		}
		finishDial(l);
		for (int k = 0; k < s.count; ++k)
			hand.wrote[k] = editShown(l, s.t[k].param);
	}
	// A and B move together. If only B can tune, read its value back too.
	int detuneEngine(int l) const {
		int a = c.sound.a[l].engine;
		return kCommon[a].detune < 0 && c.otherEngineB(l) ? c.sound.b[l].engine : a;
	}
	float detuneShown(int l) const {
		int ea = detuneEngine(l), d = kCommon[ea].detune;
		if (d < 0)
			return 0.5f;
		const Host& h = c.hostOf(l, ea);
		const float raw = ea == c.sound.a[l].engine ? c.snap(l, c.sameEngineB(l) ? c.editSnap(l) : 0).v[d] : c.sound.b[l].v[d];
		return h.hi[d] > h.lo[d] ? (raw - h.lo[d]) / (h.hi[d] - h.lo[d]) : 0.5f;
	}
	void detuneSet(int l, float v) {
		c.locksAside();
		Host* hosts[] = {&c.hostA(l), c.hostB(l)};
		const int count = hosts[1] ? 2 : 1;
		LinkedDials& hand = tuning[l][c.editSnap(l)];
		float now[2] = {};
		for (int k = 0; k < count; ++k) {
			const int p = kCommon[hosts[k]->engine].detune;
			if (p < 0) continue;
			if (!k) startDial(l, p);
			now[k] = hosts[k]->get(p);
		}
		const float d = hand.move(hosts[0]->engine, hosts[1] ? hosts[1]->engine : -1, count, detuneShown(l), v, now);
		for (int k = 0; k < count; ++k) {
			Host& h = *hosts[k];
			const int p = kCommon[h.engine].detune;
			if (p < 0) continue;
			h.set(p, hand.base[k] + d * (h.hi[p] - h.lo[p]));
			hand.wrote[k] = h.get(p);
		}
		finishDial(l);
	}
	/// The lock of a step that the editor's ref `ref` writes, its value `v` (in
	/// the cell's units) as the lock's 0..1 in `n`; -1 = no lock there (a
	/// switch of the structure, a setting of the machine).
	/// (28/12) An effect chosen from a step ("Insert on this step"): none before or the same = heard on this step
	/// only (MIX 0, locked at 100 here); another = the effect of every step, as a sound has one insert.
	void insertStepAsk(const core::EditAsk& e) {
		const int st = e.b, l = c.sonLayer(core::editInsElement(e.a) == 1 ? 1 : 0);
		const int fx = std::isfinite(e.v) ? static_cast<int>(std::lround(e.v)) : 0;
		Seq::Step* const of = stepOfKey(st);
		if (!of || e.op != core::EA_LOCK || fx <= core::IFX_NONE || fx >= core::IFX_COUNT)
			return;
		core::InsertState& in = c.sound.layer[l].ins;
		const bool here = in.fx == core::IFX_NONE || in.fx == fx;
		c.keepGesture(e.gesture, "insert of a step");
		if (here && !of->locks.set(Canopee::fxLock(l, Canopee::kFxInsDose), core::stepStore(0.f, 1.f))) {
			say("LOCKS: eight on this step already");
			return;
		}
		if (in.fx != fx)
			clearAppInsert(l);
		in.fx = static_cast<uint8_t>(fx);
		if (here)
			in.mix = 0.f;
		guide.say(here ? "STEP %d: %s, on it only" : "STEP %d: %s, on every step", st % Seq::kSteps + 1, core::insertSpec(fx).name);
	}
	// Older steps can carry either key. Keep the key and its condition
	// when the same dial is reached from the other page.
	int otherDial(int id) const {
		const auto t = Canopee::lockTarget(id);
		if (t.kind != Canopee::LK_NATIVE && t.kind != Canopee::LK_COMMON) return -1;
		const bool native = t.kind == Canopee::LK_NATIVE;
		const int p = native ? t.index : kCommon[t.engine].slot[t.index].t[0].param;
		const int slot = commonAlias(t.engine, p);
		if (slot < 0 || (!native && slot != t.index) || c.hostOf(t.layer, t.engine).stepped(p)) return -1;
		return native ? Canopee::commonLock(t.layer, t.engine, slot) : Canopee::nativeLock(t.layer, t.engine, p);
	}
	int stepDial(const StepLocks& locks, int id) const {
		if (id < 0 || locks.has(id)) return id;
		const int other = otherDial(id);
		return other >= 0 && locks.has(other) ? other : id;
	}
	int editLockOf(int ref, float v, float& n) const {
		n = 0.f;
		if (core::isEditInsLock(ref)) {  // (28/12) the insert of the sound: its MIX, its main settings
			const int l = c.sonLayer(core::editInsElement(ref) == 1 ? 1 : 0), slot = core::editInsSlot(ref);
			const core::InsertState& in = c.sound.layer[l].ins;
			if (core::editInsSecond(ref))
				return -1;
			if (slot == -2) {
				n = v;
				return Canopee::fxLock(l, Canopee::kFxInsDose);
			}
			const int place = slot >= 0 ? core::insertModPlace(in.fx, slot) : -1;
			if (place < 0)
				return -1;
			float lo, hi;
			bool st;
			core::insertModRange(in, in.fx, slot, lo, hi, st);
			n = hi > lo ? (v - lo) / (hi - lo) : 0.f;
			return Canopee::insLock(l, place);
		}
		if (ref < 0 || ref >= kEditMachine)
			return -1;
		if (ref < kEditLayer) {
			SonScope g(c, ref / kMaxParams);
			int l = g.layer(), p = ref % kMaxParams, e = c.editedEngine(l);
			const Host& h = c.hostOf(l, e);
			if (!h.sound(p) || h.hi[p] <= h.lo[p] || !ondeLockable(e, p))  // (corr2 onde) not ONDE's link sources
				return -1;
			n = (v - h.lo[p]) / (h.hi[p] - h.lo[p]);
			return Canopee::nativeLock(l, e, p);
		}
		SonScope g(c, (ref - kEditLayer) / kEditLayerRefs);
		int l = g.layer(), k = (ref - kEditLayer) % kEditLayerRefs;
		if (k < C_COUNT) {
			n = v;
			if (lfSlot(l, k) >= 0)
				return Canopee::fxLock(l, lfSlot(l, k));  // (lot 7) 0..1 too
			return commonMapped(c.editedEngine(l), k) ? Canopee::commonLock(l, c.editedEngine(l), k) : -1;
		}
		if (k >= EL_FX && k < EL_FX + Canopee::kFxLockCount) {
			float lo, hi;
			bool st;
			Canopee::fxRange(k - EL_FX, lo, hi, st);
			n = hi > lo ? (v - lo) / (hi - lo) : 0.f;
			return Canopee::fxLock(l, k - EL_FX);
		}
		if (k == EL_SD || k == EL_SD + 1) {  // (final) Send A / Send B lock as the FX settings
			n = v;  // 0..1 already
			return Canopee::fxLock(l, Canopee::kFxSendA + k - EL_SD);
		}
		if (k == EL_SENDC || k == EL_SENDD) {  // (v6) and C / D
			n = v;
			return Canopee::fxLock(l, Canopee::kFxSendC + k - EL_SENDC);
		}
		if (k >= EL_FOLD && k <= EL_FOLDENV) {  // (lot1512 son, 1) FOLD, SYMM, F.ENV
			float lo, hi;
			bool st;
			Canopee::fxRange(Canopee::kFxFold + k - EL_FOLD, lo, hi, st);
			n = hi > lo ? (v - lo) / (hi - lo) : 0.f;
			return Canopee::fxLock(l, Canopee::kFxFold + k - EL_FOLD);
		}
		if (k == EL_DETUNE) {
			int ea = detuneEngine(l), d = kCommon[ea].detune;
			n = v;
			return d >= 0 ? Canopee::nativeLock(l, ea, d) : -1;
		}
		return -1;
	}
	// --- (ultime) the twin tabs of a CHANT: FX 2 SEND/DUCK and FX 3 INSERT of the
	// sound it aims at (Canopee::linkLayer; Canopee.cpp twinCell / twinSet) ------------
	static float clamp01(float v) { return !(v > 0.f) ? 0.f : (v > 1.f ? 1.f : v); }
	bool twinSendCell(int enc, core::TwinCell& cell) const {
		if (enc < 0 || enc >= Canopee::kSendDuckCount)
			return false;
		const FxSettings& f = c.sound.layer[c.linkLayer()].fx;
		float lo, hi;
		bool st;
		Canopee::sdRange(enc, lo, hi, st);
		float v = Canopee::sdGet(f, enc);
		cell.on = true;
		std::snprintf(cell.name, sizeof(cell.name), "%s", Canopee::kSendDuckNames[enc]);
		Canopee::sdText(enc, enc == 6 ? c.duckRelOf(v) : v, cell.value, sizeof(cell.value));  // (corr2 melodie, M12) the release heard
		cell.norm = hi > lo ? clamp01((v - lo) / (hi - lo)) : 0.f;
		cell.positions = static_cast<int16_t>(st ? std::lround(hi - lo) + 1 : 0);
		return true;
	}
	void twinSendSet(int enc, float norm) {
		if (enc < 0 || enc >= Canopee::kSendDuckCount)
			return;
		float lo, hi;
		bool st;
		Canopee::sdRange(enc, lo, hi, st);
		Canopee::sdSet(c.sound.layer[c.linkLayer()].fx, enc, lo + (hi - lo) * clamp01(norm));
		c.glideHandSd(c.linkLayer(), enc);
	}
	bool twinInsertCell(int enc, core::TwinCell& cell) const {
		const core::InsertState& ins = c.sound.layer[c.linkLayer()].ins;
		int slot = core::insertSlotOf(ins, 0, enc);
		if (slot == core::kInsertNothing)
			return false;
		char name[16], value[24];
		core::insertColumn(ins, 0, enc, name, sizeof(name), value, sizeof(value));
		cell.on = true;
		std::snprintf(cell.name, sizeof(cell.name), "%.9s", name);
		std::snprintf(cell.value, sizeof(cell.value), "%.9s", value);
		if (slot == -3) {
			cell.positions = static_cast<int16_t>(core::IFX_COUNT);
			cell.norm = static_cast<float>(ins.fx) / static_cast<float>(core::IFX_COUNT - 1);
		}
		else if (slot == -2)
			cell.norm = ins.mix;
		else if (slot == -1) {
			cell.positions = 2;
			cell.norm = ins.pos == core::INS_POST ? 1.f : 0.f;
		}
		else {
			int steps = core::insertSpec(ins.fx).p[slot].steps;
			float v = ins.p[ins.fx][slot];
			cell.positions = static_cast<int16_t>(steps > 1 ? steps : 0);
			cell.norm = steps > 1 ? v / static_cast<float>(steps - 1) : v;
		}
		cell.norm = clamp01(cell.norm);
		return true;
	}
	void twinInsertSet(int enc, float norm) {
		core::InsertState& ins = c.sound.layer[c.linkLayer()].ins;
		int slot = core::insertSlotOf(ins, 0, enc);
		if (slot == core::kInsertNothing)
			return;
		float n = clamp01(norm), v = n;
		if (slot == -3)
			v = std::round(n * static_cast<float>(core::IFX_COUNT - 1));
		else if (slot == -1)
			v = n >= 0.5f ? 1.f : 0.f;
		else if (slot >= 0 && core::insertSpec(ins.fx).p[slot].steps > 1)
			v = std::round(n * static_cast<float>(core::insertSpec(ins.fx).p[slot].steps - 1));
		core::insertSet(ins, slot, v);
	}
	/// Audio thread: what the panel's editor asked, in order, each with its Undo
	/// (a drag of the mouse = one entry, as a gesture of an encoder).
	void takeEditorAsks(const Context& ctx) {
		core::EditAsk e;
		while (editor.take(e))
			editorAsk(e, ctx);
	}
	// Main locks belong to the old effect. Keep MIX and unrelated locks.
	static void clearAppMain(Seq::Step& s, int l) {
		// CANOPEE stores the effect in the id too. Retire stale settings of this layer only.
		const int base = Canopee::insLock(l, 0);
		for (int id : s.locks.id)
			if (id >= base && id < base + core::kInsertModCount)
				s.locks.remove(id);
	}
	void clearAppInsert(int l) {
		for (Seq* seq : {&c.seq, &c.seqMel, &c.seqLo})
			for (auto& s : seq->step)
				clearAppMain(s, l);
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp) ------------------------------------
	// Line C: the sequence, its chords ("n" the notes, "l" how many steps they last, ties written for it). Line M: the
	// melody, S2's own line when there is one, else SON 1's (CH+MEL).
	enum AppWord { AW_ON, AW_NOTE, AW_TIE, AW_N0, AW_LEN = AW_N0 + Seq::kNotes, AW_VEL, AW_PROB, AW_GATE, AW_RATCH, AW_ACCENT, AW_SLIDE, AW_MICRO, AW_COND, AW_GLIDE, AW_INS, AW_FX, AW_MIX, AW_LOCKS, AW_Q1, AW_Q2, AW_Q3, AW_Q4, AW_Q5, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"s", 1.f}, {"t", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"l", 1.f},
	    {"v", 1.f}, {"p", 1.f}, {"g", 0.01f}, {"r", 1.f}, {"a", 1.f}, {"sl", 1.f}, {"mi", 1.f}, {"c", 1.f}, {"gl", 1.f}, {"ins", 1.f}, {"ef", 1.f}, {"mix", 0.01f}, {"lk", 1.f},
	    {"q1", 1.f}, {"q2", 1.f}, {"q3", 1.f}, {"q4", 1.f}, {"q5", 1.f}};
	static_assert(Seq::kNotes == 6, "six words n[]");
	static constexpr const char* kAppLines[2] = {"C", "M"};
	static constexpr const char* kAppHeads[7] = {"seq", "duo", "mel", "hold", "kept", "models", "modelsM"};
	Seq::Step appWas[2][Seq::kSteps];  // the lines before the gesture appWasOf
	int appWasOf = -1, appTurn = 0;
	Seq& appSeq(int ln) { return ln == 0 ? c.seq : c.lines.duo() ? c.seqLo : c.seqMel; }
	/// The MIDI note of "s" = 0: the root at C3 for the chords, C4 for the melody.
	static int appLow(int ln, const Context& ctx) { return (ln ? 60 : 48) + theory::floorMod(ctx.root, 12); }
	/// The page lists RACINE's conditions, kCondNames has FILL and PRE at the end.
	static int condToPage(int k) { return k < 10 ? k : k < kCondsOld ? k + 2 : k < kCondFill ? k + 4 : k < kCondPre ? k - kCondFill + 10 : k <= kCondNotPre ? k - kCondPre + 14 : 42; }
	static int condOfPage(int p) {
		for (int k = 0; k < kConds; k++)
			if (condToPage(k) == p)
				return k;
		return 0;
	}
	/// How many steps the notes of step `i` last: itself, and the bare ties after it.
	static int appSpan(const Seq::Step* st, int i) {
		int n = 1;
		while (i + n < Seq::kSteps && st[i + n].tie && st[i + n].count == 0)
			n++;
		return n;
	}
	static void appSpanTo(Seq& q, int i, int n) {
		int k = i + 1;
		for (; k < i + n && k < Seq::kSteps && q.step[k].count == 0; k++)
			if (!q.step[k].tie)
				q.clearStep(k), q.step[k].tie = 1;
		for (; k >= i + n && k < Seq::kSteps && q.step[k].tie && q.step[k].count == 0; k++)
			q.clearStep(k);
	}
	/// One word of one step, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e, const Context& ctx) {
		const int ln = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (ln < 0 || ln > 1 || i < 0 || i >= Seq::kSteps)
			return;
		if (appWasOf != e.gesture) {
			appWasOf = e.gesture;
			for (int l = 0; l < 2; l++)
				std::copy(appSeq(l).step, appSeq(l).step + Seq::kSteps, appWas[l]);
		}
		c.keepGesture(e.gesture, "steps");
		Seq& q = appSeq(ln);
		Seq::Step& s = q.step[i];
		const auto lim = [](int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; };
		const auto bare = [&] { s.count = 0, std::memset(s.note, -1, sizeof(s.note)); };
		const int low = appLow(ln, ctx), l = c.sonLayer(ln && c.lines.duo() ? 1 : 0), dose = Canopee::fxLock(l, Canopee::kFxInsDose);
		core::InsertState& in = c.sound.layer[l].ins;
		// The effect on this step only: its MIX is 0 on the others, locked here.
		const auto effect = [&](int family, int n) {
			if (family <= 0) {
				clearAppMain(s, l);
				s.locks.remove(dose);
				return;
			}
			const int fx = appcore::insertNth(family, n);
			if (fx == core::IFX_NONE)
				return;
			if (!s.locks.has(dose)) {
				if (!s.locks.set(dose, core::stepStore(in.fx == core::IFX_NONE ? 0.f : in.mix, 1.f))) {
					say("LOCKS: eight on this step already");
					return;
				}
				if (in.fx == core::IFX_NONE)
					in.mix = 0.f;
			}
			if (in.fx != fx)
				clearAppInsert(l);
			in.fx = static_cast<uint8_t>(fx);
		};
		const bool empty = s.count == 0;
		// 0 follows the effect, 1..1001 holds a normalized value (including zero).
		if (e.a >= AW_Q1 && e.a < AW_COUNT) {
			const int m = e.a - AW_Q1, fx = in.fx;
			const int slot = core::insertSpec(fx).main[m];
			if (slot < 0 || v < 0 || v > 1001)
				return;
			const int key = Canopee::insLock(l, core::insertModPlace(fx, slot));
			if (!v)
				s.locks.remove(key);
			else if (s.locks.has(dose)) {
				const float u = static_cast<float>(v - 1) * 0.001f;
				if (!s.locks.set(key, c.stepStored(key, u)))
					say("LOCKS: eight on this step already");
			}
			return;
		}
		switch (e.a) {
			case appcore::kStepClear:
				if (ln == 0 && s.count)
					appSpanTo(q, i, 1);
				q.clearStep(i);
				break;
			case appcore::kStepCopy:
				if (v < 0 || v >= 2 * 128)
					break;
				s = appWas[v / 128][v % 128];
				if (ln == 0)
					appSpanTo(q, i, appSpan(appWas[v / 128], v % 128));
				break;
			case appcore::kStepEnd:
				q.length = i + 1;
				if (q.cursor >= q.length)
					q.cursor = i;
				if (ln == 0)
					handLen = q.length;
				break;
			case AW_ON:
				if (!v)
					bare();
				else if (s.count == 0)
					s.note[0] = static_cast<int8_t>(low), s.count = 1, s.tie = 0;
				break;
			case AW_NOTE: {
				if (s.count < 1)
					break;
				int down = 127;
				for (int k = 0; k < s.count; k++)
					down = std::min(down, static_cast<int>(s.note[k]));
				for (int k = 0; k < s.count; k++)
					s.note[k] = static_cast<int8_t>(lim(s.note[k] + low + v - down, 0, 127));
				break;
			}
			case AW_TIE:
				if (v)
					bare();
				if (v || s.count == 0)
					s.tie = v != 0;
				break;
			case AW_LEN: appSpanTo(q, i, lim(v, 1, Seq::kSteps)); break;
			case AW_VEL: s.vel = static_cast<uint8_t>(lim(v, 1, 127)); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(lim(v, 0, 100)); break;
			case AW_GATE: s.gate = static_cast<uint8_t>(lim(v, 0, 100)); break;
			case AW_RATCH: s.ratch = static_cast<uint8_t>(lim(v, 1, Seq::kRatchMax)); break;
			case AW_ACCENT: s.accent = v != 0; break;
			case AW_SLIDE: s.slide = v != 0; break;
			case AW_MICRO: s.micro = static_cast<int8_t>(lim(v, -Seq::kMicroMax, Seq::kMicroMax)); break;
			case AW_COND: s.cond = static_cast<uint8_t>(condOfPage(v)); break;
			case AW_GLIDE: s.glide = v != 0; break;
			case AW_INS: effect(v, core::insertSpec(in.fx).family == v ? appcore::insertPlace(in.fx) : 0); break;
			case AW_FX: effect(in.fx == core::IFX_NONE || !s.locks.has(dose) ? 0 : static_cast<int>(core::insertSpec(in.fx).family), v); break;
			case AW_MIX:
				if (s.locks.has(dose))
					s.locks.set(dose, c.stepStored(dose, 0.01f * static_cast<float>(v)));
				break;
			default:
				if (e.a < AW_N0 || e.a >= AW_LEN)
					break;
				if (e.a == AW_N0)
					bare();
				if (v != appcore::kNoWord && s.count < Seq::kNotes)
					s.note[s.count++] = static_cast<int8_t>(lim(low + v, 0, 127));
				break;
		}
		if (empty && s.count && e.a != appcore::kStepCopy)
			seqOnByHand();  // the sequence is off in a new machine: what is written plays, as on the Push
	}
	/// The head of the sequence (-1: the other way). "duo": S2 plays a line of its own; "mel": SON 1's melody over its chords.
	void appHead(int what, int arg) {
		if (what >= 3) {
			if (what < 5 && variant != VAR_CANOPEE && arg >= 0)
				(what == 3 ? gestMouse : gestKept) = static_cast<uint8_t>(arg), gesturesApply();
			return;
		}
		if (what == 0 && (arg < 0 || (arg != 0) != seqAsked()))
			seqToggle();
		else if (what == 1 && (arg < 0 || (arg != 0) != c.lines.duo())) {
			c.keep("two lines");
			if (!c.lines.duo() && (c.combine() == CB_ONE || c.combine() == CB_MORPH))
				setCombine(CB_ENSEMBLE);  // S2 has to sound
			linesSet(c.lines.duo() ? LN_ONE : LN_MELO);
		}
		else if (what == 2 && !c.lines.duo() && (arg < 0 || (arg != 0) != c.melTwo())) {
			c.keep("the melody line");
			c.lines.up = c.melTwo() ? UP_CHORDS : UP_BOTH;
			if (!c.melTwo())
				c.editMel = false;
		}
	}
	/// With what the panel's sequencer draws, while a page is up.
	void publishSteps(const Context& ctx) {
		appcore::StepsBoard& b = editor.steps;
		if (++appTurn % 4)
			return;
		// MELODY and the lower DUO line can be written before the main line,
		// even with SEQ off. Give them a scene before leaving for A2.
		if (c.scene < 0 && !c.resting) {
			for (int i = 0; i < Seq::kSteps; i++)
				if (c.seq.used(i) || c.seqMel.used(i) || c.seqLo.used(i)) {
					c.firstScene();
					break;
				}
		}
		if (!b.asked()) {
			if (gestMouse)  // the page went away under the finger
				gestMouse = 0, gesturesApply();
			return;
		}
		for (int ln = 0; ln < 2; ln++) {
			const Seq& q = appSeq(ln);
			const int low = appLow(ln, ctx), l = c.sonLayer(ln && c.lines.duo() ? 1 : 0), dose = Canopee::fxLock(l, Canopee::kFxInsDose);
			const core::InsertState& in = c.sound.layer[l].ins;
			b.headIs(5 + ln, in.modelScale());  // FILTER+ lock range of this line, including older sessions
			const int family = in.fx == core::IFX_NONE ? 0 : static_cast<int>(core::insertSpec(in.fx).family), at = family ? appcore::insertPlace(in.fx) : 0;
			for (int i = 0; i < Seq::kSteps; i++) {
				const Seq::Step& s = q.step[i];
				const auto put = [&](int w, int v) { b.put(ln, i, w, v); };
				int down = s.count ? 127 : low;
				for (int k = 0; k < Seq::kNotes; k++) {
					put(AW_N0 + k, k < s.count ? s.note[k] - low : appcore::kNoWord);
					if (k < s.count)
						down = std::min(down, static_cast<int>(s.note[k]));
				}
				const int held = family ? s.locks.find(dose) : -1;
				put(AW_ON, s.count > 0), put(AW_NOTE, down - low), put(AW_TIE, s.tie && s.count == 0), put(AW_LEN, s.count ? appSpan(q.step, i) : 1);
				put(AW_VEL, s.vel), put(AW_PROB, s.prob), put(AW_GATE, s.gate), put(AW_RATCH, s.ratch), put(AW_ACCENT, s.accent != 0), put(AW_SLIDE, s.slide != 0);
				put(AW_MICRO, s.micro), put(AW_COND, condToPage(s.cond)), put(AW_GLIDE, s.glide != 0);
				put(AW_INS, held >= 0 ? family : 0), put(AW_FX, held >= 0 ? at : 0), put(AW_MIX, held >= 0 ? static_cast<int>(std::lround(100.f * c.stepPlayed(s.locks.id[held], s.locks.value[held]))) : 50);
				for (int m = 0; m < core::kInsertMain; m++) {
					const int place = core::insertModPlace(in.fx, core::insertSpec(in.fx).main[m]);
					const int pos = place < 0 ? -1 : s.locks.find(Canopee::insLock(l, place));
					put(AW_Q1 + m, pos < 0 ? 0 : 1 + static_cast<int>(std::lround(1000.f * c.stepPlayed(s.locks.id[pos], s.locks.value[pos]))));
				}
				put(AW_LOCKS, s.locks.count());
			}
			b.lineIs(ln, q.len(), c.seq.playing && ctx.running && (ln == 0 || c.lines.duo() || c.melTwo()) ? q.at : -1, low);
		}
		int notes[Seq::kNotes];
		b.penIs(notes, penNotes(notes));
		b.headIs(0, seqAsked()), b.headIs(1, c.lines.duo()), b.headIs(2, c.lines.duo() || c.melTwo()), b.headIs(3, gestHeld | gestMouse), b.headIs(4, gestKept);
		b.shown();
	}
#endif
	/// The step a lock of the editor is for: of the line shown; (app) from 128 on, of a line of its page.
	Seq::Step* stepOfKey(int key) {
#ifdef PUSHRACK_APP
		if (key >= Seq::kSteps)
			return key < 3 * Seq::kSteps ? &appSeq(key / Seq::kSteps - 1).step[key % Seq::kSteps] : nullptr;
#endif
		return key >= 0 && key < Seq::kSteps ? &line().step[key] : nullptr;
	}
	void editorAsk(const core::EditAsk& e, const Context& ctx) {
#ifdef PUSHRACK_APP
		core::AllHand<canopee::Canopee> all(c, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		auto lim = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		auto limf = [](float v, float lo, float hi) { return !std::isfinite(v) ? lo : (v < lo ? lo : (v > hi ? hi : v)); };
		int i = std::isfinite(e.v) ? static_cast<int>(std::lround(e.v)) : 0;
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e, ctx); break;
			case core::EA_HEAD: appHead(e.a, e.b); break;
#endif
			case core::EA_SET: {
				int ref = e.a;
				if (ref < 0 || ref >= kEditRefs)
					break;
				if (ref < kEditLayer) {
					{
						SonScope g(c, ref / kMaxParams);  // the element is SON 1 / SON 2
						// (lot 7) the operator, the envelope shown: a view, nothing to undo
						const bool view = ref % kMaxParams == c.hostOf(g.layer(), c.editedEngine(g.layer())).viewParam();
						if (!view)
							c.keepGesture(e.gesture, "a control of the engine");
						nativeSet(g.layer(), ref % kMaxParams, e.v);
					}
					engineChanged();  // its first page may choose another set of pages (the JP-8000's waves)
					break;
				}
				if (ref < kEditMachine) {
					int son = (ref - kEditLayer) / kEditLayerRefs, k = (ref - kEditLayer) % kEditLayerRefs;
					{  // the element is SON 1 / SON 2: its layer and snapshot for the time of the edit
					SonScope g(c, son);
					int l = g.layer();
					LayerSettings& L = c.sound.layer[l];
					c.keepGesture(e.gesture, k < C_COUNT ? kCommonLabels[k] : "a setting of the layer");
					if (k < C_COUNT && lfSlot(l, k) >= 0)
						Canopee::fxSetNorm(L, lfSlot(l, k), limf(e.v, 0.f, 1.f)), c.glideHandFx(l, lfSlot(l, k));  // (lot 7)
					else if (k < C_COUNT)
						commonSet(l, k, limf(e.v, 0.f, 1.f));
					else if (k >= EL_FX && k < EL_FX + Canopee::kFxLockCount)
						Canopee::fxSet(L, k - EL_FX, e.v), c.glideHandFx(l, k - EL_FX);
					else if (k >= EL_SD && k < EL_SD + Canopee::kSendDuckCount)
						Canopee::sdSet(L.fx, k - EL_SD, e.v), c.glideHandSd(l, k - EL_SD);  // (2026-11-05)
					else if (k == EL_SENDC || k == EL_SENDD)  // (v6)
						Canopee::fxSet(L, Canopee::kFxSendC + k - EL_SENDC, limf(e.v, 0.f, 1.f)), c.glideHandFx(l, Canopee::kFxSendC + k - EL_SENDC);
					else if (k >= EL_FOLD && k <= EL_FOLDENV)  // (lot1512 son, 1)
						Canopee::fxSet(L, Canopee::kFxFold + k - EL_FOLD, e.v), c.glideHandFx(l, Canopee::kFxFold + k - EL_FOLD);
					else
						switch (k) {
							case EL_OCTAVE: L.octave = lim(i, -3, 3); break;
							case EL_SEMI: L.transpose = lim(i, -12, 12); break;
							case EL_DETUNE: detuneSet(l, limf(e.v, 0.f, 1.f)); break;
							case EL_EDIT: break;  // Edit A / B: gone (2026-11-04), the element is the sound
							case EL_ENGINE: {
								const int to = lim(i, 0, kInstrumentCount - 1);  // (instruments)
								if (to == c.editedInstrument(l))
									break;
								takeInstrument(l, to);
								guide.say("%s: %s", kSonNames[son], instrumentAt(to).name);
								break;
							}
							case EL_SOUND: {
								int n = c.hostOf(l, c.editedEngine(l)).presets();
								if (n <= 0)
									break;
								int k2 = lim(i, 0, n - 1);
								if (k2 != soundIndex[l]) {
									c.loadFactory(l, c.editedEngine(l), k2, false);
									handLevel(l, k2);  // (v10); (corr melodie, M21) the sound's matched trim
									soundIndex[l] = k2;
								}
								break;
							}
							case EL_ON:
								// (2026-11-05) On = not muted (a gesture; 1 SON / two sounds is COMBINE).
								if (!c.sonSnap(son))  // SON 2 of a MORPH: no mute of its own
									c.setMute(l, e.v < 0.5f);
								break;
							case EL_WHEEL: {
								Host& h = c.hostOf(l, c.editedEngine(l));
								if (!h.wheelName())
									break;
								c.locksAside();
								h.wheelSet(limf(e.v, 0.f, 1.f));
								c.sync(l);
								c.locksBack();
								break;
							}
							default: break;
						}
					}  // the Push's sound back before its tabs are counted again
					if (k == EL_ENGINE || k == EL_SOUND)
						engineChanged();
					break;
				}
				c.playNext = ref == kEditMachine + EM_RACKNRG ? PK_RACKNRG : ref == kEditMachine + EM_NRGOWN ? PK_ENERGY : ref == kEditMachine + EM_MASTER ? PK_MASTER : ref == kEditMachine + EM_ENERGY ? PK_MORPH : PK_NONE;
				c.keepGesture(e.gesture, "a setting of the machine");
				switch (ref - kEditMachine) {
					case EM_LAYERS: setCombine(lim(i, 0, CB_COUNT - 1)); break;  // COMBINE (2026-11-04)
					case EM_SPLIT: c.sound.split = lim(i, 12, 108); break;
					case EM_VELSPLIT: c.sound.velSplit = lim(i, 2, 127); break;
					case EM_BALANCE: c.sound.balance = limf(e.v, -1.f, 1.f); break;
					case EM_ENERGY: setEnergy(limf(e.v, 0.f, 1.f)); break;
					case EM_MORPH: c.morphTime = lim(i, 0, Canopee::kMorphTimes - 1); break;
					case EM_RATE: c.rateKnob = lim(i, 0, core::kRates - 1); break;
					case EM_SEQLEN: handLen = c.seq.length = lim(i, 1, Seq::kSteps); break;
					case EM_SEQSTEP: c.seq.rate = lim(i, 0, kRates - 1); break;
					case EM_SEQGATE: c.seq.gate = limf(e.v, 0.05f, 1.f); break;
					case EM_SEQPLAY:
						if ((e.v >= 0.5f) != c.seq.playing)
							seqToggle();
						break;
					case EM_ARP: c.setArp(e.v >= 0.5f); break;
					case EM_ARPMODE: c.arp.mode = lim(i, 0, ARP_MODES - 1); break;
					case EM_ARPRATE: c.arp.rate = lim(i, 0, kRates - 1); break;
					case EM_ARPGATE: c.arp.gate = limf(e.v, 0.05f, 1.f); break;
					case EM_ARPOCT: c.arp.octaves = lim(i, 1, 4); break;
					case EM_ARPLATCH: c.arp.setLatch(e.v >= 0.5f); break;
					case EM_LINES: linesSet(lim(i, 0, LN_COUNT - 1)); break;
					case EM_LOLEN:
						c.seqLo.length = lim(i, 1, Seq::kSteps);
						if (c.seqLo.cursor >= c.seqLo.length)
							c.seqLo.cursor = c.seqLo.length - 1;
						break;
					case EM_STYLE: c.lines.style = static_cast<uint8_t>(lim(i, 0, GS_COUNT - 1)); break;
					case EM_MUTATE: c.lines.mutate = limf(e.v, 0.f, 1.f); break;
					case EM_AUTOSTORE: c.autoStore = e.v >= 0.5f; break;
					case EM_CHNEXT:  // (2026-11-04) the chain of the scene playing
						if (c.scene >= 0)
							c.setChain(c.scene, lim(i, 0, Canopee::kScenes) - 1, c.chain.times(c.scene));
						break;
					case EM_CHTIMES:
						if (c.scene >= 0)
							c.setChain(c.scene, c.chain.next(c.scene), lim(i, 1, core::kChainPassesMax));
						break;
					case EM_RACKNRG: c.rackNrg = lim(i, 0, RN_COUNT - 1); break;  // (2026-11-05)
					case EM_NRGOWN: c.energyHand(limf(e.v, -1.f, 1.f)); break;
					case EM_STRUM: c.sound.strum = lim(i, 0, kStrumSteps - 1); break;  // (SONS4)
					case EM_MASTER: c.master = limf(e.v, 0.f, Canopee::kMasterMax); break;  // (corr2 melodie, M11)
					case EM_S1LINE:  // (lot1512 liste)
						c.lines.up = static_cast<uint8_t>(lim(i, 0, UP_COUNT - 1));
						if (c.lines.up != UP_BOTH)
							c.editMel = false;
						break;
					case EM_TRIG: trigMode = lim(i, 0, TRIG_COUNT - 1); break;  // (2026-12-10) AUTO
					case EM_AUTOEVERY:
						autoEvery = lim(i, 0, kAutoEveryCount - 1);
						autoRounds = 0;
						break;
					case EM_AUTOCHANCE: autoChance = limf(e.v, 0.f, 1.f); break;
					case EM_AUTOMODE: autoMode = lim(i, 0, AM_COUNT - 1); break;
					case EM_LEASH: c.leash = lim(i, 0, core::kLeashSteps - 1); break;  // (2026-12-10)
					case EM_HOMEEVERY: c.homeEvery = lim(i, 0, core::kHomeEverySteps - 1); break;
					default: break;
				}
				break;
			}
			case core::EA_END: c.undo.endGesture(-1); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: {
				int st = e.b;
				float n;
				if (core::isEditInsLock(e.a) && core::editInsSlot(e.a) == -3) {  // (28/12) the effect, from one step
					insertStepAsk(e);
					break;
				}
				int id = editLockOf(e.a, e.v, n);
				Seq::Step* const of = stepOfKey(st);
				if (!of)
					break;
				if (id < 0) {
					say("no lock (a setting of the machine)");
					break;
				}
				Seq::Step& s = *of;
				id = stepDial(s.locks, id);
				if (e.op == core::EA_UNLOCK) {
					if (!s.locks.has(id))
						break;
					c.keep("lock off a step");
					s.locks.remove(id);
					guide.say("STEP %d: unlocked", st % Seq::kSteps + 1);
					break;
				}
				c.keepGesture(e.gesture, "lock of a step");
				if (!s.locks.set(id, c.stepStored(id, n)))
					say("LOCKS: eight on this step already");
				break;
			}
			case core::EA_INSERT: {
				int l = c.sonLayer(e.element == 1 ? 1 : 0);  // SON 2 of a MORPH: UPPER's insert, shared
				core::InsertState next = c.sound.layer[l].ins;
				if (!core::insertSet(next, e.a, e.v))
					break;
				c.keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				uint8_t was = c.sound.layer[l].ins.fx;
				if (next.fx != was)
					clearAppInsert(l);
				c.sound.layer[l].ins = next;
				if (next.fx != was) {
					char msg[48];
					core::insertSayText(next, msg, sizeof(msg));
					guide.say("S%d %s", e.element == 1 ? 2 : 1, msg);
				}
				break;
			}
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				c.keepGesture(e.gesture, "MOD amount");
				c.mod.a.amount[e.a] = limf(e.v, -1.f, 1.f);
				break;
			case core::EA_UNDO: {
				PanelEdit p;
				p.op = PO_UNDO;
				p.a = e.a != 0 ? 1 : 0;
				panelEdit(p, ctx);
				break;
			}
			case core::EA_SCENE: {
				// The scenes as the panel's sequencer asks them (the same functions as the Push's buttons).
				PanelEdit p;
				p.a = static_cast<int16_t>(lim(e.b, 0, Canopee::kScenes - 1));
				switch (e.a) {
					case core::SC_GO: p.op = PO_SCENE_CALL; break;
					case core::SC_NOW:
						p.op = PO_SCENE_CALL;
						p.b = 1;
						break;
					case core::SC_STORE: p.op = PO_SCENE_STORE; break;
					case core::SC_HOLD:
						p.op = PO_SCENE_STORE;
						p.b = 1;
						break;
					case core::SC_CLEAR: p.op = PO_SCENE_CLEAR; break;
					case core::SC_COPY: p.op = PO_SCENE_COPY; break;
					case core::SC_CHAIN:
						p.op = PO_SCENE_CHAIN;
						p.b = static_cast<int16_t>(e.element < 0 || e.element >= Canopee::kScenes ? -1 : e.element);
						break;
					default: return;
				}
				panelEdit(p, ctx);
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b, ctx); break;
			default: break;
		}
	}
	/// A button of the panel's editor (PanelAction): what the Push's button does.
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the settings of GEN, the motif, the voices and
	/// the filter of each sound.
	enum MoreSet { MS_DENSITY, MS_SRC, MS_KEEP, MS_NATIVE, MS_ENGINES, MS_TARGET, MS_JAZZ, MS_ARPPAT, MS_ARPLINK, MS_SON = 20, MS_VOICE = 0, MS_PRIO, MS_GLIDE, MS_GLIDEON, MS_FILTER, MS_SHAPE = MS_FILTER + 5, MS_FOLDTYPE = MS_SHAPE + canopee::kLayerShapes };
	static_assert(MS_FOLDTYPE < MS_SON, "the settings of a sound fit their numbers");
	void appMore(appcore::MoreList& o) const {
		o.knob("GEN_DENSITY", "Density", MS_DENSITY, 0.5f, [this] { return genDensity; });
		o.list("GEN_SRC", "From", MS_SRC, GSS_COUNT, kGenSoundSourceNames, GSS_DRAW, [this] { return genSoundSrc; });
		o.list("GEN_KEEP", "Keep", MS_KEEP, GK_COUNT, kGenKeepNames, GK_OFF, [this] { return genKeep; });
		o.knob("GEN_NATIVE", "Own Settings", MS_NATIVE, 0.5f, [this] { return genNative; });
		o.list("GEN_ENGINES", "Engines", MS_ENGINES, GE_COUNT, kGenEnginesNames, GE_STYLE, [this] { return genEngines; });
		o.list("GEN_TARGET", "Target", MS_TARGET, GT_COUNT, kGenTargetNames, GT_NOTES, [this] { return genTarget; });
		o.toggle("GEN_JAZZ", "Jazz Chords", MS_JAZZ, false, [this] { return c.lines.jazz; });
		o.motif(MS_ARPPAT, &c.arp);
		o.toggle("ARP_LINK", "CHANT Plays In It", MS_ARPLINK, false, [this] { return c.arpLink; });
		o.pick("LAYOUT", "Layout", PA_LAYOUT, layoutCount(), kLayoutNames, PL_CHORDS);
		o.pick("VOICING", "Voicing", PA_VOICING, V_COUNT, kVoicingNames, V_CLOSE);
		o.pick("FLAVOUR", "Flavour", PA_FLAVOR, 8, nullptr).words = [](float v) { return std::string(theory::flavorName(kAllFlavors[static_cast<int>(std::lround(v)) & 7])); };
		o.flip("VLEAD", "Smooth Moves", PA_LEAD, true);
		o.flip("PADLATCH", "Latch", PA_LATCH);
		o.flip("FILL", "Fill", PA_FILL);
		o.kinds(PA_MUTATE, MUT_COUNT, kMutKindNames);
		for (int s = 0; s < 2; s++) {  // SON 1, SON 2
			const LayerSettings* const both = c.sound.layer;
			const Canopee* const m = &c;
			const auto of = [both, m, s] { return both + m->sonLayer(s); };
			const int k = MS_SON * (s + 1);
			o.element = s;
			o.list(s ? "L_VOICE" : "U_VOICE", "Voices", k + MS_VOICE, 3, kVoiceNames, 0, [of] { return of()->voice; });
			o.list(s ? "L_PRIO" : "U_PRIO", "Priority", k + MS_PRIO, 3, kPrioNames, 0, [of] { return of()->prio; });
			o.knob(s ? "L_GLIDE" : "U_GLIDE", "Glide", k + MS_GLIDE, 0.f, [of] { return std::sqrt(of()->glide / 2.f); }).words = [](float v) {
				return v < 0.005f ? std::string("off") : std::to_string(static_cast<int>(std::lround(2000.f * v * v))) + " ms";
			};
			static const char* const kOn[2] = {"ALWAYS", "LEGATO"};
			o.list(s ? "L_GLIDEON" : "U_GLIDEON", "Glide On", k + MS_GLIDEON, 2, kOn, 0, [of] { return of()->glideLegato ? 1 : 0; });
			o.list(s ? "L_FMODEL" : "U_FMODEL", "Model", k + MS_FILTER, core::kOwnFilters, nullptr, 0, [of] { return core::ownFilterModel(of()->lfModel); }).words = [](float v) {
				const int i = static_cast<int>(std::lround(v));
				return std::string(i > 0 ? core::ownFilterName(i) : "OFF");
			};
			static const char* const kKey[2][4] = {{"U_FCUT", "U_FRES", "U_FKEY", "U_FENV"}, {"L_FCUT", "L_FRES", "L_FKEY", "L_FENV"}};
			static const char* const kWord[4] = {"Cutoff", "Resonance", "Key Track", "Envelope"};
			for (int f = 0; f < 4; f++) {
				float lo, hi;
				bool st;
				Canopee::fxRange(Canopee::kFxLfCut + f, lo, hi, st);
				o.knob(kKey[s][f], kWord[f], k + MS_FILTER + 1 + f, Canopee::fxGet(LayerSettings(), Canopee::kFxLfCut + f), [of, f] { return Canopee::fxGet(*of(), Canopee::kFxLfCut + f); }, lo, hi);
			}
			// (29/12) The envelope of that filter, the drive, the rest of the fold (LayerShape.hpp), in the order of kLayerShape.
			static const char* const kShape[2][canopee::kLayerShapes] = {
				{"U_FAMT", "U_FATK", "U_FDEC", "U_FSUS", "U_FREL", "U_DRIVE", "U_DRVTYPE", "U_DRVPOS", "U_FOLDVEL", "U_FOLDPOS"},
				{"L_FAMT", "L_FATK", "L_FDEC", "L_FSUS", "L_FREL", "L_DRIVE", "L_DRVTYPE", "L_DRVPOS", "L_FOLDVEL", "L_FOLDPOS"}};
			static const char* const kShapeWord[canopee::kLayerShapes] = {"Env Amount", "Env Attack", "Env Decay", "Env Sustain", "Env Release", "Drive", "Drive Type", "Drive Place", "Fold Velocity", "Fold Place"};
			static const char* const kPlace[2] = {"PRE", "POST"};
			const core::shape::Set opens = canopee::layerShape();
			for (int f = 0; f < canopee::kLayerShapes; f++) {
				const int i = canopee::kLayerShape[f], n = k + MS_SHAPE + f;
				const core::shape::Def& d = core::shape::kDefs[i];
				if (core::shape::isSwitch(i))
					o.list(kShape[s][f], kShapeWord[f], n, static_cast<int>(d.max) + 1, i == core::shape::SH_DTYPE ? core::drive::kTypeNames : kPlace, static_cast<int>(opens.v[i]),
					       [of, i] { return static_cast<int>(of()->shape.v[i]); });
				else
					o.knob(kShape[s][f], kShapeWord[f], n, opens.v[i], [of, i] { return of()->shape.v[i]; }, d.min, d.max).words = [i](float v) {
						char b[16];
						core::shape::text(i, v, b, sizeof(b));
						return std::string(b);
					};
			}
			o.list(s ? "L_FOLDTYPE" : "U_FOLDTYPE", "Fold Type", k + MS_FOLDTYPE, core::drive::FO_COUNT, core::drive::kFoldTypeNames, 0, [of] { return core::drive::foldTypeOf(of()->foldType); });
		}
		o.element = 0;
	}
	void appMoreSet(int k, float v) {
		const int i = static_cast<int>(std::lround(v));
		const auto lim = [](int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); };
		const auto limf = [](float x, float lo, float hi) { return !std::isfinite(x) ? lo : (x < lo ? lo : (x > hi ? hi : x)); };
		if (k == MS_ARPLINK)
			c.playNext = PK_ARPLINK;
		else if (k >= MS_DENSITY && k <= MS_TARGET)
			c.playNext = PK_DENSITY + k - MS_DENSITY;
		c.keepGesture(40000 + k, k < MS_ARPPAT ? "a setting of GEN" : k < MS_SON ? "a setting of the arpeggio" : "a setting of the sound");
		if (k >= MS_SON) {
			const int son = k >= 2 * MS_SON ? 1 : 0, n = k - MS_SON * (son + 1), l = c.sonLayer(son);
			LayerSettings& L = c.sound.layer[l];
			if (n == MS_VOICE)
				c.setVoice(l, i);
			else if (n == MS_PRIO)
				L.prio = lim(i, 0, 2);
			else if (n == MS_GLIDE)
				L.glide = v < 0.005f ? 0.f : 2.f * limf(v, 0.f, 1.f) * limf(v, 0.f, 1.f);
			else if (n == MS_GLIDEON)
				L.glideLegato = i > 0;
			else if (n >= MS_FILTER && n <= MS_FILTER + 4) {
				Canopee::fxSet(L, Canopee::kFxLfModel + n - MS_FILTER, v);
				c.glideHandFx(l, Canopee::kFxLfModel + n - MS_FILTER);
				if (n > MS_FILTER && Canopee::fxGet(L, Canopee::kFxLfModel + n - MS_FILTER) != Canopee::fxGet(LayerSettings(), Canopee::kFxLfModel + n - MS_FILTER))
					c.filterWake(l);  // (29/12) its Cutoff, its Reso... turned while it is OFF: they are heard
			}
			else if (n >= MS_SHAPE && n < MS_SHAPE + canopee::kLayerShapes) {  // (29/12)
				const int at = canopee::kLayerShape[n - MS_SHAPE];
				L.shape.v[at] = core::shape::clampCtl(at, v);
				c.glideHandShape(l, at);
				if (canopee::layerShapeSet(L.shape, at))
					c.shapeWake(l, at);
			}
			else if (n == MS_FOLDTYPE) {
				L.foldType = static_cast<float>(core::drive::foldTypeOf(v));
				c.glideHandShape(l, -1);
				if (L.foldType != 0.f)
					c.shapeWake(l, -1);
			}
			return;
		}
		switch (k) {
			case MS_DENSITY: genDensity = limf(v, 0.f, 1.f); break;
			case MS_SRC: genSoundSrc = lim(i, 0, GSS_COUNT - 1); break;
			case MS_KEEP: genKeep = lim(i, 0, GK_COUNT - 1); break;
			case MS_NATIVE: genNative = limf(v, 0.f, 1.f); break;
			case MS_ENGINES: genEngines = lim(i, 0, GE_COUNT - 1); break;
			case MS_TARGET: genTarget = lim(i, 0, GT_COUNT - 1); break;
			case MS_JAZZ: c.lines.jazz = i > 0; break;
			case MS_ARPPAT: c.arp.pat = appcore::arpMotif(v, genSeed ^ static_cast<uint32_t>(c.arp.pat) ^ 0xA2F1u); break;
			case MS_ARPLINK: c.arpLink = i > 0; break;
			default: break;
		}
	}
#endif
	void panelAction(int a, int arg, const Context& ctx) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		int l = arg == kLower ? kLower : kUpper;
		switch (a) {
			// SON 1 / SON 2 (2026-11-04): S2>S1, S1>S2 = Shift + In / Out.
			case PA_COPY_BA: copySonPress(1, 0, false); break;
			case PA_COPY_AB: copySonPress(0, 1, false); break;
			case PA_CLEAR_B: break;  // B cleared: gone with the A / B of the layers
			case PA_LATCH:
				keepPlay(PK_LATCH, "LATCH");
				latch = !latch;
				if (!latch)
					releaseLatched(ctx);
				break;
			case PA_LAYOUT: keepPlay(PK_LAYOUT, "LAYOUT"); layout = arg < 0 || arg >= layoutCount() ? 0 : arg; break;
			case PA_VOICING: keepPlay(PK_VOICING, "VOICING"); voicing = arg < 0 || arg >= V_COUNT ? 0 : arg; break;
			case PA_FLAVOR: keepPlay(PK_FLAVOR, "FLAVOUR"); flavor = arg & 7; break;
			case PA_LEAD: keepPlay(PK_LEAD, "VOICE LEADING"); lead = !lead; break;
			case PA_ARP: c.setArp(!c.arp.on); break;
			case PA_SEQ: seqToggle(); break;
			case PA_LAYER: editSon(1 - c.sonEdited(), false); break;  // the other sound edited at the Push
			case PA_SWAP:
#ifdef PUSHRACK_APP
				c.swapSons();
				engineChanged();
				guide.say("S1 AND S2 EXCHANGED (Undo)");
				break;
#endif
			case PA_COPY_UL: break;  // the layers swapped, UPPER onto LOWER: gone (2026-11-04)
			case PA_SOLO:
				if (c.combine() == CB_MORPH && l == kLower)
					break;  // SON 2 of a MORPH is no layer of its own
				toggleSolo(l == kLower ? 1 : 0);  // (fix4) the Push's, on the bar as the mute (PA_MUTE)
				break;
			case PA_OCT_DOWN:
			case PA_OCT_UP: shiftOctave(a == PA_OCT_UP ? 1 : -1); break;
			case PA_ROLL: c.setRoll(!c.roll); break;
			case PA_ROLL_RATE:
				c.rollRate = arg < 0 ? 0 : arg % push::kSceneButtons;
				guide.say("ROLL %s", core::kRepeatRateNames[c.rollRate]);
				break;
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_GEN: requestGen(arg < 0 || arg >= GS_COUNT ? -1 : arg); break;
			case PA_MUTATE: requestMutate(arg <= 0 || arg >= MUT_COUNT ? MUT_ALL : arg); break;
			case PA_ANCHOR: requestAnchor(); break;
			case PA_MUTE: toggleMute(l == kLower ? 1 : 0); break;  // (2026-11-05)
			case PA_FILL:
				fillByRow = !fillByRow;
				fillUpdate();
				break;
			case PA_RELOAD:
				if (c.reloadScene(arg, ctx.running, false))
					guide.say(ctx.running ? "%s RELOADED: next bar" : "%s RELOADED", session::sceneTag(arg));
				if (!ctx.running)
					engineChanged();
				break;
			default: break;
		}
	}
	/// What the panel's editor shows (audio thread, nothing allocated): every
	/// value by its ref, what the Push shows (the option "follow the Push"), the
	/// state of the buttons, the locks of the step the panel edits, what the
	/// MOD jacks make the settings play at.
	void publishEditor() {
		// The elements are SON 1 and SON 2 (2026-11-04): each read as its layer and snapshot.
		for (int son = 0; son < kLayers; son++) {
			SonScope g(c, son);
			int l = g.layer();
			int e = c.editedEngine(l);
			const Host& h = c.hostOf(l, e);
			for (int p = 0; p < h.count && p < kMaxParams; p++)
				editor.show(editNativeRef(son, p), editShown(l, p));
			for (int k = 0; k < C_COUNT; k++)
				editor.show(editLayerRef(son, k), lfSlot(l, k) >= 0 ? Canopee::fxNorm(c.sound.layer[l], lfSlot(l, k)) : commonShown(l, k));
			const LayerSettings& L = c.sound.layer[l];
			for (int k = 0; k < Canopee::kFxLockCount; k++)
				editor.show(editLayerRef(son, EL_FX + k), Canopee::fxGet(L, k));
			editor.show(editLayerRef(son, EL_OCTAVE), static_cast<float>(L.octave));
			editor.show(editLayerRef(son, EL_SEMI), static_cast<float>(L.transpose));
			editor.show(editLayerRef(son, EL_DETUNE), detuneShown(l));
			editor.show(editLayerRef(son, EL_EDIT), static_cast<float>(son));
			editor.show(editLayerRef(son, EL_ENGINE), static_cast<float>(c.editedInstrument(l)));
			editor.show(editLayerRef(son, EL_SOUND), static_cast<float>(soundIndex[l]));
			editor.show(editLayerRef(son, EL_ON), c.mute[l] ? 0.f : 1.f);  // (2026-11-05) not muted
			editor.show(editLayerRef(son, EL_WHEEL), h.wheelName() ? h.wheelGet() : 0.f);
			editor.show(editLayerRef(son, EL_PRESS), static_cast<float>(e));
			for (int k = 0; k < Canopee::kSendDuckCount; k++)  // (2026-11-05)
				editor.show(editLayerRef(son, EL_SD + k), Canopee::sdGet(L.fx, k));
			editor.show(editLayerRef(son, EL_SENDC), Canopee::fxGet(L, Canopee::kFxSendC));  // (v6)
			editor.show(editLayerRef(son, EL_SENDD), Canopee::fxGet(L, Canopee::kFxSendD));
			for (int k = 0; k < 3; k++)  // (lot1512 son, 1)
				editor.show(editLayerRef(son, EL_FOLD + k), Canopee::fxGet(L, Canopee::kFxFold + k));
		}
		const float m[EM_COUNT] = {
			static_cast<float>(c.combine()), static_cast<float>(c.sound.split), static_cast<float>(c.sound.velSplit), c.sound.balance,
			c.morphTarget, static_cast<float>(c.morphTime), static_cast<float>(c.rateKnob),
			static_cast<float>(c.seq.length), static_cast<float>(c.seq.rate), c.seq.gate, c.seq.playing ? 1.f : 0.f,
			c.arp.on ? 1.f : 0.f, static_cast<float>(c.arp.mode), static_cast<float>(c.arp.rate), c.arp.gate,
			static_cast<float>(c.arp.octaves), c.arp.latch ? 1.f : 0.f,
			static_cast<float>(c.lines.kind), static_cast<float>(c.seqLo.length), static_cast<float>(c.lines.style), c.lines.mutate,
			c.autoStore ? 1.f : 0.f,
			static_cast<float>(c.chain.next(c.scene) + 1), static_cast<float>(c.chain.times(c.scene)),
			static_cast<float>(c.rackNrg), c.energyOwn,
			static_cast<float>(c.sound.strum),  // (SONS4)
			static_cast<float>(trigMode), static_cast<float>(autoEvery), autoChance, static_cast<float>(autoMode),  // (2026-12-10)
			static_cast<float>(c.leash), static_cast<float>(c.homeEvery),  // (2026-12-10) the leash
			c.master,  // (corr2 melodie, M11)
			static_cast<float>(c.lines.up),  // (lot1512 liste) S1 Line
		};
		for (int k = 0; k < EM_COUNT; k++)
			editor.show(editMachineRef(k), m[k]);
		for (int k = 0; k < Canopee::kScenes; k++)  // the panel's "Chain to..." (2026-11-04)
			editor.showChain(k, c.chain.next(k));
		editor.pushPage.store(editorPage(), std::memory_order_relaxed);
		editor.pushElement.store(c.sonEdited(), std::memory_order_relaxed);
		editor.showAction(PA_LATCH, latch);
		editor.showAction(PA_LAYOUT, layout);
		editor.showAction(PA_VOICING, voicing);
		editor.showAction(PA_FLAVOR, flavor);
		editor.showAction(PA_LEAD, lead);
		editor.showAction(PA_ARP, c.arp.on);
		editor.showAction(PA_SEQ, c.seq.playing);
		editor.showAction(PA_LAYER, c.sonEdited());
		editor.showAction(PA_SOLO, c.solo + 1);
		editor.showAction(PA_OCT_DOWN, octave);
		editor.showAction(PA_OCT_UP, octave);
		editor.showAction(PA_ROLL, c.roll);
		editor.showAction(PA_ROLL_RATE, c.rollRate);
		editor.showAction(PA_CLEAR_B, 0);
		editor.showAction(PA_MUTE, (c.mute[0] ? 1 : 0) | (c.mute[1] ? 2 : 0));  // (2026-11-05)
		editor.showAction(PA_FILL, c.filling());
		// The locks of the step the panel edits, by the editor's refs (those of
		// the engines each layer edits now; Detune is also its engine's param).
		// (28/12) Then the locks heard now (Canopee::lockOn), for its knobs to go there.
		for (int pass = 0; pass < 2; pass++) {
			const int st = editor.lockPass(pass, runningNow && c.seq.playing && c.lockOn.count() > 0 ? 0 : -1);
			const Seq::Step* const of = stepOfKey(st);
			if (!of) {
				editor.showLocksEnd(-1, 0);
				continue;
			}
			const StepLocks& s = pass ? c.lockOn : of->locks;
			int n = 0;
			for (int k = 0; k < StepLocks::kMax; k++) {
				if (s.id[k] < 0)
					continue;
				float val = c.stepPlayed(s.id[k], s.value[k]);
				Canopee::LockTarget t = Canopee::lockTarget(s.id[k]);
				switch (t.kind) {
					case Canopee::LK_NATIVE: {
						const Host& h = c.hostOf(t.layer, t.engine);
						float v = h.lo[t.index] + (h.hi[t.index] - h.lo[t.index]) * val;
						for (int son = 0; son < kLayers; son++)  // the elements are SON 1 / SON 2
							if (sonOn(son, t.layer, t.engine)) {
								editor.showLock(n++, editNativeRef(son, t.index), v, s.value[k]);
								if (t.engine == detuneEngine(t.layer) && t.index == kCommon[t.engine].detune)
									editor.showLock(n++, editLayerRef(son, EL_DETUNE), val, s.value[k]);
							}
						break;
					}
					case Canopee::LK_COMMON:
						for (int son = 0; son < kLayers; son++)
							if (sonOn(son, t.layer, t.engine))
								editor.showLock(n++, editLayerRef(son, t.index), val, s.value[k]);
						break;
					case Canopee::LK_FX: {
						if (t.index >= Canopee::kFxLfModel) {
							// (lot2012 filtres2) the layer's filter: no cell of its own on the panel, (lot 7)
							// but those of Cutoff and Reso when it takes them
							const int slot = t.index == Canopee::kFxLfCut ? C_CUTOFF : t.index == Canopee::kFxLfReso ? C_RESO : -1;
							for (int son = 0; son < kLayers && slot >= 0; son++)
								if (c.sonLayer(son) == t.layer && c.layerFilterTakes(t.layer, c.snap(t.layer, c.sonSnap(son)).engine, slot))
									editor.showLock(n++, editLayerRef(son, slot), val, s.value[k]);
							break;
						}
						float lo, hi;
						bool stp;
						Canopee::fxRange(t.index, lo, hi, stp);
						for (int son = 0; son < kLayers; son++)
							if (c.sonLayer(son) == t.layer && editFxCell(t.index) >= 0)
								editor.showLock(n++, editLayerRef(son, editFxCell(t.index)), lo + (hi - lo) * val, s.value[k]);
						for (int son = 0; son < kLayers && t.index == Canopee::kFxInsDose; son++)  // (28/12) the insert's MIX
							if (c.sonLayer(son) == t.layer)
								editor.showLock(n++, core::editInsLock(son, false, -2), val, s.value[k]);
						break;
					}
					case Canopee::LK_INS: {  // (28/12) the insert's main settings
						int fx, k;
						const core::InsertState& in = c.sound.layer[t.layer].ins;
						if (!core::insertModAt(t.index, fx, k) || fx != in.fx)
							break;
						float lo, hi;
						bool stp;
						core::insertModRange(in, fx, k, lo, hi, stp);
						float v = lo + (hi - lo) * val;
						for (int son = 0; son < kLayers; son++)
							if (c.sonLayer(son) == t.layer)
								editor.showLock(n++, core::editInsLock(son, false, k), stp ? std::round(v) : v, s.value[k]);
						break;
					}
					default: break;
				}
			}
			// Publish aliases after the saved keys so no actual lock is displaced.
			for (int k = 0; k < StepLocks::kMax && n < core::kEditLocksMax; ++k) {
				const int other = otherDial(s.id[k]);
				if (other < 0 || s.has(other)) continue;
				const auto t = Canopee::lockTarget(other);
				const bool native = t.kind == Canopee::LK_NATIVE;
				const float v = c.stepPlayed(s.id[k], s.value[k]);
				for (int son = 0; son < kLayers; ++son)
					if (sonOn(son, t.layer, t.engine))
						editor.showLock(n++, native ? editNativeRef(son, t.index) : editLayerRef(son, t.index),
						    native ? c.hostOf(t.layer, t.engine).lockValue(t.index, v) : v, s.value[k]);
			}
			editor.showLocksEnd(st, n);
		}
		// The jacks: where each plays now, by the editor's ref, and at what.
		for (int s = 0; s < core::kModIns; s++) {
			int ref = c.modHit[s].ref, at = -1;
			float v = 0.f;
			if (ref >= 0 && c.modHit[s].offset != 0.f) {
				if (Canopee::isNativeRef(ref)) {  // (fusion) both ranges
					Canopee::LockTarget t = Canopee::lockTarget(ref);
					int son = sonOn(0, t.layer, t.engine) ? 0 : (sonOn(1, t.layer, t.engine) ? 1 : -1);
					if (t.kind == Canopee::LK_NATIVE && son >= 0 && c.plays(t.layer, t.engine)) {
						at = editNativeRef(son, t.index);
						v = c.hostOf(t.layer, t.engine).get(t.index);
					}
				}
				else if (ref >= Canopee::kModMachineRef) {
					at = editRefOfMod(ref);
					v = c.modValue(ref);
				}
				else if (Canopee::modIsLayer(ref)) {
					int l = c.modLayerOf(ref), k = (ref - Canopee::kModLayerRef) % 100;
					if (l >= 0 && !(l == kLower && c.combine() == CB_MORPH)) {
						at = editRefOfMod(Canopee::modLayerRef(l, k));  // UPPER = SON 1, LOWER = SON 2 (but in MORPH)
						if (k < C_COUNT) {
							if (const int f = lfSlot(l, k); f >= 0) {  // (lot 7)
								float lo, hi;
								bool stp;
								Canopee::fxRange(f, lo, hi, stp);
								v = hi > lo ? (c.fxPlayed(l, f) - lo) / (hi - lo) : 0.f;
							}
							else
								v = Canopee::commonPlayed(c.hostOf(l, c.editedEngine(l)), k);
						}
						else
							v = c.modValue(ref);
					}
				}
			}
			editModRef[s].store(at, std::memory_order_relaxed);
			editModValue[s].store(v, std::memory_order_relaxed);
		}
	}
	/// What a MOD jack makes the editor's `ref` play at (UI thread): true and
	/// its value, in the cell's units.
	bool editModulated(int ref, float& v) const {
		for (int s = 0; s < core::kModIns; s++)
			if (ref >= 0 && editModRef[s].load(std::memory_order_relaxed) == ref) {
				v = editModValue[s].load(std::memory_order_relaxed);
				return true;
			}
		return false;
	}
	/// A value of the editor in the Push's words (UI thread; `cp` gives the
	/// engines' pages and sounds, null in the module browser; `engine` = the
	/// engine each layer edits, as published).
	static void editorText(const Canopee* cp, const int* engine, const core::EditCell& cell, float v, char* out, size_t size) {
		int ref = cell.t.ref, el = cell.element == kLower ? kLower : kUpper;
		int e = engine && engine[el] >= 0 && engine[el] < E_COUNT ? engine[el] : 0;
		int hl = cp ? cp->sonLayer(el) : el;  // the element is SON 1 / SON 2; its host is its layer's (2026-11-04)
		int i = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
		auto name = [&](const char* const* names, int n) { std::snprintf(out, size, "%s", names[i < 0 ? 0 : (i >= n ? n - 1 : i)]); };
		auto onOff = [&]() { std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off"); };
		auto percent = [&]() { std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); };
		if (ref < kEditLayer) {
			// An engine's param: as its Device page writes it, or as a dial.
			const Host* h = cp ? &cp->hostOf(hl, e) : nullptr;
			const core::DeviceControl* dc = nullptr;
			int p = h ? editNativeParam(*h, cell.own < 0 ? 0 : cell.own, cell.enc, &dc) : -1;  // (lot 7) the engine's page, on "+" or behind AMPLI
			if (h && !dc && p >= 0 && cell.t.stepped)  // the first page writes the same param as a page that names its positions (SOURCE: Phrase, Carrier)
				for (int k = 0; k < h->shownPages().count * push::kEncoders && !dc; k++)
					if (const core::DeviceControl* d = h->shownPages().control(1 + k / push::kEncoders, k % push::kEncoders); d && d->kind == core::DEV_SWITCH && d->steps && h->pageParam(d->param) == p)
						dc = d;
			if (dc && p == ref - editNativeRef(el, 0)) {
				struct One : core::DeviceParams {
					float lo = 0.f, hi = 1.f, at = 0.f;
					float deviceMin(int) const override { return lo; }
					float deviceMax(int) const override { return hi; }
					float deviceGet(int) const override { return at; }
					void deviceSet(int, float) override {}
				} one;
				one.lo = cell.t.min;
				one.hi = cell.t.max;
				one.at = v;
				core::deviceValue(*dc, one, out, size);
			}
			else if (cell.t.stepped)
				std::snprintf(out, size, "%d", i);
			else
				core::fmtValue(core::FMT_PCT, cell.norm(v), out, size);  // (corr surface) percent
			return;
		}
		if (ref < kEditMachine) {
			int k = (ref - kEditLayer) % kEditLayerRefs;
			if (k < C_COUNT) {
				if (cp && cp->layerFilterTakes(hl, e, k))  // (lot 7)
					fxText(k == C_CUTOFF ? Canopee::kFxLfCut : Canopee::kFxLfReso, v, out, size);
				else if (cp ? !cp->commonEmpty(hl, cp->sonSnap(el), k) : commonMapped(e, k))
					core::fmtValue(core::FMT_PCT, v, out, size);  // (corr surface) percent, as the NOTE page
				else
					std::snprintf(out, size, "--");
				return;
			}
			if (k >= EL_FX && k < EL_FX + Canopee::kFxLockCount) {
				fxText(k - EL_FX, v, out, size);
				return;
			}
			if (k >= EL_FOLD && k <= EL_FOLDENV) {  // (lot1512 son, 1)
				fxText(Canopee::kFxFold + k - EL_FOLD, v, out, size);
				return;
			}
			if (k >= EL_SD && k < EL_SD + Canopee::kSendDuckCount) {  // (2026-11-05)
				Canopee::sdText(k - EL_SD, k - EL_SD == 6 && cp ? cp->duckRelOf(v) : v, out, size);  // (corr2 melodie, M12)
				return;
			}
			if (k == EL_SENDC || k == EL_SENDD) {  // (v6)
				std::snprintf(out, size, "%.0f%%", static_cast<double>(v * 100.f));
				return;
			}
			switch (k) {
				case EL_OCTAVE:
				case EL_SEMI: std::snprintf(out, size, "%+d", i); break;
				case EL_DETUNE:
					// The pitch page also offers the native Tune. Show the
					// linked dial beside it only if it moves another engine.
					if (v == -4.f)
						std::snprintf(out, size, "%d", int(cp && cp->otherEngineB(hl) &&
						    kCommon[cp->sound.a[hl].engine].detune >= 0 && kCommon[cp->sound.b[hl].engine].detune >= 0));
					else if (cp && kCommon[cp->sound.a[hl].engine].detune < 0 &&
					    (!cp->otherEngineB(hl) || kCommon[cp->sound.b[hl].engine].detune < 0))
						std::snprintf(out, size, "--");
					else
						core::fmtValue(core::FMT_BIP, 2.f * v - 1.f, out, size);  // (corr surface) percent
					break;
				case EL_EDIT: std::snprintf(out, size, "%s", kSonNames[v >= 0.5f ? 1 : 0]); break;
				case EL_ENGINE: std::snprintf(out, size, "%s", instrumentAt(i).label); break;
				case EL_SOUND:
					if (cp && i >= 0 && i < cp->hostOf(hl, e).presets())
						cp->hostOf(hl, e).presetName(i, out, size);
					else
						std::snprintf(out, size, "--");
					break;
				case EL_ON: onOff(); break;
				case EL_WHEEL: percent(); break;
				case EL_PRESS:
					std::snprintf(out, size, "%s", cp ? cp->hostOf(el, i < 0 ? 0 : (i >= E_COUNT ? E_COUNT - 1 : i)).pressureWhat() : "--");
					break;
				default: std::snprintf(out, size, "%d", i); break;
			}
			return;
		}
		switch (ref - kEditMachine) {
			case EM_LAYERS: std::snprintf(out, size, "%s", kCombineNames[i < 0 ? 0 : (i >= CB_COUNT ? CB_COUNT - 1 : i)]); break;
			case EM_SPLIT: std::snprintf(out, size, "%s%d", theory::noteName(((i % 12) + 12) % 12), i / 12 - 1); break;
			case EM_BALANCE: std::snprintf(out, size, "%+.2f", static_cast<double>(v)); break;
			case EM_ENERGY:
			case EM_SEQGATE:
			case EM_ARPGATE: percent(); break;
			case EM_MORPH: name(Canopee::kMorphNames, Canopee::kMorphTimes); break;
			case EM_RATE: std::snprintf(out, size, "%s", core::kRateNames[core::clampRate(i)]); break;
			case EM_SEQSTEP:
			case EM_ARPRATE: name(kRateNames, kRates); break;
			case EM_SEQPLAY:
			case EM_ARP:
			case EM_ARPLATCH: onOff(); break;
			case EM_ARPMODE: name(kArpModeNames, ARP_MODES); break;
			case EM_LINES: name(kLineKindNames, LN_COUNT); break;
			case EM_STYLE: name(kGenStyleNames, GS_COUNT); break;
			case EM_MUTATE: percent(); break;
			case EM_AUTOSTORE: std::snprintf(out, size, "%s", v >= 0.5f ? "ON" : "OFF"); break;
			case EM_CHNEXT:
				if (i <= 0)
					std::snprintf(out, size, "--");
				else
					std::snprintf(out, size, "%s", session::sceneTag(i - 1));  // (patterns32) "B3"
				break;
			case EM_CHTIMES: std::snprintf(out, size, "x%d", i); break;
			case EM_RACKNRG: name(kRackNrgNames, RN_COUNT); break;
			case EM_NRGOWN: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); break;
			case EM_STRUM: strumText(i, out, size); break;  // (SONS4)
			case EM_MASTER: core::fmtValue(core::FMT_PCT, v, out, size); break;  // (corr2 melodie, M11)
			case EM_S1LINE: name(kUpKindNames, UP_COUNT); break;  // (lot1512 liste)
			case EM_TRIG: name(kTrigNames, TRIG_COUNT); break;  // (2026-12-10) AUTO
			case EM_AUTOEVERY: name(kAutoEveryNames, kAutoEveryCount); break;
			case EM_AUTOCHANCE: percent(); break;
			case EM_AUTOMODE: name(kAutoModeNames, AM_COUNT); break;
			case EM_LEASH: name(core::kLeashNames, core::kLeashSteps); break;  // (2026-12-10)
			case EM_HOMEEVERY: name(core::kHomeEveryNames, core::kHomeEverySteps); break;
			default: std::snprintf(out, size, "%d", i); break;
		}
	}
	/// (lot 7) How many envelopes the panel has behind AMPLI: those of the sound IT shows, maybe not the Push's.
	int panelEnvPages() const {
		const int son = editor.panelElement.load(std::memory_order_relaxed) == kLower ? kLower : kUpper;
		if (son == c.sonEdited())
			return engCount[core::TAB_AMPLI];
		SonScope g(c, son);
		const Host& h = c.hostOf(g.layer(), c.editedEngine(g.layer()));
		const core::DeviceMap& m = h.shownPages();
		if (m.pages != panelEnvOf) {
			panelEnvOf = m.pages;
			panelEnvN = envPageCount(h);
		}
		return panelEnvN;
	}
	/// The page of the panel's editor that shows what the Push shows (its
	/// "follow the Push"): the same tab and sub-page, a page of the engine in a
	/// standard tab = that page on the editor's "+" (which keeps them all).
	int editorPage() const {
		if (!paged())
			return 0;
		// (corr2 onde, O7) the editor's "+" keeps every page of the engine (editorBuild), the Push's no longer
		const int every = 1 + edited().shownPages().count;
		core::TabSet ed = {{kEditBasePages[0], kEditBasePages[1], static_cast<uint8_t>(kEditBasePages[2] + panelEnvPages()), kEditBasePages[3], kEditBasePages[4], kEditBasePages[5],
		                    kEditBasePages[6], static_cast<uint8_t>(every > kMaxEnginePages ? kMaxEnginePages : every)},
		                   "ENGINE"};
		int ns = nativeSub();
		if (ns >= 0)  // (lot 7) an envelope behind AMPLI: there on the editor too
			return tabShown() == core::TAB_AMPLI ? ed.page(core::TAB_AMPLI, subShown()) : ed.page(core::TAB_PLUS, ns);
		if (chainPage())
			return ed.page(core::TAB_PAS, 2);  // PAS 5/5 CHAIN: the panel's PAS 3/3 (2026-11-04)
		if (tabShown() == core::TAB_PAS && subShown() == kPasArp)
			return ed.page(core::TAB_PAS, 1);  // (ultime) PAS 3/6 ARP: the panel's PAS 2/3
		if (tabShown() == core::TAB_PAS && subShown() >= 1)
			return ed.page(core::TAB_PAS, 0);  // PAS CLIP / STEP (2026-11-04): the panel has its own tools of Clip; (ultime) GEN: its Style / Mutate are on the panel's PAS 1/3
		return ed.page(tabShown(), subShown());
	}

	/// Audio thread: what the panel's sequencer draws (SeqShown), copied.
	const theory::Scale* flatsOf = nullptr;  // the mood seqShown.flats is for
	int flatsRoot = -1;
	void publishSeq(const Context& ctx) {
		const std::memory_order r = std::memory_order_relaxed;
		const Seq& q = line();
		for (int i = 0; i < Seq::kSteps; i++)
			seqShown.put(i, q.step[i]);
		seqShown.at.store(q.playing && ctx.running ? q.at : -1, r);
		seqShown.length.store(q.len(), r);
		seqShown.page.store(viewPage(), r);
		seqShown.line.store(lineNow() | (lineArrows() ? 1 | (c.melTwo() ? 2 : 0) | (c.lines.duo() && c.combine() != CB_MORPH ? 4 : 0) : 0) << 2, r);
		seqShown.cursor.store(q.cursor, r);
		seqShown.rate.store(q.rate, r);
		seqShown.gate.store(q.gate, r);
		seqShown.held.store(mode == M_STEP ? heldStep : -1, r);
		seqShown.octave.store(octave, r);
		seqShown.scaleSize.store(ctx.scale ? ctx.scale->size : 7, r);
		if (ctx.scale && (ctx.scale != flatsOf || ctx.root != flatsRoot)) {
			flatsOf = ctx.scale;
			flatsRoot = ctx.root;
			seqShown.flats.store(core::scaleFlats(flatsOf->semis, flatsOf->size, flatsRoot), r);
		}
		seqShown.playing.store(q.playing, r);
		seqShown.record.store(c.seq.record, r);  // Record is the sequence's (the line edited follows it)
		seqShown.running.store(ctx.running, r);
		seqShown.canUndo.store(c.undo.canUndo(), r);
		seqShown.canRedo.store(c.undo.canRedo(), r);
		for (int k = 0; k < Seq::kNotes; k++)
			seqShown.pen[k].store(k < penCount ? pen[k] : -1, r);
		seqShown.serial.store(seqShown.serial.load(r) + 1, r);
#ifdef PUSHRACK_APP
		publishSteps(ctx);
#endif
	}
	/// The name of a lock, for the panel's menu: "U:JUNO CUTOFF", "U JUNO Reso", "L Reverb".
	/// `m`: the machine, when it is known: a host of several instruments under the one it plays.
	static void lockName(int id, char* buf, size_t size, const Canopee* m = nullptr) {
		Canopee::LockTarget t = Canopee::lockTarget(id);
		const char* lay = t.layer == kUpper ? "S1" : "S2";  // 2026-11-04: SON 1 / SON 2 ("U" / "L" before)
		switch (t.kind) {
			case Canopee::LK_NATIVE: {
				const core::ModTable& table = modTable();
				int i = table.findRef(id);
				char own[24];
				if (i >= 0 && m && m->targetName(table.t[i], own, sizeof(own)))
					core::modUpper(table.t[i].prefix, own, buf, size);
				else if (i >= 0)
					table.label(i, buf, size);
				else
					std::snprintf(buf, size, "%s %s #%d", lay, m ? m->infoOn(t.layer, t.engine).tag : kEngines[t.engine].tag, t.index);
				break;
			}
			case Canopee::LK_COMMON: std::snprintf(buf, size, "%s %s %s", lay, m ? m->infoOn(t.layer, t.engine).tag : kEngines[t.engine].tag, kCommonLabels[t.index]); break;
			case Canopee::LK_FX: std::snprintf(buf, size, "%s %s", lay, Canopee::kFxNames[t.index]); break;
			case Canopee::LK_INS: {  // (ultime v2_b) "S1 FIL.CUTOFF"
				int fx, k;
				char name[12];
				core::insertModAt(t.index, fx, k);
				core::insertModName(fx, k, name, sizeof(name));
				std::snprintf(buf, size, "%s %s", lay, name);
				break;
			}
			default: std::snprintf(buf, size, "%s", id == kLockRatch ? "RATCH" : id == kLockVel ? "VEL" : "?"); break;  // (lot 1512, verrous)
		}
	}

	// --- BROWSE --------------------------------------------------------------------------
	void browsePad(int row, int col) {
		if (row >= 6) {
			int cat = (7 - row) * 8 + col;
			if (cat < CAT_COUNT) {
				browseCat = cat;
				browseMachine = -1;
				browseJump = c.library.first(cat);
			}
			return;
		}
		int machines[E_COUNT + 1];
		int n = c.library.machinesIn(browseCat, machines);
		int i = (5 - row) * 8 + col;
		if (i == 0) {
			browseMachine = -1;
			browseJump = c.library.first(browseCat);
		}
		else if (i - 1 < n) {
			browseMachine = machines[i - 1];
			browseJump = c.library.first(browseCat, browseMachine);
		}
	}
	/// The library item `i` loaded (the Browse list). (2026-11-05) `alone`
	/// (Shift + load): a factory sound as the only sound (COMBINE 1 SON, on
	/// SON 1); else it goes to the sound edited, and the display says where.
	/// (v1 coherence) The rule of every machine (the charter, Ultime § 3.2): a
	/// load = the sound alone, into what is edited; Shift = with all it carries
	/// (RACINE, FORET: its line / pattern; CANOPEE: the whole machine, 1 SON).
	// --- (ultime) Browse with "? DICE" first on each page (Canopee.cpp's list): a
	// page of Core's list = the DICE, then seven sounds of the library in order.
	// No place is saved (the patch keeps the sound, not where Browse was).
	static constexpr int kBrowseSounds = 7;
	int browseListCount() const {
		int pages = (c.library.count + kBrowseSounds - 1) / kBrowseSounds;
		return pages * push::kRowButtons;
	}
	/// The library item at place `b` of Core's list: -1 = the DICE, -2 = nothing.
	int browseLibOf(int b) const {
		if (b < 0)
			return -2;
		int k = b % push::kRowButtons;
		if (k == 0)
			return -1;
		int i = (b / push::kRowButtons) * kBrowseSounds + k - 1;
		return i < c.library.count ? i : -2;
	}
	int browseOfLib(int i) const {
		if (i < 0 || i >= c.library.count)
			return -1;
		return (i / kBrowseSounds) * push::kRowButtons + i % kBrowseSounds + 1;
	}
	/// (v6 textures, POLLEN only) Where Browse opens: the sound loaded, else
	/// (POLLEN, a sound that is not GRAINS' or none) the first of GRAINS' sounds,
	/// not the top of CANOPEE's 335. The others of the library a page further.
	int browseHome() const {
		int lib = c.loaded;
		if (variant == VAR_POLLEN && (lib < 0 || lib >= c.library.count || c.library.item[lib].machine != E_GRAINS))
			for (int i = 0; i < c.library.count; i++)
				if (c.library.item[i].machine == E_GRAINS) {
					lib = i;
					break;
				}
		return browseOfLib(lib);
	}
	/// The category the DICE of page `page` draws in: that of its first sound.
	int browsePageCategory(int page) const {
		int i = page * kBrowseSounds;
		return i >= 0 && i < c.library.count ? c.library.item[i].category : -1;
	}
	/// The DICE of page `page`: a sound of its category, any engine (the
	/// replicas' sounds), drawn; -1 = none. Then loaded as any (Shift = alone).
	int browseDice(int page, bool alone) {
		int cat = browsePageCategory(page);
		int n = 0;
		for (int i = 0; i < c.library.count; i++)
			if (c.library.item[i].category == cat && c.library.item[i].machine != kOwnMachine)
				n++;
		if (n <= 0)
			return -1;
		soundSeed ^= soundSeed << 13;
		soundSeed ^= soundSeed >> 17;
		soundSeed ^= soundSeed << 5;
		int pick = static_cast<int>(soundSeed % static_cast<uint32_t>(n));
		for (int i = 0; i < c.library.count; i++)
			if (c.library.item[i].category == cat && c.library.item[i].machine != kOwnMachine && pick-- == 0) {
				loadItem(i, alone);
				guide.say("DICE %s: %s", kCategoryNames[cat], c.infoOfSound(c.library.item[i].machine, c.library.item[i].index).tag);
				return i;
			}
		return -1;
	}
	void loadItem(int i, bool alone = false) {
		if (i < 0 || i >= c.library.count)
			return;
		const LibraryItem& it = c.library.item[i];
		bool said = false;
		if (it.machine == kOwnMachine) {
			if (it.index >= 0 && it.index < kOwnCount) {
				// A factory sound leaves the inserts as they are (a pedal stays plugged).
				core::InsertState keepIns[kLayers] = {c.sound.layer[kUpper].ins, c.sound.layer[kLower].ins};
				c.loadSound(own[it.index], own[it.index].name);
				for (int l = 0; l < kLayers; l++)
					c.sound.layer[l].ins = keepIns[l];
			}
		}
		else if (alone) {
			c.keep("a sound alone");
			c.setCombine(CB_ONE, false);
			c.editSon(0);
			c.loadFactory(c.focus, it.machine, it.index, false);
			soundIndex[c.focus] = it.index;
			handLevel(c.focus);  // (v10)
			guide.say("%s WITH ALL: 1 SOUND (Shift)", c.sound.part[0]);  // (v1 coherence) the charter's word: Shift = with all
			said = true;
		}
		else {
			int son = c.sonEdited();
			c.loadFactory(c.focus, it.machine, it.index);
			soundIndex[c.focus] = it.index;
			handLevel(c.focus);  // (v10)
			if (c.combine() == CB_ONE && son == 1)
				guide.say("> S2 (off: COMBINE)  S1 plays");
			else if (c.combine() != CB_ONE)
				guide.say("> S%d (S%d keeps %s)", son + 1, 2 - son, c.sonInfo(1 - son).tag);
			said = c.combine() != CB_ONE || son == 1;
		}
		c.loaded = i;
		browseCat = it.category;
		// (2026-12-01, GEN = Browse) GEN's style becomes the sound's, said once.
		const int st = itemGenStyle(variant, it);
		if (st >= 0 && st != c.lines.style) {
			c.lines.style = static_cast<uint8_t>(st);
			if (!said)
				guide.say("GEN style: %s", kGenStyleNames[st]);
		}
		engineChanged();
	}

	// --- the row above the pads ---------------------------------------------------------
	void lowerDown(int i, const Context& ctx) {
		// (2026-11-04) Clip too, a step held or not: the tabs. The line edited
		// went to Left / Right, LEN to PAS 1 and Fixed Length + step, a step's
		// settings to the encoders; REST = Delete + step, TIE = a step held + a
		// step further, OCT = the Octave buttons; in STEP REC Delete alone = a
		// rest, Duplicate alone = a tie.
		if (paged() || mode == M_STEP) {
			tabPress(i);
			guide.flash = core::Guide::Flash::None;  // the tabs say it, unhidden
			return;
		}
		// Note and Track (2026-11-03, the owner: "the parameters only in the pages of
		// Device"): the row was dark. (2026-11-05, the charter § live 6) The
		// switches flipped during a song are back on Note's row (and stay in
		// Device: MACHINE 2/2, PAS); Track's row = the two sounds (§ live 10).
		if (mode == M_TRACK) {
			trackRow(i, ctx);
			return;
		}
		switch (i) {
			case PLO_LATCH:
				keepPlay(PK_LATCH, "LATCH");
				latch = !latch;
				if (!latch)
					releaseLatched(ctx);
				say(latch ? "LATCH: on" : "LATCH: off");
				break;
			case PLO_LAYOUT:
				keepPlay(PK_LAYOUT, "LAYOUT");
				layout = (layout + 1) % layoutCount();
				guide.say("LAYOUT: %s", kLayoutNames[layout]);
				break;
			case PLO_VOICING:
				keepPlay(PK_VOICING, "VOICING");
				voicing = (voicing + 1) % V_COUNT;
				guide.say("VOICING: %s", kVoicingNames[voicing]);
				break;
			case PLO_FLAVOR:
				keepPlay(PK_FLAVOR, "FLAVOUR");
				flavor = (flavor + (ctx.shift ? 7 : 1)) & 7;  // Shift: the one before
				guide.say("FLAVOUR 1-finger: %s", theory::flavorName(kAllFlavors[flavor & 7]));
				break;
			case PLO_LEAD:
				keepPlay(PK_LEAD, "VOICE LEADING");
				lead = !lead;
				say(lead ? "VOICE LEADING: on" : "VOICE LEADING: off");
				break;
			case PLO_ARP:
				c.keep("arpeggiator");
				c.setArp(!c.arp.on);
				say(c.arp.on ? "ARP: on (SEQ 2)" : "ARP: off");
				break;
			case PLO_SEQ:
				keepPlay(PK_SEQ, "sequence");
				seqToggle();
				break;
			case PLO_FILL:
				fillByRow = true;
				fillUpdate();
				break;
			default: break;
		}
	}
	/// (2026-11-05, the charter § live 10) Track's row: button 1 = SON 1, 2 =
	/// SON 2. Tap = the sound edited (In / Out); Shift + it, or Mute held + it
	/// = muted / back; Solo held + it = soloed / none.
	void trackRow(int i, const Context& ctx) {
		if (i >= kLayers)
			return;
		int son = i;
		if (soloHeld) {
			toggleSolo(son);  // (fix4) on the bar, as the mutes
			return;
		}
		if (ctx.shift || muteHeld) {
			toggleMute(son);
			return;
		}
		editSon(son, false);
	}
	// (jeu, 25/12) The settings of playing: an Undo gives one back only when its own
	// gesture is the one taken back (Undo after a GEN moves no mute). In MACHINE 2/2's order.
	enum PlayKind { PK_NONE, PK_LATCH, PK_LAYOUT, PK_VOICING, PK_FLAVOR, PK_LEAD, PK_RACKNRG, PK_ENERGY, PK_MASTER, PK_ARPLINK, PK_WHEEL, PK_MUTE = PK_WHEEL + kLayers, PK_SEQ = PK_MUTE + kLayers, PK_MORPH, PK_DENSITY, PK_SRC, PK_KEEP, PK_NATIVE, PK_ENGINES, PK_TARGET };  // WHEEL, MUTE: + the layer
	void keepPlay(int kind, const char* what) {
		c.playNext = kind;
		c.keep(what);
	}
	/// What encoder `i` of the page shown turns, of them.
	int playKindOf(int i) const {
		switch (pageTab()) {
			case core::TAB_SOURCE: return i == 4 && !c.editSnap(c.focus) ? PK_MUTE + c.focus : PK_NONE;
			case core::TAB_MACHINE:
				if (subShown() == 1)
					return i >= 1 ? PK_LATCH + i - 1 : PK_NONE;
				if (subShown() == 0 && i == 4) return PK_MORPH;
				return subShown() == 0 && i == 0 && c.masterOut ? PK_MASTER : PK_NONE;
			case core::TAB_MOD: return i == 1 && edited().wheelName() ? PK_WHEEL + c.focus : PK_NONE;
			case core::TAB_PAS:
				if (subShown() == kPasGen && i >= 1 && i <= 6) return PK_DENSITY + i - 1;
				return i == 6 && subShown() == kPasArp ? PK_ARPLINK : PK_NONE;
			default: return PK_NONE;
		}
	}
	/// The engine layer `l` edits: its lever or its wheel (JUNO's LFO Lev is no param of a sound).
	Host& wheelHost(int l) const { return *c.layer[l].host[c.editedEngine(l)]; }
	float playValue(int k) const {
		switch (k) {
			case PK_NONE: return 0.f;
			case PK_LATCH: return latch;
			case PK_LAYOUT: return static_cast<float>(layout);
			case PK_VOICING: return static_cast<float>(voicing);
			case PK_FLAVOR: return static_cast<float>(flavor);
			case PK_LEAD: return lead;
			case PK_RACKNRG: return static_cast<float>(c.rackNrg);
			case PK_ENERGY: return c.energyOwn;
			case PK_MASTER: return c.master;
			case PK_ARPLINK: return c.arpLink;
			case PK_MORPH: return c.morphTarget;
			case PK_DENSITY: return genDensity;
			case PK_SRC: return genSoundSrc;
			case PK_KEEP: return genKeep;
			case PK_NATIVE: return genNative;
			case PK_ENGINES: return genEngines;
			case PK_TARGET: return genTarget;
			case PK_SEQ: return seqPend;  // its on / off is in the state itself
			case PK_WHEEL: case PK_WHEEL + 1: return wheelHost(k - PK_WHEEL).wheelGet();
			default: {
				const int l = k - PK_MUTE;  // as asked, when it waits for the bar
				return l < 0 || l >= kLayers ? 0.f : mutePend[l] >= 0 ? mutePend[l] : c.mute[l];
			}
		}
	}
	void playBack(int k, float v) {
		const int n = static_cast<int>(std::lround(v));
		switch (k) {
			case PK_NONE: break;
			case PK_LATCH: latch = n != 0; break;  // the caller lets the notes go
			case PK_LAYOUT: layout = n; break;
			case PK_VOICING: voicing = n; break;
			case PK_FLAVOR: flavor = n; break;
			case PK_LEAD: lead = n != 0; break;
			case PK_RACKNRG: c.rackNrg = n; break;
			case PK_ENERGY: c.energyOwn = v; break;
			case PK_MASTER: c.master = v; break;
			case PK_ARPLINK: c.arpLink = n != 0; break;
			case PK_MORPH: c.morphTarget = v; break;
			case PK_DENSITY: genDensity = v; break;
			case PK_SRC: genSoundSrc = n; break;
			case PK_KEEP: genKeep = n; break;
			case PK_NATIVE: genNative = v; break;
			case PK_ENGINES: genEngines = n; break;
			case PK_TARGET: genTarget = n; break;
			case PK_SEQ: seqPend = n != 0; break;
			case PK_WHEEL: case PK_WHEEL + 1:
				c.locksAside();
				wheelHost(k - PK_WHEEL).wheelSet(v);
				c.sync(k - PK_WHEEL);
				c.locksBack();
				break;
			default: {
				const int l = k - PK_MUTE;
				if (l < 0 || l >= kLayers)
					break;
				const bool on = n != 0;
				if (muteBar && runningNow)  // on the bar, as it went
					mutePend[l] = on == c.mute[l] ? -1 : (on ? 1 : 0);
				else {
					mutePend[l] = -1;
					c.setMute(l, on);
				}
			}
		}
	}
	/// SON `son` muted or back (Track: its pad of row 1, its row button with
	/// Shift or Mute held; SOURCE, On; the panel).
	void toggleMute(int son, bool kept = false) {  // `kept`: the turn has its entry of Undo
		if (son == 1 && c.combine() == CB_MORPH) {
			say("MORPH: S2 plays in S1's layer");
			return;
		}
		if (son == 1 && c.combine() == CB_ONE) {
			say("1 SOUND: SOUND 2 is off (COMBINE)");
			return;
		}
		int l = c.sonLayer(son);
		if (!kept)
			keepPlay(PK_MUTE + l, "mute");
		// (r2, jeu.md J5) muteBar (a new CANOPEE) and the clock running: on the
		// bar, as FORET's and Core's; the same gesture again takes it back.
		if (muteBar && runningNow) {
			if (mutePend[l] >= 0) {
				mutePend[l] = -1;
				guide.say("%s: mute taken back", kSonNames[son]);
			}
			else {
				mutePend[l] = c.mute[l] ? 0 : 1;
				guide.say("%s %s", kSonNames[son], c.mute[l] ? "back on the bar" : "MUTED on the bar");
			}
			return;
		}
		mutePend[l] = -1;
		c.setMute(l, !c.mute[l]);
		guide.say("%s %s", kSonNames[son], c.mute[l] ? "MUTED" : "back");
	}
	/// (fix4) A solo asked (Track: its pad of row 2, Solo held + its row button):
	/// with muteBar and the clock running it lands on the bar too, as the
	/// mutes, FORET's and ROSEE's solos (it used to be at once while the mute
	/// waited for the bar). The same gesture again takes it back.
	void toggleSolo(int son) {
		if (son == 1 && c.combine() == CB_MORPH) {
			say("MORPH: S2 plays in S1's layer");
			return;
		}
		int l = c.sonLayer(son);
		if (son == 1 && c.combine() == CB_ONE && c.solo != l) {
			say("1 SOUND: SOUND 2 is off (COMBINE)");
			return;
		}
		int want = c.solo == l ? -1 : l;
		if (muteBar && runningNow) {
			if (soloPend != kNoSoloPend && soloPend == want) {
				soloPend = kNoSoloPend;
				guide.say("%s: solo taken back", kSonNames[son]);
			}
			else {
				soloPend = want;
				guide.say(want >= 0 ? "SOLO %s on the bar" : "SOLO off on the bar", kSonNames[son]);
			}
			return;
		}
		soloPend = kNoSoloPend;
		c.setSolo(want);
		guide.say(c.solo >= 0 ? "SOLO %s" : "SOLO off", kSonNames[son]);
	}
	static constexpr int kNoSoloPend = -2;
	int soloPend = kNoSoloPend;  // (fix4) a solo waiting for the bar: -2 none, -1 off, 0 / 1 the layer
	bool mutesWait() const { return mutePend[0] >= 0 || mutePend[1] >= 0 || soloPend != kNoSoloPend || seqPend; }
	/// (r2, the charter) PAS 2/6 GEN with keepRow (a new CANOPEE): row 8 of the
	/// pads is KEEP; a patch of before keeps its steps / keys there.
	bool keepPage() const { return keepRow && paged() && pageTab() == core::TAB_PAS && subShown() == kPasGen; }
	/// Pad 1 = the sound kept, pad 2 = the chords kept (one or the other: genKeep).
	void keepPad(int col) {
		if (col > 1)
			return;
		int k = col == 0 ? GK_SOUND : GK_CHORDS;
		keepPlay(PK_KEEP, "GEN Keep");
		genKeep = genKeep == k ? GK_OFF : k;
		guide.say("KEEP %s %s: GEN keeps", col == 0 ? "SOUND" : "CHORDS", genKeep == k ? "on" : "off");
	}
	/// (r2, J5) The mutes asked for the bar land (the bar line, or the clock stopped).
	void landMutes() {
		for (int l = 0; l < kLayers; l++)
			if (mutePend[l] >= 0) {
				c.setMute(l, mutePend[l] != 0);
				mutePend[l] = -1;
			}
		if (soloPend != kNoSoloPend) {
			c.setSolo(soloPend);
			soloPend = kNoSoloPend;
		}
		if (seqPend) {  // (v6) SEQ lands on the bar too
			seqPend = false;
			seqFlip();
		}
	}
	/// (v6, final reanalysis) SEQ cut the line in the middle of the bar while the
	/// mutes wait for it: with muteBar (a new CANOPEE) and the clock running it
	/// lands on the bar too; the same gesture again takes it back. Not saved.
	bool seqPend = false;
	/// (v10) The state of the sequence as asked: playing, or about to on the bar.
	bool seqAsked() const { return c.seq.playing != seqPend; }
	bool seqWritten() const {
		for (int i = 0; i < Seq::kSteps; i++)
			if (c.seq.used(i))
				return true;
		return false;
	}
	void seqToggle() {
		if (muteBar && runningNow) {
			seqPend = !seqPend;
			if (seqPend)
				guide.say(c.seq.playing ? "SEQUENCE: off on the bar" : "SEQUENCE: plays on the bar");
			else
				say("SEQUENCE: taken back");
			return;
		}
		seqPend = false;
		seqFlip();
	}
	void seqFlip() {
		c.seq.playing = !c.seq.playing;
		if (!c.seq.playing)
			c.seq.stop(c);
		say(c.seq.playing ? "SEQUENCE: plays (with Play)" : "SEQUENCE: off (SEQ again: back)");
	}

	// --- encoders --------------------------------------------------------------------------
	/// An edit of the sound: the locks playing set aside, so the snapshot gets
	/// the turn and not a lock's value; synced; the locks back.
	template <typename F>
	void soundEdit(F&& f) {
		c.locksAside();
		f();
		finishDial(c.focus);
	}
	void commonEncoder(int slot, int delta, bool fine) {
		if (lfSlot(c.focus, slot) >= 0) {  // (lot 7) in Note too, as on FILTRE
			lfTurn(c.focus, lfSlot(c.focus, slot), delta, fine);
			return;
		}
		if (!commonMapped(engine(), slot))
			return;
		c.commonHand(c.focus, engine(), slot);
		if (commonLive(engine(), slot)) {  // (lot 7)
			bool moved = false;
			soundEdit([&] { moved = c.liveMove(c.focus, slot, 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), true); });
			if (!moved)
				guide.say("%s: %s", kCommonLabels[slot], liveNothing(engine(), slot));
			return;
		}
		const Slot& targets = kCommon[engine()].slot[slot];
		const int lead = targets.t[0].param;
		const Host& h = edited();
		float step = 0.02f * delta * (fine ? 0.1f : 1.f);
		const float span = h.hi[lead] - h.lo[lead];
		if (h.stepped(lead) && span > 0.f && std::fabs(step) * span < 1.f)
			step = (delta > 0 ? 1.f : -1.f) / span;
		commonSet(c.focus, slot, commonShown(c.focus, slot) + step);
		// (crash test, 17/11) Env Amt on a filter already open at its top has
		// nothing to move (Prophet-5 sound 1: 230 > 233 Hz over the whole travel):
		// the screen says so instead of an encoder that seems dead.
		if (slot == C_ENVAMT && kCommon[engine()].slot[C_CUTOFF].count > 0) {
			const Host& h = edited();
			const Slot& cs = kCommon[h.engine].slot[C_CUTOFF];
			float n = h.norm(cs.t[0].param);
			if ((cs.t[0].invert ? 1.f - n : n) > 0.92f)
				guide.say("ENV AMT: lower Cutoff to hear it");
		}
		if (const char* why = commonIdle(slot))  // (lot 26)
			guide.say("%s: no effect, %s", kCommonLabels[slot], why);
	}
	/// (lot 26) Why the common control `slot` moves nothing in the sound edited; nullptr = it does.
	const char* commonIdle(int slot) const {
		const Host& h = edited();
		const Slot& s = kCommon[h.engine].slot[slot];
		if (s.count == 0)
			return nullptr;
		if (slot == C_DECAY && commonAdded(h.engine, C_SUSTAIN) && h.get(kEnvId + ENV_SUSTAIN) < 0.995f)
			return nullptr;  // (29/12) the time the sound takes to fall to the added Sustain, whatever it is in the engine
		if (slot != C_DECAY || commonLive(h.engine, slot) || h.engine == E_DX7 || h.engine == E_BOWED || h.engine == E_ORGAN || h.engine == E_FARFISA ||
		    (commonAdded(h.engine, C_SUSTAIN) && !commonAdded(h.engine, C_DECAY)))
			return idleWhy(h, s.t[0].param);
		const Slot& sus = kCommon[h.engine].slot[C_SUSTAIN];
		for (int k = 0; k < sus.count; k++)
			if (h.norm(sus.t[k].param) < 0.995f)
				return nullptr;
		return sus.count > 0 ? "Sustain is at the top" : nullptr;
	}
	static void nudgeF(float& v, float lo, float hi, int delta, bool fine) {
		v += (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		v = v < lo ? lo : (v > hi ? hi : v);
	}
	static void nudgeI(int& v, int lo, int hi, int delta) { v = machine::nudgeStepped(v, delta, lo, hi); }
	void fxTurn(int l, int k, int delta, bool fine) {
		float lo, hi;
		bool st;
		Canopee::fxRange(k, lo, hi, st);
		LayerSettings& L = c.sound.layer[l];
		float v = Canopee::fxGet(L, k);
		if (st)
			v += delta > 0 ? 1.f : -1.f;
		else
			v += (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		Canopee::fxSet(L, k, v);
		c.glideHandFx(l, k);  // (corr3) a scene gliding in: the hand has it
	}
	/// The lock encoder `i` of the page shown writes (a step held), -1 = none here.
	int lockIdOf(int i) const {
		int l = c.focus, e = engine();
		if (c.editsLower())
			return -1;  // LOWER's own line: the locks are the sequence's
		switch (pageTab()) {
			case core::TAB_SOURCE: {
				int d = kCommon[c.sound.a[l].engine].detune;
				return i == 7 && d >= 0 ? Canopee::nativeLock(l, c.sound.a[l].engine, d) : -1;
			}
			case core::TAB_FILTRE:
				if (filtreFx(i) >= 0)  // (lot2012 filtres2) the layer's filter
					return Canopee::fxLock(l, filtreFx(i));
				return i < 3 && commonMapped(e, C_CUTOFF + i) ? Canopee::commonLock(l, e, C_CUTOFF + i) : -1;
			case core::TAB_AMPLI:
				if (i < 4)
					return commonMapped(e, C_ATTACK + i) ? Canopee::commonLock(l, e, C_ATTACK + i) : -1;
				return Canopee::fxLock(l, i == 4 ? 8 : i == 5 ? Canopee::kFxInsDose : i == 6 ? Canopee::kFxPan : Canopee::kFxFine);  // (2026-11-05) Pan, Fine
			case core::TAB_FX:
				if (insPage())  // INSERT, encoder 2: MIX = the dose of the insert
					return insSub() == 0 && i == 1 ? Canopee::fxLock(l, Canopee::kFxInsDose) : insPlaceRef(i);  // (ultime v2_b) + its main settings
				return fxAt(i) >= 0 ? Canopee::fxLock(l, fxAt(i)) : -1;
			case core::TAB_MOD: return subShown() == 0 && i == 0 && commonMapped(e, C_LFO) ? Canopee::commonLock(l, e, C_LFO) : -1;
			case core::TAB_MACHINE: return subShown() == 0 && (i == 7 || (i == 0 && !c.masterOut)) ? Canopee::fxLock(l, 8) : -1;  // (corr surface) 1 = Master = 8; (corr2 melodie, M11) the output: no lock
			case core::TAB_PLUS: {
				int p = nativeParam(i);
				return p >= 0 && edited().sound(p) && ondeLockable(e, p) ? Canopee::nativeLock(l, e, p) : -1;  // (corr2 onde)
			}
			default: return -1;
		}
	}
	/// (ultime v2_b) On INSERT / INSERT 2: a main setting of the effect chosen
	/// (core/InsertMod.hpp) under encoder `i`, as the lock id / MOD ref of the
	/// layer edited (Canopee::insLock), -1 = none (the effect, MIX, POSITION, a
	/// setting that is not one of its five).
	int insPlaceRef(int i) const {
		const core::InsertState& s = c.sound.layer[c.focus].ins;
		int slot = core::insertSlotOf(s, insSub(), i);
		int n = slot >= 0 ? core::insertModPlace(s.fx, slot) : -1;
		return n >= 0 ? Canopee::insLock(c.focus, n) : -1;
	}
	/// The param of the engine encoder `i` turns on the "+" page shown, -1 = none.
	int nativeParam(int i) const {
		int sub = nativeSub();
		if (sub < 0)
			return -1;
		if (sub == 0)
			return edited().firstParam(i);
		int id = edited().shownPages().target(sub, i);
		return id >= 0 ? edited().pageParam(id) : -1;
	}
	// --- (lot 1512, verrous) a condition by lock ------------------------------------------
	/// The name of lock `id` in eight characters (RATCH, VEL, a setting).
	void lockShort(int id, char* buf, size_t size) const {
		if (id == kLockRatch || id == kLockVel) {
			std::snprintf(buf, size, "%s", id == kLockRatch ? "RATCH" : "VEL");
			return;
		}
		char n[32];
		lockName(id, n, sizeof(n), &c);
		std::snprintf(buf, size, "%.8s", n);
	}
	/// Fixed Length held + the step held + the encoder of setting `id`: the
	/// condition of its lock (the list of COND). No lock of it: nothing.
	void lockCondTurn(int id, int delta) {
		Seq::Step& s = line().step[heldStep];
		const int l = s.locks.find(id);
		char n[16];
		lockShort(id, n, sizeof(n));
		if (l < 0) {
			guide.say("%.8s: no lock (turn first)", n);
			return;
		}
		stepEdited = true;
		c.keepGesture(990, "condition of a lock");
		const int to = s.locks.cond[l] + (delta > 0 ? 1 : -1);
		s.locks.cond[l] = static_cast<uint8_t>(to < 0 ? 0 : (to >= kConds ? kConds - 1 : to));
		guide.say("STEP %d %.8s: %s", heldStep + 1, n, kCondNames[s.locks.cond[l]]);
	}
	/// Fixed Length held + the step held + VEL / RATCH: the step's velocity /
	/// ratchet as a lock with a condition (out of always: the step's own moves into
	/// the lock, the step back to 100 / x1; back to always: the step's own again).
	void attrCondTurn(int attr, int delta) {
		if (attr != core::SA_VEL && attr != core::SA_RATCH) {
			guide.say("FixLen+enc: VEL RATCH, a lock");
			return;
		}
		Seq::Step& s = line().step[heldStep];
		const bool ratch = attr == core::SA_RATCH;
		const int id = ratch ? kLockRatch : kLockVel;
		int l = s.locks.find(id);
		const int now = l >= 0 ? s.locks.cond[l] : 0;
		int to = now + (delta > 0 ? 1 : -1);
		to = to < 0 ? 0 : (to >= kConds ? kConds - 1 : to);
		if (to == now)
			return;
		stepEdited = true;
		c.keepGesture(990, "condition of a lock");
		if (to == 0) {
			const int b = pseudoByte(s.locks.value[l]);
			if (ratch)
				s.ratch = static_cast<uint8_t>(b < 1 ? 1 : (b > Seq::kRatchMax ? Seq::kRatchMax : b));
			else
				s.vel = static_cast<uint8_t>(b < 1 ? 1 : (b > 127 ? 127 : b));
			s.locks.remove(id);
		}
		else {
			if (l < 0) {
				if (!s.locks.set(id, static_cast<float>(ratch ? s.ratch : s.vel) / 255.f)) {
					say("LOCKS: eight on this step already");
					return;
				}
				l = s.locks.find(id);
				if (ratch)
					s.ratch = 1;
				else
					s.vel = 100;
			}
			s.locks.cond[l] = static_cast<uint8_t>(to);
		}
		char t[16];
		pseudoText(s, id, t, sizeof(t));
		guide.say("STEP %d %s: %s", heldStep + 1, ratch ? "RATCH" : "VEL", t[0] ? t : "always");
	}
	/// A pseudo lock as the display says it: "x4 2:2", "v127 4:4" ("" = none).
	static void pseudoText(const Seq::Step& s, int id, char* out, size_t size) {
		const int l = s.locks.find(id);
		if (l < 0) {
			out[0] = 0;
			return;
		}
		std::snprintf(out, size, "%s%d %s", id == kLockRatch ? "x" : "v", pseudoByte(s.locks.value[l]), kCondNames[s.locks.cond[l] < kConds ? s.locks.cond[l] : 0]);
	}
	/// The lock encoder `i` reaches with the step held (-1: none).
	int encoderLock(int i) const {
		if (!paged() || stepPage())
			return i == core::SA_VEL ? kLockVel : i == core::SA_RATCH ? kLockRatch : -1;
		if (clipPage() || chainPage() || cvPage())
			return -1;
		return stepDial(line().step[heldStep].locks, lockIdOf(i));
	}
	/// Line 4 with the step held: under an encoder whose lock has a condition,
	/// that condition ("1:2"; RATCH / VEL: "x4 2:2"); Fixed Length held: every
	/// lock's (always too), the encoders then turn them.
	void condBottom(core::Canvas& cv) const {
		if (mode != M_STEP || heldStep < 0)
			return;
		const Seq::Step& s = line().step[heldStep];
		if (!s.locks.anyCond() && !fixedHeld)
			return;
		for (int e = 0; e < push::kEncoders; e++) {
			const int id = encoderLock(e);
			const int l = id >= 0 ? s.locks.find(id) : -1;
			if (l < 0 || (!s.locks.cond[l] && !fixedHeld))
				continue;
			char t[16];
			if (pseudoLock(id))
				pseudoText(s, id, t, sizeof(t));
			else
				std::snprintf(t, sizeof(t), "%s", s.locks.cond[l] ? kCondNames[s.locks.cond[l] < kConds ? s.locks.cond[l] : 0] : "-");
			t[push::kDisplayColumnWidth] = 0;
			cv.setBottomColumn(e, t);
		}
	}
	/// A lock of `id` on the step held, turned from where it is (Delete: off).
	void lockTurn(int id, int delta, bool fine) {
		Seq::Step& s = line().step[heldStep];
		stepEdited = true;
		if (deleteHeld) {
			if (s.locks.has(id)) {
				c.keep("lock off a step");
				s.locks.remove(id);
				guide.say("STEP %d: unlocked", heldStep + 1);
			}
			return;
		}
		float v = s.locks.has(id) ? c.stepPlayed(id, s.locks.get(id, 0.f)) : c.lockStart(id);
		float step = (fine ? 0.002f : 0.02f) * static_cast<float>(delta);
		Canopee::LockTarget t = Canopee::lockTarget(id);
		if (t.kind == Canopee::LK_NATIVE) {
			const Host& h = c.hostOf(t.layer, t.engine);
			if (h.grown(t.index))  // (moteurs 5) entry after entry
				step = h.lockNorm(t.index, std::fmax(h.lo[t.index], std::fmin(h.hi[t.index], h.lockValue(t.index, v) + (delta > 0 ? 1.f : -1.f)))) - v;
			else if (h.stepped(t.index) && h.hi[t.index] > h.lo[t.index])
				step = (delta > 0 ? 1.f : -1.f) / (h.hi[t.index] - h.lo[t.index]);
		}
		else if (t.kind == Canopee::LK_FX) {
			float lo, hi;
			bool st;
			Canopee::fxRange(t.index, lo, hi, st);
			if (st)
				step = (delta > 0 ? 1.f : -1.f) / (hi - lo);
			if (t.index == Canopee::kFxLfModel) {  // (corrfiltres) model after model
				LayerSettings tmp;
				Canopee::fxSetNorm(tmp, t.index, v);
				tmp.lfModel = static_cast<float>(core::ownFilterTurn(core::ownFilterModel(tmp.lfModel), delta, fine));  // (familles)
				step = Canopee::fxNorm(tmp, t.index) - v;
			}
		}
		else if (t.kind == Canopee::LK_INS) {  // (ultime v2_b) a switch of the insert: a position a turn
			int fx, k;
			core::insertModAt(t.index, fx, k);
			float lo, hi;
			bool st;
			core::insertModRange(c.sound.layer[t.layer].ins, fx, k, lo, hi, st);
			if (st && hi > lo)
				step = (delta > 0 ? 1.f : -1.f) / (hi - lo);
		}
		if (!s.locks.set(id, c.stepStored(id, v + step)))
			say("LOCKS: eight on this step already");
	}
	void encoder(int i, int delta, const Context& ctx, const push::PushEvent& e) {
		if (i < 0 || i >= push::kEncoders)
			return;
		bool fine = ctx.shift;
		// (2026-11-05, the charter § live 3) A scene held: encoder 1 = Next,
		// 2 = Times of its chain (it is neither recalled nor stored then).
		if (int held = sceneHeldNow(); held >= 0 && i < 2 && !deleteHeld && !duplicateHeld) {
			sceneActed[held] = true;
			sceneChained[held] = true;
			chainTurnOf(held, i, delta, 2000 + held * 8 + i);
			return;
		}
		if (browseOpen && (i == 1 || i == 2)) {
			// The list: encoder 2 the category, 3 the machine in it.
			if (i == 1) {
				nudgeI(browseCat, 0, CAT_COUNT - 1, delta);
				browseMachine = -1;
				browseJump = c.library.first(browseCat);
			}
			else {
				int machines[E_COUNT + 1];
				int n = c.library.machinesIn(browseCat, machines);
				int at = -1;
				for (int k = 0; k < n; k++)
					if (machines[k] == browseMachine)
						at = k;
				at = machine::nudgeStepped(at, delta, -1, n - 1);
				browseMachine = at < 0 ? -1 : machines[at];
				browseJump = c.library.first(browseCat, browseMachine);
			}
			return;
		}
		// Device > MOD 2/3 CV IN, 3/3 CV OUT: the targets, the amounts, the sources.
		if (cvPage()) {
			modEncoder(i, delta, ctx);
			return;
		}
		// (lot 1412) MOD held on a page of ONDE: a link of its own matrix (the
		// source of the gesture to that setting), not a route of the rack.
		if (c.mod.gesture() && engine() == E_ONDE && ondeGesture(i, delta, fine))
			return;
		// A LEARN pad tapped: the first control turned, in any tab or mode, is
		// the target; its value does not move.
		if (c.mod.learning >= 0) {
			int ref = modRefOf(i);
			if (c.mod.learnWants(modTable(), ref)) {
				char msg[48];
				keepModSlot(c.mod.learning);
				c.mod.learnTurn(modTable(), ref);
				c.mod.assignedText(c.mod.lastLearned, modTable(), msg, sizeof(msg));
				say(msg);
				return;
			}
		}
		// A finger on a LIVE encoder + Device: the control turned takes its place.
		if (c.liveSet.learning >= 0 && paged() && liveLearn(modRefOf(i)))
			return;
		if (paged()) {
			// (2026-11-04) PAS 3/4 CLIP: the row of Clip; PAS 4/4 STEP: the
			// attributes of the step held, as in Clip (not locks).
			if (clipPage()) {
				clipTurn(i, delta, ctx);
				return;
			}
			if (chainPage()) {  // (2026-11-04) PAS 5/5 CHAIN
				if (i >= 4)
					autoTurn(i - 4, delta);  // (2026-12-10) AUTO: Trig Every Chance Mode
				else if (i >= 2)
					leashTurn(i - 2, delta);  // (2026-12-10) the leash of DRIFT: Leash Home
				else
					chainTurn(i, delta);
				return;
			}
			if (stepPage()) {
				if (mode == M_STEP && heldStep >= 0)
					heldAttrTurn(i, delta, ctx);
				else
					say("SEQ STEP: hold a step (Clip)");
				return;
			}
			// A step held (the pads of Clip): the lock of that control on it.
			if (mode == M_STEP && heldStep >= 0) {
				if (viewTurned(i)) {  // (lot 7) the operator, the envelope to lock is chosen there too
					pageTurn(i, delta, fine, ctx, e);
					return;
				}
				int id = stepDial(line().step[heldStep].locks, lockIdOf(i));
				if (id < 0) {
					say(c.editsLower() ? "no lock on S2's line (seq only)" : "no lock (a setting of the machine)");
					return;
				}
				if (fixedHeld) {  // (lot 1512, verrous) Fixed Length held: its condition
					lockCondTurn(id, delta);
					return;
				}
				c.keepGesture(500 + i, "lock of a step");
				lockTurn(id, delta, fine);
				return;
			}
			if (insPage()) {
				insertEncoder(i, delta, fine);
				return;
			}
			if (ondeMatrixDelete(i))  // (inserts6)
				return;
			c.playNext = playKindOf(i);
			if (!(pageTab() == core::TAB_SOURCE && i == 2) && !viewTurned(i))  // (2026-11-05) Engine: its own entry, as it loads; (lot 7) a view: none
				c.keepGesture(1000 + 8 * devPage + i, "a control");
			pageTurn(i, delta, fine, ctx, e);
			return;
		}
		switch (mode) {
			case M_PLAY:
				liveEncoder(i, delta, fine, ctx);  // the LIVE page (its own by default)
				break;
			case M_TRACK:
				trackTurn(i, delta, ctx.shift);
				break;
			case M_STEP:
				if (heldStep >= 0) {
					heldAttrTurn(i, delta, ctx);
					return;
				}
				c.keepGesture(300 + i, "notes of the steps");
				moveStep(noteStep(i), delta, ctx.shift, ctx);
				break;
			default: break;
		}
	}
	/// (2026-11-05) Track = the table of the two sounds: Level S1, Level S2,
	/// Balance, Pan S1, Pan S2, Oct S1, Oct S2, Fine S2; Shift: Rev S1, Rev S2,
	/// Fine S1, Echo S1, Echo S2, Cho S1, Cho S2, Fine S2. SON 2 of a MORPH has
	/// SON 1's (its encoders do nothing), the balance only between two sounds.
	/// Encoder `i`: the layer (-1 = none) and the setting (kFx*, or -2 Octave, -3 Balance).
	void trackControl(int i, bool shift, int& son, int& k) const {
		static const int kSon[8] = {0, 1, -1, 0, 1, 0, 1, 1};
		static const int kPlain[8] = {8, 8, -3, Canopee::kFxPan, Canopee::kFxPan, -2, -2, Canopee::kFxFine};
		static const int kSonS[8] = {0, 1, 0, 0, 1, 0, 1, 1};
		static const int kShift[8] = {5, 5, Canopee::kFxFine, 2, 2, 0, 0, Canopee::kFxFine};
		son = shift ? kSonS[i & 7] : kSon[i & 7];
		k = shift ? kShift[i & 7] : kPlain[i & 7];
	}
	void trackTurn(int i, int delta, bool shift) {
		int son, k;
		trackControl(i, shift, son, k);
		c.keepGesture(200 + i + (shift ? 8 : 0), "the console");
		if (k == -3) {
			if (c.combine() == CB_MORPH || c.combine() == CB_ONE) {
				say(c.combine() == CB_ONE ? "BALANCE: one sound (COMBINE)" : "BALANCE: MORPH = the strip");
				return;
			}
			nudgeF(c.sound.balance, -1.f, 1.f, delta, false);
			return;
		}
		if (son == 1 && c.combine() == CB_MORPH) {
			say("MORPH: SOUND 2 has SOUND 1's");
			return;
		}
		int l = c.sonLayer(son);
		if (k == -2)
			nudgeI(c.sound.layer[l].octave, -3, 3, delta);
		else
			fxTurn(l, k, delta, false);
	}
	/// The attributes of the step held: NOTE VEL LENGTH PROB COND MICRO RATCH
	/// SLIDE (Clip, and PAS 4/4 STEP since 2026-11-04).
	void heldAttrTurn(int i, int delta, const Context& ctx) {
		if (fixedHeld) {  // (lot 1512, verrous) Fixed Length held: VEL / RATCH as a lock with a condition
			attrCondTurn(i, delta);
			return;
		}
		c.keepGesture(400 + i, "step settings");
		Seq::Step& s = line().step[heldStep];
		stepEdited = true;
		if (i == core::SA_NOTE) {
			moveStep(heldStep, delta, ctx.shift, ctx);
			return;
		}
		core::StepAttrs a = attrsOf(s);
		if (core::attrTurn(i, delta, ctx.shift, a, stepLimits()))
			attrsInto(a, s);
	}
	/// PAS 3/4 CLIP (2026-11-04): the old row of Clip on the encoders. LINE =
	/// PAGE < > (a line per layer: UPPER's, LOWER's), LEN = LEN - + (Shift: 16
	/// a detent), REST / TIE = a rest / a tie a detent right in step record,
	/// OCT = OCT - +.
	void clipTurn(int i, int delta, const Context& ctx) {
		int n = delta < 0 ? -delta : delta;
		n = n > 8 ? 8 : n;
		bool up = delta > 0;
		switch (i) {
			case 0:
				if (c.lines.duo() || c.melTwo() || stepPages() > 1)  // (2026-11-19, MIX) or the pages of 32 steps
					stepRow(up ? core::ROW_PAGE_NEXT : core::ROW_PAGE_BACK, ctx);
				else
					say("LINE: one sequence (SEQ 1, Lines)");
				break;
			case 1: {
				Seq& q = line();
				int len = q.length + delta * (ctx.shift ? 16 : 1);
				len = len < 1 ? 1 : (len > Seq::kSteps ? Seq::kSteps : len);
				if (len == q.length)
					break;
				c.keepGesture(1000 + 8 * devPage + i, "length of the sequence");
				q.length = len;
				if (q.cursor >= len)
					q.cursor = len - 1;
				guide.say("LENGTH: %d = %s", len, core::barsWord(len, c.rateClock.rate, q.stepTicks()).t);
				break;
			}
			case 2:
			case 3:
				if (!stepRecording(ctx)) {
					say(i == 2 ? "REST: only in step record" : "TIE: only in step record");
					break;
				}
				if (up)
					for (int k = 0; k < n; k++)
						stepRow(i == 2 ? core::ROW_REST : core::ROW_TIE, ctx);
				break;
			case 4:
				for (int k = 0; k < n; k++)
					shiftOctave(up ? 1 : -1);
				break;
			default: break;
		}
	}
	/// A control of a tab turned (no step held).
	void pageTurn(int i, int delta, bool fine, const Context& ctx, const push::PushEvent& e) {
		int l = c.focus;
		LayerSettings& L = c.sound.layer[l];
		int d = delta > 0 ? 1 : -1;
		switch (pageTab()) {
			case core::TAB_SOURCE:
				switch (i) {
					case 0: setCombine(combineStep(c.combine(), d)); break;  // (2026-11-05) 1 SON first
					case 1: editSon(d > 0 ? 1 : 0, false); break;
					case 2: {
						// (2026-11-05) Shown as it turns, loaded when the encoder is let
						// go (or the hand rests kEngineWait): no engine loaded on the way.
						int from = pendingEngine >= 0 ? pendingEngine : c.editedInstrument(l);
						// (2026-12-24, familles) by groups, one a turn event; Shift = the next group.
						// (v3 POLLEN / SOURCE) their engines first, a group of their own. (instruments)
						// each instrument of a host under its own name.
						const int e2 = variantInstrumentTurn(variant, from, delta, fine);
						pendingEngine = e2;
						pendingScene = c.scene;
						pendingLeft = kEngineWait;
						guide.say("%s > %s (let go)", kInstruments.list().name(e2), instrumentAt(e2).label);  // (v10) the display's name: under 34
						break;
					}
					case 3: {
						int n = edited().presets();
						if (n <= 0 && soundDrawByHand(l)) {
							// (v6) an engine of the house (SOURCE's VP-330, SPEAK, HARMO, CHOIR...):
							// no factory list, each turn draws a sound of its own for the style.
							soundIndex[l] = -1;
							engineChanged();
							guide.say("SOUND: %.9s draw (turn: next)", kGenStyleNames[c.lines.style % GS_COUNT]);
							break;
						}
						if (n <= 0) {
							say("this engine has no factory sounds");
							break;
						}
						int k = soundIndex[l] < 0 && delta > 0 ? delta - 1 : soundIndex[l] + delta;
						k = k < 0 ? 0 : (k >= n ? n - 1 : k);
						if (k != soundIndex[l]) {
							c.loadFactory(l, engine(), k, false);
							soundIndex[l] = k;
							handLevel(l);  // (v10)
							engineChanged();
						}
						break;
					}
					case 4: {
						// (2026-11-05) On = not muted (1 SON / two sounds is COMBINE).
						const bool asked = mutePend[l] >= 0 ? mutePend[l] != 0 : c.mute[l];  // (corr3) the state ASKED: a 2nd click took it back
						if (!c.editSnap(l) && (d > 0) == asked)  // SON 2 of a MORPH: no mute of its own
							toggleMute(c.sonEdited(), true);
						break;
					}
					case 5: nudgeI(L.octave, -3, 3, delta); break;
					case 6: nudgeI(L.transpose, -12, 12, delta); break;
					default: detuneTurn(delta, fine); break;
				}
				break;
			case core::TAB_FILTRE:
				if (filtreFx(i) >= 0)  // (lot2012 filtres2) the layer's filter
					lfTurn(l, filtreFx(i), delta, fine);
				else if (i < 3)
					commonEncoder(C_CUTOFF + i, delta, fine);
				break;
			case core::TAB_AMPLI:
				if (i < 4)
					commonEncoder(C_ATTACK + i, delta, fine);
				else if (i == 4)
					fxTurn(l, 8, delta, fine);
				else if (i == 5)
					fxTurn(l, Canopee::kFxInsDose, delta, fine);  // the dose of the layer's insert (its MIX)
				else if (i == 6)
					fxTurn(l, Canopee::kFxPan, delta, fine);  // (2026-11-05) the place of the sound
				else
					fxTurn(l, Canopee::kFxFine, delta, fine);  // its fine tune, in cents
				break;
			case core::TAB_FX:
				if (sendPage()) {  // (2026-11-05) SEND/DUCK
					FxSettings& f = c.sound.layer[l].fx;
					if (i == 6)  // (corr2 melodie, M12) the release turned from the one heard
						f.duckRelease = c.duckRelOf(f.duckRelease);
					Canopee::sdTurn(f, i, delta, fine);
					c.glideHandSd(l, i);
				}
				else if (fxAt(i) >= 0)
					fxTurn(l, fxAt(i), delta, fine);
				break;
			case core::TAB_MOD:
				if (i == 0)
					commonEncoder(C_LFO, delta, fine);
				else if (i == 1 && edited().wheelName()) {
					float dv = 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
					const float least = edited().wheelStep();  // (corr3) a wheel in steps moves by one at least
					if (std::fabs(dv) < least)
						dv = delta < 0 ? -least : least;
					float v = edited().wheelGet() + dv;
					soundEdit([&] { edited().wheelSet(v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); });
				}
				else if (i >= 3 && i <= 5 && subShown() == 0) {
					// (ultime) The LFO of the routes of MOD (core::ModLfo): Rate, Shape, Sync.
					routeLfo.turn(i - 3, delta);
					char v[16];
					routeLfo.knobText(i - 3, v, sizeof(v));
					guide.say("ROUTE LFO %s: %s", core::ModLfo::knobLabel(i - 3), v);
				}
				break;
			case core::TAB_PAS:
				if (subShown() == 0) {
					switch (i) {
						case 0:
							nudgeI(c.seq.length, 1, Seq::kSteps, delta);
							handLen = c.seq.length;  // (lot 26) GEN keeps it
							break;
						case 1: nudgeI(c.seq.rate, 0, kRates - 1, delta); break;
						case 2: nudgeF(c.seq.gate, 0.05f, 1.f, delta, fine); break;
						case 3:
							if ((d > 0) != seqAsked())  // (v10) the state ASKED (seqPend), not the one playing: 2 clicks took it back
								seqToggle();
							break;
						case 4: {
							int k = c.lines.kind;
							nudgeI(k, 0, LN_COUNT - 1, delta);
							linesSet(k);
							break;
						}
						case 5:
							nudgeI(c.seqLo.length, 1, Seq::kSteps, delta);
							if (c.seqLo.cursor >= c.seqLo.length)
								c.seqLo.cursor = c.seqLo.length - 1;
							break;
						case 6: {  // (2026-12-10) S1 Line: what GEN writes on SON 1's line (its Undo: the gesture kept above)
							int k = c.lines.up;
							nudgeI(k, 0, UP_COUNT - 1, delta);
							if (k != c.lines.up) {
								c.lines.up = static_cast<uint8_t>(k);
								guide.say(k == UP_BOTH ? "S1 LINE: CH+MEL (Clip arrows)" : k == UP_MELO ? "S1 LINE: MELODY (Shift+New=GEN)" : "S1 LINE: CHORDS (Shift+New=GEN)");
								if (k != UP_BOTH)
									c.editMel = false;  // (lot1512 liste)
							}
							break;
						}
						default: break;  // (ultime) Style and Mutate: PAS 2/6 GEN
					}
				}
				else if (subShown() == kPasGen) {
					// (ultime) PAS 2/6 GEN, the page of every machine.
					switch (i) {
						case 0: {
							const int k = core::families::styleTurn(kGenStyleNames, c.lines.style % GS_COUNT, delta, fine);
							c.lines.style = static_cast<uint8_t>(k);
							guide.say("STYLE %s: %s", core::families::styleFamily(kGenStyleNames[k]), kGenStyleNames[k]);
							break;
						}
						case 1: nudgeF(genDensity, 0.f, 1.f, delta, fine); break;
						case 2: nudgeI(genSoundSrc, 0, GSS_COUNT - 1, delta); break;  // (r1)
						case 3:  // (r1)
							if (fine) {  // (lot1512 son, 6) Shift + Keep: GEN's JAZZ VOICINGS, right on, left off ((familles) Shift + Style was LIBERTE's, never heard)
								if ((delta > 0) != c.lines.jazz) {
									c.lines.jazz = delta > 0;
									guide.say(c.lines.jazz ? "GEN: JAZZ VOICINGS ON" : "GEN: JAZZ VOICINGS OFF");
								}
								break;
							}
							nudgeI(genKeep, 0, GK_COUNT - 1, delta);
							break;
						case 4: nudgeF(genNative, 0.f, 1.f, delta, fine); break;      // (r2)
						case 5: nudgeI(genEngines, 0, GE_COUNT - 1, delta); break;    // (r2)
						case 6: nudgeI(genTarget, 0, GT_COUNT - 1, delta); break;
						case 7: nudgeF(c.lines.mutate, 0.f, 1.f, delta, fine); break;
						default: break;
					}
				}
				else if (subShown() == kPasArp && i == 6 && fine) {
					// (lot2012 arp) Shift + encoder 7: the arpeggio's motif of eight steps
					// (x a note, . a rest, 2 / 3 a ratchet), the shapes then the dice.
					const int was = c.arp.pat;
					c.arp.pat = arp::patTurn(c.arp.pat, delta, genSeed ^ static_cast<uint32_t>(c.arp.pat) ^ 0xA2F1u);
					char pt[12];
					arp::patText(c.arp.pat, pt, sizeof(pt));
					if (c.arp.pat != was)
						guide.say("ARP PATTERN %s%s", pt, (c.arp.pat & arp::kPatDice) ? " (dice, GEN)" : "");
				}
				else if (subShown() == kPasArp && i == 6) {
					// (ultime) ARP<LINK: CHANT's notes through the arpeggio / split / Record, or straight.
					if ((d > 0) != c.arpLink) {
						c.arpLink = d > 0;
						say(c.arpLink ? "ARP<LINK ON: CHANT plays the arp" : "ARP<LINK OFF: CHANT to the sounds");
					}
				}
				else {
					switch (i) {
						case 0: c.setArp(d > 0); break;
						case 1: nudgeI(c.arp.mode, 0, ARP_MODES - 1, delta); break;
						case 2: nudgeI(c.arp.rate, 0, kRates - 1, delta); break;
						case 3: nudgeF(c.arp.gate, 0.05f, 1.f, delta, fine); break;
						case 4: nudgeI(c.arp.octaves, 1, 4, delta); break;
						case 5: c.arp.setLatch(d > 0); break;
						case 7: nudgeI(c.sound.strum, 0, kStrumSteps - 1, delta); break;  // (SONS4) STRUM
						default: break;
					}
				}
				break;
			case core::TAB_MACHINE:
				if (subShown() == kMachineVoicesSub) {  // (lot1512 ondebasse) MACHINE 3/3 VOICES, the sound edited
					LayerSettings& L = c.sound.layer[l];
					switch (i) {
						case 0:
							c.setVoice(l, machine::nudgeStepped(L.voice, delta, 0, 2));
							guide.say("S%d VOICES: %s", c.sonEdited() + 1, kVoiceNames[L.voice]);
							break;
						case 1: nudgeI(L.prio, 0, 2, delta); break;
						case 2: {
							float pos = std::sqrt(L.glide / 2.f);
							nudgeF(pos, 0.f, 1.f, delta, fine);
							L.glide = pos < 0.005f ? 0.f : 2.f * pos * pos;
							if (L.glide > 0.f && L.voice == 0)
								say("GLIDE: in MONO or LEGATO (Voices)");
							else if (L.glide > 0.f && !c.layerGlides(l))
								guide.say("NO GLIDE on %s", instrument().label);
							break;
						}
						case 3: L.glideLegato = d > 0; break;
						default: break;
					}
					break;
				}
				if (subShown() == 1) {  // MACHINE 2/2: AUTO STORE (the gesture's entry of Undo takes it back)
					if (i == 0 && (d > 0) != c.autoStore) {
						c.autoStore = d > 0;
						say(c.autoStore ? "AUTO STORE: on (scene left kept)" : "AUTO STORE: off (hold = store)");
					}
					// (2026-11-03) The switches of playing, no longer on Note's row:
					// LATCH, LAYOUT, VOICING, FLAVOUR, V.LEAD.
					switch (i) {
						case 1:
							if ((d > 0) != latch) {
								latch = d > 0;
								if (!latch)
									releaseLatched(ctx);
							}
							break;
						case 2: nudgeI(layout, 0, layoutCount() - 1, delta); break;
						case 3: nudgeI(voicing, 0, V_COUNT - 1, delta); break;
						case 4: nudgeI(flavor, 0, 7, delta); break;
						case 5: lead = d > 0; break;
						case 6: nudgeI(c.rackNrg, 0, RN_COUNT - 1, delta); break;  // (2026-11-05) RACK NRG
						case 7: nudgeF(c.energyOwn, -1.f, 1.f, delta, fine); break;  // CANOPEE's ENERGY
						default: break;
					}
					break;
				}
				switch (i) {
					case 1: nudgeI(c.sound.split, 12, 108, delta); break;
					case 2: nudgeI(c.sound.velSplit, 2, 127, delta); break;
					case 3: nudgeF(c.sound.balance, -1.f, 1.f, delta, fine); break;
					case 4: nudgeF(c.morphTarget, 0.f, 1.f, delta, fine); break;
					case 5: nudgeI(c.morphTime, 0, Canopee::kMorphTimes - 1, delta); break;
					case 6: nudgeI(c.rateKnob, 0, core::kRates - 1, delta); break;
					case 0:
						if (c.masterOut) {  // (corr2 melodie, M11) the output's gain, both sounds
							nudgeF(c.master, 0.f, Canopee::kMasterMax, delta, fine);
							break;
						}
						fxTurn(l, 8, delta, fine);
						break;
					default: fxTurn(l, 8, delta, fine); break;
				}
				break;
			case core::TAB_PLUS: {
				int sub = nativeSub();
				if (sub == 0) {
					soundEdit([&] { startDial(l, nativeParam(i)); edited().event(e, ctx); });
					engineChanged();  // its first page may choose another set of pages (the JP-8000's waves)
				}
				else {
					const core::DeviceControl* dc = edited().shownPages().control(sub, i);
					if (dc && edited().engine == E_ONDE && (onde::isLinkSource(dc->param) || onde::isLinkDest(dc->param))) {
						// (corr2 onde, O2) the MATRIX's Source: ONDE's own first, Shift = the next family;
						// (familles) Aux and Dest too
						const char* fam = "";
						char to[24];
						soundEdit([&] {
							OndeHost& oh = static_cast<OndeHost&>(edited());
							const int p = oh.pageParam(dc->param);
							oh.set(p, static_cast<float>(onde::listTurn(p, oh.e->iv(p), delta, fine, &fam)));
							oh.e->textOf(p, oh.e->v[p], to, sizeof(to));
						});
						if (fam[0])
							guide.say("%s: %s", fam, to);
					}
					else if (dc)
						soundEdit([&] {
							startDial(l, nativeParam(i));
							HostParams hp(edited());
							core::deviceNudge(*dc, hp, delta, fine);
						});
					if (viewTurned(i))  // (lot 7)
						viewSay();
					else if (const char* why = dc ? idleWhy(edited(), edited().engine == E_ONDE ? static_cast<const OndeHost&>(edited()).pageParam(dc->param) : dc->param) : nullptr)
						guide.say("%s: no effect, %s", dc->name, why);  // (lot 26)
				}
				break;
			}
			default: break;
		}
	}
	/// (instruments) Entry `i` of the Engine list into the sound edited (the caller keeps the Undo).
	void takeInstrument(int l, int i) {
		int sound = -1;
		c.setInstrument(l, c.editSnap(l), i, false, &sound);
		c.wakeLayer(l);  // SON 2 in 1 SON: prepared, not heard
		soundIndex[l] = sound;
		handEngine(l);  // (v10)
	}
	/// (2026-11-05) The engine SOURCE showed, loaded (the encoder let go, or the
	/// hand rested): one entry of Undo, into the sound edited.
	void applyEngine() {
		int e2 = pendingEngine;
		pendingEngine = -1;
		pendingLeft = 0.f;
		if (e2 < 0 || e2 >= kInstrumentCount || pendingScene != c.scene)
			return;
		int l = c.focus;
		if (e2 == c.editedInstrument(l)) {
			// (fix4) The engine shown chosen on a sound that sleeps (a new CANOPEE:
			// SOURCE shows the Juno-106): it wakes, as another engine would. It used
			// to do nothing: the machine stayed silent with the right name shown.
			if (!c.sound.layer[l].on && !(l == kLower && c.combine() == CB_ONE)) {
				c.keep("engine");
				c.wakeLayer(l);
				engineChanged();
				guide.say("%s: %s", kSonNames[c.sonEdited()], instrumentAt(e2).name);
			}
			return;
		}
#ifdef PUSHRACK_APP
		const bool all = core::AllScenes::lit();  // (app, all scenes) it loads once the encoder is let go
		if (all)
			core::allOpen(c);  // before keep(): one entry of Undo for the sound and the scenes
#endif
		c.keep("engine");
		takeInstrument(l, e2);
		engineChanged();
#ifdef PUSHRACK_APP
		char say[64];
		if (all && core::allText(say, sizeof(say), core::allClose(c), &c, 8200, 0.0, false)) {
			guide.say("%s", say);
			return;
		}
#endif
		if (l == kLower && c.combine() == CB_ONE)
			guide.say("SOUND 2: %s (off: COMBINE)", instrumentAt(e2).name);
		else
			guide.say("%s: %s", kSonNames[c.sonEdited()], instrumentAt(e2).name);
	}
	/// SOURCE, Detune: the engine's own master tune, on A and on B (B on
	/// another engine has its own).
	void detuneTurn(int delta, bool fine) {
		int l = c.focus;
		detuneSet(l, detuneShown(l) + 0.005f * delta * (fine ? 0.1f : 1.f));
	}

	// --- the assignable jacks: MOD 2/3 CV IN, 3/3 CV OUT (core/ModIn.hpp) -------------------
	bool cvInPage() const { return paged() && tabShown() == core::TAB_MOD && subShown() == 1; }
	bool cvOutPage() const { return paged() && tabShown() == core::TAB_MOD && subShown() == 2; }
	bool cvPage() const { return cvInPage() || cvOutPage(); }
	/// What encoder `i` turns now as a target of the jacks (Canopee's ref: the
	/// layer edited, UPPER or LOWER, not "*"), -1 = nothing a jack can aim at.
	int modRefOf(int i) const {
		if (i < 0 || i >= push::kEncoders || (browseOpen && (i == 1 || i == 2)))
			return -1;
		int l = c.focus, e = engine();
		auto layerRef = [&](int k) { return Canopee::modLayerRef(l, k); };
		auto common = [&](int slot) { return commonMapped(e, slot) ? layerRef(slot) : -1; };
		if (paged()) {
			if (mode == M_STEP && heldStep >= 0)
				return -1;  // the encoders write locks
			switch (pageTab()) {
				case core::TAB_SOURCE:
					if (i == 5)
						return layerRef(Canopee::MK_OCTAVE);
					if (i == 6)
						return layerRef(Canopee::MK_SEMI);
					return i == 7 && kCommon[c.sound.a[l].engine].detune >= 0 ? layerRef(Canopee::MK_DETUNE) : -1;
				case core::TAB_FILTRE:
					if (filtreFx(i) >= 0)  // (lot2012 filtres2)
						return layerRef(Canopee::mkOfFx(filtreFx(i)));
					return i < 3 ? common(C_CUTOFF + i) : -1;
				case core::TAB_AMPLI:
					return i < 4 ? common(C_ATTACK + i) : (i == 4 ? layerRef(Canopee::MK_FX + 8) : (i == 5 ? layerRef(Canopee::MK_FX + Canopee::kFxInsDose) : -1));
				case core::TAB_FX:
					if (insPage())  // INSERT, encoder 2: MIX = the dose
						return insSub() == 0 && i == 1 ? layerRef(Canopee::MK_FX + Canopee::kFxInsDose) : insPlaceRef(i);  // (ultime v2_b) + its main settings
					return fxAt(i) >= 0 ? layerRef(Canopee::mkOfFx(fxAt(i))) : -1;  // (lot1512 son, 1) FOLD too: its targets at the end of the table
				case core::TAB_MOD: return subShown() == 0 && i == 0 ? common(C_LFO) : -1;
				case core::TAB_PAS:
					if (subShown() == 0)
						return i == 2 ? Canopee::modMachineRef(Canopee::MM_SEQGATE) : -1;
					return subShown() == kPasArp && i == 3 ? Canopee::modMachineRef(Canopee::MM_ARPGATE) : -1;  // (ultime) PAS 3/6
				case core::TAB_MACHINE:
					if (subShown() != 0)
						return -1;  // 2/2: AUTO STORE, a switch
					switch (i) {
						case 1: return Canopee::modMachineRef(Canopee::MM_SPLIT);
						case 2: return Canopee::modMachineRef(Canopee::MM_VELSPLIT);
						case 3: return Canopee::modMachineRef(Canopee::MM_BALANCE);
						case 4: return Canopee::modMachineRef(Canopee::MM_ENERGY);
						case 0:  // (corr surface) Master = Level
							if (c.masterOut)
								return -1;  // (corr2 melodie, M11) the output's gain: no jack
							return layerRef(Canopee::MK_FX + 8);
						case 7: return layerRef(Canopee::MK_FX + 8);
						default: return -1;
					}
				case core::TAB_PLUS: {
					int p = nativeParam(i);
					return p >= 0 && edited().sound(p) ? Canopee::nativeLock(l, e, p) : -1;
				}
				default: return -1;
			}
		}
		switch (mode) {
			case M_PLAY: return liveSet().assigned(i) ? liveRefOf(i) : common(i);  // the common page (the LIVE page)
			case M_TRACK: return i < kLayers ? Canopee::modLayerRef(i, Canopee::MK_FX + 8) : (i == 2 ? Canopee::modMachineRef(Canopee::MM_BALANCE) : -1);
			default: return -1;
		}
	}
	/// A target the CV IN encoders stop on: a param of an engine only while
	/// that engine plays in its layer (the others wait, as a lock does).
	bool modReachable(int i) const {
		const core::ModTable& t = modTable();
		if (!t.valid(i))
			return false;
		if (!modNative(t.t[i])) {
			// (v10) A setting of an insert: only while its effect is chosen on that sound.
			char pre[8];
			if (!core::insertTargetOf(t.t[i].key, pre, sizeof(pre)))
				return true;
			Canopee::LockTarget lt = Canopee::lockTarget(t.t[i].ref);
			int l = lt.kind == Canopee::LK_INS && lt.layer >= 0 && lt.layer < kLayers ? lt.layer : c.focus;
			return !core::insertTargetIdle(t.t[i].key, c.sound.layer[l].ins);
		}
		Canopee::LockTarget lt = Canopee::lockTarget(t.t[i].ref);
		return c.plays(lt.layer, lt.engine);
	}
	/// `index` moved `delta` places (4 at most), over what is reachable;
	/// `none` is the place before the first (-1 a target, CVS_OFF a source).
	template <class Ok>
	static int modStep(int index, int delta, int count, int none, Ok ok) {
		int d = delta < -4 ? -4 : (delta > 4 ? 4 : delta);
		int dir = d > 0 ? 1 : -1;
		for (int k = 0; k < (d < 0 ? -d : d); k++) {
			int next = index + dir;
			while (next > none && next < count && !ok(next))
				next += dir;
			if (next >= count)
				break;
			index = next <= none ? none : next;
		}
		return index;
	}
	/// (lot 1412) ONDE's source for the source of a MOD gesture (-1: none of
	/// ONDE's: the gesture makes a route of the rack, as on any engine).
	/// (lot 1412, analyse liens) The source of the gesture as ONDE's: the same
	/// (ONDE's sources are the common piece's, numbered from 1), any of them.
	static int ondeSourceOf(int g) {
		switch (g) {  // (parnote) the sources per note: ONDE's own, already a voice each
			case core::MSRC_NENV: return onde::SRC_ENV1;
			case core::MSRC_NLFO: return onde::SRC_LFO1;
			case core::MSRC_NVEL: return onde::SRC_VEL;
			case core::MSRC_NKEY: return onde::SRC_NOTE;
			case core::MSRC_NPRESS: return onde::SRC_PRESS;
			case core::MSRC_NRND: return onde::SRC_RNDNOTE;
			default: return g >= 0 && g < onde::kCommonSources ? g + 1 : -1;
		}
	}
	/// (corr2 onde, O2) MOD held on a page of ONDE + a button of the lower row held:
	/// the gesture's source is ONDE's own (1-4 VLFO 1-4, 5-7 ENV 1-3, 8 RANDOM),
	/// (corrmod) until MOD is let go or a pad gives another source, the button held or not
	/// (the rule of the pads); -1 = none (the common piece's, as before).
	int ondeOwnHeld = -1;
	uint32_t ondeOwnSerial = 0;
	int ondeOwnSource() const { return c.mod.gesture() && ondeOwnSerial == c.mod.gestureSerial ? ondeOwnHeld : -1; }
	static constexpr int kOndeOwnGesture[8] = {onde::SRC_LFO1, onde::SRC_LFO2, onde::SRC_LFO3, onde::SRC_LFO4,
	                                           onde::SRC_ENV1, onde::SRC_ENV2, onde::SRC_ENV3, onde::SRC_RANDOM};
	bool ondeOwnGesture(const push::PushEvent& e) {
		const bool onOnde = c.mod.gesture() && edited().engine == E_ONDE && pageTab() == core::TAB_PLUS;
		if (!e.down && ondeOwnHeld >= 0 && e.index < 8 && kOndeOwnGesture[e.index] == ondeOwnHeld) {
			if (ondeOwnSource() < 0)
				ondeOwnHeld = -1;
			return true;
		}
		if (!onOnde || !e.down || e.index >= 8)
			return false;
		ondeOwnHeld = kOndeOwnGesture[e.index];
		ondeOwnSerial = c.mod.gestureSerial;
		guide.say("MOD+%.8s: turn = a link", onde::sourceName(ondeOwnHeld));  // (corr2 fusion) 34 at worst (test_reana3_texts)
		return true;
	}
	/// (lot 1412) MOD held + encoder `i` on a page of ONDE: the link from the
	/// gesture's source to that setting made (or found), its amount turned
	/// (1 % a step, a quarter with Shift; back to 0 = the link off). One Undo a hold.
	bool ondeGesture(int i, int delta, bool fine) {
		if (pageTab() != core::TAB_PLUS || edited().engine != E_ONDE)
			return false;
		int p = nativeParam(i);
		int src = ondeOwnSource() >= 0 ? ondeOwnHeld : ondeSourceOf(c.mod.gestureSource());  // (corr2 onde, O2)
		if (p < 0 || src < 0 || onde::destOf(p) <= 0)
			return false;
		if (c.mod.probing)  // (corrmod) a finger put on it: nothing moves
			return true;
		c.mod.gestureTurns++;
		keepModSlot(c.mod.learning);
		onde::Engine& e = *static_cast<OndeHost&>(edited()).e;
		int at = e.linkTurn(src, p, static_cast<float>(delta) * (fine ? 0.0025f : 0.01f));
		char msg[40];
		if (at < 0)
			std::snprintf(msg, sizeof(msg), "ONDE: the 16 links are taken");
		else if (e.iv(onde::linkP(at, onde::LK_SRC)) == onde::SRC_OFF)
			std::snprintf(msg, sizeof(msg), "ONDE: link off");
		else
			e.linkText(at, msg, sizeof(msg));
		say(msg);
		return true;
	}
	// (corr2 onde, contract 6, O14) The links of ONDE for MOD:ALL (Instrument::
	// modLinkCount / modLinkText / modLinkDelete): the links in use of the sound
	// edited when ONDE is its engine, in the order of the matrix.
	/// (inserts6) ONDE's MATRIX, Delete + encoder 1-4: the link shown deleted, one Undo
	/// (the turns after the first find it empty). True: taken.
	bool ondeMatrixDelete(int i) {
		if (!deleteHeld || i > 3 || pageTab() != core::TAB_PLUS || edited().engine != E_ONDE || nativeSub() <= 0)
			return false;
		const core::DeviceControl* dc = edited().shownPages().control(nativeSub(), 0);
		if (!dc || dc->param != onde::V_SRC)
			return false;
		const int k = static_cast<OndeHost&>(edited()).e->iv(onde::P_LINK);
		if (onde::linkEmpty(static_cast<OndeHost&>(edited()).e->v, k))
			return true;
		c.keep("ONDE link");
		int n = 0;
		soundEdit([&] { n = onde::deleteLink(static_cast<OndeHost&>(edited()).e->v, k); });
		char msg[40];
		onde::deletedText(k, n, msg, sizeof(msg));
		say(msg);
		return true;
	}
	const onde::Engine* ondeEdited() const { return edited().engine == E_ONDE ? static_cast<const OndeHost&>(edited()).e.get() : nullptr; }
	/// The place in the matrix of the `i`-th link in use, -1 = none.
	int ondeLinkAt(int i) const {
		const onde::Engine* e = ondeEdited();
		for (int k = 0; e && k < onde::kLinks; k++)
			if (e->iv(onde::linkP(k, onde::LK_SRC)) != onde::SRC_OFF && e->iv(onde::linkP(k, onde::LK_DST)) > 0 && i-- == 0)
				return k;
		return -1;
	}
	int modLinkCount() const {
		const onde::Engine* e = ondeEdited();
		return e ? e->linksUsed() : 0;
	}
	bool modLinkText(int i, char* src8, char* dst8, float& amount) const {
		int k = ondeLinkAt(i);
		amount = 0.f;
		if (k < 0)
			return false;
		const onde::Engine& e = *ondeEdited();
		std::snprintf(src8, 9, "%s", onde::sourceName(e.iv(onde::linkP(k, onde::LK_SRC))));
		std::snprintf(dst8, 9, "%s", onde::dests()[e.iv(onde::linkP(k, onde::LK_DST))].name);
		amount = e.v[onde::linkP(k, onde::LK_AMT)];
		return true;
	}
	bool modLinkDelete(int i) {
		int k = ondeLinkAt(i);
		if (k < 0)
			return false;
		c.keep("ONDE link off");
		soundEdit([&] { static_cast<OndeHost&>(edited()).e->clearLink(k); });
		guide.say("ONDE: link L%d off", k + 1);
		return true;
	}
	/// An entry of Undo before the target of MOD n (slot 0..3) or the source of
	/// CV OUT n (4..5) changes.
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (c.mod.gestureKeep())
				c.keep("MOD routes");
			return;
		}
		char what[24];
		if (slot < core::kModIns)
			std::snprintf(what, sizeof(what), "MOD %d target", slot + 1);
		else
			std::snprintf(what, sizeof(what), "CV OUT %d source", slot - core::kModIns + 1);
		c.keep(what);
	}
	/// The encoders of CV IN (1-4 the targets, 5-8 the amounts) and of CV OUT
	/// (1-2 the sources).
	void modEncoder(int i, int delta, const Context& ctx) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (cvInPage()) {
			if (i < core::kModIns) {
				c.keepGesture(600 + i, "MOD target");
				c.mod.a.target[i] = static_cast<int16_t>(modStep(c.mod.a.target[i], delta, t.count, -1, [&](int k) { return modReachable(k); }));
				c.mod.assignedText(i, t, msg, sizeof(msg));
				say(msg);
			}
			else {
				c.keepGesture(610 + i, "MOD amount");
				c.mod.turnAmount(i - core::kModIns, delta, ctx.shift);
			}
			return;
		}
		if (i < core::kCvOuts) {
			c.keepGesture(620 + i, "CV OUT source");
			c.mod.a.source[i] = static_cast<int16_t>(modStep(c.mod.a.source[i], delta, t.sourceCount(), core::CVS_OFF, [&](int s) {
				return t.sourceValid(s) && (t.sourceTarget(s) < 0 || modReachable(t.sourceTarget(s)));
			}));
			c.mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			say(msg);
		}
	}
	/// Row 8 on CV IN / CV OUT: LEARN (again = off), Delete + pad = cleared.
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, cvOutPage());
		if (slot < 0)
			return;
		char msg[48], n[8];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			keepModSlot(slot);
			c.mod.clear(slot);
			guide.say("%s: cleared (Undo)", n);
			return;
		}
		c.mod.learn(slot);
		if (c.mod.learning == slot)
			c.mod.learnText(msg, sizeof(msg));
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
		if (!c.mod.takeAsk(slot, index))
			return;
		keepModSlot(slot);
		c.mod.applyAsk(slot, index, modTable());
	}
	/// The insert menus on the panel (UI thread, core::Insert::askEffect: one
	/// a layer), taken here on the audio thread, with their entry of Undo.
	void takeInsertAsk() {
		for (int l = 0; l < kLayers; l++) {
			int f;
			core::Insert& li = c.layer[l].ins;
			if (!li.takeAsk(f) || (f == c.sound.layer[l].ins.fx && !li.diced()))
				continue;
			c.keep("insert");
			const int old = c.sound.layer[l].ins.fx;
			if (li.diced())  // the state is the sound's: laid there, copied into the insert after
				li.diceInto(c.sound.layer[l].ins);
			else
				c.sound.layer[l].ins.fx = static_cast<uint8_t>(f);
			if (old != c.sound.layer[l].ins.fx)
				clearAppInsert(l);
			char msg[48];
			core::insertSayText(c.sound.layer[l].ins, msg, sizeof(msg));
			guide.say("%s %s", l == kUpper ? "S1" : "S2", msg);
		}
	}
	/// An encoder of FX 2/3 INSERT or 3/3 INSERT 2: the insert of the layer edited.
	void insertEncoder(int i, int delta, bool fine) {
		core::InsertState& s = c.sound.layer[c.focus].ins;
		int sub = insSub();
		if (core::insertSlotOf(s, sub, i) == core::kInsertNothing)
			return;
		c.keepGesture(1700 + 8 * sub + i, core::insertNameOf(s, sub, i));
		uint8_t was = s.fx;
		core::insertTurn(s, sub, i, delta, fine);
		if (s.fx != was) {
			char msg[48];
			core::insertSayText(s, msg, sizeof(msg));
			guide.say("S%d %s", c.sonEdited() + 1, msg);
		}
	}
	/// Each sample, before CANOPEE's process(): the MOD jacks (volts, cabled)
	/// and whether the CV OUT are cabled; what each jack adds to its target
	/// goes to Canopee::modHit (modPass() puts it where it plays).
	void modJacks(const float* volts, const bool* wired, const bool* outWired) {
		const core::ModTable& t = modTable();
		c.mod.setJacks(volts, wired, outWired);
		// (corr3) modPass() reads what follows every 16 samples: written for that sample (and now and then, asleep, for the panel)
		const bool wanted = c.glideCount + 1 >= 16 || (hitAge_++ & 255) == 0;
		for (int s = 0; s < core::kModIns && wanted; s++) {
			int i = c.mod.a.target[s];
			bool on = c.mod.active(s) && t.valid(i);
			c.modHit[s].ref = on ? t.t[i].ref : -1;
			c.modHit[s].offset = on ? c.mod.offset(s, t) : 0.f;
		}
		// (2026-11-05) The routes of MOD: CANOPEE has no LFO of its own (its
		// engines have theirs), they take a sine of one bar at the tempo
		// (core::ModLfo); the pressure of the pads.
		c.mod.lfoNow = routeLfo.advance(1.f / (c.sampleRate > 1000.f ? c.sampleRate : 48000.f), c.bpm);
		for (int r = 0; r < core::kModRoutes && wanted; r++) {
			int i = c.mod.a.route[r].target;
			bool on = c.mod.routeActive(r) && t.valid(i);
			Canopee::ModHit& h = c.modHit[core::kModIns + r];
			h.ref = on ? t.t[i].ref : -1;
			h.offset = on ? c.mod.routeOffset(r, t, c.mod.a.route[r].source == core::MSRC_PRESS ? c.mod.pressNow : c.mod.lfoNow) : 0.f;
			// (corr2 onde, O15, U43) VEL / ENV: what an engine needs to take it voice by voice
			const int src = c.mod.a.route[r].source;
			const bool own = on && (src == core::MSRC_VEL || src == core::MSRC_ENV || core::noteSource(src));  // (parnote)
			h.src = own ? src : -1;
			h.curve = own ? c.mod.a.route[r].curve : 0;
			h.depth = own ? std::max(-1.f, std::min(1.f, c.mod.a.route[r].amount)) * (t.t[i].max - t.t[i].min) : 0.f;
		}
		deadWarn(t);  // (lot1512 liste)
	}
	/// (lot1512 liste) A jack or a route of MOD aimed at a common slot the engine does not
	/// have (Cutoff on the DX7): "DX7: no filter" once, when it is assigned (the CV IN page
	/// says "idle" over it, ROUTES a '-': Instrument::modTargetIdle). Looked every 512 samples.
	int deadTick_ = 0, deadSeen_ = 0;
	uint32_t hitAge_ = 0;
	int heldSeen_ = -1;  // (lot 7) the routes a session of before had on a slot its engine got since; -1 = to count
	/// (lot 7) The view under encoder `i` (the operator of the DX7, the envelope of the CZ-101), for a
	/// knob of the XL or a macro (Instrument::learnOnly); -1 = another control.
	int viewTarget(int i) const {
		if (!paged() || i < 0 || i >= push::kEncoders || (mode == M_STEP && heldStep >= 0))
			return -1;
		const int p = nativeParam(i);
		return p >= 0 && p == edited().viewParam() ? autoNativeId(c.focus, engine(), p) : -1;
	}
	/// (lot 7) The layer whose slot target `id` of a lane, the XL, a macro does not move yet (Canopee::oldCommon), -1 = none.
	int autoHeld(int id) const {
		if (id < kAutoCommon || id >= kAutoNative)
			return -1;
		const int l = (id - kAutoCommon) / 100, slot = (id - kAutoCommon) % 100;
		if (l < 0 || l >= kLayers || slot >= C_COUNT)
			return -1;
		const int e = c.editedEngine(l);
		return commonMapped(e, slot) && !c.commonPlays(l, e, slot) ? l : -1;
	}
	void deadWarn(const core::ModTable& t) {
		if (++deadTick_ < 512)
			return;
		deadTick_ = 0;
		int dead = 0, slot = -1, eng = -1;
		int held = 0, heldAt = -1;
		auto look = [&](int i) {
			if (!t.valid(i))
				return;
			const int k = c.modRefDeadSlot(t.t[i].ref);
			if (k < 0)
				return;
			if (commonMapped(c.modRefEngine(t.t[i].ref), k)) {  // (lot 7) a sound of a session of before
				held++;
				heldAt = c.modLayerOf(t.t[i].ref);
				return;
			}
			dead++;
			slot = k;
			eng = c.modRefEngine(t.t[i].ref);
		};
		for (int s = 0; s < core::kModIns; s++)
			look(c.mod.a.target[s]);
		for (int r = 0; r < core::kModRoutes; r++)
			look(c.mod.a.route[r].target);
		// (lot 7) A route aimed there since the session was opened: by a hand, it plays.
		if (heldSeen_ >= 0 && held > heldSeen_ && heldAt >= 0) {
			c.oldCommon[heldAt] = false;
			held = 0;
			heldSeen_ = -1;
		}
		else
			heldSeen_ = held;
		if (dead > deadSeen_ && slot >= 0 && eng >= 0) {
			if (slot <= C_ENVAMT)
				guide.say("%s: no filter", c.infoOn(c.focus, eng).tag);
			else
				guide.say("%s: no %s", c.infoOn(c.focus, eng).tag, kCommonLabels[slot]);
		}
		deadSeen_ = dead;
	}
	core::ModLfo routeLfo;  // (2026-11-05) the routes' LFO; (ultime) its Rate / Shape / Sync on MOD 1, enc 4-6 ("routeLfo")

	// --- FREEZE: what the loop holds (core/MachineFreeze.hpp; lot0212) -----------------
	/// The sequence that plays (and LOWER's line: their common multiple), at
	/// RATE, over the passes of its A:B conditions (lot0212); nothing sequenced
	/// (the arpeggiator, the hands): one bar.
	int64_t freezeLoopTicks() const {
		int r = core::clampRate(c.rateClock.rate);
		const int64_t M = 12;  // 1/12 of a tick: every RATE lands on it
		const int64_t cap = static_cast<int64_t>(core::kFreezeMeasureBars) * core::meter::ticksPerBar() * M;  // (lot2012 mesure2b) bars of the meter
		int64_t loop = 0;
		const Seq* const all[3] = {&c.seq, &c.seqLo, c.melTwo() ? &c.seqMel : nullptr};  // (corr3) the MELODY has its own length
		for (const Seq* q : all) {
			if (!q || !q->playing)
				continue;
			int64_t len = std::max(1, std::min(q->length, Seq::kSteps));
			int passes = 1;
			for (int i = 0; i < len; i++) {
				if (q->step[i].count <= 0)
					continue;
				int a, b;  // condPasses' B ((lot 0812D) 1:5 .. 8:8 too)
				if (q->step[i].cond < kConds) {
					condAB(q->step[i].cond, a, b);
					passes = static_cast<int>(core::freezeLcm(passes, b, 64));
				}
				const StepLocks& lk = q->step[i].locks;  // (corr3) the locks have conditions of their own
				for (int k = 0; k < StepLocks::kMax; k++)
					if (lk.id[k] >= 0 && lk.cond[k] > 0 && lk.cond[k] < kConds) {
						condAB(lk.cond[k], a, b);
						passes = static_cast<int>(core::freezeLcm(passes, b, 64));
					}
			}
			loop = core::freezeLcm(loop, len * passes * q->stepTicks() * core::kRateDen[r] * M / core::kRateNum[r], cap);
		}
		return loop <= 0 ? core::kTicksPer16Steps : (loop + M - 1) / M;
	}
	/// (lot0212) A route of MOD on the routes' LFO (CANOPEE has none of its
	/// own): its cycle on the tempo, or free in Hz. Its engines' own LFOs (in
	/// Hz, each replica's) are not counted.
	void freezeMods(core::FreezeMods& m) const { c.mod.freezeRouteLfo(routeLfo, m); }
	/// After CANOPEE's process(): what CV OUT `o` gives, in volts.
	float cvOut(int o) {
		if (o >= 0 && o < core::kCvOuts && c.mod.a.source[o] == core::CVS_OFF)  // (corr3) nothing to prepare
			return c.mod.outVolts[o] = 0.f;
		core::CvFrame f;
		f.energy = c.energy();
		float g = c.glideProgress();
		f.morph = g >= 0.f ? g : 0.f;
		f.natural[CVN_PITCH] = static_cast<float>(c.lastNote - 60) / 12.f;
		f.natural[CVN_GATE] = c.notesOn > 0 ? 1.f : 0.f;
		f.natural[CVN_VEL] = static_cast<float>(c.lastVel) / 127.f;
		f.natural[CVN_PRESS] = c.layer[0].press.most > c.layer[1].press.most ? c.layer[0].press.most : c.layer[1].press.most;
		f.natural[CVN_ARPGATE] = c.arp.on && c.arp.outs > 0 && (!c.notesOff || c.notesOn > 0) ? 1.f : 0.f;  // (corr2 melodie, M1)
		f.natural[CVN_SEQGATE] = c.seq.soundingCount > 0 && (!c.notesOff || c.notesOn > 0) ? 1.f : 0.f;
		f.natural[CVN_UPENV] = c.envFollow[kUpper];
		f.natural[CVN_LOENV] = c.envFollow[kLower];
		float v = c.mod.cvVolts(o, modTable(), f, [this](int ref) { return c.modValue(ref); });
		if (o >= 0 && o < core::kCvOuts)
			c.mod.outVolts[o] = v;
		return v;
	}
	/// The value encoder `i` shows, when a cabled jack moves it: as it plays,
	/// with '~' in front (the params of the hosts already hold it).
	void modMarks(core::Canvas& cv) const {
		if (!c.mod.any() || cvPage() || browseOpen)
			return;
		if (mode == M_STEP && (!paged() || heldStep >= 0))
			return;  // the steps' notes, their settings, their locks
		int l = c.focus;
		for (int i = 0; i < push::kEncoders; i++) {
			int ref = modRefOf(i);
			if (ref < 0)
				continue;
			char text[24] = "";
			bool moved = false;
			if (Canopee::isNativeRef(ref)) {  // (fusion) both ranges
				Canopee::LockTarget t = Canopee::lockTarget(ref);
				moved = c.modMoves(t.layer, t.engine, t.index);
			}
			else if (Canopee::modIsLayer(ref) && (ref - Canopee::kModLayerRef) % 100 < C_COUNT) {
				const int slot = (ref - Canopee::kModLayerRef) % 100;
				if (lfSlot(l, slot) >= 0)  // (lot 7)
					moved = c.modMovesSetting(ref);
				else if (commonLive(engine(), slot))
					moved = c.modMovesSetting(ref) && c.commonPlays(l, engine(), slot);
				else {
					const Slot& s = kCommon[engine()].slot[slot];
					moved = s.count > 0 && c.modMoves(l, engine(), s.t[0].param);
				}
			}
			else if (Canopee::modIsLayer(ref) && (ref - Canopee::kModLayerRef) % 100 == Canopee::MK_DETUNE) {
				int d = kCommon[c.sound.a[l].engine].detune;
				moved = d >= 0 && c.modMoves(l, c.sound.a[l].engine, d);
			}
			else if (c.modMovesSetting(ref)) {
				moved = true;
				modText(ref, text, sizeof(text));
			}
			if (!moved)
				continue;
			char* at = cv.lines[2] + push::displayColumnOffset(i);
			if (!text[0]) {
				std::memcpy(text, at, push::kDisplayColumnWidth);
				text[push::kDisplayColumnWidth] = 0;
				int start = 0;
				while (text[start] == ' ')
					start++;
				std::memmove(text, text + start, std::strlen(text + start) + 1);
			}
			char shown[24];
			std::snprintf(shown, sizeof(shown), "~%s", text);
			shown[push::kDisplayColumnWidth] = 0;
			cv.setColumn(2, i, shown);
		}
	}
	/// A setting that is no param of a host, as it plays, in eight characters.
	void modText(int ref, char* out, size_t size) const {
		float v = c.modValue(ref);
		if (Canopee::modIsLayer(ref)) {
			int k = (ref - Canopee::kModLayerRef) % 100;
			if (Canopee::fxOfMk(k) >= 0)
				fxText(Canopee::fxOfMk(k), v, out, size);
			else
				std::snprintf(out, size, "%+d", static_cast<int>(std::lround(v)));
			return;
		}
		switch (ref - Canopee::kModMachineRef) {
			case Canopee::MM_BALANCE: std::snprintf(out, size, "%+.2f", static_cast<double>(v)); break;
			case Canopee::MM_ENERGY: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
			case Canopee::MM_SPLIT: {
				int n = static_cast<int>(v);
				std::snprintf(out, size, "%s%d", theory::noteName(n % 12), n / 12 - 1);
				break;
			}
			case Canopee::MM_VELSPLIT: std::snprintf(out, size, "%d", static_cast<int>(v)); break;
			default: std::snprintf(out, size, "%.0f%%", static_cast<double>(v * 100.f)); break;
		}
	}

	// --- automation (Instrument::autoTarget / autoRead / autoWrite) -------------------------
	/// (corrmod) A ref of the table that has no lane: its value in its own units, set.
	bool refGet(int ref, float& v) {
		if (Canopee::isInsRef(ref)) {
			Canopee::LockTarget t = Canopee::lockTarget(ref);
			return t.kind == Canopee::LK_INS && t.layer >= 0 && t.layer < kLayers && core::insertRefGet(c.sound.layer[t.layer].ins, t.index, v);
		}
		if (ref == Canopee::modMachineRef(Canopee::MM_SEQGATE))
			v = c.seq.gate;
		else if (ref == Canopee::modMachineRef(Canopee::MM_ARPGATE))
			v = c.arp.gate;
		else {
			const int r = ref - Canopee::kModLayerRef, l = r / 100, k = r % 100;
			if (r < 0 || l >= kLayers)
				return false;
			if (Canopee::fxOfMk(k) >= 0)
				v = Canopee::fxGet(c.sound.layer[l], Canopee::fxOfMk(k));
			else if (k == Canopee::MK_OCTAVE)
				v = static_cast<float>(c.sound.layer[l].octave);
			else if (k == Canopee::MK_SEMI)
				v = static_cast<float>(c.sound.layer[l].transpose);
			else if (k == Canopee::MK_DETUNE) {
				const int e = c.editedEngine(l), d = kCommon[e].detune;
				if (d < 0)
					return false;
				v = autoNorm(l, e, d);
			}
			else
				return false;
		}
		return true;
	}
	void refSet(int ref, float v) {
		float was = 0.f;
		if (!refGet(ref, was) || was == v)
			return;
		const int n = static_cast<int>(std::lround(v)), l = (ref - Canopee::kModLayerRef) / 100, k = (ref - Canopee::kModLayerRef) % 100;
		if (Canopee::isInsRef(ref)) {
			Canopee::LockTarget t = Canopee::lockTarget(ref);
			core::insertRefSet(c.sound.layer[t.layer].ins, t.index, v);
		}
		else if (ref == Canopee::modMachineRef(Canopee::MM_SEQGATE))
			c.seq.gate = v;
		else if (ref == Canopee::modMachineRef(Canopee::MM_ARPGATE))
			c.arp.gate = v;
		else if (Canopee::fxOfMk(k) >= 0)
			Canopee::fxSet(c.sound.layer[l], Canopee::fxOfMk(k), v);
		else if (k == Canopee::MK_OCTAVE)
			c.sound.layer[l].octave = n;
		else if (k == Canopee::MK_SEMI)
			c.sound.layer[l].transpose = n;
		else
			autoSet(l, c.editedEngine(l), kCommon[c.editedEngine(l)].detune, v);
	}
	int autoTarget(int i) const {
		if (i < 0 || i >= push::kEncoders)
			return -1;
		int l = c.focus;
		if (paged()) {
			if (mode == M_STEP && heldStep >= 0)
				return -1;
			switch (pageTab()) {
				case core::TAB_FILTRE:
					if (filtreFx(i) >= 0)  // (lot2012 filtres2)
						return kAutoLayer + l * 100 + filtreFx(i);
					return i < 3 && commonMapped(engine(), C_CUTOFF + i) ? kAutoCommon + l * 100 + C_CUTOFF + i : -1;
				case core::TAB_AMPLI:
					if (i < 4)
						return commonMapped(engine(), C_ATTACK + i) ? kAutoCommon + l * 100 + C_ATTACK + i : -1;
					return kAutoLayer + l * 100 + (i == 4 ? 7 : i == 5 ? 9 : i == 6 ? Canopee::kFxPan : Canopee::kFxFine);  // (2026-11-05) 10 Pan, 11 Fine
				case core::TAB_FX:
					if (insPage())  // INSERT, encoder 2: MIX = the dose (id 9)
						return insSub() == 0 && i == 1 ? kAutoLayer + l * 100 + 9 : -1;
					if (fxDetailPage() || subShown() == kFxSendsSub)  // (2026-11-05, son) 12-16 the detail of the echo and the reverb; (v1) the sends
						return fxAt(i) >= 0 ? kAutoLayer + l * 100 + fxAt(i) : -1;
					return subShown() == 0 ? kAutoLayer + l * 100 + (i == 7 ? 8 : i) : -1;
				case core::TAB_MOD:
					if (subShown() == 1)  // CV IN: encoders 5-8 are the amounts of MOD 1-4
						return i >= core::kModIns ? kAutoModAmount + i - core::kModIns : -1;
					return subShown() == 0 && i == 0 && commonMapped(engine(), C_LFO) ? kAutoCommon + l * 100 + C_LFO : -1;
				case core::TAB_MACHINE:
					if (subShown() != 0)
						return -1;  // 2/2: AUTO STORE, a switch
					// Every control of the tab but Layers (a switch that rebuilds the layers).
					switch (i) {
						case 1: return kAutoGlobal + 2;
						case 2: return kAutoGlobal + 3;
						case 3: return kAutoGlobal + 1;
						case 4: return kAutoGlobal + 0;
						case 5: return kAutoGlobal + 4;
						case 6: return kAutoGlobal + 5;
						case 0:  // (corr surface) Master = Level
							if (c.masterOut)
								return -1;  // (corr2 melodie, M11) the output's gain: not automated
							return kAutoLayer + l * 100 + 7;
						case 7: return kAutoLayer + l * 100 + 7;
						default: return -1;
					}
				case core::TAB_PLUS: {
					int p = nativeParam(i);
					return p >= 0 && p != edited().viewParam() ? autoNativeId(l, engine(), p) : -1;  // (fusion); (lot 7) a view: no lane
				}
				default: return -1;
			}
		}
		switch (mode) {
			case M_PLAY:
				if (const core::ModTarget* m = liveSet().targetOf(modTable(), i)) {  // the LIVE page: its target's lane
					int code = -1;
					if (!modNative(*m))
						liveOnPage(*m, [&](Surface& s, int e) { code = e >= 0 ? s.autoTarget(e) : -1; });
					return code;
				}
				if (lfSlot(l, i) >= 0 && noteNative(i) < 0)
					return kAutoLayer + l * 100 + lfSlot(l, i);  // (lot 7)
				return commonMapped(engine(), i) ? kAutoCommon + l * 100 + i : -1;
			case M_TRACK: {  // (2026-11-05) the table of the two sounds
				int son, k;
				trackControl(i, shiftNow, son, k);  // (corr3) Shift: Reverb, Echo, Chorus, Fine
				if (k == -3)
					return kAutoGlobal + 1;
				if (k == -2 || (son == 1 && c.combine() == CB_MORPH))
					return -1;
				int tl = c.sonLayer(son);
				return kAutoLayer + tl * 100 + (k == 8 ? 7 : k);
			}
			default: return -1;
		}
	}
	/// An id this machine gives (a lane of a patch saved before 2026-11-03 may
	/// hold an id cut to 16 bits, that never moved anything).
	static bool autoValid(int id) {
		if (id >= kAutoModAmount)
			return id - kAutoModAmount < core::kModIns;
		if (id >= kAutoGlobal)
			return id - kAutoGlobal <= 5;
		if (id >= kAutoLayer)
			return (id - kAutoLayer) / 100 < kLayers && (id - kAutoLayer) % 100 < Canopee::kFxLockAll;  // 9: the insert's dose (2026-11-03), 10-11 Pan, Fine (2026-11-05), 12-16 the echo's and reverb's detail (son)
		if (id >= kAutoNative) {
			int l, e, p;
			autoNativeOf(id, l, e, p);  // (fusion)
			return l < kLayers && e < E_COUNT;
		}
		if (id >= kAutoCommon)
			return (id - kAutoCommon) / 100 < kLayers && (id - kAutoCommon) % 100 < C_COUNT;
		return false;
	}
	float autoRead(int id) const {
		if (id >= kAutoModAmount)
			return id - kAutoModAmount < core::kModIns ? 0.5f * (c.mod.a.amount[id - kAutoModAmount] + 1.f) : 0.f;
		if (id >= kAutoGlobal) {
			auto n = [](int v, int lo, int hi) { return static_cast<float>(v - lo) / static_cast<float>(hi - lo); };
			switch (id - kAutoGlobal) {
				case 0: return c.morphTarget;
				case 2: return n(c.sound.split, 12, 108);
				case 3: return n(c.sound.velSplit, 2, 127);
				case 4: return n(c.morphTime, 0, Canopee::kMorphTimes - 1);
				case 5: return n(c.rateKnob, 0, core::kRates - 1);
				default: return 0.5f * (c.sound.balance + 1.f);
			}
		}
		if (id >= kAutoLayer) {
			int l = (id - kAutoLayer) / 100, k = (id - kAutoLayer) % 100;
			if (l < 0 || l >= kLayers)
				return 0.f;
			// 0-6 the FX of before, 7 Level, 8 Duck (the ids of the patches saved before stay), 9 the insert's dose.
			int fx = k == 7 ? 8 : (k == 8 ? 7 : k);
			return Canopee::fxNorm(c.sound.layer[l], fx);
		}
		if (id >= kAutoNative) {
			int l, e, p;
			autoNativeOf(id, l, e, p);  // (fusion)
			return l < kLayers && e < E_COUNT ? autoNorm(l, e, p) : 0.f;
		}
		if (id >= kAutoCommon) {
			int l = (id - kAutoCommon) / 100, slot = (id - kAutoCommon) % 100;
			const Host& h = c.hostOf(l, c.editedEngine(l));
			if (commonLive(h.engine, slot))
				return commonShown(l, slot);  // (lot 7)
			const Slot& s = kCommon[h.engine].slot[slot];
			if (s.count == 0)
				return 0.f;
			float n = autoNorm(l, h.engine, s.t[0].param);
			return s.t[0].invert ? 1.f - n : n;
		}
		return 0.f;
	}
	// A lane reads and writes the sound, not what plays over it: the snapshot
	// the param belongs to (with A and B on one engine, the one edited, as an
	// encoder does: the host holds the morph between them), never a step lock
	// or a MOD jack (written into the sound, they stayed there; read, the lane
	// recorded the jack's wobble).
	/// The values of the snapshot param `p` of engine `e` belongs to in layer
	/// `l`, nullptr = not a param of a snapshot there (the host itself).
	const float* autoSnap(int l, int e, int p) const {
		if (!c.hostOf(l, e).sound(p))
			return nullptr;
		if (c.sound.a[l].engine == e)
			return c.snap(l, c.sameEngineB(l) ? c.editSnap(l) : 0).v;
		if (c.otherEngineB(l) && c.sound.b[l].engine == e)
			return c.sound.b[l].v;
		return nullptr;
	}
	float autoNorm(int l, int e, int p) const {
		const Host& h = c.hostOf(l, e);
		if (p < 0 || p >= h.count)
			return 0.f;
		const float* v = autoSnap(l, e, p);
		float x = h.lockNorm(p, v ? v[p] : h.get(p));
		return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	}
	/// Param `p` of engine `e` in layer `l` to `x` (0..1). A and B on one
	/// engine: the edited snapshot, the host follows at the next sample
	/// (Canopee::applyMorph). Else the host, the locks and the jacks set aside
	/// around it, then into its snapshot (Canopee::sync), as an encoder does.
	void autoSet(int l, int e, int p, float x) {
		Host& h = c.hostOf(l, e);
		if (p < 0 || p >= h.count)
			return;
		if (c.sameEngineB(l) && c.sound.a[l].engine == e && h.sound(p)) {
			float v = h.lockValue(p, x < 0.f ? 0.f : (x > 1.f ? 1.f : x));
			if (h.stepped(p))
				v = std::round(v);
			c.snap(l, c.editSnap(l)).v[p] = v;
			c.layer[l].morphShown = -1.f;
			return;
		}
		c.locksAside();
		h.set(p, h.lockValue(p, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)));
		c.sync(l);
		c.locksBack();
	}
	void autoWrite(int id, float v) {
		v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		if (id >= kAutoModAmount) {
			if (id - kAutoModAmount < core::kModIns)
				c.mod.a.amount[id - kAutoModAmount] = 2.f * v - 1.f;
			return;
		}
		if (id >= kAutoGlobal) {
			auto n = [v](int lo, int hi) { return lo + static_cast<int>(std::lround(v * static_cast<float>(hi - lo))); };
			switch (id - kAutoGlobal) {
				case 0: c.morphTarget = v; break;
				case 2: c.sound.split = n(12, 108); break;
				case 3: c.sound.velSplit = n(2, 127); break;
				case 4: c.morphTime = n(0, Canopee::kMorphTimes - 1); break;
				case 5: c.rateKnob = n(0, core::kRates - 1); break;
				default: c.sound.balance = 2.f * v - 1.f; break;
			}
			return;
		}
		if (id >= kAutoLayer) {
			int l = (id - kAutoLayer) / 100, k = (id - kAutoLayer) % 100;
			if (l < 0 || l >= kLayers)
				return;
			int fx = k == 7 ? 8 : (k == 8 ? 7 : k);
			Canopee::fxSetNorm(c.sound.layer[l], fx, v);
			c.glideHandFx(l, fx);
			return;
		}
		if (id >= kAutoNative) {
			int l, e, p;
			autoNativeOf(id, l, e, p);  // (fusion)
			// A lane of an engine the layer no longer plays writes nothing.
			if (l >= kLayers || e >= E_COUNT)
				return;
			if (c.sound.a[l].engine != e && c.sound.b[l].engine != e)
				return;
			autoSet(l, e, p, v);
			return;
		}
		if (id >= kAutoCommon) {
			int l = (id - kAutoCommon) / 100, slot = (id - kAutoCommon) % 100;
			Host& h = c.hostOf(l, c.editedEngine(l));
			if (!c.commonPlays(l, h.engine, slot))
				return;
			commonSet(l, slot, v);
		}
	}

	// --- (r2, bugs.md B2, modulation.md D-N2) the name and the default of a lane ----------
	// (Instrument::autoName / autoDefault): the automation's display and the
	// macros of the rack said "PARAM", and a double tap reset nothing.
	/// The label of native param `p` of engine `e` on its own pages ("" = none found).
	const char* nativeLabel(int l, int e, int p) const {
		if (core::DeviceControl dc; p == c.hostOf(l, e).viewParam() && c.hostOf(l, e).viewControl(p, dc))
			return dc.name;  // (lot 7) the operator, the envelope shown
		if (core::DeviceControl dc; c.hostOf(l, e).envControl(p, dc))
			return dc.name;  // (lot 19)
		const core::DeviceMap& m = c.hostOf(l, e).allPages();
		for (int i = 0; i < m.count; i++)
			for (const core::DeviceControl& k : m.pages[i].control)
				if (k.param == p && k.name && k.name[0])
					return k.name;
		return "";
	}
	void autoNameOf(int id, char* out, size_t size) const {
		static const char* const kGlobal[6] = {"Energy", "Balance", "Split", "VelSplit", "MORPH", "Rate"};
		if (id >= kAutoModAmount && id - kAutoModAmount < core::kModIns)
			std::snprintf(out, size, "MOD %d Amt", id - kAutoModAmount + 1);
		else if (id >= kAutoGlobal && id - kAutoGlobal <= 5)
			std::snprintf(out, size, "%s", kGlobal[id - kAutoGlobal]);
		else if (id >= kAutoLayer && id < kAutoGlobal) {
			int l = (id - kAutoLayer) / 100, k = (id - kAutoLayer) % 100;
			int fx = k == 7 ? 8 : (k == 8 ? 7 : k);
			std::snprintf(out, size, "S%d %s", l + 1, fx >= 0 && fx < Canopee::kFxLockAll ? Canopee::kFxNames[fx] : "FX");
		}
		else if (id >= kAutoNative && id < kAutoLayer) {
			int l, e, p;
			autoNativeOf(id, l, e, p);  // (fusion)
			const char* n = l < kLayers && e < E_COUNT ? nativeLabel(l, e, p) : "";
			if (n[0])
				std::snprintf(out, size, "S%d %s", l + 1, n);
			else
				std::snprintf(out, size, "S%d %s %d", l + 1, l < kLayers && e < E_COUNT ? c.infoOn(l, e).tag : "?", p);
		}
		else if (id >= kAutoCommon && id < kAutoNative) {
			int l = (id - kAutoCommon) / 100, slot = (id - kAutoCommon) % 100;
			std::snprintf(out, size, "S%d %s", l + 1, slot < C_COUNT ? kCommonLabels[slot] : "?");
		}
		else
			std::snprintf(out, size, "%s", "PARAM");
	}
	/// 0..1, < 0 = none: what a double tap gives back (the engine as it opens,
	/// the layer's settings as a new sound has them, the machine's own).
	float autoDefaultOf(int id) const {
		if (!autoValid(id))
			return -1.f;
		if (id >= kAutoModAmount)
			return 0.5f;  // amount 0
		if (id >= kAutoGlobal) {
			auto n = [](float v, float lo, float hi) { return (v - lo) / (hi - lo); };
			switch (id - kAutoGlobal) {
				case 0: return 0.f;                                                       // the morph at A
				case 1: return 0.5f;                                                      // balance: both
				case 2: return n(static_cast<float>(Sound().split), 12.f, 108.f);
				case 3: return n(static_cast<float>(Sound().velSplit), 2.f, 127.f);
				default: return -1.f;  // MORPH time, RATE: switches of the machine, no reset
			}
		}
		if (id >= kAutoLayer) {
			int k = (id - kAutoLayer) % 100;
			int fx = k == 7 ? 8 : (k == 8 ? 7 : k);
			return Canopee::fxNorm(LayerSettings(), fx);
		}
		auto opened = [&](int l, int e, int p) {
			const Host& h = c.hostOf(l, e);
			if (p < 0 || p >= h.count || !(h.hi[p] > h.lo[p]))
				return -1.f;
			float x = h.lockNorm(p, c.opening[e][p]);
			return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		};
		if (id >= kAutoNative) {
			int l, e, p;
			autoNativeOf(id, l, e, p);  // (fusion)
			return opened(l, e, p);
		}
		int l = (id - kAutoCommon) / 100, slot = (id - kAutoCommon) % 100;
		int e = c.editedEngine(l);
		if (e < 0 || e >= E_COUNT)
			return -1.f;
		if (commonLive(e, slot)) {  // (lot 7)
			LiveSlot v;
			liveSlot(e, slot, [&](int p) { return c.opening[e][p]; }, v);
			return v.count > 0 ? v.shown : -1.f;
		}
		const Slot& s = kCommon[e].slot[slot];
		if (s.count == 0)
			return -1.f;
		float x = opened(l, e, s.t[0].param);
		return x < 0.f ? x : (s.t[0].invert ? 1.f - x : x);
	}

	// --- rack transitions (charte_transitions.md) ---------------------------------------
	void transition(int kind, float progress) { c.transition(kind, progress); }
	void rackEnergy(float offset) { c.rackEnergy(offset); }
	// (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp): an engine
	// that changed half way = the tabs of the pages follow it.
	void rackXfade(int pattern, float x) {
		if (c.rackXfade(pattern, x))
			engineChanged();
	}
	void rackXfadeEnd(int how) {
		if (c.rackXfadeEnd(how))
			engineChanged();
	}

	// --- the bank (User, core/UserBank.hpp) ----------------------------------------------
	void userCapture() { c.userCapture(userSnap); }
	void userApply() {
		c.userApply(userIn);
		soundIndex[0] = soundIndex[1] = -1;
		engineChanged();
	}

	/// The Push went to another instrument.
	void releaseAll(const Context& ctx) {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				if (padDown[row * push::kPadCols + col])
					releasePad(row, col, ctx);
		releaseHostPads();
		deleteHeld = duplicateHeld = fixedHeld = false;
		newHeld = genArmed = false;
		heldStep = -1;
		holdKeys = 0;
		if (repeatHeld) {
			repeatHeld = false;
			c.setRoll(false);
		}
		for (float& h : sceneHeld)
			h = -1.f;
		stripTouched = stripBend = false;
		shiftNow = false;
		gestHeld = 0;  // (v3) a gesture held when the hand left: let go (a kept one stays)
		c.setChannelPressure(0.f);
		endPreview();
		c.mod.learning = -1;
		c.liveSet.learning = -1;
		c.liveSet.untouch();
		guide.release();
	}

	// --- Push view ------------------------------------------------------------------------
	push::PushColor engineHue(int l) const { return kEngines[c.editedEngine(l) < 0 ? 0 : c.editedEngine(l)].hue; }
	/// The layer a note of the keyboard goes to (its colour).
	int layerOfNote(int note) const {
		uint8_t m = c.routeOf(note, 100);
		if (c.sound.mode == LM_VELOCITY)
			return m ? c.focus : -1;
		return (m & 1) ? kUpper : ((m & 2) ? kLower : -1);
	}
	/// The step whose notes the keyboard of Clip shows: the one held, the one
	/// playing, the cursor's.
	int shownStep(const Context& ctx) const {
		if (heldStep >= 0)
			return heldStep;
		if (line().playing && ctx.running && line().at >= 0)
			return line().at;
		return line().cursor;
	}
	void drawKeyboard(core::Canvas& cv, const Context& ctx, int rows) const {
		const Seq::Step* shown = mode == M_STEP && !engineView() ? &line().step[shownStep(ctx) < 0 ? 0 : shownStep(ctx) % Seq::kSteps] : nullptr;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = col + kRowDegrees * row;
				int d = theory::floorMod(degree, ctx.scale->size);
				int note = theory::degreePitch(*ctx.scale, ctx.root, degree, octave - 1) + 60;
				bool down = padDown[row * push::kPadCols + col];
				bool on = note >= 0 && note <= 127 && (c.refs[note] > 0 || c.held[note] > 0);
				int l = note >= 0 && note <= 127 ? layerOfNote(note) : -1;
				push::PushColor hue = l < 0 ? push::PushColor::DarkGrey : engineHue(l);
				push::PushColor out = down || on ? push::PushColor::White
				                    : d == 0 ? hue
				                    : theory::isThirdOrFifth(*ctx.scale, d) ? push::dim(hue) : (l < 0 ? push::PushColor::Off : push::PushColor::DarkGrey);
				if (layout == PL_ONEFINGER && !(down || on))
					out = d == 0 ? hue : push::dim(hue);
				// Clip: the notes of the step shown, in the keyboard (its height, readable).
				if (shown && !(down || on))
					for (int k = 0; k < shown->count; k++)
						if (shown->note[k] == note)
							out = push::light(kHue);
				cv.setPad(row, col, out);
			}
	}
	/// (v3 POLLEN / SOURCE) The top row of KEYS+GEST: the eight gestures, each its
	/// colour; white = held, light = kept (Shift).
	void drawGestures(core::Canvas& cv) const {
		static const push::PushColor kPollenHue[8] = {push::PushColor::Cyan, push::PushColor::Yellow, push::PushColor::Amber, push::PushColor::Turquoise,
		                                              push::PushColor::Red, push::PushColor::Sky, push::PushColor::Orchid, push::PushColor::Lime};
		static const push::PushColor kSourceHue[8] = {push::PushColor::Pink, push::PushColor::Magenta, push::PushColor::Lime, push::PushColor::Sky,
		                                              push::PushColor::Ocean, push::PushColor::Cyan, push::PushColor::Amber, push::PushColor::Red};
		const push::PushColor* hue = variant == VAR_SOURCE ? kSourceHue : kPollenHue;
		const int row = push::kPadRows - 1;
		for (int col = 0; col < push::kPadCols; col++) {
			bool held = (gestHeld >> col) & 1, kept = (gestKept >> col) & 1;
			cv.setPad(row, col, held ? push::PushColor::White : kept ? push::light(hue[col]) : push::dim(hue[col]));
		}
	}
	void drawChordRows(core::Canvas& cv, const Context& ctx) const {
		for (int row = kKeyRows; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int family = theory::degreeFamily(*ctx.scale, col);
				push::PushColor hue = family == 0 ? push::PushColor::Blue : family == 1 ? push::PushColor::Orchid : push::PushColor::Red;
				bool down = padDown[row * push::kPadCols + col];
				cv.setPad(row, col, down || (row == litRow && col == litCol && latch) ? push::PushColor::White
				                     : row == kKeyRows ? hue : push::dim(hue));
			}
	}
	/// The look of step `st` (core::stepColor).
	core::StepLook stepLook(int st, int play) const {
		const Seq& q = line();
		const Seq::Step& s = q.step[st];
		core::StepLook l;
		l.inLength = st < q.len();
		l.note = s.count > 0;
		l.vel = s.vel;
		l.accent = s.accent != 0;
		l.locked = s.locks.count() > 0;
		l.unsure = s.count > 0 && (s.prob < 100 || s.cond != 0 || s.locks.anyCond());  // (lot 1512, verrous) a lock's condition pulses too
		l.legato = (s.tie && s.count == 0) || (s.count > 0 && st > 0 && q.step[st - 1].count > 0 && q.step[st - 1].slide);
		l.playhead = st == play || st == heldStep;
		// (lot2012 mesure2b) the meter's beats (a line of eighths: its own grid); 4/4 as ever
		l.beat = core::meter::stepsPerBar() == 16 ? st % 4 == 0 : core::metergen::stepIsBeat(st, q.len(), stepsPerBar(q.rate));
		return l;
	}
	void drawSteps(core::Canvas& cv, const Context& ctx) const {
		int play = line().playing && ctx.running ? line().at : -1;
		const int first = core::kStepsPerPage * viewPage();  // (2026-11-19, MIX) the page shown
		for (int st = first; st < first + core::kStepsPerPage; st++) {
			core::StepLook l = stepLook(st, play);
			// A touched encoder: its step (the notes on the encoders).
			if (heldStep < 0 && st / push::kPadCols == noteRow() && (guide.touched >> (st % push::kPadCols) & 1u))
				l.playhead = true;
			push::PadState ps = core::stepColor(l, kHue);
			if (st == line().cursor && ps.color == push::PushColor::Off && l.inLength)
				ps.color = push::PushColor::Grey;
			cv.setPad(core::stepRow(st), core::stepCol(st), ps.color, ps.anim, ps.color2);
		}
	}
	/// (2026-11-05) Track's encoder `i`: its name and value (Shift: the other layer).
	void trackColumn(int i, bool shift, char* label, size_t ls, char* value, size_t vs) const {
		int son, k;
		trackControl(i, shift, son, k);
		std::snprintf(label, ls, "%s", shift ? kTrackShiftLabels[i & 7] : kTrackLabels[i & 7]);
		if (k == -3) {
			if (c.combine() == CB_MORPH || c.combine() == CB_ONE)
				std::snprintf(value, vs, "--");
			else
				std::snprintf(value, vs, "%d/%d", static_cast<int>(std::lround(balanceGain(c.sound.balance, kUpper) * 100.f)),
				              static_cast<int>(std::lround(balanceGain(c.sound.balance, kLower) * 100.f)));
			return;
		}
		if (son == 1 && c.combine() == CB_MORPH) {
			std::snprintf(value, vs, "in S1");
			return;
		}
		const LayerSettings& L = c.sound.layer[c.sonLayer(son)];
		if (k == -2)
			std::snprintf(value, vs, "%+d", L.octave);
		else
			fxText(k, Canopee::fxGet(L, k), value, vs);
	}
	void drawConsole(core::Canvas& cv) const {
		using push::PushColor;
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				if (col >= 2 && col <= 5) {  // (ultime) the sends
					int l = sendColLayer(col);
					bool off = l == kLower && c.combine() == CB_MORPH;
					float v = Canopee::fxGet(c.sound.layer[l], sendColFx(col));
					PushColor hue = col < 4 ? PushColor::Sky : PushColor::Orchid;
					cv.setPad(row, col, off ? PushColor::Off : (row == 0 ? (v > 0.f ? push::dim(hue) : PushColor::DarkGrey)
					                                                     : (v + 1e-4f >= sendLevel(row) ? hue : PushColor::DarkGrey)));
					continue;
				}
				if (col == 6 || col == 7) {  // (ultime) SON 2's line, the sequence
					bool on = col == 6 ? c.lines.duo() && !c.loMute : c.seq.playing;
					bool there = col == 7 || c.lines.duo();
					cv.setPad(row, col, row != 0 || !there ? PushColor::Off : (on ? PushColor::Green : push::dark(PushColor::Red)));
					continue;
				}
				if (col >= kLayers || (col == kLower && c.combine() == CB_MORPH)) {
					cv.setPad(row, col, PushColor::Off);  // SON 2 of a MORPH is no layer of its own (2026-11-04)
					continue;
				}
				const LayerSettings& L = c.sound.layer[col];
				PushColor hue = kLayerHue[col];
				PushColor out = PushColor::Off;
				if (col == kLower && c.combine() == CB_ONE)  // (2026-11-05) 1 SON: SON 2 prepared, not heard
					hue = PushColor::DarkGrey;
				// (fix4) A mute / solo waiting for the bar blinks (it showed nothing until it landed).
				bool blinkOff = std::fmod(blinkClock, 0.25f) >= 0.125f;
				if (row == 0)
					out = mutePend[col] >= 0 && blinkOff ? PushColor::Off : c.mute[col] ? push::dark(PushColor::Red) : hue;  // (2026-11-05) row 1 = the mute
				else if (row == 1)
					out = soloPend != kNoSoloPend && (soloPend == col || c.solo == col) && blinkOff ? PushColor::Off
					    : c.solo == col ? PushColor::Yellow : PushColor::DarkGrey;
				else
					out = L.level + 1e-4f >= faderLevel(row) ? (c.heard(col) ? hue : push::dim(hue)) : PushColor::DarkGrey;
				cv.setPad(row, col, out);
			}
	}
	static push::PushColor padOfButton(const push::TriState& t) {
		using push::ButtonColor;
		push::PushColor hue = t.color == ButtonColor::Red ? push::PushColor::Red
		                    : t.color == ButtonColor::Amber ? push::PushColor::Amber
		                    : t.color == ButtonColor::Yellow ? push::PushColor::Yellow
		                    : t.color == ButtonColor::Green ? push::PushColor::Green : push::PushColor::Off;
		if (t.led == push::Led::Off || hue == push::PushColor::Off)
			return push::PushColor::DarkGrey;
		return t.led == push::Led::Dim ? push::dim(hue) : hue;
	}
	/// "+" from Note or Track: the engine's row (row 8), with Shift (row 7), its scenes (row 6).
	void drawEngineButtons(core::Canvas& cv, const Context& ctx) const {
		core::Canvas own, shifted;
		Context x = ctx;
		x.shift = false;
		edited().render(own, x);
		x.shift = true;
		edited().render(shifted, x);
		for (int col = 0; col < push::kPadCols; col++) {
			cv.setPad(7, col, hostPad[col] ? push::PushColor::White : padOfButton(own.lower[col]));
			cv.setPad(6, col, hostPad[push::kPadCols + col] ? push::PushColor::White : padOfButton(shifted.lower[col]));
			cv.setPad(5, col, hostPad[2 * push::kPadCols + col] ? push::PushColor::White : padOfButton(own.scene[col]));
			cv.setPad(4, col, push::PushColor::Off);
			for (int r = 0; r < 2; r++)
				if (hostLatchPad(r, col) && !hostPad[r * push::kPadCols + col])
					cv.setPad(7 - r, col, latch ? push::PushColor::Green : push::PushColor::GreenDark);
		}
	}
	static void morphBar(char* buf, size_t size, float m) {
		char bar[11];
		int k = static_cast<int>(std::lround(m * 8.f));
		for (int i = 0; i < 8; i++)
			bar[i] = i < k ? '#' : '-';
		bar[8] = 0;
		std::snprintf(buf, size, "1%s2", bar);  // SON 1 .. SON 2 (2026-11-04: was A .. B)
	}
	/// "S1:JUNO": the sound edited (2026-11-04; "UP A:JUNO" before).
	void editedText(char* buf, size_t size) const {
		// (2026-11-05) PAS and MACHINE are the two sounds' (In / Out change nothing there).
		if (paged() && (tabShown() == core::TAB_PAS || (tabShown() == core::TAB_MACHINE && subShown() != kMachineVoicesSub))) {
			std::snprintf(buf, size, "S1+S2");
			return;
		}
		std::snprintf(buf, size, "S%d:%s", c.sonEdited() + 1, instrumentWord(c.editedInstrument(c.focus)));  // (corr surface, B12) "S1:VOICE", not "S1:VP33"
	}
	/// (2026-11-05) What plays, in a block: "JUNO+PROP ENS", "JUNO|MONO SPL C4",
	/// "JUNO>PPG MOR 40%", "JUNO seul", "EMPTY".
	void sonsText(char* buf, size_t size) const {
		if (c.empty()) {
			std::snprintf(buf, size, "Shift+New=GEN");  // (r2, J1) GEN fills an empty CANOPEE
			return;
		}
		int cb = c.combine();
		const char* t1 = c.sonInfo(0).tag;
		const char* t2 = c.sonInfo(1).tag;
		switch (cb) {
			case CB_ONE: std::snprintf(buf, size, "%s only", t1); break;
			case CB_ENSEMBLE: std::snprintf(buf, size, "%s+%s ENS", t1, t2); break;
			case CB_SPLIT:
				std::snprintf(buf, size, "%s|%s SPL %s%d", t1, t2, theory::noteName(c.sound.split % 12), c.sound.split / 12 - 1);
				break;
			case CB_VELSPLIT: std::snprintf(buf, size, "%s|%s VEL %d", t1, t2, c.sound.velSplit); break;
			default: std::snprintf(buf, size, "%s>%s MOR %d%%", t1, t2, static_cast<int>(std::lround(c.morph * 100.f))); break;
		}
	}
	/// (2026-11-05) The strip touched: its name and where it is.
	void stripText(char* buf, size_t size) const {
		// (lot 0812C, gestes, E5) POLLEN / SOURCE: the engine's own param the
		// strip moves (POSITION, VOWEL, FORMANT, DRY), not ENERGY / BAL / MORPH.
		if (variant != VAR_CANOPEE)
			for (int l = 0; l < kLayers; l++) {
				const Host& h = c.hostA(l);
				int p = h.stripParam();
				if (c.heard(l) && p >= 0 && p < h.count) {
					std::snprintf(buf, size, "%.12s %d%%", stripName(), static_cast<int>(std::lround(h.norm(p) * 100.f)));
					return;
				}
			}
		int cb = c.combine();
		if (cb == CB_MORPH)
			std::snprintf(buf, size, "MORPH %d%%", static_cast<int>(std::lround(c.morph * 100.f)));
		else if (cb == CB_ONE)
			std::snprintf(buf, size, "ENERGY %+d%%", static_cast<int>(std::lround(c.energyOwn * 100.f)));
		else {
			char b[24];
			balanceText(b, sizeof(b));
			std::snprintf(buf, size, "BAL %s", b);
		}
	}
	/// Where we are: NOTE, CLIP, TRACK, or the tab ("FILTRE", "PAS 2/2", "+ENGINE 3/6").
	/// A line per layer: Clip says the line edited ("CLIP LO").
	void where(char* out, size_t size) const {
		if (cvPage())
			std::snprintf(out, size, "MOD:%s", cvOutPage() ? "CV OUT" : "CV IN");
		else if (insPage())
			core::Insert::title(insSub(), out, size);
		else if (sendPage())
			std::snprintf(out, size, "FX:%s", core::kSendDuckPageName);  // (dekel vue) once SEND/DUCK
		else if (paged() && tabShown() == core::TAB_FX && subShown() == kFxSendsSub)
			std::snprintf(out, size, "FX:%s", core::kSendsPageName);  // (v1 coherence)
		else if (fxDetailPage())
			std::snprintf(out, size, "FX:OWN ECHO+RVB");  // (dekel vue) the sound's own, not Core's
		else if (paged())
			tabs.walkTitle(devPage, out, size, [&](int q) { return emptyBase(q); });
		else if (mode == M_STEP && (c.lines.duo() || c.melTwo()))
			std::snprintf(out, size, "%s %s", kModeNames[mode], lineNow() == 2 ? "S2" : lineNow() == 1 ? "S1 MEL" : "S1");
		else
			std::snprintf(out, size, "%s", kModeNames[mode]);
	}
	/// (corr2 onde, O8) A text longer than its block of 16 signs: " > " and ": " lose their spaces
	/// before the end is cut (what is said last, a step's number, stays).
	static void squeezeBlock(char* t) {
		constexpr size_t kRoom = push::kDisplayBlockWidth - 1;
		for (const char* pat : {" > ", ": "}) {
			char* at;
			while (std::strlen(t) > kRoom && (at = std::strstr(t, pat)) != nullptr) {
				const size_t n = std::strlen(pat);
				const char keep = pat[0] == ' ' ? pat[1] : pat[0];
				*at = keep;
				std::memmove(at + 1, at + n, std::strlen(at + n) + 1);
			}
		}
	}
	/// (corr2 onde, O8) The header's first block: "CANOPEE  S1:JUNO", one space and the
	/// edited cut when both do not fit its 16 signs ("CANOPEE S1:VIRUS").
	static void slotLeft(char* a, size_t size, const char* machine, const char* edited) {
		constexpr int kRoom = push::kDisplayBlockWidth - 1;
		std::snprintf(a, size, "%s  %s", machine, edited);
		if (static_cast<int>(std::strlen(a)) > kRoom) {
			int room = kRoom - 1 - static_cast<int>(std::strlen(machine));
			std::snprintf(a, size, "%s %.*s", machine, room < 4 ? 4 : room, edited);
		}
		if (size > static_cast<size_t>(kRoom))
			a[kRoom] = 0;
	}
	/// The first line: the header of every machine, then the machine's half.
	void headLine(core::Canvas& cv, const Context& ctx) const {
		char ed[16], w[24], badges[32];
		editedText(ed, sizeof(ed));
		where(w, sizeof(w));
		const char* rate = core::kRateBadge[core::clampRate(c.rateClock.rate)];
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s%s", rate, c.seq.record ? (rate[0] ? " REC" : "REC") : "",
		              latch ? (rate[0] || c.seq.record ? " LATCH" : "LATCH") : "", c.soloOn() >= 0 ? " SOLO" : "",
		              c.mute[0] || c.mute[1] ? " MUTE" : "", c.filling() ? " FILL" : "");  // (2026-11-05)
		core::modBadge(c.mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		// A tab with the engine's pages is "FILTRE 1/2": squeezed to "FILTRE1/2"
		// when the badges would not fit in the two blocks.
		if (badges[0] && std::strlen(ed) + std::strlen(w) + std::strlen(badges) + 13 > static_cast<size_t>(2 * push::kDisplayBlockWidth))
			if (char* sp = std::strchr(w, ' '))
				if (sp[1] >= '0' && sp[1] <= '9')
					std::memmove(sp, sp + 1, std::strlen(sp + 1) + 1);
		core::header(cv, machineName(), ed, w, badges);  // (corr2 fusion) the one header of the slots (surface, core/Tabs.hpp); onde's slotHeader went
		char buf[40];
		// Block 3: what this place is about; block 4: the morph, a scene coming.
		if (nativeSub() >= 0) {
			char name[16];
			nativeName(nativeSub(), name, sizeof(name));
			std::snprintf(buf, sizeof(buf), "%s %s", instrument().label, name);
		}
		else if (lfPage()) {  // (lot2012 filtres2) one filter for the layer, past its voices
			const int m = core::ownFilterModel(c.sound.layer[c.focus].lfModel);
			std::snprintf(buf, sizeof(buf), "S%d FILTER %s", c.sonEdited() + 1, m ? core::ownFilterName(m) : "OFF");
		}
		else if (newHeld) {
			char stBuf[24];
			std::snprintf(buf, sizeof(buf), "GEN %s", genStyleText(stBuf, sizeof(stBuf)));  // (lot2012 styles2) + the last sub-genre
		}
		else if (chainPage()) {  // (2026-11-04) the chain of the scene playing
			if (c.scene < 0)
				std::snprintf(buf, sizeof(buf), "CHAIN: no scene");
			else
				c.chain.text(c.scene, false, buf, sizeof(buf));
		}
		else if (clipPage() || stepPage()) {  // (2026-11-04) the tools of Clip in Device
			if (stepPage() && mode == M_STEP && heldStep >= 0)
				std::snprintf(buf, sizeof(buf), "%s st%d", core::kStepPageName, heldStep + 1);
			else if (stepPage())
				std::snprintf(buf, sizeof(buf), "%s:hold a step", core::kStepPageName);  // (corr2 onde) 16 signs
			else if (stepRecording(ctx))
				core::stepRecText(buf, sizeof(buf), line().cursor);
			else
				std::snprintf(buf, sizeof(buf), "%s len%d", core::kClipPageName, line().len());
		}
		else if (mode == M_STEP && !paged()) {
			if (stepRecording(ctx))
				core::stepRecText(buf, sizeof(buf), line().cursor);
			else
				std::snprintf(buf, sizeof(buf), "seq%s len%d %s", line().playing ? ">" : " ", line().len(), kRateNames[line().rate]);
		}
		else if (c.empty())  // (2026-11-05, the charter § live 8) what to do
			std::snprintf(buf, sizeof(buf), "EMPTY Brws=SOUND");
		else if (paged() && tabShown() == core::TAB_MACHINE)  // (2026-11-05) where the engine's own are
			std::snprintf(buf, sizeof(buf), "S%d %s > tab 8", c.sonEdited() + 1, instrument().tag);
		else if (paged() && c.combine() == CB_MORPH && c.sonEdited() == 1 &&
		         (tabShown() == core::TAB_FX || tabShown() == core::TAB_AMPLI || (tabShown() == core::TAB_SOURCE && baseSub() == 0)))
			std::snprintf(buf, sizeof(buf), "MORPH: S1's FX/LVL");  // SON 2 of a MORPH shares SON 1's settings
		else if (paged() && tabShown() == core::TAB_FILTRE && baseSub() == 0 && !commonMapped(engine(), C_CUTOFF) &&
		         !commonMapped(engine(), C_RESO) && !commonMapped(engine(), C_ENVAMT))
			std::snprintf(buf, sizeof(buf), "%s: no filter", instrument().tag);  // (2026-11-05) not three "--" alone
		else if (char next[16]; nextEnginePage(next, sizeof(next)))  // (2026-11-05) a common page: the engine's next
			std::snprintf(buf, sizeof(buf), "Device> %s", next);
		else
			std::snprintf(buf, sizeof(buf), "%s", c.sound.name);
		squeezeBlock(buf);  // (corr2 onde, O8) "STEP REC > step 12" -> "STEP REC>step 12": the number kept
		buf[push::kDisplayBlockWidth - 1] = 0;  // (corr2 onde, O8) the 17th sign would touch block 4
		cv.setBlock(0, 2, buf);
		float glide = c.glideProgress();
		if (glide >= 0.f)
			std::snprintf(buf, sizeof(buf), "SCENE %s %3d%%", session::sceneTag(c.scene), static_cast<int>(glide * 100.f));
		else if (c.sceneQueued >= 0)
			std::snprintf(buf, sizeof(buf), "SCENE %s next bar", session::sceneTag(c.sceneQueued));
		else if (chainPage())  // (2026-12-10) where the drift is: the leash's distance
			std::snprintf(buf, sizeof(buf), "%d%% from home", homeDistance());
		else if (mode == M_STEP && !paged()) {
			int st = heldStep >= 0 ? heldStep : line().cursor;
			char nn[16];
			stepNotes(line().step[st < 0 ? 0 : st % Seq::kSteps], nn, sizeof(nn));
			std::snprintf(buf, sizeof(buf), "st%d %s", st + 1, nn);
		}
		else if (stripTouched && !stripBend)
			stripText(buf, sizeof(buf));  // (2026-11-05) the strip's name, while it is touched
		else if (pendingEngine >= 0)
			std::snprintf(buf, sizeof(buf), "> %s ?", instrumentAt(pendingEngine).label);
		else
			sonsText(buf, sizeof(buf));  // (2026-11-05) what plays: "JUNO+PROP ENS"
		buf[push::kDisplayBlockWidth - 1] = 0;  // (corr2 onde, O8)
		cv.setBlock(0, 3, buf);
		// A LEARN pad tapped: said until a control is turned (or the pad again).
		if (c.mod.learning >= 0) {
			char t[40];
			c.mod.learnText(t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
		}
		core::liveLearnLine(c.liveSet, cv);  // a LIVE encoder learning: the same
	}
	void commonLines(core::Canvas& cv) const {
		char name[24], buf[16];
		for (int i = 0; i < push::kEncoders; i++) {
			liveColumn(i, name, sizeof(name), buf, sizeof(buf));  // the LIVE page (its own by default)
			cv.setColumn(1, i, name);
			cv.setColumn(2, i, buf);
		}
	}

	// --- the LIVE page (core/Live.hpp): the eight encoders of Note ----------------------------
	core::Live& liveSet() { return c.liveSet; }
	const core::Live& liveSet() const { return c.liveSet; }
	bool livePage() const { return !paged() && mode == M_PLAY && !browseOpen; }
	/// The layer of a layer ref of the table (0 UPPER, 1 LOWER; "*" = the one
	/// edited), -1 = no layer ref.
	int liveLayer(int ref) const {
		if (!Canopee::modIsLayer(ref))
			return -1;
		int el = (ref - Canopee::kModLayerRef) / 100;
		return el >= kLayers ? c.focus : el;
	}
	/// What LIVE encoder `i` was given, as modRefOf() names it ("*" resolved), -1 = its own.
	int liveRefOf(int i) const {
		const core::ModTarget* m = c.liveSet.targetOf(modTable(), i);
		if (!m)
			return -1;
		int l = liveLayer(m->ref);
		return l >= 0 ? Canopee::modLayerRef(l, (m->ref - Canopee::kModLayerRef) % 100) : m->ref;
	}
	/// `f(surface, encoder)` with the page of target `m` shown and its layer
	/// edited, as its tab has them: the encoder that turns it there (-1 = none
	/// now). The page and the layer come back after (the audio thread only).
	/// (2026-11-04 fix) S1 / S2: that sound edited for the moment, as In / Out
	/// edit it (SonScope: in MORPH, UPPER's A or B, never the snapshot the
	/// Push edits now; S2 is no LOWER resting there); "*": the sound edited.
	template <class Fn>
	void liveOnPage(const core::ModTarget& m, Fn f) const {
		Surface* self = const_cast<Surface*>(this);
		int page = devPage;
		int el = Canopee::modIsLayer(m.ref) ? (m.ref - Canopee::kModLayerRef) / 100 : -1;
		const bool ins = Canopee::isInsRef(m.ref);  // (ultime v2_b) a main setting of an insert: INSERT of its layer
		if (ins)
			el = Canopee::lockTarget(m.ref).layer;
		self->devPage = ins ? tabs.page(core::TAB_FX, 1) : tabs.page(m.tab, devSubOfMod(m.tab, kModTabs.subOf(m.page)));
		auto find = [&]() {
			int want = ins ? Canopee::insLock(c.focus, Canopee::lockTarget(m.ref).index)
			         : el >= 0 ? Canopee::modLayerRef(c.focus, (m.ref - Canopee::kModLayerRef) % 100) : m.ref;
			int enc = -1;
			for (int e = 0; e < push::kEncoders && enc < 0; e++)
				if (modRefOf(e) == want)
					enc = e;
			f(*self, enc);
		};
		if (el == kUpper || el == kLower) {
			SonScope g(c, el);
			find();
		}
		else
			find();
		self->devPage = page;
	}
	/// LIVE encoder `i` given a control: as its tab turns it.
	void liveAssignedTurn(int i, int delta, bool fine, const Context& ctx) {
		const core::ModTable& t = modTable();
		const core::ModTarget* m = c.liveSet.targetOf(t, i);
		if (!m)
			return;
		if (modNative(*m)) {
			// A param of an engine: while that engine plays in its layer.
			Canopee::LockTarget lt = Canopee::lockTarget(m->ref);
			int nl = lt.kind == Canopee::LK_NATIVE ? c.nativeLayer(lt.layer, lt.engine) : -1;  // S2 in MORPH: UPPER (2026-11-04 fix)
			if (nl < 0) {
				guide.say("LIVE %d: %s plays nowhere now", i + 1, m->name);
				return;
			}
			lt.layer = nl;
			Host& h = c.hostOf(lt.layer, lt.engine);
			int p = lt.index;
			float lo = h.lo[p], hi = h.hi[p], v = h.get(p);
			v += h.stepped(p) ? (delta > 0 ? 1.f : -1.f) : (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			c.keepGesture(6000 + c.liveSet.target(i), m->name);
			c.locksAside();
			h.set(p, v < lo ? lo : (v > hi ? hi : v));
			c.sync(lt.layer);
			c.locksBack();
			return;
		}
		push::PushEvent none;
		liveOnPage(*m, [&](Surface& s, int e) {
			if (e < 0)
				return;
			c.playNext = s.playKindOf(e);
			c.keepGesture(6000 + c.liveSet.target(i), m->name);
			s.pageTurn(e, delta, fine, ctx, none);
		});
	}
	/// (v6 textures, POLLEN only) Note's eight encoders, when LIVE gives them
	/// nothing else, are GRAINS' first page (Pos Size Dens Spray Pitch Scan Shape
	/// Seed: the cloud played live), not CANOPEE's common filter and envelope
	/// (a page further, Device). The param of the edited sound, -1 = none.
	int pollenFirst(int i) const {
		if (variant != VAR_POLLEN || i < 0 || i >= push::kEncoders)
			return -1;
		const Host& h = edited();
		int p = h.firstParam(i);
		return p >= 0 && p < h.count ? p : -1;
	}
	/// Its name (the control of the engine's pages that has it) and its value.
	void pollenFirstText(int p, char* name, size_t ns, char* value, size_t vs) const {
		const Host& h = edited();
		const core::DeviceMap& m = h.pages();
		const core::DeviceControl* dc = nullptr;
		for (int pg = 0; pg < m.count && !dc; pg++)
			for (int k = 0; k < push::kEncoders; k++)
				if (m.pages[pg].control[k].param == p) {
					dc = &m.pages[pg].control[k];
					break;
				}
		if (ns)
			std::snprintf(name, ns, "%s", dc ? dc->name : "--");
		if (!vs)
			return;
		float lo = h.lo[p], hi = h.hi[p], v = h.get(p);
		if (h.stepped(p)) {
			if (!(dc && dc->steps && core::deviceStepName(dc->steps, static_cast<int>(std::lround(v - lo)), value, vs)))
				std::snprintf(value, vs, "%d", static_cast<int>(std::lround(v)));
		}
		else
			std::snprintf(value, vs, "%.0f%%", static_cast<double>(hi > lo ? (v - lo) / (hi - lo) * 100.f : 0.f));
	}
	/// An encoder of Note (or of Push Core's console): its control, with the Undo.
	void liveEncoder(int i, int delta, bool fine, const Context& ctx) {
		if (i < 0 || i >= core::kLiveAll)
			return;
		if (c.liveSet.assigned(i)) {
			liveAssignedTurn(i, delta, fine, ctx);
			return;
		}
		if (i >= push::kEncoders)
			return;  // page 2 (Core's deck): nothing of its own
		if (int p = pollenFirst(i); p >= 0) {  // (v6 textures, POLLEN) the cloud's own
			Host& h = edited();
			float lo = h.lo[p], hi = h.hi[p], v = h.get(p);
			v += h.stepped(p) ? (delta > 0 ? 1.f : -1.f) : (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			char name[16];
			pollenFirstText(p, name, sizeof(name), nullptr, 0);
			c.keepGesture(100 + i, name);
			c.locksAside();
			h.set(p, v < lo ? lo : (v > hi ? hi : v));
			c.sync(c.focus);
			c.locksBack();
			return;
		}
		if (const char* nn = nullptr; noteNative(i, &nn) >= 0) {  // (v6) SOURCE: the engine's own where a common is missing
			int p = noteNative(i);
			Host& h = edited();
			float lo = h.lo[p], hi = h.hi[p], v = h.get(p);
			v += h.stepped(p) ? (delta > 0 ? 1.f : -1.f) : (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			c.keepGesture(100 + i, nn);
			soundEdit([&] { h.set(p, v < lo ? lo : (v > hi ? hi : v)); });
			return;
		}
		c.keepGesture(100 + i, kCommonLabels[i]);
		commonEncoder(i, delta, fine);
	}
	/// (v6, final reanalysis) SOURCE: an encoder of Note whose common control the
	/// engine lacks (VP-330: Reso, Env Amt, LFO Rate "--") turns the engine's own
	/// settings instead, the first ones of its pages that no common turns, in
	/// order. -1 = the common (CANOPEE and POLLEN: as before).
	int noteNative(int i, const char** name = nullptr) const {
		if (variant != VAR_SOURCE || i < 0 || i >= C_COUNT || commonMapped(engine(), i))
			return -1;
		int k = 0;
		for (int j = 0; j < i; j++)
			k += !commonMapped(engine(), j);
		const Host& h = edited();
		const CommonMap& cm = kCommon[h.engine];
		const core::DeviceMap& m = h.pages();
		int seen = 0;
		for (int pg = 0; pg < m.count; pg++)
			for (const core::DeviceControl& dc : m.pages[pg].control) {
				int p = dc.param;
				if (p < 0 || p >= h.count || !h.sound(p) || !dc.name)
					continue;
				bool common = false;
				for (int s2 = 0; s2 < C_COUNT && !common; s2++)
					for (int t = 0; t < cm.slot[s2].count; t++)
						common = common || cm.slot[s2].t[t].param == p;
				bool twice = false;  // a control two pages show: once
				for (int pg2 = 0; pg2 <= pg && !twice; pg2++)
					for (const core::DeviceControl& d2 : m.pages[pg2].control) {
						if (&d2 == &dc)
							break;
						twice = twice || d2.param == p;
					}
				if (common || twice)
					continue;
				if (seen++ == k) {
					if (name)
						*name = dc.name;
					return p;
				}
			}
		return -1;
	}
	/// What Note shows over LIVE encoder `i`; its target in the table (-1 = its own).
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const core::ModTarget* m = c.liveSet.targetOf(modTable(), i);
		if (vs)
			value[0] = 0;
		if (!m) {
			if (int p = pollenFirst(i); p >= 0) {  // (v6 textures, POLLEN)
				pollenFirstText(p, name, ns, value, vs);
				return -1;
			}
			const char* nn = nullptr;
			if (int p = noteNative(i, &nn); p >= 0) {  // (v6) SOURCE: the engine's own
				const Host& h = edited();
				float lo = h.lo[p], hi = h.hi[p], v = h.get(p);
				std::snprintf(name, ns, "%s", nn);
				if (h.stepped(p))
					std::snprintf(value, vs, "%d", static_cast<int>(std::lround(v)));
				else
					std::snprintf(value, vs, "%.0f%%", static_cast<double>(hi > lo ? (v - lo) / (hi - lo) * 100.f : 0.f));
				return -1;
			}
			std::snprintf(name, ns, "%s", i >= 0 && i < push::kEncoders ? kCommonLabels[i] : core::Live::page2(i) ? "--" : "");
			if (i >= 0 && i < push::kEncoders)
				commonText(i, value, vs);
			return -1;
		}
		core::Live::nameOf(*m, name, ns);
		if (modNative(*m)) {
			Canopee::LockTarget lt = Canopee::lockTarget(m->ref);
			int nl = lt.kind == Canopee::LK_NATIVE ? c.nativeLayer(lt.layer, lt.engine) : -1;
			if (nl < 0) {
				std::snprintf(value, vs, "--");
				return c.liveSet.target(i);
			}
			const Host& h = c.hostOf(nl, lt.engine);
			int p = lt.index;
			float lo = h.lo[p], hi = h.hi[p], v = h.get(p);
			if (h.stepped(p))
				std::snprintf(value, vs, "%d", static_cast<int>(std::lround(v)));
			else
				std::snprintf(value, vs, "%.0f%%", static_cast<double>(hi > lo ? (v - lo) / (hi - lo) * 100.f : 0.f));
			return c.liveSet.target(i);
		}
		liveOnPage(*m, [&](Surface& s, int e) {
			if (e < 0) {
				std::snprintf(value, vs, "--");
				return;
			}
			char label[24];
			s.pageColumn(e, label, sizeof(label), value, vs);
		});
		return c.liveSet.target(i);
	}
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		c.liveSet.touch(i, down && livePage());
		if (!down || !livePage() || !deleteHeld)
			return;
		char msg[48];
		if (c.liveSet.assigned(i)) {
			c.keep("LIVE back");
			c.liveSet.reset(i);
		}
		c.liveSet.assignedText(i, modTable(), kCommonLabels[i], msg, sizeof(msg));
		say(msg);
	}
	void liveDevice(int q) {
		char msg[48];
		if (q == 0xFF && livePage() && c.liveSet.touched) {
			int s = c.liveSet.arm();
			if (c.liveSet.learning >= 0)
				c.liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			say(msg);
		}
		else if (q == 0 && c.liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", c.liveSet.learning + 1);
			c.liveSet.cancel();
			say(msg);
		}
	}
	/// Learning: the control of a tab (modRefOf) takes the place.
	bool liveLearn(int ref) {
		if (ref < 0 || !c.liveSet.learnWants(modTable(), ref))
			return false;
		char msg[48];
		c.keep("LIVE");
		c.liveSet.learnTurn(modTable(), ref);
		c.liveSet.assignedText(c.liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		say(msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!c.liveSet.takeAsk(s, index))
			return;
		c.keep("LIVE");
		c.liveSet.applyAsk(s, index, modTable());
		char msg[48];
		c.liveSet.askText(s, modTable(), s < core::kLiveSlots ? kCommonLabels[s] : "", msg, sizeof(msg));
		say(msg);
	}
	/// A setting of the FX tab (or Level) in eight characters.
	static void fxText(int k, float v, char* buf, size_t size) {
		switch (k) {
			case 1: std::snprintf(buf, size, "%s", v < 1.5f ? "I" : v < 2.5f ? "II" : "I+II"); break;
			case 3: std::snprintf(buf, size, "%s", kEchoNames[static_cast<int>(v) < 0 ? 0 : static_cast<int>(v) % kEchoTimes]); break;
			case 6: std::snprintf(buf, size, "%.1fs", static_cast<double>(v)); break;
			case Canopee::kFxPan:  // (2026-11-05) "C", "L40", "R100"
				if (std::fabs(v) < 0.005f)
					std::snprintf(buf, size, "C");
				else
					std::snprintf(buf, size, "%c%d", v < 0.f ? 'L' : 'R', static_cast<int>(std::lround(std::fabs(v) * 100.f)));
				break;
			case Canopee::kFxFine: std::snprintf(buf, size, "%+dct", static_cast<int>(std::lround(v))); break;
			// (2026-11-05, son) The detail: in Hz and ms.
			case Canopee::kFxEcHiCut:
			case Canopee::kFxRvDamp: {
				float hz = spacefx::hiCutHz(v);
				std::snprintf(buf, size, "%.1fk", static_cast<double>(hz * 0.001f));
				break;
			}
			case Canopee::kFxEcLoCut: {
				float hz = spacefx::loCutHz(v);
				if (hz <= 0.f)
					std::snprintf(buf, size, "off");
				else
					std::snprintf(buf, size, "%dHz", static_cast<int>(std::lround(hz)));
				break;
			}
			case Canopee::kFxRvPre: std::snprintf(buf, size, "%dms", static_cast<int>(std::lround(spacefx::preMs(v)))); break;
			case Canopee::kFxLfModel: {  // (lot2012 filtres2)
				const int m = core::ownFilterModel(v);
				std::snprintf(buf, size, "%s", m ? core::ownFilterName(m) : "OFF");
				break;
			}
			case Canopee::kFxLfCut: {
				const float hz = 20.f * std::exp2(10.f * v);
				if (hz < 1000.f)
					std::snprintf(buf, size, "%dHz", static_cast<int>(std::lround(hz)));
				else
					std::snprintf(buf, size, "%.1fk", static_cast<double>(hz * 0.001f));
				break;
			}
			case Canopee::kFxLfEnv: std::snprintf(buf, size, "%+.0f%%", static_cast<double>(v * 100.f)); break;
			case Canopee::kFxShAmt:  // (29/12)
			case Canopee::kFxShDec: core::shape::text(Canopee::shapeOfFx(k), v, buf, size); break;
			default: std::snprintf(buf, size, "%.0f%%", static_cast<double>(v * 100.f)); break;
		}
	}
	/// The value of common control `slot` of the sound edited, or (lot 7) of the layer's filter that takes it.
	void commonText(int slot, char* value, size_t vs) const {
		if (const int f = lfSlot(c.focus, slot); f >= 0)
			fxText(f, Canopee::fxGet(c.sound.layer[c.focus], f), value, vs);
		else if (c.sameEngineB(c.focus) && commonAlias(engine(), kCommon[engine()].slot[slot].t[0].param) == slot)
			core::fmtValue(core::FMT_PCT, commonShown(c.focus, slot), value, vs);
		else
			commonValue(edited(), slot, value, vs);
	}
	/// The label and the value of encoder `i` of the page shown (no lock).
	void pageColumn(int i, char* label, size_t ls, char* value, size_t vs) const {
		if (insPage()) {
			core::insertColumn(c.sound.layer[c.focus].ins, insSub(), i, label, ls, value, vs);
			if (vs > static_cast<size_t>(push::kDisplayColumnWidth))
				value[push::kDisplayColumnWidth] = 0;
			return;
		}
		int l = c.focus;
		const LayerSettings& L = c.sound.layer[l];
		label[0] = value[0] = 0;
		auto common = [&](int slot) {
			std::snprintf(label, ls, "%s", kCommonLabels[slot]);
			commonText(slot, value, vs);
		};
		auto fx = [&](int k) {
			std::snprintf(label, ls, "%s", Canopee::kFxNames[k]);
			fxText(k, Canopee::fxGet(L, k), value, vs);
		};
		switch (tabShown()) {
			case core::TAB_SOURCE:
				std::snprintf(label, ls, "%s", i == 2 ? kInstruments.list().name(c.editedInstrument(c.focus)) : kSourceLabels[i]);  // (jeu) the family, as RACINE and BRUME
				switch (i) {
					case 0: std::snprintf(value, vs, "%s", kCombineNames[c.combine()]); break;
					case 1: std::snprintf(value, vs, "%s", kSonNames[c.sonEdited()]); break;
					case 2: std::snprintf(value, vs, "%s", instrument().label); break;
					case 3:
						if (soundIndex[l] >= 0 && soundIndex[l] < edited().presets())
							edited().presetName(soundIndex[l], value, vs);
						else
							std::snprintf(value, vs, "%s", edited().presets() > 0 ? "--" : (edited().drawsOwn() || (variant == VAR_SOURCE && engine() == E_CHOIR)) ? "DRAW >" : "none");
						break;
					// (2026-11-05) On = not muted; SON 2 in 1 SON: off (COMBINE)
					case 4:
						std::snprintf(value, vs, "%s", c.editSnap(l) ? "--" : (!L.on && !(l == kUpper && c.empty()) ? "off" : mutePend[l] >= 0 ? (mutePend[l] ? "MUTE>bar" : "on>bar") : (c.mute[l] ? "MUTE" : "on")));
						break;
					case 5: std::snprintf(value, vs, "%+d", L.octave); break;
					case 6: std::snprintf(value, vs, "%+d", L.transpose); break;
					default: {
						int id = kCommon[c.sound.a[l].engine].detune;
						if (id >= 0)
							core::fmtValue(core::FMT_BIP, 2.f * c.hostA(l).norm(id) - 1.f, value, vs);  // (corr surface) percent
						else
							std::snprintf(value, vs, "--");
						break;
					}
				}
				break;
			case core::TAB_FILTRE:
				if (filtreFx(i) >= 0)  // (lot2012 filtres2) the layer's filter
					fx(filtreFx(i));
				else if (i < 3)
					common(C_CUTOFF + i);
				break;
			case core::TAB_AMPLI:
				if (i < 4)
					common(C_ATTACK + i);
				else if (i == 4)
					fx(8);
				else if (i == 5)
					fx(Canopee::kFxInsDose);
				else if (i == 6)
					fx(Canopee::kFxPan);  // (2026-11-05)
				else
					fx(Canopee::kFxFine);
				break;
			case core::TAB_FX:
				if (sendPage() && i >= 2) {  // (2026-11-05) SEND/DUCK (final: the sends as the FX settings, with their locks)
					std::snprintf(label, ls, "%s", Canopee::kSendDuckNames[i]);
					Canopee::sdText(i, i == 6 ? c.duckRelOf(L.fx.duckRelease) : Canopee::sdGet(L.fx, i), value, vs);  // (corr2 melodie, M12)
				}
				else if (fxAt(i) >= 0)
					fx(fxAt(i));
				break;
			case core::TAB_MOD:
				if (i == 0)
					common(C_LFO);
				else if (i == 1) {
					const char* w = edited().wheelName();
					std::snprintf(label, ls, "%s", w ? w : "Wheel");
					if (w)
						std::snprintf(value, vs, "%.0f%%", static_cast<double>(edited().wheelGet() * 100.f));
					else
						std::snprintf(value, vs, "--");
				}
				else if (i == 2) {
					// What the pressure moves on this engine (never hidden).
					std::snprintf(label, ls, "%s", core::words::kPressTo);
					core::words::pressShort(edited().pressureWhat(), value, vs);  // (corr surface, B1) a word that holds in 8 ("VCF", not "VCF of e")
				}
				else if (i >= 3 && i <= 5 && subShown() == 0) {  // (ultime) the LFO of the routes
					static const char* const kLfoLabels[3] = {"ModRate", "ModShape", "ModSync"};  // the routes' LFO (encoder 1 is the engine's)
					std::snprintf(label, ls, "%s", kLfoLabels[i - 3]);
					routeLfo.knobText(i - 3, value, vs);
				}
				break;
			case core::TAB_PAS:
				if (subShown() == kPasGen) {  // (ultime) PAS 2/6 GEN
					std::snprintf(label, ls, "%s", i ? kGenLabels[i] : core::families::styleFamily(kGenStyleNames[c.lines.style % GS_COUNT]));  // (familles)
					switch (i) {
						case 0: std::snprintf(value, vs, c.lines.jazz && jazzVoiced(c.lines.style % GS_COUNT) ? "%s+JV" : "%s", kGenStyleNames[c.lines.style % GS_COUNT]); break;  // (lot1512 son, 6) +JV: the jazz voicings
						case 1: std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(genDensity * 100.f))); break;
						case 2: std::snprintf(value, vs, "%s", kGenSoundSourceNames[genSoundSrc < 0 || genSoundSrc >= GSS_COUNT ? 0 : genSoundSrc]); break;
						case 3: std::snprintf(value, vs, "%s", kGenKeepNames[genKeep < 0 || genKeep >= GK_COUNT ? 0 : genKeep]); break;
						case 4: std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(genNative * 100.f))); break;  // (r2)
						case 5:
							if (genEngines == GE_ALL)
								std::snprintf(value, vs, "%s %d", kGenEnginesNames[GE_ALL], genAllCount());  // (lot 0812B, A15) the number drawn
							else
								std::snprintf(value, vs, "%s", kGenEnginesNames[genEngines < 0 || genEngines >= GE_COUNT ? 0 : genEngines]);
							break;
						case 6: std::snprintf(value, vs, "%s", kGenTargetNames[genTarget < 0 || genTarget >= GT_COUNT ? 0 : genTarget]); break;
						case 7: std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(c.lines.mutate * 100.f))); break;
						default: break;
					}
				}
				else if (subShown() == 0) {
					std::snprintf(label, ls, "%s", kSeqPushLabels[i]);
					switch (i) {
						case 0: std::snprintf(value, vs, "%d", c.seq.length); break;
						case 1: std::snprintf(value, vs, "%s", kRateNames[c.seq.rate]); break;
						case 2: std::snprintf(value, vs, "%.0f%%", static_cast<double>(c.seq.gate * 100.f)); break;
						case 3: std::snprintf(value, vs, "%s", seqPend ? (seqAsked() ? "on>bar" : "off>bar") : (c.seq.playing ? "on" : "off")); break;  // (v10) the state asked
						case 4: std::snprintf(value, vs, "%s", kLineKindNames[c.lines.kind % LN_COUNT]); break;
						case 5:
							if (c.lines.duo())
								std::snprintf(value, vs, "%d", c.seqLo.length);
							else
								std::snprintf(value, vs, "--");
							break;
						case 6: std::snprintf(value, vs, "%s", kUpKindNames[c.lines.up % UP_COUNT]); break;  // (2026-12-10) S1 Line
						default: break;  // (ultime) Style and Mutate: PAS 2/6 GEN
					}
				}
				else {
					std::snprintf(label, ls, "%s", i == 6 ? "Arp<Lnk" : kArpLabels[i]);  // (ultime) ARP<LINK
					if (i == 6)
						std::snprintf(value, vs, "%s", c.arpLink ? "ON" : "OFF");
					switch (i) {
						case 0: std::snprintf(value, vs, "%s", c.arp.on ? "on" : "off"); break;
						case 1: std::snprintf(value, vs, "%s", kArpModeNames[c.arp.mode]); break;
						case 2: std::snprintf(value, vs, "%s", kRateNames[c.arp.rate]); break;
						case 3: std::snprintf(value, vs, "%.0f%%", static_cast<double>(c.arp.gate * 100.f)); break;
						case 4: std::snprintf(value, vs, "%d", c.arp.octaves); break;
						case 5: std::snprintf(value, vs, "%s", c.arp.latch ? "on" : "off"); break;
						case 7: strumText(c.sound.strum, value, vs); break;  // (SONS4)
						default: break;
					}
				}
				break;
			case core::TAB_MACHINE:
				if (subShown() == kMachineVoicesSub) {  // (lot1512 ondebasse) VOICES
					std::snprintf(label, ls, "%s", kVoicesLabels[i]);
					switch (i) {
						case 0: std::snprintf(value, vs, "%s", kVoiceNames[L.voice < 0 || L.voice > 2 ? 0 : L.voice]); break;
						case 1: std::snprintf(value, vs, "%s", kPrioNames[L.prio < 0 || L.prio > 2 ? 0 : L.prio]); break;
						case 2:
							if (L.glide <= 0.f)
								std::snprintf(value, vs, "off");
							else
								std::snprintf(value, vs, "%d ms", static_cast<int>(std::lround(L.glide * 1000.f)));
							break;
						case 3: std::snprintf(value, vs, "%s", L.glideLegato ? "LEGATO" : "ALWAYS"); break;
						default: break;
					}
					break;
				}
				if (subShown() == 1) {
					std::snprintf(label, ls, "%s", kMachine2Labels[i]);
					switch (i) {
						case 0: std::snprintf(value, vs, "%s", c.autoStore ? "ON" : "OFF"); break;
						case 1: std::snprintf(value, vs, "%s", latch ? "ON" : "OFF"); break;
						case 2: std::snprintf(value, vs, "%s", kLayoutNames[layout]); break;
						case 3: std::snprintf(value, vs, "%s", kVoicingNames[voicing]); break;
						case 4: std::snprintf(value, vs, "%s", theory::flavorName(kAllFlavors[flavor & 7])); break;
						case 5: std::snprintf(value, vs, "%s", lead ? "ON" : "OFF"); break;
						case 6: std::snprintf(value, vs, "%s", kRackNrgNames[c.rackNrg < 0 || c.rackNrg >= RN_COUNT ? 0 : c.rackNrg]); break;
						case 7: std::snprintf(value, vs, "%+d%%", static_cast<int>(std::lround(c.energyOwn * 100.f))); break;
						default: break;
					}
					break;
				}
				std::snprintf(label, ls, "%s", kMachineLabels[i]);
				switch (i) {
					case 1: std::snprintf(value, vs, "%s%d", theory::noteName(c.sound.split % 12), c.sound.split / 12 - 1); break;
					case 2: std::snprintf(value, vs, "%d", c.sound.velSplit); break;
					case 3: std::snprintf(value, vs, "%+.2f", static_cast<double>(c.sound.balance)); break;
					case 4:  // the morph SON 1 > SON 2 (2026-11-05: "--" but in MORPH, where it plays)
						if (c.combine() == CB_MORPH)
							std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(c.morphTarget * 100.f)));
						else
							std::snprintf(value, vs, "--");
						break;
					case 5: std::snprintf(value, vs, "%s", Canopee::kMorphNames[c.morphTime < 0 ? 0 : c.morphTime % Canopee::kMorphTimes]); break;
					case 6: std::snprintf(value, vs, "%s", core::kRateNames[core::clampRate(c.rateKnob)]); break;
					case 0:
						if (c.masterOut) {  // (corr2 melodie, M11)
							core::fmtValue(core::FMT_PCT, c.master, value, vs);
							break;
						}
						fxText(8, L.level, value, vs);
						break;
					default: fxText(8, L.level, value, vs); break;
				}
				break;
			default: break;
		}
		label[push::kDisplayColumnWidth < static_cast<int>(ls) ? push::kDisplayColumnWidth : ls - 1] = 0;
		value[push::kDisplayColumnWidth < static_cast<int>(vs) ? push::kDisplayColumnWidth : vs - 1] = 0;
	}
	static const char* kModeNames_(int m) { return canopee::kModeNames[m < 0 || m >= LM_COUNT ? 0 : m]; }
	/// A lock of the step held, in eight characters.
	void lockText(int id, float stored, char* buf, size_t size, bool column = false) const {
		const float v = c.stepPlayed(id, stored);
		Canopee::LockTarget t = Canopee::lockTarget(id);
		switch (t.kind) {
			case Canopee::LK_NATIVE: {
				const Host& h = c.hostOf(t.layer, t.engine);
				if (otherDial(id) >= 0)
					core::fmtValue(core::FMT_PCT, v, buf, size);
				else
					std::snprintf(buf, size, "%.2f", static_cast<double>(h.lockValue(t.index, v)));
				break;
			}
			case Canopee::LK_FX: {
				LayerSettings tmp = c.sound.layer[t.layer];
				Canopee::fxSetNorm(tmp, t.index, v);
				fxText(t.index, Canopee::fxGet(tmp, t.index), buf, size);
				break;
			}
			case Canopee::LK_INS: {  // (ultime v2_b) the setting's own words
				int fx, k;
				core::insertModAt(t.index, fx, k);
				float lo, hi;
				bool st;
				core::insertModRange(c.sound.layer[t.layer].ins, fx, k, lo, hi, st);
				float x = lo + (hi - lo) * v;
				core::insertValueText(fx, k, st ? std::round(x) : x, buf, size);
				break;
			}
			default:
				if (pseudoLock(id))  // (lot 1512, verrous) RATCH / VEL: their number
					std::snprintf(buf, size, "%s%d", id == kLockRatch ? "x" : "", pseudoByte(v));
				else
					core::fmtValue(core::FMT_PCT, v, buf, size);  // (corr surface) percent
				break;
		}
		if (column) core::offsetColumn(buf, size, stored);
		else core::offsetText(buf, size, stored);
	}
	/// A page of Device: the eight controls on lines 2-3, a lock marked '*'
	/// with its value while a step is held (Clip).
	void renderPage(core::Canvas& cv, const Context& ctx) const {
		char label[24], value[24];
		if (cvInPage()) {
			c.mod.drawInPage(cv, modTable());
			return;
		}
		if (cvOutPage()) {
			c.mod.drawOutPage(cv, modTable());
			return;
		}
		const Seq::Step* held = mode == M_STEP && heldStep >= 0 ? &line().step[heldStep] : nullptr;
		// (2026-11-04) PAS 3/4 CLIP: the old row; PAS 4/4 STEP: the step held.
		if (clipPage()) {
			for (int e = 0; e < push::kEncoders; e++) {
				value[0] = 0;
				switch (e) {
					case 0: std::snprintf(value, sizeof(value), "%s", c.lines.duo() || c.melTwo() ? (lineNow() == 2 ? "S2" : lineNow() == 1 ? "MEL" : "S1") : "--"); break;
					case 1: std::snprintf(value, sizeof(value), "%d", line().length); break;
					case 2:
					case 3: std::snprintf(value, sizeof(value), "%s", stepRecording(ctx) ? "rec" : "--"); break;
					case 4: std::snprintf(value, sizeof(value), "%+d", octave); break;
					default: break;
				}
				cv.setColumn(1, e, kClipLabels[e]);
				cv.setColumn(2, e, value);
			}
			return;
		}
		if (chainPage()) {  // (2026-11-04) PAS 5/5 CHAIN: of the scene playing
			chainColumns(cv, 0);
			leashColumns(cv, 2);  // (2026-12-10) the leash of DRIFT, of the machine
			autoColumns(cv, 4);  // (2026-12-10) AUTO, of the machine
			return;
		}
		if (stepPage()) {
			if (held) {
				char nn[16];
				stepNotes(*held, nn, sizeof(nn));
				core::drawAttrs(cv, attrsOf(*held), stepLimits(), nn, kCondNames);
			}
			else
				for (int e = 0; e < push::kEncoders; e++) {
					cv.setColumn(1, e, core::kAttrNames[e]);
					cv.setColumn(2, e, "--");
				}
			return;
		}
		if (nativeSub() >= 0) {
			int sub = nativeSub();
			if (sub == 0) {
				// The engine's own first page, as its instrument draws it.
				core::Canvas own;
				edited().render(own, ctx);
				std::memcpy(cv.lines[1], own.lines[1], sizeof(cv.lines[1]));
				std::memcpy(cv.lines[2], own.lines[2], sizeof(cv.lines[2]));
				for (int i = 0; i < push::kEncoders; ++i) {
					const int k = commonAlias(engine(), edited().firstParam(i));
					if (k < 0 || lfSlot(c.focus, k) >= 0) continue;
					commonText(k, value, push::kDisplayColumnWidth + 1);
					cv.setColumn(2, i, value);
				}
			}
			else if (const core::DevicePage* pg = edited().shownPages().at(sub)) {
				HostParams hp(const_cast<Host&>(edited()));
				for (int e = 0; e < push::kEncoders; e++) {
					const core::DeviceControl& dc = pg->control[e];
					cv.setColumn(1, e, dc.param >= 0 ? core::deviceName(dc, hp) : "");  // (familles)
					value[0] = 0;
					// (lot 1412) The engine's own words first (ONDE: units, "~" while a link moves it).
					const int k = dc.param < 0 ? -1 : commonAlias(engine(), edited().pageParam(dc.param));
					if (k >= 0 && !edited().stepped(edited().pageParam(dc.param)) && lfSlot(c.focus, k) < 0)
						commonText(k, value, push::kDisplayColumnWidth + 1);
					else if (dc.param >= 0 && !edited().paramText(dc.param, value, push::kDisplayColumnWidth + 1))
						core::deviceValue(dc, hp, value, push::kDisplayColumnWidth + 1);
					cv.setColumn(2, e, value);
				}
			}
		}
		else
			for (int e = 0; e < push::kEncoders; e++) {
				pageColumn(e, label, sizeof(label), value, sizeof(value));
				cv.setColumn(1, e, label);
				cv.setColumn(2, e, value);
			}
		if (insPage())
			c.layer[c.focus].ins.markShown();  // finger on encoder 1 + New = its DICE
		// (fix4, gestes) INSERT 2 with no effect chosen stayed blank: it says where
		// to choose one, in the words of every machine (core/Insert.hpp).
		if (insPage())
			core::insertDrawEmpty(cv, c.sound.layer[c.focus].ins, insSub());
		if (!held)
			return;
		// A step held: its locks over the values.
		for (int e = 0; e < push::kEncoders; e++) {
			int id = stepDial(held->locks, lockIdOf(e));
			if (id < 0 || !held->locks.has(id))
				continue;
			char name[16];
			std::memcpy(name, cv.lines[1] + e * (push::kDisplayColumnWidth + 1), push::kDisplayColumnWidth);
			name[push::kDisplayColumnWidth] = 0;
			for (int k = push::kDisplayColumnWidth - 1; k >= 0 && name[k] == ' '; k--)
				name[k] = 0;
			std::snprintf(label, sizeof(label), "%.7s*", name);
			cv.setColumn(1, e, label);
			lockText(id, held->locks.get(id, 0.f), value, sizeof(value), true);
			cv.setColumn(2, e, value);
		}
	}
	void render(core::Canvas& cv, const Context& ctx) const {
		using push::ButtonColor;
		using push::Led;
		using push::PushColor;
		refreshTabs();
		headLine(cv, ctx);
		char buf[40];
		// Scene buttons: the eight scenes (Repeat held: the rates of the roll).
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int i = session::buttonPattern(b);  // (patterns32) the rack's page shown
			if (repeatHeld)
				cv.setScene(b, b == c.rollRate ? ButtonColor::Red : ButtonColor::Amber, b == c.rollRate ? Led::Full : Led::Dim);
			else if (i == c.sceneQueued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (c.sceneQueued < 0 && i != c.scene && i == c.chain.next(c.scene) && c.sceneUsed(i))
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);  // (2026-11-04) where the chain goes next
			else if (i == c.scene && c.sceneUsed(i))
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (c.sceneUsed(i))
				cv.setScene(b, ButtonColor::Amber, Led::Dim);
			else
				cv.setScene(b, ButtonColor::Off, Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, ctx.shift);
		machine::drawHeld(cv, push::Button::Delete, deleteHeld);
		machine::drawHeld(cv, push::Button::Duplicate, duplicateHeld);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		machine::drawHeld(cv, push::Button::Accent, mode == M_STEP && heldStep >= 0 && line().step[heldStep].accent);
		cv.setButton(push::Button::Undo, c.undo.canUndo() || c.undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Note, mode == M_PLAY && !paged() ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Clip, mode == M_STEP ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, mode == M_TRACK ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Repeat, repeatHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Quantize, offGrid(line()) > 0 ? Led::Full : Led::Dim);  // (réanalyse 3) lit: steps off the grid
		cv.setButton(push::Button::Record, c.seq.record ? (ctx.running ? Led::Blink : Led::Full) : Led::Dim);  // (lot 2012, record) every mode
		// In = SON 1, Out = SON 2: the sound edited lit.
		cv.setButton(push::Button::In, c.sonEdited() == 0 ? Led::Full : Led::Dim);
		// (2026-11-05) 1 SON: Out dark (no second sound), full while SON 2 is prepared.
		cv.setButton(push::Button::Out, c.sonEdited() == 1 ? Led::Full : (c.combine() == CB_ONE ? Led::Off : Led::Dim));
		cv.setButton(push::Button::Mute, muteHeld || c.mute[0] || c.mute[1] ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Solo, soloHeld || c.soloOn() >= 0 ? Led::Full : Led::Dim);
		if (fillByAccent || c.filling())
			cv.setButton(push::Button::Accent, Led::Full);

		// The pads: those of the mode (the engine's buttons on "+" from Note or Track).
		switch (mode) {
			case M_TRACK: drawConsole(cv); break;
			case M_STEP:
				drawSteps(cv, ctx);
				drawKeyboard(cv, ctx, kKeyRows);
				break;
			default:
				drawKeyboard(cv, ctx, layout == PL_CHORDS ? kKeyRows : (layout == PL_GESTES ? push::kPadRows - 1 : push::kPadRows));
				if (layout == PL_CHORDS)
					drawChordRows(cv, ctx);
				if (layout == PL_GESTES)
					drawGestures(cv);
				break;
		}
		if (engineView()) {
			drawKeyboard(cv, ctx, kKeyRows);
			drawEngineButtons(cv, ctx);
		}

		// The row above the pads, and line 4 that names it; lines 2-3.
		if (paged()) {
			core::drawTabs(cv, tabs, devPage, c.sonEdited() ? ButtonColor::Red : ButtonColor::Amber);
			core::tabsLine(cv, tabs, devPage);
			renderPage(cv, ctx);
			if (cvPage())
				c.mod.drawPads(cv, cvOutPage(), kHue);  // row 8: LEARN
			if (keepPage())  // (r2) row 8: KEEP, pad 1 the sound, pad 2 the chords (lit = kept)
				for (int col = 0; col < push::kPadCols; col++)
					cv.setPad(core::kModPadRow, col,
					          col == 0 ? (genKeep == GK_SOUND ? PushColor::White : PushColor::Grey)
					                   : col == 1 ? (genKeep == GK_CHORDS ? PushColor::White : PushColor::Grey) : PushColor::Off);
		}
		else if (mode == M_STEP) {
			// (2026-11-04) The row = the eight tabs, a step held or not (none
			// shown, all dim); a line per layer: Left / Right = UPPER's, LOWER's.
			core::drawTabs(cv, tabs, 0, c.editSnap(c.focus) ? ButtonColor::Red : ButtonColor::Amber);
			core::tabsLine(cv, tabs, 0);
			if (c.melTwo()) {  // (corr3) the MELODY line is reached by the arrows too: lit = a line that way
				const bool low = c.lines.duo() && c.combine() != CB_MORPH;
				cv.arrows = true;
				cv.setButton(push::Button::Left, lineNow() > 0 ? Led::Full : Led::Dim);
				cv.setButton(push::Button::Right, lineNow() == 0 || (lineNow() == 1 && low) ? Led::Full : Led::Dim);
			}
			else if (c.lines.duo() && c.combine() != CB_MORPH) {  // (fix4) MORPH: one line, the arrows do nothing (dark, Core's)
				cv.arrows = true;
				cv.setButton(push::Button::Left, c.focus == kUpper ? Led::Full : Led::Dim);
				cv.setButton(push::Button::Right, c.focus == kLower ? Led::Full : Led::Dim);
			}
			else
				core::pageArrows(cv, viewPage(), stepPages());  // (2026-11-19, MIX) the pages of 32 steps
			if (heldStep >= 0) {
				const Seq::Step& s = line().step[heldStep];
				char nn[16];
				stepNotes(s, nn, sizeof(nn));
				core::drawAttrs(cv, attrsOf(s), stepLimits(), nn, kCondNames);
			}
			else {
				// The notes of the eight steps of the encoders: their number over
				// their notes (a touched encoder in brackets).
				for (int i = 0; i < 8; i++) {
					int st = noteStep(i);
					const Seq::Step& s = line().step[st];
					bool touched = (guide.touched >> i & 1u) != 0;
					std::snprintf(buf, sizeof(buf), touched ? "[%d%s]" : "%d%s", st + 1, s.accent ? "a" : (s.locks.count() ? "*" : ""));
					buf[8] = 0;
					cv.setColumn(1, i, buf);
					if (st >= line().len())
						std::snprintf(buf, sizeof(buf), "..");
					else
						stepNotes(s, buf, sizeof(buf));
					cv.setColumn(2, i, buf);
				}
			}
		}
		else {
			// Note and Track: (2026-11-05, the charter § live 6 and 10) Note's row =
			// the switches of playing (lit = on; LAYOUT VOICING FLAVOUR lit dim,
			// a tap = the next one); Track's row = SON 1, SON 2 (lit = edited,
			// red = muted). Track's encoders = the table of the two sounds.
			auto lit = [&](int i, bool on) { cv.setLower(i, on ? ButtonColor::Green : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
			if (mode == M_TRACK) {
				for (int son = 0; son < kLayers; son++) {
					int l = c.sonLayer(son);
					bool none = son == 1 && (c.combine() == CB_ONE);
					bool muted = !(son == 1 && c.combine() == CB_MORPH) && c.mute[l];
					bool waits = !(son == 1 && c.combine() == CB_MORPH) && (mutePend[l] >= 0 || (soloPend != kNoSoloPend && (soloPend == l || c.solo == l)));
					cv.setLower(son, muted ? ButtonColor::Red : (none ? ButtonColor::Amber : ButtonColor::Green),
					            waits ? Led::Blink : c.sonEdited() == son ? Led::Full : Led::Dim);  // (fix4) blinks while a mute waits
				}
				core::rowLine(cv, kTrackLowerNames);
				for (int i = 0; i < push::kEncoders; i++) {
					char label[16], value[16];
					trackColumn(i, ctx.shift, label, sizeof(label), value, sizeof(value));
					cv.setColumn(1, i, label);
					cv.setColumn(2, i, value);
				}
			}
			else {
				lit(PLO_LATCH, latch);
				cv.setLower(PLO_LAYOUT, ButtonColor::Amber, layout != PL_CHORDS ? Led::Full : Led::Dim);
				cv.setLower(PLO_VOICING, ButtonColor::Amber, voicing != V_CLOSE ? Led::Full : Led::Dim);
				cv.setLower(PLO_FLAVOR, ButtonColor::Amber, layout == PL_ONEFINGER ? Led::Full : Led::Dim);
				lit(PLO_LEAD, lead);
				lit(PLO_ARP, c.arp.on);
				// (v6) SEQ: green = plays; red blinking = cut (the line is silent);
				// blinking toward what waits for the bar.
				if (seqPend)
					cv.setLower(PLO_SEQ, c.seq.playing ? ButtonColor::Amber : ButtonColor::Green, Led::Blink);
				else if (!c.seq.playing && seqWritten())
					cv.setLower(PLO_SEQ, ButtonColor::Red, Led::Blink);
				else if (!c.seq.playing)
					lit(PLO_SEQ, false);
				else
					lit(PLO_SEQ, true);
				cv.setLower(PLO_FILL, c.filling() ? ButtonColor::Red : ButtonColor::Amber, c.filling() ? Led::Full : Led::Dim);
				commonLines(cv);
				core::rowLine(cv, kPlayLowerNames);
			}
		}
		modMarks(cv);
		if (browseOpen)
			drawBrowsePads(cv);
		// New: lit while MUTATE has varied the line edited (Delete + New goes back).
		{
			// (r2, jeu.md J10) Dim at rest, as every machine (full was "a variation
			// in place" here, "held" elsewhere); blinks while something waits.
			bool waits = pendKind != PEND_NONE;
			bool blink = waits && std::fmod(blinkClock, 0.25f) < 0.125f;  // (ultime) waiting for the bar
			cv.setButton(push::Button::New, newHeld ? Led::Full : (waits ? (blink ? Led::Full : Led::Off) : Led::Dim));
		}
		// Shift + New held: the bottom row = the eight styles of GEN, row 2 = the kinds of MUTATE.
		if (newHeld) {
			core::pageArrows(cv, stylePager.page, core::StylePager::pages(GS_COUNT));  // (v2 styles melo)
			// (02/12) the names of the page: showStylePage, after the legend (below)
			static const PushColor kStyleHue[8] = {PushColor::Cyan,   PushColor::Green, PushColor::Amber, PushColor::Sky,
			                                       PushColor::Orchid, PushColor::Red,   PushColor::Yellow, PushColor::Turquoise};
			for (int col = 0; col < push::kPadCols; col++) {
				int st = stylePager.styleAt(col, GS_COUNT);  // (v2 styles melo) the page shown
				cv.setPad(0, col, st < 0 ? PushColor::Off : st == c.lines.style ? PushColor::White : push::dim(kStyleHue[col % 8]));
				int k = mutKindOfPad(col, mutRowAll);
				cv.setPad(1, col, k == MUT_ALL ? PushColor::White : (k >= 0 ? PushColor::Orange : PushColor::Off));
			}
			core::drawStyleRow3(cv, stylePager, GS_COUNT, c.lines.style, PushColor::Sky);  // (lot 1212 styles) row 3: the page after
		}
		condBottom(cv);  // (lot 1512, verrous) the conditions of the held step's locks, on line 4
		guide.apply(cv, ctx.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, ctx); });
		if (newHeld)  // (02/12) the names of the styles of the page over row 1, as every machine
			core::showStylePage(cv, stylePager, GS_COUNT, [](int s) { return kGenStyleNames[s]; });
	}
	/// While the house list is open: categories (rows 8-7), machines (rows 6-5).
	void drawBrowsePads(core::Canvas& cv) const {
		using push::PushColor;
		for (int i = 0; i < 16; i++) {
			int row = 7 - i / 8, col = i % 8;
			cv.setPad(row, col, i >= CAT_COUNT ? PushColor::Off : i == browseCat ? PushColor::White : push::dim(kCategoryHues[i]));
		}
		int machines[E_COUNT + 1];
		int n = c.library.machinesIn(browseCat, machines);
		for (int i = 0; i < 16; i++) {
			int row = 5 - i / 8, col = i % 8;
			PushColor hue = PushColor::Off;
			if (i == 0)
				hue = browseMachine < 0 ? PushColor::White : PushColor::Grey;
			else if (i - 1 < n) {
				int m = machines[i - 1];
				PushColor mh = m == kOwnMachine ? kLayerHue[0] : kEngines[m].hue;
				hue = browseMachine == m ? PushColor::White : push::dim(mh);
			}
			cv.setPad(row, col, hue);
		}
	}
	/// A layer whose engine has its own arpeggiator switched on.
	bool hasNativeArp(int l) const {
		const Host& h = c.hostA(l);
		switch (h.engine) {
			case E_JUPITER8: return h.get(jupiter8::P_ARP_MODE) != jupiter8::ARP_OFF;
			case E_JP8000: return h.get(jp8000::P_ARP_ON) > 0.5f;
			case E_NORDLEAD: return h.get(lead2::P_ARP) != lead2::ARP_OFF;
			case E_MONOPOLY: return h.get(monopoly::ARP_PARAM) != monopoly::ARP_OFF;
			default: return false;
		}
	}
	/// The display name of a library item: 8 characters.
	void itemName(int i, char* buf, size_t size) const {
		const LibraryItem& it = c.library.item[i];
		if (it.machine == kOwnMachine) {
			std::snprintf(buf, size, "%.8s", it.index >= 0 && it.index < kOwnCount ? own[it.index].name : "");
			return;
		}
		c.hostOf(c.focus, it.machine).presetName(it.index, buf, size);
	}

	/// The names of the buttons (Select, Shift: core/Guide.hpp). The rows of
	/// pads are counted from the bottom (row 1 = the bottom row).
	void legend(core::Legend& l, bool shiftLayer, const Context& ctx) const {
		char name[9];
		for (int b = 0; b < push::kSceneButtons; b++) {
			if (repeatHeld) {
				l.setScene(b, "ROLL", core::kRepeatRateNames[b]);
				continue;
			}
			const int i = session::buttonPattern(b);  // (patterns32) the rack's page shown
			std::snprintf(name, sizeof(name), "SCENE %s", session::sceneTag(i));
			const char* state = !c.sceneUsed(i) ? "empty" : i == c.sceneQueued ? "next" : i == c.scene ? "play" : "";
			char chained[12];
			if (c.sceneUsed(i) && i != c.sceneQueued && c.chain.chained(i)) {  // (2026-11-04) where it goes: "play>S2"
				std::snprintf(chained, sizeof(chained), "%s>%s", state, session::sceneTag(c.chain.next(i)));
				state = chained;
			}
			l.setScene(b, name, state);
		}
		if (shiftLayer) {
			if (mode == M_STEP && !paged())
				l.setHint("SHIFT + step = soft note (vel 40)  + enc = octave  Undo = redo");
			else if (mode == M_TRACK && !paged())  // (lot 0812C, gestes, E2) Track: Shift is the second set, not fine
				l.setHint("SHIFT + enc = set 2 (Rev Echo Cho Fine)  +scene = now");
			else
				l.setHint("SHIFT: fine  +strip = bend  +scene = now  +Accent = FILL");
			l.setHint2(c.combine() == CB_ONE ? "Shift+Out = DOUBLE (SOUND 1 onto SOUND 2, ENSEMBLE)" : "Shift+In = SOUND 2 onto SOUND 1  Shift+Out = SOUND 1 onto SOUND 2");
			return;
		}
		if (paged() || mode == M_STEP) {  // Clip too (2026-11-04): the tabs
			for (int t = 0; t < core::TAB_COUNT; t++)
				if (tabs.active(t))
					l.setLower(t, t == core::TAB_PLUS ? tabs.plusName : core::kTabNames[t], paged() && tabShown() == t ? "here" : "");
		}
		else  // (2026-11-05) Note's row: the switches; Track's: the two sounds
			for (int i = 0; i < push::kRowButtons; i++)
				l.setLower(i, mode == M_TRACK ? kTrackLowerNames[i] : kPlayLowerNames[i], i == PLO_FILL && mode != M_TRACK ? "held" : "");
		if (paged()) {
			if (cvInPage())
				l.setHint("%s", core::kModInHint);
			else if (cvOutPage())
				l.setHint("%s", core::kCvOutHint);
			else if (insPage())
				l.setHint("%s", insSub() == 1 ? core::kInsert2Hint : core::kInsertHint);
			else if (sendPage())  // (2026-11-05)
				l.setHint("1-2 REVERB ECHO (Core)  3-8 duck  Device = CORE BUSES  own: FX 1");
			else if (clipPage())  // (2026-11-04) the row of Clip, on the encoders
				l.setHint("SEQ CLIP: LINE LEN REST TIE OCT  (REST/TIE: step record)");
			else if (stepPage())
				l.setHint("SEQ STEP: hold a step: NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE");
			else if (chainPage())  // (2026-11-04)
				l.setHint("CHAIN: Next Times  AUTO: Trig Every Chance Mode (5-8)");
			else if (mode == M_STEP)
				l.setHint("hold a step + encoder = its lock  Delete too = unlock  Clip=back");
			else if (tabShown() == core::TAB_PLUS)
				l.setHint("row 8 engine row  7 its Shift row  6 its scenes  1-4 keys");
			else if (paged() && tabShown() == core::TAB_FX && subShown() == kFxSendsSub)  // (v1 coherence)
				l.setHint("1-4 sends A B C D  5-7 FOLD SYMM F.ENV  Device = REVERB/ECHO/DUCK");  // (lot1512 son, 1)
			else if (tabShown() == core::TAB_SOURCE || tabShown() == core::TAB_MACHINE)  // (v1 coherence) where the engine's own settings are
				l.setHint("%.6s: all its own settings in tab 8 (+%.6s)  Device = next page", tabs.plusName, tabs.plusName);
			else
				l.setHint("Device = next sub-page  Add Effect = FX  Note/Clip/Track = back");
		}
		else if (mode == M_STEP && heldStep >= 0)
			l.setHint("keys = the notes of the step (a chord)  step further = tie");
		else if (mode == M_STEP) {
			l.setHint(c.melTwo() ? "rows 8-5 = steps  4-1 = keys  Left/Right = chords/melody/S2" : c.lines.duo() && c.combine() != CB_MORPH ? "rows 8-5 = steps  4-1 = keys  Left/Right = S1/S2 line"
			                        : "rows 8-5 = steps  4-1 = keys  hold step: enc = NOTE..SLIDE");
			l.setHint2("New = MUTATE  Shift+New = GEN  Delete+New = the anchor");
			(void) ctx;
			return;
		}
		else {
			if (mode == M_TRACK)
				l.setHint("col 1 SOUND 1, 2 SOUND 2: row 1 mute, 2 solo, 3-8 level  Shift+row=mute");
			else if (c.empty())
				l.setHint("EMPTY: Shift+New = GEN  Browse = a sound  Device > SOURCE = an engine");
			else
				l.setHint("strip = %s  SHIFT+strip = bend  Select+scene = reload", stripName());
		}
		l.setHint2("In/Out = SOUND 1/2  User = save  Double + scene = RATE (now %s)", core::kRateNames[core::clampRate(c.rateClock.rate)]);
		(void) ctx;
	}

	void status(char* buf, size_t size) const {
		char w[24];
		where(w, sizeof(w));
		int s2 = c.combine() == CB_MORPH ? c.sound.b[0].engine : (c.sound.layer[1].on ? c.sound.a[1].engine : -1);
		if (c.empty()) {  // (2026-11-05)
			std::snprintf(buf, size, "EMPTY  Shift+New=GEN  Browse = a sound  %s", w);
			return;
		}
		std::snprintf(buf, size, "%s  S1:%s S2:%s  %s", c.sound.name, c.sound.layer[0].on ? instrumentAt(c.instrumentIn(0, 0)).tag : "-",
		              s2 >= 0 ? (c.combine() == CB_MORPH ? instrumentAt(c.instrumentIn(0, 1)) : instrumentAt(c.instrumentIn(1, 0))).tag : "-", w);
	}
};

}  // namespace pushcanopee
