#pragma once
// The player of Push Chords: what plays a progression on the clock, and the
// generative player on top of it. Pure C++17, no Rack dependency
// (tests/test_chordsgen.cpp).
//
// MATERIAL. The generative player invents no harmony: it draws from what the
// player gave it, the chords of the progression that plays (one bar each, or
// what a capture wrote) or, with GEN on, of the note loop that plays (each
// chord pad with its real place, length and velocity). With nothing recorded
// at all, GEN writes a default walk into progression 1 (walk() below) and
// plays that.
//
// ONE CODE PATH. A progression played straight is this same player with Drift
// at 0 and Density at 1: GEN on only lets the three controls in. So "Drift 0
// plays what was recorded" is not a special case.
//
// THE DRIFT LAW. Each chord is one event, and each event throws the same nine
// dice whatever the settings, so that the same seed, material and controls
// give the same path, and a small move of Drift changes few decisions (a
// decision about the voicing is carried on, see THE VOICING: the path whose
// Drift was moved a little may stay a step or two of inversion away from the
// other one, with the same chords on the same ticks). The probability of each
// kind of deviation, with ramp(a, b) going from 0 at Drift = a to 1 at
// Drift = b:
//   duration  0.50 * ramp(0.00, 0.50)   the slot twice as long (6 in 10), or
//                                       cut in two: the chord takes the first
//                                       half and the next chord the second
//   voicing   0.60 * ramp(0.00, 0.50)   the voicing of the path moves by one
//                                       step: one more voice an octave up or
//                                       down, or the spread on or off, as far
//                                       as Range allows (a chord only: a slot
//                                       that stays silent moves nothing)
//   order     0.70 * ramp(0.25, 0.85)   the next chord is chosen among the
//                                       material instead of taken in order
//   colour    0.50 * ramp(0.50, 1.00)   the 7th, the 9th or the sus added or
//                                       dropped (always notes of the mood)
//   rest      0.20 * ramp(0.60, 1.00)   the slot stays silent
//             + 0.60 * (1 - Density), 0.8 at most; never two rests in a row
// So durations and voicings move first, then the order, then colours and
// rests. A chord chosen out of order is drawn with the weight
//   exp(-cost / 4) * resolve * repeat
// where cost is theory::voiceLeadCost() from the chord that sounds (semitones
// the voices travel), resolve favours the moves that sound like an arrival
// (root down a fifth 1.8, a step 1.3, down a third 1.2, and 1.4 more for
// coming home to I), and repeat is 0.25 for the chord that sounds, 0 once it
// was played twice in a row.
// DENSITY below 1 also lets a chord go before its slot ends (it rings for
// 30 % + 70 % * Density of it).
//
// THE VOICING. The path carries its voicing from chord to chord: how many
// voices it has moved an octave up (or down), and whether it spreads its
// chords. A voicing move changes one of the two by one step, and every chord
// that follows is played there until the next move: the register travels one
// voice at a time, it never jumps. (Drawn afresh for each chord, as it first
// was, with a whole-chord octave among the moves, two neighbours could sit two
// octaves apart.) RANGE is how far it may travel: round(5 * Range) voices
// either way (5 voices of a triad = an octave and two voices, its centre 20
// semitones away), and the spread from 1/3; at the edge a move turns back; at
// 0 nothing moves. A two-note chord, whose every inversion travels half an
// octave, moves two voices for three (pathVoices()), so that it stays where
// the triads are. A chord of four or five notes moves as many voices as a
// triad, one a step like it, and so travels less far: at the edge of Range 1
// its centre is 15 or 12 semitones away where the triad's is 20 (the limit of
// counting voices: next to a triad there, it sits up to an octave nearer to
// where the material is). What a step of the material has of its own (a
// captured progression) is kept: the path adds to it, kMaxInversion voices at
// most in all, which is also what a patch stores. Drift at 0 (or GEN off)
// brings the path back to the material as it is, at the next chord; lowering
// Range brings it back inside. The path starts from the material's own
// voicing each time it starts (restart(): a material chosen, Play, a patch
// loaded; GEN switched on over a progression that plays finds it there, a
// progression played straight being Drift 0); RE-ROLL changes the dice, not
// the place.
// A step handed to the sink holds the whole voicing (Step::inv, Step::wide):
// CAPTURE writes those steps, so a captured pass played straight is the pass
// that was heard.
// What the path moves is the chord as voice leading gives it (Voicing::chain),
// and that chain keeps its register however long it plays (theory::Register:
// every voice between 9 semitones below the tonic of the octave and 26
// above). So the chords that sound stay within the register and what Range
// lets the path add, for ever.
#include "ChordsBank.hpp"
#include "../core/Device.hpp"
#include "../core/PlayWrite.hpp"
#include "../theory/Theory.hpp"

#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace chordsgen {

