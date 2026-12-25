#pragma once
// WAVE 3 (2026-11-05), zone SCENES: the master WITHOUT Push RECOLTE, for
// RECOLTE's source "MASTER-RECOLTE" (machines/recolte/Sources.hpp). A capture
// from MASTER takes RECOLTE's own loops back (it dubs itself); this one does
// not. Rack-free (tests/test_scenes_v3.cpp).
//
//   Push Core, frame f   the sum of its channels except the ones RECOLTE feeds
//                        (cabled or not), with the returns and the shared reverb
//                        and echo, times the Master level: the same place as
//                        MASTER (before ORAGE / ECORCE), but before the master
//                        bus's glue and saturation (off by default) too.
//   RECOLTE, frame f     reads frame f - 1 (core::AudioLink, one sample late).
// What RECOLTE sends to the shared reverb / echo (its sends) is still in their
// returns: a quiet tail, said in the README. No Core: nothing (RECOLTE then
// falls back to MASTER, which says NO SIGNAL as before).
#include "Shared.hpp"
#include <atomic>

namespace core {

/// The one of the rack (one plugin, one table).
inline AudioLink& masterMinus() {
	static AudioLink m;
	return m;
}
/// What a loop taken from the master loses on its way back: it was taken after the faders and goes
/// through RECOLTE's own and the master's again (75 % = -5 dB). Core writes 1 / (the two), 1 to 4.
inline std::atomic<float>& masterMinusMake() {
	static std::atomic<float> g{1.f};
	return g;
}

}  // namespace core
