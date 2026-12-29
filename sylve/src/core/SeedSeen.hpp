#pragma once
// (lot 25) A seed given back by hand on Session (core/SeedLaw.hpp) is one of before: a machine whose
// draws changed gives what that seed gave then. But a seed this machine drew itself since it was made
// comes back as it was just heard. Audio thread, nothing allocated.
#include "SeedLaw.hpp"

namespace core {

struct SeedSeen {
	uint32_t last[16] = {};
	int at = 0;
	/// The rack's GEN hands `seed` to the machine `id`. True: one of before, its old law.
	bool back(uint32_t seed, int64_t id) {
		if (!seed)
			return false;
		for (uint32_t s : last)
			if (s == seed)
				return false;
		if (seedlaw::givenBack(seed, id))
			return true;
		last[at] = seed;
		at = (at + 1) % 16;
		return false;
	}
};

}  // namespace core
