#pragma once
// GRAINE: GEN and MUTATE (step 3). Pure C++17, nothing allocated
// (tests/test_lot1212_graine_gen.cpp).
//
//   GEN SEQ    each track whose slot holds a file gets a phrase in the style:
//              TRANCHES = its slices rearranged on the sixteenths (Slicex,
//              Autobreak: the order of the loop kept where the dice say so,
//              a slice swapped, repeated, rolled, a ghost softer); ONE = a
//              few hits of its cue points where the style puts them (the
//              offbeats of psy, the ones of dub); BOUCLE = launched on its
//              first step, its track as long as its bars; NOTES = a short
//              phrase of degrees of Core's key.
//   GEN SOUNDS each slot not locked: filter, its envelope (muffled or open),
//              hold, decay, drive, pan, sends drawn in the style's ranges.
//   MUTATE     the knobs move a little around where they are (the amount);
//              the phrases keep their start and vary their END (the last
//              quarter of each track): "keep the phrase, vary the end".
#include "Params.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../MeterGrid.hpp"  // (lot2012 mesure2) a bar of the rack's meter

#include <cmath>
#include <cstdint>

namespace graine {

/// What GEN needs to know of a slot's file.
struct SlotInfo {
	bool has = false;
	int bars = 0;       // its bars on the tempo (0 = no tempo)
	int steps = 0;      // their sixteenths (0 = 16 a bar)
	float seconds = 0.f;
	float low = 0.f;    // (corr rythme, C12) the part of its power under 150 Hz (0..1): a kick
	int cues = kSlicesMax;  // the slices its file really gives (CUT on ATTACKS: fewer than SLICES when it has fewer)
	const float* band = nullptr;  // (lot 20) its power by octaves (SlotBuf::band), null = not known
	float loud = 0.f;             // and its loudest 50 ms, rms
	float rise = 0.f, tail = 1.f; // SlotBuf::rise, tail
};
/// (corr rythme, C12, E13) A slot GEN treats as the kick: a short file (2 s at
/// most) played ONE, half its power or more under 150 Hz, or one the hand
/// gave the role HIT with a third of it there.
inline bool genKickSlot(const Sound& s, const SlotInfo& i) {
	if (!i.has || s.step(K_MODE) != M_ONE || i.seconds > 2.f)
		return false;
	return i.low >= 0.5f || (s.step(K_ROLE) == RO_HIT && i.low >= 0.33f);
}
/// (lot 20) How far from the middle the dice may put a slot: a kick, a bass, a loop with its kick stay there.
inline float panRoom(const SlotInfo& i) {
	return std::max(0.f, std::min(1.f, (0.33f - i.low) / 0.2f));
}

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed) : s(seed ? seed : 1u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float unit() { return static_cast<float>(next() >> 8) / 16777216.f; }
	float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
	int below(int n) { return n <= 0 ? 0 : static_cast<int>(next() % static_cast<uint32_t>(n)); }
	bool chance(float p) { return unit() < p; }
};
inline uint32_t hash32(uint32_t x) {
	x ^= x >> 16;
	x *= 0x7FEB352Du;
	x ^= x >> 15;
	x *= 0x846CA68Bu;
	x ^= x >> 16;
	return x;
}