using chordsbank::Bank;
using chordsbank::Progression;
using chordsbank::Step;
using core::kTicksPer16Steps;  // the cap of a slot only (16 of them)
/// (lot2012 mesure step 2) A bar of the rack's meter: what a step with no
/// length lasts, what the default walk counts in (96 in 4/4, as before).
inline int barTicks() { return core::meter::ticksPerBar(); }
/// A slot cut in two must cut on a beat of the meter (a waltz changes chord on
/// the bar or on a beat, a 6/8 on its dotted beat); in 4/4 nothing more than before.
inline bool splitsOnBeat(int slot) {
	const int id = core::meter::id();
	if (id == core::meter::M44)
		return true;
	const int beat = core::meter::beatTicks();
	const int unit = beat % core::kPPQN == 0 ? core::kPPQN : beat;
	const int half = slot / 2;
	return half < unit || half % unit == 0;
}
using theory::Chord;
using theory::ChordFlavor;

constexpr int kMaterialMax = 32;
constexpr int kHistory = chordsbank::kProgressionMax;
constexpr int kRepeatLimit = 2;               // the same chord in a row
constexpr int kMaxSlotTicks = 16 * kTicksPer16Steps;
constexpr int kMinSplitTicks = core::kPPQN;   // a slot shorter than a beat is not cut in two
constexpr float kDefaultDrift = 0.35f;
constexpr int kPathSteps = 5;                 // how far the voicing of the path travels at Range 1: that many voices, either way
constexpr int kMaxInversion = 5;              // Step::inv, either way: the path and the material together, and what a patch stores

// --- the chords of a step ---------------------------------------------------------

/// What a captured step adds to a chord that was voice-led: inversion,
/// spread, octave. The pitch classes do not change.
inline Chord vary(Chord c, const Step& s) {
	for (int k = s.inv; k > 0 && c.size > 1; k--) {
		c.pitches[0] += 12;
		c.sort();
	}
	for (int k = s.inv; k < 0 && c.size > 1; k++) {
		c.pitches[c.size - 1] -= 12;
		c.sort();
	}
	if (s.wide > 0)
		theory::spread(c, s.wide);
	for (int i = 0; i < c.size; i++)
		c.pitches[i] += 12 * s.oct;
	return c;
}

/// The chain of chords as Chords plays them: built in the mood, with tension
/// and spread, led from the chord before; `sound` is what the voices take.
struct Voicing {
	Chord chain;  // voice-led, before what a step adds
	Chord sound;
	int octave = 0;  // the register the chain is anchored in (the Octave buttons and encoder)
	/// (lot1512 son, 6) `jazz`: 0 the voicing of before, 1 ROOTLESS, 2 DROP 2 (theory::jazzVoicing) on
	/// what the voices take; the chain stays the led one (the next chord is led as before).
	void play(const theory::Scale& s, int root, const Step& st, int octave, int tension, int spread, bool fill = false, int jazz = 0) {
		Chord c = theory::buildChord(s, root, st.degree, static_cast<ChordFlavor>(st.flavor), octave);
		if (tension > 0)
			theory::addTension(s, root, st.degree, c, tension, octave, fill);  // (corr2 melodie, M17) fill: no dead step
		theory::spread(c, spread);
		// voiceLead() keeps every voice next to where it was, and inside the
		// register of the octave asked for (theory::Register: the walls around
		// the tonic of that octave), so a chain that plays never leaves it. A
		// change of octave moves the chain itself, and its register with it: the
		// next chord is the one it would have played, that many octaves away,
		// and the leading goes on from there.
		if (chain.size > 0 && octave != this->octave)
			for (int i = 0; i < chain.size; i++)
				chain.pitches[i] += 12 * (octave - this->octave);
		this->octave = octave;
		theory::Register reg = theory::registerOf(theory::degreePitch(s, root, 0, octave));
		reg.high += 12 * (spread > 0 ? spread : 0);  // (a chord spread by the Spread control is that much wider)
		chain = theory::voiceLead(chain, c, &reg);
		sound = vary(chain, st);
		if (jazz > 0) {  // (lot1512 son, 6)
			const bool rubs = theory::ninthRubs(s, st.degree) && !theory::flavorChromatic(st.flavor);
			sound = theory::jazzVoicing(sound, jazz - 1, rubs, false, false);
		}
	}
};

/// The arpeggio of Chords: which voice of the chord sounds on a tick.
struct Arp {
	enum Mode { Off = 0, Up, Down, UpDown, Random };
	static constexpr int kRateTicks[3] = {12, 6, 3};  // 1/8, 1/16, 1/32
	int mode = Off;
	int rate = 1;
	int pos = 0;
	int dir = 1;
	/// A new chord: the arpeggio starts again from its first voice.
	void restart() {
		pos = 0;
		dir = 1;
	}
	/// The voice (0..n-1) of this tick, -1 when the tick is not a step of the
	/// arpeggio. `below(n)`: a random number under n.
	template <typename R>
	int step(int64_t tick, int n, R&& below) {
		if (mode == Off || n <= 0 || tick % kRateTicks[rate] != 0)
			return -1;
		switch (mode) {
			case Up: pos = (pos + 1) % n; break;
			case Down: pos = (pos + n - 1) % n; break;
			case UpDown:
				if (n > 1) {
					if (pos + dir < 0 || pos + dir >= n)
						dir = -dir;
					pos += dir;
				}
				break;
			case Random: pos = below(n); break;
			default: break;
		}
		if (pos >= n)
			pos = n - 1;
		return pos;
	}
};

