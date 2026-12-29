#pragma once
// (v3 SEVE) The global modulation at the Push: pads, encoders, buttons,
// display, scenes, GEN / MUTATE. Rack-free (tests/test_seve.cpp):
// instruments/Seve.cpp carries the module around it (params, jacks, the
// ParamHandles of its own targets, the patch, the panel).
//
// PADS        a column a source. The top row chooses it (held + Device = its
//             LEARN); the seven pads under it show what it gives now (a bar
//             from the middle); on an ENV source they start it (velocity =
//             its height). SEQ page: the eight steps of the source chosen
//             (a column a step, a row a value); of a CURVE source, its curve
//             (below); a CURVE played ONCE starts as an ENV does.
// CURVE       (02/12) SEQ (or Device > SEQ/GEN 1/2) on a CURVE source: the pads
//             draw it, START at the left, time to the right, a row a value.
//             A pad = the point of its column (an eighth of the curve) goes
//             there, a new one if it has none; a pad already on a point only
//             chooses it. Shift + a pad = the value of END. Delete + a pad =
//             its point off. Left / Right = the whole, the first half, the
//             second half. The encoders (a pad held or not): POINT POS VALUE
//             SHAPE of the point chosen, GRID RATE PLAY TRIG. New held: row 2 =
//             PLUCK BOUNCE SWELL STAIRS GATE WOBBLE, RANDOM, VARY (a variation,
//             as far as GEN's MUTATE), row 3 pad 1 = LINE: this source only,
//             one Undo each. DICE on a CURVE source = RANDOM.
// TURING      (lot 0812H, modules) a source of type TURING (TYPE: ... SEQ
//             TURING CURVE): RATE, CHANCE (0 = LOCK), LENGTH 2-16, STEPS (free
//             or 2-15 levels). SEQ on it = its loop: rows 8-7 the 16 bits (a
//             tap flips one, the LENGTH first bright), row 1 the value out;
//             the encoders stay those of SOURCE. DICE = a new loop.
// PULSES      (lot 0812H, modules) SEQ page of a SEQ: Shift + a pad = that
//             step lasts as many divisions as the row (row 1 = 1 ... row 8 =
//             8), the Metropolis' stages; "x3" under the step's encoder.
// 9-16        (app_seve) sixteen sources, eight columns: In / Out go past the
//             eighth, Shift + In / Out = the eight before / after.
// 64 STEPS    (app_seve) LENGTH turned past 8; on the SEQ page Left / Right =
//             the eight steps before / after (PULSES: the first eight only).
// COMBO       (app_seve) a source made of two others: A (RATE), HOW (SHAPE:
//             A x B, A + B, MAX, HOLD = A held at each rise of B), B (PHASE).
// WOGGLE      a source of random voltages that chase each other: RATE, CHAOS
//             (SHAPE), EGO (PHASE), OUT (AUX). A pad, TRIG = a new value now.
// FRIENDS     FRIENDS sources side by side are one machine of six slopes: the
//             first at RATE, the next 2, 3 ... 6 times as fast (INTONE, PHASE);
//             CURVE (SHAPE), RAMP (SMOOTH), PLAY (AUX), the same from any of them.
//             Set the TYPE of the next source to FRIENDS = one more slope.
// DEJAVU      chance that remembers: RATE, DEJAVU (SHAPE: all new, 50 % = a
//             loop, 100 % = the loop out of order), EDGE (PHASE), LOOP (AUX: its
//             length, its rhythm). A pad, TRIG, DICE = another loop.
// TYPE        turned: the twelve types, neighbours alike; Shift + TYPE = by family.
// ENCODERS    (SOURCE) TYPE RATE SHAPE DEPTH OFFSET SMOOTH PHASE/TRIG/LEN AUX;
//             (SEQ) the eight steps; (GEN) STYLE, MUTATE amount, WHICH;
//             (TARGETS) the depth of the source's own targets.
// SCENE BTNS  SEVE's 32 scenes, the eight of the rack's page shown (tap = on
//             the next bar, Shift = now, held = stored in an empty scene or
//             the one that plays, never over another filled one:
//             core/SceneHold.hpp, Delete = cleared; no Duplicate, no chain);
//             AUTO STORE as on the other machines.
// LOWER ROW   LEARN TARGETS SEQ HOLD SYNC DICE TRIG AUTOST  (lot 0812I: HOLD, FREEZE before)
// NEW         MUTATE; Shift + New = GEN in the style; Delete + New = the anchor.
//             (v4 balayage) New held + a pad of row 1 = GEN in that style of
//             the page; New held + Left / Right = the page (1: PSY ROLL ...
//             BREATH, 2: HI-TECH GOA FOREST DARK TRIBE HARDTEK HRDTECHN
//             DOWNTMPO); MUTATE / GEN act when New is let go.
// LEARN       the source's LEARN (LEARN, or its top pad held + Device): go to
//             any machine and turn its controls: each becomes a route of that
//             source (the machines with routes: core/ModIn.hpp), or a target of
//             SEVE's own (a replica's Device page; the mouse on the panel).
#include "../../core/Words.hpp"  // (corr surface) the words of the display
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "../../core/GenBar.hpp"  // (lot 0812C, gestes) GEN / MUTATE on the bar
#include "../../core/RackXfade.hpp"  // (lot1512 surface) the rack crossfader
#include "../../core/GenFresh.hpp"  // (lot 29) mix(): what the last GEN were
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/RackMod.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"
#include "../../core/Shared.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/StylePages.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../push/Push1.hpp"
#include "Sources.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

