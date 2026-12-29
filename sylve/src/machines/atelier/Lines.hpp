#pragma once
// (lot2012 styles3) THE LINES OF ATELIER'S GEN OF NOTES (the rack's GEN, a scene's).
// Before: one rhythm a style (TECHNO = TRANCE, JAZZ = CLASSIC) and one contour for
// all, four draws in all. Now each style has its rhythms (a bar of 16, 'x' a hit,
// 'o' a soft one half of the time, '.' a rest) and its contours (eight degrees of a
// scale of seven, read in turn by the hits), all figures of its genre; the seed draws
// one of each, where the contour starts (the styles that turn round), and now and
// then the last note of the line leads back to its start.
// FREE has no table: each step by its die, a walk of steps and leaps.
// Pure C++17, nothing allocated; needs Atelier.hpp (Dice, AStyle).
#include "../../core/GenFresh.hpp"
#include "../../core/Liberty.hpp"
#include "../../core/Meter.hpp"
#include "../../core/MeterGen.hpp"
#include "../../theory/Theory.hpp"

#include <algorithm>
#include <cstdint>

namespace atelier {
/// One degree of the mood up (dir > 0) or down from key `k`.
inline int scaleStep(const theory::Scale& sc, int root, int k, int dir) {
	for (int j = 1; j <= 12; j++) {
		const int x = k + (dir > 0 ? j : -j);
		for (int d = 0; d < sc.size; d++)
			if (theory::floorMod(theory::degreePitch(sc, root, d, 0) - x, 12) == 0)
				return x < 0 || x > 127 ? k : x;
	}
	return k;
}
namespace lines {

constexpr int kRhythms = 6, kContours = 6, kNotes = 8;

struct StyleLines {
	const char* rhythm[kRhythms];
	int8_t contour[kContours][kNotes];
	uint8_t turns;           // the contour starts on one of its first `turns` notes
	uint8_t gateLo, gateHi;  // the gate, quarters of a step (16 at most)
};

inline const StyleLines& of(int st) {
	static const StyleLines k[kStyles] = {
		// PSY: rolling between the kicks (none on 1-5-9-13), the root and one colour
		{{".xxx.xxx.xxx.xxx", ".xx..xx..xx..xxo", "..x..x.x..x..x.x", ".xxx..xx.xxx..xx", "..xx..xx..xx.xxx", "..x...x...x.x.xx"},
		 {{0, 0, 0, 0, 0, 0, 1, 0}, {0, 0, 4, 0, 0, 2, 0, 0}, {0, 0, 0, 7, 0, 0, 4, 1}, {0, 2, 0, 4, 0, 2, 0, 7}, {0, 0, 7, 0, 0, 7, 0, 1}, {0, 1, 0, 0, 2, 0, 1, 0}},
		 4, 1, 3},
		// CHILL: few notes, wide, a breath after each phrase
		{{"x.....x.....x...", "x..x......x.....", "......x...x...x.", "x.......x..x....", "..x.....x.....x.", "x.....x...x...o."},
		 {{0, 4, 2, 6, 4, 8, 7, 4}, {7, 4, 6, 2, 4, 0, 2, 4}, {4, 6, 8, 7, 4, 2, 0, 2}, {2, 4, 7, 6, 4, 2, 4, 0}, {0, 2, 6, 4, 7, 9, 8, 4}, {8, 7, 4, 2, 6, 4, 2, 0}},
		 4, 4, 12},
		// TECHNO: a cell of one or two notes that comes back (3/16, the off-beat stab)
		{{"x..x..x..x..x..x", "x...x.x...x.x...", "..x...x...x...x.", "x..x..x.x..x..x.", "..x..x....x..x..", "x.x...x.x.x...x."},
		 {{0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 2, 0, 0, 2, 0, 0}, {0, 0, 0, 6, 0, 0, 0, 6}, {0, 0, 4, 0, 0, 4, 0, 0}, {0, 7, 0, 0, 7, 0, 0, 7}, {0, 0, 0, 0, 2, 2, 0, 0}},
		 2, 1, 3},
		// FREE: no table (below)
		{{}, {}, 1, 1, 6},
		// DARK: broken, low steps, the semitone and the tritone of the scale
		{{"x......x..x.....", "...x..x....x..x.", "x..x...x.x......", "x.....x..x....x.", ".x..x...x.x....o", "x..x......xx...."},
		 {{0, 1, 0, -1, 0, 1, 3, 0}, {0, -1, -2, 0, 1, 0, -1, -3}, {0, 4, 3, 1, 0, 4, 3, 1}, {0, 0, 1, 0, 0, -1, 0, 1}, {3, 1, 0, -1, 0, 1, 0, 0}, {0, 5, 4, 0, 1, 0, 5, 4}},
		 3, 2, 6},
		// AMBIENT: one to three long notes a bar, open intervals
		{{"x...............", "x.......x.......", "x...........x...", "....x.......x...", "x.....x.........", "x.......x...x..."},
		 {{0, 4, 7, 8, 4, 2, 7, 4}, {7, 4, 8, 6, 4, 9, 7, 2}, {4, 7, 6, 2, 4, 8, 7, 0}, {2, 6, 4, 9, 7, 4, 2, 0}, {8, 4, 7, 2, 6, 4, 0, 4}, {0, 2, 4, 7, 9, 8, 4, 2}},
		 8, 12, 16},
		// ACID: the 303's sixteenths and their holes, the octave, the step above
		{{"x.xx.xx.x.xx.xxx", "xx.x.xx.xx.x.xxo", "x.xxx.x.xx.x.xx.", "xxx.xx.xx.xxx.x.", "x..xx.xx..xx.xx.", "xxxxx.xxxxxx.x.x"},
		 {{0, 0, 7, 0, 1, 0, 0, 7}, {0, 7, 0, 2, 0, 0, 4, 0}, {0, 0, 3, 0, 7, 0, 1, 0}, {0, 4, 0, 7, 0, 6, 0, 2}, {0, 0, 0, 7, 6, 0, 0, 1}, {0, 2, 0, 0, 7, 4, 0, 0}},
		 4, 1, 3},
		// HOUSE: the off-beat, the organ's syncopes (3-3-4-3-3), the minor seventh chord
		{{"..x...x...x...x.", "x..x..x...x..x..", "..xx..x...xx..x.", "x.....x..x....x.", "...x..x..x..x...", "x..x...x..x...xo"},
		 {{0, 4, 6, 4, 0, 2, 4, 6}, {0, 0, 4, 2, 0, 0, 6, 4}, {4, 6, 4, 2, 4, 0, 2, 4}, {0, 2, 4, 6, 7, 6, 4, 2}, {7, 6, 4, 6, 7, 4, 2, 0}, {0, 7, 6, 4, 0, 7, 4, 2}},
		 4, 1, 4},
		// FUNK: the one, the sixteenths that answer, the octave and the seventh
		{{"x..x..x.x..x.xo.", "x.x...xx..x..x..", "x..xx..x..x.x.x.", "x.....xx.x.x..x.", "x.xx..x...xx..x.", "x..x....x.xx.x.."},
		 {{0, 0, 7, 6, 4, 0, 6, 7}, {0, 7, 0, 4, 6, 0, 2, 3}, {0, 2, 3, 4, 0, 6, 7, 0}, {0, 0, 6, 7, 0, 4, 3, 2}, {7, 6, 4, 3, 2, 0, 0, 6}, {0, 4, 0, 6, 0, 7, 6, 4}},
		 2, 1, 3},
		// JAZZ: phrases of eighths that start off the beat, the Charleston, chromatic-looking runs
		{{"x.x.x.x...x.x.x.", "..x.x.x.x.x.x...", "x.....x...x.x...", "..x...x.x.x...x.", "x.x...x.x.x.x...", "......x.x.x.x.x."},
		 {{0, 2, 4, 6, 8, 7, 5, 3}, {4, 3, 2, 1, 0, 2, 4, 6}, {6, 4, 5, 3, 4, 2, 3, 1}, {2, 4, 6, 8, 6, 5, 4, 2}, {8, 6, 7, 5, 6, 4, 2, 0}, {0, 1, 2, 4, 6, 5, 4, 6}},
		 2, 2, 4},
		// CLASSIC: regular figures, on the beat; broken triads, the scale, the cadence
		{{"x...x...x...x...", "x.x.x.x.x.x.x.x.", "x...x.x.x...x.x.", "x.......x...x...", "x.....x.x.....x.", "x...x...x.x.x..."},
		 {{0, 4, 2, 4, 0, 4, 2, 4}, {0, 2, 4, 7, 4, 2, 0, 0}, {0, 1, 2, 3, 4, 3, 2, 1}, {7, 6, 5, 4, 3, 2, 1, 0}, {0, 2, 4, 2, 3, 5, 4, 2}, {4, 2, 0, 2, 4, 5, 4, 1}},
		 1, 3, 4},
		// SWING: the riffs of the big band, the sixth chord, call and answer
		{{"x...x.x...x.x...", "..x.x...x.x.x...", "x.x...x.x.x...x.", "....x.x.....x.x.", "x...x...x.x.x.o.", "..x...x.x...x.x."},
		 {{0, 2, 4, 5, 4, 2, 0, 2}, {4, 5, 7, 5, 4, 5, 2, 0}, {0, 0, 2, 4, 5, 5, 4, 2}, {7, 5, 4, 2, 4, 2, 0, 0}, {2, 4, 2, 4, 5, 7, 5, 4}, {4, 4, 5, 4, 2, 0, 2, 4}},
		 2, 2, 3},
		// LO-FI: late, sparse, the ninth and the seventh
		{{"x.....x...x.....", "...x..x.....x...", "x..x......x..x..", "x......x..x.....", "..x...x..x......", "x.....xo....x..."},
		 {{4, 6, 8, 6, 4, 2, 4, 1}, {8, 6, 4, 2, 6, 4, 1, 2}, {2, 4, 6, 4, 8, 7, 6, 4}, {0, 4, 6, 8, 6, 4, 2, 4}, {6, 4, 2, 1, 2, 4, 6, 8}, {4, 2, 4, 6, 7, 6, 4, 2}},
		 4, 3, 8},
		// TRANCE: the arpeggio that rolls (sixteenths, the gate's holes), the chord and its octave
		{{"x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx", "..xx..xx..xx..xx", "x.xxx.xxx.xx.xx.", "x.xx.xx.x.xx.xx.", ".xxx.xxx.xxx.xxx"},
		 {{0, 2, 4, 7, 4, 2, 4, 7}, {0, 4, 7, 9, 7, 4, 2, 4}, {7, 4, 2, 0, 2, 4, 7, 9}, {0, 7, 4, 7, 2, 7, 4, 7}, {4, 7, 4, 2, 4, 7, 9, 7}, {0, 2, 4, 2, 5, 4, 2, 4}},
		 4, 1, 3},
		// DUB: the skank on the off-beats or on 2 and 4, one or two notes of the chord
		{{"..x...x...x...x.", "....x.......x...", "....x..x....x...", "......x.......x.", "....x.x.....x..o", "..x...x......x.."},
		 {{4, 4, 4, 4, 2, 2, 2, 2}, {0, 0, 0, 0, 4, 4, 2, 2}, {4, 2, 4, 2, 4, 2, 4, 2}, {7, 7, 4, 4, 7, 7, 4, 4}, {0, 4, 0, 4, 6, 4, 6, 4}, {2, 2, 0, 0, 2, 2, 4, 4}},
		 4, 1, 3},
		// DNB: the two-step's long notes and their syncopes, the minor chord
		{{"x.........x.....", "x..x......x..x..", "x.....x...x...x.", "..x..x..x.....x.", "x......x..x....x", "x..x..x...x....."},
		 {{0, 0, 6, 4, 0, 2, 4, 6}, {0, 4, 6, 7, 4, 2, 0, 6}, {7, 6, 4, 2, 4, 6, 4, 0}, {0, 2, 0, 4, 0, 6, 4, 2}, {4, 2, 0, 0, 6, 4, 2, 0}, {0, 7, 4, 6, 2, 4, 0, 0}},
		 4, 2, 6},
		// BREAKS: the amen's syncopes, short riffs
		{{"x..x...x..x.x...", "x.x...x..x..x..x", "x..x..x...xx..x.", "..x..x.x...x..x.", "x......xx..x..xo", "x.x..x....x..x.."},
		 {{0, 0, 3, 0, 4, 3, 0, 6}, {0, 7, 0, 6, 0, 4, 3, 2}, {0, 3, 4, 0, 6, 4, 3, 0}, {4, 3, 0, 0, 3, 4, 6, 7}, {0, 0, 7, 0, 0, 6, 4, 3}, {0, 2, 3, 0, 2, 3, 4, 0}},
		 2, 1, 4},
		// GARAGE: the two-step's skips, the stab pushed before the beat
		{{"..x..x....x..x..", "x..x......x..x..", "...x..x....x..x.", "..x....x..x..x..", "x.....x..x...x.o", "...x...x.x...x.."},
		 {{0, 4, 6, 4, 2, 4, 6, 8}, {6, 4, 2, 4, 6, 4, 0, 2}, {0, 0, 2, 4, 0, 0, 6, 4}, {4, 6, 7, 6, 4, 2, 4, 0}, {8, 6, 4, 6, 8, 7, 4, 2}, {2, 4, 2, 0, 4, 6, 4, 2}},
		 4, 1, 3},
		// AMAPIANO: the log drum: nothing on the one, the pushed sixteenths, falls to the root
		{{"...x..x...x..x..", "..x...xx...x..x.", "...xx.....x.xx..", "..x..x..x..x.xx.", "...x..xx..xx...x", "......xx.x.x..xo"},
		 {{0, 0, 4, 0, 6, 4, 0, 2}, {4, 2, 0, 0, 4, 2, 0, -1}, {0, 7, 4, 0, 0, 6, 4, 0}, {0, 2, 0, 4, 2, 0, -1, 0}, {7, 6, 4, 2, 0, 0, 4, 0}, {0, 0, 0, 4, 6, 7, 4, 0}},
		 2, 1, 5},
	};
	return k[st < 0 || st >= kStyles ? 0 : st];
}

/// A line drawn: the rhythm of the sixteen of 4/4 and what the hits read of the contour.
struct Draw {
	int rhythm = 0, contour = 0, turn = 0, end = 0;
	char grid[17] = {};        // the bar
	char answer[17] = {};      // every second bar: its second half another rhythm's
};
inline Draw draw(int st, Dice& d) {
	Draw w;
	if (st == AS_FREE) {
		for (char* g : {w.grid, w.answer})
			for (int q = 0; q < 16; q++)
				g[q] = d.below(100) < (q % 4 == 0 ? 50 : q % 2 == 0 ? 42 : 26) ? 'x' : '.';
		return w;
	}
	const StyleLines& s = of(st);
	w.rhythm = d.below(kRhythms);
	w.contour = d.below(kContours);
	w.turn = s.turns > 1 ? d.below(s.turns) : 0;
	w.end = d.below(8);
	const char* other = s.rhythm[(w.rhythm + 1 + d.below(kRhythms - 1)) % kRhythms];
	for (int q = 0; q < 16; q++) {
		char c = s.rhythm[w.rhythm][q], a = q < 8 ? c : other[q];
		const bool soft = d.below(2) == 0;
		w.grid[q] = c == 'o' && !soft ? '.' : c;
		w.answer[q] = a == 'o' && !soft ? '.' : a;
	}
	return w;
}
/// The hit ('x', 'o', '.') of step `j` of a bar of meter `meter`: the sixteenth of its
/// role (core::metergen), the last eighth of a dotted beat the "a" when its own is silent.
inline char at(const char* grid, int meter, int j, int* q16) {
	int alt = -1;
	int q = core::metergen::srcStep(meter, j, &alt);
	if (q >= 0 && grid[q] == '.' && alt >= 0)
		q = alt;
	*q16 = q;
	return q < 0 ? '.' : grid[q];
}

/// (1.6) The steps of a line GEN writes in an empty pattern of `len` steps (draw law 2): two bars, four in
/// the slow styles, instead of one that looped; a length chosen (`byHand`: the last one) stays.
inline int freshLen(int len, int byHand, int st) {
	const int bar = core::metergen::barLength(16, kSeqSteps);
	if (len == byHand || len != bar)
		return len;
	const bool slow = st == AS_CHILL || core::genfresh::slowStyle(kStyleNames[st < 0 || st >= kStyles ? 0 : st]);
	return bar * std::max(1, std::min(slow ? 4 : 2, kSeqSteps / bar));
}
/// A line of style `st` written in `line` (its length is set): GEN of notes of ATELIER and of LISIERE.
template <class Scale>
inline void write(Pattern& line, int st, int base, Dice& d, core::Liberty& freedom, const Scale& scale, int root) {
	// (lot2012 styles3) The style's rhythms and contours (Lines.hpp), written on the
	// sixteen of 4/4, then projected by beat role; a longer line: every second bar answers.
	const int meter = core::meter::id();
	const int bar = core::metergen::barSteps(meter);
	const bool inBars = line.len % bar == 0;
	const StyleLines& sl = of(st);
	const Draw w = draw(st, d);
	int n = 0, last = -1, walk = 0;
	auto hit = [&](int i, int j, char h, bool struck) {
		int deg;
		if (st == AS_FREE) {
			walk += d.below(3) ? d.below(5) - 2 : d.below(11) - 5;
			walk = walk < -3 ? walk + 5 : walk > 9 ? walk - 5 : walk;
			deg = walk;
			n++;
		}
		else
			deg = sl.contour[w.contour][(w.turn + n++) % kNotes];
		auto& step = line.s[i];
		deg = theory::progressionDegree(scale, freedom.degree(deg));
		step.note[0] = static_cast<int8_t>(std::max(0, std::min(127, base + theory::degreePitch(scale, root, deg, 0))));
		step.vel = static_cast<uint8_t>((h == 'o' && struck ? 52 : j % 4 ? 74 : 97) + d.below(20));
		step.gate = static_cast<uint8_t>(sl.gateLo + d.below(sl.gateHi - sl.gateLo + 1));
		last = i;
	};
	for (int i = 0; i < line.len; i++) {
		int j = i % 16;
		const char* g = (i / (inBars ? bar : 16)) % 2 ? w.answer : w.grid;
		const char h = inBars ? at(g, meter, i % bar, &j) : g[j];
		if (j < 0 || (h == '.' && !freedom.roll(0.17f)))
			continue;
		if (n > 0 && freedom.roll(0.2f))
			continue;
		hit(i, j, h, h != '.');
	}
	// A bar whose places are all on a beat the meter leaves out: the style's first
	// rhythm that has some there, else the one.
	for (int r = 0; r < kRhythms && !n && st != AS_FREE; r++)
		for (int i = 0; i < line.len && inBars; i++) {
			int j = 0;
			if (at(sl.rhythm[r], meter, i % bar, &j) == 'x')
				hit(i, j, 'x', true);
		}
	if (!n)
		hit(0, 0, 'x', true);
	// The last note leads back to the first now and then: the fifth, the step above.
	else if (n > 2 && w.end < 3 && st != AS_FREE) {
		const int deg = theory::progressionDegree(scale, w.end == 0 ? 4 : w.end == 1 ? 1 : 6);
		line.s[last].note[0] = static_cast<int8_t>(std::max(0, std::min(127, base + theory::degreePitch(scale, root, deg, 0))));
	}
}

}  // namespace lines
}  // namespace atelier
