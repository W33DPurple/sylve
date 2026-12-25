#pragma once
// RECORD INTO AN EMPTY PATTERN (2026-11-22, the owner: "RECORD dans CANOPÉE,
// RACINE, etc. doit ensuite afficher les pas et les régler à la mesure").
// Pure C++17, nothing allocated (tests/test_patterns32.cpp).
//
// Record turned on, the clock running, on a pattern that holds nothing: a
// TAKE. The machine records over the longest span it can (whole bars, 1, 2,
// 4... of its steps), each note on the nearest step with its micro-timing
// where it has one, the steps shown as they are written. Record off: the
// pattern's length becomes the bars the take touched, from the bar of its
// first note to the bar of its last, rounded up to 1, 2, 4... bars and capped
// at the machine's longest pattern; what lies beyond folds onto it (it is the
// same place of the loop: the span is a multiple of the length). A pattern
// that holds something already is overdubbed as before (its length stays).
// The span and the length are powers of two of bars so that the position of
// the loop never jumps when the length changes (x % span % length = x % length).
#include <cstdint>
#include "Meter.hpp"  // (lot2012 mesure2b) a take's bar is the meter's

namespace core {

/// Ticks of a bar at Core's 24 ppqn.
constexpr int kTakeTicksPerBar = 96;

/// The steps of a bar for a step of `stepTicks` ticks (0: no whole number).
/// (lot2012 mesure2b) A bar of the rack's meter (96 ticks in 4/4, as before).
inline int takeStepsPerBar(int stepTicks) {
	const int bar = meter::ticksPerBar();
	return stepTicks > 0 && bar % stepTicks == 0 ? bar / stepTicks : 0;
}
/// The span a take records over: the most bars (1, 2, 4...) of `spb` steps
/// that fit in `maxSteps` (`maxSteps` itself when a bar is no whole number of steps).
inline int takeSpan(int spb, int maxSteps) {
	if (spb <= 0 || spb > maxSteps)
		return maxSteps;
	int bars = 1;
	while (bars * 2 * spb <= maxSteps)
		bars *= 2;
	return bars * spb;
}
/// The length of a take: the bars touched from absolute step `first` to
/// `last`, rounded up to 1, 2, 4... and capped at the span.
inline int takeLength(int64_t first, int64_t last, int spb, int maxSteps) {
	const int span = takeSpan(spb, maxSteps);
	if (spb <= 0 || first < 0 || last < first)
		return span;
	int64_t touched = last / spb - first / spb + 1;
	int bars = 1;
	while (bars < touched)
		bars *= 2;
	int64_t len = static_cast<int64_t>(bars) * spb;
	return len > span ? span : static_cast<int>(len);
}

// (v1 coherence, 2026-11-23) WHILE A TAKE RECORDS, as CHANT: the loop is the
// bars played so far, not the whole span. A take starts on one bar: what was
// played in bar 1 comes back in bar 2 as long as only one bar was played; a
// note past the loop makes it grow (1, 2, 4... bars: the place x % length never
// jumps), and the steps it grows into are a copy of the loop, so what was heard
// stays. Record off: the length is the loop's (the bars touched, rounded to 1,
// 2, 4...). Before: the take looped over the whole span (four bars), bar 1
// came back in bar 5.

/// The length a take starts on: one bar (the span when a bar is no whole number of steps).
inline int takeStartLength(int spb, int maxSteps) { return spb > 0 && spb <= maxSteps ? spb : maxSteps; }
/// The loop of a take holding notes from absolute step `first` to `last` (in
/// any order): the bars they touch, rounded up to 1, 2, 4..., never under `now`.
inline int takeLoopLength(int64_t first, int64_t last, int spb, int maxSteps, int now) {
	if (spb <= 0 || first < 0 || last < 0)
		return now;
	int want = first <= last ? takeLength(first, last, spb, maxSteps) : takeLength(last, first, spb, maxSteps);
	return want > now ? want : now;
}

// (lot 1212, longueurs) FREE TAKES (Fixed Length + Record, core/PlayWrite.hpp
// takeFree; the owner: "hors mesure, genre 25"). The take records as above;
// Record off then ends it where it is pressed, on the nearest step: its length
// is the steps from the bar of its first note to that press (25 steps, 37...),
// and what it holds is folded so that each absolute place x of the take keeps
// what was heard there (x % length gets x % loop). The loop starts again on
// the press. Longer than the machine holds (the loop went round): the bars, as
// above. Off (the default): as before, to the bar.

/// The first absolute step of a take whose first note fell on `first`.
inline int64_t takeFreeBase(int64_t first, int spb) { return first < 0 ? 0 : (spb > 0 ? first / spb * spb : first); }
/// The FREE length of a take (first note on absolute step `first`, Record off
/// on absolute step `off`, the next step to play), 0 when it has none (no note
/// yet, or longer than `maxSteps`: the bars then).
inline int takeFreeLength(int64_t first, int64_t off, int spb, int maxSteps) {
	if (first < 0 || off < 0)
		return 0;
	int64_t len = off - takeFreeBase(first, spb);
	return len >= 1 && len <= maxSteps ? static_cast<int>(len) : 0;
}
/// The steps `st` of a loop of `grown` steps folded into `len` steps from
/// absolute step `base` (each place x in [base, base + len): st[x % len] =
/// what st[x % grown] held); the steps from `len` to `grown` emptied to
/// `blank`. `tmp` holds `grown` steps (nothing allocated).
template <typename S>
inline void takeFreeFold(S* st, S* tmp, int grown, int64_t base, int len, const S& blank) {
	if (grown < 1 || len < 1)
		return;
	for (int i = 0; i < grown; i++)
		tmp[i] = st[i];
	for (int64_t x = base; x < base + len; x++)
		st[x % len] = tmp[x % grown];
	for (int i = len; i < grown; i++)
		st[i] = blank;
}

}  // namespace core
