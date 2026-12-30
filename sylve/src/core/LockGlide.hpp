#pragma once
// (lot 0812F, glisse) The locks that slide (G2) on the machines whose locks
// do not go through FORET's or RACINE's paths: CHANT, CANOPEE, ROSEE, LIANE.
// The same grammar (core/StepExtras.hpp: SLIDE = off / ON / LOCK / ON+LOCK,
// core::lockSlideAt): over the step that slides, each locked value goes from
// its own to the next step's (a control the next step does not lock: to the
// control's own value; a control only the next step locks: from its own value
// to that lock). A setting that jumps (a switch, a number of steps) never
// slides. Pure C++17, nothing allocated, no Rack dependency
// (tests/test_lot0812f_glisse_core.cpp).
#include "StepOffset.hpp"
#include "StepExtras.hpp"

#include <cstdint>

namespace core {

/// Where the step that slides is: `age` samples since it started over `len`
/// (its length in samples). Off: no slide (phase() = 0).
struct GlideClock {
	bool on = false;
	double age = 0.0, len = 0.0;
	/// The step that slides starts now, `lenSamples` long (<= 0: no slide).
	void start(double lenSamples) {
		on = lenSamples > 0.0;
		age = 0.0;
		len = on ? lenSamples : 0.0;
	}
	void stop() {
		on = false;
		age = len = 0.0;
	}
	/// `n` samples went by.
	void advance(double n) {
		if (on)
			age += n;
	}
	float phase() const { return on ? stepPhase(age, len) : 0.f; }
};

/// Samples (or seconds) a tick lasts, measured between the ticks (an outer clock, a rate
/// of the machine's own): the last gap seen, 0 before two ticks.
struct TickSamples {
	double since = 0.0, last = 0.0;
	bool seen = false;
	void sample(double n = 1.0) { since += n; }  // `n`: a sample, or its length in seconds
	void tick() {
		if (seen && since > 0.0)
			last = since;
		seen = true;
		since = 0.0;
	}
	void reset() {
		since = last = 0.0;
		seen = false;
	}
	/// `ticks` ticks in samples (0 = not known yet).
	double of(double ticks) const { return last * ticks; }
};

/// The values of a step's locks `cur` as they slide, at `phase`, to the next
/// step's `next`: `apply(id, value 0..1)` for each, `base(id)` the control's
/// own value 0..1 (where a lock goes when the other step has none),
/// `jumps(id)` true for a setting that never slides (its own lock kept).
/// `List` is a core::LockList.
template <class List, class Base, class Jumps, class Apply>
void glideLocks(const List& cur, const List& next, float phase, Base&& base, Jumps&& jumps, Apply&& apply) {
	for (int i = 0; i < List::kMax; i++) {
		const int id = cur.id[i];
		if (id < 0)
			continue;
		if (jumps(id)) {
			apply(id, cur.value[i]);
			continue;
		}
		const int j = next.find(id);
		const float a = cur.value[i];
		const float b = j >= 0 ? next.value[j] : (hasOffset(a) ? 3.f : base(id));
		if (hasOffset(a) == hasOffset(b))
			apply(id, lockSlideAt(a, b, phase));
		else {
			const float x = base(id);
			apply(id, lockSlideAt(stepPlay(x, a), stepPlay(x, b), phase));
		}
	}
	for (int j = 0; j < List::kMax; j++) {
		const int id = next.id[j];
		if (id < 0 || cur.has(id) || jumps(id))
			continue;
		apply(id, lockSlideAt(hasOffset(next.value[j]) ? 3.f : base(id), next.value[j], phase));
	}
}

}  // namespace core
