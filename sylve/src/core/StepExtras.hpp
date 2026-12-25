#pragma once
// (lot 0812D, verrous) What the steps gained after their grammar
// (core/StepGrammar.hpp), the same on every machine that has steps. Pure
// C++17, no Rack dependency, nothing allocated
// (tests/test_lot0812d_verrous_core.cpp).
//
//   G3 CONDITIONS  FORET's Elektron list for everyone: FILL, !FILL, PRE, !PRE,
//                  NEI, !NEI, 1ST, !1ST, then A:B from 1:2 to 8:8 (44 in all;
//                  the numbers are FORET's, saved as they were).
//   G2 LOCK SLIDE  a step's locks glide, over the step, from its own values to
//                  the next step's (a control the next step does not lock: to
//                  the control's own value). The SLIDE encoder of a held step
//                  says it: off / ON (the pitch, a 303's) / LOCK / ON+LOCK.
//   G6 ROLL SHAPE  a ratchet's hits with a velocity curve (FADE, SWELL) and a
//                  pace (ACCEL, RIT), or both (BUILD = faster and louder: the
//                  snare before the drop; BALL = faster and softer: a bouncing
//                  ball; DRAG = slower and softer). Shift + RATCH turns it.
//   G7 FREEZE      what the dice decided on the last pass (probabilities, A:B,
//                  PRE / NEI) written into the steps: the steps that played
//                  play always, the others are off. FILL and 1ST are the
//                  player's, never frozen.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

// --- G3 the trig conditions ----------------------------------------------------------
enum TrigCond : uint8_t {
	TC_NONE, TC_FILL, TC_NOT_FILL, TC_PRE, TC_NOT_PRE, TC_NEI, TC_NOT_NEI, TC_FIRST, TC_NOT_FIRST,
	TC_RATIO,  // the first A:B: 1:2, 2:2, 1:3, 2:3, 3:3, 1:4 ... 8:8
	TC_LAST = TC_RATIO + 2 + 3 + 4 + 5 + 6 + 7 + 8,  // (corrjeu) the last pass before another scene; at the end: the numbers of before stay
};
constexpr int kTrigRatioConds = 2 + 3 + 4 + 5 + 6 + 7 + 8;
constexpr int kTrigConds = TC_LAST + 1;  // 45
/// The names, six characters at most ("-" = always).
constexpr const char* kTrigCondNames[kTrigConds] = {
	"-",   "FILL", "!FILL", "PRE", "!PRE", "NEI", "!NEI", "1ST", "!1ST",
	"1:2", "2:2",
	"1:3", "2:3", "3:3",
	"1:4", "2:4", "3:4", "4:4",
	"1:5", "2:5", "3:5", "4:5", "5:5",
	"1:6", "2:6", "3:6", "4:6", "5:6", "6:6",
	"1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7",
	"1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8",
	"LAST",
};

// (corrjeu) LAST: the step plays only on its last pass before another scene. The
// machine that plays (Instrument::lastLap) knows what comes: a scene waiting for its
// bar, its own chain, the chain of the rack's scenes. Asked on the audio thread only,
// by a step that carries LAST; nothing known (a test, no machine): never the last.
struct LapHook {
	void* ctx = nullptr;
	bool (*last)(void* ctx, int64_t lap, int64_t ahead) = nullptr;
	int64_t lap = 0, ahead = 0;
};
inline LapHook*& lapHook() {
	static thread_local LapHook* hook = nullptr;
	return hook;
}
/// The line about to decide a step: a pass lasts `lap` ticks of the machine (0: not
/// known, the last bar), the step plays `ahead` ticks from now.
inline void lapIs(int64_t lap, int64_t ahead = 0) {
	if (LapHook* h = lapHook()) {
		h->lap = lap;
		h->ahead = ahead;
	}
}
inline bool lastLap() {
	const LapHook* h = lapHook();
	return h && h->last && h->last(h->ctx, h->lap, h->ahead);
}