/// A style's dice.
struct StyleDef {
	float dens;       // steps on (0..1), times the DENSITY
	float swap;       // a slice swapped for another
	float repeat;     // the slice before, again
	float roll;       // a roll (retrig) on a step
	float ghost;      // a softer step
	float cutLo, cutHi, fenvLo, fenvHi, decLo, decHi, drvHi;
	const char* oneGrid;  // ONE: where the hits go in a bar ('x' sure, 'o' maybe)
};
inline const StyleDef& styleDef(int st) {
	static const StyleDef d[GS_COUNT] = {
		// FOREST: rolling, dark, filtered, offbeat stabs
		{0.80f, 0.25f, 0.20f, 0.12f, 0.25f, 0.45f, 0.85f, 0.2f, 0.7f, 0.35f, 0.8f, 0.25f, "..x...x...x..o.x"},
		// PSY: full, driving, the offbeats
		{0.90f, 0.20f, 0.15f, 0.10f, 0.20f, 0.6f, 1.0f, 0.1f, 0.5f, 0.4f, 0.9f, 0.3f, "..x...x...x...x."},
		// PSYCHILL: sparse, open, long
		{0.50f, 0.25f, 0.10f, 0.05f, 0.35f, 0.55f, 1.0f, 0.0f, 0.4f, 0.6f, 1.0f, 0.1f, "x.......o...x..."},
		// DUB: space, the one, echoes
		{0.45f, 0.20f, 0.25f, 0.08f, 0.30f, 0.35f, 0.8f, 0.2f, 0.6f, 0.5f, 1.0f, 0.2f, "x.....o.....x..."},
		// TEKNO: hard, repeats, drive
		{0.85f, 0.30f, 0.30f, 0.15f, 0.15f, 0.5f, 1.0f, 0.0f, 0.5f, 0.3f, 0.7f, 0.6f, "x...x...x...x..."},
		// AMBIENT: very sparse, long, open
		{0.25f, 0.15f, 0.05f, 0.00f, 0.40f, 0.6f, 1.0f, 0.0f, 0.2f, 0.8f, 1.0f, 0.0f, "x..............."},
		// DOWNTMPO: laid back, ghosts
		{0.60f, 0.25f, 0.15f, 0.06f, 0.40f, 0.45f, 0.95f, 0.1f, 0.5f, 0.5f, 0.95f, 0.15f, "x.....x...o....."},
		// BREAKS: chopped, swapped, rolled
		{0.85f, 0.45f, 0.20f, 0.20f, 0.30f, 0.6f, 1.0f, 0.0f, 0.4f, 0.4f, 1.0f, 0.3f, "x.....x...x.o..."},
		// (lot 1212 styles) DARKPSY: dense, dark, closed, short, rolls
		{0.95f, 0.30f, 0.20f, 0.18f, 0.15f, 0.30f, 0.65f, 0.3f, 0.8f, 0.2f, 0.6f, 0.45f, ".xxx.xxx.xxx.xxx"},
		// FULL-ON: the rolling offbeats, bright, driving
		{0.95f, 0.15f, 0.20f, 0.10f, 0.15f, 0.65f, 1.0f, 0.2f, 0.6f, 0.3f, 0.8f, 0.35f, ".xx..xx..xx..xx."},
		// TECHNO: straight, few, hypnotic repeats
		{0.70f, 0.10f, 0.40f, 0.05f, 0.20f, 0.45f, 0.9f, 0.1f, 0.4f, 0.3f, 0.7f, 0.3f, "x...x...x...x.o."},
		// TRIBE: the free party, the offbeats, repeats, drive
		{0.90f, 0.25f, 0.35f, 0.12f, 0.20f, 0.5f, 1.0f, 0.1f, 0.6f, 0.25f, 0.6f, 0.55f, "x.x.x.x.x.x.x.xo"},
		// HARDTEK: hammered, short, the gap of the kick
		{0.95f, 0.30f, 0.40f, 0.20f, 0.10f, 0.5f, 1.0f, 0.1f, 0.6f, 0.15f, 0.5f, 0.7f, ".xxx.xxx.xxx.xxx"},
		// HARDCORE: everything, rolls, the drive at the top
		{1.00f, 0.35f, 0.35f, 0.30f, 0.05f, 0.55f, 1.0f, 0.2f, 0.7f, 0.1f, 0.45f, 0.85f, "xxxxxxxxxxxxxxxx"},
		// FREE: no frame (the middle of every die; LIBERTE takes it further)
		{0.65f, 0.35f, 0.25f, 0.15f, 0.30f, 0.3f, 1.0f, 0.0f, 0.8f, 0.2f, 1.0f, 0.4f, "x..o.o.oo.o..o.o"},
		// (corr2 rythme, R11, U33) FUNK: the one, the syncopated sixteenths of congas and
		// shaker, ghosts, open, little drive
		{0.75f, 0.20f, 0.15f, 0.05f, 0.45f, 0.55f, 1.0f, 0.1f, 0.5f, 0.3f, 0.7f, 0.2f, "x..x..x.o.x..xo."},
		// DNB: the break chopped at 174, two-step (the one, the "and" of 2, the 3), rolls,
		// short, bright
		{0.85f, 0.45f, 0.20f, 0.18f, 0.30f, 0.6f, 1.0f, 0.1f, 0.5f, 0.2f, 0.6f, 0.3f, "x.....x.x.o...o."},
		// JAZZ: the ride's ding ding-a ding, the brushes' ghosts, long, soft, no drive
		{0.60f, 0.15f, 0.10f, 0.02f, 0.50f, 0.5f, 0.9f, 0.0f, 0.3f, 0.5f, 1.0f, 0.05f, "x...x.ox...x.ox."},
		// (lot2012 graine3) HOUSE, DISCO, SWING, CLASSIC, LATIN, AFRO: their grids in
		// styleGrids() (one drawn by the seed for each track), the first here
		{0.80f, 0.20f, 0.25f, 0.06f, 0.30f, 0.5f, 1.0f, 0.1f, 0.5f, 0.3f, 0.8f, 0.2f, "x...x...x...x..."},
		{0.85f, 0.15f, 0.20f, 0.04f, 0.35f, 0.6f, 1.0f, 0.1f, 0.5f, 0.35f, 0.85f, 0.15f, "x...x...x...x..."},
		{0.65f, 0.20f, 0.15f, 0.03f, 0.45f, 0.5f, 0.95f, 0.0f, 0.3f, 0.45f, 1.0f, 0.1f, "x...x.ox...x.ox."},
		{0.40f, 0.10f, 0.10f, 0.00f, 0.40f, 0.6f, 1.0f, 0.0f, 0.2f, 0.7f, 1.0f, 0.0f, "x.......x......."},
		{0.75f, 0.20f, 0.15f, 0.05f, 0.40f, 0.55f, 1.0f, 0.1f, 0.4f, 0.3f, 0.75f, 0.1f, "x..x..x...x.x..."},
		{0.80f, 0.25f, 0.20f, 0.08f, 0.35f, 0.5f, 1.0f, 0.1f, 0.5f, 0.3f, 0.8f, 0.2f, "x..x..x.x..x..x."},
	};
	static_assert(sizeof(d) / sizeof(d[0]) == GS_COUNT, "a style's dice for each style");
	return d[st < 0 ? 0 : (st >= GS_COUNT ? GS_COUNT - 1 : st)];
}

/// (lot2012 graine3) The grids of the styles added last: each track draws one
/// with the seed ('x' sure, 'o' maybe, '.' rest), in ONE, TRANCHES and NOTES.
/// The styles of before have none (their one grid, their dice unchanged).
struct GridSet {
	int n;
	const char* g[6];
};
inline const GridSet* styleGrids(int st) {
	static const GridSet kSets[6] = {
	    // HOUSE: four on the floor, the offbeat hat, the clap on 2 and 4, a chord stab, the shuffle
	    {6, {"x...x...x...x...", "..x...x...x...x.", "....x.......x...", "x..ox..o..x.x..o", "..o.x..o..o.x..o", "xoxxxoxxxoxxxoxx"}},
	    // DISCO: the four, the open hat on the "and", sixteenths, the push before the one
	    {5, {"x...x...x...x...", "..x...x...x...x.", "xoxoxoxoxoxoxoxo", "....x.......x..o", "x..x..x...x..x.."}},
	    // SWING: the ride's ding ding-a, the "and" late (MICRO), the chop on the off-beats
	    {5, {"x...x.ox...x.ox.", "x.o.x.o.x.o.x.o.", "..x...x...x...x.", "x.....x.x.....x.", "x...o.x...x.o..."}},
	    // CLASSIC: the downbeat, the four beats, a phrase that breathes, the long notes
	    {5, {"x.......x.......", "x...x...x...x...", "x.......o...x...", "x...........x.o.", "x.....x.....x..."}},
	    // LATIN: son clave 3-2, rumba clave, the tumbao, the cascara, the bossa
	    {5, {"x..x..x...x.x...", "x..x...x..x.x...", "...x..x....x..x.", "x.x.xx.x.x.xx.x.", "x..x..x...x..x.."}},
	    // AFRO: the afrobeat's bell, the shekere, the off-beats, the afro house kick and conga
	    {5, {"x..x..x.x..x..x.", "x.x..x.x.x..x.x.", "..x.x..x..x.x..x", "x...x..xx...x..x", "x.o.x.oxx.o.x.ox"}},
	};
	// (lot2012 styles3) HARDCORE hit the sixteen sixteenths on every track (92 hits a bar,
	// one rhythm) and HARDTEK had DARKPSY's grid: a set each, with its holes.
	// HARDCORE: on the kick, against it, the hammered rest, 3-3-2, the eighths that end
	// on sixteenths, the backbeat (the kick's own slot: genSeq, the four beats)
	static const GridSet kHardcore = {6, {"x...x...x...x...", "..x...x...x...x.", "x.xxx.xxx.xxx.xx", "x..x..x.x..x..x.", "x.x.x.x.x.x.xoxo", "....x.......x.xx"}};
	// HARDTEK: the bouncing off-beat, its double, the 3/16, the kick and its pickup, the
	// answer on 2 and 4, the broken end
	static const GridSet kHardtek = {6, {"..x...x...x...x.", "..xx..xx..xx..xx", "x..x..x..x..x.o.", "x...x...x...x.xo", "....x..x....x..x", "x..xx...x..x.xx."}};
	if (st == GS_HARDCORE)
		return &kHardcore;
	if (st == GS_HARDTEK)
		return &kHardtek;
	return st >= GS_HOUSE && st < GS_COUNT ? &kSets[st - GS_HOUSE] : nullptr;
}
/// (lot2012 graine3) SWING: the "and" of each beat late by 100/240 of a step and
/// the fourth sixteenth by 50 (the swing in the steps, on top of Core's).
/// (lot2012 mesure2) Over a bar of meter `meter`: the simple beats only (the "and" and the
/// "a" of their role); a beat of 6 swings by itself (its triplet eighths).
inline void swingSteps(Track& tr, int meter = 0) {
	const int n = barmap::steps(meter);
	for (int i = 0; i < n; i++) {
		const int c = meter ? (barmap::ternaryAt(meter, i) ? -1 : barmap::col44(meter, i)) : i;
		if (c >= 0 && tr.step[i].on() && c % 4 >= 2)
			tr.step[i].micro = static_cast<int8_t>(c % 4 == 2 ? 100 : 50);
	}
}

