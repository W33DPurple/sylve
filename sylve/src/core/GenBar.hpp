#pragma once
// (lot 0812C, gestes, E4) GEN and MUTATE on the bar, the common rule (the
// charter, Ultime § 1, "Moment"): on the next bar line when the clock runs,
// at once when it is stopped. For the machines that did them at once (LIANE,
// EPINE, LUCIOLE, SEVE): New asks, the bar lands, the New LED blinks while it
// waits, Undo takes back what waits (nothing else), Stop lands it at once.
// Pure C++17, nothing allocated (tests/test_lot0812c_gestes_bar.cpp).
#include "Shared.hpp"

#include <cstdint>

namespace core {

struct GenBar {
	enum Kind : int8_t { NONE = 0, MUTATE = 1, GEN = 2, DICE = 3 };
	int8_t kind = NONE;
	int16_t arg = -1;  // the style (GEN), the pad / element (MUTATE, DICE), -1 none

	bool waiting() const { return kind != NONE; }
	/// New let go: `k` with `a`. True = it waits for the bar (the clock runs);
	/// false = the machine does it now (nothing waits then).
	bool ask(Kind k, int a, bool running) {
		if (!running) {
			kind = NONE;
			arg = -1;
			return false;
		}
		kind = k;
		arg = static_cast<int16_t>(a);
		return true;
	}
	/// At tick `tick` of Core: true on a bar line with something waiting; `k`
	/// and `a` say what (forgotten here: the machine does it now).
	bool land(int64_t tick, Kind& k, int& a) {
		if (kind == NONE || tick < 0 || !meter::isBarLine(tick))
			return false;
		return take(k, a);
	}
	/// What waits, now (the clock stopped): true when there was something.
	bool take(Kind& k, int& a) {
		if (kind == NONE)
			return false;
		k = static_cast<Kind>(kind);
		a = arg;
		kind = NONE;
		arg = -1;
		return true;
	}
	/// Undo (or Delete + New): what waits goes. True = something went.
	bool cancel() {
		bool w = kind != NONE;
		kind = NONE;
		arg = -1;
		return w;
	}
};

}  // namespace core