// --- the material -----------------------------------------------------------------

struct Material {
	Step step[kMaterialMax];
	int at[kMaterialMax] = {};  // ticks from the start of a pass to each step
	int count = 0;
	int total = 0;  // ticks of one pass

	void fromProgression(const Progression& p) {
		count = 0;
		total = 0;
		for (int i = 0; i < p.len && count < kMaterialMax; i++) {
			step[count] = p.step[i];
			if (step[count].ticks <= 0)
				step[count].ticks = static_cast<int16_t>(barTicks());
			at[count] = total;
			total += step[count].ticks;
			count++;
		}
	}
	/// The chord pads of a note loop, in time order: a chord lasts until the
	/// next one, and remembers when the hand let go of it. A rest the player
	/// recorded (Delete: a mark of value 0) is a rest here. Thirty-two chords
	/// at most (the earliest ones). The chords pressure grew are taken as they
	/// were struck.
	void fromLoop(const core::NoteLoop& l) {
		count = 0;
		total = 0;
		if (!l.has())
			return;
		int src[kMaterialMax];
		for (int i = 0; i < l.count; i++) {
			bool silence = l.ev[i].aux() && l.ev[i].vel == 0;
			if (!l.ev[i].down() && !silence)
				continue;
			int t = l.ev[i].t;
			int k = count;
			while (k > 0 && at[k - 1] > t)
				k--;
			if (k > 0 && at[k - 1] == t) {  // two pads on the same tick: the last one is the chord
				src[k - 1] = i;
				continue;
			}
			if (count == kMaterialMax) {
				if (k == count)
					continue;
				count--;
			}
			for (int j = count; j > k; j--) {
				at[j] = at[j - 1];
				src[j] = src[j - 1];
			}
			at[k] = t;
			src[k] = i;
			count++;
		}
		total = l.length;
		for (int k = 0; k < count; k++) {
			const core::NoteLoop::Event& e = l.ev[src[k]];
			Step s;
			s.degree = static_cast<int8_t>(e.index() % push::kPadCols);
			s.flavor = static_cast<int8_t>(e.index() / push::kPadCols);
			int next = k + 1 < count ? at[k + 1] : at[0] + l.length;
			s.ticks = static_cast<int16_t>(next - at[k]);
			if (e.aux()) {
				s.degree = -1;
				s.flavor = 0;
				step[k] = s;
				continue;
			}
			s.vel = e.vel ? e.vel : 1;
			int up = l.upOf(src[k]);
			if (up >= 0) {
				int held = (static_cast<int>(l.ev[up].t) - at[k] + l.length) % l.length;
				if (held > 0 && held < s.ticks)
					s.gate = static_cast<int16_t>(held);
			}
			step[k] = s;
		}
	}
};

/// The default walk, for a player who recorded nothing: I, then the three
/// degrees among VI, IV, V, III, VII, II (in that order of preference) whose
/// triad has a perfect fifth in this mood, so no diminished chord; two bars
/// each. Major: I VI IV V. Natural minor: i VI iv v. Lydian: I VI V III.
/// Phrygian: i VI iv III. Dorian: i IV v III.
inline void walk(const theory::Scale& s, Progression& p) {
	static const int kPreferred[6] = {5, 3, 4, 2, 6, 1};
	int chosen[4] = {0, -1, -1, -1};
	int n = 1;
	for (int pass = 0; pass < 2 && n < 4; pass++)
		for (int i = 0; i < 6 && n < 4; i++) {
			// (GAMMES) A scale that is not stacked: its nearest degree to that one
			// of seven, kept on the eight columns of the pads.
			int d = theory::progressionDegree(s, kPreferred[i]);
			if (d >= s.size || d >= push::kPadCols)
				continue;
			bool taken = false;
			for (int j = 0; j < n; j++)
				taken |= chosen[j] == d;
			bool fifth = theory::degreeToSemitone(s, d + theory::chordStep(s, d, 4)) - theory::degreeToSemitone(s, d) == 7;
			if (!taken && (fifth || pass == 1))
				chosen[n++] = d;
		}
	p = Progression();
	for (int i = 0; i < n; i++) {
		p.step[i].degree = static_cast<int8_t>(chosen[i]);
		p.step[i].flavor = static_cast<int8_t>(ChordFlavor::Basic);
		p.step[i].ticks = static_cast<int16_t>(2 * barTicks());  // two bars of the rack's meter
	}
	p.len = n;
}

// --- the generator ----------------------------------------------------------------

struct Params {
	float drift = 0.f;    // 0 = as recorded, 1 = wanders
	float density = 1.f;  // 1 = every chord, for its whole slot
	float range = 0.5f;   // how far the voicing of the path may travel
};

struct Rates {
	float duration, voicing, order, colour, rest;
};
inline float ramp(float x, float a, float b) {
	float v = (x - a) / (b - a);
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}
/// The law (see the top of the file).
inline Rates rates(const Params& p) {
	float d = p.drift < 0.f ? 0.f : (p.drift > 1.f ? 1.f : p.drift);
	float dens = p.density < 0.f ? 0.f : (p.density > 1.f ? 1.f : p.density);
	Rates r;
	r.duration = 0.50f * ramp(d, 0.f, 0.5f);
	r.voicing = 0.60f * ramp(d, 0.f, 0.5f);
	r.order = 0.70f * ramp(d, 0.25f, 0.85f);
	r.colour = 0.50f * ramp(d, 0.5f, 1.f);
	r.rest = 0.20f * ramp(d, 0.6f, 1.f) + 0.60f * (1.f - dens);
	if (r.rest > 0.8f)
		r.rest = 0.8f;
	return r;
}

