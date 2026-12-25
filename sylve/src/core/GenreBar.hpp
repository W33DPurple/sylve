#pragma once
// (corr2 genres, N4 / N5, G38, G39, U31) A PAD OF GENRE LANDS ON THE BAR.
// Session, Shift + New held + a pad of genre while the clock runs: the style of
// the rack is chosen at once (the next GEN of the rack draws it), but what
// moves the music (Core's swing, the style SENTIER follows, the tempo's ramp)
// waits for the next bar line: a swing changed in the middle of a bar lost or
// doubled a sixteenth on 8 to 12 presses of 96 (flux_swing_switch), and the
// ramp started off the bar. Clock stopped: at once, as before. Pure C++17,
// nothing allocated (tests/test_corr2_genres_bar.cpp).
#include "Shared.hpp"

#include <cstdint>
#include <cstdio>

namespace core {
namespace rackgen {

struct GenreBar {
	// (lot2012 mesure) the bar line of the rack's meter (core::meter)
	int genre = -1;        // the genre waiting (-1 none)
	int64_t atTick = -1;   // the tick of the bar line it lands on
	bool waiting() const { return atTick >= 0; }
	/// The pad pressed at transport tick `tick` (clock running): it lands on the
	/// next bar line (a press right on a bar line lands on it).
	void ask(int g, int64_t tick) {
		genre = g;
		atTick = tick <= 0 ? 0 : (meter::isBarLine(tick) ? tick : meter::nextBar(tick));
		
	}
	void cancel() {
		genre = -1;
		atTick = -1;
	}
	/// True once, when the transport reached the bar line (or stopped: at once).
	bool due(int64_t tick, bool running) {
		if (!waiting())
			return false;
		if (running && tick < atTick)
			return false;
		atTick = -1;
		return true;
	}
};

/// (corr2 genres, N5) What Session says when a pad of genre starts the tempo's
/// ramp on the bar line: "TEMPO 95 -> 130 in 8 bars" (34 characters at most,
/// line 1 of Session); `bars` 0 = a jump: "TEMPO 130".
inline void rampText(char* buf, size_t size, int from, int to, int bars) {
	if (bars > 0 && from != to)
		std::snprintf(buf, size, "TEMPO %d -> %d in %d bar%s", from, to, bars, bars == 1 ? "" : "s");
	else
		std::snprintf(buf, size, "TEMPO %d", to);
}

}  // namespace rackgen
}  // namespace core
