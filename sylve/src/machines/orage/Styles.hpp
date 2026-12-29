#pragma once
// ORAGE — (2026-11-23, v2 styles melo) THE TRANSITIONS OF A STYLE, written by
// GEN into a slot of Clip. Pure C++17, nothing allocated, no Rack header
// (tests/test_v2_styles_melo.cpp).
//
//   Shift + New held + a pad of row 1   GEN: a transition of style n of the
//                                       page shown, into the slot edited
//                                       (T1-T16, Clip), one entry of Undo
//   Shift + New held + Left / Right     the page of styles (core/StylePages.hpp)
//
// What a style writes is the gesture its music uses at the end of a phrase,
// drawn from the seed (the same seed, the same transition): which effects (two
// to choose from at each move), when they come in (a beat sooner or later),
// how deep, over four or eight bars, the landing (an impact on the downbeat
// after) or not, the strip's ENERGY rising or falling with it:
//   TRIBE      the high-pass opening, the eighths then the sixteenths repeated, a dub echo thrown
//   TEKNO      the low-pass closing and driven, the sixteenths repeated on the last bar
//   HARDTEK    the high-pass, the roll 1/16 then 1/32, crushed, the low end killed on the last beat
//   HARDTECHNO the rumble of the reverb swelling, the kick out (KILL LO) for two bars, noise rising
//   HARDCORE   the fuzz, the pitch rising, the stutter of the last bar, a gap before the drop
//   GOA        the 303 opening of the low-pass, the trance gate, the noise riser, KILL LO before the drop
//   FULL-ON    the high-pass and the pitch rising together, the sixteenths of the last two beats
//   DARKPSY    the scream swelling, the comb, the last bar backwards, a sub drop on the landing
//   FOREST     the comb, glitches here and there, a delay thrown, the thirty-seconds of the last beat
//   HI-TECH    the thirty-seconds of the last bar, the pitch up, glitches, the high-pass
//   PSYCHILL   the dub echo thrown, the wash, the low-pass half closed: a breakdown (energy down)
//   AMBIENT    the freeze, the shimmer and the reverb swelling, no landing
//   DOWNTEMPO  the radio, the delay, half speed on the last bar, the tape stops
//   MENTAL     (lot 0812D) the 303's low-pass opening, the scream swelling, the 32nds of the last beat, KILL LO
//   ACIDCORE   (lot 0812D) driven harder and harder, the pitch rising, the stutter of the last bar, a gap
//   DUB        (lot 1212) the echo thrown and the spring, the high-pass opening, the low end out, no landing
//   TECHNO     (lot 1212) the low-pass slowly opening over eight bars, the reverb's rumble, the kick out, a pump
//   PROG       (lot 1212) the progressive psy: a long low-pass opening, the delay, a soft riser, no pause
//   FREE       (lot 1212) no genre: any effect at each move (LIBERTE 50 % at least)
//   (lot2012 orage2) the genres that fell on DOWNTMPO (FUNK, HIPHOP, IDM, DNB, JAZZ, SWING) or
//   TRIBE (AFRO, HOUSE through TECHNO) have their own, after FREE (a style saved keeps its number):
//   HOUSE      the long high-pass, the delay on the beats, a soft noise rise, a light pump (AFRO, DISCO's neighbour)
//   SWING      the vinyl wow, the eighths repeated (swung with Core), a short tape stop, no landing
//   FUNK       the wah, a delay thrown, the sixteenths of the last beats, a gap before the one
//   HIPHOP     the radio, crushed, the echo thrown, half speed or the tape stop at the end, no landing
//   IDM        glitches and stutters, the sample rate falling, the comb, the last bar backwards
//   JAZZ       no riser: the room growing, the low-pass, a touch of wow, an echo at the end (CLASSIC stays AMBIENT)
//   DNB        the high-pass, the noise rising, the sixteenths then the 32nds, the kick out on the last beat
// The slot is a slot as the hand draws or records it: PLAY, LAND, the curves
// in Clip, MUTATE nothing more (its lanes are edited by hand after).
#include "../../core/StylePages.hpp"
#include "Params.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles)

#include <algorithm>
#include <cstdint>