/// The A and the B of condition `c` (TC_RATIO and after; 1 and 1 otherwise).
inline void trigCondRatio(int c, int& a, int& b) {
	int i = c - TC_RATIO;
	if (i >= 0)
		for (b = 2; b <= 8; b++) {
			if (i < b) {
				a = i + 1;
				return;
			}
			i -= b;
		}
	a = b = 1;
}
/// The condition A:B (TC_NONE when it is none of the list).
inline int trigRatioCond(int a, int b) {
	if (b < 2 || b > 8 || a < 1 || a > b)
		return TC_NONE;
	int i = TC_RATIO;
	for (int k = 2; k < b; k++)
		i += k;
	return i + a - 1;
}
inline const char* trigCondName(int c) { return kTrigCondNames[c < 0 || c >= kTrigConds ? 0 : c]; }
/// By its name, TC_NONE if unknown.
inline int trigCondByName(const char* name) {
	if (!name)
		return TC_NONE;
	for (int c = 0; c < kTrigConds; c++)
		if (!std::strcmp(kTrigCondNames[c], name))
			return c;
	return TC_NONE;
}
/// PRE and NEI read what came before: they are not results themselves.
constexpr bool trigCondReadsOthers(int c) { return c >= TC_PRE && c <= TC_NOT_NEI; }
/// The dice decide it (G7 freezes it): A:B, PRE, NEI. FILL and 1ST are the player's.
constexpr bool trigCondIsDice(int c) { return c >= TC_RATIO ? c < TC_LAST : trigCondReadsOthers(c); }
/// Condition `c` on pass `loop` (0 = the first) of its line: `fill` FILL
/// held, `pre` the last result of a conditional step of this line, `nei`
/// that of the line before (false where there is none).
inline bool trigCondPasses(int c, int64_t loop, bool fill, bool pre, bool nei) {
	switch (c) {
		case TC_NONE: return true;
		case TC_FILL: return fill;
		case TC_NOT_FILL: return !fill;
		case TC_PRE: return pre;
		case TC_NOT_PRE: return !pre;
		case TC_NEI: return nei;
		case TC_NOT_NEI: return !nei;
		case TC_FIRST: return loop == 0;
		case TC_NOT_FIRST: return loop != 0;
		case TC_LAST: return lastLap();
		default: {
			if (c < 0 || c >= kTrigConds)
				return true;
			int a, b;
			trigCondRatio(c, a, b);
			return loop % b == a - 1;
		}
	}
}

// --- G2 the slide of the locks -------------------------------------------------------
/// The SLIDE attribute: the pitch (a 303's), the locks, both.
enum SlideMode { SLM_OFF, SLM_PITCH, SLM_LOCKS, SLM_BOTH, kSlideModes };
constexpr const char* kSlideModeNames[kSlideModes] = {"off", "ON", "LOCK", "ON+LOCK"};
/// The mode after a turn (`delta` > 0 the next, < 0 the one before, clamped),
/// among those the machine has (`pitch`: its notes slide; `locks`: its locks).
inline int slideTurn(int now, int delta, bool pitch, bool locks) {
	int order[kSlideModes], n = 0;
	order[n++] = SLM_OFF;
	if (pitch)
		order[n++] = SLM_PITCH;
	if (locks)
		order[n++] = SLM_LOCKS;
	if (pitch && locks)
		order[n++] = SLM_BOTH;
	int at = 0;
	for (int i = 0; i < n; i++)
		if (order[i] == now)
			at = i;
	at += delta > 0 ? 1 : (delta < 0 ? -1 : 0);
	at = at < 0 ? 0 : (at >= n ? n - 1 : at);
	return order[at];
}
/// Where a step is in itself: `age` samples since it started over its
/// length `len`, 0..1.
inline float stepPhase(double age, double len) {
	if (!(len > 0.0) || !(age > 0.0))
		return 0.f;
	double p = age / len;
	return p >= 1.0 ? 1.f : static_cast<float>(p);
}
/// A locked value sliding from `from` (its step's) to `to` (the next step's).
inline float lockSlideAt(float from, float to, float phase) {
	phase = !(phase > 0.f) ? 0.f : (phase > 1.f ? 1.f : phase);
	return from + (to - from) * phase;
}