/// Track `t`'s phrase in style `st` for a slot of settings `s` and file `info`.
/// (lot2012 mesure2) A bar of the rack's meter `meter` (core::meter::Id): the grids read
/// by the role of each step (barmap::col44), the slices spread over the bar, the beats
/// of the meter; 4/4: the sixteen steps of before, the same dice.
inline void genTrack(Track& tr, const Sound& s, const SlotInfo& info, int st, uint32_t seed, float density, int meter = 0) {
	const StyleDef& d = styleDef(st);
	Rng r(hash32(seed) | 1u);
	Track out;
	out.mute = tr.mute;
	const int mode = s.step(K_MODE);
	const float dens = clamp01(d.dens * (0.5f + density));
	if (mode == M_LOOP) {
		// Longer than the 128 steps: its hit one pass in 2, 4 or 8 (it started again every 8 bars).
		const int all = info.bars <= 0 ? 16 : info.steps > 0 ? info.steps : info.bars * 16;
		int len = all, every = 1;
		while (len > kStepsMax && every < 8) {
			every *= 2;
			len = all / every;
		}
		out.length = static_cast<uint8_t>(len > kStepsMax ? kStepsMax : len);
		out.step[0].vel = 110;
		if (every > 1)
			out.step[0].cond = static_cast<uint8_t>(core::trigRatioCond(1, every));
		tr = out;
		return;
	}
	const int nb = barmap::steps(meter);  // 16 in 4/4
	out.length = static_cast<uint8_t>(nb);
	const GridSet* gs = styleGrids(st);  // (lot2012 graine3)
	const char* grid16 = gs ? gs->g[r.below(gs->n)] : d.oneGrid;
	char mgrid[32];
	for (int i = 0; i < nb; i++) {
		const int c = barmap::col44(meter, i);
		mgrid[i] = c < 0 ? '.' : grid16[c];
	}
	mgrid[nb] = 0;
	const char* grid = meter ? mgrid : grid16;
	auto beatAt = [&](int i) { return meter ? barmap::isBeat(meter, i) : i % 4 == 0; };
	if (gs && mode == M_SLICE) {  // (lot2012 graine3) the grid's places, the style's dice on the slices
		const int n = std::max(1, std::min(s.step(K_SLICES), info.cues));
		int prev = 0;
		for (int i = 0; i < nb; i++) {
			const char c = grid[i];
			if (c == '.' || (c == 'o' && !r.chance(dens)))
				continue;
			Step& p = out.step[i];
			int cue = i * n / nb;
			if (i != 0 && r.chance(d.swap))
				cue = r.below(n);
			else if (i != 0 && r.chance(d.repeat))
				cue = prev;
			p.cue = static_cast<int8_t>(cue);
			p.vel = static_cast<uint8_t>(beatAt(i) ? 115 : (r.chance(d.ghost) ? 55 : 95));
			if (i != 0 && r.chance(d.roll))
				p.retrig = static_cast<uint8_t>(2 + r.below(3));
			prev = cue;
		}
		if (st == GS_SWING)
			swingSteps(out, meter);
		tr = out;
		return;
	}
	if (mode == M_SLICE) {
		const int n = std::max(1, std::min(s.step(K_SLICES), info.cues));
		int prev = 0;
		for (int i = 0; i < nb; i++) {
			Step& p = out.step[i];
			int orig = i * n / nb;
			bool beat = beatAt(i);
			if (meter && barmap::col44(meter, i) < 0)
				continue;  // (lot2012 mesure2) between the triplets of a beat of 6: a rest
			if (i != 0 && !r.chance(beat ? std::fmin(1.f, dens + 0.2f) : dens))
				continue;
			int cue = orig;
			if (i != 0 && r.chance(d.swap))
				cue = r.below(n);
			else if (i != 0 && r.chance(d.repeat))
				cue = prev;
			p.cue = static_cast<int8_t>(cue);
			p.vel = static_cast<uint8_t>(beat ? 115 : (r.chance(d.ghost) ? 55 : 95));
			if (i != 0 && r.chance(d.roll))
				p.retrig = static_cast<uint8_t>(2 + r.below(3));
			prev = cue;
		}
		tr = out;
		return;
	}
	if (mode == M_NOTES) {
		static const int8_t kMotif[4][8] = {{0, 2, 4, 2, 0, -1, 4, 7}, {0, 0, 3, 4, 0, 6, 4, 2}, {0, 4, 7, 4, 2, 4, 1, 0}, {7, 4, 2, 0, 2, 4, 0, -3}};
		const int m = r.below(4);
		if (gs) {  // (lot2012 graine3) the grid's places, the motif on them
			int k = 0;
			for (int i = 0; i < nb; i++) {
				const char c = grid[i];
				if (c == '.' || (c == 'o' && !r.chance(dens)))
					continue;
				Step& p = out.step[i];
				p.cue = static_cast<int8_t>(kMotif[m][k++ % 8] + kNoteCue0);
				p.vel = static_cast<uint8_t>((meter ? barmap::isBeat(meter, i) && barmap::col44(meter, i) % 8 == 0 : i % 8 == 0) ? 110 : 90);
				p.len = static_cast<uint8_t>(1 + r.below(st == GS_CLASSIC ? 6 : 3));
			}
			if (st == GS_SWING)
				swingSteps(out, meter);
			tr = out;
			return;
		}
		for (int i = 0, k = 0; i < nb; i += 2, k++) {  // the eighths ((lot2012 mesure2) a beat of 6: its triplet eighths)
			if (i != 0 && !r.chance(dens))
				continue;
			Step& p = out.step[i];
			int deg = kMotif[m][k % 8];
			p.cue = static_cast<int8_t>(deg + kNoteCue0);
			p.vel = static_cast<uint8_t>((meter ? barmap::col44(meter, i) % 8 == 0 && barmap::isBeat(meter, i) : i % 8 == 0) ? 110 : 90);
			p.len = static_cast<uint8_t>(1 + r.below(3));
		}
		tr = out;
		return;
	}
	// ONE: the style's places, a cue point each (a long voice: a phrase of it).
	for (int i = 0; i < nb; i++) {
		char c = grid[i];  // (lot2012 graine3) the style's one grid, or the one drawn
		if (c == '.' || (c == 'o' && !r.chance(dens)))
			continue;
		Step& p = out.step[i];
		p.vel = 100;
		p.cue = static_cast<int8_t>(info.seconds > 4.f ? r.below(std::max(1, std::min(static_cast<int>(kCues), info.cues))) : -1);
		if (r.chance(d.ghost * 0.5f))
			p.prob = 60;
	}
	if (st == GS_SWING)  // (lot2012 graine3)
		swingSteps(out, meter);
	tr = out;
}

