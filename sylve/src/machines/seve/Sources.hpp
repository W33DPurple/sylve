#pragma once
// (v3 SEVE) The modulation sources of SEVE (eight; sixteen since app_seve), the global modulation.
// Pure C++17, no Rack, nothing allocated (tests/test_seve.cpp).
//
// Each source is one of seven TYPES, its settings eight values 0..1 (Rack
// params of the module, the same numbers in its scenes and its Undo) and,
// for the SEQUENCE, eight steps -1..1:
//   LFO     at the tempo (RATE = a division, 4 bars ... 1/16, triplets,
//           dotted; follows Core's clock), SHAPE sine / tri / saw up / saw
//           down / square / steps, PHASE = where its cycle starts
//   FREE    the same in Hz (RATE 0.02 ... 20 Hz), free of the clock
//   ENV     an attack (SHAPE) and a decay (RATE), started by TRIG: a pad, a
//           division of the clock, a rack scene landing, the kick, TRIG IN
//   RANDOM  a value drawn at each division (RATE), SHAPE = how far it jumps
//           (a walk ... anywhere), SMOOTH glides it
//   FOLLOW  the envelope of a sound (AUX: IN, the rack's kick, or one of the
//           machines on the voice bus), SHAPE = gain, RATE = release
//   SEQ     eight steps at a division (RATE), PHASE = its length, SHAPE = glide
//   CURVE   (02/12) a curve drawn (Curve.hpp, one a source, kept beside the
//           params): LOOP or ONCE, at the tempo (RATE = 8 bars ... 1/16, between
//           the ticks too) or in seconds. It reads none of SHAPE, PHASE, AUX.
//   TURING  (lot 0812H, modules) a loop of 16 bits that shifts at each
//           division (RATE): the bit leaving the loop comes back in, flipped
//           by CHANCE (SHAPE: 0 = LOCK, the loop frozen; 100 % = a new bit
//           each time), LENGTH 2-16 (PHASE), its low byte the output, STEPS
//           (AUX: free, or 2..15 levels, a stepped value to quantize). The
//           Turing Machine of Music Thing, the module Turing's loop.
//   COMBO   (app_seve) two other sources, mixed (Combo below)
//   WOGGLE  (Wogglebug.hpp) random voltages that chase each other: a value drawn
//           at each division (RATE), CHAOS (SHAPE: how nervous), EGO (PHASE: the
//           values near one another), OUT (AUX: which of its five is given).
//           TRIG: a new value now.
//   FRIENDS (JustFriends.hpp) six slopes tied together. FRIENDS sources side by
//           side are ONE machine: the first is its length (RATE), each one after
//           it runs 2, 3 ... 6 times as fast (INTONE, PHASE, spreads them; past
//           the middle, slower). They share every setting but DEPTH and OFFSET:
//           turning one's turns the first's (friendLead). CURVE (SHAPE), RAMP
//           (SMOOTH), PLAY (AUX): CYCLE, a stroke, a gate or a burst, and what fires it.
//   DEJAVU  (DejaVu.hpp) chance that remembers: a value at each division (RATE),
//           DEJA VU (SHAPE: all new ... 50 % = a loop, locked ... the loop out of
//           order), EDGE (PHASE: towards the two ends), LOOP (AUX: its length, and its
//           rhythm: every step, COIN, BURST, LATE). TRIG: another loop.
//   MUSE    (Muse.hpp) a register of 31 bits that composes: RATE = a pulse, the
//           eight steps are its eight sliders (what makes the note, what feeds the
//           register), TUNE (SHAPE) slides the theme along the register, LOOP
//           (PHASE) starts it again, OUT (AUX: STEPS, TUNE = 1 V/oct at CV OUT, BIT)
//   SHIFT   an analogue shift register (the Serge's): at each division (RATE) the
//           value of another source (FROM, PHASE) goes in, the ones before move on;
//           STAGE (SHAPE) = how many divisions late it is read: a canon
//   GRID    sixteen steps, four by four, two clocks: one walks the columns (RATE), the
//           other the rows (ROWS, SHAPE); GLIDE (PHASE), PATH (AUX). After the Rene.
// (lot 0812H, modules) SEQ: PULSES per step (1-8, no Rack param, kept beside
// the params as PACE): a step lasts that many divisions, the Metropolis'
// stages (1 everywhere = as before, to the bit).
// (app_seve) SEQ to 64 STEPS: the first eight stay the Rack params they were;
// the others, and how many are added to a LENGTH of 8, are kept beside the
// params (absent = the eight of before, to the bit). They last one division.
//   COMBO   (app_seve) two other sources made one: A (RATE), B (PHASE) and how
//           (SHAPE): A x B, A + B, the higher of the two, or A held at each
//           rise of B. It reads their output of the block before.
// Then for all: DEPTH (level) and OFFSET (-1..1) give the output, SMOOTH
// slews it (0 ... 2 s). The output is -1..1: what SEVE publishes on the rack
// bus (core/RackMod.hpp) for the routes of every machine, and its CV OUT x 5 V.
#include "../../core/ModIn.hpp"  // core::ModLfo, the rack bus
#include "../../core/Shared.hpp"
#include "Curve.hpp"
#include "DejaVu.hpp"
#include "JustFriends.hpp"
#include "Muse.hpp"
#include "Wogglebug.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace seve {

// (app_seve) sixteen: 9-16 after the params of the first eight (no number moves).
constexpr int kSources = core::kSeveSources;
constexpr int kColumns = 8;  // a page of sources on the Push, on the panel
constexpr int kSteps = 8;    // the steps that are Rack params
constexpr int kMaxSteps = 64;
constexpr int kMoreSteps = kMaxSteps - kSteps;
// (lot 0812H, modules) TURING after CURVE: no number moves.
enum Type : uint8_t { T_LFO, T_FREE, T_ENV, T_RANDOM, T_FOLLOW, T_SEQ, T_CURVE, T_TURING, T_COMBO, T_WOGGLE, T_FRIENDS, T_DEJAVU, T_MUSE, T_SHIFT, T_GRID, T_SLOPE, kTypes };
constexpr const char* kTypeNames[kTypes] = {"LFO", "FREE", "ENV", "RANDOM", "FOLLOW", "SEQ", "CURVE", "TURING", "COMBO", "WOGGLE", "FRIENDS", "DEJAVU", "MUSE", "SHIFT", "GRID", "SLOPE"};
/// The settings of a source (each a Rack param 0..1, OFFSET and the steps -1..1).
enum Knob : uint8_t { K_TYPE, K_RATE, K_SHAPE, K_DEPTH, K_OFFSET, K_SMOOTH, K_PHASE, K_AUX, kKnobs };
constexpr int kPerSource = kKnobs + kSteps;  // 16 params a source
constexpr int kParams = kSources * kPerSource;
inline int pid(int source, int k) { return source * kPerSource + k; }
inline int stepPid(int source, int step) { return source * kPerSource + kKnobs + step; }

// The divisions (in ticks of 24 ppqn), the order of core::ModLfo's.
constexpr int kDivs = 12;
constexpr int kDivTicks[kDivs] = {384, 192, 96, 48, 24, 12, 6, 32, 16, 8, 36, 18};
constexpr const char* kDivNames[kDivs] = {"4 BAR", "2 BAR", "1 BAR", "1/2", "1/4", "1/8", "1/16", "1/2T", "1/4T", "1/8T", "1/4D", "1/8D"};
/// The divisions slowest to fastest, for the knob: 4 BAR ... 1/16 with the triplets and dotted between.
constexpr int kDivOrder[kDivs] = {0, 1, 2, 3, 10, 7, 4, 11, 8, 5, 9, 6};
inline int divOf(float rate) {
	int i = static_cast<int>(rate * (kDivs - 1) + 0.5f);
	return kDivOrder[i < 0 ? 0 : (i >= kDivs ? kDivs - 1 : i)];
}
enum Shape : uint8_t { SH_SINE, SH_TRI, SH_SAWUP, SH_SAWDOWN, SH_SQUARE, SH_STEPS, kShapes };
constexpr const char* kShapeNames[kShapes] = {"SINE", "TRI", "SAW UP", "SAW DN", "SQUARE", "STEPS"};
inline int shapeOf(float v) {
	int i = static_cast<int>(v * (kShapes - 1) + 0.5f);
	return i < 0 ? 0 : (i >= kShapes ? kShapes - 1 : i);
}
enum Trig : uint8_t { TR_PAD, TR_QUARTER, TR_HALF, TR_BAR, TR_2BAR, TR_4BAR, TR_8BAR, TR_SCENE, TR_KICK, TR_IN, kTrigs };
constexpr const char* kTrigNames[kTrigs] = {"PAD", "1/4", "1/2", "1 BAR", "2 BAR", "4 BAR", "8 BAR", "SCENE", "KICK", "TRIG IN"};
constexpr int kTrigTicks[kTrigs] = {0, 24, 48, 96, 192, 384, 768, 0, 0, 0};
inline int trigOf(float v) {
	int i = static_cast<int>(v * (kTrigs - 1) + 0.5f);
	return i < 0 ? 0 : (i >= kTrigs ? kTrigs - 1 : i);
}
/// What FOLLOW hears: IN, the kick, then the machines of the voice bus (core/VoiceBus.hpp).
/// (v6 console) FRICHE, POLLEN, SOURCE, LIANE after SPORE: the value keeps its
/// step of a tenth (the eleven of before at 0..1 as saved), the four new
/// ones past 1 (the knob's range grows to 1.4).
// (corr flux F13) EPINE and GRAINE after LIANE (the knob to 1.6).
// (corr flux F18, T54) LUCIOLE's ten values after them (the knob to 2.6).
constexpr int kFollowMachines = 2 + core::kRackMachinesV6;
// (corrmod) ATELIER and LISIERE after them (the knob to 2.8): the places of before stay.
constexpr int kFollowLast = kFollowMachines + core::kLucioleValues;
constexpr int kFollows = kFollowLast + core::kRackMachines - core::kRackMachinesV6;
constexpr float kFollowStep = 0.1f;
constexpr const char* kFollowNames[kFollows] = {"IN",      "KICK",  "FORET",  "RACINE", "CANOPEE", "CHANT", "ROSEE", "BRUME", "ORAGE",
                                                "RECOLTE", "SPORE", "FRICHE", "POLLEN", "SOURCE",  "LIANE", "EPINE", "GRAINE",
                                                "LU KICK", "LU SNAR", "LU HAT", "LU SUB", "LU LOW", "LU MID", "LU HIGH", "LU BRIL", "LU RISE", "LU DROP",
                                                "ATELIER", "LISIERE"};
