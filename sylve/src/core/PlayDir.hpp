#pragma once
// (2026-11-19, reanalyse 4, manques) DIRECTION: the order a machine reads its
// steps in, the same four on every machine that has steps and had no
// direction of its own (FORET, CANOPEE, CHANT; RACINE has its REVERSE on its
// play page, ROSEE its DIR in the STEPS brain). Pure C++17, no state, nothing
// allocated (tests/test_playdir.cpp).
//
//   Double held + button 1-4 of the lower row   FORWARD, REVERSE, PENDULUM, RANDOM
//   (Double held + a scene button is the RATE, core/Rate.hpp: the clock of
//   the machine; the lower row next to it, the order of its steps.)
//
// The direction is a map from the count of steps played since the pattern
// started (`k`, 0, 1, 2...) to the step read (0..len-1). It has no state:
// the sequencer asks it at any time for any step (FORET decides a step ahead
// for its micro-timing: the same k gives the same step). RANDOM is a hash of
// k: the same pass plays the same random order again, and two steps decided
// twice agree. PENDULUM plays both ends once (1 2 3 4 3 2 1 2 ...).
#include <cstdint>

namespace core {

enum PlayDir : int { DIR_FORWARD = 0, DIR_REVERSE, DIR_PENDULUM, DIR_RANDOM, kPlayDirs };
constexpr const char* kPlayDirNames[kPlayDirs] = {"FORWARD", "REVERSE", "PENDULUM", "RANDOM"};
constexpr const char* kPlayDirShort[kPlayDirs] = {"FWD", "REV", "PEND", "RAND"};

inline int clampPlayDir(int d) { return d < 0 || d >= kPlayDirs ? DIR_FORWARD : d; }

/// The step read at count `k` (k >= 0) of a pattern of `len` steps.
/// `salt`: what makes two tracks' RANDOM differ (the track, the line).
inline int playDirIndex(int dir, int64_t k, int len, uint32_t salt = 0) {
	if (len <= 1)
		return 0;
	if (k < 0)
		k = 0;
	switch (dir) {
		case DIR_REVERSE: return len - 1 - static_cast<int>(k % len);
		case DIR_PENDULUM: {
			int64_t period = 2 * static_cast<int64_t>(len) - 2;
			int p = static_cast<int>(k % period);
			return p < len ? p : static_cast<int>(period - p);
		}
		case DIR_RANDOM: {
			uint32_t h = static_cast<uint32_t>(k) * 0x9E3779B1u ^ static_cast<uint32_t>(k >> 32) * 0x85EBCA77u ^ salt * 0xC2B2AE3Du;
			h ^= h >> 15;
			h *= 0x2C1B3C6Du;
			h ^= h >> 12;
			h *= 0x297A2D39u;
			h ^= h >> 15;
			return static_cast<int>(h % static_cast<uint32_t>(len));
		}
		default: return static_cast<int>(k % len);
	}
}

}  // namespace core
