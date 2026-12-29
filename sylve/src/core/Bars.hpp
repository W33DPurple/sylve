#pragma once
// (28/12) How long a sequence lasts, in the rack's bars, said beside its steps ("32 steps = 2 bars"):
// "2 bars", "1/2 bar", "1 1/4 bars", "7 bars + 11 steps". Pure C++17, nothing allocated.
#include "Meter.hpp"
#include "Rate.hpp"

#include <cstdint>
#include <cstdio>

namespace core {

struct BarsWord {
	char t[40] = {};
};
/// `steps` steps of `ticks` / `per` ticks each (6 = a sixteenth), the machine at `rate` (core/Rate.hpp).
inline BarsWord barsWord(int steps, int rate = RATE_NORMAL, int ticks = 6, int per = 1) {
	const int r = clampRate(rate);
	const int64_t step = static_cast<int64_t>(ticks < 1 ? 1 : ticks) * kRateDen[r];
	const int64_t bar = static_cast<int64_t>(meter::ticksPerBar()) * kRateNum[r] * (per < 1 ? 1 : per);
	const int64_t all = step * (steps < 0 ? 0 : steps), rest = all % bar;
	const int whole = static_cast<int>(all / bar);
	const char* many = whole > 1 ? "s" : "";
	BarsWord w;
	if (rest == 0)
		std::snprintf(w.t, sizeof(w.t), "%d bar%s", whole, many);
	else if (rest * 4 % bar == 0) {
		static const char* const kQuarter[4] = {"", "1/4", "1/2", "3/4"};
		if (whole)
			std::snprintf(w.t, sizeof(w.t), "%d %s bars", whole, kQuarter[rest * 4 / bar]);
		else
			std::snprintf(w.t, sizeof(w.t), "%s bar", kQuarter[rest * 4 / bar]);
	}
	else if (whole && rest % step == 0)
		std::snprintf(w.t, sizeof(w.t), "%d bar%s + %d step%s", whole, many, static_cast<int>(rest / step), rest / step > 1 ? "s" : "");
	else if (whole)
		std::snprintf(w.t, sizeof(w.t), "over %d bar%s", whole, many);
	else
		std::snprintf(w.t, sizeof(w.t), "under a bar");
	return w;
}

}  // namespace core