/// (2026-12-24, familles) What FOLLOW hears, by groups: a turn walks one, Shift = the next.
enum FollowGroup : uint8_t { FG_INPUTS, FG_MACHINES, FG_LUCIOLE, FG_COUNT };
constexpr const char* kFollowGroups[FG_COUNT] = {"INPUTS", "MACHINE", "LUCIOLE"};
constexpr uint8_t followGroupOf(int i) { return i < 2 ? FG_INPUTS : i >= kFollowMachines && i < kFollowLast ? FG_LUCIOLE : i < kFollows ? FG_MACHINES : core::families::NO_FAMILY; }
constexpr auto kFollowTable = core::families::tableOf<kFollows>(followGroupOf, kFollowGroups);
static_assert(kFollowTable.complete(), "a FOLLOW without a group (followGroupOf)");
inline int followOf(float v) {
	int i = static_cast<int>(v / kFollowStep + 0.5f);
	return i < 0 ? 0 : (i >= kFollows ? kFollows - 1 : i);
}
/// (lot2012 console2) ENV's AUX (NOTES): the machine whose notes start it too
/// (the FOLLOW list's machines, FORET ... GRAINE; IN, KICK, LUCIOLE's: none, -1).
/// 0 (every ENV of before): none. Its TRIG still starts it as well.
inline int envNoteMachine(float aux) {
	const int f = followOf(aux);
	return f >= 2 && f < kFollowMachines ? f - 2 : -1;
}
inline int typeOf(float v) {
	int i = static_cast<int>(v + 0.5f);
	return i < 0 ? 0 : (i >= kTypes ? kTypes - 1 : i);
}
/// (02/12) TYPE as 0..1, for the automation, the macros, a mapping: over the
/// six types of before (0 = LFO ... 1 = SEQ, as saved). CURVE is past the end
/// (1.2): nothing saved or moved over 0..1 reaches it or changes its type.
constexpr int kTypesMapped = T_SEQ + 1;
constexpr float kTypeMappedMax = static_cast<float>(kTypesMapped - 1);
inline float typeToNorm(float v) { return static_cast<float>(typeOf(v)) / kTypeMappedMax; }
inline float typeFromNorm(float x) {
	for (int t = kTypes - 1; t >= T_CURVE; t--)  // (lot 0812H, app_seve) TURING, COMBO, ... past CURVE
		if (x > (static_cast<float>(t) - 0.5f) / kTypeMappedMax)
			return static_cast<float>(t);
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	return std::round(x * kTypeMappedMax);
}
inline int seqLenOf(float v) {
	int i = 1 + static_cast<int>(v * (kSteps - 1) + 0.5f);
	return i < 1 ? 1 : (i > kSteps ? kSteps : i);
}
/// (lot 0812H, modules) TURING: LENGTH (PHASE) 2..16 bits, CHANCE (SHAPE)
/// the odds a bit flips (0 = LOCK, 1 = a coin each time: 50 %), STEPS (AUX,
/// the FOLLOW knob's tenths): 0 = free (the byte), else 2..15 levels.
constexpr int kTuringBits = 16;
constexpr int kTuringSteps = 15;  // free, 2 .. 15 levels
inline int turingLenOf(float v) {
	int i = 2 + static_cast<int>(v * (kTuringBits - 2) + 0.5f);
	return i < 2 ? 2 : (i > kTuringBits ? kTuringBits : i);
}
inline float turingFlipOf(float shape) { return 0.5f * (shape < 0.f ? 0.f : (shape > 1.f ? 1.f : shape)); }
inline int turingLevelsOf(float aux) {
	int i = static_cast<int>(aux / kFollowStep + 0.5f);
	i = i < 0 ? 0 : (i >= kTuringSteps ? kTuringSteps - 1 : i);
	return i == 0 ? 0 : i + 1;
}
/// The output of a loop (-1..1): its low byte, on `levels` steps (0 = free).
inline float turingValue(uint16_t reg, int levels) {
	float u = static_cast<float>(reg & 0xFFu) / 255.f;
	if (levels >= 2)
		u = std::floor(u * static_cast<float>(levels - 1) + 0.5f) / static_cast<float>(levels - 1);
	return 2.f * u - 1.f;
}
/// (lot 0812H, modules) SEQ PULSES: a step lasts 1..8 divisions.
constexpr int kMaxPulses = 8;

/// (app_seve) COMBO: its two sources (0-based), what it does of them.
enum Combo : uint8_t { CB_PROD, CB_SUM, CB_MAX, CB_HOLD, kCombos };
constexpr const char* kComboNames[kCombos] = {"A x B", "A + B", "MAX", "HOLD"};
inline int comboSourceOf(float v) {
	int i = static_cast<int>(v * (kSources - 1) + 0.5f);
	return i < 0 ? 0 : (i >= kSources ? kSources - 1 : i);
}
inline float comboSourceNorm(int s) { return static_cast<float>(s) / static_cast<float>(kSources - 1); }
inline int comboOf(float shape) {
	int i = static_cast<int>(shape * (kCombos - 1) + 0.5f);
	return i < 0 ? 0 : (i >= kCombos ? kCombos - 1 : i);
}
/// WOGGLE: OUT (AUX, tenths), the one that chases first.
constexpr int kWoggleOf[WO_COUNT] = {WO_WOGGLE, WO_SMOOTH, WO_STEPPED, WO_BURST, WO_RING};
inline int woggleIndex(float aux) {
	const int i = static_cast<int>(aux / kFollowStep + 0.5f);
	return i < 0 ? 0 : (i >= WO_COUNT ? WO_COUNT - 1 : i);
}
/// BURST and RING are gates, 0..1; the others go both ways.
inline bool woggleGate(float aux) { return kWoggleOf[woggleIndex(aux)] >= WO_BURST; }
/// FRIENDS: PLAY (AUX, tenths). CYCLE; a stroke at each trigger of the list of
/// ENV; a gate held for half a division, or as long as the kick.
/// (lot 2512) VOLLEY after them: a trigger = that many strokes, one after the other.
constexpr int kFriendHoldKick = 1 + kTrigs + 3, kFriendVolley = kFriendHoldKick + 1;
constexpr struct { uint8_t trig, strokes; } kVolleys[] = {{TR_HALF, 3}, {TR_BAR, 6}, {TR_2BAR, 6}, {TR_4BAR, 6}, {TR_KICK, 6}};
constexpr int kFriendPlays = kFriendVolley + 5;
constexpr const char* kFriendPlayNames[kFriendPlays] = {"CYCLE",  "PAD",   "1/4",  "1/2",     "1 BAR",    "2 BAR",    "4 BAR",   "8 BAR",
                                                        "SCENE", "KICK", "TRIG IN", "HOLD 1/2", "HOLD 1B", "HOLD 2B", "HOLD KIK",
                                                        "3x 1/2", "6x 1 BAR", "6x 2 BAR", "6x 4 BAR", "6x KICK"};
