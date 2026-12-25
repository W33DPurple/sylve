#pragma once
// (corr2 melodie, M2, U35, 14/12) A seed given back by hand on Session (Shift + New held +
// encoders 1-4, PushCore.cpp rackGenScene: rackSeedPin_) is a seed of before: the
// machines whose draw law is versioned (CANOPEE: pushcanopee::styleEngine) draw it by
// their first law, the sound it gave before. Core writes the seed given back (0: the
// GEN drew its own); a machine compares it with the seed it received (the rack's seed
// and its module id, core::rackgen::machineSeed). Pure C++17, any thread.
#include <atomic>
#include <cstdint>
#include "RackGen.hpp"

namespace core {
namespace seedlaw {

inline std::atomic<uint32_t>& lastGivenBack() {
	static std::atomic<uint32_t> s{0};
	return s;
}
/// Core: the rack's GEN of now used `seed`, given back by hand (`byHand`) or drawn.
inline void rackGen(uint32_t seed, bool byHand) { lastGivenBack().store(byHand ? seed : 0u, std::memory_order_relaxed); }
/// A machine: `machineSeed` (what it received) comes from a seed given back by hand.
inline bool givenBack(uint32_t machineSeed, int64_t id) {
	const uint32_t s = lastGivenBack().load(std::memory_order_relaxed);
	return s != 0u && core::rackgen::machineSeed(s, id) == machineSeed;
}

}  // namespace seedlaw
}  // namespace core