namespace orage {
namespace styles {

enum Style { TS_TRIBE, TS_TEKNO, TS_HARDTEK, TS_HARDTECHNO, TS_HARDCORE, TS_GOA, TS_FULLON, TS_DARKPSY,
             TS_FOREST, TS_HITECH, TS_PSYCHILL, TS_AMBIENT, TS_DOWNTEMPO,
             TS_MENTAL, TS_ACIDCORE,  // (lot 0812D mental) at the end: a style saved keeps its number
             TS_DUB, TS_TECHNO, TS_PROG, TS_FREE,  // (lot 1212 styles) at the end too
             TS_HOUSE, TS_SWING, TS_FUNK, TS_HIPHOP, TS_IDM, TS_JAZZ, TS_DNB,  // (lot2012 orage2) at the end too
             TS_COUNT };
constexpr const char* kStyleNames[TS_COUNT] = {"TRIBE", "TEKNO", "HARDTEK", "HRDTECHN", "HARDCORE", "GOA", "FULL-ON",
                                               "DARKPSY", "FOREST", "HI-TECH", "PSYCHILL", "AMBIENT", "DOWNTMPO",
                                               "MENTAL", "ACIDCORE", "DUB", "TECHNO", "PROG", "FREE",
                                               "HOUSE", "SWING", "FUNK", "HIPHOP", "IDM", "JAZZ", "DNB"};  // (lot2012 orage2)

/// How a lane moves over its span (sixteenths of the slot, `from` .. `to`).
enum Shape : uint8_t {
	SH_RAMP,   // from `lo` up (or down) to `hi`, then off
	SH_HOLD,   // `hi` all along, then off
	SH_PULSE,  // `hi` one `period` (sixteenths) in two, then off
	SH_KEEP,   // `hi` from `from` to the end of the slot (a riser, a kill before the drop)
};
/// A move: one of two effects (the second: -1 = always the first), its
/// shape, where it lies (fractions of the slot, 0..1), how deep.
struct Move {
	int8_t fx, alt;
	uint8_t shape;
	float from, to;
	float lo, hi;
	uint8_t period;  // SH_PULSE: sixteenths on, as many off
};
constexpr int kMoves = 4;
struct Recipe {
	uint8_t bars[2];   // drawn between the two (4 or 8)
	bool land;         // an impact on the downbeat after it
	float energy0, energy1;  // the strip's ENERGY from .. to (-1: the lane left alone)
	Move move[kMoves];       // fx -1: none
};

inline const Recipe& recipe(int s) {
	static const Recipe k[TS_COUNT] = {
		// TRIBE
		{{4, 8}, true, 0.4f, 0.85f,
		 {{E_HP, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.7f, 0}, {E_RPT8, E_RPT4, SH_HOLD, 0.75f, 0.875f, 0.f, 1.f, 0},
		  {E_RPT16, -1, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}, {E_DUB, E_DELAY, SH_PULSE, 0.5f, 0.75f, 0.f, 0.8f, 4}}},
		// TEKNO
		{{4, 8}, true, 0.5f, 0.9f,
		 {{E_LP, -1, SH_RAMP, 0.f, 0.94f, 0.f, 0.75f, 0}, {E_DRIVE, E_FUZZ, SH_RAMP, 0.25f, 1.f, 0.f, 0.6f, 0},
		  {E_RPT16, E_RPT8, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}, {-1, -1, SH_HOLD, 0.f, 0.f, 0.f, 0.f, 0}}},
		// HARDTEK
		{{4, 4}, true, 0.6f, 1.f,
		 {{E_HP, -1, SH_RAMP, 0.f, 1.f, 0.1f, 0.75f, 0}, {E_RPT16, -1, SH_HOLD, 0.75f, 0.9375f, 0.f, 1.f, 0},
		  {E_RPT32, -1, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}, {E_CRUSH, E_DOWNSMP, SH_RAMP, 0.5f, 1.f, 0.f, 0.7f, 0}}},
		// HARDTECHNO
		{{8, 4}, true, 0.5f, 0.95f,
		 {{E_REVERB, E_WASH, SH_RAMP, 0.f, 1.f, 0.1f, 0.8f, 0}, {E_KILLLO, -1, SH_KEEP, 0.75f, 1.f, 0.f, 1.f, 0},
		  {E_NOISEUP, E_SWEEP, SH_KEEP, 0.5f, 1.f, 0.f, 0.9f, 0}, {E_HP, E_SCREAM, SH_RAMP, 0.5f, 1.f, 0.f, 0.5f, 0}}},
		// HARDCORE
		{{4, 4}, true, 0.6f, 1.f,
		 {{E_FUZZ, E_DRIVE, SH_RAMP, 0.f, 1.f, 0.f, 0.8f, 0}, {E_PITCHUP, E_NOISEUP, SH_KEEP, 0.25f, 1.f, 0.f, 1.f, 0},
		  {E_STUTTER, E_RPT32, SH_HOLD, 0.75f, 0.9375f, 0.f, 1.f, 0}, {E_GAP, E_SILENCE, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// GOA
		{{8, 4}, true, 0.4f, 0.9f,
		 {{E_LP, -1, SH_RAMP, 0.f, 0.875f, 0.8f, 0.1f, 0}, {E_GATER, -1, SH_HOLD, 0.5f, 0.875f, 0.f, 0.85f, 0},
		  {E_NOISEUP, E_SWEEP, SH_KEEP, 0.5f, 1.f, 0.f, 0.9f, 0}, {E_KILLLO, -1, SH_KEEP, 0.875f, 1.f, 0.f, 1.f, 0}}},
		// FULL-ON
		{{4, 8}, true, 0.5f, 0.95f,
		 {{E_HP, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.7f, 0}, {E_PITCHUP, E_NOISEUP, SH_KEEP, 0.f, 1.f, 0.f, 1.f, 0},
		  {E_RPT16, -1, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}, {E_KILLLO, -1, SH_KEEP, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// DARKPSY
		{{4, 8}, true, 0.5f, 0.9f,
		 {{E_SCREAM, E_SMILE, SH_RAMP, 0.f, 0.875f, 0.f, 0.75f, 0}, {E_COMB, E_PHASER, SH_RAMP, 0.25f, 1.f, 0.f, 0.6f, 0},
		  {E_REVERSE, E_HALF, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}, {E_SUBDROP, -1, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// FOREST
		{{4, 8}, true, 0.45f, 0.8f,
		 {{E_COMB, E_VOWEL, SH_RAMP, 0.f, 1.f, 0.f, 0.65f, 0}, {E_GLITCH, -1, SH_PULSE, 0.25f, 0.875f, 0.f, 0.8f, 3},
		  {E_DELAY, E_DUB, SH_HOLD, 0.75f, 0.875f, 0.f, 0.8f, 0}, {E_RPT32, E_RPT16, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// HI-TECH
		{{4, 4}, true, 0.6f, 1.f,
		 {{E_RPT32, -1, SH_HOLD, 0.75f, 1.f, 0.f, 1.f, 0}, {E_PITCHUP, E_NOISEUP, SH_KEEP, 0.25f, 1.f, 0.f, 1.f, 0},
		  {E_GLITCH, E_DOWNSMP, SH_PULSE, 0.f, 0.75f, 0.f, 0.7f, 2}, {E_HP, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.6f, 0}}},
		// PSYCHILL
		{{8, 8}, false, 0.6f, 0.25f,
		 {{E_DUB, E_DELAY, SH_HOLD, 0.f, 0.25f, 0.f, 0.9f, 0}, {E_WASH, E_REVERB, SH_RAMP, 0.f, 1.f, 0.f, 0.7f, 0},
		  {E_LP, E_HP, SH_RAMP, 0.25f, 1.f, 0.f, 0.5f, 0}, {E_PHASER, E_SHIMMER, SH_RAMP, 0.5f, 1.f, 0.f, 0.5f, 0}}},
		// AMBIENT
		{{8, 8}, false, 0.5f, 0.1f,
		 {{E_FREEZE, E_DUB, SH_HOLD, 0.5f, 1.f, 0.f, 0.8f, 0}, {E_SHIMMER, E_PHASER, SH_RAMP, 0.f, 1.f, 0.f, 0.8f, 0},
		  {E_REVERB, E_WASH, SH_RAMP, 0.f, 1.f, 0.2f, 0.9f, 0}, {E_LP, E_HP, SH_RAMP, 0.25f, 1.f, 0.f, 0.4f, 0}}},
		// DOWNTEMPO
		{{4, 8}, false, 0.5f, 0.3f,
		 {{E_RADIO, E_WOW, SH_RAMP, 0.f, 0.875f, 0.f, 0.6f, 0}, {E_DELAY, E_DUB, SH_HOLD, 0.5f, 0.75f, 0.f, 0.8f, 0},
		  {E_HALF, E_RPT8, SH_HOLD, 0.75f, 0.9375f, 0.f, 1.f, 0}, {E_TAPESTOP, E_REVERSE, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// (lot 0812D mental) MENTAL: the acid builds in its filter, then the kick goes for the last beat
		{{8, 4}, true, 0.5f, 1.f,
		 {{E_LP, -1, SH_RAMP, 0.f, 0.9375f, 0.75f, 0.05f, 0}, {E_SCREAM, E_WAH, SH_RAMP, 0.25f, 0.9375f, 0.f, 0.7f, 0},
		  {E_RPT32, E_ROLL, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}, {E_KILLLO, -1, SH_KEEP, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// (lot 0812D mental) ACIDCORE: the drive pushed to the end, the pitch up, the stutter, a gap before the drop
		{{4, 4}, true, 0.7f, 1.f,
		 {{E_DRIVE, E_FUZZ, SH_RAMP, 0.f, 1.f, 0.1f, 0.85f, 0}, {E_PITCHUP, E_NOISEUP, SH_KEEP, 0.5f, 1.f, 0.f, 1.f, 0},
		  {E_STUTTER, E_RPT16, SH_HOLD, 0.75f, 0.9375f, 0.f, 1.f, 0}, {E_GAP, -1, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}}},
		// (lot 1212 styles) DUB: the echo thrown on the off-beats, the spring, the high-pass, the low end out at the end
		{{4, 8}, false, 0.5f, 0.6f,
		 {{E_DUB, E_DELAY, SH_PULSE, 0.25f, 0.875f, 0.f, 0.9f, 2}, {E_SPRING, E_REVERB, SH_RAMP, 0.f, 1.f, 0.1f, 0.75f, 0},
		  {E_HP, E_PHASER, SH_RAMP, 0.5f, 1.f, 0.f, 0.55f, 0}, {E_KILLLO, E_SILENCE, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}}},
		// TECHNO: the low-pass opening over the slot, the rumble of the reverb, the kick out for the last bar, a pump
		{{8, 8}, true, 0.45f, 0.9f,
		 {{E_LP, E_HP, SH_RAMP, 0.f, 1.f, 0.7f, 0.05f, 0}, {E_REVERB, E_ROOM, SH_RAMP, 0.25f, 1.f, 0.f, 0.6f, 0},
		  {E_KILLLO, -1, SH_KEEP, 0.875f, 1.f, 0.f, 1.f, 0}, {E_PUMP, E_PHASER, SH_HOLD, 0.f, 0.875f, 0.f, 0.5f, 0}}},
		// PROG: a long low-pass opening, the delay, a soft riser, no pause before the drop
		{{8, 8}, true, 0.4f, 0.8f,
		 {{E_LP, E_HP, SH_RAMP, 0.f, 1.f, 0.65f, 0.f, 0}, {E_DELAY, E_DUB, SH_RAMP, 0.25f, 1.f, 0.f, 0.5f, 0},
		  {E_SWEEP, E_NOISEUP, SH_KEEP, 0.5f, 1.f, 0.f, 0.6f, 0}, {E_PHASER, E_SHIMMER, SH_RAMP, 0.5f, 1.f, 0.f, 0.4f, 0}}},
		// FREE: four moves of no genre (their effects drawn among all, plan()), the strip rising
		{{4, 8}, true, 0.5f, 0.8f,
		 {{E_LP, E_HP, SH_RAMP, 0.f, 1.f, 0.f, 0.7f, 0}, {E_DELAY, E_REVERB, SH_HOLD, 0.25f, 0.75f, 0.f, 0.8f, 0},
		  {E_RPT16, E_GLITCH, SH_PULSE, 0.5f, 0.875f, 0.f, 0.9f, 3}, {E_NOISEUP, E_GAP, SH_KEEP, 0.75f, 1.f, 0.f, 0.8f, 0}}},
		// (lot2012 orage2) HOUSE: the long high-pass, the delay on the beats, a soft noise rise, a light pump
		{{8, 8}, true, 0.45f, 0.85f,
		 {{E_HP, E_LP, SH_RAMP, 0.f, 1.f, 0.f, 0.6f, 0}, {E_DELAY, E_DUB, SH_PULSE, 0.5f, 0.875f, 0.f, 0.7f, 4},
		  {E_NOISEUP, E_SWEEP, SH_KEEP, 0.5f, 1.f, 0.f, 0.6f, 0}, {E_PUMP, E_PHASER, SH_HOLD, 0.f, 0.875f, 0.f, 0.4f, 0}}},
		// SWING: the vinyl wow, the eighths repeated (they swing with Core), a short tape stop, no landing
		{{4, 8}, false, 0.5f, 0.6f,
		 {{E_WOW, E_RADIO, SH_RAMP, 0.f, 1.f, 0.f, 0.5f, 0}, {E_RPT8, E_RPT16, SH_HOLD, 0.75f, 0.9375f, 0.f, 1.f, 0},
		  {E_TAPESTOP, E_HALF, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}, {E_LP, E_HP, SH_RAMP, 0.25f, 1.f, 0.f, 0.4f, 0}}},
		// FUNK: the wah, a delay thrown, the sixteenths of the last beats, a gap before the one
		{{4, 4}, true, 0.5f, 0.85f,
		 {{E_WAH, E_PHASER, SH_RAMP, 0.f, 1.f, 0.f, 0.7f, 0}, {E_RPT16, E_RPT8, SH_HOLD, 0.875f, 0.9375f, 0.f, 1.f, 0},
		  {E_GAP, E_SILENCE, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}, {E_DELAY, -1, SH_PULSE, 0.25f, 0.75f, 0.f, 0.6f, 4}}},
		// HIPHOP: the radio, crushed, the echo thrown, half speed or the tape stop at the end, no landing
		{{4, 8}, false, 0.5f, 0.5f,
		 {{E_RADIO, E_LP, SH_RAMP, 0.f, 0.875f, 0.f, 0.6f, 0}, {E_CRUSH, E_DOWNSMP, SH_RAMP, 0.25f, 1.f, 0.f, 0.5f, 0},
		  {E_HALF, E_TAPESTOP, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}, {E_DUB, E_DELAY, SH_PULSE, 0.5f, 0.875f, 0.f, 0.7f, 4}}},
		// IDM: glitches and stutters, the sample rate falling, the comb, the last bar backwards
		{{4, 4}, true, 0.5f, 0.8f,
		 {{E_GLITCH, E_STUTTER, SH_PULSE, 0.f, 0.875f, 0.f, 0.85f, 3}, {E_DOWNSMP, E_CRUSH, SH_RAMP, 0.25f, 1.f, 0.f, 0.6f, 0},
		  {E_REVERSE, E_RPT32, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0}, {E_COMB, E_VOWEL, SH_RAMP, 0.f, 1.f, 0.f, 0.5f, 0}}},
		// JAZZ: no riser, the room growing, the low-pass, a touch of wow, an echo at the end
		{{4, 8}, false, 0.5f, 0.35f,
		 {{E_REVERB, E_ROOM, SH_RAMP, 0.f, 1.f, 0.1f, 0.7f, 0}, {E_LP, E_HP, SH_RAMP, 0.25f, 1.f, 0.f, 0.45f, 0},
		  {E_WOW, E_SPRING, SH_RAMP, 0.5f, 1.f, 0.f, 0.3f, 0}, {E_DELAY, E_FREEZE, SH_HOLD, 0.875f, 1.f, 0.f, 0.5f, 0}}},
		// DNB: the high-pass, the noise rising, the sixteenths then the 32nds, the kick out on the last beat
		{{8, 4}, true, 0.5f, 1.f,
		 {{E_HP, E_LP, SH_RAMP, 0.f, 1.f, 0.f, 0.65f, 0}, {E_RPT16, E_RPT32, SH_HOLD, 0.875f, 1.f, 0.f, 1.f, 0},
		  {E_NOISEUP, E_SWEEP, SH_KEEP, 0.5f, 1.f, 0.f, 0.85f, 0}, {E_KILLLO, -1, SH_HOLD, 0.9375f, 1.f, 0.f, 1.f, 0}}},
	};
	return k[s < 0 ? 0 : (s >= TS_COUNT ? TS_COUNT - 1 : s)];
}

struct Dice {
	uint32_t s;
	explicit Dice(uint32_t seed) : s(seed * 2654435761u + 0x7F4A7C15u) {
		if (!s)
			s = 1;
	}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float unit() { return static_cast<float>(next() >> 8) / 16777216.f; }
	int below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
};

/// One move into the slot's lanes: a value a sixteenth (0..255), the lanes
/// of `out` set where the move plays (`steps` sixteenths in the slot).
/// (lot 23) After the moves and the strip: the faster repeats of a run, the pause.
constexpr int kRunLane = kMoves + 1, kRunLanes = 2, kPauseLane = kRunLane + kRunLanes, kPlanLanes = kPauseLane + 1;
struct Plan {
	static constexpr int kMaxSteps = 16 * 16;  // sixteen bars of sixteenths
	int steps = 0;
	int8_t lane[kPlanLanes] = {-1, -1, -1, -1, -1, -1, -1, -1};
	uint8_t v[kPlanLanes][kMaxSteps] = {};
};

/// (lot 2512, machines) The styles a transition may borrow a move from: its neighbours.
inline int cousin(int st, int i) {
	static constexpr int8_t k[TS_COUNT][3] = {
		{TS_TEKNO, TS_MENTAL, TS_HARDTEK}, {TS_TRIBE, TS_HARDTEK, TS_TECHNO}, {TS_TRIBE, TS_HARDCORE, TS_ACIDCORE}, {TS_TECHNO, TS_TEKNO, TS_HARDCORE},
		{TS_HARDTEK, TS_ACIDCORE, TS_DNB}, {TS_FULLON, TS_PROG, TS_FOREST}, {TS_GOA, TS_HITECH, TS_PROG}, {TS_FOREST, TS_HITECH, TS_IDM},
		{TS_DARKPSY, TS_GOA, TS_PSYCHILL}, {TS_DARKPSY, TS_FULLON, TS_IDM}, {TS_DUB, TS_AMBIENT, TS_FOREST}, {TS_PSYCHILL, TS_DUB, TS_JAZZ}, {TS_HIPHOP, TS_DUB, TS_PSYCHILL},
		{TS_ACIDCORE, TS_TRIBE, TS_TEKNO}, {TS_MENTAL, TS_HARDCORE, TS_HARDTEK}, {TS_PSYCHILL, TS_DOWNTEMPO, TS_TECHNO}, {TS_PROG, TS_DUB, TS_HARDTECHNO}, {TS_TECHNO, TS_GOA, TS_HOUSE},
		{TS_IDM, TS_DUB, TS_DNB}, {TS_PROG, TS_FUNK, TS_TECHNO}, {TS_FUNK, TS_HIPHOP, TS_JAZZ}, {TS_HOUSE, TS_SWING, TS_HIPHOP}, {TS_DOWNTEMPO, TS_DUB, TS_SWING},
		{TS_HITECH, TS_DNB, TS_DARKPSY}, {TS_SWING, TS_DOWNTEMPO, TS_AMBIENT}, {TS_IDM, TS_HARDTEK, TS_HIPHOP}};
	return k[st < 0 || st >= TS_COUNT ? 0 : st][i % 3];
}
/// Whether one of the moves of `mv` but `m` already takes effect `fx`.
inline bool taken(const Move* mv, int m, int fx) {
	for (int i = 0; i < kMoves; i++)
		if (i != m && fx >= 0 && (mv[i].fx == fx || mv[i].alt == fx))
			return true;
	return false;
}

/// (lot 23) HOW a move goes there, drawn with it: as it was (a straight line), held back then all at
/// the end, given early, or by steps (a level a beat, or a bar over eight).
enum Curve : uint8_t { CV_LINE, CV_LATE, CV_EARLY, CV_STAIRS };
inline float bent(float x, int curve, int span, int beat) {
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	switch (curve) {
		case CV_LATE: return x * x;
		case CV_EARLY: return x * (2.f - x);
		case CV_STAIRS: {
			int stairs = span / (beat > 0 ? beat : 4);
			while (stairs > 8)
				stairs /= 2;
			if (stairs < 3)
				return x;
			const int at = static_cast<int>(x * static_cast<float>(stairs));
			return static_cast<float>(at >= stairs ? stairs - 1 : at) / static_cast<float>(stairs - 1);
		}
		default: return x;
	}
}
/// Its draw: three straight, two late, one early, two by steps.
constexpr uint8_t kDrawCurve[8] = {CV_LINE, CV_LINE, CV_LINE, CV_LATE, CV_LATE, CV_EARLY, CV_STAIRS, CV_STAIRS};
/// (lot 23) The styles whose drop may be left a breath before it (a short silence, the riser over it).
inline bool breathes(int st) {
	switch (st) {
		case TS_TEKNO: case TS_HARDTEK: case TS_HARDCORE: case TS_GOA: case TS_FULLON: case TS_DARKPSY: case TS_HITECH:
		case TS_MENTAL: case TS_ACIDCORE: case TS_FUNK: case TS_IDM: case TS_DNB: case TS_FREE: return true;
		default: return false;
	}
}

/// GEN: a transition of style `st` from `seed` into `plan` (the bars, the
/// landing too). Deterministic for a seed.
/// (lot 23) Two draws of a style had the same gestures at other depths: the curve of each ramp, the
/// speed of each pulse, a repeat that runs (1/8, 1/16, 1/32) and the breath before the drop are drawn too.
/// (lot 1212 styles) `liberty` (core/Liberty.hpp): 0 = the style's, to the
/// bit; higher, another effect at a move, its place and depth pulled; FREE
/// draws every effect among all and takes at least 50 %.
/// `perBar`, `beat`: the sixteenths of a bar and of a beat of the rack's meter (4/4: as
/// before, to the bit); elsewhere the moves begin and end on its beats.
inline void plan(int st, uint32_t seed, Plan& out, int& bars, bool& land, float liberty = 0.f, int perBar = 16, int beat = 4) {
	if (perBar < 1)
		perBar = 16;
	if (beat < 1 || perBar % beat)  // 7/8: its eighths
		beat = 2;
	const bool square = perBar == 16;
	core::Liberty L(core::libertyDose(liberty, st == TS_FREE), seed ^ 0x0A6Eu);
	const Recipe& r = recipe(st);
	Dice d(seed ^ (static_cast<uint32_t>(st) * 0x9E37u));
	bars = r.bars[d.below(2)];
	land = r.land;
	out = Plan();
	out.steps = bars * perBar < Plan::kMaxSteps ? bars * perBar : Plan::kMaxSteps;
	const int n = out.steps;
	auto onBeat = [&](float at) { return square ? static_cast<int>(at + 0.5f) : static_cast<int>(at / static_cast<float>(beat) + 0.5f) * beat; };
	// (lot 2512, machines) Two draws in five of a style were the same four moves: now one in two
	// borrows one or two of them from a neighbour (dice of its own: the other half is as before).
	Move moves[kMoves];
	for (int m = 0; m < kMoves; m++)
		moves[m] = r.move[m];
	Dice w(seed ^ 0x57A1Cu ^ (static_cast<uint32_t>(st) << 20));
	if (w.below(2) && st != TS_FREE)
		for (int t = 1 + w.below(2); t > 0; t--) {
			const int m = w.below(kMoves);
			const Move& o = recipe(cousin(st, w.below(3))).move[m];
			if (o.fx >= 0 && !taken(moves, m, o.fx) && !taken(moves, m, o.alt))
				moves[m] = o;
		}
	Dice u(seed ^ 0x3D0F5u ^ (static_cast<uint32_t>(st) << 17));  // (lot 23)
	Dice e(seed ^ 0x71C35u ^ (static_cast<uint32_t>(st) << 12));  // (lot 23) the styles without a breath
	bool cut = false;  // the end is a silence already
	for (int m = 0; m < kMoves; m++) {
		const Move& mv = moves[m];
		const int curve = kDrawCurve[u.below(8)], faster = u.below(4), run = u.below(3);  // drawn whether or not the move plays: the next ones stay
		if (mv.fx < 0)
			continue;
		int fx = mv.alt >= 0 && d.below(3) == 0 ? mv.alt : mv.fx;  // the second one time in three
		if (st == TS_FREE)  // (lot 1212 styles) any effect but the cuts in the middle of the slot
			fx = L.below(kEffects - kPerFamily);
		fx = L.pick(fx, kEffects - kPerFamily);  // (lot 1212 styles) LIBERTE: another one (never a cut: a silence of bars)
		// When it comes in: a beat sooner or later (never past the end, never before the start).
		int jitter = mv.from > 0.f && mv.from < 0.9f ? (d.below(3) - 1) * (square ? 4 : beat) : 0;
		// (lot 0812B basse) A riser starts on its bar (the dice drawn as before):
		// a beat off, it rose beside the bar line, and it lands on the slot's end.
		if (familyOf(fx) == F_RISER)
			jitter = 0;
		int a = onBeat(mv.from * static_cast<float>(n)) + jitter;
		int b = onBeat(mv.to * static_cast<float>(n));
		if (!square && b <= a)
			b = a + beat;
		a = a < 0 ? 0 : (a > n - 1 ? n - 1 : a);
		b = b <= a ? a + 1 : (b > n ? n : b);
		float depth = 0.8f + 0.2f * d.unit();
		if (L.on()) {  // (lot 1212 styles) LIBERTE: its place and depth pulled
			a = static_cast<int>(L.pull(static_cast<float>(a), 0.f, static_cast<float>(n - 1)));
			depth = L.pull(depth, 0.3f, 1.f);
			b = b <= a ? a + 1 : (b > n ? n : b);
		}
		// (lot 23) There a ramp that starts from (nearly) nothing comes in at the start, a quarter or half way.
		const int enter = e.below(4);
		if (!breathes(st) && mv.shape == SH_RAMP && mv.from <= 0.f && mv.lo <= 0.2f && enter && enter < 3)
			a = std::min(onBeat(0.25f * static_cast<float>(enter * n)), b - 1);
		out.lane[m] = static_cast<int8_t>(fx);
		cut |= fx == E_GAP || fx == E_SILENCE || fx == E_TAPESTOP || fx == E_HALF || fx == E_REVERSE;
		// (lot 23) A pulse at half its period one time in four, twice as fast over its last third as often.
		const int period = faster == 1 && mv.period > 2 ? mv.period / 2 : (mv.period ? mv.period : 1);
		// (lot 23) A repeat held two beats or more: two times in three it runs, half the span at its
		// rate, then the next ones (1/8, 1/16, 1/32), unless another move plays them.
		int runTo = 0;
		if (mv.shape == SH_HOLD && fx >= E_RPT4 && fx < E_RPT32 && b - a >= 2 * beat && run && out.lane[kRunLane] < 0)
			while (runTo < kRunLanes && fx + runTo < E_RPT32 && !taken(moves, m, fx + runTo + 1) && (b - a) >> (runTo + 1) >= beat / 2 && runTo < run)
				runTo++;
		for (int t = 0; t < runTo; t++)
			out.lane[kRunLane + t] = static_cast<int8_t>(fx + t + 1);
		for (int i = a; i < (mv.shape == SH_KEEP ? n : b); i++) {
			float x = bent(b - a > 1 ? static_cast<float>(i - a) / static_cast<float>(b - a - 1) : 1.f, mv.shape == SH_RAMP ? curve : CV_LINE, b - a, beat);
			float v = 0.f;
			switch (mv.shape) {
				case SH_RAMP: v = mv.lo + (mv.hi - mv.lo) * (x > 1.f ? 1.f : x); break;
				case SH_PULSE: v = ((i - a) / (faster == 2 && period > 1 && 3 * (i - a) >= 2 * (b - a) ? (period + 1) / 2 : period)) % 2 == 0 ? mv.hi : 0.f; break;
				default: v = mv.hi; break;
			}
			v *= mv.shape == SH_RAMP && mv.hi < mv.lo ? 1.f : depth;
			int q = static_cast<int>(v * 255.f + 0.5f);
			int to = m;
			for (int t = 0; t < runTo; t++)  // the second half, the last quarter
				if (b - i <= (b - a) >> (t + 1))
					to = kRunLane + t;
			out.v[to][i] = static_cast<uint8_t>(q < 0 ? 0 : (q > 255 ? 255 : q));
		}
	}
	// (lot 23) The breath: one drop in three, the last eighth or the last beat silent (the riser goes on over it).
	const int breath = u.below(6);
	if (breath < 2 && land && !cut && breathes(st)) {
		out.lane[kPauseLane] = E_SILENCE;
		for (int i = n - (breath ? beat : (beat + 1) / 2); i < n; i++) {
			out.v[kPauseLane][i] = 255;
			for (int l = 0; l < kPauseLane; l++)  // a repeat goes on by itself over a silence: it stops with the rest
				if (out.lane[l] >= 0 && out.lane[l] < kEffects && familyOf(out.lane[l]) == F_REPEAT)
					out.v[l][i] = 0;
		}
	}
	// (lot 23) The styles without a breath have an ending of their own two times in three: a cymbal backwards over
	// two bars, the lows leaving, the sound thrown in a space or held still, for the last bar or the last beats.
	if (!breathes(st) && out.lane[kPauseLane] < 0) {
		static constexpr int8_t kEnd[2][4] = {{E_REVCYM, E_HP, E_WASH, E_FREEZE}, {E_REVCYM, E_HP, E_DUB, E_RPT8}};
		int k = e.below(6);
		const float hold = 0.6f + 0.3f * e.unit();
		auto plays = [&](int fx) {
			for (int l = 0; l < kPlanLanes; l++)
				if (out.lane[l] == fx)
					return true;
			return false;
		};
		for (int tries = 0; k < 4 && tries < 4 && plays(kEnd[land][k]); tries++)
			k = (k + 1) & 3;
		if (k < 4 && !plays(kEnd[land][k])) {
			const int fx = kEnd[land][k], bar = perBar < n ? perBar : n;
			const int from = fx == E_REVCYM ? n - std::min(2 * bar, n) : fx == E_HP ? n - bar : n - std::max(beat, bar / (e.below(2) ? 2 : 4));
			out.lane[kPauseLane] = static_cast<int8_t>(fx);
			for (int i = from; i < n; i++) {
				const float x = fx == E_HP ? static_cast<float>(i - from + 1) / static_cast<float>(n - from) : 1.f;
				out.v[kPauseLane][i] = static_cast<uint8_t>(255.f * hold * x);
			}
		}
	}
	if (r.energy0 >= 0.f) {
		out.lane[kMoves] = static_cast<int8_t>(kEffects);  // the strip (PushOrage.hpp kEnergyLane)
		const int curve = kDrawCurve[u.below(8)];
		for (int i = 0; i < n; i++) {
			float x = bent(n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) : 1.f, curve, n, beat);
			float v = r.energy0 + (r.energy1 - r.energy0) * x;
			out.v[kMoves][i] = static_cast<uint8_t>(static_cast<int>(v * 255.f + 0.5f));
		}
	}
}

/// The four transitions of the rack (1 BUILD, 2 CUT, 3 BREAKDOWN, 4 FADE) as a
/// slot: what ORAGE does by itself on them (PushOrage.hpp driveTransition), to
/// play or to redraw by hand. `perBar`: the sixteenths of a bar.
inline bool model(int kind, int perBar, Plan& out, int& bars, bool& land) {
	static const Move k[4][3] = {
		{{E_NOISEUP, -1, SH_HOLD, 0.f, 1.f, 0.f, 1.f, 0}, {E_PITCHUP, -1, SH_HOLD, 0.f, 1.f, 0.f, 0.7f, 0}, {E_SWEEP, -1, SH_HOLD, 0.f, 1.f, 0.f, 0.85f, 0}},
		{{E_SILENCE, -1, SH_HOLD, 0.f, 1.f, 0.f, 1.f, 0}, {-1, -1, SH_HOLD, 0.f, 0.f, 0.f, 0.f, 0}, {-1, -1, SH_HOLD, 0.f, 0.f, 0.f, 0.f, 0}},
		{{E_DOWNLIFT, -1, SH_HOLD, 0.f, 1.f, 0.f, 1.f, 0}, {E_CLOSE, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.85f, 0}, {E_REVERB, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.6f, 0}},
		{{E_WASH, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.8f, 0}, {E_CLOSE, -1, SH_RAMP, 0.f, 1.f, 0.f, 0.3f, 0}, {-1, -1, SH_HOLD, 0.f, 0.f, 0.f, 0.f, 0}}};
	if (kind < 1 || kind > 4 || perBar < 1)
		return false;
	static const int kBars[4] = {4, 1, 4, 8};
	bars = kBars[kind - 1];
	land = kind < 3;
	out = Plan();
	out.steps = bars * perBar < Plan::kMaxSteps ? bars * perBar : Plan::kMaxSteps;
	const int n = out.steps;
	for (int m = 0; m < 3; m++) {
		const Move& mv = k[kind - 1][m];
		if (mv.fx < 0)
			continue;
		out.lane[m] = mv.fx;
		int a = kind == 2 ? (n > 4 ? n - 4 : 0) : 0;  // CUT: the last beat
		for (int i = a; i < n; i++) {
			float x = n - a > 1 ? static_cast<float>(i - a) / static_cast<float>(n - a - 1) : 1.f;
			float v = mv.shape == SH_RAMP ? mv.lo + (mv.hi - mv.lo) * x : mv.hi;
			out.v[m][i] = static_cast<uint8_t>(static_cast<int>(v * 255.f + 0.5f));
		}
	}
	return true;
}

}  // namespace styles
}  // namespace orage
