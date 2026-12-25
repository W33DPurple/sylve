#pragma once
// RECOLTE — SCRATCH (reanalysis 3, 2026-11-19; SONS4\MANQUES.md §2.13, left
// out by SONS4): a track's loop handled as a record on a turntable. Pure
// C++17, nothing allocated nor locked on the audio thread.
//
// Where the head is when the scratch starts, the hand catches the record (the
// anchor); then it pushes it forward and pulls it back around that place, so
// that the sound plays faster, slower, backwards, as a record does (its pitch
// follows the speed of the hand), while the crossfader cuts it. The loop
// itself goes on underneath, on the clock: let go, the record is back in
// phase (5 ms of crossfade each way), as after the STUTTER.
//
// Two hands:
//   * the moves (Shift + Repeat held, on the selected track): a gesture of
//     two STUTTER lengths (MACHINE's STUTTER rate: 1/16 = a gesture of an
//     eighth), repeated on the clock while Repeat is held; the scene buttons
//     choose the move:
//       1 BABY      forward, back, the fader open
//       2 CHIRP     the same, the fader shut on each turn
//       3 STAB      a quick push forward, the fader shut for the way back
//       4 TEAR      forward, back in two pulls
//       5 FLARE     the baby's motion, the fader clicked shut twice a way
//       6 TRANSFORM the baby's motion, the fader opened and shut eight times
//       7 SCRIBBLE  the hand tense: a fast tremble around the anchor
//       8 DICE      each gesture one of the seven, drawn
//     let go with Shift down: it stays (Repeat = stop), as the STUTTER;
//   * the platter (Shift + the touch strip): the strip moves the record, a
//     whole strip = four of its gestures' spans, with a little inertia (the
//     weight of the platter); lift the finger: back on the clock.
//
// The span of a gesture: the content of 1.5 gestures at the take's speed
// (est.: a baby scratch pushes a record about 1.5 to 3 times its speed).

#include <cmath>
#include <cstdint>

namespace recolte {

enum ScratchMove { SC_BABY, SC_CHIRP, SC_STAB, SC_TEAR, SC_FLARE, SC_TRANSFORM, SC_SCRIBBLE, SC_DICE, SC_COUNT };
constexpr const char* kScratchNames[SC_COUNT] = {"BABY", "CHIRP", "STAB", "TEAR", "FLARE", "TRANSFORM", "SCRIBBLE", "DICE"};
/// Eight characters at most (the scene buttons' legend).
constexpr const char* kScratchShort[SC_COUNT] = {"BABY", "CHIRP", "STAB", "TEAR", "FLARE", "TRANSFRM", "SCRIBBLE", "DICE"};
constexpr double kScratchSpan = 1.5;       // the span over the gesture's own content
constexpr double kScratchHandSpans = 4.0;  // a whole strip

inline float scratchSmooth(float x) {
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	return x * x * (3.f - 2.f * x);
}

/// Move `m` at the phase `u` (0..1) of its gesture: where the record is (0 =
/// the anchor, 1 = a whole span ahead) and how open the fader is (0..1).
/// Every move starts and ends at the anchor: the gestures follow each other
/// without a jump.
inline void scratchShape(int m, double u, double& pos, float& gate) {
	const double pi = 3.141592653589793;
	u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
	gate = 1.f;
	double baby = 0.5 * (1.0 - std::cos(2.0 * pi * u));
	switch (m) {
		default:
		case SC_BABY: pos = baby; break;
		case SC_CHIRP:
			pos = baby;
			gate = scratchSmooth(static_cast<float>((std::fabs(std::sin(2.0 * pi * u)) - 0.25) / 0.35));
			break;
		case SC_STAB:
			pos = u < 0.25 ? 0.5 * (1.0 - std::cos(pi * u / 0.25)) : 0.5 * (1.0 + std::cos(pi * (u - 0.25) / 0.75));
			gate = 1.f - scratchSmooth(static_cast<float>((u - 0.24) / 0.05));
			break;
		case SC_TEAR:
			pos = u < 0.4 ? 0.5 * (1.0 - std::cos(pi * u / 0.4))
			    : u < 0.7 ? 1.0 - 0.25 * (1.0 - std::cos(pi * (u - 0.4) / 0.3)) : 0.5 - 0.25 * (1.0 - std::cos(pi * (u - 0.7) / 0.3));
			break;
		case SC_FLARE: {
			pos = baby;
			static const double at[4] = {0.18, 0.32, 0.68, 0.82};
			for (double a : at)
				gate = std::fmin(gate, scratchSmooth(static_cast<float>(std::fabs(u - a) / 0.03 - 0.5)));
		} break;
		case SC_TRANSFORM:
			pos = baby;
			gate = std::fmod(u * 8.0, 1.0) < 0.5 ? 1.f : 0.f;  // the fader's own edge is softened by the engine (1 ms)
			break;
		case SC_SCRIBBLE: pos = 0.06 + 0.06 * std::sin(2.0 * pi * 8.0 * u - 0.5 * pi); break;
	}
}

/// The state of the scratch (one track at a time), kept by the engine.
struct Scratch {
	int track = -1;         // the track being scratched, -1 = none
	bool held = false;      // a gesture or the hand asks for it (false: fading back to the clock)
	bool hand = false;      // the platter (the strip), else the moves
	int move = SC_BABY;     // the move asked (SC_DICE: drawn each gesture)
	int now = SC_BABY;      // the move of the gesture playing
	int ticks = 12;         // a gesture, clock ticks
	double anchor = 0.0;    // content frames: where the hand caught the record
	double span = 0.0;      // content frames of a whole span
	double u = 0.0;         // the phase of the gesture
	float mix = 0.f;        // 0 = the clock's head, 1 = the record's
	float gate = 1.f;       // the fader, softened
	double handPos = 0.0, handGoal = 0.0;  // the platter, spans from the anchor
	float handRef = -1.f;   // the strip where the finger landed (-1: not yet)
	uint32_t dice = 0x9E3779B9u;

	bool on() const { return track >= 0; }
	int draw() {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return static_cast<int>(dice % static_cast<uint32_t>(SC_DICE));
	}
	int moveOf() { return move == SC_DICE ? draw() : (move < 0 || move >= SC_COUNT ? SC_BABY : move); }
};

}  // namespace recolte
