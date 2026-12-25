#pragma once
// (corrjeu) The touch strip as the dose of one setting, RACINE's rule: a finger put down
// away from the value leaves it there, the value follows once the finger reaches it (within
// 3 %, or passing over it) and stays where it is left. The rest position the strip reports
// when the finger leaves is no gesture. Values 0..1. Pure C++17.
#include <cmath>

#include "../push/Push1.hpp"

namespace core {

/// The place the strip reports when the finger leaves it (0.5 from the virtual Push).
inline bool stripAtRest(float v) { return std::fabs(v - 0.5f) <= 1e-4f || std::fabs(v - push::stripValue(8192)) <= 1e-4f; }
struct StripDose {
	static constexpr float kCatch = 0.03f;
	bool touched = false, caught = false;
	float last = -1.f;
	/// The finger down (again: what it holds was moved under it, an Undo).
	void down() {
		touched = true;
		caught = false;
		last = -1.f;
	}
	void up() { touched = caught = false; }
	/// follow(v, now) would move the setting (nothing changed here).
	bool turns(float v, float now) const {
		StripDose d = *this;
		return d.follow(v, now) && v != now;
	}
	/// The finger at `v`, the setting at `now`: true = the setting goes to `v`.
	bool follow(float v, float now) {
		if (!touched || !(v >= 0.f && v <= 1.f) || stripAtRest(v))
			return false;
		if (!caught)
			caught = std::fabs(v - now) <= kCatch || (last >= 0.f && (last - now) * (v - now) <= 0.f);
		last = v;
		return caught;
	}
};

}  // namespace core
