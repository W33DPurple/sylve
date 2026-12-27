#pragma once
// ORAGE — the tables: the 48 effects of the pads (six families of eight), their
// four controls each, the global controls, the Rack params they are, and the
// pages of the Device button. Plain data, no engine and no Rack header: the
// tests (tests/test_device.cpp among them) include it alone.
//
// Pad rows, counted from the bottom of the Push (row 1) up, as on every machine:
//   8 FILTERS   LP, HP, SCREAM, COMB, PHASER, VOWEL, SMILE, WAH
//   7 REPEATS   RPT 1/4, RPT 1/8, RPT 1/16, RPT 1/32, STUTTER, REVERSE, HALFSPD, GATER
//   6 SPACE     REVERB, DELAY, DUB, FREEZE, SHIMMER, SPRING, WASH, ROOM
//   5 DESTROY   CRUSH, DOWNSMP, DRIVE, FUZZ, GLITCH, WOW, TAPESTOP, RADIO
//   4 RISERS    NOISE UP, PITCH UP, SWEEP, IMPACT, SUBDROP, DOWNLIFT, ROLL, REVCYM
//   3 CUTS      KILL LO, KILL MID, KILL HI, SILENCE, CLOSE, MONO, PUMP, GAP
//   1-2         the favourites (2026-11-04, PushOrage.hpp kFavs); the sixteen
//               recorded transitions are on rows 2-1 of Clip
// (2026-11-19, reana3) The four RPT pads have a third control, SHUFFLE (the
// beat shuffler: the repeats taken from the last bar, some backwards; 0 = as
// before). Its Rack param was there, unused (0).
// (lot 2512, machines) Five controls that were empty (their Rack params there, at 0 = as
// before): CRUSH FOLD (a wave folder behind the bits), DOWNSMP RING and NOTE (a ring
// modulator on Core's root), ROOM GATE (the gated room: each hit opens it, then it is cut),
// TAPESTOP KIND (SPIN UP: from nothing to its speed; YOYO: slows and catches up, over and
// over); and three patterns more at the end of GATE's.
// (lot 9, orage2) More of them, each at 0 = as before: PHASE 90 FLNG (a tape flange in its
// place), REVERSE KIND and SPRD (SCRUB: the last beats under a hand that goes back and
// forth, in grains), SPRING HIT (the tank knocked as the pad comes down); at the end of
// their lists TAPESTOP VINYL and BACKSPIN, DOWNLIFT REESE. And eight controls with no room
// left on their effect (G_FEEL .. G_SIREN_BEND, the page REPEAT 5/5).
// PUMP's source: the clock, SC IN, or the side-chain bus (BUS: the kick FORET
// publishes, core/Sidechain.hpp; the clock while nobody publishes).
#include "../../core/Device.hpp"

#include <cmath>
#include <cstdint>