enum Flag : uint8_t {
	kDuration = 1,
	kVoicing = 2,   // the voicing of the path moved on this chord
	kOrder = 4,
	kColour = 8,
	kRest = 16,
};

struct Event {
	Step step;
	uint8_t flags = 0;  // the deviations drawn for this event
	int index = -1;     // the step of the material it comes from, -1 = no event
};

struct Rng {
	uint32_t state = 1;
	void seed(uint32_t s) { state = s ? s : 0x9E3779B9u; }
	float uniform() {
		uint32_t x = state;
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		state = x;
		return static_cast<float>(x >> 8) * (1.f / 16777216.f);
	}
};

/// The next seed after `seed`: RE-ROLL walks a fixed list of seeds.
inline uint32_t nextSeed(uint32_t seed) {
	uint32_t x = seed + 0x9E3779B9u;
	x ^= x >> 16;
	x *= 0x85EBCA6Bu;
	x ^= x >> 13;
	x *= 0xC2B2AE35u;
	x ^= x >> 16;
	return x ? x : 1u;
}

/// How much a move of the root sounds like an arrival.
inline float resolveWeight(int size, int from, int to) {
	int f = theory::floorMod(from, size), t = theory::floorMod(to, size);
	float w = 1.f;
	if (size == 7) {
		int d = theory::floorMod(t - f, 7);
		if (d == 3)
			w = 1.8f;  // down a fifth: V-I, II-V, VI-II
		else if (d == 1 || d == 6)
			w = 1.3f;  // a step
		else if (d == 5)
			w = 1.2f;  // down a third: I-VI
	}
	if (t == 0 && f != 0)
		w *= 1.4f;  // home
	return w;
}

/// The voices a chord of this flavour moves when the path is `inv` voices
/// away. A triad or more: that many (its inversions climb third by third). The
/// two-note chord is a fifth: each inversion travels half an octave, so it
/// moves two voices for three (1, 1, 2, 3, 3) and stays in the triads' register.
inline int pathVoices(int flavor, int inv) {
	if (static_cast<ChordFlavor>(flavor) != ChordFlavor::Sparse)
		return inv;
	int v = (2 * std::abs(inv) + 1) / 3;
	return inv < 0 ? -v : v;
}

/// The flavour with its 7th, 9th or sus added or dropped. Always another one.
inline int recolour(int flavor, float u) {
	switch (static_cast<ChordFlavor>(flavor)) {
		case ChordFlavor::Seventh:
			return static_cast<int>(u < 0.5f ? ChordFlavor::Basic : u < 0.85f ? ChordFlavor::Ninth : ChordFlavor::Sus);
		case ChordFlavor::Ninth:
			return static_cast<int>(u < 0.6f ? ChordFlavor::Seventh : ChordFlavor::Basic);
		case ChordFlavor::Sus:
			return static_cast<int>(u < 0.7f ? ChordFlavor::Basic : ChordFlavor::Seventh);
		default:
			return static_cast<int>(u < 0.5f ? ChordFlavor::Seventh : u < 0.75f ? ChordFlavor::Sus : ChordFlavor::Ninth);
	}
}

struct Gen {
	static constexpr int kDice = 9;
	Rng rng;
	int pos = -1;          // the step of the material played last
	int lastDegree = -1;   // the chord that sounds (-1 = none yet)
	int lastFlavor = 0;
	int repeats = 0;       // times in a row it was played
	int pathInv = 0;       // the voicing the path is in: voices moved an octave up (< 0: down), -maxInv..maxInv
	int pathWide = 0;      // 1 = the path plays its chords spread
	int split = 0;         // ticks left of a slot cut in two: the next chord takes them
	bool rested = true;    // the last event was a rest (or nothing was played yet)

	/// From the first step of the material, with the dice of `seed`.
	void restart(uint32_t seed) {
		rng.seed(seed);
		pos = -1;
		lastDegree = -1;
		repeats = 0;
		pathInv = pathWide = 0;
		split = 0;
		rested = true;
	}

	/// A step of the material other than the next one, by weight.
	int pick(const Material& m, const theory::Scale& sc, int root, float u) const {
		float w[kMaterialMax];
		float sum = 0.f;
		Chord from;
		if (lastDegree >= 0)
			from = theory::buildChord(sc, root, lastDegree, static_cast<ChordFlavor>(lastFlavor));
		for (int j = 0; j < m.count; j++) {
			const Step& s = m.step[j];
			w[j] = 0.f;
			if (s.rest())
				continue;
			float x = 1.f;
			if (lastDegree >= 0) {
				Chord to = theory::buildChord(sc, root, s.degree, static_cast<ChordFlavor>(s.flavor));
				x = std::exp(-static_cast<float>(theory::voiceLeadCost(from, to)) * 0.25f) * resolveWeight(sc.size, lastDegree, s.degree);
				if (s.degree == lastDegree && s.flavor == lastFlavor)
					x *= repeats >= kRepeatLimit ? 0.f : 0.25f;
			}
			w[j] = x;
			sum += x;
		}
		if (sum <= 0.f)
			return -1;
		float target = u * sum;
		int last = -1;
		for (int j = 0; j < m.count; j++) {
			if (w[j] <= 0.f)
				continue;
			last = j;
			target -= w[j];
			if (target < 0.f)
				return j;
		}
		return last;
	}

