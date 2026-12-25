#pragma once
// RATE: the clock of a machine, against Push Core's.
//
// Every original machine (FORÊT, RACINE, CANOPÉE, CHANT, ROSÉE) plays its own
// time at one of eight rates of Core's tempo, the same eight everywhere:
//
//   1/4 TIME  x1/4   a bar of the machine lasts four bars of Core
//   1/2 TIME  x1/2   two bars (the bass that drops to half time)
//   DOTTED    x2/3   its sixteenths become dotted sixteenths
//   1/2 TRIP  x3/4   its sixteenths become eighth-note triplets
//   NORMAL    x1     Core's time (the default: what the machines always did)
//   TRIPLET   x3/2   its sixteenths become sixteenth triplets
//   DOUBLE    x2     double time
//   QUAD      x4     four times as fast
//
// What follows the rate: the machine's sequencer, phrases, brains, arpeggio
// and rolls (everything its onTick() did with Core's ticks). What does not:
// Core's grid. A scene change, a Session transition and ENERGY still land on
// Core's bar lines, and a machine at 1/2 TIME stays on them (its pattern starts
// again on a bar of Core).
//
// RateClock turns Core's ticks into the machine's ticks (24 ppqn of the
// machine's own time). It is a counter that only goes forward:
//   * at NORMAL it gives Core's tick itself, on the same call: nothing changes
//     for a machine that never leaves NORMAL;
//   * a new rate waits for Core's next bar line (at once while stopped); there
//     the machine's clock starts a bar of its own (realign), so a pattern
//     restarts on Core's bar;
//   * a tick of the machine that falls between two ticks of Core (DOUBLE gives
//     two a tick, DOTTED one every tick and a half) is given at its sample
//     (onSample(), every sample): the machine's own measures of the length of
//     a tick, its micro-timing and its ratchets see an even clock.
// Pure C++17, nothing allocated (tests/test_rate.cpp).
#include "Shared.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>

namespace core {

enum Rate : int {
	RATE_QUARTER,
	RATE_HALF,
	RATE_DOTTED,
	RATE_HALFTRIP,
	RATE_NORMAL,
	RATE_TRIPLET,
	RATE_DOUBLE,
	RATE_QUAD,
	kRates
};
/// The machine's ticks per tick of Core: kRateNum / kRateDen.
constexpr int kRateNum[kRates] = {1, 1, 2, 3, 1, 3, 2, 4};
constexpr int kRateDen[kRates] = {4, 2, 3, 4, 1, 2, 1, 1};
/// On the display (8 characters), the same on every machine.
constexpr const char* kRateNames[kRates] = {"1/4 TIME", "1/2 TIME", "DOTTED", "1/2 TRIP", "NORMAL", "TRIPLET", "DOUBLE", "QUAD"};
/// The positions of the RATE control (a DEV_SWITCH, a Rack switch).
constexpr const char* kRateSteps = "1/4 TIME|1/2 TIME|DOTTED|1/2 TRIP|NORMAL|TRIPLET|DOUBLE|QUAD";
/// After the machine's name in its title when it is not at NORMAL ("RACINE /2").
constexpr const char* kRateBadge[kRates] = {"/4", "/2", "DOT", "/2T", "", "TRI", "x2", "x4"};

inline int clampRate(int r) { return r < 0 ? 0 : (r >= kRates ? kRates - 1 : r); }
/// A RATE param's value (a float in 0..7) as a rate.
inline int rateOf(float v) { return clampRate(static_cast<int>(v + 0.5f)); }
/// How fast the machine goes against Core (1 = NORMAL).
inline double rateSpeed(int r) { return static_cast<double>(kRateNum[clampRate(r)]) / kRateDen[clampRate(r)]; }

/// "NAME" or "NAME /2": the machine's name with the badge of its rate.
inline void rateTitle(char* out, size_t size, const char* name, int rate) {
	rate = clampRate(rate);
	if (rate == RATE_NORMAL)
		std::snprintf(out, size, "%s", name);
	else
		std::snprintf(out, size, "%s %s", name, kRateBadge[rate]);
}

/// The badge of `rate` at the right end of the display's first line (ROSEE,
/// which has no title there). Nothing at NORMAL.
inline void rateCorner(Canvas& cv, int rate) {
	rate = clampRate(rate);
	if (rate == RATE_NORMAL)
		return;
	char buf[8];
	int n = std::snprintf(buf, sizeof(buf), " %s", kRateBadge[rate]);
	for (int i = 0; i < n; i++)
		cv.lines[0][push::kDisplayWidth - n + i] = buf[i];
}

/// The gesture of RATE, the same on every machine (the Instrument base class
/// runs it before anything else sees the event): hold Double, the eight scene
/// buttons are the eight rates (top = 1/4 TIME ... bottom = QUAD, as the
/// labels of the Push's scene buttons go from slow to fast); a press = that
/// rate. Double alone is Double, as ever: a tap is played when it is let go.
/// Shift + Double is left alone (every lane twice).
struct RateGesture {
	bool hold = false;     // Double is held
	bool used = false;     // a scene button was pressed while it was
	uint8_t scenes = 0;    // scene buttons pressed while Double was held (their release is ours)

