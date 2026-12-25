#pragma once
// (2026-12-10) The LEASH of DRIFT, the same rule on CANOPEE and CHANT.
//
// auto-MUTATE in DRIFT varies the line as it is, not its home (the anchor that
// Delete + New brings back): left alone for long it wanders without end. Two
// settings of the machine (not of a scene) hold it:
//
//   Leash       OFF (as before), 25, 40, 50, 65, 80 %. A DRIFT that would put
//               the line further from home than the leash is not kept: a
//               variation of HOME (as ANCHOR does) is drawn instead, and the
//               drift goes on from there. Back near home, never exactly on it.
//   Home every  OFF (as before), 4, 8, 16, 32. After that many DRIFTs, the next
//               one is home EXACTLY (as Delete + New), then the drift starts
//               again. The count starts again on Delete + New, GEN and a line
//               written by the hand (a new home).
//
// The distance to home, 0..100 %, the worse of two parts:
//   steps    the share of the steps (over the longer of the two lengths) whose
//            notes differ from home's (a note added, taken away or moved; a
//            step past a line's length holds nothing);
//   density  how far the number of steps struck moved, relative to home's:
//            |struck now - struck home| / max(struck home, 1), at most 100 %.
//   distance = max(steps, density).
// Home itself = 0 %; the line emptied (home not empty) = 100 %; home empty and
// a line written = 100 %. One rule, two machines: each counts its own steps
// (CANOPEE: the notes of the step; CHANT: the pitch of the note that starts
// there) and hands the four numbers to leashDistance().
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace core {

constexpr int kLeashSteps = 6;
constexpr int kLeashPercent[kLeashSteps] = {0, 25, 40, 50, 65, 80};  // 0 = OFF
constexpr const char* kLeashText = "OFF|25%|40%|50%|65%|80%";
constexpr const char* kLeashNames[kLeashSteps] = {"OFF", "25%", "40%", "50%", "65%", "80%"};
constexpr int kHomeEverySteps = 5;
constexpr int kHomeEvery[kHomeEverySteps] = {0, 4, 8, 16, 32};  // DRIFTs, 0 = OFF
constexpr const char* kHomeEveryText = "OFF|4|8|16|32";
constexpr const char* kHomeEveryNames[kHomeEverySteps] = {"OFF", "4", "8", "16", "32"};
/// How many variations of home a leash tries before it settles for home
/// itself: two at the Mutate, two at half of it, two at a quarter
/// (leashDose), each with its own seed (leashSeed); the first within the
/// leash is kept. None within it (a leash far tighter than the Mutate): home.
constexpr int kLeashTries = 6;

inline int leashIndex(int i) { return i < 0 ? 0 : (i >= kLeashSteps ? kLeashSteps - 1 : i); }
inline int homeEveryIndex(int i) { return i < 0 ? 0 : (i >= kHomeEverySteps ? kHomeEverySteps - 1 : i); }
/// The leash of index `i` as a fraction (0 = OFF).
inline float leashOf(int i) { return static_cast<float>(kLeashPercent[leashIndex(i)]) / 100.f; }
/// The DRIFTs of index `i` before the exact way home (0 = OFF).
inline int homeEveryOf(int i) { return kHomeEvery[homeEveryIndex(i)]; }
/// The patch keeps the values ("driftLeash": 40 = 40 %, "homeEvery": 8 = 8
/// DRIFTs), read back to an index: a value not on the list = OFF.
inline int leashFromPercent(double v) {
	for (int i = 0; i < kLeashSteps; i++)
		if (v > kLeashPercent[i] - 0.5 && v < kLeashPercent[i] + 0.5)
			return i;
	return 0;
}
inline int homeEveryFromCount(double v) {
	for (int i = 0; i < kHomeEverySteps; i++)
		if (v > kHomeEvery[i] - 0.5 && v < kHomeEvery[i] + 0.5)
			return i;
	return 0;
}

/// The distance to home (see above), 0..1: `differ` steps of `steps` differ,
/// `struckHome` / `struckNow` steps hold a note in home / in the line now.
inline float leashDistance(int differ, int steps, int struckHome, int struckNow) {
	float s = steps > 0 ? static_cast<float>(differ) / static_cast<float>(steps) : 0.f;
	if (s > 1.f)
		s = 1.f;
	int dd = struckNow - struckHome;
	if (dd < 0)
		dd = -dd;
	float d = static_cast<float>(dd) / static_cast<float>(struckHome > 1 ? struckHome : 1);
	if (d > 1.f)
		d = 1.f;
	return s > d ? s : d;
}
inline int leashPercent(float distance) { return static_cast<int>(distance * 100.f + 0.5f); }

/// The tries of a leash: try `t` (0..kLeashTries-1) draws a variation of home
/// at this share of the Mutate (1, 1, 1/2, 1/2, 1/4, 1/4) with its own seed.
inline float leashDose(int t) { return t < 2 ? 1.f : (t < 4 ? 0.5f : 0.25f); }
inline uint32_t leashSeed(uint32_t seed, int t) { return seed ^ (0x9E3779B9u * static_cast<uint32_t>(t + 1)); }

/// The messages (34 characters at most): the leash pulled, the way home.
inline void leashSay(char* out, size_t size, float was) { std::snprintf(out, size, "DRIFT %d%% > leash: back near home", leashPercent(was)); }
inline void homeEverySay(char* out, size_t size, int every) { std::snprintf(out, size, "DRIFT: home again (every %d)", every); }

/// The counter of DRIFTs since home (Home every): `due()` = the next one goes
/// home exactly. Not saved, not in the Undo: it starts again with the patch.
struct HomeCount {
	int drifts = 0;
	bool due(int every) const { return every > 0 && drifts >= every; }
	void reset() { drifts = 0; }
	void step() { drifts++; }
};

}  // namespace core