namespace pushseve {

using push::Button;
using push::ButtonColor;
using push::Led;
using push::PadAnim;
using push::PushColor;
using push::PushEvent;
using namespace seve;

constexpr int kScenes = 32;
constexpr int kTargets = 64;          // SEVE's own targets (ParamHandles), 8 a source
constexpr int kTargetsPerSource = 8;

constexpr float kDivTurn16 = static_cast<float>(kDivs - 1);  // 1/16, the last of the knob
constexpr const char* kTabNames[core::TAB_COUNT] = {"SOURCE", "", "", "", "", "SEQ/GEN", "TARGETS", ""};
// (corr flux F19) TARGETS 2/2: SEVE > SEVE (FROM, RATE, DEPTH of the source chosen).
constexpr core::TabSet kTabs = {{1, 0, 0, 0, 0, 2, 2, 0}, "", kTabNames};
constexpr int kPageSource = 1, kPageSeq = 2, kPageGen = 3, kPageTargets = 4, kPageCross = 5, kDevPages = 5;

enum Lower : uint8_t { L_LEARN, L_TARGETS, L_SEQ, L_FREEZE, L_SYNC, L_DICE, L_TRIG, L_AUTOST, kLowers };
constexpr const char* kLowerNames[kLowers] = {"LEARN", "TARGETS", "SEQ", "HOLD", "SYNC", "DICE", "TRIG", "AUTOST"};

/// The colour of a type on the pads.
inline PushColor typeHue(int t) {
	switch (t) {
		case T_LFO: return PushColor::Spring;
		case T_FREE: return PushColor::Turquoise;
		case T_ENV: return PushColor::Amber;
		case T_RANDOM: return PushColor::Magenta;
		case T_FOLLOW: return PushColor::Red;
		case T_CURVE: return PushColor::Sky;
		case T_TURING: return PushColor::Orchid;  // (lot 0812H, modules)
		case T_COMBO: return PushColor::Pink;  // (app_seve)
		case T_WOGGLE: return PushColor::Blue;
		case T_FRIENDS: return PushColor::Lime;
		case T_DEJAVU: return PushColor::Cyan;
		case T_MUSE: return PushColor::Ocean;
		case T_SHIFT: return PushColor::Pink;  // reads another, as COMBO
		case T_SLOPE: return PushColor::Pink;
		case T_GRID: return PushColor::Green;
		default: return PushColor::Yellow;  // SEQ
	}
}

// (v4 balayage) A second page of eight characters after the eight of before
// (New held + Right): no number moves, an old patch's STYLE is the same.
enum Style : uint8_t {
	GS_PSYROLL, GS_PUMP, GS_WOBBLE, GS_DRIFT, GS_TIDE, GS_STROBE, GS_GLITCH, GS_BREATH,
	GS_HITECH, GS_GOA, GS_FOREST, GS_DARK, GS_TRIBE, GS_HARDTEK, GS_HRDTECHN, GS_DOWNTMPO,
	GS_PSYCHILL,  // (v10 console) the house's thirteen genres: PSYCHILL was missing
	GS_MENTAL, GS_ACIDCORE,  // (lot 0812F gensons) the rack's acid of the free party, at the end
	GS_FREE,  // (lot 1212 styles) no frame: each source drawn (its type among five, its knobs), LIBERTE 50 % at least
	GS_SWING,  // (lot2012 schant) the electro swing's pump, on the triplets
	GS_HOUSE, GS_CLASSIC,  // (lot2012 console2) the soft quarter pump; the slow crescendo (four frames each, by the seed)
	kStyles
};
constexpr int kStylesOld = 8;  // the first page, the eight of before v4
// (v10 console) eight characters each (TEKNO PUMP, DUB DRIFT, HC STROBE were cut on the display)
constexpr const char* kStyleNames[kStyles] = {"PSY ROLL", "TEK PUMP", "ACID WOB", "DUBDRIFT", "AMB TIDE", "HCSTROBE", "GLITCH",   "BREATH",
                                              "HI-TECH",  "GOA",      "FOREST",   "DARK",     "TRIBE",    "HARDTEK",  "HRDTECHN", "DOWNTMPO",
                                              "PSYCHILL", "MENTAL",   "ACIDCORE", "FREE",
                                              "SWING",  // (lot2012 schant)
                                              "HOUSE",    "CLASSIC"};  // (lot2012 console2)
/// A source of a style: type, rate (0..1 of the knob), shape, depth, smooth, phase / trig / length, aux.
struct GenSource {
	uint8_t type;
	float rate, shape, depth, smooth, phase, aux;
};
constexpr float kDv = 1.f / (kDivs - 1);    // a step of the division knob
constexpr float kSh = 1.f / (kShapes - 1);  // a step of the shape knob
constexpr float kTr = 1.f / (kTrigs - 1);
// (lot2012 console2) HOUSE and CLASSIC: four frames each, one drawn by the GEN's seed
// (never one grid a style); kGen's row is the first.
constexpr int kGenFrames = 4;
constexpr GenSource kGenHouse[kGenFrames][kColumns] = {
    // the kick's pump: the kick's envelope, a saw up on the quarter (soft), the off-beat eighth, the bar
    {{T_ENV, 0.45f, 0.15f, 1.f, 0.f, 8 * kTr, 0.f}, {T_LFO, 6 * kDv, 2 * kSh, 0.8f, 0.12f, 0.f, 0.f}, {T_LFO, 9 * kDv, 0.f, 0.7f, 0.f, 0.5f, 0.f},
     {T_LFO, 2 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 3 * kDv, 0.3f, 0.6f, 0.5f, 0.f, 0.f}, {T_FOLLOW, 0.35f, 0.5f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_FREE, 0.25f, 0.f, 0.6f, 0.1f, 0.f, 0.f}},
    // the quarter saw: the pump drawn by an LFO, the quarter's envelope, an eight-step sequence of eighths
    {{T_LFO, 6 * kDv, 2 * kSh, 1.f, 0.2f, 0.f, 0.f}, {T_ENV, 0.4f, 0.1f, 0.8f, 0.f, 1 * kTr, 0.f}, {T_SEQ, 9 * kDv, 0.3f, 0.8f, 0.f, 1.f, 0.f},
     {T_LFO, 3 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.3f, 0.6f, 1.f, 0.f, 0.f, kFollowStep}, {T_RANDOM, 2 * kDv, 0.4f, 0.5f, 0.6f, 0.f, 0.f},
     {T_LFO, 1 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 9 * kDv, 0.f, 0.5f, 0.f, 0.5f, 0.f}},
    // the disco filter: a triangle of a half bar, two bars of sine, the kick, sixteenths in four steps
    {{T_LFO, 3 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.5f, 0.2f, 1.f, 0.f, 8 * kTr, 0.f}, {T_LFO, 1 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f},
     {T_SEQ, 11 * kDv, 0.5f, 0.7f, 0.f, 0.43f, 0.f}, {T_RANDOM, 6 * kDv, 0.3f, 0.5f, 0.4f, 0.f, 0.f}, {T_LFO, 6 * kDv, 3 * kSh, 0.7f, 0.15f, 0.f, 0.f},
     {T_FOLLOW, 0.4f, 0.5f, 1.f, 0.f, 0.f, kFollowStep}, {T_LFO, 0.f, 1 * kSh, 1.f, 0.f, 0.f, 0.f}},
    // the deep: the gentlest pump (a sine on the quarter, smoothed), the kick's long envelope, slow drifts
    {{T_LFO, 6 * kDv, 0.f, 0.6f, 0.3f, 0.25f, 0.f}, {T_ENV, 0.55f, 0.3f, 1.f, 0.f, 8 * kTr, 0.f}, {T_FREE, 0.15f, 0.f, 0.8f, 0.2f, 0.f, 0.f},
     {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 2 * kDv, 0.2f, 0.6f, 0.8f, 0.f, 0.f}, {T_FOLLOW, 0.45f, 0.4f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 2 * kDv, 1 * kSh, 0.8f, 0.f, 0.f, 0.f}, {T_LFO, 9 * kDv, 0.f, 0.4f, 0.1f, 0.5f, 0.f}}};
constexpr GenSource kGenClassic[kGenFrames][kColumns] = {
    // the crescendo: an envelope of eight bars (4 s up, 8 s down), a saw up over four bars, slow breaths
    {{T_ENV, 1.f, 1.f, 1.f, 0.f, 6 * kTr, 0.f}, {T_LFO, 0.f, 2 * kSh, 1.f, 0.3f, 0.f, 0.f}, {T_FREE, 0.15f, 0.f, 0.8f, 0.2f, 0.f, 0.f},
     {T_RANDOM, 0.f, 0.2f, 0.6f, 0.9f, 0.f, 0.f}, {T_FOLLOW, 0.8f, 0.5f, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 1 * kDv, 1 * kSh, 0.6f, 0.f, 0.f, 0.f},
     {T_ENV, 0.9f, 0.9f, 1.f, 0.f, 7 * kTr, 0.f}, {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f}},
    // the breath: a free sine of 20 s, four bars of triangle, an envelope of four bars
    {{T_FREE, 0.1f, 0.f, 1.f, 0.2f, 0.f, 0.f}, {T_LFO, 0.f, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.85f, 0.85f, 1.f, 0.f, 5 * kTr, 0.f},
     {T_RANDOM, 1 * kDv, 0.15f, 0.5f, 1.f, 0.f, 0.f}, {T_FOLLOW, 0.8f, 0.5f, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 2 * kDv, 0.f, 0.4f, 0.2f, 0.f, 0.f},
     {T_SEQ, 2 * kDv, 0.8f, 0.7f, 0.f, 0.43f, 0.f}, {T_LFO, 0.f, 2 * kSh, 1.f, 0.3f, 0.f, 0.f}},
    // the rubato: a bar's value drawn and glided, the eight bars' envelope, a free triangle
    {{T_RANDOM, 2 * kDv, 0.25f, 0.7f, 0.8f, 0.f, 0.f}, {T_ENV, 0.95f, 1.f, 1.f, 0.f, 6 * kTr, 0.f}, {T_LFO, 0.f, 2 * kSh, 1.f, 0.2f, 0.f, 0.f},
     {T_FREE, 0.2f, 1 * kSh, 0.7f, 0.1f, 0.f, 0.f}, {T_FOLLOW, 0.9f, 0.6f, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 1 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f},
     {T_RANDOM, 0.f, 0.1f, 0.5f, 1.f, 0.f, 0.f}, {T_ENV, 0.9f, 0.8f, 1.f, 0.f, 7 * kTr, 0.f}},
    // the swell: two saws up (four bars, two bars, smoothed), the scene's envelope, a free sine of a minute
    {{T_LFO, 0.f, 2 * kSh, 1.f, 0.5f, 0.f, 0.f}, {T_LFO, 1 * kDv, 2 * kSh, 0.7f, 0.4f, 0.f, 0.f}, {T_ENV, 0.9f, 0.95f, 1.f, 0.f, 7 * kTr, 0.f},
     {T_FREE, 0.05f, 0.f, 1.f, 0.3f, 0.f, 0.f}, {T_RANDOM, 0.f, 0.2f, 0.5f, 0.9f, 0.f, 0.f}, {T_FOLLOW, 0.8f, 0.5f, 1.f, 0.f, 0.f, 0.f},
     {T_LFO, 2 * kDv, 1 * kSh, 0.5f, 0.f, 0.f, 0.f}, {T_ENV, 1.f, 1.f, 1.f, 0.f, 6 * kTr, 0.f}}};
constexpr GenSource kGen[kStyles][kColumns] = {
    // PSY ROLL: sixteenths that roll, a slow sweep, the kick followed
    {{T_LFO, 11 * kDv, 2 * kSh, 1.f, 0.05f, 0.f, 0.f}, {T_LFO, 2 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.25f, 0.f, 1.f, 0.f, 1 * kTr, 0.f},
     {T_RANDOM, 11 * kDv, 0.4f, 0.8f, 0.2f, 0.f, 0.f}, {T_FOLLOW, 0.3f, 0.5f, 1.f, 0.f, 0.f, kFollowStep},
     {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 1.f, 0.f}, {T_LFO, 0.f, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FREE, 0.55f, 0.f, 0.6f, 0.f, 0.f, 0.f}},
    // TEKNO PUMP: the quarter pumps, saw downs, the bar
    {{T_ENV, 0.2f, 0.f, 1.f, 0.f, 1 * kTr, 0.f}, {T_LFO, 6 * kDv, 3 * kSh, 1.f, 0.02f, 0.f, 0.f}, {T_LFO, 2 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_FOLLOW, 0.25f, 0.6f, 1.f, 0.f, 0.f, kFollowStep}, {T_RANDOM, 2 * kDv, 0.6f, 0.7f, 0.5f, 0.f, 0.f},
     {T_SEQ, 9 * kDv, 0.1f, 1.f, 0.f, 1.f, 0.f}, {T_LFO, 0.f, 2 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.6f, 0.3f, 1.f, 0.f, 4 * kTr, 0.f}},
    // ACID WOBBLE: eighths, triangles, random sixteenths that slide
    {{T_LFO, 9 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 11 * kDv, 0.7f, 1.f, 0.35f, 0.f, 0.f}, {T_LFO, 5 * kDv, 0.f, 1.f, 0.f, 0.25f, 0.f},
     {T_SEQ, 11 * kDv, 0.5f, 1.f, 0.f, 1.f, 0.f}, {T_ENV, 0.3f, 0.1f, 1.f, 0.f, 1 * kTr, 0.f}, {T_LFO, 3 * kDv, 4 * kSh, 0.6f, 0.1f, 0.f, 0.f},
     {T_FREE, 0.6f, 1 * kSh, 0.5f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.4f, 0.4f, 1.f, 0.f, 0.f, kFollowStep}},
    // DUB DRIFT: slow, free, smoothed
    {{T_FREE, 0.15f, 0.f, 1.f, 0.2f, 0.f, 0.f}, {T_FREE, 0.22f, 1 * kSh, 0.8f, 0.3f, 0.3f, 0.f}, {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f},
     {T_RANDOM, 2 * kDv, 0.3f, 0.7f, 0.8f, 0.f, 0.f}, {T_ENV, 0.8f, 0.5f, 1.f, 0.f, 4 * kTr, 0.f}, {T_LFO, 1 * kDv, 1 * kSh, 1.f, 0.f, 0.5f, 0.f},
     {T_FOLLOW, 0.7f, 0.4f, 1.f, 0.2f, 0.f, kFollowStep}, {T_SEQ, 2 * kDv, 0.8f, 0.6f, 0.f, 0.43f, 0.f}},
    // AMBIENT TIDE: very slow tides
    {{T_FREE, 0.02f, 0.f, 1.f, 0.4f, 0.f, 0.f}, {T_FREE, 0.05f, 1 * kSh, 1.f, 0.4f, 0.25f, 0.f}, {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.5f, 0.f},
     {T_RANDOM, 0.f, 0.2f, 0.8f, 0.9f, 0.f, 0.f}, {T_ENV, 1.f, 1.f, 1.f, 0.f, 6 * kTr, 0.f}, {T_FREE, 0.1f, 0.f, 0.7f, 0.5f, 0.6f, 0.f},
     {T_FOLLOW, 0.9f, 0.3f, 1.f, 0.6f, 0.f, 0.f}, {T_LFO, 1 * kDv, 1 * kSh, 0.8f, 0.f, 0.f, 0.f}},
    // HARDCORE STROBE: squares and sequences in sixteenths
    {{T_LFO, 11 * kDv, 4 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 1.f, 0.f}, {T_ENV, 0.12f, 0.f, 1.f, 0.f, 1 * kTr, 0.f},
     {T_RANDOM, 11 * kDv, 1.f, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 6 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.15f, 0.7f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 2 * kDv, 2 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_SEQ, 9 * kDv, 0.f, 1.f, 0.f, 0.43f, 0.f}},
    // GLITCH: steps, random, no smoothing
    {{T_LFO, 8 * kDv, 5 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 11 * kDv, 1.f, 1.f, 0.f, 0.f, 0.f}, {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 0.71f, 0.f},
     {T_RANDOM, 7 * kDv, 1.f, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.1f, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_FREE, 0.8f, 5 * kSh, 0.8f, 0.f, 0.f, 0.f},
     {T_LFO, 10 * kDv, 4 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.1f, 0.8f, 1.f, 0.f, 0.f, kFollowStep}},
    // BREATH: slow sines, an envelope every two bars
    {{T_FREE, 0.3f, 0.f, 1.f, 0.1f, 0.f, 0.f}, {T_ENV, 0.75f, 0.7f, 1.f, 0.f, 4 * kTr, 0.f}, {T_LFO, 1 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f},
     {T_RANDOM, 2 * kDv, 0.25f, 0.6f, 0.7f, 0.f, 0.f}, {T_LFO, 0.f, 1 * kSh, 1.f, 0.f, 0.25f, 0.f}, {T_FREE, 0.2f, 0.f, 0.8f, 0.2f, 0.5f, 0.f},
     {T_FOLLOW, 0.6f, 0.5f, 1.f, 0.1f, 0.f, kFollowStep}, {T_SEQ, 2 * kDv, 1.f, 0.7f, 0.f, 0.43f, 0.f}},
    // (v4 balayage) the second page
    // HI-TECH: sixteenths and triplets that zap, steps, nothing smoothed
    {{T_LFO, 11 * kDv, 2 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 10 * kDv, 1.f, 1.f, 0.f, 0.f, 0.f}, {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 1.f, 0.f},
     {T_LFO, 10 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.08f, 0.f, 1.f, 0.f, 1 * kTr, 0.f}, {T_FREE, 0.9f, 5 * kSh, 0.7f, 0.f, 0.f, 0.f},
     {T_RANDOM, 11 * kDv, 0.9f, 1.f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.1f, 0.8f, 1.f, 0.f, 0.f, kFollowStep}},
    // GOA: a bar that swirls, eighths that sing, a sequence that turns
    {{T_LFO, 2 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 9 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_SEQ, 11 * kDv, 0.3f, 1.f, 0.1f, 1.f, 0.f},
     {T_FREE, 0.35f, 0.f, 0.7f, 0.1f, 0.f, 0.f}, {T_ENV, 0.5f, 0.3f, 1.f, 0.f, 4 * kTr, 0.f}, {T_LFO, 1 * kDv, 2 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_RANDOM, 9 * kDv, 0.5f, 0.7f, 0.3f, 0.f, 0.f}, {T_FOLLOW, 0.3f, 0.5f, 1.f, 0.f, 0.f, kFollowStep}},
    // FOREST: organic, creaking: free drifts, dotted randoms, an odd sequence
    {{T_FREE, 0.25f, 0.f, 0.8f, 0.3f, 0.2f, 0.f}, {T_RANDOM, 7 * kDv, 0.4f, 0.8f, 0.6f, 0.f, 0.f}, {T_LFO, 5 * kDv, 1 * kSh, 0.7f, 0.f, 0.f, 0.f},
     {T_SEQ, 7 * kDv, 0.4f, 0.8f, 0.f, 0.71f, 0.f}, {T_ENV, 0.45f, 0.4f, 1.f, 0.f, 3 * kTr, 0.f}, {T_FREE, 0.6f, 5 * kSh, 0.5f, 0.4f, 0.f, 0.f},
     {T_FOLLOW, 0.5f, 0.5f, 1.f, 0.2f, 0.f, kFollowStep}, {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f}},
    // DARK: saws that grind down, a hard random, the kick followed
    {{T_LFO, 11 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 11 * kDv, 0.8f, 1.f, 0.1f, 0.f, 0.f}, {T_ENV, 0.15f, 0.f, 1.f, 0.f, 1 * kTr, 0.f},
     {T_LFO, 1 * kDv, 2 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 0.71f, 0.f}, {T_FOLLOW, 0.2f, 0.6f, 1.f, 0.f, 0.f, kFollowStep},
     {T_FREE, 0.45f, 1 * kSh, 0.8f, 0.f, 0.f, 0.f}, {T_LFO, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f}},
    // TRIBE: the kick pumps, squares on the eighths, the quarter saws down
    {{T_ENV, 0.15f, 0.f, 1.f, 0.f, 8 * kTr, 0.f}, {T_LFO, 9 * kDv, 4 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 6 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_SEQ, 9 * kDv, 0.f, 1.f, 0.f, 1.f, 0.f}, {T_RANDOM, 6 * kDv, 0.6f, 0.7f, 0.3f, 0.f, 0.f}, {T_FOLLOW, 0.2f, 0.6f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 2 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.6f, 0.3f, 1.f, 0.f, 4 * kTr, 0.f}},
    // HARDTEK: the quarter envelope, sixteenth saws, a four-step sequence
    {{T_ENV, 0.18f, 0.f, 1.f, 0.f, 1 * kTr, 0.f}, {T_LFO, 11 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 9 * kDv, 4 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 0.43f, 0.f}, {T_RANDOM, 11 * kDv, 0.9f, 1.f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.2f, 0.6f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 1 * kDv, 2 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.5f, 0.2f, 1.f, 0.f, 3 * kTr, 0.f}},
    // HRDTECHN: the kick envelope, a rolling saw, the slow rise of four bars
    {{T_ENV, 0.25f, 0.1f, 1.f, 0.f, 8 * kTr, 0.f}, {T_LFO, 11 * kDv, 3 * kSh, 0.9f, 0.f, 0.f, 0.f}, {T_LFO, 3 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_RANDOM, 9 * kDv, 0.7f, 0.8f, 0.2f, 0.f, 0.f}, {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 1.f, 0.f}, {T_FOLLOW, 0.3f, 0.6f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 0.f, 2 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FREE, 0.4f, 4 * kSh, 0.5f, 0.f, 0.f, 0.f}},
    // DOWNTMPO: lazy halves and sines, a slow envelope, smoothed randoms
    {{T_LFO, 3 * kDv, 0.f, 1.f, 0.f, 0.f, 0.f}, {T_FREE, 0.2f, 1 * kSh, 0.8f, 0.3f, 0.f, 0.f}, {T_ENV, 0.7f, 0.5f, 1.f, 0.f, 3 * kTr, 0.f},
     {T_RANDOM, 4 * kDv, 0.3f, 0.6f, 0.7f, 0.f, 0.f}, {T_LFO, 1 * kDv, 0.f, 1.f, 0.f, 0.25f, 0.f}, {T_SEQ, 6 * kDv, 0.6f, 0.6f, 0.f, 0.43f, 0.f},
     {T_FOLLOW, 0.6f, 0.4f, 1.f, 0.2f, 0.f, kFollowStep}, {T_FREE, 0.1f, 0.f, 0.7f, 0.4f, 0.f, 0.f}},
    // (v10 console) PSYCHILL: psy at a walk: a slow roll of eighths, a bar that
    // breathes, two bars that rise, smoothed randoms, a gentle sequence
    {{T_LFO, 9 * kDv, 0.f, 0.7f, 0.15f, 0.f, 0.f}, {T_LFO, 2 * kDv, 1 * kSh, 1.f, 0.f, 0.25f, 0.f}, {T_ENV, 0.7f, 0.6f, 1.f, 0.f, 4 * kTr, 0.f},
     {T_RANDOM, 6 * kDv, 0.3f, 0.6f, 0.6f, 0.f, 0.f}, {T_FREE, 0.18f, 0.f, 0.8f, 0.3f, 0.f, 0.f}, {T_SEQ, 9 * kDv, 0.5f, 0.6f, 0.1f, 1.f, 0.f},
     {T_FOLLOW, 0.5f, 0.4f, 1.f, 0.2f, 0.f, kFollowStep}, {T_LFO, 1 * kDv, 0.f, 1.f, 0.f, 0.5f, 0.f}},
    // (lot 0812F gensons) MENTAL: the acid of the free party at 190: the squelch
    // that opens on the sixteenths, a hard random, the kick stabbed, the 16 bars rising
    {{T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 1.f, 0.f}, {T_RANDOM, 11 * kDv, 1.f, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.1f, 0.f, 1.f, 0.f, 1 * kTr, 0.f},
     {T_LFO, 11 * kDv, 4 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_LFO, 8 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FOLLOW, 0.12f, 0.7f, 1.f, 0.f, 0.f, kFollowStep},
     {T_ENV, 1.f, 0.9f, 1.f, 0.f, 6 * kTr, 0.f}, {T_RANDOM, 9 * kDv, 0.8f, 0.8f, 0.1f, 0.f, 0.f}},
    // ACIDCORE: harder: sixteenth saws that slide, the quarter pumping, a stepped sequence, the noise
    {{T_LFO, 11 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_RANDOM, 11 * kDv, 0.7f, 1.f, 0.3f, 0.f, 0.f}, {T_ENV, 0.12f, 0.f, 1.f, 0.f, 1 * kTr, 0.f},
     {T_SEQ, 11 * kDv, 0.f, 1.f, 0.f, 0.43f, 0.f}, {T_FOLLOW, 0.15f, 0.7f, 1.f, 0.f, 0.f, kFollowStep}, {T_LFO, 9 * kDv, 4 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_RANDOM, 11 * kDv, 1.f, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.9f, 0.8f, 1.f, 0.f, 5 * kTr, 0.f}},
    // (lot 1212 styles) FREE: the row genSource draws from (each source takes one of
    // these at random and new knobs): no genre's frame
    {{T_LFO, 5 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_FREE, 0.4f, 0.f, 0.8f, 0.f, 0.f, 0.f}, {T_ENV, 0.4f, 0.3f, 1.f, 0.f, 2 * kTr, 0.f},
     {T_RANDOM, 7 * kDv, 0.5f, 0.8f, 0.3f, 0.f, 0.f}, {T_SEQ, 7 * kDv, 0.f, 1.f, 0.f, 0.6f, 0.f}, {T_LFO, 3 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_FREE, 0.7f, 0.f, 0.6f, 0.f, 0.f, 0.f}, {T_RANDOM, 3 * kDv, 0.8f, 1.f, 0.5f, 0.f, 0.f}},
    // (lot2012 schant) SWING: the pump swung: the kick's envelope, saws down on the eighth
    // triplets (long-short), a three-step sequence on them, the quarter triplets drawn, the bar
    {{T_ENV, 0.2f, 0.f, 1.f, 0.f, 8 * kTr, 0.f}, {T_LFO, 10 * kDv, 3 * kSh, 1.f, 0.02f, 0.f, 0.f}, {T_LFO, 6 * kDv, 3 * kSh, 1.f, 0.f, 0.f, 0.f},
     {T_SEQ, 10 * kDv, 0.2f, 1.f, 0.f, 0.43f, 0.f}, {T_RANDOM, 8 * kDv, 0.5f, 0.6f, 0.4f, 0.f, 0.f}, {T_FOLLOW, 0.25f, 0.6f, 1.f, 0.f, 0.f, kFollowStep},
     {T_LFO, 2 * kDv, 1 * kSh, 1.f, 0.f, 0.f, 0.f}, {T_ENV, 0.6f, 0.3f, 1.f, 0.f, 3 * kTr, 0.f}},
    // (lot2012 console2) HOUSE, CLASSIC: their first frame (genSource draws among the four)
    {kGenHouse[0][0], kGenHouse[0][1], kGenHouse[0][2], kGenHouse[0][3], kGenHouse[0][4], kGenHouse[0][5], kGenHouse[0][6], kGenHouse[0][7]},
    {kGenClassic[0][0], kGenClassic[0][1], kGenClassic[0][2], kGenClassic[0][3], kGenClassic[0][4], kGenClassic[0][5], kGenClassic[0][6], kGenClassic[0][7]},
};

// (02/12) The view of a curve: the whole, its two halves (Left / Right).
constexpr int kCurveViews = 3;
constexpr const char* kCurveViewNames[kCurveViews] = {"CURVE", "CURVE <", "CURVE >"};
constexpr float curveViewX(int view) { return view == 2 ? 0.5f : 0.f; }
constexpr float curveViewW(int view) { return view == 0 ? 1.f : 0.5f; }
/// The encoders of the view; the settings of a curve (no Rack param).
enum CurveEnc : uint8_t { CE_POINT, CE_POS, CE_VALUE, CE_SHAPE, CE_GRID, CE_RATE, CE_PLAY, CE_TRIG, CE_SYNC };
/// New held on the view: a pad of row 2, left to right.
constexpr const char* kCurvePadNames[push::kPadCols] = {"PLUCK", "BOUNCE", "SWELL", "STAIRS", "GATE", "WOBBLE", "RANDOM", "VARY"};
/// The mouse (UI thread) about a curve: taken between two samples.
enum CurveOp : uint8_t { CO_ADD, CO_GRAB, CO_MOVE, CO_END, CO_ERASE, CO_SHAPE, CO_PLAY, CO_TRIG, CO_SYNC, CO_GRID, CO_START, CO_RANDOM, CO_VARY };
struct CurveAsk {
	uint8_t op = CO_END;
	uint8_t source = 0;
	uint8_t point = 0;
	uint8_t value = 0;
	bool fine = false;  // off the grid
	float x = 0.f, y = 0.f;
};

/// (app_seve) The page SEVE of the app (UI thread), taken between two samples.
/// A drag is one Undo: AP_END closes it.
enum AppOp : uint8_t {
	AP_KNOB,     // k, x: a setting put at a value (its own range)
	AP_PACE,     // value
	AP_LENGTH,   // value 1..64
	AP_STEP,     // k = the step, x
	AP_PULSES,   // k = the step (0..7), value
	AP_FILL,     // value: a Fill
	AP_DRAFT,    // k = the point, x, y, value = its form: a curve drawn by hand...
	AP_DRAW,     // k = how many: ...and put in place
	AP_CROSS,    // k = 0 from (value 0 none, 1..16), 1 rate (x), 2 depth (x)
	AP_SELECT, AP_ROLL, AP_OTHER, AP_VARY, AP_CLEAR, AP_COPY, AP_PASTE,
	AP_TRIG, AP_HOLD, AP_SYNC, AP_GEN, AP_MUTATE, AP_UNDO, AP_REDO, AP_END,
	AP_FRIENDS,  // value 1..6: so many slopes from this FRIENDS on
	AP_STYLE, AP_ALL, AP_STORE,  // value: the style of GEN; GEN and MUTATE on all of them (1) or on the one chosen; AUTO STORE
	AP_AMOUNT,                   // x: how much MUTATE moves
	AP_KEEP                      // value: what plays, stored in that scene
};
struct AppAsk {
	uint8_t op = AP_END;
	uint8_t source = 0;
	uint8_t k = 0;
	uint8_t value = 0;
	float x = 0.f, y = 0.f;
};
/// What fills the steps of a SEQ at once.
enum Fill : uint8_t { FI_RANDOM, FI_UP, FI_DOWN, FI_WAVE, FI_RHYTHM, FI_WALK, FI_INVERT, FI_REVERSE, FI_ZERO, kFills };

/// A target of SEVE's own: its source, depth and base (the module keeps the
/// ParamHandle of the same index), its name for the display.
struct Target {
	TargetTrack t;
	char name[24] = {};
	int64_t module = -1;  // (v10 console) what it moves (the handle's: Undo binds it again)
	int param = 0;
};
/// An ask of the panel (UI thread) about a target: bound to slot `slot`, a
/// turn of LEARN on it, or its removal.
struct TargetAsk {
	int slot = -1;
	int source = 0;
	float depth = 0.f;   // a new one: its depth; an old one: the change
	bool fresh = false;  // bound now
	bool remove = false;
	bool full = false;  // (v6, V8) no slot free: said (nothing happened, silently, before)
	char name[24] = {};
	int64_t module = -1;  // (v10 console) a new one: what it moves (Undo binds it again)
	int param = 0;
};
/// (v10 console) A target of its own as Undo keeps it.
struct TargetSave {
	int64_t module = -1;
	int param = 0;
	int source = -1;  // -1 = free
	float depth = 0.f, base = 0.f;
	char name[24] = {};
};

inline const core::ModTable& liveTable() {
	static const struct Table : core::ModTable {
		Table() {
			tabs = &kTabs;
			const char* labels[] = {"Type","Rate","Shape","Depth","Offset","Smooth","Phase","Aux"};
			for (int s = 0; s < kSources; ++s)
				for (int k = 0; k < kPerSource; ++k) {
					char key[24], pre[8], label[12];
					std::snprintf(key, sizeof key, "S%d_%d", s + 1, k);
					std::snprintf(pre, sizeof pre, "%d", s + 1);
					if (k < kKnobs)
						std::snprintf(label, sizeof label, "%s", labels[k]);
					else
						std::snprintf(label, sizeof label, "Step%d", k - kKnobs + 1);
					core::ModTarget m;
					m.set(key, pre, label, pid(s, k), Settings::minOf(k), Settings::maxOf(k), k == K_TYPE);
					int page = k < kKnobs ? kPageSource : kPageSeq;
					add(m, kTabs.tabOf(page), page);
				}
		}
	} table;
	return table;
}

/// The loops of TURING and DEJAVU a scene plays: they went on from one scene to
/// the next, and a DICE in scene 2 changed the locked pattern of scene 1.
struct Loops {
	uint16_t turReg[kSources] = {};
	uint32_t turCount[kSources] = {};
	bool turPrimed[kSources] = {};
	DejaLoop deja[kSources];
	bool has = false;  // none kept (a session of before): the loops that play stay
};

/// What Undo brings back: the settings, the scenes.
struct State {
	core::LiveAssign live;
	Settings set;
	Settings scene[kScenes];
	Loops loops[kScenes];
	uint32_t used = 0;
	TargetSave target[kTargets];  // (v10 console) the targets of its own too
	int now = -1;                 // (an2212 robot) the scene that played
	// (uifin) TURING's loops: they turn by themselves, so Undo puts one back only when a
	// hand changed it since (turEdit: the count of those gestures).
	uint16_t turReg[kSources] = {}, turEdit[kSources] = {};
	uint32_t turCount[kSources] = {};
	bool turPrimed[kSources] = {};
	DejaLoop deja[kSources];  // DEJAVU's, put back the same way
	bool xfKept = false;
};

struct Ctx {
	bool running = false;
	int64_t tick = 0;
	bool shift = false;
};

struct Surface {
	core::Live liveSet;
	bool duplicateHeld = false;
	Surface() {
		for (float& a : followAux)
			a = kFollowStep;
		for (int s = 0; s < kColumns; ++s)
			liveSet.setDefault(core::kLiveSlots + s, liveTable().findRef(pid(s, K_RATE)));
	}
	Settings set;  // = the Rack params (the module copies both ways)
	Settings scene[kScenes];
	Loops loops[kScenes];
	uint32_t used = 0;
	int now = -1, queued = -1;
	bool autoStore = true;
	Settings anchor;
	bool anchored = false;
	seve::Engine eng;
	Target target[kTargets];
	core::UndoStack<State> undo;
	State scratch;
	core::TabNav nav;
	int devPage = 0;
	int sel = 0;
	int stepPage = 0;    // (app_seve) the eight steps shown of a long SEQ
	CurvePoint draft[kCurvePoints] = {};  // the curve the mouse draws (AP_DRAFT)
	Settings clip;       // Copy: the settings of `clipFrom`
	Loops clipLoops;
	int clipFrom = -1;
	int curvePoint = 0;  // (02/12) the point chosen of the curve of `sel`
	int curveView = 0;
	int mouseSource = -1, mousePoint = -1;  // the point under the mouse
	int style = GS_PSYROLL;
	core::StylePager genPager;  // (v4 balayage) the page of styles under New held (row 1)
	bool newHeld = false, newUsed = false, newShift = false;
	float mutateAmount = 0.3f;
	bool genAll = true;  // GEN / MUTATE: all eight sources, or the one chosen
	int learning = -1;   // the source that learns (core::RackMod::seveLearn)
	int heldTop = -1;    // a source's top pad held
	bool heldTopUsed = false;
	int heldScene = -1;
	float heldSceneFor = 0.f;
	bool heldSceneStored = false;
	bool deleteHeld = false;
	uint16_t turEdit[kSources] = {}, turEdits = 0;  // (uifin) the last gesture on each TURING loop
	int64_t lastBar = -1;
	uint32_t dice = 0xC0FFEEu;
	bool dirty = false;  // the settings moved: the module writes the params
	char routeText[48] = {};  // the routes on each source, by machine (the module fills it)
	int routeCount[kSources] = {};
	// --- messages ---
	char said[72] = {};
	uint32_t saidCount = 0;

