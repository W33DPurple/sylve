#pragma once
// (lot2012 mesure) THE RACK'S TIME SIGNATURE. Core owns it (Tap Tempo held +
// TEMPO encoder: 4/4, 3/4, 6/8, 12/8, 5/4, 7/8) and publishes it in the
// Transport, like the key and the mood; every module reads it here.
//
// Two meanings hid under the old `kTicksPerBar` and are now apart:
//  - THE BAR LINE (a scene on the bar, the next bar, the bar number, a fill on
//    the last bar, a transition over N bars...): core::meter below, which
//    follows the meter of the rack;
//  - A WHOLE NOTE, four quarters, as a unit of length (divisions 1/1 1/2, a
//    synced delay or LFO): core::kTicksPerWhole, which never changes.
// A third, core::kTicksPer16Steps, marks what still assumes a pattern of 16
// sixteenths (the generators of the machines: step 2 of the chantier).
//
// A change of meter takes effect on the next bar line (of the meter that
// plays) and sets an origin there, so that the bars of the new meter count
// from that line (and the bar numbers go on); clock stopped: at once. In 4/4
// with the origin at 0 (a rack that never changed it), every function gives
// exactly what `tick % 96`, `tick / 96` gave before, negative ticks included.

#include <cmath>
#include <cstdint>
#include "Shared.hpp"

namespace core {

/// A whole note (four quarters) in ticks: a unit of length, never the bar.
constexpr int kTicksPerWhole = 4 * kPPQN;
/// 16 sixteenths: what the generators of the machines still assume a pattern
/// (or "a bar" of a pattern) is. Grep it for step 2 of the chantier "mesures".
constexpr int kTicksPer16Steps = 16 * (kPPQN / 4);

namespace meter {

constexpr int kStepTicks = kPPQN / 4;  // a sixteenth

/// The table: new meters go at the END (the index is saved in patches and sets).
enum Id { M44 = 0, M34, M68, M128, M54, M78, kCount };
struct Def {
	const char* name;  // what the display says
	int steps;         // sixteenths in a bar
	int beats;         // beats (clicks of the metronome) in a bar
	int beatAt[6];     // the step of each beat
};
inline const Def& def(int id) {
	static const Def k[kCount] = {
	    {"4/4", 16, 4, {0, 4, 8, 12}},
	    {"3/4", 12, 3, {0, 4, 8}},
	    {"6/8", 12, 2, {0, 6}},
	    {"12/8", 24, 4, {0, 6, 12, 18}},
	    {"5/4", 20, 5, {0, 4, 8, 12, 16}},
	    {"7/8", 14, 3, {0, 4, 8}},  // 2 + 2 + 3 eighths
	};
	return k[id >= 0 && id < kCount ? id : 0];
}
inline const char* name(int id) { return def(id).name; }
inline int clampId(int id) { return id < 0 || id >= kCount ? M44 : id; }

/// The meter that plays and where its bars count from.
struct State {
	int id = M44;
	int64_t origin = 0;     // a bar line of this meter (tick)
	int64_t originBar = 0;  // the bar number (from 0) of that line

	// Packed in one atomic word, so that a reader never sees half a change:
	// 40 bits of origin, 20 of bar, 4 of meter.
	static constexpr int kTickBits = 40, kBarBits = 20;
	uint64_t pack() const {
		const uint64_t tm = (uint64_t(1) << kTickBits) - 1, bm = (uint64_t(1) << kBarBits) - 1;
		return (uint64_t(origin) & tm) | ((uint64_t(originBar) & bm) << kTickBits) |
		       (uint64_t(clampId(id)) << (kTickBits + kBarBits));
	}
	static State unpack(uint64_t v) {
		State s;
		s.origin = static_cast<int64_t>(v & ((uint64_t(1) << kTickBits) - 1));
		s.originBar = static_cast<int64_t>((v >> kTickBits) & ((uint64_t(1) << kBarBits) - 1));
		s.id = clampId(static_cast<int>(v >> (kTickBits + kBarBits)));
		return s;
	}