inline int friendPlayOf(float aux) {
	const int i = static_cast<int>(aux / kFollowStep + 0.5f);
	return i < 0 ? 0 : (i >= kFriendPlays ? kFriendPlays - 1 : i);
}
/// DEJAVU: LOOP (AUX, tenths): the seven lengths, then the same with each rhythm.
inline int dejaPlayOf(float aux) {
	const int i = static_cast<int>(aux / kFollowStep + 0.5f);
	return i < 0 ? 0 : (i >= kDejaPlays ? kDejaPlays - 1 : i);
}
static_assert(kDejaPlays <= kFollows, "LOOP fits the knob");
/// MUSE: a step (-1..1) is a slider of forty places; TUNE (SHAPE) 0..30 places
/// along the register; LOOP (PHASE) in pulses, 0 = never (it starts again every
/// 4096, so that a place in the song always plays the same); OUT (AUX, tenths).
inline int museTapOf(float step) {
	const int i = static_cast<int>((step + 1.f) * 0.5f * static_cast<float>(muse::kTaps - 1) + 0.5f);
	return i < 0 ? 0 : (i >= muse::kTaps ? muse::kTaps - 1 : i);
}
inline float museStepOf(int tap) { return 2.f * static_cast<float>(tap) / static_cast<float>(muse::kTaps - 1) - 1.f; }
inline int museTuneOf(float shape) { return static_cast<int>(shape * 30.f + 0.5f); }
constexpr int kMuseLoops = 6;
constexpr int kMuseLoopOf[kMuseLoops] = {4096, 8, 16, 32, 64, 128};
constexpr const char* kMuseLoopNames[kMuseLoops] = {"--", "8", "16", "32", "64", "128"};
inline int museLoopOf(float phase) {
	const int i = static_cast<int>(phase * (kMuseLoops - 1) + 0.5f);
	return i < 0 ? 0 : (i >= kMuseLoops ? kMuseLoops - 1 : i);
}
enum MuseOut : uint8_t { MO_STEPS, MO_TUNE, MO_BIT, kMuseOuts };
constexpr const char* kMuseOutNames[kMuseOuts] = {"STEPS", "TUNE", "BIT"};
inline int museOutOf(float aux) {
	const int i = static_cast<int>(aux / kFollowStep + 0.5f);
	return i < 0 ? 0 : (i >= kMuseOuts ? kMuseOuts - 1 : i);
}
/// SHIFT: STAGE 1..8.
constexpr int kStages = 8;
inline int stageOf(float shape) {
	const int i = 1 + static_cast<int>(shape * (kStages - 1) + 0.5f);
	return i < 1 ? 1 : (i > kStages ? kStages : i);
}
/// (lot 6, effets) SLOPE: another source, its rises and its falls each at their own
/// speed (RISE = RATE, FALL = SHAPE: the seconds of the whole travel, 0 = at once;
/// FROM = PHASE), and MODE (AUX, tenths): that; its PEAKs, held for RISE, let down over
/// FALL; MOVE, what is left of it once that is taken away (0 when it stays where it is);
/// GATE, 1 while it is over that. Ref: ref/moteurs/slope/SOURCES.md.
enum SlopeMode : uint8_t { SL_SLOPE, SL_PEAK, SL_MOVE, SL_GATE, kSlopes };
constexpr const char* kSlopeNames[kSlopes] = {"SLOPE", "PEAK", "MOVE", "GATE"};
inline int slopeOf(float aux) {
	const int i = static_cast<int>(aux / kFollowStep + 0.5f);
	return i < 0 || i >= kSlopes ? 0 : i;
}
inline float slopeSec(float v) { return v <= 0.005f ? 0.f : 0.005f * std::pow(4000.f, v > 1.f ? 1.f : v); }  // 5 ms .. 20 s
/// GRID: sixteen steps; PATH: the two clocks; a snake (both clocks push it); there
/// and back; the rows pushed by the columns too (a diagonal).
constexpr int kGridSteps = 16;
enum GridPath : uint8_t { GP_XY, GP_SNAKE, GP_BOUNCE, GP_DIAG, kGridPaths };
constexpr const char* kGridPathNames[kGridPaths] = {"X Y", "SNAKE", "BOUNCE", "DIAG"};
inline int gridPathOf(float aux) {
	const int i = static_cast<int>(aux / kFollowStep + 0.5f);
	return i < 0 ? 0 : (i >= kGridPaths ? kGridPaths - 1 : i);
}
/// The step where `x` columns and `y` rows were walked since the start.
inline int gridAt(int path, int64_t x, int64_t y) {
	auto fold = [](int64_t n) { const int i = static_cast<int>(n % 6); return i < 4 ? i : 6 - i; };
	switch (path) {
		case GP_SNAKE: {
			const int n = static_cast<int>((x + y) % kGridSteps), r = n / 4, c = n % 4;
			return 4 * r + (r & 1 ? 3 - c : c);
		}
		case GP_BOUNCE: return 4 * fold(y) + fold(x);
		case GP_DIAG: return 4 * static_cast<int>((x + y) % 4) + static_cast<int>(x % 4);
		default: return 4 * static_cast<int>(y % 4) + static_cast<int>(x % 4);
	}
}
/// The knobs of FRIENDS at 0 = a sine, 1 : 2 ... : 6, a top in the middle.
inline float friendCurve(float shape) { return 1.f - shape; }
inline float friendIntone(float phase) { return 1.f - phase; }
inline float friendRamp(float smooth) { return 0.5f - 0.5f * smooth; }
/// Steps 9-64: whole numbers, 32767 = 1 (the Undo and the scenes hold many).
inline int16_t moreOf(float v) { return static_cast<int16_t>(std::lround((v < -1.f ? -1.f : (v > 1.f ? 1.f : v)) * 32767.f)); }