	void say(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(said, sizeof(said), fmt, ap);
		va_end(ap);
		saidCount++;
	}
	uint32_t roll() {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return dice;
	}
	float rnd01() { return static_cast<float>(roll() % 10001u) / 10000.f; }
	Loops loopsNow() const {
		Loops l;
		for (int i = 0; i < kSources; i++) {
			l.turReg[i] = eng.src[i].turReg;
			l.turCount[i] = eng.src[i].turCount;
			l.turPrimed[i] = eng.src[i].turPrimed;
			l.deja[i] = eng.src[i].deja.loop;
		}
		l.has = true;
		return l;
	}
	/// Once `set` is the scene's: its loops, in time (a source that had none keeps the one that plays).
	void loopsBack(const Loops& l) {
		if (!l.has)
			return;
		for (int i = 0; i < kSources; i++) {
			if (!l.turPrimed[i] && !l.deja[i].primed)
				continue;
			turEdit[i] = ++turEdits;  // Undo of the recall gives the other one back
			if (l.turPrimed[i])
				eng.src[i].turingBack(l.turReg[i], true, l.turCount[i], turingLenOf(set.at(i, K_PHASE)));
			if (l.deja[i].primed)
				eng.src[i].deja.loop = l.deja[i];
		}
	}
	void capture(State& s) const {
		s.live = liveSet.a;
		s.set = set;
		for (int i = 0; i < kScenes; i++)
			if ((used >> i) & 1u) {  // (app_seve) an empty one is never read
				s.scene[i] = scene[i];
				s.loops[i] = loops[i];
			}
		s.used = used;
		s.now = now;
		s.xfKept = xfKept;
		for (int i = 0; i < kSources; i++) {  // (uifin)
			s.turReg[i] = eng.src[i].turReg;
			s.turPrimed[i] = eng.src[i].turPrimed;
			s.turCount[i] = eng.src[i].turCount;
			s.turEdit[i] = turEdit[i];
			s.deja[i] = eng.src[i].deja.loop;
		}
		for (int i = 0; i < kTargets; i++) {  // (v10)
			const Target& t = target[i];
			TargetSave& k = s.target[i];
			k = TargetSave();
			if (!t.t.used())
				continue;
			k.module = t.module;
			k.param = t.param;
			k.source = t.t.source;
			k.depth = t.t.depth;
			k.base = t.t.base;
			std::memcpy(k.name, t.name, sizeof(k.name));
		}
	}
	/// (v10 console) One target put back by Undo. The same one, still there:
	/// its source and its depth only (its centre followed the hand). Another
	/// one: the module writes the centre of the one let go back into its param,
	/// and the handle is bound again (or freed) on the UI thread.
	struct TargetBack {
		bool rebind = false;
		float writeBack = -1.f;  // into the param of the one let go (< 0: none)
	};
	TargetBack targetBack[kTargets];
	bool targetsBack = false;  // the module takes them
	void restoreTarget(int i, const TargetSave& k) {
		Target& t = target[i];
		if (t.t.used() && k.source >= 0 && t.module == k.module && t.param == k.param) {
			t.t.source = k.source;
			t.t.depth = k.depth;
			return;
		}
		if (!t.t.used() && k.source < 0)
			return;
		TargetBack& b = targetBack[i];
		if (t.t.used() && !b.rebind)  // (one not bound yet moved nothing)
			b.writeBack = t.t.release();
		t = Target();
		if (k.source >= 0) {
			t.module = k.module;
			t.param = k.param;
			t.t.source = k.source;
			t.t.depth = k.depth;
			t.t.base = k.base;
			std::memcpy(t.name, k.name, sizeof(t.name));
		}
		b.rebind = true;
		targetsBack = true;
	}
	void restore(const State& s) {
		liveSet.a = s.live;
		liveSet.cancel();
		mousePoint = -1;
		set = s.set;
		for (int i = 0; i < kScenes; i++)
			if ((s.used >> i) & 1u) {
				scene[i] = s.scene[i];
				loops[i] = s.loops[i];
			}
		used = s.used;
		// (an2212 robot) The scene that plays goes back with its sources: Undo of a recall left `now` on
		// the scene recalled, and AUTO STORE wrote the sources of the other one over it at the next recall.
		now = s.now;
		xfKept = s.xfKept;
		xfDropAt = static_cast<int64_t>(undo.serial);
		queued = -1;
		for (int i = 0; i < kSources; i++)  // (uifin)
			if (s.turEdit[i] != turEdit[i]) {
				eng.src[i].turingBack(s.turReg[i], s.turPrimed[i], s.turCount[i], turingLenOf(set.at(i, K_PHASE)));
				eng.src[i].deja.loop = s.deja[i];
				turEdit[i] = s.turEdit[i];
			}
		for (int i = 0; i < kTargets; i++)
			restoreTarget(i, s.target[i]);  // (v10)
		dirty = true;
	}
	void keep(const char* fmt, ...) {
		char what[48];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(what, sizeof(what), fmt, ap);
		va_end(ap);
		if (State* s = undo.keep("%s", what))
			capture(*s);
	}
	void keepGesture(int id, const char* what) {
		if (State* s = undo.keepGesture(id, "%s", what))
			capture(*s);
	}
	void undoPress(bool redo) {
		if (!redo && genBar.cancel()) {  // (lot 0812C, gestes, E4) a GEN / MUTATE waiting: that one goes, nothing else
			say("GEN / MUTATE cancelled");
			return;
		}
		char msg[64];
		capture(scratch);
		if (redo ? undo.redo(scratch, msg, sizeof msg) : undo.undo(scratch, msg, sizeof msg))
			restore(scratch);
		say("%s", msg);
	}

	// --- the scenes (32 patterns) ---
	void recall(int p) {
		core::tempLeave();  // (corrjeu) TEMP
		if (p < 0 || p >= kScenes)
			return;
		if (xfTo != -2)  // recalled with the crossfader between the two
			rackXfadeEnd(core::XF_DROP);
		// After a DROP, an edit of the hand (an entry of Undo besides this recall's) makes what plays the scene's own.
		if (xfKept && xfDropAt >= 0 && static_cast<int64_t>(undo.serial) > xfDropAt + 1)
			xfKept = false;
		if (xfKept)  // (lot1512 surface) the crossfader kept the scene left already
			xfKept = false;
		else if (autoStore && now >= 0 && now != p) {
			scene[now] = set;
			loops[now] = loopsNow();
			used |= 1u << now;
		}
		if ((used >> p) & 1u) {
			mousePoint = -1;
			set = scene[p];
			loopsBack(loops[p]);
			dirty = true;
		}
		now = p;
		queued = -1;
	}
	// --- (lot1512 surface) the rack crossfader (core/RackXfade.hpp, Session or the XL's
	// fader 8): DEPTH, OFFSET, SMOOTH and the SEQ steps of the eight sources slide
	// from what played to scene B's; TYPE, RATE, SHAPE, PHASE, AUX, the curves,
	// PACE, pulses and SEVE > SEVE change at half way. TAKE: B's (Core launches
	// it on the bar; the scene left keeps what played before the slide), BACK:
	// what played, DROP: what is there. Untouched: nothing runs.
	Settings xfFrom;
	int xfTo = -2;  // -2: not crossfading, -1: B asks nothing
	bool xfKept = false, xfHalf = false;
	int64_t xfDropAt = -1;  // DROP: undo.serial then; -1 = TAKE (its launch comes)
	static bool xfSmooth(int id) {
		const int k = id % kPerSource;
		return k == K_DEPTH || k == K_OFFSET || k == K_SMOOTH || k >= kKnobs;
	}
	void rackXfade(int p, float x) {
		if (xfTo == -2) {
			xfFrom = set;
			xfHalf = false;
			if (xfDropAt >= 0 && static_cast<int64_t>(undo.serial) != xfDropAt)
				xfKept = false;
		}
		const bool valid = p >= 0 && p < kScenes && ((used >> p) & 1u);
		xfTo = valid ? p : -1;
		const Settings& to = valid ? scene[p] : xfFrom;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		const bool half = x >= 0.5f;
		if (half != xfHalf) {  // the fields without a Rack param, whole
			const Settings& w = half ? to : xfFrom;
			std::memcpy(set.curve, w.curve, sizeof(set.curve));
			std::memcpy(set.pace, w.pace, sizeof(set.pace));
			std::memcpy(set.pulses, w.pulses, sizeof(set.pulses));
			std::memcpy(set.more, w.more, sizeof(set.more));
			std::memcpy(set.extra, w.extra, sizeof(set.extra));
			std::memcpy(set.xFrom, w.xFrom, sizeof(set.xFrom));
			std::memcpy(set.xRate, w.xRate, sizeof(set.xRate));
			std::memcpy(set.xDepth, w.xDepth, sizeof(set.xDepth));
			xfHalf = half;
		}
		for (int k = 0; k < kParams; k++)
			set.v[k] = core::XfadeBlend<1>::mix(xfFrom.v[k], to.v[k], x, !xfSmooth(k));
		dirty = true;
	}
	void rackXfadeEnd(int how) {
		if (xfTo == -2)
			return;
		const int p = xfTo;
		xfTo = -2;
		if (how == core::XF_BACK || p < 0)
			set = xfFrom;
		else if (autoStore && now >= 0 && now != p) {
			// TAKE, and DROP (what is heard stays): the scene left keeps what played before the slide.
			if (!xfKept) {
				scene[now] = xfFrom;
				loops[now] = loopsNow();
				used |= 1u << now;
			}
			xfKept = true;
			xfDropAt = how == core::XF_DROP ? static_cast<int64_t>(undo.serial) : -1;
		}
		xfHalf = false;
		dirty = true;
	}
	/// Session / a scene button: on the next bar line (the clock runs), else now.
	void askScene(int p, bool atOnce, const Ctx& c) {
		if (p < 0 || p >= kScenes)
			return;
		if (atOnce || !c.running) {
			keep("scene %s", session::sceneTag(p));
			recall(p);
		}
		else
			queued = p;
	}
	/// (2026-12-01, core/SceneHold.hpp) Edited = the scene that plays (`now`).
	bool sceneFilled(int p) const { return (used >> p) & 1u; }
	bool holdStores(int p) const { return core::sceneHoldStores(p == now, sceneFilled(p)); }
	/// Copy without moving the playhead or disturbing a queued recall.
	void copyScene(int p) {
		if (p < 0 || p >= kScenes)
			return;
		keep("copy to %s", session::sceneTag(p));
		scene[p] = set;
		loops[p] = loopsNow();
		used |= 1u << p;
		say("SEVE copied to %s", session::sceneTag(p));
	}
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		if (from == now) {
			copyScene(to);
			return;
		}
		if (!sceneFilled(from)) {
			say("SCENE %s empty", session::sceneTag(from));
			return;
		}
		keep("copy to %s", session::sceneTag(to));
		scene[to] = scene[from];
		loops[to] = loops[from];
		used |= 1u << to;
		say("SEVE copied to %s", session::sceneTag(to));
	}
	void holdScene(int p) {
		if (p < 0 || p >= kScenes)
			return;
		if (holdStores(p))
			storeScene(p);
		else
			say("%s", core::SceneFullText(p, true).text);
	}
	void storeScene(int p) {
		if (p < 0 || p >= kScenes)
			return;
		keep("scene %s stored", session::sceneTag(p));
		scene[p] = set;
		loops[p] = loopsNow();
		used |= 1u << p;
		now = p;
		say("SCENE %s stored", session::sceneTag(p));
	}
	void clearScene(int p) {
		if (p < 0 || p >= kScenes || !((used >> p) & 1u))
			return;
		keep("scene %s cleared", session::sceneTag(p));
		used &= ~(1u << p);
		scene[p] = Settings();
		loops[p] = Loops();
		say("SCENE %s cleared (Undo = back)", session::sceneTag(p));
	}

	// --- the sources, every sample (the module gives the world) ---
	void process(const World& w, const Ctx& c) {
		if (c.running && c.tick >= 0 && core::meter::isBarLine(c.tick) && core::meter::barIndex(c.tick) != lastBar) {
			lastBar = core::meter::barIndex(c.tick);
			if (queued >= 0) {
				keep("scene %s", session::sceneTag(queued));
				recall(queued);
			}
			core::GenBar::Kind k;
			int a;
			if (genBar.take(k, a))  // (lot 0812C, gestes, E4) the bar line: what waited
				genBarLand(k, a);
		}
		if (!c.running) {
			lastBar = -1;
			if (queued >= 0) {
				keep("scene %s", session::sceneTag(queued));
				recall(queued);
			}
			core::GenBar::Kind k;
			int a;
			if (genBar.take(k, a))  // (lot 0812C) stopped: what waited, now
				genBarLand(k, a);
		}
		eng.process(set, w);
	}
	void advance(float dt) {
		undo.advance(dt);
		if (heldScene >= 0 && !heldSceneStored) {
			heldSceneFor += dt;
			if (heldSceneFor >= core::kSceneStoreSeconds) {
				holdScene(heldScene);
				heldSceneStored = true;
			}
		}
	}

	// --- targets of its own ---
	int targetsOf(int s, int* idx = nullptr) const {
		int n = 0;
		for (int i = 0; i < kTargets; i++)
			if (target[i].t.source == s) {
				if (idx && n < kTargetsPerSource)
					idx[n] = i;
				n++;
			}
		return n;
	}
	/// The panel's ask (on the audio thread). Returns a slot to unbind (-1 none):
	/// the module frees its ParamHandle on the UI thread.
	int takeTargetAsk(const TargetAsk& a, float paramNow, float& writeBack) {
		writeBack = -1.f;
		if (a.full) {
			say("SEVE: no target free");
			return -1;
		}
		if (a.slot < 0 || a.slot >= kTargets)
			return -1;
		Target& t = target[a.slot];
		if (a.remove) {
			if (t.t.used()) {
				keep("target off");  // (v10)
				writeBack = t.t.release();
			}
			t.name[0] = 0;
			say("SEVE %d: target off", a.source + 1);
			return a.slot;
		}
		if (a.fresh) {
			// The setting another source held: its centre goes on, not where that source pushed it.
			int held = -1;
			for (int i = 0; i < kTargets; i++)
				if (i != a.slot && target[i].t.used() && target[i].module == a.module && target[i].param == a.param)
					held = i;
			if (targetsOf(a.source) >= kTargetsPerSource) {
				if (held >= 0) {
					keep("target off");
					writeBack = target[held].t.release();
					target[held].name[0] = 0;
				}
				say("SEVE %d: 8 targets, the most", a.source + 1);
				return a.slot;
			}
			keepGesture(3000 + a.slot, "target");  // (v10) learnt, its depth turned: one entry
			if (held >= 0) {
				paramNow = target[held].t.release();
				target[held].name[0] = 0;
			}
			t.module = a.module;
			t.param = a.param;
			t.t = TargetTrack();
			t.t.source = a.source;
			t.t.depth = a.depth;
			t.t.base = paramNow;
			t.t.restored = held >= 0;
			std::snprintf(t.name, sizeof(t.name), "%s", a.name);
			say("SEVE %d > %.18s %+d%%", a.source + 1, t.name, static_cast<int>(a.depth * 100.f));  // (v10) 34 at most
			return -1;
		}
		if (!t.t.used())
			return a.slot;
		keepGesture(3000 + a.slot, "target");  // (v10)
		float d = t.t.depth + a.depth;
		d = d < -1.f ? -1.f : (d > 1.f ? 1.f : d);
		if (std::fabs(d) < 1e-4f) {
			writeBack = t.t.release();
			t.name[0] = 0;
			say("SEVE %d: target off (0%%)", a.source + 1);
			return a.slot;
		}
		t.t.depth = d;
		say("SEVE %d > %.18s %+d%%", a.source + 1, t.name, static_cast<int>(d * 100.f));  // (v10) 34 at most
		return -1;
	}

	// --- LEARN ---
	void learnToggle(int s) {
		if (s < 0 || s >= kSources)
			return;
		learning = learning == s ? -1 : s;
		if (learning >= 0)
			say("SEVE %d LEARN: turn a machine", s + 1);
		else
			say("SEVE %d LEARN off", s + 1);
	}

	// --- (02/12) the curves ---
	bool curveShown() const { return encPage() == kPageSeq && set.type(sel) == T_CURVE; }
	int curveTicks(int s) const { return kCurveDivTicks[curveDivOf(set.at(s, K_RATE))]; }
	float curveCell(int s) const { return set.curve[s].cell(curveTicks(s)); }
	int curveChosen() const { return curvePoint < set.curve[sel].n ? curvePoint : set.curve[sel].n - 1; }
	/// Its points move or change places: the mouse's hold on one is over.
	void curveChanged(int s) {
		if (mouseSource == s)
			mousePoint = -1;
	}
	/// The point column `col` shows at `row` (the nearest), -1 = none there.
	int curvePointAt(int col, int row) const {
		const Curve& c = set.curve[sel];
		float w = curveViewW(curveView) / push::kPadCols, x0 = curveViewX(curveView) + w * static_cast<float>(col);
		int best = -1, far = 99;
		for (int i = 0; i < c.n - 1; i++) {  // (END: Shift + a pad)
			if (c.x[i] < x0 || c.x[i] >= x0 + w)
				continue;
			int d = std::abs(curveRow(c.y[i]) - row);
			if (d < far || (d == far && i == curveChosen())) {
				best = i;
				far = d;
			}
		}
		return best;
	}
	static int curveRow(float v) {
		int r = static_cast<int>((v + 1.f) * 3.5f + 0.5f);
		return r < 0 ? 0 : (r >= push::kPadRows ? push::kPadRows - 1 : r);
	}
	static float curveRowValue(int row) { return static_cast<float>(row) / 3.5f - 1.f; }
	/// A pad of the view.
	void curvePad(int row, int col, bool shift) {
		Curve& c = set.curve[sel];
		if (shift) {
			keep("END of the curve");
			curvePoint = c.n - 1;
			c.value(curvePoint, curveRowValue(row));
			curveChanged(sel);
			say("END %+d%%", percent(c.y[curvePoint]));
			return;
		}
		int at = curvePointAt(col, row);
		if (deleteHeld) {
			if (at < 0)
				say("no point in that column");
			else if (!c.inner(at))
				say("START and END stay");
			else {
				keep("point off");
				c.erase(at);
				curveChanged(sel);
				curvePoint = at - 1;
				say("point off: %d left", c.n);
			}
			return;
		}
		if (at >= 0) {
			curvePoint = at;
			if (curveRow(c.y[at]) == row)
				return;  // only chosen: the encoders are on it
			keep("point");
			c.value(at, curveRowValue(row));
			curveChanged(sel);
			return;
		}
		if (c.n >= kCurvePoints) {
			say("%d points, the most", kCurvePoints);
			return;
		}
		// At the first line of the grid in the column, else at its left edge.
		float w = curveViewW(curveView) / push::kPadCols, x0 = curveViewX(curveView) + w * static_cast<float>(col);
		float g = curveCell(sel), x = x0;
		if (g > 0.f) {
			float line = std::ceil(x0 / g - 0.001f) * g;
			if (line < x0 + w - 0.001f)
				x = line;
		}
		keep("point");
		int i = c.insert(x, curveRowValue(row));
		if (i < 0)  // a point of the column before is against the edge
			i = c.insert(x0 + 0.5f * w, curveRowValue(row));
		if (i >= 0)
			curvePoint = i;
		curveChanged(sel);
	}
	static int percent(float v) { return static_cast<int>(std::lround(v * 100.f)); }
	/// A setting of the curve of `s`, set (the panel) or turned (`delta` != 0).
	void curveSetting(int s, int which, int value, int delta) {
		Curve& c = set.curve[s];
		if (which == CE_TRIG && delta != 0 && !c.once)
			return;  // "--"
		keepGesture(4000 + s * 16 + which, "curve");
		auto list = [&](uint8_t& v, int count) {
			int x = delta != 0 ? v + (delta > 0 ? 1 : -1) : value;
			v = static_cast<uint8_t>(x < 0 ? 0 : (x >= count ? count - 1 : x));
		};
		switch (which) {
			case CE_PLAY: list(c.once, 2); break;
			case CE_TRIG: list(c.trig, kTrigs); break;
			case CE_SYNC: list(c.freeTime, 2); break;
			case CE_GRID: list(c.grid, kCurveGrids); break;
			default: break;
		}
	}
	void curveEncoder(int enc, int delta, bool fine) {
		Curve& c = set.curve[sel];
		int i = curveChosen();
		int way = delta > 0 ? 1 : -1;
		switch (enc) {
			case CE_POINT:
				i += way;
				curvePoint = i < 0 ? 0 : (i >= c.n ? c.n - 1 : i);
				break;
			case CE_POS: {
				if (!c.inner(i)) {
					say("%s stays at its end", i == 0 ? "START" : "END");
					break;
				}
				keepGesture(4000 + sel * 16 + CE_POS, "point place");
				float g = fine ? 0.f : curveCell(sel);
				if (g > 0.f)
					c.step(i, way, g);
				else
					c.place(i, c.x[i] + static_cast<float>(delta) * (fine ? 0.001f : 0.01f));
				curveChanged(sel);
				break;
			}
			case CE_VALUE: {
				keepGesture(4000 + sel * 16 + CE_VALUE, "point value");
				float v = c.y[i] + static_cast<float>(delta) * (fine ? 0.002f : 0.02f);
				if ((c.y[i] < 0.f && v > 0.f) || (c.y[i] > 0.f && v < 0.f))
					v = 0.f;  // it stops on 0
				c.value(i, v);
				curveChanged(sel);
				break;
			}
			case CE_SHAPE: {
				if (i == c.n - 1) {
					say("END goes nowhere: no SHAPE");
					break;
				}
				keepGesture(4000 + sel * 16 + CE_SHAPE, "point shape");
				int f = c.form[i] + way;
				c.form[i] = static_cast<uint8_t>(f < 0 ? 0 : (f >= kCurveForms ? kCurveForms - 1 : f));
				break;
			}
			case CE_RATE: turnKnob(sel, K_RATE, delta, fine); break;
			case CE_GRID:
			case CE_PLAY:
			case CE_TRIG: curveSetting(sel, enc, 0, delta); break;
			default: break;
		}
	}
	void curveText(int enc, char* name, size_t ns, char* value, size_t vs) const {
		const Curve& c = set.curve[sel];
		int i = curveChosen();
		static const char* const kNames[] = {"POINT", "POS", "VALUE", "SHAPE", "GRID"};
		if (enc <= CE_GRID)
			std::snprintf(name, ns, "%s", kNames[enc]);
		switch (enc) {
			case CE_POINT:
				if (i == 0 || i == c.n - 1)
					std::snprintf(value, vs, i == 0 ? "START" : "END");
				else
					std::snprintf(value, vs, "%d/%d", i + 1, c.n);
				break;
			case CE_POS: std::snprintf(value, vs, "%.1f%%", static_cast<double>(c.x[i] * 100.f)); break;
			case CE_VALUE: std::snprintf(value, vs, "%+d%%", percent(c.y[i])); break;
			case CE_SHAPE: std::snprintf(value, vs, "%s", i == c.n - 1 ? "--" : kCurveFormNames[c.form[i]]); break;
			case CE_GRID: std::snprintf(value, vs, "%s", kCurveGridNames[c.grid]); break;
			case CE_RATE: knobText(sel, K_RATE, name, ns, value, vs); break;
			case CE_PLAY: knobText(sel, K_SHAPE, name, ns, value, vs); break;
			case CE_TRIG: knobText(sel, K_PHASE, name, ns, value, vs); break;
			default: break;
		}
	}
	/// A shape to start from (0..kCurveStarts-1), RANDOM (6th pad on) or a
	/// variation of what is there: the curve of `s` only.
	void curveStart(int s, int start) {
		keep("SEVE %d %s", s + 1, kCurveStartNames[start]);
		set.curve[s].start(start);
		curveChanged(s);
		say("SEVE %d: %s", s + 1, kCurveStartNames[start]);
	}
	void curveRandom(int s) {
		keep("SEVE %d random curve", s + 1);
		set.curve[s].random([this]() { return rnd01(); }, curveCell(s));
		curveChanged(s);
		say("SEVE %d: a random curve", s + 1);
	}
	void curveVary(int s) {
		keep("SEVE %d curve varied", s + 1);
		set.curve[s].vary([this]() { return rnd01(); }, mutateAmount, curveCell(s));
		curveChanged(s);
		say("SEVE %d: varied %d%%  Undo=back", s + 1, percent(mutateAmount));
	}
	/// New held on the view: rows 2 and 3 (row 1 = the styles of GEN, as anywhere).
	void curveNewPad(int row, int col) {
		if (row == 2 && col == 0)
			curveStart(sel, CS_LINE);
		else if (row != 1)
			return;
		else if (col < CS_LINE)
			curveStart(sel, col);
		else if (col == 6)
			curveRandom(sel);
		else
			curveVary(sel);
	}
	/// The panel, on the audio thread. A drag (from the press to the release) is one Undo.
	void takeCurveAsk(const CurveAsk& a) {
		if (a.source >= kSources)
			return;
		int s = a.source;
		Curve& c = set.curve[s];
		int gesture = 5000 + s;
		auto snapped = [&]() { return a.fine ? a.x : Curve::snap(a.x, curveCell(s)); };
		auto hold = [&](int i) {
			mouseSource = s;
			mousePoint = i;
			if (s == sel && i >= 0)
				curvePoint = i;
		};
		switch (a.op) {
			case CO_ADD: {
				if (!std::isfinite(a.x) || !std::isfinite(a.y))
					break;
				if (c.n >= kCurvePoints) {
					say("%d points, the most", kCurvePoints);
					hold(-1);
					break;
				}
				undo.endGesture(-1);
				Curve with = c;
				int i = with.insert(snapped(), a.y);
				if (i < 0)
					i = with.insert(a.x, a.y);  // a point is there already: where the mouse is
				if (i >= 0) {
					keepGesture(gesture, "point");
					c = with;
				}
				hold(i);
				break;
			}
			case CO_GRAB:
				undo.endGesture(-1);
				hold(a.point < c.n ? a.point : -1);
				break;
			case CO_MOVE:
				if (mouseSource != s || mousePoint < 0 || mousePoint >= c.n)
					break;
				keepGesture(gesture, "point");
				if (a.fine || curveCell(s) <= 0.f || c.fits(mousePoint, snapped()))  // (never off the grid against a neighbour)
					c.place(mousePoint, snapped());
				c.value(mousePoint, a.y);
				break;
			case CO_END:
				undo.endGesture(-1);
				mousePoint = -1;
				break;
			case CO_ERASE:
				if (!c.inner(a.point)) {
					say("START and END stay");
					break;
				}
				keep("point off");
				c.erase(a.point);
				curveChanged(s);
				break;
			case CO_SHAPE:
				if (a.point + 1 < c.n && a.value < kCurveForms) {
					keep("point shape");
					c.form[a.point] = a.value;
				}
				break;
			case CO_PLAY: curveSetting(s, CE_PLAY, a.value, 0); break;
			case CO_TRIG: curveSetting(s, CE_TRIG, a.value, 0); break;
			case CO_SYNC: curveSetting(s, CE_SYNC, a.value, 0); break;
			case CO_GRID: curveSetting(s, CE_GRID, a.value, 0); break;
			case CO_START:
				if (a.value < kCurveStarts)
					curveStart(s, a.value);
				break;
			case CO_RANDOM: curveRandom(s); break;
			case CO_VARY: curveVary(s); break;
			default: break;
		}
		if (a.op >= CO_PLAY && a.op <= CO_GRID)
			undo.endGesture(-1);  // a click of a menu: one Undo each
	}

