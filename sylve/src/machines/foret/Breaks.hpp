#pragma once
// (sons2, breaks) FORET — A BREAK ON A TRACK. Pure C++17, nothing allocated, no
// state: the same seed and settings give the same pattern
// (tests/test_breaks_foret.cpp).
//
// A track whose SAMPLE is a break (SampleData::isBreak: RECOLTE's loop and its
// hits, or a loop of the folders cut on its hits) plays one slice a hit: the
// step's SLICE lock (EXTRA 3 of SAMPLE; the NOTE of a held step on the Push).
// The rest of a step is the grammar of every step: REVERSE (a lock of EXTRA 2),
// TUNE (a lock), RATCH (a roll: the slice struck again), PROB, COND, MICRO.
//
//   asPlayed   the break as it was played: each slice on the sixteenth it
//              starts on (its bars over the track's length, 4 bars at most),
//              its velocity from its loudness. What an empty track gets when
//              a break arrives (Duplicate + Browse).
//   genBreak   GEN on such a track: the break chopped in the style of GEN
//              (its grids: Gen.hpp kGrid). Each sixteenth keeps the slice
//              played there when the dice say so (less with COMPLEX), else
//              takes a slice of the kind the style puts there (KICK on the
//              kick's places, SNARE on the backbeat, HAT between), the one
//              nearest its own place in the break first, the style's
//              backbone ('X') always of its kind; whole beats (never the
//              first of a bar) come from elsewhere in the break, a downbeat
//              from a downbeat, a backbeat from a backbeat (a re-arrangement,
//              more with COMPLEX); GHOSTS adds soft hats and snares, SWING pushes the
//              off-beats, FILLS writes a roll on the last beat (the snare
//              struck 2, 3, 4 times, rising, under the condition FILL), and
//              COMPLEX reverses a slice now and then and drops one a few
//              semitones.
//   mutateBreak MUTATE: a variation of the anchor, more at the end of the
//              phrase: a slice swapped for another of its kind, a hit moved,
//              a ratchet, a reverse, a ghost; the downbeat's kick and the
//              backbeat stay. HATS touches the hat slices only, PERC the
//              snares' ghosts, FILL the roll, ACCENTS the velocities.
#include "Gen.hpp"
#include "Mutate.hpp"
#include "SampleVoice.hpp"
#include "../recolte/BreakCut.hpp"

#include <cmath>
#include <cstdint>

