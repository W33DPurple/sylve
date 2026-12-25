#pragma once
// (lot2012 mesure2) THE BAR OF THE RACK'S METER, step by step, for the rhythm
// machines (FORET, EPINE, GRAINE, RECOLTE, BRUME / FRICHE). A bar of a pattern
// is core::meter::stepsPerBar() sixteenths (12 in 3/4 and 6/8, 24 in 12/8, 20
// in 5/4, 14 in 7/8, 16 in 4/4). A grid written over the sixteen columns of a
// 4/4 bar is read through col44(): each step of the meter takes the column of
// the same ROLE (the downbeat, a beat, the off-beat, a sixteenth), never the
// column of the same number. In 4/4 every function is the identity of before
// (col44(M44, i) == i, isBeat == i % 4 == 0...): nothing moves there.
//
// The beats: a beat of 4 sixteenths is a quarter (simple), a beat of 6 is a
// dotted quarter (compound: three triplet eighths). In a beat of 6 the
// triplet eighths take the columns of the beat, its "e" and its "and" (the
// shuffle: a grid of eighths swings by itself), the sixteenths between them
// take none (the triplet feel: a rest unless a ratchet or a roll fills it).
#include "../core/Meter.hpp"

namespace barmap {

inline int clampM(int m) { return core::meter::clampId(m); }
/// Sixteenths in a bar of meter `m`.
inline int steps(int m) { return core::meter::def(clampM(m)).steps; }
/// The beat step `at` (taken in the bar) falls in, where it starts and how long it is.
inline int beatOf(int m, int at, int* start = nullptr, int* len = nullptr) {
	const core::meter::Def& d = core::meter::def(clampM(m));
	at = ((at % d.steps) + d.steps) % d.steps;
	int b = 0;
	for (int k = 1; k < d.beats; k++)
		if (at >= d.beatAt[k])
			b = k;
	if (start)
		*start = d.beatAt[b];
	if (len)
		*len = (b + 1 < d.beats ? d.beatAt[b + 1] : d.steps) - d.beatAt[b];
	return b;
}
/// Step `at` of a pattern (counted from its first step) begins a beat of the bar.
inline bool isBeat(int m, int at) {
	int s = 0;
	beatOf(m, at, &s);
	const int n = steps(m);
	return ((at % n) + n) % n == s;
}
/// Step `at` is in a beat of 6 sixteenths (three triplet eighths); `off` its place there.
inline bool ternaryAt(int m, int at, int* off = nullptr) {
	int s = 0, l = 4;
	beatOf(m, at, &s, &l);
	if (off) {
		const int n = steps(m);
		*off = ((at % n) + n) % n - s;
	}
	return l == 6;
}
/// The 4/4 beat each beat of the meter plays (its role): 3/4 = 1 2 4 (a backbeat
/// grid gives the waltz: the kick on 1, the snare on 2 and 3), 6/8 = 1 2 (two
/// dotted beats, the backbeat on the second), 12/8 = 1 2 3 4 (the shuffle, the
/// slow blues), 5/4 = 1 2 4 3 4 (3 + 2), 7/8 = 1 2 4 (2 + 2 + 3).
inline int beat44(int m, int b) {
	static const int8_t k[core::meter::kCount][6] = {
	    {0, 1, 2, 3, 0, 0}, {0, 1, 3, 0, 0, 0}, {0, 1, 0, 0, 0, 0}, {0, 1, 2, 3, 0, 0}, {0, 1, 3, 2, 3, 0}, {0, 1, 3, 0, 0, 0},
	};
	return k[clampM(m)][b < 0 || b > 5 ? 0 : b];
}
/// The column (0..15) of a 4/4 grid whose role step `at` of the bar plays; -1 = none
/// (a sixteenth between the triplet eighths of a beat of 6).
inline int col44(int m, int at) {
	int s = 0, l = 4;
	const int b = beatOf(m, at, &s, &l);
	const int n = steps(m);
	const int o = ((at % n) + n) % n - s;
	int c = 0;
	if (l == 6) {
		if (o & 1)
			return -1;
		c = o / 2;  // 0 the beat, 1 the "e" (the middle triplet), 2 the "and" (the shuffle)
	}
	else
		c = o < 4 ? o : 3;
	return beat44(m, b) * 4 + c;
}
/// Off the beat as a sixteenth is (a syncopation, the swing): the odd columns of a
/// simple beat, the middle triplet eighth of a beat of 6.
inline bool offAt(int m, int at) {
	int o = 0;
	if (ternaryAt(m, at, &o))
		return o == 2;
	return col44(m, at) % 2 == 1;
}
/// The first step of the last beat of the bar (12 in 4/4, 8 in 3/4, 6 in 6/8, 18 in 12/8).
inline int lastBeat(int m) {
	const core::meter::Def& d = core::meter::def(clampM(m));
	return d.beatAt[d.beats - 1];
}
/// The step of the k-th sixteenth (k = 0..3) of a beat starting at `start`: a simple beat
/// k itself; a beat of 6 its triplet eighths and the last sixteenth (0, 2, 4, 5).
inline int beatSub(int m, int start, int k) {
	static const int8_t t[4] = {0, 2, 4, 5};
	k = k < 0 ? 0 : (k > 3 ? 3 : k);
	return start + (ternaryAt(m, start) ? t[k] : k);
}
/// A pattern's length written in bars of meter `from`, as long in bars of meter `to`
/// (a length that is no whole number of bars stays as it is; at most `maxSteps`).
inline int relength(int len, int from, int to, int maxSteps) {
	const int f = steps(from), t = steps(to);
	if (len < f || len % f != 0 || f == t)
		return len;
	int bars = len / f;
	while (bars > 1 && bars * t > maxSteps)
		bars--;
	return bars * t > maxSteps ? len : bars * t;
}

}  // namespace barmap