	// --- GEN / MUTATE ---
	// (02/12) GEN never makes a CURVE (its curve stays, for when TYPE comes
	// back to it); MUTATE varies the curve of the sources that are one.
	int genFrame = 0;  // (lot2012 console2) HOUSE / CLASSIC: the frame the last GEN drew
	void drawFrame(int st) {
		if (st == GS_HOUSE || st == GS_CLASSIC)
			genFrame = static_cast<int>((roll() >> 16) % kGenFrames);  // the high bits (the low ones of the LCG cycle)
	}
	void genSource(int s, int st) {
		// (lot 29) None of what this source was after the last four GEN (one draw in five gave the
		// same wave at the same division as one of them): drawn again, eight times at most.
		uint32_t h = 0;
		for (int tries = 0; tries < 8; tries++) {
			if (tries > 0)
				roll();
			drawSource(s, st);
			wakeSource(s);
			h = drawnAs(s);
			bool again = false;
			for (uint32_t v : drawnLast[s])
				again = again || v == h;
			if (!again)
				break;
		}
		for (int k = 3; k > 0; k--)
			drawnLast[s][k] = drawnLast[s][k - 1];
		drawnLast[s][0] = h;
	}
	uint32_t drawnLast[kSources][4] = {};
	/// What the ear tells apart of source `s`: its type, its knobs (to 1/24), the steps of a SEQ.
	uint32_t drawnAs(int s) {
		uint32_t h = core::genfresh::mix(2166136261u, static_cast<uint32_t>(set.type(s)));
		for (int k : {K_RATE, K_SHAPE, K_PHASE, K_SMOOTH, K_AUX})
			h = core::genfresh::mix(h, static_cast<uint32_t>(std::lround(set.at(s, k) * 24.f) + 64));
		if (set.type(s) == T_SEQ)
			for (int i = 0; i < set.seqLen(s); i++)
				h = core::genfresh::mix(h, static_cast<uint32_t>(std::lround(set.stepAt(s, i) * 4.f) + 64));
		return h | 1u;
	}
	/// (lot 29) Does source `s` (as set) move at least twice in four bars?
	bool lively(int s) const {
		const float r = set.at(s, K_RATE);
		switch (set.type(s)) {
			case T_LFO:
			case T_RANDOM:
			case T_SEQ:
			case T_TURING:
			case T_GRID:
			case T_MUSE:
			case T_WOGGLE:
			case T_DEJAVU:
			case T_FRIENDS: return r > 2.5f * kDv;
			case T_FREE: return r > 0.3f;
			case T_ENV: {
				const int tr = trigOf(set.at(s, K_PHASE));
				return tr == TR_QUARTER || tr == TR_HALF || tr == TR_BAR || (tr == TR_KICK && eng.willHear(1));
			}
			case T_FOLLOW: return eng.willHear(followOf(set.at(s, K_AUX)));
			default: return false;
		}
	}
	/// (lot 29) A source GEN drew that nothing makes move: the follower of an IN without a cable, of
	/// a kick that is not there, an envelope only a pad strikes or a scene lands on (one source of
	/// GLITCH, AMB TIDE and CLASSIC in eight stood still for good). What can be heard now decides; on a
	/// rack that has not run yet, the machines it has.
	void wakeSource(int s) {
		uint32_t z = (dice ^ (0xA11FEu + static_cast<uint32_t>(s) * 7349u)) * 2654435761u;
		auto pick = [&z](int n) {
			z = z * 1664525u + 1013904223u;
			return static_cast<int>((z >> 16) % static_cast<uint32_t>(n));
		};
		const bool kick = eng.willHear(1);
		if (set.type(s) == T_ENV) {
			const int tr = trigOf(set.at(s, K_PHASE));
			static constexpr uint8_t kStrikes[4] = {TR_QUARTER, TR_HALF, TR_BAR, TR_KICK}, kPhrases[3] = {TR_BAR, TR_2BAR, TR_4BAR};
			if (tr == TR_PAD)
				set.at(s, K_PHASE) = static_cast<float>(kStrikes[pick(kick ? 4 : 3)]) * kTr;
			else if (tr == TR_SCENE)
				set.at(s, K_PHASE) = static_cast<float>(kPhrases[pick(3)]) * kTr;
			else if (tr == TR_KICK && !kick)
				set.at(s, K_PHASE) = static_cast<float>(TR_QUARTER) * kTr;
			return;
		}
		if (set.type(s) == T_FRIENDS && !kick && friendPlayOf(set.at(s, K_AUX)) == 1 + TR_KICK)
			set.at(s, K_AUX) = kFollowStep * static_cast<float>(1 + TR_BAR);  // a stroke at each kick: at each bar
		if (set.type(s) != T_FOLLOW)
			return;
		const int want = followOf(set.at(s, K_AUX));
		int ear[seve::Engine::kEars], n = 0;  // the machines heard, not the kick
		for (int f = 2; f < seve::Engine::kEars; f++)
			if (eng.willHear(f))
				ear[n++] = f;
		if (want == 0 && eng.hears(0))
			return;
		int to = 1;
		if (n > 0 && (!kick || pick(3) == 0))  // one time in three another machine than the kick
			to = ear[pick(n)];
		else if (!kick) {  // nothing to follow: a slow wave in its place
			const float depth = set.at(s, K_DEPTH), slow = set.at(s, K_RATE);
			set.defaultsOf(s);
			set.at(s, K_TYPE) = T_FREE;
			set.at(s, K_RATE) = 0.4f - 0.3f * slow;
			set.at(s, K_SHAPE) = static_cast<float>(pick(2)) * kSh;
			set.at(s, K_DEPTH) = depth;
			set.at(s, K_PHASE) = 0.25f * static_cast<float>(pick(4));
			return;
		}
		set.at(s, K_AUX) = kFollowStep * static_cast<float>(to);
		// slow and smoothed, it stayed at the height of the music: it falls between two hits
		set.at(s, K_RATE) = std::min(set.at(s, K_RATE), 0.6f);
		set.at(s, K_SMOOTH) = std::min(set.at(s, K_SMOOTH), 0.25f);
	}
	void drawSource(int s, int st) {
		const int col = s < kColumns ? s : (s + 3) % kColumns;  // (app_seve) 9-16: the style's row, turned
		GenSource g = kGen[st][col];
		if (st == GS_HOUSE)  // (lot2012 console2)
			g = kGenHouse[genFrame % kGenFrames][col];
		else if (st == GS_CLASSIC)
			g = kGenClassic[genFrame % kGenFrames][col];
		if (st == GS_FREE) {  // (lot 1212 styles) FREE: a source of the row at random, its knobs drawn
			g = kGen[GS_FREE][static_cast<int>(rnd01() * (kColumns - 1) + 0.5f)];
			const bool step = g.type == T_LFO || g.type == T_RANDOM || g.type == T_SEQ;
			g.rate = step ? std::round(rnd01() * (kDivs - 1)) * kDv : rnd01();
			g.shape = g.type == T_LFO ? std::round(rnd01() * (kShapes - 1)) * kSh : rnd01();
			g.depth = 0.4f + 0.6f * rnd01();
			g.smooth = 0.5f * rnd01();
		}
		friendLeave(s);
		set.defaultsOf(s);
		// (circuits) 9-16: one in seven a MUSE, a SHIFT, a GRID, on dice of its own
		// (last, below: the others are drawn as they were).
		const uint32_t own = (dice ^ (0xC19Cu + static_cast<uint32_t>(s) * 7919u)) * 2654435761u;
		if (s >= kColumns) {  // (app_seve) one in four is made of two of the first eight; the others a division away
			const float odds = rnd01();
			if (odds < 0.25f) {
				set.at(s, K_TYPE) = T_COMBO;
				comboRoll(s, kColumns);
				return;
			}
			// A FRIENDS drawn just before goes on for a slope or two more.
			const bool goes = s > kColumns && set.type(s - 1) == T_FRIENDS && s - set.friendLead(s - 1) < 4;
			if (odds < 0.35f || (goes && odds < 0.8f)) {
				set.at(s, K_TYPE) = goes || odds < 0.3f ? T_FRIENDS : odds < 0.325f && !genAside ? T_DEJAVU : T_WOGGLE;  // (aside: the loop heard stays)
				moverRoll(s);
				return;
			}
			if (g.type == T_LFO || g.type == T_RANDOM || g.type == T_SEQ) {
				const float way = rnd01() < 0.5f ? -kDv : kDv;
				g.rate = g.rate + way < 0.f || g.rate + way > 1.001f ? g.rate - way : g.rate + way;
			}
		}
		set.at(s, K_TYPE) = g.type;
		auto jit = [&](float v, float amt) {
			float x = v + (rnd01() * 2.f - 1.f) * amt;
			return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		};
		bool stepped = g.type == T_LFO || g.type == T_RANDOM || g.type == T_SEQ || g.type == T_TURING;
		set.at(s, K_RATE) = stepped ? g.rate : jit(g.rate, 0.05f);
		set.at(s, K_SHAPE) = g.type == T_LFO || g.type == T_FREE ? g.shape : jit(g.shape, 0.1f);
		set.at(s, K_DEPTH) = g.depth;
		set.at(s, K_SMOOTH) = g.smooth;
		set.at(s, K_PHASE) = g.phase;
		set.at(s, K_AUX) = g.aux;
		if (g.type == T_SEQ)
			for (int i = 0; i < kSteps; i++) {
				float v = rnd01() * 2.f - 1.f;
				set.step(s, i) = (i % 4 == 0) ? (v > 0.f ? 1.f : 0.6f) : v;
			}
		if (g.type == T_SEQ && s >= kColumns && rnd01() < 0.5f) {  // (app_seve) a long one
			set.setSeqLen(s, rnd01() < 0.5f ? 16 : 32);
			fillSteps(s, rnd01() < 0.5f ? FI_RHYTHM : FI_WALK);
		}
		// (lot 1212 styles) LIBERTE (core/Liberty.hpp): the source's settings
		// pulled further than its style's, the steps of a SEQ too; its own dice
		// (the seed and the source): at 0 nothing drawn, the GEN of before.
		core::Liberty L(core::libertyDose(genLiberty, st == GS_FREE), dice ^ (0x5E7Eu + static_cast<uint32_t>(s) * 977u));
		if (L.on()) {
			for (int k : {K_RATE, K_SHAPE, K_DEPTH, K_SMOOTH, K_PHASE})
				if (k != K_RATE || !stepped)  // a stepped source's RATE stays on its division
					set.at(s, k) = L.pull(set.at(s, k), 0.f, 1.f);
			if (g.type == T_SEQ)
				for (int i = 0; i < kSteps; i++)
					set.step(s, i) = L.pull(set.step(s, i), -1.f, 1.f);
		}
		if (s >= kColumns && (own >> 16) % 7u == 0u) {
			set.defaultsOf(s);
			set.at(s, K_TYPE) = static_cast<float>(T_MUSE + (own >> 8) % 3u);
			circuitRoll(s, own);
		}
		if (s < kColumns && st != GS_FREE)
			cousinRoll(s, g);
	}
	/// (lot 2512, machines) Sources 1-8 kept one type a style, their knobs moved by a tenth:
	/// two GEN of one style were the same eight moves. Two times in five a source becomes a
	/// cousin that plays the same role at the same pace (a random: a loop that lives, a shift
	/// register, a chain of hesitations; a sequence: a grid walked, a hardware muse, a long
	/// line; a slow wave: slopes that lean on each other). Dice of its own. The pumps (a saw
	/// down on the quarter or faster), the envelopes and the follower stay what they are.
	void cousinRoll(int s, const GenSource& g) {
		uint32_t z = (dice ^ (0xC0517u + static_cast<uint32_t>(s) * 6151u)) * 2654435761u;
		z |= 1u;
		auto u = [&z] {
			z ^= z << 13;
			z ^= z >> 17;
			z ^= z << 5;
			return static_cast<float>(z >> 8) * (1.f / 16777216.f);
		};
		u();
		const bool pump = g.type == T_LFO && (g.shape == 3 * kSh || g.shape == 2 * kSh) && g.rate > 5.5f * kDv;
		if (g.type == T_ENV || g.type == T_FOLLOW) {
			if (g.type == T_ENV && u() < 0.5f)  // shorter or longer, the strike the same
				set.at(s, K_RATE) = clamp01(g.rate + (u() * 2.f - 1.f) * 0.22f);
			return;
		}
		if (pump) {  // (lot 29) dry or soft, whole or lighter: the same pump twice was the same sound twice
			if (u() < 0.45f) {
				set.at(s, K_SMOOTH) = clamp01(g.smooth + 0.16f * u());
				set.at(s, K_DEPTH) = g.depth * (0.75f + 0.25f * u());
			}
			return;
		}
		if (u() > 0.42f) {
			// (lot 29) the style's own source: one time in two at the division beside it
			if ((g.type == T_LFO || g.type == T_RANDOM || g.type == T_SEQ) && u() < 0.5f) {
				const float way = u() < 0.5f ? -kDv : kDv, to = g.rate + way;
				set.at(s, K_RATE) = to < -0.001f || to > 1.001f ? g.rate - way : to;
			}
			return;
		}
		const float way = u();
		// A loop kept by the engine (DEJAVU, TURING) is not drawn over the one that plays (genInto).
		const bool aside = genAside;
		int to = g.type;
		switch (g.type) {
			case T_RANDOM: to = way < 0.35f ? T_DEJAVU : way < 0.6f ? T_TURING : T_WOGGLE; break;
			case T_SEQ: to = way < 0.3f ? T_GRID : way < 0.5f ? T_MUSE : way < 0.65f ? T_TURING : T_SEQ; break;
			case T_LFO: to = g.rate < 4.5f * kDv && way < 0.5f ? T_FRIENDS : T_LFO; break;
			case T_FREE: to = way < 0.5f ? T_WOGGLE : T_FREE; break;
			default: return;
		}
		if (aside && (to == T_DEJAVU || to == T_TURING))
			to = T_WOGGLE;
		if (to == T_LFO || to == T_FREE) {  // another wave, another start
			static constexpr uint8_t kWaves[4] = {0, 1, 2, 5};
			set.at(s, K_SHAPE) = static_cast<float>(kWaves[static_cast<int>(u() * 4.f) & 3] % kShapes) * kSh;
			set.at(s, K_PHASE) = 0.25f * static_cast<float>(static_cast<int>(u() * 4.f) & 3);
			return;
		}
		if (to == T_SEQ) {  // as long as three, five, twelve or sixteen steps, drawn another way
			static constexpr uint8_t kLens[6] = {3, 5, 6, 12, 16, 16};
			static constexpr uint8_t kKinds[4] = {FI_RHYTHM, FI_WALK, FI_RHYTHM, FI_WAVE};
			set.setSeqLen(s, kLens[static_cast<int>(u() * 6.f) % 6]);
			fillSteps(s, kKinds[static_cast<int>(u() * 4.f) & 3]);
			return;
		}
		const float depth = set.at(s, K_DEPTH), smooth = set.at(s, K_SMOOTH), rate = set.at(s, K_RATE);
		friendLeave(s);
		set.defaultsOf(s);
		set.at(s, K_TYPE) = static_cast<float>(to);
		if (to == T_MUSE || to == T_GRID)
			circuitRoll(s, z);
		else if (to == T_TURING) {
			turEdit[s] = ++turEdits;
			eng.src[s].turingDraw();
			set.at(s, K_SHAPE) = u() < 0.4f ? 0.f : 0.4f * u();
			set.at(s, K_PHASE) = u() < 0.5f ? 6.f / 14.f : u();
		}
		else
			moverRoll(s);
		if (g.type != T_FREE && to != T_FRIENDS)  // the pace of the style
			set.at(s, K_RATE) = rate;
		set.at(s, K_DEPTH) = depth;
		if (to != T_FRIENDS && to != T_WOGGLE)
			set.at(s, K_SMOOTH) = smooth;
	}
	static float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
	bool genAside = false;  // genInto: what is drawn does not play
	/// Before source `s` changes type: when it leads a run of FRIENDS, the next one leads with the same settings.
	void friendLeave(int s) {
		if (set.type(s) != T_FRIENDS || set.friendLead(s) != s || set.friendRun(s) < 2)
			return;
		for (int k : {K_RATE, K_SHAPE, K_SMOOTH, K_PHASE, K_AUX})
			set.at(s + 1, k) = set.at(s, k);
	}
	/// TYPE turned by the hand: AUX (encoder 8) means another thing for each, it starts at 0.
	/// FOLLOW finds the machine it listened to again when TYPE comes back to it.
	float followAux[kSources];  // (lot 29) KICK until the hand chose: IN without a cable gave nothing
	void typeAux(int s, int to) {
		if (set.type(s) == to)
			return;
		if (set.type(s) == T_FOLLOW)
			followAux[s] = set.at(s, K_AUX);
		set.at(s, K_AUX) = to == T_FOLLOW ? followAux[s] : 0.f;
	}
	/// Does source `s` read SEVE > SEVE's RATE (WOGGLE: its draws)? The app's page hides it for the others too.
	bool rated(int s) const {
		const int t = set.type(s);
		return t == T_LFO || t == T_FREE || t == T_WOGGLE || (t == T_FRIENDS && set.friendLead(s) == s);
	}
	/// (circuits) MUSE, SHIFT, GRID drawn from `seed` (dice of their own).
	void circuitRoll(int s, uint32_t seed) {
		uint32_t z = seed | 1u;
		auto u = [&z] {
			z ^= z << 13;
			z ^= z >> 17;
			z ^= z << 5;
			return static_cast<float>(z >> 8) * (1.f / 16777216.f);
		};
		auto division = [&](int lo, int hi) { return static_cast<float>(lo + static_cast<int>(u() * static_cast<float>(hi - lo + 1))) * kDv; };
		set.at(s, K_SMOOTH) = 0.f;
		switch (set.type(s)) {
			case T_MUSE: {
				uint8_t t[muse::kSliders];
				muse::draw(t, u);
				for (int i = 0; i < kSteps; i++)
					set.step(s, i) = museStepOf(t[i]);
				set.at(s, K_RATE) = u() < 0.6f ? kDivTurn16 * kDv : division(6, kDivs - 1);
				set.at(s, K_SHAPE) = 0.f;
				set.at(s, K_PHASE) = u() < 0.5f ? 0.f : static_cast<float>(2 + static_cast<int>(u() * 3.f)) / static_cast<float>(kMuseLoops - 1);
				set.at(s, K_AUX) = u() < 0.8f ? 0.f : MO_BIT * kFollowStep;
				break;
			}
			case T_SHIFT: {
				int from = static_cast<int>(u() * static_cast<float>(kColumns));
				const float rate = division(6, kDivs - 1);
				// (lot 29) One it finds elsewhere at each step: it looks on the beat, where an ENV is still
				// at 0 and a wave of its own speed or faster always at the same place: a held voltage.
				auto good = [&](int k) {
					const int ty = set.type(k);
					return k != s && lively(k) && ty != T_ENV && ty != T_FOLLOW && ((ty != T_LFO && ty != T_FRIENDS) || set.at(k, K_RATE) < rate - 0.5f * kDv);
				};
				for (int k = 0; k < kColumns && !good(from); k++)
					from = (from + 1) % kColumns;
				from = from == s ? (from + 1) % kColumns : from;
				set.at(s, K_PHASE) = comboSourceNorm(from);
				set.at(s, K_RATE) = rate;
				set.at(s, K_SHAPE) = static_cast<float>(1 + static_cast<int>(u() * 5.f)) / static_cast<float>(kStages - 1);
				set.at(s, K_AUX) = 0.f;
				break;
			}
			case T_SLOPE: {  // (lot 6, effets) one side quick, the other slow
				int from = static_cast<int>(u() * static_cast<float>(kColumns));
				from = from == s ? (from + 1) % kColumns : from;
				set.at(s, K_PHASE) = comboSourceNorm(from);
				const float m = u(), slow = 0.5f + 0.35f * u(), quick = u() < 0.5f ? 0.f : 0.4f * u();
				const bool climbs = u() < 0.6f;
				set.at(s, K_AUX) = kFollowStep * static_cast<float>(m < 0.55f ? SL_SLOPE : m < 0.75f ? SL_PEAK : m < 0.9f ? SL_MOVE : SL_GATE);
				set.at(s, K_RATE) = climbs ? slow : quick;
				set.at(s, K_SHAPE) = climbs ? quick : slow;
				break;
			}
			default:
				for (int i = 0; i < kGridSteps; i++)
					set.setStep(s, i, u() * 2.f - 1.f);
				set.at(s, K_RATE) = division(8, kDivs - 1);
				set.at(s, K_SHAPE) = division(3, 9);
				set.at(s, K_PHASE) = u() < 0.65f ? 0.f : u();
				set.at(s, K_AUX) = kFollowStep * static_cast<float>(static_cast<int>(u() * static_cast<float>(kGridPaths)));
				break;
		}
	}
	/// WOGGLE and FRIENDS drawn (the settings of a FRIENDS: those of its run).
	void moverRoll(int s) {
		auto division = [&](int lo, int hi) { return static_cast<float>(lo + static_cast<int>(roll() >> 8) % (hi - lo + 1)) * kDv; };
		if (set.type(s) == T_WOGGLE) {
			set.at(s, K_RATE) = division(3, 10);
			set.at(s, K_SHAPE) = rnd01();
			set.at(s, K_PHASE) = rnd01() < 0.6f ? 0.f : rnd01();
			set.at(s, K_AUX) = kFollowStep * static_cast<float>((roll() >> 8) % 8 < 6 ? (roll() >> 8) % 3 : 3 + (roll() >> 8) % 2);  // a gate one time in four
			set.at(s, K_SMOOTH) = 0.f;
			return;
		}
		if (set.type(s) == T_DEJAVU) {
			dejaDraw(s);
			set.at(s, K_RATE) = division(4, 11);
			const float d = rnd01();  // a loop that lives, locked, or out of order
			set.at(s, K_SHAPE) = d < 0.4f ? 0.25f + 0.2f * rnd01() : d < 0.7f ? 0.5f : 0.55f + 0.3f * rnd01();
			set.at(s, K_PHASE) = rnd01() < 0.6f ? 0.f : rnd01();
			set.at(s, K_AUX) = kFollowStep * static_cast<float>((roll() >> 8) % kDejaPlays);
			set.at(s, K_SMOOTH) = rnd01() < 0.6f ? 0.f : 0.5f * rnd01();
			return;
		}
		s = set.friendLead(s);
		static constexpr uint8_t kPlays[8] = {0, 0, 0, 0, 1 + TR_BAR, 1 + TR_KICK, 1 + kTrigs + 1, kFriendVolley + 1};
		set.at(s, K_RATE) = division(0, 7);
		set.at(s, K_SHAPE) = rnd01() < 0.4f ? 0.f : rnd01();
		// The whole ratios, or anything between.
		const float in = rnd01();
		set.at(s, K_PHASE) = in < 0.5f ? 0.f : (in < 0.7f ? 1.f : rnd01());
		set.at(s, K_SMOOTH) = rnd01() < 0.5f ? 0.f : rnd01();
		set.at(s, K_AUX) = kFollowStep * static_cast<float>(kPlays[(roll() >> 8) % 8]);
	}
	/// A source struck by the hand (its pad, TRIG): DEJAVU draws another loop, which Undo takes back.
	void strike(int s, float amp) {
		if (set.type(s) == T_DEJAVU) {
			keep("TRIG: the loop");
			dejaDraw(s);
		}
		else
			eng.src[s].trigger(amp);
	}
	/// Another loop for a DEJAVU (Undo gives the one of before back).
	void dejaDraw(int s) {
		turEdit[s] = ++turEdits;
		eng.src[s].deja.drawAll([this] { return rnd01(); });
		eng.src[s].deja.gave = -1;
	}
	/// The TYPE of `n` - 1 sources after `s` so that `n` slopes run together; those it leaves go back to LFO.
	void friendSpread(int s, int n) {
		s = set.friendLead(s);
		const int had = set.friendRun(s);
		n = n < 1 ? 1 : (n > JustFriends::kN ? JustFriends::kN : n);
		for (int r = 1; r < JustFriends::kN && s + r < kSources; r++) {
			if (r < n)
				set.at(s + r, K_TYPE) = T_FRIENDS;
			else if (r < had)
				set.at(s + r, K_TYPE) = T_LFO;
		}
	}
	/// (app_seve) COMBO: two different sources among the first `count`, not `s`.
	void comboRoll(int s, int count) {
		auto pick = [&](int not1, int not2) {
			int v = 0;
			do
				v = static_cast<int>(roll() >> 8) % count;
			while (v == not1 || v == not2);
			return v;
		};
		int a = pick(s, -1), c = pick(s, a);
		int how = static_cast<int>((roll() >> 8) % kCombos);
		// (lot 29) HOLD takes A when B rises, A x B is still when either is: a B that hardly moves or
		// never falls (a FOLLOW), an A back at 0 when B asks (an ENV) held one value for minutes.
		auto good = [&](int k) { return lively(k) && (how != CB_HOLD || (set.type(k) != T_FOLLOW && set.type(k) != T_ENV)); };
		if (how == CB_PROD || how == CB_HOLD) {
			for (int k = 0; k < count && (c == s || c == a || !good(c)); k++)
				c = (c + 1) % count;
			for (int k = 0; k < count && (a == s || a == c || !good(a)); k++)
				a = (a + 1) % count;
			if (a == c || a == s || c == s || !good(a) || !good(c)) {  // not two of them: the sum
				a = pick(s, -1);
				c = pick(s, a);
				how = CB_SUM;
			}
		}
		set.at(s, K_RATE) = comboSourceNorm(a);
		set.at(s, K_PHASE) = comboSourceNorm(c);
		set.at(s, K_SHAPE) = static_cast<float>(how) / static_cast<float>(kCombos - 1);
	}
	/// (app_seve) The steps of a SEQ, all at once, over its length.
	void fillSteps(int s, int kind) {
		const int len = set.seqLen(s);
		auto last = [&](int i) { return len > 1 ? static_cast<float>(i) / static_cast<float>(len - 1) : 0.f; };
		if (kind == FI_REVERSE) {
			for (int i = 0; i < len / 2; i++) {
				const float a = set.stepAt(s, i), c = set.stepAt(s, len - 1 - i);
				set.setStep(s, i, c);
				set.setStep(s, len - 1 - i, a);
			}
			return;
		}
		float at = rnd01() * 2.f - 1.f;
		// RHYTHM: as many hits as drawn, spread as evenly as they can be, turned.
		const int hits = len < 2 ? 1 : 1 + static_cast<int>(rnd01() * 0.6f * static_cast<float>(len) + 0.2f * static_cast<float>(len));
		const int turn = static_cast<int>(roll() >> 8) % len;
		const float waves = static_cast<float>(1 << (static_cast<int>(roll() >> 8) % (len >= 16 ? 3 : 2)));
		for (int i = 0; i < len; i++) {
			float v = 0.f;
			switch (kind) {
				case FI_RANDOM: v = rnd01() * 2.f - 1.f; break;
				case FI_UP: v = 2.f * last(i) - 1.f; break;
				case FI_DOWN: v = 1.f - 2.f * last(i); break;
				case FI_WAVE: v = std::sin(6.2831853f * waves * static_cast<float>(i) / static_cast<float>(len)); break;
				case FI_RHYTHM: v = ((i + turn) * hits) % len < hits ? 0.6f + 0.4f * rnd01() : -1.f; break;
				case FI_WALK:
					at += (rnd01() * 2.f - 1.f) * 0.5f;
					at = at > 1.f ? 2.f - at : (at < -1.f ? -2.f - at : at);
					v = at;
					break;
				case FI_INVERT: v = -set.stepAt(s, i); break;
				default: break;
			}
			set.setStep(s, i, v);
		}
	}
	/// (app_seve) The same type, everything else drawn again.
	void rollSource(int s) {
		const int type = set.type(s);
		if (type == T_CURVE) {
			curveRandom(s);
			return;
		}
		keep("SEVE %d dice", s + 1);
		const float way = rnd01();
		auto division = [&](int lo, int hi) { return static_cast<float>(lo + static_cast<int>(roll() >> 8) % (hi - lo + 1)) * kDv; };
		switch (type) {
			case T_LFO:
			case T_FREE:
				set.at(s, K_RATE) = type == T_LFO ? division(0, kDivs - 1) : 0.05f + 0.75f * way;
				set.at(s, K_SHAPE) = static_cast<float>((roll() >> 8) % kShapes) * kSh;
				set.at(s, K_PHASE) = 0.25f * static_cast<float>((roll() >> 8) % 4);
				break;
			case T_ENV:
				set.at(s, K_RATE) = 0.1f + 0.8f * way;
				set.at(s, K_SHAPE) = rnd01() < 0.6f ? 0.2f * rnd01() : rnd01();
				set.at(s, K_PHASE) = static_cast<float>(TR_QUARTER + static_cast<int>(roll() >> 8) % 5) * kTr;
				break;
			case T_RANDOM:
				set.at(s, K_RATE) = division(2, kDivs - 1);
				set.at(s, K_SHAPE) = way;
				set.at(s, K_SMOOTH) = rnd01() < 0.5f ? 0.f : 0.7f * rnd01();
				break;
			case T_FOLLOW:
				set.at(s, K_RATE) = 0.1f + 0.7f * way;
				set.at(s, K_SHAPE) = 0.3f + 0.5f * rnd01();
				break;
			case T_SEQ: {
				static constexpr uint8_t kKinds[] = {FI_RANDOM, FI_RANDOM, FI_RHYTHM, FI_RHYTHM, FI_WALK, FI_WAVE, FI_UP, FI_DOWN};
				fillSteps(s, kKinds[(roll() >> 8) % 8]);
				set.at(s, K_SHAPE) = way < 0.6f ? 0.f : rnd01();
				break;
			}
			case T_TURING:
				turEdit[s] = ++turEdits;
				eng.src[s].turingDraw();
				set.at(s, K_RATE) = division(4, kDivs - 1);
				set.at(s, K_SHAPE) = way < 0.4f ? 0.f : 0.5f * rnd01();
				break;
			case T_COMBO: comboRoll(s, kSources); break;
			case T_WOGGLE:
			case T_DEJAVU:
			case T_FRIENDS: moverRoll(s); break;
			case T_MUSE:
			case T_SHIFT:
			case T_SLOPE:
			case T_GRID: circuitRoll(s, roll()); break;
			default: break;
		}
		dirty = true;
		say("SEVE %d: drawn again", s + 1);
	}
	/// (app_seve) What the page of the app asked, on the audio thread.
	void takeAppAsk(const AppAsk& a) {
		const int s = a.source;
		if (s >= kSources || !std::isfinite(a.x) || !std::isfinite(a.y))
			return;
		switch (a.op) {
			case AP_KNOB: {
				if (a.k >= kKnobs)
					break;
				const float v = Settings::clampKnob(a.k, a.x);
				const int to = set.homeOf(s, a.k);  // (FRIENDS: the first of the run)
				if (v == set.at(to, a.k))
					break;
				keepGesture(1000 + to * 32 + a.k, "knob");
				if (a.k == K_TYPE) {
					friendLeave(s);
					typeAux(s, typeOf(v));
				}
				set.at(to, a.k) = v;
				if (s == sel && a.k == K_TYPE)
					stepPage = 0;
				break;
			}
			case AP_PACE:
				if (a.value < pacesOf(set.type(s))) {
					keepGesture(1000 + s * 32 + 31, "pace");
					set.pace[s] = static_cast<float>(a.value);
				}
				break;
			case AP_LENGTH:
				if (a.value == set.seqLen(s))
					break;
				keepGesture(1000 + s * 32 + 30, "length");
				set.setSeqLen(s, a.value);
				break;
			case AP_STEP:
				if (a.k < kMaxSteps) {
					keepGesture(10000 + s * 64, "steps");  // a whole stroke = one Undo
					set.museSet(s);
					set.setStep(s, a.k, a.x);
				}
				break;
			case AP_PULSES:
				if (a.k < kSteps) {
					keep("pulses %d", a.k + 1);
					set.pulses[s][a.k] = Settings::pulseOf(a.value);
				}
				break;
			case AP_FILL:
				if (a.value < kFills) {
					keep("SEVE %d steps", s + 1);
					fillSteps(s, a.value);
				}
				break;
			case AP_DRAFT:
				if (a.k < kCurvePoints)
					draft[a.k] = CurvePoint{a.x, a.y, a.value};
				break;
			case AP_DRAW:
				if (a.k >= 2 && a.k <= kCurvePoints) {
					keep("SEVE %d drawn", s + 1);
					Curve& c = set.curve[s];
					for (int i = 0; i < a.k; i++) {
						c.x[i] = draft[i].x;
						c.y[i] = draft[i].y;
						c.form[i] = draft[i].form;
					}
					c.n = a.k;
					c.sanitize();
					curveChanged(s);
				}
				break;
			case AP_CROSS:
				if (a.k == 0) {
					if (a.value > kSources || a.value == s + 1)
						break;
					keep("cross");
					set.xFrom[s] = static_cast<float>(a.value);
				}
				else if (a.k <= 2) {
					keepGesture(6000 + s * 4 + a.k, "cross");
					(a.k == 1 ? set.xRate[s] : set.xDepth[s]) = a.x < -1.f ? -1.f : (a.x > 1.f ? 1.f : a.x);
				}
				break;
			case AP_SELECT: selectSource(s); break;
			case AP_ROLL: rollSource(s); break;
			case AP_OTHER: {
				keep("SEVE %d another", s + 1);
				if (moverDrawn(s))
					break;
				const int st = static_cast<int>(roll() >> 8) % kStyles;
				genSource(s, st);
				break;
			}
			case AP_VARY: {
				const bool all = genAll;
				const int was = sel;
				const float amount = mutateAmount;
				genAll = false;
				sel = s;
				if (a.x > 0.f)
					mutateAmount = a.x > 1.f ? 1.f : a.x;
				mutatePress();
				genAll = all;
				sel = was;
				mutateAmount = amount;
				break;
			}
			case AP_CLEAR: {  // its type stays: a flat start
				keep("SEVE %d cleared", s + 1);
				const float type = set.at(s, K_TYPE), rate = set.at(s, K_RATE);
				const int len = set.seqLen(s);
				set.defaultsOf(s);
				set.curve[s].defaults();
				set.at(s, K_TYPE) = type;
				set.at(s, K_RATE) = rate;
				if (typeOf(type) == T_SEQ)
					set.setSeqLen(s, len);
				curveChanged(s);
				break;
			}
			case AP_COPY:
				clip = set;
				clipLoops = loopsNow();
				clipFrom = s;
				say("SEVE %d copied", s + 1);
				break;
			case AP_PASTE:
				if (clipFrom >= 0) {
					keep("SEVE %d pasted", s + 1);
					pasteSource(s);
					curveChanged(s);
					say("SEVE %d pasted on %d", clipFrom + 1, s + 1);
				}
				break;
			case AP_TRIG: strike(s, a.x > 0.f ? a.x : 1.f); break;
			case AP_HOLD: eng.frozen = !eng.frozen; break;
			case AP_SYNC: eng.syncAll(); break;
			case AP_GEN:
			case AP_MUTATE: {
				const bool all = genAll;
				genAll = true;
				if (a.op == AP_GEN) {
					if (a.value < kStyles)
						style = a.value;
					genPress();
				}
				else
					mutatePress();
				genAll = all;
				break;
			}
			case AP_FRIENDS:
				if (set.type(s) == T_FRIENDS) {
					keep("SEVE %d friends", s + 1);
					friendSpread(s, a.value);
				}
				break;
			case AP_STYLE:
				if (a.value < kStyles)
					style = a.value;
				break;
			case AP_ALL: genAll = a.value != 0; break;
			case AP_STORE: autoStore = a.value != 0; break;
			case AP_AMOUNT: mutateAmount = a.x < 0.f ? 0.f : (a.x > 1.f ? 1.f : a.x); break;
			case AP_KEEP: storeScene(a.value); break;
			case AP_UNDO: undoPress(false); break;
			case AP_REDO: undoPress(true); break;
			case AP_END: undo.endGesture(-1); break;
			default: break;
		}
		dirty = true;
	}
	void pasteSource(int s) {
		const int f = clipFrom;
		friendLeave(s);
		std::memcpy(&set.v[pid(s, 0)], &clip.v[pid(f, 0)], kPerSource * sizeof(float));
		for (int k = 0; k < kKnobs; k++)  // (FRIENDS: the settings of its run)
			set.at(s, k) = clip.at(clip.homeOf(f, k), k);
		set.curve[s] = clip.curve[f];
		set.pace[s] = clip.pace[f];
		std::memcpy(set.pulses[s], clip.pulses[f], sizeof(set.pulses[s]));
		std::memcpy(set.more[s], clip.more[f], sizeof(set.more[s]));
		const int type = set.type(s);  // its loop too
		if (type == T_TURING && clipLoops.turPrimed[f]) {
			turEdit[s] = ++turEdits;
			eng.src[s].turReg = clipLoops.turReg[f];
			eng.src[s].turPrimed = true;
		}
		else if (type == T_DEJAVU && clipLoops.deja[f].primed) {
			turEdit[s] = ++turEdits;
			eng.src[s].deja.loop = clipLoops.deja[f];
		}
		set.extra[s] = clip.extra[f];
		const bool self = static_cast<int>(clip.xFrom[f] + 0.5f) == s + 1;  // (never from itself)
		set.xFrom[s] = self ? 0.f : clip.xFrom[f];
		set.xRate[s] = clip.xRate[f];
		set.xDepth[s] = clip.xDepth[f];
	}
	void selectSource(int s) {
		if (s < 0 || s >= kSources)
			return;
		if (s != sel) {
			sel = s;
			stepPage = 0;
			curvePoint = 0;
		}
	}
	int columnBase() const { return sel - sel % kColumns; }  // (app_seve) the first source of the page shown
	int stepPages() const { return (set.stepCount(sel) + kSteps - 1) / kSteps; }
	int stepBase() const {
		const int last = stepPages() - 1;
		return kSteps * (stepPage > last ? last : (stepPage < 0 ? 0 : stepPage));
	}
	bool stepsShown() const { return encPage() == kPageSeq && !curveShown() && !turingShown(); }
	static constexpr int kMuseRows[push::kPadRows] = {0, 3, 4, 5, 7, 9, 13, 23};  // the places of MUSE the pads give
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	// (corr2 surface, S8 / G16) LIBERTE turned where the page shows it (1 % a detent): the next
	// GEN takes it at once; the Instrument adopts it (askLiberty: saved, the same dose as
	// Shift + New + encoder 8) and clears the flag.
	bool libertyTurned = false;
	void libertyTurnHere(int delta) {
		const float v = genLiberty + 0.01f * static_cast<float>(delta);
		genLiberty = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		libertyTurned = true;
	}
	/// (lot 0812F, scenes) The rack's GEN into scene `p` that does not play
	/// (Session, a scene held + Shift + New): the sources GEN draws (all, or
	/// the one chosen) drawn in the style set, on what that scene holds (an
	/// empty one: on what plays); written at once, never played; one entry
	/// of Undo. What plays (and its anchor) is not touched. False: `p` plays.
	Settings intoLive;
	bool genInto(int p) {
		if (p < 0 || p >= kScenes || p == now)
			return false;
		keep("rack GEN > %s", session::sceneTag(p));
		intoLive = set;
		if ((used >> p) & 1u)
			set = scene[p];
		else
			loops[p] = loopsNow();
		drawFrame(style);  // (lot2012 console2)
		genAside = true;
		for (int s = 0; s < kSources; s++)
			if (genAll || s == sel)
				genSource(s, style);
		genAside = false;
		scene[p] = set;
		used |= 1u << p;
		set = intoLive;  // what plays, as it was
		say("GEN %s > %s (not played)", kStyleNames[style], session::sceneTag(p));
		return true;
	}
	void genPress() {
		keep("GEN %s", kStyleNames[style]);
		drawFrame(style);  // (lot2012 console2)
		for (int s = 0; s < kSources; s++)
			if (genAll || s == sel)
				genSource(s, style);
		anchor = set;
		anchored = true;
		dirty = true;
		say("GEN %s > %s", kStyleNames[style], genAll ? "all sources" : "the source chosen");
	}
	void mutatePress() {
		keep("MUTATE");
		if (!anchored) {
			anchor = set;
			anchored = true;
		}
		float a = mutateAmount;
		for (int s = 0; s < kSources; s++) {
			if (!genAll && s != sel)
				continue;
			int type = set.type(s);
			auto nudge = [&](int k, float amt, float lo, float hi) {
				float x = set.at(s, k) + (rnd01() * 2.f - 1.f) * amt * a;
				set.at(s, k) = x < lo ? lo : (x > hi ? hi : x);
			};
			if (type == T_FRIENDS && set.friendLead(s) != s) {  // its first one moves for all
				nudge(K_DEPTH, 0.3f, 0.2f, 1.f);
				continue;
			}
			if (type == T_LFO || type == T_RANDOM || type == T_SEQ || type == T_TURING || (type >= T_WOGGLE && type != T_SLOPE)) {  // (lot 0812H) TURING
				if (rnd01() < a) {  // a division slower or faster
					const float way = rnd01() < 0.5f ? -kDv : kDv, r = set.at(s, K_RATE) + way;
					set.at(s, K_RATE) = r < -0.001f || r > 1.001f ? set.at(s, K_RATE) - way : clamp01(r);  // (lot 29) at an end of the list: the other way (nothing moved)
				}
			}
			else if (type == T_CURVE) {  // (02/12) drawn at its length: only the drawing moves
				set.curve[s].vary([this]() { return rnd01(); }, a, curveCell(s));
				curveChanged(s);
			}
			else if (type == T_COMBO) {  // (app_seve) its two sources stay, how it mixes them may change
				if (rnd01() < a * 0.5f)
					set.at(s, K_SHAPE) = static_cast<float>((roll() >> 8) % kCombos) / static_cast<float>(kCombos - 1);
			}
			else
				nudge(K_RATE, 0.3f, 0.f, 1.f);
			if (type == T_LFO || type == T_FREE) {
				if (rnd01() < a * 0.5f)
					set.at(s, K_SHAPE) = static_cast<float>(static_cast<int>(rnd01() * kShapes) % kShapes) * kSh;
			}
			else if (type == T_MUSE || type == T_SHIFT || type == T_GRID)
				circuitVary(s, type, a);
			else if (type != T_CURVE && type != T_COMBO)
				nudge(K_SHAPE, 0.3f, 0.f, 1.f);
			nudge(K_DEPTH, 0.3f, 0.2f, 1.f);
			nudge(K_SMOOTH, 0.2f, 0.f, 1.f);
			if (type == T_WOGGLE || type == T_FRIENDS || type == T_DEJAVU)
				nudge(K_PHASE, 0.3f, 0.f, 1.f);
			if (type == T_SEQ)
				for (int i = 0; i < kSteps; i++) {
					float x = set.step(s, i) + (rnd01() * 2.f - 1.f) * a;
					set.step(s, i) = x < -1.f ? -1.f : (x > 1.f ? 1.f : x);
				}
			if (type == T_SEQ)  // (app_seve) the steps past the eighth
				for (int i = kSteps; i < set.seqLen(s); i++)
					set.setStep(s, i, set.stepAt(s, i) + (rnd01() * 2.f - 1.f) * a);
		}
		dirty = true;
		say("MUTATE %d%%  Del+New=back", static_cast<int>(mutateAmount * 100.f + 0.5f));
	}
	// (lot 0812C, gestes, E4) New's GEN and MUTATE on the next bar line while
	// the clock runs (stopped: at once), as every machine; New blinks meanwhile.
	core::GenBar genBar;
	void genAsk(bool running) {
		if (genBar.ask(core::GenBar::GEN, style, running))
			say("GEN %s on the bar", kStyleNames[style]);
		else
			genPress();
	}
	void mutateAsk(bool running) {
		if (genBar.ask(core::GenBar::MUTATE, -1, running))
			say("MUTATE on the bar  Undo=cancel");
		else
			mutatePress();
	}
	void genBarLand(core::GenBar::Kind k, int a) {
		if (k == core::GenBar::GEN) {
			if (a >= 0 && a < kStyles)
				style = a;
			genPress();
		}
		else if (k == core::GenBar::MUTATE)
			mutatePress();
	}
	void anchorPress() {
		genBar.cancel();  // (lot 0812C) a GEN waiting fell after the anchor
		if (!anchored) {
			say("ANCHOR: none (GEN makes one)");
			return;
		}
		keep("back to the anchor");
		mousePoint = -1;
		set = anchor;
		dirty = true;
		say("SEVE: back to the anchor");
	}
	/// (circuits) MUTATE: a slider or two of a MUSE, the steps of a GRID, a stage of a SHIFT.
	void circuitVary(int s, int type, float a) {
		if (type == T_GRID) {
			for (int i = 0; i < kGridSteps; i++)
				set.setStep(s, i, set.stepAt(s, i) + (rnd01() * 2.f - 1.f) * a);
			if (rnd01() < 0.5f * a)
				set.at(s, K_AUX) = kFollowStep * static_cast<float>((roll() >> 8) % kGridPaths);
			return;
		}
		if (type == T_SHIFT) {
			if (rnd01() < a)
				set.at(s, K_SHAPE) = static_cast<float>((roll() >> 8) % kStages) / static_cast<float>(kStages - 1);
			return;
		}
		uint8_t t[muse::kSliders];
		muse::draw(t, [this] { return rnd01(); });
		set.museSet(s);
		const int one = static_cast<int>(roll() >> 8) % muse::kSliders;
		for (int i = 0; i < kSteps; i++)
			if (i == one || rnd01() < 0.4f * a)
				set.step(s, i) = museStepOf(t[i]);
	}
	/// DICE: one time in six a WOGGLE, a DEJAVU or a FRIENDS (no style has them).
	bool moverDrawn(int s) {
		const float x = rnd01();
		if (x >= 1.f / 6.f) {
			if (x < 5.f / 6.f)
				return false;
			friendLeave(s);  // (circuits) and one in six a MUSE, a SHIFT, a GRID or a SLOPE
			set.defaultsOf(s);
			set.at(s, K_TYPE) = static_cast<float>(T_MUSE + (roll() >> 8) % 4u);
			circuitRoll(s, roll());
			return true;
		}
		friendLeave(s);
		set.defaultsOf(s);
		set.at(s, K_TYPE) = x < 1.f / 24.f ? T_DEJAVU : x < 1.f / 12.f ? T_WOGGLE : T_FRIENDS;
		moverRoll(s);
		return true;
	}
	void dicePress() {
		if (set.type(sel) == T_CURVE) {  // (02/12) another curve, not another type
			curveRandom(sel);
			return;
		}
		if (set.type(sel) == T_TURING) {  // (lot 0812H, modules) another loop, the settings kept
			keep("DICE: the loop");  // (uifin)
			turEdit[sel] = ++turEdits;
			eng.src[sel].turingDraw();
			say("DICE: SEVE %d = a new loop", sel + 1);
			return;
		}
		if (set.type(sel) == T_DEJAVU) {  // the same
			keep("DICE: the loop");
			dejaDraw(sel);
			say("DICE: SEVE %d = a new loop", sel + 1);
			return;
		}
		keep("DICE");
		if (moverDrawn(sel)) {
			dirty = true;
			say("DICE: SEVE %d = %s", sel + 1, kTypeNames[set.type(sel)]);
			return;
		}
		int st = static_cast<int>(roll() % kStyles);
		genSource(sel, st);
		dirty = true;
		say("DICE: SEVE %d = a %.8s %.8s", sel + 1, kStyleNames[st], kTypeNames[set.type(sel)]);
	}