/// GEN of the sequence: every track whose slot holds a file.
/// (lot2012 mesure2) `meter`: the rack's (a phrase of a bar of it); `wasMeter`: the
/// meter the tracks' lengths were written in (their bars become as many of `meter`).
/// (lot 20) The hand on a phrase: a ONE was sixteen hits at 100, a NOTES 90 and 110. The stress
/// falls on the beats, on the offbeats or every third step, for the whole phrase; each hit a
/// little off it; the kick nearly even. Dice of its own: the places and the notes do not move.
inline void handTouch(Track& tr, bool kick, int meter, uint32_t seed) {
	Rng r(hash32(seed ^ 0x7A11D0CEu) | 1u);
	const int lean = kick ? 0 : r.below(3), nb = barmap::steps(meter), turn = r.below(3);
	const float depth = kick ? 8.f : r.range(20.f, 46.f), loose = kick ? 3.f : r.range(4.f, 11.f);
	int since = 0;
	for (int i = 0; i < tr.length && i < kStepsMax; i++) {
		const int at = i % nb;
		since = (meter ? barmap::isBeat(meter, at) : at % 4 == 0) ? 0 : since + 1;
		Step& p = tr.step[i];
		const float off = (r.unit() + r.unit() - 1.f) * loose;
		if (!p.on())
			continue;
		const bool beat = since == 0, half = since > 0 && since % 2 == 0;
		float w = lean == 1 ? (half ? 1.f : beat ? 0.7f : 0.2f) : lean == 2 ? ((i + turn) % 3 == 0 ? 1.f : beat ? 0.6f : 0.25f) : (beat ? 1.f : half ? 0.55f : 0.2f);
		p.vel = static_cast<uint8_t>(std::max(24.f, std::min(127.f, static_cast<float>(p.vel) + depth * (w - 0.65f) + off)));
	}
}
inline void genSeq(Seq& q, const Kit& kit, const SlotInfo* info, int st, uint32_t seed, float density, int meter = 0, int wasMeter = 0) {
	const int nb = barmap::steps(meter);
	for (int t = 0; t < kSlots; t++)
		if (info[t].has) {
			const int len = barmap::relength(q.track[t].length, wasMeter, meter, kStepsMax);  // (lot 1212 graine2) the track's own length kept ((lot2012 mesure2) in bars)
			genTrack(q.track[t], kit.slot[t], info[t], st, seed * 31u + static_cast<uint32_t>(t) * 977u + 5u, density, meter);
			Track& tr = q.track[t];
			// (corr2 rythme, R14, G46) HARDCORE: THE KICK on the four beats (gabber), not
			// its grid's sixteen sixteenths (a roll); the other slots as before.
			if (st == GS_HARDCORE && kit.slot[t].step(K_MODE) == M_ONE && genKickSlot(kit.slot[t], info[t]))
				for (int i = 0; i < nb; i++) {
					Step& p = tr.step[i];
					if (meter ? barmap::isBeat(meter, i) : i % 4 == 0) {
						p.vel = 118;
						p.prob = 100;
						p.retrig = 1;
					} else
						p = Step();
				}
			if (kit.slot[t].step(K_MODE) != M_LOOP && len != nb && len >= 1 && len <= kStepsMax) {
				// The phrase of 16 laid again over the length (25: 16 + its first 9).
				for (int i = nb; i < len; i++)
					tr.step[i] = tr.step[i % nb];
				tr.length = static_cast<uint8_t>(len);
			}
			if (kit.slot[t].step(K_MODE) != M_LOOP)
				handTouch(tr, genKickSlot(kit.slot[t], info[t]), meter, seed * 131u + static_cast<uint32_t>(t) * 6151u);  // (lot 20)
		}
}