	int stepsPerBar() const { return def(id).steps; }
	int ticksPerBar() const { return def(id).steps * kStepTicks; }
	int beats() const { return def(id).beats; }
	/// The first beat's length (24 or 36; 7/8 has one of 36 at its end).
	int beatTicks() const {
		const Def& d = def(id);
		return (d.beats > 1 ? d.beatAt[1] : d.steps) * kStepTicks;
	}
	/// The position in the bar (C remainder, as `tick % 96` was: negative before the origin).
	int64_t tickInBar(int64_t t) const { return (t - origin) % ticksPerBar(); }
	bool isBarLine(int64_t t) const { return tickInBar(t) == 0; }
	int64_t barIndex(int64_t t) const { return originBar + (t - origin) / ticksPerBar(); }
	/// The tick of bar `bar` (inverse of barIndex).
	int64_t barTick(int64_t bar) const { return origin + (bar - originBar) * ticksPerBar(); }
	/// The bar line at or before `t` (for t >= origin).
	int64_t barStart(int64_t t) const { return t - tickInBar(t); }
	/// The next bar line strictly after `t`.
	int64_t nextBar(int64_t t) const { return barStart(t) + ticksPerBar(); }
	/// The next bar line strictly after `t` whose bar number is a multiple of `n`.
	int64_t nextBars(int64_t t, int n) const {
		if (n <= 1)
			return nextBar(t);
		int64_t k = barIndex(nextBar(t));
		int64_t r = ((k % n) + n) % n;
		return barTick(r ? k + (n - r) : k);
	}
	/// The beat of the bar `t` falls in (0 = the downbeat).
	int beatInBar(int64_t t) const {
		int64_t i = tickInBar(t);
		if (i < 0)
			i += ticksPerBar();
		const Def& d = def(id);
		int b = 0;
		for (int k = 1; k < d.beats; k++)
			if (i >= d.beatAt[k] * kStepTicks)
				b = k;
		return b;
	}
	/// A beat begins on `t` (the bar line included).
	bool isBeat(int64_t t) const {
		int64_t i = tickInBar(t);
		if (i < 0)
			i += ticksPerBar();
		if (i % kStepTicks)
			return false;
		const Def& d = def(id);
		for (int k = 0; k < d.beats; k++)
			if (i == d.beatAt[k] * kStepTicks)
				return true;
		return false;
	}
	/// On a fractional position (ORAGE's clock): the bar line at or before `pos`
	/// (4/4 from 0: floor(pos / 96) * 96 as before) and the next one.
	double barStartD(double pos) const {
		const double tpb = ticksPerBar(), o = static_cast<double>(origin);
		return o + std::floor((pos - o) / tpb) * tpb;
	}
	double nextBarD(double pos) const {
		const double tpb = ticksPerBar(), o = static_cast<double>(origin);
		return o + (std::floor((pos - o) / tpb + 1e-9) + 1.0) * tpb;
	}
};

inline State current() { return State::unpack(Registry::get().transport.meter.load(std::memory_order_relaxed)); }
inline int id() { return current().id; }
inline int stepsPerBar() { return current().stepsPerBar(); }
inline int ticksPerBar() { return current().ticksPerBar(); }
inline int beatTicks() { return current().beatTicks(); }
inline int64_t tickInBar(int64_t t) { return current().tickInBar(t); }
inline bool isBarLine(int64_t t) { return current().isBarLine(t); }
inline bool isBeat(int64_t t) { return current().isBeat(t); }
inline int beatInBar(int64_t t) { return current().beatInBar(t); }
inline int64_t barIndex(int64_t t) { return current().barIndex(t); }
inline int64_t barTick(int64_t bar) { return current().barTick(bar); }
inline int64_t barStart(int64_t t) { return current().barStart(t); }
inline int64_t nextBar(int64_t t) { return current().nextBar(t); }
inline int64_t nextBars(int64_t t, int n) { return current().nextBars(t, n); }
/// `bars` bars of the rack's meter, in ticks (a length counted in bars).
inline int64_t bars(int64_t n) { return n * current().ticksPerBar(); }

/// Core's switch: the meter asked waits for the bar line of the meter that plays.
struct Switch {
	int asked = -1;
	/// Called by Core with each tick it publishes, before the machines read it.
	/// True when the meter changed on that tick.
	bool onTick(State& s, int64_t tick) {
		if (asked < 0)
			return false;
		if (asked == s.id) {
			asked = -1;
			return false;
		}
		if (!s.isBarLine(tick))
			return false;
		s.originBar = s.barIndex(tick);
		s.origin = tick;
		s.id = asked;
		asked = -1;
		return true;
	}
	/// Clock stopped (or a patch loaded): at once, its bars counted from `tick`.
	void now(State& s, int id, int64_t tick) {
		asked = -1;
		if (clampId(id) == s.id)
			return;
		s.originBar = tick > 0 ? s.barIndex(tick) : 0;
		s.origin = tick > 0 ? tick : 0;
		s.id = clampId(id);
		if (s.origin == 0)
			s.originBar = 0;
	}
	/// Reset (tick back to 0): the bars count from 0 again, the meter stays.
	static void reset(State& s) {
		s.origin = 0;
		s.originBar = 0;
	}
	int shown(const State& s) const { return asked >= 0 ? asked : s.id; }
};

}  // namespace meter
}  // namespace core