	/// The next event. Nine dice are thrown whatever happens.
	Event next(const Material& m, const Params& p, const theory::Scale& sc, int root) {
		Event e;
		float u[kDice];
		for (float& x : u)
			x = rng.uniform();
		if (m.count <= 0)
			return e;
		Rates r = rates(p);
		int inOrder = (pos + 1) % m.count;
		if (inOrder < 0)
			inOrder = 0;
		int idx = inOrder;
		if (u[0] < r.order && m.count > 1) {
			int j = pick(m, sc, root, u[1]);
			if (j >= 0)
				idx = j;
		}
		Step s = m.step[idx];
		int slot = s.ticks > 0 ? s.ticks : barTicks();
		int ticks = slot;
		if (idx != inOrder)
			e.flags |= kOrder;
		// Duration.
		if (split > 0) {
			ticks = split;
			split = 0;
			e.flags |= kDuration;
		}
		else if (u[2] < r.duration) {
			bool canDouble = 2 * slot <= kMaxSlotTicks, canSplit = slot >= kMinSplitTicks && slot % 2 == 0 && splitsOnBeat(slot);
			if (canDouble && (u[3] < 0.6f || !canSplit))
				ticks = 2 * slot;
			else if (canSplit) {
				ticks = slot / 2;
				split = slot - ticks;
			}
			if (ticks != slot)
				e.flags |= kDuration;
		}
		if (ticks != slot && s.gate != 0) {
			int g = static_cast<int>(s.gate) * ticks / slot;
			s.gate = static_cast<int16_t>(g != 0 ? g : (s.gate > 0 ? 1 : -1));
		}
		s.ticks = static_cast<int16_t>(ticks);
		pos = idx;
		e.index = idx;
		if (s.rest()) {  // a rest of the material stays a rest
			rested = true;
			repeats = 0;
			e.step = s;
			return e;
		}
		// The slot that will stay silent (decided below) moves nothing: the path
		// is where the last chord that sounded left it.
		bool silent = !rested && u[8] < r.rest;
		// Voicing: the path carries its inversion and its spread from chord to
		// chord, and a move changes one of them by one step (see THE VOICING).
		{
			float range = p.range < 0.f ? 0.f : (p.range > 1.f ? 1.f : p.range);
			int maxInv = static_cast<int>(std::lround(range * static_cast<float>(kPathSteps)));
			bool wide = range >= 1.f / 3.f;
			if (r.voicing <= 0.f)
				pathInv = pathWide = 0;  // Drift 0 plays the material as it is
			pathInv = pathInv > maxInv ? maxInv : (pathInv < -maxInv ? -maxInv : pathInv);
			if (!wide)
				pathWide = 0;
			int options = (maxInv > 0 ? 2 : 0) + (wide ? 1 : 0);
			if (!silent && u[4] < r.voicing && options > 0) {
				int k = static_cast<int>(u[5] * static_cast<float>(options));
				if (k >= options)
					k = options - 1;
				if (maxInv > 0 && k < 2) {
					// At the edge of the range the move turns back.
					int step = k == 0 ? 1 : -1;
					if (pathInv + step > maxInv || pathInv + step < -maxInv)
						step = -step;
					pathInv += step;
				}
				else
					pathWide = pathWide ? 0 : 1;
				e.flags |= kVoicing;
			}
		}
		// Colour.
		if (u[6] < r.colour) {
			int f = recolour(s.flavor, u[7]);
			// Not when it would make the chord that sounds a third time in a row.
			if (!(s.degree == lastDegree && f == lastFlavor && repeats >= kRepeatLimit)) {
				s.flavor = static_cast<int8_t>(f);
				e.flags |= kColour;
			}
		}
		// The step holds the whole voicing, its own and the path's (the colour is
		// known: the voices moved depend on the chord), so a captured step needs
		// nothing else to sound the same.
		{
			int inv = s.inv + pathVoices(s.flavor, pathInv);
			inv = inv > kMaxInversion ? kMaxInversion : (inv < -kMaxInversion ? -kMaxInversion : inv);
			s.inv = static_cast<int8_t>(inv);
			if (pathWide > s.wide)
				s.wide = static_cast<int8_t>(pathWide);
		}
		// Rest: the slot stays silent. Never two in a row, never first.
		if (silent) {
			s.degree = -1;
			s.gate = 0;
			e.flags = static_cast<uint8_t>((e.flags & (kDuration | kOrder)) | kRest);
			rested = true;
			repeats = 0;  // a silence in between: the chord may come again
			e.step = s;
			return e;
		}
		rested = false;
		// Density lets the chord go before its slot ends.
		if (p.density < 1.f) {
			float dens = p.density < 0.f ? 0.f : p.density;
			int ring = static_cast<int>(std::lround(static_cast<float>(ticks) * (0.3f + 0.7f * dens)));
			if (ring < 1)
				ring = 1;
			if (ring < ticks && (s.gate == 0 || ring < std::abs(static_cast<int>(s.gate))))
				s.gate = static_cast<int16_t>(-ring);
		}
		if (s.degree == lastDegree && s.flavor == lastFlavor)
			repeats++;
		else
			repeats = 1;
		lastDegree = s.degree;
		lastFlavor = s.flavor;
		e.step = s;
		return e;
	}
};