	// --- the encoders ---
	int encPage() const { return devPage == 0 ? kPageSource : devPage; }
	void turnKnob(int s, int k, int delta, bool fine) {
		s = set.homeOf(s, k);  // (FRIENDS: the first of the run)
		if (set.type(s) == T_CURVE && (k == K_SHAPE || k == K_PHASE || k == K_AUX)) {  // (02/12) no param
			curveSetting(s, k == K_SHAPE ? CE_PLAY : (k == K_PHASE ? CE_TRIG : CE_SYNC), 0, delta);
			return;
		}
		if (k == K_AUX && pacesOf(set.type(s)) > 1) {  // (lot 0812D modfm) PACE (no param)
			const int n = pacesOf(set.type(s));
			const int to = paceOf(set.pace[s]) + (delta > 0 ? 1 : -1);
			if (to < 0 || to >= n)
				return;
			keepGesture(1000 + s * 32 + k, "pace");
			set.pace[s] = static_cast<float>(to);
			dirty = true;
			return;
		}
		if (set.type(s) == T_COMBO && k == K_AUX)
			return;  // "--"
		if (set.type(s) == T_SEQ && k == K_PHASE) {  // (app_seve) LENGTH 1..64
			keepGesture(1000 + s * 32 + k, "knob");
			set.setSeqLen(s, set.seqLen(s) + (delta > 0 ? 1 : -1));
			dirty = true;
			return;
		}
		keepGesture(1000 + s * 32 + k, "knob");
		float v = set.at(s, k);
		int type = set.type(s);
		if (k == K_TYPE) {  // (lot 0812H) the turn: ... SEQ TURING CURVE, CURVE still one back from LFO
			static constexpr uint8_t kTurn[kTypes] = {T_LFO, T_FREE, T_ENV, T_RANDOM, T_FOLLOW, T_SEQ, T_GRID, T_FRIENDS, T_WOGGLE, T_TURING, T_DEJAVU, T_MUSE, T_COMBO, T_SHIFT, T_SLOPE, T_CURVE};
			// Shift: a family further (movements, played, chance, steps, tied, mixed, drawn).
			static constexpr uint8_t kHeads[] = {T_LFO, T_ENV, T_RANDOM, T_SEQ, T_FRIENDS, T_COMBO, T_CURVE};
			int at = 0;
			for (int i = 0; i < kTypes; i++)
				if (kTurn[i] == typeOf(v))
					at = i;
			do
				at = (at + (delta > 0 ? 1 : kTypes - 1)) % kTypes;
			while (fine && std::find(std::begin(kHeads), std::end(kHeads), kTurn[at]) == std::end(kHeads));
			v = static_cast<float>(kTurn[at]);
			friendLeave(s);
			typeAux(s, kTurn[at]);
		}
		else if (k == K_RATE && (type == T_LFO || type == T_RANDOM || type == T_SEQ || type == T_TURING || (type >= T_WOGGLE && type != T_SLOPE)))
			v += (delta > 0 ? 1.f : -1.f) * kDv;
		else if (type >= T_MUSE && k != K_DEPTH && k != K_OFFSET && k != K_SMOOTH && !(type == T_SLOPE && (k == K_RATE || k == K_SHAPE))) {
			if (!circuitTurn(s, k, type, delta, fine, v))
				return;
		}
		else if (k == K_PHASE && type == T_TURING)  // (lot 0812H) LENGTH 2..16
			v += (delta > 0 ? 1.f : -1.f) / (kTuringBits - 2);
		else if (k == K_AUX && (type == T_WOGGLE || type == T_FRIENDS)) {  // OUT; PLAY
			const int n = (type == T_WOGGLE ? static_cast<int>(WO_COUNT) : kFriendPlays) - 1;
			const int i = (type == T_WOGGLE ? woggleIndex(v) : friendPlayOf(v)) + (delta > 0 ? 1 : -1);
			v = static_cast<float>(i < 0 ? 0 : (i > n ? n : i)) * kFollowStep;
		}
		else if (k == K_AUX && type == T_DEJAVU) {  // LOOP; Shift: the next rhythm
			const int i = dejaPlayOf(v) + (delta > 0 ? 1 : -1) * (fine ? kDejaLens : 1);
			if (i < 0 || i >= kDejaPlays)
				return;
			v = static_cast<float>(i) * kFollowStep;
		}
		else if (k == K_AUX && type == T_TURING)  // (lot 0812H) STEPS
			v = static_cast<float>(turingStepIndex(v) + (delta > 0 ? 1 : -1)) * kFollowStep;
		else if (k == K_RATE && type == T_CURVE && !set.curve[s].freeTime)
			v = curveRateOf(curveDivOf(v) + (delta > 0 ? 1 : -1));
		else if (k == K_SHAPE && (type == T_LFO || type == T_FREE))
			v += (delta > 0 ? 1.f : -1.f) * kSh;
		else if (k == K_PHASE && type == T_ENV)
			v += (delta > 0 ? 1.f : -1.f) * kTr;
		else if ((k == K_RATE || k == K_PHASE) && type == T_COMBO) {  // (app_seve) A, B: never itself
			int o = comboSourceOf(v) + (delta > 0 ? 1 : -1);
			if (o == s)
				o += delta > 0 ? 1 : -1;
			if (o < 0 || o >= kSources)
				return;
			v = comboSourceNorm(o);
		}
		else if (k == K_SHAPE && type == T_COMBO)
			v += (delta > 0 ? 1.f : -1.f) / static_cast<float>(kCombos - 1);
		else if (k == K_AUX && type == T_FOLLOW)
			v = static_cast<float>(core::families::turn(kFollowTable.list(), followOf(v), delta, fine)) * kFollowStep;  // (familles)
		else if (k == K_AUX && type == T_ENV) {  // (lot2012 console2) NOTES: --, FORET ... GRAINE
			int i = followOf(v);
			i = i < 2 ? (delta > 0 ? 2 : 0) : i + (delta > 0 ? 1 : -1);
			i = i < 2 ? 0 : (i > kFollowMachines - 1 ? kFollowMachines - 1 : i);
			v = static_cast<float>(i) * kFollowStep;
		}
		else
			v += delta * (fine ? 0.002f : 0.01f) * (Settings::maxOf(k) - Settings::minOf(k));
		set.at(s, k) = Settings::clampKnob(k, v);
		dirty = true;
	}
	/// (circuits) A click of a setting of MUSE, SHIFT, GRID. false: nothing there.
	bool circuitTurn(int s, int k, int type, int delta, bool fine, float& v) const {
		const float way = delta > 0 ? 1.f : -1.f;
		if (k == K_SHAPE)
			v += way * (type == T_MUSE ? 1.f / 30.f : type == T_SHIFT ? 1.f / (kStages - 1) : kDv);
		else if (k == K_PHASE && type == T_MUSE)
			v += way / static_cast<float>(kMuseLoops - 1);
		else if (k == K_PHASE && (type == T_SHIFT || type == T_SLOPE)) {
			int o = comboSourceOf(v) + (delta > 0 ? 1 : -1);
			o += o == s ? (delta > 0 ? 1 : -1) : 0;
			if (o < 0 || o >= kSources)
				return false;
			v = comboSourceNorm(o);
		}
		else if (k == K_PHASE)
			v += way * (fine ? 0.002f : 0.01f) * std::fabs(static_cast<float>(delta));
		else if (k == K_AUX && type != T_SHIFT) {
			const int n = type == T_MUSE ? static_cast<int>(kMuseOuts) : type == T_SLOPE ? static_cast<int>(kSlopes) : static_cast<int>(kGridPaths);
			const int i = (type == T_MUSE ? museOutOf(v) : type == T_SLOPE ? slopeOf(v) : gridPathOf(v)) + (delta > 0 ? 1 : -1);
			v = kFollowStep * static_cast<float>(i < 0 ? 0 : (i >= n ? n - 1 : i));
		}
		else
			return false;
		return true;
	}
	/// Their names and values.
	bool circuitText(int s, int k, int type, float v, char* name, size_t ns, char* value, size_t vs) const {
		if (type == T_SLOPE && (k == K_RATE || k == K_SHAPE)) {  // (lot 6, effets)
			const float sec = slopeSec(v);
			std::snprintf(name, ns, k == K_SHAPE ? "FALL" : slopeOf(set.at(s, K_AUX)) == SL_PEAK ? "HOLD" : "RISE");
			if (sec < 1.f)
				std::snprintf(value, vs, sec <= 0.f ? "at once" : "%dms", static_cast<int>(sec * 1000.f + 0.5f));
			else
				std::snprintf(value, vs, "%.1fs", static_cast<double>(sec));
			return true;
		}
		switch (k) {
			case K_RATE:
				std::snprintf(name, ns, type == T_GRID ? "COLUMNS" : "RATE");
				std::snprintf(value, vs, "%s", kDivNames[divOf(v)]);
				return true;
			case K_SHAPE:
				std::snprintf(name, ns, type == T_MUSE ? "TUNE" : type == T_SHIFT ? "STAGE" : "ROWS");
				if (type == T_GRID)
					std::snprintf(value, vs, "%s", kDivNames[divOf(v)]);
				else
					std::snprintf(value, vs, "%d", type == T_MUSE ? museTuneOf(v) : stageOf(v));
				return true;
			case K_PHASE:
				std::snprintf(name, ns, type == T_MUSE ? "LOOP" : type == T_SHIFT || type == T_SLOPE ? "FROM" : "GLIDE");
				if (type == T_MUSE)
					std::snprintf(value, vs, "%s", kMuseLoopNames[museLoopOf(v)]);
				else if (type == T_SHIFT || type == T_SLOPE)
					std::snprintf(value, vs, comboSourceOf(v) == s ? "--" : "SEVE %d", comboSourceOf(v) + 1);
				else
					std::snprintf(value, vs, "%d%%", static_cast<int>(v * 100.f + 0.5f));
				return true;
			case K_AUX:
				std::snprintf(name, ns, type == T_MUSE ? "OUT" : type == T_SHIFT ? "AUX" : type == T_SLOPE ? "MODE" : "PATH");
				std::snprintf(value, vs, "%s", type == T_MUSE ? kMuseOutNames[museOutOf(v)] : type == T_SHIFT ? "--" : type == T_SLOPE ? kSlopeNames[slopeOf(v)] : kGridPathNames[gridPathOf(v)]);
				return true;
			default: return false;
		}
	}
	/// (lot 0812H) STEPS of a TURING: 0 = free, n = n + 1 levels.
	static int turingStepIndex(float aux) {
		int i = static_cast<int>(aux / kFollowStep + 0.5f);
		return i < 0 ? 0 : (i >= kTuringSteps ? kTuringSteps - 1 : i);
	}
	/// (lot 0812H) SEQ page of a TURING: the loop on the pads, the knobs of SOURCE.
	bool turingShown() const { return encPage() == kPageSeq && set.type(sel) == T_TURING; }
	int liveRef(int slot) const {
		if (const auto* t = liveSet.targetOf(liveTable(), slot))
			return t->ref;
		return slot >= 0 && slot < kColumns ? pid(slot, K_DEPTH) : -1;
	}
	void liveEncoder(int slot, int delta, bool fine) {
		const int ref = liveRef(slot);
		if (ref < 0 || !delta)
			return;
		const int s = ref / kPerSource, k = ref % kPerSource;
		if (k < kKnobs)
			turnKnob(s, k, delta, fine);
		else {
			keepGesture(10000 + s * 64 + k - kKnobs, "step");
			set.museSet(s);
			set.v[ref] = Settings::clampKnob(k, set.v[ref] + delta * (fine ? 0.005f : 0.025f));
			dirty = true;
		}
	}
	int liveColumn(int slot, char* name, size_t ns, char* value, size_t vs) const {
		const int ref = liveRef(slot);
		if (ref < 0)
			return -1;
		const int s = ref / kPerSource, k = ref % kPerSource;
		char label[20];
		if (k < kKnobs)
			knobText(s, k, label, sizeof label, value, vs);
		else {
			std::snprintf(label, sizeof label, "Step%d", k - kKnobs + 1);
			std::snprintf(value, vs, "%+d%%", static_cast<int>(std::lround(100.f * set.v[ref])));
		}
		std::snprintf(name, ns, "%d %.6s", s + 1, label);
		return liveSet.target(slot);
	}
	void takeLiveAsk() {
		int slot, index;
		if (!liveSet.takeAsk(slot, index))
			return;
		keep("LIVE");
		liveSet.applyAsk(slot, index, liveTable());
	}
	void encoder(int enc, int delta, bool fine) {
		int pg = encPage();
		if (liveSet.learning >= 0 && delta && enc >= 0 && enc < kKnobs) {
			if ((pg != kPageSource && pg != kPageSeq) || curveShown()) {
				say("LIVE: turn SOURCE or SEQ");
				return;
			}
			const int ref = pg == kPageSeq && !turingShown() ? stepPid(sel, enc) : pid(sel, enc);
			if (pg == kPageSeq && !turingShown() && stepBase() > 0) {
				say("LIVE: steps 1-8 only");
				return;
			}
			keep("LIVE learn");
			if (liveSet.learnTurn(liveTable(), ref))
				say("LIVE %d learned", liveSet.lastLearned + 1);
			return;
		}
		if (curveShown()) {  // (02/12)
			curveEncoder(enc, delta, fine);
			return;
		}
		if (turingShown()) {
			if (enc >= 0 && enc < kKnobs)
				turnKnob(sel, enc, delta, fine);
			return;
		}
		if (pg == kPageSeq) {
			const int at = stepBase() + enc;  // (app_seve) the eight steps shown
			keepGesture(10000 + sel * 64 + at, "step");
			set.museSet(sel);
			float v = set.stepAt(sel, at) + delta * (fine ? 0.005f : 0.025f);
			if (set.type(sel) == T_MUSE) {  // a place of the slider a click
				const int t = museTapOf(set.stepAt(sel, at)) + (delta > 0 ? 1 : -1);
				v = museStepOf(t < 0 ? 0 : (t >= muse::kTaps ? muse::kTaps - 1 : t));
			}
			set.setStep(sel, at, v);
			dirty = true;
			return;
		}
		if (pg == kPageGen) {
			if (enc == 0)
				style = core::families::styleTurn(kStyleNames, style, delta, fine);  // (familles) by genre, Shift = the next one
			else if (enc == 7) {  // (corr surface, B9 / T3) Mutate on 8, Target on 7, as every GEN page (were 2, 3)
				float v = mutateAmount + delta * (fine ? 0.002f : 0.01f);
				mutateAmount = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}
			else if (enc == 6)
				genAll = delta < 0;
			else if (enc == 5) {  // (corr2 surface, S8) turned here (was only a hint)
				libertyTurnHere(delta);
				if (style == GS_FREE && genLiberty < core::kFreeFloor)  // (lot2012 retourA) FREE: the dose a GEN plays
					say("FREEDOM %d%%  FREE plays %d%%", static_cast<int>(std::lround(genLiberty * 100.f)), static_cast<int>(std::lround(core::kFreeFloor * 100.f)));
				else
					say("FREEDOM %d%%  next GEN", static_cast<int>(std::lround(genLiberty * 100.f)));
			}
			return;
		}
		if (pg == kPageCross) {  // (corr flux F19) SEVE > SEVE
			if (enc == 0) {
				keepGesture(6000 + sel * 4, "cross");
				int f = static_cast<int>(set.xFrom[sel] + 0.5f);
				do
					f = (f + (delta > 0 ? 1 : kSources)) % (kSources + 1);
				while (f == sel + 1);
				set.xFrom[sel] = static_cast<float>(f);
				if (f && set.xRate[sel] == 0.f && set.xDepth[sel] == 0.f)
					say("SEVE %d > %d: turn RATE or DEPTH", f, sel + 1);
			}
			else if (enc == 1 && !rated(sel))
				return;  // "--"
			else if (enc == 1 || enc == 2) {
				keepGesture(6000 + sel * 4 + enc, "cross");
				float& a = enc == 1 ? set.xRate[sel] : set.xDepth[sel];
				float v = a + delta * (fine ? 0.002f : 0.01f);
				a = v < -1.f ? -1.f : (v > 1.f ? 1.f : v);
				if (std::fabs(a) < 1e-4f)
					a = 0.f;
			}
			dirty = true;
			return;
		}
		if (pg == kPageTargets) {
			int idx[kTargetsPerSource];
			int n = targetsOf(sel, idx);
			if (enc >= n || enc >= kTargetsPerSource)
				return;
			keepGesture(3000 + idx[enc], "target");  // (v10)
			Target& t = target[idx[enc]];
			float d = t.t.depth + delta * (fine ? 0.002f : 0.01f);
			t.t.depth = d < -1.f ? -1.f : (d > 1.f ? 1.f : d);
			return;
		}
		if (enc >= 0 && enc < kKnobs)
			turnKnob(sel, enc, delta, fine);
	}
	/// (lot 0812D modfm) A division at a PACE: its name when it has one
	/// (1/32, 1/64, 8 .. 32 BAR...), else the division and the pace.
	static void paceDivText(int div, double pace, char* out, size_t size) {
		static const struct { double ticks; const char* name; } kMore[] = {
		    {3072.0, "32 BAR"}, {1536.0, "16 BAR"}, {768.0, "8 BAR"}, {3.0, "1/32"}, {1.5, "1/64"}, {4.0, "1/16T"}, {2.0, "1/32T"}, {9.0, "1/16D"}, {4.5, "1/32D"}};
		const double t = kDivTicks[div] / pace;
		for (int i = 0; i < kDivs; i++)
			if (std::fabs(kDivTicks[i] - t) < 1e-6) {
				std::snprintf(out, size, "%s", kDivNames[i]);
				return;
			}
		for (const auto& m : kMore)
			if (std::fabs(m.ticks - t) < 1e-6) {
				std::snprintf(out, size, "%s", m.name);
				return;
			}
		std::snprintf(out, size, "%s%s", kDivNames[div], kPaceNames[pace > 3.0 ? 2 : pace > 1.5 ? 1 : pace > 0.375 ? 3 : pace > 0.1875 ? 4 : 5]);
	}
	/// DEJAVU: its knobs. false = as any other source.
	static bool dejaText(int k, float v, char* name, size_t ns, char* value, size_t vs) {
		const int pct = static_cast<int>(v * 100.f + 0.5f);
		switch (k) {
			case K_RATE:
				std::snprintf(name, ns, "RATE");
				std::snprintf(value, vs, "%s", kDivNames[divOf(v)]);
				return true;
			case K_SHAPE:
				std::snprintf(name, ns, "DEJAVU");
				if (DejaVu::odds(v) <= 0.f)
					std::snprintf(value, vs, "LOCKED");
				else
					std::snprintf(value, vs, "%s %d%%", v < 0.5f ? "NEW" : "SHUF", static_cast<int>(100.f * DejaVu::odds(v) + 0.5f));
				return true;
			case K_PHASE:
				std::snprintf(name, ns, "EDGE");
				std::snprintf(value, vs, "%d%%", pct);
				return true;
			case K_AUX:
				std::snprintf(name, ns, "LOOP");
				std::snprintf(value, vs, "%d%s", kDejaLen[dejaPlayOf(v) % kDejaLens], kDejaRhythmNames[dejaPlayOf(v) / kDejaLens]);
				return true;
			default: return false;
		}
	}
	/// WOGGLE and FRIENDS: the knobs that are their own. false = as any other source.
	bool moverText(int s, int k, int type, float v, char* name, size_t ns, char* value, size_t vs) const {
		const bool w = type == T_WOGGLE;
		const int pct = static_cast<int>(v * 100.f + 0.5f);
		switch (k) {
			case K_TYPE:
				if (w)
					return false;
				std::snprintf(name, ns, "Type");
				std::snprintf(value, vs, "FRIEND %d", s - set.friendLead(s) + 1);
				return true;
			case K_RATE:
				std::snprintf(name, ns, "RATE");
				std::snprintf(value, vs, "%s", kDivNames[divOf(v)]);
				return true;
			case K_SHAPE:
				std::snprintf(name, ns, w ? "CHAOS" : "CURVE");
				if (w)
					std::snprintf(value, vs, "%d%%", pct);
				else  // the four shapes it goes through
					std::snprintf(value, vs, "%s %d", v < 0.125f ? "SINE" : v < 0.375f ? "EXP" : v < 0.625f ? "LINE" : v < 0.875f ? "LOG" : "SQUARE", pct);
				return true;
			case K_SMOOTH:
				if (w)
					return false;
				std::snprintf(name, ns, "RAMP");
				std::snprintf(value, vs, "%d:%d", static_cast<int>(friendRamp(v) * 100.f + 0.5f), 100 - static_cast<int>(friendRamp(v) * 100.f + 0.5f));
				return true;
			case K_PHASE:
				if (w) {
					std::snprintf(name, ns, "EGO");
					std::snprintf(value, vs, "%d%%", pct);
				}
				else {  // this one's own speed against the first (the first: the last one's)
					const int r = s - set.friendLead(s);
					std::snprintf(name, ns, "INTONE");
					std::snprintf(value, vs, r ? "x%.2f" : "6N x%.2f", static_cast<double>(JustFriends::ratio(r ? r : 5, friendIntone(v))));
				}
				return true;
			case K_AUX:
				std::snprintf(name, ns, w ? "OUT" : "PLAY");
				std::snprintf(value, vs, "%s", w ? kWoggleOuts[kWoggleOf[woggleIndex(v)]] : kFriendPlayNames[friendPlayOf(v)]);
				return true;
			default: return false;
		}
	}
	/// The name and the value of encoder `enc` of the source page for source `s`.
	void knobText(int s, int k, char* name, size_t ns, char* value, size_t vs) const {
		name[0] = value[0] = 0;
		int type = set.type(s);
		float v = set.at(set.homeOf(s, k), k);
		if (type >= T_MUSE && circuitText(s, k, type, v, name, ns, value, vs))
			return;
		if (type == T_DEJAVU ? dejaText(k, v, name, ns, value, vs) : (type == T_WOGGLE || type == T_FRIENDS) && moverText(s, k, type, v, name, ns, value, vs))
			return;
		switch (k) {
			case K_TYPE:
				std::snprintf(name, ns, "Type");
				std::snprintf(value, vs, "%s", kTypeNames[type]);
				break;
			case K_RATE:
				if (type == T_COMBO) {  // (app_seve)
					std::snprintf(name, ns, "A");
					std::snprintf(value, vs, comboSourceOf(v) == s ? "--" : "SEVE %d", comboSourceOf(v) + 1);
					break;
				}
				std::snprintf(name, ns, type == T_ENV ? "DECAY" : (type == T_FOLLOW ? "RELEASE" : "RATE"));
				if ((type == T_LFO || type == T_RANDOM || type == T_SEQ) && paceOf(set.pace[s]))
					paceDivText(divOf(v), set.paceFactor(s), value, vs);  // (lot 0812D modfm) PACE
				else if (type == T_LFO || type == T_RANDOM || type == T_SEQ || type == T_TURING)
					std::snprintf(value, vs, "%s", kDivNames[divOf(v)]);
				else if (type == T_FREE && paceOf(set.pace[s])) {  // (lot 0812D modfm) x10
					const double hz = static_cast<double>(freeHz(v)) * set.paceFactor(s);
					std::snprintf(value, vs, hz < 10.0 ? "%.2fHz" : hz < 100.0 ? "%.1fHz" : "%.0fHz", hz);
				}
				else if (type == T_FREE)
					std::snprintf(value, vs, "%.2fHz", static_cast<double>(freeHz(v)));
				else if (type == T_CURVE && !set.curve[s].freeTime)
					std::snprintf(value, vs, "%s", kCurveDivNames[curveDivOf(v)]);
				else {
					float sec = type == T_CURVE ? curveFreeSec(v) : (type == T_ENV ? decaySec(v) : releaseSec(v));
					if (sec < 1.f)
						std::snprintf(value, vs, "%dms", static_cast<int>(sec * 1000.f + 0.5f));
					else
						std::snprintf(value, vs, "%.1fs", static_cast<double>(sec));
				}
				break;
			case K_SHAPE:
				if (type == T_LFO || type == T_FREE) {
					std::snprintf(name, ns, "Shape");
					std::snprintf(value, vs, "%s", kShapeNames[shapeOf(v)]);
				}
				else if (type == T_ENV) {
					std::snprintf(name, ns, "ATTACK");
					float sec = attackSec(v);
					if (sec < 1.f)
						std::snprintf(value, vs, "%dms", static_cast<int>(sec * 1000.f + 0.5f));
					else
						std::snprintf(value, vs, "%.1fs", static_cast<double>(sec));
				}
				else if (type == T_TURING) {  // (lot 0812H) 0 = the loop frozen
					std::snprintf(name, ns, "CHANCE");
					if (v <= 0.f)
						std::snprintf(value, vs, "LOCK");
					else
						std::snprintf(value, vs, "%d%%", static_cast<int>(v * 100.f + 0.5f));
				}
				else if (type == T_COMBO) {  // (app_seve)
					std::snprintf(name, ns, "HOW");
					std::snprintf(value, vs, "%s", kComboNames[comboOf(v)]);
				}
				else if (type == T_CURVE) {  // (02/12) ONCE: it ends on END, and stays there
					std::snprintf(name, ns, "PLAY");
					std::snprintf(value, vs, "%s", set.curve[s].once ? "ONCE>END" : "LOOP");
				}
				else {
					std::snprintf(name, ns, type == T_RANDOM ? "JUMP" : (type == T_FOLLOW ? "GAIN" : "GLIDE"));
					std::snprintf(value, vs, "%d%%", static_cast<int>(v * 100.f + 0.5f));
				}
				break;
			case K_DEPTH:
				std::snprintf(name, ns, "DEPTH");
				std::snprintf(value, vs, "%d%%", static_cast<int>(v * 100.f + 0.5f));
				break;
			case K_OFFSET:
				std::snprintf(name, ns, "Offset");
				std::snprintf(value, vs, "%+d%%", static_cast<int>(v * 100.f + (v < 0.f ? -0.5f : 0.5f)));
				break;
			case K_SMOOTH:
				std::snprintf(name, ns, "Smooth");
				if (smoothSec(v) <= 0.f)
					std::snprintf(value, vs, "off");
				else if (smoothSec(v) < 1.f)
					std::snprintf(value, vs, "%dms", static_cast<int>(smoothSec(v) * 1000.f + 0.5f));
				else
					std::snprintf(value, vs, "%.1fs", static_cast<double>(smoothSec(v)));
				break;
			case K_PHASE:
				if (type == T_ENV) {
					std::snprintf(name, ns, "TRIG");
					std::snprintf(value, vs, "%s", kTrigNames[trigOf(v)]);
				}
				else if (type == T_CURVE) {
					std::snprintf(name, ns, "TRIG");
					std::snprintf(value, vs, "%s", set.curve[s].once ? kTrigNames[set.curve[s].trig] : "--");
				}
				else if (type == T_SEQ) {
					std::snprintf(name, ns, "LENGTH");
					std::snprintf(value, vs, "%d", set.seqLen(s));
				}
				else if (type == T_COMBO) {  // (app_seve)
					std::snprintf(name, ns, "B");
					std::snprintf(value, vs, comboSourceOf(v) == s ? "--" : "SEVE %d", comboSourceOf(v) + 1);
				}
				else if (type == T_TURING) {  // (lot 0812H)
					std::snprintf(name, ns, "LENGTH");
					std::snprintf(value, vs, "%d", turingLenOf(v));
				}
				else if (type == T_LFO || type == T_FREE) {
					std::snprintf(name, ns, "Phase");
					std::snprintf(value, vs, "%d deg", static_cast<int>(v * 360.f + 0.5f));
				}
				else {  // (v10) RANDOM, FOLLOW: nothing there, said "--" (it was left blank)
					std::snprintf(name, ns, "Phase");
					std::snprintf(value, vs, "--");
				}
				break;
			case K_AUX:
				if (type == T_FOLLOW) {
					std::snprintf(name, ns, "%s", kFollowTable.list().name(followOf(v)));  // (familles) its group
					std::snprintf(value, vs, "%s", kFollowNames[followOf(v)]);
				}
				else if (type == T_TURING) {  // (lot 0812H) the value on steps
					std::snprintf(name, ns, "STEPS");
					int n = turingLevelsOf(v);
					if (n)
						std::snprintf(value, vs, "%d", n);
					else
						std::snprintf(value, vs, "free");
				}
				else if (type == T_ENV) {  // (lot2012 console2) the notes of a machine start it too
					std::snprintf(name, ns, "NOTES");
					const int nm = envNoteMachine(v);
					std::snprintf(value, vs, "%s", nm >= 0 ? kFollowNames[nm + 2] : "--");
				}
				else if (type == T_CURVE) {
					std::snprintf(name, ns, "SYNC");
					std::snprintf(value, vs, set.curve[s].freeTime ? "FREE" : "TEMPO");
				}
				else if (pacesOf(type) > 1) {  // (lot 0812D modfm) PACE
					std::snprintf(name, ns, "Pace");
					std::snprintf(value, vs, "%s", type == T_FREE ? (paceOf(set.pace[s]) ? "x10" : "x1") : kPaceNames[paceOf(set.pace[s])]);
				}
				else {
					std::snprintf(name, ns, "AUX");
					std::snprintf(value, vs, "--");
				}
				break;
		}
	}
	void encoderText(int enc, char* name, size_t ns, char* value, size_t vs) const {
		name[0] = value[0] = 0;
		int pg = encPage();
		if (curveShown()) {  // (02/12)
			curveText(enc, name, ns, value, vs);
			return;
		}
		if (turingShown()) {  // (lot 0812H)
			if (enc < kKnobs)
				knobText(sel, enc, name, ns, value, vs);
			return;
		}
		if (pg == kPageSeq) {
			const int at = stepBase() + enc;  // (app_seve)
			if (set.type(sel) == T_MUSE) {
				static const char* const kSlider[muse::kSliders] = {"Note A", "Note B", "Note C", "Note D", "Theme W", "Theme X", "Theme Y", "Theme Z"};
				std::snprintf(name, ns, "%s", kSlider[enc & 7]);
				std::snprintf(value, vs, "%s", muse::kTapNames[museTapOf(set.shownStep(sel, at))]);
				return;
			}
			std::snprintf(name, ns, "Step %d", at + 1);
			const int n = set.pulsesAt(sel, at);  // (lot 0812H) PULSES shown when more than one
			if (n > 1)
				std::snprintf(value, vs, "%+d%% x%d", static_cast<int>(set.stepAt(sel, at) * 100.f), n);
			else
				std::snprintf(value, vs, "%+d%%", static_cast<int>(set.stepAt(sel, at) * 100.f));
			return;
		}
		if (pg == kPageGen) {
			if (enc == 0) {
				std::snprintf(name, ns, "%s", core::words::kStyle);
				std::snprintf(value, vs, "%s", kStyleNames[style]);
			}
			else if (enc == 7) {  // (corr surface, B9) Mutate 8, Target 7
				std::snprintf(name, ns, "%s", core::words::kMutate);
				std::snprintf(value, vs, "%d%%", static_cast<int>(mutateAmount * 100.f + 0.5f));
			}
			else if (enc == 6) {
				std::snprintf(name, ns, "%s", core::words::kTarget);
				std::snprintf(value, vs, genAll ? "ALL" : "CHOSEN");
			}
			else if (enc == 5) {  // (corr surface, B9) LIBERTE read here (set by Shift + New + enc 8)
				std::snprintf(name, ns, "%s", core::words::kLiberte);
				core::fmtValue(core::FMT_PCT, core::libertyDose(genLiberty, style == GS_FREE), value, vs);  // (lot2012 retourA) the dose played
			}
			return;
		}
		if (pg == kPageCross) {  // (corr flux F19)
			const int f = static_cast<int>(set.xFrom[sel] + 0.5f);
			if (enc == 0) {
				std::snprintf(name, ns, "From");
				if (f)
					std::snprintf(value, vs, "SEVE %d", f);
				else
					std::snprintf(value, vs, "OFF");
			}
			else if (enc == 1 || enc == 2) {
				// (corr2 surface, S15) how far the other SEVE moves this one's RATE / DEPTH (not
				// the RATE / DEPTH of SOURCE: the same names on two pages read as one setting)
				std::snprintf(name, ns, enc == 1 ? "Rate Md" : "DepthMd");
				if (enc == 1 && !rated(sel))
					std::snprintf(value, vs, "--");
				else
					std::snprintf(value, vs, "%+d%%", static_cast<int>(std::lround((enc == 1 ? set.xRate[sel] : set.xDepth[sel]) * 100.f)));
			}
			return;
		}
		if (pg == kPageTargets) {
			int idx[kTargetsPerSource];
			int n = targetsOf(sel, idx);
			if (enc < n && enc < kTargetsPerSource) {
				std::snprintf(name, ns, "%.8s", target[idx[enc]].name);
				std::snprintf(value, vs, "%+d%%", static_cast<int>(target[idx[enc]].t.depth * 100.f));
			}
			else if (enc == 0 && n == 0) {
				std::snprintf(name, ns, "none");
				std::snprintf(value, vs, "LEARN");
			}
			return;
		}
		if (enc < kKnobs)
			knobText(sel, enc, name, ns, value, vs);
	}

