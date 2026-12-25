#pragma once
// (2026-12-10, random gates) The pieces of Push Turing's CHANCE / CLOCK / RESET
// inputs and of Push Chance's random gates, without Rack, so that the host
// tests (tests/test_random_gates_turing.cpp, tests/test_random_gates_chance.cpp)
// can play them. Turing.cpp and Chance.cpp use them as they are.
#include <cstdint>

namespace randomgates {

// --- Common -----------------------------------------------------------------

/// A CV added to a 0..1 setting: 10 V = +100 %, -10 V = -100 %, the sum kept
/// in 0..1. A unipolar 0..10 V LFO opens it up, a bipolar +/-5 V one makes it
/// breathe around the setting (+/-50 %).
inline float addCv(float setting, float volts) {
	float v = setting + volts * 0.1f;
	return v < 0.f ? 0.f : v > 1.f ? 1.f : v;
}

/// A rising edge with the hysteresis of Rack's SchmittTrigger as the modules
/// use it (high from 1 V, low again under 0.1 V).
struct Edge {
	bool high = false;
	bool process(float v) {
		if (high) {
			if (v <= 0.1f)
				high = false;
			return false;
		}
		if (v >= 1.f) {
			high = true;
			return true;
		}
		return false;
	}
};

// --- Turing -----------------------------------------------------------------

/// One step of the shift register: the bit leaving a loop of `len` bits comes
/// back in at bit 0, flipped when `flip`.
inline uint16_t shift(uint16_t reg, int len, bool flip) {
	if (len < 1)
		len = 1;
	if (len > 16)
		len = 16;
	bool bit = (reg >> (len - 1)) & 1u;
	if (flip)
		bit = !bit;
	return static_cast<uint16_t>(((reg << 1) | (bit ? 1u : 0u)) & 0xFFFFu);
}

/// Where the loop stands: the steps played since its first step, and the
/// register as it was before that first step. RESET (a rising edge) is taken
/// at the next step: the register comes back to its first step (with Chance at
/// 0 exactly the loop's first note again; the bits changed since the loop last
/// began are dropped).
struct LoopClock {
	int pos = 0;            // steps since the loop's first step (0..len-1)
	uint16_t anchor = 0;    // the register before the loop's first step
	bool anchored = false;  // no step yet: the first one anchors
	bool resetPending = false;