	/// True: the event is taken. `chosen`: the rate a scene button chose (-1:
	/// none). `replay`: the events to play instead (a tap of Double, 2 events).
	bool onEvent(const push::PushEvent& e, bool shift, int& chosen, push::PushEvent* replay, int& replayCount) {
		using T = push::PushEvent::Type;
		chosen = -1;
		if (e.type == T::Button && e.button == push::Button::Double) {
			if (e.down) {
				if (shift)
					return false;
				hold = true;
				used = false;
				return true;
			}
			if (!hold)
				return false;
			hold = false;
			if (!used) {
				replay[0] = push::PushEvent::buttonPress(push::Button::Double, true);
				replay[1] = push::PushEvent::buttonPress(push::Button::Double, false);
				replayCount = 2;
			}
			return true;
		}
		if (e.type == T::SceneButton && e.index < push::kSceneButtons) {
			uint8_t bit = static_cast<uint8_t>(1u << e.index);
			if (e.down && hold) {
				used = true;
				scenes = static_cast<uint8_t>(scenes | bit);
				chosen = clampRate(e.index);
				return true;
			}
			if (!e.down && (scenes & bit)) {
				scenes = static_cast<uint8_t>(scenes & ~bit);
				return true;
			}
		}
		return false;
	}
	void release() {
		hold = false;
		scenes = 0;
	}
	/// Over what the machine drew: Double lit while the machine does not play at
	/// NORMAL (blinking while a new rate waits for Core's bar); Double held, the
	/// scene buttons and the display are the eight rates.
	void draw(Canvas& c, const char* name, int asked, int playing) const {
		asked = clampRate(asked);
		playing = clampRate(playing);
		if (asked != playing)
			c.setButton(push::Button::Double, push::Led::Blink);
		else if (playing != RATE_NORMAL || hold)
			c.setButton(push::Button::Double, push::Led::Full);
		if (!hold)
			return;
		for (int r = 0; r < push::kSceneButtons; r++) {
			if (r == asked)
				c.setScene(r, push::ButtonColor::Green, asked != playing ? push::Led::Blink : push::Led::Full);
			else if (r == playing)
				c.setScene(r, push::ButtonColor::Green, push::Led::Dim);
			else
				c.setScene(r, r == RATE_NORMAL ? push::ButtonColor::Yellow : push::ButtonColor::Amber, push::Led::Dim);
		}
		char line[push::kDisplayWidth + 1];
		std::snprintf(line, sizeof(line), "RATE of %s: %s%s", name, kRateNames[asked], asked != playing ? " (on Core's bar)" : "");
		c.setLine(0, line);
		c.setLine(1, "Double held: the scene buttons, top to bottom (slow to fast)");
		c.setLine(2, "");
		for (int r = 0; r < kRates; r++)
			c.setColumn(2, r, kRateNames[r]);
	}
	/// A machine without a RATE (BRUME, ORAGE): Double held says why, so that
	/// the gesture learnt on the others never does something else here.
	void drawNone(Canvas& c, const char* name, const char* why) const {
		if (!hold)
			return;
		for (int r = 0; r < push::kSceneButtons; r++)
			c.setScene(r, push::ButtonColor::Off, push::Led::Off);
		c.setButton(push::Button::Double, push::Led::Full);
		char line[push::kDisplayWidth + 1];
		std::snprintf(line, sizeof(line), "RATE: %s has none", name);
		c.setLine(0, line);
		c.setLine(1, why);
		c.setLine(2, "");
	}
};

/// (trous) Counts the sets put in place (core/LiveSetsRack.hpp land()). A machine that had
/// played at another RATE came back to NORMAL a bar or more beside Core's count: its bars on
/// Core's bars, but a line of two bars or more turned by one against the other machines, for
/// good; and the set's own RATE waited for the bar after (the set lands on a bar: a whole
/// bar played at the RATE of before). A set that lands: its RATE at once, on Core's count.
inline std::atomic<uint32_t>& setsLanded() {
	static std::atomic<uint32_t> n{0};
	return n;
}

struct RateClock {
	int rate = RATE_NORMAL;   // the rate that plays
	int asked = RATE_NORMAL;  // the one the control asks for (taken on Core's next bar)