/// (lot 1212 styles) LIBERTE on the sequence GEN wrote (core/Liberty.hpp): in
/// each track with hits (a LOOP's single hit stays), the rhythm broken (a new
/// hit takes the one before it), a NOTES degree moved, cues swapped between
/// the hits, a roll now and then, velocities pulled. 0: nothing drawn.
inline void libertySeqGr(Seq& q, uint32_t seed, float amt, int ph = 16) {  // (lot2012 mesure2) ph: GEN's phrase (a bar of the meter)
	core::Liberty L(amt, seed ^ 0x6A11Eu);
	if (!L.on())
		return;
	for (int t = 0; t < kSlots; t++) {
		Track& tr = q.track[t];
		const int n = tr.length < 1 ? 1 : (tr.length > ph ? ph : tr.length);
		int hits = 0;
		bool on[32] = {};
		for (int i = 0; i < n; i++)
			hits += (on[i] = tr.step[i].on()) ? 1 : 0;
		// (lot 1212 fusion) a track longer than 16 that GEN tiled (GRAINE 2: the
		// phrase of 16 laid again over 25, 128...) is freed on its 16 and tiled
		// again; any other long track (a LOOP, a hand-written one) stays.
		bool tiled = tr.length > ph && hits > 1;
		for (int i = ph; tiled && i < tr.length && i < kStepsMax; i++)
			tiled = tr.step[i].same(tr.step[i % ph]);
		if (!hits || (tr.length > ph && !tiled))
			continue;
		L.rhythm(on, n, [&](int from, int to) {
			if (to < 0)
				tr.step[from] = Step();
			else if (from < 0) {
				int k = to;
				for (int m = 0; m < n && !tr.step[k].on(); m++)
					k = (k + n - 1) % n;
				tr.step[to] = tr.step[k].on() ? tr.step[k] : Step();
				if (!tr.step[to].on())
					tr.step[to].vel = 90;
			} else {
				tr.step[to] = tr.step[from];
				tr.step[from] = Step();
			}
		});
		for (int i = 0; i < n; i++) {
			Step& p = tr.step[i];
			if (!p.on())
				continue;
			if (p.cue >= kNoteCue0) {
				const int d = L.degree(p.cue - kNoteCue0);
				p.cue = static_cast<int8_t>(kNoteCue0 + (d < -14 ? -14 : (d > 21 ? 21 : d)));
			} else if (p.cue >= 0 && L.roll(0.3f)) {
				const int j = L.below(n);
				if (tr.step[j].on() && tr.step[j].cue >= 0 && tr.step[j].cue < kNoteCue0) {
					const int8_t c = p.cue;
					p.cue = tr.step[j].cue;
					tr.step[j].cue = c;
				}
			}
			if (p.retrig == 1 && L.roll(0.06f))
				p.retrig = 2;
			p.vel = static_cast<uint8_t>(L.pull(static_cast<float>(p.vel), 30.f, 127.f));
			if (!p.vel)
				p.vel = 1;
		}
		if (tiled)
			for (int i = ph; i < tr.length && i < kStepsMax; i++)
				tr.step[i] = tr.step[i % ph];
	}
}