// --- the player -------------------------------------------------------------------

/// Where the chords go (the voices of the module; a list in the tests).
struct Sink {
	virtual ~Sink() = default;
	virtual void chord(const Step& s) = 0;
	virtual void release() = 0;
};

/// What the player needs to know at a tick.
struct Ctx {
	const theory::Scale* scale = nullptr;
	int root = 0;
	bool running = false;
	bool latch = true;
	const core::NoteLoop* loop = nullptr;  // the note loop that plays, nullptr = none
	int loopSlot = -1;
};

struct Player {
	enum Source : uint8_t { None, Prog, Loop };

	Bank bank;
	int playing = -1;        // the progression that plays (straight, or as the material)
	int lastPlayed = -1;
	bool genOn = false;
	bool genStarted = false; // GEN started the material itself: GEN off stops it
	uint32_t seed = 0x50C4A7u;
	Params params;           // the three controls (they count only while GEN is on)

	Source source = None;
	int sourceKey = -1;
	bool resync = false;
	Material mat;
	Gen gen;
	Event cur;               // the event that sounds
	bool waitBar = false;    // the first chord comes on the next bar line
	int64_t due = 0;         // the tick of the next event
	int64_t offAt = -1;      // the tick the chord is let go, -1 = it rings
	Step history[kHistory];  // the last events, as played
	int histCount = 0, histHead = 0;
	uint8_t taken = 0;       // lower buttons whose press was not a hold
	char said[core::Guide::kTextLen + 1] = {};
	bool news = false;       // `said` is to be shown

	void sayf(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(said, sizeof(said), fmt, ap);
		va_end(ap);
		news = true;
	}
	/// The controls as they count now: a progression played straight is Drift 0.
	Params effective() const { return genOn ? params : Params{0.f, 1.f, 0.f}; }
	/// The step of the material that sounds (0-based), -1 = none yet.
	int position() const { return source == None ? -1 : gen.pos; }
	bool active() const { return source != None; }

	// --- what plays ------------------------------------------------------------------
	void refresh(const Ctx& c) {
		if (source == Prog)
			mat.fromProgression(bank.prog[playing]);
		else if (source == Loop && c.loop)
			mat.fromLoop(*c.loop);
	}
	/// Joins a note loop where it is: the first chord is the loop's next one.
	void join(int64_t tick, const Ctx& c) {
		waitBar = false;
		if (mat.count <= 0 || !c.loop || !c.loop->has()) {
			due = tick - 1;
			return;
		}
		int pos = c.loop->position(tick);
		for (int k = 0; k < mat.count; k++)
			if (mat.at[k] >= pos) {
				gen.pos = k - 1;
				due = tick + (mat.at[k] - pos);
				return;
			}
		gen.pos = mat.count - 1;
		due = tick + (mat.total - pos) + mat.at[0];
	}
	void play(int64_t tick, const Ctx& c, Sink& sink) {
		refresh(c);
		if (mat.count <= 0 || !c.scale)
			return;
		cur = gen.next(mat, effective(), *c.scale, c.root);
		due = tick + (cur.step.ticks > 0 ? cur.step.ticks : 1);
		history[histHead] = cur.step;
		histHead = (histHead + 1) % kHistory;
		if (histCount < kHistory)
			histCount++;
		offAt = -1;
		if (cur.step.rest()) {
			sink.release();
			return;
		}
		sink.chord(cur.step);
		int g = cur.step.gate;
		if (g < 0)
			offAt = tick - g;
		else if (g > 0 && !c.latch)
			offAt = tick + g;
	}
	/// What plays changed (a progression chosen or stopped, GEN, a loop): the
	/// player starts on it. Call it after anything that may change it.
	void sync(int64_t tick, const Ctx& c, Sink& sink) {
		if (playing >= 0 && bank.prog[playing].len <= 0)
			playing = -1;  // emptied under the player (Undo, Delete)
		Source s = None;
		int key = -1;
		if (playing >= 0) {
			s = Prog;
			key = playing;
		}
		else if (genOn && c.loop && c.loop->has()) {
			s = Loop;
			key = c.loopSlot;
		}
		if (s == source && key == sourceKey && !resync)
			return;
		Source before = source;
		source = s;
		sourceKey = key;
		resync = false;
		histCount = histHead = 0;
		offAt = -1;
		cur = Event();
		waitBar = false;
		gen.restart(seed);
		if (s == None) {
			if (before != None)
				sink.release();  // its own release was not played (a loop, a progression gone with a set)
			return;
		}
		refresh(c);
		if (s == Loop)
			join(tick, c);
		else if (c.running)
			waitBar = true;
		else
			play(tick, c, sink);  // clock stopped: the first chord at once
	}
	/// One tick of the clock.
	void onTick(int64_t tick, const Ctx& c, Sink& sink) {
		sync(tick, c, sink);
		if (source == None)
			return;
		if (offAt >= 0 && tick >= offAt) {
			offAt = -1;
			sink.release();
		}
		if (!waitBar && tick > due) {  // the clock jumped
			if (source == Loop) {
				refresh(c);
				join(tick, c);
			}
			else
				waitBar = true;
		}
		if (waitBar) {
			if (!core::meter::isBarLine(tick))
				return;
			waitBar = false;
			play(tick, c, sink);
		}
		else if (tick == due)
			play(tick, c, sink);
	}
	/// Play: everything from its first chord.
	void onTransportReset() { resync = true; }
	/// The chord after the one that sounds, as the controls stand. index -1 = none.
	Event peek(const Ctx& c) const {
		Event none;
		if (source == None || mat.count <= 0 || !c.scale)
			return none;
		Gen g = gen;
		return g.next(mat, effective(), *c.scale, c.root);
	}
	/// A chord played by hand while the player runs: it is the hand's now.
	void handPlayed() { offAt = -1; }