	/// The machine's tick last given (-1: none since the start).
	int64_t now() const { return lastVirt_; }
	/// True while a rate waits for Core's bar.
	bool waiting() const { return asked != rate; }
	/// The rate the control asks for. Stopped: it plays at once.
	void ask(int r, bool running) {
		asked = clampRate(r);
		if (!running || lastCore_ < 0)
			rate = asked;
	}
	/// Core stopped, or reset: what waited is taken, the count starts again at
	/// the next tick of Core.
	void stop() {
		rate = asked;
		lastCore_ = -1;
	}

	/// One tick of Core: f(tick) for every tick of the machine due at or before
	/// it (those that fell before and were not given yet first).
	template <typename F>
	void onCoreTick(int64_t c, F&& f) {
		if (lastCore_ >= 0 && c == lastCore_ + 1) {
			flushBefore(c, f);
			const uint32_t sets = setsLanded().load(std::memory_order_relaxed);
			if (sets != sets_) {  // (trous)
				sets_ = sets;
				rephase(c);
			}
			else if (meter::isBarLine(c) && asked != rate)
				anchor(c, true);
		}
		else
			begin(c), sets_ = setsLanded().load(std::memory_order_relaxed);  // the start, or a jump of Core's clock
		lastCore_ = c;
		samples_ = 0;
		while (dueBy(next_, c))
			give(f);
	}
	/// One sample (after the tick of Core of that sample, if any): the ticks of
	/// the machine that fall between two ticks of Core, at their sample.
	template <typename F>
	void onSample(float sampleRate, float bpm, F&& f) {
		if (lastCore_ < 0 || rate == RATE_NORMAL)
			return;
		long elapsed = samples_++;  // 0 on the sample of Core's tick
		double spt = static_cast<double>(sampleRate) * 60.0 / ((bpm > 20.f ? bpm : 20.f) * kPPQN);
		// Due when its place between the two ticks of Core is reached.
		for (int guard = 0; guard < 8; guard++) {
			int64_t num = (next_ - anchorVirt_) * kRateDen[rate] - (lastCore_ - anchorCore_) * kRateNum[rate];
			// num / kRateNum[rate]: how far after Core's last tick, in ticks of Core.
			if (num >= kRateNum[rate])
				return;  // after the next tick of Core: that one gives it
			if (static_cast<double>(num) * spt > static_cast<double>(elapsed) * kRateNum[rate])
				return;
			give(f);
		}
	}
	/// A pattern starts again on this bar of Core (a scene that lands, the
	/// Session's EVERYBODY ON THE BAR): the machine's clock starts a bar of its
	/// own on tick `c` of Core, which must be a bar line (elsewhere nothing
	/// moves). Called before onCoreTick(c). Returns the tick of the machine that
	/// tick `c` will give (a whole bar of the machine on a bar line). At NORMAL
	/// the machine's bars are Core's already: nothing changes.
	template <typename F>
	int64_t realign(int64_t c, F&& f) {
		if (!meter::isBarLine(c))
			return at(c);
		if (lastCore_ < 0 || c != lastCore_ + 1) {
			begin(c);
			lastCore_ = c - 1;
		}
		else
			flushBefore(c, f);
		anchor(c, true);
		return next_;
	}
	int64_t realign(int64_t c) {
		return realign(c, [](int64_t) {});
	}
	/// The machine's tick that Core's tick `c` would give now (without giving it).
	int64_t at(int64_t c) const {
		if (lastCore_ < 0)
			return c;
		return anchorVirt_ + floorDiv((c - anchorCore_) * kRateNum[rate], kRateDen[rate]);
	}

private:
	int64_t anchorCore_ = 0, anchorVirt_ = 0;
	int64_t next_ = 0;
	int64_t lastCore_ = -1, lastVirt_ = -1;
	long samples_ = 0;
	uint32_t sets_ = 0;  // the sets landed when the count was last Core's