	// --- the device pages ---
	void devicePage(int q) {
		if ((q == 0xFF || q == 0xFE) && heldTop >= 0) {
			learnToggle(heldTop);  // a source's top pad held + Device = its LEARN
			heldTopUsed = true;
			return;
		}
		if (q == 0xFF || q == 0xFE) {
			if (nav.open()) {
				int t = kTabs.tabOf(nav.shown), sub = kTabs.subOf(nav.shown);
				q = kTabs.page(t, (sub + (q == 0xFE ? kTabs.pages[t] - 1 : 1)) % kTabs.pages[t]);
			}
			else
				q = nav.reopen(kTabs);
		}
		else if (q == 0xFD)
			q = 0;
		if (!q && liveSet.learning >= 0) {
			say("LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
		}
		nav.show(kTabs, q);
		devPage = nav.shown;
	}
	void openPage(int p) {
		nav.show(kTabs, devPage == p ? 0 : p);
		devPage = nav.shown;
	}

	// --- the events ---
	void releaseAll() {
		duplicateHeld = false;
		heldTop = -1;
		heldScene = -1;
		deleteHeld = false;
		newHeld = false;
	}
	void onEvent(const PushEvent& e, const Ctx& c) {
		using T = PushEvent::Type;
		switch (e.type) {
			case T::Button:
				buttonEvent(e, c);
				break;
			case T::PadDown: {
				int col = e.col, row = e.row;
				if (newHeld && (row == 0 || (row == 2 && !curveShown() && genPager.styleAtRow3(col, kStyles) >= 0))) {  // (v4 balayage) New held + a pad of row 1 = GEN in that style  // (lot 1212 styles) row 3: the page after
					newUsed = true;
					int st = row == 2 ? genPager.styleAtRow3(col, kStyles) : genPager.styleAt(col, kStyles);
					if (st >= 0) {
						style = st;
						genAsk(c.running);  // (lot 0812C, gestes, E4) on the bar
					}
					return;
				}
				if (curveShown()) {  // (02/12)
					if (newHeld) {
						newUsed = true;
						curveNewPad(row, col);
					}
					else
						curvePad(row, col, c.shift);
					return;
				}
				if (newHeld)
					newUsed = true;  // (lot 0812C, gestes, E7) New held + another pad: the pad's gesture, no MUTATE at New's release
				if (turingShown()) {  // (lot 0812H) the loop's 16 bits on rows 8-7: a tap flips one
					if (row >= push::kPadRows - 2) {
						int bit = (push::kPadRows - 1 - row) * 8 + col;
						keep("TURING bit %d", bit + 1);  // (uifin)
						turEdit[sel] = ++turEdits;
						eng.src[sel].turPrimed = true;
						eng.src[sel].turReg = static_cast<uint16_t>(eng.src[sel].turReg ^ (1u << bit));
						say("TURING %d: bit %d %s", sel + 1, bit + 1, (eng.src[sel].turReg >> bit) & 1u ? "on" : "off");
					}
					return;
				}
				if (encPage() == kPageSeq && c.shift) {  // (lot 0812H) Shift + pad = PULSES of the step (row 1 = 1 ... row 8 = 8)
					if (set.type(sel) != T_SEQ) {
						say("PULSES: a SEQ only");
						return;
					}
					if (stepBase() > 0) {
						say("PULSES: steps 1-8 only");
						return;
					}
					keep("pulses %d", col + 1);
					set.pulses[sel][col] = Settings::pulseOf(row + 1);
					dirty = true;
					say("STEP %d: %d pulse%s", col + 1, row + 1, row ? "s" : "");
					return;
				}
				if (encPage() == kPageSeq) {  // a column a step, a row a value
					keep("step %d", stepBase() + col + 1);
					if (set.type(sel) == T_MUSE) {  // eight of the forty places
						set.museSet(sel);
						set.setStep(sel, col, museStepOf(kMuseRows[row]));
						say("%s", muse::kTapNames[kMuseRows[row]]);
					}
					else
						set.setStep(sel, stepBase() + col, static_cast<float>(row) / 3.5f - 1.f);
					dirty = true;
					return;
				}
				col += columnBase();  // (app_seve) the eight sources shown
				if (row == push::kPadRows - 1) {
					if (deleteHeld) {  // Delete + top pad: the source's own targets cleared (the routes stay on the machines)
						clearTargetsAsk = col;
						return;
					}
					selectSource(col);
					heldTop = col;
					heldTopUsed = false;
					say("SEVE %d: %s", col + 1, kTypeNames[set.type(col)]);
					return;
				}
				selectSource(col);
				if (set.type(col) == T_ENV || set.type(col) == T_WOGGLE || set.type(col) == T_FRIENDS || set.type(col) == T_DEJAVU || (set.type(col) == T_CURVE && set.curve[col].once)) {
					strike(col, static_cast<float>(e.value) / 127.f);
					return;
				}
				break;
			}
			case T::PadUp:
				if (e.row == push::kPadRows - 1 && heldTop >= 0 && e.col == heldTop % kColumns)
					heldTop = -1;
				break;
			case T::Encoder: {
				int enc = static_cast<int>(e.encoder);
				if (enc >= 0 && enc < push::kEncoders && e.delta != 0)
					encoder(enc, e.delta, c.shift);
				break;
			}
			case T::EncoderTouch:
				if (!e.down)
					undo.endGesture(-1);
				break;
			case T::LowerButton:
				if (!e.down)
					return;
				if (nav.open() && e.index != L_LEARN) {
					if (nav.press(kTabs, e.index))
						devPage = nav.shown;
					return;
				}
				lowerPress(e.index, c);
				break;
			case T::SceneButton: {
				int p = session::buttonPattern(e.index);
				if (e.down) {
					if (duplicateHeld) {
						copyScene(p);
						return;
					}
					if (deleteHeld) {
						clearScene(p);
						return;
					}
					heldScene = p;
					heldSceneFor = 0.f;
					heldSceneStored = false;
				}
				else if (heldScene >= 0) {
					if (!heldSceneStored)
						askScene(heldScene, c.shift, c);
					heldScene = -1;
				}
				break;
			}
			default:
				break;
		}
	}
	int clearTargetsAsk = -1;  // the module removes that source's own targets (Delete + its top pad)
	void lowerPress(int i, const Ctx& c) {
		(void) c;
		switch (i) {
			case L_LEARN: learnToggle(sel); break;
			case L_TARGETS: openPage(kPageTargets); break;
			case L_SEQ: openPage(kPageSeq); break;
			case L_FREEZE:
				eng.frozen = !eng.frozen;
				say(eng.frozen ? "HOLD: the sources hold" : "HOLD off");
				break;
			case L_SYNC:
				eng.syncAll();
				say("SYNC: all from their start");
				break;
			case L_DICE: dicePress(); break;
			case L_TRIG:
				switch (set.type(sel)) {
					case T_RANDOM: case T_FOLLOW: case T_COMBO: case T_SHIFT: case T_SLOPE: case T_TURING:
						say("SEVE %d: nothing to trigger", sel + 1);
						break;
					case T_LFO: case T_FREE: case T_SEQ: case T_GRID: case T_MUSE:
						eng.src[sel].restart();
						say("TRIG: SEVE %d from its start", sel + 1);
						break;
					default:
						if (set.type(sel) == T_CURVE && !set.curve[sel].once) {  // in LOOP
							eng.src[sel].restart();
							say("TRIG: SEVE %d from its start", sel + 1);
							break;
						}
						strike(sel, 1.f);
						say("TRIG: SEVE %d", sel + 1);
						break;
				}
				break;
			case L_AUTOST:
				autoStore = !autoStore;
				say(autoStore ? "AUTO STORE on" : "AUTO STORE off");
				break;
		}
	}
	void buttonEvent(const PushEvent& e, const Ctx& c) {
		switch (e.button) {
			case Button::Duplicate: duplicateHeld = e.down; break;
			case Button::Delete: deleteHeld = e.down; break;
			case Button::Undo:
				if (e.down)
					undoPress(c.shift);
				break;
			case Button::New:
				// (v4 balayage) on the release, so that New held + a pad of row 1
				// (GEN in that style) and New held + Left / Right (the page) can
				// come first; Delete + New stays at once.
				if (e.down) {
					if (deleteHeld) {
						anchorPress();
						newHeld = false;
						return;
					}
					newHeld = true;
					newUsed = false;
					newShift = c.shift;
					genPager.reset();
					return;
				}
				if (!newHeld)
					return;
				newHeld = false;
				if (newUsed)
					return;
				if (newShift || c.shift)
					genAsk(c.running);  // (lot 0812C, gestes, E4) on the bar
				else
					mutateAsk(c.running);
				break;
			case Button::Left:
			case Button::Right:
				if (e.down && newHeld) {  // (v4 balayage) the page of styles
					newUsed = true;
					genPager.turn(e.button == Button::Right ? 1 : -1, kStyles);
					char msg[40];
					genPager.say(msg, sizeof(msg), kStyles, [](int i) { return kStyleNames[i]; });
					say("%s", msg);
				}
				else if (e.down && curveShown()) {  // (02/12) the whole, its halves
					curveView = core::arrowPage(e.button, c.shift, curveView, kCurveViews);
					static const char* const kSay[kCurveViews] = {"the whole curve", "its first half", "its second half"};
					say("CURVE: %s", kSay[curveView]);
				}
				else if (e.down && stepsShown() && stepPages() > 1) {  // (app_seve) the eight steps before / after
					stepPage = core::arrowPage(e.button, c.shift, stepBase() / kSteps, stepPages());
					say("STEPS %d-%d of %d", stepBase() + 1, stepBase() + kSteps, set.stepCount(sel));
				}
				break;
			case Button::In:
			case Button::Out:
				if (e.down) {  // (02/12) the source before / after, as the layers of the other machines
					int to = sel + (e.button == Button::Out ? 1 : -1) * (c.shift ? kColumns : 1);  // (app_seve) Shift: the eight before / after
					if (to >= 0 && to < kSources) {
						selectSource(to);
						say("SEVE %d: %s", sel + 1, kTypeNames[set.type(sel)]);
					}
				}
				break;
			case Button::Note:
			case Button::Clip:
			case Button::Track:
				if (e.down) {
					devicePage(0);
					if (learning >= 0) {
						say("SEVE %d LEARN off", learning + 1);
						learning = -1;
					}
				}
				break;
			default:
				break;
		}
	}

	// --- drawing ---
	void render(core::Canvas& cv, const Ctx& c) const {
		(void) c;
		char ed[16], where[16], badges[24];
		std::snprintf(ed, sizeof(ed), "S%d %s", sel + 1, kTypeNames[set.type(sel)]);
		bool curve = curveShown();
		if (curve)
			std::snprintf(where, sizeof(where), "%s", kCurveViewNames[curveView]);
		else if (devPage > 0)
			kTabs.title(devPage, where, sizeof(where));
		else if (now >= 0)
			std::snprintf(where, sizeof(where), "SC %s", session::sceneTag(now));
		else
			std::snprintf(where, sizeof(where), "NOTE");
		std::snprintf(badges, sizeof(badges), "%s%s%s", learning >= 0 ? "LEARN" : "", eng.frozen ? " FRZ" : "", autoStore ? "" : " NOAS");
		core::header(cv, "SEVE", ed, where, badges);
		char right[40];
		if (learning >= 0)
			std::snprintf(right, sizeof(right), "LEARN %d: turn a control", learning + 1);
		else if (encPage() == kPageTargets)
			std::snprintf(right, sizeof(right), "%s", routeText[0] ? routeText : "routes: none");
		else if (encPage() == kPageCross) {  // (corr flux F19)
			const int f = set.crossOf(sel);
			if (f >= 0 && rated(sel))
				std::snprintf(right, sizeof(right), "S%d moves S%d: rate x%.2f", f + 1, sel + 1, eng.src[sel].xRateMul);
			else if (f >= 0)
				std::snprintf(right, sizeof(right), "S%d moves S%d", f + 1, sel + 1);
			else
				std::snprintf(right, sizeof(right), "S%d: another SEVE moves it", sel + 1);
		}
		else if (curve)
			curveLine(right, sizeof(right));
		else
			std::snprintf(right, sizeof(right), "S%d %+.2f  %d+%d targets", sel + 1, static_cast<double>(eng.shown[sel]), routeCount[sel],
			              targetsOf(sel));
		core::fenceFit(right, sizeof(right), 34);  // (corr2 surface, S14) no word on the slot ("tar|gets")
		cv.setBlock(0, 2, right);
		cv.setBlock(0, 3, std::strlen(right) > 17 ? right + 17 : "");
		for (int e = 0; e < push::kEncoders; e++) {
			char n[16], v[16];
			encoderText(e, n, sizeof(n), v, sizeof(v));
			cv.setColumn(1, e, n);
			cv.setColumn(2, e, v);
		}
		if (devPage > 0) {
			core::drawTabs(cv, kTabs, devPage);
			core::tabsLine(cv, kTabs, devPage);
			if (curve)
				core::pageArrows(cv, curveView, kCurveViews);
			else if (stepsShown())
				core::pageArrows(cv, stepBase() / kSteps, stepPages());  // (app_seve)
			cv.setLower(L_LEARN, ButtonColor::Red, learning >= 0 ? Led::Blink : Led::Dim);  // LEARN stays
		}
		else {
			core::rowLine(cv, kLowerNames);
			if (set.type(sel) == T_CURVE)
				cv.setBottomColumn(L_SEQ, kTypeNames[T_CURVE]);  // SEQ opens its drawing
			for (int i = 0; i < kLowers; i++) {
				bool on = (i == L_LEARN && learning >= 0) || (i == L_FREEZE && eng.frozen) || (i == L_AUTOST && autoStore);
				ButtonColor col = i == L_LEARN ? ButtonColor::Red : (i == L_FREEZE ? ButtonColor::Amber : ButtonColor::Yellow);
				cv.setLower(i, col, i == L_LEARN && learning >= 0 ? Led::Blink : (on ? Led::Full : Led::Dim));
			}
		}
		// The pads.
		if (curve)
			curveRender(cv, c.shift);
		else if (turingShown()) {  // (lot 0812H) the loop: rows 8-7 its 16 bits (the LENGTH first bright), white = the byte out
			const Source& src = eng.src[sel];
			int len = turingLenOf(set.at(sel, K_PHASE));
			for (int row = 0; row < push::kPadRows; row++)
				for (int col = 0; col < push::kPadCols; col++) {
					PushColor p = PushColor::Off;
					if (row >= push::kPadRows - 2) {
						int bit = (push::kPadRows - 1 - row) * 8 + col;
						bool on = (src.turReg >> bit) & 1u;
						p = bit < len ? (on ? PushColor::Orchid : PushColor::OrchidDark) : (on ? PushColor::Grey : PushColor::Off);
					}
					cv.setPad(row, col, p);
				}
			// the output on row 1: a bar from the left
			float u = (eng.shown[sel] + 1.f) * 0.5f;
			for (int col = 0; col < push::kPadCols; col++)
				cv.setPad(0, col, u * 8.f > col + 0.25f ? PushColor::White : PushColor::Off);
		}
		else if (encPage() == kPageSeq) {
			const int len = set.stepCount(sel), first = stepBase();  // (app_seve)
			int playing = set.type(sel) == T_MUSE ? -1 : static_cast<int>(eng.src[sel].seqPos);
			for (int col = 0; col < push::kPadCols; col++) {
				float v = set.shownStep(sel, first + col);
				int level = static_cast<int>((v + 1.f) * 3.5f + 0.5f);
				const bool places = set.type(sel) == T_MUSE;
				if (places) {  // the row whose place is the nearest: a bar from the bottom up to it
					const int tap = museTapOf(v);
					level = 0;
					for (int row = 1; row < push::kPadRows; row++)
						if (std::abs(kMuseRows[row] - tap) < std::abs(kMuseRows[level] - tap))
							level = row;
				}
				for (int row = 0; row < push::kPadRows; row++) {
					PushColor hue = first + col >= len ? PushColor::DarkGrey : (first + col == playing ? PushColor::White : PushColor::Yellow);
					bool lit = places ? row <= level : (v >= 0.f) ? (row >= 4 && row <= level) || row == level : (row <= 3 && row >= level);
					cv.setPad(row, col, lit ? hue : PushColor::Off);
				}
			}
		}
		else {
			for (int col = 0; col < push::kPadCols; col++) {
				const int src = columnBase() + col;  // (app_seve) 1-8 or 9-16
				int type = set.type(src);
				PushColor hue = typeHue(type);
				bool l = learning == src;
				if (l)
					cv.setPad(push::kPadRows - 1, col, PushColor::Red, PadAnim::BlinkBeat, hue);
				else
					cv.setPad(push::kPadRows - 1, col, src == sel ? push::light(hue) : push::dim(hue));
				// The meter: 7 pads, the middle one = 0 (unipolar types fill from the bottom).
				float v = eng.shown[src];
				bool uni = set.oneWay(src);
				for (int row = 0; row < push::kPadRows - 1; row++) {
					bool lit;
					if (uni)
						lit = v > static_cast<float>(row) / 7.f + 0.02f;
					else {
						float centre = 3.f;
						float at = 3.f + v * 3.f;
						lit = row == 3 || (at >= centre ? (row > 3 && row <= at + 0.5f) : (row < 3 && row >= at - 0.5f));
					}
					cv.setPad(row, col, lit ? (row == 3 && !uni ? push::dim(hue) : hue) : PushColor::Off);
				}
			}
		}
		// The scene buttons: SEVE's scenes of the rack's page shown.
		for (int b = 0; b < push::kSceneButtons; b++) {
			int p = session::buttonPattern(b);
			if (p == now)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (p == queued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else
				cv.setScene(b, ButtonColor::Yellow, (used >> p) & 1u ? Led::Dim : Led::Off);
		}
		cv.setButton(Button::In, sel > 0 ? Led::Dim : Led::Off);  // (02/12) the source before / after
		cv.setButton(Button::Out, sel < kSources - 1 ? Led::Dim : Led::Off);
		cv.setButton(Button::New, newHeld ? Led::Full : genBar.waiting() ? Led::Blink : Led::Dim);  // (lot 0812C) blinks while a GEN / MUTATE waits
		if (newHeld) {  // (v4 balayage) the styles of the page on row 1, the arrows turn it
			if (!curve) {  // (02/12) their names over the pads, so that a pad is chosen by sight
				char page[24];
				std::snprintf(page, sizeof(page), "GEN %d/%d: pad of row 1", genPager.page + 1, core::StylePager::pages(kStyles));
				cv.setLine(1, page);
			}
			for (int col = 0; col < push::kPadCols; col++) {
				int st = genPager.styleAt(col, kStyles);
				if (!curve)
					cv.setColumn(2, col, st < 0 ? "" : kStyleNames[st]);
				PushColor pc = genPager.page == 0 ? PushColor::Spring : PushColor::Orange;
				cv.setPad(0, col, st < 0 ? PushColor::Off : (st == style ? PushColor::White : pc));
				const int s3 = curve ? -1 : genPager.styleAtRow3(col, kStyles);  // (lot 1212 styles) row 3: the page after
				if (s3 >= 0) {
					cv.setPad(2, col, s3 == style ? PushColor::White : PushColor::Orange);
					cv.setColumn(3, col, kStyleNames[s3]);
				}
				if (curve) {  // (02/12) row 2: the shapes, RANDOM, VARY; row 3 pad 1: LINE
					cv.setPad(1, col, col < CS_LINE ? PushColor::Sky : PushColor::Magenta);
					for (int row = 2; row < push::kPadRows; row++)
						cv.setPad(row, col, row == 2 && col == 0 ? PushColor::SkyDim : PushColor::Off);
					cv.setColumn(2, col, kCurvePadNames[col]);
				}
			}
			if (curve)
				cv.setLine(1, "ROW 1 = GEN     ROW 2 = the names below     ROW 3 PAD 1 = LINE");
			// (02/12) the common arrows: Core forwards Left / Right only then (pages 2 and 3 were out of reach)
			core::pageArrows(cv, genPager.page, core::StylePager::pages(kStyles));
		}
		cv.setButton(Button::Undo, undo.canUndo() ? Led::Dim : Led::Off);
		cv.setButton(Button::Delete, Led::Dim);
	}
	/// (02/12) The right half of line 1: what it gives, where it reads.
	void curveLine(char* out, size_t size) const {
		const Curve& c = set.curve[sel];
		const Source& src = eng.src[sel];
		double v = static_cast<double>(eng.shown[sel]);
		if (c.once && !src.curveOn)
			std::snprintf(out, size, "%+.2f  rests on END %+d%%", v, percent(c.y[c.n - 1]));
		else
			std::snprintf(out, size, "%+.2f  %s at %d%%", v, c.once ? "ONCE>END" : "LOOP", static_cast<int>(src.curveShown * 100.f));
	}
	/// The drawing: the line in the dim colour, the points bright, the one
	/// chosen white, where it reads green. Shift held: END on the last column.
	void curveRender(core::Canvas& cv, bool shift) const {
		const Curve& c = set.curve[sel];
		const Source& src = eng.src[sel];
		const PushColor hue = typeHue(T_CURVE);
		float w = curveViewW(curveView) / push::kPadCols;
		int chosen = curveChosen();
		for (int col = 0; col < push::kPadCols; col++) {
			float x0 = curveViewX(curveView) + w * static_cast<float>(col);
			bool end = shift && col == push::kPadCols - 1;
			bool reads = (!c.once || src.curveOn) && src.curveShown >= x0 && src.curveShown < x0 + w;
			int line = curveRow(c.at(x0 + 0.5f * w));
			for (int row = 0; row < push::kPadRows; row++) {
				PushColor p = PushColor::Off;
				if (end)
					p = row == curveRow(c.y[c.n - 1]) ? PushColor::White : PushColor::Off;
				else {
					if (row == line)
						p = push::dim(hue);
					if (reads && row == curveRow(c.at(src.curveShown)))
						p = PushColor::Green;
					for (int i = 0; i < c.n - 1; i++)
						if (c.x[i] >= x0 && c.x[i] < x0 + w && row == curveRow(c.y[i])) {
							if (p != PushColor::White && !(reads && p == PushColor::Green))
								p = push::light(hue);
							if (i == chosen)
								p = PushColor::White;
						}
				}
				cv.setPad(row, col, p);
			}
		}
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		if (devPage == 0)
			for (int i = 0; i < kLowers; i++)
				l.setLower(i, i == L_SEQ && set.type(sel) == T_CURVE ? kTypeNames[T_CURVE] : kLowerNames[i]);
		l.sceneCompact = true;
		if (curveShown()) {  // (02/12)
			if (shiftLayer)
				l.setHint("Shift+pad = the value of END   Shift+encoder = fine, off the grid");
			else
				l.setHint("pad=point Shift+pad=END Delete+pad=off Left/Right=zoom enc=point");
			l.setHint2("New held + row 2: PLUCK BOUNCE SWELL STAIRS GATE WOBBLE RANDOM VARY");
			return;
		}
		if (stepsShown() && stepPages() > 1)
			l.setHint("Left/Right = the 8 steps before / after   Shift+pad=PULSES (1-8)");
		else if (shiftLayer)
			l.setHint("Shift+scene=now  Shift+New=GEN %s  Shift+In/Out=9-16", kStyleNames[style]);
		else
			l.setHint("top pad=source (held+Device=LEARN)  pads under=meter, ENV: play it");
		l.setHint2("scene hold=store (empty/playing) New=MUTATE +row1=GEN Del+New=back");
	}
};

}  // namespace pushseve