/// Exponential laws of the knobs.
inline float expMap(float v, float lo, float hi) { return lo * std::pow(hi / lo, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
inline float freeHz(float rate) { return expMap(rate, 0.02f, 20.f); }
inline float decaySec(float rate) { return expMap(rate, 0.01f, 8.f); }
inline float attackSec(float shape) { return expMap(shape, 0.001f, 4.f); }
inline float releaseSec(float rate) { return expMap(rate, 0.01f, 2.f); }
inline float smoothSec(float smooth) { return smooth <= 0.001f ? 0.f : expMap(smooth, 0.002f, 2.f); }
inline float followGain(float shape) { return expMap(shape, 0.5f, 8.f); }

/// (lot 0812D modfm, ANALYSE_0712 G4) PACE, AUX of LFO / RANDOM / SEQ / FREE
/// (no Rack param: Settings::pace, kept beside the params as the curves; 0 =
/// every patch of before). On the tempo: x2 and x4 (1/16 to 1/32 and 1/64,
/// read between Core's ticks), /2 /4 /8 (4 BAR to 8, 16, 32 BAR). FREE: x10
/// (0.2 .. 200 Hz). A pace added later goes after the last one.
constexpr int kPaces = 6;
constexpr const char* kPaceNames[kPaces] = {"x1", "x2", "x4", "/2", "/4", "/8"};
constexpr double kPaceOf[kPaces] = {1.0, 2.0, 4.0, 0.5, 0.25, 0.125};
constexpr float kFreeFast = 10.f;
inline int paceOf(float v) {
	const int i = v >= 0.f && v < 64.f ? static_cast<int>(v + 0.5f) : 0;
	return i < kPaces ? i : kPaces - 1;
}
/// PACE for a type: FREE has two (x1, x10), the tempo's six, the others none.
inline int pacesOf(int type) { return type == T_FREE ? 2 : (type == T_LFO || type == T_RANDOM || type == T_SEQ) ? kPaces : 1; }

/// The settings of the sources: what the Rack params hold.
struct Settings {
	float v[kParams];
	Curve curve[kSources];  // (02/12) no Rack param: the module's data
	float pace[kSources];   // (lot 0812D modfm) PACE (kPaceNames), no Rack param either
	uint8_t pulses[kSources][kSteps];  // (lot 0812H, modules) SEQ: divisions a step (1 = as before)
	// (corr flux F19, analyse finale G48) SEVE > SEVE: source `xFrom[s]` (1..8,
	// 0 = none) moves the RATE (a factor, +-2 octaves at 100 %: LFO, FREE) and the
	// DEPTH (added, 0..1) of source s. No Rack param: saved "cross" (absent = none).
	float xFrom[kSources];
	float xRate[kSources];
	float xDepth[kSources];
	int16_t more[kSources][kMoreSteps];  // (app_seve) SEQ: steps 9-64 (moreOf), no Rack param
	uint8_t extra[kSources];             // the steps added to a LENGTH of 8 (0 = as before)
	/// The length of a SEQ, 1..64.
	int seqLen(int s) const {
		const int n = seqLenOf(at(s, K_PHASE));
		return n < kSteps ? n : n + extra[s];
	}
	void setSeqLen(int s, int n) {
		n = n < 1 ? 1 : (n > kMaxSteps ? kMaxSteps : n);
		at(s, K_PHASE) = static_cast<float>((n < kSteps ? n : kSteps) - 1) / static_cast<float>(kSteps - 1);
		extra[s] = static_cast<uint8_t>(n > kSteps ? n - kSteps : 0);
	}
	/// The steps a source has on its page: a SEQ's LENGTH, a GRID's sixteen.
	int stepCount(int s) const { return type(s) == T_GRID ? kGridSteps : type(s) == T_MUSE ? static_cast<int>(muse::kSliders) : seqLen(s); }
	/// The eight sliders of a MUSE; none set: a tune of its own.
	static constexpr uint8_t kMuseFirst[muse::kSliders] = {9, 11, 14, 6, 11, 14, 4, 0};
	bool museUnset(int s) const {
		for (int i = 0; i < muse::kSliders; i++)
			if (step(s, i) != 0.f)
				return false;
		return true;
	}
	/// A slider as the screen shows it: the places that play (TUNE left out).
	float shownStep(int s, int i) const {
		return i < muse::kSliders && type(s) == T_MUSE && museUnset(s) ? museStepOf(kMuseFirst[i]) : stepAt(s, i);
	}
	/// Before a first slider is set: the others stay where they play.
	void museSet(int s) {
		if (type(s) == T_MUSE && museUnset(s))
			for (int i = 0; i < muse::kSliders; i++)
				step(s, i) = museStepOf(kMuseFirst[i]);
	}
	void museTaps(int s, uint8_t* t) const {
		const bool set_ = !museUnset(s);
		const int turn = museTuneOf(at(s, K_SHAPE));
		for (int i = 0; i < muse::kSliders; i++) {
			int k = set_ ? museTapOf(step(s, i)) : kMuseFirst[i];
			if ((i == muse::W || i == muse::X) && k >= 9)
				k = 9 + (k - 9 + turn) % 31;
			t[i] = static_cast<uint8_t>(k);
		}
	}
	float stepAt(int s, int i) const { return i < kSteps ? step(s, i) : static_cast<float>(more[s][i - kSteps]) / 32767.f; }
	void setStep(int s, int i, float x) {
		if (i < kSteps)
			step(s, i) = clampKnob(kKnobs, x);
		else if (i < kMaxSteps)
			more[s][i - kSteps] = moreOf(std::isfinite(x) ? x : 0.f);
	}
	int pulsesAt(int s, int i) const { return i < kSteps ? pulses[s][i] : 1; }
	int crossOf(int s) const {
		const int f = static_cast<int>(xFrom[s] + 0.5f) - 1;
		return f >= 0 && f < kSources && f != s && (xRate[s] != 0.f || xDepth[s] != 0.f) ? f : -1;
	}
	/// (lot 0812H) A step of source `s` lasts more than one division (within its length).
	bool pulsed(int s, int len) const {
		for (int i = 0; i < len && i < kSteps; i++)
			if (pulses[s][i] != 1)
				return true;
		return false;
	}
	static uint8_t pulseOf(int x) { return static_cast<uint8_t>(x < 1 ? 1 : (x > kMaxPulses ? kMaxPulses : x)); }
	/// (lot 0812D modfm) The pace a source plays at (1 = as before).
	double paceFactor(int s) const {
		const int t = type(s), i = paceOf(pace[s]);
		return t == T_FREE ? (i ? static_cast<double>(kFreeFast) : 1.0) : i < pacesOf(t) ? kPaceOf[i] : 1.0;
	}
	/// Faster than its tempo or FREE x10: read between the ticks, its output
	/// drawn between the blocks.
	bool paceFast(int s) const { return paceFactor(s) > 1.0; }
	Settings() { defaults(); }
	float& at(int s, int k) { return v[pid(s, k)]; }
	float at(int s, int k) const { return v[pid(s, k)]; }
	/// The FRIENDS source that leads `s`: the first of its run (six at most a run), `s` for any other type.
	int friendLead(int s) const {
		if (type(s) != T_FRIENDS)
			return s;
		int n = 0;
		while (n < s && type(s - 1 - n) == T_FRIENDS)
			n++;
		return s - n % JustFriends::kN;
	}
	/// The sources of the run that `lead` leads, itself counted.
	int friendRun(int lead) const {
		int n = 1;
		while (n < JustFriends::kN && lead + n < kSources && type(lead + n) == T_FRIENDS)
			n++;
		return n;
	}
	/// Where knob `k` of source `s` really is: a FRIENDS reads its first one's, but for its own TYPE, DEPTH and OFFSET.
	int homeOf(int s, int k) const { return k == K_TYPE || k == K_DEPTH || k == K_OFFSET || k >= kKnobs ? s : friendLead(s); }
	/// It gives 0..1, not -1..1.
	bool oneWay(int s) const {
		const int t = type(s);
		return t == T_ENV || t == T_FOLLOW || (t == T_WOGGLE && woggleGate(at(s, K_AUX))) || (t == T_FRIENDS && friendPlayOf(at(friendLead(s), K_AUX)) > 0);
	}
	float& step(int s, int i) { return v[stepPid(s, i)]; }
	float step(int s, int i) const { return v[stepPid(s, i)]; }
	int type(int s) const { return typeOf(at(s, K_TYPE)); }
	void defaultsOf(int s) {
		at(s, K_TYPE) = T_LFO;
		at(s, K_RATE) = 2.f / (kDivs - 1);  // 1 BAR
		at(s, K_SHAPE) = 0.f;               // SINE
		at(s, K_DEPTH) = 1.f;
		at(s, K_OFFSET) = 0.f;
		at(s, K_SMOOTH) = 0.f;
		at(s, K_PHASE) = 0.f;
		at(s, K_AUX) = 0.f;
		pace[s] = 0.f;
		extra[s] = 0;
		std::memset(more[s], 0, sizeof(more[s]));
		xFrom[s] = xRate[s] = xDepth[s] = 0.f;  // (corr flux F19)
		for (int i = 0; i < kSteps; i++) {
			step(s, i) = 0.f;
			pulses[s][i] = 1;
		}
	}
	void defaults() {
		for (int s = 0; s < kSources; s++) {
			defaultsOf(s);
			curve[s].defaults();
		}
		// A new SEVE: different shapes to start from (none moves anything until it is routed).
		at(1, K_RATE) = 3.f / (kDivs - 1);  // 1/2
		at(1, K_SHAPE) = 1.f / (kShapes - 1);  // TRI
		at(2, K_TYPE) = T_ENV;
		at(2, K_RATE) = 0.45f;
		at(2, K_PHASE) = static_cast<float>(TR_BAR) / (kTrigs - 1);
		at(3, K_TYPE) = T_RANDOM;
		at(3, K_RATE) = 6.f / (kDivs - 1);
		at(3, K_SMOOTH) = 0.4f;
		at(4, K_TYPE) = T_FOLLOW;
		at(4, K_AUX) = kFollowStep;  // the kick
		at(4, K_RATE) = 0.4f;
		at(4, K_SHAPE) = 0.5f;  // gain x2
		at(5, K_TYPE) = T_SEQ;
		at(5, K_RATE) = 5.f / (kDivs - 1);
		at(5, K_PHASE) = 1.f;
		for (int i = 0; i < kSteps; i++)
			step(5, i) = (i % 4 == 0) ? 1.f : (i % 2 ? -0.5f : 0.25f);
		at(6, K_TYPE) = T_FREE;
		at(6, K_RATE) = 0.35f;
		at(7, K_TYPE) = T_LFO;
		at(7, K_RATE) = 0.f;  // 4 BAR
		at(7, K_SHAPE) = 2.f / (kShapes - 1);  // SAW UP
		// (app_seve) 9-16: the same families, elsewhere.
		at(8, K_RATE) = 1.f / (kDivs - 1);  // 2 BAR
		at(8, K_PHASE) = 0.25f;
		at(9, K_TYPE) = T_FREE;
		at(9, K_RATE) = 0.15f;
		at(9, K_SHAPE) = 1.f / (kShapes - 1);
		at(10, K_TYPE) = T_ENV;
		at(10, K_RATE) = 0.3f;
		at(10, K_PHASE) = static_cast<float>(TR_QUARTER) / (kTrigs - 1);
		at(11, K_TYPE) = T_TURING;
		at(11, K_RATE) = 8.f / (kDivs - 1);
		at(11, K_SHAPE) = 0.15f;
		at(11, K_PHASE) = 6.f / (kTuringBits - 2);
		at(12, K_TYPE) = T_CURVE;
		at(12, K_RATE) = curveRateOf(3);
		curve[12].start(CS_BOUNCE);
		at(13, K_TYPE) = T_SEQ;
		at(13, K_RATE) = 1.f;  // 1/16
		setSeqLen(13, 16);
		for (int i = 0; i < 16; i++)
			setStep(13, i, (i % 3 == 0) ? 0.8f : (i % 4 == 2 ? 0.2f : -0.6f));
		at(14, K_TYPE) = T_COMBO;
		at(14, K_RATE) = comboSourceNorm(0);
		at(14, K_PHASE) = comboSourceNorm(3);
		at(15, K_TYPE) = T_RANDOM;
		at(15, K_RATE) = 4.f / (kDivs - 1);
		at(15, K_SHAPE) = 0.3f;
		at(15, K_SMOOTH) = 0.6f;
	}
	/// A value set within its range (TYPE stepped, OFFSET and the steps bipolar).
	static float clampKnob(int k, float x) {
		if (k == K_TYPE)
			return static_cast<float>(typeOf(x));
		float lo = (k == K_OFFSET || k >= kKnobs) ? -1.f : 0.f, hi = maxOf(k);
		return x < lo ? lo : (x > hi ? hi : x);
	}
	/// A patch, a set recalled while it plays: every value finite and in its range.
	void sanitize() {
		for (int i = 0; i < kParams; i++) {
			int k = i % kPerSource;
			float x = std::isfinite(v[i]) ? v[i] : defOf(i);
			v[i] = clampKnob(k, x);
		}
		for (Curve& c : curve)
			c.sanitize();
		for (float& p : pace)
			p = static_cast<float>(paceOf(std::isfinite(p) ? p : 0.f));
		for (int s = 0; s < kSources; s++) {  // (corr flux F19)
			auto c = [](float x, float lo, float hi) { return !std::isfinite(x) ? 0.f : (x < lo ? lo : (x > hi ? hi : x)); };
			xFrom[s] = std::round(c(xFrom[s], 0.f, static_cast<float>(kSources)));
			xRate[s] = c(xRate[s], -1.f, 1.f);
			xDepth[s] = c(xDepth[s], -1.f, 1.f);
		}
		for (int s = 0; s < kSources; s++) {  // (app_seve)
			if (extra[s] > kMoreSteps)
				extra[s] = kMoreSteps;
			for (int16_t& m : more[s])
				if (m < -32767)
					m = -32767;
		}
		for (auto& row : pulses)
			for (uint8_t& n : row)
				n = pulseOf(n);
	}
	static float minOf(int k) { return (k == K_OFFSET || k >= kKnobs) ? -1.f : 0.f; }
	static float maxOf(int k) {
		return k == K_TYPE ? static_cast<float>(kTypes - 1) : k == K_AUX ? kFollowStep * (kFollows - 1) : 1.f;  // (v6) AUX: the FOLLOW list
	}
	static float defOf(int k) {
		Settings d;
		return d.v[k];
	}
};

/// What a source hears from the world at each sample.
struct World {
	float dt = 1.f / 48000.f;
	float bpm = 120.f;
	bool running = false;
	int64_t tick = 0;
	float in = 0.f;          // the IN jack (volts)
	bool trigIn = false;     // a rising edge at TRIG IN this sample
	float kick = 0.f;        // the rack's kick follower 0..1
	float voice[core::kRackMachines] = {};  // each machine's sound (volts), the voice bus
	float luciole[core::kLucioleValues] = {};  // (corr flux F18) LUCIOLE's values 0..1
	uint32_t landings = 0;   // Core's count of rack scenes landed (SCENE triggers)
	uint32_t here = 0xFFFFFFFFu;  // (lot 29) the machines on the rack that sound, a bit each (GEN)
	// (lot2012 console2) the notes each machine started (a count; core/LineBus.hpp,
	// read only for the machines an ENV listens to): ENV NOTES
	uint32_t notes[core::kRackMachinesV6] = {};
};

/// One source running.
struct Source {
	double phase = 0.0;       // LFO / FREE, 0..1
	float lfoShown = 0.f;
	uint32_t cycle = 0;
	float stepsValue = 0.f;   // STEPS shape: drawn at each cycle
	float env = 0.f;
	int envStage = 0;         // 0 rest, 1 attack, 2 decay
	float envAmp = 1.f;
	float rnd = 0.f, rndFrom = 0.f;
	float follow = 0.f;
	float seqPos = 0.f;
	double freeTicks = 0.0;   // the clock when Core's is stopped
	int64_t lastTick = -1;
	// (v6, V5) SYNC / RESET while the clock runs: the cycles count from that tick.
	double tickOffset = 0.0;
	bool syncAsked = false;
	bool wasRunning = false;  // (v6, V6) Stop: the free clock goes on from where Core's was
	double lastRun = 0.0;
	bool kickWas = false;
	uint32_t landSeen = 0;
	bool landPrimed = false;
	int noteAt = -1;          // (lot2012 console2) ENV NOTES: the machine heard, its count seen
	uint32_t noteSeen = 0;
	float out = 0.f;          // after DEPTH / OFFSET / SMOOTH
	bool smoothPrimed = false;
	// (corr flux F19) SEVE > SEVE, set by Engine before each tick: the RATE
	// factor, the DEPTH added; an LFO moved runs its phase by increments.
	float comboA = 0.f, comboB = 0.f;  // (app_seve) COMBO: what its two sources gave
	bool comboHigh = false;
	float comboHeld = 0.f;
	double xRateMul = 1.0;
	float xWith = 0.f, xAmount = 0.f;  // WOGGLE: the other source and how much it INFLUENCEs
	Wogglebug wog;
	float wogFrom = 0.f, wogTo = 0.f, wogTime = 0.f;
	bool wogHit = false;
	JustFriends jf;  // FRIENDS: only the first of a run turns it
	bool friendFirst = false, friendLed = false;
	uint8_t friendNeed = 1, friendGates = 0;  // the slopes read, the inputs a pad fired
	float friendIn = 0.f;                     // the others: their slope
	double friendWas = -1.0, friendHold = 0.0;
	DejaVu deja;  // DEJAVU: its loop, saved with the patch
	int64_t dejaCell = 0;
	muse::Muse mus;
	int museAt = -1;          // the pulse it is at, in its loop
	float shiftIn = 0.f, line[kStages] = {};  // SHIFT: what it reads, the values that went in
	int lineAt = 0;
	float slope = 0.f, slopeFor = 0.f, slopeUp = 0.f, slopeDown = 0.f, slopeR = -1.f, slopeF = -1.f;  // SLOPE: where it is, since when
	bool slopeOver = false;
	float xDepthAdd = 0.f;
	bool xOn = false, xPrimed = false;
	double xPos = 0.0, xTicks = 0.0;
	uint32_t seed = 0x2545F491u;
	// (perf) The laws of the knobs (pow, exp: slow with MinGW), kept while the
	// knobs and the step stay the same.
	int cType = -1;
	float cRate = -2.f, cShape = -2.f, cSmooth = -2.f, cDt = -1.f;
	float kHz = 0.f, kAttack = 1.f, kDecay = 0.f, kAttC = 1.f, kRelC = 1.f, kGain = 1.f, kSmoothC = 1.f;
	bool kSmooth = false;
	// (02/12) CURVE
	double curveSub = 0.0;      // the part of a tick since Core's last one, and at the last SYNC
	double curveSubStart = 0.0;
	int64_t curveTickSeen = -1;
	double curveClock = -1.0;   // the clock (ticks) at the last sample
	double curvePos = 0.0;      // ONCE: 0..1 of its length
	bool curveOn = false;       // ONCE: it plays (else: it rests on END)
	bool curveFire = false;     // a pad, TRIG
	float curveAmp = 1.f;
	float curveShown = 0.f;     // where it reads, 0..1
	float kCurveHz = 1.f;
	int64_t paceCell = INT64_MIN;  // (lot 0812D modfm) RANDOM faster than the tick: the cell crossed last
	// (lot 0812H, modules) TURING: the loop (saved with the patch), drawn at
	// the first step when nothing gave it one.
	uint16_t turReg = 0;
	bool turPrimed = false;
	uint32_t turCount = 0;  // (uifin) the steps it made (Undo: the loop of before, in time)
	/// A new loop of random bits (DICE, a first TURING).
	void turingDraw() {
		uint16_t r = 0;
		for (int b = 0; b < kTuringBits; b++)
			r = static_cast<uint16_t>((r << 1) | (rand01() < 0.5f ? 1u : 0u));
		turReg = r ? r : 0xB5A3u;
		turPrimed = true;
	}
	/// One step of the loop: the bit leaving it comes back in, maybe flipped.
	void turingStep(int len, float flip) {
		if (!turPrimed)
			turingDraw();
		bool bit = ((turReg >> (len - 1)) & 1u) != 0;
		if (flip > 0.f && rand01() < flip)
			bit = !bit;
		turReg = static_cast<uint16_t>((turReg << 1) | (bit ? 1u : 0u));
		turCount++;
	}
	/// (uifin) Undo: the loop `reg` as it was at step `at`, turned to where it would be now.
	void turingBack(uint16_t reg, bool primed, uint32_t at, int len) {
		turReg = reg;
		turPrimed = primed;
		uint32_t d = turCount - at;
		if (d > static_cast<uint32_t>(kTuringBits))  // past its 16 bits it only turns over `len`
			d = static_cast<uint32_t>(kTuringBits) + (d - static_cast<uint32_t>(kTuringBits)) % static_cast<uint32_t>(len);
		for (; d > 0; d--)
			turReg = static_cast<uint16_t>((turReg << 1) | ((turReg >> (len - 1)) & 1u));
	}
	void coef(int type, float rate, float shape, float smooth, float dt) {
		if (type == cType && rate == cRate && shape == cShape && smooth == cSmooth && dt == cDt)
			return;
		cType = type;
		cRate = rate;
		cShape = shape;
		cSmooth = smooth;
		cDt = dt;
		kHz = freeHz(rate);
		kAttack = dt / attackSec(shape);
		kDecay = dt * 6.9f / decaySec(rate);  // -60 dB over the decay
		kAttC = 1.f - std::exp(-dt / 0.005f);
		kRelC = 1.f - std::exp(-dt / releaseSec(rate));
		kGain = followGain(shape);
		float ts = smoothSec(smooth);
		kSmooth = ts > 0.f;
		kSmoothC = kSmooth ? 1.f - std::exp(-dt / ts) : 1.f;
		if (type == T_CURVE)
			kCurveHz = 1.f / curveFreeSec(rate);
	}

	float rand01() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed % 100001u) / 100000.f;
	}
	void trigger(float amp) {
		envStage = 1;
		// (lot 29) Struck again before its end, softer or harder: it goes on from where it is (it
		// fell or leapt at once to the new force: a tick on what it moves).
		const float now = env * envAmp, to = amp < 0.f ? 0.f : (amp > 1.f ? 1.f : amp);
		if (to != envAmp) {
			envAmp = to > now ? to : now;
			env = envAmp > 0.f ? now / envAmp : 0.f;
		}
		curveFire = true;  // (02/12) a CURVE played ONCE (tick() forgets it on another type)
	}
	/// Back to the start (SYNC, RESET): the phases, the sequence, the clock.
	void restart() {
		phase = 0.0;
		seqPos = 0.f;
		freeTicks = 0.0;
		lastTick = -1;
		syncAsked = true;  // (v6, V5) a running clock: from this tick on
	}
	static float shapeAt(int shape, double ph, float steps) {
		float p = static_cast<float>(ph - std::floor(ph));
		switch (shape) {
			case SH_TRI: return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
			case SH_SAWUP: return 2.f * p - 1.f;
			case SH_SAWDOWN: return 1.f - 2.f * p;
			case SH_SQUARE: return p < 0.5f ? 1.f : -1.f;
			case SH_STEPS: return steps;
			default: return std::sin(6.2831853f * p);
		}
	}
	/// The position of the clock in ticks (Core's while it runs, its own at the tempo else).
	double clockTicks(const World& w) {
		if (w.running) {
			// (v6, V10) a count-in's negative ticks read as 0 (a negative % made the step index negative).
			double t = w.tick > 0 ? static_cast<double>(w.tick) : 0.0;
			if (!wasRunning) {
				wasRunning = true;
				tickOffset = 0.0;  // Play: Core's clock again, from its start
			}
			if (syncAsked) {
				syncAsked = false;
				tickOffset = t;  // (v6, V5) SYNC / RESET: the cycles start here (they ignored it while the clock ran)
			}
			lastRun = t - tickOffset;
			return lastRun > 0.0 ? lastRun : 0.0;
		}
		if (wasRunning) {
			wasRunning = false;
			freeTicks = lastRun;  // (v6, V6) Stop: no jump (the free clock was where it stopped before)
		}
		syncAsked = false;
		freeTicks += static_cast<double>(w.dt) * (w.bpm > 1.f ? w.bpm : 120.f) / 60.0 * core::kPPQN;
		return freeTicks;
	}
	/// A division of `div` ticks crossed this sample.
	bool crossed(const World& w, int div, double& ticks) {
		ticks = clockTicks(w);
		return crossedAt(w, div, ticks);
	}
	bool crossedAt(const World& w, int div, double ticks) {
		int64_t t = static_cast<int64_t>(ticks);
		bool hit = false;
		if (div > 0) {
			if (lastTick >= 0 && t != lastTick && (t / div) != (lastTick / div))
				hit = true;
			if (lastTick < 0 && w.running && t % div == 0)
				hit = true;
		}
		lastTick = t;
		return hit;
	}
	/// (lot2012 mesure step 2) TRIG = 1/4, 1/2: a division of the clock, as ever;
	/// 1 BAR ... 8 BAR: bars of the rack's meter (a waltz: every 3 beats), counted
	/// from its bar line. 4/4 from 0: what crossedAt gave, to the tick.
	bool crossedTrigAt(const World& w, int tr, double ticks) {
		const int div = kTrigTicks[tr];
		if (div < core::kTicksPerWhole)
			return crossedAt(w, div, ticks);
		const int n = div / core::kTicksPerWhole;
		const core::meter::State m = core::meter::current();
		const int64_t t = static_cast<int64_t>(ticks);
		bool hit = false;
		if (lastTick >= 0 && t != lastTick && m.barIndex(t) / n != m.barIndex(lastTick) / n)
			hit = true;
		if (lastTick < 0 && w.running && m.isBarLine(t) && m.barIndex(t) % n == 0)
			hit = true;
		lastTick = t;
		return hit;
	}

	/// What starts an ENV or a CURVE played ONCE. `crossing`: a division of the
	/// clock was crossed now (TRIG = 1/4 ... 8 BAR).
	bool trigFires(const World& w, int tr, bool crossing) {
		bool fire = crossing && w.running;  // the clock's: only while it runs
		if (tr == TR_SCENE) {
			if (!landPrimed) {
				landSeen = w.landings;
				landPrimed = true;
			}
			if (w.landings != landSeen) {
				landSeen = w.landings;
				fire = true;
			}
		}
		if (tr == TR_KICK) {
			bool on = w.kick > 0.5f;
			fire = on && !kickWas;
			kickWas = on;
		}
		if (tr == TR_IN && w.trigIn)
			fire = true;
		return fire;
	}

	/// (02/12) The clock for a CURVE: clockTicks() and the part of a tick since
	/// Core's last one (a curve of 1/16 is six ticks long: it would be six
	/// stairs). It never goes past the next tick. Stop goes on from there; SYNC
	/// and RESET start exactly where they are heard. `whole`: clockTicks().
	double curveTicks(const World& w, double& whole) {
		bool ran = wasRunning, sync = syncAsked;
		whole = clockTicks(w);
		if (!w.running) {
			if (ran) {
				freeTicks += curveSub - curveSubStart;
				whole = freeTicks > 0.0 ? freeTicks : 0.0;
			}
			curveSub = curveSubStart = 0.0;
			curveTickSeen = -1;
			return whole;
		}
		if (!ran)
			curveSubStart = 0.0;
		if (!ran || w.tick != curveTickSeen || w.tick < 0) {
			curveTickSeen = w.tick;
			curveSub = 0.0;
		}
		else {
			curveSub += static_cast<double>(w.dt) * (w.bpm > 1.f ? w.bpm : 120.f) / 60.0 * core::kPPQN;
			if (curveSub > 0.999999)
				curveSub = 0.999999;
		}
		if (sync)
			curveSubStart = curveSub;
		double t = whole + curveSub - curveSubStart;
		return t > 0.0 ? t : 0.0;
	}
	/// One sample of a CURVE. ONCE: each trigger starts it again at START,
	/// wherever it is; after END (and before the first trigger) it stays on
	/// END. A pad's velocity is how far it goes from END.
	float curveTick(const Curve& c, float rate, const World& w, bool entered) {
		if (entered) {
			curveOn = curveFire = false;
			curveClock = -1.0;
			curveSubStart = 0.0;
			lastTick = -1;
		}
		int len = kCurveDivTicks[curveDivOf(rate)];
		double whole = 0.0;
		double now = curveTicks(w, whole);
		double was = curveClock;
		curveClock = now;
		if (!c.once) {
			curveOn = curveFire = false;
			lastTick = -1;
			if (c.freeTime) {
				phase += static_cast<double>(kCurveHz) * w.dt;
				phase -= std::floor(phase);
			}
			else {
				double p = now / len;
				phase = p - std::floor(p);
			}
			float p = static_cast<float>(phase);
			curveShown = p < 1.f ? p : 0.99999994f;  // (a float just under 1 is never END)
			return c.at(curveShown);
		}
		int tr = c.trig < kTrigs ? c.trig : 0;
		bool crossing = false;
		if (kTrigTicks[tr] > 0)
			crossing = crossedTrigAt(w, tr, whole);
		else
			lastTick = -1;
		if (trigFires(w, tr, crossing)) {
			curveFire = true;
			envAmp = 1.f;
		}
		if (curveFire) {
			curveFire = false;
			curveOn = true;
			curvePos = 0.0;
			curveAmp = envAmp;
		}
		else if (curveOn) {
			if (c.freeTime)
				curvePos += static_cast<double>(kCurveHz) * w.dt;
			else {
				double due = static_cast<double>(w.dt) * (w.bpm > 1.f ? w.bpm : 120.f) / 60.0 * core::kPPQN;
				double d = now - was;
				if (was < 0.0 || d < 0.0 || d > 2.0 + due)
					d = due;  // Play, SYNC, another bar: it goes on at the tempo
				curvePos += d / len;
			}
			if (curvePos >= 1.0)
				curveOn = false;
		}
		float end = c.at(1.f);
		curveShown = curveOn ? static_cast<float>(curvePos) : 1.f;
		float v = c.at(curveShown);
		return curveAmp >= 1.f ? v : end + (v - end) * curveAmp;
	}

	/// WOGGLE. The voltages are worked out every 0.6 ms and slide from one to
	/// the next: the cost is that of an LFO, and its gates have no click.
	float woggleTick(const Settings& st, int s, const World& w, bool entered) {
		static constexpr float kEvery = 0.0006f;
		const int out = kWoggleOf[woggleIndex(st.at(s, K_AUX))];
		double ticks = 0.0;
		const int div = kDivTicks[divOf(st.at(s, K_RATE))];
		const bool hit = crossed(w, div, ticks);
		if (entered) {
			wog.seed(seed);
			curveFire = wogHit = false;
			wogTime = 0.f;
			wogFrom = wogTo = 0.f;
		}
		wogHit = wogHit || hit;
		wogTime += w.dt;
		if (wogTime >= kEvery || curveFire) {
			WoggleSet q;
			q.outside = true;
			q.chaos = st.at(s, K_SHAPE);
			q.ego = st.at(s, K_PHASE);
			q.influence = xOn ? xAmount : 0.f;
			// The chase goes with the beat: from half as fast to sixteen times.
			const float hz = (w.bpm > 1.f ? w.bpm : 120.f) / 60.f * static_cast<float>(core::kPPQN) / static_cast<float>(div);
			const float speed = (std::log2(hz / 0.3f) - 1.f + 5.f * q.chaos) / 7.64f;
			q.woggle = speed < 0.f ? 0.f : (speed > 1.f ? 1.f : speed);
			wog.tick(q, wogTime, wogHit, 0.5f + 0.5f * xWith, curveFire);
			curveFire = wogHit = false;
			wogTime = 0.f;
			wogFrom = wogTo;
			wogTo = out >= WO_BURST ? wog.out[out] : 2.f * wog.out[out] - 1.f;
		}
		const float t = w.dt >= kEvery ? 1.f : wogTime / kEvery;
		return wogFrom + (wogTo - wogFrom) * (t > 1.f ? 1.f : t);
	}
	/// FRIENDS, the first of its run: the slopes on the clock.
	float friendTick(const Settings& st, int s, const World& w) {
		const int div = kDivTicks[divOf(st.at(s, K_RATE))], play = friendPlayOf(st.at(s, K_AUX));
		const bool start = !friendLed || syncAsked || (w.running && !wasRunning);
		double whole = 0.0;
		const double now = curveTicks(w, whole);
		const double due = static_cast<double>(w.dt) * (w.bpm > 1.f ? w.bpm : 120.f) / 60.0 * core::kPPQN;
		double d = now - friendWas;
		if (friendWas < 0.0 || d < 0.0 || d > 2.0 + due)
			d = due;  // Play, SYNC, another bar: on at the tempo
		friendWas = now;
		FriendSet q;
		q.seconds = static_cast<float>(div);  // (in ticks, as `d`)
		q.intone = friendIntone(st.at(s, K_PHASE));
		q.curve = friendCurve(st.at(s, K_SHAPE));
		q.ramp = friendRamp(st.at(s, K_SMOOTH));
		q.mode = play == 0 ? FM_CYCLE : (play <= kTrigs ? FM_TRANSIENT : play >= kFriendVolley ? FM_VOLLEY : FM_SUSTAIN);
		const bool volley = play >= kFriendVolley, holds = play > kTrigs && !volley;
		if (volley)
			q.volley = kVolleys[play - kFriendVolley].strokes;
		if (!friendLed)
			friendHold = 0.0;
		if (start && play == 0) {
			jf.place(now / div, q.intone);
			d = 0.0;
		}
		friendLed = true;
		bool fire = curveFire, open = false;
		curveFire = false;
		if (play == kFriendHoldKick) {
			lastTick = -1;
			open = w.kick > 0.5f;
		}
		else if (play > 0) {
			const int tr = volley ? kVolleys[play - kFriendVolley].trig : play <= kTrigs ? play - 1 : TR_HALF + (play - 1 - kTrigs);
			bool crossing = false;
			if (kTrigTicks[tr] > 0)
				crossing = crossedTrigAt(w, tr, whole);
			else
				lastTick = -1;
			const bool hit = trigFires(w, tr, crossing);
			if (hit && holds)
				friendHold = 0.5 * kTrigTicks[tr];
			fire = fire || (hit && !holds);
		}
		else
			lastTick = -1;
		if (holds) {
			if (fire || friendGates)  // a pad: a beat long
				friendHold = core::kPPQN;
			open = open || friendHold > 0.0;
			friendHold = friendHold > d ? friendHold - d : 0.0;
		}
		const uint8_t gates = holds ? (open ? 0x3Fu : 0u) : static_cast<uint8_t>((fire ? 0x3Fu : 0u) | friendGates);
		jf.tick(q, static_cast<float>(d * (xOn ? xRateMul : 1.0)), gates, 0x3F, friendNeed);
		return play == 0 ? 2.f * jf.out[0] - 1.f : jf.out[0];
	}

	/// DEJAVU: a step of the loop at each division, its rhythm inside it.
	float dejaTick(const Settings& st, int s, const World& w, bool entered) {
		auto draw = [this] { return rand01(); };
		const int play = dejaPlayOf(st.at(s, K_AUX)), len = kDejaLen[play % kDejaLens], div = kDivTicks[divOf(st.at(s, K_RATE))];
		const bool start = entered || syncAsked || (w.running && !wasRunning);
		if (entered)
			curveFire = false;
		if (!deja.loop.primed || curveFire) {
			deja.drawAll(draw);
			deja.gave = -1;
		}
		curveFire = false;
		lastTick = -1;
		double whole = 0.0;
		const double now = curveTicks(w, whole) / div;
		const int64_t cell = static_cast<int64_t>(std::floor(now));
		if (start) {  // Play, SYNC: where the clock is in the loop
			deja.pos = static_cast<int>(cell % len);
			deja.gave = -1;
		}
		else if (cell != dejaCell)
			deja.step(st.at(s, K_SHAPE), len, draw);
		dejaCell = cell;
		if (deja.pos >= len)  // LENGTH turned down
			deja.pos %= len;
		phase = static_cast<double>(deja.pos) / len;
		return deja.at(static_cast<float>(now - std::floor(now)), st.at(s, K_PHASE), len, play / kDejaLens);
	}

	/// MUSE: its state is that of the pulse the clock is at.
	float museTick(const Settings& st, int s, const World& w) {
		double whole = 0.0;
		const double pos = curveTicks(w, whole) / kDivTicks[divOf(st.at(s, K_RATE))], fl = std::floor(pos);
		const int n = static_cast<int>(static_cast<int64_t>(fl) % kMuseLoopOf[museLoopOf(st.at(s, K_PHASE))]);
		uint8_t taps[muse::kSliders];
		st.museTaps(s, taps);
		if (n != museAt) {
			mus.half = true;
			if (museAt < 0 || n != museAt + 1)
				mus.start();
			while (mus.pulse < static_cast<uint32_t>(n))
				mus.step(taps);
			museAt = n;
		}
		mus.half = pos - fl < 0.5;
		const int note = mus.note(taps);
		seqPos = static_cast<float>(note);
		switch (museOutOf(st.at(s, K_AUX))) {
			case MO_TUNE: return static_cast<float>(muse::Muse::semis(note)) * (1.f / 60.f);
			case MO_BIT: return mus.reg & 1u ? 1.f : -1.f;
			default: return static_cast<float>(note) * (2.f / 15.f) - 1.f;
		}
	}
	/// SLOPE.
	float slopeTick(const Settings& st, int s, const World& w, bool entered) {
		const float in = shiftIn, r = st.at(s, K_RATE), f = st.at(s, K_SHAPE);
		if (r != slopeR || f != slopeF) {
			slopeUp = slopeSec(r), slopeDown = slopeSec(f);
			slopeR = r, slopeF = f;
		}
		if (entered) {
			slope = in;
			slopeFor = 0.f;
			slopeOver = false;
		}
		const int mode = slopeOf(st.at(s, K_AUX));
		auto most = [&](float sec) { return sec <= 0.f ? 4.f : 2.f * static_cast<float>(w.dt) / sec; };
		if (mode == SL_PEAK) {
			if (in >= slope) {
				slope = in;
				slopeFor = 0.f;
			}
			else if (slopeFor < slopeUp)
				slopeFor += static_cast<float>(w.dt);
			else
				slope = std::max(in, slope - most(slopeDown));
			return slope;
		}
		const float d = in - slope;
		slope += d > 0.f ? std::min(d, most(slopeUp)) : std::max(d, -most(slopeDown));
		if (mode == SL_MOVE) {
			const float y = 2.f * (in - slope);
			return y < -1.f ? -1.f : (y > 1.f ? 1.f : y);
		}
		if (mode == SL_GATE) {
			slopeOver = in - slope > (slopeOver ? 0.01f : 0.04f);
			return slopeOver ? 1.f : 0.f;
		}
		return slope;
	}
	/// GRID.
	float gridTick(const Settings& st, int s, const World& w) {
		double whole = 0.0;
		const double ticks = curveTicks(w, whole);
		const int dx = kDivTicks[divOf(st.at(s, K_RATE))], dy = kDivTicks[divOf(st.at(s, K_SHAPE))], path = gridPathOf(st.at(s, K_AUX));
		const double px = ticks / dx, py = ticks / dy;
		const int64_t x = static_cast<int64_t>(px), y = static_cast<int64_t>(py);
		const int i = gridAt(path, x, y);
		seqPos = static_cast<float>(i);
		const float a = st.stepAt(s, i), g = st.at(s, K_PHASE);
		if (g <= 0.001f)
			return a;
		// the glide: the last part of the step, to where the next clock leads
		const double lx = (static_cast<double>(x + 1) - px) * dx, ly = (static_cast<double>(y + 1) - py) * dy, d = std::fabs(lx - ly) < 1e-6 ? 0.0 : lx - ly;
		const float b = st.stepAt(s, gridAt(path, x + (d <= 0.0 ? 1 : 0), y + (d >= 0.0 ? 1 : 0)));
		const double left = lx < ly ? lx : ly, span = g * (dx < dy ? dx : dy);
		const float t = static_cast<float>(1.0 - left / span);
		return t <= 0.f ? a : a + (b - a) * (t > 1.f ? 1.f : t);
	}
	/// One sample of source `s` with settings `st`; its output (-1..1).
	float tick(const Settings& st, int s, const World& w) {
		int type = st.type(s);
		bool entered = type != cType;
		float rate = st.at(s, K_RATE), shape = st.at(s, K_SHAPE), ph = st.at(s, K_PHASE);
		coef(type, rate, shape, st.at(s, K_SMOOTH), w.dt);
		float raw = 0.f;
		double ticks = 0.0;
		switch (type) {
			case T_LFO: {
				int div = kDivTicks[divOf(rate)];
				// (lot 0812D modfm) PACE: x2 / x4 read between the ticks (1/64 is
				// a tick and a half long); slower or as before: the ticks.
				// (corr flux F12, analyse finale G43) Every PACE between the ticks: a
				// LFO of 1 BAR was 96 stairs (58 a second at 145 BPM, steps of 0.065).
				const double pace = st.paceFactor(s);
				double whole = 0.0;
				ticks = curveTicks(w, whole);
				double pos = ticks * pace / div + ph;
				if (xOn) {  // (corr flux F19) its RATE moved: the phase by increments (no jump)
					const double d = ticks - xTicks;
					if (!xPrimed || d < 0.0 || d > 4.0 * core::kPPQN)
						xPos = ticks * pace / div;  // Play, a jump: where the clock is
					else
						xPos += d * pace / div * xRateMul;
					xPrimed = true;
					xTicks = ticks;
					pos = xPos + ph;
				}
				else
					xPrimed = false;
				uint32_t c = static_cast<uint32_t>(std::floor(pos));
				if (c != cycle) {
					cycle = c;
					stepsValue = rand01() * 2.f - 1.f;
				}
				phase = pos - std::floor(pos);
				raw = shapeAt(shapeOf(shape), phase, stepsValue);
				break;
			}
			case T_FREE: {
				phase += static_cast<double>(kHz) * w.dt * st.paceFactor(s) * (xOn ? xRateMul : 1.0);  // (lot 0812D modfm) x10; (corr flux F19)
				if (phase >= 1.0) {
					phase -= std::floor(phase);
					stepsValue = rand01() * 2.f - 1.f;
				}
				raw = shapeAt(shapeOf(shape), phase + ph, stepsValue);
				break;
			}
			case T_ENV: {
				int tr = trigOf(ph);
				bool crossing = false;
				if (kTrigTicks[tr] > 0) {
					ticks = clockTicks(w);
					crossing = crossedTrigAt(w, tr, ticks);
				}
				else
					lastTick = -1;
				if (trigFires(w, tr, crossing))
					trigger(1.f);
				// (lot2012 console2) NOTES: a note of that machine starts it too
				const int nm = envNoteMachine(st.at(s, K_AUX));
				if (nm < 0)
					noteAt = -1;
				else if (nm != noteAt) {
					noteAt = nm;
					noteSeen = w.notes[nm];
				}
				else if (w.notes[nm] != noteSeen) {
					noteSeen = w.notes[nm];
					trigger(1.f);
				}
				if (envStage == 1) {
					env += kAttack;
					if (env >= 1.f) {
						env = 1.f;
						envStage = 2;
					}
				}
				else if (envStage == 2) {
					env -= env * kDecay;
					if (env < 1e-4f) {
						env = 0.f;
						envStage = 0;
					}
				}
				raw = env * envAmp;
				break;
			}
			case T_RANDOM: {
				int div = kDivTicks[divOf(rate)];
				const double pace = st.paceFactor(s);
				bool hit = false;
				if (pace > 1.0) {  // (lot 0812D modfm) faster: the cells of div / pace, between the ticks
					double whole = 0.0;
					ticks = curveTicks(w, whole);
					const int64_t cell = static_cast<int64_t>(std::floor(ticks * pace / div));
					hit = paceCell != INT64_MIN && cell != paceCell;
					paceCell = cell;
					lastTick = -1;
				}
				else {
					paceCell = INT64_MIN;
					hit = crossed(w, pace < 1.0 ? static_cast<int>(div / pace + 0.5) : div, ticks);
				}
				if (hit) {
					float jump = 0.15f + 0.85f * shape;  // a walk ... anywhere
					float target = rnd + (rand01() * 2.f - 1.f) * 2.f * jump;
					if (target > 1.f)
						target = 2.f - target;
					if (target < -1.f)
						target = -2.f - target;
					rnd = target < -1.f ? -1.f : (target > 1.f ? 1.f : target);
				}
				raw = rnd;
				break;
			}
			case T_FOLLOW: {
				int f = followOf(st.at(s, K_AUX));
				float x = 0.f;
				if (f == 0)
					x = std::fabs(w.in) / 5.f;
				else if (f == 1)
					x = w.kick;
				else if (f >= kFollowLast)  // (corrmod)
					x = std::fabs(w.voice[core::kRackMachinesV6 + f - kFollowLast]) / 5.f;
				else if (f >= kFollowMachines)  // (corr flux F18) LUCIOLE, 0..1 as KICK
					x = w.luciole[f - kFollowMachines];
				else
					x = std::fabs(w.voice[f - 2]) / 5.f;
				x *= kGain;
				x = x > 1.5f ? 1.5f : x;
				float c = x > follow ? kAttC : kRelC;
				follow += c * (x - follow);
				raw = follow > 1.f ? 1.f : follow;
				break;
			}
			case T_SEQ: {
				int div = kDivTicks[divOf(rate)];
				int len = st.seqLen(s);
				const double pace = st.paceFactor(s);  // (lot 0812D modfm)
				double whole = 0.0;
				ticks = curveTicks(w, whole);  // (corr flux F12) between the ticks: the GLIDE without stairs
				double pos = pace != 1.0 ? ticks * pace / div : ticks / div;
				int i = 0;
				float frac = 0.f;
				if (!st.pulsed(s, len)) {  // as before, to the bit
					i = static_cast<int>(static_cast<int64_t>(std::floor(pos)) % len);
					frac = static_cast<float>(pos - std::floor(pos));
				}
				else {  // (lot 0812H, modules) PULSES: step i lasts pulses[i] divisions
					int total = 0;
					for (int k = 0; k < len; k++)
						total += st.pulsesAt(s, k);
					double fl = std::floor(pos);
					int64_t cell = static_cast<int64_t>(fl) % total;
					double in = static_cast<double>(cell) + (pos - fl);
					int at = 0;
					while (i < len - 1 && in >= at + st.pulsesAt(s, i)) {
						at += st.pulsesAt(s, i);
						i++;
					}
					frac = static_cast<float>((in - at) / st.pulsesAt(s, i));
					frac = frac < 0.f ? 0.f : (frac > 1.f ? 1.f : frac);
				}
				float a = st.stepAt(s, i < 0 ? 0 : i), b = st.stepAt(s, (i + 1) % len);
				float g = shape;  // glide: the last part of the step slides to the next
				float t = g <= 0.001f ? 0.f : (frac - (1.f - g)) / g;
				t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
				raw = a + (b - a) * t;
				seqPos = static_cast<float>(i);
				break;
			}
			case T_CURVE:
				raw = curveTick(st.curve[s], rate, w, entered);
				break;
			case T_TURING: {  // (lot 0812H, modules)
				int div = kDivTicks[divOf(rate)];
				if (entered && !turPrimed)
					turingDraw();
				if (crossed(w, div, ticks))
					turingStep(turingLenOf(ph), turingFlipOf(shape));
				raw = turingValue(turReg, turingLevelsOf(st.at(s, K_AUX)));
				seqPos = static_cast<float>(turReg & 0xFFu);
				break;
			}
			case T_COMBO: {  // (app_seve)
				const float a = comboA, b = comboB;
				if (entered)
					comboHeld = a;
				const bool high = b > (comboHigh ? 0.05f : 0.1f);  // a rise of B, an ENV's too
				if (high && !comboHigh)
					comboHeld = a;
				comboHigh = high;
				switch (comboOf(shape)) {
					case CB_SUM: raw = a + b; break;
					case CB_MAX: raw = a > b ? a : b; break;
					case CB_HOLD: raw = comboHeld; break;
					default: raw = a * b; break;
				}
				raw = raw < -1.f ? -1.f : (raw > 1.f ? 1.f : raw);
				break;
			}
			case T_WOGGLE: raw = woggleTick(st, s, w, entered); break;
			case T_DEJAVU: raw = dejaTick(st, s, w, entered); break;
			case T_MUSE:
				if (entered)
					museAt = -1;
				raw = museTick(st, s, w);
				break;
			case T_SHIFT:
				if (entered)
					for (float& x : line)
						x = shiftIn;
				if (crossed(w, kDivTicks[divOf(rate)], ticks)) {
					lineAt = (lineAt + 1) % kStages;
					line[lineAt] = shiftIn;
				}
				raw = line[(lineAt + kStages + 1 - stageOf(shape)) % kStages];
				seqPos = static_cast<float>(stageOf(shape) - 1);
				break;
			case T_GRID: raw = gridTick(st, s, w); break;
			case T_SLOPE: raw = slopeTick(st, s, w, entered); break;
			case T_FRIENDS:
				if (entered)
					curveFire = friendLed = false;
				if (friendFirst)
					raw = friendTick(st, s, w);
				else {
					friendLed = false;
					raw = friendIn;
				}
				break;
		}
		if (!std::isfinite(raw))
			raw = 0.f;
		lfoShown = raw;
		float depth = st.at(s, K_DEPTH), off = st.at(s, K_OFFSET);
		if (xOn) {  // (corr flux F19) DEPTH moved by another source
			depth += xDepthAdd;
			depth = depth < 0.f ? 0.f : (depth > 1.f ? 1.f : depth);
		}
		float y = raw * depth + off;
		y = y < -1.f ? -1.f : (y > 1.f ? 1.f : y);
		if (!smoothPrimed || !kSmooth || type == T_FRIENDS)  // (FRIENDS: SMOOTH is its RAMP)
			out = y;
		else
			out += kSmoothC * (y - out);
		smoothPrimed = true;
		return out;
	}
};