/// (moteurs) The settings of each VOICE that GEN draws and MUTATE moves.
inline const int* kindKnobs(int kind, int& n) {
	static const int w[] = {K_WPOS, K_WSCAN, K_WSMTH, K_WEVEN}, t[] = {K_TSOFT, K_TWOW, K_TTONE}, c[] = {K_CRATE, K_CIN, K_CFILT, K_CTRACK}, d[] = {K_DSPAN, K_DWEIGHT, K_DHAND}, e[] = {K_EFORM, K_ETIME, K_ESIZE, K_EFLAT, K_ETRACK};
	if (kind == VK_ELAST) {  // (puces)
		n = 5;
		return e;
	}
	n = kind == VK_TRANS ? 4 : (kind == VK_TAPE || kind == VK_DISC ? 3 : (kind == VK_CMI || kind == VK_LM1 || kind == VK_SP ? 4 : 0));
	return kind == VK_TRANS ? w : (kind == VK_TAPE ? t : kind == VK_DISC ? d : c);
}
/// (moteurs) VOICE for a slot: one time in four, by what the slot plays (a loop
/// keeps its own reading; the kick takes the LM-1 at most, filter open).
inline void genKind(Sound& s, bool kick, uint32_t seed) {
	Rng r(hash32(seed) | 1u);
	const int mode = s.step(K_MODE);
	int kind = VK_OFF;
	if (mode != M_LOOP && r.chance(0.25f)) {
		const float u = r.unit();
		kind = kick ? VK_LM1 : mode == M_NOTES ? (u < 0.4f ? VK_TRANS : (u < 0.7f ? VK_TAPE : VK_CMI)) : (u < 0.5f ? VK_LM1 : VK_CMI);
	}
	if (kind == VK_OFF && mode != M_LOOP) {  // (hiphop) dice of its own, after: the draws above stay
		Rng h(hash32(seed ^ 0x5C2A7C4Du) | 1u);
		const float u = h.unit();
		if (u < 0.12f)
			kind = VK_SP;
		else if (u < 0.19f && !kick && mode != M_NOTES)
			kind = VK_DISC;
		if (kind == VK_SP) {
			s.k[K_CRATE] = h.chance(0.7f) ? 0.9f : h.range(0.45f, 0.8f);
			s.k[K_CIN] = h.range(0.45f, 0.58f);
			s.k[K_CFILT] = kick || h.chance(0.3f) ? 1.f : h.range(0.8f, 0.95f);
			s.k[K_CTRACK] = kick || h.chance(0.6f) ? 1.f : h.range(0.4f, 0.8f);
		}
		else if (kind == VK_DISC) {
			s.k[K_DMOVE] = static_cast<float>(h.chance(0.15f) ? disc::DM_STOP + h.below(2) : h.chance(0.2f) ? static_cast<int>(disc::DM_DICE) : disc::DM_BABY + h.below(disc::DM_SCRIBBLE));
			s.k[K_DTIME] = static_cast<float>(1 + h.below(3));
			s.k[K_DSPAN] = h.range(0.35f, 0.7f);
			s.k[K_DWEIGHT] = h.range(0.1f, 0.5f);
			s.k[K_DFADER] = static_cast<float>(h.chance(0.75f) ? disc::DF_OPEN : disc::DF_16 + h.below(3));
			s.k[K_DHAND] = 0.f;
		}
	}
	if (kind == VK_OFF && mode != M_LOOP && !kick) {  // (puces) and its own again: what was drawn as a VOICE stays
		Rng h(hash32(seed ^ 0x3E1A571Cu) | 1u);
		if (h.chance(mode == M_NOTES ? 0.3f : 0.15f)) {
			kind = VK_ELAST;
			s.k[K_EFORM] = h.chance(0.25f) ? 0.f : h.range(-9.f, 9.f);
			const float u = h.unit();  // slower, nearly held (NOTES), its own time, backwards
			s.k[K_ETIME] = u < 0.35f ? h.range(0.15f, 0.4f) : u < 0.5f && mode == M_NOTES ? h.range(0.08f, 0.2f) : u < 0.85f ? 0.5f : -0.5f;
			s.k[K_ESIZE] = h.chance(0.7f) ? 0.3333f : h.range(0.f, 0.8f);
			s.k[K_EFLAT] = h.chance(mode == M_NOTES ? 0.6f : 0.3f) ? 1.f : 0.f;
			s.k[K_ETRACK] = h.chance(0.7f) ? 0.f : h.range(0.f, 0.6f);
		}
	}
	s.k[K_VKIND] = static_cast<float>(kind);
	switch (kind) {
		case VK_TRANS:
			s.k[K_WPOS] = r.range(0.f, 0.7f);
			s.k[K_WSCAN] = r.chance(0.2f) ? 0.f : r.range(0.12f, 0.6f) * (r.chance(0.3f) ? -1.f : 1.f);
			s.k[K_WSMTH] = r.chance(0.7f) ? 1.f : r.range(0.f, 0.6f);
			s.k[K_WEVEN] = r.range(0.4f, 1.f);
			break;
		case VK_TAPE:
			s.k[K_TSOFT] = r.range(0.15f, 0.75f);
			s.k[K_TWOW] = r.range(0.1f, 0.7f);
			s.k[K_TTONE] = r.range(0.4f, 0.9f);
			break;
		case VK_CMI:
		case VK_LM1:
			s.k[K_CRATE] = r.range(0.45f, 1.f);
			s.k[K_CIN] = r.range(0.35f, 0.6f);
			s.k[K_CFILT] = kick ? 1.f : r.range(0.65f, 1.f);
			s.k[K_CTRACK] = r.range(0.f, 1.f);
			break;
		default: break;
	}
}
/// (lot 20) How loud a hit of the slot will be (0..1, as the ear weighs it), from its file's octaves
/// through LOWCUT, the filter, DRIVE and a short DECAY; `part`: what the filters alone leave of it.
inline float heardLevel(const Sound& s, const SlotInfo& i, float* part = nullptr) {
	static const float ear[kBands] = {0.25f, 0.7f, 0.95f, 1.f, 1.f, 1.1f, 1.8f, 2.4f, 2.5f, 2.5f, 2.5f};  // about BS.1770's K curve
	const float cut = clamp01(s.k[K_CUTOFF]);  // of a full hit
	const float eff = cut + (1.f - cut) * s.k[K_FENV] * 0.7f;
	const bool on = s.step(K_FTYPE) == 0 && (eff < 0.995f || s.k[K_RESO] > 0.02f);
	auto warp = [](float hz) { return std::tan(3.14159265f * std::min(0.49f, hz / 48000.f)); };  // the filter's own bend at the top
	const float fc = warp(cutoffHz(eff)), k = 2.f - 1.94f * clamp01(s.k[K_RESO]);
	const float lc = s.k[K_LOWCUT] > 0.001f ? lowcutHz(s.k[K_LOWCUT]) : 0.f;
	const int vk = s.step(K_VKIND);  // CMI, LM-1, SP1200: a filter of their own
	const bool old = vk == VK_CMI || vk == VK_LM1 || vk == VK_SP;
	const float own = old && s.k[K_CFILT] < 0.995f ? clocked::filterOf(clamp01(s.k[K_CFILT])) : vk == VK_TAPE ? tape::toneOf(s.k[K_TTONE]) : 0.f;
	const float top = old ? 0.5f * (vk == VK_SP ? clocked::spStored(s.k[K_CRATE]) : clocked::rateOf(s.k[K_CRATE])) : 0.f;  // what their memory holds
	float all = 0.f, left = 0.f, raw = 0.f;
	for (int b = 0; b < kBands; b++) {
		float h = 1.f;
		// three places in the octave: a resonance or an edge is not missed
		if (on || lc > 0.f || own > 0.f || top > 0.f) {
			h = 0.f;
			for (int j = -1; j <= 1; j++) {
				const float f = b < 9 ? 40.f * std::pow(2.f, static_cast<float>(b) + 0.33f * static_cast<float>(j)) : b == 9 ? 16700.f + 1500.f * static_cast<float>(j) : 21500.f + 1200.f * static_cast<float>(j);
				const float x = warp(f) / fc, y = 1.f - x * x;
				float g = on ? 1.f / std::max(1e-3f, y * y + k * k * x * x) : 1.f;
				if (lc > 0.f)
					g *= f * f / (f * f + lc * lc);
				if (own > 0.f)
					g /= 1.f + f * f * f * f / (own * own * own * own);
				if (top > 0.f && f > top)
					g *= 0.1f;
				h += std::min(g, 30.f) / 3.f;
			}
		}
		all += i.band[b] * ear[b];
		left += i.band[b] * ear[b] * h;
		raw += i.band[b] * h;
	}
	if (part)
		*part = std::sqrt(left / std::max(1e-9f, all));
	float g = std::sqrt(left);
	if (s.k[K_DRIVE] > 0.001f && s.step(K_DTYPE) == 0) {
		const float a = std::max(1e-4f, std::min(1.f, 1.4142f * i.loud * std::sqrt(raw))), kd = 1.f + 7.f * s.k[K_DRIVE];
		g *= std::tanh(kd * a) / (a * std::tanh(kd));
	}
	const float dk = s.k[K_DECAY];
	if (!decayEndless(dk) && s.step(K_HOLD) == H_FREE && s.step(K_MODE) != M_NOTES && s.step(K_MODE) != M_LOOP) {
		const float x = 0.69f / decaySeconds(dk);
		g *= std::sqrt((1.f - std::exp(-x)) / x);
		if (s.step(K_MODE) == M_ONE)
			g *= std::exp(-6.9f * i.rise / decaySeconds(dk));  // a slow file is louder later
	}
	return g * i.loud;
}
/// (lot 20) After the dice: the filter opened until 8 dB at most of the file are lost (a hat under
/// 400 Hz was a silence), then LEVEL set so that the slot is as loud as it was before them.
inline void keepLevel(Sound& s, const Sound& was, const SlotInfo& i) {
	if (!i.band || !(i.loud > 1e-4f))
		return;
	float part = 1.f, partWas = 1.f;
	const float before = heardLevel(was, i, &partWas);
	const float least = std::min(0.4f, partWas);  // what the hand had closed itself stays allowed
	float after = heardLevel(s, i, &part);
	// Opened until enough of the file is left, and LEVEL at its top can give the rest.
	// (The converters and the tape have an edge of their own: a hat through a CMI lost 12 dB.)
	const int vk = s.step(K_VKIND);
	const bool old = vk == VK_CMI || vk == VK_LM1 || vk == VK_SP;
	for (int n = 0; n < 40 && (part < least || (part < 0.85f && was.k[K_LEVEL] * before > after)); n++) {
		s.k[K_CUTOFF] = std::min(1.f, s.k[K_CUTOFF] + 0.03f);
		if (old && s.k[K_CUTOFF] > 0.9f) {
			s.k[K_CFILT] = std::min(1.f, s.k[K_CFILT] + 0.03f);
			s.k[K_CRATE] = std::min(1.f, s.k[K_CRATE] + 0.03f);
		}
		if (vk == VK_TAPE && s.k[K_CUTOFF] > 0.9f)
			s.k[K_TTONE] = std::min(1.f, s.k[K_TTONE] + 0.03f);
		after = heardLevel(s, i, &part);
	}
	if (before > 1e-5f && after > 1e-5f && was.k[K_LEVEL] > 0.02f)
		s.k[K_LEVEL] = std::max(0.05f, std::min(1.f, was.k[K_LEVEL] * before / after));
}
/// (lot 20) What would leave nothing of the file: a DECAY shorter than it takes to rise (a pad was
/// 30 dB down), a move backwards from the start of a file that dies away (its end: 25 dB down), a hand on
/// the start of a file that rises, or that start eleven times slower (14 and 20 dB down). `kept`: what the
/// slot had, for MUTATE (a choice of the hand stays).
inline void slowKeeps(Sound& s, const SlotInfo& i, const Sound* kept = nullptr) {
	if (s.step(K_MODE) == M_ONE && i.rise > 0.06f && !decayEndless(s.k[K_DECAY])) {
		const float least = std::min(1.f, std::log(12.f * i.rise / 0.01f) / std::log(1000.f));
		if (!kept || kept->k[K_DECAY] >= least)
			s.k[K_DECAY] = std::max(s.k[K_DECAY], least);
	}
	if (s.step(K_VKIND) == VK_ELAST && s.k[K_ETIME] >= 0.f) {
		const float least = 0.5f * std::sqrt(std::min(1.f, i.rise));  // up within a second, or in its own time
		if (!kept || kept->k[K_ETIME] >= least)
			s.k[K_ETIME] = std::max(s.k[K_ETIME], least);
	}
	if (!kept && s.step(K_VKIND) == VK_DISC && i.rise > 0.15f)
		s.k[K_VKIND] = static_cast<float>(VK_OFF);
	if (!kept && s.step(K_VKIND) == VK_DISC)
		s.k[K_DECAY] = std::max(s.k[K_DECAY], 0.63f);  // a hand starts still: gone in 0.1 s, it was never heard (37 dB down)
	if (i.tail > 0.25f)
		return;
	if (!kept && s.step(K_VKIND) == VK_DISC && s.step(K_DMOVE) == disc::DM_SPIN)
		s.k[K_DMOVE] = static_cast<float>(disc::DM_STOP);
	if (s.step(K_VKIND) == VK_ELAST && s.k[K_ETIME] < 0.f && !(kept && kept->k[K_ETIME] < 0.f))
		s.k[K_ETIME] = 0.25f;
}
/// GEN of the sounds: each slot not locked that holds a file.
inline void genKit(Kit& kit, const SlotInfo* info, int st, uint32_t seed) {
	const StyleDef& d = styleDef(st);
	for (int t = 0; t < kSlots; t++) {
		Sound& s = kit.slot[t];
		if (!info[t].has || s.lock)
			continue;
		const Sound was = s;
		Rng r(hash32(seed + static_cast<uint32_t>(t) * 0x9E37u) | 1u);
		s.k[K_CUTOFF] = r.range(d.cutLo, d.cutHi);
		s.k[K_RESO] = r.range(0.f, 0.45f);
		s.k[K_FENV] = r.range(d.fenvLo, d.fenvHi);
		s.k[K_FDECAY] = r.range(0.2f, 0.7f);
		s.k[K_DECAY] = r.range(d.decLo, d.decHi);
		s.k[K_DRIVE] = r.range(0.f, d.drvHi);
		s.k[K_PAN] = r.range(-0.4f, 0.4f) * panRoom(info[t]);
		s.k[K_HOLD] = static_cast<float>(r.chance(0.5f) ? H_FREE : H_16 + r.below(4));
		// (corr rythme, C12, E13) THE KICK keeps its low: the draws above are the
		// same (the other slots do not move), then its own ranges. The 4th GEN of a
		// fresh GRAINE lost the kick in 9 styles of 15 (part under 80 Hz 0-19 %
		// against 28-66 %): its DECAY drawn at the bottom of the style's range with
		// HOLD FREE fell 60 dB in 70 ms (DARKPSY) to 330 ms (PSY), the file's sub
		// gone. Its decay now lasts the file at least (0.8 s floor), the filter
		// stays open and does not close over it, no low cut, a light drive.
		if (genKickSlot(s, info[t])) {
			const float needS = std::max(0.8f, info[t].seconds);
			const float decMin = std::log(needS / 0.01f) / std::log(1000.f);  // decaySeconds(decMin) = needS
			s.k[K_DECAY] = std::max(s.k[K_DECAY], std::min(1.f, decMin + 0.1f * r.unit()));
			s.k[K_CUTOFF] = std::max(s.k[K_CUTOFF], 0.75f + 0.25f * r.unit());
			s.k[K_FENV] = std::min(s.k[K_FENV], 0.25f);
			s.k[K_RESO] = std::min(s.k[K_RESO], 0.3f);
			s.k[K_DRIVE] = std::min(s.k[K_DRIVE], 0.3f);
			s.k[K_LOWCUT] = 0.f;
		}
		// (moteurs) A slot in CYCLIC: its cycle drawn too (dice of its own: the draws above stay).
		if (s.step(K_SYNC) == SY_CYCLIC) {
			Rng c(hash32(seed + static_cast<uint32_t>(t) * 0x9E37u + 0xC1Cu) | 1u);
			s.k[K_CYCLEN] = c.chance(0.4f) ? 0.f : c.range(0.15f, 0.95f);
			s.k[K_CYCXF] = c.range(0.05f, 0.8f);
		}
		genKind(s, genKickSlot(s, info[t]), seed + static_cast<uint32_t>(t) * 0x9E37u + 0x7A9Eu);  // (moteurs)
		// A loop plays until it is stopped: a HOLD drawn silenced it after a part of a beat (drawn all the same: the other slots stay).
		const int pad = s.step(K_PADMODE);
		if (s.step(K_MODE) == M_LOOP || pad == PM_LOOP || pad == PM_TOGGLE) {
			s.k[K_HOLD] = static_cast<float>(H_FREE);
			s.k[K_DECAY] = 1.f;
		}
		slowKeeps(s, info[t]);  // (lot 20)
		{  // (lot 20) the hand: how a soft hit darkens, how hits differ, how a held note stands (dice of its own)
			Rng h(hash32(seed + static_cast<uint32_t>(t) * 0x9E37u + 0x4A2Du) | 1u);
			const int mode = s.step(K_MODE);
			const bool kick = genKickSlot(s, info[t]), loop = mode == M_LOOP || pad == PM_LOOP || pad == PM_TOGGLE;
			s.k[K_VARY] = loop ? 0.f : (kick || mode == M_NOTES ? h.range(0.f, 0.15f) : h.range(0.1f, 0.5f));
			s.k[K_VELFLT] = loop ? knob(K_VELFLT).def : h.range(0.3f, kick ? 0.6f : 0.95f);
			const bool held = mode == M_NOTES && h.chance(0.5f);
			s.k[K_SUST] = held ? h.range(0.15f, 0.8f) : 1.f;
			s.k[K_REL] = held ? h.range(0.3f, 0.7f) : 0.f;
			// (29/12) a new sound: the filter's envelope and the fold from rest, a swell or a fold now and then
			for (int k : {K_FATT, K_FSUS, K_FREL, K_FOLD, K_FSYM, K_FLEVEL, K_FVEL, K_FPLACE, K_FLDTYPE})
				s.k[k] = knob(k).def;
			if (held && h.chance(0.4f)) {
				s.k[K_FATT] = h.range(0.2f, 0.6f);
				s.k[K_FSUS] = h.range(0.1f, 0.6f);
			}
			if (!kick && !loop && h.chance(0.15f)) {
				s.k[K_FOLD] = h.range(0.12f, 0.4f);
				s.k[K_FLDTYPE] = static_cast<float>(h.below(core::drive::FO_COUNT));
			}
		}
		for (int k = 0; k < K_COUNT; k++)
			s.k[k] = clampKnob(k, s.k[k]);
		keepLevel(s, was, info[t]);
	}
}