	// --- progressions -----------------------------------------------------------------
	/// The progression plays (its button, the Session page, a scene).
	void select(int p, int64_t tick, const Ctx& c, Sink& sink) {
		if (p < 0 || p >= chordsbank::kProgressions || bank.prog[p].len <= 0 || playing == p)
			return;
		playing = lastPlayed = p;
		sync(tick, c, sink);
	}
	void stop(int64_t tick, const Ctx& c, Sink& sink) {
		if (playing < 0)
			return;
		playing = -1;
		sink.release();
		sync(tick, c, sink);
	}

	// --- the generative player ---------------------------------------------------------
	/// GEN on / off. On with nothing playing, it starts something itself: the
	/// progression played last, the first one that holds chords, the note loop,
	/// or the default walk written into progression 1.
	void toggleGen(int64_t tick, const Ctx& c, core::PlayWrite& pw, core::PlayHost& host, Sink& sink) {
		if (genOn) {
			genOn = false;
			if (genStarted && source == Prog) {
				playing = -1;
				sink.release();
			}
			else if (source == Loop) {
				if (genStarted)
					pw.stopLoop(host);  // as the Session page stops it
				sink.release();  // else the loop itself plays its next chord
				source = None;
				sourceKey = -1;
			}
			genStarted = false;
			sayf("GEN: off");
			sync(tick, c, sink);
			return;
		}
		genOn = true;
		genStarted = false;
		gen.rng.seed(seed);
		if (playing >= 0)
			sayf("GEN: on, PROG %d", playing + 1);
		else if (pw.loopPlaying() >= 0)
			sayf("GEN: on, LOOP %d", pw.loopPlaying() + 1);
		else {
			genStarted = true;
			int p = lastPlayed >= 0 && bank.prog[lastPlayed].len > 0 ? lastPlayed : bank.firstUsed();
			int loop = -1;
			if (p < 0) {
				if (pw.loops[pw.slot].has())
					loop = pw.slot;
				else
					for (int s = 0; s < core::PlayWrite::kLoops && loop < 0; s++)
						if (pw.loops[s].has())
							loop = s;
			}
			if (p < 0 && loop >= 0 && !pw.recording) {
				pw.launchLoop(loop, c.running, true, host);  // as a scene on the bar starts it
				sayf("GEN: on, LOOP %d", loop + 1);
				return;  // the next tick finds the loop playing
			}
			if (p < 0 && loop < 0 && c.scale) {
				bank.undo.keep(0, bank.prog[0], "default walk in PROG 1");
				walk(*c.scale, bank.prog[0]);
				p = 0;
				sayf("GEN: on, default walk > PROG 1");
			}
			else if (p >= 0)
				sayf("GEN: on, PROG %d", p + 1);
			else
				sayf("GEN: on");
			select(p, tick, c, sink);
		}
	}
	/// RE-ROLL: other dice, from the chord that sounds.
	void reroll() {
		seed = nextSeed(seed);
		gen.rng.seed(seed);
		gen.split = 0;
		sayf(genOn ? "RE-ROLL: seed %04X" : "RE-ROLL: seed %04X (GEN is off)", static_cast<unsigned>(seed & 0xFFFFu));
	}
	/// CAPTURE: the last pass of the path (as long as the material, sixteen
	/// chords at most) becomes a progression, in the first free one. Returns
	/// the progression written, -1 = nothing.
	int capture() {
		if (histCount == 0) {
			sayf("CAPTURE: nothing played yet");
			return -1;
		}
		int slot = bank.firstFree();
		if (slot < 0) {
			sayf("CAPTURE: no free PROG");
			return -1;
		}
		// Back from the chord that sounds, until a pass is covered.
		int n = 0, ticks = 0;
		while (n < histCount && (mat.total <= 0 || ticks < mat.total)) {
			ticks += history[(histHead - 1 - n + 2 * kHistory) % kHistory].ticks;
			n++;
		}
		Progression p;
		for (int i = 0; i < n; i++)
			p.step[i] = history[(histHead - n + i + 2 * kHistory) % kHistory];
		p.len = n;
		// The oldest chord gives back what is beyond a pass.
		int over = mat.total > 0 ? ticks - mat.total : 0;
		if (over > 0 && p.step[0].ticks > over) {
			Step& first = p.step[0];
			first.ticks = static_cast<int16_t>(first.ticks - over);
			if (std::abs(static_cast<int>(first.gate)) >= first.ticks)
				first.gate = 0;
		}
		bank.undo.keep(slot, bank.prog[slot], "capture in PROG %d", slot + 1);
		bank.prog[slot] = p;
		sayf("CAPTURE: %d chord%s > PROG %d", n, n > 1 ? "s" : "", slot + 1);
		return slot;
	}