/// The sources, FREEZE (all hold their output).
struct Engine {
	Source src[kSources];
	bool frozen = false;
	float shown[kSources] = {};
	float was[kSources] = {};  // (lot 0812D modfm) the block before, for outAt()
	// (lot 29) What GEN may listen to: the peak each FOLLOW (IN, KICK, the machines) gave lately
	// (it falls by half in 5 s), and for how long the rack ran.
	static constexpr int kEars = 2 + core::kRackMachinesV6;
	float ears[kEars] = {};
	float ranFor = 0.f;
	uint32_t here = 0xFFFFFFFFu;
	void listen(const World& w) {
		here = w.here;
		const float keep = 1.f - w.dt * 0.139f;
		for (int f = 0; f < kEars; f++) {
			const float x = f == 0 ? std::fabs(w.in) / 5.f : f == 1 ? w.kick : std::fabs(w.voice[f - 2]) / 5.f;
			ears[f] = x > ears[f] ? x : ears[f] * keep;
		}
		ranFor = w.running ? (ranFor < 60.f ? ranFor + w.dt : ranFor) : ranFor;
	}
	bool hears(int f) const { return f >= 0 && f < kEars && ears[f] > 0.03f; }
	/// Will FOLLOW `f` move? What it heard once the rack ran; before that, the machine is there (the
	/// kick: FORET is).
	bool willHear(int f) const {
		if (f < 1 || ranFor > 2.f)
			return hears(f);
		return ((here >> (f == 1 ? 0 : f - 2)) & 1u) != 0;
	}
	Engine() {
		for (int s = 0; s < kSources; s++)  // (v6, V7) a seed each: two RANDOM set alike no longer give the same run
			src[s].seed = 0x2545F491u ^ (0x9E3779B9u * static_cast<uint32_t>(s + 1));
	}
	void process(const Settings& st, const World& w) {
		listen(w);
		if (frozen)
			return;
		for (int s = 0; s < kSources; s++) {
			// (corr flux F19) SEVE > SEVE: the other's output of the block before
			// (whatever their order).
			const int f = st.crossOf(s);
			Source& o = src[s];
			o.xOn = f >= 0;
			if (o.xOn) {
				const float m = f < s ? was[f] : shown[f];
				o.xRateMul = st.xRate[s] != 0.f ? std::exp2(2.0 * st.xRate[s] * m) : 1.0;
				o.xDepthAdd = st.xDepth[s] * m;
				o.xWith = m;
				o.xAmount = st.xRate[s];
			}
			if (st.type(s) == T_FRIENDS)
				friends(st, s);
			if (st.type(s) == T_COMBO) {  // (app_seve) itself: 0
				const int a = comboSourceOf(st.at(s, K_RATE)), b = comboSourceOf(st.at(s, K_PHASE));
				o.comboA = a == s ? 0.f : (a < s ? was[a] : shown[a]);
				o.comboB = b == s ? 0.f : (b < s ? was[b] : shown[b]);
			}
			if (st.type(s) == T_SHIFT || st.type(s) == T_SLOPE) {
				const int a = comboSourceOf(st.at(s, K_PHASE));
				o.shiftIn = a == s ? 0.f : (a < s ? was[a] : shown[a]);
			}
			was[s] = shown[s];
			shown[s] = o.tick(st, s, w);
		}
	}
	/// FRIENDS: the first of a run is told which slopes are read and which pads
	/// fired (a pad on the n-th starts it and those before it); the others take
	/// theirs, worked out just before them.
	void friends(const Settings& st, int s) {
		Source& o = src[s];
		const int lead = st.friendLead(s);
		o.friendFirst = lead == s;
		if (o.friendFirst) {
			o.friendNeed = 1;
			o.friendGates = 0;
			for (int r = st.friendRun(s) - 1; r > 0; r--) {
				Source& f = src[s + r];
				o.friendNeed |= static_cast<uint8_t>(1u << r);
				if (f.cType == T_FRIENDS && f.curveFire)
					o.friendGates |= static_cast<uint8_t>((2u << r) - 1u);
				f.curveFire = false;
			}
			return;
		}
		const float x = src[lead].jf.out[s - lead];
		o.friendIn = friendPlayOf(st.at(lead, K_AUX)) == 0 ? 2.f * x - 1.f : x;
	}
	/// (lot 0812D modfm) The output of source `s` at sample `k` (1..`block`)
	/// after the block: a source faster than its tempo or FREE x10 drawn
	/// between the two (no 12 kHz stairs folding over a fast LFO), the others
	/// as they were (held, to the bit).
	float outAt(const Settings& st, int s, int k, int block) const {
		if (frozen || !st.paceFast(s) || block <= 1)
			return shown[s];
		return was[s] + (shown[s] - was[s]) * static_cast<float>(k) / static_cast<float>(block);
	}
	void syncAll() {
		for (Source& s : src)
			s.restart();
	}
};