namespace foret {

/// What GEN and MUTATE know of a break: its slices' kinds, places, loudness.
struct BreakMap {
	int n = 0;      // slices (0: no break)
	int bars = 1;
	uint8_t kind[kBreakSlices] = {};
	uint8_t at16[kBreakSlices] = {};
	float loud[kBreakSlices] = {};
};
inline BreakMap breakMapOf(const SampleData* d) {
	BreakMap m;
	if (!d || !d->isBreak())
		return m;
	m.n = d->nslices < kBreakSlices ? d->nslices : kBreakSlices;
	m.bars = d->bars > 0 ? d->bars : 1;
	for (int k = 0; k < m.n; k++) {
		m.kind[k] = d->sliceKind[k];
		m.at16[k] = d->slice16[k];
		m.loud[k] = d->sliceLoud[k];
	}
	return m;
}

namespace brk {

using breakcut::SK_HAT;
using breakcut::SK_KICK;
using breakcut::SK_SNARE;

// SLICE is EXTRA 3 of SAMPLE (TP_X3), REVERSE its EXTRA 2 (TP_X2): Library.hpp sampleInfo.
/// The slice step `s` plays (its lock), -1 = the track's own SLICE.
inline int stepSlice(const Step& s, int n) { return s.hasLock(TP_X3) ? sliceOfValue(s.lockValue(TP_X3), n) : -1; }
inline void setSlice(Step& s, int k) { s.setLock(TP_X3, sliceValue(k)); }
inline int velOf(float loud) { return gen::clampV(56 + static_cast<int>(loud * 71.f + 0.5f)); }
/// The slice of kind `kind` whose place in the break is nearest sixteenth
/// `at` (in a bar: the same place of another bar counts), the dice break the
/// ties and pick among the near ones; -1 = no slice of that kind.
inline int nearestOfKind(const BreakMap& m, int kind, int at, float die) {
	int best = -1, bestD = 1 << 20, count = 0;
	for (int k = 0; k < m.n; k++) {
		if (m.kind[k] != kind)
			continue;
		count++;
		int d = (m.at16[k] - at) % 16;
		d = d < 0 ? d + 16 : d;
		d = d > 8 ? 16 - d : d;
		d = d * 4 + static_cast<int>(die * 3.f * static_cast<float>((k * 7) % 5));  // a little dice in the ties
		if (d < bestD) {
			bestD = d;
			best = k;
		}
	}
	return count ? best : -1;
}
/// Any slice of kind `kind`, by the die (-1 = none).
inline int anyOfKind(const BreakMap& m, int kind, float die) {
	int count = 0;
	for (int k = 0; k < m.n; k++)
		count += m.kind[k] == kind;
	if (!count)
		return -1;
	int pick = static_cast<int>(die * static_cast<float>(count)) % count;
	for (int k = 0; k < m.n; k++)
		if (m.kind[k] == kind && pick-- == 0)
			return k;
	return -1;
}
/// The slice of the loudest of a kind (the backbeat's snare).
inline int loudestOfKind(const BreakMap& m, int kind) {
	int best = -1;
	for (int k = 0; k < m.n; k++)
		if (m.kind[k] == kind && (best < 0 || m.loud[k] > m.loud[best]))
			best = k;
	return best;
}
inline Step hit(int slice, int vel) {
	Step s;
	s.on = 1;
	s.vel = static_cast<uint8_t>(gen::clampV(vel));
	setSlice(s, slice);
	return s;
}

}  // namespace brk

/// The break as it was played on `tr` (its steps and Euclid replaced; its
/// ENERGY mode kept): the length of its bars (64 steps at most).
inline void asPlayed(Track& tr, const BreakMap& m) {
	tr.clearForGen();
	int len = m.bars * 16;
	tr.length = static_cast<uint8_t>(len < 1 ? 16 : (len > kSteps ? kSteps : len));
	for (int k = 0; k < m.n; k++) {
		int i = m.at16[k];
		if (i >= tr.length || tr.steps[i].on)
			continue;
		tr.steps[i] = brk::hit(k, brk::velOf(m.loud[k]));
	}
}

/// GEN of a break on track `t`: `length` sixteenths in the style of `g`, in
/// bars of 16 (the break's own bars, 4/4).
inline void genBreak16(Track& tr, int t, const BreakMap& m, const GenSettings& g, int length) {
	using namespace brk;
	length = length < 1 ? 16 : (length > kSteps ? kSteps : length);
	if (m.n < 2) {
		tr.clearForGen();
		tr.length = static_cast<uint8_t>(length);
		return;
	}
	// The break as played, over `length` (looped, or cut).
	Track played;
	asPlayed(played, m);
	int plen = played.length < 1 ? 16 : played.length;
	tr.clearForGen();
	tr.length = static_cast<uint8_t>(length);
	int style = g.style < kGenStyles ? static_cast<int>(g.style) : static_cast<int>(GS_BREAK);
	// (lot2012 foret2) the grid GEN draws for the pattern (kGridAlt), as the other tracks'
	const int var = gridVarOf(g);
	const char* gk = gen::gridOf(style, var, GR_KICK);
	const char* gs = gen::gridOf(style, var, GR_SNARE);
	const char* gh = gen::gridOf(style, var, GR_HAT);
	float keepPlayed = 0.85f - 0.6f * g.complex;   // a sixteenth keeps what the break played there
	float rearrange = 0.1f + 0.5f * g.complex;      // a beat taken from elsewhere in the break
	float hatScale = 0.25f + 1.5f * g.density;
	int swingMicro = static_cast<int>(g.swing * 8.f + 0.5f);
	int backbeat = loudestOfKind(m, SK_SNARE);
	for (int beat = 0; beat * 4 < length; beat++) {
		// The source of this beat in the break: its own, or another beat of the
		// same place in the bar (a downbeat's for a downbeat: the groove holds).
		int src = (beat * 4) % plen;
		if (beat % 4 != 0 && genDice(g.seed, t, beat, 700) < rearrange && plen >= 8) {  // the bar's first beat stays its own
			int beats = plen / 4;
			int other = static_cast<int>(genDice(g.seed, t, beat, 701) * static_cast<float>(beats)) % beats;
			if ((other % 2) != (beat % 2))
				other = (other + 1) % beats;
			src = other * 4;
		}
		for (int j = 0; j < 4 && beat * 4 + j < length; j++) {
			int i = beat * 4 + j, at = i % 16, bar = i / 16;
			float d = genDice(g.seed, t, i, 710 + bar), dv = genDice(g.seed, t, i, 720 + bar);
			const Step& was = played.steps[(src + j) % plen];
			Step s;
			if (was.on && d < keepPlayed)
				s = was;
			else {
				// The style's places: kick, snare, hat, with their chances.
				float pk = mut::gridChance(gk[at]), ps = mut::gridChance(gs[at]), ph = mut::gridChance(gh[at]) * hatScale;
				float r = genDice(g.seed, t, i, 730 + bar) * (pk + ps + ph + 0.35f);
				int kind = r < pk ? SK_KICK : r < pk + ps ? SK_SNARE : r < pk + ps + ph ? SK_HAT : -1;
				if (kind >= 0) {
					int k = kind == SK_SNARE && (at == 4 || at == 12) && backbeat >= 0 ? backbeat : nearestOfKind(m, kind, at, dv);
					if (k < 0)
						k = nearestOfKind(m, kind == SK_HAT ? SK_SNARE : SK_HAT, at, dv);
					if (k >= 0)
						s = hit(k, kind == SK_HAT ? 70 + static_cast<int>(dv * 20.f) : (at % 4 == 0 ? 112 : 96));
				}
			}
			// The style's backbone ('X': the kick on the one, the snare on the
			// backbeat): that kind there, whatever the dice kept.
			int spine = gk[at] == 'X' ? SK_KICK : gs[at] == 'X' ? SK_SNARE : -1;
			if (spine >= 0) {
				int k = s.on ? stepSlice(s, m.n) : -1;
				if (k < 0 || m.kind[k] != spine) {
					int o = spine == SK_SNARE && backbeat >= 0 ? backbeat : nearestOfKind(m, spine, at, dv);
					if (o >= 0) {
						Step keepLocks = s;
						s = hit(o, 116);
						s.micro = keepLocks.micro;
					}
				}
			}
			// GHOSTS: a soft hat or snare in an empty off-beat.
			if (!s.on && at % 2 == 1 && genDice(g.seed, t, i, 740 + bar) < g.ghosts * 0.5f) {
				int k = anyOfKind(m, dv < 0.6f ? SK_HAT : SK_SNARE, genDice(g.seed, t, i, 741));
				if (k >= 0)
					s = hit(k, 40);
			}
			if (!s.on)
				continue;
			// COMPLEX: a slice backwards now and then (never the downbeat), one lower.
			if (at != 0 && genDice(g.seed, t, i, 750 + bar) < g.complex * 0.12f)
				s.setLock(TP_X2, 1.f);
			if (at != 0 && genDice(g.seed, t, i, 760 + bar) < g.complex * 0.06f) {
				static const int kDrops[3] = {-2, -5, -12};
				int semis = kDrops[static_cast<int>(genDice(g.seed, t, i, 761) * 3.f) % 3];
				s.setLock(TP_TUNE, 0.5f + static_cast<float>(semis) / 48.f);
			}
			if (at % 2 == 1)
				s.micro = static_cast<int8_t>(swingMicro);
			// COMPLEX at its top: a roll of two on a hat.
			if (g.complex > 0.6f && genDice(g.seed, t, i, 770 + bar) < (g.complex - 0.6f) * 0.4f)
				s.ratchet = 2;
			tr.steps[i] = s;
		}
	}
	// FILLS: the last beat a roll of the snare, rising, under FILL.
	int roll = backbeat >= 0 ? backbeat : anyOfKind(m, SK_SNARE, 0.5f);
	if (g.fills > 0.f && roll >= 0 && length >= 4) {
		for (int k = 0; k < 4; k++) {
			int i = length - 4 + k;
			if (genDice(g.seed, t, i, 780) >= g.fills * 0.9f)
				continue;
			Step s = hit(roll, 70 + 16 * k);
			s.cond = COND_FILL;
			s.ratchet = static_cast<uint8_t>(k == 3 && g.fills > 0.5f ? (g.fills > 0.8f ? 4 : 3) : k >= 2 ? 2 : 1);
			tr.steps[i] = s;
		}
	}
}

/// GEN of a break on track `t`: `length` sixteenths in the style of `g`.
/// (lot2012 mesure3) In the rack's meter (g.meter, not 4/4) and a length of its
/// whole bars: drawn in bars of 16 (the break is cut in 4/4), then each step of
/// a bar of the meter takes the column of its role (barmap::col44: the waltz in
/// 3/4, the two dotted beats of 6/8, the triplet eighths), the sixteenths
/// between triplet eighths empty and the triplets unswung. 4/4: as before.
inline void genBreak(Track& tr, int t, const BreakMap& m, const GenSettings& g, int length) {
	const int mid = core::meter::clampId(g.meter);
	const int spb = barmap::steps(mid);
	length = length < 1 ? 16 : (length > kSteps ? kSteps : length);
	if (mid == core::meter::M44 || length % spb != 0 || m.n < 2) {
		genBreak16(tr, t, m, g, length);
		return;
	}
	const int bars = length / spb;
	const int bars16 = bars * 16 > kSteps ? kSteps / 16 : bars;
	Track src = tr;
	genBreak16(src, t, m, g, bars16 * 16);
	uint8_t emode = tr.emode;
	tr = src;
	for (int i = 0; i < kSteps; i++)
		tr.steps[i] = Step();
	tr.emode = emode;
	tr.length = static_cast<uint8_t>(length);
	for (int i = 0; i < length; i++) {
		const int at = i % spb, c = barmap::col44(mid, at);
		if (c < 0)
			continue;
		Step s = src.steps[((i / spb) % bars16) * 16 + c];
		if (barmap::ternaryAt(mid, at))
			s.micro = 0;
		tr.steps[i] = s;
	}
}

/// MUTATE of a break on track `t`: `tr` becomes a variation of `anchor`.
inline void mutateBreak(Track& tr, const Track& anchor, int t, const BreakMap& m, const GenSettings& g, float amount, uint32_t seed, int kind) {
	using namespace brk;
	tr = anchor;
	const float a = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	const int n = tr.length < 1 ? 1 : tr.length;
	if (m.n < 2 || a <= 0.f)
		return;
	// (lot2012 mesure3) a track in whole bars of the rack's meter (not 4/4): its bars,
	// its beats and off-beats, the grid's column of each step's role (barmap::col44)
	const int mid = core::meter::clampId(g.meter);
	const int cycle = mid != core::meter::M44 && n % barmap::steps(mid) == 0 ? barmap::steps(mid) : 16;
	const bool mm = cycle != 16;
	auto col = [&](int at) { return mm ? barmap::col44(mid, at) : at; };
	auto offAt = [&](int at) { return mm ? barmap::offAt(mid, at) : at % 2 == 1; };
	auto swingAt = [&](int at) { return offAt(at) && !(mm && barmap::ternaryAt(mid, at)); };
	auto phrase = [&](int i) {
		if (n <= cycle)
			return i < n / 2 ? 0.35f : i >= n - 4 ? 1.f : 0.75f;
		int bar = i / cycle, bars = (n + cycle - 1) / cycle;
		return bar == 0 ? 0.2f : bar == bars - 1 ? ((i % cycle) >= cycle / 2 ? 1.f : 0.7f) : 0.45f;
	};
	auto dice = [&](int i, int salt) { return genDice(seed, t, i, 800 + salt); };
	const int style = g.style < kGenStyles ? static_cast<int>(g.style) : static_cast<int>(GS_BREAK);
	const int gv = gridVarOf(g);
	bool changed = false;
	int swingMicro = static_cast<int>(g.swing * 8.f + 0.5f);
	if (kind == MF_FILL) {
		int roll = loudestOfKind(m, SK_SNARE);
		if (roll < 0)
			roll = 0;
		int len = a > 0.6f ? 8 : 4;
		len = len > n ? n : len;
		for (int k = 0; k < len; k++) {
			int i = n - len + k;
			bool last = k == len - 1;
			int hat = anyOfKind(m, SK_HAT, dice(i, 1));
			Step s = hit(k % 2 && len == 8 && hat >= 0 ? hat : roll, 60 + (66 * k) / (len > 1 ? len - 1 : 1));
			s.ratchet = static_cast<uint8_t>(last ? (a > 0.8f ? 4 : a > 0.4f ? 3 : 2) : k >= len - 2 ? 2 : 1);
			tr.steps[i] = s;
			changed = true;
		}
	}
	else {
		for (int i = 0; i < n; i++) {
			Step& s = tr.steps[i];
			const int at = i % cycle, c44 = col(at);
			float c = a * phrase(i);
			float d = dice(i, 0), dv = dice(i, 1);
			int k = stepSlice(s, m.n);
			int sk = k >= 0 ? m.kind[k] : -1;
			bool spine = s.on && ((at == 0 && sk == SK_KICK) || ((c44 == 4 || c44 == 12) && sk == SK_SNARE));
			// (lot2012 foret2) and the backbone of the grid of kGridAlt the pattern was drawn on
			// (kGrid's: as before, the one and the backbeat)
			if (gv > 0 && s.on && !spine && (sk == SK_KICK || sk == SK_SNARE) && c44 >= 0) {
				const char ch = gen::gridOf(style, gv, sk == SK_KICK ? GR_KICK : GR_SNARE)[c44];
				spine = ch == 'X' || ch == 'x';
			}
			if (kind == MF_ACCENTS) {
				if (s.on && s.vel < 124 && d < c * 1.2f) {
					const bool onBeat = mm ? barmap::isBeat(mid, at) : at % 4 == 0;
				int v = onBeat ? 100 + static_cast<int>(dv * 27.f) : !offAt(at) ? 82 + static_cast<int>(dv * 26.f) : 45 + static_cast<int>(dv * 35.f);
					s.vel = static_cast<uint8_t>(gen::clampV(s.vel == 40 ? 40 + static_cast<int>(dv * 20.f) : v));
					changed = true;
				}
				continue;
			}
			bool touch = kind == MF_HATS ? sk == SK_HAT || (!s.on && offAt(at)) : kind == MF_PERC ? sk == SK_SNARE || (!s.on && offAt(at)) : true;
			if (!touch)
				continue;
			if (s.on) {
				if (spine)
					continue;  // the downbeat's kick and the backbeat stay
				if (kind != MF_PERC && d < c * 0.25f && sk >= 0) {
					// Another slice of its kind.
					int o = anyOfKind(m, sk, dv);
					if (o >= 0 && o != k) {
						setSlice(s, o);
						changed = true;
					}
				}
				else if (d < c * 0.35f) {
					int to = dv < 0.5f ? i - 1 : i + 1;
					if (to >= 0 && to < n && !tr.steps[to].on && to % cycle != 0 && col(to % cycle) >= 0) {
						tr.steps[to] = s;
						tr.steps[to].micro = static_cast<int8_t>(swingAt(to % cycle) ? swingMicro : 0);
						s = Step();
						changed = true;
						if (to > i)
							i++;
					}
				}
				else if (d < c * 0.45f && sk != SK_KICK) {
					s.ratchet = static_cast<uint8_t>(s.ratchet >= 2 ? 1 : (dv < 0.7f ? 2 : 3));
					changed = true;
				}
				else if (d < c * 0.52f) {
					if (s.hasLock(TP_X2))
						s.clearLock(TP_X2);
					else
						s.setLock(TP_X2, 1.f);
					changed = true;
				}
				continue;
			}
			// An empty off-beat: a ghost of a hat (HATS), a snare (PERC), either.
			if (offAt(at) && d < c * 0.25f) {
				int want = kind == MF_HATS ? SK_HAT : kind == MF_PERC ? SK_SNARE : (dv < 0.6f ? SK_HAT : SK_SNARE);
				int o = anyOfKind(m, want, dice(i, 2));
				if (o >= 0) {
					s = hit(o, kind == MF_HATS ? 60 + static_cast<int>(dv * 20.f) : 40);
					s.micro = static_cast<int8_t>(swingAt(at) ? swingMicro : 0);
					changed = true;
				}
			}
		}
	}
	if (changed)
		tr.pulses = 0;
	else
		tr = anchor;
}

}  // namespace foret