	/// The loop starts again from here (a loop recalled, randomised, cleared).
	void anchorAt(uint16_t reg) {
		anchor = reg;
		anchored = true;
		pos = 0;
	}
	/// Before a step: the register the step shifts (the anchor after a reset).
	uint16_t beforeStep(uint16_t reg, int len) {
		if (len < 1)
			len = 1;
		if (resetPending) {
			resetPending = false;
			pos = 0;
			if (anchored)
				return anchor;
		}
		if (pos >= len)
			pos %= len;
		if (pos == 0 || !anchored) {
			anchor = reg;
			anchored = true;
			pos = 0;
		}
		return reg;
	}
	void afterStep(int len) {
		if (len < 1)
			len = 1;
		pos = (pos + 1) % len;
	}
};

/// The period of an external clock: the time between its last two edges,
/// for the gate lengths (before two edges, or after a pause of more than
/// `kMaxPeriod`, the fallback the caller gives).
struct ClockPeriod {
	static constexpr float kMaxPeriod = 4.f;
	float since = -1.f;  // seconds since the last edge, < 0: none yet
	float period = 0.f;  // 0: unknown
	void advance(float dt) {
		if (since >= 0.f)
			since += dt;
	}
	void edge() {
		period = since > 0.f && since <= kMaxPeriod ? since : 0.f;
		since = 0.f;
	}
	float seconds(float fallback) const { return period > 0.f ? period : fallback; }
};

/// (lot1512 liste) What Turing gives the machine next door (its MOD 1-4, core/GuestFeed.hpp),
/// held and smoothed apart from the melody: the guest's own pace. `hold` steps a value
/// (1 = each step, as before: the Energy of a CHANT jumped at every 1/16), then a glide of
/// `slew` seconds (0 = none, as before). The gate (MOD 4) is never held nor smoothed.
constexpr int kGuestHolds = 6;
constexpr int kGuestHold[kGuestHolds] = {1, 2, 4, 8, 16, 32};
constexpr const char* kGuestHoldNames[kGuestHolds] = {"1 st", "2 st", "4 st", "8 st", "16 st", "32 st"};
constexpr float kGuestSlewMax = 2.f;
inline int clampGuestHold(long long i) { return i < 0 ? 0 : i >= kGuestHolds ? kGuestHolds - 1 : static_cast<int>(i); }
inline float clampGuestSlew(float s) { return !(s > 0.f) ? 0.f : s > kGuestSlewMax ? kGuestSlewMax : s; }
struct GuestPace {
	static constexpr int kHeld = 3;  // raw CV, high byte, velocity
	int hold = 0;                    // index in kGuestHold (0 = each step)
	float slew = 0.f;                // seconds
	int count = 0;                   // steps since the last value taken
	bool primed = false;
	float held[kHeld] = {};
	float now[kHeld] = {};
	/// A step of the loop: its values, taken every `hold` steps (the first one at once).
	void step(const float* v) {
		if (!primed || ++count >= kGuestHold[clampGuestHold(hold)]) {
			count = 0;
			for (int k = 0; k < kHeld; k++)
				held[k] = v[k];
			if (!primed)
				for (int k = 0; k < kHeld; k++)
					now[k] = v[k];
			primed = true;
		}
	}
	/// Each sample: `out` = the values glided (slew) towards the held ones.
	void tick(float dt, float* out) {
		const float s = clampGuestSlew(slew);
		const float a = s > 0.f ? (dt / s < 1.f ? dt / s : 1.f) : 1.f;
		for (int k = 0; k < kHeld; k++) {
			now[k] += (held[k] - now[k]) * a;
			out[k] = now[k];
		}
	}
	/// Each step and each value as before (no hold, no slew).
	bool plain() const { return clampGuestHold(hold) == 0 && !(slew > 0.f); }
};

/// (lot1512 liste) The loop lengths: the eight of the scene buttons (the indices of
/// before, never moved), then 7, 9, 10, 11, 13, 14, 15 (Shift + scene 1-7): every
/// length from 2 to 16, for the polymeters ("ca drift").
constexpr int kLoopLengths = 15;
constexpr int kLoopLength[kLoopLengths] = {2, 3, 4, 5, 6, 8, 12, 16, 7, 9, 10, 11, 13, 14, 15};
constexpr int kLoopButtons = 8;  // the scene buttons: indices 0-7; Shift: 8-14
inline int clampLoopIndex(long long i) { return i < 0 ? 0 : i >= kLoopLengths ? kLoopLengths - 1 : static_cast<int>(i); }
inline int loopLength(int index) { return kLoopLength[clampLoopIndex(index)]; }
/// The index of loop length `len` (-1: none).
inline int loopIndexOf(int len) {
	for (int i = 0; i < kLoopLengths; i++)
		if (kLoopLength[i] == len)
			return i;
	return -1;
}
/// The encoder: the next length up or down (2 ... 16, every one), as its index.
inline int loopIndexStep(int index, int dir) {
	int len = loopLength(index) + (dir > 0 ? 1 : -1);
	len = len < 2 ? 2 : len > 16 ? 16 : len;
	int i = loopIndexOf(len);
	return i < 0 ? clampLoopIndex(index) : i;
}

// --- Chance -----------------------------------------------------------------

/// The divisions of a channel's own gates, in Core's ticks (24 a quarter
/// note). 0 = OFF (the channel waits for a cable, as before 2026-12-10).
constexpr int kDivCount = 9;
constexpr int kDivTicks[kDivCount] = {0, 3, 4, 6, 8, 12, 24, 48, 96};
constexpr const char* kDivNames[kDivCount] = {"OFF", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4", "1/2", "1 BAR"};
constexpr int kDivDefault = 3;  // 1/16: a new Chance plays at once
constexpr int kDivPads = 8;     // Repeat + pad: column n = division n + 1

inline int clampDiv(long long d) { return d < 0 ? 0 : d >= kDivCount ? kDivCount - 1 : static_cast<int>(d); }

/// Repeat + pad `col` on a channel whose division is `div`: that division, or
/// OFF when it is the one already chosen.
inline int padDiv(int div, int col) {
	int d = clampDiv(col + 1);
	return d == div ? 0 : d;
}

/// A channel makes its own gates: no cable feeds it (its jack, or IN 1's
/// polyphonic cable) and its division is not OFF.
inline bool generates(bool fed, int div) { return !fed && div > 0 && div < kDivCount; }

/// On Core's tick `tick`, a channel of division `div` asks the dice.
inline bool onDivision(int div, int64_t tick) {
	if (div <= 0 || div >= kDivCount || tick < 0)
		return false;
	return tick % kDivTicks[div] == 0;
}

/// The length of one step of division `div` at `bpm` (a 16th when OFF).
inline float divSeconds(int div, float bpm) {
	if (bpm < 20.f)
		bpm = 20.f;
	int ticks = div > 0 && div < kDivCount ? kDivTicks[div] : 6;
	return ticks / 24.f * 60.f / bpm;
}

/// The chance of a channel: its pad times the density, plus the DENSITY CV
/// (addCv), kept in 0..1.
inline float probability(float pad, float density, float densityVolts) {
	return addCv(pad * density, densityVolts);
}

/// (lot1512 liste) Delete ("channels reset"): every division back to a new
/// Chance's (1/16), as the chances, ratchets and mutes are; Undo brings them back.
inline void resetDivs(int out[8]) {
	for (int c = 0; c < 8; c++)
		out[c] = kDivDefault;
}

/// A patch's divisions: `n` values read (`present` false = the key is absent,
/// a patch of before: every channel OFF, as it was).
inline void loadDivs(int out[8], const long long* values, int n, bool present) {
	for (int c = 0; c < 8; c++)
		out[c] = present && c < n ? clampDiv(values[c]) : 0;
}

}  // namespace randomgates