// --- a target of SEVE's own (a Rack param, ParamHandle) ----------------------------------------
/// The value follows the hand: when the param moved away from what SEVE wrote
/// (the hand, a scene, a preset), its new base is taken; the output is the
/// base plus depth x the source. Removed: the base is written back.
struct TargetTrack {
	int source = -1;   // -1 = free
	float depth = 0.f; // -1..1 of the param's travel
	float base = 0.f;
	float wrote = -1.f;
	bool primed = false;
	bool restored = false;  // (v6, V2) the base read from the patch: kept at the first apply

	bool used() const { return source >= 0; }
	/// The param now at `now` (0..1), the source at `x`: what to write (0..1).
	/// (v6, V1 / V2) A value put there by the hand, a scene or a preset is what
	/// is heard now: the base is that minus the modulation of now (it took the
	/// value itself before: a value a machine's AUTO STORE kept with the
	/// modulation in it moved the centre at each scene, to a bound). A base
	/// read from the patch is kept (the param holds the value modulated).
	float apply(float now, float x) {
		if (restored) {
			restored = false;
			primed = true;
		}
		else if (!primed) {
			base = now;
			primed = true;
		}
		else if (std::fabs(now - wrote) > 1e-4f) {
			base = now - depth * x;
			base = base < 0.f ? 0.f : (base > 1.f ? 1.f : base);
		}
		float v = base + depth * x;
		v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		wrote = v;
		return v;
	}
	/// What the param really took (a stepped one rounds): not a move of the hand.
	void settle(float actual) { wrote = actual; }
	/// Taken off: the value to write back (its base), the track freed.
	float release() {
		float b = base < 0.f ? 0.f : (base > 1.f ? 1.f : base);
		*this = TargetTrack();
		return b;
	}
};

}  // namespace seve