namespace orage {

constexpr int kFamilies = 6;
constexpr int kPerFamily = 8;
constexpr int kEffects = kFamilies * kPerFamily;  // 48
constexpr int kFxParams = 4;                     // controls of one effect
constexpr int kSlots = 16;                       // recorded transitions (pad rows 1-2, from the bottom)
// (patterns32, 2026-11-22) one scene per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kScenes = 32;

enum Family { F_FILTER, F_REPEAT, F_SPACE, F_DESTROY, F_RISER, F_CUT };

enum Effect {
	E_LP, E_HP, E_SCREAM, E_COMB, E_PHASER, E_VOWEL, E_SMILE, E_WAH,
	E_RPT4, E_RPT8, E_RPT16, E_RPT32, E_STUTTER, E_REVERSE, E_HALF, E_GATER,
	E_REVERB, E_DELAY, E_DUB, E_FREEZE, E_SHIMMER, E_SPRING, E_WASH, E_ROOM,
	E_CRUSH, E_DOWNSMP, E_DRIVE, E_FUZZ, E_GLITCH, E_WOW, E_TAPESTOP, E_RADIO,
	E_NOISEUP, E_PITCHUP, E_SWEEP, E_IMPACT, E_SUBDROP, E_DOWNLIFT, E_ROLL, E_REVCYM,
	E_KILLLO, E_KILLMID, E_KILLHI, E_SILENCE, E_CLOSE, E_MONO, E_PUMP, E_GAP,
};

constexpr int familyOf(int effect) { return effect / kPerFamily; }

/// One control of an effect. `name` is what the display and the Device page
/// show (eight characters, unique on a page: the effect's tag first); nullptr =
/// the effect has nothing there (the Rack param exists, unused).
struct FxParamDef {
	const char* name;
	uint8_t kind;       // core::DeviceKind
	const char* steps;  // DEV_SWITCH: the positions
	float def;          // the Rack value at start (a switch: its position)
};
struct FxDef {
	const char* name;  // on the pads' display, eight characters
	FxParamDef p[kFxParams];
};

using core::DEV_BIPOLAR;
using core::DEV_DIAL;
using core::DEV_PERCENT;
using core::DEV_SWITCH;

constexpr const char* kBars = "1 BAR|2 BARS|4 BARS|8 BARS|16 BARS";
constexpr const char* kOldNames = "CUT|1 BAR|2 BARS|4 BARS";  // (lot 6, effets) OldBar.hpp
constexpr FxParamDef kNone = {nullptr, DEV_DIAL, nullptr, 0.f};

constexpr FxDef kFx[kEffects] = {
	// --- FILTERS -------------------------------------------------------------------
	{"LP", {{"LP Up to", DEV_DIAL, nullptr, 0.35f}, {"LP Reso", DEV_DIAL, nullptr, 0.45f}, {"LP Drive", DEV_DIAL, nullptr, 0.3f}, {"LP Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"HP", {{"HP Up to", DEV_DIAL, nullptr, 0.55f}, {"HP Reso", DEV_DIAL, nullptr, 0.4f}, {"HP Drive", DEV_DIAL, nullptr, 0.3f}, {"HP Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"SCREAM", {{"Scr Cut", DEV_DIAL, nullptr, 0.35f}, {"Scr Reso", DEV_DIAL, nullptr, 0.8f}, {"Scr Drv", DEV_DIAL, nullptr, 0.75f}, {"Scr Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"COMB", {{"Cmb Note", DEV_BIPOLAR, nullptr, 0.5f}, {"Cmb Fdbk", DEV_DIAL, nullptr, 0.8f}, {"Cmb Damp", DEV_DIAL, nullptr, 0.4f}, {"Cmb Mix", DEV_PERCENT, nullptr, 0.8f}}},
	{"PHASE 90", {{"Phs Spd", DEV_DIAL, nullptr, 0.45f}, {"Phs Mode", DEV_SWITCH, "SCRIPT|BLOCK", 0.f}, {"Phs Flng", DEV_PERCENT, nullptr, 0.f}, {"Phs Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"VOWEL", {{"Vow From", DEV_DIAL, nullptr, 0.f}, {"Vow To", DEV_DIAL, nullptr, 1.f}, {"Vow Reso", DEV_DIAL, nullptr, 0.5f}, {"Vow Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"SMILE", {{"Sml Freq", DEV_DIAL, nullptr, 0.5f}, {"Sml Q", DEV_DIAL, nullptr, 0.6f}, {"Sml Rad", DEV_DIAL, nullptr, 0.5f}, {"Sml Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"WAH", {{"Wah Rate", DEV_SWITCH, "1/16|1/8|1/4|1/2|1 BAR", 2.f}, {"Wah Rnge", DEV_DIAL, nullptr, 0.6f}, {"Wah Q", DEV_DIAL, nullptr, 0.6f}, {"Wah Mix", DEV_PERCENT, nullptr, 1.f}}},
	// --- REPEATS -------------------------------------------------------------------
	{"RPT 1/4", {{"R4 Gate", DEV_PERCENT, nullptr, 1.f}, {"R4 Fade", DEV_DIAL, nullptr, 0.f}, {"R4 Shuf", DEV_PERCENT, nullptr, 0.f}, {"R4 Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"RPT 1/8", {{"R8 Gate", DEV_PERCENT, nullptr, 1.f}, {"R8 Fade", DEV_DIAL, nullptr, 0.f}, {"R8 Shuf", DEV_PERCENT, nullptr, 0.f}, {"R8 Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"RPT 1/16", {{"R16 Gate", DEV_PERCENT, nullptr, 1.f}, {"R16 Fade", DEV_DIAL, nullptr, 0.f}, {"R16 Shuf", DEV_PERCENT, nullptr, 0.f}, {"R16 Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"RPT 1/32", {{"R32 Gate", DEV_PERCENT, nullptr, 1.f}, {"R32 Fade", DEV_DIAL, nullptr, 0.f}, {"R32 Shuf", DEV_PERCENT, nullptr, 0.f}, {"R32 Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"STUTTER", {{"Stt From", DEV_SWITCH, "1/4|1/8|1/16", 1.f}, {"Stt To", DEV_SWITCH, "1/16|1/32|1/32T", 2.f}, {"Stt Time", DEV_SWITCH, "1/2 BAR|1 BAR|2 BARS", 1.f}, {"Stt Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"REVERSE", {{"Rev Len", DEV_SWITCH, "1/8|1/4|1/2|1 BAR", 1.f}, {"Rev Kind", DEV_SWITCH, "REVERSE|SCRUB", 0.f}, {"Rev Sprd", DEV_DIAL, nullptr, 0.f}, {"Rev Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"HALFSPD", {{"Hlf Spd", DEV_SWITCH, "1/2|1/4", 0.f}, {"Hlf Len", DEV_SWITCH, "1/2 BAR|1 BAR|2 BARS", 1.f}, kNone, {"Hlf Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"GATE", {{"Gat Rate", DEV_SWITCH, "1/8|1/16|1/32", 1.f}, {"Gat Duty", DEV_DIAL, nullptr, 0.5f}, {"Gat Patt", DEV_SWITCH, "STRAIGHT|TRANCE|OFFBEAT|3-3-2|GALLOP|CLAVE", 0.f}, {"Gat Dpth", DEV_PERCENT, nullptr, 1.f}}},
	// --- SPACE ---------------------------------------------------------------------
	{"REVERB", {{"Rvb Time", DEV_DIAL, nullptr, 0.5f}, {"Rvb Tone", DEV_DIAL, nullptr, 0.6f}, {"Rvb Pre", DEV_DIAL, nullptr, 0.2f}, {"Rvb Levl", DEV_PERCENT, nullptr, 0.8f}}},
	{"DELAY", {{"Dly Time", DEV_SWITCH, "1/16|1/8|1/8D|1/4|1/4D|1/2", 2.f}, {"Dly Fdbk", DEV_DIAL, nullptr, 0.55f}, {"Dly Tone", DEV_DIAL, nullptr, 0.5f}, {"Dly Levl", DEV_PERCENT, nullptr, 0.7f}}},
	{"DUB", {{"Dub Time", DEV_SWITCH, "1/8|1/8D|1/4|1/4D", 1.f}, {"Dub Ints", DEV_DIAL, nullptr, 0.6f}, {"Dub Tone", DEV_DIAL, nullptr, 0.5f}, {"Dub Levl", DEV_PERCENT, nullptr, 0.8f}}},
	{"FREEZE", {{"Frz Grab", DEV_SWITCH, "1/16|1/8|1/4|SPECTRUM", 1.f}, {"Frz Tone", DEV_DIAL, nullptr, 0.6f}, {"Frz Rel", DEV_DIAL, nullptr, 0.3f}, {"Frz Levl", DEV_PERCENT, nullptr, 0.8f}}},
	{"SHIMMER", {{"Shm Time", DEV_DIAL, nullptr, 0.6f}, {"Shm Shft", DEV_SWITCH, "OCTAVE|FIFTH|2 OCT", 0.f}, {"Shm Fdbk", DEV_DIAL, nullptr, 0.5f}, {"Shm Levl", DEV_PERCENT, nullptr, 0.7f}}},
	{"SPRING", {{"Spr Tone", DEV_DIAL, nullptr, 0.5f}, {"Spr Hit", DEV_DIAL, nullptr, 0.f}, kNone, {"Spr Levl", DEV_PERCENT, nullptr, 0.8f}}},
	{"WASH", {{"Wsh Time", DEV_DIAL, nullptr, 0.7f}, {"Wsh Low", DEV_DIAL, nullptr, 0.4f}, {"Wsh Tone", DEV_DIAL, nullptr, 0.5f}, {"Wsh Levl", DEV_PERCENT, nullptr, 0.8f}}},
	{"ROOM", {{"Rm Time", DEV_DIAL, nullptr, 0.3f}, {"Rm Tone", DEV_DIAL, nullptr, 0.6f}, {"Rm Gate", DEV_DIAL, nullptr, 0.f}, {"Rm Levl", DEV_PERCENT, nullptr, 0.8f}}},
	// --- DESTROY -------------------------------------------------------------------
	{"CRUSH", {{"Cr Bits", DEV_DIAL, nullptr, 0.4f}, {"Cr Fold", DEV_DIAL, nullptr, 0.f}, kNone, {"Cr Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"DOWNSMP", {{"Ds Rate", DEV_DIAL, nullptr, 0.4f}, {"Ds Ring", DEV_DIAL, nullptr, 0.f}, {"Ds Note", DEV_BIPOLAR, nullptr, 0.5f}, {"Ds Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"DRIVE", {{"Drv Gain", DEV_DIAL, nullptr, 0.6f}, {"Drv Tone", DEV_DIAL, nullptr, 0.5f}, {"Drv Levl", DEV_DIAL, nullptr, 0.5f}, {"Drv Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"FUZZ", {{"Fz Dist", DEV_DIAL, nullptr, 0.6f}, {"Fz Filt", DEV_DIAL, nullptr, 0.4f}, {"Fz Levl", DEV_DIAL, nullptr, 0.4f}, {"Fz Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"GLITCH", {{"Gl Clock", DEV_SWITCH, "1/16|1/8|1/4|1/2", 1.f}, {"Gl Bend", DEV_DIAL, nullptr, 0.5f}, {"Gl Break", DEV_DIAL, nullptr, 0.5f}, {"Gl Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"WOW", {{"Wow Wow", DEV_DIAL, nullptr, 0.5f}, {"Wow Flut", DEV_DIAL, nullptr, 0.3f}, {"Wow Crak", DEV_DIAL, nullptr, 0.4f}, {"Wow Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"TAPESTOP", {{"Ts Time", DEV_SWITCH, "1/4|1/2|1 BAR|2 BARS", 1.f}, {"Ts Curve", DEV_DIAL, nullptr, 0.5f}, {"Ts Kind", DEV_SWITCH, "STOP|SPIN UP|YOYO|VINYL|BACKSPIN", 0.f}, {"Ts Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"RADIO", {{"Rad Band", DEV_DIAL, nullptr, 0.5f}, {"Rad Nois", DEV_DIAL, nullptr, 0.3f}, {"Rad Crsh", DEV_DIAL, nullptr, 0.4f}, {"Rad Mix", DEV_PERCENT, nullptr, 1.f}}},
	// --- RISERS --------------------------------------------------------------------
	{"NOISE UP", {{"Nz Bars", DEV_SWITCH, kBars, 2.f}, {"Nz Tone", DEV_DIAL, nullptr, 0.5f}, {"Nz Levl", DEV_PERCENT, nullptr, 0.6f}, {"Nz Width", DEV_DIAL, nullptr, 0.7f}}},
	{"PITCH UP", {{"Pu Bars", DEV_SWITCH, kBars, 2.f}, {"Pu Range", DEV_SWITCH, "1 OCT|2 OCT|3 OCT|SHEPARD", 1.f}, {"Pu Levl", DEV_PERCENT, nullptr, 0.45f}, {"Pu Detun", DEV_DIAL, nullptr, 0.4f}}},
	{"SWEEP", {{"Sw Bars", DEV_SWITCH, kBars, 2.f}, {"Sw Top", DEV_DIAL, nullptr, 0.6f}, {"Sw Reso", DEV_DIAL, nullptr, 0.4f}, {"Sw Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"IMPACT", {{"Im Size", DEV_DIAL, nullptr, 0.5f}, {"Im Tone", DEV_DIAL, nullptr, 0.5f}, {"Im Levl", DEV_PERCENT, nullptr, 0.7f}, {"Im Sub", DEV_DIAL, nullptr, 0.6f}}},
	{"SUBDROP", {{"Sd Len", DEV_SWITCH, "1/2 BAR|1 BAR|2 BARS", 1.f}, {"Sd Pitch", DEV_DIAL, nullptr, 0.5f}, {"Sd Levl", DEV_PERCENT, nullptr, 0.7f}, {"Sd Drive", DEV_DIAL, nullptr, 0.3f}}},
	{"DOWNLIFT", {{"Dl Bars", DEV_SWITCH, kBars, 1.f}, {"Dl Tone", DEV_DIAL, nullptr, 0.5f}, {"Dl Levl", DEV_PERCENT, nullptr, 0.6f}, {"Dl Kind", DEV_SWITCH, "NOISE|SHEPARD|WHOOSH|REESE", 0.f}}},
	{"ROLL", {{"Ro Bars", DEV_SWITCH, kBars, 1.f}, {"Ro Tone", DEV_DIAL, nullptr, 0.5f}, {"Ro Levl", DEV_PERCENT, nullptr, 0.6f}, {"Ro Pitch", DEV_DIAL, nullptr, 0.5f}}},
	{"REVCYM", {{"Rc Bars", DEV_SWITCH, kBars, 0.f}, {"Rc Tone", DEV_DIAL, nullptr, 0.6f}, {"Rc Levl", DEV_PERCENT, nullptr, 0.5f}, {"Rc Kind", DEV_SWITCH, "CYMBAL|SIREN UP|SIREN DN|TRILL", 0.f}}},
	// --- CUTS ----------------------------------------------------------------------
	// (lot 6, effets) Old: the bar before in place of the band cut (OldBar.hpp); Fade: it wears.
	{"KILL LO", {{"KL Freq", DEV_DIAL, nullptr, 0.6f}, {"KL Old", DEV_SWITCH, kOldNames, 0.f}, {"KL Fade", DEV_DIAL, nullptr, 0.f}, {"KL Kill", DEV_PERCENT, nullptr, 1.f}}},
	{"KILL MID", {kNone, {"KM Old", DEV_SWITCH, kOldNames, 0.f}, {"KM Fade", DEV_DIAL, nullptr, 0.f}, {"KM Kill", DEV_PERCENT, nullptr, 1.f}}},
	{"KILL HI", {{"KH Freq", DEV_DIAL, nullptr, 0.5f}, {"KH Old", DEV_SWITCH, kOldNames, 0.f}, {"KH Fade", DEV_DIAL, nullptr, 0.f}, {"KH Kill", DEV_PERCENT, nullptr, 1.f}}},
	{"SILENCE", {{"Sil Q", DEV_SWITCH, "FREE|1/16|1/8|1/4", 1.f}, {"Sil Fade", DEV_DIAL, nullptr, 0.2f}, kNone, {"Sil Dpth", DEV_PERCENT, nullptr, 1.f}}},
	{"CLOSE", {{"Cls Flr", DEV_DIAL, nullptr, 0.3f}, {"Cls Reso", DEV_DIAL, nullptr, 0.3f}, kNone, {"Cls Mix", DEV_PERCENT, nullptr, 1.f}}},
	{"MONO", {{"Mon Freq", DEV_DIAL, nullptr, 1.f}, kNone, kNone, {"Mon Dpth", DEV_PERCENT, nullptr, 1.f}}},
	{"PUMP", {{"Pmp Rate", DEV_SWITCH, "1/8|1/4|1/2", 1.f}, {"Pmp Rel", DEV_DIAL, nullptr, 0.5f}, {"Pmp Src", DEV_SWITCH, "CLOCK|SC IN|BUS", 0.f}, {"Pmp Dpth", DEV_PERCENT, nullptr, 0.8f}}},
	{"GAP", {{"Gap Pos", DEV_SWITCH, "BEAT 4|2 AND 4|OFFBEAT|LAST 1/8", 0.f}, {"Gap Fade", DEV_DIAL, nullptr, 0.2f}, kNone, {"Gap Dpth", DEV_PERCENT, nullptr, 1.f}}},
};

constexpr const char* kFamilyNames[kFamilies] = {"FILTER", "REPEAT", "SPACE", "DESTROY", "RISER", "CUT"};
constexpr const char* kFamilyTags[kFamilies] = {"FLT", "RPT", "SPC", "DST", "RIS", "CUT"};

// --- the Rack params of the module ------------------------------------------------
// 0..191: the four controls of each effect (effect * 4 + control); then the
// global controls.
constexpr int kFxParamBase = 0;
constexpr int fxParam(int effect, int k) { return kFxParamBase + effect * kFxParams + k; }
enum Global {
	G_ENERGY = kEffects * kFxParams,  // 192: the strip with nothing held: the intensity macro (TENSION, 2026-11-05)
	G_MORPH,      // scene morph time
	G_TRANS,      // transition sounds on / off
	G_TRANS_AMT,  // their amount
	G_CEILING,    // the safety limiter
	G_BASE,       // depth of a pad pressed lightly (pressure adds the rest)
	G_QUANT,      // pads start on the next sixteenth
	G_ORDER,      // the order of the families
	G_LEVEL,      // + family: 200..205, how much of each family
	G_SEND = G_LEVEL + kFamilies,  // wet only (ORAGE on a send of Core)
	G_BYPASS,
	G_HOLD,       // every press latches
	// --- added with the unified charter (appended: the ids above never move) ---
	G_DUCK,       // the master ducked by the kick: SC IN, or the side-chain bus (FORET); 0 = off
	G_DUCK_REL,   // its release
	G_RACK_NRG,   // 0 = the rack's ENERGY moves the macro and the depth (as before), 1 = the depth and half the macro (new ORAGE, 2026-11-05; the half macro 2026-11-17)
	G_LFO,        // + effect * kLfoParams + LFO_*: the LFO of each effect, on Core's clock
	P_COUNT = G_LFO + kEffects * 4
};

// --- the LFO of each effect (MOD tab) ---------------------------------------------
enum LfoControl { LFO_RATE, LFO_SHAPE, LFO_DEST, LFO_DEPTH, kLfoParams };
constexpr int lfoParam(int effect, int k) { return G_LFO + effect * kLfoParams + k; }
constexpr bool isLfoParam(int id) { return id >= G_LFO && id < G_LFO + kEffects * kLfoParams; }
constexpr int kLfoRates = 8;
constexpr const char* kLfoRateNames = "1/16|1/8|1/4|1/2|1 BAR|2 BARS|4 BARS|8 BARS";
constexpr int kLfoTicks[kLfoRates] = {6, 12, 24, 48, 96, 192, 384, 768};
enum LfoShape { SH_SINE, SH_TRI, SH_SAWUP, SH_SAWDN, SH_SQUARE, SH_SH, kLfoShapes };
constexpr const char* kLfoShapeNames = "SINE|TRI|SAW UP|SAW DN|SQUARE|S&H";
/// Where it goes: the amount of the effect (a tremolo of the effect), or one of its four controls.
constexpr const char* kLfoDestNames = "AMOUNT|CTRL 1|CTRL 2|CTRL 3|CTRL 4";
constexpr const char* kLfoNames[kLfoParams] = {"LFO Rate", "LFO Shp", "LFO Dest", "LFO Dpth"};
constexpr const char* kRackNrgNames = "ALL|DEPTH";
static_assert(kLfoParams == 4, "P_COUNT counts four LFO controls an effect");

// --- (2026-11-05, the live batch) two hand controls of Note --------------------------
// Appended after the four MOD amounts (device::kModAmounts, Rack params P_COUNT..+3):
// the ids above never move, an older patch has none (they load at their rest).
// COLOR: the DJ filter on one knob (left a low-pass, right a high-pass, the
// centre a wire: not one sample changes). ECHO: a throw into DELAY (first half)
// and DUB (second half) without holding a pad. Neither is kept by the scenes nor
// the bank (gestures of the hand, as the strip); both are in the Undo.
constexpr int kModAmountSlots = 4;  // = device::kModAmounts (checked there)
enum LiveGlobal {
	G_COLOR = P_COUNT + kModAmountSlots,
	G_ECHO,
	// (2026-11-05, son) The character of the five Lexicon 224s of SPACE (REVERB,
	// FREEZE, SHIMMER, WASH, ROOM), FX 5/5 "224": the bass time against the mid
	// time (x0.5 .. x2, the centre x1 = as before), the diffusion (1 .. 63, 21 =
	// as before) and the mode enhancement (the slow chorus of the network: OFF
	// .. strong; 2 = as before). An older patch has none: they load at their
	// rest, the sound of before.
	G_LEX_BASS,
	G_LEX_DIFF,
	G_LEX_MOD,
	// (lot 9, orage2) REPEAT 5/5: the feel of the six on the grid (RPT 1/4, 1/8, 1/16, 1/32,
	// STUTTER, GATE: straight, triplet, dotted), COMB's note in Core's scale (or its chord),
	// the dose that bends the siren. All at 0 = as before; an older patch has none.
	G_FEEL,
	G_COMB_TUNE = G_FEEL + 6,
	G_SIREN_BEND,
	P_ALL  // knob[] of the surface: the params, the MOD amounts' place (unused), COLOR, ECHO, the 224, the feel
};
constexpr int kFeels = 6;
constexpr int kFeelFx[kFeels] = {E_RPT4, E_RPT8, E_RPT16, E_RPT32, E_STUTTER, E_GATER};
constexpr const char* kFeelNames[kFeels] = {"R4 Feel", "R8 Feel", "R16 Feel", "R32 Feel", "Stt Feel", "Gat Feel"};
constexpr const char* kFeelSteps = "STRAIGHT|TRIPLET|DOTTED";
constexpr const char* kCombTunes = "FREE|SCALE|CHORD";
/// The param of the feel of effect `e`, -1 = it has none.
constexpr int feelParam(int e) { return e >= E_RPT4 && e <= E_STUTTER ? G_FEEL + e - E_RPT4 : e == E_GATER ? G_FEEL + 5 : -1; }
/// `rate` ticks with a feel. Nothing falls between two ticks: a dotted thirty-second (4.5) is
/// played 4, a triplet of 1/32T 2.
constexpr int feelTicks(int rate, int feel) {
	return feel == 1 ? (rate * 2 / 3 < 2 ? 2 : rate * 2 / 3) : feel == 2 ? rate * 3 / 2 : rate;
}
/// A param of the surface (knob[]): the P_COUNT of before and the two hand controls.
constexpr bool isParam(int id) { return id >= 0 && (id < P_COUNT || (id >= G_COLOR && id < P_ALL)); }
/// (2026-11-05, son) The 224's character: DIFF at rest is the network's 21 of 1..63.
constexpr float kLexDiffRest = 20.f / 62.f;
constexpr int kLexModSteps = 5;
constexpr const char* kLexModNames = "OFF|SLOW|NORMAL|DEEP|WIDE";
/// The bass time over the mid time, from its knob: x0.5 .. x2 (0.5 = x1).
inline float lexBassRatio(float knob) { return std::exp2(2.f * (knob < 0.f ? 0.f : knob > 1.f ? 1.f : knob) - 1.f); }
inline int lexDiffusion(float knob) {
	int d = static_cast<int>(std::lround(1.f + 62.f * (knob < 0.f ? 0.f : knob > 1.f ? 1.f : knob)));
	return d < 1 ? 1 : d > 63 ? 63 : d;
}
/// COLOR within this of its centre is the wire.
constexpr float kColorWire = 0.02f;

constexpr int kMorphSteps = 7;
constexpr const char* kMorphNames = "OFF|1/4|1/2|1 BAR|2 BARS|4 BARS|8 BARS";
constexpr int kMorphTicks[kMorphSteps] = {0, 24, 48, 96, 192, 384, 768};
constexpr int kOrders = 3;
constexpr const char* kOrderNames = "FLT 1ST|RPT 1ST|DST LAST";

/// Range and start of every Rack param (the module configures them from this,
/// the tests too).
struct ParamRange {
	float min, max, def;
};
inline int stepCount(const char* steps) { return core::deviceStepCount(steps); }
inline ParamRange paramRange(int id) {
	if (id < G_ENERGY) {
		const FxParamDef& d = kFx[id / kFxParams].p[id % kFxParams];
		if (d.kind == DEV_SWITCH)
			return {0.f, static_cast<float>(stepCount(d.steps) - 1), d.def};
		return {0.f, 1.f, d.def};
	}
	switch (id) {
		case G_ENERGY: return {0.f, 1.f, 0.f};
		case G_MORPH: return {0.f, kMorphSteps - 1.f, 0.f};
		case G_TRANS: return {0.f, 1.f, 1.f};
		case G_TRANS_AMT: return {0.f, 1.f, 0.7f};
		case G_CEILING: return {0.f, 1.f, 0.8f};
		case G_BASE: return {0.f, 1.f, 0.6f};
		case G_QUANT: return {0.f, 1.f, 1.f};
		case G_ORDER: return {0.f, kOrders - 1.f, 0.f};
		case G_SEND: return {0.f, 1.f, 0.f};
		case G_BYPASS: return {0.f, 1.f, 0.f};
		case G_HOLD: return {0.f, 1.f, 0.f};
		case G_DUCK: return {0.f, 1.f, 0.f};
		case G_DUCK_REL: return {0.f, 1.f, 0.4f};
		case G_RACK_NRG: return {0.f, 1.f, 1.f};  // (2026-11-05) DEPTH for a new ORAGE: the rack ENERGY no longer thins the mix
		case G_COLOR: return {0.f, 1.f, 0.5f};
		case G_ECHO: return {0.f, 1.f, 0.f};
		case G_LEX_BASS: return {0.f, 1.f, 0.5f};
		case G_LEX_DIFF: return {0.f, 1.f, kLexDiffRest};
		case G_LEX_MOD: return {0.f, kLexModSteps - 1.f, 2.f};
		case G_COMB_TUNE: return {0.f, 2.f, 0.f};
		default: break;
	}
	if (id >= G_FEEL && id < G_FEEL + kFeels)
		return {0.f, 2.f, 0.f};
	if (isLfoParam(id)) {
		switch ((id - G_LFO) % kLfoParams) {
			case LFO_RATE: return {0.f, kLfoRates - 1.f, 2.f};
			case LFO_SHAPE: return {0.f, kLfoShapes - 1.f, 0.f};
			case LFO_DEST: return {0.f, 4.f, 0.f};
			default: return {0.f, 1.f, 0.f};
		}
	}
	if (id >= G_LEVEL && id < G_LEVEL + kFamilies)
		return {0.f, 1.f, 1.f};
	return {0.f, 1.f, 0.f};
}
inline bool paramSwitch(int id) {
	if (id < G_ENERGY)
		return kFx[id / kFxParams].p[id % kFxParams].kind == DEV_SWITCH;
	if (isLfoParam(id))
		return (id - G_LFO) % kLfoParams != LFO_DEPTH;
	return id == G_MORPH || id == G_TRANS || id == G_QUANT || id == G_ORDER || id == G_SEND || id == G_BYPASS || id == G_HOLD
	       || id == G_RACK_NRG || id == G_LEX_MOD || (id >= G_FEEL && id <= G_COMB_TUNE);
}
/// The name and the positions of a global or LFO control that has no page of
/// the old DeviceMap (the charter's tabs reach them: PushOrage.hpp).
struct ExtraDef {
	const char* name;
	uint8_t kind;
	const char* steps;
};
inline ExtraDef extraDef(int id) {
	if (isLfoParam(id)) {
		int k = (id - G_LFO) % kLfoParams;
		static const char* const kSteps[kLfoParams] = {kLfoRateNames, kLfoShapeNames, kLfoDestNames, nullptr};
		return {kLfoNames[k], static_cast<uint8_t>(k == LFO_DEPTH ? DEV_PERCENT : DEV_SWITCH), kSteps[k]};
	}
	if (id >= G_FEEL && id < G_FEEL + kFeels)
		return {kFeelNames[id - G_FEEL], DEV_SWITCH, kFeelSteps};
	switch (id) {
		case G_COMB_TUNE: return {"Cmb Tune", DEV_SWITCH, kCombTunes};
		case G_SIREN_BEND: return {"Sir Bend", DEV_DIAL, nullptr};
		case G_DUCK: return {"Duck", DEV_PERCENT, nullptr};
		case G_DUCK_REL: return {"Duck Rel", DEV_DIAL, nullptr};
		case G_RACK_NRG: return {"Rack Nrg", DEV_SWITCH, kRackNrgNames};
		case G_HOLD: return {"Hold", DEV_SWITCH, "OFF|ON"};
		case G_COLOR: return {"Color", DEV_BIPOLAR, nullptr};
		case G_ECHO: return {"Echo", DEV_PERCENT, nullptr};
		case G_LEX_BASS: return {"224 Bass", DEV_BIPOLAR, nullptr};
		case G_LEX_DIFF: return {"224 Diff", DEV_DIAL, nullptr};
		case G_LEX_MOD: return {"224 Mod", DEV_SWITCH, kLexModNames};
		case G_ENERGY: return {"Tension", DEV_PERCENT, nullptr};  // (2026-11-05) the strip with nothing held: TENSION
		default: return {nullptr, DEV_DIAL, nullptr};
	}
}
/// The limiter's ceiling in volts, from its knob: 4 to 10 V.
inline float ceilingVolts(float knob) { return 4.f + 6.f * knob; }

// --- the Device button ------------------------------------------------------------
namespace device {

using namespace core;
/// After the P_COUNT params: the amounts of the four MOD jacks (the assignable
/// jacks, core/ModIn.hpp; appended, the ids above never move).
constexpr int kModAmounts = 4;
static_assert(kModAmounts == kModAmountSlots, "COLOR and ECHO come after the MOD amounts");
/// (2026-11-05) Then COLOR and ECHO. (lot 9, orage2) Then what is held (the transition that
/// plays, the effects, their variants), for the curves of the arrangement: Orage.cpp.
constexpr int kRackParams = P_ALL;

constexpr DeviceControl fxc(int effect, int k) {
	return kFx[effect].p[k].name ? DeviceControl{fxParam(effect, k), kFx[effect].p[k].name, kFx[effect].p[k].kind, kFx[effect].p[k].steps}
	                             : kDeviceNone;
}
constexpr DevicePage fxPage(const char* name, int a) {
	return {name, {fxc(a, 0), fxc(a, 1), fxc(a, 2), fxc(a, 3), fxc(a + 1, 0), fxc(a + 1, 1), fxc(a + 1, 2), fxc(a + 1, 3)}};
}

constexpr DevicePage kPages[] = {
	{"GLOBAL", {
		{G_ENERGY, "Tension", DEV_PERCENT, nullptr}, {G_MORPH, "Morph", DEV_SWITCH, kMorphNames},
		{G_TRANS, "Trans", DEV_SWITCH, "OFF|ON"}, {G_TRANS_AMT, "TransAmt", DEV_PERCENT, nullptr},
		{G_CEILING, "Ceiling", DEV_DIAL, nullptr}, {G_BASE, "Base", DEV_PERCENT, nullptr},
		{G_QUANT, "Quant", DEV_SWITCH, "OFF|ON"}, {G_ORDER, "Order", DEV_SWITCH, kOrderNames}}},
	{"FAMILIES", {
		{G_LEVEL + 0, "Filter", DEV_PERCENT, nullptr}, {G_LEVEL + 1, "Repeat", DEV_PERCENT, nullptr},
		{G_LEVEL + 2, "Space", DEV_PERCENT, nullptr}, {G_LEVEL + 3, "Destroy", DEV_PERCENT, nullptr},
		{G_LEVEL + 4, "Riser", DEV_PERCENT, nullptr}, {G_LEVEL + 5, "Cut", DEV_PERCENT, nullptr},
		{G_SEND, "Send", DEV_SWITCH, "OFF|ON"}, {G_BYPASS, "Bypass", DEV_SWITCH, "OFF|ON"}}},
	fxPage("LP+HP", E_LP), fxPage("SCRM+COMB", E_SCREAM), fxPage("PHSR+VOWL", E_PHASER), fxPage("SMILE+WAH", E_SMILE),
	fxPage("RPT4+RPT8", E_RPT4), fxPage("RPT16+32", E_RPT16), fxPage("STUT+REV", E_STUTTER), fxPage("HALF+GATE", E_HALF),
	fxPage("RVB+DELAY", E_REVERB), fxPage("DUB+FREEZE", E_DUB), fxPage("SHIM+SPRG", E_SHIMMER), fxPage("WASH+ROOM", E_WASH),
	fxPage("CRSH+DSMP", E_CRUSH), fxPage("DRV+FUZZ", E_DRIVE), fxPage("GLITCH+WOW", E_GLITCH), fxPage("STOP+RADIO", E_TAPESTOP),
	fxPage("NOISE+PTCH", E_NOISEUP), fxPage("SWP+IMPCT", E_SWEEP), fxPage("SUB+DOWN", E_SUBDROP), fxPage("ROLL+RCYM", E_ROLL),
	fxPage("KILL L+M", E_KILLLO), fxPage("KILLH+SIL", E_KILLHI), fxPage("CLS+MONO", E_CLOSE), fxPage("PUMP+GAP", E_PUMP),
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace orage
