#pragma once
#include "../../core/StepOffset.hpp"
// GRAINE (lot 1212): the machine of the samples. Eight slots, each a file of
// any length (a hit, a loop, a voice of three minutes), played four ways (ONE,
// BOUCLE, TRANCHES, NOTES), launched on the grid of Core, sequenced with locks.
// RECOLTE stays the live looper, FORET the drum machine. Pure C++17, no Rack
// header: the module (instruments/Graine.cpp) configures its Rack params from
// this table, the surface (PushGraine.hpp) and the tests read the same one.
//
// Two kinds of controls, as on EPINE:
//   the SLOTS    eight sounds (Sound), each its knobs below: kept in the patch
//                text, the scenes and the Undo, not Rack params;
//   the MACHINE  the Rack params (Param): the master, the sends, the duck,
//                ENERGY, the sequence, GEN, the crossfader A <> B. These are
//                what MOD, LIVE and the automation reach.
// Ids and keys are in saved patches: add at the end, never move.
#include "../../core/Device.hpp"
#include "../../core/StepExtras.hpp"
#include "../../core/Drive.hpp"  // (lot 1212 graine2) the types of DRIVE
#include "../../core/SoundShape.hpp"  // (29/12) the drive before or after the filter, the fold
#include "Clocked.hpp"
#include "Disc.hpp"
#include "Elastic.hpp"  // (hiphop) VOICE DISC
#include "Tape.hpp"
#include "Transwave.hpp"
#include "Cyclic.hpp"  // (moteurs) TEMPO CYCLIC: the laws of its knobs
#include "../../core/Insert.hpp"  // (lot 1212 graine2) InsertState: each slot's insert in the scenes

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace graine {

constexpr int kSlots = 8;
constexpr int kScenes = 32;       // the patterns, A1-D8 (core/ScenePages.hpp)
constexpr int kStepsMax = 128;    // a track: 1 to 128 steps, any length (lot 1212 graine2: was 64, in steps of 16)
constexpr int kCues = 16;         // the cue points of ONE / BOUCLE on the pads (two rows)
constexpr int kSlicesMax = 64;    // (graine3) TRANCHES: up to 64 slices (rows 1-4, two pages: Octave)
constexpr int kVoices = 24;       // (lot 20: was 16) the sixteen heard, and those that fade out when one more is asked
constexpr int kPolyphony = 16;    // voices at once (NOTES takes up to eight of them)
constexpr int kNoteVoices = 8;
constexpr int kStepLocks = 6;     // locks a step holds (lot2012 graine3: was 2; the patch text reads the 2 of before)
/// (lot2012 graine3) MICRO of a step, in 1/240 of a step: +/- half a step (shown in 1/24, FORET's unit).
constexpr int kMicroMax = 120;
constexpr int kMicroPerSix = 240;
/// NOTES: a step's cue is a degree of Core's key + kNoteCue0 (cue 16 = the root).
constexpr int kNoteCue0 = 16;

// --- the knobs of a slot -----------------------------------------------------------------
enum Mode { M_ONE, M_LOOP, M_SLICE, M_NOTES, M_COUNT };
constexpr const char* kModeSteps = "ONE|LOOP|SLICES|NOTES";  // (lot 20) in English as the rest: they were BOUCLE, TRANCHES
enum PadMode { PM_SHOT, PM_GATE, PM_LOOP, PM_TOGGLE, PM_COUNT };
constexpr const char* kPadModeSteps = "ONESHOT|GATE|LOOP|TOGGLE";
/// The launch grid of a slot: at once, the next 1/16, beat, bar, 2 or 4 bars.
enum Launch { LQ_NOW, LQ_16, LQ_BEAT, LQ_BAR, LQ_2BAR, LQ_4BAR, LQ_COUNT };
constexpr const char* kLaunchSteps = "NOW|1/16|BEAT|BAR|2 BARS|4 BARS";
constexpr int kLaunchTicks[LQ_COUNT] = {0, 6, 24, 96, 192, 384};
/// How a file meets the tempo of Core: not at all, by its speed (a record:
/// the pitch follows), or stretched (its hits on the tempo, its pitch kept:
/// RECOLTE's breakcut::Stretch). A file with no tempo plays FREE.
/// (graine3) The time as Live's warp: RE-PITCH (was VARI: a record), BEATS (was
/// STRETCH: its attacks whole, RECOLTE's), TONES (the pitch kept, long
/// overlapping windows aligned on the wave: no grain heard on a voice), TEXTURE
/// (the same, longer windows that wander: pads and noises). TONES and TEXTURE
/// also keep the length when TUNE or a note of NOTES moves the pitch.
/// (moteurs) CYCLIC at the end: the Akai samplers' stretch (Cyclic.hpp).
enum Sync { SY_FREE, SY_VARI, SY_STRETCH, SY_TONES, SY_TEXTURE, SY_CYCLIC, SY_COUNT };
constexpr const char* kSyncSteps = "FREE|REPITCH|BEATS|TONES|TEXTURE|CYCLIC";
/// The times of before (moteurs): a step's lock on TEMPO keeps their span (lockValue()).
constexpr int kSyncsOld = 5;
inline bool syncKeepsPitch(int sy) { return sy == SY_TONES || sy == SY_TEXTURE || sy == SY_CYCLIC; }
/// How the slices are cut: on the attacks, in equal parts, on the beat (the
/// sixteenths of its bars), by hand (the edges moved on the + page).
enum Cut { CUT_HITS, CUT_EQUAL, CUT_BEAT, CUT_HAND, CUT_COUNT };
constexpr const char* kCutSteps = "ATTACKS|EQUAL|BEAT|HAND";
/// HOLD of the envelope on the tempo: FREE (the whole sound, or as long as the
/// pad is held in GATE), then 1/16 .. 2 bars.
enum Hold { H_FREE, H_16, H_8, H_4, H_2, H_BAR, H_2BAR, H_COUNT };
constexpr const char* kHoldSteps = "FREE|1/16|1/8|1/4|1/2|1 BAR|2 BARS";
constexpr float kHoldBeats[H_COUNT] = {0.f, 0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f};
/// Follow actions (Live's): after F.BARS bars of play, the same again, the
/// next slot, one at random, or stop.
enum Follow { FO_OFF, FO_SAME, FO_NEXT, FO_RAND, FO_STOP, FO_COUNT };
constexpr const char* kFollowSteps = "OFF|AGAIN|NEXT|RANDOM|STOP";
constexpr const char* kChokeSteps = "OFF|1|2|3|4";
constexpr const char* kOnOff = "OFF|ON";
/// (step 4) KEY: the file transposed from the key it was found in to the key of
/// Core (the nearest way, six semitones at most).
constexpr const char* kKeyFitSteps = "OFF|TO CORE";
/// (lot 1212, graine2) FILTRE 2/2 TYPE: GRAINE's own 2-pole low pass on each
/// voice (the default, every patch of before), then FORET's fourteen kinds
/// (foret/Fx.hpp TrackChain, by the same numbers: TYPE n = foret::FilterKind n),
/// on the slot's sound after its voices, the filter envelope in.
/// (lot2012 graine2) FORET's eight kinds past VOWEL at the end, by the same
/// numbers (JUPITER .. BELGRAD: RACINE's bodies through core::OwnFilter).
constexpr const char* kFilterTypeSteps = "GRAINE|LP 12|HP 12|BP|LP 24|HP 24|MS-20|SEM|NOTCH|LADDER|303|POLIVOKS|WASP|COMB|VOWEL"
                                         "|JUPITER|PROPHET|POLYSIX|ODYSSEY|LOPASS G|FORMANT|BANDPASS|BELGRAD"
                                         "|SCREAM|SYNTHI|MORPH|COMB-";  // (corrfiltres) as FORET's
constexpr int kFilterTypes = 27;
/// The kinds of before lot2012 graine2: a step's lock on TYPE keeps their span (lockValue()).
constexpr int kFilterTypesOld = 15;
/// (graine3) 16 LEVELS (MPC): the slot spread over the 16 pads of rows 1-2.
enum Levels { LV_OFF, LV_PITCH, LV_FILTER, LV_VEL, LV_START, LV_DECAY, LV_COUNT };
constexpr const char* kLevelsSteps = "OFF|PITCH|FILTER|VELOCITY|START|DECAY";
/// (graine3) LAYERS (Tonverk): the files of a slot, chosen at each hit.
enum LayerPick { LY_VEL, LY_ROBIN, LY_RANDOM, LY_COUNT };
constexpr const char* kLayerSteps = "VELOCITY|ROBIN|RANDOM";
constexpr int kLayers = 4;        // the slot's own file + three
/// (graine3) The role of a slot for the GEN of files (Bank.hpp: FileGen).
enum Role { RO_AUTO, RO_VOICE, RO_TEXTURE, RO_HIT, RO_LOOP, RO_COUNT };
constexpr const char* kRoleSteps = "AUTO|VOICE|TEXTURE|HIT|LOOP";
/// (graine3) The loop inside the region: forward, or back and forth.
constexpr const char* kLoopDirSteps = "FORWARD|PINGPONG";
/// (graine3) The modulations of a slot: two LFO and an envelope, each to one place.
enum ModDest { MD_OFF, MD_PITCH, MD_START, MD_CUTOFF, MD_GRAIN, MD_PAN, MD_INSERT, MD_LEVEL, MD_COUNT };
constexpr const char* kModDestSteps = "OFF|PITCH|START|CUTOFF|GRAIN|PAN|INSERT|LEVEL";
enum LfoShape { LS_SINE, LS_TRI, LS_SAW, LS_SQUARE, LS_SH, LS_COUNT };
constexpr const char* kLfoShapeSteps = "SINE|TRI|SAW|SQUARE|S&H";
/// A synced LFO: its period in beats (RATE 0..1 picks one of them).
constexpr int kLfoSyncs = 9;
constexpr float kLfoSyncBeats[kLfoSyncs] = {16.f, 8.f, 4.f, 2.f, 1.f, 0.5f, 0.25f, 1.f / 6.f, 0.125f};
constexpr const char* kLfoSyncNames[kLfoSyncs] = {"4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/16T", "1/32"};

/// (moteurs) VOICE: how a hit reads its file. OFF = as before; TRANSWAV = one
/// cycle looped, its place moved (Ensoniq, Transwave.hpp); TAPE = a strip of tape
/// a key (Mellotron, Tape.hpp); CMI and LM-1 = a converter a voice (Fairlight,
/// Linn, Clocked.hpp). Added to at the end only. (hiphop) SP1200 = 12 bits at
/// 26.04 kHz, the pitch by skipped samples (Clocked.hpp); DISC = the file as a
/// record: a scratch a hit, or the hand (Disc.hpp). (puces) ELASTIC =
/// the pitch, the time and the formants apart (V-Synth, Elastic.hpp).
enum VoiceKind { VK_OFF, VK_TRANS, VK_TAPE, VK_CMI, VK_LM1, VK_SP, VK_DISC, VK_ELAST, VK_COUNT };
constexpr const char* kVoiceKindSteps = "OFF|TRANSWAV|TAPE|CMI|LM-1|SP1200|DISC|ELASTIC";
constexpr int kVoiceKindsOld = 5;  // a step's lock on VOICE keeps their span (lockValue())
enum Knob {
	K_MODE, K_PADMODE, K_LAUNCH, K_SYNC, K_TUNE, K_START, K_END, K_REVERSE,      // SOURCE 1/3
	K_CUT, K_SLICES, K_CHOKE, K_FOLLOW, K_FBARS, K_GLIDE, K_FINE, K_KEYFIT,     // SOURCE 2/3
	K_CUTOFF, K_RESO, K_FENV, K_FDECAY, K_LOWCUT, K_DRIVE, K_CRUSH, K_VELFLT,   // FILTRE
	K_ATTACK, K_HOLD, K_DECAY, K_LEVEL, K_PAN, K_VEL, K_SENDA, K_SENDB,         // AMPLI
	K_GRAIN, K_GSIZE, K_GDENS, K_GSPRAY, K_GPITCH, K_GSPEED, K_GSPREAD, K_GMIX,  // SOURCE 3/3 GRAIN (step 4)
	K_FTYPE, K_DTYPE, K_DOWNSMP, K_EQLOW, K_EQHIGH,                              // FILTRE 2/2 (lot 1212 graine2)
	K_GWIN, K_GDEV, K_GREV, K_THRESH, K_LEVELS, K_LAYER, K_ROLE,                 // (graine3) SOURCE 4/5
	K_LOOPDIR, K_LSTART, K_LXFADE, K_CUEMODE,                                   // (graine3) SOURCE 5/5 LOOP
	K_L1RATE, K_L1SHAPE, K_L1DEST, K_L1AMT, K_L2RATE, K_L2SHAPE, K_L2DEST, K_L2AMT,  // (graine3) MOD 2/5 LFO
	K_L1SYNC, K_L2SYNC, K_MEATT, K_MEDEC, K_MEDEST, K_MEAMT, K_PEAMT, K_PEDEC,   // (graine3) MOD 3/5 ENV
	K_STRETCH, K_CYCLEN, K_CYCXF,                                               // (moteurs) SOURCE 5: the pitch kept, how long; CYCLIC
	K_VKIND, K_WPOS, K_WSCAN, K_WSMTH, K_WEVEN,                                 // (moteurs) SOURCE 6: VOICE, TRANSWAV
	K_TSOFT, K_TWOW, K_TTONE, K_TLEN, K_CRATE, K_CIN, K_CFILT, K_CTRACK,         // (moteurs) SOURCE 7: TAPE, the converter
	K_DMOVE, K_DTIME, K_DSPAN, K_DWEIGHT, K_DFADER, K_DHAND,                    // (hiphop) SOURCE 8: DISC
	K_EFORM, K_ETIME, K_ESIZE, K_EFLAT, K_ETRACK,                               // (puces) SOURCE 9: ELASTIC
	K_SUST, K_REL, K_VARY,                                                      // (lot 20) AMP 3/3
	K_FATT, K_FSUS, K_FREL,                                                     // (29/12) F.ENV's attack, sustain, release
	K_DPLACE, K_FOLD, K_FSYM, K_FLEVEL, K_FVEL, K_FPLACE, K_FLDTYPE,            // (29/12) the drive's place, a fold (core/SoundShape.hpp)
	K_COUNT
};
/// How a value reads on the display.
enum Unit : uint8_t { U_PCT, U_SWITCH, U_INT, U_ST, U_BIP, U_SEC, U_HZ, U_BARS, U_CENT, U_MS, U_DB };

struct KnobDef {
	const char* name;       // the editor's, the help's
	const char* shortName;  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
	const char* steps;      // U_SWITCH: the positions, '|' between them
};
/// (29/12) ITS OWN: the place of before (after GRAINE's own filter, before a MODEL).
constexpr const char* kDrivePlaceSteps = "ITS OWN|PRE|POST";
inline const KnobDef& knob(int k) {
	static const KnobDef d[K_COUNT] = {
		{"Mode (ONE, LOOP, SLICES, NOTES)", "Mode", 0.f, M_COUNT - 1, M_ONE, U_SWITCH, kModeSteps},
		{"Pad mode", "Pad", 0.f, PM_COUNT - 1, PM_SHOT, U_SWITCH, kPadModeSteps},
		{"Launch on the grid", "Launch", 0.f, LQ_COUNT - 1, LQ_BEAT, U_SWITCH, kLaunchSteps},
		{"Tempo (how it meets Core's)", "Tempo", 0.f, SY_COUNT - 1, SY_STRETCH, U_SWITCH, kSyncSteps},
		{"Tune", "Tune", -24.f, 24.f, 0.f, U_ST, nullptr},
		{"Start", "Start", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"End", "End", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"Reverse", "Reverse", 0.f, 1.f, 0.f, U_SWITCH, kOnOff},
		{"Slices: how they are cut", "Cut", 0.f, CUT_COUNT - 1, CUT_HITS, U_SWITCH, kCutSteps},
		{"Slices: how many", "Slices", 2.f, kSlicesMax, 16.f, U_INT, nullptr},
		{"Choke group", "Choke", 0.f, 4.f, 0.f, U_SWITCH, kChokeSteps},
		{"Follow action", "Follow", 0.f, FO_COUNT - 1, FO_OFF, U_SWITCH, kFollowSteps},
		{"Follow after (bars)", "F.Bars", 1.f, 16.f, 4.f, U_BARS, nullptr},
		{"Glide (NOTES)", "Glide", 0.f, 1.f, 0.f, U_MS, nullptr},
		{"Fine tune", "Fine", -1.f, 1.f, 0.f, U_CENT, nullptr},
		{"Key: to Core's", "Key", 0.f, 1.f, 0.f, U_SWITCH, kKeyFitSteps},
		{"Cutoff", "Cutoff", 0.f, 1.f, 1.f, U_HZ, nullptr},
		{"Resonance", "Reso", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Filter envelope (+ opens, - closes)", core::words::kEnvAmt, -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"Filter envelope decay", core::words::kFDecay, 0.f, 1.f, 0.4f, U_SEC, nullptr},
		{"Low cut", "LowCut", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Drive", "Drive", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Crush (bits)", "Crush", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Velocity > filter (the soft hits darker)", "Vel>Flt", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Attack", "Attack", 0.f, 1.f, 0.f, U_SEC, nullptr},
		{"Hold, on the tempo", "Hold", 0.f, H_COUNT - 1, H_FREE, U_SWITCH, kHoldSteps},
		{"Decay (after the hold, or at the release)", "Decay", 0.f, 1.f, 1.f, U_SEC, nullptr},
		{"Level", "Level", 0.f, 1.f, 0.7f, U_PCT, nullptr},
		{"Pan", "Pan", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"Velocity > level", "Vel", 0.f, 1.f, 0.6f, U_PCT, nullptr},
		{"Send A of the slot (times the machine's)", "Sl REV", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"Send B of the slot (times the machine's)", "Sl ECHO", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"Grain (freeze, stretch)", "Grain", 0.f, 1.f, 0.f, U_SWITCH, kOnOff},
		{"Grain size", "G.Size", 0.f, 1.f, 0.4f, U_PCT, nullptr},
		{"Grain density", "G.Dens", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Grain spray (position)", "G.Spray", 0.f, 1.f, 0.1f, U_PCT, nullptr},
		{"Grain pitch", "G.Pitch", -24.f, 24.f, 0.f, U_ST, nullptr},
		{"Grain speed (0 = frozen)", "G.Speed", -1.f, 1.f, 0.25f, U_BIP, nullptr},
		{"Grain stereo spread", "G.Sprd", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Grain mix", "G.Mix", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"Filter type (GRAINE = its own)", "Type", 0.f, kFilterTypes - 1, 0.f, U_SWITCH, kFilterTypeSteps},
		{"Drive type", "DrvType", 0.f, core::drive::kTypes - 1, 0.f, U_SWITCH, core::drive::kTypeSteps},
		{"Destroy: sample rate down", "Downsmp", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"EQ low shelf (200 Hz)", "Low", -15.f, 15.f, 0.f, U_DB, nullptr},
		{"EQ high shelf (4 kHz)", "High", -15.f, 15.f, 0.f, U_DB, nullptr},
		{"Grain window (square, gauss, saw)", "G.Win", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Grain pitch deviation (random, intervals)", "G.Dev", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Grain reverse (how often)", "G.Rev", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Attacks: threshold", "Thresh", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"16 levels (pads 1-16)", "Levels", 0.f, LV_COUNT - 1, LV_OFF, U_SWITCH, kLevelsSteps},
		{"Layers: which file plays", "Layer", 0.f, LY_COUNT - 1, LY_ROBIN, U_SWITCH, kLayerSteps},
		{"Role (GEN of files)", "Role", 0.f, RO_COUNT - 1, RO_AUTO, U_SWITCH, kRoleSteps},
		{"Loop: direction", "L.Dir", 0.f, 1.f, 0.f, U_SWITCH, kLoopDirSteps},
		{"Loop: start (after the first pass)", "L.Start", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Loop: crossfade", "L.XFade", 0.f, 0.5f, 0.f, U_PCT, nullptr},
		{"Cue mode (resumes where it stopped)", "Cue", 0.f, 1.f, 0.f, U_SWITCH, kOnOff},
		{"LFO 1 rate", "L1 Rate", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"LFO 1 shape", "L1Shape", 0.f, LS_COUNT - 1, LS_SINE, U_SWITCH, kLfoShapeSteps},
		{"LFO 1 to", "L1 To", 0.f, MD_COUNT - 1, MD_OFF, U_SWITCH, kModDestSteps},
		{"LFO 1 amount", "L1 Amt", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"LFO 2 rate", "L2 Rate", 0.f, 1.f, 0.3f, U_PCT, nullptr},
		{"LFO 2 shape", "L2Shape", 0.f, LS_COUNT - 1, LS_TRI, U_SWITCH, kLfoShapeSteps},
		{"LFO 2 to", "L2 To", 0.f, MD_COUNT - 1, MD_OFF, U_SWITCH, kModDestSteps},
		{"LFO 2 amount", "L2 Amt", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"LFO 1 on the tempo", "L1 Sync", 0.f, 1.f, 1.f, U_SWITCH, kOnOff},
		{"LFO 2 on the tempo", "L2 Sync", 0.f, 1.f, 0.f, U_SWITCH, kOnOff},
		{"Mod envelope attack", "M.Att", 0.f, 1.f, 0.f, U_SEC, nullptr},
		{"Mod envelope decay", "M.Dec", 0.f, 1.f, 0.5f, U_SEC, nullptr},
		{"Mod envelope to", "M.To", 0.f, MD_COUNT - 1, MD_OFF, U_SWITCH, kModDestSteps},
		{"Mod envelope amount", "M.Amt", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"Pitch envelope (semitones)", "P.Env", -24.f, 24.f, 0.f, U_ST, nullptr},
		{"Pitch envelope decay", "P.Dec", 0.f, 1.f, 0.3f, U_SEC, nullptr},
		{"Stretch (TONES, TEXTURE, CYCLIC off the tempo)", "Stretch", 0.f, 1.f, cyclic::kStretchOne, U_PCT, nullptr},
		{"CYCLIC: length of a cycle (samples)", "Cycle", 0.f, 1.f, 0.7f, U_PCT, nullptr},
		{"CYCLIC: crossfade between cycles", "Cyc.XF", 0.f, 1.f, 0.2f, U_PCT, nullptr},
		{"Voice (TRANSWAV, TAPE, CMI, LM-1, SP1200, DISC, ELASTIC)", "Voice", 0.f, VK_COUNT - 1, VK_OFF, U_SWITCH, kVoiceKindSteps},
		{"TRANSWAV: place in the region", "W.Pos", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"TRANSWAV: the place moves (times the file's speed)", "W.Scan", -1.f, 1.f, 0.25f, U_BIP, nullptr},
		{"TRANSWAV: cycles blended (left: one by one)", "W.Smth", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"TRANSWAV: cycles at one level", "W.Even", 0.f, 1.f, 0.7f, U_PCT, nullptr},
		{"TAPE: how slowly it gets up to speed", "T.Soft", 0.f, 1.f, 0.4f, U_PCT, nullptr},
		{"TAPE: wow, what each key has of its own", "T.Wow", 0.f, 1.f, 0.35f, U_PCT, nullptr},
		{"TAPE: tone of the heads", "T.Tone", 0.f, 1.f, 0.7f, U_PCT, nullptr},
		{"TAPE: its length (the note ends there)", "T.Len", 0.f, 1.f, 0.9255f, U_PCT, nullptr},
		{"CMI, LM-1, SP1200: clock of the memory", "C.Rate", 0.f, 1.f, 0.9f, U_PCT, nullptr},
		{"CMI, LM-1, SP1200: level into the converter", "C.In", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"CMI, LM-1, SP1200: filter of the voice", "C.Filt", 0.f, 1.f, 0.9f, U_PCT, nullptr},
		{"The filter follows the pitch (SP1200: left = closes with the sound)", "C.Track", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"DISC: the move of a hit", "D.Move", 0.f, disc::DM_COUNT - 1, disc::DM_BABY, U_SWITCH, disc::kMoveSteps},
		{"DISC: length of the move, on the tempo", "D.Time", 0.f, disc::kTimes - 1, 2.f, U_SWITCH, disc::kTimeSteps},
		{"DISC: how much record under the hand", "D.Span", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"DISC: weight of the record (its brake's curve)", "D.Weight", 0.f, 1.f, 0.35f, U_PCT, nullptr},
		{"DISC: crossfader, on the tempo", "D.Fader", 0.f, disc::DF_COUNT - 1, disc::DF_OPEN, U_SWITCH, disc::kFaderSteps},
		{"DISC: the hand, where the record is", "D.Hand", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"ELASTIC: the formants, the note stays (semitones)", "E.Form", -24.f, 24.f, 0.f, U_ST, nullptr},
		{"ELASTIC: how fast the time goes (0 = held, left = backwards)", "E.Time", -1.f, 1.f, 0.5f, U_BIP, nullptr},
		{"ELASTIC: periods in a grain (left: a pulse, right: a cloud)", "E.Size", 0.f, 1.f, 0.3333f, U_PCT, nullptr},
		{"ELASTIC: the file's own melody made flat", "E.Flat", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"ELASTIC: the formants follow the note (right: as a tape)", "E.Track", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Sustain (what a held note or a loop falls to after DECAY)", "Sustain", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"Release (a held note let go; DECAY = the same as it)", "Release", 0.f, 1.f, 0.f, U_SEC, nullptr},
		{"Vary: no two hits alike (pitch, level, brightness)", "Vary", 0.f, 1.f, 0.f, U_PCT, nullptr},
		// (29/12) at their defaults: the slot of before
		{"Filter envelope: attack", "F.Att", 0.f, 1.f, 0.f, U_SEC, nullptr},
		{"Filter envelope: sustain (what it falls to)", "F.Sus", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Filter envelope: release (a held note let go; DECAY = the same as it)", "F.Rel", 0.f, 1.f, 0.f, U_SEC, nullptr},
		{"The drive, before or after the filter", "DrvPos", 0.f, 2.f, 0.f, U_SWITCH, kDrivePlaceSteps},
		{"Fold", "Fold", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Symmetry of the fold (the even harmonics)", "Symm", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"The fold follows the sound's own level", "FoldEnv", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"A harder hit folds more", "FoldVel", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"The fold, before or after the filter", "FoldPos", 0.f, 1.f, 1.f, U_SWITCH, core::shape::kPlaceSteps},
		{"Type of the fold", "FoldTyp", 0.f, core::drive::FO_COUNT - 1, 0.f, U_SWITCH, core::drive::kFoldTypeSteps},
	};
	return d[k < 0 ? 0 : (k >= K_COUNT ? K_COUNT - 1 : k)];
}
inline bool knobStepped(int k) {
	Unit u = knob(k).unit;
	return u == U_SWITCH || u == U_INT || u == U_BARS;
}
inline float clampKnob(int k, float v) {
	const KnobDef& d = knob(k);
	if (!std::isfinite(v))
		v = d.def;
	if (knobStepped(k))
		v = std::round(v);
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}
inline float filterAt(float cut, float amount, float envelope) {
	return cut + (amount >= 0.f ? 1.f - cut : cut) * amount * envelope;
}
/// Keep the old modulation floor for sounds and locks written before negative amounts.
inline float movedKnob(int k, float base, float add) {
	const float v = clampKnob(k, base + add);
	return k == K_FENV && base >= 0.f && v < 0.f ? 0.f : v;
}
/// The key of a knob in the patch text, the locks and the editor.
constexpr const char* kKnobKeys[K_COUNT] = {
	"MODE", "PADMODE", "LAUNCH", "SYNC", "TUNE", "START", "END", "REVERSE",
	"CUT", "SLICES", "CHOKE", "FOLLOW", "FBARS", "GLIDE", "FINE", "KEYFIT",
	"CUTOFF", "RESO", "FENV", "FDECAY", "LOWCUT", "DRIVE", "CRUSH", "VELFLT",
	"ATTACK", "HOLD", "DECAY", "LEVEL", "PAN", "VEL", "SENDA", "SENDB",
	"GRAIN", "GSIZE", "GDENS", "GSPRAY", "GPITCH", "GSPEED", "GSPREAD", "GMIX",
	"FTYPE", "DTYPE", "DOWNSMP", "EQLOW", "EQHIGH",
	"GWIN", "GDEV", "GREV", "THRESH", "LEVELS", "LAYER", "ROLE",
	"LOOPDIR", "LSTART", "LXFADE", "CUEMODE",
	"L1RATE", "L1SHAPE", "L1DEST", "L1AMT", "L2RATE", "L2SHAPE", "L2DEST", "L2AMT",
	"L1SYNC", "L2SYNC", "MEATT", "MEDEC", "MEDEST", "MEAMT", "PEAMT", "PEDEC",
	"STRETCH", "CYCLEN", "CYCXF",
	"VKIND", "WPOS", "WSCAN", "WSMTH", "WEVEN",
	"TSOFT", "TWOW", "TTONE", "TLEN", "CRATE", "CIN", "CFILT", "CTRACK",
	"DMOVE", "DTIME", "DSPAN", "DWEIGHT", "DFADER", "DHAND",
	"EFORM", "ETIME", "ESIZE", "EFLAT", "ETRACK",
	"SUST", "REL", "VARY",
	"SHFATK", "SHFSUS", "SHFREL", "SHDPOS", "SHFOLD", "SHFSYM", "SHFLEV", "SHFVEL", "SHFPOS", "SHFTYP"};
inline int knobOfKey(const char* key) {
	for (int k = 0; k < K_COUNT; k++)
		if (!std::strcmp(kKnobKeys[k], key))
			return k;
	return -1;
}

// --- the laws of the knobs --------------------------------------------------------------------
inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
/// ATTACK 0..1 -> seconds, 0 .. 2 s (0 = 1 ms, the click guard).
inline float attackSeconds(float v) { v = clamp01(v); return v <= 0.f ? 0.001f : 0.001f * std::pow(2000.f, v); }
/// DECAY 0..1 -> seconds, 10 ms .. 10 s; 1 = no decay (the whole sound).
inline bool decayEndless(float v) { return v >= 0.999f; }
inline float decaySeconds(float v) { return 0.01f * std::pow(1000.f, clamp01(v)); }
/// (lot 20) RELEASE: 0 = as DECAY, as before; else DECAY's law.
inline bool releaseAsDecay(float v) { return v <= 0.001f; }
/// (lot 20) VEL>FLT: how far a hit under full velocity closes the filter (0..1 of its way). The
/// soft hits as before; a hit over the half keeps its air (it was a straight line: a step at
/// velocity 100 lost a third of an octave).
inline float velDark(float vel) {
	const float t = 1.f - clamp01(vel);
	return t * t * (2.f - t);
}
/// F.DECAY 0..1 -> seconds, 5 ms .. 4 s.
inline float fdecaySeconds(float v) { return 0.005f * std::pow(800.f, clamp01(v)); }
/// CUTOFF 0..1 -> Hz, 30 Hz .. 20 kHz (exponential).
inline float cutoffHz(float v) { return 30.f * std::pow(20000.f / 30.f, clamp01(v)); }
/// LOW CUT 0..1 -> Hz, off .. 2 kHz.
inline float lowcutHz(float v) { return 20.f * std::pow(100.f, clamp01(v)); }
/// (graine3) THRESH 0..1 -> how loud an attack must be to make a slice, dB under
/// the file's peak (-48 .. 0); 0 = all of them.
inline float threshDb(float v) { v = clamp01(v); return -48.f * (1.f - v); }
/// (graine3) LFO RATE 0..1, free: 0.02 .. 20 Hz; synced: one of kLfoSyncBeats.
inline float lfoFreeHz(float v) { return 0.02f * std::pow(1000.f, clamp01(v)); }
inline int lfoSyncIndex(float v) { int i = static_cast<int>(std::lround(clamp01(v) * (kLfoSyncs - 1))); return i < 0 ? 0 : (i >= kLfoSyncs ? kLfoSyncs - 1 : i); }
/// GLIDE 0..1 -> seconds, 0 .. 1 s.
inline float glideSeconds(float v) { v = clamp01(v); return v * v; }

inline void timeText(float s, char* out, size_t size) {
	if (s < 1.f)
		std::snprintf(out, size, "%dms", static_cast<int>(std::lround(s * 1000.f)));
	else
		std::snprintf(out, size, "%.2fs", static_cast<double>(s));
}
inline void knobText(int k, float v, char* out, size_t size) {
	const KnobDef& d = knob(k);
	int n = static_cast<int>(std::lround(v));
	switch (d.unit) {
		case U_SWITCH: {
			char buf[24];
			if (d.steps && core::deviceStepName(d.steps, n - static_cast<int>(d.min), buf, sizeof(buf)))
				std::snprintf(out, size, "%s", buf);
			else
				std::snprintf(out, size, "%d", n);
			break;
		}
		case U_INT: std::snprintf(out, size, "%d", n); break;
		case U_BARS: std::snprintf(out, size, "%d bar%s", n, n == 1 ? "" : "s"); break;
		case U_ST: std::snprintf(out, size, "%+.1fst", static_cast<double>(v)); break;
		case U_CENT: std::snprintf(out, size, "%+dct", static_cast<int>(std::lround(v * 100.f))); break;
		case U_BIP:
			if (k == K_WSCAN) {  // (moteurs) times the file's own speed
				if (transwave::scanOf(v) == 0.0)
					std::snprintf(out, size, "HELD");
				else
					std::snprintf(out, size, "x%+.2f", transwave::scanOf(v));
				break;
			}
			if (k == K_ETIME) {  // (puces)
				if (elastic::timeOf(v) == 0.0)
					std::snprintf(out, size, "HELD");
				else
					std::snprintf(out, size, "x%+.2f", elastic::timeOf(v));
				break;
			}
			std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_MS: timeText(glideSeconds(v), out, size); break;
		case U_DB: std::snprintf(out, size, "%+.1fdB", static_cast<double>(v)); break;
		case U_HZ: {
			if (k == K_CUTOFF && v >= 0.999f) {
				std::snprintf(out, size, "OPEN");
				break;
			}
			float hz = cutoffHz(v);
			if (hz < 1000.f)
				std::snprintf(out, size, "%dHz", static_cast<int>(std::lround(hz)));
			else
				std::snprintf(out, size, "%.1fk", static_cast<double>(hz / 1000.f));
			break;
		}
		case U_SEC: {
			if (k == K_DECAY && decayEndless(v)) {
				std::snprintf(out, size, "WHOLE");
				break;
			}
			if ((k == K_REL || k == K_FREL) && releaseAsDecay(v)) {  // (lot 20)
				std::snprintf(out, size, "DECAY");
				break;
			}
			float s = k == K_ATTACK || k == K_MEATT || k == K_FATT ? attackSeconds(v) : k == K_FDECAY || k == K_PEDEC || k == K_FREL ? fdecaySeconds(v) : decaySeconds(v);
			timeText(s, out, size);
			break;
		}
		default:
			if ((k == K_LOWCUT || k == K_DOWNSMP || k == K_LXFADE || k == K_VARY) && v <= 0.001f)
				std::snprintf(out, size, "OFF");
			else if (k == K_THRESH && v <= 0.001f)
				std::snprintf(out, size, "ALL");
			else if (k == K_THRESH)
				std::snprintf(out, size, "%+ddB", static_cast<int>(std::lround(threshDb(v))));
			else if (k == K_STRETCH)  // (moteurs)
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(cyclic::stretchTimes(v) * 100.f)));
			else if (k == K_CYCLEN)
				std::snprintf(out, size, cyclic::lengthSamples(v) > 0.f ? "%dsmp" : "AUTO", static_cast<int>(std::lround(cyclic::lengthSamples(v))));
			else if (k == K_TSOFT)
				timeText(tape::softOf(v), out, size);
			else if (k == K_TLEN)
				std::snprintf(out, size, "%.1fs", static_cast<double>(tape::lengthOf(v)));
			else if (k == K_TTONE || k == K_CRATE || k == K_CFILT) {
				const float hz = k == K_TTONE ? tape::toneOf(v) : (k == K_CRATE ? clocked::rateOf(v) : clocked::filterOf(v));
				if (k == K_CFILT && v >= 0.995f)
					std::snprintf(out, size, "OPEN");
				else if (hz < 1000.f)
					std::snprintf(out, size, "%dHz", static_cast<int>(std::lround(hz)));
				else
					std::snprintf(out, size, "%.1fk", static_cast<double>(hz / 1000.f));
			}
			else if (k == K_CIN)
				std::snprintf(out, size, "%+.0fdB", static_cast<double>((v - 0.5f) * 48.f));
			else if (k == K_DSPAN)  // (hiphop)
				std::snprintf(out, size, "x%.2f", static_cast<double>(disc::spanOf(v)));
			else if (k == K_DWEIGHT)
				timeText(disc::weightOf(v), out, size);
			else if (k == K_ESIZE)  // (puces)
				std::snprintf(out, size, "%.1fper", elastic::periodsOf(v));
			else if (k == K_DHAND)
				std::snprintf(out, size, "%.2fs", static_cast<double>(v) * disc::kHand);
			else if (k == K_GDEV)
				std::snprintf(out, size, v < 0.49f ? "RND %d%%" : (v > 0.51f ? "INT %d%%" : "NONE"), static_cast<int>(std::lround(std::fabs(v - 0.5f) * 200.f)));
			else if (k == K_GWIN)
				std::snprintf(out, size, v < 0.45f ? "SQR %d%%" : (v > 0.55f ? "SAW %d%%" : "GAUSS"), static_cast<int>(std::lround(std::fabs(v - 0.5f) * 200.f)));
			else
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			break;
	}
}

/// A slot's settings (what a scene, the Undo and the patch keep; the file
/// itself is the slot's, apart: Bank.hpp). `lock`: GEN and MUTATE pass it by.
/// CUT HAND: where each slice starts, 0..65535 over the region START..END
/// (`hand[0]` = 0). Equal parts until the hand moves them (+ page).
/// (graine3) Up to 64 cuts: the first 16 as before (equal sixteenths), the
/// others at the end (65535) until a cut is placed (live chop, the hand): a
/// HAND of more than 16 slices never moved = equal parts (Engine.hpp).
inline uint16_t handDefault(int c) { return c < kCues ? static_cast<uint16_t>(c * 65535 / kCues) : 65535; }
struct Sound {
	float k[K_COUNT];
	bool lock = false;
	uint16_t hand[kSlicesMax];
	Sound() { defaults(); }
	void defaults() {
		for (int i = 0; i < K_COUNT; i++)
			k[i] = knob(i).def;
		for (int c = 0; c < kSlicesMax; c++)
			hand[c] = handDefault(c);
	}
	int step(int i) const { return static_cast<int>(std::lround(k[i])); }
	bool on(int i) const { return k[i] > 0.5f; }
	bool handMoved() const {
		for (int c = 0; c < kSlicesMax; c++)
			if (hand[c] != handDefault(c))
				return true;
		return false;
	}
	bool same(const Sound& o) const {
		if (lock != o.lock || std::memcmp(hand, o.hand, sizeof(hand)) != 0)
			return false;
		for (int i = 0; i < K_COUNT; i++)
			if (std::fabs(k[i] - o.k[i]) > 1e-6f)
				return false;
		return true;
	}
};
/// (ergo) INIT keeps what says which part of the file plays, how the pads and the clock play
/// it, and its key: the notes and the slices of the steps mean the same. LEVEL apart.
inline bool initKeeps(int k) {
	switch (k) {
		case K_MODE: case K_PADMODE: case K_LAUNCH: case K_SYNC: case K_TUNE: case K_FINE: case K_KEYFIT:
		case K_START: case K_END: case K_CUT: case K_SLICES: case K_THRESH: case K_CHOKE: case K_FOLLOW: case K_FBARS:
		case K_LEVELS: case K_LAYER: case K_ROLE: return true;
		default: return false;
	}
}
/// (ergo) Slot sound `s` made bare: no filter, envelope, effect, grain, LFO, nor send of its own.
inline Sound drySound(const Sound& s) {
	Sound d = s;
	for (int k = 0; k < K_COUNT; k++)
		if (!initKeeps(k) && !(k == K_LEVEL && s.k[k] > 0.1f))
			d.k[k] = knob(k).def;
	d.k[K_SENDA] = d.k[K_SENDB] = 0.f;
	return d;
}
/// (graine3) The cues a slot's pads hold: its slices (TRANCHES), its cuts by hand
/// (the markers placed in a long file, 16 at most on the pads), else 16 points.
inline int cueCount(const Sound& s) {
	if (s.step(K_MODE) == M_SLICE)
		return s.step(K_SLICES);
	if (s.step(K_CUT) == CUT_HAND)
		return s.step(K_SLICES) < kCues ? s.step(K_SLICES) : kCues;
	return kCues;
}
struct Kit {
	Sound slot[kSlots];
	bool same(const Kit& o) const {
		for (int i = 0; i < kSlots; i++)
			if (!slot[i].same(o.slot[i]))
				return false;
		return true;
	}
};

// The old positive locks use every byte. Only a negative amount needs a second code.
constexpr int kLockFenvDown = 0xD1;
static_assert(K_COUNT < 0xD0, "knobs precede the pitch and negative envelope locks");
inline int lockKnob(int code) { return code == kLockFenvDown ? int(K_FENV) : code; }
inline int lockCode(int k, float v) { return k == K_FENV && v < 0.f ? kLockFenvDown : k; }

// --- the steps ---------------------------------------------------------------------------------
/// A step of a track: `vel` 0 = off; `cue` the slice, cue point or note
/// (degree) it plays (-1 = the slot's own: the whole file, its loop);
/// `smp` a sample lock (-1 = the track's own slot, else another slot plays
/// here); PROB 0..100; COND (core::TrigCond); RETRIG (1 = one hit, 2..8 = a
/// roll in the step); LEN in sixteenths, 1..kStepsMax (0 = the slot's own envelope); six
/// locks (a knob and its value 0..255 over the knob's range); (lot2012
/// graine3) MICRO (1/240 of a step, + late, - early) and SLIDE (the pitch
/// glides from the slot's note before).
#pragma pack(push, 1)
struct Step {
	uint8_t vel = 0;
	int8_t cue = -1;
	int8_t smp = -1;
	uint8_t prob = 100;
	uint8_t cond = 0;
	uint8_t retrig = 1;
	uint8_t len = 0;
	uint8_t lockK[kStepLocks] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};  // 0xFF = none
	uint16_t lockV[kStepLocks] = {};
	int8_t micro = 0;   // (lot2012 graine3) -kMicroMax..kMicroMax
	uint8_t slide = 0;  // (lot2012 graine3) 1 = the pitch slides in
	bool on() const { return vel > 0; }
	bool locks() const {
		for (int i = 0; i < kStepLocks; i++)
			if (lockK[i] != 0xFF)
				return true;
		return false;
	}
	int lockCount() const {
		int n = 0;
		for (int i = 0; i < kStepLocks; i++)
			n += lockK[i] != 0xFF ? 1 : 0;
		return n;
	}
	/// (lot2012 graine3) The place of knob `k`'s lock: its own, else a free one
	/// (its value `q`), else the oldest goes (the others move down) and the last.
	int lockSlot(int k, uint16_t q) {
		for (int i = 0; i < kStepLocks; i++)
			if (lockKnob(lockK[i]) == lockKnob(k))
				return i;
		for (int i = 0; i < kStepLocks; i++)
			if (lockK[i] == 0xFF) {
				lockK[i] = static_cast<uint8_t>(k);
				lockV[i] = q;
				return i;
			}
		for (int i = 0; i + 1 < kStepLocks; i++) {
			lockK[i] = lockK[i + 1];
			lockV[i] = lockV[i + 1];
		}
		lockK[kStepLocks - 1] = static_cast<uint8_t>(k);
		lockV[kStepLocks - 1] = q;
		return kStepLocks - 1;
	}
	bool same(const Step& o) const { return std::memcmp(this, &o, sizeof(Step)) == 0; }
};
static_assert(kStepLocks == 6, "the initialisers above name six locks");
#pragma pack(pop)
static_assert(sizeof(Step) == 27, "a step stays small: the Undo's pool holds patterns of 8 x 128 of them");
struct Track {
	Step step[kStepsMax];
	uint8_t length = 16;
	bool mute = false;
	bool empty() const {
		for (const Step& s : step)
			if (s.on())
				return false;
		return true;
	}
};
struct Seq {
	Track track[kSlots];
	bool empty() const {
		for (const Track& t : track)
			if (!t.empty())
				return false;
		return true;
	}
	bool same(const Seq& o) const { return std::memcmp(this, &o, sizeof(Seq)) == 0; }
};

/// (lot 1212 graine2) A step's lock on its slot's insert: kLockIns + 0 = A's MIX,
/// + 1..5 = A's main settings (encoders 4-8 of INSERT), + 6 = B's MIX, + 7..11
/// = B's; the value 0..1 over the setting (a switch is never locked).
constexpr int kLockIns = 0xE0;
constexpr int kLockInsCount = 12;
inline bool isInsLock(int k) { return k >= kLockIns && k < kLockIns + kLockInsCount; }
/// (lot2012 graine3) A step's pitch in semitones, exact (Record in 16 LEVELS
/// PITCH writes it): value q = semitones + 128, added to the hit's pitch.
constexpr int kLockSemi = 0xD0;
/// A lock a step may hold: a knob or one of the insert's, or the pitch.
inline bool lockKnown(int k) { return (k >= 0 && k < K_COUNT) || isInsLock(k) || k == kLockSemi || k == kLockFenvDown; }

/// The value of a lock in a knob's range (`q` 0..255).
/// (lot2012 graine2) A lock on TYPE: the kinds of before keep their byte (q =
/// n * 255 / 14, read the same); the kinds past VOWEL take the bytes 1..12, which
/// that rounding never wrote (they read GRAINE before).
static_assert(kFilterTypes - kFilterTypesOld < 18, "under the byte of LP 12");
/// (moteurs) The same for TEMPO: the times past TEXTURE take the bytes 1.. (never written before).
static_assert(SY_COUNT - kSyncsOld < 32, "under the byte of REPITCH");
inline bool ftypeLockNew(uint8_t q) { return q >= 1 && q <= kFilterTypes - kFilterTypesOld; }
inline float lockValue(int k, uint16_t q, float base = 0.f) {
	if (q > 255) {
		const int id = lockKnob(k);
		if (isInsLock(k)) return core::stepPlay(base, core::unpackStep(q));
		if (id < 0 || id >= K_COUNT) return base;
		const auto& d = knob(id);
		return d.min + (d.max - d.min) * core::stepPlay((base - d.min) / (d.max - d.min), core::unpackStep(q));
	}
	if (k == K_FENV || k == kLockFenvDown)
		return static_cast<float>(q) / (k == K_FENV ? 255.f : -255.f);
	if (k == kLockSemi)
		return static_cast<float>(static_cast<int>(q) - 128);
	if (isInsLock(k))
		return static_cast<float>(q) / 255.f;
	if (k == K_FTYPE) {
		if (ftypeLockNew(q))
			return static_cast<float>(kFilterTypesOld - 1 + q);
		return std::round(static_cast<float>(kFilterTypesOld - 1) * (static_cast<float>(q) / 255.f));
	}
	if (k == K_SYNC) {  // (moteurs)
		if (q >= 1 && q <= SY_COUNT - kSyncsOld)
			return static_cast<float>(kSyncsOld - 1 + q);
		return std::round(static_cast<float>(kSyncsOld - 1) * (static_cast<float>(q) / 255.f));
	}
	if (k == K_VKIND) {  // (hiphop) as TEMPO: the voices past LM-1 take the bytes 1..
		if (q >= 1 && q <= VK_COUNT - kVoiceKindsOld)
			return static_cast<float>(kVoiceKindsOld - 1 + q);
		return std::round(static_cast<float>(kVoiceKindsOld - 1) * (static_cast<float>(q) / 255.f));
	}
	const KnobDef& d = knob(k);
	return clampKnob(k, d.min + (d.max - d.min) * (static_cast<float>(q) / 255.f));
}
inline uint8_t lockQuant(int k, float v) {
	if (k == K_FENV || k == kLockFenvDown)
		return static_cast<uint8_t>(std::lround(clamp01(std::fabs(v)) * 255.f));
	if (k == kLockSemi) {
		const long n = std::lround(v) + 128L;
		return static_cast<uint8_t>(n < 80L ? 80L : (n > 176L ? 176L : n));
	}
	if (isInsLock(k))
		return static_cast<uint8_t>(std::lround(clamp01(v) * 255.f));
	if (k == K_FTYPE) {
		const int t = static_cast<int>(clampKnob(k, v));
		if (t >= kFilterTypesOld)
			return static_cast<uint8_t>(t - kFilterTypesOld + 1);
		return static_cast<uint8_t>(std::lround(static_cast<float>(t) / static_cast<float>(kFilterTypesOld - 1) * 255.f));
	}
	if (k == K_SYNC) {  // (moteurs)
		const int t = static_cast<int>(clampKnob(k, v));
		if (t >= kSyncsOld)
			return static_cast<uint8_t>(t - kSyncsOld + 1);
		return static_cast<uint8_t>(std::lround(static_cast<float>(t) / static_cast<float>(kSyncsOld - 1) * 255.f));
	}
	if (k == K_VKIND) {  // (hiphop)
		const int t = static_cast<int>(clampKnob(k, v));
		if (t >= kVoiceKindsOld)
			return static_cast<uint8_t>(t - kVoiceKindsOld + 1);
		return static_cast<uint8_t>(std::lround(static_cast<float>(t) / static_cast<float>(kVoiceKindsOld - 1) * 255.f));
	}
	const KnobDef& d = knob(k);
	float u = (clampKnob(k, v) - d.min) / (d.max - d.min);
	return static_cast<uint8_t>(std::lround(clamp01(u) * 255.f));
}

// --- the machine (Rack params) -------------------------------------------------------------------
enum GenTarget { GT_SOUNDS, GT_SEQ, GT_ALL, GT_COUNT };
constexpr const char* kGenTargetSteps = "SOUNDS|SEQ|ALL";
// (lot 1212 styles) A second page at the end (the numbers of before stay): the
// genres of the rack GRAINE had not, and FREE (no frame, LIBERTE 50 % at least).
enum GenStyle { GS_FOREST, GS_PSY, GS_PSYCHILL, GS_DUB, GS_TEKNO, GS_AMBIENT, GS_DOWNTMPO, GS_BREAKS,
                GS_DARKPSY, GS_FULLON, GS_TECHNO, GS_TRIBE, GS_HARDTEK, GS_HARDCORE, GS_FREE,
                GS_FUNK, GS_DNB, GS_JAZZ,  // (corr2 rythme, R11, U33) the rack's genres, at the end: a style saved keeps its number
                GS_HOUSE, GS_DISCO, GS_SWING, GS_CLASSIC, GS_LATIN, GS_AFRO,  // (lot2012 graine3) at the end, several grids each
                GS_COUNT };
constexpr const char* kGenNames[GS_COUNT] = {"FOREST", "PSY", "PSYCHILL", "DUB", "TEKNO", "AMBIENT", "DOWNTMPO", "BREAKS",
                                             "DARKPSY", "FULL-ON", "TECHNO", "TRIBE", "HARDTEK", "HARDCORE", "FREE",
                                             "FUNK", "DNB", "JAZZ",  // (corr2 rythme, R11)
                                             "HOUSE", "DISCO", "SWING", "CLASSIC", "LATIN", "AFRO"};  // (lot2012 graine3)

enum Param {
	P_LEVEL, P_SENDA, P_SENDB, P_SENDC, P_SENDD,   // FX 1/2 ENVOIS
	P_DUCK, P_DUCKREL,                              // FX 2/2 SEND/DUCK
	P_ENERGY, P_NRG_SEQ, P_NRG_FLT,                 // MOD 1/3
	P_SEQ,                                          // PAS
	P_MUTAMT, P_GENTARGET, P_GENDENS,               // MACHINE
	P_XFADE, P_XA, P_XB,                            // MACHINE: the crossfader A <> B (step 3)
	P_COUNT
};

struct ParamDef {
	char name[40];      // the Rack param's name
	char shortName[9];  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
	const char* steps;  // U_SWITCH: the positions, '|' between them
};

inline const ParamDef& param(int id) {
	struct Table {
		ParamDef d[P_COUNT];
		Table() {
			auto set = [this](int i, const char* name, const char* sh, float lo, float hi, float def, Unit u, const char* steps = nullptr) {
				ParamDef& p = d[i];
				std::snprintf(p.name, sizeof(p.name), "%s", name);
				std::snprintf(p.shortName, sizeof(p.shortName), "%s", sh);
				p.min = lo;
				p.max = hi;
				p.def = def;
				p.unit = u;
				p.steps = steps;
			};
			set(P_LEVEL, "Master level", "Master", 0.f, 1.f, 0.8f, U_PCT);
			set(P_SENDA, "Send A (Core's bus A)", core::words::kReverb, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDB, "Send B (Core's bus B)", core::words::kEcho, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDC, "Send C (Core's bus C)", core::words::kGrains, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDD, "Send D (Core's bus D)", core::words::kShimmer, 0.f, 1.f, 0.f, U_PCT);
			set(P_DUCK, "Duck under the kick: depth", "Duck", 0.f, 1.f, 0.f, U_PCT);
			set(P_DUCKREL, "Duck: release", "DuckRel", 0.f, 1.f, 0.4f, U_SEC);
			set(P_ENERGY, "Energy (the strip)", "Energy", 0.f, 1.f, 0.5f, U_PCT);
			set(P_NRG_SEQ, "Energy > sequence (thins out below)", "Nrg>Seq", 0.f, 1.f, 0.7f, U_PCT);
			set(P_NRG_FLT, "Energy > filters (open above)", "Nrg>Flt", 0.f, 1.f, 0.5f, U_PCT);
			set(P_SEQ, "Sequence", "Seq", 0.f, 1.f, 1.f, U_SWITCH, kOnOff);
			set(P_MUTAMT, "Mutate amount", "Mutate", 0.f, 1.f, 0.3f, U_PCT);
			set(P_GENTARGET, "GEN writes", "Target", 0.f, GT_COUNT - 1, GT_SEQ, U_SWITCH, kGenTargetSteps);
			set(P_GENDENS, "GEN density", "Density", 0.f, 1.f, 0.5f, U_PCT);
			set(P_XFADE, "Crossfader A <> B", "X-Fade", 0.f, 1.f, 0.f, U_PCT);
			set(P_XA, "Crossfader: scene A", "Scene A", -1.f, kScenes - 1, -1.f, U_INT);
			set(P_XB, "Crossfader: scene B", "Scene B", -1.f, kScenes - 1, -1.f, U_INT);
		}
	};
	static const Table t;
	return t.d[id < 0 ? 0 : (id >= P_COUNT ? P_COUNT - 1 : id)];
}

inline bool stepped(int id) {
	const ParamDef& d = param(id);
	return d.unit == U_SWITCH || d.unit == U_INT;
}
inline float clampParam(int id, float v) {
	const ParamDef& d = param(id);
	if (!std::isfinite(v))
		v = d.def;
	if (stepped(id))
		v = std::round(v);
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}
/// The key of a control (the patch's "live", MOD's targets, the editor, the bank).
inline void controlKey(int id, char* out, size_t size) {
	static const char* const keys[P_COUNT] = {"LEVEL", "SENDA", "SENDB", "SENDC", "SENDD", "DUCK", "DUCKREL",
	                                          "ENERGY", "NRG_SEQ", "NRG_FLT", "SEQ", "MUTAMT", "GENTARGET", "GENDENS",
	                                          "XFADE", "XA", "XB"};
	if (id >= 0 && id < P_COUNT)
		std::snprintf(out, size, "%s", keys[id]);
	else if (size)
		out[0] = 0;
}
/// A scene's tag ("A1".."D8") without the session header (tests, the panel).
inline void sceneTagOf(int s, char* out, size_t size) {
	if (s < 0)
		std::snprintf(out, size, "--");
	else
		std::snprintf(out, size, "%c%d", 'A' + s / 8, s % 8 + 1);
}
inline void valueText(int id, float v, char* out, size_t size) {
	const ParamDef& d = param(id);
	int n = static_cast<int>(std::lround(v));
	switch (d.unit) {
		case U_PCT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_SEC: timeText(0.02f * std::pow(100.f, clamp01(v)), out, size); break;
		case U_SWITCH: {
			char buf[24];
			if (d.steps && core::deviceStepName(d.steps, n - static_cast<int>(d.min), buf, sizeof(buf)))
				std::snprintf(out, size, "%s", buf);
			else
				std::snprintf(out, size, "%d", n);
			break;
		}
		case U_INT:
			if (id == P_XA || id == P_XB)
				sceneTagOf(n, out, size);
			else
				std::snprintf(out, size, "%d", n);
			break;
		default: std::snprintf(out, size, "%d", n); break;
	}
}
/// DUCK RELEASE 0..1 -> seconds, 20 ms .. 2 s.
inline float duckReleaseSeconds(float v) { return 0.02f * std::pow(100.f, clamp01(v)); }

struct Settings {
	float v[P_COUNT];
	Settings() { defaults(); }
	void defaults() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = param(i).def;
	}
	int step(int id) const { return static_cast<int>(std::lround(v[id])); }
	bool on(int id) const { return v[id] > 0.5f; }
};

/// A pattern (a scene button): the machine's controls, the eight slots'
/// settings, the sequence, which slots play.
struct Scene {
	bool used = false;
	char name[9] = {};
	float v[P_COUNT] = {};
	Kit kit;
	Seq seq;
	uint8_t plays = 0;  // bit s: slot s plays in this scene
	core::InsertState ins[kSlots];  // (graine2) each slot's insert (A and B); none in a scene of before
	float trim = 0.f;    // (corrjeu, S14) the soft level its sounds played at; 0 = a scene of before (the level stays)
	uint32_t drawn = 0;  // the GEN that level measures (0: none), not saved
};

}  // namespace graine