	// --- the row above the pads ----------------------------------------------------------
	/// Shift + buttons 1-3 = GEN, RE-ROLL, CAPTURE; Delete + a button = clear
	/// that progression; else the button is held (chords played now are recorded).
	void lowerDown(int i, bool shift, bool del, int64_t tick, const Ctx& c, core::PlayWrite& pw, core::PlayHost& host, Sink& sink) {
		if (i < 0 || i >= chordsbank::kProgressions)
			return;
		uint8_t bit = static_cast<uint8_t>(1u << i);
		if (shift && i < 3) {
			taken |= bit;
			if (i == 0)
				toggleGen(tick, c, pw, host, sink);
			else if (i == 1)
				reroll();
			else
				capture();
			return;
		}
		if (del) {
			taken |= bit;
			bool was = playing == i;  // (on the module the Delete press has stopped it already)
			if (bank.clear(i)) {
				sayf("PROG %d: cleared", i + 1);
				if (was)
					sink.release();
				sync(tick, c, sink);
			}
			else
				sayf("PROG %d: empty", i + 1);
			return;
		}
		bank.hold(i);
	}
	/// A tap plays the progression, or stops it.
	void lowerUp(int i, int64_t tick, const Ctx& c, Sink& sink) {
		if (i < 0 || i >= chordsbank::kProgressions)
			return;
		uint8_t bit = static_cast<uint8_t>(1u << i);
		if (taken & bit) {
			taken = static_cast<uint8_t>(taken & ~bit);
			return;
		}
		if (!bank.release(i, tick))
			return;  // another button, or chords were just recorded
		genStarted = false;
		if (playing == i)
			stop(tick, c, sink);
		else
			select(i, tick, c, sink);
	}
	/// The Undo button. False when there is nothing to take back.
	bool undo(int64_t tick, const Ctx& c, Sink& sink) {
		bool was = playing >= 0 && playing == bank.undo.index;
		if (!bank.undoPress())
			return false;
		if (was && bank.prog[playing].len <= 0)
			sink.release();
		sync(tick, c, sink);
		return true;
	}
};

// --- the Device page (core/Device.hpp) -----------------------------------------------
// The ids are those of the Rack params of the module (Chords.cpp checks them).
namespace device {
// Gate, Velocity and the quantizer's switch are there too: with the built-in
// voice on, encoders 6 and 7 of the first page are Bright and Length again.
constexpr int kDrift = 8, kDensity = 9, kRange = 10, kGate = 11, kVelocity = 12, kQuantMode = 13, kRackParams = 14;
constexpr core::DevicePage kPages[] = {
	{"GENERATE", {
		{kDrift, "Drift", core::DEV_PERCENT, nullptr}, {kDensity, "Density", core::DEV_PERCENT, nullptr},
		{kRange, "Range", core::DEV_PERCENT, nullptr}, core::kDeviceNone,
		{kGate, "Gate", core::DEV_PERCENT, nullptr}, {kVelocity, "Velocity", core::DEV_PERCENT, nullptr},
		{kQuantMode, "Quantize", core::DEV_SWITCH, "CHORD|MOOD"}, core::kDeviceNone}},
};
constexpr core::DeviceMap kMap = {kPages, 1};
}  // namespace device

/// The names of the buttons of Chords (Select and Shift held: core/Guide.hpp).
inline void legend(core::Legend& l, bool shiftLayer, const Player& pl, bool latch, int arpMode, int arpRate) {
	if (shiftLayer) {
		l.setLower(0, "GEN", pl.genOn ? "on" : "off");
		l.setLowerF(1, "RE-ROLL", "%04X", static_cast<unsigned>(pl.seed & 0xFFFFu));
		int free = pl.bank.firstFree();
		if (free >= 0)
			l.setLowerF(2, "CAPTURE", "> P%d", free + 1);
		else
			l.setLower(2, "CAPTURE", "full");
		l.setHint("SHIFT + row 1-3 = generative player   Device = Drift, Density, Range");
		l.setHint2("SHIFT + row 7 / 8 = the synth on the left / right: bass, lead, off");
		return;
	}
	chordsbank::legend(l, false, pl.bank, pl.playing, latch, arpMode, arpRate, pl.genOn);
}

}  // namespace chordsgen