// --- G6 the shapes of a ratchet ------------------------------------------------------
/// (lot2012 foret2) RS_FLAM, at the end (a shape saved keeps its number): a grace hit
/// kFlamSec before the step, kFlamVel of its velocity (-12 dB), then the step's hits as
/// FLAT. Only a machine that plays it offers it (StepLimits::rollMax; FORET); elsewhere FLAT.
enum RollShape { RS_FLAT, RS_FADE, RS_SWELL, RS_ACCEL, RS_RIT, RS_BUILD, RS_BALL, RS_DRAG, RS_FLAM, kRollShapes };
/// Five characters at most (the attribute "x4 BUILD" holds in a column).
constexpr const char* kRollShapeNames[kRollShapes] = {"FLAT", "FADE", "SWELL", "ACCEL", "RIT", "BUILD", "BALL", "DRAG", "FLAM"};
constexpr float kFlamSec = 0.027f;  // 20 to 35 ms ahead: a drummer's flam
constexpr float kFlamVel = 0.25f;   // -12 dB
constexpr bool rollFades(int s) { return s == RS_FADE || s == RS_BALL || s == RS_DRAG; }
constexpr bool rollSwells(int s) { return s == RS_SWELL || s == RS_BUILD; }
constexpr bool rollSpeeds(int s) { return s == RS_ACCEL || s == RS_BUILD || s == RS_BALL; }
constexpr bool rollSlows(int s) { return s == RS_RIT || s == RS_DRAG; }
/// The pace of ACCEL / RIT: each gap 3/4 of the one before (RIT: 4/3).
constexpr float kRollPace = 0.75f;
/// The velocity of hit `k` of `n` against the step's (0.35..1).
inline float rollVel(int shape, int k, int n) {
	if (n <= 1 || k < 0)
		return 1.f;
	float x = static_cast<float>(k >= n ? n - 1 : k) / static_cast<float>(n - 1);
	return rollFades(shape) ? 1.f - 0.65f * x : rollSwells(shape) ? 0.35f + 0.65f * x : 1.f;
}
/// Where hit `k` of `n` starts in its step, 0..1 (hit 0 at 0, every hit
/// before the end): even, or closer and closer (ACCEL), or further apart (RIT).
inline float rollAt(int shape, int k, int n) {
	if (n <= 1 || k <= 0)
		return 0.f;
	if (k >= n)
		k = n - 1;
	if (!rollSpeeds(shape) && !rollSlows(shape))
		return static_cast<float>(k) / static_cast<float>(n);
	// Gaps g, g r, g r^2 ... (n of them, the last up to the step's end).
	float r = rollSpeeds(shape) ? kRollPace : 1.f / kRollPace;
	float sum = 0.f, at = 0.f, g = 1.f;
	for (int i = 0; i < n; i++) {
		if (i < k)
			at += g;
		sum += g;
		g *= r;
	}
	return at / sum;
}

// --- G7 the dice frozen --------------------------------------------------------------
/// What the dice of a line (a track, a lane) decided, step by step (64 at
/// most): on the pass that plays and on the last one that ended.
struct DiceMemo {
	uint64_t seen = 0, played = 0;          // the pass that plays: decided, played
	uint64_t lastSeen = 0, lastPlayed = 0;  // the pass before it
	int64_t pass = -1;
	void clear() {
		seen = played = lastSeen = lastPlayed = 0;
		pass = -1;
	}
	/// Step `step` was decided on pass `pass`: it plays or not.
	void note(int64_t passNow, int step, bool plays) {
		if (step < 0 || step >= 64)
			return;
		if (passNow != pass) {
			if (pass >= 0) {
				lastSeen = seen;
				lastPlayed = played;
			}
			seen = played = 0;
			pass = passNow;
		}
		uint64_t bit = 1ull << step;
		seen |= bit;
		if (plays)
			played |= bit;
		else
			played &= ~bit;
	}
	/// What step `step` did on the last pass (the one that plays when no pass
	/// has ended yet, or when it has decided the step already): false = it was
	/// not decided.
	bool result(int step, bool& plays) const {
		if (step < 0 || step >= 64)
			return false;
		uint64_t bit = 1ull << step;
		if ((lastSeen & bit) && !(seen & bit)) {
			plays = (lastPlayed & bit) != 0;
			return true;
		}
		if (seen & bit) {
			plays = (played & bit) != 0;
			return true;
		}
		return false;
	}
};

}  // namespace core