	/// (trous) As begin(c), but for whole turns of 192 bars (a line of 1 to 64 bars, of 3 or
	/// 12, is where Core's count says): the count only goes forward, so that the ends of
	/// notes noted ahead come at once and none is late.
	void rephase(int64_t c) {
		const int64_t was = next_;
		begin(c);
		if (next_ >= was)
			return;
		const int64_t turn = static_cast<int64_t>(192) * meter::current().ticksPerBar();
		const int64_t on = (was - next_ + turn - 1) / turn * turn;
		next_ += on;
		anchorVirt_ += on;
	}
	static int64_t floorMod(int64_t a, int64_t b) {
		int64_t m = a % b;
		return m < 0 ? m + b : m;
	}
	static int64_t floorDiv(int64_t a, int64_t b) { return (a - floorMod(a, b)) / b; }
	/// Tick `v` of the machine falls at or before tick `c` of Core.
	bool dueBy(int64_t v, int64_t c) const {
		return (v - anchorVirt_) * kRateDen[rate] <= (c - anchorCore_) * kRateNum[rate];
	}
	bool dueBefore(int64_t v, int64_t c) const {
		return (v - anchorVirt_) * kRateDen[rate] < (c - anchorCore_) * kRateNum[rate];
	}
	int64_t firstAtOrAfter(int64_t c) const {
		int64_t num = (c - anchorCore_) * kRateNum[rate];
		int64_t d = kRateDen[rate];
		return anchorVirt_ + (num + d - 1 - floorMod(num + d - 1, d)) / d;
	}
	template <typename F>
	void flushBefore(int64_t c, F& f) {
		for (int guard = 0; guard < 16 && dueBefore(next_, c); guard++)
			give(f);
	}
	/// The machine's clock starts with Core's on tick `c`: Core's tick itself at
	/// NORMAL, else its bars on Core's bars.
	void begin(int64_t c) {
		rate = asked;
		if (rate == RATE_NORMAL) {
			anchorCore_ = anchorVirt_ = c;
			next_ = c;
		}
		else {
			anchorCore_ = anchorVirt_ = meter::barStart(c);
			next_ = firstAtOrAfter(c);
		}
	}
	/// Core's tick `c` starts a bar of the machine (and the rate asked, on a bar).
	void anchor(int64_t c, bool takeRate) {
		if (takeRate)
			rate = asked;
		// The next whole bar of the machine, a bar of the rack's meter counted from
		// its origin (lot2012 mesure3; 4/4 from 0: the 96 ticks of before).
		const meter::State ms = meter::current();
		next_ = next_ + floorMod(ms.origin - next_, ms.ticksPerBar());
		anchorCore_ = c;
		anchorVirt_ = next_;
	}
	template <typename F>
	void give(F& f) {
		lastVirt_ = next_++;
		f(lastVirt_);
	}
};

}  // namespace core
