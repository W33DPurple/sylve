#pragma once
// (lot 0812C live, ANALYSE_0712 D4 / a_stabilite R7) The load of the rack on
// the Push: he plays on the Push, not on the screen, and never saw Rack's own
// meter. Push Core reads the engine's meter (Rack: the share of the block's
// time its threads used) and each PushRack module's own cost
// (Instrument::cpuShare), and says it on Session, top right:
//   under 70 %   nothing (the line keeps what it shows)
//   70 % and up  "CPU 74% SPORE": the load, and the heaviest module, the one
//                to FREEZE first (Select + Record on it)
//   90 % and up  the same, and once every kSayEvery seconds on any page:
//                "CPU 92%: SPORE heaviest"
// Pure C++17, nothing allocated (tests/test_lot0812c_live_load.cpp).

#include <cstdio>

namespace loadmeter {

constexpr float kWarn = 0.70f;
constexpr float kAlarm = 0.90f;
constexpr double kSayEvery = 8.0;

enum Level { L_OK = 0, L_WARN, L_ALARM };
inline int level(float engine) { return engine >= kAlarm ? L_ALARM : engine >= kWarn ? L_WARN : L_OK; }

/// "CPU 74% SPORE" (a block of the display: 17 characters at most).
inline void blockText(float engine, const char* heaviest, char* out, size_t size) {
	int pc = static_cast<int>(engine * 100.f + 0.5f);
	pc = pc < 0 ? 0 : (pc > 999 ? 999 : pc);
	if (heaviest && heaviest[0])
		std::snprintf(out, size, "CPU %d%% %.8s", pc, heaviest);
	else
		std::snprintf(out, size, "CPU %d%%", pc);
}
/// "CPU 92%: SPORE heaviest" (Guide::say, 34 characters at most).
inline void sayText(float engine, const char* heaviest, char* out, size_t size) {
	int pc = static_cast<int>(engine * 100.f + 0.5f);
	pc = pc < 0 ? 0 : (pc > 999 ? 999 : pc);
	if (heaviest && heaviest[0])
		std::snprintf(out, size, "CPU %d%%: %.10s heaviest", pc, heaviest);
	else
		std::snprintf(out, size, "CPU %d%%: freeze a machine", pc);
}

/// Once each frame: when to say it (the alarm, at most every kSayEvery s).
struct Watch {
	double saidAt = -1e9;
	bool sayNow(float engine, double now) {
		if (level(engine) < L_ALARM || now - saidAt < kSayEvery)
			return false;
		saidAt = now;
		return true;
	}
};

}  // namespace loadmeter