/// MUTATE: the knobs a little (amount 0..1), the phrases' ends.
inline void mutateKit(Kit& kit, const SlotInfo* info, float amt, uint32_t seed) {
	static const int kMoved[] = {K_CUTOFF, K_RESO, K_FENV, K_FDECAY, K_DECAY, K_DRIVE, K_PAN, K_GSPRAY, K_GSIZE};
	for (int t = 0; t < kSlots; t++) {
		Sound& s = kit.slot[t];
		if (!info[t].has || s.lock)
			continue;
		const Sound was = s;
		Rng r(hash32(seed + static_cast<uint32_t>(t) * 0x51EDu) | 1u);
		for (int k : kMoved) {
			const KnobDef& kd = knob(k);
			float dv = (r.unit() + r.unit() - 1.f) * amt * 0.3f * (kd.max - kd.min);
			if (k == K_PAN)
				dv *= panRoom(info[t]);
			s.k[k] = clampKnob(k, s.k[k] + dv);
		}
		int nk = 0;
		const int* own = kindKnobs(s.step(K_VKIND), nk);  // (moteurs) its VOICE's
		for (int i = 0; i < nk; i++) {
			const float dv = (r.unit() + r.unit() - 1.f) * amt * 0.3f * (knob(own[i]).max - knob(own[i]).min);
			if (own[i] != K_DHAND || s.k[K_DHAND] > 0.001f)  // (lot 20) at rest, the hand stays at the start of the file: moved, a snare began in its silence
				s.k[own[i]] = clampKnob(own[i], s.k[own[i]] + dv);
		}
		if (s.step(K_SYNC) == SY_CYCLIC)  // (moteurs)
			for (int k : {static_cast<int>(K_CYCLEN), static_cast<int>(K_CYCXF)})
				s.k[k] = clampKnob(k, s.k[k] + (r.unit() + r.unit() - 1.f) * amt * 0.3f);
		if (s.k[K_VARY] > 0.001f)  // (lot 20) what GEN or the hand opened
			s.k[K_VARY] = clampKnob(K_VARY, s.k[K_VARY] + (r.unit() + r.unit() - 1.f) * amt * 0.3f);
		{  // (29/12) the same (dice of its own: the draws of before stay)
			Rng o(hash32(seed + static_cast<uint32_t>(t) * 0x51EDu + 0xF01Du) | 1u);
			for (int k : {K_FATT, K_FSUS, K_FREL, K_FOLD})
				if (s.k[k] > 0.001f)
					s.k[k] = clampKnob(k, s.k[k] + (o.unit() + o.unit() - 1.f) * amt * 0.3f);
		}
		s.k[K_VELFLT] = clampKnob(K_VELFLT, s.k[K_VELFLT] + (r.unit() + r.unit() - 1.f) * amt * 0.3f);
		slowKeeps(s, info[t], &was);
		keepLevel(s, was, info[t]);
	}
}
inline void mutateSeq(Seq& q, const Kit& kit, const SlotInfo* info, float amt, uint32_t seed) {
	for (int t = 0; t < kSlots; t++) {
		Track& tr = q.track[t];
		if (!info[t].has || tr.empty() || kit.slot[t].step(K_MODE) == M_LOOP)
			continue;
		Rng r(hash32(seed + static_cast<uint32_t>(t) * 0x3779u) | 1u);
		const int len = tr.length;
		const int from = len - len / 4;  // the last quarter
		const int n = std::max(1, std::min(cueCount(kit.slot[t]), info[t].cues));  // (graine3)
		// (an2212) What a step plays, as GEN writes it: a NOTES slot a degree of the key near one
		// of the phrase's (the cue of a slice was a note 9 to 16 degrees under the root); a
		// short ONE its whole file (a cue cut its attack); else a cue.
		const bool notes = kit.slot[t].step(K_MODE) == M_NOTES;
		const bool whole = kit.slot[t].step(K_MODE) == M_ONE && kit.slot[t].step(K_CUT) != CUT_HAND && info[t].seconds <= 4.f;
		auto newCue = [&]() -> int8_t {
			if (!notes)
				return static_cast<int8_t>(whole ? -1 : r.below(n));
			int at = r.below(len), deg = 0;
			for (int k = 0; k < len; k++, at = (at + 1) % len)
				if (tr.step[at].on() && tr.step[at].cue >= 0) {
					deg = tr.step[at].cue - kNoteCue0;
					break;
				}
			deg += 2 * (r.below(3) - 1);
			return static_cast<int8_t>(kNoteCue0 + (deg < -7 ? -7 : (deg > 14 ? 14 : deg)));
		};
		for (int i = from; i < len; i++) {
			Step& p = tr.step[i];
			if (!r.chance(0.3f + 0.7f * amt))
				continue;
			int what = r.below(4);
			if (what == 0) {
				if (p.on())
					p.vel = 0;
				else {
					p.vel = 90;
					p.cue = newCue();
				}
			}
			else if (what == 1 && p.on())
				p.cue = newCue();
			else if (what == 2 && p.on())
				p.retrig = static_cast<uint8_t>(p.retrig > 1 ? 1 : 2 + r.below(3));
			else if (p.on())
				p.vel = static_cast<uint8_t>(p.vel > 80 ? 60 : 110);
		}
	}
}

}  // namespace graine
